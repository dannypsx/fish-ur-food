#pragma once

#include "CoreMinimal.h"

class UWorld;

namespace NurseryDiagnostics
{
    inline constexpr const TCHAR* BuildVersionString = TEXT("FISH UR FOOD v1.0-rc1 · UE 5.8");

    /**
     * Safely binds FCoreDelegates::OnHandleSystemError and OnShutdownAfterError once
     * so unhandled errors auto-dump a UTF-8 crash summary to Saved/BugReports/FISHURFOOD_Crash_<timestamp>.txt.
     */
    void InstallCrashHandler();

    /**
     * Updates a lock-guarded plain-text snapshot of live session telemetry (map, species, mode,
     * stage, length, prestige, FPS, load time) so crash dumps never have to dereference UObjects.
     */
    void UpdateCrashSessionSnapshot(const FString& SessionContext);

    /** Returns live process physical RAM usage and peak physical RAM usage in MiB. */
    void GetLiveMemoryStatsMB(double& OutUsedPhysicalMB, double& OutPeakUsedPhysicalMB);

    /**
     * Writes a clean UTF-8 diagnostic bundle to Saved/BugReports/FISHURFOOD_Report_<YYYYMMDD_HHMMSS>.txt
     * containing version, platform/CPU/GPU/resolution, memory stats, session telemetry, recent log tail (~120 lines),
     * and bilingual EN/TH bug-submission steps.
     */
    bool ExportDiagnosticBundle(UWorld* World, const FString& ExtraContext, FString& OutFilePath);
}
