#include "NurseryPreviewMode.h"
#include "NurseryAudio.h"
#include "NurseryHUD.h"
#include "NurserySave.h"
#include "Kismet/GameplayStatics.h"

#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InputComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/SpringArmComponent.h"
#include "HAL/PlatformMisc.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"

namespace
{
    constexpr int32 BubblesPerVent = 8;
    constexpr TCHAR PreyTag[] = TEXT("NurseryPrey");
    constexpr TCHAR WaterPath[] = TEXT("/Game/Imported/Materials/M_NurseryWaterReef.M_NurseryWaterReef");
    constexpr TCHAR ClownfishPath[] = TEXT("/Game/Imported/Fish/amphiprion_ocellaris.amphiprion_ocellaris");
    constexpr TCHAR CoralHindPath[] = TEXT("/Game/Imported/Fish/cephalopholis_miniata.cephalopholis_miniata");
    constexpr TCHAR MorayMeshPath[] = TEXT("/Game/Imported/Fish/moray_eel.moray_eel");
    constexpr TCHAR WhaleSharkMeshPath[] = TEXT("/Game/Imported/Fish/whale_shark.whale_shark");
    constexpr TCHAR BarracudaMeshPath[] = TEXT("/Game/Imported/Fish/barracuda.barracuda");
    constexpr TCHAR ReefSharkMeshPath[] = TEXT("/Game/Imported/Fish/reef_shark.reef_shark");
    constexpr TCHAR CoralHindSkelPath[] = TEXT("/Game/Imported/Fish/Skeletal/cephalopholis_miniata_skeletal.cephalopholis_miniata_skeletal");
    constexpr TCHAR CoralHindAnimIdlePath[] = TEXT("/Game/Imported/Fish/Skeletal/cephalopholis_miniata_skeletal_Anim_Armature_Idle_Hover.cephalopholis_miniata_skeletal_Anim_Armature_Idle_Hover");
    constexpr TCHAR CoralHindAnimSlowPath[] = TEXT("/Game/Imported/Fish/Skeletal/cephalopholis_miniata_skeletal_Anim_Armature_Swim_Slow.cephalopholis_miniata_skeletal_Anim_Armature_Swim_Slow");
    constexpr TCHAR CoralHindAnimFastPath[] = TEXT("/Game/Imported/Fish/Skeletal/cephalopholis_miniata_skeletal_Anim_Armature_Swim_Fast.cephalopholis_miniata_skeletal_Anim_Armature_Swim_Fast");
    constexpr TCHAR CoralHindAnimTurnLPath[] = TEXT("/Game/Imported/Fish/Skeletal/cephalopholis_miniata_skeletal_Anim_Armature_Turn_L.cephalopholis_miniata_skeletal_Anim_Armature_Turn_L");
    constexpr TCHAR CoralHindAnimTurnRPath[] = TEXT("/Game/Imported/Fish/Skeletal/cephalopholis_miniata_skeletal_Anim_Armature_Turn_R.cephalopholis_miniata_skeletal_Anim_Armature_Turn_R");
    constexpr TCHAR CoralHindAnimBitePath[] = TEXT("/Game/Imported/Fish/Skeletal/cephalopholis_miniata_skeletal_Anim_Armature_Bite.cephalopholis_miniata_skeletal_Anim_Armature_Bite");
    constexpr TCHAR FleshMaterialPath[] = TEXT("/Game/Imported/Materials/M_NurseryFlesh.M_NurseryFlesh");

    const FVector SwimThroughShelterEnd(-908.0, 32.0, -445.0);
    const FVector SwimThroughOpenEnd(-744.0, 164.0, -445.0);
    constexpr double SwimThroughMouthWidth = 64.0;

    FVector GetRefBoneComponentPos(const FReferenceSkeleton& RefSkel, int32 BoneIdx)
    {
        if (BoneIdx == INDEX_NONE)
            return FVector::ZeroVector;
        const TArray<FTransform>& Poses = RefSkel.GetRefBonePose();
        FTransform Accum = Poses[BoneIdx];
        int32 Parent = RefSkel.GetParentIndex(BoneIdx);
        while (Parent != INDEX_NONE)
        {
            Accum = Accum * Poses[Parent];
            Parent = RefSkel.GetParentIndex(Parent);
        }
        return Accum.GetLocation();
    }

    FQuat ComputeSkeletalBaseRotation(const USkeletalMesh* SkelMesh)
    {
        if (!SkelMesh)
            return FQuat::Identity;
        const FReferenceSkeleton& RefSkel = SkelMesh->GetRefSkeleton();
        const int32 HeadIdx = RefSkel.FindBoneIndex(TEXT("Head"));
        const int32 TailIdx = RefSkel.FindBoneIndex(TEXT("Tail_03"));
        if (HeadIdx != INDEX_NONE && TailIdx != INDEX_NONE)
        {
            const FVector HeadPos = GetRefBoneComponentPos(RefSkel, HeadIdx);
            const FVector TailPos = GetRefBoneComponentPos(RefSkel, TailIdx);
            const FVector ForwardLocal = (HeadPos - TailPos).GetSafeNormal();
            FVector UpLocal = FVector::UpVector;
            const int32 DorsalIdx = RefSkel.FindBoneIndex(TEXT("Dorsal"));
            const int32 AnalIdx = RefSkel.FindBoneIndex(TEXT("Anal"));
            if (DorsalIdx != INDEX_NONE && AnalIdx != INDEX_NONE)
            {
                const FVector DorsalUp = (GetRefBoneComponentPos(RefSkel, DorsalIdx)
                    - GetRefBoneComponentPos(RefSkel, AnalIdx)).GetSafeNormal();
                if (!DorsalUp.IsNearlyZero())
                    UpLocal = DorsalUp;
            }
            if (!ForwardLocal.IsNearlyZero())
            {
                return FRotationMatrix::MakeFromXZ(ForwardLocal, UpLocal).ToQuat().Inverse();
            }
        }
        const FVector Ext = SkelMesh->GetImportedBounds().BoxExtent;
        return FRotator(0.f, Ext.Y > Ext.X ? -90.f : 0.f, 0.f).Quaternion();
    }
    constexpr TCHAR BeaconMaterialPath[] = TEXT("/Game/Imported/Materials/M_NurseryBeacon.M_NurseryBeacon");
    constexpr TCHAR DenBeaconMaterialPath[] = TEXT("/Game/Imported/Materials/M_NurseryDenBeacon.M_NurseryDenBeacon");
    constexpr TCHAR PlanktonMaterialPath[] = TEXT("/Game/Imported/Materials/M_NurseryPlankton.M_NurseryPlankton");
    constexpr TCHAR EggMaterialPath[] = TEXT("/Game/Imported/Materials/M_NurseryEgg.M_NurseryEgg");

    double Seabed(double Forward, double Across)
    {
        const double Z = Forward * .01;
        const double X = Across * .01;
        const double Drop = FMath::Clamp((Z - 4) / 26, 0., 1.);
        return 100 * (-7 + 1.4 * FMath::Sin(.135 * X) + 1.2 * FMath::Cos(.17 * Z)
            - 5 * Drop * Drop * (3 - 2 * Drop));
    }

    UStaticMesh* FindMesh(const TCHAR* Path, const TCHAR* Fallback = TEXT("/Engine/BasicShapes/Cube.Cube"))
    {
        if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, Path))
            return Mesh;
        return LoadObject<UStaticMesh>(nullptr, Fallback);
    }

    FVector MeshSize(const UStaticMesh* Mesh)
    {
        return Mesh->GetBounds().BoxExtent * 2;
    }

    double ScaleToLength(const UStaticMesh* Mesh, double Length)
    {
        const FVector Size = MeshSize(Mesh);
        return Length / FMath::Max(.01, FMath::Max(Size.X, Size.Y));
    }

    FVector ScaleToSize(const UStaticMesh* Mesh, const FVector& Size)
    {
        const FVector Bounds = MeshSize(Mesh);
        return FVector(Size.X / FMath::Max(.01, Bounds.X),
                       Size.Y / FMath::Max(.01, Bounds.Y),
                       Size.Z / FMath::Max(.01, Bounds.Z));
    }

    double FishYaw(const UStaticMesh* Mesh)
    {
        const FVector Size = MeshSize(Mesh);
        return Size.Y > Size.X ? -90 : 180;
    }

    // Properly compose world/local swim orientation (Pitch, Yaw, Roll) ON TOP of the mesh's +Y->+X yaw correction
    // so Pitch always tilts the nose up/down and Roll always banks left/right (never swapped by -90 deg Yaw!).
    FQuat FishWorldQuat(const FRotator& SwimOrientation, float MeshYaw)
    {
        return SwimOrientation.Quaternion() * FRotator(0.f, MeshYaw, 0.f).Quaternion();
    }

    AStaticMeshActor* PlaceMesh(UWorld* World, UStaticMesh* Mesh, const FVector& Location,
        const FVector& Scale, const FRotator& Rotation = FRotator::ZeroRotator, bool bSolid = true)
    {
        FActorSpawnParameters Spawn;
        Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        AStaticMeshActor* Actor = World->SpawnActor<AStaticMeshActor>(Location, Rotation, Spawn);
        UStaticMeshComponent* Component = Actor->GetStaticMeshComponent();
        Component->SetMobility(EComponentMobility::Movable);
        Component->SetStaticMesh(Mesh);
        Actor->SetActorScale3D(Scale);
        Component->SetCollisionProfileName(bSolid ? TEXT("BlockAll") : TEXT("NoCollision"));
        if (bSolid)
        {
            Component->SetCollisionObjectType(ECC_WorldStatic);
            Component->RecreatePhysicsState();
        }
        return Actor;
    }

    void ApplyMaterial(AStaticMeshActor* Actor, const TCHAR* Path)
    {
        if (!Actor || !Path)
            return;
        if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, Path))
        {
            UStaticMeshComponent* MeshComp = Actor->GetStaticMeshComponent();
            const int32 NumMats = FMath::Max(1, MeshComp->GetNumMaterials());
            for (int32 Slot = 0; Slot < NumMats; ++Slot)
                MeshComp->SetMaterial(Slot, Material);
        }
    }

    void ApplyMaterialToComponent(UStaticMeshComponent* MeshComp, const TCHAR* Path)
    {
        if (!MeshComp || !Path)
            return;
        if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, Path))
        {
            const int32 NumMats = FMath::Max(1, MeshComp->GetNumMaterials());
            for (int32 Slot = 0; Slot < NumMats; ++Slot)
                MeshComp->SetMaterial(Slot, Material);
        }
    }

    void BuildSeabed(UWorld* World)
    {
        AActor* Ground = World->SpawnActor<AActor>();
        auto* Surface = NewObject<UProceduralMeshComponent>(Ground);
        Ground->SetRootComponent(Surface);
        Surface->RegisterComponent();
        Surface->SetCollisionProfileName(TEXT("BlockAll"));
        Surface->SetCollisionObjectType(ECC_WorldStatic);
        constexpr int32 Side = 113;
        constexpr double Step = 76.;
        TArray<FVector> Vertices, Normals;
        TArray<int32> Indices;
        TArray<FVector2D> UV;
        Vertices.Reserve(Side * Side);
        Normals.Reserve(Side * Side);
        UV.Reserve(Side * Side);
        Indices.Reserve((Side - 1) * (Side - 1) * 6);
        for (int32 Row = 0; Row < Side; ++Row)
        for (int32 Column = 0; Column < Side; ++Column)
        {
            const double X = (Column - (Side - 1) / 2) * Step;
            const double Y = (Row - (Side - 1) / 2) * Step;
            Vertices.Emplace(X, Y, Seabed(X, Y));
            Normals.Add(FVector(Seabed(X - 10, Y) - Seabed(X + 10, Y), Seabed(X, Y - 10) - Seabed(X, Y + 10), 20).GetSafeNormal());
            UV.Emplace(Column / double(Side - 1), Row / double(Side - 1));
            if (Row > 0 && Column > 0)
            {
                const int32 End = Row * Side + Column;
                Indices.Append({End - Side - 1, End - 1, End, End - Side - 1, End, End - Side});
            }
        }
        Surface->CreateMeshSection_LinearColor(0, Vertices, Indices, Normals, UV, TArray<FLinearColor>(),
            TArray<FProcMeshTangent>(), true);
        Surface->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Game/Imported/Materials/M_NurseryReefSand.M_NurseryReefSand")));
    }
}

// ============================================================================
// ANurserySwimmer (Playable Coral hind)
// ============================================================================

ANurserySwimmer::ANurserySwimmer()
{
    PrimaryActorTick.bCanEverTick = true;
    Body = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Collision"));
    Body->InitCapsuleSize(30, 42);
    Body->SetCollisionProfileName(TEXT("Pawn"));
    SetRootComponent(Body);

    Fish = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Fish"));
    Fish->SetupAttachment(Body);
    Fish->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    SkeletalFish = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("SkeletalFish"));
    SkeletalFish->SetupAttachment(Body);
    SkeletalFish->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SkeletalFish->SetVisibility(false);
    SkeletalFish->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

    Boom = CreateDefaultSubobject<USpringArmComponent>(TEXT("ChaseArm"));
    Boom->SetupAttachment(Body);
    Boom->TargetArmLength = 270;
    Boom->SocketOffset = FVector(0, 44, 38);
    Boom->bUsePawnControlRotation = true;
    Boom->bDoCollisionTest = true;
    Boom->bEnableCameraLag = true;
    Boom->CameraLagSpeed = 12.f;

    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("DiveCamera"));
    Camera->SetupAttachment(Boom, USpringArmComponent::SocketName);
    Camera->FieldOfView = 76;
    Camera->PostProcessSettings.bOverride_ColorGain = true;
    Camera->PostProcessSettings.bOverride_VignetteIntensity = true;
    Camera->PostProcessSettings.bOverride_BloomIntensity = true;
    Camera->PostProcessSettings.bOverride_ColorContrast = true;
    Camera->PostProcessSettings.bOverride_ColorGainShadows = true;
    Camera->PostProcessSettings.bOverride_ColorGainHighlights = true;
    Camera->PostProcessSettings.bOverride_BloomThreshold = true;
    Camera->PostProcessSettings.bOverride_AutoExposureBias = true;
    Camera->PostProcessSettings.BloomThreshold = 1.0f;

    ShowcaseLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("TitleRimLight"));
    ShowcaseLight->SetupAttachment(Body);
    ShowcaseLight->SetMobility(EComponentMobility::Movable);
    ShowcaseLight->SetIntensityUnits(ELightUnits::Lumens);
    ShowcaseLight->SetLightColor(FLinearColor(.60f, .82f, 1.f));
    ShowcaseLight->SetIntensity(52.f);
    ShowcaseLight->SetAttenuationRadius(235.f);
    ShowcaseLight->SetCastShadows(false);
    ShowcaseLight->SetVolumetricScatteringIntensity(0.f);
    ShowcaseLight->SetVisibility(false);
}

void ANurserySwimmer::BeginPlay()
{
    Super::BeginPlay();
    if (const ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()))
    {
        Species = Mode->GetActiveSpecies();
        UpdateShowcase(1.f, Mode->GetSessionState() == ENurserySessionState::Title);
    }
    ApplySpeciesAppearance();
    CurrentScale = NurseryRules::StageScale(1, Species);
    ApplyGrowthScale();
    UpdateUnderwaterGrade();
}

void ANurserySwimmer::ApplySpeciesAppearance()
{
    const ENurserySpecies Kind = IsClownfish() ? ENurserySpecies::Clownfish
        : (IsMoray() ? ENurserySpecies::Moray : ENurserySpecies::CoralHind);
    const FSpeciesProfile& Profile = NurseryRules::GetProfile(Kind);
    const TCHAR* MeshPath = IsClownfish() ? ClownfishPath : (IsMoray() ? MorayMeshPath : CoralHindPath);
    UStaticMesh* Imported = LoadObject<UStaticMesh>(nullptr, MeshPath);
    if (!Imported)
        Imported = LoadObject<UStaticMesh>(nullptr, ClownfishPath);
    Fish->SetStaticMesh(Imported ? Imported : FindMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere")));
    // Stage-1 playable Moray starts at 150cm and grows up to 285cm Giant Moray Leviathan!
    const float BaseLen = IsMoray() ? 150.f : Profile.BodyLengthCm;
    BaseMeshScale = Imported ? static_cast<float>(ScaleToLength(Imported, BaseLen)) : 0.76f;
    BaseMeshYaw = Imported ? static_cast<float>(FishYaw(Imported)) : 0.f;
    Fish->SetRelativeRotation(FishWorldQuat(FRotator::ZeroRotator, BaseMeshYaw));

    if (Profile.MaterialPath)
    {
        ApplyMaterialToComponent(Fish, Profile.MaterialPath);
    }
    else if (Imported)
    {
        // Restore original imported PBR creature materials (skin, fins, pectoral, eye, teeth).
        const int32 NumMats = Imported->GetStaticMaterials().Num();
        for (int32 Slot = 0; Slot < NumMats; ++Slot)
            Fish->SetMaterial(Slot, Imported->GetMaterial(Slot));
    }

    // Use the 17-bone rigged skeletal Coral Hind + 6 real animation clips when playing Coral Hind!
    bUsingSkeletalMesh = false;
    ActiveSkelAnim = nullptr;
    if (Species == EPlayerSpecies::CoralHind)
    {
        if (USkeletalMesh* SkelMesh = LoadObject<USkeletalMesh>(nullptr, CoralHindSkelPath))
        {
            bUsingSkeletalMesh = true;
            SkeletalFish->SetSkeletalMesh(SkelMesh);
            const FVector BoundsSize = SkelMesh->GetImportedBounds().BoxExtent * 2.0;
            const double LongestHoriz = FMath::Max(BoundsSize.X, BoundsSize.Y);
            SkelMeshScale = LongestHoriz > 0.001 ? static_cast<float>(Profile.BodyLengthCm / LongestHoriz) : 1.f;
            SkelBaseRot = ComputeSkeletalBaseRotation(SkelMesh);
            SkeletalFish->SetRelativeRotation(SkelBaseRot);

            AnimIdleHover = LoadObject<UAnimSequence>(nullptr, CoralHindAnimIdlePath);
            AnimSwimSlow = LoadObject<UAnimSequence>(nullptr, CoralHindAnimSlowPath);
            AnimSwimFast = LoadObject<UAnimSequence>(nullptr, CoralHindAnimFastPath);
            AnimTurnL = LoadObject<UAnimSequence>(nullptr, CoralHindAnimTurnLPath);
            AnimTurnR = LoadObject<UAnimSequence>(nullptr, CoralHindAnimTurnRPath);
            AnimBite = LoadObject<UAnimSequence>(nullptr, CoralHindAnimBitePath);
            UpdateSkeletalAnimation(true, 0.f, false);
        }
    }
    SkeletalFish->SetVisibility(bUsingSkeletalMesh);
    Fish->SetVisibility(!bUsingSkeletalMesh);
}

void ANurserySwimmer::ApplyGrowthScale()
{
    const float Ratio = CurrentScale / NurseryRules::StageScale(1, Species);
    Fish->SetRelativeScale3D(FVector(BaseMeshScale * Ratio));
    if (SkeletalFish)
        SkeletalFish->SetRelativeScale3D(FVector(SkelMeshScale * Ratio));
    // Scale collision capsule with biological growth so stage-1 clownfish (radius ~25.6cm)
    // slips through the 64cm anemone shelter swim-through while coral hinds (>=32.6cm) cannot.
    const float CapsuleRadius = FMath::Clamp(32.f * CurrentScale, 20.f, 75.f);
    Body->SetCapsuleSize(CapsuleRadius, CapsuleRadius * 1.25f, true);
}

void ANurserySwimmer::UpdateSkeletalAnimation(bool bTitle, float SpeedFrac, bool bFastSwim)
{
    if (!bUsingSkeletalMesh || !SkeletalFish)
        return;

    UAnimSequence* Desired = AnimSwimSlow.Get();
    bool bLoop = true;
    float PlayRate = 1.f;

    if (BiteElapsed >= 0.f && AnimBite)
    {
        Desired = AnimBite.Get();
        bLoop = false;
        PlayRate = 1.25f;
    }
    else if ((bTitle || SpeedFrac < 0.14f) && AnimIdleHover)
    {
        Desired = AnimIdleHover.Get();
        bLoop = true;
        PlayRate = 1.0f;
    }
    else if ((bFastSwim || HasAmbushLunge() || SpeedFrac > 0.70f) && AnimSwimFast)
    {
        Desired = AnimSwimFast.Get();
        bLoop = true;
        PlayRate = FMath::Lerp(0.85f, 1.35f, SpeedFrac);
    }
    else if (FMath::Abs(TurnBend) > 0.45f && AnimTurnL && AnimTurnR)
    {
        Desired = TurnBend > 0.f ? AnimTurnR.Get() : AnimTurnL.Get();
        bLoop = true;
        PlayRate = 1.0f;
    }
    else if (AnimSwimSlow)
    {
        Desired = AnimSwimSlow.Get();
        bLoop = true;
        PlayRate = FMath::Lerp(0.75f, 1.35f, SpeedFrac);
    }

    if (Desired && (Desired != ActiveSkelAnim.Get() || (Desired == AnimBite.Get() && BiteElapsed < 0.035f)))
    {
        SkeletalFish->PlayAnimation(Desired, bLoop);
        ActiveSkelAnim = Desired;
    }
    SkeletalFish->SetPlayRate(PlayRate);
}

void ANurserySwimmer::AdvanceSwimPhase(float DeltaSeconds, float Rate)
{
    SwimPhase = FMath::Fmod(SwimPhase + DeltaSeconds * Rate, UE_TWO_PI);
    Fish->SetScalarParameterValueOnMaterials(TEXT("SwimPhase"), SwimPhase);
}

void ANurserySwimmer::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis(TEXT("Swim"), this, &ANurserySwimmer::Swim);
    Input->BindAxis(TEXT("Strafe"), this, &ANurserySwimmer::Strafe);
    Input->BindAxis(TEXT("Turn"), this, &ANurserySwimmer::Turn);
    Input->BindAxis(TEXT("LookUp"), this, &ANurserySwimmer::LookUp);
    Input->BindAxis(TEXT("ZoomCamera"), this, &ANurserySwimmer::ZoomCamera);
    Input->BindAction(TEXT("Bite"), IE_Pressed, this, &ANurserySwimmer::Bite);
    Input->BindAction(TEXT("Bite"), IE_Released, this, &ANurserySwimmer::ReleaseBite);
    Input->BindAction(TEXT("Swallow"), IE_Pressed, this, &ANurserySwimmer::Swallow);
    Input->BindAction(TEXT("Sprint"), IE_Pressed, this, &ANurserySwimmer::StartSprint);
    Input->BindAction(TEXT("Sprint"), IE_Released, this, &ANurserySwimmer::StopSprint);
    Input->BindAction(TEXT("TendNest"), IE_Pressed, this, &ANurserySwimmer::TendNest);
    Input->BindKey(EKeys::Tab, IE_Pressed, this, &ANurserySwimmer::SwitchSpecies);
    Input->BindKey(EKeys::E, IE_Pressed, this, &ANurserySwimmer::UseSpeciesAbility);
    Input->BindKey(EKeys::Gamepad_FaceButton_Top, IE_Pressed, this, &ANurserySwimmer::HandleGamepadTop);
    Input->BindAction(TEXT("CycleMode"), IE_Pressed, this, &ANurserySwimmer::CycleMode);
    Input->BindKey(EKeys::G, IE_Pressed, this, &ANurserySwimmer::CycleMap);
    Input->BindKey(EKeys::L, IE_Pressed, this, &ANurserySwimmer::ToggleLanguage);
    Input->BindAction(TEXT("ToggleHelp"), IE_Pressed, this, &ANurserySwimmer::ToggleHelp);
    Input->BindAction(TEXT("TogglePerf"), IE_Pressed, this, &ANurserySwimmer::TogglePerf);
    Input->BindAction(TEXT("ConfirmDive"), IE_Pressed, this, &ANurserySwimmer::ConfirmDive);
    Input->BindAction(TEXT("TogglePause"), IE_Pressed, this, &ANurserySwimmer::TogglePause);
    Input->BindAction(TEXT("BackToTitle"), IE_Pressed, this, &ANurserySwimmer::BackToTitle);
    Input->BindAction(TEXT("Restart"), IE_Pressed, this, &ANurserySwimmer::RequestRestart);
}

