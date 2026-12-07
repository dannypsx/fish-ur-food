#include "NurseryPreviewMode.h"
#include "NurseryAudio.h"
#include "NurseryDiagnostics.h"
#include "NurseryFishAnimInstance.h"
#include "NurseryHUD.h"
#include "NurserySave.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Kismet/KismetSystemLibrary.h"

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
#include "Components/VolumetricCloudComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/SpringArmComponent.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "ProceduralMeshComponent.h"

namespace
{
    constexpr int32 BubblesPerVent = 8;
    constexpr TCHAR PreyTag[] = TEXT("NurseryPrey");
    constexpr TCHAR WaterPath[] = TEXT("/Game/Imported/Materials/M_NurseryWaterReef.M_NurseryWaterReef");
    constexpr TCHAR OceanSurfaceMeshPath[] = TEXT("/Game/Imported/Reef/SM_OceanSurfaceGrid.SM_OceanSurfaceGrid");
    constexpr TCHAR CausticsLightFuncPath[] = TEXT("/Game/Imported/Materials/M_CausticsLightFunction.M_CausticsLightFunction");
    constexpr TCHAR UnderwaterPostProcessPath[] = TEXT("/Game/Imported/Materials/M_UnderwaterPostProcess.M_UnderwaterPostProcess");
    constexpr TCHAR VolumetricCloudMatPath[] = TEXT("/Game/Imported/Materials/M_NurseryVolumetricCloud.M_NurseryVolumetricCloud");
    // Phase 4 (#170-#171): Above-Water Andaman Archipelago & 4-Biome Skyline Meshes + Materials
    constexpr TCHAR KarstStackAPath[] = TEXT("/Game/Imported/Surface/SM_KarstIslandStack_A.SM_KarstIslandStack_A");
    constexpr TCHAR KarstStackBPath[] = TEXT("/Game/Imported/Surface/SM_KarstIslandStack_B.SM_KarstIslandStack_B");
    constexpr TCHAR KarstStackCPath[] = TEXT("/Game/Imported/Surface/SM_KarstIslandStack_C.SM_KarstIslandStack_C");
    constexpr TCHAR TidalSandbarPath[] = TEXT("/Game/Imported/Surface/SM_TidalSandbar.SM_TidalSandbar");
    constexpr TCHAR TropicalPalmAPath[] = TEXT("/Game/Imported/Surface/SM_TropicalPalm_A.SM_TropicalPalm_A");
    constexpr TCHAR TropicalPalmBPath[] = TEXT("/Game/Imported/Surface/SM_TropicalPalm_B.SM_TropicalPalm_B");
    constexpr TCHAR CliffFoliagePath[] = TEXT("/Game/Imported/Surface/SM_CliffFoliage.SM_CliffFoliage");
    constexpr TCHAR ShipwreckMastPath[] = TEXT("/Game/Imported/Surface/SM_ShipwreckBrokenMast.SM_ShipwreckBrokenMast");
    constexpr TCHAR MangroveCanopyPath[] = TEXT("/Game/Imported/Surface/SM_MangroveCanopy.SM_MangroveCanopy");
    constexpr TCHAR BasaltPillarPath[] = TEXT("/Game/Imported/Surface/SM_BasaltSeaPillar.SM_BasaltSeaPillar");
    constexpr TCHAR SeabirdMeshPath[] = TEXT("/Game/Imported/Surface/SM_Seabird.SM_Seabird");
    constexpr TCHAR SurfaceKarstMatPath[] = TEXT("/Game/Imported/Materials/M_SurfaceKarstCliff.M_SurfaceKarstCliff");
    constexpr TCHAR SurfaceSandMatPath[] = TEXT("/Game/Imported/Materials/M_SurfaceTidalSand.M_SurfaceTidalSand");
    constexpr TCHAR SurfacePalmMatPath[] = TEXT("/Game/Imported/Materials/M_SurfaceTropicalPalm.M_SurfaceTropicalPalm");
    constexpr TCHAR SurfaceCliffFolMatPath[] = TEXT("/Game/Imported/Materials/M_SurfaceCliffFoliage.M_SurfaceCliffFoliage");
    constexpr TCHAR SurfaceMastMatPath[] = TEXT("/Game/Imported/Materials/M_SurfaceShipwreckMast.M_SurfaceShipwreckMast");
    constexpr TCHAR SurfaceMangroveMatPath[] = TEXT("/Game/Imported/Materials/M_SurfaceMangroveCanopy.M_SurfaceMangroveCanopy");
    constexpr TCHAR SurfaceBasaltMatPath[] = TEXT("/Game/Imported/Materials/M_SurfaceBasaltPillar.M_SurfaceBasaltPillar");
    constexpr TCHAR SurfaceSeabirdMatPath[] = TEXT("/Game/Imported/Materials/M_SurfaceSeabird.M_SurfaceSeabird");
    // Phase 5 (#174-#175): 6 GPU Stateless Niagara Fluid Systems + 2-Tri Soft Plankton Card Mesh
    constexpr TCHAR NsSurfaceBreachPath[] = TEXT("/Game/Imported/VFX/NS_SurfaceBreachBurst.NS_SurfaceBreachBurst");
    constexpr TCHAR NsAirborneDropletPath[] = TEXT("/Game/Imported/VFX/NS_AirborneDropletTrail.NS_AirborneDropletTrail");
    constexpr TCHAR NsSplashCrownPath[] = TEXT("/Game/Imported/VFX/NS_SplashReentryCrown.NS_SplashReentryCrown");
    constexpr TCHAR NsTailBubblePath[] = TEXT("/Game/Imported/VFX/NS_TailBubbleRibbon.NS_TailBubbleRibbon");
    constexpr TCHAR NsMarineSnowPath[] = TEXT("/Game/Imported/VFX/NS_MarineSnowPlankton.NS_MarineSnowPlankton");
    constexpr TCHAR NsBloodScalePath[] = TEXT("/Game/Imported/VFX/NS_CombatBloodScaleBurst.NS_CombatBloodScaleBurst");
    constexpr TCHAR PlanktonCardMeshPath[] = TEXT("/Game/Imported/VFX/SM_PlanktonCard.SM_PlanktonCard");
    constexpr TCHAR ClownfishPath[] = TEXT("/Game/Imported/Fish/amphiprion_ocellaris.amphiprion_ocellaris");
    constexpr TCHAR ChromisMeshPath[] = TEXT("/Game/Imported/Fish/chromis_reef.chromis_reef");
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
    constexpr TCHAR BubbleMaterialPath[] = TEXT("/Game/Imported/Materials/M_NurseryBubble.M_NurseryBubble");
    constexpr TCHAR BloodMistMaterialPath[] = TEXT("/Game/Imported/Materials/M_NurseryBloodMist.M_NurseryBloodMist");
    constexpr TCHAR MarineSnowMaterialPath[] = TEXT("/Game/Imported/Materials/M_NurseryMarineSnow.M_NurseryMarineSnow");
    constexpr TCHAR GodRayMaterialPath[] = TEXT("/Game/Imported/Materials/M_NurseryGodRay.M_NurseryGodRay");
    constexpr TCHAR PlanktonMeshPath[] = TEXT("/Game/Imported/Reef/plankton_cluster.plankton_cluster");
    constexpr TCHAR SunbeamMeshPath[] = TEXT("/Game/Imported/Reef/sunbeam_shaft.sunbeam_shaft");
    constexpr TCHAR AnemoneMeshPath[] = TEXT("/Game/Imported/Reef/anemone_cluster.anemone_cluster");
    constexpr TCHAR AnemoneMaterialPath[] = TEXT("/Game/Imported/Materials/M_NurseryAnemone.M_NurseryAnemone");
    constexpr TCHAR BoidsMaterialPath[] = TEXT("/Game/Imported/Materials/M_NurseryBoidsSchool.M_NurseryBoidsSchool");
    constexpr TCHAR EnvMpcPath[] = TEXT("/Game/Imported/Materials/MPC_NurseryEnvironment.MPC_NurseryEnvironment");
    // Phase C (#146-#147) Shipwreck, Mangrove & Named Apex Boss Assets
    constexpr TCHAR ShipwreckHullPath[] = TEXT("/Game/Imported/Reef/shipwreck_hull.shipwreck_hull");
    constexpr TCHAR ShipwreckRibsPath[] = TEXT("/Game/Imported/Reef/shipwreck_ribs.shipwreck_ribs");
    constexpr TCHAR MangroveRootPath[] = TEXT("/Game/Imported/Reef/mangrove_root_cluster.mangrove_root_cluster");
    constexpr TCHAR ShipwreckHullMatPath[] = TEXT("/Game/Imported/Materials/M_NurseryShipwreckHull.M_NurseryShipwreckHull");
    constexpr TCHAR ShipwreckLanternMatPath[] = TEXT("/Game/Imported/Materials/M_NurseryShipwreckLantern.M_NurseryShipwreckLantern");
    constexpr TCHAR MangroveBarkMatPath[] = TEXT("/Game/Imported/Materials/M_NurseryMangroveBark.M_NurseryMangroveBark");
    constexpr TCHAR BossOldScarMatPath[] = TEXT("/Game/Imported/Materials/M_BossOldScar.M_BossOldScar");
    constexpr TCHAR BossPhantomMatPath[] = TEXT("/Game/Imported/Materials/M_BossPhantom.M_BossPhantom");
    constexpr TCHAR BossIronjawMatPath[] = TEXT("/Game/Imported/Materials/M_BossIronjaw.M_BossIronjaw");
    constexpr TCHAR BossMangroveKingMatPath[] = TEXT("/Game/Imported/Materials/M_BossMangroveKing.M_BossMangroveKing");

    static const FVector2D ReefFormationSites[] = {
        {-1200,-700},{-900,700},{-300,-800},{0,800},{800,-1300},{900,1200},
        {1700,-1800},{1600,1800},{2500,-900},{2600,1000},{3400,100},
        {-1400,-2200},{-1100,2400},{500,-2700},{500,2700},{2300,-2600},
        {2300,2900},{-2700,-1600},{-2600,1600}
    };

    double Seabed(double Forward, double Across)
    {
        const double Z = Forward * .01;
        const double X = Across * .01;
        const double Drop = FMath::Clamp((Z - 4.0) / 26.0, 0.0, 1.0);
        // Sculpted multi-octave Andaman reef seabed (#140) + Phase 2 (#160) 260m 3-Ring Depth Zones (4-28m)!
        // Preserves R <= 3300cm 100% identically so every inner reef site, arch, den & smoke test stays millimeter-exact!
        const double Macro = 1.4 * FMath::Sin(.135 * X) + 1.2 * FMath::Cos(.17 * Z);
        const double Dunes = 0.28 * FMath::Sin(.41 * X + .32 * Z) * FMath::Cos(.29 * Z - .24 * X)
            + 0.14 * FMath::Sin(.85 * X - .73 * Z)
            + 0.055 * FMath::Sin(2.15 * X + 1.45 * Z + 0.6 * FMath::Cos(0.55 * Z));
        const double EdgeDist = FMath::Sqrt(Forward * Forward + Across * Across);
        // Ring 2 (Mid Reef Terraces, R = 48..98m -> ~9-17m deep), Ring 3 (Outer Deep Drop-Off, R = 98..132m -> ~17-27m deep),
        // and natural abyssal ocean slope beyond R = 128m (never an artificial sand wall around the horizon!).
        const double MidTerraceDrop = FMath::SmoothStep(4400.0, 8600.0, EdgeDist) * -5.4;
        const double OuterTrenchDrop = FMath::SmoothStep(9200.0, 12400.0, EdgeDist) * -7.8;
        const double OuterAbyssFade = FMath::SmoothStep(12800.0, 16500.0, EdgeDist) * -6.5;
        return 100.0 * (-7.0 + Macro + Dunes - 5.0 * Drop * Drop * (3.0 - 2.0 * Drop)
            + MidTerraceDrop + OuterTrenchDrop + OuterAbyssFade);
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
        // Set Movable first so SetStaticMesh & SetActorScale3D NEVER get rejected by UE5 after BeginPlay (runtime biome swaps!).
        Component->SetMobility(EComponentMobility::Movable);
        Component->SetStaticMesh(Mesh);
        Actor->SetActorScale3D(Scale);
        if (bSolid && !World->HasBegunPlay())
            Component->SetMobility(EComponentMobility::Static);
        Component->SetCollisionProfileName(bSolid ? TEXT("BlockAll") : TEXT("NoCollision"));
        if (bSolid)
        {
            Component->SetCollisionObjectType(ECC_WorldStatic);
            Component->RecreatePhysicsState();
        }
        return Actor;
    }

    UMaterialInterface* LoadMaterialCached(const TCHAR* Path)
    {
        if (!Path || !*Path)
            return nullptr;
        static TMap<FName, TWeakObjectPtr<UMaterialInterface>> MatCache;
        const FName Key(Path);
        if (const TWeakObjectPtr<UMaterialInterface>* Found = MatCache.Find(Key))
        {
            if (UMaterialInterface* Cached = Found->Get())
                return Cached;
        }
        UMaterialInterface* Loaded = LoadObject<UMaterialInterface>(nullptr, Path);
        if (Loaded)
            MatCache.Add(Key, Loaded);
        return Loaded;
    }

    void ApplyMaterial(AStaticMeshActor* Actor, const TCHAR* Path)
    {
        if (!Actor || !Path)
            return;
        if (UMaterialInterface* Material = LoadMaterialCached(Path))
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
        if (UMaterialInterface* Material = LoadMaterialCached(Path))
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
        // #140 / Phase 2 (#160): Expansive 332m x 332m (191x191) sculpted 3-zone Andaman seabed with RVT-style VertexColor blending!
        // Phase 7 (#93): Precompute Seabed height grid once (1x trig evaluation instead of 5x per vertex) to slash BeginPlay load time!
        constexpr int32 Side = 191;
        constexpr double Step = 175.;
        constexpr int32 HalfSide = (Side - 1) / 2;
        TArray<double> RawHeights;
        RawHeights.SetNumUninitialized(Side * Side);
        for (int32 Row = 0; Row < Side; ++Row)
        {
            const double Y = (Row - HalfSide) * Step;
            const int32 RowBase = Row * Side;
            for (int32 Column = 0; Column < Side; ++Column)
            {
                const double X = (Column - HalfSide) * Step;
                RawHeights[RowBase + Column] = Seabed(X, Y);
            }
        }

        TArray<FVector> Vertices, Normals;
        TArray<int32> Indices;
        TArray<FVector2D> UV;
        TArray<FLinearColor> Colors;
        Vertices.Reserve(Side * Side);
        Normals.Reserve(Side * Side);
        UV.Reserve(Side * Side);
        Colors.Reserve(Side * Side);
        Indices.Reserve((Side - 1) * (Side - 1) * 6);
        const double InvSpan = 1.0 / double(Side - 1);
        for (int32 Row = 0; Row < Side; ++Row)
        {
            const double Y = (Row - HalfSide) * Step;
            const int32 RowPrev = FMath::Max(0, Row - 1);
            const int32 RowNext = FMath::Min(Side - 1, Row + 1);
            const double DeltaY = double(RowNext - RowPrev) * Step;
            const int32 RowBase = Row * Side;
            for (int32 Column = 0; Column < Side; ++Column)
            {
                const double X = (Column - HalfSide) * Step;
                const int32 ColPrev = FMath::Max(0, Column - 1);
                const int32 ColNext = FMath::Min(Side - 1, Column + 1);
                const double DeltaX = double(ColNext - ColPrev) * Step;

                // Compute distance to nearest reef formation for natural rock-base current scour + coral rubble bed!
                double NearestFormSq = 1e12;
                for (const FVector2D& Site : ReefFormationSites)
                {
                    const double Dx = X - Site.X;
                    const double Dy = Y - Site.Y;
                    NearestFormSq = FMath::Min(NearestFormSq, Dx * Dx + Dy * Dy);
                }
                const double NearestDist = FMath::Sqrt(NearestFormSq);
                const double ScourDip = FMath::Exp(-FMath::Square((NearestDist - 260.0) / 145.0)) * -18.0;
                const double BaseZ = RawHeights[RowBase + Column] + ScourDip;
                const double dZdX = (RawHeights[RowBase + ColNext] - RawHeights[RowBase + ColPrev]) / DeltaX;
                const double dZdY = (RawHeights[RowNext * Side + Column] - RawHeights[RowPrev * Side + Column]) / DeltaY;
                const FVector Nrm = FVector(-dZdX, -dZdY, 1.0).GetSafeNormal();

                Vertices.Emplace(X, Y, BaseZ);
                Normals.Add(Nrm);
                UV.Emplace(Column * InvSpan, Row * InvSpan);

                const float RubbleMask = FMath::Clamp(1.0f - static_cast<float>(FMath::SmoothStep(160.0, 560.0, NearestDist)), 0.f, 1.f);
                const float SlopeRock = FMath::Clamp((1.0f - static_cast<float>(Nrm.Z)) * 4.5f, 0.f, 1.f);
                const float DepthMask = FMath::Clamp(static_cast<float>((-BaseZ - 350.0) / 900.0), 0.f, 1.f);
                Colors.Emplace(RubbleMask, SlopeRock, DepthMask, 1.0f);

                if (Row > 0 && Column > 0)
                {
                    const int32 End = RowBase + Column;
                    Indices.Append({End - Side - 1, End - 1, End, End - Side - 1, End, End - Side});
                }
            }
        }
        Surface->CreateMeshSection_LinearColor(0, Vertices, Indices, Normals, UV, Colors,
            TArray<FProcMeshTangent>(), true);
        Surface->SetMaterial(0, LoadMaterialCached(
            TEXT("/Game/Imported/Materials/M_NurseryReefSand.M_NurseryReefSand")));
    }
}

// ============================================================================
// ANurserySwimmer (Playable Coral hind)
// ============================================================================

ANurserySwimmer::ANurserySwimmer()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bTickEvenWhenPaused = true;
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

    BioDiveLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BioDiveLight"));
    BioDiveLight->SetupAttachment(Body);
    BioDiveLight->SetMobility(EComponentMobility::Movable);
    BioDiveLight->SetRelativeLocation(FVector(140.0, 0.0, 28.0));
    BioDiveLight->SetUseInverseSquaredFalloff(false);
    BioDiveLight->SetLightFalloffExponent(2.4f);
    BioDiveLight->SetIntensityUnits(ELightUnits::Unitless);
    BioDiveLight->SetSourceRadius(38.f);
    BioDiveLight->SetLightColor(FLinearColor(0.32f, 0.90f, 0.96f));
    BioDiveLight->SetIntensity(1.35f);
    BioDiveLight->SetAttenuationRadius(680.f);
    BioDiveLight->SetCastShadows(false);
    BioDiveLight->SetVolumetricScatteringIntensity(0.22f);
    BioDiveLight->SetVisibility(false);

    // Phase 5 (#174-#175): Owned GPU Stateless Niagara Fluid Components (replaces legacy static-sphere trail!)
    AirborneDropletVFX = CreateDefaultSubobject<UNiagaraComponent>(TEXT("AirborneDropletVFX"));
    AirborneDropletVFX->SetupAttachment(Body);
    AirborneDropletVFX->SetAutoActivate(false);

    TailBubbleVFX = CreateDefaultSubobject<UNiagaraComponent>(TEXT("TailBubbleVFX"));
    TailBubbleVFX->SetupAttachment(Body);
    TailBubbleVFX->SetRelativeLocation(FVector(-44.0, 0.0, 0.0));
    TailBubbleVFX->SetAutoActivate(false);

    PlanktonVFX = CreateDefaultSubobject<UNiagaraComponent>(TEXT("PlanktonVFX"));
    PlanktonVFX->SetupAttachment(Body);
    PlanktonVFX->SetAutoActivate(false);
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
    // Phase 3 (#167): Attach Adaptive-Clarity Beer-Lambert Underwater Post-Process + Wet Lens Droplet Blendable ONCE!
    UnderwaterPostProcessMat = LoadObject<UMaterialInterface>(nullptr, UnderwaterPostProcessPath);
    if (UnderwaterPostProcessMat && Camera)
        Camera->AddOrUpdateBlendable(UnderwaterPostProcessMat, 1.0f);
    // Phase 5 (#174-#175): Bind owned GPU Stateless Niagara Systems cleanly once at BeginPlay
    if (!IsRunningCommandlet())
    {
        if (UNiagaraSystem* DropSys = LoadObject<UNiagaraSystem>(nullptr, NsAirborneDropletPath); DropSys && AirborneDropletVFX)
            AirborneDropletVFX->SetAsset(DropSys, false);
        if (UNiagaraSystem* TailSys = LoadObject<UNiagaraSystem>(nullptr, NsTailBubblePath); TailSys && TailBubbleVFX)
            TailBubbleVFX->SetAsset(TailSys, false);
        if (UNiagaraSystem* PlkSys = LoadObject<UNiagaraSystem>(nullptr, NsMarineSnowPath); PlkSys && PlanktonVFX)
            PlanktonVFX->SetAsset(PlkSys, false);
    }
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
            SkelBaseRot = ComputeSkeletalBaseRotation(SkelMesh);
            SkeletalFish->SetRelativeRotation(SkelBaseRot);

            AnimIdleHover = LoadObject<UAnimSequence>(nullptr, CoralHindAnimIdlePath);
            AnimSwimSlow = LoadObject<UAnimSequence>(nullptr, CoralHindAnimSlowPath);
            AnimSwimFast = LoadObject<UAnimSequence>(nullptr, CoralHindAnimFastPath);
            AnimTurnL = LoadObject<UAnimSequence>(nullptr, CoralHindAnimTurnLPath);
            AnimTurnR = LoadObject<UAnimSequence>(nullptr, CoralHindAnimTurnRPath);
            AnimBite = LoadObject<UAnimSequence>(nullptr, CoralHindAnimBitePath);

            // Phase 1 (#156): Pure-C++ multi-clip blended AnimInstance (ZERO hard PlayAnimation cuts!)
            SkeletalFish->SetAnimationMode(EAnimationMode::AnimationBlueprint);
            SkeletalFish->SetAnimInstanceClass(UNurseryFishAnimInstance::StaticClass());
            if (UNurseryFishAnimInstance* FishAnim = Cast<UNurseryFishAnimInstance>(SkeletalFish->GetAnimInstance()))
            {
                FishAnim->SetSwimClips(AnimIdleHover, AnimSwimSlow, AnimSwimFast, AnimTurnL, AnimTurnR, AnimBite);
            }

            // Compensate for Blender->FBX meter-vs-cm root bone animation scale (RefPose 100x vs AnimTrack 1x)!
            const FReferenceSkeleton& RefSkel = SkelMesh->GetRefSkeleton();
            const int32 HeadIdx = RefSkel.FindBoneIndex(TEXT("Head"));
            const int32 TailIdx = RefSkel.FindBoneIndex(TEXT("Tail_03"));
            const double RefBoneDist = (HeadIdx != INDEX_NONE && TailIdx != INDEX_NONE)
                ? FVector::Dist(GetRefBoneComponentPos(RefSkel, HeadIdx), GetRefBoneComponentPos(RefSkel, TailIdx))
                : 0.0;
            SkeletalFish->SetRelativeScale3D(FVector(1.f));
            UpdateSkeletalAnimation(true, 0.f, false);
            SkeletalFish->TickAnimation(0.05f, false);
            SkeletalFish->RefreshBoneTransforms();
            double AnimScaleRatio = 1.0;
            if (HeadIdx != INDEX_NONE && TailIdx != INDEX_NONE && RefBoneDist > 0.01)
            {
                const FVector AnimHead = SkeletalFish->GetBoneTransform(HeadIdx, FTransform::Identity).GetLocation();
                const FVector AnimTail = SkeletalFish->GetBoneTransform(TailIdx, FTransform::Identity).GetLocation();
                const double AnimBoneDist = FVector::Dist(AnimHead, AnimTail);
                if (AnimBoneDist > 1e-4)
                    AnimScaleRatio = FMath::Clamp(RefBoneDist / AnimBoneDist, 0.01, 1000.0);
            }
            SkelMeshScale = static_cast<float>((LongestHoriz > 0.001 ? (Profile.BodyLengthCm / LongestHoriz) : 1.f) * AnimScaleRatio);
            SkeletalFish->SetRelativeScale3D(FVector(SkelMeshScale));
        }
    }
    SkeletalFish->SetVisibility(bUsingSkeletalMesh);
    Fish->SetVisibility(!bUsingSkeletalMesh);
    ApplyMutationVisuals();
}

void ANurserySwimmer::ApplyGrowthScale()
{
    const float Ratio = CurrentScale / NurseryRules::StageScale(1, Species);
    Fish->SetRelativeScale3D(FVector(BaseMeshScale * Ratio));
    if (SkeletalFish)
        SkeletalFish->SetRelativeScale3D(FVector(SkelMeshScale * Ratio));
    // Scale collision capsule with biological growth so stage-1 clownfish (radius ~25.6cm)
    // slips through the 64cm anemone shelter swim-through while coral hinds (>=32.6cm) cannot,
    // and Stage 5+ Kaiju Overgrowth scales safely without wedging physics!
    const float RawRadius = CurrentScale <= 2.4f
        ? (32.f * CurrentScale)
        : (76.8f + (CurrentScale - 2.4f) * 9.5f);
    const float CapsuleRadius = FMath::Clamp(RawRadius, 20.f, 145.f);
    Body->SetCapsuleSize(CapsuleRadius, CapsuleRadius * 1.25f, true);
}

bool ANurserySwimmer::IsUsingSmoothSkeletalBlend() const
{
    if (!bUsingSkeletalMesh || !SkeletalFish)
        return false;
    const UNurseryFishAnimInstance* FishAnim = Cast<UNurseryFishAnimInstance>(SkeletalFish->GetAnimInstance());
    return FishAnim && FishAnim->HasValidClips();
}

void ANurserySwimmer::UpdateSkeletalAnimation(bool bTitle, float SpeedFrac, bool bFastSwim)
{
    if (!bUsingSkeletalMesh || !SkeletalFish)
        return;

    // Phase 1 (#156): Drive smooth continuous multi-clip crossfade (Idle/Slow/Fast/TurnL/TurnR/Bite)
    // with synchronized Burst-and-Coast tail cadence — ZERO hard PlayAnimation() snap cuts!
    if (UNurseryFishAnimInstance* FishAnim = Cast<UNurseryFishAnimInstance>(SkeletalFish->GetAnimInstance()))
    {
        if (!FishAnim->HasValidClips())
            FishAnim->SetSwimClips(AnimIdleHover, AnimSwimSlow, AnimSwimFast, AnimTurnL, AnimTurnR, AnimBite);

        const float BurstFactor = (bFastSwim || HasAmbushLunge())
            ? 1.0f
            : FMath::Pow(0.5f + 0.5f * FMath::Sin(BurstCoastPhase), 1.6f);
        FishAnim->SetSwimParameters(
            bTitle,
            SpeedFrac,
            bFastSwim || HasAmbushLunge(),
            TurnBend,
            BurstFactor,
            BiteElapsed);
        return;
    }

    // Fallback safety if AnimInstance was not yet initialized
    UAnimSequence* Desired = (bTitle || SpeedFrac < 0.14f) ? AnimIdleHover.Get() : AnimSwimSlow.Get();
    if (Desired && Desired != ActiveSkelAnim.Get())
    {
        SkeletalFish->PlayAnimation(Desired, true);
        ActiveSkelAnim = Desired;
    }
}

void ANurserySwimmer::AdvanceSwimPhase(float DeltaSeconds, float Rate)
{
    SwimPhase = FMath::Fmod(SwimPhase + DeltaSeconds * Rate, UE_TWO_PI);
    Fish->SetScalarParameterValueOnMaterials(TEXT("SwimPhase"), SwimPhase);
}

void ANurserySwimmer::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    // Camera mouse & gamepad look axes remain bound; all gameplay keys & mouse clicks are driven
    // dynamically through the customizable Keybinds table & Mouse-First Hub/Pause UI!
    Input->BindAxis(TEXT("Turn"), this, &ANurserySwimmer::Turn);
    Input->BindAxis(TEXT("LookUp"), this, &ANurserySwimmer::LookUp);
    Input->BindAxis(TEXT("ZoomCamera"), this, &ANurserySwimmer::ZoomCamera);
    Input->BindAxis(TEXT("Swim"), this, &ANurserySwimmer::Swim);
    Input->BindAxis(TEXT("Strafe"), this, &ANurserySwimmer::Strafe);
    Input->BindKey(EKeys::Gamepad_RightTrigger, IE_Pressed, this, &ANurserySwimmer::Bite);
    Input->BindKey(EKeys::Gamepad_RightTrigger, IE_Released, this, &ANurserySwimmer::ReleaseBite);
    Input->BindKey(EKeys::Gamepad_LeftTrigger, IE_Pressed, this, &ANurserySwimmer::Swallow);
    Input->BindKey(EKeys::Gamepad_LeftShoulder, IE_Pressed, this, &ANurserySwimmer::StartSprint);
    Input->BindKey(EKeys::Gamepad_LeftShoulder, IE_Released, this, &ANurserySwimmer::StopSprint);
    Input->BindKey(EKeys::Gamepad_FaceButton_Left, IE_Pressed, this, &ANurserySwimmer::TendNest);
    Input->BindKey(EKeys::Gamepad_FaceButton_Top, IE_Pressed, this, &ANurserySwimmer::HandleGamepadTop);
    Input->BindKey(EKeys::Gamepad_Special_Right, IE_Pressed, this, &ANurserySwimmer::TogglePause);
}

void ANurserySwimmer::Swim(float Value)
{
    // Only accept gamepad stick here; keyboard SwimForward/SwimBackward are read from custom Keybinds in Tick!
    if (const APlayerController* PC = Cast<APlayerController>(GetController()))
        if (PC->IsInputKeyDown(EKeys::Gamepad_LeftY))
            SwimInput.X = Value;
}
void ANurserySwimmer::Strafe(float Value)
{
    if (const APlayerController* PC = Cast<APlayerController>(GetController()))
        if (PC->IsInputKeyDown(EKeys::Gamepad_LeftX))
            SwimInput.Y = Value;
}
void ANurserySwimmer::Turn(float Value)
{
    const ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode());
    if (Mode && (!Mode->IsPlaying() || Mode->IsPlayerDead() || Mode->IsOvergrowthFinaleActive()))
        return;
    const float Sens = Mode ? Mode->GetMouseSensitivity() : 1.f;
    AddControllerYawInput(Value * .7f * Sens);
    if (!FMath::IsNearlyZero(Value))
        TurnBend = FMath::Clamp(TurnBend + Value * 0.22f * Sens, -1.f, 1.f);
}
void ANurserySwimmer::LookUp(float Value)
{
    const ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode());
    if (Mode && (!Mode->IsPlaying() || Mode->IsPlayerDead() || Mode->IsOvergrowthFinaleActive()))
        return;
    const float Sens = Mode ? Mode->GetMouseSensitivity() : 1.f;
    const float Sign = (Mode && Mode->IsInvertLookY()) ? -1.f : 1.f;
    AddControllerPitchInput(Value * .7f * Sens * Sign);
}
void ANurserySwimmer::ZoomCamera(float Value)
{
    if (FMath::IsNearlyZero(Value))
        return;
    const ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode());
    if (Mode && (Mode->GetSessionState() == ENurserySessionState::Title || Mode->IsPhotoModeActive()))
    {
        if (Mode->IsPhotoModeActive() || (!Mode->IsKeybindsModalOpen() && Mode->GetHubView() != ENurseryHubView::Codex && Mode->GetHubView() != ENurseryHubView::Evolution && Mode->GetHubView() != ENurseryHubView::DiveReport))
            AddHubZoomInput(Value);
        return;
    }
    if (Mode && (!Mode->IsPlaying() || Mode->IsPlayerDead() || Mode->IsOvergrowthFinaleActive()))
        return;
    DesiredArmLength = FMath::Clamp(DesiredArmLength - Value * 28.f, 175.f, 520.f);
}
void ANurserySwimmer::StartSprint() { bSprinting = true; }
void ANurserySwimmer::StopSprint() { bSprinting = false; }
void ANurserySwimmer::Bite()
{
    if (const ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode());
        !Mode || !Mode->IsPlaying() || Mode->IsPlayerDead() || Mode->IsOvergrowthFinaleActive())
        return;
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
    if (const ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode());
        !Mode || !Mode->IsPlaying() || Mode->IsPlayerDead() || Mode->IsOvergrowthFinaleActive())
        return;
    ExecuteSwallow();
}

void ANurserySwimmer::TendNest()
{
    if (ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()))
        if (Mode->IsPlaying() && !Mode->IsPlayerDead() && !Mode->IsOvergrowthFinaleActive())
            Mode->TryTendNest(this);
}

bool ANurserySwimmer::TryInputSwitchSpecies()
{
    // STRICT GAMEPLAY LOCK: Cannot change species while swimming or paused — ONLY on the Main Hub!
    ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode());
    if (!Mode || Mode->GetSessionState() != ENurserySessionState::Title)
        return false;
    const EPlayerSpecies Next = Species == EPlayerSpecies::CoralHind ? EPlayerSpecies::Clownfish
        : (Species == EPlayerSpecies::Clownfish ? EPlayerSpecies::MorayEel : EPlayerSpecies::CoralHind);
    Mode->SwitchPlayerSpecies(this, Next);
    return true;
}

bool ANurserySwimmer::TryInputCycleMode()
{
    // STRICT GAMEPLAY LOCK: Cannot change game mode while swimming or paused — ONLY on the Main Hub!
    ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode());
    if (!Mode || Mode->GetSessionState() != ENurserySessionState::Title)
        return false;
    const ENurseryDiveMode Current = Mode->GetDiveMode();
    const ENurseryDiveMode Next = Current == ENurseryDiveMode::Nursery ? ENurseryDiveMode::FreeSwim
        : Current == ENurseryDiveMode::FreeSwim ? ENurseryDiveMode::Timed : ENurseryDiveMode::Nursery;
    Mode->SetDiveMode(this, Next);
    return true;
}

bool ANurserySwimmer::TryInputCycleMap()
{
    // STRICT GAMEPLAY LOCK: Cannot change map while swimming or paused — ONLY on the Main Hub!
    ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode());
    if (!Mode || Mode->GetSessionState() != ENurserySessionState::Title)
        return false;
    const uint8 NextIdx = (static_cast<uint8>(Mode->GetActiveMap()) + 1) % 4;
    Mode->SetActiveMap(this, static_cast<ENurseryMap>(NextIdx));
    return true;
}

void ANurserySwimmer::SwitchSpecies() { TryInputSwitchSpecies(); }
void ANurserySwimmer::CycleMode() { TryInputCycleMode(); }
void ANurserySwimmer::CycleMap() { TryInputCycleMap(); }

void ANurserySwimmer::ToggleLanguage()
{
    if (ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()))
        if (Mode->GetSessionState() != ENurserySessionState::Playing)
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
    // Hub & Pause are mouse-click driven; ConfirmDive remains available for gamepad start.
    if (ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()))
    {
        if (Mode->GetSessionState() == ENurserySessionState::Title && !Mode->IsKeybindsModalOpen())
            Mode->StartDive(this);
        else if (Mode->GetSessionState() == ENurserySessionState::Paused && !Mode->IsKeybindsModalOpen())
            Mode->TogglePauseState();
    }
}

void ANurserySwimmer::TogglePause()
{
    if (ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()))
    {
        if (Mode->GetRebindingActionIndex() != INDEX_NONE)
            return;
        if (Mode->IsKeybindsModalOpen())
        {
            Mode->SetKeybindsModalOpen(false);
            return;
        }
        Mode->TogglePauseState();
    }
}

void ANurserySwimmer::BackToTitle()
{
    if (ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()))
        if (Mode->GetSessionState() == ENurserySessionState::Paused)
            Mode->ReturnToTitle(this);
}

void ANurserySwimmer::RequestRestart()
{
    if (ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()))
    {
        if (Mode->IsPlayerDead())
            Mode->RespawnAfterDeath(this);
        else if (Mode->GetSessionState() == ENurserySessionState::Paused || Mode->IsRoundWon() || Mode->IsRoundLost())
            Mode->RestartRound(this);
    }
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

    const ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode());
    const float DiffRec = Mode ? Mode->GetDifficultyRecoveryMult() : 1.0f;
    const float BaseRate = IsClownfish() ? NurseryRules::ClownfishDigestionPerSecond : NurseryRules::DigestionPerSecond;
    const float Rate = BaseRate * DiffRec * (bSprintPenalty ? 0.5f : 1.0f);
    const float Amount = FMath::Min(Gut, DeltaSeconds * Rate);
    Gut -= Amount;
    Digested += Amount;
    Health = FMath::Min(MaxHealth, Health + Amount * 11.f * DiffRec);

    if (Stage < 4 || OvergrowthBiomass <= 0.f)
    {
        CurrentScale = FMath::Max(CurrentScale, NurseryRules::ScaleAtNutrition(Digested, Species));
        ApplyGrowthScale();
    }

    const bool bFreeOrTimed = Mode && Mode->GetDiveMode() != ENurseryDiveMode::Nursery;
    const int32 MaxDigestionStage = bFreeOrTimed ? 4 : (IsClownfish() ? 2 : 3);
    while (Stage < MaxDigestionStage && Digested >= NurseryRules::StageNutritionThreshold(Stage + 1, Species) - KINDA_SMALL_NUMBER)
    {
        ++Stage;
        GrowthBannerTime = 3.2f;
        NurseryAudio::PlayGrowth(GetWorld());
        if (ANurseryPreviewMode* MutableMode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()))
        {
            MutableMode->AdvanceContract(EContractKind::ReachStage, Stage, true);
            MutableMode->NotifyStageReached(Stage);
        }
    }

    // Phase 6 (#178): In FreeSwim past Stage 4, digesting meals continuously fuels Leviathan Overgrowth!
    if (Mode && Mode->GetDiveMode() == ENurseryDiveMode::FreeSwim && Stage >= 4)
    {
        AdvanceOvergrowth(Amount * 0.95f);
    }
}

void ANurserySwimmer::PromoteToStage(int32 NewStage)
{
    Stage = FMath::Max(Stage, NewStage);
    if (Stage >= 4)
        Digested = FMath::Max(Digested, NurseryRules::StageNutritionThreshold(4, Species));
    if (Stage == 5)
        OvergrowthBiomass = FMath::Max(OvergrowthBiomass, NurseryRules::OvergrowthStage5Threshold);
    else if (Stage == 6)
        OvergrowthBiomass = FMath::Max(OvergrowthBiomass, NurseryRules::OvergrowthStage6Threshold);
    else if (Stage == 7)
        OvergrowthBiomass = FMath::Max(OvergrowthBiomass, NurseryRules::OvergrowthStage7Threshold);
    else if (Stage >= 8)
        OvergrowthBiomass = FMath::Max(OvergrowthBiomass, NurseryRules::OvergrowthStage8Threshold);

    CurrentScale = FMath::Max(CurrentScale, NurseryRules::StageScale(Stage, Species));
    ApplyGrowthScale();
    NurseryAudio::SetPlayerScaleRatio(GetCurrentScaleRatio());
    GrowthBannerTime = 4.0f;
    NurseryAudio::PlayGrowth(GetWorld());
    if (ANurseryPreviewMode* MutableMode = GetWorld() ? Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()) : nullptr)
    {
        MutableMode->AdvanceContract(EContractKind::ReachStage, Stage, true);
        MutableMode->NotifyStageReached(Stage);
        MutableMode->UpdateUnderwaterAtmosphere(this);
    }
}

float ANurserySwimmer::GetPlayerLengthMeters() const
{
    const float BaseCm = NurseryRules::BaseLengthCmForPlayer(Species);
    return (BaseCm * GetCurrentScaleRatio()) * 0.01f;
}

float ANurserySwimmer::GetOvergrowthProgress() const
{
    if (Stage < 4)
        return 0.f;
    const float Stage4LengthM = (NurseryRules::BaseLengthCmForPlayer(Species)
        * (NurseryRules::StageScale(4, Species) / FMath::Max(0.1f, NurseryRules::StageScale(1, Species)))) * 0.01f;
    const float Span = FMath::Max(1.f, NurseryRules::OvergrowthFinaleLengthMeters - Stage4LengthM);
    return FMath::Clamp((GetPlayerLengthMeters() - Stage4LengthM) / Span, 0.f, 1.f);
}

void ANurserySwimmer::AdvanceOvergrowth(float BiomassDelta)
{
    if (BiomassDelta <= 0.f || Stage < 4)
        return;

    ANurseryPreviewMode* Mode = GetWorld() ? Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()) : nullptr;
    if (Mode && Mode->IsOvergrowthFinaleActive())
        return;

    OvergrowthBiomass = FMath::Clamp(OvergrowthBiomass + BiomassDelta, 0.f, 10.f);

    const float Stage4LengthM = (NurseryRules::BaseLengthCmForPlayer(Species)
        * (NurseryRules::StageScale(4, Species) / FMath::Max(0.1f, NurseryRules::StageScale(1, Species)))) * 0.01f;

    float TargetLengthM = Stage4LengthM;
    int32 TargetStage = 4;
    if (OvergrowthBiomass < NurseryRules::OvergrowthStage5Threshold)
    {
        const float T = FMath::Clamp(OvergrowthBiomass / NurseryRules::OvergrowthStage5Threshold, 0.f, 1.f);
        TargetLengthM = FMath::Lerp(Stage4LengthM, 4.8f, T);
        TargetStage = 4;
    }
    else if (OvergrowthBiomass < NurseryRules::OvergrowthStage6Threshold)
    {
        const float T = FMath::Clamp((OvergrowthBiomass - NurseryRules::OvergrowthStage5Threshold)
            / (NurseryRules::OvergrowthStage6Threshold - NurseryRules::OvergrowthStage5Threshold), 0.f, 1.f);
        TargetLengthM = FMath::Lerp(4.8f, 9.2f, T);
        TargetStage = 5;
    }
    else if (OvergrowthBiomass < NurseryRules::OvergrowthStage7Threshold)
    {
        const float T = FMath::Clamp((OvergrowthBiomass - NurseryRules::OvergrowthStage6Threshold)
            / (NurseryRules::OvergrowthStage7Threshold - NurseryRules::OvergrowthStage6Threshold), 0.f, 1.f);
        TargetLengthM = FMath::Lerp(9.2f, 13.6f, T);
        TargetStage = 6;
    }
    else if (OvergrowthBiomass < NurseryRules::OvergrowthStage8Threshold)
    {
        const float T = FMath::Clamp((OvergrowthBiomass - NurseryRules::OvergrowthStage7Threshold)
            / (NurseryRules::OvergrowthStage8Threshold - NurseryRules::OvergrowthStage7Threshold), 0.f, 1.f);
        TargetLengthM = FMath::Lerp(13.6f, NurseryRules::OvergrowthFinaleLengthMeters, T);
        TargetStage = 7;
    }
    else
    {
        const float Excess = OvergrowthBiomass - NurseryRules::OvergrowthStage8Threshold;
        TargetLengthM = FMath::Min(NurseryRules::OvergrowthMaxLengthMeters,
            NurseryRules::OvergrowthFinaleLengthMeters + Excess * 1.2f);
        TargetStage = 8 + FMath::Clamp(FMath::FloorToInt(Excess * 0.5f), 0, 2);
    }

    const float NextScale = NurseryRules::ScaleForLengthMeters(TargetLengthM, Species);
    CurrentScale = FMath::Max(CurrentScale, NextScale);

    if (TargetStage > Stage)
    {
        Stage = TargetStage;
        GrowthBannerTime = 3.8f;
        NurseryAudio::PlayGrowth(GetWorld());
        TriggerImpactShake(0.68f);
        if (Mode)
        {
            Mode->AdvanceContract(EContractKind::ReachStage, Stage, true);
            Mode->NotifyStageReached(Stage);
            const float LenM = GetPlayerLengthMeters();
            Mode->PushDirectionalSubtitle(
                FString::Printf(TEXT("LEVIATHAN OVERGROWTH STAGE %d (%.1fm)!"), Stage, LenM),
                FString::Printf(TEXT("เติบโตเกินพิกัดขั้น %d (ยาว %.1f ม.)!"), Stage, LenM),
                GetActorLocation(), this, FLinearColor(0.98f, 0.84f, 0.42f, 1.f));
        }
    }

    ApplyGrowthScale();
    NurseryAudio::SetPlayerScaleRatio(GetCurrentScaleRatio());
    if (Mode)
    {
        Mode->UpdateUnderwaterAtmosphere(this);
        if (!Mode->IsOvergrowthFinaleActive() && GetPlayerLengthMeters() >= NurseryRules::OvergrowthFinaleLengthMeters)
        {
            Mode->TriggerOvergrowthFinale(this);
        }
    }
}

void ANurserySwimmer::ApplyPredatorDamage(float Amount, const FString& KillerEn, const FString& KillerTh)
{
    ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode());
    if (Mode && (Mode->IsPlayerDead() || Mode->IsOvergrowthFinaleActive()))
        return;
    const float ScaledDmg = Mode
        ? (Amount * Mode->GetDifficultyDamageMult() * Mode->GetSurvivalDangerMult() * Mode->GetMutationDamageTakenMult(Species))
        : Amount;
    Health = FMath::Max(0.f, Health - ScaledDmg);
    OuchTime = 0.48f;
    TriggerImpactShake(1.1f);
    NurseryAudio::PlayBiteHit(GetWorld());
    if (Health <= 0.f && Mode)
    {
        Mode->ReleaseHeldPrey(this);
        if (Mode->GetDiveMode() == ENurseryDiveMode::Survival)
        {
            Mode->HandleSurvivalDeath(this);
        }
        Mode->HandlePlayerDeath(this, KillerEn, KillerTh);
    }
}

float ANurserySwimmer::GetCapsuleRadius() const
{
    return Body ? Body->GetScaledCapsuleRadius() : 30.f;
}

void ANurserySwimmer::ResetToStart(const FVector& StartLocation, EPlayerSpecies NewSpecies)
{
    Species = NewSpecies;
    SetActorLocation(StartLocation, false, nullptr, ETeleportType::TeleportPhysics);
    const ANurseryPreviewMode* ModeForStats = GetWorld() ? Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()) : nullptr;
    const float VitMult = ModeForStats ? ModeForStats->GetEvolutionVitalityMult(Species) : 1.0f;
    MaxHealth = NurseryRules::MaxHealthForSpecies(Species) * VitMult;
    Health = MaxHealth;
    Stamina = 100.f;
    bCreviceAmbush = false;
    bInWhaleSlipstream = false;
    LeviathanDeflectTime = 0.f;
    BiomassScore = 0;
    ComboStreak = 0;
    ComboTimer = 0.f;
    FrenzyCharge = 0;
    FrenzyTimeRemaining = 0.f;
    MaxComboThisDive = 0;
    FrenzyCountThisDive = 0;
    AbilityTime = 0.f;
    AbilityCooldownRemaining = 0.f;
    SuctionTimer = 0.f;
    bActiveSprint = false;
    SwimMedium = ESwimMedium::Underwater;
    AirVelocity = FVector::ZeroVector;
    AirElapsed = 0.f;
    AirRollAngle = 0.f;
    BreachPeakZ = NurseryOcean::WaterSurfaceBaseZ;
    LastBreachPeakMeters = 0.f;
    BreachBannerTimer = 0.f;
    PorpoiseChain = 0;
    PorpoiseWindowTimer = 0.f;
    SpearBoostTimer = 0.f;
    ReentryPlungeTimer = 0.f;
    bSprintExhausted = false;
    Gut = 0.f;
    Digested = 0.f;
    OvergrowthBiomass = 0.f;
    Stage = 1;
    Kills = 0;
    SwimPace = 0.f;
    HoverTime = 0.f;
    VisualPitch = 0.f;
    VisualRoll = 0.f;
    TurnBend = 0.f;
    BiteElapsed = -1.f;
    BiteRecovery = 0.f;
    BiteOpening = 0.f;
    bBiteResolved = false;
    BitePunch = 0.f;
    GrowthBannerTime = 0.f;
    ApplySpeciesAppearance();
    CurrentScale = NurseryRules::StageScale(1, Species);
    ApplyGrowthScale();
    NurseryAudio::SetPlayerScaleRatio(1.0f);
    Fish->SetScalarParameterValueOnMaterials(TEXT("JawOpen"), 0.f);
    Fish->SetScalarParameterValueOnMaterials(TEXT("PecRow"), IsClownfish() ? 1.f : 0.6f);
    SwimPhase = 0.f;
    AdvanceSwimPhase(0.f, 0.f);
}

void ANurserySwimmer::SimulateSurfaceControls(float ForwardIn, float VerticalIn, bool bSprintIn)
{
    SwimInput.X = FMath::Clamp(ForwardIn, -1.f, 1.f);
    VerticalInput = FMath::Clamp(VerticalIn, -1.f, 1.f);
    bSprinting = bSprintIn;
    if (bSprintIn)
        bSprintExhausted = false;
}

void ANurserySwimmer::TriggerBreachLaunch(const FVector& RawVelocity, bool bCarryingPrey)
{
    // Phase 2 (#162): Pure Momentum Cinematic Arcade Breach (2.5-3.8m apex) tuned per species!
    const float SpeciesBoost = IsMoray() ? 1.44f : (IsClownfish() ? 1.24f : 1.38f);
    const float MinLaunchVz = IsMoray() ? 760.f : (IsClownfish() ? 620.f : 740.f);
    const float MaxLaunchVz = IsMoray() ? 980.f : (IsClownfish() ? 800.f : 950.f);

    // Porpoise Chain (x1..x3) rewards smooth Spear Re-Entry rhythm with +15% extra height per chain tier!
    const float ChainMult = 1.0f + 0.15f * static_cast<float>(FMath::Clamp(PorpoiseChain, 0, 3));
    // Carrying a fish in your jaws during a breach looks epic and feels weighty (-20% launch height)!
    const float PreyWeightMult = bCarryingPrey ? 0.80f : 1.0f;

    const float RawVz = static_cast<float>(FMath::Max(RawVelocity.Z, 340.0));
    const float LaunchVz = FMath::Clamp(RawVz * SpeciesBoost, MinLaunchVz, MaxLaunchVz) * ChainMult * PreyWeightMult;
    const FVector HorizVel(RawVelocity.X, RawVelocity.Y, 0.0);
    const FVector BoostedHoriz = HorizVel.SizeSquared() > 100.0
        ? HorizVel * 1.12
        : GetActorForwardVector().GetSafeNormal2D() * 440.0;

    AirVelocity = FVector(BoostedHoriz.X, BoostedHoriz.Y, static_cast<double>(LaunchVz));
    SwimMedium = ESwimMedium::Airborne;
    AirElapsed = 0.f;
    AirRollAngle = 0.f;
    bAirApexWhooshPlayed = false;
    BreachPeakZ = GetActorLocation().Z;
    ReentryPlungeTimer = 0.f;

    const float ScaleRatio = GetCurrentScaleRatio();
    const FVector LocNow = GetActorLocation();
    const double WorldNow = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
    const FVector SurfacePt(LocNow.X, LocNow.Y, NurseryOcean::SampleWaterSurfaceZ(LocNow.X, LocNow.Y, WorldNow));
    if (ANurseryPreviewMode* Mode = GetWorld() ? Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()) : nullptr)
    {
        Mode->SpawnSurfaceBreachVFX(SurfacePt, AirVelocity, ScaleRatio);
        Mode->TriggerGamepadHaptics(FMath::Clamp(0.48f * FMath::Sqrt(ScaleRatio), 0.38f, 0.88f), 0.13f, false);
        Mode->PushDirectionalSubtitle(
            bCarryingPrey ? TEXT("Surface Breach — Prey in Jaws!") : TEXT("Surface Breach — Water Rupture"),
            bCarryingPrey ? TEXT("พุ่งทะลุผิวน้ำพร้อมคาบเหยื่อ!") : TEXT("พุ่งทะลุผิวน้ำ — ละอองน้ำแตกกระจาย"),
            SurfacePt, this, FLinearColor(0.62f, 0.94f, 1.0f, 1.0f));
    }
    NurseryAudio::PlaySurfaceBreach(GetWorld(), ScaleRatio);
}

void ANurserySwimmer::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const double Now = GetWorld()->GetTimeSeconds();
    ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode());
    APlayerController* PC = Cast<APlayerController>(GetController());

    // Always handle Pause/ESC & Photo Mode cleanly across Playing, Paused, Settings modal & Hub sub-views (never while capturing a new key, dead, or on Finale modal!).
    if (Mode && PC && Mode->GetRebindingActionIndex() == INDEX_NONE && !Mode->IsPlayerDead() && !Mode->IsOvergrowthFinaleActive())
    {
        const FKey PhotoKey = Mode->GetKeybind(ENurseryKeyAction::PhotoMode);
        if ((Mode->GetSessionState() == ENurserySessionState::Playing || Mode->IsPhotoModeActive()) && PC->WasInputKeyJustPressed(PhotoKey))
        {
            Mode->TogglePhotoMode(this);
            NurseryAudio::PlayUiClick(GetWorld());
        }

        const FKey PauseKey = Mode->GetKeybind(ENurseryKeyAction::Pause);
        if (PC->WasInputKeyJustPressed(PauseKey) || (PauseKey != EKeys::Escape && PC->WasInputKeyJustPressed(EKeys::Escape)))
        {
            if (Mode->IsPhotoModeActive())
            {
                Mode->TogglePhotoMode(this);
                NurseryAudio::PlayUiClick(GetWorld());
            }
            else if (Mode->IsKeybindsModalOpen())
            {
                Mode->SetKeybindsModalOpen(false);
                NurseryAudio::PlayUiClick(GetWorld());
            }
            else if (Mode->GetSessionState() == ENurserySessionState::Title && Mode->GetHubView() != ENurseryHubView::Home)
            {
                Mode->SetHubView(ENurseryHubView::Home);
                NurseryAudio::PlayUiClick(GetWorld());
            }
            else if (Mode->GetSessionState() == ENurserySessionState::Playing || Mode->GetSessionState() == ENurserySessionState::Paused)
            {
                Mode->TogglePauseState();
                NurseryAudio::PlayUiClick(GetWorld());
            }
        }
    }

    if (Mode)
    {
        const bool bTitle = Mode->GetSessionState() == ENurserySessionState::Title;
        UpdateShowcase(DeltaSeconds, bTitle);
        if (Mode->IsPlayerDead())
        {
            // Dramatic defeated drift: gently roll belly-up, calm tail motion, allow [R] respawn after 0.45s grace period!
            if (PC && Mode->GetDeathElapsedSeconds() >= 0.45f && PC->WasInputKeyJustPressed(EKeys::R))
            {
                Mode->RespawnAfterDeath(this);
                return;
            }
            OuchTime = FMath::Max(0.f, OuchTime - DeltaSeconds);
            ImpactShakeTime = FMath::Max(0.f, ImpactShakeTime - DeltaSeconds);
            SwimPace = FMath::FInterpTo(SwimPace, 0.f, DeltaSeconds, 3.2f);
            VisualRoll = FMath::FInterpTo(VisualRoll, 166.f, DeltaSeconds, 2.8f);
            VisualPitch = FMath::FInterpTo(VisualPitch, -14.f, DeltaSeconds, 2.4f);
            HoverTime += DeltaSeconds;
            const FVector CurPos = GetActorLocation();
            const double DriftZ = FMath::Min(CurPos.Z + 12.0 * DeltaSeconds, -76.0) - CurPos.Z;
            if (FMath::Abs(DriftZ) > 0.001)
                AddActorWorldOffset(FVector(0.0, 0.0, DriftZ), true);
            const FVector DeadOff(0.0, 0.0, 2.0 * FMath::Sin(HoverTime * 1.1f));
            const FRotator DeadPose(VisualPitch, 2.0f * FMath::Sin(HoverTime * 0.7f), VisualRoll);
            Fish->SetRelativeLocation(DeadOff);
            Fish->SetRelativeRotation(FishWorldQuat(DeadPose, BaseMeshYaw));
            Fish->SetScalarParameterValueOnMaterials(TEXT("JawOpen"), 0.22f);
            Fish->SetScalarParameterValueOnMaterials(TEXT("SwimAmp"), 0.06f);
            AdvanceSwimPhase(DeltaSeconds, 0.9f);
            if (bUsingSkeletalMesh && SkeletalFish)
            {
                SkeletalFish->SetRelativeLocation(DeadOff);
                SkeletalFish->SetRelativeRotation(DeadPose.Quaternion() * SkelBaseRot);
                SkeletalFish->SetPlayRate(0.18f);
            }
            UpdateUnderwaterGrade();
            return;
        }
        if (Mode->IsOvergrowthFinaleActive())
        {
            // Heroic Kaiju victory hover while the "Too Big for the Andaman Sea!" modal is open.
            ImpactShakeTime = FMath::Max(0.f, ImpactShakeTime - DeltaSeconds);
            SwimPace = FMath::FInterpTo(SwimPace, 0.f, DeltaSeconds, 3.0f);
            HoverTime += DeltaSeconds;
            AdvanceSwimPhase(DeltaSeconds, 2.2f);
            UpdateUnderwaterGrade();
            return;
        }
        if (Mode->IsPhotoModeActive())
        {
            if (PC)
            {
                if (PC->WasInputKeyJustPressed(EKeys::H))
                    Mode->TogglePhotoToolbar();
                if (PC->WasInputKeyJustPressed(EKeys::D))
                    Mode->TogglePhotoDof();
                if (PC->WasInputKeyJustPressed(EKeys::T))
                {
                    Mode->CyclePhotoTimeOfDay(this);
                    NurseryAudio::PlayUiClick(GetWorld());
                }
                if (PC->WasInputKeyJustPressed(EKeys::LeftBracket) || PC->WasInputKeyJustPressed(EKeys::Hyphen))
                    Mode->AdjustPhotoFov(-6.f);
                if (PC->WasInputKeyJustPressed(EKeys::RightBracket) || PC->WasInputKeyJustPressed(EKeys::Equals))
                    Mode->AdjustPhotoFov(6.f);
                if (PC->WasInputKeyJustPressed(EKeys::SpaceBar) || PC->WasInputKeyJustPressed(EKeys::F12))
                    Mode->TriggerPhotoCapture();
            }
            UpdateUnderwaterGrade();
            return;
        }
        if (bTitle)
        {
            const float FlareFrac = FMath::Clamp(SpeciesFlareTime / 0.68f, 0.f, 1.f);
            const float FlareWave = FMath::Sin(FlareFrac * PI);
            const FVector BobPos(0.0, 0.0, 4.5 * FMath::Sin(Now * 0.65) + 4.0 * FlareWave);
            const FRotator BobRot(-3.f + 4.f * FlareWave, 4.f * FMath::Sin(Now * 0.37) + 10.f * FMath::Sin(FlareFrac * UE_TWO_PI), 2.f * FMath::Sin(Now * 0.65));
            Fish->SetRelativeLocation(BobPos);
            Fish->SetRelativeRotation(FishWorldQuat(BobRot, BaseMeshYaw));
            Fish->SetScalarParameterValueOnMaterials(TEXT("JawOpen"), FlareWave * 0.72f);
            Fish->SetScalarParameterValueOnMaterials(TEXT("TurnBend"), 0.38f * FMath::Sin(FlareFrac * UE_TWO_PI));
            Fish->SetScalarParameterValueOnMaterials(TEXT("SwimAmp"), 0.45f + 0.72f * FlareWave);
            AdvanceSwimPhase(DeltaSeconds, 4.2f + 6.5f * FlareWave);
            if (bUsingSkeletalMesh && SkeletalFish)
            {
                SkeletalFish->SetRelativeLocation(BobPos);
                SkeletalFish->SetRelativeRotation(BobRot.Quaternion() * SkelBaseRot);
                UpdateSkeletalAnimation(FlareFrac <= 0.05f, FlareWave * 0.65f, false);
            }
            UpdateUnderwaterGrade();
            return;
        }
        if (Mode->GetSessionState() == ENurserySessionState::Paused)
            return;

        // Poll ALL user-customizable gameplay keybinds live during active dive!
        if (PC)
        {
            const float FwdKey = (PC->IsInputKeyDown(Mode->GetKeybind(ENurseryKeyAction::SwimForward)) ? 1.f : 0.f)
                - (PC->IsInputKeyDown(Mode->GetKeybind(ENurseryKeyAction::SwimBackward)) ? 0.55f : 0.f);
            const float SteerKey = (PC->IsInputKeyDown(Mode->GetKeybind(ENurseryKeyAction::SteerRight)) ? 1.f : 0.f)
                - (PC->IsInputKeyDown(Mode->GetKeybind(ENurseryKeyAction::SteerLeft)) ? 1.f : 0.f);
            VerticalInput = (PC->IsInputKeyDown(Mode->GetKeybind(ENurseryKeyAction::SwimUp)) ? 1.f : 0.f)
                - (PC->IsInputKeyDown(Mode->GetKeybind(ENurseryKeyAction::SwimDown)) ? 1.f : 0.f);
            if (!PC->IsInputKeyDown(EKeys::Gamepad_LeftY))
                SwimInput.X = FwdKey;
            if (!PC->IsInputKeyDown(EKeys::Gamepad_LeftX))
                SwimInput.Y = SteerKey;

            bSprinting = PC->IsInputKeyDown(Mode->GetKeybind(ENurseryKeyAction::Sprint))
                || PC->IsInputKeyDown(EKeys::Gamepad_LeftShoulder);

            const FKey BiteKey = Mode->GetKeybind(ENurseryKeyAction::Bite);
            if (PC->WasInputKeyJustPressed(BiteKey))
                Bite();
            else if (PC->WasInputKeyJustReleased(BiteKey))
                ReleaseBite();

            if (PC->WasInputKeyJustPressed(Mode->GetKeybind(ENurseryKeyAction::Swallow)))
                Swallow();
            if (PC->WasInputKeyJustPressed(Mode->GetKeybind(ENurseryKeyAction::Ability)))
                UseSpeciesAbility();
            if (PC->WasInputKeyJustPressed(Mode->GetKeybind(ENurseryKeyAction::Interact)))
                TendNest();
            if (PC->WasInputKeyJustPressed(Mode->GetKeybind(ENurseryKeyAction::Help)))
                ToggleHelp();
            if (PC->WasInputKeyJustPressed(Mode->GetKeybind(ENurseryKeyAction::PerfFps)))
                TogglePerf();
            if ((Mode->IsRoundWon() || Mode->IsRoundLost()) && PC->WasInputKeyJustPressed(EKeys::R))
                Mode->RestartRound(this);
            if (Mode->IsTutorialActive() && PC->WasInputKeyJustPressed(EKeys::Tab))
                Mode->SkipTutorial();
        }
    }

    // #132 Advance Feeding Frenzy Combo & Active Frenzy Timers
    // Phase 2 (#163): Freeze ComboTimer while soaring Airborne so mid-hunt breaches never drop your streak!
    if (ComboTimer > 0.f && SwimMedium != ESwimMedium::Airborne)
    {
        ComboTimer = FMath::Max(0.f, ComboTimer - DeltaSeconds);
        if (ComboTimer <= 0.f)
        {
            ComboStreak = 0;
            if (!IsFrenzyActive())
                FrenzyCharge = 0;
        }
    }
    if (FrenzyTimeRemaining > 0.f)
        FrenzyTimeRemaining = FMath::Max(0.f, FrenzyTimeRemaining - DeltaSeconds);
    if (SpearBoostTimer > 0.f)
        SpearBoostTimer = FMath::Max(0.f, SpearBoostTimer - DeltaSeconds);
    if (BreachBannerTimer > 0.f)
        BreachBannerTimer = FMath::Max(0.f, BreachBannerTimer - DeltaSeconds);
    if (ReentryPlungeTimer > 0.f)
        ReentryPlungeTimer = FMath::Max(0.f, ReentryPlungeTimer - DeltaSeconds);
    if (PorpoiseWindowTimer > 0.f)
    {
        PorpoiseWindowTimer = FMath::Max(0.f, PorpoiseWindowTimer - DeltaSeconds);
        if (PorpoiseWindowTimer <= 0.f && SwimMedium != ESwimMedium::Airborne)
            PorpoiseChain = 0;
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

    const bool bAirborneNow = SwimMedium == ESwimMedium::Airborne;
    bActiveSprint = !bAirborneNow && bSprinting && SwimInput.X > 0.f && (!bSprintExhausted || IsFrenzyActive());
    const FVector NowPos = GetActorLocation();
    bCreviceAmbush = IsMoray() && NowPos.Z <= Seabed(NowPos.X, NowPos.Y) + 145.0;
    const float GillsMult = Mode ? Mode->GetEvolutionGillsMult(Species) : 1.0f;
    // Phase 2 (#161): Oxygen-rich SurfaceSkim boosts Stamina recovery by +25%; Airborne pauses drain completely!
    const float SurfaceSkimMult = (SwimMedium == ESwimMedium::SurfaceSkim) ? 1.25f : 1.0f;
    const float RecoveryMult = GillsMult * SurfaceSkimMult * (bCreviceAmbush ? 2.0f : 1.0f) * (bInWhaleSlipstream ? 2.2f : 1.0f);
    const float StaminaRate = IsFrenzyActive()
        ? (StaminaRecoveryPerSecond * 2.5f)
        : (bAirborneNow ? 0.f : (bActiveSprint ? -SprintDrainPerSecond : (bInBite ? 0.f : StaminaRecoveryPerSecond * RecoveryMult)));
    Stamina = FMath::Clamp(Stamina + StaminaRate * DeltaSeconds, 0.f, 100.f);
    BitePunch = FMath::Max(0.f, BitePunch - DeltaSeconds * 5.f);
    OuchTime = FMath::Max(0.f, OuchTime - DeltaSeconds);
    ImpactShakeTime = FMath::Max(0.f, ImpactShakeTime - DeltaSeconds);
    LeviathanDeflectTime = FMath::Max(0.f, LeviathanDeflectTime - DeltaSeconds);
    GrowthBannerTime = FMath::Max(0.f, GrowthBannerTime - DeltaSeconds);
    const float TargetFov = 76.f - BitePunch * 3.4f + (HasCoilStrike() ? 5.5f : 0.f)
        + (bInWhaleSlipstream ? 3.5f : 0.f) + (IsFrenzyActive() ? 6.5f : 0.f)
        + (bAirborneNow ? 7.5f : 0.f) + (SpearBoostTimer > 0.f ? 4.0f : 0.f);
    Camera->FieldOfView = FMath::FInterpTo(Camera->FieldOfView, TargetFov, DeltaSeconds, 7.5f);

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
            if (Mode && Mode->ResolvePlayerBite(this, GetMouthLocation(), GetAimDirection()))
            {
                bBiteResolved = true;
                TriggerBitePunch();
                NurseryAudio::PlayBiteHit(GetWorld());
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
        TurnBend = FMath::Clamp(TurnBend + SwimInput.Y * 4.2f * DeltaSeconds, -1.f, 1.f);
    }

    // Smooth organic turning speed tuned per species (Clownfish agile darting, Moray sinuous, Hind weighted ambush).
    const float BodyTurnInterp = IsClownfish() ? 8.8f : (IsMoray() ? 7.2f : 6.8f);
    const FRotator TargetBodyRot(0.f, Aim.Yaw, 0.f);
    const FRotator CurrentBodyRot = GetActorRotation();
    const float YawDelta = FRotator::NormalizeAxis(TargetBodyRot.Yaw - CurrentBodyRot.Yaw);
    const FRotator SmoothedBodyRot = FMath::RInterpTo(CurrentBodyRot, TargetBodyRot, DeltaSeconds, BodyTurnInterp);
    SetActorRotation(SmoothedBodyRot);

    // Expressive living spine C-curve driven by actual yaw turn difference!
    const float TargetBend = FMath::Clamp(YawDelta / 22.f, -1.f, 1.f);
    TurnBend = FMath::FInterpTo(TurnBend, TargetBend, DeltaSeconds, 7.5f);

    // Hydrodynamic thrust & water drag (smooth coasting glide on release + subtle tail-stroke propulsion surge!).
    const float ClampedPitch = FMath::Clamp(FRotator::NormalizeAxis(Aim.Pitch), -56.f, 56.f);
    const FVector SwimForward = FRotator(ClampedPitch, SmoothedBodyRot.Yaw, 0.f).Vector();
    const float SlipstreamMult = bInWhaleSlipstream ? 1.28f : 1.0f;
    const float FinsMult = Mode ? Mode->GetEvolutionFinsMult(Species) : 1.0f;
    const float FrenzySpeedMult = IsFrenzyActive() ? 1.30f : 1.0f;
    const float SpearSpeedMult = SpearBoostTimer > 0.f ? (1.28f + 0.10f * static_cast<float>(PorpoiseChain)) : 1.0f;
    const float TargetPace = SwimInput.X > 0.f
        ? SwimInput.X * (bActiveSprint ? 700.f : 370.f) * SlipstreamMult * FinsMult * FrenzySpeedMult * SpearSpeedMult
        : SwimInput.X * 135.f * FinsMult;
    // Accelerating into water uses tail thrust; releasing W glides smoothly under hydrodynamic drag!
    const float AccelRate = FMath::Abs(TargetPace) > FMath::Abs(SwimPace) ? 6.2f : 2.85f;
    SwimPace = FMath::FInterpTo(SwimPace, TargetPace, DeltaSeconds, AccelRate);

    // Phase 1 (#156): Synchronized Burst-and-Coast biological cadence (2-3 crisp tail kicks -> sleek glide!)
    const bool bActivelyPropelling = SwimInput.X > 0.05f || bActiveSprint || IsAbilityActive() || IsBiteActive();
    const float BurstCycleRate = bActiveSprint ? 3.2f : (IsClownfish() ? 2.1f : 1.45f);
    BurstCoastPhase = FMath::Fmod(BurstCoastPhase + DeltaSeconds * BurstCycleRate, UE_TWO_PI);
    const float BurstWave = (bActiveSprint || IsAbilityActive() || IsBiteActive())
        ? 1.0f
        : (bActivelyPropelling ? FMath::Pow(0.5f + 0.5f * FMath::Sin(BurstCoastPhase), 1.6f) : 0.12f);
    const float KickPulse = bActivelyPropelling
        ? FMath::Lerp(0.91f, IsClownfish() ? 1.14f : 1.10f, BurstWave)
        : 1.0f;

    // Phase 1 (#155): Soft Magnetic Bite Aim-Assist during 0.14s bite lunge windup so close prey never feels slippery!
    FVector LungeDir = SwimForward;
    if (LungeSpeed > 1.f && Mode)
    {
        FVector AssistTarget = FVector::ZeroVector;
        if (Mode->TryFindBiteAssistTarget(this, AssistTarget))
        {
            const FVector ToAssist = (AssistTarget - GetMouthLocation()).GetSafeNormal(UE_SMALL_NUMBER, SwimForward);
            LungeDir = FMath::Lerp(SwimForward, ToAssist, 0.44f).GetSafeNormal(UE_SMALL_NUMBER, SwimForward);
        }
    }

    const FVector AbilityMove = AdvanceAbility(DeltaSeconds);
    const FVector VerticalMove(0.0, 0.0, VerticalInput * (bActiveSprint ? 260.f : 185.f) * FinsMult);
    const FVector Position = GetActorLocation();
    const double WorldNow = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
    const double SurfaceZ = NurseryOcean::SampleWaterSurfaceZ(Position.X, Position.Y, WorldNow);
    FVector Move = FVector::ZeroVector;

    // Helper: Organic 260m circular bay soft warm return current (replaces rigid invisible square box walls!)
    auto ApplySoftBayBoundary = [DeltaSeconds](FVector& Pos, FVector& Vel)
    {
        const double RadSq = Pos.X * Pos.X + Pos.Y * Pos.Y;
        if (RadSq > FMath::Square(NurseryOcean::BayCurrentStartRadiusCm))
        {
            const double Rad = FMath::Sqrt(RadSq);
            const FVector2D Inward(-Pos.X / Rad, -Pos.Y / Rad);
            const float T = static_cast<float>(FMath::Clamp(
                (Rad - NurseryOcean::BayCurrentStartRadiusCm)
                / (NurseryOcean::BayPlayableRadiusCm - NurseryOcean::BayCurrentStartRadiusCm), 0.0, 1.0));
            const double PushSpeed = 380.0 * T * T;
            Pos.X += Inward.X * PushSpeed * DeltaSeconds;
            Pos.Y += Inward.Y * PushSpeed * DeltaSeconds;
            Vel.X += Inward.X * PushSpeed * 1.4 * DeltaSeconds;
            Vel.Y += Inward.Y * PushSpeed * 1.4 * DeltaSeconds;
            if (Rad > NurseryOcean::BayPlayableRadiusCm)
            {
                const double ScaleBack = NurseryOcean::BayPlayableRadiusCm / Rad;
                Pos.X *= ScaleBack;
                Pos.Y *= ScaleBack;
            }
        }
    };

    if (SwimMedium == ESwimMedium::Airborne)
    {
        // Phase 2 (#162): Cinematic Arcade Ballistic Breach Physics (2.5-3.8m apex + subtle apex hang-time + mid-air pitch/roll!)
        AirElapsed += DeltaSeconds;
        const double Gravity = FMath::Abs(AirVelocity.Z) < 165.0 ? -810.0 : -1040.0;
        AirVelocity.Z += Gravity * DeltaSeconds;
        AirVelocity *= FMath::Pow(0.985f, DeltaSeconds);

        // Subtle 18% mid-air steering so the player can tuck their nose downward for a clean Spear Dive!
        const FVector AimVec = FRotator(ClampedPitch, SmoothedBodyRot.Yaw, 0.f).Vector();
        AirVelocity.X = FMath::FInterpTo(AirVelocity.X, AimVec.X * AirVelocity.Size2D(), DeltaSeconds, 1.35f);
        AirVelocity.Y = FMath::FInterpTo(AirVelocity.Y, AimVec.Y * AirVelocity.Size2D(), DeltaSeconds, 1.35f);
        if (ClampedPitch < -10.f && AirVelocity.Z < 140.0)
            AirVelocity.Z += static_cast<double>(ClampedPitch) * 3.8 * DeltaSeconds;

        // Expressive aerial barrel-roll / twisting arch flair on A/D!
        if (!FMath::IsNearlyZero(SwimInput.Y))
            AirRollAngle = FMath::Clamp(AirRollAngle + SwimInput.Y * 215.f * DeltaSeconds, -72.f, 72.f);
        else
            AirRollAngle = FMath::FInterpTo(AirRollAngle, 0.f, DeltaSeconds, 3.2f);

        FVector NextPos = Position + AirVelocity * DeltaSeconds;
        ApplySoftBayBoundary(NextPos, AirVelocity);
        const double NextSurfaceZ = NurseryOcean::SampleWaterSurfaceZ(NextPos.X, NextPos.Y, WorldNow);
        if (Mode)
            Mode->ApplyCoastalAntiBeaching(NextPos, AirVelocity, NextSurfaceZ);

        BreachPeakZ = FMath::Max(BreachPeakZ, NextPos.Z);
        const float LivePeakM = static_cast<float>((BreachPeakZ - NextSurfaceZ) * 0.01);
        if (LivePeakM >= 1.5f)
        {
            LastBreachPeakMeters = FMath::Max(LastBreachPeakMeters, LivePeakM);
            BreachBannerTimer = 1.95f;
        }
        if (Mode && LivePeakM >= 2.8f)
            Mode->UnlockAchievement(EAchievementId::SkyDiver);
        Move = NextPos - Position;
        SetActorLocation(NextPos, false);

        // Phase 5 (#176): Weightless mid-air apex wind whoosh + feather-light haptic whisper!
        if (!bAirApexWhooshPlayed && AirElapsed > 0.14f && AirVelocity.Z <= 65.0)
        {
            bAirApexWhooshPlayed = true;
            NurseryAudio::PlayAirWhoosh(GetWorld(), GetCurrentScaleRatio());
            if (Mode)
                Mode->TriggerGamepadHaptics(0.14f, 0.08f, false);
        }

        // Splashdown Re-Entry Plunge check!
        if (NextPos.Z <= NextSurfaceZ && AirElapsed > 0.12f && AirVelocity.Z < 0.0)
        {
            const float PeakMeters = FMath::Max(0.f, static_cast<float>((BreachPeakZ - NextSurfaceZ) * 0.01));
            const float ScaleRatio = GetCurrentScaleRatio();
            const float ImpactSpeed = static_cast<float>(AirVelocity.Size());
            LastBreachPeakMeters = PeakMeters;
            if (PeakMeters >= 1.2f)
                BreachBannerTimer = 2.1f;
            if (Mode && PeakMeters >= 2.8f)
                Mode->UnlockAchievement(EAchievementId::SkyDiver);

            const float EntryPitchDeg = static_cast<float>(AirVelocity.Rotation().Pitch);
            const bool bCleanSpearDive = (EntryPitchDeg < -25.f) && (PeakMeters >= 0.80f);
            const FVector SplashPt(NextPos.X, NextPos.Y, NextSurfaceZ);
            if (bCleanSpearDive)
            {
                PorpoiseChain = FMath::Clamp(PorpoiseChain + 1, 1, 3);
                if (Mode && PorpoiseChain >= 3)
                    Mode->UnlockAchievement(EAchievementId::PorpoiseFlow);
                PorpoiseWindowTimer = 4.6f;
                SpearBoostTimer = 1.65f;
                RestoreStamina(22.f);
                SwimPace = FMath::Max(SwimPace, 680.f);
                TriggerImpactShake(0.42f);
                if (Mode)
                {
                    Mode->SpawnSplashReentryVFX(SplashPt, ImpactSpeed, ScaleRatio, true);
                    Mode->TriggerGamepadHaptics(FMath::Clamp(0.48f * FMath::Sqrt(ScaleRatio), 0.40f, 0.90f), 0.15f, false);
                    Mode->PushDirectionalSubtitle(
                        FString::Printf(TEXT("Spear Re-Entry — Bubble Vortex x%d"), PorpoiseChain),
                        FString::Printf(TEXT("พุ่งปักหัวลงน้ำ — พลังเกลียวฟอง x%d"), PorpoiseChain),
                        SplashPt, this, FLinearColor(0.42f, 0.96f, 0.92f, 1.0f));
                }
            }
            else
            {
                PorpoiseChain = 0;
                PorpoiseWindowTimer = 0.f;
                SwimPace = FMath::Max(SwimPace, 340.f);
                TriggerImpactShake(0.72f);
                if (Mode)
                {
                    Mode->SpawnSplashReentryVFX(SplashPt, ImpactSpeed, ScaleRatio, false);
                    Mode->TriggerGamepadHaptics(FMath::Clamp(0.78f * FMath::Sqrt(ScaleRatio), 0.65f, 1.0f), 0.24f, true);
                    Mode->PushDirectionalSubtitle(
                        TEXT("Heavy Water Splashdown"),
                        TEXT("กระแทกผิวน้ำเสียงดังสนั่น"),
                        SplashPt, this, FLinearColor(0.86f, 0.95f, 1.0f, 1.0f));
                }
            }
            NurseryAudio::PlayWaterSplashReentry(GetWorld(), bCleanSpearDive, ScaleRatio);
            SwimMedium = ESwimMedium::ReentryPlunge;
            ReentryPlungeTimer = 0.36f;
            AirRollAngle = 0.f;
        }
    }
    else
    {
        const FVector Velocity = SwimForward * (SwimPace * KickPulse) + LungeDir * LungeSpeed + VerticalMove;
        Move = Velocity * DeltaSeconds + AbilityMove;

        FVector NextPos = Position + Move;
        FVector EffVel = Move / FMath::Max(DeltaSeconds, 0.005f);
        ApplySoftBayBoundary(NextPos, EffVel);

        const double NextSurfaceZ = NurseryOcean::SampleWaterSurfaceZ(NextPos.X, NextPos.Y, WorldNow);
        const double FloorClearance = IsOvergrowthActive()
            ? FMath::Max(52.0, static_cast<double>(GetCapsuleRadius()) * 1.15)
            : 52.0;
        const double FloorZ = Seabed(NextPos.X, NextPos.Y) + FloorClearance;

        // Phase 2 (#162): Pure Momentum Breach! No artificial jump button — dive deep & surge upward >= 340 cm/s!
        if (NextPos.Z >= NextSurfaceZ - 4.0 && EffVel.Z >= 340.0)
        {
            NextPos.Z = NextSurfaceZ + 6.0;
            if (Mode)
                Mode->ApplyCoastalAntiBeaching(NextPos, EffVel, NextSurfaceZ);
            SetActorLocation(NextPos, false);
            TriggerBreachLaunch(EffVel, Mode && Mode->IsHoldingPrey());
        }
        else
        {
            if (NextPos.Z >= NextSurfaceZ - 16.0)
            {
                // Phase 2 (#161) + Phase 5 (#176): Gentle SurfaceSkim along the Gerstner wave crest + wave-lapping ripple SFX!
                NextPos.Z = FMath::Clamp(NextPos.Z, FloorZ, NextSurfaceZ + 4.0);
                SwimMedium = ESwimMedium::SurfaceSkim;
                SurfaceSkimRippleTimer -= DeltaSeconds;
                if (FMath::Abs(SwimPace) > 65.f && SurfaceSkimRippleTimer <= 0.f)
                {
                    SurfaceSkimRippleTimer = 0.46f;
                    NurseryAudio::PlaySurfaceSkimRipple(GetWorld(), GetCurrentScaleRatio());
                }
            }
            else
            {
                NextPos.Z = FMath::Max(NextPos.Z, FloorZ);
                SwimMedium = ReentryPlungeTimer > 0.f ? ESwimMedium::ReentryPlunge : ESwimMedium::Underwater;
            }

            if (Mode && NextPos.Z > NextSurfaceZ - 60.0)
                Mode->ApplyCoastalAntiBeaching(NextPos, EffVel, NextSurfaceZ);

            Move = NextPos - Position;
            AddActorWorldOffset(Move, true);
        }
    }
    if (Mode && Mode->IsTutorialActive())
    {
        if (Move.Size() > 1.f)
            Mode->NotifyTutorialSwim(static_cast<float>(Move.Size()));
        if (bActiveSprint)
            Mode->NotifyTutorialSprint(DeltaSeconds);
    }

    // Natural buoyancy hover bob + ballistic pitch alignment when Airborne!
    SuctionTimer = FMath::Max(0.f, SuctionTimer - DeltaSeconds);
    HoverTime += DeltaSeconds;
    const float ScaleRatio = CurrentScale / NurseryRules::StageScale(1, Species);
    const float AirArmBonus = (SwimMedium == ESwimMedium::Airborne) ? 52.f : 0.f;
    Boom->TargetArmLength = FMath::FInterpTo(Boom->TargetArmLength,
        DesiredArmLength * FMath::Lerp(1.f, FMath::Min(ScaleRatio, 15.f), 0.55f) + AirArmBonus, DeltaSeconds, 7.5f);

    const float SpeedFrac = SwimMedium == ESwimMedium::Airborne
        ? FMath::Clamp(static_cast<float>(AirVelocity.Size()) / 860.f, 0.35f, 1.f)
        : FMath::Clamp(FMath::Abs(SwimPace) / 700.f, 0.f, 1.f);
    const bool bForceAimPitch = IsBiteActive() || IsAbilityActive() || SwimInput.X > 0.05f;
    const float PitchAuthority = bForceAimPitch ? 1.f : FMath::SmoothStep(0.04f, 0.34f, SpeedFrac);
    const float IdlePitchBob = 3.2f * FMath::Sin(HoverTime * 1.45f) * (1.f - PitchAuthority);
    const float DesiredPitch = SwimMedium == ESwimMedium::Airborne
        ? FMath::Clamp(static_cast<float>(AirVelocity.Rotation().Pitch), -68.f, 68.f)
        : FMath::Lerp(IdlePitchBob, ClampedPitch, PitchAuthority);
    VisualPitch = FMath::FInterpTo(VisualPitch, DesiredPitch, DeltaSeconds, SwimMedium == ESwimMedium::Airborne ? 11.f : 7.5f);

    // Authentic species roll banking + expressive aerial roll flair while Airborne!
    const float MaxBank = IsMoray() ? 28.f : (IsClownfish() ? 22.f : 20.f);
    const float TargetRoll = SwimMedium == ESwimMedium::Airborne
        ? AirRollAngle
        : (TurnBend * MaxBank * FMath::Lerp(0.45f, 1.0f, SpeedFrac)
            + (IsClownfish() ? 3.5f * FMath::Sin(SwimPhase) * (0.4f + 0.6f * SpeedFrac) : 0.f));
    VisualRoll = FMath::FInterpTo(VisualRoll, TargetRoll, DeltaSeconds, 7.5f);

    const float WaddleYaw = SwimMedium == ESwimMedium::Airborne
        ? (AirElapsed < 0.26f ? 4.5f * FMath::Sin(SwimPhase) : 0.8f * FMath::Sin(SwimPhase))
        : (IsClownfish()
            ? (5.2f * FMath::Sin(SwimPhase) * FMath::Lerp(0.65f, 0.25f, SpeedFrac))
            : (IsMoray() ? 2.4f * FMath::Sin(SwimPhase) : 1.8f * FMath::Sin(SwimPhase) * SpeedFrac));
    const float BuoyancyZ = SwimMedium == ESwimMedium::Airborne
        ? 0.f
        : (1.f - SpeedFrac) * (IsClownfish() ? 3.4f : 2.1f) * FMath::Sin(HoverTime * 2.1f);
    const FVector VisualOffset(0.0, 0.0, BuoyancyZ);
    const FRotator VisualPose(VisualPitch, WaddleYaw, VisualRoll);

    Fish->SetRelativeLocation(VisualOffset);
    Fish->SetRelativeRotation(FishWorldQuat(VisualPose, BaseMeshYaw));
    if (bUsingSkeletalMesh && SkeletalFish)
    {
        SkeletalFish->SetRelativeLocation(VisualOffset);
        SkeletalFish->SetRelativeRotation(VisualPose.Quaternion() * SkelBaseRot);
        UpdateSkeletalAnimation(false, SpeedFrac, bActiveSprint || (SwimMedium == ESwimMedium::Airborne && AirElapsed < 0.28f));
    }

    const ANurseryPreviewMode* ModeForJaw = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode());
    const float VisualJaw = (ModeForJaw && ModeForJaw->IsHoldingPrey()) ? FMath::Max(BiteOpening, 0.48f) : BiteOpening;
    // Phase 1 (#156): True biological per-species tail-beat frequencies synced with Burst-and-Coast (motion_spec.json):
    // - When coasting (W released), tail relaxes smoothly while pectoral fins feather to stabilize!
    const float TurnBoost = FMath::Abs(TurnBend) * 0.34f;
    const float CoastRelax = bActivelyPropelling ? FMath::Lerp(0.58f, 1.0f, BurstWave) : 0.32f;
    const float TailAmp = IsClownfish()
        ? ((bActiveSprint ? 1.18f : FMath::Lerp(0.28f, 0.92f, SpeedFrac) * CoastRelax) + TurnBoost)
        : (IsMoray() ? (FMath::Lerp(0.36f, 1.18f, SpeedFrac) * FMath::Lerp(0.70f, 1.0f, BurstWave) + TurnBoost)
                     : ((bActiveSprint ? 1.08f : FMath::Lerp(0.22f, 0.82f, SpeedFrac) * CoastRelax) + TurnBoost));
    const float TailRate = IsClownfish()
        ? (bActiveSprint ? 10.8f : FMath::Lerp(3.6f, 8.2f, SpeedFrac) * FMath::Lerp(0.80f, 1.16f, BurstWave))
        : (IsMoray() ? FMath::Lerp(2.8f, 7.6f, SpeedFrac)
                     : (bActiveSprint ? 9.4f : FMath::Lerp(2.6f, 6.4f, SpeedFrac) * FMath::Lerp(0.76f, 1.18f, BurstWave)));
    const float PecRow = IsClownfish()
        ? FMath::Lerp(1.05f, 0.30f, SpeedFrac)
        : (IsMoray() ? 0.f : FMath::Lerp(0.85f, 0.18f, SpeedFrac) * (bActivelyPropelling ? 1.0f : 1.18f));
    Fish->SetScalarParameterValueOnMaterials(TEXT("JawOpen"), VisualJaw);
    Fish->SetScalarParameterValueOnMaterials(TEXT("TurnBend"), TurnBend);
    Fish->SetScalarParameterValueOnMaterials(TEXT("SwimAmp"), TailAmp);
    Fish->SetScalarParameterValueOnMaterials(TEXT("PecRow"), PecRow);
    // Phase 3 (#168): Dynamic Wet Glistening Fish Scales when breaching / surface skimming!
    const float TargetWetSheen = (SwimMedium == ESwimMedium::Airborne || SwimMedium == ESwimMedium::SurfaceSkim) ? 1.0f : 0.15f;
    FishWetSheen = FMath::FInterpTo(FishWetSheen, TargetWetSheen, DeltaSeconds, TargetWetSheen > FishWetSheen ? 10.f : 0.75f);
    if (FMath::Abs(FishWetSheen - LastPushedWetSheen) > 0.01f)
    {
        LastPushedWetSheen = FishWetSheen;
        Fish->SetScalarParameterValueOnMaterials(TEXT("WetSheen"), FishWetSheen);
        if (SkeletalFish)
            SkeletalFish->SetScalarParameterValueOnMaterials(TEXT("WetSheen"), FishWetSheen);
    }
    AdvanceSwimPhase(DeltaSeconds, TailRate);

    AdvanceDigestion(DeltaSeconds, bActiveSprint);

    // Phase 5 (#174-#175): Drive owned GPU Stateless Niagara VFX (Airborne Droplets, Tail Bubble Ribbon & Near-Camera Plankton)
    if (!IsRunningCommandlet())
    {
        const bool bInDive = !Mode || Mode->GetSessionState() == ENurserySessionState::Playing;
        const int32 Qual = Mode ? Mode->GetGraphicsQuality() : 2;
        if (AirborneDropletVFX)
        {
            const bool bWantDrops = bInDive && SwimMedium == ESwimMedium::Airborne;
            if (bWantDrops && !AirborneDropletVFX->IsActive())
                AirborneDropletVFX->Activate(false);
            else if (!bWantDrops && AirborneDropletVFX->IsActive())
                AirborneDropletVFX->Deactivate();
        }
        if (TailBubbleVFX)
        {
            const float TailBack = -44.f * FMath::Clamp(ScaleRatio, 0.8f, 3.8f);
            TailBubbleVFX->SetRelativeLocation(FVector(TailBack, 0.0, 0.0));
            const bool bWantTail = bInDive && SwimMedium != ESwimMedium::Airborne
                && (bActiveSprint || IsAbilityActive() || IsBiteActive() || SpearBoostTimer > 0.f || ReentryPlungeTimer > 0.f);
            if (bWantTail && !TailBubbleVFX->IsActive())
                TailBubbleVFX->Activate(false);
            else if (!bWantTail && TailBubbleVFX->IsActive())
                TailBubbleVFX->Deactivate();
        }
        if (PlanktonVFX)
        {
            const bool bWantPlk = !bCameraAboveWater && Qual >= 1;
            if (bWantPlk && !PlanktonVFX->IsActive())
                PlanktonVFX->Activate(false);
            else if (!bWantPlk && PlanktonVFX->IsActive())
                PlanktonVFX->Deactivate();
        }
    }

    UpdateUnderwaterGrade();
}

bool ANurserySwimmer::ExecuteBite()
{
    const float Cost = IsFrenzyActive() ? 0.f : NurseryRules::BiteStaminaCost;
    if (BiteElapsed >= 0.f || BiteRecovery > 0.f || Stamina < Cost)
        return false;

    Stamina -= Cost;
    BiteElapsed = 0.f;
    BiteOpening = 0.f;
    bBiteResolved = false;
    if (ANurseryPreviewMode* Mode = GetWorld() ? Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()) : nullptr)
        Mode->NotifyTutorialBite();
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
            Mode->NotifyTutorialSwallow();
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
    PrimaryActorTick.bTickEvenWhenPaused = true;
    ResetDefaultKeybinds();
}

void ANurseryPreviewMode::ResetDefaultKeybinds()
{
    Keybinds.SetNum(static_cast<int32>(ENurseryKeyAction::Count));
    Keybinds[static_cast<int32>(ENurseryKeyAction::SwimForward)]  = EKeys::W;
    Keybinds[static_cast<int32>(ENurseryKeyAction::SwimBackward)] = EKeys::S;
    Keybinds[static_cast<int32>(ENurseryKeyAction::SteerLeft)]    = EKeys::A;
    Keybinds[static_cast<int32>(ENurseryKeyAction::SteerRight)]   = EKeys::D;
    Keybinds[static_cast<int32>(ENurseryKeyAction::SwimUp)]       = EKeys::SpaceBar;
    Keybinds[static_cast<int32>(ENurseryKeyAction::SwimDown)]     = EKeys::C;
    Keybinds[static_cast<int32>(ENurseryKeyAction::Sprint)]       = EKeys::LeftShift;
    Keybinds[static_cast<int32>(ENurseryKeyAction::Bite)]         = EKeys::LeftMouseButton;
    Keybinds[static_cast<int32>(ENurseryKeyAction::Swallow)]      = EKeys::RightMouseButton;
    Keybinds[static_cast<int32>(ENurseryKeyAction::Ability)]      = EKeys::E;
    Keybinds[static_cast<int32>(ENurseryKeyAction::Interact)]     = EKeys::F;
    Keybinds[static_cast<int32>(ENurseryKeyAction::Pause)]        = EKeys::Escape;
    Keybinds[static_cast<int32>(ENurseryKeyAction::Help)]         = EKeys::H;
    Keybinds[static_cast<int32>(ENurseryKeyAction::PerfFps)]      = EKeys::F3;
    Keybinds[static_cast<int32>(ENurseryKeyAction::PhotoMode)]    = EKeys::P;
}

FKey ANurseryPreviewMode::GetKeybind(ENurseryKeyAction Action) const
{
    const int32 Idx = static_cast<int32>(Action);
    return Keybinds.IsValidIndex(Idx) ? Keybinds[Idx] : EKeys::Invalid;
}

FString ANurseryPreviewMode::GetKeybindLabel(ENurseryKeyAction Action) const
{
    const FKey K = GetKeybind(Action);
    if (K == EKeys::LeftMouseButton)  return TEXT("LMB");
    if (K == EKeys::RightMouseButton) return TEXT("RMB");
    if (K == EKeys::MiddleMouseButton) return TEXT("MMB");
    if (K == EKeys::LeftShift)        return TEXT("SHIFT");
    if (K == EKeys::LeftControl)      return TEXT("CTRL");
    if (K == EKeys::SpaceBar)         return TEXT("SPACE");
    if (K == EKeys::Escape)           return TEXT("ESC");
    return K.IsValid() ? K.GetDisplayName().ToString().ToUpper() : TEXT("---");
}

void ANurseryPreviewMode::SetKeybind(ENurseryKeyAction Action, const FKey& NewKey)
{
    const int32 Idx = static_cast<int32>(Action);
    if (!Keybinds.IsValidIndex(Idx) || !NewKey.IsValid())
        return;

    LastConflictNotice.Reset();
    ConflictNoticeTime = 0.f;
    for (int32 Other = 0; Other < Keybinds.Num(); ++Other)
    {
        if (Other != Idx && Keybinds[Other] == NewKey)
        {
            const FString OtherName = GetActionDisplayName(static_cast<ENurseryKeyAction>(Other), IsThai());
            LastConflictNotice = IsThai()
                ? FString::Printf(TEXT("! ปุ่มซ้ำกับ: %s"), *OtherName)
                : FString::Printf(TEXT("! Duplicate key shared with: %s"), *OtherName);
            ConflictNoticeTime = 4.0f;
            break;
        }
    }

    Keybinds[Idx] = NewKey;
    SaveProgress();
}

bool ANurseryPreviewMode::HasKeybindConflict(ENurseryKeyAction Action) const
{
    const int32 Idx = static_cast<int32>(Action);
    if (!Keybinds.IsValidIndex(Idx) || !Keybinds[Idx].IsValid())
        return false;
    for (int32 Other = 0; Other < Keybinds.Num(); ++Other)
    {
        if (Other != Idx && Keybinds[Other] == Keybinds[Idx])
            return true;
    }
    return false;
}

void ANurseryPreviewMode::ApplyAudioSettings() const
{
    NurseryAudio::SetAudioVolumes(MasterVolume, AmbienceVolume, SfxVolume);
}

void ANurseryPreviewMode::SetMasterVolume(float V, bool bSaveNow)
{
    MasterVolume = FMath::Clamp(V, 0.f, 1.f);
    ApplyAudioSettings();
    if (bSaveNow) SaveProgress();
}

void ANurseryPreviewMode::SetAmbienceVolume(float V, bool bSaveNow)
{
    AmbienceVolume = FMath::Clamp(V, 0.f, 1.f);
    ApplyAudioSettings();
    if (bSaveNow) SaveProgress();
}

void ANurseryPreviewMode::SetSfxVolume(float V, bool bSaveNow)
{
    SfxVolume = FMath::Clamp(V, 0.f, 1.f);
    ApplyAudioSettings();
    if (bSaveNow) SaveProgress();
}

void ANurseryPreviewMode::SetMouseSensitivity(float V, bool bSaveNow)
{
    MouseSensitivity = FMath::Clamp(V, 0.25f, 2.5f);
    if (bSaveNow) SaveProgress();
}

void ANurseryPreviewMode::FlushPendingSave()
{
    SaveProgress();
}

void ANurseryPreviewMode::SetInvertLookY(bool bInvert)
{
    bInvertLookY = bInvert;
    SaveProgress();
}

int32 ANurseryPreviewMode::GetWindowModeIndex() const
{
    if (const UGameUserSettings* GUS = GEngine ? GEngine->GetGameUserSettings() : nullptr)
    {
        const EWindowMode::Type Mode = GUS->GetFullscreenMode();
        if (Mode == EWindowMode::Fullscreen) return 2;
        if (Mode == EWindowMode::WindowedFullscreen) return 1;
    }
    return 0;
}

void ANurseryPreviewMode::CycleWindowMode()
{
    if (UGameUserSettings* GUS = GEngine ? GEngine->GetGameUserSettings() : nullptr)
    {
        const int32 Next = (GetWindowModeIndex() + 1) % 3;
        const EWindowMode::Type TargetMode = Next == 2 ? EWindowMode::Fullscreen
            : (Next == 1 ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed);
        GUS->SetFullscreenMode(TargetMode);
        GUS->ApplySettings(false);
    }
}

void ANurseryPreviewMode::SetDifficulty(ENurseryDifficulty NewDiff)
{
    Difficulty = NewDiff;
    SaveProgress();
}

float ANurseryPreviewMode::GetDifficultyDamageMult() const
{
    if (Difficulty == ENurseryDifficulty::Chill) return 0.65f;
    if (Difficulty == ENurseryDifficulty::Apex)  return 1.35f;
    return 1.0f;
}

float ANurseryPreviewMode::GetDifficultySpeedMult() const
{
    if (Difficulty == ENurseryDifficulty::Chill) return 0.78f;
    if (Difficulty == ENurseryDifficulty::Apex)  return 1.18f;
    return 1.0f;
}

float ANurseryPreviewMode::GetDifficultyRecoveryMult() const
{
    if (Difficulty == ENurseryDifficulty::Chill) return 1.30f;
    if (Difficulty == ENurseryDifficulty::Apex)  return 0.85f;
    return 1.0f;
}

float ANurseryPreviewMode::GetSurvivalDangerMult() const
{
    if (DiveMode != ENurseryDiveMode::Survival)
        return 1.0f;
    return 1.0f + FMath::Clamp(SurvivalElapsed / 240.f, 0.f, 0.65f);
}

void ANurseryPreviewMode::HandleSurvivalDeath(ANurserySwimmer* Player)
{
    bRoundLost = true;
    BestSurvivalSeconds = FMath::Max(BestSurvivalSeconds, SurvivalElapsed);
    BankAndBuildDiveReport(Player, false, true);
}

FString ANurseryPreviewMode::GetDeathKillerName(bool bThai) const
{
    const FString& Chosen = bThai ? DeathKillerTh : DeathKillerEn;
    if (!Chosen.IsEmpty())
        return Chosen;
    return bThai ? TEXT("นักล่าแห่งแนวปะการัง") : TEXT("Reef Predator");
}

void ANurseryPreviewMode::HandlePlayerDeath(ANurserySwimmer* Player, const FString& KillerEn, const FString& KillerTh)
{
    if (bPlayerDead)
        return;

    bPlayerDead = true;
    DeathElapsedSeconds = 0.f;
    bOvergrowthFinaleActive = false;
    bPhotoMode = false;
    if (GetWorld())
        UGameplayStatics::SetGamePaused(GetWorld(), false);
    bShowKeybinds = false;
    RebindingActionIndex = INDEX_NONE;
    DeathKillerEn = KillerEn;
    DeathKillerTh = KillerTh;
    DeathStageReached = Player ? FMath::Max(1, Player->GetStage()) : FMath::Max(1, DiveMaxStage);
    DeathKills = Player ? FMath::Max(Player->GetKills(), DiveAccumulatedKills) : DiveAccumulatedKills;
    DeathDiveDuration = (DiveMode == ENurseryDiveMode::Survival) ? SurvivalElapsed : DiveElapsedSeconds;

    if (Player)
    {
        SpawnBloodPlume(Player->GetActorLocation());
        Player->TriggerImpactShake(1.35f);
    }
    TriggerGamepadHaptics(1.0f, 0.42f, true);
    NurseryAudio::PlayDeathSting(GetWorld());
    ApplyCursorModeForSession();
}

void ANurseryPreviewMode::RespawnAfterDeath(ANurserySwimmer* Player)
{
    bPlayerDead = false;
    DeathElapsedSeconds = 0.f;
    DeathKillerEn.Reset();
    DeathKillerTh.Reset();

    if (DiveMode == ENurseryDiveMode::Survival || DiveMode == ENurseryDiveMode::Timed)
    {
        StartDive(Player);
        return;
    }

    bRoundLost = false;
    bRoundWon = false;
    bPlayerThreatened = false;
    HeldFishIndex = INDEX_NONE;
    if (Player)
    {
        const FVector SafeSpawn = GetStartLocationFor(ActiveSpecies);
        Player->ResetToStart(SafeSpawn, ActiveSpecies);
        // Push nearby aggressive predators clear of spawn so player NEVER gets spawn-camped on frame 1!
        for (FReefFish& F : ReefFish)
        {
            if (F.bRemoved || F.bDead || !F.Actor.IsValid())
                continue;
            const bool bHostile = F.Species == ENurserySpecies::RivalPredator
                || F.Species == ENurserySpecies::ReefShark
                || F.Species == ENurserySpecies::Barracuda
                || F.Species == ENurserySpecies::Moray
                || F.bApexBoss;
            if (!bHostile)
                continue;
            const FVector FPos = F.Actor->GetActorLocation();
            if (FVector::DistSquared(FPos, SafeSpawn) < FMath::Square(680.0))
            {
                const FVector Away = (FPos - SafeSpawn).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
                FVector Reposition = SafeSpawn + Away * 780.0;
                Reposition.X = FMath::Clamp(Reposition.X, -3200.0, 3200.0);
                Reposition.Y = FMath::Clamp(Reposition.Y, -3200.0, 3200.0);
                Reposition.Z = FMath::Clamp(Reposition.Z, Seabed(Reposition.X, Reposition.Y) + 110.0, -110.0);
                F.Actor->SetActorLocation(Reposition, false, nullptr, ETeleportType::TeleportPhysics);
                F.StrikeWindup = 0.f;
                F.StrikeTime = 0.f;
                F.PursuitMemory = 0.f;
                F.AttackCooldown = 2.5f;
            }
        }
        UpdateBeacons(Player);
        for (int32 i = 0; i < 8; ++i)
            SpawnSprintBubble(SafeSpawn + FVector(FMath::FRandRange(-32.f, 32.f), FMath::FRandRange(-32.f, 32.f), FMath::FRandRange(-18.f, 16.f)));
    }
    ApplyCursorModeForSession();
    NurseryAudio::PlayDivePlunge(GetWorld());
}

void ANurseryPreviewMode::SetScreenShakeEnabled(bool bEnabled)
{
    bScreenShake = bEnabled;
    SaveProgress();
}

void ANurseryPreviewMode::SetHitStopEnabled(bool bEnabled)
{
    bHitStop = bEnabled;
    SaveProgress();
}

void ANurseryPreviewMode::SetGraphicsQuality(int32 Level)
{
    GraphicsQuality = FMath::Clamp(Level, 0, 2);
    if (UGameUserSettings* GUS = GEngine ? GEngine->GetGameUserSettings() : nullptr)
    {
        GUS->SetOverallScalabilityLevel(GraphicsQuality);
        GUS->ApplyNonResolutionSettings();
    }
    if (UVolumetricCloudComponent* Cloud = VolumetricCloudComp.Get())
    {
        Cloud->SetVisibility(GraphicsQuality >= 1);
        const float ViewScale = bCloudsAboveWaterMode
            ? (GraphicsQuality >= 2 ? 0.56f : 0.38f)
            : (GraphicsQuality >= 2 ? 0.34f : 0.24f);
        const float ShadowScale = bCloudsAboveWaterMode
            ? (GraphicsQuality >= 2 ? 0.40f : 0.26f)
            : (GraphicsQuality >= 2 ? 0.24f : 0.18f);
        Cloud->SetViewSampleCountScale(ViewScale);
        Cloud->SetShadowViewSampleCountScale(ShadowScale);
    }
    SaveProgress();
}

float ANurseryPreviewMode::GetCurrentFogDensity() const
{
    const UExponentialHeightFogComponent* Fog = FogComp.Get();
    return Fog ? Fog->FogDensity : 0.f;
}

FString ANurseryPreviewMode::BuildDiagnosticSessionContext(const ANurserySwimmer* Player) const
{
    const TCHAR* SpeciesStr = ActiveSpecies == EPlayerSpecies::Clownfish ? TEXT("Ocellaris Clownfish")
        : (ActiveSpecies == EPlayerSpecies::MorayEel ? TEXT("Giant Moray Eel") : TEXT("Coral Hind"));
    const TCHAR* ModeStr = DiveMode == ENurseryDiveMode::Nursery ? TEXT("Nursery Campaign")
        : (DiveMode == ENurseryDiveMode::Timed ? TEXT("Timed 10:00")
        : (DiveMode == ENurseryDiveMode::Survival ? TEXT("Survival (1 Life)") : TEXT("Free Swim")));
    const TCHAR* StateStr = SessionState == ENurserySessionState::Title ? TEXT("Title")
        : (SessionState == ENurserySessionState::Paused ? TEXT("Paused") : TEXT("Playing"));
    const TCHAR* QualStr = GraphicsQuality <= 0 ? TEXT("Low") : (GraphicsQuality == 1 ? TEXT("Medium") : TEXT("High"));
    const int32 StageVal = Player ? Player->GetStage() : 1;
    const float LengthM = Player ? Player->GetPlayerLengthMeters() : 0.f;
    const float FpsVal = SmoothedFrameMs > 0.1f ? (1000.f / SmoothedFrameMs) : 0.f;

    return FString::Printf(
        TEXT("Map             : %s\n")
        TEXT("Species         : %s\n")
        TEXT("DiveMode        : %s\n")
        TEXT("SessionState    : %s (PhotoMode=%d, OvergrowthFinale=%d)\n")
        TEXT("Stage           : %d\n")
        TEXT("Length          : %.2f m\n")
        TEXT("Prestige        : %d\n")
        TEXT("FPS             : %.1f (FrameMs=%.2f ms, WorstFrameMs=%.2f ms)\n")
        TEXT("LoadTimeMs      : %.1f ms\n")
        TEXT("GraphicsQuality : %s (%d)\n")
        TEXT("Language        : %s\n"),
        *GetMapDisplayName(ActiveMap, false),
        SpeciesStr,
        ModeStr,
        StateStr,
        bPhotoMode ? 1 : 0,
        bOvergrowthFinaleActive ? 1 : 0,
        StageVal,
        LengthM,
        ApexPrestigeLevel,
        FpsVal,
        SmoothedFrameMs,
        WorstFrameMs,
        WorldLoadMs,
        QualStr,
        GraphicsQuality,
        IsThai() ? TEXT("Thai") : TEXT("English"));
}

bool ANurseryPreviewMode::ExportBugReportBundle(FString& OutPath)
{
    const ANurserySwimmer* Player = nullptr;
    if (const UWorld* CurWorld = GetWorld())
    {
        if (const APlayerController* PC = CurWorld->GetFirstPlayerController())
        {
            Player = Cast<ANurserySwimmer>(PC->GetPawn());
        }
    }

    const FString SessionCtx = BuildDiagnosticSessionContext(Player);
    NurseryDiagnostics::UpdateCrashSessionSnapshot(SessionCtx);
    const bool bOk = NurseryDiagnostics::ExportDiagnosticBundle(GetWorld(), SessionCtx, OutPath);
    if (bOk)
    {
        const FString CleanFile = FPaths::GetCleanFilename(OutPath);
        BugReportToastText = IsThai()
            ? FString::Printf(TEXT("ส่งออก Log แล้ว: Saved/BugReports/%s"), *CleanFile)
            : FString::Printf(TEXT("Bug Report Saved: Saved/BugReports/%s"), *CleanFile);
        BugReportToastTime = 4.4f;
        UE_LOG(LogTemp, Log, TEXT("[NurseryDiagnostics] Exported bug report bundle: %s"), *OutPath);
    }
    else
    {
        BugReportToastText = IsThai()
            ? TEXT("ไม่สามารถส่งออกไฟล์รายงานบั๊กได้")
            : TEXT("Failed to export Bug Report & Log");
        BugReportToastTime = 3.5f;
    }
    return bOk;
}

void ANurseryPreviewMode::LogCapturePerfTelemetry(const ANurserySwimmer* Player) const
{
    double UsedMemMB = 0.0;
    double PeakMemMB = 0.0;
    NurseryDiagnostics::GetLiveMemoryStatsMB(UsedMemMB, PeakMemMB);
    UE_LOG(LogTemp, Display,
        TEXT("NURSERY_CAPTURE_PERF (frameMs=%.2f, fps=%.1f, camAbove=%d, fog=%.5f, loadMs=%.1f, memMB=%.1f)"),
        SmoothedFrameMs,
        SmoothedFrameMs > 0.1f ? (1000.f / SmoothedFrameMs) : 0.f,
        Player && Player->IsCameraAboveWater() ? 1 : 0,
        GetCurrentFogDensity(),
        WorldLoadMs,
        UsedMemMB);
}

void ANurseryPreviewMode::TriggerCaptureHighResShot() const
{
    if (!GetWorld())
        return;
    if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
    {
        int32 ShotW = 1280;
        int32 ShotH = 720;
        FParse::Value(FCommandLine::Get(), TEXT("ResX="), ShotW);
        FParse::Value(FCommandLine::Get(), TEXT("ResY="), ShotH);
        ShotW = FMath::Clamp(ShotW, 640, 3840);
        ShotH = FMath::Clamp(ShotH, 360, 2160);
        PC->ConsoleCommand(FString::Printf(TEXT("HighResShot %dx%d"), ShotW, ShotH));
    }
}

void ANurseryPreviewMode::CycleGraphicsQuality()
{
    SetGraphicsQuality((GraphicsQuality + 1) % 3);
}

void ANurseryPreviewMode::TriggerHitStop(float DurationSeconds)
{
    if (!bHitStop || FParse::Param(FCommandLine::Get(), TEXT("NurserySmoke")) || !GetWorld())
        return;
    HitStopRemaining = FMath::Max(HitStopRemaining, FMath::Clamp(DurationSeconds, 0.02f, 0.08f));
    UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 0.14f);
}

FString ANurseryPreviewMode::GetOceanEventBannerText() const
{
    const bool bThai = IsThai();
    switch (ActiveOceanEvent)
    {
    case EOceanEventKind::ChromisMigration:
        return bThai ? TEXT("เหตุการณ์ทะเล: ฝูงปลา Chromis อพยพผ่านแนวปะการัง!") : TEXT("OCEAN EVENT: CHROMIS MIGRATION SURGE!");
    case EOceanEventKind::GiantCarcass:
        return bThai ? TEXT("เหตุการณ์ทะเล: พบซากปลายักษ์ลอยตกสู่ก้นอ่าว (ระวังนักล่า!)") : TEXT("OCEAN EVENT: GIANT REEF CARCASS DRIFTING TO SEABED!");
    case EOceanEventKind::SharkRaid:
        return bThai ? TEXT("เหตุการณ์ทะเล: ฉลามครีบดำบุกเข้ามาล่าในแนวปะการัง!") : TEXT("OCEAN EVENT: BLACKTIP SHARK RAID IN THE LAGOON!");
    default:
        return TEXT("");
    }
}

void ANurseryPreviewMode::TriggerOceanEvent(EOceanEventKind Kind, const ANurserySwimmer* Player)
{
    ActiveOceanEvent = Kind;
    OceanEventBannerTime = 8.5f;
    const FVector RefPos = Player ? Player->GetActorLocation() : FVector(200.0, 0.0, -340.0);

    if (Kind == EOceanEventKind::ChromisMigration)
    {
        const FVector SpawnBase = RefPos + FVector(650.0, -320.0, 40.0);
        for (int32 i = 0; i < 8; ++i)
        {
            const FVector Pos = SpawnBase + FVector(FMath::FRandRange(-130.f, 130.f), FMath::FRandRange(-130.f, 130.f), FMath::FRandRange(-45.f, 45.f));
            SpawnFish(ENurserySpecies::Chromis, Pos, RefPos + FVector(200.0, 260.0, 0.0), 77, i * 0.6f);
        }
        NurseryAudio::PlayNestCue(GetWorld());
        if (Player)
        {
            PushDirectionalSubtitle(
                TEXT("Chromis Migration sweeping through the reef!"),
                TEXT("ฝูงปลา Chromis กำลังอพยพผ่านแนวปะการัง!"),
                SpawnBase, Player, FLinearColor(0.54f, 0.94f, 0.96f, 1.f));
        }
    }
    else if (Kind == EOceanEventKind::GiantCarcass)
    {
        const FVector DropCenter(FMath::Clamp(RefPos.X + 420.0, -9000.0, 9000.0),
            FMath::Clamp(RefPos.Y + 260.0, -9000.0, 9000.0), -260.0);
        for (int32 i = 0; i < 6; ++i)
        {
            SpawnMorsel(DropCenter + FVector(FMath::FRandRange(-65.f, 65.f), FMath::FRandRange(-65.f, 65.f), FMath::FRandRange(-20.f, 20.f)),
                EFoodKind::Flesh);
        }
        SpawnBloodPlume(DropCenter);
        NurseryAudio::PlayRivalCue(GetWorld());
        if (Player)
        {
            PushDirectionalSubtitle(
                TEXT("Whale Fall carcass drifting to the seabed!"),
                TEXT("ซากปลายักษ์กำลังจมลงสู่พื้นทราย!"),
                DropCenter, Player, FLinearColor(1.0f, 0.80f, 0.44f, 1.f));
        }
    }
    else if (Kind == EOceanEventKind::SharkRaid)
    {
        const FVector RaidPos(FMath::Clamp(RefPos.X + 980.0, -9000.0, 9000.0),
            FMath::Clamp(RefPos.Y - 480.0, -9000.0, 9000.0), -340.0);
        SpawnFish(ENurserySpecies::ReefShark, RaidPos, RefPos, 115, 0.8f);
        NurseryAudio::PlayRivalCue(GetWorld());
        if (Player)
        {
            PushDirectionalSubtitle(
                TEXT("Blacktip Shark Raid entering the waters!"),
                TEXT("ฝูงฉลามครีบดำบุกเข้ามาในน่านน้ำ!"),
                RaidPos, Player, FLinearColor(1.0f, 0.46f, 0.34f, 1.f));
        }
    }
}

void ANurseryPreviewMode::AdvanceOceanEvents(float DeltaSeconds, const ANurserySwimmer* Player)
{
    OceanEventBannerTime = FMath::Max(0.f, OceanEventBannerTime - DeltaSeconds);
    if (bRoundWon || bRoundLost || bOvergrowthFinaleActive || !Player)
        return;

    // #181 Living Ocean Cycle: FreeSwim Boss Tier Respawn (95s after biome Apex Boss is slain!)
    if (DiveMode == ENurseryDiveMode::FreeSwim && !IsActiveBossAlive() && BossRespawnTimer > 0.f)
    {
        BossRespawnTimer = FMath::Max(0.f, BossRespawnTimer - DeltaSeconds);
        if (BossRespawnTimer <= 0.f)
        {
            ActiveBossTier = FMath::Max(1, ActiveBossTier) + 1;
            RespawnBiomeApexBoss(Player);
        }
    }

    // #181 Tuned non-overlapping 85-110s FreeSwim cadence cycling Migration -> WhaleFall -> SharkRaid!
    if (OceanEventBannerTime > 0.f)
        return;

    OceanEventTimer -= DeltaSeconds;
    if (OceanEventTimer <= 0.f)
    {
        static const float FreeSwimCadence[3] = { 90.f, 105.f, 88.f };
        if (DiveMode == ENurseryDiveMode::FreeSwim)
            OceanEventTimer = FreeSwimCadence[NextOceanEventCycle % 3];
        else if (DiveMode == ENurseryDiveMode::Survival)
            OceanEventTimer = 68.f;
        else
            OceanEventTimer = 130.f;

        const EOceanEventKind Cycle[3] = {
            EOceanEventKind::ChromisMigration,
            EOceanEventKind::GiantCarcass,
            EOceanEventKind::SharkRaid
        };
        TriggerOceanEvent(Cycle[NextOceanEventCycle % 3], Player);
        ++NextOceanEventCycle;
    }
}

FString ANurseryPreviewMode::GetActionDisplayName(ENurseryKeyAction Action, bool bThai)
{
    switch (Action)
    {
    case ENurseryKeyAction::SwimForward:  return bThai ? TEXT("ว่ายไปข้างหน้า") : TEXT("Swim Forward");
    case ENurseryKeyAction::SwimBackward: return bThai ? TEXT("ว่ายถอยหลัง / ชะลอ") : TEXT("Swim Back / Brake");
    case ENurseryKeyAction::SteerLeft:    return bThai ? TEXT("เลี้ยวซ้าย") : TEXT("Steer Left");
    case ENurseryKeyAction::SteerRight:   return bThai ? TEXT("เลี้ยวขวา") : TEXT("Steer Right");
    case ENurseryKeyAction::SwimUp:       return bThai ? TEXT("ว่ายขึ้นสู่ผิวน้ำ") : TEXT("Swim Up / Ascend");
    case ENurseryKeyAction::SwimDown:     return bThai ? TEXT("ดำดิ่งลงลึก") : TEXT("Swim Down / Dive");
    case ENurseryKeyAction::Sprint:       return bThai ? TEXT("เร่งความเร็ว / พุ่ง") : TEXT("Sprint / Burst");
    case ENurseryKeyAction::Bite:         return bThai ? TEXT("กัด / คาบเหยื่อ") : TEXT("Bite / Grab Prey");
    case ENurseryKeyAction::Swallow:      return bThai ? TEXT("กลืน / กินอาหาร") : TEXT("Swallow / Eat");
    case ENurseryKeyAction::Ability:      return bThai ? TEXT("ใช้สกิลประจำสายพันธุ์") : TEXT("Species Ability");
    case ENurseryKeyAction::Interact:     return bThai ? TEXT("วางไข่ / ป้อนลูกปลา") : TEXT("Tend Nest / Interact");
    case ENurseryKeyAction::Pause:        return bThai ? TEXT("พักเกม / เมนู") : TEXT("Pause / Menu");
    case ENurseryKeyAction::Help:         return bThai ? TEXT("แสดงคู่มือปุ่ม") : TEXT("Toggle Controls HUD");
    case ENurseryKeyAction::PerfFps:      return bThai ? TEXT("แสดง FPS") : TEXT("Toggle FPS Counter");
    case ENurseryKeyAction::PhotoMode:    return bThai ? TEXT("โหมดถ่ายภาพ (หยุดเวลา)") : TEXT("Photo Mode (Freeze)");
    default:                              return TEXT("");
    }
}

void ANurseryPreviewMode::ApplyCursorModeForSession()
{
    if (!GetWorld())
        return;
    APlayerController* PC = GetWorld()->GetFirstPlayerController();
    if (!PC)
        return;
    const bool bMenuMode = SessionState != ENurserySessionState::Playing || bPhotoMode || bPlayerDead || bOvergrowthFinaleActive;
    PC->bShowMouseCursor = bMenuMode;
    PC->bEnableClickEvents = bMenuMode;
    PC->bEnableMouseOverEvents = bMenuMode;
    PC->CurrentMouseCursor = bMenuMode ? EMouseCursor::None : EMouseCursor::Default;
    if (bMenuMode)
    {
        FInputModeGameAndUI InputMode;
        InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        InputMode.SetHideCursorDuringCapture(false);
        PC->SetInputMode(InputMode);
    }
    else
    {
        FInputModeGameOnly InputMode;
        PC->SetInputMode(InputMode);
    }
}

void ANurseryPreviewMode::QuitToDesktop()
{
    if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
        UKismetSystemLibrary::QuitGame(GetWorld(), PC, EQuitPreference::Quit, false);
    else
        FPlatformMisc::RequestExit(false);
}

// ============================================================================
// AAA Phase A Retention Core (#132-#139 + #49, #61, #92)
// ============================================================================

void ANurseryPreviewMode::AddPearls(int32 Amount)
{
    if (Amount == 0)
        return;
    Pearls = FMath::Max(0, Pearls + Amount);
    SaveProgress();
}

int32 ANurseryPreviewMode::GetEvolutionLevel(EPlayerSpecies Species, EEvolutionStat Stat) const
{
    const int32 S = FMath::Clamp(static_cast<int32>(Species), 0, 2);
    const int32 T = FMath::Clamp(static_cast<int32>(Stat), 0, 3);
    return FMath::Clamp(EvolutionLevels[S * 4 + T], 0, NurseryRules::MaxEvolutionTier);
}

bool ANurseryPreviewMode::CanPurchaseEvolution(EPlayerSpecies Species, EEvolutionStat Stat) const
{
    const int32 Cur = GetEvolutionLevel(Species, Stat);
    if (Cur >= NurseryRules::MaxEvolutionTier)
        return false;
    const int32 Cost = NurseryRules::EvolutionCostForTier(Cur);
    return Cost > 0 && Pearls >= Cost;
}

bool ANurseryPreviewMode::PurchaseEvolution(EPlayerSpecies Species, EEvolutionStat Stat, ANurserySwimmer* Player)
{
    if (!CanPurchaseEvolution(Species, Stat))
        return false;
    const int32 S = FMath::Clamp(static_cast<int32>(Species), 0, 2);
    const int32 T = FMath::Clamp(static_cast<int32>(Stat), 0, 3);
    const int32 Cost = NurseryRules::EvolutionCostForTier(EvolutionLevels[S * 4 + T]);
    Pearls -= Cost;
    EvolutionLevels[S * 4 + T] = FMath::Min(NurseryRules::MaxEvolutionTier, EvolutionLevels[S * 4 + T] + 1);
    UnlockAchievement(EAchievementId::FirstEvolution);
    SaveProgress();
    NurseryAudio::PlayUpgradeEvolve(GetWorld());
    if (Player && Player->GetPlayerSpecies() == Species)
    {
        Player->RefreshEvolutionStats();
        if (SessionState == ENurserySessionState::Title)
            Player->TriggerSpeciesShowcaseFlare();
    }
    return true;
}

float ANurseryPreviewMode::GetEvolutionVitalityMult(EPlayerSpecies Species) const
{
    const float Base = NurseryRules::VitalityMultForTier(GetEvolutionLevel(Species, EEvolutionStat::Vitality));
    return GetEquippedMutation(Species) == EEvolutionMutation::ArmoredBone ? (Base * 1.15f) : Base;
}

float ANurseryPreviewMode::GetEvolutionJawMult(EPlayerSpecies Species) const
{
    const float Base = NurseryRules::JawMultForTier(GetEvolutionLevel(Species, EEvolutionStat::Jaw));
    return GetEquippedMutation(Species) == EEvolutionMutation::BioLuminous ? (Base * 1.12f) : Base;
}

float ANurseryPreviewMode::GetEvolutionFinsMult(EPlayerSpecies Species) const
{
    const float Base = NurseryRules::FinsMultForTier(GetEvolutionLevel(Species, EEvolutionStat::Fins));
    return GetEquippedMutation(Species) == EEvolutionMutation::AbyssShadow ? (Base * 1.14f) : Base;
}

float ANurseryPreviewMode::GetEvolutionGillsMult(EPlayerSpecies Species) const
{
    return NurseryRules::GillsMultForTier(GetEvolutionLevel(Species, EEvolutionStat::Gills));
}

// ============================================================================
// AAA Phase C Content & Depth (#146 Apex Bounties, #147 4 Biomes, #148 Mutations)
// ============================================================================

bool ANurseryPreviewMode::IsMutationUnlocked(EPlayerSpecies Species, EEvolutionMutation Mut) const
{
    if (Mut == EEvolutionMutation::None)
        return true;
    const int32 S = FMath::Clamp(static_cast<int32>(Species), 0, 2);
    const uint8 Bit = static_cast<uint8>(1u << static_cast<uint8>(Mut));
    return (UnlockedMutationsMask[S] & Bit) != 0;
}

EEvolutionMutation ANurseryPreviewMode::GetEquippedMutation(EPlayerSpecies Species) const
{
    const int32 S = FMath::Clamp(static_cast<int32>(Species), 0, 2);
    const uint8 Val = FMath::Clamp<uint8>(EquippedMutations[S], 0, 3);
    return static_cast<EEvolutionMutation>(Val);
}

int32 ANurseryPreviewMode::GetMutationCost(EEvolutionMutation Mut) const
{
    const int32 Base = NurseryRules::BaseMutationCost(Mut);
    // Slaying any Named Apex Boss unlocks a permanent -25% Apex Hunter discount on Mutation Sets!
    return GetDefeatedBossCount() > 0 ? FMath::RoundToInt(Base * 0.75f) : Base;
}

bool ANurseryPreviewMode::CanPurchaseMutation(EPlayerSpecies Species, EEvolutionMutation Mut) const
{
    if (Mut == EEvolutionMutation::None || IsMutationUnlocked(Species, Mut))
        return false;
    const int32 Cost = GetMutationCost(Mut);
    return Cost > 0 && Pearls >= Cost;
}

bool ANurseryPreviewMode::PurchaseOrEquipMutation(EPlayerSpecies Species, EEvolutionMutation Mut, ANurserySwimmer* Player)
{
    const int32 S = FMath::Clamp(static_cast<int32>(Species), 0, 2);
    if (Mut == EEvolutionMutation::None)
    {
        UnequipMutation(Species, Player);
        return true;
    }

    if (!IsMutationUnlocked(Species, Mut))
    {
        const int32 Cost = GetMutationCost(Mut);
        if (Cost <= 0 || Pearls < Cost)
            return false;
        Pearls -= Cost;
        UnlockedMutationsMask[S] |= static_cast<uint8>(1u << static_cast<uint8>(Mut));
        NurseryAudio::PlayUpgradeEvolve(GetWorld());
        UnlockAchievement(EAchievementId::MutantAwakened);
    }
    else
    {
        NurseryAudio::PlayUiClick(GetWorld());
    }

    EquippedMutations[S] = static_cast<uint8>(Mut);
    SaveProgress();
    if (Player && Player->GetPlayerSpecies() == Species)
    {
        Player->RefreshEvolutionStats();
        if (SessionState == ENurserySessionState::Title)
            Player->TriggerSpeciesShowcaseFlare();
    }
    return true;
}

void ANurseryPreviewMode::UnequipMutation(EPlayerSpecies Species, ANurserySwimmer* Player)
{
    const int32 S = FMath::Clamp(static_cast<int32>(Species), 0, 2);
    EquippedMutations[S] = 0;
    SaveProgress();
    if (Player && Player->GetPlayerSpecies() == Species)
    {
        Player->RefreshEvolutionStats();
    }
}

float ANurseryPreviewMode::GetMutationDamageTakenMult(EPlayerSpecies Species) const
{
    return GetEquippedMutation(Species) == EEvolutionMutation::ArmoredBone ? 0.72f : 1.0f;
}

float ANurseryPreviewMode::GetMutationCooldownMult(EPlayerSpecies Species) const
{
    return GetEquippedMutation(Species) == EEvolutionMutation::BioLuminous ? 0.75f : 1.0f;
}

float ANurseryPreviewMode::GetMutationStealthDetectMult(EPlayerSpecies Species) const
{
    return GetEquippedMutation(Species) == EEvolutionMutation::AbyssShadow ? 0.75f : 1.0f;
}

bool ANurseryPreviewMode::IsBossDefeatedEver(EApexBossId Id) const
{
    const uint8 Bit = NurseryRules::BossBitMask(Id);
    return Bit != 0 && (DefeatedBossesMask & Bit) != 0;
}

int32 ANurseryPreviewMode::GetDefeatedBossCount() const
{
    int32 Count = 0;
    for (uint8 i = 1; i <= 4; ++i)
        if (IsBossDefeatedEver(static_cast<EApexBossId>(i)))
            ++Count;
    return Count;
}

bool ANurseryPreviewMode::IsActiveBossAlive() const
{
    return ReefFish.IsValidIndex(ActiveBossIndex)
        && !ReefFish[ActiveBossIndex].bDead
        && !ReefFish[ActiveBossIndex].bRemoved
        && ReefFish[ActiveBossIndex].Actor.IsValid();
}

FVector ANurseryPreviewMode::GetActiveBossLocation() const
{
    return IsActiveBossAlive() ? ReefFish[ActiveBossIndex].Actor->GetActorLocation() : FVector::ZeroVector;
}

bool ANurseryPreviewMode::TryGetNearestThreatDirection(const ANurserySwimmer* Player, FVector& OutThreatLocation, float& OutUrgency, bool& OutIsBoss) const
{
    OutThreatLocation = FVector::ZeroVector;
    OutUrgency = 0.f;
    OutIsBoss = false;
    if (!Player || IsRoundWon())
        return false;

    const FVector PlayerLoc = Player->GetActorLocation();
    float BestUrgency = 0.f;
    for (const FReefFish& Fish : ReefFish)
    {
        if (Fish.bDead || Fish.bRemoved || !Fish.Actor.IsValid())
            continue;
        const bool bPredator = Fish.bApexBoss
            || Fish.Species == ENurserySpecies::ReefShark
            || Fish.Species == ENurserySpecies::Barracuda
            || Fish.Species == ENurserySpecies::Moray
            || Fish.Species == ENurserySpecies::RivalPredator
            || Fish.bContesting;
        if (!bPredator)
            continue;

        const FVector FishLoc = Fish.Actor->GetActorLocation();
        const float Dist = static_cast<float>(FVector::Dist(PlayerLoc, FishLoc));
        const float MaxRange = Fish.bApexBoss ? 1900.f : 1350.f;
        if (Dist > MaxRange)
            continue;

        // Only alert if predator is actively stalking, winding up, contesting, or very close!
        const bool bActiveThreat = Fish.StrikeWindup > 0.f || Fish.StrikeTime > 0.f
            || Fish.PursuitMemory > 0.1f || Fish.bContesting || Fish.bApexBoss
            || Dist < 720.f;
        if (!bActiveThreat)
            continue;

        float Urgency = FMath::Clamp(1.f - (Dist / MaxRange), 0.18f, 1.f);
        if (Fish.StrikeWindup > 0.f || Fish.StrikeTime > 0.f)
            Urgency = 1.f;
        else if (Fish.bApexBoss)
            Urgency = FMath::Max(Urgency, 0.55f);

        if (Urgency > BestUrgency)
        {
            BestUrgency = Urgency;
            OutThreatLocation = FishLoc;
            OutUrgency = Urgency;
            OutIsBoss = Fish.bApexBoss;
        }
    }
    return BestUrgency > 0.01f;
}

bool ANurseryPreviewMode::HasActiveBossNearby(const ANurserySwimmer* Player, FString& OutName, FString& OutTitle,
    int32& OutHP, int32& OutMaxHP, bool& OutEnraged, EApexBossId& OutBossId) const
{
    if (!Player || !IsActiveBossAlive())
        return false;
    const FReefFish& Boss = ReefFish[ActiveBossIndex];
    const double DistSq = FVector::DistSquared(Player->GetActorLocation(), Boss.Actor->GetActorLocation());
    const bool bEngaged = Boss.Health < Boss.MaxHealth;
    if (!bEngaged && DistSq > FMath::Square(2400.0))
        return false;
    const bool bThai = IsThai();
    OutName = GetBossName(Boss.BossId, bThai);
    OutTitle = GetBossTitle(Boss.BossId, bThai);
    if (ActiveBossTier >= 2)
    {
        OutTitle += bThai
            ? FString::Printf(TEXT(" · ระดับ %d"), ActiveBossTier)
            : FString::Printf(TEXT(" · Tier %d"), ActiveBossTier);
    }
    OutHP = FMath::Max(0, Boss.Health);
    OutMaxHP = FMath::Max(1, Boss.MaxHealth);
    OutEnraged = Boss.bBossEnraged;
    OutBossId = Boss.BossId;
    return true;
}

FString ANurseryPreviewMode::GetBossName(EApexBossId Id, bool bThai)
{
    switch (Id)
    {
    case EApexBossId::OldScar:      return bThai ? TEXT("ไอ้แผลเป็น") : TEXT("OLD SCAR");
    case EApexBossId::Phantom:      return bThai ? TEXT("อสุรกายเงามรณะ") : TEXT("PHANTOM");
    case EApexBossId::Ironjaw:      return bThai ? TEXT("จอมเขี้ยวเหล็ก") : TEXT("IRONJAW");
    case EApexBossId::MangroveKing: return bThai ? TEXT("ราชันย์ป่าชายเลน") : TEXT("MANGROVE KING");
    default:                        return bThai ? TEXT("บอสค่าหัว") : TEXT("APEX BOUNTY");
    }
}

FString ANurseryPreviewMode::GetBossTitle(EApexBossId Id, bool bThai)
{
    switch (Id)
    {
    case EApexBossId::OldScar:      return bThai ? TEXT("ฉลามครีบดำแผลเป็น") : TEXT("Elder Scarred Blacktip");
    case EApexBossId::Phantom:      return bThai ? TEXT("มอเรย์เรืองแสงหุบเหว") : TEXT("Spectral Abyssal Moray");
    case EApexBossId::Ironjaw:      return bThai ? TEXT("บาราคูดาเกราะเหล็ก") : TEXT("Dreadnought Barracuda");
    case EApexBossId::MangroveKing: return bThai ? TEXT("กะรังยักษ์โบราณ") : TEXT("Ancient Goliath Grouper");
    default:                        return TEXT("");
    }
}

FString ANurseryPreviewMode::GetMapDisplayName(ENurseryMap Map, bool bThai)
{
    switch (Map)
    {
    case ENurseryMap::AbyssalDropOff:  return bThai ? TEXT("ร่องน้ำลึกอันดามัน") : TEXT("Abyssal Drop-Off");
    case ENurseryMap::SunkenShipwreck: return bThai ? TEXT("ซากเรืออับปาง") : TEXT("Sunken Shipwreck");
    case ENurseryMap::MangroveNursery: return bThai ? TEXT("ป่าชายเลนอนุบาล") : TEXT("Mangrove Nursery");
    default:                           return bThai ? TEXT("อ่าวปะการังอันดามัน") : TEXT("Andaman Lagoon");
    }
}

// ============================================================================
// AAA Phase D Polish & Platform (#149 Spatial Audio, #150 Haptics, #151 Accessibility, #152 30 Achievements)
// ============================================================================

void ANurseryPreviewMode::SetGamepadHapticsEnabled(bool bEnabled)
{
    bGamepadHaptics = bEnabled;
    SaveProgress();
}

void ANurseryPreviewMode::TriggerGamepadHaptics(float Intensity, float DurationSeconds, bool bHeavyLowMotor)
{
    if (!bGamepadHaptics || bReducedMotion || IsRunningCommandlet() || !GetWorld())
        return;
    if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
    {
        const float ClampedInt = FMath::Clamp(Intensity, 0.05f, 1.0f);
        const float ClampedDur = FMath::Clamp(DurationSeconds, 0.03f, 0.65f);
        PC->PlayDynamicForceFeedback(ClampedInt, ClampedDur, bHeavyLowMotor, !bHeavyLowMotor, bHeavyLowMotor, true,
            EDynamicForceFeedbackAction::Start);
    }
}

void ANurseryPreviewMode::SetColorblindMode(EColorblindMode Mode)
{
    ColorblindMode = Mode;
    SaveProgress();
}

void ANurseryPreviewMode::CycleColorblindMode()
{
    const uint8 Next = (static_cast<uint8>(ColorblindMode) + 1) % 4;
    SetColorblindMode(static_cast<EColorblindMode>(Next));
}

void ANurseryPreviewMode::SetUiTextScale(EUiTextScale Scale)
{
    UiTextScale = Scale;
    SaveProgress();
}

void ANurseryPreviewMode::CycleUiTextScale()
{
    const uint8 Next = (static_cast<uint8>(UiTextScale) + 1) % 3;
    SetUiTextScale(static_cast<EUiTextScale>(Next));
}

float ANurseryPreviewMode::GetUiTextScaleFactor() const
{
    switch (UiTextScale)
    {
    case EUiTextScale::Small: return 0.90f;
    case EUiTextScale::Large: return 1.16f;
    default:                  return 1.00f;
    }
}

void ANurseryPreviewMode::SetReducedMotionEnabled(bool bEnabled)
{
    bReducedMotion = bEnabled;
    SaveProgress();
}

void ANurseryPreviewMode::SetAudioSubtitlesEnabled(bool bEnabled)
{
    bAudioSubtitles = bEnabled;
    if (!bAudioSubtitles)
        ActiveSubtitles.Reset();
    SaveProgress();
}

void ANurseryPreviewMode::PushDirectionalSubtitle(const FString& MessageEn, const FString& MessageTh,
    const FVector& SourceLoc, const ANurserySwimmer* Player, const FLinearColor& Color)
{
    if (!bAudioSubtitles)
        return;
    const bool bThai = IsThai();
    FString DirTag;
    if (Player)
    {
        const FVector Delta = SourceLoc - Player->GetActorLocation();
        if (Delta.SizeSquared() > 100.0)
        {
            const FVector Dir = Delta.GetSafeNormal();
            const FVector Fwd = Player->GetAimDirection().GetSafeNormal();
            const FVector Right = FVector::CrossProduct(FVector::UpVector, Fwd).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector);
            const double DotR = FVector::DotProduct(Dir, Right);
            const double DotF = FVector::DotProduct(Dir, Fwd);
            if (DotR < -0.35)
                DirTag = bThai ? TEXT("[< ซ้าย] ") : TEXT("[< LEFT] ");
            else if (DotR > 0.35)
                DirTag = bThai ? TEXT("[ขวา >] ") : TEXT("[RIGHT >] ");
            else if (DotF < -0.25)
                DirTag = bThai ? TEXT("[v ด้านหลัง] ") : TEXT("[v BEHIND] ");
            else
                DirTag = bThai ? TEXT("[^ ด้านหน้า] ") : TEXT("[^ AHEAD] ");
        }
    }

    const FString FullMsg = DirTag + (bThai ? MessageTh : MessageEn);
    for (FAudioSubtitleEntry& Existing : ActiveSubtitles)
    {
        if (Existing.Text == FullMsg)
        {
            Existing.TimeRemaining = 3.4f;
            return;
        }
    }
    if (ActiveSubtitles.Num() >= 3)
        ActiveSubtitles.RemoveAt(0);
    ActiveSubtitles.Add({ FullMsg, Color, 3.4f });
}

bool ANurseryPreviewMode::IsAchievementUnlocked(EAchievementId Id) const
{
    const uint8 Idx = static_cast<uint8>(Id);
    return Idx < static_cast<uint8>(EAchievementId::Count) && ((UnlockedAchievementsMask & (1ULL << Idx)) != 0ULL);
}

int32 ANurseryPreviewMode::GetUnlockedAchievementCount() const
{
    int32 Count = 0;
    for (uint8 i = 0; i < static_cast<uint8>(EAchievementId::Count); ++i)
        if ((UnlockedAchievementsMask & (1ULL << i)) != 0ULL)
            ++Count;
    return Count;
}

int32 ANurseryPreviewMode::GetUnlockedMutationTotalCount() const
{
    int32 Count = 0;
    for (int32 s = 0; s < 3; ++s)
        for (uint8 m = 1; m <= 3; ++m)
            if ((UnlockedMutationsMask[s] & (1u << m)) != 0)
                ++Count;
    return Count;
}

bool ANurseryPreviewMode::UnlockAchievement(EAchievementId Id, bool bGrantBonus)
{
    const uint8 Idx = static_cast<uint8>(Id);
    if (Idx >= static_cast<uint8>(EAchievementId::Count) || IsAchievementUnlocked(Id))
        return false;

    UnlockedAchievementsMask |= (1ULL << Idx);
    if (bGrantBonus)
    {
        Pearls += 20;
        LifetimePearlsEarned += 20;
    }
    const bool bThai = IsThai();
    AchievementToastTitle = GetAchievementName(Id, bThai);
    AchievementToastDesc = GetAchievementDesc(Id, bThai);
    AchievementToastTime = 4.6f;
    NurseryAudio::PlayAchievementChime(GetWorld());
    TriggerGamepadHaptics(0.42f, 0.18f, false);
    SaveProgress();
    return true;
}

void ANurseryPreviewMode::NotifyFrenzyTriggered()
{
    ++LifetimeFrenzies;
    UnlockAchievement(EAchievementId::FrenzyUnleashed);
    if (LifetimeFrenzies >= 5)
        UnlockAchievement(EAchievementId::UnstoppableFrenzy);
}

void ANurseryPreviewMode::NotifyStageReached(int32 NewStage)
{
    if (NewStage >= 2) UnlockAchievement(EAchievementId::GrowingStrong);
    if (NewStage >= 3) UnlockAchievement(EAchievementId::ReefDominant);
    if (NewStage >= 4) UnlockAchievement(EAchievementId::ApexLeviathan);
}

void ANurseryPreviewMode::EvaluateCareerAchievements(const ANurserySwimmer* Player)
{
    const int32 TotalK = FMath::Max(SavedTotalKills, SavedTotalKills + DiveAccumulatedKills);
    if (TotalK >= 1 || DiveAccumulatedKills >= 1)   UnlockAchievement(EAchievementId::FirstBlood);
    if (TotalK >= 15)                               UnlockAchievement(EAchievementId::ReefHunter);
    if (TotalK >= 50)                               UnlockAchievement(EAchievementId::ApexPredator50);
    if (TotalK >= 100)                              UnlockAchievement(EAchievementId::OceanScourge);
    if (BestComboEver >= 6 || (Player && Player->GetMaxComboThisDive() >= 6))
        UnlockAchievement(EAchievementId::ComboMaster);
    if (bCoralHindCleared)  UnlockAchievement(EAchievementId::GrouperSovereign);
    if (bClownfishCleared)  UnlockAchievement(EAchievementId::AnemoneGuardian);
    if (bMorayCleared)      UnlockAchievement(EAchievementId::CreviceReaper);
    if (bCoralHindCleared && bClownfishCleared && bMorayCleared)
        UnlockAchievement(EAchievementId::TriSpeciesMaster);
    if (bTutorialCompleted) UnlockAchievement(EAchievementId::TutorialGraduate);
    if (GetDiscoveredSpeciesCount() >= 3)
        UnlockAchievement(EAchievementId::MarineBiologist);
    if (GetDiscoveredSpeciesCount() >= NurseryRules::CodexSpeciesCount)
        UnlockAchievement(EAchievementId::EncyclopediaComplete);
    if (IsBossDefeatedEver(EApexBossId::OldScar))      UnlockAchievement(EAchievementId::ScarSlayer);
    if (IsBossDefeatedEver(EApexBossId::Phantom))      UnlockAchievement(EAchievementId::PhantomBane);
    if (IsBossDefeatedEver(EApexBossId::Ironjaw))      UnlockAchievement(EAchievementId::Ironbreaker);
    if (IsBossDefeatedEver(EApexBossId::MangroveKing)) UnlockAchievement(EAchievementId::Regicide);
    if (GetDefeatedBossCount() >= 4)                   UnlockAchievement(EAchievementId::ApexEmperor);
    if (LifetimePearlsEarned >= 500 || Pearls >= 500)  UnlockAchievement(EAchievementId::PearlTycoon);
    if (LifetimeContractsDone >= 5)                    UnlockAchievement(EAchievementId::ContractPro);
    if (LifetimePhotosTaken >= 1)                      UnlockAchievement(EAchievementId::DeepPhotographer);
    if (TotalOvergrowthEndings >= 1 || BestKaijuLengthMeters >= NurseryRules::OvergrowthFinaleLengthMeters)
        UnlockAchievement(EAchievementId::TooBigForTheSea);
}

FString ANurseryPreviewMode::GetAchievementName(EAchievementId Id, bool bThai)
{
    static const TCHAR* NamesEn[33] = {
        TEXT("First Blood"), TEXT("Reef Hunter"), TEXT("Apex Predator"), TEXT("Ocean Scourge"), TEXT("Combo Master"),
        TEXT("Frenzy Unleashed"), TEXT("Unstoppable Fury"), TEXT("Growing Strong"), TEXT("Reef Dominant"), TEXT("Apex Leviathan"),
        TEXT("Grouper Sovereign"), TEXT("Anemone Guardian"), TEXT("Crevice Reaper"), TEXT("Tri-Species Master"), TEXT("Dive Graduate"),
        TEXT("Marine Biologist"), TEXT("Living Encyclopedia"), TEXT("Midnight Diver"), TEXT("Wreck Explorer"), TEXT("Mangrove Wanderer"),
        TEXT("Scar Slayer"), TEXT("Phantom Bane"), TEXT("Ironbreaker"), TEXT("Mangrove Regicide"), TEXT("Apex Emperor"),
        TEXT("First Evolution"), TEXT("Mutant Awakened"), TEXT("Pearl Tycoon"), TEXT("Contract Pro"), TEXT("Reef Photographer"),
        TEXT("Sky Diver"), TEXT("Porpoise Flow"), TEXT("Too Big for the Sea")
    };
    static const TCHAR* NamesTh[33] = {
        TEXT("เหยื่อรายแรก"), TEXT("นักล่าปะการัง"), TEXT("สุดยอดนักล่า"), TEXT("เจ้าสมุทรไร้พ่าย"), TEXT("เซียนคอมโบ"),
        TEXT("คลั่งไร้ขีดจำกัด"), TEXT("โหมดคลั่งต่อเนื่อง"), TEXT("เติบโตแข็งแกร่ง"), TEXT("เจ้าถิ่นแนวปะการัง"), TEXT("จุดสูงสุด Stage 4"),
        TEXT("ราชันย์ปลากะรัง"), TEXT("ผู้พิทักษ์ดอกไม้ทะเล"), TEXT("มัจจุราชซอกหิน"), TEXT("ผู้พิชิต 3 สายพันธุ์"), TEXT("จบหลักสูตรดำน้ำ"),
        TEXT("นักชีววิทยาทางทะเล"), TEXT("สารานุกรมสมบูรณ์"), TEXT("นักดำน้ำกลางคืน"), TEXT("นักสำรวจซากเรือจม"), TEXT("นักสำรวจป่าชายเลน"),
        TEXT("ผู้สยบไอ้แผลเป็น"), TEXT("ผู้ปราบเงามรณะ"), TEXT("ผู้ทำลายจอมเขี้ยวเหล็ก"), TEXT("ผู้โค่นราชันย์ชายเลน"), TEXT("จักรพรรดิ Apex"),
        TEXT("วิวัฒนาการก้าวแรก"), TEXT("ปลุกพลังกลายพันธุ์"), TEXT("มหาเศรษฐีไข่มุก"), TEXT("มืออาชีพรับจ้าง"), TEXT("ช่างภาพใต้ทะเล"),
        TEXT("นักกระโดดแห่งอันดามัน"), TEXT("จังหวะโลมา"), TEXT("ใหญ่คับทะเลอันดามัน")
    };
    const int32 Idx = FMath::Clamp(static_cast<int32>(Id), 0, static_cast<int32>(EAchievementId::Count) - 1);
    return bThai ? NamesTh[Idx] : NamesEn[Idx];
}

FString ANurseryPreviewMode::GetAchievementDesc(EAchievementId Id, bool bThai)
{
    static const TCHAR* DescEn[33] = {
        TEXT("Hunt your very first reef prey"), TEXT("Hunt 15 prey across dives"), TEXT("Hunt 50 prey across dives"),
        TEXT("Hunt 100 prey lifetime"), TEXT("Reach a x6 Bite Combo streak"),
        TEXT("Trigger Feeding Frenzy once"), TEXT("Trigger Feeding Frenzy 5 times"), TEXT("Reach Growth Stage 2"),
        TEXT("Reach Growth Stage 3"), TEXT("Reach Apex Growth Stage 4"),
        TEXT("Clear Coral Hind Campaign"), TEXT("Clear Clownfish Campaign"), TEXT("Clear Giant Moray Campaign"),
        TEXT("Clear Campaigns with all 3 species"), TEXT("Finish First-Dive Tutorial"),
        TEXT("Discover 3 Reef Codex species"), TEXT("Discover all 7/7 Reef Codex species"), TEXT("Dive during Bioluminescent Night"),
        TEXT("Dive into Sunken Shipwreck"), TEXT("Dive into Mangrove Nursery"),
        TEXT("Slay Boss: Old Scar (Lagoon)"), TEXT("Slay Boss: Phantom (Abyss)"), TEXT("Slay Boss: Ironjaw (Shipwreck)"),
        TEXT("Slay Boss: Mangrove King"), TEXT("Slay all 4 Named Apex Bosses"),
        TEXT("Buy an Evolution Lab upgrade"), TEXT("Unlock & equip a Mutation Set"), TEXT("Earn 500 lifetime Pearls"),
        TEXT("Complete 5 Dive Contracts"), TEXT("Capture a shot in Photo Mode"),
        TEXT("Soar 2.8m+ above the waves in a single breach"), TEXT("Chain 3 consecutive Spear Dive breaches (x3)"),
        TEXT("Outgrow the Andaman Sea (18m+ Kaiju Overgrowth)")
    };
    static const TCHAR* DescTh[33] = {
        TEXT("ล่าเหยื่อในแนวปะการังตัวแรกสำเร็จ"), TEXT("ล่าเหยื่อสะสมครบ 15 ตัว"), TEXT("ล่าเหยื่อสะสมครบ 50 ตัว"),
        TEXT("ล่าเหยื่อตลอดชีวิตครบ 100 ตัว"), TEXT("ทำคอมโบกัดต่อเนื่องครบ x6"),
        TEXT("เข้าสู่โหมดคลั่ง Frenzy ครั้งแรก"), TEXT("เข้าโหมดคลั่งสะสมครบ 5 ครั้ง"), TEXT("เติบโตถึงระดับ Stage 2"),
        TEXT("เติบโตถึงระดับ Stage 3"), TEXT("เติบโตถึงระดับสูงสุด Stage 4"),
        TEXT("พิชิตโหมดภารกิจปลากะรัง"), TEXT("พิชิตโหมดภารกิจปลาการ์ตูน"), TEXT("พิชิตโหมดภารกิจมอเรย์ยักษ์"),
        TEXT("พิชิตภารกิจครบทั้ง 3 สายพันธุ์"), TEXT("จบการฝึกดำน้ำครั้งแรก"),
        TEXT("สแกนพบสัตว์ใน Codex 3 ชนิด"), TEXT("สแกนพบสัตว์ทะเลครบ 7/7 ชนิด"), TEXT("ออกดำน้ำในช่วงกลางคืนเรืองแสง"),
        TEXT("ลงดำน้ำในแมพซากเรืออับปาง"), TEXT("ลงดำน้ำในแมพป่าชายเลนอนุบาล"),
        TEXT("สังหารบอสไอ้แผลเป็น (Lagoon)"), TEXT("สังหารบอสเงามรณะ (Abyss)"), TEXT("สังหารบอสเขี้ยวเหล็ก (Shipwreck)"),
        TEXT("สังหารบอสราชันย์ป่าชายเลน"), TEXT("สังหารบอสค่าหัวครบทั้ง 4 โซน"),
        TEXT("ซื้ออัปเกรดที่ศูนย์วิวัฒนาการ"), TEXT("ปลดล็อกและใส่ชุดกลายพันธุ์แรก"), TEXT("สะสมไข่มุกตลอดชีวิตครบ 500"),
        TEXT("ทำภารกิจ Dive Contracts ครบ 5 ข้อ"), TEXT("ถ่ายภาพในโหมด Photo Mode"),
        TEXT("กระโดดพุ่งทะลุผิวน้ำสูงเกิน 2.8 เมตรในครั้งเดียว"), TEXT("กระโดดพุ่งปักหัวลงน้ำต่อเนื่องครบ x3"),
        TEXT("เติบโตจนใหญ่คับทะเลอันดามัน (ยาวเกิน 18 เมตร)")
    };
    const int32 Idx = FMath::Clamp(static_cast<int32>(Id), 0, static_cast<int32>(EAchievementId::Count) - 1);
    return bThai ? DescTh[Idx] : DescEn[Idx];
}

void ANurseryPreviewMode::GenerateDiveContracts(EPlayerSpecies Species, ENurseryDiveMode Mode)
{
    ActiveContracts.Reset(3);
    const int32 DaySeed = FDateTime::Now().GetDayOfYear();
    const int32 Seed = DaySeed * 97 + static_cast<int32>(Species) * 31 + static_cast<int32>(Mode) * 13 + ContractsCycleSeed * 7 + 17;
    FRandomStream Rng(Seed);

    TArray<FDiveContract> Pool;
    if (Species == EPlayerSpecies::Clownfish)
    {
        Pool.Add({ EContractKind::ForagePlankton, 0, 5, 35, false, false });
        Pool.Add({ EContractKind::ReachStage, 1, 2, 40, false, false });
        Pool.Add({ EContractKind::DiscoverSpecies, 0, 1, 45, false, false });
        Pool.Add({ EContractKind::ComboStreak, 0, 4, 40, false, false });
        Pool.Add({ EContractKind::HuntPrey, 0, 2, 35, false, false });
    }
    else
    {
        Pool.Add({ EContractKind::HuntPrey, 0, 4, 35, false, false });
        Pool.Add({ EContractKind::ReachStage, 1, 3, 45, false, false });
        Pool.Add({ EContractKind::ComboStreak, 0, 4, 35, false, false });
        Pool.Add({ EContractKind::TriggerFrenzy, 0, 1, 50, false, false });
        Pool.Add({ EContractKind::DiscoverSpecies, 0, 1, 40, false, false });
        Pool.Add({ EContractKind::HuntPredator, 0, 1, 60, false, false });
        Pool.Add({ EContractKind::SlayApexBoss, 0, 1, 120, false, false });
    }

    // If all 7 species are already discovered, drop DiscoverSpecies so every contract stays achievable!
    if (GetDiscoveredSpeciesCount() >= NurseryRules::CodexSpeciesCount)
    {
        Pool.RemoveAll([](const FDiveContract& C) { return C.Kind == EContractKind::DiscoverSpecies; });
    }

    for (int32 i = 0; i < 3 && Pool.Num() > 0; ++i)
    {
        const int32 Pick = Rng.RandRange(0, Pool.Num() - 1);
        ActiveContracts.Add(Pool[Pick]);
        Pool.RemoveAt(Pick);
    }
}

void ANurseryPreviewMode::AdvanceContract(EContractKind Kind, int32 Value, bool bSetAbsolute)
{
    for (FDiveContract& C : ActiveContracts)
    {
        if (C.Kind != Kind || C.bCompleted)
            continue;
        C.Progress = bSetAbsolute ? FMath::Max(C.Progress, Value) : (C.Progress + Value);
        if (C.Progress >= C.Target)
        {
            C.Progress = C.Target;
            C.bCompleted = true;
            if (!C.bRewardGranted)
            {
                C.bRewardGranted = true;
                DiveContractPearls += C.RewardPearls;
                ++LifetimeContractsDone;
                if (LifetimeContractsDone >= 5)
                    UnlockAchievement(EAchievementId::ContractPro);
                const bool bThai = IsThai();
                ContractToastText = FString::Printf(TEXT("%s: %s (+%d %s)"),
                    bThai ? TEXT("ภารกิจสำเร็จ") : TEXT("CONTRACT COMPLETE"),
                    *GetContractDescription(C, bThai),
                    C.RewardPearls,
                    bThai ? TEXT("ไข่มุก") : TEXT("PEARLS"));
                ContractToastTime = 4.2f;
                NurseryAudio::PlayContractComplete(GetWorld());
            }
        }
    }
}

FString ANurseryPreviewMode::GetContractDescription(const FDiveContract& C, bool bThai)
{
    switch (C.Kind)
    {
    case EContractKind::HuntPrey:
        return bThai ? FString::Printf(TEXT("ล่าเหยื่อ %d ตัว"), C.Target) : FString::Printf(TEXT("Hunt %d Prey"), C.Target);
    case EContractKind::ReachStage:
        return bThai ? FString::Printf(TEXT("เติบโตถึง Stage %d"), C.Target) : FString::Printf(TEXT("Grow to Stage %d"), C.Target);
    case EContractKind::ComboStreak:
        return bThai ? FString::Printf(TEXT("ทำคอมโบต่อเนื่อง x%d"), C.Target) : FString::Printf(TEXT("Reach x%d Bite Combo"), C.Target);
    case EContractKind::TriggerFrenzy:
        return bThai ? TEXT("เข้าโหมดคลั่ง Feeding Frenzy") : TEXT("Trigger Feeding Frenzy");
    case EContractKind::DiscoverSpecies:
        return bThai ? TEXT("สแกนค้นพบสัตว์ทะเลใหม่") : TEXT("Discover a New Species");
    case EContractKind::HuntPredator:
        return bThai ? TEXT("โค่นนักล่าแนวปะการัง 1 ตัว") : TEXT("Defeat a Reef Predator");
    case EContractKind::ForagePlankton:
        return bThai ? FString::Printf(TEXT("เก็บแพลงก์ตอน %d ชิ้น"), C.Target) : FString::Printf(TEXT("Forage %d Plankton"), C.Target);
    case EContractKind::SlayApexBoss:
        return bThai ? TEXT("สังหารบอสค่าหัว Apex Bounty ประจำโซน") : TEXT("Slay the Biome Apex Bounty Boss");
    default:
        return TEXT("");
    }
}

void ANurseryPreviewMode::BankAndBuildDiveReport(ANurserySwimmer* Player, bool bVictory, bool bDied)
{
    if (bDiveBanked)
        return;
    bDiveBanked = true;

    const int32 KillsTotal = FMath::Max(DiveAccumulatedKills, Player ? Player->GetKills() : 0);
    const int32 MaxStage = FMath::Max(DiveMaxStage, Player ? Player->GetStage() : 1);
    const int32 MaxCombo = Player ? Player->GetMaxComboThisDive() : 0;
    const int32 Frenzies = Player ? Player->GetFrenzyCountThisDive() : 0;

    int32 DoneContracts = 0;
    for (const FDiveContract& C : ActiveContracts)
        if (C.bCompleted)
            ++DoneContracts;

    FDiveReportSummary Report;
    Report.bValid = true;
    Report.bVictory = bVictory;
    Report.bDied = bDied;
    Report.Species = ActiveSpecies;
    Report.Mode = DiveMode;
    Report.Map = ActiveMap;
    Report.DurationSeconds = DiveElapsedSeconds;
    Report.Kills = KillsTotal;
    Report.MaxStage = MaxStage;
    Report.MaxCombo = MaxCombo;
    Report.FrenzyCount = Frenzies;
    Report.NewDiscoveries = DiveNewDiscoveries;
    Report.ContractsCompleted = DoneContracts;
    Report.BossesSlain = DiveBossesSlain;

    Report.HuntPearls = KillsTotal * 5;
    Report.GrowthPearls = FMath::Max(0, MaxStage - 1) * 15 + (bVictory ? 40 : 0);
    Report.ComboPearls = MaxCombo * 3 + Frenzies * 15;
    Report.ContractPearls = DiveContractPearls;
    Report.DiscoveryPearls = DiveDiscoveryPearls;
    Report.TutorialPearls = DiveTutorialPearls;
    Report.BountyPearls = DiveBountyPearls;
    const int32 SubTotal = Report.HuntPearls + Report.GrowthPearls + Report.ComboPearls
        + Report.ContractPearls + Report.DiscoveryPearls + Report.TutorialPearls + Report.BountyPearls;
    // #145 Bioluminescent Night Dive Bonus (+25% Pearls for hunting under nocturnal danger!)
    Report.NightBonusPearls = (DiveNightSeconds >= 10.f || TimeOfDayPreset == ETimeOfDayPreset::BiolumNight)
        ? FMath::RoundToInt(SubTotal * 0.25f)
        : 0;
    Report.TotalPearls = SubTotal + Report.NightBonusPearls;
    // Guarantee minimum 10 Pearls on any real dive (>=10s) so even tough early deaths always progress!
    if (Report.TotalPearls < 10 && DiveElapsedSeconds >= 10.f)
    {
        Report.HuntPearls += (10 - Report.TotalPearls);
        Report.TotalPearls = 10;
    }

    LastDiveReport = Report;
    Pearls += Report.TotalPearls;
    LifetimePearlsEarned += Report.TotalPearls;
    ++TotalDivesCompleted;
    BestComboEver = FMath::Max(BestComboEver, MaxCombo);
    if (DoneContracts > 0)
        ++ContractsCycleSeed;
    if (LifetimePearlsEarned >= 500 || Pearls >= 500)
        UnlockAchievement(EAchievementId::PearlTycoon, false);
    SaveProgress();
}

void ANurseryPreviewMode::EndDiveToReport(ANurserySwimmer* Player, bool bVictory, bool bDied)
{
    bPlayerDead = false;
    DeathElapsedSeconds = 0.f;
    bPhotoMode = false;
    bShowKeybinds = false;
    RebindingActionIndex = INDEX_NONE;
    BankAndBuildDiveReport(Player, bVictory, bDied);
    SessionState = ENurserySessionState::Title;
    HubView = ENurseryHubView::DiveReport;
    RestartRound(Player);
    if (Player)
        Player->ResetHubOrbit();
    ApplyCursorModeForSession();
}

bool ANurseryPreviewMode::IsCodexSpeciesDiscovered(int32 CodexIdx) const
{
    if (CodexIdx < 0 || CodexIdx >= NurseryRules::CodexSpeciesCount)
        return false;
    return (DiscoveredSpeciesMask & (1u << CodexIdx)) != 0;
}

int32 ANurseryPreviewMode::GetDiscoveredSpeciesCount() const
{
    int32 Count = 0;
    for (int32 i = 0; i < NurseryRules::CodexSpeciesCount; ++i)
        if (IsCodexSpeciesDiscovered(i))
            ++Count;
    return Count;
}

bool ANurseryPreviewMode::DiscoverCodexSpecies(int32 CodexIdx, bool bGrantReward)
{
    if (CodexIdx < 0 || CodexIdx >= NurseryRules::CodexSpeciesCount)
        return false;
    if (IsCodexSpeciesDiscovered(CodexIdx))
        return false;

    DiscoveredSpeciesMask |= static_cast<uint8>(1u << CodexIdx);
    SaveProgress();

    if (bGrantReward)
    {
        static const TCHAR* NamesEn[7] = {
            TEXT("CORAL HIND GROUPER"), TEXT("OCELLARIS CLOWNFISH"), TEXT("GIANT MORAY EEL"),
            TEXT("BLUE-GREEN CHROMIS"), TEXT("GREAT BARRACUDA"), TEXT("BLACKTIP REEF SHARK"),
            TEXT("ANDAMAN WHALE SHARK")
        };
        static const TCHAR* NamesTh[7] = {
            TEXT("ปลากะรังแดงจุดฟ้า"), TEXT("ปลาการ์ตูนส้มขาว"), TEXT("ปลาไหลมอเรย์ยักษ์"),
            TEXT("ปลาเดมเซลเขียวฟ้า"), TEXT("ปลาสากยักษ์"), TEXT("ฉลามครีบดำ"), TEXT("ฉลามวาฬยักษ์")
        };
        const bool bThai = IsThai();
        ++DiveNewDiscoveries;
        DiveDiscoveryPearls += 25;
        DiscoveryBannerText = FString::Printf(TEXT("%s: %s (+25 %s)"),
            bThai ? TEXT("ค้นพบสายพันธุ์ใหม่") : TEXT("NEW SPECIES DISCOVERED"),
            bThai ? NamesTh[CodexIdx] : NamesEn[CodexIdx],
            bThai ? TEXT("ไข่มุก") : TEXT("PEARLS"));
        DiscoveryBannerTime = 4.6f;
        NurseryAudio::PlayDiscoveryChime(GetWorld());
        AdvanceContract(EContractKind::DiscoverSpecies, 1, false);
        if (GetDiscoveredSpeciesCount() >= 3)
            UnlockAchievement(EAchievementId::MarineBiologist);
        if (GetDiscoveredSpeciesCount() >= NurseryRules::CodexSpeciesCount)
            UnlockAchievement(EAchievementId::EncyclopediaComplete);
    }
    return true;
}

void ANurseryPreviewMode::AdvanceSpeciesDiscovery(const ANurserySwimmer* Player)
{
    if (!Player || GetDiscoveredSpeciesCount() >= NurseryRules::CodexSpeciesCount)
        return;

    const FVector PPos = Player->GetActorLocation();
    constexpr double ScanRangeSq = 780.0 * 780.0;
    for (const FReefFish& Fish : ReefFish)
    {
        if (Fish.bRemoved || Fish.bDead || !Fish.Actor.IsValid())
            continue;
        const int32 CodexIdx = NurseryRules::CodexIndexForSpecies(Fish.Species);
        if (IsCodexSpeciesDiscovered(CodexIdx))
            continue;
        if (FVector::DistSquared(PPos, Fish.Actor->GetActorLocation()) <= ScanRangeSq)
        {
            DiscoverCodexSpecies(CodexIdx, true);
            return; // Reveal 1 at a time cleanly so banners don't clobber each other!
        }
    }

    if (!IsCodexSpeciesDiscovered(6))
    {
        if (const AStaticMeshActor* Shark = WhaleSharkActor.Get())
        {
            if (FVector::DistSquared(PPos, Shark->GetActorLocation()) <= 1550.0 * 1550.0)
                DiscoverCodexSpecies(6, true);
        }
    }
}

float ANurseryPreviewMode::GetTutorialStepFrac() const
{
    if (TutorialStep == 0) return FMath::Clamp(TutorialStepAccum / 240.f, 0.f, 1.f);
    if (TutorialStep == 1) return FMath::Clamp(TutorialStepAccum / 0.45f, 0.f, 1.f);
    return 0.f;
}

void ANurseryPreviewMode::NotifyTutorialSwim(float DistCm)
{
    if (bTutorialCompleted || TutorialStep != 0)
        return;
    TutorialStepAccum += DistCm;
    if (TutorialStepAccum >= 240.f)
    {
        TutorialStep = 1;
        TutorialStepAccum = 0.f;
        NurseryAudio::PlayUiClick(GetWorld());
    }
}

void ANurseryPreviewMode::NotifyTutorialSprint(float Dt)
{
    if (bTutorialCompleted || TutorialStep != 1)
        return;
    TutorialStepAccum += Dt;
    if (TutorialStepAccum >= 0.45f)
    {
        TutorialStep = 2;
        TutorialStepAccum = 0.f;
        NurseryAudio::PlayUiClick(GetWorld());
    }
}

void ANurseryPreviewMode::NotifyTutorialBite()
{
    if (bTutorialCompleted || TutorialStep != 2)
        return;
    TutorialStep = 3;
    TutorialStepAccum = 0.f;
    NurseryAudio::PlayUiClick(GetWorld());
}

void ANurseryPreviewMode::NotifyTutorialSwallow()
{
    if (bTutorialCompleted || TutorialStep != 3)
        return;
    TutorialStep = 4;
    TutorialStepAccum = 0.f;
    NurseryAudio::PlayUiClick(GetWorld());
}

void ANurseryPreviewMode::NotifyTutorialAbility()
{
    if (bTutorialCompleted || TutorialStep != 4)
        return;
    bTutorialCompleted = true;
    TutorialStep = 5;
    TutorialStepAccum = 0.f;
    TutorialDoneBannerTime = 5.0f;
    DiveTutorialPearls += 40;
    NurseryAudio::PlayContractComplete(GetWorld());
    UnlockAchievement(EAchievementId::TutorialGraduate);
    SaveProgress();
}

void ANurseryPreviewMode::SkipTutorial()
{
    if (bTutorialCompleted)
        return;
    bTutorialCompleted = true;
    TutorialStep = 5;
    TutorialStepAccum = 0.f;
    SaveProgress();
}

void ANurseryPreviewMode::ResetTutorial()
{
    bTutorialCompleted = false;
    TutorialStep = 0;
    TutorialStepAccum = 0.f;
    SaveProgress();
}

// Note: Studio Photo Mode methods (TogglePhotoMode, TriggerPhotoCapture, SetPhotoFov, AdjustPhotoFov,
// CyclePhotoTimeOfDay) are implemented in NurseryPhotoStudio.cpp (#179).

// ============================================================================
// Phase 6 (#178): Hilarious Leviathan Overgrowth Finale & Apex Rebirth Prestige
// ============================================================================

void ANurseryPreviewMode::TriggerOvergrowthFinale(ANurserySwimmer* Player)
{
    if (bOvergrowthFinaleActive)
        return;

    bOvergrowthFinaleActive = true;
    if (bPhotoMode)
    {
        bPhotoMode = false;
        if (bPhotoSavedPreTime)
        {
            TimeOfDayPreset = PrePhotoTimeOfDayPreset;
            TimeOfDayPhase = PrePhotoTimeOfDayPhase;
            bPhotoSavedPreTime = false;
        }
        SetTickableWhenPaused(false);
        if (Player)
            Player->SetTickableWhenPaused(false);
        if (GetWorld())
            UGameplayStatics::SetGamePaused(GetWorld(), false);
    }

    const float FinalLen = Player
        ? FMath::Max(NurseryRules::OvergrowthFinaleLengthMeters, Player->GetPlayerLengthMeters())
        : NurseryRules::OvergrowthFinaleLengthMeters;
    OvergrowthFinaleLengthMeters = FinalLen;
    BestKaijuLengthMeters = FMath::Max(BestKaijuLengthMeters, FinalLen);
    ++TotalOvergrowthEndings;

    OvergrowthFinalePearls = 150 + ApexPrestigeLevel * 50;
    Pearls += OvergrowthFinalePearls;
    LifetimePearlsEarned += OvergrowthFinalePearls;

    UnlockAchievement(EAchievementId::TooBigForTheSea);

    if (Player)
    {
        const FVector Loc = Player->GetActorLocation();
        const double WorldNow = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
        const double SurfZ = NurseryOcean::SampleWaterSurfaceZ(Loc.X, Loc.Y, WorldNow);
        const FVector SurfacePt(Loc.X, Loc.Y, SurfZ);
        const float KaijuScale = FMath::Max(4.0f, Player->GetCurrentScaleRatio());

        SpawnSurfaceBreachVFX(SurfacePt, FVector(0.0, 0.0, 920.0), KaijuScale);
        SpawnSplashReentryVFX(SurfacePt, 1150.f, KaijuScale, false);
        Player->TriggerImpactShake(1.85f);
        NurseryAudio::SetPlayerScaleRatio(KaijuScale);
        NurseryAudio::PlayWaterSplashReentry(GetWorld(), false, KaijuScale);
        NurseryAudio::PlayFrenzyStart(GetWorld());
        UpdateUnderwaterAtmosphere(Player);
        PushDirectionalSubtitle(
            FString::Printf(TEXT("TOO BIG FOR THE ANDAMAN SEA! (%.1fm Kaiju!)"), FinalLen),
            FString::Printf(TEXT("ใหญ่คับทะเลอันดามันแล้ว! (ไคจูยาว %.1f ม.!)"), FinalLen),
            Loc, Player, FLinearColor(1.0f, 0.86f, 0.45f, 1.f));
    }

    TriggerGamepadHaptics(1.0f, 0.48f, true);
    SaveProgress();
    ApplyCursorModeForSession();
}

void ANurseryPreviewMode::TriggerApexRebirth(ANurserySwimmer* Player)
{
    ++ApexPrestigeLevel;
    ActiveBossTier = 1 + ApexPrestigeLevel;
    bOvergrowthFinaleActive = false;
    OvergrowthFinaleLengthMeters = 0.f;
    OvergrowthFinalePearls = 0;
    BossRespawnTimer = 0.f;
    bPlayerDead = false;
    bRoundWon = false;
    bRoundLost = false;
    bPhotoMode = false;
    SetTickableWhenPaused(false);
    if (Player)
        Player->SetTickableWhenPaused(false);
    if (GetWorld())
        UGameplayStatics::SetGamePaused(GetWorld(), false);
    SessionState = ENurserySessionState::Playing;

    SaveProgress();

    // Repopulate the living reef & respawn the biome Apex Boss at the upgraded ActiveBossTier!
    PopulateCreatures();
    if (Player)
    {
        const FVector OpenWaterStart = GetStartLocationFor(ActiveSpecies);
        Player->ResetToStart(OpenWaterStart, ActiveSpecies);
        NurseryAudio::SetPlayerScaleRatio(Player->GetCurrentScaleRatio());
        UpdateUnderwaterAtmosphere(Player);
        UpdateBeacons(Player);
        for (int32 i = 0; i < 12; ++i)
        {
            SpawnSprintBubble(OpenWaterStart + FVector(
                FMath::FRandRange(-42.f, 42.f),
                FMath::FRandRange(-42.f, 42.f),
                FMath::FRandRange(-20.f, 20.f)));
        }
        const bool bThai = IsThai();
        BossBannerText = bThai
            ? FString::Printf(TEXT("จุติราชาทะเล · เกียรติยศ %d · บอสระดับ Tier %d ปรากฏตัว!"), ApexPrestigeLevel, ActiveBossTier)
            : FString::Printf(TEXT("APEX REBIRTH · PRESTIGE %d · TIER %d BOSS AWAKENS!"), ApexPrestigeLevel, ActiveBossTier);
        BossBannerTime = 5.5f;
        PushDirectionalSubtitle(
            FString::Printf(TEXT("Apex Rebirth! Prestige %d — Boss Tier %d"), ApexPrestigeLevel, ActiveBossTier),
            FString::Printf(TEXT("จุติราชาทะเล! เกียรติยศ %d — บอสระดับ Tier %d"), ApexPrestigeLevel, ActiveBossTier),
            OpenWaterStart, Player, FLinearColor(1.0f, 0.88f, 0.52f, 1.f));
    }

    NurseryAudio::PlayGrowth(GetWorld());
    NurseryAudio::PlayDivePlunge(GetWorld());
    ApplyCursorModeForSession();
}

// ============================================================================
// AAA Phase B Visual Overhaul (#140-#145): Day/Night Bioluminescence & 800-Fish Mass Boids
// ============================================================================

void ANurseryPreviewMode::SetTimeOfDayPreset(ETimeOfDayPreset Preset)
{
    TimeOfDayPreset = Preset;
    if (Preset == ETimeOfDayPreset::SunlitDay)        TimeOfDayPhase = 0.22f;
    else if (Preset == ETimeOfDayPreset::GoldenDusk)  TimeOfDayPhase = 0.52f;
    else if (Preset == ETimeOfDayPreset::BiolumNight) TimeOfDayPhase = 0.74f;
    else                                              TimeOfDayPhase = 0.22f;
    SaveProgress();
    if (const APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
    {
        if (const ANurserySwimmer* P = Cast<ANurserySwimmer>(PC->GetPawn()))
            UpdateUnderwaterAtmosphere(P);
    }
}

void ANurseryPreviewMode::CycleTimeOfDayPreset()
{
    const uint8 Next = (static_cast<uint8>(TimeOfDayPreset) + 1) % 4;
    SetTimeOfDayPreset(static_cast<ETimeOfDayPreset>(Next));
}

float ANurseryPreviewMode::GetNightFactor() const
{
    if (TimeOfDayPreset == ETimeOfDayPreset::SunlitDay)   return 0.0f;
    if (TimeOfDayPreset == ETimeOfDayPreset::GoldenDusk)  return 0.38f;
    if (TimeOfDayPreset == ETimeOfDayPreset::BiolumNight) return 1.0f;
    // Smooth cosine curve over dynamic 0..1 phase: Day (0.0..0.44) -> Dusk (0.44..0.58) -> Night (0.58..0.88) -> Dawn (0.88..1.0)
    const float IntoNight = FMath::SmoothStep(0.46f, 0.62f, TimeOfDayPhase);
    const float OutOfNight = 1.0f - FMath::SmoothStep(0.86f, 0.98f, TimeOfDayPhase);
    return FMath::Clamp(IntoNight * OutOfNight, 0.f, 1.f);
}

float ANurseryPreviewMode::GetDuskFactor() const
{
    if (TimeOfDayPreset == ETimeOfDayPreset::GoldenDusk)  return 0.95f;
    if (TimeOfDayPreset == ETimeOfDayPreset::SunlitDay)   return 0.0f;
    if (TimeOfDayPreset == ETimeOfDayPreset::BiolumNight) return 0.0f;
    const float DuskPeak = FMath::Exp(-FMath::Square((TimeOfDayPhase - 0.52f) / 0.075f));
    const float DawnPeak = FMath::Exp(-FMath::Square((TimeOfDayPhase - 0.94f) / 0.065f));
    return FMath::Clamp(FMath::Max(DuskPeak, DawnPeak), 0.f, 1.f);
}

FString ANurseryPreviewMode::GetTimeOfDayLabel(bool bThai) const
{
    const float NightF = GetNightFactor();
    const float DuskF = GetDuskFactor();
    if (NightF >= 0.55f)
        return bThai ? TEXT("กลางคืนเรืองแสง (+25% ไข่มุก)") : TEXT("BIOLUM NIGHT (+25% PEARLS)");
    if (DuskF >= 0.45f)
        return bThai ? TEXT("ยามเย็นสีทอง") : TEXT("GOLDEN DUSK");
    return bThai ? TEXT("กลางวันแดดใส") : TEXT("SUNLIT DAY");
}

int32 ANurseryPreviewMode::GetActiveMassBoidsCount() const
{
    if (MassBoids.Num() == 0)
        return 0;
    const int32 Cap = GraphicsQuality <= 0 ? 300 : (GraphicsQuality == 1 ? 550 : 800);
    return FMath::Min(MassBoids.Num(), Cap);
}

void ANurseryPreviewMode::RegisterCoastalExclusionZone(const FVector2D& CenterXY, float DryRadius, float BufferRadius)
{
    FCoastalExclusionZone Zone;
    Zone.CenterXY = CenterXY;
    Zone.DryRadius = FMath::Max(60.f, DryRadius);
    Zone.BufferRadius = BufferRadius > Zone.DryRadius ? BufferRadius : (Zone.DryRadius + 115.f);
    CoastalExclusionZones.Add(Zone);
}

bool ANurseryPreviewMode::ApplyCoastalAntiBeaching(FVector& InOutPos, FVector& InOutVel, double SurfaceZ)
{
    // Phase 2 (#163): 100% Anti-Beaching Tangential Slide-Bounce Guarantee!
    // Whenever a surfacing or airborne fish approaches any above-water island/sandbar footprint,
    // smoothly slide & bounce it tangentially back into open water (NEVER stranded on dry land!).
    if (InOutPos.Z <= SurfaceZ - 60.0 || CoastalExclusionZones.Num() == 0)
        return false;

    bool bDeflected = false;
    const FVector2D PosXY(static_cast<float>(InOutPos.X), static_cast<float>(InOutPos.Y));
    for (const FCoastalExclusionZone& Zone : CoastalExclusionZones)
    {
        const FVector2D Delta = PosXY - Zone.CenterXY;
        const float DistSq = Delta.SizeSquared();
        if (DistSq >= FMath::Square(Zone.BufferRadius))
            continue;

        const float Dist = FMath::Sqrt(FMath::Max(DistSq, 1.f));
        const FVector2D Outward = DistSq > 1.f ? (Delta / Dist) : FVector2D(1.f, 0.f);
        const float MinAllowed = Zone.DryRadius + 24.f;
        if (Dist < MinAllowed)
        {
            const FVector2D Pushed = Zone.CenterXY + Outward * MinAllowed;
            InOutPos.X = static_cast<double>(Pushed.X);
            InOutPos.Y = static_cast<double>(Pushed.Y);
        }

        // Reflect inward radial velocity into an outward tangential water slide + gentle return toward waves
        const double RadialDot = InOutVel.X * Outward.X + InOutVel.Y * Outward.Y;
        if (RadialDot < 0.0)
        {
            InOutVel.X -= 1.45 * RadialDot * Outward.X;
            InOutVel.Y -= 1.45 * RadialDot * Outward.Y;
        }
        InOutVel.X += Outward.X * 260.0;
        InOutVel.Y += Outward.Y * 260.0;
        if (InOutPos.Z > SurfaceZ + 12.0 && InOutVel.Z > 0.0)
            InOutVel.Z *= 0.45;

        ++CoastalDeflectCount;
        const FVector SurfSplash(InOutPos.X, InOutPos.Y, FMath::Min(InOutPos.Z, SurfaceZ));
        const ANurserySwimmer* PlayerSwimmer = GetWorld() && GetWorld()->GetFirstPlayerController()
            ? Cast<ANurserySwimmer>(GetWorld()->GetFirstPlayerController()->GetPawn()) : nullptr;
        const float ScaleF = PlayerSwimmer ? PlayerSwimmer->GetCurrentScaleRatio() : 1.0f;
        SpawnCoastalDeflectVFX(SurfSplash, FVector(Outward.X, Outward.Y, 0.72), ScaleF);
        NurseryAudio::PlayCoastalSplashDeflect(GetWorld(), ScaleF);
        TriggerGamepadHaptics(0.26f, 0.08f, false);
        PushDirectionalSubtitle(TEXT("Coastal Surf Current"), TEXT("คลื่นซัดริมเกาะพัดกลับสู่น้ำลึก"),
            SurfSplash, PlayerSwimmer, FLinearColor(0.72f, 0.94f, 1.0f, 1.0f));
        bDeflected = true;
    }
    return bDeflected;
}

void ANurseryPreviewMode::BuildOuterBayReefRings()
{
    // Phase 2 (#160): Populate Ring 2 (Mid Reef Terraces, R=52..98m) & Ring 3 (Outer Drop-Off, R=100..126m)
    // via GPU-Instanced Static Meshes (60 FPS safe!) + register outer rim coastal exclusion zones for Phase 4 islands!
    UWorld* World = GetWorld();
    if (!World)
        return;

    UStaticMesh* RockMesh = FindMesh(TEXT("/Game/Imported/Reef/reef_boulder_craggy.reef_boulder_craggy"),
        TEXT("/Game/Imported/Reef/LimestoneBoulder.LimestoneBoulder"));
    UStaticMesh* PlateMesh = FindMesh(TEXT("/Game/Imported/Reef/coral_table_tiered.coral_table_tiered"),
        TEXT("/Game/Imported/Reef/PlateCoral.PlateCoral"));
    UStaticMesh* KelpMesh = FindMesh(TEXT("/Game/Imported/Reef/kelp_frond_stalk.kelp_frond_stalk"),
        TEXT("/Game/Imported/Reef/Kelp.Kelp"));

    auto MakeISM = [&](UStaticMesh* Mesh, const TCHAR* MatPath, bool bSolid) -> UInstancedStaticMeshComponent*
    {
        if (!Mesh)
            return nullptr;
        AActor* Holder = World->SpawnActor<AActor>();
        UInstancedStaticMeshComponent* ISM = NewObject<UInstancedStaticMeshComponent>(Holder);
        Holder->SetRootComponent(ISM);
        ISM->RegisterComponent();
        ISM->SetStaticMesh(Mesh);
        ISM->SetCollisionEnabled(bSolid ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
        if (bSolid)
        {
            ISM->SetCollisionProfileName(TEXT("BlockAll"));
            ISM->SetCollisionObjectType(ECC_WorldStatic);
        }
        ISM->SetCastShadow(false);
        ApplyMaterialToComponent(ISM, MatPath);
        return ISM;
    };

    UInstancedStaticMeshComponent* OuterRocks = MakeISM(RockMesh, TEXT("/Game/Imported/Materials/M_NurseryLimestone.M_NurseryLimestone"), true);
    UInstancedStaticMeshComponent* OuterCorals = MakeISM(PlateMesh, TEXT("/Game/Imported/Materials/M_NurseryCoralWarm.M_NurseryCoralWarm"), false);
    UInstancedStaticMeshComponent* OuterKelp = MakeISM(KelpMesh, TEXT("/Game/Imported/Materials/M_NurseryKelp.M_NurseryKelp"), false);

    FRandomStream Rng(2602);
    // Ring 2 (Mid Reef Terraces, 18 lush reef outcrops at R=5200..9600cm)
    for (int32 i = 0; i < 18; ++i)
    {
        const double Ang = (i + Rng.FRandRange(-0.22f, 0.22f)) * (UE_TWO_PI / 18.0);
        const double Rad = Rng.FRandRange(5200.f, 9600.f);
        const double X = FMath::Cos(Ang) * Rad;
        const double Y = FMath::Sin(Ang) * Rad;
        const double Z = Seabed(X, Y);
        const float S = Rng.FRandRange(1.05f, 1.85f);

        CoralCoverSites.Add(FVector(X, Y, Z + 160.0));
        if (OuterRocks)
        {
            OuterRocks->AddInstance(FTransform(
                FRotator(Rng.FRandRange(-6.f, 6.f), Rng.FRandRange(0.f, 360.f), Rng.FRandRange(-6.f, 6.f)),
                FVector(X, Y, Z - 24.0),
                ScaleToSize(RockMesh, FVector(340, 310, 220) * S)));
        }
        if (OuterCorals)
        {
            OuterCorals->AddInstance(FTransform(
                FRotator(Rng.FRandRange(-8.f, 8.f), Rng.FRandRange(0.f, 360.f), Rng.FRandRange(-8.f, 8.f)),
                FVector(X + Rng.FRandRange(-95.f, 95.f), Y + Rng.FRandRange(-95.f, 95.f), Z + 110.0 * S),
                ScaleToSize(PlateMesh, FVector(190, 190, 125) * FMath::Sqrt(S))));
        }
        if (OuterKelp)
        {
            for (int32 k = 0; k < 2; ++k)
            {
                OuterKelp->AddInstance(FTransform(
                    FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f),
                    FVector(X + Rng.FRandRange(-260.f, 260.f), Y + Rng.FRandRange(-260.f, 260.f), Z - 10.0),
                    ScaleToSize(KelpMesh, FVector(190, 180, 420) * Rng.FRandRange(0.85f, 1.35f))));
            }
        }
    }

    // Ring 3 exclusion zones are registered per-island inside BuildAboveWaterVista() for exact 1:1 coastal anti-beaching!
}

void ANurseryPreviewMode::BuildAboveWaterVista()
{
    // Phase 4 (#171): 360-degree Above-Water Archipelago Ring around the 260m Bay with 4 Distinct Biome Skylines
    // + exact FCoastalExclusionZone registration on every inner-rim island, sandbar, pillar, mast & mangrove trunk!
    for (TWeakObjectPtr<AActor>& A : AboveWaterVistaActors)
        if (AActor* Actor = A.Get())
            Actor->Destroy();
    AboveWaterVistaActors.Reset();
    ClearCoastalExclusionZones();

    UWorld* World = GetWorld();
    if (!World)
        return;

    auto MakeVistaISM = [&](const TCHAR* MeshPath, const TCHAR* MatPath, bool bCastShadow = true) -> UInstancedStaticMeshComponent*
    {
        UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, MeshPath);
        if (!Mesh)
            return nullptr;
        AActor* Holder = World->SpawnActor<AActor>();
        UInstancedStaticMeshComponent* ISM = NewObject<UInstancedStaticMeshComponent>(Holder);
        Holder->SetRootComponent(ISM);
        ISM->RegisterComponent();
        ISM->SetStaticMesh(Mesh);
        ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        ISM->SetCastShadow(bCastShadow);
        ApplyMaterialToComponent(ISM, MatPath);
        AboveWaterVistaActors.Add(Holder);
        return ISM;
    };

    const double WZ = NurseryOcean::WaterSurfaceBaseZ;
    FRandomStream Rng(4040 + static_cast<int32>(ActiveMap) * 97);

    if (ActiveMap == ENurseryMap::AndamanLagoon)
    {
        // Map 1: Iconic Koh Phi Phi Andaman Karst Sea-Stacks + Crescent Golden Sandbars + Leaning Coconut Palms + Cliff Jungle!
        UInstancedStaticMeshComponent* KarstA = MakeVistaISM(KarstStackAPath, SurfaceKarstMatPath, true);
        UInstancedStaticMeshComponent* KarstB = MakeVistaISM(KarstStackBPath, SurfaceKarstMatPath, true);
        UInstancedStaticMeshComponent* KarstC = MakeVistaISM(KarstStackCPath, SurfaceKarstMatPath, true);
        UInstancedStaticMeshComponent* Sandbars = MakeVistaISM(TidalSandbarPath, SurfaceSandMatPath, true);
        UInstancedStaticMeshComponent* PalmsA = MakeVistaISM(TropicalPalmAPath, SurfacePalmMatPath, true);
        UInstancedStaticMeshComponent* PalmsB = MakeVistaISM(TropicalPalmBPath, SurfacePalmMatPath, true);
        UInstancedStaticMeshComponent* CliffFol = MakeVistaISM(CliffFoliagePath, SurfaceCliffFolMatPath, false);

        // Hero postcard cluster framing the primary breach horizon + full 360-degree inner rim around 260m bay!
        struct FKarstSpec { float X; float Y; int32 Kind; float ScaleXY; float ScaleZ; float Yaw; bool bRegisterZone; };
        const FKarstSpec InnerStacks[] = {
            // Hero Lagoon Vista Triad visible straight ahead on breach!
            { 11800.f, -3400.f, 0, 1.18f, 1.24f,  24.f, true },
            { 12600.f,  1550.f, 1, 1.12f, 1.15f, 142.f, true },
            {  9800.f, -8600.f, 2, 1.08f, 1.05f, -35.f, true },
            // Full 360-degree inner archipelago perimeter (R = 132..156m, wide open sea channels between stacks!)
            {  4400.f,  13200.f, 0, 1.14f, 1.18f,  75.f, true },
            { -4800.f,  13400.f, 2, 1.10f, 1.08f, 118.f, true },
            {-12400.f,   7600.f, 1, 1.16f, 1.22f, 204.f, true },
            {-13900.f,  -2200.f, 0, 1.20f, 1.26f, 265.f, true },
            { -9600.f, -10400.f, 2, 1.06f, 1.04f, 310.f, true },
            { -1800.f, -13800.f, 1, 1.15f, 1.18f,  12.f, true },
            {  6200.f,  12100.f, 1, 0.96f, 1.04f,  58.f, true },
        };
        for (const FKarstSpec& S : InnerStacks)
        {
            UInstancedStaticMeshComponent* Target = (S.Kind == 0) ? KarstA : ((S.Kind == 1) ? KarstB : KarstC);
            const FVector Pos(S.X, S.Y, WZ);
            const FVector Sc(S.ScaleXY, S.ScaleXY, S.ScaleZ);
            if (Target)
                Target->AddInstance(FTransform(FRotator(0.f, S.Yaw, 0.f), Pos, Sc));
            // Lush tropical cliff-cap jungle crown nested organically into the karst summit shoulders!
            const double TopZ = WZ + (S.Kind == 0 ? 2550.0 : (S.Kind == 1 ? 2150.0 : 1820.0)) * S.ScaleZ;
            if (CliffFol)
                CliffFol->AddInstance(FTransform(FRotator(0.f, S.Yaw + 40.f, 0.f), FVector(S.X, S.Y, TopZ - 260.0), FVector(2.15f * S.ScaleXY, 2.15f * S.ScaleXY, 1.45f * S.ScaleZ)));
            if (PalmsB)
                PalmsB->AddInstance(FTransform(FRotator(0.f, S.Yaw + 115.f, 0.f), FVector(S.X + 160.f, S.Y - 110.f, TopZ - 140.0), FVector(1.02f)));
            if (S.bRegisterZone)
            {
                const float BaseRad = (S.Kind == 2 ? 1750.f : 1220.f) * S.ScaleXY;
                RegisterCoastalExclusionZone(FVector2D(S.X, S.Y), BaseRad, BaseRad + 220.f);
            }
        }

        // 6 Golden Crescent Tidal Sandbars with swaying tropical coconut palm groves!
        struct FVistaPlacement { float X; float Y; float Yaw; float Scale; };
        const FVistaPlacement SandSpecs[] = {
            {  8900.f,  -1250.f,  32.f, 1.08f }, // Hero foreground golden sandbar with leaning palms!
            { 11800.f,   5600.f, 110.f, 1.02f },
            { -1600.f,  12900.f, 165.f, 1.12f },
            {-12600.f,   2600.f, 225.f, 1.05f },
            { -5600.f, -12400.f, 295.f, 1.10f },
            {  4800.f, -12600.f, -22.f, 1.04f },
        };
        for (int32 i = 0; i < UE_ARRAY_COUNT(SandSpecs); ++i)
        {
            const FVistaPlacement& SS = SandSpecs[i];
            if (Sandbars)
                Sandbars->AddInstance(FTransform(FRotator(0.f, SS.Yaw, 0.f), FVector(SS.X, SS.Y, WZ), FVector(SS.Scale, SS.Scale, 1.0f)));
            RegisterCoastalExclusionZone(FVector2D(SS.X, SS.Y), 1520.f * SS.Scale, 1740.f * SS.Scale);
            for (int32 p = 0; p < 3; ++p)
            {
                const float Ang = FMath::DegreesToRadians(SS.Yaw) + p * 2.1f;
                const float Ox = FMath::Cos(Ang) * (240.f + p * 170.f);
                const float Oy = FMath::Sin(Ang) * (160.f + p * 110.f);
                UInstancedStaticMeshComponent* PISM = (p % 2 == 0) ? PalmsA : PalmsB;
                if (PISM)
                    PISM->AddInstance(FTransform(FRotator(0.f, SS.Yaw + p * 124.f, 0.f), FVector(SS.X + Ox, SS.Y + Oy, WZ + 115.0), FVector(0.95f + p * 0.12f)));
            }
        }

        // 14 Distant Grand Andaman Koh Phi Phi Horizon Silhouettes (R = 230..370m -> epic 360-degree postcard skyline!)
        for (int32 h = 0; h < 14; ++h)
        {
            const double Ang = h * (UE_TWO_PI / 14.0) + Rng.FRandRange(-0.14f, 0.14f);
            const double Rad = Rng.FRandRange(23500.f, 36500.f);
            const double HX = FMath::Cos(Ang) * Rad;
            const double HY = FMath::Sin(Ang) * Rad;
            const int32 Kind = h % 3;
            const float ScXY = Rng.FRandRange(1.55f, 2.35f);
            const float ScZ = Rng.FRandRange(1.65f, 2.65f);
            const float Yaw = Rng.FRandRange(0.f, 360.f);
            UInstancedStaticMeshComponent* Target = (Kind == 0) ? KarstA : ((Kind == 1) ? KarstB : KarstC);
            if (Target)
                Target->AddInstance(FTransform(FRotator(0.f, Yaw, 0.f), FVector(HX, HY, WZ - 80.0), FVector(ScXY, ScXY, ScZ)));
            const double TopZ = WZ - 80.0 + (Kind == 0 ? 2750.0 : (Kind == 1 ? 2320.0 : 1960.0)) * ScZ;
            if (CliffFol)
                CliffFol->AddInstance(FTransform(FRotator(0.f, Yaw, 0.f), FVector(HX, HY, TopZ), FVector(2.4f * ScXY, 2.4f * ScXY, 1.9f * ScZ)));
        }
    }
    else if (ActiveMap == ENurseryMap::AbyssalDropOff)
    {
        // Map 2: Towering Volcanic Hexagonal Basalt Sea-Pillars encircling the stormy deep abyss!
        UInstancedStaticMeshComponent* Pillars = MakeVistaISM(BasaltPillarPath, SurfaceBasaltMatPath, true);
        UInstancedStaticMeshComponent* DarkKarst = MakeVistaISM(KarstStackBPath, SurfaceBasaltMatPath, true);

        for (int32 i = 0; i < 12; ++i)
        {
            const double Ang = i * (UE_TWO_PI / 12.0) - 0.28;
            const double Rad = (i % 2 == 0) ? 12800.0 : 14600.0;
            const float X = static_cast<float>(FMath::Cos(Ang) * Rad);
            const float Y = static_cast<float>(FMath::Sin(Ang) * Rad);
            const float ScXY = Rng.FRandRange(1.12f, 1.52f);
            const float ScZ = Rng.FRandRange(1.18f, 1.78f);
            if (Pillars)
                Pillars->AddInstance(FTransform(FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f), FVector(X, Y, WZ), FVector(ScXY, ScXY, ScZ)));
            RegisterCoastalExclusionZone(FVector2D(X, Y), 820.f * ScXY, 1060.f * ScXY);
        }
        for (int32 h = 0; h < 14; ++h)
        {
            const double Ang = h * (UE_TWO_PI / 14.0) + 0.16;
            const double Rad = Rng.FRandRange(21500.f, 34500.f);
            const float HX = static_cast<float>(FMath::Cos(Ang) * Rad);
            const float HY = static_cast<float>(FMath::Sin(Ang) * Rad);
            const float ScXY = Rng.FRandRange(1.65f, 2.35f);
            const float ScZ = Rng.FRandRange(1.75f, 2.60f);
            UInstancedStaticMeshComponent* T = (h % 3 == 0 && DarkKarst) ? DarkKarst : Pillars;
            if (T)
                T->AddInstance(FTransform(FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f), FVector(HX, HY, WZ - 60.0), FVector(ScXY, ScXY, ScZ)));
        }
    }
    else if (ActiveMap == ENurseryMap::SunkenShipwreck)
    {
        // Map 3: Protruding Broken Galleon Masts with wind-billowing tattered sails + misty reef crags!
        UInstancedStaticMeshComponent* Masts = MakeVistaISM(ShipwreckMastPath, SurfaceMastMatPath, true);
        UInstancedStaticMeshComponent* Crags = MakeVistaISM(KarstStackAPath, SurfaceKarstMatPath, true);
        UInstancedStaticMeshComponent* CragsB = MakeVistaISM(KarstStackBPath, SurfaceKarstMatPath, true);

        // Hero broken masts rising right above the sunken cargo hull + ship-graveyard masts across the bay!
        struct FMastPlacement { float X; float Y; float Yaw; float Scale; };
        const FMastPlacement MastSpecs[] = {
            {   540.f,   -30.f,  28.f, 1.12f }, // Main Cargo Galleon Foremast!
            {   940.f,   210.f,  34.f, 0.92f }, // Main Cargo Galleon Mizzenmast!
            {  3650.f, -1150.f, -18.f, 1.18f }, // Outer Wreck Spire East
            {  6800.f,  1850.f, 145.f, 1.25f }, // Outer Wreck Spire NE
            { -4200.f,  3400.f, 212.f, 1.10f }, // Outer Wreck Spire NW
            { -6400.f, -4100.f, 285.f, 1.22f }, // Outer Wreck Spire SW
            {  2100.f, -6900.f,  72.f, 1.05f }, // Outer Wreck Spire South
            {  9200.f, -4400.f, -42.f, 1.32f }, // Distant Wreck Hulk Horizon
        };
        for (const FMastPlacement& MS : MastSpecs)
        {
            if (Masts)
                Masts->AddInstance(FTransform(FRotator(0.f, MS.Yaw, 0.f), FVector(MS.X, MS.Y, WZ), FVector(MS.Scale)));
            RegisterCoastalExclusionZone(FVector2D(MS.X, MS.Y), 165.f * MS.Scale, 245.f * MS.Scale);
        }
        // Misty shipwreck reef headlands encircling the outer horizon
        for (int32 i = 0; i < 12; ++i)
        {
            const double Ang = i * (UE_TWO_PI / 12.0) + 0.12;
            const double Rad = (i % 2 == 0) ? 13800.0 : 25500.0;
            const float X = static_cast<float>(FMath::Cos(Ang) * Rad);
            const float Y = static_cast<float>(FMath::Sin(Ang) * Rad);
            const float Sc = (i % 2 == 0) ? Rng.FRandRange(0.95f, 1.25f) : Rng.FRandRange(1.55f, 2.15f);
            UInstancedStaticMeshComponent* T = (i % 2 == 0) ? Crags : CragsB;
            if (T)
                T->AddInstance(FTransform(FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f), FVector(X, Y, WZ - 40.0), FVector(Sc)));
            if (i % 2 == 0)
                RegisterCoastalExclusionZone(FVector2D(X, Y), 1180.f * Sc, 1420.f * Sc);
        }
    }
    else if (ActiveMap == ENurseryMap::MangroveNursery)
    {
        // Map 4: Lush Overarching Rhizophora Mangrove Canopies crowned directly atop the 12 underwater root cathedrals + tropical shoreline!
        UInstancedStaticMeshComponent* Canopies = MakeVistaISM(MangroveCanopyPath, SurfaceMangroveMatPath, true);
        UInstancedStaticMeshComponent* Sandbars = MakeVistaISM(TidalSandbarPath, SurfaceSandMatPath, true);
        UInstancedStaticMeshComponent* PalmsA = MakeVistaISM(TropicalPalmAPath, SurfacePalmMatPath, true);
        UInstancedStaticMeshComponent* KarstC = MakeVistaISM(KarstStackCPath, SurfaceKarstMatPath, true);

        // Exact sync with BuildMapLandmarkProps() MangroveSites so canopy crowns sit directly atop emerging prop-root trunks!
        const FVector2D MangroveSites[] = {
            {340, 140}, {560, 280}, {-480, 180}, {320, -460}, {-240, 480}, {880, -180},
            {240, 740}, {-920, 380}, {1280, 440}, {1120, -820}, {-1420, -980}, {420, -960}
        };
        for (int32 i = 0; i < UE_ARRAY_COUNT(MangroveSites); ++i)
        {
            const double X = MangroveSites[i].X;
            const double Y = MangroveSites[i].Y;
            const double BaseZ = Seabed(X, Y);
            const float ScaleXY = 0.92f + (i % 3) * 0.16f;
            const float ScaleZ = FMath::Clamp(static_cast<float>((-BaseZ + 110.0) / 520.0), 0.95f, 1.55f);
            const double CanopyZ = FMath::Max(WZ + 175.0, BaseZ - 14.0 + 565.0 * ScaleZ);
            if (Canopies)
                Canopies->AddInstance(FTransform(FRotator(0.f, i * 57.f, 0.f), FVector(X, Y, CanopyZ), FVector(1.12f * ScaleXY, 1.12f * ScaleXY, 1.08f)));
            RegisterCoastalExclusionZone(FVector2D(static_cast<float>(X), static_cast<float>(Y)), 95.f, 145.f);
        }

        // Surrounding coastal mangrove islets, sandbars, palms & distant lush Andaman headlands
        for (int32 i = 0; i < 10; ++i)
        {
            const double Ang = i * (UE_TWO_PI / 10.0) - 0.18;
            const double Rad = 12900.0 + (i % 2) * 1400.0;
            const float X = static_cast<float>(FMath::Cos(Ang) * Rad);
            const float Y = static_cast<float>(FMath::Sin(Ang) * Rad);
            const float Yaw = static_cast<float>(FMath::RadiansToDegrees(Ang)) + 90.f;
            if (Sandbars)
                Sandbars->AddInstance(FTransform(FRotator(0.f, Yaw, 0.f), FVector(X, Y, WZ), FVector(1.08f, 1.08f, 0.95f)));
            RegisterCoastalExclusionZone(FVector2D(X, Y), 1520.f, 1740.f);
            if (Canopies)
            {
                Canopies->AddInstance(FTransform(FRotator(0.f, Yaw + 25.f, 0.f), FVector(X - 240.f, Y + 140.f, WZ + 220.0), FVector(1.55f)));
                Canopies->AddInstance(FTransform(FRotator(0.f, Yaw + 150.f, 0.f), FVector(X + 260.f, Y - 130.f, WZ + 240.0), FVector(1.42f)));
            }
            if (PalmsA)
                PalmsA->AddInstance(FTransform(FRotator(0.f, Yaw + 75.f, 0.f), FVector(X, Y, WZ + 120.0), FVector(1.12f)));
        }
        for (int32 h = 0; h < 8; ++h)
        {
            const double Ang = h * (UE_TWO_PI / 8.0) + 0.35;
            const double Rad = 28500.0;
            if (KarstC)
                KarstC->AddInstance(FTransform(FRotator(0.f, h * 45.f, 0.f), FVector(FMath::Cos(Ang) * Rad, FMath::Sin(Ang) * Rad, WZ - 80.0), FVector(1.85f, 1.85f, 1.45f)));
        }
    }
}

void ANurseryPreviewMode::BuildMassSeabirds()
{
    // Phase 4 (#171): 48 GPU-Instanced Tropical Andaman Seabirds (1 draw call, <0.05ms, out-of-phase wing-flap WPO!)
    UWorld* World = GetWorld();
    UStaticMesh* BirdMesh = LoadObject<UStaticMesh>(nullptr, SeabirdMeshPath);
    if (!World || !BirdMesh)
        return;

    AActor* BirdActor = World->SpawnActor<AActor>();
    UInstancedStaticMeshComponent* ISM = NewObject<UInstancedStaticMeshComponent>(BirdActor);
    BirdActor->SetRootComponent(ISM);
    ISM->RegisterComponent();
    ISM->SetStaticMesh(BirdMesh);
    ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ISM->SetCastShadow(false);
    ApplyMaterialToComponent(ISM, SurfaceSeabirdMatPath);
    MassSeabirdsMesh = ISM;

    constexpr int32 BirdCount = 48;
    SeabirdOrbits.Reset();
    SeabirdOrbits.Reserve(BirdCount);
    SeabirdTransforms.SetNum(BirdCount);

    const FVector2D FlockCenters[4] = {
        {  3200.f,  -1200.f }, // Central Lagoon & Hero Karst Thermal Flock
        { 10600.f,  -2600.f }, // East Phi Phi Sea-Stack Flock
        { -6500.f,   6200.f }, // Northwest Cove Flock
        {  1400.f,  -8400.f }, // South Reef Thermal Flock
    };

    FRandomStream Rng(4848);
    ISM->PreAllocateInstancesMemory(BirdCount);
    for (int32 i = 0; i < BirdCount; ++i)
    {
        FSeabirdOrbit& O = SeabirdOrbits.AddDefaulted_GetRef();
        const int32 Flock = i % 4;
        O.CenterXY = FlockCenters[Flock] + FVector2D(Rng.FRandRange(-900.f, 900.f), Rng.FRandRange(-900.f, 900.f));
        O.Radius = Rng.FRandRange(1800.f, 4400.f);
        O.AltitudeZ = static_cast<float>(NurseryOcean::WaterSurfaceBaseZ) + Rng.FRandRange(640.f, 2250.f);
        O.Phase = Rng.FRandRange(0.f, UE_TWO_PI);
        O.AngularSpeed = Rng.FRandRange(0.09f, 0.17f) * ((Flock % 2 == 0) ? 1.f : -1.f);
        O.Scale = Rng.FRandRange(0.95f, 1.55f);
        O.BobAmp = Rng.FRandRange(45.f, 115.f);
        O.BobFreq = Rng.FRandRange(0.55f, 1.15f);

        const FVector Pos(O.CenterXY.X + FMath::Cos(O.Phase) * O.Radius,
            O.CenterXY.Y + FMath::Sin(O.Phase) * O.Radius, O.AltitudeZ);
        SeabirdTransforms[i] = FTransform(FRotator::ZeroRotator, Pos, FVector(O.Scale));
    }
    ISM->AddInstances(SeabirdTransforms, false, true);
    AdvanceMassSeabirds(0.016f);
}

void ANurseryPreviewMode::AdvanceMassSeabirds(float DeltaSeconds)
{
    UInstancedStaticMeshComponent* ISM = MassSeabirdsMesh.Get();
    if (!ISM || SeabirdOrbits.Num() == 0)
        return;

    const float Dt = FMath::Clamp(DeltaSeconds, 0.f, 0.05f);
    const float WorldT = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
    for (int32 i = 0; i < SeabirdOrbits.Num(); ++i)
    {
        FSeabirdOrbit& O = SeabirdOrbits[i];
        O.Phase = FMath::Fmod(O.Phase + O.AngularSpeed * Dt + UE_TWO_PI, UE_TWO_PI);
        const float C = FMath::Cos(O.Phase);
        const float S = FMath::Sin(O.Phase);
        const float BobZ = FMath::Sin(WorldT * O.BobFreq + i * 0.9f) * O.BobAmp;
        const FVector Pos(O.CenterXY.X + C * O.Radius, O.CenterXY.Y + S * O.Radius, O.AltitudeZ + BobZ);
        const float DirSign = O.AngularSpeed >= 0.f ? 1.f : -1.f;
        const FVector Tang(-S * DirSign, C * DirSign,
            FMath::Cos(WorldT * O.BobFreq + i * 0.9f) * 0.08f);
        FRotator Rot = Tang.GetSafeNormal().Rotation();
        Rot.Roll = -DirSign * 18.f;
        SeabirdTransforms[i] = FTransform(Rot, Pos, FVector(O.Scale));
    }
    ISM->BatchUpdateInstancesTransforms(0, SeabirdTransforms, true, true, false);
}

void ANurseryPreviewMode::BuildTitleCoralDiorama()
{
    // Phase 4 (#172): ABZU-Poster 3-Layer Coral Diorama around Title Showcase HuntStart (-820, -410, -380)!
    // Strictly outside 220cm 360-degree turntable orbit + preserves a calm clean aquamarine pocket behind the left nav menu!
    UWorld* World = GetWorld();
    if (!World)
        return;

    UStaticMesh* ShelfMesh = FindMesh(TEXT("/Game/Imported/Reef/reef_shelf_overhang.reef_shelf_overhang"),
        TEXT("/Game/Imported/Reef/LimestoneShelf.LimestoneShelf"));
    UStaticMesh* RockMesh = FindMesh(TEXT("/Game/Imported/Reef/reef_boulder_craggy.reef_boulder_craggy"),
        TEXT("/Game/Imported/Reef/LimestoneBoulder.LimestoneBoulder"));
    UStaticMesh* StagMesh = FindMesh(TEXT("/Game/Imported/Reef/coral_staghorn_lush.coral_staghorn_lush"),
        TEXT("/Game/Imported/Reef/Staghorn.Staghorn"));
    UStaticMesh* TableMesh = FindMesh(TEXT("/Game/Imported/Reef/coral_table_tiered.coral_table_tiered"),
        TEXT("/Game/Imported/Reef/PlateCoral.PlateCoral"));
    UStaticMesh* TubeMesh = FindMesh(TEXT("/Game/Imported/Reef/coral_tube_cluster.coral_tube_cluster"),
        TEXT("/Game/Imported/Reef/TubeSponges.TubeSponges"));
    UStaticMesh* AnemMesh = FindMesh(TEXT("/Game/Imported/Reef/anemone_cluster.anemone_cluster"),
        TEXT("/Game/Imported/Reef/Staghorn.Staghorn"));
    UStaticMesh* GrassMesh = FindMesh(TEXT("/Game/Imported/Reef/seagrass_tuft.seagrass_tuft"),
        TEXT("/Game/Imported/Reef/Seagrass.Seagrass"));
    UStaticMesh* BeamMesh = LoadObject<UStaticMesh>(nullptr, SunbeamMeshPath);

    const TCHAR* RockMat = TEXT("/Game/Imported/Materials/M_NurseryLimestone.M_NurseryLimestone");
    const TCHAR* WarmMat = TEXT("/Game/Imported/Materials/M_NurseryCoralWarm.M_NurseryCoralWarm");
    const TCHAR* VioletMat = TEXT("/Game/Imported/Materials/M_NurseryCoralViolet.M_NurseryCoralViolet");
    const TCHAR* AquaMat = TEXT("/Game/Imported/Materials/M_NurseryCoralAqua.M_NurseryCoralAqua");
    const TCHAR* GoldMat = TEXT("/Game/Imported/Materials/M_NurseryCoralGold.M_NurseryCoralGold");
    const TCHAR* AnemMat = TEXT("/Game/Imported/Materials/M_NurseryAnemone.M_NurseryAnemone");
    const TCHAR* KelpMat = TEXT("/Game/Imported/Materials/M_NurseryKelp.M_NurseryKelp");

    auto PlaceDioramaAtZ = [&](UStaticMesh* Mesh, const TCHAR* Mat, double X, double Y, double WorldZ, const FVector& Size, const FRotator& Rot)
    {
        if (!Mesh)
            return;
        AStaticMeshActor* A = PlaceMesh(World, Mesh, FVector(X, Y, WorldZ),
            ScaleToSize(Mesh, Size), Rot, false);
        A->GetStaticMeshComponent()->SetCastShadow(false);
        ApplyMaterial(A, Mat);
    };

    // LAYER 1 (Foreground Soft Bokeh Frame — bottom-right edge of 43-deg Title camera frustum, outside 220cm orbit!)
    PlaceDioramaAtZ(RockMesh,  RockMat,  -755.0, -565.0, -565.0, FVector(190, 175, 220), FRotator(0.f, 18.f, 0.f));
    PlaceDioramaAtZ(GrassMesh, KelpMat,  -748.0, -552.0, -478.0, FVector(78, 78, 92),    FRotator(0.f, 22.f, 0.f));
    PlaceDioramaAtZ(StagMesh,  WarmMat,  -782.0, -580.0, -468.0, FVector(72, 72, 78),    FRotator(6.f, 45.f, -8.f));

    // LAYER 2 (Midground Living Coral Sanctuary Cradle — rising reef terrace right inside the 43-deg Title portrait lower-right!)
    // Anchored cleanly to seabed (-800cm) and rising to -445cm so vibrant anemone, plate corals & staghorn frame behind the Coral Hind!
    PlaceDioramaAtZ(RockMesh,  RockMat, -1240.0, -490.0, -645.0, FVector(460, 380, 420), FRotator(0.f, 28.f, 0.f));
    PlaceDioramaAtZ(ShelfMesh, RockMat, -1185.0, -415.0, -545.0, FVector(310, 255, 210), FRotator(0.f, 42.f, 0.f));
    PlaceDioramaAtZ(AnemMesh,  AnemMat, -1150.0, -375.0, -468.0, FVector(92, 92, 74),    FRotator(0.f, 18.f, 0.f));
    PlaceDioramaAtZ(TableMesh, WarmMat, -1255.0, -470.0, -455.0, FVector(148, 148, 88),  FRotator(-6.f, 70.f, 5.f));
    PlaceDioramaAtZ(TableMesh, GoldMat, -1165.0, -515.0, -470.0, FVector(122, 122, 76),  FRotator(5.f, -32.f, 0.f));
    PlaceDioramaAtZ(StagMesh,  VioletMat,-1295.0, -410.0, -460.0, FVector(126, 126, 140), FRotator(0.f, 120.f, 0.f));
    PlaceDioramaAtZ(StagMesh,  AquaMat, -1195.0, -310.0, -490.0, FVector(104, 104, 114), FRotator(0.f, 210.f, 0.f));
    PlaceDioramaAtZ(TubeMesh,  GoldMat, -1115.0, -455.0, -475.0, FVector(84, 84, 102),   FRotator(0.f, 64.f, 0.f));

    // LAYER 3 (Background Depth Cathedral — distant sunlit limestone reef silhouette + silky crepuscular sunbeams!)
    PlaceDioramaAtZ(RockMesh,  RockMat, -1720.0, -340.0, -660.0, FVector(520, 420, 460), FRotator(0.f, 48.f, 0.f));
    PlaceDioramaAtZ(TableMesh, AquaMat, -1660.0, -320.0, -435.0, FVector(210, 210, 120), FRotator(0.f, 15.f, 0.f));
    if (BeamMesh)
    {
        AStaticMeshActor* TitleBeam = PlaceMesh(World, BeamMesh, FVector(-1360.0, -330.0, -35.0),
            FVector(1.25f, 1.25f, 1.05f), FRotator(14.f, -22.f, 0.f), false);
        TitleBeam->GetStaticMeshComponent()->SetCastShadow(false);
        ApplyMaterial(TitleBeam, GodRayMaterialPath);
    }
}

void ANurseryPreviewMode::BuildMassBoidsSchools()
{
    // #144 ABZU-Style 800-Fish GPU-Instanced Mass Boids (1 draw call, 4 wide 3D volumetric reef fish clouds!).
    UWorld* World = GetWorld();
    UStaticMesh* BoidMesh = FindMesh(ChromisMeshPath, CoralHindPath);
    if (!World || !BoidMesh)
        return;

    AActor* BoidsActor = World->SpawnActor<AActor>();
    UInstancedStaticMeshComponent* ISM = NewObject<UInstancedStaticMeshComponent>(BoidsActor);
    BoidsActor->SetRootComponent(ISM);
    ISM->RegisterComponent();
    ISM->SetStaticMesh(BoidMesh);
    ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ISM->SetCastShadow(false);
    ApplyMaterialToComponent(ISM, BoidsMaterialPath);

    constexpr int32 TotalBoids = 800;
    constexpr int32 NumSchools = 8;
    // Phase 2 (#160): 8 volumetric reef clouds across the full 260m bay (4 inner lagoon + 4 mid/outer reef terraces — still 1 draw call!)
    const FVector SchoolAnchors[NumSchools] = {
        FVector( -340.0,   220.0, -290.0), // Inner Sunlit Lagoon & Karst Arch
        FVector(  680.0,  -480.0, -340.0), // Inner Coral Garden
        FVector(-1680.0,   420.0, -300.0), // Sanctuary Backdrop shoal
        FVector( 1420.0,   620.0, -420.0), // Inner Reef Terrace
        FVector( 6200.0,  2800.0, -380.0), // NE Mid-Reef Terrace shoal
        FVector(-6400.0,  3400.0, -420.0), // NW Mid-Reef Terrace shoal
        FVector( 5800.0, -5600.0, -460.0), // SE Outer Drop-Off shoal
        FVector(-5900.0, -5400.0, -440.0)  // SW Outer Drop-Off shoal
    };

    FRandomStream Rng(4409);
    MassBoids.Reset(TotalBoids);
    MassBoidTransforms.Reset(TotalBoids);

    const float BaseYaw = static_cast<float>(FishYaw(BoidMesh));
    for (int32 i = 0; i < TotalBoids; ++i)
    {
        const int32 School = i % NumSchools;
        // True 3D volumetric ellipsoidal cloud distribution (wide, billowing shoal — NEVER a 1D string!)
        const FVector UnitDir = Rng.VRand();
        const float Radial = FMath::Pow(Rng.FRandRange(0.08f, 1.0f), 0.42f);
        const FVector CloudOff(
            UnitDir.X * Radial * 360.0,  // Organic shoal length along swim direction
            UnitDir.Y * Radial * 290.0,  // Wide lateral cloud breadth
            UnitDir.Z * Radial * 125.0); // Natural vertical depth thickness

        FVector Pos = SchoolAnchors[School] + CloudOff;
        Pos.Z = FMath::Clamp(Pos.Z, Seabed(Pos.X, Pos.Y) + 85.0, -80.0);

        const float HeadingYaw = School * 1.57f + Rng.FRandRange(-0.22f, 0.22f);
        FMassBoid B;
        B.Position = Pos;
        B.Velocity = FVector(FMath::Cos(HeadingYaw), FMath::Sin(HeadingYaw), 0.f) * Rng.FRandRange(155.f, 215.f);
        B.CloudOffset = CloudOff;
        B.SchoolId = School;
        B.Scale = static_cast<float>(ScaleToLength(BoidMesh, Rng.FRandRange(22.f, 34.f)));
        B.Phase = Rng.FRandRange(0.f, UE_TWO_PI);
        B.SpeedMult = Rng.FRandRange(0.84f, 1.18f);
        MassBoids.Add(B);

        const FQuat Rot = FishWorldQuat(B.Velocity.Rotation(), BaseYaw);
        const FTransform T(Rot, B.Position, FVector(B.Scale));
        MassBoidTransforms.Add(T);
    }
    ISM->PreAllocateInstancesMemory(TotalBoids);
    ISM->AddInstances(MassBoidTransforms, false, true);
    MassBoidsMesh = ISM;
}

void ANurseryPreviewMode::AdvanceMassBoidsSchools(float DeltaSeconds, const ANurserySwimmer* Player)
{
    UInstancedStaticMeshComponent* ISM = MassBoidsMesh.Get();
    if (!ISM || MassBoids.Num() == 0)
        return;

    MassBoidsTime += DeltaSeconds;
    const int32 ActiveCount = GetActiveMassBoidsCount();
    const FVector PlayerPos = Player ? Player->GetActorLocation() : FVector(99999.0);
    // Keep a graceful parting zone around the hero fish on BOTH Title Hub (clean unobstructed portrait!) & Playing!
    const bool bHasPlayer = Player != nullptr;

    // Collect nearest active open predator positions so the 800-fish clouds part dynamically from Sharks & Barracudas too!
    TArray<FVector, TInlineAllocator<6>> Threats;
    if (bHasPlayer)
        Threats.Add(PlayerPos);
    for (const FReefFish& F : ReefFish)
    {
        if (F.bRemoved || F.bDead || !F.Actor.IsValid())
            continue;
        if (F.Species == ENurserySpecies::ReefShark || F.Species == ENurserySpecies::Barracuda)
        {
            Threats.Add(F.Actor->GetActorLocation());
            if (Threats.Num() >= 6)
                break;
        }
    }

    constexpr int32 NumSchools = 8;
    const FVector SchoolAnchors[NumSchools] = {
        FVector( -320.0,   210.0, -280.0),
        FVector(  720.0,  -450.0, -340.0),
        FVector(-1680.0,   420.0, -300.0),
        FVector( 1420.0,   600.0, -410.0),
        FVector( 6200.0,  2800.0, -380.0),
        FVector(-6400.0,  3400.0, -420.0),
        FVector( 5800.0, -5600.0, -460.0),
        FVector(-5900.0, -5400.0, -440.0)
    };

    // Precompute each school's macro shoal center, swim heading, lateral right axis & gentle breathing expansion.
    FVector SchoolCenter[NumSchools];
    FVector SchoolFwd[NumSchools];
    FVector SchoolRight[NumSchools];
    float SchoolBreath[NumSchools];
    for (int32 S = 0; S < NumSchools; ++S)
    {
        const float Omega = 0.13f + 0.014f * (S % 4);
        const float T = MassBoidsTime * Omega + S * 1.17f;
        const double Rx = (S >= 4 ? 1150.0 : 520.0) + (S % 4) * 65.0;
        const double Ry = (S >= 4 ?  880.0 : 360.0) + (S % 4) * 42.0;
        const double Rz = 82.0;
        SchoolCenter[S] = SchoolAnchors[S] + FVector(
            FMath::Sin(T) * Rx,
            FMath::Sin(T * 1.5f + 0.4f * S) * Ry,
            FMath::Sin(T * 1.15f + S) * Rz);
        const FVector Tangent(
            FMath::Cos(T) * Rx * Omega,
            FMath::Cos(T * 1.5f + 0.4f * S) * Ry * (1.5f * Omega),
            FMath::Cos(T * 1.15f + S) * Rz * (1.15f * Omega));
        SchoolFwd[S] = Tangent.GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
        const FVector FlatFwd = FVector(SchoolFwd[S].X, SchoolFwd[S].Y, 0.0).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
        SchoolRight[S] = FVector::CrossProduct(FVector::UpVector, FlatFwd).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector);
        SchoolBreath[S] = 1.0f + 0.14f * FMath::Sin(MassBoidsTime * 0.62f + S * 1.3f);
    }

    const float BaseYaw = ISM->GetStaticMesh() ? static_cast<float>(FishYaw(ISM->GetStaticMesh())) : -90.f;
    const FQuat BaseYawQuat = FRotator(0.f, BaseYaw, 0.f).Quaternion();
    constexpr int32 SepOffsets[3] = { 4, 12, 28 };
    const uint32 TickParity = MassBoidsTickFrame;
    ++MassBoidsTickFrame;

    // Update all nearby schools (< 55m from player) every frame; stagger distant outer-bay schools on alternating frames (2x dt) for 1080p headroom!
    bool bUpdateSchool[NumSchools];
    float SchoolDt[NumSchools];
    for (int32 S = 0; S < NumSchools; ++S)
    {
        const bool bNear = (TickParity == 0) || !bHasPlayer
            || (FVector::DistSquared(SchoolCenter[S], PlayerPos) < FMath::Square(5500.0));
        bUpdateSchool[S] = bNear || ((static_cast<uint32>(S) & 1u) == (TickParity & 1u));
        SchoolDt[S] = bNear ? DeltaSeconds : FMath::Min(0.10f, DeltaSeconds * 2.f);
    }

    for (int32 i = 0; i < MassBoids.Num(); ++i)
    {
        if (i >= ActiveCount)
        {
            MassBoidTransforms[i] = FTransform(FQuat::Identity, FVector(0.0, 0.0, -4000.0), FVector(0.001f));
            continue;
        }

        FMassBoid& B = MassBoids[i];
        const int32 S = B.SchoolId;
        if (!bUpdateSchool[S] && B.ScatterTimer <= 0.f && B.RespawnTimer <= 0.f)
            continue;
        const float EffDt = (B.ScatterTimer > 0.f || B.RespawnTimer > 0.f) ? DeltaSeconds : SchoolDt[S];

        // Phase 1 (#155): Consumed boids stay hidden while respawning cleanly at the outer school perimeter!
        if (B.RespawnTimer > 0.f)
        {
            B.RespawnTimer -= EffDt;
            if (B.RespawnTimer <= 0.f)
            {
                B.RespawnTimer = 0.f;
                const FVector SpawnOff = SchoolFwd[S] * (B.CloudOffset.X * 1.15f)
                    + SchoolRight[S] * (B.CloudOffset.Y * 1.15f)
                    + FVector(0.0, 0.0, B.CloudOffset.Z);
                B.Position = SchoolCenter[S] + SpawnOff;
                B.Position.Z = FMath::Clamp(B.Position.Z, Seabed(B.Position.X, B.Position.Y) + 75.0, -64.0);
                B.Velocity = SchoolFwd[S] * (165.f * B.SpeedMult);
                B.ScatterTimer = 0.f;
                B.ScatterImpulse = FVector::ZeroVector;
            }
            else
            {
                MassBoidTransforms[i] = FTransform(FQuat::Identity, FVector(0.0, 0.0, -4000.0), FVector(0.001f));
                continue;
            }
        }

        // 1. Personal 3D slot inside the billowing volumetric cloud + independent organic per-fish meander
        const float Breath = SchoolBreath[S];
        const FVector WorldCloudOff = SchoolFwd[S] * (B.CloudOffset.X * Breath)
            + SchoolRight[S] * (B.CloudOffset.Y * Breath)
            + FVector(0.0, 0.0, B.CloudOffset.Z * Breath);
        const float W1 = MassBoidsTime * (0.85f * B.SpeedMult) + B.Phase;
        const float W2 = MassBoidsTime * (0.62f / B.SpeedMult) + B.Phase * 1.73f;
        const FVector PersonalDrift(
            FMath::Cos(W1) * 56.0,
            FMath::Sin(W2) * 56.0,
            FMath::Sin(W1 * 0.78f + B.Phase) * 28.0);
        const FVector Goal = SchoolCenter[S] + WorldCloudOff + PersonalDrift;

        // 2. Cohesive alignment with shoal cruise + soft elastic attraction (preserves wide 3D volume!)
        const FVector ToGoal = Goal - B.Position;
        const float DistToGoal = static_cast<float>(ToGoal.Size());
        const float PullSpeed = FMath::Clamp(DistToGoal / 240.f, 0.f, 1.f) * 195.f;
        FVector Desired = SchoolFwd[S] * (160.f * B.SpeedMult)
            + ToGoal.GetSafeNormal(UE_SMALL_NUMBER, FVector::ZeroVector) * PullSpeed;

        // 3. Lightweight O(1) neighbor separation within the same school so fish never collapse into lines or clip!
        for (int32 k = 0; k < 3; ++k)
        {
            const int32 OtherIdx = (i + SepOffsets[k]) % ActiveCount;
            if (MassBoids[OtherIdx].SchoolId != S || MassBoids[OtherIdx].RespawnTimer > 0.f)
                continue;
            const FVector Diff = B.Position - MassBoids[OtherIdx].Position;
            const double DSq = Diff.SizeSquared();
            if (DSq < 72.0 * 72.0 && DSq > 0.25)
            {
                const float D = static_cast<float>(FMath::Sqrt(DSq));
                Desired += (Diff / D) * ((1.f - D / 72.f) * 215.f);
            }
        }

        // 4. Dynamic ABZU parting swirl around Player & Predators + explosive panic scatter when bitten!
        if (B.ScatterTimer > 0.f)
        {
            B.ScatterTimer = FMath::Max(0.f, B.ScatterTimer - EffDt);
            Desired += B.ScatterImpulse * (B.ScatterTimer / 1.35f);
        }
        for (const FVector& ThreatPos : Threats)
        {
            const FVector Away = B.Position - ThreatPos;
            const double DistSq = Away.SizeSquared();
            if (DistSq < 310.0 * 310.0 && DistSq > 1.0)
            {
                const float Dist = static_cast<float>(FMath::Sqrt(DistSq));
                const float Push = (1.f - Dist / 310.f);
                const FVector Dir = Away / Dist;
                const FVector Swirl = FVector::CrossProduct(FVector::UpVector, Dir);
                Desired += (Dir * 440.f + Swirl * 210.f) * Push;
            }
        }

        B.Velocity = FMath::VInterpTo(B.Velocity, Desired, EffDt, B.ScatterTimer > 0.f ? 5.2f : 2.8f);
        const float MaxBoidSpeed = B.ScatterTimer > 0.f ? 520.f : 380.f;
        const float Speed = FMath::Clamp(static_cast<float>(B.Velocity.Size()), 110.f, MaxBoidSpeed);
        const FVector Heading = B.Velocity.GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
        B.Velocity = Heading * Speed;
        B.Position += B.Velocity * EffDt;

        // Keep smoothly above seabed and inside sunlit shallow reef layer
        const double FloorZ = Seabed(B.Position.X, B.Position.Y) + 68.0;
        if (B.Position.Z < FloorZ)      { B.Position.Z = FloorZ; B.Velocity.Z = FMath::Abs(B.Velocity.Z) + 40.f; }
        else if (B.Position.Z > -58.0)  { B.Position.Z = -58.0;  B.Velocity.Z = -FMath::Abs(B.Velocity.Z) - 40.f; }

        const FRotator SwimRot = Heading.Rotation();
        const float Bank = FMath::Clamp(static_cast<float>(FVector::CrossProduct(Heading, Desired.GetSafeNormal()).Z) * 24.f, -24.f, 24.f);
        const FQuat Rot = FRotator(FMath::Clamp(SwimRot.Pitch, -38.f, 38.f), SwimRot.Yaw, Bank).Quaternion() * BaseYawQuat;
        MassBoidTransforms[i] = FTransform(Rot, B.Position, FVector(B.Scale));
    }

    ISM->BatchUpdateInstancesTransforms(0, MassBoidTransforms, true, true, false);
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
    const bool bChromis = Species == ENurserySpecies::Chromis || Species == ENurserySpecies::JuvenileChromis;
    const bool bUseCoralHindMesh = Species == ENurserySpecies::CoralHind || Species == ENurserySpecies::RivalPredator;
    UStaticMesh* Mesh = bMoray ? LoadObject<UStaticMesh>(nullptr, MorayMeshPath)
        : (bBarracuda ? LoadObject<UStaticMesh>(nullptr, BarracudaMeshPath)
        : (bShark ? LoadObject<UStaticMesh>(nullptr, ReefSharkMeshPath)
        : (bChromis ? LoadObject<UStaticMesh>(nullptr, ChromisMeshPath)
        : (bUseCoralHindMesh ? LoadObject<UStaticMesh>(nullptr, CoralHindPath) : nullptr))));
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
    Entry.SwimPhase = Phase;
    Entry.KickCycle = Phase * 1.73f;
    Entry.SmoothedSpeed = Profile.SwimSpeedCm;
    return ReefFish.Add(Entry);
}

void ANurseryPreviewMode::SpawnMorsel(const FVector& Location, EFoodKind Kind, int32 SourceFishIndex)
{
    const bool bPlankton = Kind == EFoodKind::Plankton;
    UStaticMesh* Mesh = bPlankton
        ? FindMesh(PlanktonMeshPath, TEXT("/Engine/BasicShapes/Sphere.Sphere"))
        : FindMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    const FVector Scale = bPlankton ? FVector(0.95f) : FVector(0.18f, 0.13f, 0.11f);
    AStaticMeshActor* Actor = PlaceMesh(GetWorld(), Mesh, Location, Scale,
        FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f), false);
    Actor->GetStaticMeshComponent()->SetCastShadow(false);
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

void ANurseryPreviewMode::SpawnSurfaceBreachVFX(const FVector& SurfaceLoc, const FVector& LaunchVel, float ScaleFactor)
{
    if (!GetWorld() || IsRunningCommandlet())
        return;
    if (!NsSurfaceBreachBurst)
        NsSurfaceBreachBurst = LoadObject<UNiagaraSystem>(nullptr, NsSurfaceBreachPath);
    if (!NsSurfaceBreachBurst)
        return;
    const FVector ConeDir = (FVector::UpVector * 1.45 + LaunchVel.GetSafeNormal() * 0.45).GetSafeNormal();
    const FRotator ConeRot = FRotationMatrix::MakeFromZ(ConeDir).Rotator();
    const float S = FMath::Clamp(ScaleFactor, 0.8f, 4.5f);
    UNiagaraFunctionLibrary::SpawnSystemAtLocation(
        this, NsSurfaceBreachBurst, SurfaceLoc + FVector(0.0, 0.0, 4.0), ConeRot, FVector(S),
        true, true, ENCPoolMethod::AutoRelease, false);
}

void ANurseryPreviewMode::SpawnSplashReentryVFX(const FVector& SurfaceLoc, float ImpactSpeed, float ScaleFactor, bool bSpearDive)
{
    if (!GetWorld() || IsRunningCommandlet())
        return;
    if (!NsSplashReentryCrown)
        NsSplashReentryCrown = LoadObject<UNiagaraSystem>(nullptr, NsSplashCrownPath);
    if (!NsSplashReentryCrown)
        return;
    const float SpeedScale = FMath::Clamp(ImpactSpeed / 650.f, 0.75f, 1.65f);
    const float CrownScale = FMath::Clamp(ScaleFactor * SpeedScale * (bSpearDive ? 0.95f : 1.32f), 0.75f, 5.0f);
    // 1. Upward sunlit splash crown ring right on the ocean surface
    UNiagaraFunctionLibrary::SpawnSystemAtLocation(
        this, NsSplashReentryCrown, SurfaceLoc + FVector(0.0, 0.0, 6.0), FRotator::ZeroRotator, FVector(CrownScale),
        true, true, ENCPoolMethod::AutoRelease, false);
    // 2. Plunging underwater turquoise bubble vortex trailing the diving body!
    UNiagaraFunctionLibrary::SpawnSystemAtLocation(
        this, NsSplashReentryCrown, SurfaceLoc - FVector(0.0, 0.0, 26.0), FRotator(180.f, 0.f, 0.f), FVector(CrownScale * 0.92f),
        true, true, ENCPoolMethod::AutoRelease, false);
}

void ANurseryPreviewMode::SpawnCoastalDeflectVFX(const FVector& SurfaceLoc, const FVector& PushNormal, float ScaleFactor)
{
    if (!GetWorld() || IsRunningCommandlet())
        return;
    if (!NsSurfaceBreachBurst)
        NsSurfaceBreachBurst = LoadObject<UNiagaraSystem>(nullptr, NsSurfaceBreachPath);
    if (!NsSurfaceBreachBurst)
        return;
    const FRotator SprayRot = FRotationMatrix::MakeFromZ(PushNormal.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector)).Rotator();
    UNiagaraFunctionLibrary::SpawnSystemAtLocation(
        this, NsSurfaceBreachBurst, SurfaceLoc + FVector(0.0, 0.0, 4.0), SprayRot, FVector(FMath::Clamp(ScaleFactor * 0.85f, 0.7f, 3.5f)),
        true, true, ENCPoolMethod::AutoRelease, false);
}

int32 ANurseryPreviewMode::GetActivePlanktonCardCount() const
{
    if (const UInstancedStaticMeshComponent* ISM = MarineSnowMesh.Get())
        return ISM->GetInstanceCount();
    return 0;
}

bool ANurseryPreviewMode::HasAllPhase5NiagaraAssets() const
{
    return LoadObject<UNiagaraSystem>(nullptr, NsSurfaceBreachPath) != nullptr
        && LoadObject<UNiagaraSystem>(nullptr, NsAirborneDropletPath) != nullptr
        && LoadObject<UNiagaraSystem>(nullptr, NsSplashCrownPath) != nullptr
        && LoadObject<UNiagaraSystem>(nullptr, NsTailBubblePath) != nullptr
        && LoadObject<UNiagaraSystem>(nullptr, NsMarineSnowPath) != nullptr
        && LoadObject<UNiagaraSystem>(nullptr, NsBloodScalePath) != nullptr
        && LoadObject<UStaticMesh>(nullptr, PlanktonCardMeshPath) != nullptr;
}

void ANurseryPreviewMode::SpawnBloodPlume(const FVector& Location)
{
    BloodScentOrigin = Location;
    BloodScentTime = 4.f;
    // Phase 5 (#175): Retired legacy BasicShapes/Sphere actors -> GPU Niagara volumetric crimson mist + shimmering spinning scales!
    if (!GetWorld() || IsRunningCommandlet())
        return;
    if (!NsCombatBloodScaleBurst)
        NsCombatBloodScaleBurst = LoadObject<UNiagaraSystem>(nullptr, NsBloodScalePath);
    if (NsCombatBloodScaleBurst)
    {
        const FRotator RandRot(FMath::FRandRange(-25.f, 25.f), FMath::FRandRange(0.f, 360.f), 0.f);
        UNiagaraFunctionLibrary::SpawnSystemAtLocation(
            this, NsCombatBloodScaleBurst, Location, RandRot, FVector(1.0f),
            true, true, ENCPoolMethod::AutoRelease, false);
    }
}

void ANurseryPreviewMode::SpawnSprintBubble(const FVector& Location)
{
    // Phase 5 (#175): Retired legacy BasicShapes/Sphere bubble actors -> pooled GPU Niagara underwater bubble vortex!
    if (!GetWorld() || IsRunningCommandlet())
        return;
    if (!NsSplashReentryCrown)
        NsSplashReentryCrown = LoadObject<UNiagaraSystem>(nullptr, NsSplashCrownPath);
    if (NsSplashReentryCrown)
    {
        UNiagaraFunctionLibrary::SpawnSystemAtLocation(
            this, NsSplashReentryCrown, FVector(Location.X, Location.Y, FMath::Min(Location.Z, 82.0)),
            FRotator::ZeroRotator, FVector(0.55f), true, true, ENCPoolMethod::AutoRelease, false);
    }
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

    const uint8 MapByte = static_cast<uint8>(ActiveMap);
    if (CachedReverbMap != MapByte)
    {
        CachedReverbMap = MapByte;
        NurseryAudio::SetBiomeReverb(MapByte);
    }
    const float Z = static_cast<float>(Player->GetActorLocation().Z);
    const bool bAbyssMap = ActiveMap == ENurseryMap::AbyssalDropOff;
    const bool bWreckMap = ActiveMap == ENurseryMap::SunkenShipwreck;
    const bool bMangroveMap = ActiveMap == ENurseryMap::MangroveNursery;
    const float Twilight = FMath::SmoothStep(0.f, 1.f, FMath::GetRangePct(-180.f, -680.f, Z));
    const float Abyss = FMath::SmoothStep(0.f, 1.f, FMath::GetRangePct(-680.f, -1250.f, Z));
    const float Depth = bAbyssMap
        ? FMath::Clamp(0.55f + (Twilight + Abyss) * 0.25f, 0.f, 1.f)
        : (bWreckMap ? FMath::Clamp(0.45f + (Twilight + Abyss) * 0.25f, 0.f, 1.f)
            : (bMangroveMap ? FMath::Clamp((Twilight + Abyss) * 0.30f, 0.f, 0.6f) : (Twilight + Abyss) * .5f));

    const float NightF = GetNightFactor();
    const float DuskF = GetDuskFactor();
    const float SunEl = FMath::Clamp(1.0f - NightF * 0.85f - DuskF * 0.55f, 0.1f, 1.0f);
    const float QualCaust = GraphicsQuality <= 0 ? 0.55f : (GraphicsQuality == 1 ? 0.85f : 1.12f);
    const float AboveAlpha = Player->GetCameraAboveWaterAlpha();
    const float WetLens = Player->GetWetLensAlpha();
    const double WorldTimeSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
    const double EyeWaveZ = NurseryOcean::SampleWaterSurfaceZ(
        Player->GetLastCameraEyeLocation().X, Player->GetLastCameraEyeLocation().Y, WorldTimeSec);
    const float DepthMeters = FMath::Max(0.f, static_cast<float>((EyeWaveZ - Player->GetLastCameraEyeLocation().Z) * 0.01));
    const float StormF = bAbyssMap ? 0.85f : (bWreckMap ? 0.42f : 0.08f);

    // Phase 7 (#93): Dynamically step down VolumetricCloud raymarch density while underwater, restoring full sky fidelity above water!
    const bool bWantAboveClouds = AboveAlpha >= 0.05f;
    if (!bAtmoCacheInitialized || bWantAboveClouds != bCloudsAboveWaterMode)
    {
        bCloudsAboveWaterMode = bWantAboveClouds;
        if (UVolumetricCloudComponent* Cloud = VolumetricCloudComp.Get())
        {
            const float ViewScale = bCloudsAboveWaterMode
                ? (GraphicsQuality >= 2 ? 0.56f : 0.38f)
                : (GraphicsQuality >= 2 ? 0.34f : 0.24f);
            const float ShadowScale = bCloudsAboveWaterMode
                ? (GraphicsQuality >= 2 ? 0.40f : 0.26f)
                : (GraphicsQuality >= 2 ? 0.24f : 0.18f);
            Cloud->SetViewSampleCountScale(ViewScale);
            Cloud->SetShadowViewSampleCountScale(ShadowScale);
        }
    }

    // #143 / #145 / #147 / Phase 3 (#165-#168): Drive Global MPC_NurseryEnvironment (diff-cached to avoid redundant MPC writes!)
    if (!EnvMpc)
        EnvMpc = LoadObject<UMaterialParameterCollection>(nullptr, EnvMpcPath);
    if (EnvMpc && GetWorld())
    {
        UWorld* CurWorld = GetWorld();
        auto SetMpcIfChanged = [CurWorld, Mpc = EnvMpc.Get()](const FName& ParamName, float NewVal, float& CachedVal, float Eps = 0.0005f)
        {
            if (FMath::Abs(NewVal - CachedVal) > Eps)
            {
                CachedVal = NewVal;
                UKismetMaterialLibrary::SetScalarParameterValue(CurWorld, Mpc, ParamName, NewVal);
            }
        };
        const float WreckBio = bWreckMap ? 0.85f : (bAbyssMap ? 0.65f : 0.f);
        const float Biolum = FMath::Lerp(0.18f + 0.42f * Depth + WreckBio, 2.85f, NightF) + 0.52f * DuskF;
        SetMpcIfChanged(FName("NightFactor"), NightF, CachedMpcNight);
        SetMpcIfChanged(FName("DuskFactor"), DuskF, CachedMpcDusk);
        SetMpcIfChanged(FName("SunElevation"), SunEl, CachedMpcSunEl);
        SetMpcIfChanged(FName("CausticBoost"), QualCaust, CachedMpcCaust);
        SetMpcIfChanged(FName("BiolumBoost"), Biolum, CachedMpcBiolum);
        UKismetMaterialLibrary::SetScalarParameterValue(CurWorld, EnvMpc, FName("WaveTime"), static_cast<float>(WorldTimeSec));
        SetMpcIfChanged(FName("CameraAboveWater"), AboveAlpha, CachedMpcAbove);
        SetMpcIfChanged(FName("WetLensAlpha"), WetLens, CachedMpcWet);
        SetMpcIfChanged(FName("DepthMeters"), DepthMeters, CachedMpcDepth, 0.005f);
        SetMpcIfChanged(FName("BiomeId"), static_cast<float>(ActiveMap), CachedMpcBiome);
        SetMpcIfChanged(FName("StormFactor"), StormF, CachedMpcStorm);

        // Phase 5 (#174-#175): Scale Niagara fluid sprites dynamically with fish size + wrap 2,048 GPU plankton cards around player!
        const float PlayerScaleF = Player->GetCurrentScaleRatio();
        const FVector PlayerWorldPos = Player->GetActorLocation();
        SetMpcIfChanged(FName("PlayerScaleFactor"), PlayerScaleF, CachedMpcScale);
        if (FVector::DistSquared(PlayerWorldPos, CachedMpcPlayerPos) > 1.0)
        {
            CachedMpcPlayerPos = PlayerWorldPos;
            UKismetMaterialLibrary::SetScalarParameterValue(CurWorld, EnvMpc, FName("PlayerPosX"), static_cast<float>(PlayerWorldPos.X));
            UKismetMaterialLibrary::SetScalarParameterValue(CurWorld, EnvMpc, FName("PlayerPosY"), static_cast<float>(PlayerWorldPos.Y));
            UKismetMaterialLibrary::SetScalarParameterValue(CurWorld, EnvMpc, FName("PlayerPosZ"), static_cast<float>(PlayerWorldPos.Z));
        }
    }

    auto ColorDiffers = [](const FLinearColor& A, const FLinearColor& B, float Eps = 0.002f) -> bool
    {
        return FMath::Abs(A.R - B.R) > Eps || FMath::Abs(A.G - B.G) > Eps || FMath::Abs(A.B - B.B) > Eps;
    };

    if (UExponentialHeightFogComponent* Fog = FogComp.Get())
    {
        // Distinct AAA Biome Water Palettes: Andaman Turquoise / Abyssal Sapphire / Shipwreck Moody Teal / Mangrove Sunlit Jade!
        const FLinearColor Shallows = bAbyssMap ? FLinearColor(.010f, .062f, .145f)
            : (bWreckMap ? FLinearColor(.006f, .052f, .068f)
            : (bMangroveMap ? FLinearColor(.042f, .245f, .185f) : FLinearColor(.032f, .215f, .275f)));
        const FLinearColor Sapphire = bAbyssMap ? FLinearColor(.005f, .026f, .095f)
            : (bWreckMap ? FLinearColor(.004f, .030f, .048f)
            : (bMangroveMap ? FLinearColor(.018f, .125f, .098f) : FLinearColor(.012f, .092f, .165f)));
        const FLinearColor Navy(.003f, .012f, .048f);
        const FLinearColor DayFog = FMath::Lerp(FMath::Lerp(Shallows, Sapphire, Twilight), Navy, Abyss);
        const FLinearColor DuskFog(.052f, .078f, .125f);
        const FLinearColor NightFog(.002f, .014f, .042f);
        const FLinearColor UnderInscatter = FMath::Lerp(FMath::Lerp(DayFog, DuskFog, DuskF * 0.65f), NightFog, NightF);

        // Open-Air Above-Water tropical Andaman horizon atmosphere (Day azure / Golden Dusk coral / Biolum starlit indigo)!
        const FLinearColor AirDay = bAbyssMap ? FLinearColor(.26f, .38f, .54f)
            : (bWreckMap ? FLinearColor(.34f, .46f, .50f)
            : (bMangroveMap ? FLinearColor(.58f, .76f, .78f) : FLinearColor(.46f, .74f, .92f)));
        const FLinearColor AirDusk(.94f, .52f, .32f);
        const FLinearColor AirNight(.025f, .065f, .165f);
        const FLinearColor AirInscatter = FMath::Lerp(FMath::Lerp(AirDay, AirDusk, DuskF), AirNight, NightF);
        const FLinearColor DesiredInscatter = FMath::Lerp(UnderInscatter, AirInscatter, AboveAlpha);
        if (!bAtmoCacheInitialized || ColorDiffers(DesiredInscatter, CachedFogInscatter))
        {
            CachedFogInscatter = DesiredInscatter;
            Fog->SetFogInscatteringColor(DesiredInscatter);
        }

        const float MapBaseDens = bWreckMap ? .054f : (bAbyssMap ? .042f : (bMangroveMap ? .038f : .034f));
        const float BaseDens = FMath::Lerp(MapBaseDens, .066f, Depth);
        const float UnderDens = FMath::Lerp(BaseDens, BaseDens * 1.18f, NightF);
        const float AirDens = bWreckMap ? 0.0014f : (bAbyssMap ? 0.0012f : 0.00075f);
        const float DesiredDens = FMath::Lerp(UnderDens, AirDens, AboveAlpha);
        if (!bAtmoCacheInitialized || FMath::Abs(DesiredDens - CachedFogDensity) > 0.0001f)
        {
            CachedFogDensity = DesiredDens;
            Fog->SetFogDensity(DesiredDens);
        }

        const float MapStartDist = bWreckMap ? 135.f : (bAbyssMap ? 190.f : (bMangroveMap ? 225.f : 260.f));
        const float UnderStart = FMath::Lerp(MapStartDist, 145.f, NightF);
        const float DesiredStart = FMath::Lerp(UnderStart, 4200.f, AboveAlpha);
        if (!bAtmoCacheInitialized || FMath::Abs(DesiredStart - CachedFogStartDist) > 1.0f)
        {
            CachedFogStartDist = DesiredStart;
            Fog->SetStartDistance(DesiredStart);
        }

        const float UnderExt = FMath::Lerp(bWreckMap ? 1.55f : (bAbyssMap ? 1.35f : 1.15f), 1.72f, FMath::Max(Depth, NightF));
        const float DesiredExt = FMath::Lerp(UnderExt, 0.12f, AboveAlpha);
        if (!bAtmoCacheInitialized || FMath::Abs(DesiredExt - CachedFogExtinction) > 0.005f)
        {
            CachedFogExtinction = DesiredExt;
            Fog->SetVolumetricFogExtinctionScale(DesiredExt);
        }

        const FLinearColor DayAlbedo = bAbyssMap
            ? FMath::Lerp(FLinearColor(.12f, .44f, .78f), FLinearColor(.04f, .14f, .38f), Depth)
            : (bWreckMap ? FMath::Lerp(FLinearColor(.08f, .34f, .38f), FLinearColor(.03f, .12f, .18f), Depth)
            : (bMangroveMap ? FMath::Lerp(FLinearColor(.34f, .74f, .48f), FLinearColor(.12f, .38f, .24f), Depth)
                : FMath::Lerp(FLinearColor(.26f, .70f, .78f), FLinearColor(.08f, .26f, .46f), Depth)));
        const FLinearColor DuskAlbedo(.62f, .42f, .34f);
        const FLinearColor NightAlbedo(.04f, .18f, .38f);
        const FLinearColor UnderAlb = FMath::Lerp(FMath::Lerp(DayAlbedo, DuskAlbedo, DuskF * 0.55f), NightAlbedo, NightF);
        const FColor DesiredAlb = FMath::Lerp(UnderAlb, AirInscatter, AboveAlpha).ToFColor(true);
        if (!bAtmoCacheInitialized || DesiredAlb != CachedFogAlbedo)
        {
            CachedFogAlbedo = DesiredAlb;
            Fog->SetVolumetricFogAlbedo(DesiredAlb);
        }
    }

    if (UDirectionalLightComponent* Sun = SunLightComp.Get())
    {
        const float EffDepth = Depth * (1.f - AboveAlpha);
        const float MapDayInt = bWreckMap ? 5.2f : (bAbyssMap ? 7.6f : (bMangroveMap ? 12.8f : 12.2f));
        const float DayInt = FMath::Lerp(MapDayInt, 3.4f, EffDepth);
        const float DuskInt = DayInt * 0.72f;
        const float MoonInt = FMath::Lerp(2.4f, 1.1f, EffDepth);
        const float DesiredSunInt = FMath::Lerp(FMath::Lerp(DayInt, DuskInt, DuskF), MoonInt, NightF);
        if (!bAtmoCacheInitialized || FMath::Abs(DesiredSunInt - CachedSunIntensity) > 0.02f)
        {
            CachedSunIntensity = DesiredSunInt;
            Sun->SetIntensity(DesiredSunInt);
        }

        const FLinearColor DayCol = bAbyssMap
            ? FMath::Lerp(FLinearColor(.48f, .82f, 1.f), FLinearColor(.24f, .48f, .96f), EffDepth)
            : (bWreckMap ? FLinearColor(.42f, .78f, .76f)
            : (bMangroveMap ? FLinearColor(1.0f, .96f, .72f)
                : FMath::Lerp(FLinearColor(1.f, .95f, .84f), FLinearColor(.36f, .64f, .96f), EffDepth)));
        const FLinearColor AirSunDay(1.0f, 0.97f, 0.90f);
        const FLinearColor DuskCol(1.0f, 0.56f, 0.30f);
        const FLinearColor MoonCol(0.28f, 0.58f, 1.0f);
        const FLinearColor BaseDayCol = FMath::Lerp(DayCol, AirSunDay, AboveAlpha * 0.85f);
        const FLinearColor DesiredSunCol = FMath::Lerp(FMath::Lerp(BaseDayCol, DuskCol, DuskF * 0.82f), MoonCol, NightF);
        if (!bAtmoCacheInitialized || ColorDiffers(DesiredSunCol, CachedSunColor))
        {
            CachedSunColor = DesiredSunCol;
            Sun->SetLightColor(DesiredSunCol);
        }

        const float UnderScat = FMath::Lerp(bWreckMap ? 5.8f : (bAbyssMap ? 5.2f : 4.6f), 2.2f, FMath::Max(EffDepth, NightF * 0.75f));
        const float DesiredVolScat = FMath::Lerp(UnderScat, 1.25f, AboveAlpha);
        if (!bAtmoCacheInitialized || FMath::Abs(DesiredVolScat - CachedSunVolScat) > 0.02f)
        {
            CachedSunVolScat = DesiredVolScat;
            Sun->SetVolumetricScatteringIntensity(DesiredVolScat);
        }

        // Phase 7 (#93): Only rotate DirectionalLight when sun angle changes >= 0.15 deg so UE5 Virtual Shadow Map pages stay cached!
        if (AActor* SunActor = Sun->GetOwner())
        {
            const float PitchDeg = FMath::Lerp(-52.f, -11.f, DuskF) * (1.f - NightF) + (-62.f) * NightF;
            const float YawDeg = -32.f + (TimeOfDayPhase - 0.22f) * 90.f;
            const FRotator DesiredSunRot(PitchDeg, YawDeg, 0.f);
            if (!bAtmoCacheInitialized || !CachedSunRotation.Equals(DesiredSunRot, 0.15f))
            {
                CachedSunRotation = DesiredSunRot;
                SunActor->SetActorRotation(DesiredSunRot);
            }
        }
    }

    if (USkyAtmosphereComponent* SkyAtmo = SkyAtmosphereComp.Get())
    {
        // Vivid Tropical Andaman Day cerulean / Golden Dusk sunset radiance / Deep starlit Midnight indigo!
        const FLinearColor DayLum = bAbyssMap ? FLinearColor(0.68f, 0.78f, 0.96f)
            : (bWreckMap ? FLinearColor(0.74f, 0.88f, 0.90f)
            : (bMangroveMap ? FLinearColor(1.08f, 1.04f, 0.96f) : FLinearColor(0.95f, 1.12f, 1.38f)));
        const FLinearColor DuskLum(1.42f, 0.74f, 0.48f);
        const FLinearColor NightLum(0.025f, 0.062f, 0.175f);
        const FLinearColor DesiredLum = FMath::Lerp(FMath::Lerp(DayLum, DuskLum, DuskF), NightLum, NightF);
        if (!bAtmoCacheInitialized || ColorDiffers(DesiredLum, CachedSkyAtmoLum))
        {
            CachedSkyAtmoLum = DesiredLum;
            SkyAtmo->SetSkyLuminanceFactor(DesiredLum);
        }
        const float DesiredMie = FMath::Lerp(FMath::Lerp(0.0028f, 0.0095f, DuskF), 0.0014f, NightF);
        if (!bAtmoCacheInitialized || FMath::Abs(DesiredMie - CachedSkyAtmoMie) > 0.0001f)
        {
            CachedSkyAtmoMie = DesiredMie;
            SkyAtmo->SetMieScatteringScale(DesiredMie);
        }
    }

    if (USkyLightComponent* Sky = SkyLightComp.Get())
    {
        const float EffDepth = Depth * (1.f - AboveAlpha);
        const float MapSky = bWreckMap ? .56f : (bAbyssMap ? .85f : (bMangroveMap ? 1.72f : 1.65f));
        const float DaySky = FMath::Lerp(MapSky, .46f, EffDepth);
        const float DesiredSkyInt = FMath::Lerp(FMath::Lerp(DaySky, 0.42f, NightF), FMath::Lerp(1.55f, 0.48f, NightF), AboveAlpha);
        if (!bAtmoCacheInitialized || FMath::Abs(DesiredSkyInt - CachedSkyLightInt) > 0.01f)
        {
            CachedSkyLightInt = DesiredSkyInt;
            Sky->SetIntensity(DesiredSkyInt);
        }
        const FLinearColor DaySkyCol = bAbyssMap ? FLinearColor(.26f, .58f, .96f)
            : (bWreckMap ? FLinearColor(.16f, .46f, .48f)
            : (bMangroveMap ? FLinearColor(.56f, .94f, .62f) : FLinearColor(.42f, .88f, .96f)));
        const FLinearColor AirSkyDay(.74f, .88f, 1.00f);
        const FLinearColor DuskSkyCol(.88f, .56f, .54f);
        const FLinearColor NightSkyCol(.10f, .28f, .64f);
        const FLinearColor BaseSkyCol = FMath::Lerp(DaySkyCol, AirSkyDay, AboveAlpha * 0.85f);
        const FLinearColor DesiredSkyCol = FMath::Lerp(FMath::Lerp(BaseSkyCol, DuskSkyCol, DuskF * 0.68f), NightSkyCol, NightF);
        if (!bAtmoCacheInitialized || ColorDiffers(DesiredSkyCol, CachedSkyLightColor))
        {
            CachedSkyLightColor = DesiredSkyCol;
            Sky->SetLightColor(DesiredSkyCol);
        }
    }
    bAtmoCacheInitialized = true;
}

bool ANurseryPreviewMode::TryFindBiteAssistTarget(const ANurserySwimmer* Player, FVector& OutTargetPos) const
{
    if (!Player)
        return false;

    const FVector MouthPos = Player->GetMouthLocation();
    const FVector AimDir = Player->GetAimDirection();
    const float PlayerRatio = Player->GetCurrentScale() / NurseryRules::StageScale(1, Player->GetPlayerSpecies());
    const float MaxAssistRange = 225.f * PlayerRatio;
    const float MaxAssistSq = FMath::Square(MaxAssistRange);

    double BestScore = DBL_MAX;
    bool bFound = false;

    for (const FReefFish& Candidate : ReefFish)
    {
        if (Candidate.bRemoved || Candidate.bHeldByPlayer || !Candidate.Actor.IsValid())
            continue;
        const FSpeciesProfile& Profile = NurseryRules::GetProfile(Candidate.Species);
        if (Candidate.bDead && (Candidate.Portions <= 0 || Profile.bSwallowAfterDeath))
            continue;

        const FVector Center = Candidate.Actor->GetActorLocation();
        const FVector Spine = Candidate.Heading.GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
        const float HalfSpine = FMath::Max(0.f, Profile.BodyLengthCm * 0.42f);
        const FVector Pt = HalfSpine > 10.f
            ? FMath::ClosestPointOnSegment(MouthPos, Center - Spine * HalfSpine, Center + Spine * HalfSpine)
            : Center;
        const FVector Delta = Pt - MouthPos;
        const double DistSq = Delta.SizeSquared();
        if (DistSq > MaxAssistSq || DistSq < 1.0)
            continue;
        const double Dot = FVector::DotProduct(Delta.GetSafeNormal(), AimDir);
        if (Dot < 0.72)
            continue;
        if (BlocksSight(MouthPos, Pt))
            continue;
        const double Score = DistSq * (1.35 - Dot * 0.5);
        if (Score < BestScore)
        {
            BestScore = Score;
            OutTargetPos = Pt;
            bFound = true;
        }
    }

    if (!bFound)
    {
        const int32 ActiveBoids = GetActiveMassBoidsCount();
        for (int32 i = 0; i < ActiveBoids; ++i)
        {
            const FMassBoid& B = MassBoids[i];
            if (B.RespawnTimer > 0.f)
                continue;
            const FVector Delta = B.Position - MouthPos;
            const double DistSq = Delta.SizeSquared();
            if (DistSq > MaxAssistSq || DistSq < 1.0)
                continue;
            const double Dot = FVector::DotProduct(Delta.GetSafeNormal(), AimDir);
            if (Dot < 0.76)
                continue;
            const double Score = DistSq * (1.35 - Dot * 0.5);
            if (Score < BestScore)
            {
                BestScore = Score;
                OutTargetPos = B.Position;
                bFound = true;
            }
        }
    }
    return bFound;
}

bool ANurseryPreviewMode::TryBiteMassBoid(ANurserySwimmer* Player, const FVector& Origin, const FVector& Aim,
    float BaseReach, bool bWideStrike)
{
    // Phase 1 (#155): Make every single fish in the 800-fish MassBoids shoals genuinely biteable & edible!
    const int32 ActiveCount = GetActiveMassBoidsCount();
    if (!Player || ActiveCount <= 0)
        return false;

    const FVector PlayerPos = Player->GetActorLocation();
    const float MaxReach = BaseReach + 34.f;
    const float MaxReachSq = FMath::Square(MaxReach);

    TArray<int32, TInlineAllocator<4>> HitIndices;
    int32 BestIdx = INDEX_NONE;
    double BestDistSq = MaxReachSq;
    FVector BestPos = Origin;

    for (int32 i = 0; i < ActiveCount; ++i)
    {
        const FMassBoid& B = MassBoids[i];
        if (B.RespawnTimer > 0.f)
            continue;
        const FVector ToBoid = B.Position - Origin;
        const double DistSq = ToBoid.SizeSquared();
        if (DistSq > MaxReachSq)
            continue;
        const FVector FromPlayer = B.Position - PlayerPos;
        const float CloseThreshold = DistSq <= FMath::Square(95.f) ? -0.08f : (bWideStrike ? 0.14f : 0.28f);
        if (DistSq > FMath::Square(28.f) && FVector::DotProduct(FromPlayer.GetSafeNormal(), Aim) < CloseThreshold)
            continue;
        if (DistSq > FMath::Square(64.f) && BlocksSight(Origin, B.Position))
            continue;

        if (DistSq < BestDistSq)
        {
            BestDistSq = DistSq;
            BestIdx = i;
            BestPos = B.Position;
        }
        if (HitIndices.Num() < 2 && DistSq <= FMath::Square(BaseReach * 0.88f))
            HitIndices.Add(i);
    }

    if (BestIdx == INDEX_NONE)
        return false;
    if (!HitIndices.Contains(BestIdx))
        HitIndices.Insert(BestIdx, 0);
    if (HitIndices.Num() > 2)
        HitIndices.SetNum(2);

    const int32 CaughtCount = HitIndices.Num();
    for (int32 Idx : HitIndices)
    {
        MassBoids[Idx].RespawnTimer = 14.0f;
        MassBoids[Idx].ScatterTimer = 0.f;
        if (MassBoidTransforms.IsValidIndex(Idx))
            MassBoidTransforms[Idx] = FTransform(FQuat::Identity, FVector(0.0, 0.0, -4000.0), FVector(0.001f));
    }

    // Explosive panic scatter burst for all nearby boids within 340cm!
    for (int32 i = 0; i < ActiveCount; ++i)
    {
        FMassBoid& Neighbor = MassBoids[i];
        if (Neighbor.RespawnTimer > 0.f)
            continue;
        const FVector Away = Neighbor.Position - BestPos;
        const double DSq = Away.SizeSquared();
        if (DSq < FMath::Square(340.0) && DSq > 1.0)
        {
            const float Strength = 1.f - static_cast<float>(FMath::Sqrt(DSq)) / 340.f;
            Neighbor.ScatterTimer = 1.35f;
            Neighbor.ScatterImpulse = Away.GetSafeNormal() * (560.f * (0.45f + 0.55f * Strength));
        }
    }

    if (UInstancedStaticMeshComponent* ISM = MassBoidsMesh.Get())
    {
        ISM->BatchUpdateInstancesTransforms(0, MassBoidTransforms, true, true, false);
    }

    const int32 BiteDmg = Player->GetBiteDamage();
    const float NutritionGain = (Player->IsClownfish() ? 0.04f : 0.07f) * CaughtCount;
    Player->AddToGut(NutritionGain);
    if (DiveMode == ENurseryDiveMode::FreeSwim && Player->GetStage() >= 4)
        Player->AdvanceOvergrowth(0.08f * static_cast<float>(CaughtCount));
    Player->RestoreStamina(6.0f * CaughtCount);
    Player->AddBiomass(15 * CaughtCount);
    Player->RegisterKill();
    ++DiveAccumulatedKills;
    Player->RegisterComboHit(true);
    Player->TriggerImpactShake(0.68f);
    TriggerHitStop(0.036f);
    TriggerGamepadHaptics(0.42f, 0.09f, false);

    DamagePopups.Add({BestPos, BiteDmg, 0.55f});
    SpawnBloodPlume(BestPos);
    SchoolAlarmOrigin = BestPos;
    SchoolAlarmTime = 2.4f;
    AdvanceContract(EContractKind::HuntPrey, CaughtCount, false);
    EvaluateCareerAchievements(Player);
    const FVector RightVec = FVector::CrossProduct(FVector::UpVector, Aim).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector);
    NurseryAudio::PlaySpatialBiteHit(GetWorld(), BestPos, PlayerPos, RightVec);
    return true;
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

        // Oriented 3D spine-segment hit check so biting large fish (Sharks, Barracudas, Morays, Groupers)
        // connects cleanly along their head, flank, or tail instead of missing when away from the center pivot!
        const FVector CenterPos = Candidate.Actor->GetActorLocation();
        const FVector SpineDir = Candidate.Heading.GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
        const float HalfSpine = FMath::Max(0.f, Profile.BodyLengthCm * 0.42f);
        const FVector TailPt = CenterPos - SpineDir * HalfSpine;
        const FVector HeadPt = CenterPos + SpineDir * HalfSpine;
        const FVector ClosestPt = HalfSpine > 10.f
            ? FMath::ClosestPointOnSegment(Origin, TailPt, HeadPt)
            : CenterPos;

        const float MaxReach = BaseReach + Profile.BodyWidthCm * 1.15f;
        const FVector ToTarget = ClosestPt - Origin;
        const float DistSq = ToTarget.SizeSquared();
        if (DistSq > FMath::Square(MaxReach) || DistSq >= BestDistSq)
            continue;

        const FVector FromPlayer = ClosestPt - PlayerPos;
        // Phase 1 (#155): Forgiving close-range bite cone so small reef fish tucked near the jaw never whiff!
        const float AimThreshold = (DistSq <= FMath::Square(95.f)) ? -0.08f : (bWideStrike ? 0.14f : 0.30f);
        if (DistSq > FMath::Square(28.f) && FVector::DotProduct(FromPlayer.GetSafeNormal(), Aim) < AimThreshold)
            continue;

        if (DistSq > FMath::Square(62.f) && BlocksSight(Origin, ClosestPt))
            continue;

        BestDistSq = DistSq;
        BestIndex = Index;
        BestContact = FMath::Lerp(Origin, ClosestPt, 0.55f);
    }

    if (BestIndex == INDEX_NONE)
    {
        // Phase 1 (#155): Bite & devour directly from the 800-fish MassBoids shoals if no ReefFish is closer!
        if (TryBiteMassBoid(Player, Origin, Aim, BaseReach, bWideStrike))
            return true;

        // Tactile interaction if the player tries to bite the colossal 8.8m Whale Shark!
        if (const AStaticMeshActor* Shark = WhaleSharkActor.Get())
        {
            const FVector SharkCenter = Shark->GetActorLocation();
            const FVector Fwd = WhaleSharkForward.GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
            const FVector ClosestOnShark = FMath::ClosestPointOnSegment(Origin, SharkCenter - Fwd * 390.0, SharkCenter + Fwd * 390.0);
            if (FVector::DistSquared(Origin, ClosestOnShark) <= FMath::Square(BaseReach + 145.f))
            {
                const FVector Bounce = (PlayerPos - ClosestOnShark).GetSafeNormal(UE_SMALL_NUMBER, FVector::DownVector);
                Player->AddActorWorldOffset(Bounce * 28.f, true);
                Player->TriggerLeviathanDeflect();
                NurseryAudio::PlayBiteMiss(GetWorld());
            }
        }
        return false;
    }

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
    const float BioRecoilMult = Player->GetActiveMutation() == EEvolutionMutation::BioLuminous ? 1.60f : 1.0f;
    Target.Recoil = Aim * (160.f * BioRecoilMult / FMath::Max(0.65f, Profile.SpawnScale));

    // #148 Abyssal Shadow Mutation Perk: Lifesteal when striking Apex Bosses!
    if (Target.bApexBoss && Player->GetActiveMutation() == EEvolutionMutation::AbyssShadow)
        Player->HealPercent(0.08f);

    DamagePopups.Add({BestContact, Damage, 0.58f});
    SpawnBloodPlume(BestContact);
    Player->TriggerImpactShake(Target.Health <= 0 ? (Target.bApexBoss ? 1.65f : 1.15f) : 0.72f);
    TriggerHitStop(Target.Health <= 0 ? (Target.bApexBoss ? 0.082f : 0.052f) : 0.038f);
    TriggerGamepadHaptics(Target.Health <= 0 ? (Target.bApexBoss ? 0.92f : 0.70f) : 0.44f,
        Target.Health <= 0 ? (Target.bApexBoss ? 0.36f : 0.16f) : 0.09f, Target.Health <= 0);
    {
        const FVector RightVec = FVector::CrossProduct(FVector::UpVector, Aim).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector);
        NurseryAudio::PlaySpatialBiteHit(GetWorld(), BestContact, PlayerPos, RightVec);
    }
    Player->RegisterComboHit(Target.Health <= 0);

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
        ++DiveAccumulatedKills;
        EvaluateCareerAchievements(Player);
        // #148 Abyssal Shadow Mutation Perk: Lifesteal +8% Max HP on every kill!
        if (Player->GetActiveMutation() == EEvolutionMutation::AbyssShadow)
            Player->HealPercent(0.08f);

        AdvanceContract(EContractKind::HuntPrey, 1, false);
        if (Target.Species == ENurserySpecies::RivalPredator || Target.Species == ENurserySpecies::Barracuda
            || Target.Species == ENurserySpecies::ReefShark || Target.Species == ENurserySpecies::Moray)
        {
            AdvanceContract(EContractKind::HuntPredator, 1, false);
        }

        // #146 Named Apex Boss Slain Celebration & Permanent Bounty Unlock + #181 Boss Tier Respawn!
        if (Target.bApexBoss && Target.BossId != EApexBossId::None)
        {
            const bool bFirstClear = !IsBossDefeatedEver(Target.BossId);
            const int32 TierBountyBonus = FMath::Max(0, ActiveBossTier - 1) * 75;
            const int32 BountyReward = (bFirstClear ? 250 : 150) + TierBountyBonus;
            DefeatedBossesMask |= NurseryRules::BossBitMask(Target.BossId);
            HighestBossTierSlain = FMath::Max(HighestBossTierSlain, ActiveBossTier);
            ++DiveBossesSlain;
            DiveBountyPearls += BountyReward;
            if (DiveMode == ENurseryDiveMode::FreeSwim)
                BossRespawnTimer = 95.f;
            SaveProgress();
            AdvanceContract(EContractKind::SlayApexBoss, 1, false);
            EvaluateCareerAchievements(Player);
            const bool bThai = IsThai();
            const FString BName = GetBossName(Target.BossId, bThai);
            BossBannerText = bThai
                ? FString::Printf(TEXT("พิชิตบอสค่าหัว %s สำเร็จ!  +%d ไข่มุก"), *BName, BountyReward)
                : FString::Printf(TEXT("APEX BOUNTY SLAIN: %s!  +%d PEARLS"), *BName, BountyReward);
            BossBannerTime = 5.5f;
            NurseryAudio::PlayFrenzyStart(GetWorld());
            NurseryAudio::PlayGrowth(GetWorld());
        }

        const int32 KillReward = Target.bApexBoss ? 600
            : (Target.Species == ENurserySpecies::ReefShark ? 250
            : (Target.Species == ENurserySpecies::RivalPredator || Target.Species == ENurserySpecies::Moray) ? 120
            : (Target.Species == ENurserySpecies::Barracuda ? 95
            : (Target.Species == ENurserySpecies::JuvenileChromis ? 15 : 30)));
        Player->AddBiomass(KillReward);
        if (DiveMode == ENurseryDiveMode::FreeSwim && Player->GetStage() >= 4)
        {
            const float OvergrowthKillDelta = Target.bApexBoss ? 0.90f
                : (Target.Species == ENurserySpecies::ReefShark ? 0.48f
                : (Target.Species == ENurserySpecies::RivalPredator || Target.Species == ENurserySpecies::Moray
                    || Target.Species == ENurserySpecies::Barracuda ? 0.30f : 0.14f));
            Player->AdvanceOvergrowth(OvergrowthKillDelta);
        }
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
    if (!Player || Target.bRemoved || !Target.Actor.IsValid())
        return false;
    if (Player->IsClownfish() && !Player->IsOvergrowthActive())
        return false;

    const FSpeciesProfile& Profile = NurseryRules::GetProfile(Target.Species);
    const bool bKaijuGulp = Player->IsOvergrowthActive() && !Target.bApexBoss
        && Profile.SpawnScale <= Player->GetCurrentScale() * 0.45f;
    if (!bKaijuGulp)
    {
        if (Profile.MinSwallowStage == 0 || Player->GetStage() < Profile.MinSwallowStage)
            return false;
        if (Target.bDead != Profile.bSwallowAfterDeath)
            return false;
        if (Target.bDead && Target.Portions <= 0)
            return false;
        if (Profile.SpawnScale > Player->GetCurrentScale() * NurseryRules::MaxWholePreyScaleRatio)
            return false;
    }
    else if (Target.bDead && Target.Portions <= 0)
    {
        return false;
    }

    const FVector Mouth = Player->GetMouthLocation();
    const FVector TargetPos = Target.Actor->GetActorLocation();
    const float Reach = 128.f * (Player->GetCurrentScale() / NurseryRules::StageScale(1, Player->GetPlayerSpecies())) + Profile.BodyWidthCm;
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
    const float ScaleReachMult = FMath::Clamp(Player->GetCurrentScaleRatio(), 1.f, 8.f);
    int32 BestIndex = INDEX_NONE;
    float BestDistSq = FMath::Square(((Player->HasAmbushLunge() || Player->HasCoilStrike()) ? 215.f : 135.f) * ScaleReachMult);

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

    const bool bFreeSwimOvergrowth = DiveMode == ENurseryDiveMode::FreeSwim && Player->GetStage() >= 4;
    const int32 MorselIdx = FindReachableMorsel(Player);
    if (MorselIdx != INDEX_NONE && (bFreeSwimOvergrowth || Player->CanStoreNutrition(Morsels[MorselIdx].Nutrition)))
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
        if (bFreeSwimOvergrowth || Player->CanStoreNutrition(Profile.WholePreyNutrition))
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

    const bool bFreeSwimOvergrowth = DiveMode == ENurseryDiveMode::FreeSwim && Player->GetStage() >= 4;

    // If holding prey in mouth, RMB swallows it immediately (if swallowable) or tears/eats a bite!
    if (IsHoldingPrey() && !Player->IsClownfish())
    {
        FReefFish& Held = ReefFish[HeldFishIndex];
        const FSpeciesProfile& Profile = NurseryRules::GetProfile(Held.Species);
        const bool bCanSwallowHeld = Profile.MinSwallowStage > 0
            && Player->GetStage() >= Profile.MinSwallowStage
            && Held.bDead == Profile.bSwallowAfterDeath
            && Profile.SpawnScale <= Player->GetCurrentScale() * NurseryRules::MaxWholePreyScaleRatio;
        if (bCanSwallowHeld && (Player->AddToGut(Profile.WholePreyNutrition) || bFreeSwimOvergrowth))
        {
            if (!Held.bDead)
            {
                Player->RegisterKill();
                ++DiveAccumulatedKills;
                Player->RegisterComboHit(true);
                AdvanceContract(EContractKind::HuntPrey, 1, false);
            }
            Player->AddBiomass(25);
            if (bFreeSwimOvergrowth)
                Player->AdvanceOvergrowth(Profile.WholePreyNutrition * 1.15f);
            RemoveFish(HeldFishIndex);
            return true;
        }
        if (Held.bDead && Held.Portions > 0 && (Player->AddToGut(NurseryRules::FleshPortionNutrition) || bFreeSwimOvergrowth))
        {
            --Held.Portions;
            Player->AddBiomass(12);
            if (bFreeSwimOvergrowth)
                Player->AdvanceOvergrowth(NurseryRules::FleshPortionNutrition * 1.15f);
            if (Held.Portions <= 0)
                RemoveFish(HeldFishIndex);
            return true;
        }
    }

    const int32 MorselIdx = FindReachableMorsel(Player);
    if (MorselIdx != INDEX_NONE)
    {
        const float Nutrition = Morsels[MorselIdx].Nutrition;
        if (!Player->AddToGut(Nutrition) && !bFreeSwimOvergrowth)
            return false;

        const int32 SourceIdx = Morsels[MorselIdx].SourceFishIndex;
        const EFoodKind Kind = Morsels[MorselIdx].Kind;
        Player->AddBiomass(Kind == EFoodKind::Plankton ? 8 : 12);
        if (bFreeSwimOvergrowth)
            Player->AdvanceOvergrowth(Nutrition * 1.20f);
        if (AStaticMeshActor* Actor = Morsels[MorselIdx].Actor.Get())
            Actor->Destroy();
        Morsels.RemoveAtSwap(MorselIdx);

        if (Player->IsClownfish() && Kind == EFoodKind::Plankton)
        {
            AdvanceContract(EContractKind::ForagePlankton, 1, false);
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
        if (!Player->AddToGut(Profile.WholePreyNutrition) && !bFreeSwimOvergrowth)
            return false;
        if (!ReefFish[PreyIdx].bDead)
        {
            Player->RegisterKill();
            ++DiveAccumulatedKills;
            Player->RegisterComboHit(true);
            AdvanceContract(EContractKind::HuntPrey, 1, false);
        }
        if (bFreeSwimOvergrowth)
            Player->AdvanceOvergrowth(Profile.WholePreyNutrition * 1.25f);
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
                Player->PromoteToStage(4);
                BankAndBuildDiveReport(Player, true, false);
            }
            else
            {
                Player->PromoteToStage(4);
            }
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
    if (Player && SessionState == ENurserySessionState::Title)
    {
        Player->TriggerSpeciesShowcaseFlare();
        NurseryAudio::PlayUiSpeciesSwap(GetWorld());
        for (int32 i = 0; i < 8; ++i)
            SpawnSprintBubble(Player->GetActorLocation() + FVector(FMath::FRandRange(-28.f, 28.f), FMath::FRandRange(-28.f, 28.f), FMath::FRandRange(-16.f, 12.f)));
    }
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
    NurseryAudio::SetBiomeReverb(static_cast<uint8>(ActiveMap));
    BuildMapLandmarkProps();
    BuildAboveWaterVista();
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
    // #47 Versioned SaveSystem with Automatic Redundant Backup Slot recovery!
    const UNurserySaveGame* Save = Cast<UNurserySaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("NurseryProfile"), 0));
    if (!Save)
        Save = Cast<UNurserySaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("NurseryProfile_Backup"), 0));
    if (Save)
    {
        BestTimedScore = Save->BestTimedScore;
        bCoralHindCleared = Save->bCoralHindCleared;
        bClownfishCleared = Save->bClownfishCleared;
        bMorayCleared = Save->bMorayCleared;
        SavedTotalKills = Save->TotalKills;
        ActiveSpecies = Save->LastSpecies == 1 ? EPlayerSpecies::Clownfish
            : (Save->LastSpecies == 2 ? EPlayerSpecies::MorayEel : EPlayerSpecies::CoralHind);
        DiveMode = Save->LastMode == 1 ? ENurseryDiveMode::FreeSwim
            : (Save->LastMode == 2 ? ENurseryDiveMode::Timed
            : (Save->LastMode == 3 ? ENurseryDiveMode::Survival : ENurseryDiveMode::Nursery));
        ActiveMap = static_cast<ENurseryMap>(FMath::Clamp<uint8>(Save->LastMap, 0, 3));
        NurseryAudio::SetBiomeReverb(static_cast<uint8>(ActiveMap));
        Language = Save->LastLanguage == 1 ? ENurseryLanguage::Thai : ENurseryLanguage::English;
        for (int32 i = 0; i < Save->KeybindNames.Num() && i < Keybinds.Num(); ++i)
        {
            const FKey LoadedKey(Save->KeybindNames[i]);
            if (LoadedKey.IsValid())
                Keybinds[i] = LoadedKey;
        }
        if (Save->bSettingsInitialized)
        {
            MasterVolume = FMath::Clamp(Save->MasterVolume, 0.f, 1.f);
            AmbienceVolume = FMath::Clamp(Save->AmbienceVolume, 0.f, 1.f);
            SfxVolume = FMath::Clamp(Save->SfxVolume, 0.f, 1.f);
            MouseSensitivity = FMath::Clamp(Save->MouseSensitivity, 0.25f, 2.5f);
            bInvertLookY = Save->bInvertLookY;
            BestSurvivalSeconds = FMath::Max(0.f, Save->BestSurvivalSeconds);
            Difficulty = Save->LastDifficulty == 0 ? ENurseryDifficulty::Chill
                : (Save->LastDifficulty == 2 ? ENurseryDifficulty::Apex : ENurseryDifficulty::Normal);
            bScreenShake = Save->bScreenShake;
            bHitStop = Save->bHitStop;
            GraphicsQuality = FMath::Clamp(Save->GraphicsQuality, 0, 2);
        }
        if (Save->bRetentionInitialized)
        {
            Pearls = FMath::Max(0, Save->Pearls);
            for (int32 i = 0; i < 12 && i < Save->EvolutionLevels.Num(); ++i)
                EvolutionLevels[i] = FMath::Clamp(Save->EvolutionLevels[i], 0, NurseryRules::MaxEvolutionTier);
            DiscoveredSpeciesMask = Save->DiscoveredSpeciesMask == 0 ? 1 : Save->DiscoveredSpeciesMask;
            bTutorialCompleted = Save->bTutorialCompleted;
            TutorialStep = bTutorialCompleted ? 5 : 0;
            TotalDivesCompleted = FMath::Max(0, Save->TotalDivesCompleted);
            BestComboEver = FMath::Max(0, Save->BestComboEver);
            ContractsCycleSeed = Save->ContractsCycleSeed;
            TimeOfDayPreset = static_cast<ETimeOfDayPreset>(FMath::Clamp<uint8>(Save->LastTimeOfDay, 0, 3));
            if (TimeOfDayPreset == ETimeOfDayPreset::GoldenDusk) TimeOfDayPhase = 0.52f;
            else if (TimeOfDayPreset == ETimeOfDayPreset::BiolumNight) TimeOfDayPhase = 0.74f;
            else TimeOfDayPhase = 0.22f;
            for (int32 s = 0; s < 3; ++s)
            {
                if (s < Save->UnlockedMutationsMask.Num())
                    UnlockedMutationsMask[s] = Save->UnlockedMutationsMask[s];
                if (s < Save->EquippedMutations.Num())
                    EquippedMutations[s] = FMath::Clamp<uint8>(Save->EquippedMutations[s], 0, 3);
            }
            DefeatedBossesMask = Save->DefeatedBossesMask;
        }
        if (Save->bPlatformInitialized)
        {
            ColorblindMode = static_cast<EColorblindMode>(FMath::Clamp<uint8>(Save->ColorblindMode, 0, 3));
            UiTextScale = static_cast<EUiTextScale>(FMath::Clamp<uint8>(Save->UiTextScale, 0, 2));
            bReducedMotion = Save->bReducedMotion;
            bAudioSubtitles = Save->bAudioSubtitles;
            bGamepadHaptics = Save->bGamepadHaptics;
            UnlockedAchievementsMask = Save->UnlockedAchievementsMask64 | static_cast<uint64>(Save->UnlockedAchievementsMask);
            LifetimeDiveSeconds = FMath::Max(0.f, Save->LifetimeDiveSeconds);
            LifetimeFrenzies = FMath::Max(0, Save->LifetimeFrenzies);
            LifetimeContractsDone = FMath::Max(0, Save->LifetimeContractsDone);
            LifetimePearlsEarned = FMath::Max(0, Save->LifetimePearlsEarned);
            LifetimePhotosTaken = FMath::Max(0, Save->LifetimePhotosTaken);
        }
        if (Save->bOvergrowthInitialized)
        {
            ApexPrestigeLevel = FMath::Max(0, Save->ApexPrestigeLevel);
            BestKaijuLengthMeters = FMath::Max(0.f, Save->BestKaijuLengthMeters);
            TotalOvergrowthEndings = FMath::Max(0, Save->TotalOvergrowthEndings);
            HighestBossTierSlain = FMath::Max(0, Save->HighestBossTierSlain);
        }
        ActiveBossTier = FMath::Max(1, 1 + ApexPrestigeLevel);
    }
    ApplyAudioSettings();
}

void ANurseryPreviewMode::SaveProgress()
{
    if (FParse::Param(FCommandLine::Get(), TEXT("NurserySmoke")))
        return;
    UNurserySaveGame* Save = Cast<UNurserySaveGame>(UGameplayStatics::CreateSaveGameObject(UNurserySaveGame::StaticClass()));
    if (!Save)
        return;
    Save->SaveSchemaVersion = 5;
    Save->BestTimedScore = BestTimedScore;
    Save->bCoralHindCleared = bCoralHindCleared;
    Save->bClownfishCleared = bClownfishCleared;
    Save->bMorayCleared = bMorayCleared;
    Save->TotalKills = SavedTotalKills;
    Save->LastSpecies = static_cast<uint8>(ActiveSpecies);
    Save->LastMode = static_cast<uint8>(DiveMode);
    Save->LastMap = static_cast<uint8>(ActiveMap);
    Save->LastLanguage = static_cast<uint8>(Language);
    Save->KeybindNames.Reset(Keybinds.Num());
    for (const FKey& K : Keybinds)
        Save->KeybindNames.Add(K.GetFName());
    Save->bSettingsInitialized = true;
    Save->MasterVolume = MasterVolume;
    Save->AmbienceVolume = AmbienceVolume;
    Save->SfxVolume = SfxVolume;
    Save->MouseSensitivity = MouseSensitivity;
    Save->bInvertLookY = bInvertLookY;
    Save->BestSurvivalSeconds = BestSurvivalSeconds;
    Save->LastDifficulty = static_cast<uint8>(Difficulty);
    Save->bScreenShake = bScreenShake;
    Save->bHitStop = bHitStop;
    Save->GraphicsQuality = GraphicsQuality;
    Save->bRetentionInitialized = true;
    Save->Pearls = Pearls;
    Save->EvolutionLevels.Reset(12);
    for (int32 i = 0; i < 12; ++i)
        Save->EvolutionLevels.Add(EvolutionLevels[i]);
    Save->DiscoveredSpeciesMask = DiscoveredSpeciesMask;
    Save->bTutorialCompleted = bTutorialCompleted;
    Save->TotalDivesCompleted = TotalDivesCompleted;
    Save->BestComboEver = BestComboEver;
    Save->ContractsCycleSeed = ContractsCycleSeed;
    Save->LastTimeOfDay = static_cast<uint8>(TimeOfDayPreset);
    Save->UnlockedMutationsMask.Reset(3);
    Save->EquippedMutations.Reset(3);
    for (int32 s = 0; s < 3; ++s)
    {
        Save->UnlockedMutationsMask.Add(UnlockedMutationsMask[s]);
        Save->EquippedMutations.Add(EquippedMutations[s]);
    }
    Save->DefeatedBossesMask = DefeatedBossesMask;
    Save->bPlatformInitialized = true;
    Save->ColorblindMode = static_cast<uint8>(ColorblindMode);
    Save->UiTextScale = static_cast<uint8>(UiTextScale);
    Save->bReducedMotion = bReducedMotion;
    Save->bAudioSubtitles = bAudioSubtitles;
    Save->bGamepadHaptics = bGamepadHaptics;
    Save->UnlockedAchievementsMask = static_cast<uint32>(UnlockedAchievementsMask & 0xFFFFFFFFULL);
    Save->UnlockedAchievementsMask64 = UnlockedAchievementsMask;
    Save->LifetimeDiveSeconds = LifetimeDiveSeconds;
    Save->LifetimeFrenzies = LifetimeFrenzies;
    Save->LifetimeContractsDone = LifetimeContractsDone;
    Save->LifetimePearlsEarned = LifetimePearlsEarned;
    Save->LifetimePhotosTaken = LifetimePhotosTaken;
    Save->bOvergrowthInitialized = true;
    Save->ApexPrestigeLevel = ApexPrestigeLevel;
    Save->BestKaijuLengthMeters = BestKaijuLengthMeters;
    Save->TotalOvergrowthEndings = TotalOvergrowthEndings;
    Save->HighestBossTierSlain = HighestBossTierSlain;
    // Write both primary & redundant auto-backup slot (#47)!
    UGameplayStatics::SaveGameToSlot(Save, TEXT("NurseryProfile"), 0);
    UGameplayStatics::SaveGameToSlot(Save, TEXT("NurseryProfile_Backup"), 0);
}

void ANurseryPreviewMode::StartDive(ANurserySwimmer* Player)
{
    bPlayerDead = false;
    DeathElapsedSeconds = 0.f;
    DeathKillerEn.Reset();
    DeathKillerTh.Reset();
    bOvergrowthFinaleActive = false;
    OvergrowthFinaleLengthMeters = 0.f;
    OvergrowthFinalePearls = 0;
    BossRespawnTimer = 0.f;
    ActiveBossTier = FMath::Max(1, 1 + ApexPrestigeLevel);
    bShowKeybinds = false;
    bPhotoMode = false;
    if (GetWorld())
        UGameplayStatics::SetGamePaused(GetWorld(), false);
    RebindingActionIndex = INDEX_NONE;
    HubView = ENurseryHubView::Home;
    SessionState = ENurserySessionState::Playing;
    DiveElapsedSeconds = 0.f;
    DiveNightSeconds = 0.f;
    DiveMaxStage = 1;
    DiveAccumulatedKills = 0;
    DiveNewDiscoveries = 0;
    DiveContractPearls = 0;
    DiveDiscoveryPearls = 0;
    DiveTutorialPearls = 0;
    DiveBossesSlain = 0;
    DiveBountyPearls = 0;
    BossBannerTime = 0.f;
    ActiveSubtitles.Reset();
    bDiveBanked = false;
    NurseryAudio::SetBiomeReverb(static_cast<uint8>(ActiveMap));
    if (ActiveMap == ENurseryMap::SunkenShipwreck)
        UnlockAchievement(EAchievementId::ShipwreckExplorer);
    else if (ActiveMap == ENurseryMap::MangroveNursery)
        UnlockAchievement(EAchievementId::MangroveWanderer);
    if (TimeOfDayPreset == ETimeOfDayPreset::BiolumNight)
        UnlockAchievement(EAchievementId::NightDiver);
    DiscoverCodexSpecies(NurseryRules::CodexIndexForPlayer(ActiveSpecies), false);
    GenerateDiveContracts(ActiveSpecies, DiveMode);
    RestartRound(Player);
    ApplyCursorModeForSession();
    NurseryAudio::PlayDivePlunge(GetWorld());
    if (Player)
    {
        for (int32 i = 0; i < 10; ++i)
            SpawnSprintBubble(Player->GetActorLocation() + FVector(FMath::FRandRange(-36.f, 36.f), FMath::FRandRange(-36.f, 36.f), FMath::FRandRange(-20.f, 16.f)));
    }
}

void ANurseryPreviewMode::TogglePauseState()
{
    if (SessionState == ENurserySessionState::Playing)
    {
        SessionState = ENurserySessionState::Paused;
        bShowKeybinds = false;
        RebindingActionIndex = INDEX_NONE;
        ApplyCursorModeForSession();
    }
    else if (SessionState == ENurserySessionState::Paused)
    {
        SessionState = ENurserySessionState::Playing;
        bShowKeybinds = false;
        RebindingActionIndex = INDEX_NONE;
        ApplyCursorModeForSession();
    }
}

void ANurseryPreviewMode::ReturnToTitle(ANurserySwimmer* Player)
{
    const bool bWasDead = bPlayerDead;
    const bool bWasFinale = bOvergrowthFinaleActive;
    const bool bHadRealDive = (SessionState == ENurserySessionState::Playing || SessionState == ENurserySessionState::Paused)
        && (DiveElapsedSeconds >= 5.f || DiveAccumulatedKills > 0 || DiveContractPearls > 0
            || DiveDiscoveryPearls > 0 || DiveTutorialPearls > 0 || bRoundWon || bRoundLost || bWasDead || bWasFinale);
    bPlayerDead = false;
    DeathElapsedSeconds = 0.f;
    bOvergrowthFinaleActive = false;
    BossRespawnTimer = 0.f;
    if (bPhotoMode && bPhotoSavedPreTime)
    {
        TimeOfDayPreset = PrePhotoTimeOfDayPreset;
        TimeOfDayPhase = PrePhotoTimeOfDayPhase;
        bPhotoSavedPreTime = false;
    }
    bPhotoMode = false;
    if (GetWorld())
        UGameplayStatics::SetGamePaused(GetWorld(), false);
    bShowKeybinds = false;
    RebindingActionIndex = INDEX_NONE;
    if (bHadRealDive)
    {
        BankAndBuildDiveReport(Player, bRoundWon || bWasFinale, bRoundLost || bWasDead);
        HubView = ENurseryHubView::DiveReport;
    }
    else
    {
        HubView = ENurseryHubView::Home;
    }
    SessionState = ENurserySessionState::Title;
    RestartRound(Player);
    if (Player)
        Player->ResetHubOrbit();
    ApplyCursorModeForSession();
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
    const bool bThai = IsThai();
    const FLinearColor Mint(0.47f, 0.95f, 0.83f, 0.95f);
    const FLinearColor Amber(1.f, 0.78f, 0.42f, 0.95f);

    if (Player->IsClownfish())
    {
        if (DiveMode == ENurseryDiveMode::Nursery && Player->GetStage() >= 2
            && (NestState == ENestState::Empty || (NestState == ENestState::Fry && Provisions > 0) || bNestUnderThreat))
        {
            OutLocation = ActiveNestLocation;
            OutLabel = bNestUnderThreat ? (bThai ? TEXT("ปกป้องรังไข่") : TEXT("DEFEND NEST"))
                : NestState == ENestState::Empty ? (bThai ? TEXT("ทำรัง [F]") : TEXT("NEST [F]"))
                : (bThai ? TEXT("ป้อนลูกปลา [F]") : TEXT("FEED FRY [F]"));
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
            OutLabel = bThai ? TEXT("แพลงก์ตอน") : TEXT("PLANKTON");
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
                OutLabel = bThai ? TEXT("ชิ้นเนื้อ [คลิกขวา]") : TEXT("FLESH [RMB]");
                OutColor = Amber;
                return true;
            }
        }
        if (ReefFish.IsValidIndex(FirstCatchIndex) && !ReefFish[FirstCatchIndex].bRemoved
            && ReefFish[FirstCatchIndex].Actor.IsValid() && ReefFish[FirstCatchIndex].Portions > 0)
        {
            OutLocation = ReefFish[FirstCatchIndex].Actor->GetActorLocation();
            OutLabel = bThai ? TEXT("ซากเหยื่อ [คลิกซ้าย]") : TEXT("CARCASS [LMB]");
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
                OutLabel = Fish.bDead
                    ? (bThai ? TEXT("กลืนเหยื่อ [คลิกขวา]") : TEXT("SWALLOW [RMB]"))
                    : (bThai ? TEXT("เหยื่อแรก") : TEXT("FIRST MEAL"));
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
    if (!Player || bRoundWon || bRoundLost)
        return;

    if (DiveMode == ENurseryDiveMode::Survival)
    {
        SurvivalElapsed += DeltaSeconds;
        if (SurvivalElapsed > BestSurvivalSeconds)
            BestSurvivalSeconds = SurvivalElapsed;
        return;
    }

    if (DiveMode != ENurseryDiveMode::Timed)
        return;

    if (Player->GetStage() >= 4)
    {
        bRoundWon = true;
        BestTimedScore = FMath::Max(BestTimedScore, GetTimedScore(Player));
        BankAndBuildDiveReport(Player, true, false);
        return;
    }

    TimedRemaining = FMath::Max(0.f, TimedRemaining - DeltaSeconds);
    if (TimedRemaining <= 0.f)
    {
        bRoundLost = true;
        BestTimedScore = FMath::Max(BestTimedScore, GetTimedScore(Player));
        BankAndBuildDiveReport(Player, false, true);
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
    ApplyMaterialToComponent(Bubbles, BubbleMaterialPath);

    const FVector2D Crevices[] = {{-1310.0, -810.0}, {-910.0, 535.0}, {1690.0, -1570.0}};
    for (const FVector2D& Crevice : Crevices)
        BubbleVentOrigins.Emplace(Crevice.X, Crevice.Y, Seabed(Crevice.X, Crevice.Y) + 27.0);

    BubbleVentTransforms.Init(FTransform::Identity, BubbleVentOrigins.Num() * BubblesPerVent);
    Bubbles->AddInstances(BubbleVentTransforms, false, false, false);
    BubbleVentMesh = Bubbles;
    AdvanceBubbleVents(0.f);
}

void ANurseryPreviewMode::BuildGodRays()
{
    UWorld* World = GetWorld();
    UStaticMesh* BeamMesh = LoadObject<UStaticMesh>(nullptr, SunbeamMeshPath);
    if (!World || !BeamMesh)
        return;

    // Graceful Subnautica-2 crepuscular sunbeams slicing down diagonally along the sun angle (Pitch -46, Yaw -32).
    const FVector2D BeamSites[] = {
        {-1150, -320}, {-620, -480}, {-280, 260}, {180, -680}, {640, 420},
        {-960, 620}, {1120, -240}, {1650, 740}, {-1480, -960}, {320, -1380},
        {1920, -880}, {-420, 1240}, {980, 1340}, {2450, 180}
    };
    FRandomStream Rng(808);
    for (int32 i = 0; i < UE_ARRAY_COUNT(BeamSites); ++i)
    {
        const double X = BeamSites[i].X;
        const double Y = BeamSites[i].Y;
        const float W = Rng.FRandRange(0.75f, 1.45f);
        const float H = Rng.FRandRange(0.95f, 1.35f);
        AStaticMeshActor* Beam = PlaceMesh(World, BeamMesh, FVector(X, Y, 92.0),
            FVector(W, W, H), FRotator(22.f, -32.f + Rng.FRandRange(-5.f, 5.f), Rng.FRandRange(-8.f, 8.f)), false);
        Beam->GetStaticMeshComponent()->SetCastShadow(false);
        ApplyMaterial(Beam, GodRayMaterialPath);
    }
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
            const double Size = FMath::Max(.001, (.020 + .007 * (Index % 4) + .009 * Phase) * Fade);
            BubbleVentTransforms[Index] = FTransform(FQuat::Identity, Position, FVector(Size, Size, Size * (1.10 + .14 * Phase)));
        }
    }
    Bubbles->BatchUpdateInstancesTransforms(0, BubbleVentTransforms, false, true, true);
}

void ANurseryPreviewMode::BuildMarineSnow()
{
    // Phase 5 (#175): 2,048 GPU Camera-Facing Soft Bokeh Plankton Sprite Cards (1 draw call, ZERO spheres, ZERO per-frame CPU loop!)
    AActor* SnowActor = GetWorld()->SpawnActor<AActor>();
    UInstancedStaticMeshComponent* ISM = NewObject<UInstancedStaticMeshComponent>(SnowActor);
    SnowActor->SetRootComponent(ISM);
    ISM->RegisterComponent();
    ISM->SetStaticMesh(FindMesh(PlanktonCardMeshPath, TEXT("/Engine/BasicShapes/Plane.Plane")));
    ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ISM->SetCastShadow(false);
    ISM->SetBoundsScale(16.0f);
    ApplyMaterialToComponent(ISM, MarineSnowMaterialPath);

    constexpr int32 PlanktonCount = 2048;
    FRandomStream Random(194);
    SnowOffsets.Reset(PlanktonCount);
    TArray<FTransform> CardTransforms;
    CardTransforms.Reserve(PlanktonCount);
    for (int32 Index = 0; Index < PlanktonCount; ++Index)
    {
        const FVector Offset(
            Random.FRandRange(-550.f, 550.f),
            Random.FRandRange(-550.f, 550.f),
            Random.FRandRange(-260.f, 260.f));
        SnowOffsets.Add(Offset);
        CardTransforms.Add(FTransform(FRotator::ZeroRotator, Offset, FVector::OneVector));
    }
    ISM->AddInstances(CardTransforms, false);
    MarineSnowMesh = ISM;
}

void ANurseryPreviewMode::AdvanceMarineSnow(float DeltaSeconds, const ANurserySwimmer* Player)
{
    UInstancedStaticMeshComponent* ISM = MarineSnowMesh.Get();
    if (!ISM || !Player || SnowOffsets.Num() == 0)
        return;

    // 1 single O(1) root move keeps frustum bounds centered on the player while GPU WPO wraps all 2,048 cards world-locked!
    if (AActor* OwnerActor = ISM->GetOwner())
    {
        OwnerActor->SetActorLocation(Player->GetActorLocation(), false);
    }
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
        const bool bShowNest = DiveMode == ENurseryDiveMode::Nursery && Player && Player->IsClownfish() && !bRoundWon;
        Nest->SetActorLocation(ActiveNestLocation);
        Nest->SetActorHiddenInGame(!bShowNest);
    }
}

FString ANurseryPreviewMode::GetObjectiveText(const ANurserySwimmer* Player) const
{
    if (!Player)
        return TEXT("");
    if (DiveMode == ENurseryDiveMode::FreeSwim)
        return IsThai() ? TEXT("ว่ายอิสระ: สำรวจ ล่าเหยื่อ และเติบโตอย่างอิสระทั่วแนวปะการัง") : TEXT("Free Swim: explore, feed, and grow freely across the reef.");
    if (DiveMode == ENurseryDiveMode::Survival)
    {
        if (bRoundLost)
        {
            const int32 Sec = FMath::FloorToInt(SurvivalElapsed);
            return IsThai()
                ? FString::Printf(TEXT("จบโหมดเอาตัวรอด! รอดได้ %02d:%02d  ·  กด [R] เริ่มใหม่"), Sec / 60, Sec % 60)
                : FString::Printf(TEXT("Survival ended! Survived %02d:%02d  ·  Press [R] to retry."), Sec / 60, Sec % 60);
        }
        return IsThai()
            ? TEXT("โหมดเอาตัวรอด (1 ชีวิต): ห้ามตาย! นักล่าจะดุร้ายขึ้นเรื่อยๆ ตามเวลา")
            : TEXT("Survival (1 Life): no respawn — stay alive as reef predators escalate!");
    }
    if (DiveMode == ENurseryDiveMode::Timed)
    {
        if (bRoundWon)
            return IsThai()
                ? FString::Printf(TEXT("พิชิตโหมดจับเวลาสำเร็จ! คะแนน %d / 100"), GetTimedScore(Player))
                : FString::Printf(TEXT("Timed Challenge won! Final score: %d / 100."), GetTimedScore(Player));
        if (bRoundLost)
            return IsThai()
                ? FString::Printf(TEXT("หมดเวลา! คะแนน %d / 100 · กด [R] เล่นใหม่"), GetTimedScore(Player))
                : FString::Printf(TEXT("Time up! Final score: %d / 100. Press [R] to retry."), GetTimedScore(Player));
        return IsThai()
            ? TEXT("โหมดจับเวลา: เติบโตให้ถึง Stage 4 ก่อนครบ 10 นาที!")
            : TEXT("Timed Challenge: reach Stage 4 before 10:00 expires!");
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
    const double LoadStartSec = FPlatformTime::Seconds();
    NurseryDiagnostics::InstallCrashHandler();
    LoadProgress();
    if (UGameUserSettings* GUS = GEngine ? GEngine->GetGameUserSettings() : nullptr)
    {
        GUS->SetOverallScalabilityLevel(GraphicsQuality);
        GUS->ApplyNonResolutionSettings();
    }
    UWorld* World = GetWorld();
    BuildSeabed(World);

    // Load high-detail sculpted Subnautica-2 Nanite reef kit (replacing lumpy low-poly placeholders!).
    UStaticMesh* Rock = FindMesh(TEXT("/Game/Imported/Reef/reef_boulder_craggy.reef_boulder_craggy"),
        TEXT("/Game/Imported/Reef/LimestoneBoulder.LimestoneBoulder"));
    UStaticMesh* Shelf = FindMesh(TEXT("/Game/Imported/Reef/reef_shelf_overhang.reef_shelf_overhang"),
        TEXT("/Game/Imported/Reef/LimestoneShelf.LimestoneShelf"));
    UStaticMesh* Arch = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Imported/Reef/reef_arch_karst.reef_arch_karst"));
    UStaticMesh* Coral = FindMesh(TEXT("/Game/Imported/Reef/coral_staghorn_lush.coral_staghorn_lush"),
        TEXT("/Game/Imported/Reef/Staghorn.Staghorn"));
    UStaticMesh* Plate = FindMesh(TEXT("/Game/Imported/Reef/coral_table_tiered.coral_table_tiered"),
        TEXT("/Game/Imported/Reef/PlateCoral.PlateCoral"));
    UStaticMesh* Brain = FindMesh(TEXT("/Game/Imported/Reef/coral_brain_ribbed.coral_brain_ribbed"),
        TEXT("/Game/Imported/Reef/PlateCoral.PlateCoral"));
    UStaticMesh* Sponge = FindMesh(TEXT("/Game/Imported/Reef/coral_tube_cluster.coral_tube_cluster"),
        TEXT("/Game/Imported/Reef/TubeSponges.TubeSponges"));
    UStaticMesh* Grass = FindMesh(TEXT("/Game/Imported/Reef/seagrass_tuft.seagrass_tuft"),
        TEXT("/Game/Imported/Reef/Seagrass.Seagrass"));
    UStaticMesh* Kelp = FindMesh(TEXT("/Game/Imported/Reef/kelp_frond_stalk.kelp_frond_stalk"),
        TEXT("/Game/Imported/Reef/Kelp.Kelp"));
    UStaticMesh* Pebbles = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Imported/Reef/pebble_cluster.pebble_cluster"));

    const TCHAR* CoralColors[] = {
        TEXT("/Game/Imported/Materials/M_NurseryCoralWarm.M_NurseryCoralWarm"),
        TEXT("/Game/Imported/Materials/M_NurseryCoralViolet.M_NurseryCoralViolet"),
        TEXT("/Game/Imported/Materials/M_NurseryCoralAqua.M_NurseryCoralAqua"),
        TEXT("/Game/Imported/Materials/M_NurseryCoralGold.M_NurseryCoralGold")
    };
    const TCHAR* Green = TEXT("/Game/Imported/Materials/M_NurseryKelp.M_NurseryKelp");
    const TCHAR* Limestone = TEXT("/Game/Imported/Materials/M_NurseryLimestone.M_NurseryLimestone");
    const FVector2D Formations[] = {
        {-1200,-700},{-900,700},{-300,-800},{0,800},{800,-1300},{900,1200},
        {1700,-1800},{1600,1800},{2500,-900},{2600,1000},{3400,100},
        {-1400,-2200},{-1100,2400},{500,-2700},{500,2700},{2300,-2600},
        {2300,2900},{-2700,-1600},{-2600,1600}
    };

    // Instanced seagrass meadows & rocky rubble/cobble skirts (1 draw call each — grounds rocks naturally into sand!).
    UInstancedStaticMeshComponent* MeadowISM = nullptr;
    if (Grass)
    {
        AActor* MeadowActor = World->SpawnActor<AActor>();
        MeadowISM = NewObject<UInstancedStaticMeshComponent>(MeadowActor);
        MeadowActor->SetRootComponent(MeadowISM);
        MeadowISM->RegisterComponent();
        MeadowISM->SetStaticMesh(Grass);
        MeadowISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        MeadowISM->SetCastShadow(false);
        ApplyMaterialToComponent(MeadowISM, Green);
    }
    UInstancedStaticMeshComponent* RubbleISM = nullptr;
    if (Pebbles)
    {
        AActor* RubbleActor = World->SpawnActor<AActor>();
        RubbleISM = NewObject<UInstancedStaticMeshComponent>(RubbleActor);
        RubbleActor->SetRootComponent(RubbleISM);
        RubbleISM->RegisterComponent();
        RubbleISM->SetStaticMesh(Pebbles);
        RubbleISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        ApplyMaterialToComponent(RubbleISM, Limestone);
    }

    TArray<FTransform> RubbleTransforms;
    RubbleTransforms.Reserve(UE_ARRAY_COUNT(Formations) * 5);
    TArray<FTransform> MeadowTransforms;
    MeadowTransforms.Reserve(UE_ARRAY_COUNT(Formations) * 9 + 220);

    FRandomStream Random(731);
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Formations); ++Index)
    {
        const FVector2D Centre = Formations[Index];
        const double Scale = Index < 4 ? 1.08 : 1.65;
        UStaticMesh* Base = Index % 2 ? Rock : Shelf;
        const FVector Crest(Centre.X, Centre.Y, Seabed(Centre.X, Centre.Y) - 24);
        ApplyMaterial(PlaceMesh(World, Base, Crest, ScaleToSize(Base, FVector(325, 285, 205) * Scale),
            FRotator(0, Random.FRandRange(0, 360), 0)), Limestone);

        // Crown each formation's upper terrace with lush overlapping table coral or brain coral!
        const FVector CrownSite(Centre.X + Random.FRandRange(-45, 45), Centre.Y + Random.FRandRange(-45, 45), Seabed(Centre.X, Centre.Y) + 125 * Scale);
        CoralCoverSites.Add(CrownSite + FVector(0.0, 0.0, 58.0));
        UStaticMesh* CrownCoral = (Index % 2 == 0) ? Plate : Brain;
        ApplyMaterial(PlaceMesh(World, CrownCoral,
            CrownSite,
            ScaleToSize(CrownCoral, FVector(135, 135, 92) * FMath::Sqrt(Scale)),
            FRotator(Random.FRandRange(-6, 6), Random.FRandRange(0, 360), Random.FRandRange(-6, 6)), false),
            CoralColors[Index % 4]);

        for (int32 Patch = 0; Patch < 14; ++Patch)
        {
            const double Angle = (Patch + Random.FRandRange(-.32f, .32f)) * UE_TWO_PI / 14;
            const double Distance = Random.FRandRange(125, 365) * Scale;
            const double X = Centre.X + FMath::Cos(Angle) * Distance;
            const double Y = Centre.Y + FMath::Sin(Angle) * Distance;
            const FVector Soil(X, Y, Seabed(X, Y) - 12);
            UStaticMesh* Types[] = {Rock, Shelf, Coral, Plate, Brain, Sponge, Grass};
            const int32 Type = (Patch + 2 * Index) % UE_ARRAY_COUNT(Types);
            UStaticMesh* Mesh = Types[Type];
            const double Size = Random.FRandRange(64, 158) * FMath::Sqrt(Scale);
            ApplyMaterial(PlaceMesh(World, Mesh, Soil, ScaleToSize(Mesh, FVector(Size, Size, Size * (Type == 6 ? .72 : 1.05))),
                FRotator(Random.FRandRange(-5, 5), Random.FRandRange(0, 360), Random.FRandRange(-5, 5)), Type < 2),
                Type < 2 ? Limestone : Type == 6 ? Green : CoralColors[(Index + Patch) % 4]);
        }

        // Ground-blending pebble/rubble skirts + waving seagrass clumps hugging the formation perimeter!
        if (RubbleISM)
        {
            for (int32 R = 0; R < 5; ++R)
            {
                const double Ang = Random.FRandRange(0.f, UE_TWO_PI);
                const double Dist = Random.FRandRange(145.f, 340.f) * Scale;
                const double RX = Centre.X + FMath::Cos(Ang) * Dist;
                const double RY = Centre.Y + FMath::Sin(Ang) * Dist;
                const float RS = Random.FRandRange(0.95f, 1.85f);
                RubbleTransforms.Emplace(FRotator(0.f, Random.FRandRange(0.f, 360.f), 0.f),
                    FVector(RX, RY, Seabed(RX, RY) - 8.0), FVector(RS, RS, RS * 0.72f));
            }
        }
        if (MeadowISM)
        {
            for (int32 G = 0; G < 9; ++G)
            {
                const double Ang = Random.FRandRange(0.f, UE_TWO_PI);
                const double Dist = Random.FRandRange(180.f, 490.f) * Scale;
                const double GX = Centre.X + FMath::Cos(Ang) * Dist;
                const double GY = Centre.Y + FMath::Sin(Ang) * Dist;
                const float GS = Random.FRandRange(0.85f, 1.65f);
                MeadowTransforms.Emplace(FRotator(0.f, Random.FRandRange(0.f, 360.f), 0.f),
                    FVector(GX, GY, Seabed(GX, GY) - 6.0), FVector(GS, GS, GS * Random.FRandRange(0.8f, 1.35f)));
            }
        }

        if (Index % 2 == 0)
        {
            const FVector2D Site = Centre + FVector2D(140, 150);
            ApplyMaterial(PlaceMesh(World, Kelp, FVector(Site.X, Site.Y, Seabed(Site.X, Site.Y) - 8),
                ScaleToSize(Kelp, FVector(155, 145, 290) * Scale), FRotator(0, Index * 19, 0), false), Green);
        }
    }

    // Lush open-lagoon seagrass meadow bands & scattered coral rubble so the sandy seabed never looks sterile!
    if (RubbleISM && RubbleTransforms.Num() > 0)
    {
        RubbleISM->AddInstances(RubbleTransforms, false);
    }
    if (MeadowISM)
    {
        for (int32 M = 0; M < 220; ++M)
        {
            const double MX = Random.FRandRange(-2500.f, 2900.f);
            const double MY = Random.FRandRange(-2300.f, 2300.f);
            const float MS = Random.FRandRange(0.95f, 1.95f);
            MeadowTransforms.Emplace(FRotator(0.f, Random.FRandRange(0.f, 360.f), 0.f),
                FVector(MX, MY, Seabed(MX, MY) - 6.0), FVector(MS, MS, MS * Random.FRandRange(0.85f, 1.40f)));
        }
        MeadowISM->AddInstances(MeadowTransforms, false);
    }

    // #141 Living Animated Sea Anemones (Heteractis magnifica) adorning Clownfish shelter, reefs & Karst Arches!
    SpawnedAnemoneCount = 0;
    if (UStaticMesh* AnemoneMesh = LoadObject<UStaticMesh>(nullptr, AnemoneMeshPath))
    {
        const FVector2D AnemoneSites[] = {
            {-1165.0,  -45.0}, {-1235.0,   55.0}, {-1040.0,  -75.0}, {-1360.0, -460.0}, // Clownfish shelter & nests
            { -820.0, -355.0}, { -520.0,  220.0}, { -260.0,  110.0}, {  -90.0,  270.0}, // Sunlit lagoon & Hub/Arch focal garden
            {  760.0, -380.0}, {  860.0, 1140.0}, { -860.0,  640.0}, { -280.0, -730.0}, // Inner coral terraces
            { 1140.0, -290.0}, {  590.0,  860.0}, { 1640.0, -1680.0}, { 1540.0, 1680.0} // Outer drop-off reefs
        };
        for (int32 i = 0; i < UE_ARRAY_COUNT(AnemoneSites); ++i)
        {
            const FVector2D& S = AnemoneSites[i];
            const float Scale = Random.FRandRange(0.75f, 1.35f);
            ApplyMaterial(PlaceMesh(World, AnemoneMesh, FVector(S.X, S.Y, Seabed(S.X, S.Y) - 6.0),
                FVector(Scale), FRotator(Random.FRandRange(-6.f, 6.f), Random.FRandRange(0.f, 360.f), Random.FRandRange(-6.f, 6.f)), false),
                AnemoneMaterialPath);
            ++SpawnedAnemoneCount;
        }
    }

    // Dramatic Sculpted Hollow Karst Limestone Swim-Through Reef Arches (450cm wide x 360cm tall open cave arches!).
    if (Arch)
    {
        const struct { double X; double Y; float Yaw; float Scale; } Arches[] = {
            {-180.0, 190.0, 28.f, 1.28f},
            {1180.0, -340.0, -42.f, 1.42f},
            {620.0, 920.0, 74.f, 1.35f},
            {-1680.0, -280.0, -18.f, 1.30f},
        };
        for (int32 ai = 0; ai < UE_ARRAY_COUNT(Arches); ++ai)
        {
            const auto& A = Arches[ai];
            const double AZ = Seabed(A.X, A.Y) - 18.0;
            AStaticMeshActor* ArchActor = PlaceMesh(World, Arch, FVector(A.X, A.Y, AZ),
                FVector(A.Scale), FRotator(0.f, A.Yaw, 0.f), true);
            ApplyMaterial(ArchActor, Limestone);
            if (ai == 0)
            {
                // Center of open cave passage is at local (0, 0, +135*Scale); passage runs along local Y axis!
                FirstArchCenter = FVector(A.X, A.Y, AZ + 135.0 * A.Scale);
                FirstArchThroughDir = FRotator(0.f, A.Yaw, 0.f).RotateVector(FVector::RightVector).GetSafeNormal();
            }
            ApplyMaterial(PlaceMesh(World, Coral, FVector(A.X, A.Y, AZ + 330.0 * A.Scale),
                ScaleToSize(Coral, FVector(115, 115, 125)), FRotator(0.f, A.Yaw + 45.f, 0.f), false),
                CoralColors[FMath::Abs(static_cast<int32>(A.X)) % 4]);
        }
    }

    // Delicate glowing bioluminescent reef spores clustered softly around coral formations (NO giant plastic balls!).
    {
        AActor* GlowActor = World->SpawnActor<AActor>();
        UInstancedStaticMeshComponent* GlowISM = NewObject<UInstancedStaticMeshComponent>(GlowActor);
        GlowActor->SetRootComponent(GlowISM);
        GlowISM->RegisterComponent();
        GlowISM->SetStaticMesh(FindMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere")));
        GlowISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        GlowISM->SetCastShadow(false);
        ApplyMaterialToComponent(GlowISM, PlanktonMaterialPath);
        FRandomStream GlowRand(483);
        TArray<FTransform> GlowTransforms;
        GlowTransforms.Reserve(UE_ARRAY_COUNT(Formations) * 10);
        for (int32 Group = 0; Group < UE_ARRAY_COUNT(Formations); ++Group)
        {
            for (int32 Mote = 0; Mote < 10; ++Mote)
            {
                const float Angle = GlowRand.FRandRange(0.f, UE_TWO_PI);
                const float Offset = GlowRand.FRandRange(85.f, 380.f);
                const double X = Formations[Group].X + FMath::Cos(Angle) * Offset;
                const double Y = Formations[Group].Y + FMath::Sin(Angle) * Offset;
                const double Z = Seabed(X, Y) + GlowRand.FRandRange(45.f, 195.f);
                const float Size = GlowRand.FRandRange(0.012f, 0.025f);
                GlowTransforms.Emplace(FRotator::ZeroRotator, FVector(X, Y, Z), FVector(Size));
            }
        }
        GlowISM->AddInstances(GlowTransforms, false);
    }

    const FVector2D Cliffs[] = {
        {-120,-960},{310,-1220},{420,940},{850,1380},
        {1710,-1640},{2460,960},{3240,200}
    };
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Cliffs); ++Index)
    {
        const FVector2D Site = Cliffs[Index];
        const double Height = 420 + Index * 56;
        const double Bed = Seabed(Site.X, Site.Y);
        ApplyMaterial(PlaceMesh(World, Rock, FVector(Site.X, Site.Y, Bed - 42),
            ScaleToSize(Rock, FVector(490, 440, Height)), FRotator(0, Index * 71, 0)), Limestone);
        ApplyMaterial(PlaceMesh(World, Shelf, FVector(Site.X - 43, Site.Y + 25, Bed + Height * .45),
            ScaleToSize(Shelf, FVector(430, 310, 125)), FRotator(0, Index * 33, 0)), Limestone);
        ApplyMaterial(PlaceMesh(World, Plate, FVector(Site.X - 65, Site.Y + 55, Bed + Height * .62),
            ScaleToSize(Plate, FVector(165, 165, 95)), FRotator(0, Index * 49, 0), false), CoralColors[Index % 4]);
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
    AStaticMeshActor* NestMarker = PlaceMesh(World, FindMesh(PlanktonMeshPath, TEXT("/Engine/BasicShapes/Sphere.Sphere")),
        ActiveNestLocation, FVector(0.85f), FRotator::ZeroRotator, false);
    NestMarker->GetStaticMeshComponent()->SetCastShadow(false);
    ApplyMaterial(NestMarker, PlanktonMaterialPath);
    NestMarker->SetActorHiddenInGame(true);
    NestBeacon = NestMarker;

    EnvMpc = LoadObject<UMaterialParameterCollection>(nullptr, EnvMpcPath);
    PopulateCreatures();
    BuildMarineSnow();
    BuildBubbleVents();
    BuildGodRays();
    BuildOuterBayReefRings();
    BuildMassBoidsSchools();
    BuildShelterSwimThrough();
    BuildWhaleShark();
    BuildMapLandmarkProps();
    BuildAboveWaterVista();
    BuildMassSeabirds();
    BuildTitleCoralDiorama();

    // Phase 3 (#165): 550m Concentric Radial Dual-Sided Gerstner Ocean Surface Grid (24k tris, dense 55m core -> 550m horizon!)
    UStaticMesh* OceanMesh = LoadObject<UStaticMesh>(nullptr, OceanSurfaceMeshPath);
    AStaticMeshActor* Water = OceanMesh
        ? PlaceMesh(World, OceanMesh, FVector(0, 0, NurseryOcean::WaterSurfaceBaseZ), FVector(1, 1, 1), FRotator::ZeroRotator, false)
        : PlaceMesh(World, FindMesh(TEXT("/Engine/BasicShapes/Plane.Plane")),
            FVector(0, 0, NurseryOcean::WaterSurfaceBaseZ), FVector(620, 620, 1), FRotator(180, 0, 0), false);
    Water->GetStaticMeshComponent()->SetCastShadow(false);
    ApplyMaterial(Water, WaterPath);

    if (ASkyAtmosphere* SkyAtmoActor = World->SpawnActor<ASkyAtmosphere>())
    {
        SkyAtmosphereComp = SkyAtmoActor->GetComponent();
        if (USkyAtmosphereComponent* SkyAtmo = SkyAtmosphereComp.Get())
        {
            SkyAtmo->SetSkyLuminanceFactor(FLinearColor(0.95f, 1.12f, 1.38f));
            SkyAtmo->SetMieScatteringScale(0.0028f);
        }
    }
    // Phase 3 (#166): 4-Biome Procedural Volumetric Clouds (1.4-2.8km puffy horizontal cumulus banks visible behind karst peaks!)
    if (AVolumetricCloud* CloudActor = World->SpawnActor<AVolumetricCloud>())
    {
        if (UVolumetricCloudComponent* CloudComp = CloudActor->FindComponentByClass<UVolumetricCloudComponent>())
        {
            CloudComp->SetLayerBottomAltitude(1.4f);
            CloudComp->SetLayerHeight(1.4f);
            CloudComp->SetTracingStartMaxDistance(120.f);
            CloudComp->SetTracingMaxDistance(90.f);
            CloudComp->SetStopTracingTransmittanceThreshold(0.02f);
            CloudComp->SetGroundAlbedo(FColor(14, 96, 134));
            if (UMaterialInterface* CloudMat = LoadMaterialCached(VolumetricCloudMatPath))
                CloudComp->SetMaterial(CloudMat);
            CloudComp->SetVisibility(GraphicsQuality >= 1);
            CloudComp->SetViewSampleCountScale(GraphicsQuality >= 2 ? 0.56f : 0.38f);
            CloudComp->SetShadowViewSampleCountScale(GraphicsQuality >= 2 ? 0.40f : 0.26f);
            VolumetricCloudComp = CloudComp;
        }
    }

    ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(-46, -32, 0));
    auto* SunLight = CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
    SunLight->SetMobility(EComponentMobility::Movable);
    SunLight->SetIntensity(12.2f);
    SunLight->SetLightColor(FLinearColor(1.f, .95f, .84f));
    SunLight->SetAtmosphereSunLight(true);
    SunLight->SetCastVolumetricShadow(true);
    SunLight->SetVolumetricScatteringIntensity(4.6f);
    SunLight->SetEnableLightShaftOcclusion(true);
    SunLight->SetEnableLightShaftBloom(true);
    SunLight->SetOcclusionMaskDarkness(.22f);
    SunLight->SetOcclusionDepthRange(1800.f);
    SunLight->SetBloomScale(.34f);
    SunLight->SetBloomThreshold(1.2f);
    SunLight->SetBloomMaxBrightness(5.5f);
    SunLight->SetBloomTint(FColor(186, 238, 248));
    // Phase 3 (#167): Real Shadowed RGB Chromatic Caustics Light Function (vanishes cleanly in caves/arches & above water!)
    if (UMaterialInterface* CaustLF = LoadObject<UMaterialInterface>(nullptr, CausticsLightFuncPath))
    {
        SunLight->SetLightFunctionMaterial(CaustLF);
        SunLight->SetLightFunctionScale(FVector(2400.f, 2400.f, 2400.f));
        SunLight->SetLightFunctionFadeDistance(24000.f);
    }
    SunLightComp = SunLight;

    ASkyLight* Sky = World->SpawnActor<ASkyLight>();
    USkyLightComponent* SkyComp = Sky->GetLightComponent();
    SkyComp->SetMobility(EComponentMobility::Movable);
    SkyComp->bRealTimeCapture = true;
    SkyComp->SetIntensity(1.65f);
    SkyComp->SetLightColor(FLinearColor(.42f, .88f, .96f));
    SkyComp->bLowerHemisphereIsBlack = false;
    SkyComp->LowerHemisphereColor = FLinearColor(.06f, .30f, .40f);
    SkyComp->RecaptureSky();
    SkyLightComp = SkyComp;

    AExponentialHeightFog* FogActor = World->SpawnActor<AExponentialHeightFog>(FVector(0, 0, 100), FRotator::ZeroRotator);
    UExponentialHeightFogComponent* Fog = FogActor->GetComponent();
    Fog->SetFogDensity(.034f);
    Fog->SetStartDistance(260.f);
    Fog->SetFogHeightFalloff(.055f);
    Fog->SetFogInscatteringColor(FLinearColor(.032f, .215f, .275f));
    Fog->SetVolumetricFog(true);
    Fog->SetVolumetricFogAlbedo(FLinearColor(.26f, .70f, .78f).ToFColor(true));
    Fog->SetVolumetricFogScatteringDistribution(.74f);
    Fog->SetVolumetricFogExtinctionScale(1.15f);
    Fog->SetVolumetricFogDistance(7800.f);
    FogComp = Fog;

    ApplyCursorModeForSession();

    WorldLoadMs = static_cast<float>((FPlatformTime::Seconds() - LoadStartSec) * 1000.0);
    UE_LOG(LogTemp, Log, TEXT("[NurseryDiagnostics] World BeginPlay load completed in %.2f ms"), WorldLoadMs);
    NurseryDiagnostics::UpdateCrashSessionSnapshot(BuildDiagnosticSessionContext(nullptr));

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
    ActiveBossIndex = INDEX_NONE;
    bPlayerThreatened = false;
    HeldFishIndex = INDEX_NONE;
    HoldClampTimer = 0.f;
    BroodFed = 0;
    Provisions = 0;
    ForageIndex = 0;
    DenHoldTime = 0.f;
    TimedRemaining = NurseryRules::TimedRoundDurationSeconds;
    SurvivalElapsed = 0.f;
    ActiveOceanEvent = EOceanEventKind::None;
    OceanEventBannerTime = 0.f;
    OceanEventTimer = (DiveMode == ENurseryDiveMode::FreeSwim) ? 85.f : 115.f;
    BossRespawnTimer = 0.f;
    ActiveBossTier = FMath::Max(1, ActiveBossTier);
    if (GetWorld())
        UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);
    HitStopRemaining = 0.f;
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
    const int32 LagoonSharkIdx = SpawnFish(ENurserySpecies::ReefShark, FVector(2720.0, -280.0, -490.0), FVector(2720.0, -280.0, -490.0), 104, 1.8f);

    // Biome-Specific Wildlife & Named Apex Bounties (#146 & #147)!
    if (ActiveMap == ENurseryMap::AndamanLagoon)
    {
        // Promote Andaman Lagoon's Elder Reef Shark to Named Apex Boss: OLD SCAR!
        ActiveBossIndex = LagoonSharkIdx;
        SpawnBiomeApexBoss();
    }
    else if (ActiveMap == ENurseryMap::AbyssalDropOff)
    {
        SpawnFish(ENurserySpecies::ReefShark, FVector(920.0, 1420.0, -420.0), FVector(920.0, 1420.0, -420.0), 105, 4.1f);
        SpawnFish(ENurserySpecies::Barracuda, FVector(-120.0, -1280.0, -360.0), FVector(-120.0, -1280.0, -360.0), 106, 2.2f);
        SpawnFish(ENurserySpecies::Barracuda, FVector(1150.0, -1100.0, -390.0), FVector(1150.0, -1100.0, -390.0), 107, 5.0f);
        ActiveBossIndex = SpawnFish(ENurserySpecies::Moray, FVector(650.0, 1180.0, Seabed(650.0, 1180.0) + 170.0),
            FVector(650.0, 1180.0, Seabed(650.0, 1180.0) + 170.0), 108, 3.7f);
        SpawnBiomeApexBoss();
    }
    else if (ActiveMap == ENurseryMap::SunkenShipwreck)
    {
        // Map 3 (Sunken Shipwreck): Wreck Morays, Hull Shadow Shark, & Named Apex Boss IRONJAW!
        SpawnFish(ENurserySpecies::Moray, FVector(280.0, -340.0, Seabed(280.0, -340.0) + 125.0),
            FVector(280.0, -340.0, Seabed(280.0, -340.0) + 125.0), 109, 1.2f);
        SpawnFish(ENurserySpecies::Moray, FVector(960.0, 420.0, Seabed(960.0, 420.0) + 130.0),
            FVector(960.0, 420.0, Seabed(960.0, 420.0) + 130.0), 110, 4.4f);
        ActiveBossIndex = SpawnFish(ENurserySpecies::Barracuda, FVector(620.0, -140.0, -390.0),
            FVector(620.0, -140.0, -390.0), 111, 2.6f);
        SpawnBiomeApexBoss();
        // Extra glowing zooplankton drifting inside the dark sunken cargo hold!
        SpawnMorsel(FVector(420.0, -40.0, Seabed(420.0, -40.0) + 165.0), EFoodKind::Plankton);
        SpawnMorsel(FVector(680.0, 65.0, Seabed(680.0, 65.0) + 190.0), EFoodKind::Plankton);
        SpawnMorsel(FVector(220.0, 90.0, Seabed(220.0, 90.0) + 150.0), EFoodKind::Plankton);
    }
    else if (ActiveMap == ENurseryMap::MangroveNursery)
    {
        // Map 4 (Mangrove Nursery): Abundant Juvenile Chromis nursery swarms + Named Apex Boss MANGROVE KING!
        for (int32 Juv = 0; Juv < 14; ++Juv)
        {
            const float Ang = Juv * (UE_TWO_PI / 14.f);
            const FVector JPos(
                -180.0 + FMath::Cos(Ang) * (320.0 + (Juv % 3) * 185.0),
                120.0 + FMath::Sin(Ang) * (310.0 + (Juv % 3) * 170.0),
                -285.0 - (Juv % 4) * 38.0);
            SpawnFish(ENurserySpecies::JuvenileChromis, JPos, JPos, 112 + (Juv % 3), Juv * 0.45f);
        }
        SpawnFish(ENurserySpecies::Barracuda, FVector(1120.0, -680.0, -310.0), FVector(1120.0, -680.0, -310.0), 115, 1.9f);
        ActiveBossIndex = SpawnFish(ENurserySpecies::RivalPredator, FVector(880.0, 420.0, -365.0),
            FVector(880.0, 420.0, -365.0), 116, 0.8f);
        SpawnBiomeApexBoss();
        // Rich plankton nursery blooms between mangrove roots!
        for (int32 P = 0; P < 4; ++P)
            DropPlanktonForage();
    }

    // Initial zooplankton patches near clownfish shelter (matches Unity ResetDive).
    SpawnMorsel(FVector(-1065.0, -25.0, -380.0), EFoodKind::Plankton);
    for (int32 Forage = 0; Forage < 5; ++Forage)
        DropPlanktonForage();

    UpdateBeacons(nullptr);
}

void ANurseryPreviewMode::SpawnBiomeApexBoss()
{
    if (!ReefFish.IsValidIndex(ActiveBossIndex))
        return;
    FReefFish& Boss = ReefFish[ActiveBossIndex];
    const EApexBossId Id = NurseryRules::BossForMap(ActiveMap);
    Boss.bApexBoss = true;
    Boss.BossId = Id;
    Boss.bBossEnraged = false;
    Boss.BossComboLeft = 0;

    int32 BossHP = 520;
    float ScaleMult = 1.36f;
    const TCHAR* BossMat = BossOldScarMatPath;
    if (Id == EApexBossId::Phantom)
    {
        BossHP = 480;
        ScaleMult = 1.44f;
        BossMat = BossPhantomMatPath;
    }
    else if (Id == EApexBossId::Ironjaw)
    {
        BossHP = 440;
        ScaleMult = 1.48f;
        BossMat = BossIronjawMatPath;
    }
    else if (Id == EApexBossId::MangroveKing)
    {
        BossHP = 460;
        ScaleMult = 1.42f;
        BossMat = BossMangroveKingMatPath;
    }

    // #181 Living Ocean Boss Tier scaling (Tier 1 = baseline; Tier 2+ boosts HP & imposing silhouette!)
    const int32 TierStep = FMath::Max(0, ActiveBossTier - 1);
    if (TierStep > 0)
    {
        const float TierHpMult = 1.0f + 0.35f * static_cast<float>(TierStep);
        BossHP = FMath::RoundToInt(static_cast<float>(BossHP) * TierHpMult);
        ScaleMult += FMath::Min(0.45f, 0.08f * static_cast<float>(TierStep));
    }

    Boss.MaxHealth = BossHP;
    Boss.Health = BossHP;
    Boss.Portions = 10;
    Boss.BaseScale *= ScaleMult;
    if (AStaticMeshActor* Actor = Boss.Actor.Get())
    {
        Actor->SetActorScale3D(FVector(Boss.BaseScale));
        // Apply unique bespoke boss PBR shader to skin slot (slot 0) while preserving gleaming teeth & eyes!
        if (UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, BossMat))
        {
            UStaticMeshComponent* MeshComp = Actor->GetStaticMeshComponent();
            MeshComp->SetMaterial(0, Mat);
            if (Id == EApexBossId::MangroveKing)
            {
                const int32 NumM = MeshComp->GetNumMaterials();
                for (int32 Slot = 0; Slot < NumM; ++Slot)
                    MeshComp->SetMaterial(Slot, Mat);
            }
            MeshComp->SetScalarParameterValueOnMaterials(TEXT("BossEnraged"), 0.0f);
        }
    }
}

void ANurseryPreviewMode::RespawnBiomeApexBoss(const ANurserySwimmer* Player)
{
    if (ReefFish.IsValidIndex(ActiveBossIndex) && ReefFish[ActiveBossIndex].bDead && !ReefFish[ActiveBossIndex].bRemoved)
        RemoveFish(ActiveBossIndex);

    ENurserySpecies BossSpec = ENurserySpecies::ReefShark;
    FVector SpawnLoc(2720.0, -280.0, -490.0);
    if (ActiveMap == ENurseryMap::AbyssalDropOff)
    {
        BossSpec = ENurserySpecies::Moray;
        SpawnLoc = FVector(650.0, 1180.0, Seabed(650.0, 1180.0) + 170.0);
    }
    else if (ActiveMap == ENurseryMap::SunkenShipwreck)
    {
        BossSpec = ENurserySpecies::Barracuda;
        SpawnLoc = FVector(620.0, -140.0, -390.0);
    }
    else if (ActiveMap == ENurseryMap::MangroveNursery)
    {
        BossSpec = ENurserySpecies::RivalPredator;
        SpawnLoc = FVector(880.0, 420.0, -365.0);
    }

    // Keep respawn clear of player's immediate position so the boss enters dramatically from the deep!
    if (Player && FVector::DistSquared(SpawnLoc, Player->GetActorLocation()) < FMath::Square(900.0))
    {
        const FVector Away = (SpawnLoc - Player->GetActorLocation()).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
        SpawnLoc = Player->GetActorLocation() + Away * 1150.0;
        SpawnLoc.Z = FMath::Clamp(SpawnLoc.Z, Seabed(SpawnLoc.X, SpawnLoc.Y) + 140.0, -140.0);
    }

    ActiveBossIndex = SpawnFish(BossSpec, SpawnLoc, SpawnLoc, 120 + ActiveBossTier, 0.9f);
    SpawnBiomeApexBoss();

    const EApexBossId BossId = NurseryRules::BossForMap(ActiveMap);
    const bool bThai = IsThai();
    const FString BNameEn = GetBossName(BossId, false);
    const FString BNameTh = GetBossName(BossId, true);
    BossBannerText = bThai
        ? FString::Printf(TEXT("บอสระดับ Tier %d: %s กลับคืนสู่อ่าว!"), ActiveBossTier, *BNameTh)
        : FString::Printf(TEXT("TIER %d APEX BOSS RETURNS: %s!"), ActiveBossTier, *BNameEn);
    BossBannerTime = 5.0f;
    if (Player)
    {
        PushDirectionalSubtitle(
            FString::Printf(TEXT("Tier %d Apex Boss %s has entered the waters!"), ActiveBossTier, *BNameEn),
            FString::Printf(TEXT("บอสระดับ Tier %d %s ปรากฏตัวในน่านน้ำ!"), ActiveBossTier, *BNameTh),
            SpawnLoc, Player, FLinearColor(1.0f, 0.64f, 0.28f, 1.f));
        const FVector RightVec = FVector::CrossProduct(FVector::UpVector, Player->GetAimDirection()).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector);
        NurseryAudio::PlaySpatialBossRoar(GetWorld(), SpawnLoc, Player->GetActorLocation(), RightVec, false);
    }
}

void ANurseryPreviewMode::RestartRound(ANurserySwimmer* Player)
{
    bPlayerDead = false;
    DeathElapsedSeconds = 0.f;
    DeathKillerEn.Reset();
    DeathKillerTh.Reset();
    bOvergrowthFinaleActive = false;
    BossRespawnTimer = 0.f;
    ActiveBossTier = FMath::Max(1, 1 + ApexPrestigeLevel);
    if (GetWorld())
        UGameplayStatics::SetGamePaused(GetWorld(), false);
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

    ConflictNoticeTime = FMath::Max(0.f, ConflictNoticeTime - DeltaSeconds);
    ContractToastTime = FMath::Max(0.f, ContractToastTime - DeltaSeconds);
    DiscoveryBannerTime = FMath::Max(0.f, DiscoveryBannerTime - DeltaSeconds);
    BossBannerTime = FMath::Max(0.f, BossBannerTime - DeltaSeconds);
    AchievementToastTime = FMath::Max(0.f, AchievementToastTime - DeltaSeconds);
    BugReportToastTime = FMath::Max(0.f, BugReportToastTime - DeltaSeconds);
    TutorialDoneBannerTime = FMath::Max(0.f, TutorialDoneBannerTime - DeltaSeconds);
    for (int32 i = ActiveSubtitles.Num() - 1; i >= 0; --i)
    {
        ActiveSubtitles[i].TimeRemaining -= DeltaSeconds;
        if (ActiveSubtitles[i].TimeRemaining <= 0.f)
            ActiveSubtitles.RemoveAt(i);
    }
    PhotoFlashAlpha = FMath::Max(0.f, PhotoFlashAlpha - DeltaSeconds * 3.2f);
    PhotoSavedToastTime = FMath::Max(0.f, PhotoSavedToastTime - DeltaSeconds);
    if (HitStopRemaining > 0.f && GetWorld())
    {
        HitStopRemaining -= static_cast<float>(FApp::GetDeltaTime());
        if (HitStopRemaining <= 0.f)
        {
            HitStopRemaining = 0.f;
            UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);
        }
    }
    if (SessionState == ENurserySessionState::Paused || bPhotoMode)
    {
        if (FParse::Param(FCommandLine::Get(), TEXT("NurseryCapturePause"))
            || FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureStudioPhoto")))
        {
            if (CaptureFrameCount == 75)
            {
                const ANurserySwimmer* PausedPlayer = nullptr;
                if (const APlayerController* PCPerf = GetWorld()->GetFirstPlayerController())
                    PausedPlayer = Cast<ANurserySwimmer>(PCPerf->GetPawn());
                LogCapturePerfTelemetry(PausedPlayer);
                TriggerCaptureHighResShot();
            }
            else if (CaptureFrameCount >= 95)
            {
                FPlatformMisc::RequestExitWithStatus(false, 0);
                return;
            }
            ++CaptureFrameCount;
        }
        return;
    }

    const float Dt = FMath::Min(.05f, DeltaSeconds);
    SchoolAlarmTime = FMath::Max(0.f, SchoolAlarmTime - Dt);
    BloodScentTime = FMath::Max(0.f, BloodScentTime - Dt);

    ANurserySwimmer* Player = nullptr;
    if (const APlayerController* Controller = GetWorld()->GetFirstPlayerController())
        Player = Cast<ANurserySwimmer>(Controller->GetPawn());

    UpdateUnderwaterAtmosphere(Player);
    AdvanceBubbleVents(Dt);
    AdvanceWhaleShark(Dt);
    AdvanceMassBoidsSchools(Dt, Player);
    // Throttle high-altitude seabirds when camera is deeply underwater (invisible beneath ocean surface); full rate near/above surface!
    const bool bDeepUnderwater = Player && Player->GetCameraAboveWaterAlpha() < 0.01f && Player->GetActorLocation().Z < -120.0;
    ++SeabirdsTickFrame;
    if (!bDeepUnderwater)
    {
        AdvanceMassSeabirds(Dt + SeabirdsAccumDt);
        SeabirdsAccumDt = 0.f;
    }
    else
    {
        SeabirdsAccumDt += Dt;
        if ((SeabirdsTickFrame & 3u) == 0u)
        {
            AdvanceMassSeabirds(SeabirdsAccumDt);
            SeabirdsAccumDt = 0.f;
        }
    }
    CrashSnapshotRefreshTimer += Dt;
    if (CrashSnapshotRefreshTimer >= 2.5f)
    {
        CrashSnapshotRefreshTimer = 0.f;
        NurseryDiagnostics::UpdateCrashSessionSnapshot(BuildDiagnosticSessionContext(Player));
    }
    if (SessionState == ENurserySessionState::Title && Player)
    {
        // Keep Title Sanctuary shallow-DOF lens clear of photobombing close-up ambient fish!
        const FVector CamEye = Player->GetLastCameraEyeLocation();
        for (FReefFish& Ambient : ReefFish)
        {
            if (Ambient.bRemoved || !Ambient.Actor.IsValid())
                continue;
            const FVector Pos = Ambient.Actor->GetActorLocation();
            const FVector Delta = Pos - CamEye;
            if (Delta.SizeSquared() < FMath::Square(260.0))
            {
                const FVector Away = Delta.GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector);
                Ambient.Actor->SetActorLocation(CamEye + Away * 285.0);
            }
        }
    }

    if (FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureHub"))
        || FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureLoadout"))
        || FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureCodex"))
        || FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureEvolution"))
        || FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureMutation"))
        || FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureTrophies"))
        || FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureAccess"))
        || FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureReport")))
    {
        if (CaptureFrameCount == 0)
        {
            if (FParse::Param(FCommandLine::Get(), TEXT("NurseryThai")))
                Language = ENurseryLanguage::Thai;
            else if (FParse::Param(FCommandLine::Get(), TEXT("NurseryEnglish")))
                Language = ENurseryLanguage::English;
            if (FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureHub")) && Player)
            {
                SetTimeOfDayPreset(ETimeOfDayPreset::SunlitDay);
                if (ActiveMap != ENurseryMap::AndamanLagoon)
                    SetActiveMap(Player, ENurseryMap::AndamanLagoon);
                SessionState = ENurserySessionState::Title;
            }
            if (FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureLoadout")))
                HubView = ENurseryHubView::Loadout;
            else if (FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureCodex")))
            {
                DiscoveredSpeciesMask = 0x1Fu;
                CodexIndex = 0;
                HubView = ENurseryHubView::Codex;
            }
            else if (FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureTrophies")))
            {
                UnlockedAchievementsMask = 0x001307BFULL;
                LifetimeDiveSeconds = 1842.f;
                SavedTotalKills = 64;
                LifetimeFrenzies = 9;
                LifetimeContractsDone = 14;
                LifetimePearlsEarned = 980;
                BestComboEver = 12;
                DefeatedBossesMask = 0x07;
                HubView = ENurseryHubView::Trophies;
            }
            else if (FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureAccess")))
            {
                bShowKeybinds = true;
                SettingsTab = 2;
            }
            else if (FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureMutation")))
            {
                Pearls = FMath::Max(Pearls, 420);
                PurchaseOrEquipMutation(EPlayerSpecies::CoralHind, EEvolutionMutation::BioLuminous, Player);
                HubView = ENurseryHubView::Loadout;
            }
            else if (FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureEvolution")))
            {
                Pearls = FMath::Max(Pearls, 240);
                EvolutionLevels[0] = 2;
                EvolutionLevels[1] = 1;
                UnlockedMutationsMask[0] |= static_cast<uint8>(1u << static_cast<uint8>(EEvolutionMutation::BioLuminous));
                EquippedMutations[0] = static_cast<uint8>(EEvolutionMutation::BioLuminous);
                HubView = ENurseryHubView::Evolution;
            }
            else if (FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureReport")))
            {
                LastDiveReport.bValid = true;
                LastDiveReport.bVictory = true;
                LastDiveReport.DurationSeconds = 214.f;
                LastDiveReport.Kills = 9;
                LastDiveReport.MaxStage = 4;
                LastDiveReport.MaxCombo = 8;
                LastDiveReport.FrenzyCount = 2;
                LastDiveReport.NewDiscoveries = 2;
                LastDiveReport.ContractsCompleted = 2;
                LastDiveReport.BossesSlain = 1;
                LastDiveReport.HuntPearls = 45;
                LastDiveReport.GrowthPearls = 85;
                LastDiveReport.ComboPearls = 54;
                LastDiveReport.ContractPearls = 85;
                LastDiveReport.DiscoveryPearls = 50;
                LastDiveReport.BountyPearls = 250;
                LastDiveReport.TutorialPearls = 40;
                LastDiveReport.NightBonusPearls = 152;
                LastDiveReport.TotalPearls = 761;
                TotalDivesCompleted = FMath::Max(1, TotalDivesCompleted);
                Pearls = FMath::Max(Pearls, 761);
                HubView = ENurseryHubView::DiveReport;
            }
        }
        if (CaptureFrameCount == 52 && FParse::Param(FCommandLine::Get(), TEXT("NurseryCapturePause")) && SessionState == ENurserySessionState::Playing)
        {
            // Keep world ticking during automated capture so HighResShot & exit fire cleanly at frames 75/95!
            SessionState = ENurserySessionState::Paused;
        }
        if (CaptureFrameCount == 75)
        {
            LogCapturePerfTelemetry(Player);
            TriggerCaptureHighResShot();
        }
        else if (CaptureFrameCount >= 95)
        {
            FPlatformMisc::RequestExitWithStatus(false, 0);
            return;
        }
        ++CaptureFrameCount;
    }
    else if (FParse::Param(FCommandLine::Get(), TEXT("NurseryCapture"))
        || FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureReefDay"))
        || FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureReefNight"))
        || FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureShipwreck"))
        || FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureMangrove"))
        || FParse::Param(FCommandLine::Get(), TEXT("NurseryCapturePause"))
        || FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureDeath"))
        || FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureHudCalm"))
        || FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureHudCombat"))
        || FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureHudExp"))
        || FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureHudTimed"))
        || FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureSurfaceBreach"))
        || FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureSplashReentry"))
        || FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureUnderwaterPP"))
        || FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureAboveWater"))
        || FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureKaijuOvergrowth"))
        || FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureStudioPhoto"))
        || FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureOvergrowthFinale")))
    {
        const bool bCapHudCalm     = FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureHudCalm"));
        const bool bCapHudCombat   = FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureHudCombat"));
        const bool bCapHudExp      = FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureHudExp"));
        const bool bCapHudTimed    = FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureHudTimed"));
        const bool bCapBreach      = FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureSurfaceBreach"));
        const bool bCapSplash      = FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureSplashReentry"));
        const bool bCapUnderPP     = FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureUnderwaterPP"));
        const bool bCapAboveW      = FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureAboveWater"));
        const bool bCapKaiju       = FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureKaijuOvergrowth"));
        const bool bCapStudioPhoto = FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureStudioPhoto"));
        const bool bCapFinale      = FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureOvergrowthFinale"));
        const bool bForceDusk      = FParse::Param(FCommandLine::Get(), TEXT("NurseryDusk"));
        const bool bForceNight     = FParse::Param(FCommandLine::Get(), TEXT("NurseryNight"));
        const bool bForceAbyss     = FParse::Param(FCommandLine::Get(), TEXT("NurseryAbyss"));
        const bool bForceWreck     = FParse::Param(FCommandLine::Get(), TEXT("NurseryShipwreck"));
        const bool bForceMang      = FParse::Param(FCommandLine::Get(), TEXT("NurseryMangrove"));
        if (SessionState == ENurserySessionState::Title && Player)
        {
            if (FParse::Param(FCommandLine::Get(), TEXT("NurseryThai")))
                Language = ENurseryLanguage::Thai;
            else if (FParse::Param(FCommandLine::Get(), TEXT("NurseryEnglish")))
                Language = ENurseryLanguage::English;
            bTutorialCompleted = true;
            if (FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureShipwreck")))
            {
                SetTimeOfDayPreset(ETimeOfDayPreset::SunlitDay);
                SetActiveMap(Player, ENurseryMap::SunkenShipwreck);
                StartDive(Player);
                // Frame the colossal 15.5m hollow Sunken Shipwreck hull, glowing wreck lanterns & Ironjaw boss cleanly!
                Player->SetActorLocation(FVector(-120.0, -300.0, -330.0));
                if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
                    PC->SetControlRotation(FRotator(-8.f, 22.f, 0.f));
            }
            else if (FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureMangrove")))
            {
                SetTimeOfDayPreset(ETimeOfDayPreset::SunlitDay);
                SetActiveMap(Player, ENurseryMap::MangroveNursery);
                StartDive(Player);
                // Frame overarching Rhizophora mangrove prop-root cathedrals down an open sunlit corridor!
                Player->SetActorLocation(FVector(-180.0, -420.0, -285.0));
                if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
                    PC->SetControlRotation(FRotator(-4.f, 42.f, 0.f));
            }
            else
            {
                if (FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureReefNight")) || bForceNight)
                    SetTimeOfDayPreset(ETimeOfDayPreset::BiolumNight);
                else if (bForceDusk)
                    SetTimeOfDayPreset(ETimeOfDayPreset::GoldenDusk);
                else
                    SetTimeOfDayPreset(ETimeOfDayPreset::SunlitDay);
                const ENurseryMap TargetMap = bForceAbyss ? ENurseryMap::AbyssalDropOff
                    : (bForceWreck ? ENurseryMap::SunkenShipwreck
                    : (bForceMang ? ENurseryMap::MangroveNursery : ENurseryMap::AndamanLagoon));
                SetActiveMap(Player, TargetMap);
                if (bCapHudTimed)
                    SetDiveMode(Player, ENurseryDiveMode::Timed);
                else if (bCapHudCalm || bCapHudCombat || bCapHudExp || bCapUnderPP || bCapAboveW
                    || bCapKaiju || bCapStudioPhoto || bCapFinale
                    || FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureReefNight")))
                    SetDiveMode(Player, ENurseryDiveMode::FreeSwim);
                StartDive(Player);
                // Frame open reef garden: emerald seagrass, living anemones, hollow Karst Arch, 800-fish Boids cloud & Snell's Window water!
                Player->SetActorLocation(FVector(-660.0, 290.0, -335.0));
                if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
                    PC->SetControlRotation(FRotator(8.f, -14.f, 0.f));
                if (bCapHudCalm || bCapHudCombat || bCapHudExp || bCapHudTimed || bCapBreach || bCapSplash
                    || bCapAboveW || bCapUnderPP || bCapKaiju || bCapStudioPhoto || bCapFinale)
                {
                    DiveElapsedSeconds = 22.f;
                    WhaleSharkPhase = bCapUnderPP ? 2.55f : 0.f;
                    if (bCapHudTimed)
                        TimedRemaining = 485.f;
                    if (bCapBreach || bCapSplash || bCapAboveW || bCapStudioPhoto)
                    {
                        FVector LaunchOrigin(-1600.0, 1100.0, 110.0);
                        FRotator ViewRot(-3.f, -18.f, 0.f);
                        if (bCapAboveW && bForceWreck)
                        {
                            LaunchOrigin = FVector(-1450.0, -450.0, 110.0);
                            ViewRot = FRotator(2.f, 12.f, 0.f);
                        }
                        else if (bCapAboveW && bForceMang)
                        {
                            LaunchOrigin = FVector(-1280.0, -260.0, 110.0);
                            ViewRot = FRotator(1.f, 16.f, 0.f);
                        }
                        else if (bCapBreach || bCapSplash || bCapStudioPhoto)
                        {
                            LaunchOrigin = FVector(0.0, 0.0, 110.0);
                            ViewRot = bCapSplash ? FRotator(-14.f, 52.f, 0.f)
                                : (bCapStudioPhoto ? FRotator(-6.f, 58.f, 0.f) : FRotator(-8.f, 68.f, 0.f));
                        }
                        Player->SetActorLocation(LaunchOrigin);
                        Player->SetActorRotation(FRotator(0.f, ViewRot.Yaw, 0.f));
                        if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
                            PC->SetControlRotation(ViewRot);
                    }
                    else if (bCapKaiju || bCapFinale)
                    {
                        Player->SetActorLocation(FVector(-620.0, 260.0, -320.0));
                        if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
                            PC->SetControlRotation(FRotator(5.f, -18.f, 0.f));
                    }
                }
                else
                {
                    WhaleSharkPhase = 2.65f;
                }
            }
        }
        if ((bCapBreach || bCapSplash || bCapAboveW || bCapStudioPhoto) && SessionState == ENurserySessionState::Playing && Player)
        {
            bPlayerThreatened = false;
            if (bCapSplash && CaptureFrameCount >= 56)
                bPlayerThreatened = false;
            if (bCapSplash && (CaptureFrameCount == 60 || CaptureFrameCount == 68))
            {
                // Stage dramatic Splashdown Crown + Underwater Bubble Vortex in open sunlit bay!
                const FVector SplashSpot(520.0, 980.0, 102.0);
                Player->SetActorLocation(SplashSpot - FVector(0.0, 0.0, 26.0));
                if (ReefFish.IsValidIndex(ScavengerIndex) && ReefFish[ScavengerIndex].Actor.IsValid())
                    ReefFish[ScavengerIndex].Actor->SetActorLocation(FVector(-3200.0, -3200.0, -450.0));
                SpawnSplashReentryVFX(SplashSpot, 860.f, Player->GetCurrentScaleRatio() * 1.35f, false);
                if (CaptureFrameCount == 60)
                    NurseryAudio::PlayWaterSplashReentry(GetWorld(), true, Player->GetCurrentScaleRatio());
            }
            const int32 LaunchFrame = (bCapBreach || bCapStudioPhoto) ? 38 : 44;
            if ((bCapBreach || bCapAboveW || bCapStudioPhoto) && CaptureFrameCount == LaunchFrame)
            {
                // Trigger clean sunlit mid-air breach so the Coral Hind soars gracefully near apex over the archipelago horizon!
                FVector LaunchOrigin(-1600.0, 1100.0, 112.0);
                FVector LaunchVel(520.0, -140.0, 640.0);
                if (bCapAboveW && bForceWreck)
                {
                    LaunchOrigin = FVector(-1450.0, -450.0, 112.0);
                    LaunchVel = FVector(520.0, 110.0, 620.0);
                }
                else if (bCapAboveW && bForceMang)
                {
                    LaunchOrigin = FVector(-1280.0, -260.0, 112.0);
                    LaunchVel = FVector(460.0, 130.0, 560.0);
                }
                else if (bCapBreach || bCapStudioPhoto)
                {
                    LaunchOrigin = FVector(0.0, 0.0, 112.0);
                    LaunchVel = FVector(460.0, 160.0, 620.0);
                }
                Player->SetActorLocation(LaunchOrigin);
                Player->TriggerBreachLaunch(LaunchVel, false);
            }
            if (bCapBreach && CaptureFrameCount == 67)
            {
                // Keep secondary sunlit breach foam plume blooming right beneath the soaring Coral Hind!
                const FVector FishNow = Player->GetActorLocation();
                SpawnSurfaceBreachVFX(FVector(FishNow.X - 45.0, FishNow.Y - 15.0, 104.0), FVector(220.0, 80.0, 520.0), Player->GetCurrentScaleRatio() * 1.15f);
            }
            if (bCapStudioPhoto && CaptureFrameCount == 58 && !bPhotoMode)
            {
                // Phase 6 (#179): Freeze world mid-air in Studio Photo Mode, cycle live Golden Dusk lighting & 48-deg telephoto FOV!
                const FVector FishNow = Player->GetActorLocation();
                SpawnSurfaceBreachVFX(FVector(FishNow.X - 40.0, FishNow.Y - 12.0, 104.0), FVector(220.0, 80.0, 520.0), Player->GetCurrentScaleRatio() * 1.15f);
                TogglePhotoMode(Player);
                CyclePhotoTimeOfDay(Player);
                SetPhotoFov(48.f);
                Player->AddHubOrbitInput(26.f, -6.f);
            }
        }
        if (bCapKaiju && CaptureFrameCount == 20 && SessionState == ENurserySessionState::Playing && Player)
        {
            // Phase 6 (#178): Showcase Stage 6 (~11.5m) Leviathan Overgrowth Kaiju + Prestige Star Badge + Overgrowth HUD telemetry!
            ApexPrestigeLevel = FMath::Max(1, ApexPrestigeLevel);
            Player->PromoteToStage(4);
            Player->AdvanceOvergrowth(1.85f);
            bPlayerThreatened = false;
        }
        if (bCapFinale && CaptureFrameCount == 18 && SessionState == ENurserySessionState::Playing && Player)
        {
            // Phase 6 (#178): Showcase hilarious "TOO BIG FOR THE ANDAMAN SEA!" finale modal at full fade!
            Player->PromoteToStage(4);
            Player->AdvanceOvergrowth(4.2f);
            if (!IsOvergrowthFinaleActive())
                TriggerOvergrowthFinale(Player);
        }
        if (bCapHudCombat && SessionState == ENurserySessionState::Playing && Player)
        {
            // Keep Rival Predator off-axis to player's right flank so Peripheral Threat Arc + Combat HUD light up clearly!
            if (ReefFish.IsValidIndex(ScavengerIndex) && ReefFish[ScavengerIndex].Actor.IsValid())
            {
                FReefFish& Rival = ReefFish[ScavengerIndex];
                const FVector Fwd = Player->GetAimDirection().GetSafeNormal2D();
                const FVector Right = FVector(-Fwd.Y, Fwd.X, 0.0);
                if (CaptureFrameCount >= 55 && CaptureFrameCount <= 76)
                {
                    Rival.Actor->SetActorLocation(Player->GetActorLocation() + Right * 220.0 - Fwd * 20.0);
                    Rival.StrikeWindup = 0.35f;
                    Rival.AttackCooldown = 0.f;
                    bPlayerThreatened = true;
                }
            }
            if (CaptureFrameCount == 64)
            {
                Player->ApplyPredatorDamage(64.f, TEXT("Rival Grouper"), TEXT("ปลาเก๋าแดงเจ้าถิ่น"));
                Player->RestoreStamina(-48.f);
            }
            if (CaptureFrameCount == 68 || CaptureFrameCount == 71)
            {
                // Phase 5 (#175): Showcase volumetric GPU crimson blood mist + spinning iridescent fish scales (ZERO spheres!)
                SpawnBloodPlume(Player->GetMouthLocation() + Player->GetAimDirection() * 68.0 + FVector(0.0, 0.0, 14.0));
            }
            if (CaptureFrameCount == 70)
            {
                Player->ExecuteBite();
            }
        }
        if (bCapHudExp && CaptureFrameCount == 56 && SessionState == ENurserySessionState::Playing && Player)
        {
            // Trigger post-meal digestion + Growth EXP hairline + brief Biomass/Contract reveal!
            Player->AddToGut(0.42f);
            Player->AdvanceDigestion(5.4f, false);
            Player->AddBiomass(45);
            AdvanceContract(EContractKind::HuntPrey, 1, false);
        }
        if (CaptureFrameCount == 52 && FParse::Param(FCommandLine::Get(), TEXT("NurseryCapturePause")) && SessionState == ENurserySessionState::Playing)
        {
            // Keep world ticking during automated capture so HighResShot & exit fire cleanly at frames 75/95!
            SessionState = ENurserySessionState::Paused;
        }
        if (CaptureFrameCount == 42 && FParse::Param(FCommandLine::Get(), TEXT("NurseryCaptureDeath")) && SessionState == ENurserySessionState::Playing && Player && !bPlayerDead)
        {
            // Stage a realistic defeated hunt in Reef Day so Death Screen HUD fades fully in before frame 75 capture!
            DiveElapsedSeconds = 104.f;
            DiveAccumulatedKills = 5;
            Player->PromoteToStage(2);
            Player->ApplyPredatorDamage(999.f, TEXT("Rival Grouper"), TEXT("ปลาเก๋าแดงเจ้าถิ่น"));
        }
        if (CaptureFrameCount == 75)
        {
            LogCapturePerfTelemetry(Player);
            TriggerCaptureHighResShot();
        }
        else if (CaptureFrameCount >= 95)
        {
            FPlatformMisc::RequestExitWithStatus(false, 0);
            return;
        }
        ++CaptureFrameCount;
    }
    if (SessionState == ENurserySessionState::Title)
    {
        AdvanceSchool(Dt, nullptr);
        AdvanceBloodPlumes(Dt);
        AdvanceMarineSnow(Dt, Player);
        return;
    }

    if (bPlayerDead)
    {
        DeathElapsedSeconds += Dt;
        AdvanceSchool(Dt, Player);
        AdvanceMorsels(Dt);
        AdvanceBloodPlumes(Dt);
        AdvancePopups(Dt);
        AdvanceMarineSnow(Dt, Player);
        return;
    }

    if (bOvergrowthFinaleActive)
    {
        AdvanceSchool(Dt, Player);
        AdvanceBloodPlumes(Dt);
        AdvancePopups(Dt);
        AdvanceMarineSnow(Dt, Player);
        return;
    }

    // #145 Advance smooth 4-minute Day -> Golden Dusk -> Bioluminescent Night -> Dawn cycle during DynamicCycle dives!
    if (TimeOfDayPreset == ETimeOfDayPreset::DynamicCycle)
    {
        TimeOfDayPhase = FMath::Fmod(TimeOfDayPhase + Dt / 240.f, 1.0f);
    }
    if (IsNightDiveActive())
    {
        DiveNightSeconds += Dt;
        if (DiveNightSeconds >= 2.f)
            UnlockAchievement(EAchievementId::NightDiver);
    }

    AdvanceSchool(Dt, Player);
    EnforceBigFishCollisions(Dt, Player);
    AdvanceHeldPrey(Dt, Player);
    PullSuctionFood(Dt, Player);
    AdvanceMorsels(Dt);
    AdvanceBloodPlumes(Dt);
    AdvancePopups(Dt);
    RefillPreyIfLow(Dt);
    AdvanceDen(Dt, Player);
    AdvanceBrood(Dt, Player);
    AdvanceTimedClock(Dt, Player);
    AdvanceOceanEvents(Dt, Player);
    if (Player)
    {
        DiveElapsedSeconds += Dt;
        LifetimeDiveSeconds += Dt;
        DiveMaxStage = FMath::Max(DiveMaxStage, Player->GetStage());
        AdvanceSpeciesDiscovery(Player);
    }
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
    const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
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
        if (Plume.bIsBubble)
        {
            // Delicate glassy water bubbles wobble smoothly upward and pop gently (NEVER grow into huge spheres!).
            const FVector Wobble(
                FMath::Sin(Now * 7.5f + Index * 1.9f) * 18.f,
                FMath::Cos(Now * 6.8f + Index * 2.3f) * 18.f,
                0.f);
            Actor->AddActorWorldOffset((Plume.Drift + Wobble) * DeltaSeconds);
            const float Fade = 1.f - FMath::SmoothStep(0.72f, 1.f, T);
            const float S = FMath::Max(0.002f, Plume.BaseScale * (1.f + 0.25f * T) * Fade);
            Actor->SetActorScale3D(FVector(S, S, S * 1.12f));
        }
        else
        {
            // Soft diffusing translucent crimson blood mist in water!
            Actor->AddActorWorldOffset(Plume.Drift * DeltaSeconds * (1.f - T * 0.72f));
            const float S = FMath::Max(0.01f, Plume.BaseScale * FMath::Lerp(0.85f, 2.35f, T) * (1.f - T * 0.55f));
            Actor->SetActorScale3D(FVector(S));
        }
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
        Player->PromoteToStage(4);
        BankAndBuildDiveReport(Player, true, false);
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
    const FSpeciesProfile& Profile = NurseryRules::GetProfile(Fish.Species);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(NurseryFishAvoid), false, Actor);
    if (AttackTarget)
        Query.AddIgnoredActor(AttackTarget);
    const FCollisionShape Shape = FCollisionShape::MakeSphere(Radius);
    const auto ClampToReef = [this, FloorClearance, Ceiling](FVector Point)
    {
        const double MaxR = NurseryOcean::BayPlayableRadiusCm - 400.0;
        const double RadSq = Point.X * Point.X + Point.Y * Point.Y;
        if (RadSq > MaxR * MaxR)
        {
            const double Scale = MaxR / FMath::Sqrt(RadSq);
            Point.X *= Scale;
            Point.Y *= Scale;
        }
        Point.Z = FMath::Clamp(Point.Z, Seabed(Point.X, Point.Y) + FloorClearance, Ceiling);
        return Point;
    };

    FVector Direction = DesiredHeading.GetSafeNormal(UE_SMALL_NUMBER, Fish.Heading);
    FHitResult Hit;
    const float FeelerLen = FMath::Clamp(Speed * 0.72f, 130.f, 340.f);
    const FVector ForwardProbe = ClampToReef(Position + Fish.Heading * FeelerLen);
    if (GetWorld()->SweepSingleByChannel(Hit, Position, ForwardProbe, FQuat::Identity, ECC_WorldStatic, Shape, Query))
    {
        // 5-ray multi-whisker avoidance: pick the clearest open left/right/up/down lane so fish curve gracefully around boulders & through arches!
        const FVector RightAxis = FVector::CrossProduct(FVector::UpVector, Fish.Heading).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector);
        const FVector UpAxis = FVector::CrossProduct(Fish.Heading, RightAxis).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
        const FVector Whiskers[4] = {
            (Fish.Heading + RightAxis * 0.58).GetSafeNormal(),
            (Fish.Heading - RightAxis * 0.58).GetSafeNormal(),
            (Fish.Heading + UpAxis * 0.42).GetSafeNormal(),
            (Fish.Heading - UpAxis * 0.42).GetSafeNormal()
        };
        FVector BestEscape = FVector::VectorPlaneProject(Direction, Hit.Normal).GetSafeNormal();
        double BestClearFrac = -1.0;
        for (const FVector& WDir : Whiskers)
        {
            FHitResult WHit;
            const bool bBlocked = GetWorld()->SweepSingleByChannel(
                WHit, Position, ClampToReef(Position + WDir * FeelerLen), FQuat::Identity, ECC_WorldStatic, Shape, Query);
            const double ClearFrac = bBlocked ? WHit.Time : 1.5;
            const double AlignBonus = FVector::DotProduct(WDir, DesiredHeading) * 0.25;
            if (ClearFrac + AlignBonus > BestClearFrac)
            {
                BestClearFrac = ClearFrac + AlignBonus;
                BestEscape = WDir;
            }
        }
        if (BestEscape.IsNearlyZero())
            BestEscape = (FVector::VectorPlaneProject(Fish.Heading, Hit.Normal) + Hit.Normal * 0.5).GetSafeNormal();
        Direction = (BestEscape + Hit.Normal * 0.25).GetSafeNormal();
    }

    if (Direction.IsNearlyZero())
        Direction = Fish.Heading;

    // Non-holonomic angular-velocity-clamped turning: prevents sharks & pelagic cruisers from EVER spinning 180 deg in place,
    // while allowing reef teleosts & ribbon-bodied morays realistic C-start escape agility and horizontal U-turns!
    const bool bShark = Fish.Species == ENurserySpecies::ReefShark;
    const bool bBarracuda = Fish.Species == ENurserySpecies::Barracuda;
    const bool bMoray = Fish.Species == ENurserySpecies::Moray;
    const bool bSharkOrCuda = bShark || bBarracuda;
    const bool bHighIntensity = Speed > Profile.SwimSpeedCm * 1.12f || Fish.Fear > 0.f || Fish.StrikeTime > 0.f || AttackTarget != nullptr;
    const float YawBefore = Fish.Heading.Rotation().Yaw;
    const double HeadingDot = FVector::DotProduct(Fish.Heading, Direction);
    const FQuat FullTurn = HeadingDot < -0.985
        ? FQuat(FVector::UpVector, UE_PI)
        : FQuat::FindBetweenNormals(Fish.Heading, Direction);
    const double AngleRad = FullTurn.GetAngle();
    const double MaxDegPerSec = bShark ? 105.0
        : (bBarracuda ? 175.0
        : (bMoray ? 720.0
        : (bHighIntensity ? (TurnRate * 125.0) : (TurnRate * 68.0))));
    const double MaxStepRad = FMath::DegreesToRadians(MaxDegPerSec) * FMath::Max(DeltaSeconds, 0.001f);
    const double SlerpFrac = AngleRad > 1e-4
        ? FMath::Clamp(FMath::Min(DeltaSeconds * TurnRate * (bHighIntensity || bMoray ? 1.6 : 1.15), MaxStepRad / AngleRad), 0.0, 1.0)
        : 1.0;
    Fish.Heading = FQuat::Slerp(FQuat::Identity, FullTurn, SlerpFrac).RotateVector(Fish.Heading).GetSafeNormal();
    const float YawAfter = Fish.Heading.Rotation().Yaw;
    const float YawRateDeg = FRotator::NormalizeAxis(YawAfter - YawBefore) / FMath::Max(DeltaSeconds, 0.005f);

    // Phase 1 (#156): Synchronized Biological Burst-and-Coast (Kick-and-Glide) locomotion!
    // Tail-beat rate, tail amplitude, pectoral stabilization, and forward thrust surge share ONE biological kick envelope!
    const float CycleRate = bHighIntensity ? 2.4f : (bSharkOrCuda ? 0.78f : 1.28f);
    Fish.KickCycle = FMath::Fmod(Fish.KickCycle + DeltaSeconds * CycleRate, UE_TWO_PI);
    const float KickEnvelope = bHighIntensity
        ? 1.0f
        : FMath::Pow(0.5f + 0.5f * FMath::Sin(Fish.KickCycle + Fish.Phase), 1.85f);
    const float TargetSpeed = bHighIntensity
        ? Speed
        : Speed * (bSharkOrCuda ? FMath::Lerp(0.88f, 1.14f, KickEnvelope) : FMath::Lerp(0.70f, 1.24f, KickEnvelope));
    Fish.SmoothedSpeed = bHighIntensity
        ? TargetSpeed
        : FMath::FInterpTo(Fish.SmoothedSpeed > 1.f ? Fish.SmoothedSpeed : TargetSpeed, TargetSpeed, DeltaSeconds, 5.2f);

    const FVector Next = ClampToReef(Position + (Fish.Heading * Fish.SmoothedSpeed + Fish.Recoil) * DeltaSeconds);
    Fish.Recoil = FMath::VInterpTo(Fish.Recoil, FVector::ZeroVector, DeltaSeconds, RecoilDecay);

    if (!GetWorld()->SweepSingleByChannel(Hit, Position, Next, FQuat::Identity, ECC_WorldStatic, Shape, Query))
    {
        Actor->SetActorLocation(Next);
    }
    else
    {
        // Slide smoothly along rock normal instead of snapping heading!
        const FVector SlideDir = FVector::VectorPlaneProject(Fish.Heading, Hit.Normal).GetSafeNormal();
        if (!SlideDir.IsNearlyZero())
            Fish.Heading = FMath::VInterpTo(Fish.Heading, SlideDir, DeltaSeconds, 8.f).GetSafeNormal(UE_SMALL_NUMBER, SlideDir);
        if (!Hit.bStartPenetrating)
            Actor->SetActorLocation(Hit.Location);
    }

    // Smooth living spine C-curve (TurnBend) and aerodynamic banking roll into turns!
    const float TargetBend = FMath::Clamp(YawRateDeg / 64.f, -1.f, 1.f);
    Fish.TurnBend = FMath::FInterpTo(Fish.TurnBend, TargetBend, DeltaSeconds, 6.2f);
    const float MaxBank = bSharkOrCuda ? 32.f : 24.f;
    const float TargetRoll = Fish.TurnBend * MaxBank;
    Fish.BankRoll = FMath::FInterpTo(Fish.BankRoll, TargetRoll, DeltaSeconds, 5.8f);

    FRotator Facing = Fish.Heading.Rotation();
    Facing.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Facing.Pitch), -38.f, 38.f);
    Facing.Roll = Fish.BankRoll;
    const float MeshYaw = static_cast<float>(FishYaw(Actor->GetStaticMeshComponent()->GetStaticMesh()));
    Actor->SetActorRotation(FishWorldQuat(Facing, MeshYaw));

    // Biological per-species tail-beat frequencies synced directly to KickEnvelope (relaxed tail on coast glide!).
    const float SpeedNorm = FMath::Clamp(Fish.SmoothedSpeed / FMath::Max(1.f, Profile.FleeSpeedCm), 0.f, 1.4f);
    const float BaseRate = bShark ? 3.0f
        : (bBarracuda ? 3.6f
        : (bMoray ? 3.2f
        : (Fish.Species == ENurserySpecies::RivalPredator ? 3.8f : 4.2f)));
    const float TailRate = FMath::Lerp(BaseRate, BaseRate * 2.25f, FMath::Clamp(SpeedNorm, 0.f, 1.f))
        * (bHighIntensity ? 1.15f : FMath::Lerp(0.62f, 1.24f, KickEnvelope));
    Fish.SwimPhase = FMath::Fmod(Fish.SwimPhase + DeltaSeconds * TailRate, UE_TWO_PI);

    const float BaseAmp = bShark ? 0.72f
        : (bBarracuda ? 0.68f
        : (bMoray ? 0.80f : 0.64f));
    const float TailAmp = BaseAmp * (bHighIntensity ? 1.42f : FMath::Lerp(0.36f, 1.18f, KickEnvelope))
        + FMath::Abs(Fish.TurnBend) * 0.28f;
    const float PecRow = (bSharkOrCuda || bMoray)
        ? 0.f : FMath::Lerp(0.92f, 0.16f, FMath::Clamp(SpeedNorm, 0.f, 1.f)) * FMath::Lerp(1.18f, 0.65f, KickEnvelope);

    UStaticMeshComponent* MeshComp = Actor->GetStaticMeshComponent();
    MeshComp->SetScalarParameterValueOnMaterials(TEXT("SwimPhase"), Fish.SwimPhase);
    MeshComp->SetScalarParameterValueOnMaterials(TEXT("SwimAmp"), TailAmp);
    MeshComp->SetScalarParameterValueOnMaterials(TEXT("TurnBend"), Fish.TurnBend);
    MeshComp->SetScalarParameterValueOnMaterials(TEXT("PecRow"), PecRow);
}

void ANurseryPreviewMode::SpawnKillBurst(const FVector& Location)
{
    // Phase 5 (#175): Dramatic double GPU Niagara volumetric crimson mist + shimmering spinning scale burst (ZERO spheres!)
    SpawnBloodPlume(Location);
    SpawnBloodPlume(Location + FVector(16.f, -12.f, 8.f));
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
    UStaticMeshComponent* Comp = Shark->GetStaticMeshComponent();
    Comp->SetCastShadow(true);
    // Block camera spring arm so the camera NEVER clips inside the Whale Shark's hollow mesh,
    // while using ECC_Pawn object type so BlocksSight (WorldStatic/WorldDynamic) never treats it as a rock wall!
    Comp->SetCollisionObjectType(ECC_Pawn);
    Comp->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Comp->SetCollisionResponseToAllChannels(ECR_Ignore);
    Comp->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);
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
    WhaleSharkForward = Tangent.GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
    FRotator Facing = WhaleSharkForward.Rotation();
    Facing.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Facing.Pitch), -12.f, 12.f);
    Facing.Roll = -8.5f;
    const float MeshYaw = static_cast<float>(FishYaw(Shark->GetStaticMeshComponent()->GetStaticMesh()));
    Shark->SetActorLocationAndRotation(Pos, FishWorldQuat(Facing, MeshYaw));

    // Ecological detail: the gentle Whale Shark trails delicate glowing krill/zooplankton behind its gills!
    WhaleKrillTimer -= DeltaSeconds;
    if (WhaleKrillTimer <= 0.f)
    {
        WhaleKrillTimer = 8.5f;
        if (Morsels.Num() < 14)
        {
            FVector WakeSpot = Pos - WhaleSharkForward * 460.0 + FVector(
                FMath::FRandRange(-90.f, 90.f), FMath::FRandRange(-90.f, 90.f), FMath::FRandRange(-70.f, -20.f));
            WakeSpot.Z = FMath::Clamp(WakeSpot.Z, Seabed(WakeSpot.X, WakeSpot.Y) + 75.0, -90.0);
            SpawnMorsel(WakeSpot, EFoodKind::Plankton);
        }
    }
}

void ANurseryPreviewMode::EnforceBigFishCollisions(float DeltaSeconds, ANurserySwimmer* Player)
{
    if (!Player)
        return;

    const float PlayerRadius = Player->GetCapsuleRadius();
    bool bSlipstream = false;

    // 1. Solid 3D Ellipsoid Deflection + Interactive Hydrodynamic Slipstream for the 8.8m Whale Shark!
    if (const AStaticMeshActor* Shark = WhaleSharkActor.Get())
    {
        const FVector SharkCenter = Shark->GetActorLocation();
        const FVector Fwd = WhaleSharkForward.GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
        const FVector Right = FVector::CrossProduct(FVector::UpVector, Fwd).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector);
        const FVector Up = FVector::CrossProduct(Fwd, Right).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);

        const FVector Rel = Player->GetActorLocation() - SharkCenter;
        const double Lx = FVector::DotProduct(Rel, Fwd);
        const double Ly = FVector::DotProduct(Rel, Right);
        const double Lz = FVector::DotProduct(Rel, Up);

        // Semi-axes of Whale Shark's physical body hull expanded by player radius
        const double Rx = 435.0 + PlayerRadius;
        const double Ry = 148.0 + PlayerRadius;
        const double Rz = 112.0 + PlayerRadius;

        const double EllipNorm = FMath::Sqrt(FMath::Square(Lx / Rx) + FMath::Square(Ly / Ry) + FMath::Square(Lz / Rz));
        if (EllipNorm < 1.0)
        {
            // Push player smoothly right outside the Whale Shark's flank/belly — NEVER allow clipping inside!
            const FVector LocalNormal = EllipNorm > 0.01
                ? FVector(Lx / (Rx * Rx), Ly / (Ry * Ry), Lz / (Rz * Rz)).GetSafeNormal()
                : FVector(0.0, 0.0, -1.0);
            const FVector WorldNormal = (Fwd * LocalNormal.X + Right * LocalNormal.Y + Up * LocalNormal.Z).GetSafeNormal();
            const double PushMag = FMath::Max(12.0, (1.03 - EllipNorm) * FMath::Min3(Rx, Ry, Rz));
            Player->AddActorWorldOffset(WorldNormal * PushMag, true);
            bSlipstream = true;
        }
        else if (EllipNorm < 1.65)
        {
            // Riding smoothly beside/underneath the Whale Shark's massive flank grants a Hydrodynamic Slipstream!
            bSlipstream = true;
            if (DeltaSeconds > 0.f)
                Player->AddActorWorldOffset(Fwd * (95.0 * DeltaSeconds), true);
        }
    }
    Player->SetWhaleSlipstream(bSlipstream);

    // 2. Solid 3D Oriented Spine-Capsule Push-Out for ALL Medium & Large AI Fish (Sharks, Barracudas, Morays, Groupers)!
    const FVector PlayerPos = Player->GetActorLocation();
    const float PlayerScale = Player->GetCurrentScale();
    for (int32 i = 0; i < ReefFish.Num(); ++i)
    {
        FReefFish& Fish = ReefFish[i];
        if (Fish.bRemoved || Fish.bDead || Fish.bHeldByPlayer || !Fish.Actor.IsValid())
            continue;

        const FSpeciesProfile& Profile = NurseryRules::GetProfile(Fish.Species);
        // Apply solid body collision to all sizeable fish (big predators or fish >= 70% player scale)
        if (Profile.BodyLengthCm < 110.f && Profile.SpawnScale < PlayerScale * 0.70f)
            continue;

        AStaticMeshActor* FishActor = Fish.Actor.Get();
        const FVector FishCenter = FishActor->GetActorLocation();
        const FVector Spine = Fish.Heading.GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
        const float HalfSpine = Profile.BodyLengthCm * 0.42f;
        const FVector ClosestPt = FMath::ClosestPointOnSegment(PlayerPos, FishCenter - Spine * HalfSpine, FishCenter + Spine * HalfSpine);
        const FVector Delta = PlayerPos - ClosestPt;
        const float MinSep = Profile.BodyWidthCm * 0.78f + PlayerRadius;
        const float DistSq = Delta.SizeSquared();
        if (DistSq < FMath::Square(MinSep))
        {
            const float Dist = FMath::Sqrt(FMath::Max(DistSq, 1.f));
            const FVector PushDir = DistSq > 1.f ? (Delta / Dist) : FVector::CrossProduct(FVector::UpVector, Spine).GetSafeNormal();
            const float Overlap = (MinSep - Dist) + 2.f;
            // Weight push by relative body mass so bigger sharks shove smaller fish firmly aside!
            const float MassRatio = FMath::Clamp(Profile.SpawnScale / FMath::Max(0.4f, PlayerScale), 0.35f, 2.5f);
            const float PlayerShare = MassRatio / (1.0f + MassRatio);
            Player->AddActorWorldOffset(PushDir * (Overlap * PlayerShare), true);
            Fish.Recoil -= PushDir * (Overlap * (1.f - PlayerShare) * 4.f);
        }
    }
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

    if (ActiveMap == ENurseryMap::AndamanLagoon || !GetWorld())
        return;

    UWorld* World = GetWorld();

    if (ActiveMap == ENurseryMap::AbyssalDropOff)
    {
        // Dramatic Subnautica-2 Abyssal Drop-Off volcanic basalt monolith spires + glowing bioluminescent corals & kelp!
        UStaticMesh* Boulder = FindMesh(TEXT("/Game/Imported/Reef/reef_boulder_craggy.reef_boulder_craggy"),
            TEXT("/Game/Imported/Reef/LimestoneBoulder.LimestoneBoulder"));
        UStaticMesh* Stag = FindMesh(TEXT("/Game/Imported/Reef/coral_staghorn_lush.coral_staghorn_lush"),
            TEXT("/Game/Imported/Reef/Staghorn.Staghorn"));
        UStaticMesh* Plate = FindMesh(TEXT("/Game/Imported/Reef/coral_table_tiered.coral_table_tiered"),
            TEXT("/Game/Imported/Reef/PlateCoral.PlateCoral"));
        UStaticMesh* Kelp = FindMesh(TEXT("/Game/Imported/Reef/kelp_frond_stalk.kelp_frond_stalk"),
            TEXT("/Game/Imported/Reef/Kelp.Kelp"));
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
                AStaticMeshActor* Pillar = PlaceMesh(World, Boulder, FVector(X, Y, BaseZ - 35.0),
                    ScaleToSize(Boulder, FVector(340, 310, 620)), FRotator(0.f, i * 47.f, 0.f), true);
                ApplyMaterial(Pillar, RockMat);
                AbyssPropActors.Add(Pillar);
            }
            if (Stag)
            {
                AStaticMeshActor* BioCrown = PlaceMesh(World, Stag, FVector(X, Y, BaseZ + 485.0),
                    ScaleToSize(Stag, FVector(190, 190, 210)), FRotator(0.f, i * 62.f, 0.f), false);
                ApplyMaterial(BioCrown, (i % 2 == 0) ? VioletMat : AquaMat);
                AbyssPropActors.Add(BioCrown);
            }
            if (Plate)
            {
                AStaticMeshActor* Shelf = PlaceMesh(World, Plate, FVector(X + 125.0, Y - 85.0, BaseZ + 250.0),
                    ScaleToSize(Plate, FVector(210, 210, 130)), FRotator(0.f, i * 35.f, 0.f), false);
                ApplyMaterial(Shelf, (i % 2 == 0) ? AquaMat : VioletMat);
                AbyssPropActors.Add(Shelf);
            }
            if (Kelp)
            {
                AStaticMeshActor* TallKelp = PlaceMesh(World, Kelp, FVector(X - 135.0, Y + 95.0, BaseZ - 15.0),
                    ScaleToSize(Kelp, FVector(180, 180, 420)), FRotator(0.f, i * 29.f, 0.f), false);
                ApplyMaterial(TallKelp, KelpMat);
                AbyssPropActors.Add(TallKelp);
            }
        }
    }
    else if (ActiveMap == ENurseryMap::SunkenShipwreck)
    {
        // Map 3 (#147): Colossal Hollow Swim-Through Sunken Cargo Hull + Broken Ribs Graveyard + Glowing Wreck Lanterns!
        UStaticMesh* HullMesh = LoadObject<UStaticMesh>(nullptr, ShipwreckHullPath);
        UStaticMesh* RibsMesh = LoadObject<UStaticMesh>(nullptr, ShipwreckRibsPath);
        UStaticMesh* Sphere = FindMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
        UStaticMesh* Kelp = FindMesh(TEXT("/Game/Imported/Reef/kelp_frond_stalk.kelp_frond_stalk"),
            TEXT("/Game/Imported/Reef/Kelp.Kelp"));
        UStaticMesh* Stag = FindMesh(TEXT("/Game/Imported/Reef/coral_staghorn_lush.coral_staghorn_lush"),
            TEXT("/Game/Imported/Reef/Staghorn.Staghorn"));
        const TCHAR* KelpMat = TEXT("/Game/Imported/Materials/M_NurseryKelp.M_NurseryKelp");
        const TCHAR* AquaMat = TEXT("/Game/Imported/Materials/M_NurseryCoralAqua.M_NurseryCoralAqua");
        const TCHAR* VioletMat = TEXT("/Game/Imported/Materials/M_NurseryCoralViolet.M_NurseryCoralViolet");

        // 1. Centerpiece 15.5m Sunken Cargo Galleon Hull (hollow concave collision -> swim straight inside!)
        const FVector HullPos(520.0, -40.0, Seabed(520.0, -40.0) - 18.0);
        if (HullMesh)
        {
            AStaticMeshActor* MainHull = PlaceMesh(World, HullMesh, HullPos,
                FVector(1.22f, 1.22f, 1.22f), FRotator(-3.f, 28.f, 10.f), true);
            ApplyMaterial(MainHull, ShipwreckHullMatPath);
            AbyssPropActors.Add(MainHull);
        }

        // 2. Glowing Eerie Underwater Shipwreck Lanterns + Real Point Lights illuminating the dark cargo cavern!
        const FVector LanternSites[] = {
            HullPos + FVector(-260.0, -40.0, 210.0),
            HullPos + FVector(120.0, 20.0, 240.0),
            HullPos + FVector(460.0, 120.0, 275.0),
            HullPos + FVector(60.0, 65.0, 495.0)
        };
        const FLinearColor LanternColors[] = {
            FLinearColor(1.0f, 0.72f, 0.24f),
            FLinearColor(0.20f, 0.96f, 0.90f),
            FLinearColor(1.0f, 0.68f, 0.22f),
            FLinearColor(0.22f, 0.94f, 1.0f)
        };
        for (int32 i = 0; i < UE_ARRAY_COUNT(LanternSites); ++i)
        {
            if (Sphere)
            {
                AStaticMeshActor* Orb = PlaceMesh(World, Sphere, LanternSites[i], FVector(0.32f), FRotator::ZeroRotator, false);
                ApplyMaterial(Orb, ShipwreckLanternMatPath);
                AbyssPropActors.Add(Orb);
            }
            if (AActor* LightHost = World->SpawnActor<AActor>(LanternSites[i], FRotator::ZeroRotator))
            {
                UPointLightComponent* PL = NewObject<UPointLightComponent>(LightHost);
                LightHost->SetRootComponent(PL);
                PL->RegisterComponent();
                PL->SetIntensityUnits(ELightUnits::Lumens);
                PL->SetLightColor(LanternColors[i]);
                PL->SetIntensity(i == 3 ? 4200.f : 5600.f);
                PL->SetAttenuationRadius(980.f);
                PL->SetVolumetricScatteringIntensity(1.35f);
                PL->SetCastShadows(false);
                AbyssPropActors.Add(LightHost);
            }
        }

        // 3. Broken Shipwreck Ribcage Graveyard scattered across approach lanes + tall kelp & glowing corals!
        const FVector2D RibSites[] = { {-320, -420}, {1320, -560}, {-740, 620}, {1180, 920} };
        for (int32 i = 0; i < UE_ARRAY_COUNT(RibSites); ++i)
        {
            const double X = RibSites[i].X;
            const double Y = RibSites[i].Y;
            const double Z = Seabed(X, Y) - 18.0;
            if (RibsMesh)
            {
                AStaticMeshActor* Ribs = PlaceMesh(World, RibsMesh, FVector(X, Y, Z),
                    FVector(1.15f), FRotator(3.f, i * 74.f - 25.f, (i % 2 == 0) ? 9.f : -8.f), true);
                ApplyMaterial(Ribs, ShipwreckHullMatPath);
                AbyssPropActors.Add(Ribs);
            }
            if (Kelp)
            {
                AStaticMeshActor* K = PlaceMesh(World, Kelp, FVector(X + 115.0, Y - 90.0, Z + 5.0),
                    ScaleToSize(Kelp, FVector(165, 165, 360)), FRotator(0.f, i * 52.f, 0.f), false);
                ApplyMaterial(K, KelpMat);
                AbyssPropActors.Add(K);
            }
            if (Stag)
            {
                AStaticMeshActor* C = PlaceMesh(World, Stag, FVector(X - 80.0, Y + 85.0, Z + 18.0),
                    ScaleToSize(Stag, FVector(150, 150, 165)), FRotator(0.f, i * 41.f, 0.f), false);
                ApplyMaterial(C, (i % 2 == 0) ? AquaMat : VioletMat);
                AbyssPropActors.Add(C);
            }
        }
    }
    else if (ActiveMap == ENurseryMap::MangroveNursery)
    {
        // Map 4 (#147): Sunlit Tropical Mangrove Root Cathedrals + Emerald Seagrass Nursery Meadows + Golden Sunbeams!
        UStaticMesh* RootMesh = LoadObject<UStaticMesh>(nullptr, MangroveRootPath);
        UStaticMesh* GrassMesh = FindMesh(TEXT("/Game/Imported/Reef/seagrass_tuft.seagrass_tuft"),
            TEXT("/Game/Imported/Reef/Seagrass.Seagrass"));
        UStaticMesh* BeamMesh = LoadObject<UStaticMesh>(nullptr, SunbeamMeshPath);
        const TCHAR* KelpMat = TEXT("/Game/Imported/Materials/M_NurseryKelp.M_NurseryKelp");

        // Keep a wide sunlit swim corridor & Title Showcase sightline clear around HuntStart (-820, -410)!
        const FVector2D MangroveSites[] = {
            {340, 140}, {560, 280}, {-480, 180}, {320, -460}, {-240, 480}, {880, -180},
            {240, 740}, {-920, 380}, {1280, 440}, {1120, -820}, {-1420, -980}, {420, -960}
        };
        for (int32 i = 0; i < UE_ARRAY_COUNT(MangroveSites); ++i)
        {
            const double X = MangroveSites[i].X;
            const double Y = MangroveSites[i].Y;
            const double BaseZ = Seabed(X, Y);
            const float ScaleXY = 0.92f + (i % 3) * 0.16f;
            const float ScaleZ = FMath::Clamp(static_cast<float>((-BaseZ + 110.0) / 520.0), 0.95f, 1.55f);
            if (RootMesh)
            {
                AStaticMeshActor* Roots = PlaceMesh(World, RootMesh, FVector(X, Y, BaseZ - 14.0),
                    FVector(ScaleXY, ScaleXY, ScaleZ), FRotator(0.f, i * 49.f, 0.f), true);
                ApplyMaterial(Roots, MangroveBarkMatPath);
                AbyssPropActors.Add(Roots);
            }
            if (GrassMesh)
            {
                AStaticMeshActor* Grass = PlaceMesh(World, GrassMesh, FVector(X + 95.0, Y - 75.0, BaseZ - 6.0),
                    FVector(1.55f, 1.55f, 1.35f), FRotator(0.f, i * 71.f, 0.f), false);
                ApplyMaterial(Grass, KelpMat);
                AbyssPropActors.Add(Grass);
            }
            if (BeamMesh && i < 7)
            {
                AStaticMeshActor* Shaft = PlaceMesh(World, BeamMesh, FVector(X + 60.0, Y + 50.0, -30.0),
                    FVector(1.10f, 1.10f, 0.92f), FRotator(14.f, -24.f, 0.f), false);
                ApplyMaterial(Shaft, GodRayMaterialPath);
                AbyssPropActors.Add(Shaft);
            }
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

FVector ANurseryPreviewMode::FindNearestCoralCover(const FVector& FromPos, const FVector& AvoidPos) const
{
    if (CoralCoverSites.Num() == 0)
        return FromPos + (FromPos - AvoidPos).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector) * 320.0;

    const FVector EscapeDir = (FromPos - AvoidPos).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
    double BestScore = DBL_MAX;
    FVector BestSite = CoralCoverSites[0];
    for (const FVector& Site : CoralCoverSites)
    {
        const FVector ToSite = Site - FromPos;
        const double DistSq = ToSite.SizeSquared();
        if (DistSq < FMath::Square(45.0))
            continue;
        const double AlignAway = FVector::DotProduct(ToSite.GetSafeNormal(), EscapeDir);
        // Strongly prefer coral cover that lies AWAY from the pursuing predator!
        const double Penalty = AlignAway < 0.0 ? 4.0 : (1.6 - AlignAway * 0.75);
        const double Score = FMath::Sqrt(DistSq) * Penalty;
        if (Score < BestScore)
        {
            BestScore = Score;
            BestSite = Site;
        }
    }
    return BestSite;
}

void ANurseryPreviewMode::AdvanceSchool(float DeltaSeconds, ANurserySwimmer* Player)
{
    bPlayerThreatened = false;
    ActivePlayerStrikersThisFrame = 0;
    const float Time = GetWorld()->GetTimeSeconds();
    const bool bPlayerIsPredator = Player && (!Player->IsClownfish() || Player->IsOvergrowthActive());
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

        if (Fish.bApexBoss)
        {
            AdvanceApexBoss(Fish, DeltaSeconds, Player);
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
            if (Distance > FMath::Square(320.))
                continue;
            Centre += Offset;
            Alignment += Other.Heading;
            ++Neighbours;
            // Wider, breathable natural school spacing (104cm) so fish fan out into liquid ribbons instead of clumping!
            if (Distance < FMath::Square(104.))
                Separation -= Offset.GetSafeNormal() * FMath::Square(1.0 - FMath::Sqrt(Distance) / 104.0) * 1.45;
        }

        // Part smoothly around the 8.8m Whale Shark if the Leviathan glides through the school!
        if (const AStaticMeshActor* Giant = WhaleSharkActor.Get())
        {
            const FVector FromGiant = Position - Giant->GetActorLocation();
            if (FromGiant.SizeSquared() < FMath::Square(560.0))
                Separation += FromGiant.GetSafeNormal() * 1.6;
        }

        // Phase 1 (#157): Marine-Biology Prey State Machine (ForageCoral / SchoolCruise / AlertFreeze / SeekCoralCover)
        // Replaces sterile fixed mathematical figure-8 loops with organic reef foraging & intelligent coral-cover fleeing!
        Fish.StateTimer = FMath::Max(0.f, Fish.StateTimer - DeltaSeconds);
        const double PlayerDistSq = bPlayerIsPredator ? FVector::DistSquared(PlayerLocation, Position) : DBL_MAX;

        if (bFlee)
        {
            Fish.AIState = EFishAIState::SeekCoralCover;
            Fish.StateTimer = 1.2f;
        }
        else if (bPlayerIsPredator && PlayerDistSq < FMath::Square(430.0) && PlayerDistSq > FMath::Square(310.0)
            && !BlocksSight(Position, PlayerLocation))
        {
            // AlertFreeze: medium watch zone — pause briefly & orient warily toward the stalking predator!
            Fish.AIState = EFishAIState::AlertFreeze;
            Fish.LastThreatPosition = PlayerLocation;
            Fish.StateTimer = 0.45f;
        }
        else if (Fish.AIState == EFishAIState::SeekCoralCover || Fish.AIState == EFishAIState::AlertFreeze || Fish.StateTimer <= 0.f)
        {
            // Alternate naturally between foraging around real reef coral heads and sunlit reef cruising!
            const bool bPickForage = (CoralCoverSites.Num() > 0)
                && (Fish.AIState == EFishAIState::SchoolCruise || FMath::Fmod(Time * 0.23f + Fish.Phase + Fish.School * 0.7f, 1.0f) < 0.46f);
            if (bPickForage)
            {
                Fish.AIState = EFishAIState::ForageCoral;
                Fish.StateTimer = 4.5f + FMath::Fmod(Fish.Phase * 2.1f, 3.5f);
                // Pick a real coral head near this school's home reef!
                double BestCoralSq = DBL_MAX;
                FVector BestCoral = Fish.Home;
                for (int32 CIdx = 0; CIdx < CoralCoverSites.Num(); ++CIdx)
                {
                    const FVector& C = CoralCoverSites[CIdx];
                    const double DSq = FVector::DistSquared(C, Fish.Home)
                        + FMath::Square(180.0 * FMath::Sin(Time * 0.17 + CIdx + Fish.School));
                    if (DSq < BestCoralSq)
                    {
                        BestCoralSq = DSq;
                        BestCoral = C;
                    }
                }
                Fish.ForageSpot = BestCoral + FVector(
                    FMath::Cos(Fish.Phase * 3.1f + Time * 0.4f) * 85.0,
                    FMath::Sin(Fish.Phase * 2.7f + Time * 0.4f) * 85.0,
                    FMath::Sin(Fish.Phase * 1.9f) * 32.0);
            }
            else
            {
                Fish.AIState = EFishAIState::SchoolCruise;
                Fish.StateTimer = 5.5f + FMath::Fmod(Fish.Phase * 1.7f, 4.0f);
            }
        }

        FVector Direction = Fish.Heading * 0.55 + Separation * 1.18;
        float DesiredSpeed = Profile.SwimSpeedCm;
        float DesiredTurn = 2.9f;

        if (Fish.AIState == EFishAIState::SeekCoralCover)
        {
            const FVector Escape = (Position - Fish.LastThreatPosition).GetSafeNormal();
            const FVector Cover = FindNearestCoralCover(Position, Fish.LastThreatPosition);
            const FVector ToCover = (Cover - Position).GetSafeNormal(UE_SMALL_NUMBER, Escape);
            // Always prioritize opening distance away from the predator while curving into real coral cover!
            Direction = Escape * 2.35 + ToCover * 0.85 + Separation * 0.65;
            DesiredSpeed = Profile.FleeSpeedCm;
            DesiredTurn = 6.2f;
        }
        else if (Fish.AIState == EFishAIState::AlertFreeze)
        {
            const FVector WatchDir = (Fish.LastThreatPosition - Position).GetSafeNormal(UE_SMALL_NUMBER, Fish.Heading);
            Direction = WatchDir * 0.8 + Separation * 0.6;
            DesiredSpeed = Profile.SwimSpeedCm * 0.34f;
            DesiredTurn = 4.6f;
        }
        else if (Fish.AIState == EFishAIState::ForageCoral)
        {
            // Gentle pecking/hovering orbit right over a sunlit coral head
            const FVector PeckOffset(
                42.0 * FMath::Cos(Time * 0.9f + Fish.Phase),
                42.0 * FMath::Sin(Time * 0.85f + Fish.Phase),
                18.0 * FMath::Sin(Time * 1.3f + Fish.Phase));
            const FVector ToForage = (Fish.ForageSpot + PeckOffset) - Position;
            const float DistF = static_cast<float>(ToForage.Size());
            Direction = ToForage.GetSafeNormal(UE_SMALL_NUMBER, Fish.Heading) * FMath::Clamp(DistF / 120.f, 0.25f, 1.1f)
                + Separation * 1.25 + Fish.Heading * 0.35;
            if (Neighbours > 0)
                Direction += Alignment.GetSafeNormal() * 0.55;
            DesiredSpeed = Profile.SwimSpeedCm * FMath::Lerp(0.46f, 0.82f, FMath::Clamp(DistF / 240.f, 0.f, 1.f));
            DesiredTurn = 3.4f;
        }
        else
        {
            // SchoolCruise: sweeping sunlit shallow-reef cruising ribbon with strong school cohesion
            const float Phase = Time * .30f + Fish.School * 1.4f;
            const double OrbitScale = Fish.Species == ENurserySpecies::JuvenileChromis ? 0.35 : 1.30;
            const FVector Lure = Fish.Home + FVector(
                265 * OrbitScale * FMath::Sin(Phase),
                210 * OrbitScale * FMath::Sin(Phase * 2.0f) * 0.60 + 115 * OrbitScale * FMath::Cos(Phase),
                46 * OrbitScale * FMath::Sin(Phase * 0.9f + Fish.Phase * 0.4f));
            const FVector ToLure = Lure - Position;
            const float LureWeight = FMath::Clamp(ToLure.Size() / 220.f, 0.25f, 1.15f);
            Direction = ToLure.GetSafeNormal() * LureWeight + Separation * 1.18 + Fish.Heading * 0.55;
            if (Neighbours > 0)
                Direction += (Centre / Neighbours).GetSafeNormal() * .35 + Alignment.GetSafeNormal() * 1.15;
            DesiredSpeed = Profile.SwimSpeedCm;
            DesiredTurn = 2.9f;
        }

        // Marine-biology depth band: Chromis live across sunlit shallow coral shelves (Floor + 48 .. -58cm)
        MoveReefFish(Fish, Direction.GetSafeNormal(), DesiredSpeed,
            DeltaSeconds, DesiredTurn, 12.f, 48.0, -58.0, 6.f);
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
    TestPlayer->ApplyPredatorDamage(TestPlayer->GetMaxHealth(), TEXT("Rival Grouper"), TEXT("ปลาเก๋าแดงเจ้าถิ่น"));
    const bool bDeathScreenEntered = IsPlayerDead() && TestPlayer->GetHealth() <= 0.f
        && GetDeathKillerName(false) == TEXT("Rival Grouper");
    RespawnAfterDeath(TestPlayer);
    const bool bFreshLife = bDeathScreenEntered && !IsPlayerDead()
        && TestPlayer->GetStage() == 1 && TestPlayer->GetGut() == 0.f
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
    const bool bSnowOk = MarineSnowMesh.IsValid() && MarineSnowMesh->GetInstanceCount() >= 2000 && SnowOffsets.Num() >= 2000;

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

    // 15. Verify Subnautica-2 PBR Assets, Natural Biomechanics, Big-Fish Solid Push-Out, Oriented Bite & Whale Shark Ecology!
    const bool bHasSubnauticaAssets =
        LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Imported/Reef/reef_boulder_craggy.reef_boulder_craggy")) != nullptr
        && LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Imported/Reef/reef_arch_karst.reef_arch_karst")) != nullptr
        && LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Imported/Reef/coral_table_tiered.coral_table_tiered")) != nullptr
        && LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Imported/Reef/coral_brain_ribbed.coral_brain_ribbed")) != nullptr
        && LoadObject<UStaticMesh>(nullptr, PlanktonMeshPath) != nullptr
        && LoadObject<UStaticMesh>(nullptr, SunbeamMeshPath) != nullptr
        && LoadObject<UMaterialInterface>(nullptr, BubbleMaterialPath) != nullptr
        && LoadObject<UMaterialInterface>(nullptr, GodRayMaterialPath) != nullptr;

    // Whale Shark solid body deflection + slipstream + bite deflection!
    bool bWhaleSolid = false, bWhaleSlip = false, bWhaleDeflect = false;
    if (AStaticMeshActor* Giant = WhaleSharkActor.Get())
    {
        const FVector SavedGiantPos = Giant->GetActorLocation();
        const FVector GiantCenter(-2800.0, 2900.0, -320.0);
        Giant->SetActorLocation(GiantCenter);
        TestPlayer->ResetToStart(GiantCenter + FVector(0.0, 20.0, -10.0), EPlayerSpecies::Clownfish);
        EnforceBigFishCollisions(0.05f, TestPlayer);
        bWhaleSolid = FVector::Dist(TestPlayer->GetActorLocation(), GiantCenter) > 45.0;
        bWhaleSlip = TestPlayer->IsInWhaleSlipstream();
        const FVector RightOfGiant = FVector::CrossProduct(FVector::UpVector, WhaleSharkForward).GetSafeNormal();
        TestPlayer->SetActorLocation(GiantCenter + RightOfGiant * 210.0);
        ResolvePlayerBite(TestPlayer, GiantCenter + RightOfGiant * 170.0, -RightOfGiant);
        bWhaleDeflect = TestPlayer->GetLeviathanDeflectTime() > 0.f;
        Giant->SetActorLocation(SavedGiantPos);
    }

    // Blacktip Reef Shark solid push-out + oriented head-segment bite hit + AI natural TurnBend/BankRoll!
    bool bBigFishSolid = false, bBigFishHeadBite = false, bNaturalKinematics = false;
    for (int32 idx = 0; idx < ReefFish.Num(); ++idx)
    {
        if (ReefFish[idx].Species == ENurserySpecies::ReefShark && ReefFish[idx].Actor.IsValid())
        {
            FReefFish& SharkFish = ReefFish[idx];
            const FVector OpenTest(-2600.0, 2900.0, -320.0);
            SharkFish.Actor->SetActorLocation(OpenTest);
            SharkFish.Heading = FVector::ForwardVector;
            SharkFish.TurnBend = 0.f;
            SharkFish.BankRoll = 0.f;
            // Turn 90 deg right -> verify natural spine TurnBend, banking Roll, and integrated SwimPhase!
            MoveReefFish(SharkFish, FVector::RightVector, 220.f, 0.05f, 3.2f, 32.f, 110.0, -105.0, 4.5f);
            bNaturalKinematics = FMath::Abs(SharkFish.TurnBend) > 0.05f && FMath::Abs(SharkFish.BankRoll) > 0.5f;

            // Place player overlapping shark flank -> EnforceBigFishCollisions must push player outside!
            const FVector SPos = SharkFish.Actor->GetActorLocation();
            TestPlayer->ResetToStart(SPos + FVector(0.0, 12.0, 0.0), EPlayerSpecies::CoralHind);
            EnforceBigFishCollisions(0.05f, TestPlayer);
            bBigFishSolid = FVector::Dist(TestPlayer->GetActorLocation(), SPos) > 25.0;

            // Bite shark right near its HEAD (+90cm forward of center pivot) -> oriented spine check must connect!
            const FVector HeadPos = SPos + SharkFish.Heading.GetSafeNormal() * 90.0;
            const FVector RightOfHead = FVector::CrossProduct(FVector::UpVector, SharkFish.Heading).GetSafeNormal();
            TestPlayer->SetActorLocation(HeadPos + RightOfHead * 115.0);
            const int32 HpBefore = SharkFish.Health;
            bBigFishHeadBite = ResolvePlayerBite(TestPlayer, HeadPos + RightOfHead * 75.0, -RightOfHead)
                && SharkFish.Health < HpBefore;
            break;
        }
    }
    const bool bSubnauticaBiomech = bHasSubnauticaAssets && bWhaleSolid && bWhaleSlip && bWhaleDeflect
        && bBigFishSolid && bBigFishHeadBite && bNaturalKinematics;
    UE_LOG(LogTemp, Display,
        TEXT("NURSERY_SUBNAUTICA_BIOMECHANICS (assets=%d, whaleSolid=%d, slipstream=%d, deflect=%d, bigSolid=%d, headBite=%d, kinematics=%d)"),
        bHasSubnauticaAssets, bWhaleSolid, bWhaleSlip, bWhaleDeflect, bBigFishSolid, bBigFishHeadBite, bNaturalKinematics);

    // 16. Verify AAA Polish: Hollow Karst Arch Swim-Through, Strict Gameplay Lock, Rebindable Keybinds, Sleek Chromis & Shark Cruiser!
    FHitResult ArchHit;
    FCollisionQueryParams ArchQuery(SCENE_QUERY_STAT(NurseryKarstArchSmoke), false, TestPlayer);
    const FVector ArchStart = FirstArchCenter - FirstArchThroughDir * 240.0;
    const FVector ArchEnd = FirstArchCenter + FirstArchThroughDir * 240.0;
    const bool bArchPassable = !FirstArchCenter.IsZero()
        && !GetWorld()->SweepSingleByChannel(ArchHit, ArchStart, ArchEnd, FQuat::Identity, ECC_WorldStatic,
            FCollisionShape::MakeSphere(52.f), ArchQuery);
    const FVector ArchPillarAxis = FVector::CrossProduct(FVector::UpVector, FirstArchThroughDir).GetSafeNormal();
    const FVector PillarProbeA = FirstArchCenter + ArchPillarAxis * 220.0 - FirstArchThroughDir * 180.0;
    const FVector PillarProbeB = FirstArchCenter + ArchPillarAxis * 220.0 + FirstArchThroughDir * 180.0;
    const bool bArchPillarSolid = !FirstArchCenter.IsZero()
        && GetWorld()->SweepSingleByChannel(ArchHit, PillarProbeA, PillarProbeB, FQuat::Identity, ECC_WorldStatic,
            FCollisionShape::MakeSphere(42.f), ArchQuery);

    // Strict gameplay lock: player input CANNOT change fish/map/mode while Playing; ONLY on Main Hub (Title)!
    SessionState = ENurserySessionState::Playing;
    const bool bLockedPlaying = !TestPlayer->TryInputSwitchSpecies()
        && !TestPlayer->TryInputCycleMode()
        && !TestPlayer->TryInputCycleMap();
    SessionState = ENurserySessionState::Title;
    const bool bUnlockedHub = TestPlayer->TryInputSwitchSpecies();
    const bool bPlayLockOk = bLockedPlaying && bUnlockedHub;

    // Rebindable keybind round-trip check
    SetKeybind(ENurseryKeyAction::Ability, EKeys::Q);
    const bool bReboundQ = GetKeybind(ENurseryKeyAction::Ability) == EKeys::Q
        && GetKeybindLabel(ENurseryKeyAction::Ability) == TEXT("Q");
    ResetDefaultKeybinds();
    const bool bResetE = GetKeybind(ENurseryKeyAction::Ability) == EKeys::E;
    const bool bKeybindsOk = bReboundQ && bResetE;

    // New sleek Chromis mesh & 1024px spectral ocean wave normal map loaded!
    const bool bNewVisualAssets = LoadObject<UStaticMesh>(nullptr, ChromisMeshPath) != nullptr
        && LoadObject<UTexture2D>(nullptr, TEXT("/Game/Imported/Reef/Textures/T_WaterWave_Normal.T_WaterWave_Normal")) != nullptr;

    // Reef Shark obligate cruiser never drops to dead stop even during attack windup!
    bool bSharkCruiserOk = false;
    for (FReefFish& F : ReefFish)
    {
        if (F.Species == ENurserySpecies::ReefShark && F.Actor.IsValid())
        {
            const FVector SPos(-2400.0, 2700.0, -320.0);
            F.Actor->SetActorLocation(SPos);
            F.Heading = FVector::ForwardVector;
            F.StrikeWindup = 0.25f;
            F.StrikeTime = 0.f;
            F.AttackCooldown = 0.f;
            TestPlayer->ResetToStart(SPos + FVector(190.0, 0.0, 0.0), EPlayerSpecies::CoralHind);
            AdvanceOpenPredator(F, 0.05f, TestPlayer);
            bSharkCruiserOk = F.SmoothedSpeed >= 155.f;
            break;
        }
    }

    const bool bAaaPolish = bArchPassable && bArchPillarSolid && bPlayLockOk && bKeybindsOk && bNewVisualAssets && bSharkCruiserOk;
    UE_LOG(LogTemp, Display,
        TEXT("NURSERY_AAA_POLISH (archPass=%d, archSolid=%d, playLock=%d, keybinds=%d, chromis=%d, sharkCruise=%d)"),
        bArchPassable, bArchPillarSolid, bPlayLockOk, bKeybindsOk, bNewVisualAssets, bSharkCruiserOk);

    // 17. Verify AAA 2-Layer Chill Hub V2: Sanctuary/Loadout/Codex Views, 360 Turntable, Bokeh DOF, Audio/Sens Settings & Key Conflict Check!
    SessionState = ENurserySessionState::Title;
    SetHubView(ENurseryHubView::Loadout);
    const bool bViewsOk = GetHubView() == ENurseryHubView::Loadout;
    SetHubView(ENurseryHubView::Codex);
    SetCodexIndex(6);
    const bool bCodexOk = GetHubView() == ENurseryHubView::Codex && GetCodexIndex() == 6;
    SetHubView(ENurseryHubView::Home);

    TestPlayer->ResetHubOrbit();
    TestPlayer->AddHubOrbitInput(45.f, 10.f);
    TestPlayer->AddHubZoomInput(2.f);
    const bool bTurntableOk = FMath::IsNearlyEqual(TestPlayer->GetHubYawOffset(), 45.f, 0.5f)
        && TestPlayer->GetHubZoomMult() < 0.9f;
    TestPlayer->TickActor(0.8f, LEVELTICK_All, TestPlayer->PrimaryActorTick);
    const bool bDofOnTitle = TestPlayer->IsHubDofActive();
    SessionState = ENurserySessionState::Playing;
    TestPlayer->TickActor(1.0f, LEVELTICK_All, TestPlayer->PrimaryActorTick);
    const bool bDofOffPlay = !TestPlayer->IsHubDofActive();
    SessionState = ENurserySessionState::Title;

    SetMasterVolume(0.75f);
    SetAmbienceVolume(0.65f);
    SetSfxVolume(0.80f);
    SetMouseSensitivity(1.4f);
    SetInvertLookY(true);
    const bool bSettingsOk = FMath::IsNearlyEqual(GetMasterVolume(), 0.75f, 0.01f)
        && FMath::IsNearlyEqual(GetMouseSensitivity(), 1.4f, 0.01f)
        && IsInvertLookY();
    SetMasterVolume(1.0f);
    SetAmbienceVolume(0.85f);
    SetSfxVolume(0.90f);
    SetMouseSensitivity(1.0f);
    SetInvertLookY(false);

    // Verify duplicate key conflict warning triggers cleanly and clears on ResetDefaults!
    SetKeybind(ENurseryKeyAction::Ability, EKeys::W);
    const bool bConflictDetected = HasKeybindConflict(ENurseryKeyAction::Ability)
        && HasKeybindConflict(ENurseryKeyAction::SwimForward)
        && !GetLastConflictNotice().IsEmpty();
    ResetDefaultKeybinds();
    const bool bConflictCleared = !HasKeybindConflict(ENurseryKeyAction::Ability);

    const bool bHubV2Ok = bViewsOk && bCodexOk && bTurntableOk && bDofOnTitle && bDofOffPlay
        && bSettingsOk && bConflictDetected && bConflictCleared;
    UE_LOG(LogTemp, Display,
        TEXT("NURSERY_AAA_HUB_V2 (views=%d, codex=%d, turntable=%d, dofTitle=%d, dofPlayOff=%d, settings=%d, conflict=%d)"),
        bViewsOk, bCodexOk, bTurntableOk, bDofOnTitle, bDofOffPlay, bSettingsOk, bConflictDetected && bConflictCleared);

    // 18. Verify Open Launch Issues #59 (HitStop+Shake), #66 (Ocean Events), #75 (Survival), #80 (3 Difficulties), #90 (Graphics Quality)!
    SetDifficulty(ENurseryDifficulty::Chill);
    const bool bChillOk = GetDifficultyDamageMult() < 0.75f && GetDifficultyRecoveryMult() > 1.2f;
    SetDifficulty(ENurseryDifficulty::Apex);
    const bool bApexOk = GetDifficultyDamageMult() > 1.25f && GetDifficultySpeedMult() > 1.1f;
    SetDifficulty(ENurseryDifficulty::Normal);
    const bool bDiffOk = bChillOk && bApexOk && FMath::IsNearlyEqual(GetDifficultyDamageMult(), 1.0f);

    SetScreenShakeEnabled(false);
    TestPlayer->TriggerImpactShake(1.f);
    const bool bShakeToggleOff = TestPlayer->GetImpactShakeTime() <= 0.f;
    SetScreenShakeEnabled(true);
    TestPlayer->TriggerImpactShake(1.f);
    const bool bShakeToggleOn = TestPlayer->GetImpactShakeTime() > 0.f;
    SetHitStopEnabled(false);
    const bool bHitStopToggle = !IsHitStopEnabled();
    SetHitStopEnabled(true);
    const bool bFeedbackOk = bShakeToggleOff && bShakeToggleOn && bHitStopToggle;

    // #75 Survival Mode: 1 life (death screen + bRoundLost=true) & tracks BestSurvivalSeconds!
    SetDiveMode(TestPlayer, ENurseryDiveMode::Survival);
    AdvanceTimedClock(42.f, TestPlayer);
    TestPlayer->ApplyPredatorDamage(999.f, TEXT("Blacktip Reef Shark"), TEXT("ฉลามครีบดำ"));
    const bool bSurvivalOk = bRoundLost && IsPlayerDead() && GetBestSurvivalSeconds() >= 41.f && TestPlayer->GetHealth() <= 0.f;
    SetDiveMode(TestPlayer, ENurseryDiveMode::FreeSwim);

    // #66 Dynamic Ocean Events: Migration, Giant Carcass & Shark Raid!
    const int32 FishBeforeEv = ReefFish.Num();
    TriggerOceanEvent(EOceanEventKind::ChromisMigration, TestPlayer);
    const bool bMigOk = ReefFish.Num() >= FishBeforeEv + 8 && GetOceanEventBannerTime() > 0.f;
    const int32 MorselsBeforeEv = Morsels.Num();
    TriggerOceanEvent(EOceanEventKind::GiantCarcass, TestPlayer);
    const bool bCarcOk = Morsels.Num() >= MorselsBeforeEv + 6;
    const int32 FishBeforeRaid = ReefFish.Num();
    TriggerOceanEvent(EOceanEventKind::SharkRaid, TestPlayer);
    const bool bRaidOk = ReefFish.Num() == FishBeforeRaid + 1;
    const bool bEventsOk = bMigOk && bCarcOk && bRaidOk;

    // #90 Graphics Quality Low / Medium / High profiles!
    SetGraphicsQuality(0);
    const bool bLowQ = GetGraphicsQuality() == 0;
    CycleGraphicsQuality();
    const bool bMedQ = GetGraphicsQuality() == 1;
    SetGraphicsQuality(2);
    const bool bQualityOk = bLowQ && bMedQ && GetGraphicsQuality() == 2;

    const bool bLaunchIssuesOk = bDiffOk && bFeedbackOk && bSurvivalOk && bEventsOk && bQualityOk;
    UE_LOG(LogTemp, Display,
        TEXT("NURSERY_LAUNCH_ISSUES (diff=%d, shakeHitStop=%d, survival=%d, events=%d, quality=%d)"),
        bDiffOk, bFeedbackOk, bSurvivalOk, bEventsOk, bQualityOk);

    // 19. Verify AAA Phase A Retention Core (#132-#139 + #49, #61, #92): Frenzy, Evolution Lab, Contracts, Dive Report, Codex Discovery, Tutorial & Photo Mode!
    SwitchPlayerSpecies(TestPlayer, EPlayerSpecies::CoralHind);
    SetDiveMode(TestPlayer, ENurseryDiveMode::FreeSwim);
    StartDive(TestPlayer);
    const int32 BaseDmg = TestPlayer->GetBiteDamage();
    TestPlayer->RegisterComboHit(true);
    TestPlayer->RegisterComboHit(true);
    TestPlayer->RegisterComboHit(true);
    const bool bFrenzyOk = TestPlayer->IsFrenzyActive()
        && TestPlayer->GetBiteDamage() > BaseDmg
        && TestPlayer->GetMaxComboThisDive() >= 6
        && TestPlayer->GetFrenzyCountThisDive() >= 1;

    FMemory::Memzero(EvolutionLevels, sizeof(EvolutionLevels));
    UnlockedAchievementsMask |= (1ULL << static_cast<uint8>(EAchievementId::FirstEvolution));
    Pearls = 120;
    const bool bBuyVit = PurchaseEvolution(EPlayerSpecies::CoralHind, EEvolutionStat::Vitality, TestPlayer);
    const bool bBuyJaw = PurchaseEvolution(EPlayerSpecies::CoralHind, EEvolutionStat::Jaw, TestPlayer);
    const bool bUpgradesOk = bBuyVit && bBuyJaw && Pearls == 60
        && GetEvolutionVitalityMult(EPlayerSpecies::CoralHind) > 1.07f
        && GetEvolutionJawMult(EPlayerSpecies::CoralHind) > 1.06f
        && TestPlayer->GetMaxHealth() > 107.f;

    GenerateDiveContracts(EPlayerSpecies::CoralHind, ENurseryDiveMode::FreeSwim);
    const bool bHas3Contracts = ActiveContracts.Num() == 3;
    if (bHas3Contracts)
        AdvanceContract(ActiveContracts[0].Kind, ActiveContracts[0].Target, true);
    const bool bContractsOk = bHas3Contracts && ActiveContracts[0].bCompleted && DiveContractPearls > 0;

    DiscoveredSpeciesMask = 1;
    const bool bDiscNew = DiscoverCodexSpecies(5, true);
    const bool bDiscDup = !DiscoverCodexSpecies(5, true);
    const bool bDiscoveryOk = bDiscNew && bDiscDup && IsCodexSpeciesDiscovered(5)
        && GetDiscoveredSpeciesCount() == 2 && DiveDiscoveryPearls >= 25 && DiscoveryBannerTime > 0.f;

    ResetTutorial();
    NotifyTutorialSwim(300.f);
    NotifyTutorialSprint(0.6f);
    NotifyTutorialBite();
    NotifyTutorialSwallow();
    NotifyTutorialAbility();
    const bool bTutorialOk = IsTutorialCompleted() && DiveTutorialPearls >= 40;

    SessionState = ENurserySessionState::Playing;
    TogglePhotoMode(TestPlayer);
    const bool bPhotoEntered = IsPhotoModeActive();
    TogglePhotoDof();
    const bool bPhotoDofToggled = !IsPhotoDofEnabled();
    TogglePhotoDof();
    TriggerPhotoCapture();
    const bool bPhotoShot = GetPhotoFlashAlpha() > 0.f && GetPhotoSavedToastTime() > 0.f;
    TogglePhotoMode(TestPlayer);
    const bool bPhotoOk = bPhotoEntered && bPhotoDofToggled && bPhotoShot && !IsPhotoModeActive();

    const int32 PearlsBeforeReport = Pearls;
    bDiveBanked = false;
    DiveElapsedSeconds = 65.f;
    DiveAccumulatedKills = 4;
    EndDiveToReport(TestPlayer, true, false);
    const bool bReportOk = GetHubView() == ENurseryHubView::DiveReport
        && GetLastDiveReport().bValid
        && GetLastDiveReport().TotalPearls > 0
        && Pearls == PearlsBeforeReport + GetLastDiveReport().TotalPearls;
    SetHubView(ENurseryHubView::Home);

    const bool bAaaRetentionOk = bFrenzyOk && bUpgradesOk && bContractsOk && bReportOk && bDiscoveryOk && bTutorialOk && bPhotoOk;
    UE_LOG(LogTemp, Display,
        TEXT("NURSERY_AAA_RETENTION (frenzy=%d, upgrades=%d, contracts=%d, report=%d, discovery=%d, tutorial=%d, photo=%d)"),
        bFrenzyOk, bUpgradesOk, bContractsOk, bReportOk, bDiscoveryOk, bTutorialOk, bPhotoOk);

    // 20. Verify AAA Phase B Visual Overhaul (#140-#145): 181x181 Seabed, Living Anemones, Fixed Foliage, 800-Fish Mass Boids, Day/Night Bioluminescence & MPC Volumetrics!
    const bool bSeabedAssetOk = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Imported/Materials/M_NurseryReefSand.M_NurseryReefSand")) != nullptr;
    const bool bAnemoneOk = LoadObject<UStaticMesh>(nullptr, AnemoneMeshPath) != nullptr
        && LoadObject<UMaterialInterface>(nullptr, AnemoneMaterialPath) != nullptr
        && SpawnedAnemoneCount >= 12;
    const bool bFoliageOk = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Imported/Materials/M_NurseryKelp.M_NurseryKelp")) != nullptr;

    SetGraphicsQuality(2);
    const int32 BoidsHigh = GetActiveMassBoidsCount();
    SetGraphicsQuality(0);
    const int32 BoidsLow = GetActiveMassBoidsCount();
    SetGraphicsQuality(2);
    const FVector BoidPosBefore = MassBoids.Num() > 0 ? MassBoids[0].Position : FVector::ZeroVector;
    AdvanceMassBoidsSchools(0.1f, TestPlayer);
    const bool bBoidsMoved = MassBoids.Num() >= 800 && FVector::DistSquared(BoidPosBefore, MassBoids[0].Position) > 1.0;
    // Regression guard: ensure School 0 stays a true 3D volumetric cloud (not a 1-fish-wide knotted noodle!).
    FBox School0Bounds(ForceInit);
    for (const FMassBoid& B : MassBoids)
        if (B.SchoolId == 0)
            School0Bounds += B.Position;
    const FVector School0Span = School0Bounds.IsValid ? School0Bounds.GetSize() : FVector::ZeroVector;
    const bool bBoidsVolumetric = School0Span.X > 220.0 && School0Span.Y > 200.0 && School0Span.Z > 85.0;
    const bool bBoidsOk = LoadObject<UMaterialInterface>(nullptr, BoidsMaterialPath) != nullptr
        && BoidsHigh == 800 && BoidsLow == 300 && bBoidsMoved && bBoidsVolumetric;

    SetTimeOfDayPreset(ETimeOfDayPreset::SunlitDay);
    UpdateUnderwaterAtmosphere(TestPlayer);
    const float DaySunInt = SunLightComp.IsValid() ? SunLightComp->Intensity : 0.f;
    const bool bDayOk = FMath::IsNearlyZero(GetNightFactor());
    SetTimeOfDayPreset(ETimeOfDayPreset::GoldenDusk);
    const bool bDuskOk = GetDuskFactor() > 0.8f;
    SetTimeOfDayPreset(ETimeOfDayPreset::BiolumNight);
    UpdateUnderwaterAtmosphere(TestPlayer);
    const float NightSunInt = SunLightComp.IsValid() ? SunLightComp->Intensity : 999.f;
    bDiveBanked = false;
    DiveAccumulatedKills = 5;
    BankAndBuildDiveReport(TestPlayer, false, false);
    const bool bNightBonusOk = GetLastDiveReport().NightBonusPearls > 0;
    const bool bDayNightOk = EnvMpc != nullptr && bDayOk && bDuskOk && IsNightDiveActive() && bNightBonusOk;
    const bool bVolumetricsOk = DaySunInt > NightSunInt && FogComp.IsValid();
    SetTimeOfDayPreset(ETimeOfDayPreset::DynamicCycle);

    const bool bAaaVisualsOk = bSeabedAssetOk && bAnemoneOk && bFoliageOk && bBoidsOk && bDayNightOk && bVolumetricsOk;
    UE_LOG(LogTemp, Display,
        TEXT("NURSERY_AAA_VISUALS (seabed=%d, anemone=%d, foliage=%d, boids=%d, dayNight=%d, volumetrics=%d)"),
        bSeabedAssetOk, bAnemoneOk, bFoliageOk, bBoidsOk, bDayNightOk, bVolumetricsOk);

    // 21. Verify AAA Phase C Content & Depth (#146 Apex Bounties, #147 Shipwreck & Mangrove Biomes, #148 Evolution Mutations)!
    const bool bPhaseCAssetsOk = LoadObject<UStaticMesh>(nullptr, ShipwreckHullPath) != nullptr
        && LoadObject<UStaticMesh>(nullptr, ShipwreckRibsPath) != nullptr
        && LoadObject<UStaticMesh>(nullptr, MangroveRootPath) != nullptr
        && LoadObject<UMaterialInterface>(nullptr, ShipwreckHullMatPath) != nullptr
        && LoadObject<UMaterialInterface>(nullptr, MangroveBarkMatPath) != nullptr
        && LoadObject<UMaterialInterface>(nullptr, BossOldScarMatPath) != nullptr
        && LoadObject<UMaterialInterface>(nullptr, BossPhantomMatPath) != nullptr
        && LoadObject<UMaterialInterface>(nullptr, BossIronjawMatPath) != nullptr
        && LoadObject<UMaterialInterface>(nullptr, BossMangroveKingMatPath) != nullptr;

    // #147 Map 3: Sunken Shipwreck + Ironjaw Boss (verify runtime StaticMesh attached on dynamically swapped solid landmarks!)
    SetActiveMap(TestPlayer, ENurseryMap::SunkenShipwreck);
    bool bWreckMeshRendered = false;
    for (const TWeakObjectPtr<AActor>& Prop : AbyssPropActors)
        if (const AStaticMeshActor* SMA = Cast<AStaticMeshActor>(Prop.Get()))
            if (SMA->GetStaticMeshComponent()->GetStaticMesh() && SMA->GetStaticMeshComponent()->GetStaticMesh()->GetName().Contains(TEXT("shipwreck_hull")))
                bWreckMeshRendered = true;
    const bool bShipwreckOk = ActiveMap == ENurseryMap::SunkenShipwreck
        && AbyssPropActors.Num() >= 10
        && bWreckMeshRendered
        && IsActiveBossAlive()
        && ReefFish[ActiveBossIndex].BossId == EApexBossId::Ironjaw;

    // #147 Map 4: Mangrove Nursery + Abundant Juveniles + Mangrove King Boss
    SetActiveMap(TestPlayer, ENurseryMap::MangroveNursery);
    bool bMangroveMeshRendered = false;
    for (const TWeakObjectPtr<AActor>& Prop : AbyssPropActors)
        if (const AStaticMeshActor* SMA = Cast<AStaticMeshActor>(Prop.Get()))
            if (SMA->GetStaticMeshComponent()->GetStaticMesh() && SMA->GetStaticMeshComponent()->GetStaticMesh()->GetName().Contains(TEXT("mangrove_root")))
                bMangroveMeshRendered = true;
    int32 MangroveJuveniles = 0;
    for (const FReefFish& F : ReefFish)
        if (F.Species == ENurserySpecies::JuvenileChromis && !F.bDead)
            ++MangroveJuveniles;
    const bool bMangroveOk = ActiveMap == ENurseryMap::MangroveNursery
        && AbyssPropActors.Num() >= 15
        && bMangroveMeshRendered
        && MangroveJuveniles >= 14
        && IsActiveBossAlive()
        && ReefFish[ActiveBossIndex].BossId == EApexBossId::MangroveKing;

    // #146 Named Apex Bounty Boss Combat: HP bar proximity, Enrage (<50%), Kill -> Bounty Pearls + DefeatedBossesMask!
    SetActiveMap(TestPlayer, ENurseryMap::AndamanLagoon);
    StartDive(TestPlayer);
    const bool bBossSpawned = IsActiveBossAlive() && ReefFish[ActiveBossIndex].BossId == EApexBossId::OldScar;
    bool bBossNearbyOk = false, bBossEnragedOk = false, bBossKilledOk = false;
    if (bBossSpawned)
    {
        FReefFish& Boss = ReefFish[ActiveBossIndex];
        const FVector BossPos = Boss.Actor->GetActorLocation();
        TestPlayer->SetActorLocation(BossPos - FVector(120.0, 0.0, 0.0));
        TestPlayer->SetActorRotation(FRotator::ZeroRotator);
        FString BName, BTitle;
        int32 BCur = 0, BMax = 0;
        bool bEnr = false;
        EApexBossId BId = EApexBossId::None;
        bBossNearbyOk = HasActiveBossNearby(TestPlayer, BName, BTitle, BCur, BMax, bEnr, BId)
            && BId == EApexBossId::OldScar && BMax >= 500;
        Boss.Health = Boss.MaxHealth / 2 - 5;
        AdvanceApexBoss(Boss, 0.05f, TestPlayer);
        bBossEnragedOk = Boss.bBossEnraged;
        Boss.Health = 5;
        const bool bBiteKill = ResolvePlayerBite(TestPlayer, BossPos - FVector(55.0, 0.0, 0.0), FVector::ForwardVector);
        bBossKilledOk = bBiteKill && Boss.bDead && IsBossDefeatedEver(EApexBossId::OldScar)
            && DiveBossesSlain >= 1 && DiveBountyPearls >= 150 && BossBannerTime > 0.f;
    }
    const bool bBossBountyOk = bBossSpawned && bBossNearbyOk && bBossEnragedOk && bBossKilledOk;

    // #148 Evolution Mutations (Cosmetic + Perks: Bio-Luminous, Armored Bone, Abyssal Shadow)
    SwitchPlayerSpecies(TestPlayer, EPlayerSpecies::CoralHind);
    FMemory::Memzero(UnlockedMutationsMask, sizeof(UnlockedMutationsMask));
    FMemory::Memzero(EquippedMutations, sizeof(EquippedMutations));
    Pearls = 500;
    const float BaseJawM = GetEvolutionJawMult(EPlayerSpecies::CoralHind);
    const float BaseVitM = GetEvolutionVitalityMult(EPlayerSpecies::CoralHind);
    const float BaseFinM = GetEvolutionFinsMult(EPlayerSpecies::CoralHind);
    const bool bBuyBio = PurchaseOrEquipMutation(EPlayerSpecies::CoralHind, EEvolutionMutation::BioLuminous, TestPlayer)
        && GetEquippedMutation(EPlayerSpecies::CoralHind) == EEvolutionMutation::BioLuminous
        && GetEvolutionJawMult(EPlayerSpecies::CoralHind) > BaseJawM
        && GetMutationCooldownMult(EPlayerSpecies::CoralHind) < 0.80f;
    const bool bBuyBone = PurchaseOrEquipMutation(EPlayerSpecies::CoralHind, EEvolutionMutation::ArmoredBone, TestPlayer)
        && GetEvolutionVitalityMult(EPlayerSpecies::CoralHind) > BaseVitM
        && GetMutationDamageTakenMult(EPlayerSpecies::CoralHind) < 0.75f;
    const bool bBuyShadow = PurchaseOrEquipMutation(EPlayerSpecies::CoralHind, EEvolutionMutation::AbyssShadow, TestPlayer)
        && GetEvolutionFinsMult(EPlayerSpecies::CoralHind) > BaseFinM
        && GetMutationStealthDetectMult(EPlayerSpecies::CoralHind) < 0.80f;
    UnequipMutation(EPlayerSpecies::CoralHind, TestPlayer);
    const bool bMutationsOk = bBuyBio && bBuyBone && bBuyShadow
        && GetEquippedMutation(EPlayerSpecies::CoralHind) == EEvolutionMutation::None;

    const bool bAaaContentOk = bPhaseCAssetsOk && bShipwreckOk && bMangroveOk && bBossBountyOk && bMutationsOk;
    UE_LOG(LogTemp, Display,
        TEXT("NURSERY_AAA_CONTENT (assets=%d, shipwreck=%d, mangrove=%d, bossBounty=%d, mutations=%d)"),
        bPhaseCAssetsOk, bShipwreckOk, bMangroveOk, bBossBountyOk, bMutationsOk);

    // 22. Verify AAA Phase D Polish & Platform (#149 3D Spatial Audio + Biome Reverb, #150 Haptics, #151 Accessibility, #152 30 Achievements)!
    SetActiveMap(TestPlayer, ENurseryMap::SunkenShipwreck);
    const bool bReverbWreck = NurseryAudio::GetActiveBiomeReverb() == static_cast<uint8>(EBiomeReverbKind::ShipwreckCavern);
    SetActiveMap(TestPlayer, ENurseryMap::MangroveNursery);
    const bool bReverbMangrove = NurseryAudio::GetActiveBiomeReverb() == static_cast<uint8>(EBiomeReverbKind::MangroveShallows);
    SetActiveMap(TestPlayer, ENurseryMap::AndamanLagoon);
    const bool bSpatialReverbOk = bReverbWreck && bReverbMangrove
        && NurseryAudio::GetActiveBiomeReverb() == static_cast<uint8>(EBiomeReverbKind::OpenLagoon);

    SetGamepadHapticsEnabled(false);
    const bool bHapticsOff = !IsGamepadHapticsEnabled();
    SetGamepadHapticsEnabled(true);
    TriggerGamepadHaptics(0.5f, 0.1f, true);
    const bool bHapticsOk = bHapticsOff && IsGamepadHapticsEnabled();

    SetColorblindMode(EColorblindMode::Deuteranopia);
    SetUiTextScale(EUiTextScale::Large);
    SetReducedMotionEnabled(true);
    SetAudioSubtitlesEnabled(true);
    ActiveSubtitles.Reset();
    TestPlayer->SetActorLocation(FVector(0.0, 0.0, -350.0));
    TestPlayer->SetActorRotation(FRotator::ZeroRotator);
    PushDirectionalSubtitle(TEXT("Shark stalking!"), TEXT("ฉลามกำลังสะกดรอย!"), FVector(0.0, -400.0, -350.0), TestPlayer, FLinearColor::Yellow);
    const bool bSubtitleDirOk = ActiveSubtitles.Num() == 1 && ActiveSubtitles[0].Text.Contains(TEXT("LEFT"));
    const bool bAccessOk = GetColorblindMode() == EColorblindMode::Deuteranopia
        && GetUiTextScaleFactor() > 1.12f
        && IsReducedMotionEnabled()
        && bSubtitleDirOk;
    SetColorblindMode(EColorblindMode::Off);
    SetUiTextScale(EUiTextScale::Normal);
    SetReducedMotionEnabled(false);

    UnlockedAchievementsMask = 0;
    const int32 PearlsBeforeAch = Pearls;
    const bool bUnlockFirst = UnlockAchievement(EAchievementId::FirstBlood, true);
    const bool bDupBlocked = !UnlockAchievement(EAchievementId::FirstBlood, true);
    const bool bBonusOk = Pearls == PearlsBeforeAch + 20 && AchievementToastTime > 0.f;
    bool bAll30Named = true;
    for (uint8 a = 0; a < static_cast<uint8>(EAchievementId::Count); ++a)
    {
        if (GetAchievementName(static_cast<EAchievementId>(a), false).IsEmpty()
            || GetAchievementName(static_cast<EAchievementId>(a), true).IsEmpty()
            || GetAchievementDesc(static_cast<EAchievementId>(a), false).IsEmpty())
        {
            bAll30Named = false;
            break;
        }
    }
    SetHubView(ENurseryHubView::Trophies);
    SetTrophyTab(1);
    SetTrophyPage(2);
    const bool bTrophyViewOk = GetHubView() == ENurseryHubView::Trophies && GetTrophyTab() == 1 && GetTrophyPage() == 2;
    SetHubView(ENurseryHubView::Home);
    const bool bAchievementsOk = bUnlockFirst && bDupBlocked && bBonusOk && bAll30Named && bTrophyViewOk
        && GetUnlockedAchievementCount() == 1;

    const bool bAaaPlatformOk = bSpatialReverbOk && bHapticsOk && bAccessOk && bAchievementsOk;
    UE_LOG(LogTemp, Display,
        TEXT("NURSERY_AAA_PLATFORM (spatialReverb=%d, haptics=%d, access=%d, achievements30=%d)"),
        bSpatialReverbOk, bHapticsOk, bAccessOk, bAchievementsOk);

    // 23. Phase 1 (#155-#159) Suite #18: Biteable MassBoids, Aim-Assist, Smooth Skeletal Blend, Marine-Biology AI & Anti-Gank!
    TestPlayer->ResetToStart(GetStartLocationFor(EPlayerSpecies::CoralHind), EPlayerSpecies::CoralHind);
    const bool bSkelBlendOk = TestPlayer->IsUsingSmoothSkeletalBlend();

    bool bMassBoidBiteOk = false;
    bool bAimAssistOk = false;
    if (MassBoids.Num() > 0)
    {
        const FVector SavedBoidPos = MassBoids[0].Position;
        const FVector OpenTestPos(-2800.0, 2900.0, -280.0);
        MassBoids[0].Position = OpenTestPos + FVector(105.0, 0.0, 0.0);
        MassBoids[0].RespawnTimer = 0.f;
        if (MassBoids.Num() > 1)
        {
            MassBoids[1].Position = OpenTestPos + FVector(180.0, 85.0, 0.0);
            MassBoids[1].RespawnTimer = 0.f;
            MassBoids[1].ScatterTimer = 0.f;
        }
        TestPlayer->SetActorLocation(OpenTestPos);
        TestPlayer->SetActorRotation(FRotator::ZeroRotator);
        FVector AssistTarget = FVector::ZeroVector;
        bAimAssistOk = TryFindBiteAssistTarget(TestPlayer, AssistTarget);
        const float GutBefore = TestPlayer->GetGut();
        const bool bBoidHit = ResolvePlayerBite(TestPlayer, TestPlayer->GetMouthLocation(), FVector::ForwardVector);
        const bool bNeighborScattered = MassBoids.Num() <= 1 || MassBoids[1].ScatterTimer > 0.f;
        bMassBoidBiteOk = bBoidHit && MassBoids[0].RespawnTimer > 0.f && TestPlayer->GetGut() > GutBefore && bNeighborScattered;
        MassBoids[0].Position = SavedBoidPos;
        MassBoids[0].RespawnTimer = 0.f;
    }

    const bool bCoralSitesOk = CoralCoverSites.Num() >= 10;
    const FVector CoverPick = FindNearestCoralCover(FVector(0.0, 0.0, -300.0), FVector(500.0, 0.0, -300.0));
    const bool bBioAIOk = bCoralSitesOk && !CoverPick.IsZero();

    // Anti-Gank Token: Stage 1 allows max 1 simultaneous striker; Stage 2+ allows 2.
    TestPlayer->ResetToStart(GetStartLocationFor(EPlayerSpecies::CoralHind), EPlayerSpecies::CoralHind);
    const bool bAntiGankStage1 = GetMaxSimultaneousPredatorStrikers(TestPlayer) == 1;
    TestPlayer->PromoteToStage(2);
    const bool bAntiGankStage2 = GetMaxSimultaneousPredatorStrikers(TestPlayer) == 2;
    const bool bAntiGankOk = bAntiGankStage1 && bAntiGankStage2;

    // AI-vs-AI Food Chain: Open predator locks onto an ambient Chromis when player is absent.
    bool bAiFoodChainOk = false;
    {
        const FVector HuntOrigin(-2600.0, 2600.0, -240.0);
        const int32 TestPreyIdx = SpawnFish(ENurserySpecies::Chromis, HuntOrigin + FVector(190.0, 0.0, 0.0), HuntOrigin, 108, 0.f);
        const int32 TestPredIdx = SpawnFish(ENurserySpecies::Barracuda, HuntOrigin, HuntOrigin, 109, 0.f);
        FVector HuntTgt = FVector::ZeroVector;
        float HuntSpd = 0.f;
        const bool bLockedPrey = AdvancePredatorHuntAI(ReefFish[TestPredIdx], 0.05f, 700.0, HuntTgt, HuntSpd)
            && ReefFish[TestPredIdx].HuntTargetIndex == TestPreyIdx;
        bAiFoodChainOk = bLockedPrey;
        RemoveFish(TestPredIdx);
        ReefFish.Pop();
        RemoveFish(TestPreyIdx);
        ReefFish.Pop();
    }

    const bool bPhase1CoreOk = bMassBoidBiteOk && bAimAssistOk && bSkelBlendOk && bBioAIOk && bAiFoodChainOk && bAntiGankOk;
    UE_LOG(LogTemp, Display,
        TEXT("NURSERY_MASSBOID_BITE_AND_AI (massBoidBite=%d, aimAssist=%d, skelBlend=%d, bioAI=%d, aiFoodChain=%d, antiGank=%d)"),
        bMassBoidBiteOk, bAimAssistOk, bSkelBlendOk, bBioAIOk, bAiFoodChainOk, bAntiGankOk);

    // 24. Phase 2 (#160-#164) Suite #19: 260m Bay, SurfaceSkim, Pure Momentum Breach, Spear Porpoise, Prey-Carry & Anti-Beaching!
    SessionState = ENurserySessionState::Playing;
    TestPlayer->ResetToStart(FVector(0.0, 0.0, -300.0), EPlayerSpecies::CoralHind);
    // 24a. 260m Bay 3-Ring Depth & Soft Return Current
    const double OuterDepthZ = Seabed(11500.0, 0.0);
    TestPlayer->SetActorLocation(FVector(12850.0, 0.0, -400.0));
    TestPlayer->SimulateSurfaceControls(0.f, 0.f, false);
    for (int32 s = 0; s < 10; ++s)
        TestPlayer->TickActor(0.05f, LEVELTICK_All, TestPlayer->PrimaryActorTick);
    const bool bBay260mOk = OuterDepthZ < -1400.0 && TestPlayer->GetActorLocation().X < 12835.0;

    // 24b. Slow upward swim -> SurfaceSkim (+25% stamina recovery) WITHOUT accidental breach!
    const double SurfZNow = NurseryOcean::SampleWaterSurfaceZ(0.0, 0.0, GetWorld()->GetTimeSeconds());
    TestPlayer->ResetToStart(FVector(0.0, 0.0, SurfZNow - 22.0), EPlayerSpecies::CoralHind);
    TestPlayer->RestoreStamina(-50.f);
    const float StamStart = TestPlayer->GetStamina();
    TestPlayer->SimulateSurfaceControls(0.35f, 0.60f, false);
    for (int32 s = 0; s < 12; ++s)
        TestPlayer->TickActor(0.05f, LEVELTICK_All, TestPlayer->PrimaryActorTick);
    const bool bSurfaceSkimOk = TestPlayer->IsSurfaceSkimming()
        && !TestPlayer->IsAirborne()
        && TestPlayer->GetActorLocation().Z >= SurfZNow - 20.0
        && TestPlayer->GetStamina() > StamStart + 14.f;

    // 24c. Pure Momentum Breach -> Airborne apex > 1.9m, ComboTimer frozen in air, arcs down to Spear Re-Entry Boost + Porpoise Chain!
    TestPlayer->ResetToStart(FVector(0.0, 0.0, SurfZNow + 6.0), EPlayerSpecies::CoralHind);
    TestPlayer->RegisterComboHit(false);
    const float ComboAtLaunch = TestPlayer->GetComboTimer();
    TestPlayer->TriggerBreachLaunch(FVector(420.0, 0.0, 620.0), false);
    double UnloadedPeakZ = TestPlayer->GetActorLocation().Z;
    bool bAirborneReached = false;
    bool bComboPreservedInAir = true;
    for (int32 s = 0; s < 70; ++s)
    {
        TestPlayer->TickActor(0.04f, LEVELTICK_All, TestPlayer->PrimaryActorTick);
        UnloadedPeakZ = FMath::Max(UnloadedPeakZ, TestPlayer->GetActorLocation().Z);
        if (TestPlayer->IsAirborne())
        {
            bAirborneReached = true;
            if (TestPlayer->GetComboTimer() < ComboAtLaunch - 0.05f)
                bComboPreservedInAir = false;
        }
        else if (bAirborneReached)
        {
            break; // Re-entered water!
        }
    }
    const bool bBreachArcOk = bAirborneReached && (UnloadedPeakZ > SurfZNow + 190.0) && bComboPreservedInAir;
    const bool bSpearPorpoiseOk = TestPlayer->GetPorpoiseChain() >= 1 && TestPlayer->GetSpearBoostRemaining() > 0.5f;

    // 24d. Prey-Carry Breach: holding prey yields ~20% lower peak while staying held!
    TestPlayer->ResetToStart(FVector(0.0, 0.0, SurfZNow + 6.0), EPlayerSpecies::CoralHind);
    TestPlayer->TriggerBreachLaunch(FVector(420.0, 0.0, 620.0), true);
    double LoadedPeakZ = TestPlayer->GetActorLocation().Z;
    for (int32 s = 0; s < 55; ++s)
    {
        TestPlayer->TickActor(0.04f, LEVELTICK_All, TestPlayer->PrimaryActorTick);
        LoadedPeakZ = FMath::Max(LoadedPeakZ, TestPlayer->GetActorLocation().Z);
        if (!TestPlayer->IsAirborne())
            break;
    }
    const bool bPreyCarryOk = (LoadedPeakZ > SurfZNow + 120.0) && (LoadedPeakZ < UnloadedPeakZ - 35.0);

    // 24e. 100% Coastal Anti-Beaching Barrier: plunging directly into an exclusion zone slides cleanly out to Dist >= DryRadius!
    const int32 PrevZones = CoastalExclusionZones.Num();
    RegisterCoastalExclusionZone(FVector2D(3200.f, 0.f), 300.f, 420.f);
    FVector TestBeachPos(3080.0, 0.0, SurfZNow + 45.0);
    FVector TestBeachVel(620.0, 0.0, 120.0);
    const bool bDeflected = ApplyCoastalAntiBeaching(TestBeachPos, TestBeachVel, SurfZNow);
    const float FinalDistFromIsland = FVector2D::Distance(
        FVector2D(static_cast<float>(TestBeachPos.X), static_cast<float>(TestBeachPos.Y)),
        FVector2D(3200.f, 0.f));
    const bool bAntiBeachOk = bDeflected && FinalDistFromIsland >= 300.f && TestBeachVel.X < 0.0;
    CoastalExclusionZones.SetNum(PrevZones);
    TestPlayer->SimulateSurfaceControls(0.f, 0.f, false);

    // 24f. Phase 3 (#165-#169): CameraEyeZ Dual-Domain (+-6cm Hysteresis), Wet Lens, Fog Switch & Subnautica-2 Render Assets!
    const double TestWaveZ = NurseryOcean::SampleWaterSurfaceZ(0.0, 0.0, GetWorld()->GetTimeSeconds());
    SetReducedMotionEnabled(false);
    TestPlayer->EvaluateCameraWaterDomain(FVector(0.0, 0.0, TestWaveZ - 35.0), 0.10f);
    TestPlayer->EvaluateCameraWaterDomain(FVector(0.0, 0.0, TestWaveZ - 35.0), 0.10f);
    UpdateUnderwaterAtmosphere(TestPlayer);
    const bool bStartUnder = !TestPlayer->IsCameraAboveWater() && GetCurrentFogDensity() > 0.015f;
    // Inside +6cm deadband (+3cm above wave) -> MUST remain underwater (zero wave-chop flicker!)
    TestPlayer->EvaluateCameraWaterDomain(FVector(0.0, 0.0, TestWaveZ + 3.0), 0.05f);
    const bool bDeadbandUpOk = !TestPlayer->IsCameraAboveWater();
    // Cross above +6cm -> MUST flip above water, trigger WetLensAlpha burst & switch FogComp to open-air haze!
    TestPlayer->EvaluateCameraWaterDomain(FVector(0.0, 0.0, TestWaveZ + 28.0), 0.05f);
    TestPlayer->EvaluateCameraWaterDomain(FVector(0.0, 0.0, TestWaveZ + 28.0), 0.08f);
    UpdateUnderwaterAtmosphere(TestPlayer);
    const bool bFlippedAbove = TestPlayer->IsCameraAboveWater()
        && TestPlayer->GetWetLensAlpha() > 0.50f
        && GetCurrentFogDensity() < 0.005f;
    // Inside -6cm deadband (-3cm below wave) -> MUST remain above water!
    TestPlayer->EvaluateCameraWaterDomain(FVector(0.0, 0.0, TestWaveZ - 3.0), 0.05f);
    const bool bDeadbandDownOk = TestPlayer->IsCameraAboveWater();
    // Submerge below -6cm -> MUST return underwater & restore underwater fog!
    TestPlayer->EvaluateCameraWaterDomain(FVector(0.0, 0.0, TestWaveZ - 35.0), 0.08f);
    TestPlayer->EvaluateCameraWaterDomain(FVector(0.0, 0.0, TestWaveZ - 35.0), 0.08f);
    UpdateUnderwaterAtmosphere(TestPlayer);
    const bool bReturnedUnder = !TestPlayer->IsCameraAboveWater() && GetCurrentFogDensity() > 0.015f;
    const bool bCamEyeSwitchOk = bStartUnder && bDeadbandUpOk && bFlippedAbove && bDeadbandDownOk && bReturnedUnder;

    const bool bRenderAssetsOk = LoadObject<UStaticMesh>(nullptr, OceanSurfaceMeshPath) != nullptr
        && LoadObject<UMaterialInterface>(nullptr, CausticsLightFuncPath) != nullptr
        && LoadObject<UMaterialInterface>(nullptr, UnderwaterPostProcessPath) != nullptr
        && LoadObject<UMaterialInterface>(nullptr, VolumetricCloudMatPath) != nullptr
        && HasVolumetricCloud();

    // 24g. Phase 4 (#170-#173): 9 Above-Water Surface Meshes, 4-Biome Archipelago Skylines + Exclusion Zones & 48 MassSeabirds!
    const bool bSurfaceAssetsOk = LoadObject<UStaticMesh>(nullptr, KarstStackAPath) != nullptr
        && LoadObject<UStaticMesh>(nullptr, KarstStackBPath) != nullptr
        && LoadObject<UStaticMesh>(nullptr, KarstStackCPath) != nullptr
        && LoadObject<UStaticMesh>(nullptr, TidalSandbarPath) != nullptr
        && LoadObject<UStaticMesh>(nullptr, TropicalPalmAPath) != nullptr
        && LoadObject<UStaticMesh>(nullptr, TropicalPalmBPath) != nullptr
        && LoadObject<UStaticMesh>(nullptr, CliffFoliagePath) != nullptr
        && LoadObject<UStaticMesh>(nullptr, ShipwreckMastPath) != nullptr
        && LoadObject<UStaticMesh>(nullptr, MangroveCanopyPath) != nullptr
        && LoadObject<UStaticMesh>(nullptr, BasaltPillarPath) != nullptr
        && LoadObject<UStaticMesh>(nullptr, SeabirdMeshPath) != nullptr;
    bool bAll4VistasOk = true;
    for (int32 m = 0; m < 4; ++m)
    {
        ActiveMap = static_cast<ENurseryMap>(m);
        BuildAboveWaterVista();
        if (GetAboveWaterVistaActorCount() < 2 || GetCoastalExclusionZoneCount() < 8)
            bAll4VistasOk = false;
    }
    ActiveMap = ENurseryMap::AndamanLagoon;
    BuildAboveWaterVista();
    AdvanceMassSeabirds(0.04f);
    const bool bSeabirdsOk = GetActiveSeabirdCount() >= 40 && MassSeabirdsMesh.IsValid()
        && MassSeabirdsMesh->GetInstanceCount() >= 40;
    const bool bVista4BiomesOk = bSurfaceAssetsOk && bAll4VistasOk && bSeabirdsOk;

    // 24h. Phase 5 (#174-#177): 6 GPU Niagara Fluid Systems, 2,048+ Plankton Cards (0 legacy spheres), Dual-Medium Audio & Kaiju Pitch!
    const bool bNiagaraAssetsOk = HasAllPhase5NiagaraAssets() && TestPlayer->HasOwnedNiagaraComponents();
    const bool bPlankton2000Ok = GetActivePlanktonCardCount() >= 2000;
    // Clear any pre-existing legacy plumes and verify Phase 5 VFX calls spawn ZERO static spheres
    for (FBloodPlume& P : BloodPlumes)
        if (AStaticMeshActor* A = P.Actor.Get())
            A->Destroy();
    BloodPlumes.Reset();
    SpawnBloodPlume(FVector(0.0, 0.0, -240.0));
    SpawnKillBurst(FVector(40.0, 0.0, -240.0));
    SpawnSprintBubble(FVector(-40.0, 0.0, -240.0));
    SpawnSurfaceBreachVFX(FVector(0.0, 0.0, 100.0), FVector(280.0, 0.0, 620.0), 1.4f);
    SpawnSplashReentryVFX(FVector(120.0, 0.0, 100.0), 760.f, 1.4f, true);
    SpawnCoastalDeflectVFX(FVector(3200.0, 0.0, 100.0), FVector(-1.0, 0.0, 0.7), 1.2f);
    const bool bZeroLegacySpheresOk = GetLegacySphereVfxCount() == 0;

    // Dual-Medium Audio crossfade (underwater -> above water) + 5 Surface SFX + Kaiju Bass Pitch Scaling
    for (int32 i = 0; i < 16; ++i)
        NurseryAudio::UpdateUnderwaterAmbience(GetWorld(), 6.0f, false, false, false, false, false, 1.0f);
    const float BlendUnder = NurseryAudio::GetSurfaceAmbienceBlend();
    const float PitchStage1 = NurseryAudio::GetActiveKaijuPitch();
    for (int32 i = 0; i < 16; ++i)
        NurseryAudio::UpdateUnderwaterAmbience(GetWorld(), 0.0f, false, false, false, false, true, 4.0f);
    const float BlendAbove = NurseryAudio::GetSurfaceAmbienceBlend();
    const float PitchKaiju = NurseryAudio::GetActiveKaijuPitch();
    NurseryAudio::PlaySurfaceBreach(GetWorld(), 1.0f);
    NurseryAudio::PlayAirWhoosh(GetWorld(), 1.0f);
    NurseryAudio::PlayWaterSplashReentry(GetWorld(), true, 1.5f);
    NurseryAudio::PlayWaterSplashReentry(GetWorld(), false, 3.5f);
    NurseryAudio::PlaySurfaceSkimRipple(GetWorld(), 1.0f);
    NurseryAudio::PlayCoastalSplashDeflect(GetWorld(), 1.0f);
    // Restore underwater ambience state after probe
    for (int32 i = 0; i < 16; ++i)
        NurseryAudio::UpdateUnderwaterAmbience(GetWorld(), 4.0f, false, false, false, false, false, 1.0f);
    const bool bDualAudioKaijuOk = (BlendUnder < 0.15f) && (BlendAbove > 0.75f)
        && (PitchStage1 > 0.95f) && (PitchKaiju < 0.65f);
    const bool bVfxAudio5Ok = bNiagaraAssetsOk && bPlankton2000Ok && bZeroLegacySpheresOk && bDualAudioKaijuOk;

    const bool bSurfaceBreachOk = bBay260mOk && bSurfaceSkimOk && bBreachArcOk && bSpearPorpoiseOk
        && bPreyCarryOk && bAntiBeachOk && bCamEyeSwitchOk && bRenderAssetsOk && bVista4BiomesOk && bVfxAudio5Ok;
    UE_LOG(LogTemp, Display,
        TEXT("NURSERY_SURFACE_BREACH (bay260m=%d, surfaceSkim=%d, breachArc=%d, spearPorpoise=%d, preyCarry=%d, antiBeach=%d, camEyeSwitch=%d, renderAssets=%d, vista4Biomes=%d, vfxAudio5=%d)"),
        bBay260mOk, bSurfaceSkimOk, bBreachArcOk, bSpearPorpoiseOk, bPreyCarryOk, bAntiBeachOk, bCamEyeSwitchOk, bRenderAssetsOk, bVista4BiomesOk, bVfxAudio5Ok);

    // 25. Phase 6 (#178-#182) Suite #20: Leviathan Overgrowth, Predator Flee, Finale, Apex Rebirth Prestige, Save Persistence, Mid-Air Studio Photo Mode & Living Ocean Boss Tier Respawn!
    ActiveMap = ENurseryMap::AndamanLagoon;
    SetDiveMode(TestPlayer, ENurseryDiveMode::FreeSwim);
    SessionState = ENurserySessionState::Playing;
    bOvergrowthFinaleActive = false;
    bPlayerDead = false;
    TestPlayer->ResetToStart(FVector(-600.0, 400.0, -320.0), EPlayerSpecies::CoralHind);
    TestPlayer->PromoteToStage(4);
    const float Stage4LenM = TestPlayer->GetPlayerLengthMeters();
    TestPlayer->AdvanceOvergrowth(0.65f);
    TestPlayer->AdvanceOvergrowth(0.85f);
    const bool bOvergrowthGrowOk = TestPlayer->IsOvergrowthActive()
        && TestPlayer->GetOvergrowthTier() >= 2
        && TestPlayer->GetPlayerLengthMeters() > Stage4LenM + 3.0f
        && TestPlayer->GetOvergrowthProgress() > 0.20f
        && TestPlayer->GetCapsuleRadius() <= 146.f;

    // 25a. Predator Flee Reaction: ReefShark near giant Stage 5+ Kaiju flees in terror instead of striking!
    bool bPredatorFleeOk = false;
    {
        const FVector SharkStart = TestPlayer->GetActorLocation() + FVector(340.0, 0.0, 0.0);
        const int32 FleeSharkIdx = SpawnFish(ENurserySpecies::ReefShark, SharkStart, SharkStart, 117, 0.f);
        FVector FleeTarget = FVector::ZeroVector;
        float FleeSpeed = 0.f;
        const bool bFled = AdvancePredatorHunt(ReefFish[FleeSharkIdx], 0.05f, TestPlayer, 1400.0, FleeTarget, FleeSpeed);
        bPredatorFleeOk = bFled
            && ReefFish[FleeSharkIdx].Fear >= 3.5f
            && ReefFish[FleeSharkIdx].StrikeWindup <= 0.f
            && FleeTarget.X > SharkStart.X + 100.0
            && FleeSpeed > 0.f;
        RemoveFish(FleeSharkIdx);
        ReefFish.Pop();
    }

    // 25b. Overgrowth Finale (>=18m) + BestKaijuLengthMeters + Pearl Bonus + TooBigForTheSea achievement!
    TestPlayer->AdvanceOvergrowth(3.5f);
    const bool bFinaleOk = IsOvergrowthFinaleActive()
        && GetOvergrowthFinaleLengthMeters() >= NurseryRules::OvergrowthFinaleLengthMeters
        && GetBestKaijuLengthMeters() >= NurseryRules::OvergrowthFinaleLengthMeters
        && GetOvergrowthFinalePearls() >= 150
        && IsAchievementUnlocked(EAchievementId::TooBigForTheSea);

    // 25c. Apex Rebirth Prestige increment + Stage 1 reset + Boss Tier upgrade + SaveGame persistence!
    const int32 PrestigeBefore = GetApexPrestigeLevel();
    TriggerApexRebirth(TestPlayer);
    const bool bRebirthStateOk = GetApexPrestigeLevel() == PrestigeBefore + 1
        && !IsOvergrowthFinaleActive()
        && TestPlayer->GetStage() == 1
        && !TestPlayer->IsOvergrowthActive()
        && GetActiveBossTier() == 1 + GetApexPrestigeLevel()
        && IsActiveBossAlive();
    bool bPhase6SaveOk = false;
    if (UNurserySaveGame* P6Save = Cast<UNurserySaveGame>(UGameplayStatics::CreateSaveGameObject(UNurserySaveGame::StaticClass())))
    {
        P6Save->SaveSchemaVersion = 5;
        P6Save->ApexPrestigeLevel = GetApexPrestigeLevel();
        P6Save->BestKaijuLengthMeters = GetBestKaijuLengthMeters();
        P6Save->TotalOvergrowthEndings = TotalOvergrowthEndings;
        P6Save->HighestBossTierSlain = FMath::Max(1, HighestBossTierSlain);
        P6Save->UnlockedAchievementsMask64 = UnlockedAchievementsMask;
        if (UGameplayStatics::SaveGameToSlot(P6Save, TEXT("NurserySmokePhase6"), 0))
        {
            if (const UNurserySaveGame* P6Loaded = Cast<UNurserySaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("NurserySmokePhase6"), 0)))
            {
                bPhase6SaveOk = P6Loaded->SaveSchemaVersion == 5
                    && P6Loaded->ApexPrestigeLevel == GetApexPrestigeLevel()
                    && FMath::IsNearlyEqual(P6Loaded->BestKaijuLengthMeters, GetBestKaijuLengthMeters(), 0.05f)
                    && P6Loaded->TotalOvergrowthEndings == TotalOvergrowthEndings
                    && P6Loaded->UnlockedAchievementsMask64 == UnlockedAchievementsMask;
            }
            UGameplayStatics::DeleteGameInSlot(TEXT("NurserySmokePhase6"), 0);
        }
    }
    const bool bRebirthSaveOk = bRebirthStateOk && bPhase6SaveOk;

    // 25d. Mid-Air Studio Photo Mode ([P] while Airborne) + Live CyclePhotoTimeOfDay + SetPhotoFov(32..92) + Clean Exit Restore!
    SetTimeOfDayPreset(ETimeOfDayPreset::SunlitDay);
    const double SurfZPhoto = NurseryOcean::SampleWaterSurfaceZ(0.0, 0.0, GetWorld()->GetTimeSeconds());
    TestPlayer->ResetToStart(FVector(0.0, 0.0, SurfZPhoto + 8.0), EPlayerSpecies::CoralHind);
    TestPlayer->TriggerBreachLaunch(FVector(420.0, 0.0, 620.0), false);
    const bool bAirBeforePhoto = TestPlayer->IsAirborne();
    TogglePhotoMode(TestPlayer);
    const bool bPhotoMidAirOn = bAirBeforePhoto && IsPhotoModeActive() && TestPlayer->IsAirborne()
        && UGameplayStatics::IsGamePaused(GetWorld());
    CyclePhotoTimeOfDay(TestPlayer);
    const bool bPhotoDusk = GetPhotoLightingPreset() == ETimeOfDayPreset::GoldenDusk;
    CyclePhotoTimeOfDay(TestPlayer);
    const bool bPhotoNight = GetPhotoLightingPreset() == ETimeOfDayPreset::BiolumNight;
    CyclePhotoTimeOfDay(TestPlayer);
    const bool bPhotoDayCycle = GetPhotoLightingPreset() == ETimeOfDayPreset::SunlitDay;
    CyclePhotoTimeOfDay(TestPlayer); // Leave on GoldenDusk before exit to verify clean pre-photo restore!
    SetPhotoFov(10.f);
    const bool bFovMinClamp = FMath::IsNearlyEqual(GetPhotoFov(), 32.f, 0.1f);
    SetPhotoFov(140.f);
    const bool bFovMaxClamp = FMath::IsNearlyEqual(GetPhotoFov(), 92.f, 0.1f);
    AdjustPhotoFov(-12.f);
    const bool bFovAdjustOk = FMath::IsNearlyEqual(GetPhotoFov(), 80.f, 0.1f);
    TogglePhotoMode(TestPlayer);
    const bool bPhotoRestored = !IsPhotoModeActive()
        && !UGameplayStatics::IsGamePaused(GetWorld())
        && GetPhotoLightingPreset() == ETimeOfDayPreset::SunlitDay;
    const bool bMidAirPhotoOk = bPhotoMidAirOn && bPhotoDusk && bPhotoNight && bPhotoDayCycle
        && bFovMinClamp && bFovMaxClamp && bFovAdjustOk && bPhotoRestored;

    // 25e. Living Ocean Cycle (85-110s FreeSwim cadence) + Boss Tier Respawn!
    TestPlayer->ResetToStart(FVector(-600.0, 400.0, -320.0), EPlayerSpecies::CoralHind);
    OceanEventBannerTime = 0.f;
    OceanEventTimer = 0.01f;
    AdvanceOceanEvents(0.05f, TestPlayer);
    const bool bEventCadenceOk = OceanEventBannerTime > 0.f && OceanEventTimer >= 85.f && OceanEventTimer <= 110.f;
    if (ReefFish.IsValidIndex(ActiveBossIndex))
    {
        ReefFish[ActiveBossIndex].bDead = true;
        RemoveFish(ActiveBossIndex);
    }
    const int32 BossTierBefore = ActiveBossTier;
    BossRespawnTimer = 0.05f;
    AdvanceOceanEvents(0.10f, TestPlayer);
    const bool bBossTierRespawnOk = ActiveBossTier == BossTierBefore + 1 && IsActiveBossAlive();
    const bool bLivingOceanOk = bEventCadenceOk && bBossTierRespawnOk;

    // 25f. Phase 6 Achievements (33 total: SkyDiver, PorpoiseFlow, TooBigForTheSea all named in EN & TH!)
    const bool bAchievements33Ok = static_cast<uint8>(EAchievementId::Count) == 33
        && !GetAchievementName(EAchievementId::SkyDiver, false).IsEmpty()
        && !GetAchievementName(EAchievementId::SkyDiver, true).IsEmpty()
        && !GetAchievementName(EAchievementId::PorpoiseFlow, false).IsEmpty()
        && !GetAchievementName(EAchievementId::PorpoiseFlow, true).IsEmpty()
        && !GetAchievementName(EAchievementId::TooBigForTheSea, false).IsEmpty()
        && !GetAchievementName(EAchievementId::TooBigForTheSea, true).IsEmpty();

    // 25g. Phase 7 (#87 & #93): One-Click Bug Report Bundle Export & Load-Time / Live Memory Telemetry Budget!
    FString SmokeReportPath;
    const bool bExportedReport = ExportBugReportBundle(SmokeReportPath);
    FString ReportBody;
    const bool bLoadedReport = bExportedReport && !SmokeReportPath.IsEmpty()
        && IFileManager::Get().FileExists(*SmokeReportPath)
        && FFileHelper::LoadFileToString(ReportBody, *SmokeReportPath);
    const bool bDiagReportOk = bLoadedReport
        && SmokeReportPath.Contains(TEXT("BugReports"))
        && SmokeReportPath.EndsWith(TEXT(".txt"))
        && ReportBody.Len() > 160
        && ReportBody.Contains(TEXT("FISH UR FOOD v1.0-rc1"))
        && ReportBody.Contains(TEXT("[MEMORY STATS]"))
        && ReportBody.Contains(TEXT("UsedPhysical"))
        && ReportBody.Contains(TEXT("[SESSION TELEMETRY]"))
        && ReportBody.Contains(TEXT("LoadTimeMs"))
        && !GetBugReportToastText().IsEmpty()
        && GetBugReportToastTime() > 0.f;
    BugReportToastTime = 0.f;
    BugReportToastText.Reset();

    double SmokeUsedMemMB = 0.0;
    double SmokePeakMemMB = 0.0;
    NurseryDiagnostics::GetLiveMemoryStatsMB(SmokeUsedMemMB, SmokePeakMemMB);
    const bool bPerfBudgetOk = (GetWorldLoadMs() > 0.f && GetWorldLoadMs() < 10000.f)
        && (SmokeUsedMemMB > 0.0)
        && (SmokePeakMemMB >= SmokeUsedMemMB);

    const bool bOvergrowthAndPhotoOk = bOvergrowthGrowOk && bPredatorFleeOk && bFinaleOk
        && bRebirthSaveOk && bMidAirPhotoOk && bLivingOceanOk && bAchievements33Ok
        && bDiagReportOk && bPerfBudgetOk;
    UE_LOG(LogTemp, Display,
        TEXT("NURSERY_OVERGROWTH_AND_PHOTO (overgrowth=%d, predFlee=%d, finale=%d, rebirthSave=%d, midAirPhoto=%d, livingOcean=%d, ach33=%d, diagReport=%d, perfBudget=%d, loadMs=%.1f, memMB=%.1f)"),
        bOvergrowthGrowOk, bPredatorFleeOk, bFinaleOk, bRebirthSaveOk, bMidAirPhotoOk, bLivingOceanOk, bAchievements33Ok,
        bDiagReportOk, bPerfBudgetOk, GetWorldLoadMs(), SmokeUsedMemMB);

    const bool bReady = bOvergrowthAndPhotoOk && bSurfaceBreachOk && bPhase1CoreOk && bAaaPlatformOk && bAaaContentOk && bAaaVisualsOk && bAaaRetentionOk && bLaunchIssuesOk && bHubV2Ok && bAaaPolish && bSubnauticaBiomech && bMap2Apex && bMorayLeviathan && bArtRound2 && bPlaytestBasics && bRoundFour && bAbilitiesAndMoray && bPredatorAI && bHasFish && bHasWater && bPopulationOk && bSchoolMoves && bSchoolFlees && bReefAI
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
