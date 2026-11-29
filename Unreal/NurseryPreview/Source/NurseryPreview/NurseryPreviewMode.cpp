#include "NurseryPreviewMode.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InputComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/SpringArmComponent.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Materials/MaterialInterface.h"

namespace
{
    constexpr TCHAR PreyTag[] = TEXT("NurseryPrey");
    constexpr TCHAR ClownfishPath[] = TEXT("/Game/Imported/Fish/amphiprion_ocellaris.amphiprion_ocellaris");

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
        return Actor;
    }

    void ApplyMaterial(AStaticMeshActor* Actor, const TCHAR* Path)
    {
        if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, Path))
            Actor->GetStaticMeshComponent()->SetMaterial(0, Material);
    }
}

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

    Boom = CreateDefaultSubobject<USpringArmComponent>(TEXT("ChaseArm"));
    Boom->SetupAttachment(Body);
    Boom->TargetArmLength = 295;
    Boom->SocketOffset = FVector(0, 52, 42);
    Boom->bUsePawnControlRotation = true;

    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("DiveCamera"));
    Camera->SetupAttachment(Boom, USpringArmComponent::SocketName);
    Camera->FieldOfView = 76;
    Camera->PostProcessSettings.bOverride_ColorGain = true;
}

void ANurserySwimmer::BeginPlay()
{
    Super::BeginPlay();
    UStaticMesh* Imported = LoadObject<UStaticMesh>(nullptr, ClownfishPath);
    Fish->SetStaticMesh(Imported ? Imported : FindMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere")));
    Fish->SetRelativeScale3D(Imported ? FVector(ScaleToLength(Imported, 136)) : FVector(.76,.29,.46));
    Fish->SetRelativeRotation(Imported ? FRotator(0,FishYaw(Imported),0) : FRotator::ZeroRotator);
}

void ANurserySwimmer::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis(TEXT("Swim"), this, &ANurserySwimmer::Swim);
    Input->BindAxis(TEXT("Strafe"), this, &ANurserySwimmer::Strafe);
    Input->BindAxis(TEXT("Turn"), this, &ANurserySwimmer::Turn);
    Input->BindAxis(TEXT("LookUp"), this, &ANurserySwimmer::LookUp);
    Input->BindAction(TEXT("Bite"), IE_Pressed, this, &ANurserySwimmer::Bite);
}

void ANurserySwimmer::Swim(float Value) { SwimInput.X = Value; }
void ANurserySwimmer::Strafe(float Value) { SwimInput.Y = Value; }
void ANurserySwimmer::Turn(float Value) { AddControllerYawInput(Value * .7f); }
void ANurserySwimmer::LookUp(float Value) { AddControllerPitchInput(Value * .7f); }

void ANurserySwimmer::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const FRotator Aim = GetControlRotation();
    const FVector Forward = Aim.Vector();
    const FVector Right = FRotationMatrix(FRotator(0,Aim.Yaw,0)).GetUnitAxis(EAxis::Y);
    const FVector Velocity = (Forward * SwimInput.X + Right * SwimInput.Y).GetClampedToMaxSize(1) * 405;
    FVector Move = Velocity * DeltaSeconds;
    const FVector Position = GetActorLocation();
    Move.X = FMath::Clamp(Position.X + Move.X, -2100., 3650.) - Position.X;
    Move.Y = FMath::Clamp(Position.Y + Move.Y, -1130., 1130.) - Position.Y;
    Move.Z = FMath::Clamp(Position.Z + Move.Z, -780., 320.) - Position.Z;
    AddActorWorldOffset(Move, true);
    SetActorRotation(FRotator(0,Aim.Yaw,0));
    FRotator FishPose = Fish->GetRelativeRotation();
    FishPose.Pitch = -FMath::Clamp(FRotator::NormalizeAxis(Aim.Pitch), -55.f, 55.f);
    Fish->SetRelativeRotation(FishPose);
    const float Depth = FMath::GetMappedRangeValueClamped(FVector2D(310,-700), FVector2D(0,1), Position.Z);
    Camera->PostProcessSettings.ColorGain = FVector4(1.-Depth*.23, 1.-Depth*.06, 1.+Depth*.13, 1.);
}

void ANurserySwimmer::Bite()
{
    const double Now = GetWorld()->GetTimeSeconds();
    if (Now < NextBiteTime)
        return;
    NextBiteTime = Now + .55;
    const FVector Aim = GetControlRotation().Vector();
    const FVector Origin = GetActorLocation() + Aim * 24;
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(NurseryBite), false, this);
    if (GetWorld()->SweepSingleByChannel(Hit, Origin, Origin + Aim * 122, FQuat::Identity,
        ECC_Visibility, FCollisionShape::MakeSphere(22), Params))
    {
        if (AActor* Target = Hit.GetActor(); Target && Target->ActorHasTag(PreyTag))
            Target->Destroy();
    }
}

ANurseryPreviewMode::ANurseryPreviewMode()
{
    DefaultPawnClass = ANurserySwimmer::StaticClass();
}

AActor* ANurseryPreviewMode::ChoosePlayerStart_Implementation(AController*)
{
    return GetWorld()->SpawnActor<APlayerStart>(FVector(-760,0,40), FRotator::ZeroRotator);
}