void ANurserySwimmer::Swim(float Value) { SwimInput.X = Value; }
void ANurserySwimmer::Strafe(float Value) { SwimInput.Y = Value; }
void ANurserySwimmer::Turn(float Value)
{
    if (const ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()); Mode && !Mode->IsPlaying())
        return;
    AddControllerYawInput(Value * .7f);
    if (!FMath::IsNearlyZero(Value))
        TurnBend = FMath::Clamp(TurnBend + Value * 0.22f, -1.f, 1.f);
}
void ANurserySwimmer::LookUp(float Value)
{
    if (const ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()); Mode && !Mode->IsPlaying())
        return;
    AddControllerPitchInput(Value * .7f);
}
void ANurserySwimmer::ZoomCamera(float Value)
{
    if (FMath::IsNearlyZero(Value))
        return;
    DesiredArmLength = FMath::Clamp(DesiredArmLength - Value * 28.f, 175.f, 520.f);
}
void ANurserySwimmer::StartSprint() { bSprinting = true; }
void ANurserySwimmer::StopSprint() { bSprinting = false; }
void ANurserySwimmer::Bite()
{
    if (ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()))
    {
        if (Mode->GetSessionState() == ENurserySessionState::Title)
        {
            Mode->StartDive(this);
            return;
        }
        if (!Mode->IsPlaying())
            return;
    }
    bHoldingBite = true;
    ExecuteBite();
}
void ANurserySwimmer::ReleaseBite()
{
    bHoldingBite = false;
    if (ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()))
        Mode->ReleaseHeldPrey(this);
}
void ANurserySwimmer::Swallow()
{
    if (const ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()); Mode && !Mode->IsPlaying())
        return;
    ExecuteSwallow();
}

void ANurserySwimmer::TendNest()
{
    if (ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()))
        if (Mode->IsPlaying())
            Mode->TryTendNest(this);
}

void ANurserySwimmer::SwitchSpecies()
{
    if (ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()))
    {
        const EPlayerSpecies Next = Species == EPlayerSpecies::CoralHind ? EPlayerSpecies::Clownfish
            : (Species == EPlayerSpecies::Clownfish ? EPlayerSpecies::MorayEel : EPlayerSpecies::CoralHind);
        Mode->SwitchPlayerSpecies(this, Next);
    }
}

void ANurserySwimmer::CycleMode()
{
    if (ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()))
    {
        const ENurseryDiveMode Current = Mode->GetDiveMode();
        const ENurseryDiveMode Next = Current == ENurseryDiveMode::Nursery ? ENurseryDiveMode::FreeSwim
            : Current == ENurseryDiveMode::FreeSwim ? ENurseryDiveMode::Timed : ENurseryDiveMode::Nursery;
        Mode->SetDiveMode(this, Next);
    }
}

void ANurserySwimmer::CycleMap()
{
    if (ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()))
    {
        const ENurseryMap Next = Mode->GetActiveMap() == ENurseryMap::AndamanLagoon
            ? ENurseryMap::AbyssalDropOff : ENurseryMap::AndamanLagoon;
        Mode->SetActiveMap(this, Next);
    }
}

void ANurserySwimmer::ToggleLanguage()
{
    if (ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()))
        Mode->ToggleLanguage();
}

void ANurserySwimmer::ToggleHelp()
{
    if (ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()))
        Mode->ToggleHelpOverlay();
}

void ANurserySwimmer::TogglePerf()
{
    if (ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()))
        Mode->TogglePerfOverlay();
}

void ANurserySwimmer::ConfirmDive()
{
    if (ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()))
    {
        if (Mode->GetSessionState() == ENurserySessionState::Title)
            Mode->StartDive(this);
        else if (Mode->GetSessionState() == ENurserySessionState::Paused)
            Mode->TogglePauseState();
    }
}

void ANurserySwimmer::TogglePause()
{
    if (ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()))
        Mode->TogglePauseState();
}

void ANurserySwimmer::BackToTitle()
{
    if (ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()))
        if (Mode->GetSessionState() != ENurserySessionState::Title)
            Mode->ReturnToTitle(this);
}

void ANurserySwimmer::RequestRestart()
{
    if (ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()))
        Mode->RestartRound(this);
}

FVector ANurserySwimmer::GetAimDirection() const
{
    return GetController() ? GetControlRotation().Vector() : GetActorForwardVector();
}

FVector ANurserySwimmer::GetMouthLocation() const
{
    const FVector Aim = GetAimDirection();
    return GetActorLocation() + Aim * (46.f * (CurrentScale / NurseryRules::StageScale(1, Species)));
}

bool ANurserySwimmer::CanStoreNutrition(float Amount) const
{
    return Amount > 0.f && Gut + Amount <= NurseryRules::StomachCapacity + KINDA_SMALL_NUMBER;
}

bool ANurserySwimmer::AddToGut(float Amount)
{
    if (!CanStoreNutrition(Amount))
        return false;
    Gut = FMath::Min(NurseryRules::StomachCapacity, Gut + Amount);
    return true;
}

void ANurserySwimmer::AdvanceDigestion(float DeltaSeconds, bool bSprintPenalty)
{
    if (DeltaSeconds <= 0.f || Gut <= 0.f)
        return;

    const float BaseRate = IsClownfish() ? NurseryRules::ClownfishDigestionPerSecond : NurseryRules::DigestionPerSecond;
    const float Rate = BaseRate * (bSprintPenalty ? 0.5f : 1.0f);
    const float Amount = FMath::Min(Gut, DeltaSeconds * Rate);
    Gut -= Amount;
    Digested += Amount;
    Health = FMath::Min(MaxHealth, Health + Amount * 11.f);

    CurrentScale = NurseryRules::ScaleAtNutrition(Digested, Species);
    ApplyGrowthScale();

    const ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode());
    const bool bFreeOrTimed = Mode && Mode->GetDiveMode() != ENurseryDiveMode::Nursery;
    const int32 MaxDigestionStage = bFreeOrTimed ? 4 : (IsClownfish() ? 2 : 3);
    while (Stage < MaxDigestionStage && Digested >= NurseryRules::StageNutritionThreshold(Stage + 1, Species) - KINDA_SMALL_NUMBER)
    {
        ++Stage;
        GrowthBannerTime = 3.2f;
        NurseryAudio::PlayGrowth(GetWorld());
    }
}

void ANurserySwimmer::PromoteToStage(int32 NewStage)
{
    Stage = FMath::Max(Stage, NewStage);
    if (Stage >= 4)
        Digested = FMath::Max(Digested, NurseryRules::StageNutritionThreshold(4, Species));
    CurrentScale = NurseryRules::StageScale(Stage, Species);
    ApplyGrowthScale();
    GrowthBannerTime = 4.0f;
    NurseryAudio::PlayGrowth(GetWorld());
}

void ANurserySwimmer::ApplyPredatorDamage(float Amount)
{
    Health = FMath::Max(0.f, Health - Amount);
    OuchTime = 0.48f;
    NurseryAudio::PlayBiteHit(GetWorld());
    if (Health <= 0.f)
    {
        if (ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()))
        {
            Mode->ReleaseHeldPrey(this);
            ResetToStart(Mode->GetStartLocationFor(Species), Species);
        }
    }
}

void ANurserySwimmer::ResetToStart(const FVector& StartLocation, EPlayerSpecies NewSpecies)
{
    Species = NewSpecies;
    SetActorLocation(StartLocation, false, nullptr, ETeleportType::TeleportPhysics);
    MaxHealth = NurseryRules::MaxHealthForSpecies(Species);
    Health = MaxHealth;
    Stamina = 100.f;
    bCreviceAmbush = false;
    BiomassScore = 0;
    AbilityTime = 0.f;
    AbilityCooldownRemaining = 0.f;
    SuctionTimer = 0.f;
    bActiveSprint = false;
    bSprintExhausted = false;
    Gut = 0.f;
    Digested = 0.f;
    Stage = 1;
    Kills = 0;
    SwimPace = 0.f;
    BiteElapsed = -1.f;
    BiteRecovery = 0.f;
    BiteOpening = 0.f;
    bBiteResolved = false;
    BitePunch = 0.f;
    GrowthBannerTime = 0.f;
    ApplySpeciesAppearance();
    CurrentScale = NurseryRules::StageScale(1, Species);
    ApplyGrowthScale();
    Fish->SetScalarParameterValueOnMaterials(TEXT("JawOpen"), 0.f);
    SwimPhase = 0.f;
    AdvanceSwimPhase(0.f, 0.f);
}

void ANurserySwimmer::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const double Now = GetWorld()->GetTimeSeconds();
    if (const ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()))
    {
        const bool bTitle = Mode->GetSessionState() == ENurserySessionState::Title;
        UpdateShowcase(DeltaSeconds, bTitle);
        if (bTitle)
        {
            const FVector BobPos(0.0, 0.0, 4.5 * FMath::Sin(Now * 0.65));
            const FRotator BobRot(-3.f, 4.f * FMath::Sin(Now * 0.37), 2.f * FMath::Sin(Now * 0.65));
            Fish->SetRelativeLocation(BobPos);
            Fish->SetRelativeRotation(FishWorldQuat(BobRot, BaseMeshYaw));
            Fish->SetScalarParameterValueOnMaterials(TEXT("JawOpen"), 0.f);
            Fish->SetScalarParameterValueOnMaterials(TEXT("TurnBend"), 0.f);
            Fish->SetScalarParameterValueOnMaterials(TEXT("SwimAmp"), 0.45f);
            AdvanceSwimPhase(DeltaSeconds, 4.2f);
            if (bUsingSkeletalMesh && SkeletalFish)
            {
                SkeletalFish->SetRelativeLocation(BobPos);
                SkeletalFish->SetRelativeRotation(BobRot.Quaternion() * SkelBaseRot);
                UpdateSkeletalAnimation(true, 0.f, false);
            }
            UpdateUnderwaterGrade();
            return;
        }
        if (Mode->GetSessionState() == ENurserySessionState::Paused)
            return;
    }
    constexpr float SprintDrainPerSecond = 20.f;
    constexpr float StaminaRecoveryPerSecond = 25.f;
    constexpr float SprintResumeStamina = 20.f;
    BiteRecovery = FMath::Max(0.f, BiteRecovery - DeltaSeconds);
    const bool bInBite = BiteElapsed >= 0.f || BiteRecovery > 0.f;

    // After depletion, refill enough for a usable burst before allowing sprint again.
    if (Stamina <= 0.f)
        bSprintExhausted = true;
    else if (Stamina >= SprintResumeStamina)
        bSprintExhausted = false;

    bActiveSprint = bSprinting && SwimInput.X > 0.f && !bSprintExhausted;
    const FVector NowPos = GetActorLocation();
    bCreviceAmbush = IsMoray() && NowPos.Z <= Seabed(NowPos.X, NowPos.Y) + 145.0;
    const float RecoveryMult = bCreviceAmbush ? 2.0f : 1.0f;
    const float StaminaRate = bActiveSprint ? -SprintDrainPerSecond : (bInBite ? 0.f : StaminaRecoveryPerSecond * RecoveryMult);
    Stamina = FMath::Clamp(Stamina + StaminaRate * DeltaSeconds, 0.f, 100.f);
    BitePunch = FMath::Max(0.f, BitePunch - DeltaSeconds * 5.f);
    OuchTime = FMath::Max(0.f, OuchTime - DeltaSeconds);
    GrowthBannerTime = FMath::Max(0.f, GrowthBannerTime - DeltaSeconds);
    Camera->FieldOfView = 76.f - BitePunch * 3.4f + (HasCoilStrike() ? 5.5f : 0.f);

    // Advance Unity-matching BiteResolver cycle (Windup 0.14s, Contact 0.14..0.25s, Finish 0.49s, Recovery 0.32s).
    float LungeSpeed = 0.f;
    if (BiteElapsed >= 0.f)
    {
        constexpr float Windup = 0.14f;
        const float ContactEnd = (HasAmbushLunge() || HasCoilStrike()) ? 0.39f : 0.25f;
        constexpr float Finish = 0.49f;
        constexpr float RecoveryDuration = 0.32f;

        const float PrevTime = BiteElapsed;
        BiteElapsed += DeltaSeconds;
        LungeSpeed = FMath::Clamp(1.f - FMath::Abs(BiteElapsed - 0.17f) / 0.10f, 0.f, 1.f) * 240.f;

        if (!bBiteResolved && BiteElapsed >= Windup && PrevTime <= ContactEnd)
        {
            if (ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()))
            {
                if (Mode->ResolvePlayerBite(this, GetMouthLocation(), GetAimDirection()))
                {
                    bBiteResolved = true;
                    TriggerBitePunch();
                    NurseryAudio::PlayBiteHit(GetWorld());
                }
            }
        }
        if (!bBiteResolved && BiteElapsed >= ContactEnd)
        {
            bBiteResolved = true;
            NurseryAudio::PlayBiteMiss(GetWorld());
        }

        BiteOpening = BiteElapsed < Windup
            ? FMath::SmoothStep(0.f, 1.f, BiteElapsed / Windup)
            : 1.f - FMath::SmoothStep(0.f, 1.f, (BiteElapsed - Windup) / 0.095f);

        if (BiteElapsed >= Finish)
        {
            BiteElapsed = -1.f;
            BiteOpening = 0.f;
            BiteRecovery = RecoveryDuration;
        }
    }
    else
    {
        BiteOpening = 0.f;
    }

    const FRotator Aim = GetController() ? GetControlRotation() : GetActorRotation();

    // Real fish movement: A/D steers/turns left & right (no sideways FPS crab-strafing!).
    if (!FMath::IsNearlyZero(SwimInput.Y))
    {
        AddControllerYawInput(SwimInput.Y * 1.45f * DeltaSeconds * 60.f * 0.025f);
        TurnBend = FMath::Clamp(TurnBend + SwimInput.Y * 3.8f * DeltaSeconds, -1.f, 1.f);
    }

    // Smoothly turn the fish's 3D body toward camera aim (snappy & fluid like Unity PlayerController).
    const FRotator TargetBodyRot(0.f, Aim.Yaw, 0.f);
    const FRotator CurrentBodyRot = GetActorRotation();
    const float YawDelta = FRotator::NormalizeAxis(TargetBodyRot.Yaw - CurrentBodyRot.Yaw);
    const FRotator SmoothedBodyRot = FMath::RInterpTo(CurrentBodyRot, TargetBodyRot, DeltaSeconds, 10.5f);
    SetActorRotation(SmoothedBodyRot);

    // Drive body curve (TurnBend) and true lateral bank (Roll) from actual yaw turn difference!
    const float TargetBend = FMath::Clamp(YawDelta / 26.f, -1.f, 1.f);
    TurnBend = FMath::FInterpTo(TurnBend, TargetBend, DeltaSeconds, 9.f);

    // Thrust strictly along the fish's nose direction (forward W / gentle back-paddle S).
    const float ClampedPitch = FMath::Clamp(FRotator::NormalizeAxis(Aim.Pitch), -58.f, 58.f);
    const FVector SwimForward = FRotator(ClampedPitch, SmoothedBodyRot.Yaw, 0.f).Vector();
    const float TargetPace = SwimInput.X > 0.f
        ? SwimInput.X * (bActiveSprint ? 700.f : 370.f)
        : SwimInput.X * 150.f;
    SwimPace = FMath::FInterpConstantTo(SwimPace, TargetPace, DeltaSeconds, 800.f);
    const FVector AbilityMove = AdvanceAbility(DeltaSeconds);
    const FVector Velocity = SwimForward * (SwimPace + LungeSpeed);

    FVector Move = Velocity * DeltaSeconds + AbilityMove;
    const FVector Position = GetActorLocation();
    Move.X = FMath::Clamp(Position.X + Move.X, -3900., 3900.) - Position.X;
    Move.Y = FMath::Clamp(Position.Y + Move.Y, -3900., 3900.) - Position.Y;
    Move.Z = FMath::Clamp(Position.Z + Move.Z, Seabed(Position.X + Move.X, Position.Y + Move.Y) + 60., -55.) - Position.Z;
    AddActorWorldOffset(Move, true);

    // Properly composed quaternion: Pitch ALWAYS tilts nose up/down, Roll ALWAYS banks left/right!
    SuctionTimer = FMath::Max(0.f, SuctionTimer - DeltaSeconds);
    const float ScaleRatio = CurrentScale / NurseryRules::StageScale(1, Species);
    Boom->TargetArmLength = FMath::FInterpTo(Boom->TargetArmLength, DesiredArmLength * FMath::Lerp(1.f, ScaleRatio, 0.55f), DeltaSeconds, 8.f);

    const float SpeedFrac = FMath::Clamp(FMath::Abs(SwimPace) / 700.f, 0.f, 1.f);
    VisualPitch = FMath::FInterpTo(VisualPitch, ClampedPitch, DeltaSeconds, 11.f);
    const float TargetRoll = TurnBend * 18.f;
    VisualRoll = FMath::FInterpTo(VisualRoll, TargetRoll, DeltaSeconds, 9.f);
    Fish->SetRelativeLocation(FVector::ZeroVector);
    Fish->SetRelativeRotation(FishWorldQuat(FRotator(VisualPitch, 0.f, VisualRoll), BaseMeshYaw));
    if (bUsingSkeletalMesh && SkeletalFish)
    {
        SkeletalFish->SetRelativeLocation(FVector::ZeroVector);
        SkeletalFish->SetRelativeRotation(FRotator(VisualPitch, 0.f, VisualRoll).Quaternion() * SkelBaseRot);
        UpdateSkeletalAnimation(false, SpeedFrac, bActiveSprint);
    }

    const ANurseryPreviewMode* ModeForJaw = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode());
    const float VisualJaw = (ModeForJaw && ModeForJaw->IsHoldingPrey()) ? FMath::Max(BiteOpening, 0.48f) : BiteOpening;
    // Per-species motion_spec.json cadence: Coral Hind 0.75 Hz cruise / 1.5 Hz burst, Clownfish agile high-beat.
    const float TailAmp = IsClownfish()
        ? (bActiveSprint ? 1.45f : (SpeedFrac > 0.08f ? FMath::Lerp(0.55f, 1.05f, SpeedFrac) : 0.28f))
        : (bActiveSprint ? 0.92f : (SpeedFrac > 0.08f ? FMath::Lerp(0.45f, 0.72f, SpeedFrac) : 0.24f));
    const float TailRate = IsClownfish()
        ? (bActiveSprint ? 15.0f : (SpeedFrac > 0.08f ? FMath::Lerp(6.2f, 10.5f, SpeedFrac) : 3.2f))
        : (bActiveSprint ? 9.42f : (SpeedFrac > 0.08f ? FMath::Lerp(4.71f, 7.2f, SpeedFrac) : 2.8f));
    Fish->SetScalarParameterValueOnMaterials(TEXT("JawOpen"), VisualJaw);
    Fish->SetScalarParameterValueOnMaterials(TEXT("TurnBend"), TurnBend);
    Fish->SetScalarParameterValueOnMaterials(TEXT("SwimAmp"), TailAmp);
    AdvanceSwimPhase(DeltaSeconds, TailRate);

    AdvanceDigestion(DeltaSeconds, bActiveSprint);

    UpdateUnderwaterGrade();
}

bool ANurserySwimmer::ExecuteBite()
{
    if (BiteElapsed >= 0.f || BiteRecovery > 0.f || Stamina < NurseryRules::BiteStaminaCost)
        return false;

    Stamina -= NurseryRules::BiteStaminaCost;
    BiteElapsed = 0.f;
    BiteOpening = 0.f;
    bBiteResolved = false;
    return true;
}

bool ANurserySwimmer::ExecuteSwallow()
{
    const double Now = GetWorld()->GetTimeSeconds();
    if (Now < NextSwallowTime)
        return false;

    SuctionTimer = 0.28f;
    if (ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()))
    {
        if (Mode->TryPlayerSwallow(this))
        {
            NextSwallowTime = Now + NurseryRules::SwallowCooldownSeconds;
            NurseryAudio::PlaySwallow(GetWorld());
            return true;
        }
    }
    return false;
}

// ============================================================================
// ANurseryPreviewMode
// ============================================================================

ANurseryPreviewMode::ANurseryPreviewMode()
{
    DefaultPawnClass = ANurserySwimmer::StaticClass();
    HUDClass = ANurseryHUD::StaticClass();
    PrimaryActorTick.bCanEverTick = true;
}

