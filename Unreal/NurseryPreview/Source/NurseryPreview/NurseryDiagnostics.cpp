#include "NurseryDiagnostics.h"

#include <atomic>

#include "CoreGlobals.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "GenericPlatform/GenericPlatformDriver.h"
#include "GenericPlatform/GenericPlatformOutputDevices.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformProperties.h"
#include "Misc/CoreDelegates.h"
#include "Misc/DateTime.h"
#include "Misc/EngineVersion.h"
#include "Misc/FileHelper.h"
#include "Misc/OutputDeviceRedirector.h"
#include "Misc/Paths.h"
#include "Misc/ScopeLock.h"

namespace NurseryDiagnostics
{
    namespace
    {
        constexpr int32 MaxLogTailLines = 120;
        constexpr int64 MaxLogTailBytes = 131072; // 128 KiB tail read keeps export instant even on huge logs

        std::atomic<bool> GCrashHandlerInstalled{ false };
        std::atomic<bool> GCrashDumpWritten{ false };
        FCriticalSection GSnapshotMutex;
        FString GLastSessionSnapshot;

        FString GetBugReportsDir()
        {
            return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("BugReports"));
        }

        FString BuildUniqueReportPath(const FString& Dir, const TCHAR* Prefix)
        {
            const FString Stamp = FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"));
            FString Candidate = Dir / FString::Printf(TEXT("%s_%s.txt"), Prefix, *Stamp);
            for (int32 Suffix = 1; Suffix <= 99 && IFileManager::Get().FileExists(*Candidate); ++Suffix)
            {
                Candidate = Dir / FString::Printf(TEXT("%s_%s_%02d.txt"), Prefix, *Stamp, Suffix);
            }
            return Candidate;
        }

        FString ResolveGpuAdapterName()
        {
            const FString PrimaryBrand = FPlatformMisc::GetPrimaryGPUBrand();
            if (!PrimaryBrand.IsEmpty())
            {
                const FGPUDriverInfo DriverInfo = FPlatformMisc::GetGPUDriverInfo(PrimaryBrand);
                const FString AdapterLabel = !DriverInfo.DeviceDescription.IsEmpty() ? DriverInfo.DeviceDescription : PrimaryBrand;
                if (!DriverInfo.UserDriverVersion.IsEmpty())
                {
                    return FString::Printf(TEXT("%s (Driver %s)"), *AdapterLabel, *DriverInfo.UserDriverVersion);
                }
                return AdapterLabel;
            }
            return TEXT("Unknown GPU Adapter");
        }

        FString ResolveResolutionString(UWorld* World)
        {
            FVector2D ViewportSize = FVector2D::ZeroVector;
            if (World)
            {
                if (UGameViewportClient* ViewportClient = World->GetGameViewport())
                {
                    ViewportClient->GetViewportSize(ViewportSize);
                }
            }
            if ((ViewportSize.X <= 1.0 || ViewportSize.Y <= 1.0) && GEngine && GEngine->GameViewport)
            {
                GEngine->GameViewport->GetViewportSize(ViewportSize);
            }

            FString WindowModeStr = TEXT("Unknown");
            FIntPoint ResPt(FMath::RoundToInt32(ViewportSize.X), FMath::RoundToInt32(ViewportSize.Y));
            if (const UGameUserSettings* GUS = GEngine ? GEngine->GetGameUserSettings() : nullptr)
            {
                if (ResPt.X <= 1 || ResPt.Y <= 1)
                {
                    ResPt = GUS->GetScreenResolution();
                }
                switch (GUS->GetFullscreenMode())
                {
                case EWindowMode::Fullscreen:
                    WindowModeStr = TEXT("Fullscreen");
                    break;
                case EWindowMode::WindowedFullscreen:
                    WindowModeStr = TEXT("Borderless Windowed");
                    break;
                default:
                    WindowModeStr = TEXT("Windowed");
                    break;
                }
            }

            if (ResPt.X <= 1 || ResPt.Y <= 1)
            {
                return FString::Printf(TEXT("Unavailable (%s)"), *WindowModeStr);
            }
            return FString::Printf(TEXT("%dx%d (%s)"), ResPt.X, ResPt.Y, *WindowModeStr);
        }

        FString ReadLogTail(int32 MaxLines)
        {
            if (GLog)
            {
                GLog->Flush();
            }

            const FString LogFilename = FGenericPlatformOutputDevices::GetAbsoluteLogFilename();
            if (LogFilename.IsEmpty())
            {
                return TEXT("(No active log file path reported by platform output devices.)");
            }

            TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(
                *LogFilename, FILEREAD_AllowWrite | FILEREAD_Silent));
            if (!Reader)
            {
                return FString::Printf(TEXT("(Unable to open active log file: %s)"), *LogFilename);
            }