void ANurseryPreviewMode::BeginPlay()
{
    Super::BeginPlay();
    UWorld* World = GetWorld();
    UStaticMesh* Cube = FindMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    UStaticMesh* Rock = FindMesh(TEXT("/Game/Imported/Reef/LimestoneBoulder.LimestoneBoulder"),
        TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    UStaticMesh* Coral = FindMesh(TEXT("/Game/Imported/Reef/Staghorn.Staghorn"),
        TEXT("/Engine/BasicShapes/Cone.Cone"));

    AStaticMeshActor* Sand = PlaceMesh(World, Cube, FVector(-1925,0,-220), FVector(53.5,122,1));
    ApplyMaterial(Sand, TEXT("/Game/Imported/Materials/M_NurserySand.M_NurserySand"));
    AStaticMeshActor* Drop = PlaceMesh(World, Cube, FVector(2250,0,-850), FVector(125,125,1));
    ApplyMaterial(Drop, TEXT("/Game/Imported/Materials/M_NurserySand.M_NurserySand"));

    for (int32 Index = 0; Index < 10; ++Index)
    {
        const float X = -280.f + (Index / 2) * 490.f;
        const float Side = Index % 2 ? -1.f : 1.f;
        const float Y = Side * (345.f + (Index % 3) * 70.f);
        const float Bed = X < 750 ? -170 : -800;
        const FVector RockScale = ScaleToSize(Rock, FVector(220,170,280+Index*19));
        const FVector CoralScale = ScaleToSize(Coral, FVector(106,82,128));
        PlaceMesh(World, Rock, FVector(X,Y,Bed+75), RockScale, FRotator(0,Index*31,0));
        AStaticMeshActor* Fan = PlaceMesh(World, Coral, FVector(X-65,Y-Side*116,Bed+6), CoralScale,
            FRotator(0,Index*48,0));
        ApplyMaterial(Fan, Index%2 ? TEXT("/Game/Imported/Materials/M_NurseryCoralWarm.M_NurseryCoralWarm")
                                 : TEXT("/Game/Imported/Materials/M_NurseryCoralViolet.M_NurseryCoralViolet"));
    }

    UStaticMesh* Prey = FindMesh(ClownfishPath, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    for (int32 Index = 0; Index < 8; ++Index)
    {
        FVector Point(-375 + (Index / 4)*100, (Index % 4 - 1.5f)*84, 0 + (Index % 3)*31);
        AStaticMeshActor* Target = PlaceMesh(World, Prey, Point, FVector(ScaleToLength(Prey, 42)),
            FRotator(0,FishYaw(Prey) + 18 * (Index % 3),0), false);
        Target->Tags.Add(PreyTag);
        UStaticMeshComponent* Query = Target->GetStaticMeshComponent();
        Query->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Query->SetCollisionResponseToAllChannels(ECR_Ignore);
        Query->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    }

    AStaticMeshActor* Water = PlaceMesh(World, FindMesh(TEXT("/Engine/BasicShapes/Plane.Plane")),
        FVector(680,0,380), FVector(140,135,1), FRotator(180,0,0), false);
    Water->GetStaticMeshComponent()->SetCastShadow(false);
    ApplyMaterial(Water, TEXT("/Game/Imported/Materials/M_NurseryWater.M_NurseryWater"));

    World->SpawnActor<ASkyAtmosphere>();
    ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(-54,-29,0));
    auto* SunLight = Sun->GetComponent();
    SunLight->SetMobility(EComponentMobility::Movable);
    SunLight->SetIntensity(12);
    SunLight->SetLightColor(FLinearColor(.64f,.87f,1));
    SunLight->SetVolumetricScatteringIntensity(2.2f);

    ASkyLight* Sky = World->SpawnActor<ASkyLight>();
    Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Sky->GetLightComponent()->SetIntensity(.75f);

    AExponentialHeightFog* FogActor = World->SpawnActor<AExponentialHeightFog>(FVector(0,0,380), FRotator::ZeroRotator);
    UExponentialHeightFogComponent* Fog = FogActor->GetComponent();
    Fog->SetFogDensity(.066f);
    Fog->SetFogHeightFalloff(.075f);
    Fog->SetFogInscatteringColor(FLinearColor(.013f,.122f,.191f));
    Fog->SetVolumetricFog(true);
    Fog->SetVolumetricFogExtinctionScale(1.5f);
    Fog->SetVolumetricFogDistance(6500);

    if (FParse::Param(FCommandLine::Get(), TEXT("NurserySmoke")))
    {
        const bool bHasFish = LoadObject<UStaticMesh>(nullptr, ClownfishPath) != nullptr;
        const bool bHasWater = LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Game/Imported/Materials/M_NurseryWater.M_NurseryWater")) != nullptr;
        UE_LOG(LogTemp, Display, TEXT("NURSERY_WORLD_%s"), bHasFish && bHasWater ? TEXT("READY") : TEXT("ASSETS_MISSING"));
        FPlatformMisc::RequestExitWithStatus(false, bHasFish && bHasWater ? 0 : 1);
    }
}