FVector ANurseryPreviewMode::GetHuntStartLocation() const
{
    // Matches Unity HuntStart (-4.1, -3.8, -8.2) -> Unreal (Forward=-820, Across=-410, Up=-380).
    return FVector(-820.0, -410.0, -380.0);
}

FVector ANurseryPreviewMode::GetStartLocationFor(EPlayerSpecies Species) const
{
    if (Species == EPlayerSpecies::Clownfish)
        return FVector(-1200.0, 0.0, -380.0);
    return GetHuntStartLocation();
}

AActor* ANurseryPreviewMode::ChoosePlayerStart_Implementation(AController*)
{
    const FVector Start = GetHuntStartLocation();
    const FVector HuntingLane(-580.0, -210.0, -380.0);
    const FRotator Facing = (HuntingLane - Start).Rotation();
    return GetWorld()->SpawnActor<APlayerStart>(Start, Facing);
}

bool ANurseryPreviewMode::BlocksSight(const FVector& Start, const FVector& End) const
{
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(NurserySight), false);
    FCollisionObjectQueryParams ObjectParams;
    ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
    ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
    return GetWorld()->LineTraceSingleByObjectType(Hit, Start, End, ObjectParams, Params);
}

int32 ANurseryPreviewMode::SpawnFish(ENurserySpecies Species, const FVector& Location, const FVector& Home,
    int32 SchoolIndex, float Phase, bool bScavenger, bool bDenGuard)
{
    const FSpeciesProfile& Profile = NurseryRules::GetProfile(Species);
    const bool bMoray = Species == ENurserySpecies::Moray;
    const bool bBarracuda = Species == ENurserySpecies::Barracuda;
    const bool bShark = Species == ENurserySpecies::ReefShark;
    const bool bUseCoralHindMesh = Species == ENurserySpecies::CoralHind || Species == ENurserySpecies::RivalPredator;
    UStaticMesh* Mesh = bMoray ? LoadObject<UStaticMesh>(nullptr, MorayMeshPath)
        : (bBarracuda ? LoadObject<UStaticMesh>(nullptr, BarracudaMeshPath)
        : (bShark ? LoadObject<UStaticMesh>(nullptr, ReefSharkMeshPath)
        : (bUseCoralHindMesh ? LoadObject<UStaticMesh>(nullptr, CoralHindPath) : nullptr)));
    if (!Mesh)
        Mesh = FindMesh(ClownfishPath, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    const float MeshScale = static_cast<float>(ScaleToLength(Mesh, Profile.BodyLengthCm));

    FVector ClampedPos = Location;
    ClampedPos.Z = FMath::Clamp(ClampedPos.Z, Seabed(ClampedPos.X, ClampedPos.Y) + 75.0, -90.0);

    const float MeshYaw = static_cast<float>(FishYaw(Mesh));
    const FVector Scale(MeshScale);
    AStaticMeshActor* Actor = PlaceMesh(GetWorld(), Mesh, ClampedPos, Scale,
        FishWorldQuat(FRotator::ZeroRotator, MeshYaw).Rotator(), false);
    ApplyMaterial(Actor, Profile.MaterialPath);
    Actor->GetStaticMeshComponent()->SetScalarParameterValueOnMaterials(TEXT("SwimPhaseOffset"), Phase);
    Actor->Tags.Add(PreyTag);

    UStaticMeshComponent* Query = Actor->GetStaticMeshComponent();
    Query->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Query->SetCollisionObjectType(ECC_Pawn);
    Query->SetCollisionResponseToAllChannels(ECR_Ignore);
    Query->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

    FReefFish Entry;
    Entry.Actor = Actor;
    Entry.Species = Species;
    Entry.Home = bMoray ? ClampedPos : Home;
    Entry.Heading = FVector::ForwardVector;
    Entry.Phase = Phase;
    Entry.School = SchoolIndex;
    Entry.Health = bDenGuard ? 170 : Profile.MaxHealth;
    Entry.MaxHealth = Entry.Health;
    Entry.Portions = Profile.CarcassPortions;
    Entry.BaseScale = MeshScale;
    Entry.bScavenger = bScavenger;
    Entry.bDenGuard = bDenGuard;
    return ReefFish.Add(Entry);
}

void ANurseryPreviewMode::SpawnMorsel(const FVector& Location, EFoodKind Kind, int32 SourceFishIndex)
{
    UStaticMesh* Sphere = FindMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    const bool bPlankton = Kind == EFoodKind::Plankton;
    const FVector Scale = bPlankton ? FVector(0.24f, 0.24f, 0.24f) : FVector(0.19f, 0.14f, 0.12f);
    AStaticMeshActor* Actor = PlaceMesh(GetWorld(), Sphere, Location, Scale,
        FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f), false);
    ApplyMaterial(Actor, bPlankton ? PlanktonMaterialPath : FleshMaterialPath);

    FEdibleMorsel Morsel;
    Morsel.Actor = Actor;
    Morsel.Kind = Kind;
    Morsel.SourceFishIndex = SourceFishIndex;
    Morsel.Life = 65.f;
    Morsel.Nutrition = NurseryRules::FleshPortionNutrition;
    Morsels.Add(Morsel);
}

void ANurseryPreviewMode::DropPlanktonForage()
{
    const int32 Index = ForageIndex++;
    const float Angle = Index * 2.39996f;
    const bool bClown = ActiveSpecies == EPlayerSpecies::Clownfish;
    const float Distance = bClown ? 215.f + (Index % 4) * 75.f : 220.f + ((Index + 1) % 6) * 70.f;
    const FVector Source = bClown
        ? (Index % 2 != 0 ? ReserveNestLocation : PrimaryNestLocation)
        : FVector(-1200.0, 0.0, -380.0);
    FVector Spot = Source + FVector(FMath::Sin(Angle) * Distance, FMath::Cos(Angle) * Distance, bClown ? 15.f : -35.f);
    Spot.Z = FMath::Clamp(Spot.Z, Seabed(Spot.X, Spot.Y) + 65.0, -90.0);
    SpawnMorsel(Spot, EFoodKind::Plankton);
}

void ANurseryPreviewMode::ClearBrood()
{
    for (TWeakObjectPtr<AStaticMeshActor>& Child : BroodActors)
        if (AStaticMeshActor* Actor = Child.Get())
            Actor->Destroy();
    BroodActors.Reset();
}

void ANurseryPreviewMode::SpawnBloodPlume(const FVector& Location)
{
    BloodScentOrigin = Location;
    BloodScentTime = 4.f;
    UStaticMesh* Sphere = FindMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    for (int32 Count = 0; Count < 4; ++Count)
    {
        const FVector Offset(FMath::FRandRange(-12.f, 12.f), FMath::FRandRange(-12.f, 12.f), FMath::FRandRange(-8.f, 10.f));
        AStaticMeshActor* Drop = PlaceMesh(GetWorld(), Sphere, Location + Offset, FVector(0.10f), FRotator::ZeroRotator, false);
        ApplyMaterial(Drop, FleshMaterialPath);
        BloodPlumes.Add({Drop, Offset * 2.2f + FVector(0.f, 0.f, 14.f), 0.f, 0.65f});
    }
}

void ANurseryPreviewMode::SpawnSprintBubble(const FVector& Location)
{
    if (BloodPlumes.Num() >= 36)
        return;
    UStaticMesh* Sphere = FindMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    const FVector Jitter(FMath::FRandRange(-10.f, 10.f), FMath::FRandRange(-10.f, 10.f), FMath::FRandRange(-6.f, 6.f));
    AStaticMeshActor* Bubble = PlaceMesh(GetWorld(), Sphere, Location + Jitter, FVector(0.06f), FRotator::ZeroRotator, false);
    ApplyMaterial(Bubble, BeaconMaterialPath);
    BloodPlumes.Add({Bubble, FVector(Jitter.X * 0.8f, Jitter.Y * 0.8f, 68.f), 0.f, 0.95f});
}

void ANurseryPreviewMode::RemoveFish(int32 Index)
{
    if (!ReefFish.IsValidIndex(Index))
        return;
    if (HeldFishIndex == Index)
        HeldFishIndex = INDEX_NONE;
    FReefFish& Entry = ReefFish[Index];
    Entry.bRemoved = true;
    Entry.bHeldByPlayer = false;
    Entry.Portions = 0;
    if (AStaticMeshActor* Actor = Entry.Actor.Get())
        Actor->Destroy();
    Entry.Actor = nullptr;
}

FString ANurseryPreviewMode::GetHeldPreyName() const
{
    if (!IsHoldingPrey())
        return TEXT("");
    return NurseryRules::GetProfile(ReefFish[HeldFishIndex].Species).DisplayName;
}

void ANurseryPreviewMode::ReleaseHeldPrey(ANurserySwimmer* Player)
{
    if (!ReefFish.IsValidIndex(HeldFishIndex))
    {
        HeldFishIndex = INDEX_NONE;
        return;
    }
    FReefFish& Held = ReefFish[HeldFishIndex];
    Held.bHeldByPlayer = false;
    if (Player)
        Held.Recoil = Player->GetAimDirection() * 140.f;
    HeldFishIndex = INDEX_NONE;
    HoldClampTimer = 0.f;
}

void ANurseryPreviewMode::AdvanceHeldPrey(float DeltaSeconds, ANurserySwimmer* Player)
{
    if (!IsHoldingPrey())
    {
        HeldFishIndex = INDEX_NONE;
        return;
    }
    if (!Player || !Player->IsHoldingBite())
    {
        ReleaseHeldPrey(Player);
        return;
    }

    FReefFish& Held = ReefFish[HeldFishIndex];
    AStaticMeshActor* Actor = Held.Actor.Get();
    if (!Actor)
    {
        HeldFishIndex = INDEX_NONE;
        return;
    }

    // Carry prey right in front of the player's jaws with a struggling wiggle if still alive!
    const float Time = GetWorld()->GetTimeSeconds();
    const FVector Aim = Player->GetAimDirection();
    const FVector Right = FVector::CrossProduct(FVector::UpVector, Aim).GetSafeNormal();
    const float Struggle = Held.bDead ? 0.f : FMath::Sin(Time * 28.f) * 6.5f;
    const FVector HoldPos = Player->GetMouthLocation() + Aim * 20.f + Right * Struggle;
    Actor->SetActorLocation(HoldPos);

    FRotator Pose = Aim.Rotation();
    Pose.Yaw += 180.f + (Held.bDead ? 0.f : FMath::Sin(Time * 28.f) * 22.f);
    Pose.Roll = Held.bDead ? 90.f : FMath::Cos(Time * 22.f) * 18.f;
    Actor->SetActorRotation(FishWorldQuat(Pose,
        static_cast<float>(FishYaw(Actor->GetStaticMeshComponent()->GetStaticMesh()))));

    // Periodic clamp-shake damage while holding living prey (Feed and Grow grab-and-hold!).
    if (!Held.bDead)
    {
        HoldClampTimer += DeltaSeconds;
        if (HoldClampTimer >= 0.65f)
        {
            HoldClampTimer = 0.f;
            const int32 ClampDmg = FMath::Max(1, FMath::RoundToInt(Player->GetBiteDamage() * 0.45f));
            const int32 Applied = FMath::Min(Held.Health, ClampDmg);
            Held.Health -= Applied;
            DamagePopups.Add({HoldPos, Applied, 0.58f});
            SpawnBloodPlume(HoldPos);
            Player->TriggerBitePunch();
            NurseryAudio::PlayBiteHit(GetWorld());
            if (Held.Health <= 0)
            {
                Held.bDead = true;
                Held.CarcassLife = 85.f;
                Actor->GetStaticMeshComponent()->SetScalarParameterValueOnMaterials(TEXT("SwimRate"), 0.f);
                Player->RegisterKill();
            }
        }
    }
}

void ANurseryPreviewMode::PullSuctionFood(float DeltaSeconds, const ANurserySwimmer* Player)
{
    if (!Player || Player->GetSuctionTime() <= 0.f)
        return;

    const FVector Mouth = Player->GetMouthLocation();
    const EFoodKind Desired = Player->IsClownfish() ? EFoodKind::Plankton : EFoodKind::Flesh;
    const float PullRange = Player->HasAmbushLunge() ? 390.f : 260.f;
    for (FEdibleMorsel& Morsel : Morsels)
    {
        if (Morsel.Kind != Desired || !Morsel.Actor.IsValid())
            continue;
        const FVector Pos = Morsel.Actor->GetActorLocation();
        const FVector ToMouth = Mouth - Pos;
        const float DistSq = ToMouth.SizeSquared();
        if (DistSq > FMath::Square(PullRange) || DistSq < 16.f)
            continue;
        if (BlocksSight(Mouth, Pos))
            continue;
        Morsel.Actor->SetActorLocation(Pos + ToMouth.GetSafeNormal() * (420.f * DeltaSeconds));
    }
}

void ANurseryPreviewMode::UpdateUnderwaterAtmosphere(const ANurserySwimmer* Player)
{
    if (!Player)
        return;

    const float Z = static_cast<float>(Player->GetActorLocation().Z);
    const bool bAbyssMap = ActiveMap == ENurseryMap::AbyssalDropOff;
    const float Twilight = FMath::SmoothStep(0.f, 1.f, FMath::GetRangePct(-180.f, -680.f, Z));
    const float Abyss = FMath::SmoothStep(0.f, 1.f, FMath::GetRangePct(-680.f, -1250.f, Z));
    const float Depth = bAbyssMap ? FMath::Clamp(0.55f + (Twilight + Abyss) * 0.25f, 0.f, 1.f) : (Twilight + Abyss) * .5f;

    if (UExponentialHeightFogComponent* Fog = FogComp.Get())
    {
        const FLinearColor Shallows = bAbyssMap ? FLinearColor(.004f, .026f, .072f) : FLinearColor(.011f, .086f, .115f);
        const FLinearColor Sapphire = bAbyssMap ? FLinearColor(.002f, .012f, .052f) : FLinearColor(.004f, .022f, .075f);
        const FLinearColor Navy(.001f, .005f, .024f);
        Fog->SetFogInscatteringColor(FMath::Lerp(FMath::Lerp(Shallows, Sapphire, Twilight), Navy, Abyss));
        Fog->SetFogDensity(FMath::Lerp(bAbyssMap ? .034f : .027f, .056f, Depth));
        Fog->SetVolumetricFogExtinctionScale(FMath::Lerp(bAbyssMap ? 1.25f : 1.10f, 1.50f, Depth));

        const FLinearColor Albedo = bAbyssMap
            ? FMath::Lerp(FLinearColor(.08f, .34f, .64f), FLinearColor(.03f, .09f, .28f), Depth)
            : FMath::Lerp(FLinearColor(.19f, .52f, .63f), FLinearColor(.045f, .12f, .29f), Depth);
        Fog->SetVolumetricFogAlbedo(Albedo.ToFColor(true));
    }

    if (UDirectionalLightComponent* Sun = SunLightComp.Get())
    {
        Sun->SetIntensity(FMath::Lerp(bAbyssMap ? 6.8f : 10.5f, 3.0f, Depth));
        Sun->SetLightColor(bAbyssMap
            ? FMath::Lerp(FLinearColor(.42f, .76f, 1.f), FLinearColor(.20f, .40f, .92f), Depth)
            : FMath::Lerp(FLinearColor(1.f, .91f, .78f), FLinearColor(.29f, .51f, .94f), Depth));
        Sun->SetVolumetricScatteringIntensity(FMath::Lerp(bAbyssMap ? 4.8f : 4.1f, 1.2f, Depth));
    }

    if (USkyLightComponent* Sky = SkyLightComp.Get())
        Sky->SetIntensity(FMath::Lerp(bAbyssMap ? .24f : .39f, .09f, Depth));
}

bool ANurseryPreviewMode::ResolvePlayerBite(ANurserySwimmer* Player, const FVector& Origin, const FVector& Aim)
{
    if (!Player)
        return false;

    const FVector PlayerPos = Player->GetActorLocation();
    if (BlocksSight(PlayerPos, Origin))
        return false;

    const float PlayerRatio = Player->GetCurrentScale() / NurseryRules::StageScale(1, Player->GetPlayerSpecies());
    const bool bWideStrike = Player->HasAmbushLunge() || Player->HasCoilStrike();
    const float BaseReach = (bWideStrike ? 205.f : (Player->IsMoray() ? 148.f : 128.f)) * PlayerRatio;

    int32 BestIndex = INDEX_NONE;
    float BestDistSq = FLT_MAX;
    FVector BestContact = Origin;

    for (int32 Index = 0; Index < ReefFish.Num(); ++Index)
    {
        const FReefFish& Candidate = ReefFish[Index];
        if (Candidate.bRemoved || !Candidate.Actor.IsValid())
            continue;

        const FSpeciesProfile& Profile = NurseryRules::GetProfile(Candidate.Species);
        if (Candidate.bDead && (Candidate.Portions <= 0 || Profile.bSwallowAfterDeath))
            continue;

        const FVector TargetPos = Candidate.Actor->GetActorLocation();
        const float MaxReach = BaseReach + Profile.BodyWidthCm;
        const FVector ToTarget = TargetPos - Origin;
        const float DistSq = ToTarget.SizeSquared();
        if (DistSq > FMath::Square(MaxReach) || DistSq >= BestDistSq)
            continue;

        const FVector FromPlayer = TargetPos - PlayerPos;
        const float AimThreshold = bWideStrike ? 0.18f : 0.35f;
        if (FVector::DotProduct(FromPlayer.GetSafeNormal(), Aim) < AimThreshold)
            continue;

        if (BlocksSight(Origin, TargetPos))
            continue;

        BestDistSq = DistSq;
        BestIndex = Index;
        BestContact = (Origin + TargetPos) * 0.5f;
    }

    if (BestIndex == INDEX_NONE)
        return false;

    FReefFish& Target = ReefFish[BestIndex];
    const FSpeciesProfile& Profile = NurseryRules::GetProfile(Target.Species);

    // Dead non-swallow-whole carcass -> tear off a flesh morsel (carnivores only).
    if (Target.bDead)
    {
        if (Player->IsClownfish() || Target.Portions <= 0 || Profile.bSwallowAfterDeath)
            return false;

        SpawnMorsel(BestContact + FVector(0.f, 0.f, 16.f), EFoodKind::Flesh, BestIndex);
        --Target.Portions;
        if (AStaticMeshActor* Actor = Target.Actor.Get())
            Actor->SetActorScale3D(Actor->GetActorScale3D() * 0.93f);

        if (Target.Portions <= 0)
            RemoveFish(BestIndex);

        if (FirstGoal == EFirstMealGoal::ScavengeCatch && BestIndex == FirstCatchIndex)
        {
            FirstGoal = EFirstMealGoal::ContestCatch;
            if (ReefFish.IsValidIndex(ScavengerIndex) && !ReefFish[ScavengerIndex].bDead)
                ReefFish[ScavengerIndex].bContesting = true;
            NurseryAudio::PlayRivalCue(GetWorld());
            UpdateBeacons(Player);
        }
        return true;
    }

    // Living fish -> deal stage bite damage (+35% Moray Coil Strike / Crevice Ambush bonus!), recoil, fear, VFX.
    const bool bMorayAmbushBonus = Player->HasCoilStrike() || Player->IsInCreviceAmbush();
    const int32 RawDamage = bMorayAmbushBonus
        ? FMath::RoundToInt(Player->GetBiteDamage() * 1.35f)
        : Player->GetBiteDamage();
    const int32 Damage = FMath::Min(Target.Health, RawDamage);
    Target.Health -= Damage;
    Target.Fear = 5.0f;
    Target.LastThreatPosition = Player->GetActorLocation();
    Target.Recoil = Aim * (160.f / FMath::Max(0.65f, Profile.SpawnScale));

    DamagePopups.Add({BestContact, Damage, 0.58f});
    SpawnBloodPlume(BestContact);

    if (Target.Species == ENurserySpecies::Chromis || Target.Species == ENurserySpecies::JuvenileChromis)
    {
        SchoolAlarmOrigin = Target.Actor->GetActorLocation();
        SchoolAlarmTime = 2.75f;
    }

    if (Target.Health <= 0)
    {
        Target.bDead = true;
        Target.CarcassLife = 85.f;
        Target.bContesting = false;
        if (AStaticMeshActor* DeadActor = Target.Actor.Get())
            DeadActor->GetStaticMeshComponent()->SetScalarParameterValueOnMaterials(TEXT("SwimRate"), 0.f);
        Player->RegisterKill();
        const int32 KillReward = Target.Species == ENurserySpecies::ReefShark ? 250
            : (Target.Species == ENurserySpecies::RivalPredator || Target.Species == ENurserySpecies::Moray) ? 120
            : (Target.Species == ENurserySpecies::Barracuda ? 95
            : (Target.Species == ENurserySpecies::JuvenileChromis ? 15 : 30));
        Player->AddBiomass(KillReward);
        if (Player->IsMoray())
            Player->RestoreStamina(18.f);
        SpawnKillBurst(BestContact);
        NurseryAudio::PlayKillChime(GetWorld());

        if (!Profile.bSwallowAfterDeath && FirstGoal == EFirstMealGoal::HuntFirstMeal)
        {
            FirstCatchIndex = BestIndex;
            FirstGoal = EFirstMealGoal::ScavengeCatch;
        }
    }
    else if (Target.bScavenger && Target.Health <= Target.MaxHealth * 0.4f)
    {
        // Driven off by player counter-bites!
        Target.bContesting = false;
        if (FirstGoal == EFirstMealGoal::ContestCatch)
        {
            FirstGoal = EFirstMealGoal::Complete;
            UpdateBeacons(Player);
        }
    }
    else if (Target.bDenGuard && !Target.bGuardRetreated
        && Player->GetStage() >= 3 && Target.Health <= NurseryRules::DenGuardRetreatHealth)
    {
        // Den guard driven off at <= 60 HP (matches Unity Dive.cs).
        Target.bGuardRetreated = true;
    }

    // Feed and Grow grab-and-hold: if player holds LMB on smaller prey, clamp it in mouth!
    if (Player->IsHoldingBite() && !Player->IsClownfish() && !Target.bRemoved
        && Profile.SpawnScale <= Player->GetCurrentScale() * 0.72f)
    {
        if (HeldFishIndex != INDEX_NONE && HeldFishIndex != BestIndex)
            ReleaseHeldPrey(Player);
        HeldFishIndex = BestIndex;
        Target.bHeldByPlayer = true;
        HoldClampTimer = 0.f;
    }

    return true;
}