            const int64 TotalBytes = Reader->TotalSize();
            if (TotalBytes <= 0)
            {
                return FString::Printf(TEXT("(Log file is empty: %s)"), *LogFilename);
            }

            const bool bTrimmedHead = TotalBytes > MaxLogTailBytes;
            const int64 StartOffset = bTrimmedHead ? (TotalBytes - MaxLogTailBytes) : 0;
            const int64 BytesToRead = TotalBytes - StartOffset;
            if (StartOffset > 0)
            {
                Reader->Seek(StartOffset);
            }

            TArray<uint8> RawBytes;
            RawBytes.SetNumUninitialized(static_cast<int32>(BytesToRead));
            Reader->Serialize(RawBytes.GetData(), BytesToRead);

            FString RawText;
            FFileHelper::BufferToString(RawText, RawBytes.GetData(), RawBytes.Num());

            TArray<FString> Lines;
            RawText.ParseIntoArrayLines(Lines, false);

            // If we seeked mid-file, drop the potentially truncated first fragment before selecting tail lines.
            int32 StartIdx = bTrimmedHead ? 1 : 0;
            StartIdx = FMath::Max(StartIdx, Lines.Num() - MaxLines);

            FString Out;
            Out.Reserve(16384);
            Out += FString::Printf(TEXT("Source Log: %s (showing last %d of %d buffered lines)\n"),
                *LogFilename, FMath::Max(0, Lines.Num() - StartIdx), Lines.Num());
            for (int32 i = StartIdx; i < Lines.Num(); ++i)
            {
                Out += Lines[i];
                Out += TEXT("\n");
            }
            return Out;
        }

        FString ComposeDiagnosticReport(UWorld* World, const TCHAR* ReportKind, const FString& ExtraContext)
        {
            FString OsLabel, OsSubLabel;
            FPlatformMisc::GetOSVersions(OsLabel, OsSubLabel);
            const FString OsNumeric = FPlatformMisc::GetOSVersion();
            const FString CpuBrand = FPlatformMisc::GetCPUBrand();
            const FString GpuAdapter = ResolveGpuAdapterName();
            const FString Resolution = ResolveResolutionString(World);

            const FPlatformMemoryStats MemStats = FPlatformMemory::GetStats();
            constexpr double BytesToMB = 1.0 / (1024.0 * 1024.0);
            const double UsedPhysMB = static_cast<double>(MemStats.UsedPhysical) * BytesToMB;
            const double PeakPhysMB = static_cast<double>(MemStats.PeakUsedPhysical) * BytesToMB;
            const double AvailPhysMB = static_cast<double>(MemStats.AvailablePhysical) * BytesToMB;
            const double TotalPhysMB = static_cast<double>(MemStats.TotalPhysical) * BytesToMB;

            const FString TimestampIso = FDateTime::Now().ToIso8601();
            const FString EngineVer = FEngineVersion::Current().ToString();

            FString Report;
            Report.Reserve(32768);
            Report += TEXT("========================================================================\n");
            Report += FString::Printf(TEXT("%s\n"), BuildVersionString);
            Report += FString::Printf(TEXT("Diagnostic Type : %s\n"), ReportKind);
            Report += FString::Printf(TEXT("Generated At    : %s (Local)\n"), *TimestampIso);
            Report += FString::Printf(TEXT("Engine Version  : %s\n"), *EngineVer);
            Report += TEXT("========================================================================\n\n");

            Report += TEXT("[SYSTEM & HARDWARE]\n");
            Report += FString::Printf(TEXT("Platform        : %s\n"), ANSI_TO_TCHAR(FPlatformProperties::IniPlatformName()));
            Report += FString::Printf(TEXT("OS              : %s %s (%s)\n"), *OsLabel, *OsSubLabel, *OsNumeric);
            Report += FString::Printf(TEXT("CPU             : %s (%d cores / %d logical)\n"),
                *CpuBrand, FPlatformMisc::NumberOfCores(), FPlatformMisc::NumberOfCoresIncludingHyperthreads());
            Report += FString::Printf(TEXT("GPU Adapter     : %s\n"), *GpuAdapter);
            Report += FString::Printf(TEXT("Resolution      : %s\n\n"), *Resolution);

            Report += TEXT("[MEMORY STATS]\n");
            Report += FString::Printf(TEXT("UsedPhysical    : %.1f MB\n"), UsedPhysMB);
            Report += FString::Printf(TEXT("PeakUsedPhysical: %.1f MB\n"), PeakPhysMB);
            Report += FString::Printf(TEXT("AvailPhysical   : %.1f MB / %.1f MB Total\n\n"), AvailPhysMB, TotalPhysMB);

            Report += TEXT("[SESSION TELEMETRY]\n");
            if (!ExtraContext.IsEmpty())
            {
                Report += ExtraContext;
                if (!ExtraContext.EndsWith(TEXT("\n")))
                {
                    Report += TEXT("\n");
                }
            }
            else
            {
                Report += TEXT("(No active session context captured.)\n");
            }
            Report += TEXT("\n");

            Report += TEXT("[HOW TO SUBMIT A BUG REPORT / วิธีส่งรายงานบั๊ก]\n");
            Report += TEXT("EN:\n");
            Report += TEXT("  1. Attach this file (Saved/BugReports/FISHURFOOD_Report_*.txt) and VERSION.txt.\n");
            Report += TEXT("  2. Briefly describe what you were doing right before the issue happened (map, fish, action).\n");
            Report += TEXT("  3. Include a screenshot if available and submit via the GitHub Bug Report template.\n");
            Report += TEXT("TH:\n");
            Report += TEXT("  1. แนบไฟล์นี้ (Saved/BugReports/FISHURFOOD_Report_*.txt) และไฟล์ VERSION.txt (ถ้ามี)\n");
            Report += TEXT("  2. อธิบายสั้นๆ ว่ากำลังทำอะไรอยู่ก่อนเกิดปัญหา (แผนที่ สายพันธุ์ปลา การกระทำ)\n");
            Report += TEXT("  3. แนบภาพหน้าจอ (ถ้ามี) แล้วแจ้งผ่านแบบฟอร์ม Bug Report บน GitHub\n\n");

            Report += FString::Printf(TEXT("[RECENT GAME LOG TAIL (LAST %d LINES)]\n"), MaxLogTailLines);
            Report += ReadLogTail(MaxLogTailLines);
            return Report;
        }

        void DumpCrashSummary(const TCHAR* TriggerName)
        {
            if (GCrashDumpWritten.exchange(true))
            {
                return;
            }

            const FString ReportDir = GetBugReportsDir();
            IFileManager::Get().MakeDirectory(*ReportDir, true);

            FString SnapshotCopy;
            {
                FScopeLock Lock(&GSnapshotMutex);
                SnapshotCopy = GLastSessionSnapshot;
            }

            const FString TriggerLine = FString::Printf(TEXT("CrashTrigger    : %s\n%s"), TriggerName, *SnapshotCopy);
            const FString Report = ComposeDiagnosticReport(nullptr, TEXT("Automatic Crash Summary"), TriggerLine);
            const FString OutPath = BuildUniqueReportPath(ReportDir, TEXT("FISHURFOOD_Crash"));
            FFileHelper::SaveStringToFile(Report, *OutPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        }

        void HandleSystemErrorCallback()
        {
            DumpCrashSummary(TEXT("FCoreDelegates::OnHandleSystemError"));
        }

        void HandleShutdownAfterErrorCallback()
        {
            DumpCrashSummary(TEXT("FCoreDelegates::OnShutdownAfterError"));
        }
    }

    void InstallCrashHandler()
    {
        if (GCrashHandlerInstalled.exchange(true))
        {
            return;
        }
        FCoreDelegates::OnHandleSystemError.AddStatic(&HandleSystemErrorCallback);
        FCoreDelegates::OnShutdownAfterError.AddStatic(&HandleShutdownAfterErrorCallback);
    }

    void UpdateCrashSessionSnapshot(const FString& SessionContext)
    {
        FScopeLock Lock(&GSnapshotMutex);
        GLastSessionSnapshot = SessionContext;
    }

    void GetLiveMemoryStatsMB(double& OutUsedPhysicalMB, double& OutPeakUsedPhysicalMB)
    {
        const FPlatformMemoryStats MemStats = FPlatformMemory::GetStats();
        constexpr double BytesToMB = 1.0 / (1024.0 * 1024.0);
        OutUsedPhysicalMB = static_cast<double>(MemStats.UsedPhysical) * BytesToMB;
        OutPeakUsedPhysicalMB = static_cast<double>(MemStats.PeakUsedPhysical) * BytesToMB;
    }

    bool ExportDiagnosticBundle(UWorld* World, const FString& ExtraContext, FString& OutFilePath)
    {
        const FString ReportDir = GetBugReportsDir();
        if (!IFileManager::Get().MakeDirectory(*ReportDir, true))
        {
            OutFilePath.Reset();
            return false;
        }

        const FString FullPath = BuildUniqueReportPath(ReportDir, TEXT("FISHURFOOD_Report"));
        const FString Report = ComposeDiagnosticReport(World, TEXT("Player Bug Report & Diagnostic Bundle"), ExtraContext);
        if (!FFileHelper::SaveStringToFile(Report, *FullPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
        {
            OutFilePath.Reset();
            return false;
        }

        OutFilePath = FullPath;
        return true;
    }
}