bool ANurseryPreviewMode::CanSwallowWhole(const ANurserySwimmer* Player, const FReefFish& Target, float& OutDistSq) const
{
    OutDistSq = FLT_MAX;
    if (!Player || Player->IsClownfish() || Target.bRemoved || !Target.Actor.IsValid())
        return false;

    const FSpeciesProfile& Profile = NurseryRules::GetProfile(Target.Species);
    if (Profile.MinSwallowStage == 0 || Player->GetStage() < Profile.MinSwallowStage)
        return false;
    if (Target.bDead != Profile.bSwallowAfterDeath)
        return false;
    if (Target.bDead && Target.Portions <= 0)
        return false;
    if (Profile.SpawnScale > Player->GetCurrentScale() * NurseryRules::MaxWholePreyScaleRatio)
        return false;

    const FVector Mouth = Player->GetMouthLocation();
    const FVector TargetPos = Target.Actor->GetActorLocation();
    const float Reach = 128.f * (Player->GetCurrentScale() / NurseryRules::StageScale(1)) + Profile.BodyWidthCm;
    const FVector Offset = TargetPos - Mouth;
    const float DistSq = Offset.SizeSquared();
    if (DistSq > FMath::Square(Reach))
        return false;

    if (DistSq > FMath::Square(32.f) && FVector::DotProduct(Player->GetAimDirection(), Offset.GetSafeNormal()) < 0.2f)
        return false;

    if (BlocksSight(Player->GetActorLocation(), Mouth) || BlocksSight(Mouth, TargetPos))
        return false;

    OutDistSq = DistSq;
    return true;
}

int32 ANurseryPreviewMode::FindReachableMorsel(const ANurserySwimmer* Player) const
{
    if (!Player)
        return INDEX_NONE;

    const FVector Mouth = Player->GetMouthLocation();
    if (BlocksSight(Player->GetActorLocation(), Mouth))
        return INDEX_NONE;

    const EFoodKind DesiredFood = Player->IsClownfish() ? EFoodKind::Plankton : EFoodKind::Flesh;
    int32 BestIndex = INDEX_NONE;
    float BestDistSq = FMath::Square((Player->HasAmbushLunge() || Player->HasCoilStrike()) ? 215.f : 135.f);

    for (int32 Index = 0; Index < Morsels.Num(); ++Index)
    {
        const FEdibleMorsel& Morsel = Morsels[Index];
        if (Morsel.Kind != DesiredFood || !Morsel.Actor.IsValid())
            continue;
        const FVector Pos = Morsel.Actor->GetActorLocation();
        const FVector Offset = Pos - Mouth;
        const float DistSq = Offset.SizeSquared();
        if (DistSq >= BestDistSq)
            continue;
        if (DistSq > FMath::Square(26.f) && FVector::DotProduct(Player->GetAimDirection(), Offset.GetSafeNormal()) < 0.15f)
            continue;
        if (BlocksSight(Mouth, Pos))
            continue;
        BestDistSq = DistSq;
        BestIndex = Index;
    }
    return BestIndex;
}

int32 ANurseryPreviewMode::FindSwallowableWholePrey(const ANurserySwimmer* Player) const
{
    int32 BestIndex = INDEX_NONE;
    float BestDistSq = FLT_MAX;
    for (int32 Index = 0; Index < ReefFish.Num(); ++Index)
    {
        float DistSq = FLT_MAX;
        if (CanSwallowWhole(Player, ReefFish[Index], DistSq) && DistSq < BestDistSq)
        {
            BestDistSq = DistSq;
            BestIndex = Index;
        }
    }
    return BestIndex;
}

FMealPrompt ANurseryPreviewMode::QueryPlayerMeal(const ANurserySwimmer* Player) const
{
    FMealPrompt Result;
    if (!Player)
        return Result;

    const int32 MorselIdx = FindReachableMorsel(Player);
    if (MorselIdx != INDEX_NONE && Player->CanStoreNutrition(Morsels[MorselIdx].Nutrition))
    {
        Result.bAvailable = true;
        Result.bWholePrey = false;
        Result.Label = Morsels[MorselIdx].Kind == EFoodKind::Plankton
            ? TEXT("Eat zooplankton")
            : TEXT("Eat flesh chunk");
        return Result;
    }

    const int32 PreyIdx = FindSwallowableWholePrey(Player);
    if (PreyIdx != INDEX_NONE)
    {
        const FSpeciesProfile& Profile = NurseryRules::GetProfile(ReefFish[PreyIdx].Species);
        if (Player->CanStoreNutrition(Profile.WholePreyNutrition))
        {
            Result.bAvailable = true;
            Result.bWholePrey = true;
            Result.Label = FString::Printf(TEXT("Swallow %s"), Profile.DisplayName);
        }
    }
    return Result;
}

bool ANurseryPreviewMode::TryPlayerSwallow(ANurserySwimmer* Player)
{
    if (!Player)
        return false;

    // If holding prey in mouth, RMB swallows it immediately (if swallowable) or tears/eats a bite!
    if (IsHoldingPrey() && !Player->IsClownfish())
    {
        FReefFish& Held = ReefFish[HeldFishIndex];
        const FSpeciesProfile& Profile = NurseryRules::GetProfile(Held.Species);
        const bool bCanSwallowHeld = Profile.MinSwallowStage > 0
            && Player->GetStage() >= Profile.MinSwallowStage
            && Held.bDead == Profile.bSwallowAfterDeath
            && Profile.SpawnScale <= Player->GetCurrentScale() * NurseryRules::MaxWholePreyScaleRatio;
        if (bCanSwallowHeld && Player->AddToGut(Profile.WholePreyNutrition))
        {
            if (!Held.bDead)
                Player->RegisterKill();
            Player->AddBiomass(25);
            RemoveFish(HeldFishIndex);
            return true;
        }
        if (Held.bDead && Held.Portions > 0 && Player->AddToGut(NurseryRules::FleshPortionNutrition))
        {
            --Held.Portions;
            Player->AddBiomass(12);
            if (Held.Portions <= 0)
                RemoveFish(HeldFishIndex);
            return true;
        }
    }

    const int32 MorselIdx = FindReachableMorsel(Player);
    if (MorselIdx != INDEX_NONE)
    {
        const float Nutrition = Morsels[MorselIdx].Nutrition;
        if (!Player->AddToGut(Nutrition))
            return false;

        const int32 SourceIdx = Morsels[MorselIdx].SourceFishIndex;
        const EFoodKind Kind = Morsels[MorselIdx].Kind;
        Player->AddBiomass(Kind == EFoodKind::Plankton ? 8 : 12);
        if (AStaticMeshActor* Actor = Morsels[MorselIdx].Actor.Get())
            Actor->Destroy();
        Morsels.RemoveAtSwap(MorselIdx);

        if (Player->IsClownfish() && Kind == EFoodKind::Plankton)
        {
            if (Player->GetStage() >= 2 && NestState != ENestState::Complete)
                Provisions = FMath::Min(3, Provisions + 1);
            return true;
        }

        if (FirstGoal == EFirstMealGoal::ScavengeCatch && SourceIdx == FirstCatchIndex)
        {
            FirstGoal = EFirstMealGoal::ContestCatch;
            if (ReefFish.IsValidIndex(ScavengerIndex) && !ReefFish[ScavengerIndex].bDead)
                ReefFish[ScavengerIndex].bContesting = true;
            UpdateBeacons(Player);
        }
        return true;
    }

    const int32 PreyIdx = FindSwallowableWholePrey(Player);
    if (PreyIdx != INDEX_NONE)
    {
        const FSpeciesProfile& Profile = NurseryRules::GetProfile(ReefFish[PreyIdx].Species);
        if (!Player->AddToGut(Profile.WholePreyNutrition))
            return false;
        if (!ReefFish[PreyIdx].bDead)
            Player->RegisterKill();
        RemoveFish(PreyIdx);
        return true;
    }

    return false;
}

bool ANurseryPreviewMode::IsDenGuardCleared() const
{
    if (!ReefFish.IsValidIndex(DenGuardIndex))
        return true;
    const FReefFish& Guard = ReefFish[DenGuardIndex];
    return Guard.bDead || Guard.bRemoved || Guard.bGuardRetreated;
}

bool ANurseryPreviewMode::IsPlayerHiddenAtHideout(const FVector& PlayerPos) const
{
    if (FVector::DistSquared(PlayerPos, HideoutLocation) > FMath::Square(NurseryRules::HideoutRadiusCm))
        return false;
    if (!ReefFish.IsValidIndex(ScavengerIndex))
        return true;
    const FReefFish& Rival = ReefFish[ScavengerIndex];
    if (Rival.bDead || Rival.bRemoved || !Rival.Actor.IsValid())
        return true;
    return BlocksSight(Rival.Actor->GetActorLocation(), PlayerPos);
}

bool ANurseryPreviewMode::NearSite(const FVector& Pos, const FVector& Site, float RadiusCm) const
{
    return FVector::DistSquared(Pos, Site) <= FMath::Square(RadiusCm) && !BlocksSight(Pos, Site);
}

bool ANurseryPreviewMode::IsPlayerInShelter(const FVector& PlayerPos) const
{
    return NearSite(PlayerPos, PrimaryNestLocation, NurseryRules::ShelterRadiusCm)
        || NearSite(PlayerPos, ReserveNestLocation, NurseryRules::ShelterRadiusCm);
}

bool ANurseryPreviewMode::IsNestThreatened(const FVector& Site) const
{
    if (!ReefFish.IsValidIndex(ScavengerIndex))
        return false;
    const FReefFish& Rival = ReefFish[ScavengerIndex];
    if (Rival.bDead || Rival.bRemoved || !Rival.Actor.IsValid())
        return false;
    const FVector RivalPos = Rival.Actor->GetActorLocation();
    return FVector::DistSquared(RivalPos, Site) < FMath::Square(NurseryRules::NestThreatRadiusCm)
        && !BlocksSight(RivalPos, Site);
}

bool ANurseryPreviewMode::TryTendNest(ANurserySwimmer* Player)
{
    if (!Player || !Player->IsClownfish() || Player->GetStage() < 2 || NestState == ENestState::Complete)
        return false;

    const FVector PlayerPos = Player->GetActorLocation();
    if (NestState == ENestState::Empty)
    {
        if (NearSite(PlayerPos, PrimaryNestLocation, 215.f) && !IsNestThreatened(PrimaryNestLocation))
            ActiveNestLocation = PrimaryNestLocation;
        else if (NearSite(PlayerPos, ReserveNestLocation, 215.f) && !IsNestThreatened(ReserveNestLocation))
            ActiveNestLocation = ReserveNestLocation;
        else
            return false;

        ClearBrood();
        UStaticMesh* Sphere = FindMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
        for (int32 Index = 0; Index < 3; ++Index)
        {
            const float Angle = Index * UE_TWO_PI / 3.f;
            const FVector EggPos = ActiveNestLocation + FVector(FMath::Cos(Angle) * 24.f, FMath::Sin(Angle) * 24.f, 0.f);
            AStaticMeshActor* Egg = PlaceMesh(GetWorld(), Sphere, EggPos, FVector(0.14f, 0.14f, 0.18f), FRotator::ZeroRotator, false);
            ApplyMaterial(Egg, EggMaterialPath);
            BroodActors.Add(Egg);
        }
        NestState = ENestState::Eggs;
        EggTime = NurseryRules::HatchDurationSeconds;
        NestExposure = 0.f;
        bNestUnderThreat = false;
        NurseryAudio::PlayNestCue(GetWorld());
        return true;
    }

    if (NestState == ENestState::Fry)
    {
        if (Provisions <= 0 || !NearSite(PlayerPos, ActiveNestLocation, NurseryRules::ShelterRadiusCm))
            return false;
        --Provisions;
        if (BroodActors.IsValidIndex(BroodFed))
        {
            if (AStaticMeshActor* Fry = BroodActors[BroodFed].Get())
                Fry->SetActorScale3D(Fry->GetActorScale3D() * 1.55f);
        }
        ++BroodFed;
        NurseryAudio::PlayNestCue(GetWorld());
        if (BroodFed >= 3)
        {
            NestState = ENestState::Complete;
            if (DiveMode == ENurseryDiveMode::Nursery)
            {
                bRoundWon = true;
                bClownfishCleared = true;
                SaveProgress();
            }
            Player->PromoteToStage(4);
            UpdateBeacons(Player);
        }
        return true;
    }

    return false;
}

void ANurseryPreviewMode::AdvanceBrood(float DeltaSeconds, ANurserySwimmer* Player)
{
    if (!Player || !Player->IsClownfish())
        return;

    const FVector PlayerPos = Player->GetActorLocation();
    if (NestState == ENestState::Eggs || NestState == ENestState::Fry)
    {
        const bool bExposed = IsNestThreatened(ActiveNestLocation)
            && !NearSite(PlayerPos, ActiveNestLocation, NurseryRules::ShelterRadiusCm);
        bNestUnderThreat = bExposed;
        NestExposure = FMath::FInterpConstantTo(NestExposure,
            bExposed ? NurseryRules::NestExposureLimitSeconds : 0.f, DeltaSeconds, 1.f);
        if (NestExposure >= NurseryRules::NestExposureLimitSeconds)
        {
            ClearBrood();
            NestState = ENestState::Empty;
            BroodFed = 0;
            NestExposure = EggTime = 0.f;
            bNestUnderThreat = false;
            return;
        }
    }

    if (NestState == ENestState::Eggs)
    {
        if (!bNestUnderThreat)
            EggTime -= DeltaSeconds;
        if (EggTime <= 0.f)
        {
            ClearBrood();
            UStaticMesh* Mesh = FindMesh(ClownfishPath, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
            const float FryScale = static_cast<float>(ScaleToLength(Mesh, 22.f));
            for (int32 Index = 0; Index < 3; ++Index)
            {
                const float Angle = Index * UE_TWO_PI / 3.f;
                const FVector FryPos = ActiveNestLocation + FVector(FMath::Cos(Angle) * 45.f, FMath::Sin(Angle) * 45.f, 15.f);
                AStaticMeshActor* Fry = PlaceMesh(GetWorld(), Mesh, FryPos, FVector(FryScale),
                    FishWorldQuat(FRotator::ZeroRotator, static_cast<float>(FishYaw(Mesh))).Rotator(), false);
                BroodActors.Add(Fry);
            }
            NestState = ENestState::Fry;
            Player->PromoteToStage(3);
        }
    }

    if (NestState == ENestState::Fry || NestState == ENestState::Complete)
    {
        const float Time = GetWorld()->GetTimeSeconds();
        for (int32 Index = 0; Index < BroodActors.Num(); ++Index)
        {
            AStaticMeshActor* Fry = BroodActors[Index].Get();
            if (!Fry)
                continue;
            const float Phase = Time * 1.35f + Index * UE_TWO_PI / 3.f;
            const float Radius = Index < BroodFed ? 92.f : 66.f;
            const FVector Pos = ActiveNestLocation + FVector(
                FMath::Cos(Phase) * Radius,
                FMath::Sin(Phase) * Radius,
                15.f + 10.f * FMath::Sin(Phase * 1.5f));
            Fry->SetActorLocation(Pos);
            const FVector Tangent(-FMath::Sin(Phase), FMath::Cos(Phase), 0.f);
            const float FryMeshYaw = static_cast<float>(FishYaw(Fry->GetStaticMeshComponent()->GetStaticMesh()));
            Fry->SetActorRotation(FishWorldQuat(Tangent.Rotation(), FryMeshYaw));
        }
    }
}

void ANurseryPreviewMode::SwitchPlayerSpecies(ANurserySwimmer* Player, EPlayerSpecies NewSpecies)
{
    ActiveSpecies = NewSpecies;
    SaveProgress();
    RestartRound(Player);
}

void ANurseryPreviewMode::SetDiveMode(ANurserySwimmer* Player, ENurseryDiveMode NewMode)
{
    DiveMode = NewMode;
    SaveProgress();
    RestartRound(Player);
}

void ANurseryPreviewMode::SetActiveMap(ANurserySwimmer* Player, ENurseryMap NewMap)
{
    ActiveMap = NewMap;
    BuildMapLandmarkProps();
    SaveProgress();
    RestartRound(Player);
    if (Player)
        UpdateUnderwaterAtmosphere(Player);
}

void ANurseryPreviewMode::ToggleLanguage()
{
    Language = Language == ENurseryLanguage::English ? ENurseryLanguage::Thai : ENurseryLanguage::English;
    SaveProgress();
}

void ANurseryPreviewMode::LoadProgress()
{
    if (FParse::Param(FCommandLine::Get(), TEXT("NurserySmoke")))
        return;
    if (const UNurserySaveGame* Save = Cast<UNurserySaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("NurseryProfile"), 0)))
    {
        BestTimedScore = Save->BestTimedScore;
        bCoralHindCleared = Save->bCoralHindCleared;
        bClownfishCleared = Save->bClownfishCleared;
        bMorayCleared = Save->bMorayCleared;
        SavedTotalKills = Save->TotalKills;
        ActiveSpecies = Save->LastSpecies == 1 ? EPlayerSpecies::Clownfish
            : (Save->LastSpecies == 2 ? EPlayerSpecies::MorayEel : EPlayerSpecies::CoralHind);
        DiveMode = Save->LastMode == 1 ? ENurseryDiveMode::FreeSwim
            : Save->LastMode == 2 ? ENurseryDiveMode::Timed : ENurseryDiveMode::Nursery;
        ActiveMap = Save->LastMap == 1 ? ENurseryMap::AbyssalDropOff : ENurseryMap::AndamanLagoon;
        Language = Save->LastLanguage == 1 ? ENurseryLanguage::Thai : ENurseryLanguage::English;
    }
}

void ANurseryPreviewMode::SaveProgress()
{
    if (FParse::Param(FCommandLine::Get(), TEXT("NurserySmoke")))
        return;
    UNurserySaveGame* Save = Cast<UNurserySaveGame>(UGameplayStatics::CreateSaveGameObject(UNurserySaveGame::StaticClass()));
    if (!Save)
        return;
    Save->BestTimedScore = BestTimedScore;
    Save->bCoralHindCleared = bCoralHindCleared;
    Save->bClownfishCleared = bClownfishCleared;
    Save->bMorayCleared = bMorayCleared;
    Save->TotalKills = SavedTotalKills;
    Save->LastSpecies = static_cast<uint8>(ActiveSpecies);
    Save->LastMode = static_cast<uint8>(DiveMode);
    Save->LastMap = static_cast<uint8>(ActiveMap);
    Save->LastLanguage = static_cast<uint8>(Language);
    UGameplayStatics::SaveGameToSlot(Save, TEXT("NurseryProfile"), 0);
}

void ANurseryPreviewMode::StartDive(ANurserySwimmer* Player)
{
    SessionState = ENurserySessionState::Playing;
    RestartRound(Player);
}

void ANurseryPreviewMode::TogglePauseState()
{
    if (SessionState == ENurserySessionState::Playing)
        SessionState = ENurserySessionState::Paused;
    else if (SessionState == ENurserySessionState::Paused)
        SessionState = ENurserySessionState::Playing;
}

void ANurseryPreviewMode::ReturnToTitle(ANurserySwimmer* Player)
{
    SessionState = ENurserySessionState::Title;
    RestartRound(Player);
}

int32 ANurseryPreviewMode::GetLivingFishCount() const
{
    int32 Count = 0;
    for (const FReefFish& Fish : ReefFish)
        if (!Fish.bRemoved && !Fish.bDead)
            ++Count;
    return Count;
}

bool ANurseryPreviewMode::TryGetGuideWaypoint(const ANurserySwimmer* Player,
    FVector& OutLocation, FString& OutLabel, FLinearColor& OutColor) const
{
    if (!Player || bRoundWon || bRoundLost)
        return false;

    const FVector PlayerPos = Player->GetActorLocation();
    const FLinearColor Mint(0.47f, 0.95f, 0.83f, 0.95f);
    const FLinearColor Amber(1.f, 0.78f, 0.42f, 0.95f);

    if (Player->IsClownfish())
    {
        if (DiveMode == ENurseryDiveMode::Nursery && Player->GetStage() >= 2
            && (NestState == ENestState::Empty || (NestState == ENestState::Fry && Provisions > 0) || bNestUnderThreat))
        {
            OutLocation = ActiveNestLocation;
            OutLabel = bNestUnderThreat ? TEXT("DEFEND NEST")
                : NestState == ENestState::Empty ? TEXT("NEST [F]")
                : TEXT("FEED FRY [F]");
            OutColor = bNestUnderThreat ? FLinearColor(1.f, 0.45f, 0.35f, 1.f) : Mint;
            return true;
        }

        // Guide to nearest visible zooplankton patch.
        float BestSq = FMath::Square(1400.f);
        bool bFound = false;
        for (const FEdibleMorsel& Morsel : Morsels)
        {
            if (Morsel.Kind != EFoodKind::Plankton || !Morsel.Actor.IsValid())
                continue;
            const FVector Pos = Morsel.Actor->GetActorLocation();
            const float DistSq = FVector::DistSquared(PlayerPos, Pos);
            if (DistSq < BestSq && !BlocksSight(PlayerPos, Pos))
            {
                BestSq = DistSq;
                OutLocation = Pos;
                bFound = true;
            }
        }
        if (bFound)
        {
            OutLabel = TEXT("PLANKTON");
            OutColor = Mint;
            return true;
        }
        return false;
    }

    // Coral hind: guide to first meal juvenile, fresh carcass, or torn flesh.
    if (Player->GetStage() == 1)
    {
        for (const FEdibleMorsel& Morsel : Morsels)
        {
            if (Morsel.Kind == EFoodKind::Flesh && Morsel.Actor.IsValid())
            {
                OutLocation = Morsel.Actor->GetActorLocation();
                OutLabel = TEXT("FLESH [RMB]");
                OutColor = Amber;
                return true;
            }
        }
        if (ReefFish.IsValidIndex(FirstCatchIndex) && !ReefFish[FirstCatchIndex].bRemoved
            && ReefFish[FirstCatchIndex].Actor.IsValid() && ReefFish[FirstCatchIndex].Portions > 0)
        {
            OutLocation = ReefFish[FirstCatchIndex].Actor->GetActorLocation();
            OutLabel = TEXT("CARCASS [LMB]");
            OutColor = Amber;
            return true;
        }
        float BestSq = FMath::Square(1600.f);
        bool bFound = false;
        for (const FReefFish& Fish : ReefFish)
        {
            if (Fish.bRemoved || Fish.Species != ENurserySpecies::JuvenileChromis || !Fish.Actor.IsValid())
                continue;
            const FVector Pos = Fish.Actor->GetActorLocation();
            const float DistSq = FVector::DistSquared(PlayerPos, Pos);
            if (DistSq < BestSq && !BlocksSight(PlayerPos, Pos))
            {
                BestSq = DistSq;
                OutLocation = Pos;
                OutLabel = Fish.bDead ? TEXT("SWALLOW [RMB]") : TEXT("FIRST MEAL");
                OutColor = Mint;
                bFound = true;
            }
        }
        return bFound;
    }

    return false;
}

int32 ANurseryPreviewMode::GetTimedScore(const ANurserySwimmer* Player) const
{
    if (!Player)
        return 0;
    const int32 StagePoints = FMath::Clamp(Player->GetStage() - 1, 0, 3) * 25;
    return FMath::Min(100, StagePoints + (bRoundWon ? 25 : 0));
}

void ANurseryPreviewMode::AdvanceTimedClock(float DeltaSeconds, ANurserySwimmer* Player)
{
    if (DiveMode != ENurseryDiveMode::Timed || !Player || bRoundWon || bRoundLost)
        return;

    if (Player->GetStage() >= 4)
    {
        bRoundWon = true;
        BestTimedScore = FMath::Max(BestTimedScore, GetTimedScore(Player));
        SaveProgress();
        return;
    }

    TimedRemaining = FMath::Max(0.f, TimedRemaining - DeltaSeconds);
    if (TimedRemaining <= 0.f)
    {
        bRoundLost = true;
        BestTimedScore = FMath::Max(BestTimedScore, GetTimedScore(Player));
        SaveProgress();
    }
}

void ANurseryPreviewMode::BuildBubbleVents()
{
    AActor* VentActor = GetWorld()->SpawnActor<AActor>();
    UInstancedStaticMeshComponent* Bubbles = NewObject<UInstancedStaticMeshComponent>(VentActor);
    VentActor->SetRootComponent(Bubbles);
    Bubbles->RegisterComponent();
    Bubbles->SetStaticMesh(FindMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere")));
    Bubbles->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Bubbles->SetCanEverAffectNavigation(false);
    Bubbles->SetCastShadow(false);

    const FVector2D Crevices[] = {{-1310.0, -810.0}, {-910.0, 535.0}, {1690.0, -1570.0}};
    for (const FVector2D& Crevice : Crevices)
        BubbleVentOrigins.Emplace(Crevice.X, Crevice.Y, Seabed(Crevice.X, Crevice.Y) + 27.0);

    BubbleVentTransforms.Init(FTransform::Identity, BubbleVentOrigins.Num() * BubblesPerVent);
    Bubbles->AddInstances(BubbleVentTransforms, false, false, false);
    BubbleVentMesh = Bubbles;
    AdvanceBubbleVents(0.f);
}

void ANurseryPreviewMode::AdvanceBubbleVents(float DeltaSeconds)
{
    UInstancedStaticMeshComponent* Bubbles = BubbleVentMesh.Get();
    if (!Bubbles)
        return;

    BubbleVentTime += DeltaSeconds;
    for (int32 Vent = 0; Vent < BubbleVentOrigins.Num(); ++Vent)
    {
        const FVector& Origin = BubbleVentOrigins[Vent];
        const double Height = FMath::Min(430.0 + Vent * 65.0, 65.0 - Origin.Z);
        for (int32 Bubble = 0; Bubble < BubblesPerVent; ++Bubble)
        {
            const int32 Index = Vent * BubblesPerVent + Bubble;
            const float Phase = FMath::Fmod(BubbleVentTime * (.16f + .009f * (Bubble % 4))
                + Bubble / static_cast<float>(BubblesPerVent) + Vent * .27f, 1.f);
            const double Curve = Phase * UE_TWO_PI + Index * 1.71;
            const double Spread = 8.0 + 27.0 * Phase;
            const FVector Position = Origin + FVector(FMath::Sin(Curve) * Spread + 38.0 * Phase,
                FMath::Cos(Curve * .83) * Spread, Height * Phase);
            const double Fade = FMath::SmoothStep(0.f, .12f, Phase) * (1.f - FMath::SmoothStep(.84f, 1.f, Phase));
            const double Size = FMath::Max(.001, (.031 + .009 * (Index % 4) + .013 * Phase) * Fade);
            BubbleVentTransforms[Index] = FTransform(FQuat::Identity, Position, FVector(Size, Size, Size * (1.10 + .14 * Phase)));
        }
    }
    Bubbles->BatchUpdateInstancesTransforms(0, BubbleVentTransforms, false, true, true);
}

void ANurseryPreviewMode::BuildMarineSnow()
{
    AActor* SnowActor = GetWorld()->SpawnActor<AActor>();
    UInstancedStaticMeshComponent* ISM = NewObject<UInstancedStaticMeshComponent>(SnowActor);
    SnowActor->SetRootComponent(ISM);
    ISM->RegisterComponent();
    ISM->SetStaticMesh(FindMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere")));
    ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ISM->SetCastShadow(false);
    ApplyMaterialToComponent(ISM, PlanktonMaterialPath);

    FRandomStream Random(194);
    SnowOffsets.Reset(160);
    for (int32 Index = 0; Index < 160; ++Index)
    {
        const FVector Offset(
            Random.FRandRange(-900.f, 900.f),
            Random.FRandRange(-900.f, 900.f),
            Random.FRandRange(-350.f, 350.f));
        SnowOffsets.Add(Offset);
        const float Size = Random.FRandRange(0.014f, 0.032f);
        ISM->AddInstance(FTransform(FRotator::ZeroRotator, Offset, FVector(Size)));
    }
    MarineSnowMesh = ISM;
}

void ANurseryPreviewMode::AdvanceMarineSnow(float DeltaSeconds, const ANurserySwimmer* Player)
{
    UInstancedStaticMeshComponent* ISM = MarineSnowMesh.Get();
    if (!ISM || !Player || SnowOffsets.Num() == 0)
        return;

    const FVector Center = Player->GetActorLocation();
    const float Time = GetWorld()->GetTimeSeconds();
    for (int32 Index = 0; Index < SnowOffsets.Num(); ++Index)
    {
        FVector& Offset = SnowOffsets[Index];
        Offset.X += (10.f + (Index % 5) * 2.f) * DeltaSeconds;
        Offset.Z -= (4.f + (Index % 3) * 1.5f) * DeltaSeconds;
        if (Offset.X > 900.f) Offset.X -= 1800.f;
        if (Offset.Z < -350.f) Offset.Z += 700.f;

        const FVector WorldPos = Center + Offset + FVector(0.f, FMath::Sin(Time * 0.7f + Index) * 12.f, 0.f);
        const float Size = 0.016f + (Index % 4) * 0.004f;
        ISM->UpdateInstanceTransform(Index, FTransform(FRotator::ZeroRotator, WorldPos, FVector(Size)), true, false, true);
    }
    ISM->MarkRenderStateDirty();
}

void ANurseryPreviewMode::UpdateBeacons(const ANurserySwimmer* Player)
{
    if (AStaticMeshActor* Beacon = HideoutBeacon.Get())
        Beacon->SetActorHiddenInGame(!IsRivalContesting());
    if (AStaticMeshActor* Den = DenBeacon.Get())
    {
        const bool bShowDen = Player && !Player->IsClownfish() && Player->GetStage() == 3 && !bRoundWon;
        Den->SetActorHiddenInGame(!bShowDen);
    }
    if (AStaticMeshActor* Nest = NestBeacon.Get())
    {
        const bool bShowNest = Player && Player->IsClownfish() && !bRoundWon;
        Nest->SetActorLocation(ActiveNestLocation);
        Nest->SetActorHiddenInGame(!bShowNest);
    }
}

FString ANurseryPreviewMode::GetObjectiveText(const ANurserySwimmer* Player) const
{
    if (!Player)
        return TEXT("");
    if (DiveMode == ENurseryDiveMode::FreeSwim)
        return TEXT("Free Swim: explore, feed, and grow freely across the reef.");
    if (DiveMode == ENurseryDiveMode::Timed)
    {
        if (bRoundWon)
            return FString::Printf(TEXT("Timed Challenge won! Final score: %d / 100."), GetTimedScore(Player));
        if (bRoundLost)
            return FString::Printf(TEXT("Time up! Final score: %d / 100. Press [R] to retry."), GetTimedScore(Player));
        return TEXT("Timed Challenge: reach Stage 4 before 10:00 expires!");
    }
    if (Player->IsClownfish())
    {
        if (bRoundWon || Player->GetStage() >= 4)
            return TEXT("Nursery complete! All 3 fry raised (Stage 4). Press [R] to restart.");
        if (NestState == ENestState::Fry)
            return FString::Printf(TEXT("Eat plankton (RMB) & press [F] at nest to feed fry (%d/3)."), BroodFed);
        if (NestState == ENestState::Eggs)
            return bNestUnderThreat
                ? TEXT("Predator near nest! Return to shelter to protect eggs.")
                : FString::Printf(TEXT("Guard eggs until they hatch (%.1fs remaining)."), EggTime);
        if (Player->GetStage() >= 2)
            return TEXT("Stage 2! Swim to shelter and press [F] to lay eggs.");
        return TEXT("Eat green zooplankton (RMB) & shelter from predators to grow.");
    }
    if (bRoundWon || Player->GetStage() >= 4)
        return TEXT("Nursery complete! Den claimed (Stage 4). Press [R] to restart.");
    if (Player->GetStage() == 3)
    {
        return IsDenGuardCleared()
            ? FString::Printf(TEXT("Hold the deep reef den clear of rivals (%.1f / 12.0s)."), DenHoldTime)
            : TEXT("Stage 3! Swim to the gold DEN marker and drive off its guard.");
    }
    if (Player->GetStage() == 2)
        return TEXT("Stage 2! Hunt outer schools to reach Stage 3.");

    switch (FirstGoal)
    {
    case EFirstMealGoal::HuntFirstMeal:
        return TEXT("Bite (LMB) juvenile chromis & swallow (RMB), then hunt chromis.");
    case EFirstMealGoal::ScavengeCatch:
        return TEXT("Bite carcass (LMB) to tear flesh, then swallow (RMB).");
    case EFirstMealGoal::ContestCatch:
        return TEXT("Rival contesting catch! Fight, eat, or hide at green shelter.");
    case EFirstMealGoal::Complete:
    default:
        return TEXT("Digest your meal to grow to Stage 2.");
    }
}

void ANurseryPreviewMode::BeginPlay()
{
    Super::BeginPlay();
    LoadProgress();
    UWorld* World = GetWorld();
    BuildSeabed(World);

    UStaticMesh* Rock = FindMesh(TEXT("/Game/Imported/Reef/LimestoneBoulder.LimestoneBoulder"),
        TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    UStaticMesh* Coral = FindMesh(TEXT("/Game/Imported/Reef/Staghorn.Staghorn"),
        TEXT("/Engine/BasicShapes/Cone.Cone"));
    UStaticMesh* Shelf = FindMesh(TEXT("/Game/Imported/Reef/LimestoneShelf.LimestoneShelf"));
    UStaticMesh* Plate = FindMesh(TEXT("/Game/Imported/Reef/PlateCoral.PlateCoral"));
    UStaticMesh* Sponge = FindMesh(TEXT("/Game/Imported/Reef/TubeSponges.TubeSponges"));
    UStaticMesh* Grass = FindMesh(TEXT("/Game/Imported/Reef/Seagrass.Seagrass"));
    UStaticMesh* Kelp = FindMesh(TEXT("/Game/Imported/Reef/Kelp.Kelp"));

    const TCHAR* CoralColors[] = {
        TEXT("/Game/Imported/Materials/M_NurseryCoralWarm.M_NurseryCoralWarm"),
        TEXT("/Game/Imported/Materials/M_NurseryCoralViolet.M_NurseryCoralViolet"),
        TEXT("/Game/Imported/Materials/M_NurseryCoralAqua.M_NurseryCoralAqua")
    };
    const TCHAR* Green = TEXT("/Game/Imported/Materials/M_NurseryKelp.M_NurseryKelp");
    const TCHAR* Limestone = TEXT("/Game/Imported/Materials/M_NurseryLimestone.M_NurseryLimestone");
    const FVector2D Formations[] = {
        {-1200,-700},{-900,700},{-300,-800},{0,800},{800,-1300},{900,1200},
        {1700,-1800},{1600,1800},{2500,-900},{2600,1000},{3400,100},
        {-1400,-2200},{-1100,2400},{500,-2700},{500,2700},{2300,-2600},
        {2300,2900},{-2700,-1600},{-2600,1600}
    };
    FRandomStream Random(731);
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Formations); ++Index)
    {
        const FVector2D Centre = Formations[Index];
        const double Scale = Index < 4 ? 1. : 1.6;
        UStaticMesh* Base = Index % 2 ? Rock : Shelf;
        const FVector Crest(Centre.X, Centre.Y, Seabed(Centre.X, Centre.Y) - 22);
        ApplyMaterial(PlaceMesh(World, Base, Crest, ScaleToSize(Base, FVector(290, 250, 185) * Scale),
            FRotator(0, Random.FRandRange(0, 360), 0)), Limestone);

        for (int32 Patch = 0; Patch < 12; ++Patch)
        {
            const double Angle = (Patch + Random.FRandRange(-.32f, .32f)) * UE_TWO_PI / 12;
            const double Distance = Random.FRandRange(130, 335) * Scale;
            const double X = Centre.X + FMath::Cos(Angle) * Distance;
            const double Y = Centre.Y + FMath::Sin(Angle) * Distance;
            const FVector Soil(X, Y, Seabed(X, Y) - 10);
            UStaticMesh* Types[] = {Rock, Shelf, Coral, Plate, Sponge, Grass};
            const int32 Type = (Patch + 2 * Index) % UE_ARRAY_COUNT(Types);
            UStaticMesh* Mesh = Types[Type];
            const double Size = Random.FRandRange(58, 146) * FMath::Sqrt(Scale);
            ApplyMaterial(PlaceMesh(World, Mesh, Soil, ScaleToSize(Mesh, FVector(Size, Size, Size * (Type == 5 ? .67 : 1.05))),
                FRotator(0, Random.FRandRange(0, 360), 0), Type != 5),
                Type < 2 ? Limestone : Type == 5 ? Green : CoralColors[(Index + Patch) % 3]);
        }

        if (Index % 2 == 0)
        {
            const FVector2D Site = Centre + FVector2D(140, 150);
            ApplyMaterial(PlaceMesh(World, Kelp, FVector(Site.X, Site.Y, Seabed(Site.X, Site.Y) - 6),
                ScaleToSize(Kelp, FVector(130, 120, 225) * Scale), FRotator(0, Index * 19, 0), false), Green);
        }
    }

    // Glowing bioluminescent reef motes clustered around the 19 formations (1 draw call, matching Unity BuildReefGlow).
    {
        AActor* GlowActor = World->SpawnActor<AActor>();
        UInstancedStaticMeshComponent* GlowISM = NewObject<UInstancedStaticMeshComponent>(GlowActor);
        GlowActor->SetRootComponent(GlowISM);
        GlowISM->RegisterComponent();
        GlowISM->SetStaticMesh(FindMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere")));
        GlowISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        GlowISM->SetCastShadow(false);
        ApplyMaterialToComponent(GlowISM, BeaconMaterialPath);
        FRandomStream GlowRand(483);
        for (int32 Group = 0; Group < UE_ARRAY_COUNT(Formations); ++Group)
        {
            for (int32 Mote = 0; Mote < 10; ++Mote)
            {
                const float Angle = GlowRand.FRandRange(0.f, UE_TWO_PI);
                const float Offset = GlowRand.FRandRange(85.f, 380.f);
                const double X = Formations[Group].X + FMath::Cos(Angle) * Offset;
                const double Y = Formations[Group].Y + FMath::Sin(Angle) * Offset;
                const double Z = Seabed(X, Y) + GlowRand.FRandRange(45.f, 195.f);
                const float Size = GlowRand.FRandRange(0.032f, 0.072f);
                GlowISM->AddInstance(FTransform(FRotator::ZeroRotator, FVector(X, Y, Z), FVector(Size)));
            }
        }
    }

    const FVector2D Cliffs[] = {
        {-120,-960},{310,-1220},{420,940},{850,1380},
        {1710,-1640},{2460,960},{3240,200}
    };
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Cliffs); ++Index)
    {
        const FVector2D Site = Cliffs[Index];
        const double Height = 395 + Index * 53;
        const double Bed = Seabed(Site.X, Site.Y);
        ApplyMaterial(PlaceMesh(World, Rock, FVector(Site.X, Site.Y, Bed - 42),
            ScaleToSize(Rock, FVector(470, 420, Height)), FRotator(0, Index * 71, 0)), Limestone);
        ApplyMaterial(PlaceMesh(World, Shelf, FVector(Site.X - 43, Site.Y + 25, Bed + Height * .42),
            ScaleToSize(Shelf, FVector(390, 270, 110)), FRotator(0, Index * 33, 0)), Limestone);
    }

    // Hideout behind the southwest reef formation (matches Unity hideout (-11.2, -7.15, -11.3)).
    HideoutLocation = FVector(-1130.0, -1120.0, Seabed(-1130.0, -1120.0) + 125.0);
    AStaticMeshActor* Beacon = PlaceMesh(World, FindMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere")),
        HideoutLocation, FVector(0.55f), FRotator::ZeroRotator, false);
    ApplyMaterial(Beacon, BeaconMaterialPath);
    Beacon->SetActorHiddenInGame(true);
    HideoutBeacon = Beacon;

    // Deep reef den for Stage 3 -> Stage 4 claim (matches Unity denPoint (-9.2, -6.7, 17.5)).
    DenLocation = FVector(1750.0, -920.0, Seabed(1750.0, -920.0) + 135.0);
    AStaticMeshActor* DenMarker = PlaceMesh(World, FindMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere")),
        DenLocation, FVector(0.68f), FRotator::ZeroRotator, false);
    ApplyMaterial(DenMarker, DenBeaconMaterialPath);
    DenMarker->SetActorHiddenInGame(true);
    DenBeacon = DenMarker;

    // Clownfish primary & reserve shelter nests (matches Unity NestPoint & reserveNest).
    PrimaryNestLocation = FVector(-1040.0, -75.0, FMath::Max(Seabed(-1040.0, -75.0) + 75.0, -445.0));
    ReserveNestLocation = FVector(-1360.0, -460.0, FMath::Max(Seabed(-1360.0, -460.0) + 75.0, -465.0));
    ActiveNestLocation = PrimaryNestLocation;
    AStaticMeshActor* NestMarker = PlaceMesh(World, FindMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere")),
        ActiveNestLocation, FVector(0.48f), FRotator::ZeroRotator, false);
    ApplyMaterial(NestMarker, BeaconMaterialPath);
    NestMarker->SetActorHiddenInGame(true);
    NestBeacon = NestMarker;

    PopulateCreatures();
    BuildMarineSnow();
    BuildBubbleVents();
    BuildShelterSwimThrough();
    BuildWhaleShark();
    BuildMapLandmarkProps();

    AStaticMeshActor* Water = PlaceMesh(World, FindMesh(TEXT("/Engine/BasicShapes/Plane.Plane")),
        FVector(0, 0, 100), FVector(130, 130, 1), FRotator(180, 0, 0), false);
    Water->GetStaticMeshComponent()->SetCastShadow(false);
    ApplyMaterial(Water, WaterPath);

    World->SpawnActor<ASkyAtmosphere>();
    ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(-46, -32, 0));
    auto* SunLight = CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
    SunLight->SetMobility(EComponentMobility::Movable);
    SunLight->SetIntensity(10.5f);
    SunLight->SetLightColor(FLinearColor(1.f, .91f, .78f));
    SunLight->SetAtmosphereSunLight(true);
    SunLight->SetCastVolumetricShadow(true);
    SunLight->SetVolumetricScatteringIntensity(4.1f);
    SunLight->SetEnableLightShaftOcclusion(true);
    SunLight->SetEnableLightShaftBloom(true);
    SunLight->SetOcclusionMaskDarkness(.28f);
    SunLight->SetOcclusionDepthRange(1500.f);
    SunLight->SetBloomScale(.30f);
    SunLight->SetBloomThreshold(1.4f);
    SunLight->SetBloomMaxBrightness(5.f);
    SunLight->SetBloomTint(FColor(186, 229, 240));
    SunLightComp = SunLight;

    ASkyLight* Sky = World->SpawnActor<ASkyLight>();
    Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Sky->GetLightComponent()->SetIntensity(.39f);
    SkyLightComp = Sky->GetLightComponent();

    AExponentialHeightFog* FogActor = World->SpawnActor<AExponentialHeightFog>(FVector(0, 0, 100), FRotator::ZeroRotator);
    UExponentialHeightFogComponent* Fog = FogActor->GetComponent();
    Fog->SetFogDensity(.027f);
    Fog->SetFogHeightFalloff(.065f);
    Fog->SetFogInscatteringColor(FLinearColor(.011f, .086f, .115f));
    Fog->SetVolumetricFog(true);
    Fog->SetVolumetricFogAlbedo(FLinearColor(.19f, .52f, .63f).ToFColor(true));
    Fog->SetVolumetricFogScatteringDistribution(.70f);
    Fog->SetVolumetricFogExtinctionScale(1.10f);
    Fog->SetVolumetricFogDistance(7200.f);
    FogComp = Fog;

    if (FParse::Param(FCommandLine::Get(), TEXT("NurserySmoke")))
    {
        RunSmokeTest();
    }
}

void ANurseryPreviewMode::PopulateCreatures()
{
    for (FReefFish& Fish : ReefFish)
        if (AStaticMeshActor* Actor = Fish.Actor.Get())
            Actor->Destroy();
    ReefFish.Reset();

    for (FEdibleMorsel& Morsel : Morsels)
        if (AStaticMeshActor* Actor = Morsel.Actor.Get())
            Actor->Destroy();
    Morsels.Reset();

    for (FBloodPlume& Plume : BloodPlumes)
        if (AStaticMeshActor* Actor = Plume.Actor.Get())
            Actor->Destroy();
    BloodPlumes.Reset();
    DamagePopups.Reset();
    ClearBrood();

    FirstGoal = EFirstMealGoal::HuntFirstMeal;
    NestState = ENestState::Empty;
    ActiveNestLocation = PrimaryNestLocation;
    FirstCatchIndex = INDEX_NONE;
    ScavengerIndex = INDEX_NONE;
    DenGuardIndex = INDEX_NONE;
    MorayIndex = INDEX_NONE;
    bPlayerThreatened = false;
    HeldFishIndex = INDEX_NONE;
    HoldClampTimer = 0.f;
    BroodFed = 0;
    Provisions = 0;
    ForageIndex = 0;
    DenHoldTime = 0.f;
    TimedRemaining = NurseryRules::TimedRoundDurationSeconds;
    EggTime = 0.f;
    NestExposure = 0.f;
    ForageTimer = 5.f;
    SchoolAlarmTime = 0.f;
    BloodScentTime = 0.f;
    PreyRefillTimer = 8.f;
    bNestUnderThreat = false;
    bRoundWon = false;
    bRoundLost = false;

    FRandomStream Random(731);

    // 3 Juvenile chromis right ahead of Coral hind HuntStart (for immediate first swallow-whole meal).
    const FVector HuntStart = GetHuntStartLocation();
    for (int32 Index = 0; Index < 3; ++Index)
    {
        const FVector Point(
            HuntStart.X + 132.0 + Index * 54.0,
            HuntStart.Y + 86.0 + Index * 53.0,
            HuntStart.Z + 8.0 + Index * 12.0);
        SpawnFish(ENurserySpecies::JuvenileChromis, Point, Point, 0, Index * 0.22f);
    }

    // 40 Blue-green chromis across 5 schools (school 1 sits in HuntingLane right beyond juveniles).
    const FVector Homes[] = {
        {-580, -210, -370},
        {-295, -390, -337},
        {310, 320, -295},
        {850, 15, -328},
        {1860, -510, -487}
    };
    for (int32 Index = 0; Index < 40; ++Index)
    {
        const int32 Group = Index / 8;
        const FVector Point = Homes[Group] + FVector(
            Random.FRandRange(-115, 115),
            Random.FRandRange(-105, 105),
            Random.FRandRange(-52, 52));
        SpawnFish(ENurserySpecies::Chromis, Point, Homes[Group], Group + 1,
            static_cast<float>(Random.FRandRange(0, UE_TWO_PI)));
    }

    // Rival predator (scavenger) patrolling near (200, 200, -450), or closer to nursery for Clownfish.
    const FVector RivalHome = ActiveSpecies == EPlayerSpecies::Clownfish
        ? FVector(-550.0, 320.0, -415.0)
        : FVector(200.0, 200.0, -450.0);
    ScavengerIndex = SpawnFish(ENurserySpecies::RivalPredator, RivalHome, RivalHome, 99, 0.f, true, false);

    // Den guard patrolling the deep reef den (matches Unity i==67 at denPoint).
    const FVector GuardHome = DenLocation + FVector(65.0, 150.0, 28.0);
    DenGuardIndex = SpawnFish(ENurserySpecies::RivalPredator, GuardHome, DenLocation, 100, 1.4f, false, true);

    // Place the moray along an open approach on the edge of the outer reef formation.
    FVector Crevice(2070.0, -1800.0, Seabed(2070.0, -1800.0) + 135.0);
    while (Crevice.Z < -190.0 && BlocksSight(Crevice, Crevice + FVector(240.0, 0.0, 0.0)))
        Crevice.Z += 40.0;
    MorayIndex = SpawnFish(ENurserySpecies::Moray, Crevice, Crevice, 102, 2.3f);

    // Outer Reef Open-Water Apex Hunters: Great Barracuda & Blacktip Reef Shark!
    SpawnFish(ENurserySpecies::Barracuda, FVector(1950.0, 950.0, -340.0), FVector(1950.0, 950.0, -340.0), 103, 0.5f);
    SpawnFish(ENurserySpecies::ReefShark, FVector(2720.0, -280.0, -490.0), FVector(2720.0, -280.0, -490.0), 104, 1.8f);

    // Map 2 (Abyssal Drop-Off): Extra Apex Sharks, Barracuda Pack, and Deep Trench Moray!
    if (ActiveMap == ENurseryMap::AbyssalDropOff)
    {
        SpawnFish(ENurserySpecies::ReefShark, FVector(920.0, 1420.0, -420.0), FVector(920.0, 1420.0, -420.0), 105, 4.1f);
        SpawnFish(ENurserySpecies::Barracuda, FVector(-120.0, -1280.0, -360.0), FVector(-120.0, -1280.0, -360.0), 106, 2.2f);
        SpawnFish(ENurserySpecies::Barracuda, FVector(1150.0, -1100.0, -390.0), FVector(1150.0, -1100.0, -390.0), 107, 5.0f);
        SpawnFish(ENurserySpecies::Moray, FVector(650.0, 1180.0, Seabed(650.0, 1180.0) + 140.0),
            FVector(650.0, 1180.0, Seabed(650.0, 1180.0) + 140.0), 108, 3.7f);
    }

    // Initial zooplankton patches near clownfish shelter (matches Unity ResetDive).
    SpawnMorsel(FVector(-1065.0, -25.0, -380.0), EFoodKind::Plankton);
    for (int32 Forage = 0; Forage < 5; ++Forage)
        DropPlanktonForage();

    UpdateBeacons(nullptr);
}

void ANurseryPreviewMode::RestartRound(ANurserySwimmer* Player)
{
    PopulateCreatures();
    if (Player)
    {
        Player->ResetToStart(GetStartLocationFor(ActiveSpecies), ActiveSpecies);
        UpdateBeacons(Player);
    }
}

void ANurseryPreviewMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const float RawFrameMs = DeltaSeconds * 1000.f;
    SmoothedFrameMs = FMath::Lerp(SmoothedFrameMs, RawFrameMs, 0.08f);
    if (RawFrameMs < 250.f)
        WorstFrameMs = FMath::Max(WorstFrameMs, RawFrameMs);

    if (SessionState == ENurserySessionState::Paused)
        return;

    const float Dt = FMath::Min(.05f, DeltaSeconds);
    SchoolAlarmTime = FMath::Max(0.f, SchoolAlarmTime - Dt);
    BloodScentTime = FMath::Max(0.f, BloodScentTime - Dt);

    ANurserySwimmer* Player = nullptr;
    if (const APlayerController* Controller = GetWorld()->GetFirstPlayerController())
        Player = Cast<ANurserySwimmer>(Controller->GetPawn());

    UpdateUnderwaterAtmosphere(Player);
    AdvanceBubbleVents(Dt);
    AdvanceWhaleShark(Dt);
    if (SessionState == ENurserySessionState::Title)
    {
        AdvanceSchool(Dt, nullptr);
        AdvanceMarineSnow(Dt, Player);
        return;
    }

    AdvanceSchool(Dt, Player);
    AdvanceHeldPrey(Dt, Player);
    PullSuctionFood(Dt, Player);
    AdvanceMorsels(Dt);
    AdvanceBloodPlumes(Dt);
    AdvancePopups(Dt);
    if (Player && (Player->IsSprinting() || Player->IsBiteActive()))
    {
        BubbleTimer -= Dt;
        if (BubbleTimer <= 0.f)
        {
            BubbleTimer = 0.09f;
            SpawnSprintBubble(Player->GetActorLocation() - Player->GetAimDirection() * 38.f);
        }
    }
    RefillPreyIfLow(Dt);
    AdvanceDen(Dt, Player);
    AdvanceBrood(Dt, Player);
    AdvanceTimedClock(Dt, Player);
    AdvanceMarineSnow(Dt, Player);
    UpdateBeacons(Player);

    if (Player && FirstGoal == EFirstMealGoal::ContestCatch)
    {
        const bool bCatchGone = !ReefFish.IsValidIndex(FirstCatchIndex) || ReefFish[FirstCatchIndex].bRemoved
            || ReefFish[FirstCatchIndex].Portions <= 0;
        if (bCatchGone || IsPlayerHiddenAtHideout(Player->GetActorLocation()))
        {
            FirstGoal = EFirstMealGoal::Complete;
            if (ReefFish.IsValidIndex(ScavengerIndex))
                ReefFish[ScavengerIndex].bContesting = false;
            UpdateBeacons(Player);
        }
    }
}

void ANurseryPreviewMode::AdvanceBloodPlumes(float DeltaSeconds)
{
    for (int32 Index = BloodPlumes.Num() - 1; Index >= 0; --Index)
    {
        FBloodPlume& Plume = BloodPlumes[Index];
        Plume.Age += DeltaSeconds;
        AStaticMeshActor* Actor = Plume.Actor.Get();
        if (!Actor || Plume.Age >= Plume.Lifetime)
        {
            if (Actor) Actor->Destroy();
            BloodPlumes.RemoveAtSwap(Index);
            continue;
        }
        const float T = Plume.Age / Plume.Lifetime;
        Actor->AddActorWorldOffset(Plume.Drift * DeltaSeconds * (1.f - T * 0.6f));
        Actor->SetActorScale3D(FVector(FMath::Lerp(0.10f, 0.28f, T) * (1.f - T * 0.65f)));
    }
}

void ANurseryPreviewMode::RefillPreyIfLow(float DeltaSeconds)
{
    PreyRefillTimer -= DeltaSeconds;
    if (PreyRefillTimer > 0.f)
        return;
    PreyRefillTimer = 8.f;

    int32 LivingChromis = 0;
    for (const FReefFish& Fish : ReefFish)
    {
        if (!Fish.bRemoved && !Fish.bDead
            && (Fish.Species == ENurserySpecies::Chromis || Fish.Species == ENurserySpecies::JuvenileChromis))
        {
            ++LivingChromis;
        }
    }
    if (LivingChromis >= NurseryRules::PreyRefillFloor)
        return;

    const FVector OuterHomes[] = {{310, 320, -295}, {850, 15, -328}, {1860, -510, -487}};
    for (int32 Spawned = 0; Spawned < 4; ++Spawned)
    {
        const int32 Pick = Spawned % UE_ARRAY_COUNT(OuterHomes);
        const FVector Pos = OuterHomes[Pick] + FVector(
            FMath::FRandRange(-120.f, 120.f),
            FMath::FRandRange(-120.f, 120.f),
            FMath::FRandRange(-45.f, 45.f));
        SpawnFish(ENurserySpecies::Chromis, Pos, OuterHomes[Pick], Pick + 3, FMath::FRandRange(0.f, UE_TWO_PI));
    }
}

void ANurseryPreviewMode::AdvanceDen(float DeltaSeconds, ANurserySwimmer* Player)
{
    if (DiveMode != ENurseryDiveMode::Nursery || !Player || Player->IsClownfish()
        || bRoundWon || Player->GetStage() != 3)
        return;

    const FVector PlayerPos = Player->GetActorLocation();
    const bool bInDen = FVector::DistSquared(PlayerPos, DenLocation) <= FMath::Square(NurseryRules::DenRadiusCm)
        && !BlocksSight(PlayerPos, DenLocation);

    if (!bInDen || !IsDenGuardCleared())
    {
        DenHoldTime = 0.f;
        return;
    }

    // Any active rival predator inside the den resets hold progress (matches Unity UpdateDen).
    for (const FReefFish& Rival : ReefFish)
    {
        if (Rival.bDead || Rival.bRemoved || Rival.Species != ENurserySpecies::RivalPredator
            || Rival.bGuardRetreated || !Rival.Actor.IsValid())
        {
            continue;
        }
        const FVector RivalPos = Rival.Actor->GetActorLocation();
        if (FVector::DistSquared(RivalPos, DenLocation) <= FMath::Square(NurseryRules::DenRadiusCm)
            && !BlocksSight(RivalPos, DenLocation))
        {
            DenHoldTime = 0.f;
            return;
        }
    }

    DenHoldTime += DeltaSeconds;
    if (DenHoldTime >= NurseryRules::DenHoldRequiredSeconds)
    {
        bRoundWon = true;
        bCoralHindCleared = true;
        SaveProgress();
        Player->PromoteToStage(4);
        UpdateBeacons(Player);
    }
}

void ANurseryPreviewMode::AdvanceMorsels(float DeltaSeconds)
{
    int32 PlanktonCount = 0;
    for (int32 Index = Morsels.Num() - 1; Index >= 0; --Index)
    {
        FEdibleMorsel& Morsel = Morsels[Index];
        Morsel.Life -= DeltaSeconds;
        AStaticMeshActor* Actor = Morsel.Actor.Get();
        if (!Actor || Morsel.Life <= 0.f)
        {
            if (Actor) Actor->Destroy();
            Morsels.RemoveAtSwap(Index);
            continue;
        }
        if (Morsel.Kind == EFoodKind::Plankton)
        {
            ++PlanktonCount;
            Actor->AddActorWorldRotation(FRotator(0.f, DeltaSeconds * 12.f, 0.f));
            continue;
        }
        FVector Pos = Actor->GetActorLocation();
        Pos.Z = FMath::Max(Seabed(Pos.X, Pos.Y) + 18.0, Pos.Z - DeltaSeconds * 8.0);
        Actor->SetActorLocation(Pos);
        Actor->AddActorWorldRotation(FRotator(0.f, DeltaSeconds * 18.f, 0.f));
    }

    ForageTimer -= DeltaSeconds;
    if (ForageTimer <= 0.f && PlanktonCount < 8)
    {
        DropPlanktonForage();
        ForageTimer = 6.f;
    }
}

void ANurseryPreviewMode::AdvancePopups(float DeltaSeconds)
{
    for (int32 Index = DamagePopups.Num() - 1; Index >= 0; --Index)
    {
        DamagePopups[Index].TimeRemaining -= DeltaSeconds;
        if (DamagePopups[Index].TimeRemaining <= 0.f)
            DamagePopups.RemoveAtSwap(Index);
    }
}

void ANurseryPreviewMode::MoveReefFish(FReefFish& Fish, const FVector& DesiredHeading, float Speed,
    float DeltaSeconds, float TurnRate, float Radius, double FloorClearance, double Ceiling, float RecoilDecay,
    const AActor* AttackTarget)
{
    AStaticMeshActor* Actor = Fish.Actor.Get();
    const FVector Position = Actor->GetActorLocation();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(NurseryFishAvoid), false, Actor);
    if (AttackTarget)
        Query.AddIgnoredActor(AttackTarget);
    const FCollisionShape Shape = FCollisionShape::MakeSphere(Radius);
    const auto ClampToReef = [this, FloorClearance, Ceiling](FVector Point)
    {
        Point.X = FMath::Clamp(Point.X, -3800.0, 3800.0);
        Point.Y = FMath::Clamp(Point.Y, -3800.0, 3800.0);
        Point.Z = FMath::Clamp(Point.Z, Seabed(Point.X, Point.Y) + FloorClearance, Ceiling);
        return Point;
    };

    FVector Direction = DesiredHeading;
    FHitResult Hit;
    const FVector LookAhead = ClampToReef(Position + Direction * FMath::Clamp(Speed * 0.45f, 80.f, 180.f));
    if (GetWorld()->SweepSingleByChannel(Hit, Position, LookAhead, FQuat::Identity, ECC_WorldStatic, Shape, Query))
    {
        FVector Tangent = FVector::VectorPlaneProject(Direction, Hit.Normal).GetSafeNormal();
        if (Tangent.IsNearlyZero())
            Tangent = FVector::VectorPlaneProject(Fish.Heading, Hit.Normal).GetSafeNormal();
        if (Tangent.IsNearlyZero())
            Tangent = FVector::VectorPlaneProject(FVector::UpVector, Hit.Normal).GetSafeNormal();
        Direction = (Tangent + Hit.Normal * 0.45).GetSafeNormal();
    }

    if (Direction.IsNearlyZero())
        Direction = Fish.Heading;
    // A normalized vector lerp can never turn when the desired direction is exactly opposite.
    const FQuat Turn = FQuat::FindBetweenNormals(Fish.Heading, Direction);
    const double TurnFraction = FMath::Clamp(DeltaSeconds * TurnRate, 0.f, 1.f);
    Fish.Heading = FQuat::Slerp(FQuat::Identity, Turn, TurnFraction).RotateVector(Fish.Heading).GetSafeNormal();

    const FVector Next = ClampToReef(Position + (Fish.Heading * Speed + Fish.Recoil) * DeltaSeconds);
    Fish.Recoil = FMath::VInterpTo(Fish.Recoil, FVector::ZeroVector, DeltaSeconds, RecoilDecay);

    if (!GetWorld()->SweepSingleByChannel(Hit, Position, Next, FQuat::Identity, ECC_WorldStatic, Shape, Query))
    {
        Actor->SetActorLocation(Next);
    }
    else
    {
        // Steer out next frame and keep the unblocked part of this movement.
        Fish.Heading = Direction;
        if (!Hit.bStartPenetrating)
            Actor->SetActorLocation(Hit.Location);
    }

    FRotator Facing = Fish.Heading.Rotation();
    Facing.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Facing.Pitch), -40.f, 40.f);
    Facing.Roll = 0.f;
    const float MeshYaw = static_cast<float>(FishYaw(Actor->GetStaticMeshComponent()->GetStaticMesh()));
    Actor->SetActorRotation(FishWorldQuat(Facing, MeshYaw));

    // Apply per-species motion_spec.json cadence on AI Coral Hinds (0.75 Hz cruise -> 1.5 Hz chase).
    if (Fish.Species == ENurserySpecies::CoralHind)
    {
        const FSpeciesProfile& HindProfile = NurseryRules::GetProfile(ENurserySpecies::CoralHind);
        const bool bBurst = Speed > HindProfile.SwimSpeedCm * 1.15f;
        Actor->GetStaticMeshComponent()->SetScalarParameterValueOnMaterials(TEXT("SwimRate"), bBurst ? 9.42f : 4.71f);
        Actor->GetStaticMeshComponent()->SetScalarParameterValueOnMaterials(TEXT("SwimAmp"), bBurst ? 0.90f : 0.55f);
    }
}

void ANurseryPreviewMode::SpawnKillBurst(const FVector& Location)
{
    // Dramatic radial burst of crimson mist + rising impact bubbles on predator kill!
    for (int32 i = 0; i < 4; ++i)
    {
        const float Ang = i * (UE_TWO_PI / 4.f) + FMath::FRandRange(-0.35f, 0.35f);
        const FVector Offset(FMath::Cos(Ang) * 18.f, FMath::Sin(Ang) * 18.f, FMath::FRandRange(-6.f, 12.f));
        SpawnBloodPlume(Location + Offset);
        SpawnSprintBubble(Location + Offset * 0.8f);
    }
}

void ANurseryPreviewMode::BuildWhaleShark()
{
    UWorld* World = GetWorld();
    if (!World)
        return;
    UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, WhaleSharkMeshPath);
    if (!Mesh)
        return;
    const float Scale = static_cast<float>(ScaleToLength(Mesh, 880.0));
    const float MeshYaw = static_cast<float>(FishYaw(Mesh));
    WhaleSharkPhase = 0.65f;
    const FVector StartPos(FMath::Cos(WhaleSharkPhase) * 2350.0, FMath::Sin(WhaleSharkPhase) * 1850.0, -195.0);
    AStaticMeshActor* Shark = PlaceMesh(World, Mesh, StartPos, FVector(Scale),
        FishWorldQuat(FRotator::ZeroRotator, MeshYaw).Rotator(), false);
    Shark->GetStaticMeshComponent()->SetCastShadow(true);
    WhaleSharkActor = Shark;
}

void ANurseryPreviewMode::AdvanceWhaleShark(float DeltaSeconds)
{
    AStaticMeshActor* Shark = WhaleSharkActor.Get();
    if (!Shark)
        return;
    // Slow majestic 95-second orbit high across the sunlit Andaman reef canopy!
    WhaleSharkPhase = FMath::Fmod(WhaleSharkPhase + DeltaSeconds * 0.065f, UE_TWO_PI);
    const double Rx = 2350.0;
    const double Ry = 1850.0;
    const FVector Pos(
        FMath::Cos(WhaleSharkPhase) * Rx,
        FMath::Sin(WhaleSharkPhase) * Ry,
        -195.0 + 38.0 * FMath::Sin(WhaleSharkPhase * 2.0));
    const FVector Tangent(
        -FMath::Sin(WhaleSharkPhase) * Rx,
        FMath::Cos(WhaleSharkPhase) * Ry,
        76.0 * FMath::Cos(WhaleSharkPhase * 2.0));
    FRotator Facing = Tangent.GetSafeNormal().Rotation();
    Facing.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Facing.Pitch), -12.f, 12.f);
    Facing.Roll = -6.5f;
    const float MeshYaw = static_cast<float>(FishYaw(Shark->GetStaticMeshComponent()->GetStaticMesh()));
    Shark->SetActorLocationAndRotation(Pos, FishWorldQuat(Facing, MeshYaw));
}

bool ANurseryPreviewMode::IsWhaleSharkOverhead(const ANurserySwimmer* Player) const
{
    const AStaticMeshActor* Shark = WhaleSharkActor.Get();
    if (!Shark || !Player)
        return false;
    const FVector Diff = Shark->GetActorLocation() - Player->GetActorLocation();
    return Diff.Size2D() < 1650.0 && Diff.Z > 40.0;
}

void ANurseryPreviewMode::BuildMapLandmarkProps()
{
    for (TWeakObjectPtr<AActor>& Prop : AbyssPropActors)
        if (AActor* A = Prop.Get())
            A->Destroy();
    AbyssPropActors.Reset();

    if (ActiveMap != ENurseryMap::AbyssalDropOff || !GetWorld())
        return;

    // Dramatic Subnautica-style Abyssal Drop-Off volcanic basalt monolith spires + towering bioluminescent corals & kelp!
    UWorld* World = GetWorld();
    UStaticMesh* Boulder = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Imported/Reef/LimestoneBoulder.LimestoneBoulder"));
    UStaticMesh* Stag = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Imported/Reef/Staghorn.Staghorn"));
    UStaticMesh* Plate = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Imported/Reef/PlateCoral.PlateCoral"));
    UStaticMesh* Kelp = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Imported/Reef/Kelp.Kelp"));
    const TCHAR* RockMat = TEXT("/Game/Imported/Materials/M_NurseryLimestone.M_NurseryLimestone");
    const TCHAR* VioletMat = TEXT("/Game/Imported/Materials/M_NurseryCoralViolet.M_NurseryCoralViolet");
    const TCHAR* AquaMat = TEXT("/Game/Imported/Materials/M_NurseryCoralAqua.M_NurseryCoralAqua");
    const TCHAR* KelpMat = TEXT("/Game/Imported/Materials/M_NurseryKelp.M_NurseryKelp");

    const FVector2D Spires[] = {
        {-1150, 920}, {420, 1280}, {-350, -1350}, {1320, -1240},
        {2150, 740}, {-1850, -420}, {2450, -1180}, {140, 1980}
    };
    for (int32 i = 0; i < UE_ARRAY_COUNT(Spires); ++i)
    {
        const double X = Spires[i].X;
        const double Y = Spires[i].Y;
        const double BaseZ = Seabed(X, Y);
        if (Boulder)
        {
            // Tall monolithic basalt canyon pillar rising toward the twilight canopy.
            AStaticMeshActor* Pillar = PlaceMesh(World, Boulder, FVector(X, Y, BaseZ + 90.0),
                FVector(1.8f, 1.8f, 4.4f), FRotator(0.f, i * 47.f, 0.f), true);
            ApplyMaterial(Pillar, RockMat);
            AbyssPropActors.Add(Pillar);
        }
        if (Stag)
        {
            AStaticMeshActor* BioCrown = PlaceMesh(World, Stag, FVector(X, Y, BaseZ + 420.0),
                FVector(1.45f), FRotator(0.f, i * 62.f, 0.f), false);
            ApplyMaterial(BioCrown, (i % 2 == 0) ? VioletMat : AquaMat);
            AbyssPropActors.Add(BioCrown);
        }
        if (Plate)
        {
            AStaticMeshActor* Shelf = PlaceMesh(World, Plate, FVector(X + 95.0, Y - 70.0, BaseZ + 220.0),
                FVector(1.35f), FRotator(0.f, i * 35.f, 0.f), false);
            ApplyMaterial(Shelf, (i % 2 == 0) ? AquaMat : VioletMat);
            AbyssPropActors.Add(Shelf);
        }
        if (Kelp)
        {
            AStaticMeshActor* TallKelp = PlaceMesh(World, Kelp, FVector(X - 110.0, Y + 85.0, BaseZ - 15.0),
                FVector(1.4f, 1.4f, 2.5f), FRotator(0.f, i * 29.f, 0.f), false);
            ApplyMaterial(TallKelp, KelpMat);
            AbyssPropActors.Add(TallKelp);
        }
    }
}

void ANurseryPreviewMode::BuildShelterSwimThrough()
{
    // Port of #118 size-gated limestone swim-through tunnel beside the clownfish nest.
    // Mouth diameter = 64cm: stage-1 clownfish (radius 25.6cm) darts cleanly through,
    // while every coral hind predator (radius >= 32.6cm) is physically blocked at the mouth.
    UWorld* World = GetWorld();
    if (!World)
        return;

    constexpr int32 Slices = 14;
    constexpr int32 Sides = 28;
    constexpr double HullInset = 50.0;
    constexpr double Wall = 24.0;

    const FVector Start = SwimThroughShelterEnd;
    const FVector End = SwimThroughOpenEnd;
    const double Length = FVector::Dist(Start, End);
    const FVector Along = (End - Start) / Length;
    const FVector Across = FVector::CrossProduct(FVector::UpVector, Along).GetSafeNormal();

    FRandomStream Rng(118);
    TArray<double> Ribs;
    Ribs.SetNum(Sides);
    for (int32 j = 0; j < Sides; ++j)
        Ribs[j] = Rng.FRandRange(0.88f, 1.14f);

    const auto Bore = [](double T, double Angle) -> FVector2D
    {
        const double Edge = FMath::Clamp(FMath::Min(T, 1.0 - T) / 0.35, 0.0, 1.0);
        const double Open = Edge * Edge * (3.0 - 2.0 * Edge);
        const double Wobble = 1.0 + 0.05 * Open * FMath::Sin(Angle * 3.0 + T * 12.6);
        const double HalfW = FMath::Lerp(SwimThroughMouthWidth * 0.5, 68.0, Open);
        const double HalfH = FMath::Lerp(62.0, 100.0, Open);
        return FVector2D(FMath::Cos(Angle) * HalfW, FMath::Sin(Angle) * HalfH) * Wobble;
    };

    TArray<FVector> Verts;
    TArray<int32> Tris;
    TArray<FVector2D> UVs;

    auto AddVert = [&](const FVector& P) -> int32
    {
        const int32 Idx = Verts.Num();
        Verts.Add(P);
        UVs.Add(FVector2D(P.X * 0.005, P.Z * 0.005));
        return Idx;
    };
    auto AddQuad = [&](int32 A, int32 B, int32 C, int32 D, const FVector& Outward)
    {
        const FVector N = FVector::CrossProduct(Verts[B] - Verts[A], Verts[C] - Verts[A]);
        // Unreal front-facing winding is CW when viewed from outside (cross(B-A, C-A) points inward/LHS).
        if (FVector::DotProduct(N, Outward) <= 0.0)
        {
            Tris.Add(A); Tris.Add(B); Tris.Add(C);
            Tris.Add(A); Tris.Add(C); Tris.Add(D);
        }
        else
        {
            Tris.Add(A); Tris.Add(D); Tris.Add(C);
            Tris.Add(A); Tris.Add(C); Tris.Add(B);
        }
    };

    TArray<FVector> InnerPos;
    TArray<int32> InnerIdx;
    TArray<int32> OuterIdx;
    InnerPos.SetNum((Slices + 1) * Sides);
    InnerIdx.SetNum((Slices + 1) * Sides);
    OuterIdx.SetNum((Slices + 1) * Sides);
    auto At = [&](int32 i, int32 j) { return i * Sides + j; };

    for (int32 i = 0; i <= Slices; ++i)
    {
        const double S = static_cast<double>(i) / Slices;
        const FVector Centre = FMath::Lerp(Start, End, S);
        const double HullAt = FMath::Lerp(HullInset, Length - HullInset, S);
        const FVector Hull = Start + Along * HullAt;
        const double Depth = FMath::Max(60.0, Centre.Z - (Seabed(Hull.X, Hull.Y) - 35.0));
        const double Taper = 0.6 + 0.4 * FMath::Sqrt(FMath::Max(0.0, FMath::Sin(UE_DOUBLE_PI * S)));

        for (int32 j = 0; j < Sides; ++j)
        {
            const double Angle = (j * UE_DOUBLE_TWO_PI) / Sides;
            const double C = FMath::Cos(Angle);
            const double Sn = FMath::Sin(Angle);
            const FVector2D B = Bore(S, Angle);
            const FVector InP = Centre + Across * B.X + FVector::UpVector * B.Y;
            InnerPos[At(i, j)] = InP;

            const double Noise = 0.9 + 0.2 * (0.5 + 0.5 * FMath::Sin(i * 1.45 + 3.1) * FMath::Cos(j * 1.17 + 7.7));
            const double Rib = Ribs[j] * Taper * Noise;
            FVector2D Shell(
                C * 145.0 * Rib * (1.0 + 0.45 * FMath::Max(0.0, -Sn)),
                Sn >= 0.0 ? Sn * 115.0 * Rib : -FMath::Pow(-Sn, 0.55) * Depth);
            const double Least = Bore(HullAt / Length, Angle).Size() + Wall;
            if (Shell.Size() < Least)
                Shell = Shell.GetSafeNormal() * Least;

            const FVector OutP = Hull + Across * Shell.X + FVector::UpVector * Shell.Y;
            InnerIdx[At(i, j)] = AddVert(InP);
            OuterIdx[At(i, j)] = AddVert(OutP);
        }
    }

    for (int32 i = 0; i < Slices; ++i)
    {
        const FVector Centre = FMath::Lerp(Start, End, (i + 0.5) / Slices);
        for (int32 j = 0; j < Sides; ++j)
        {
            const int32 k = (j + 1) % Sides;
            const FVector InMid = (InnerPos[At(i, j)] + InnerPos[At(i + 1, k)]) * 0.5;
            const FVector OutMid = (Verts[OuterIdx[At(i, j)]] + Verts[OuterIdx[At(i + 1, k)]]) * 0.5;
            AddQuad(InnerIdx[At(i, j)], InnerIdx[At(i + 1, j)], InnerIdx[At(i + 1, k)], InnerIdx[At(i, k)],
                Centre - InMid);
            AddQuad(OuterIdx[At(i, j)], OuterIdx[At(i + 1, j)], OuterIdx[At(i + 1, k)], OuterIdx[At(i, k)],
                FVector::VectorPlaneProject(OutMid - Centre, Along));
        }
    }

    // Rounded countersink mouths at both ends of the tunnel.
    for (int32 EndSlice : { 0, Slices })
    {
        const FVector Facing = (EndSlice == 0) ? -Along : Along;
        const FVector Mouth = (EndSlice == 0) ? Start : End;
        TArray<int32> Rings;
        Rings.SetNum(5 * Sides);
        auto RAt = [&](int32 r, int32 j) { return r * Sides + j; };
        for (int32 j = 0; j < Sides; ++j)
        {
            const FVector Lip = InnerPos[At(EndSlice, j)];
            const FVector Rim = Verts[OuterIdx[At(EndSlice, j)]];
            const FVector Radial = FVector::VectorPlaneProject(Lip - Mouth, Along).GetSafeNormal();
            const FVector Sink = Lip + Radial * 16.0 + Facing * 8.0;
            Rings[RAt(0, j)] = InnerIdx[At(EndSlice, j)];
            Rings[RAt(1, j)] = AddVert(Sink);
            for (int32 r = 1; r <= 2; ++r)
            {
                const double T = r / 3.0;
                const FVector P = FMath::Lerp(Sink, Rim, T) + Facing * (22.0 * FMath::Sin(UE_DOUBLE_PI * T));
                Rings[RAt(r + 1, j)] = AddVert(P);
            }
            Rings[RAt(4, j)] = OuterIdx[At(EndSlice, j)];
        }
        for (int32 r = 0; r < 4; ++r)
        {
            for (int32 j = 0; j < Sides; ++j)
            {
                const int32 k = (j + 1) % Sides;
                AddQuad(Rings[RAt(r, j)], Rings[RAt(r + 1, j)], Rings[RAt(r + 1, k)], Rings[RAt(r, k)], Facing);
            }
        }
    }

    // Compute smooth per-vertex normals from triangles.
    TArray<FVector> Normals;
    Normals.Init(FVector::ZeroVector, Verts.Num());
    for (int32 t = 0; t + 2 < Tris.Num(); t += 3)
    {
        const FVector N = FVector::CrossProduct(Verts[Tris[t + 2]] - Verts[Tris[t]],
            Verts[Tris[t + 1]] - Verts[Tris[t]]);
        Normals[Tris[t]] += N;
        Normals[Tris[t + 1]] += N;
        Normals[Tris[t + 2]] += N;
    }
    for (FVector& N : Normals)
        N = N.GetSafeNormal();

    AActor* ArchActor = World->SpawnActor<AActor>(FVector::ZeroVector, FRotator::ZeroRotator);
    UProceduralMeshComponent* Rock = NewObject<UProceduralMeshComponent>(ArchActor, TEXT("ShelterSwimThrough"));
    ArchActor->SetRootComponent(Rock);
    Rock->RegisterComponent();
    Rock->bUseComplexAsSimpleCollision = true;
    Rock->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Rock->SetCollisionObjectType(ECC_WorldStatic);
    Rock->SetCollisionResponseToAllChannels(ECR_Block);
    Rock->CreateMeshSection(0, Verts, Tris, Normals, UVs, {}, {}, true);
    if (UMaterialInterface* RockMat = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Imported/Materials/M_NurseryLimestone.M_NurseryLimestone")))
    {
        Rock->SetMaterial(0, RockMat);
    }

    // Crown the shelter arch with a purple reef coral fan (matching #118 visual landmark).
    const FVector Top = FMath::Lerp(Start, End, 0.55) + FVector(0.0, 0.0, 114.0);
    if (UStaticMesh* FanMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Imported/Reef/Staghorn.Staghorn")))
    {
        AStaticMeshActor* Crown = PlaceMesh(World, FanMesh, Top, FVector(0.65f), FRotator(0.f, 18.f, 0.f), false);
        ApplyMaterial(Crown, TEXT("/Game/Imported/Materials/M_NurseryCoralViolet.M_NurseryCoralViolet"));
    }
}

void ANurseryPreviewMode::AdvanceSchool(float DeltaSeconds, ANurserySwimmer* Player)
{
    bPlayerThreatened = false;
    const float Time = GetWorld()->GetTimeSeconds();
    const bool bPlayerIsPredator = Player && !Player->IsClownfish();
    const FVector PlayerLocation = bPlayerIsPredator ? Player->GetActorLocation() : FVector::ZeroVector;

    // Read schoolmates and predators from the same frame, independent of update order.
    struct FFishSnapshot
    {
        FVector Position = FVector::ZeroVector;
        FVector Heading = FVector::ZeroVector;
        bool bAlive = false;
    };
    TArray<FFishSnapshot, TInlineAllocator<64>> Snapshot;
    Snapshot.SetNum(ReefFish.Num());
    for (int32 Index = 0; Index < ReefFish.Num(); ++Index)
    {
        const FReefFish& Fish = ReefFish[Index];
        if (Fish.Actor.IsValid() && !Fish.bDead && !Fish.bRemoved)
            Snapshot[Index] = { Fish.Actor->GetActorLocation(), Fish.Heading, true };
    }

    for (int32 Index = 0; Index < ReefFish.Num(); ++Index)
    {
        FReefFish& Fish = ReefFish[Index];
        if (Fish.bRemoved || Fish.bHeldByPlayer)
            continue;
        AStaticMeshActor* Actor = Fish.Actor.Get();
        if (!Actor)
            continue;

        // Dead carcass: flip on side and sink gently toward seabed.
        if (Fish.bDead)
        {
            Fish.CarcassLife -= DeltaSeconds;
            if (Fish.CarcassLife <= 0.f)
            {
                RemoveFish(Index);
                continue;
            }
            FVector Pos = Actor->GetActorLocation() + Fish.Recoil * DeltaSeconds;
            Fish.Recoil = FMath::VInterpTo(Fish.Recoil, FVector::ZeroVector, DeltaSeconds, 5.f);
            Pos.Z = FMath::Max(Seabed(Pos.X, Pos.Y) + 22.0, Pos.Z - DeltaSeconds * 16.0);
            Actor->SetActorLocation(Pos);
            Fish.CarcassRoll = FMath::FInterpTo(Fish.CarcassRoll, 90.f, DeltaSeconds, 4.f);
            FRotator Pose = Fish.Heading.Rotation();
            Pose.Roll = Fish.CarcassRoll;
            Actor->SetActorRotation(FishWorldQuat(Pose,
                static_cast<float>(FishYaw(Actor->GetStaticMeshComponent()->GetStaticMesh()))));
            continue;
        }

        if (Fish.Species == ENurserySpecies::Moray)
        {
            AdvanceMoray(Fish, DeltaSeconds, Player);
            continue;
        }
        if (Fish.Species == ENurserySpecies::Barracuda || Fish.Species == ENurserySpecies::ReefShark)
        {
            AdvanceOpenPredator(Fish, DeltaSeconds, Player);
            continue;
        }
        if (Fish.bScavenger)
        {
            AdvanceScavenger(Fish, DeltaSeconds, Player);
            continue;
        }
        if (Fish.bDenGuard)
        {
            AdvanceDenGuard(Fish, DeltaSeconds, Player);
            continue;
        }

        const FSpeciesProfile& Profile = NurseryRules::GetProfile(Fish.Species);
        const FVector Position = Actor->GetActorLocation();
        Fish.Fear = FMath::Max(0.f, Fish.Fear - DeltaSeconds);

        constexpr double DetectionRadiusSq = 310.0 * 310.0;
        double ClosestThreatSq = DetectionRadiusSq;
        const auto NoticeThreat = [&](const FVector& Origin)
        {
            const double DistanceSq = FVector::DistSquared(Origin, Position);
            if (DistanceSq < ClosestThreatSq && !BlocksSight(Position, Origin))
            {
                ClosestThreatSq = DistanceSq;
                Fish.LastThreatPosition = Origin;
                Fish.Fear = FMath::Max(Fish.Fear, 0.9f);
            }
        };
        if (bPlayerIsPredator)
            NoticeThreat(PlayerLocation);
        for (const int32 PredatorIndex : { ScavengerIndex, DenGuardIndex, MorayIndex })
        {
            if (Snapshot.IsValidIndex(PredatorIndex) && Snapshot[PredatorIndex].bAlive
                && !ReefFish[PredatorIndex].bGuardRetreated)
            {
                NoticeThreat(Snapshot[PredatorIndex].Position);
            }
        }
        if (ClosestThreatSq == DetectionRadiusSq && Fish.Fear <= 0.f
            && SchoolAlarmTime > 0.f && FVector::DistSquared(SchoolAlarmOrigin, Position) < FMath::Square(420.0)
            && !BlocksSight(Position, SchoolAlarmOrigin))
        {
            Fish.LastThreatPosition = SchoolAlarmOrigin;
            Fish.Fear = 0.9f;
        }
        const bool bFlee = Fish.Fear > 0.f;

        FVector Centre = FVector::ZeroVector, Alignment = FVector::ZeroVector, Separation = FVector::ZeroVector;
        int32 Neighbours = 0;
        for (int32 OtherIndex = 0; OtherIndex < ReefFish.Num(); ++OtherIndex)
        {
            const FFishSnapshot& Other = Snapshot[OtherIndex];
            if (OtherIndex == Index || !Other.bAlive || ReefFish[OtherIndex].School != Fish.School)
                continue;
            const FVector Offset = Other.Position - Position;
            const double Distance = Offset.SizeSquared();
            if (Distance > FMath::Square(265.))
                continue;
            Centre += Offset;
            Alignment += Other.Heading;
            ++Neighbours;
            if (Distance < FMath::Square(68.))
                Separation -= Offset.GetSafeNormal() * (1.0 - FMath::Sqrt(Distance) / 68.0);
        }

        const float Phase = Time * .29f + Fish.School;
        const double OrbitScale = Fish.Species == ENurserySpecies::JuvenileChromis ? 0.35 : 1.0;
        const FVector Lure = Fish.Home + FVector(
            154 * OrbitScale * FMath::Sin(Phase),
            132 * OrbitScale * FMath::Cos(Phase),
            39 * OrbitScale * FMath::Sin(Phase * 1.3f + Fish.Phase));

        FVector Direction = (Lure - Position).GetSafeNormal() + Separation * .82;
        if (Neighbours > 0)
            Direction += (Centre / Neighbours).GetSafeNormal() * .42 + Alignment.GetSafeNormal() * .48;

        if (bFlee)
        {
            const FVector Escape = (Position - Fish.LastThreatPosition).GetSafeNormal();
            if (!Escape.IsNearlyZero())
                Direction = Escape * 2.2 + Separation * .5;
        }
        MoveReefFish(Fish, Direction.GetSafeNormal(), bFlee ? Profile.FleeSpeedCm : Profile.SwimSpeedCm,
            DeltaSeconds, bFlee ? 7.f : 3.f, 12.f, 56.0, -91.0, 6.f);
    }
}

void ANurseryPreviewMode::RunSmokeTest()
{
    const bool bFreeSwimIsDefault = DiveMode == ENurseryDiveMode::FreeSwim;
    DiveMode = ENurseryDiveMode::Nursery; // Run the original nest and den progression checks in Nursery.
    const bool bHasFish = LoadObject<UStaticMesh>(nullptr, ClownfishPath) != nullptr
        && LoadObject<UStaticMesh>(nullptr, CoralHindPath) != nullptr;
    const bool bHasWater = LoadObject<UMaterialInterface>(nullptr, WaterPath) != nullptr;

    // 3 juveniles, 40 chromis, 2 groupers, 1 moray, 1 barracuda, and 1 blacktip reef shark on Andaman Lagoon.
    const bool bPopulationOk = ReefFish.Num() == 48 && ReefFish.IsValidIndex(MorayIndex);
    AStaticMeshActor* SchoolSample = ReefFish[3].Actor.Get();
    const FVector Prior = SchoolSample->GetActorLocation();
    AdvanceSchool(.05f, nullptr);
    const bool bSchoolMoves = !Prior.Equals(SchoolSample->GetActorLocation(), .1);

    // Spawn a headless test Coral hind swimmer for deterministic first-meal verification.
    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    ANurserySwimmer* TestPlayer = GetWorld()->SpawnActor<ANurserySwimmer>(GetHuntStartLocation(), FRotator::ZeroRotator, SpawnParams);

    const FVector FleeOrigin = SchoolSample->GetActorLocation() - FVector(90, 0, 0);
    TestPlayer->SetActorLocation(FleeOrigin);
    const double BeforeFlee = FVector::DistSquared(SchoolSample->GetActorLocation(), FleeOrigin);
    for (int32 Step = 0; Step < 8; ++Step)
        AdvanceSchool(.05f, TestPlayer);
    const bool bSchoolFlees = FVector::DistSquared(SchoolSample->GetActorLocation(), FleeOrigin) > BeforeFlee;

    // 2. Out-of-range bite must create no damage & no flesh morsels.
    const int32 InitialMorsels = Morsels.Num();
    TestPlayer->SetActorLocation(FVector(-3200, 3200, -300));
    const bool bOpenWaterMiss = !ResolvePlayerBite(TestPlayer, TestPlayer->GetActorLocation() + FVector(46, 0, 0), FVector::ForwardVector)
        && Morsels.Num() == InitialMorsels;

    // 3. Rock-blocking check: trace through reef formation 0 (LimestoneShelf/Boulder) and seabed.
    const double RockZ = Seabed(-1200.0, -700.0) + 55.0;
    const bool bReefBlocksSight = BlocksSight(FVector(-1550.0, -700.0, RockZ), FVector(-850.0, -700.0, RockZ));
    const bool bSeabedBlocksSight = BlocksSight(FVector(0.0, 0.0, -100.0), FVector(0.0, 0.0, -1500.0));
    const bool bRockBlocksSight = bReefBlocksSight && bSeabedBlocksSight;

    // 4. First meal step A: Bite Juvenile chromis (index 0) -> kills in 1 bite -> Swallow whole (+0.24 gut).
    FReefFish& Juv = ReefFish[0];
    const FVector JuvPos = Juv.Actor->GetActorLocation();
    TestPlayer->SetActorLocation(JuvPos - FVector(80, 0, 0));
    TestPlayer->SetActorRotation(FRotator::ZeroRotator);
    const bool bKilledJuvenile = ResolvePlayerBite(TestPlayer, JuvPos - FVector(40, 0, 0), FVector::ForwardVector) && Juv.bDead;
    const bool bSwallowedJuvenile = TryPlayerSwallow(TestPlayer) && Juv.bRemoved && FMath::IsNearlyEqual(TestPlayer->GetGut(), 0.24f, 0.01f);

    // 5. First meal step B: Bite normal Chromis (index 4) twice -> kills -> Bite carcass twice -> Tear 2 morsels -> Eat both (+0.30 gut).
    FReefFish& Normal = ReefFish[4];
    const FVector NormPos = Normal.Actor->GetActorLocation();
    TestPlayer->SetActorLocation(NormPos - FVector(80, 0, 0));
    TestPlayer->SetActorRotation(FRotator::ZeroRotator);
    const bool bHit1 = ResolvePlayerBite(TestPlayer, NormPos - FVector(40, 0, 0), FVector::ForwardVector) && !Normal.bDead;
    const bool bHit2 = ResolvePlayerBite(TestPlayer, NormPos - FVector(40, 0, 0), FVector::ForwardVector) && Normal.bDead;
    const bool bTear1 = ResolvePlayerBite(TestPlayer, NormPos - FVector(40, 0, 0), FVector::ForwardVector) && Morsels.Num() == InitialMorsels + 1;
    const bool bRivalAlerted = FirstGoal == EFirstMealGoal::ContestCatch && ReefFish[ScavengerIndex].bContesting;
    const bool bEat1 = TryPlayerSwallow(TestPlayer) && Morsels.Num() == InitialMorsels;
    const bool bTear2 = ResolvePlayerBite(TestPlayer, NormPos - FVector(40, 0, 0), FVector::ForwardVector) && Morsels.Num() == InitialMorsels + 1;
    const bool bEat2 = TryPlayerSwallow(TestPlayer) && Morsels.Num() == InitialMorsels;
    const bool bFirstMealGutOk = FMath::IsNearlyEqual(TestPlayer->GetGut(), 0.54f, 0.01f);

    // 6. Digestion -> Stage 2 growth (threshold 0.50 -> Stage 2, bite damage 23).
    TestPlayer->AdvanceDigestion(15.f, false);
    const bool bGrewToStage2 = TestPlayer->GetStage() == 2 && TestPlayer->GetBiteDamage() == 23
        && TestPlayer->GetCurrentScale() > NurseryRules::StageScale(1);

    // 7. Grow to Stage 3 (threshold 1.10 -> bite damage 29) & verify live Chromis whole-swallow.
    TestPlayer->AddToGut(0.60f);
    TestPlayer->AdvanceDigestion(20.f, false);
    const bool bGrewToStage3 = TestPlayer->GetStage() == 3 && TestPlayer->GetBiteDamage() == 29;
    FReefFish& LiveChromis = ReefFish[6];
    const FVector LivePos = LiveChromis.Actor->GetActorLocation();
    TestPlayer->SetActorLocation(LivePos - FVector(90, 0, 0));
    TestPlayer->SetActorRotation(FRotator::ZeroRotator);
    const bool bSwallowedLiveChromis = !LiveChromis.bDead && TryPlayerSwallow(TestPlayer) && LiveChromis.bRemoved;

    // 8. Drive Den Guard to <= 60 HP -> guard retreats -> hold Den 6s -> leave (timer resets!) -> hold 12s -> Stage 4 win!
    FReefFish& Guard = ReefFish[DenGuardIndex];
    const FVector GuardPos = Guard.Actor->GetActorLocation();
    TestPlayer->SetActorLocation(GuardPos - FVector(100, 0, 0));
    TestPlayer->SetActorRotation(FRotator::ZeroRotator);
    for (int32 Strike = 0; Strike < 4; ++Strike)
        ResolvePlayerBite(TestPlayer, GuardPos - FVector(50, 0, 0), FVector::ForwardVector);
    const bool bGuardRetreated = Guard.bGuardRetreated && IsDenGuardCleared();

    TestPlayer->SetActorLocation(DenLocation);
    AdvanceDen(6.0f, TestPlayer);
    const bool bDenProgressed = DenHoldTime >= 5.9f && !bRoundWon;
    TestPlayer->SetActorLocation(DenLocation + FVector(500.0, 0.0, 0.0));
    AdvanceDen(0.1f, TestPlayer);
    const bool bDenResetOnLeave = FMath::IsNearlyZero(DenHoldTime);
    TestPlayer->SetActorLocation(DenLocation);
    AdvanceDen(12.1f, TestPlayer);
    const bool bStage4Victory = bRoundWon && TestPlayer->GetStage() == 4;

    // 9. Switch to Ocellaris clownfish -> eat plankton -> Stage 2 -> lay 3 eggs -> hatch 14s (Stage 3) -> feed 3 fry (Stage 4 win!).
    SwitchPlayerSpecies(TestPlayer, EPlayerSpecies::Clownfish);
    const bool bClownStart = TestPlayer->IsClownfish() && Morsels.Num() >= 6;
    const FVector FirstPlankton = Morsels[0].Actor->GetActorLocation();
    TestPlayer->SetActorLocation(FirstPlankton - FVector(60, 0, 0));
    TestPlayer->SetActorRotation(FRotator::ZeroRotator);
    const bool bClownAtePlankton = TryPlayerSwallow(TestPlayer) && TestPlayer->GetGut() > 0.1f;

    // Digest to Stage 2 (threshold 0.75).
    TestPlayer->AdvanceDigestion(5.f, false);
    TestPlayer->AddToGut(0.60f);
    TestPlayer->AdvanceDigestion(10.f, false);
    const bool bClownStage2 = TestPlayer->GetStage() == 2;

    // Lay eggs at primary nest -> hatch 14s -> Stage 3 fry -> collect 3 provisions & feed 3 fry -> Stage 4 win!
    TestPlayer->SetActorLocation(PrimaryNestLocation);
    const bool bClownShelter = IsPlayerInShelter(PrimaryNestLocation);
    const bool bLaidEggs = TryTendNest(TestPlayer) && NestState == ENestState::Eggs && BroodActors.Num() == 3;
    AdvanceBrood(14.5f, TestPlayer);
    const bool bHatchedFry = NestState == ENestState::Fry && TestPlayer->GetStage() == 3 && BroodActors.Num() == 3;

    for (int32 Feed = 0; Feed < 3; ++Feed)
    {
        SpawnMorsel(PrimaryNestLocation + FVector(45, 0, 0), EFoodKind::Plankton);
        TestPlayer->SetActorLocation(PrimaryNestLocation);
        TestPlayer->SetActorRotation(FRotator::ZeroRotator);
        TryPlayerSwallow(TestPlayer);
        TestPlayer->AdvanceDigestion(4.f, false);
        TryTendNest(TestPlayer);
    }
    const bool bClownWin = bRoundWon && NestState == ENestState::Complete && BroodFed == 3 && TestPlayer->GetStage() == 4;

    // Free Swim continues after nesting and after the timed limit would have expired.
    SetDiveMode(TestPlayer, ENurseryDiveMode::FreeSwim);
    TestPlayer->PromoteToStage(3);
    NestState = ENestState::Fry;
    Provisions = 1;
    BroodFed = 2;
    TestPlayer->SetActorLocation(ActiveNestLocation);
    const bool bNestIsOptional = TryTendNest(TestPlayer) && NestState == ENestState::Complete;
    AdvanceTimedClock(NurseryRules::TimedRoundDurationSeconds + 1.f, TestPlayer);
    const bool bFreeSwimContinues = bNestIsOptional && TestPlayer->GetStage() == 4 && !bRoundWon && !bRoundLost;
    TestPlayer->ApplyPredatorDamage(TestPlayer->GetMaxHealth());
    const bool bFreshLife = TestPlayer->GetStage() == 1 && TestPlayer->GetGut() == 0.f
        && TestPlayer->GetDigested() == 0.f && TestPlayer->GetHealth() == TestPlayer->GetMaxHealth()
        && TestPlayer->GetActorLocation().Equals(GetStartLocationFor(EPlayerSpecies::Clownfish));
    const bool bPlaytestBasics = bFreeSwimIsDefault && bFreeSwimContinues && bFreshLife;
    UE_LOG(LogTemp, Display, TEXT("NURSERY_M1_PLAYTEST (freeSwimDefault=%d, noForcedEnd=%d, freshLife=%d)"),
        bFreeSwimIsDefault, bFreeSwimContinues, bFreshLife);

    // Timed mode remains a separate option with a round limit.
    SetDiveMode(TestPlayer, ENurseryDiveMode::Timed);
    const bool bTimedStarted = DiveMode == ENurseryDiveMode::Timed && FMath::IsNearlyEqual(TimedRemaining, 600.f, 0.1f);
    AdvanceTimedClock(5.f, TestPlayer);
    const bool bTimedTicks = TimedRemaining < 596.f && !bRoundWon && !bRoundLost;
    TestPlayer->PromoteToStage(4);
    AdvanceTimedClock(0.1f, TestPlayer);
    const bool bTimedWinScore = bRoundWon && GetTimedScore(TestPlayer) == 100;
    const bool bSnowOk = MarineSnowMesh.IsValid() && SnowOffsets.Num() == 160;

    const bool bStartedAtTitle = SessionState == ENurserySessionState::Title;
    TestPlayer->TickActor(.72f, LEVELTICK_All, TestPlayer->PrimaryActorTick);
    FMinimalViewInfo TitleView;
    TestPlayer->CalcCamera(0.f, TitleView);
    const UPointLightComponent* Rim = TestPlayer->FindComponentByClass<UPointLightComponent>();
    const FVector TitleOffset = TitleView.Location - TestPlayer->GetActorLocation();
    const bool bFrontShowcase = FVector::DotProduct(TitleOffset.GetSafeNormal(), TestPlayer->GetActorForwardVector()) > .45
        && TitleView.FOV < 50.f && Rim && Rim->IsVisible();

    StartDive(TestPlayer);
    const bool bEnteredPlaying = SessionState == ENurserySessionState::Playing;
    TestPlayer->TickActor(.25f, LEVELTICK_All, TestPlayer->PrimaryActorTick);
    FMinimalViewInfo TransitionView;
    TestPlayer->CalcCamera(0.f, TransitionView);
    const bool bCameraBlends = TransitionView.FOV > TitleView.FOV && TransitionView.FOV < 75.f
        && Rim && !Rim->IsVisible();
    TestPlayer->TickActor(.5f, LEVELTICK_All, TestPlayer->PrimaryActorTick);
    FMinimalViewInfo FollowView;
    TestPlayer->CalcCamera(0.f, FollowView);
    const bool bFollowRestored = FMath::IsNearlyEqual(FollowView.FOV, 76.f, .1f);
    TogglePauseState();
    const bool bEnteredPaused = SessionState == ENurserySessionState::Paused;
    ReturnToTitle(TestPlayer);
    const bool bSessionFlowOk = bStartedAtTitle && bEnteredPlaying && bEnteredPaused
        && SessionState == ENurserySessionState::Title;

    const bool bVolumetricShafts = FogComp.IsValid() && FogComp->bEnableVolumetricFog
        && SunLightComp.IsValid() && SunLightComp->bEnableLightShaftOcclusion && SunLightComp->bEnableLightShaftBloom;
    const double FirstBubbleZ = BubbleVentTransforms.IsValidIndex(1)
        ? BubbleVentTransforms[1].GetLocation().Z : 0.0;
    AdvanceBubbleVents(.25f);
    const bool bBubblesRise = BubbleVentMesh.IsValid() && BubbleVentOrigins.Num() == 3
        && BubbleVentMesh->GetInstanceCount() == 3 * BubblesPerVent
        && BubbleVentTransforms[1].GetLocation().Z > FirstBubbleZ;
    const bool bRoundFour = bFrontShowcase && bCameraBlends && bFollowRestored && bVolumetricShafts && bBubblesRise;
    UE_LOG(LogTemp, Display, TEXT("NURSERY_ROUND4 (front=%d, blend=%d, follow=%d, shafts=%d, bubbles=%d)"),
        bFrontShowcase, bCameraBlends, bFollowRestored, bVolumetricShafts, bBubblesRise);

    // 11. SaveGame round-trip verification on a temporary smoke slot.
    bool bSaveOk = false;
    if (UNurserySaveGame* SaveObj = Cast<UNurserySaveGame>(UGameplayStatics::CreateSaveGameObject(UNurserySaveGame::StaticClass())))
    {
        SaveObj->BestTimedScore = 100;
        SaveObj->bCoralHindCleared = true;
        SaveObj->bClownfishCleared = true;
        if (UGameplayStatics::SaveGameToSlot(SaveObj, TEXT("NurserySmokeSlot"), 0))
        {
            if (const UNurserySaveGame* Loaded = Cast<UNurserySaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("NurserySmokeSlot"), 0)))
                bSaveOk = Loaded->BestTimedScore == 100 && Loaded->bCoralHindCleared && Loaded->bClownfishCleared;
            UGameplayStatics::DeleteGameInSlot(TEXT("NurserySmokeSlot"), 0);
        }
    }

    // Open-water regression: ignore a nearby clownfish, reverse away from a hind,
    // and resume schooling once the hind leaves and the threat memory expires.
    const FVector SchoolTestHome(-3200.0, 3200.0, -300.0);
    const FVector NearSchool = SchoolTestHome + FVector(90.0, 0.0, 0.0);
    const int32 SchoolTestIndex = SpawnFish(ENurserySpecies::Chromis, SchoolTestHome, SchoolTestHome, 101, 0.f);
    FReefFish& SchoolTestFish = ReefFish[SchoolTestIndex];
    TestPlayer->ResetToStart(NearSchool, EPlayerSpecies::Clownfish);
    AdvanceSchool(.05f, TestPlayer);
    const bool bIgnoredClownfish = SchoolTestFish.Fear <= 0.f;

    SchoolTestFish.Actor->SetActorLocation(SchoolTestHome);
    SchoolTestFish.Heading = FVector::ForwardVector;
    TestPlayer->ResetToStart(NearSchool, EPlayerSpecies::CoralHind);
    for (int32 Step = 0; Step < 10; ++Step)
        AdvanceSchool(.05f, TestPlayer);
    const bool bTurnedAway = SchoolTestFish.Fear > 0.f && SchoolTestFish.Heading.X < 0.0;

    TestPlayer->SetActorLocation(FVector(0.0, -3200.0, -300.0));
    for (int32 Step = 0; Step < 24; ++Step)
        AdvanceSchool(.05f, TestPlayer);
    const bool bResumedSchooling = SchoolTestFish.Fear <= 0.f;
    RemoveFish(SchoolTestIndex);
    ReefFish.Pop();
    const bool bReefAI = bIgnoredClownfish && bTurnedAway && bResumedSchooling;
    UE_LOG(LogTemp, Display, TEXT("NURSERY_REEF_AI (ignoredClownfish=%d, turnedAway=%d, resumedSchooling=%d)"),
        bIgnoredClownfish, bTurnedAway, bResumedSchooling);

    const bool bPredatorAI = RunPredatorSmokeTest(TestPlayer);
    const bool bAbilitiesAndMoray = RunAbilityAndMoraySmokeTest(TestPlayer);

    // 12. Verify Coral Hind 17-bone skeletal rig + all 6 animation clips + #118 size-gated shelter swim-through!
    TestPlayer->ResetToStart(GetStartLocationFor(EPlayerSpecies::CoralHind), EPlayerSpecies::CoralHind);
    const bool bSkeletalCoralHind = TestPlayer->IsUsingSkeletalMesh() && TestPlayer->GetLoadedSkeletalClipCount() == 6;
    FHitResult TunnelHit;
    FCollisionQueryParams TunnelQuery(SCENE_QUERY_STAT(NurserySwimThroughSmoke), false, TestPlayer);
    const FVector BoreEntry = SwimThroughShelterEnd - (SwimThroughOpenEnd - SwimThroughShelterEnd).GetSafeNormal() * 45.0;
    const FVector BoreExit = SwimThroughOpenEnd + (SwimThroughOpenEnd - SwimThroughShelterEnd).GetSafeNormal() * 45.0;
    const bool bClownPasses = !GetWorld()->SweepSingleByChannel(
        TunnelHit, BoreEntry, BoreExit, FQuat::Identity, ECC_WorldStatic,
        FCollisionShape::MakeSphere(25.6f), TunnelQuery);
    const bool bHindBlocked = GetWorld()->SweepSingleByChannel(
        TunnelHit, BoreEntry, BoreExit, FQuat::Identity, ECC_WorldStatic,
        FCollisionShape::MakeSphere(33.0f), TunnelQuery);
    const bool bArtRound2 = bSkeletalCoralHind && bClownPasses && bHindBlocked;
    UE_LOG(LogTemp, Display, TEXT("NURSERY_ART_ROUND2 (skeletal=%d, clips=%d, clownPasses=%d, hindBlocked=%d)"),
        TestPlayer->IsUsingSkeletalMesh(), TestPlayer->GetLoadedSkeletalClipCount(), bClownPasses, bHindBlocked);

    // 13. Verify Playable Giant Moray Eel (Coil Strike + 135 HP) & Majestic Overhead Whale Shark Event!
    TestPlayer->ResetToStart(GetStartLocationFor(EPlayerSpecies::MorayEel), EPlayerSpecies::MorayEel);
    SessionState = ENurserySessionState::Playing;
    const bool bMorayStatsOk = TestPlayer->IsMoray()
        && FMath::IsNearlyEqual(TestPlayer->GetMaxHealth(), 135.f)
        && TestPlayer->GetBiteDamage() == 24;
    const bool bCoilFired = TestPlayer->ExecuteAbility() && TestPlayer->HasCoilStrike()
        && FMath::IsNearlyEqual(TestPlayer->GetAbilityCooldownDuration(), 7.f);
    const FVector SharkBefore = WhaleSharkActor.IsValid() ? WhaleSharkActor->GetActorLocation() : FVector::ZeroVector;
    AdvanceWhaleShark(1.5f);
    const bool bWhaleSharkOk = WhaleSharkActor.IsValid()
        && FVector::DistSquared(SharkBefore, WhaleSharkActor->GetActorLocation()) > 1000.0;
    const bool bMorayLeviathan = bMorayStatsOk && bCoilFired && bWhaleSharkOk;
    UE_LOG(LogTemp, Display, TEXT("NURSERY_MORAY_LEVIATHAN (moray=%d, coilStrike=%d, whaleShark=%d)"),
        bMorayStatsOk, bCoilFired, bWhaleSharkOk);

    // 14. Verify Map 2 (Abyssal Drop-Off), Apex Predators (Blacktip Reef Shark + Great Barracuda), & TH/EN Toggle!
    const bool bHasApexAssets = LoadObject<UStaticMesh>(nullptr, BarracudaMeshPath) != nullptr
        && LoadObject<UStaticMesh>(nullptr, ReefSharkMeshPath) != nullptr;
    SetActiveMap(TestPlayer, ENurseryMap::AbyssalDropOff);
    int32 SharkCount = 0, BarracudaCount = 0;
    for (const FReefFish& F : ReefFish)
    {
        if (F.Species == ENurserySpecies::ReefShark) ++SharkCount;
        if (F.Species == ENurserySpecies::Barracuda) ++BarracudaCount;
    }
    const bool bMap2Ok = ActiveMap == ENurseryMap::AbyssalDropOff && AbyssPropActors.Num() > 0
        && SharkCount >= 2 && BarracudaCount >= 3;
    ToggleLanguage();
    const bool bThaiToggleOk = IsThai();
    ToggleLanguage();
    SetActiveMap(TestPlayer, ENurseryMap::AndamanLagoon);
    const bool bMap2Apex = bHasApexAssets && bMap2Ok && bThaiToggleOk && !IsThai();
    UE_LOG(LogTemp, Display, TEXT("NURSERY_MAP2_APEX_FONT (assets=%d, map2=%d, sharks=%d, barracudas=%d, thai=%d)"),
        bHasApexAssets, bMap2Ok, SharkCount, BarracudaCount, bThaiToggleOk);

    const bool bReady = bMap2Apex && bMorayLeviathan && bArtRound2 && bPlaytestBasics && bRoundFour && bAbilitiesAndMoray && bPredatorAI && bHasFish && bHasWater && bPopulationOk && bSchoolMoves && bSchoolFlees && bReefAI
        && bOpenWaterMiss && bRockBlocksSight && bKilledJuvenile && bSwallowedJuvenile
        && bHit1 && bHit2 && bTear1 && bRivalAlerted && bEat1 && bTear2 && bEat2
        && bFirstMealGutOk && bGrewToStage2 && bGrewToStage3 && bSwallowedLiveChromis
        && bGuardRetreated && bDenProgressed && bDenResetOnLeave && bStage4Victory
        && bClownStart && bClownAtePlankton && bClownStage2 && bClownShelter
        && bLaidEggs && bHatchedFry && bClownWin
        && bTimedStarted && bTimedTicks && bTimedWinScore && bSnowOk && bSessionFlowOk && bSaveOk;

    UE_LOG(LogTemp, Display,
        TEXT("NURSERY_WORLD_%s (fish=%d, hind1to4=%d, clown1to4=%d, timed=%d, snow=%d, menu=%d, save=%d)"),
        bReady ? TEXT("READY") : TEXT("INCOMPLETE"),
        ReefFish.Num(),
        bSchoolMoves && bSchoolFlees && bOpenWaterMiss && bRockBlocksSight
            && bKilledJuvenile && bSwallowedJuvenile && bHit1 && bHit2 && bTear1 && bRivalAlerted && bEat1 && bTear2 && bEat2
            && bFirstMealGutOk && bGrewToStage2 && bGrewToStage3 && bSwallowedLiveChromis
            && bGuardRetreated && bDenProgressed && bDenResetOnLeave && bStage4Victory,
        bClownStart && bClownAtePlankton && bClownStage2 && bClownShelter && bLaidEggs && bHatchedFry && bClownWin,
        bTimedStarted && bTimedTicks && bTimedWinScore,
        bSnowOk, bSessionFlowOk, bSaveOk);

    FPlatformMisc::RequestExitWithStatus(false, bReady ? 0 : 1);
}
