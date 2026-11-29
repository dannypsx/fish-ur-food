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
#include "ProceduralMeshComponent.h"

namespace
{
    constexpr TCHAR PreyTag[] = TEXT("NurseryPrey");
    constexpr TCHAR WaterPath[] = TEXT("/Game/Imported/Materials/M_NurseryWaterReef.M_NurseryWaterReef");

    double Seabed(double Forward, double Across)
    {
        const double Z = Forward * .01;
        const double X = Across * .01;
        const double Drop = FMath::Clamp((Z - 4) / 26, 0., 1.);
        return 100 * (-7 + 1.4 * FMath::Sin(.135 * X) + 1.2 * FMath::Cos(.17 * Z)
            - 5 * Drop * Drop * (3 - 2 * Drop));
    }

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

    void BuildSeabed(UWorld* World)
    {
        AActor* Ground = World->SpawnActor<AActor>();
        auto* Surface = NewObject<UProceduralMeshComponent>(Ground);
        Ground->SetRootComponent(Surface);
        Surface->RegisterComponent();
        Surface->SetCollisionProfileName(TEXT("BlockAll"));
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
            Vertices.Emplace(X,Y,Seabed(X,Y));
            Normals.Add(FVector(Seabed(X-10,Y)-Seabed(X+10,Y),Seabed(X,Y-10)-Seabed(X,Y+10),20).GetSafeNormal());
            UV.Emplace(Column / double(Side - 1), Row / double(Side - 1));
            if (Row > 0 && Column > 0)
            {
                const int32 End = Row * Side + Column;
                Indices.Append({End-Side-1,End-1,End,End-Side-1,End,End-Side});
            }
        }
        Surface->CreateMeshSection_LinearColor(0,Vertices,Indices,Normals,UV,TArray<FLinearColor>(),
            TArray<FProcMeshTangent>(),true);
        Surface->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Game/Imported/Materials/M_NurseryReefSand.M_NurseryReefSand")));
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
    Move.X = FMath::Clamp(Position.X + Move.X, -3900., 3900.) - Position.X;
    Move.Y = FMath::Clamp(Position.Y + Move.Y, -3900., 3900.) - Position.Y;
    Move.Z = FMath::Clamp(Position.Z + Move.Z, Seabed(Position.X + Move.X, Position.Y + Move.Y) + 60., -55.) - Position.Z;
    AddActorWorldOffset(Move, true);
    SetActorRotation(FRotator(0,Aim.Yaw,0));
    FRotator FishPose = Fish->GetRelativeRotation();
    FishPose.Pitch = -FMath::Clamp(FRotator::NormalizeAxis(Aim.Pitch), -55.f, 55.f);
    Fish->SetRelativeRotation(FishPose);
    const float Depth = FMath::GetMappedRangeValueClamped(FVector2D(-150,-1250), FVector2D(0,1), Position.Z);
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
    PrimaryActorTick.bCanEverTick = true;
}

AActor* ANurseryPreviewMode::ChoosePlayerStart_Implementation(AController*)
{
    return GetWorld()->SpawnActor<APlayerStart>(FVector(-1200,0,-380), FRotator::ZeroRotator);
}

void ANurseryPreviewMode::BeginPlay()
{
    Super::BeginPlay();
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
        const FVector Crest(Centre.X,Centre.Y,Seabed(Centre.X,Centre.Y)-22);
        ApplyMaterial(PlaceMesh(World,Base,Crest,ScaleToSize(Base,FVector(290,250,185)*Scale),
            FRotator(0,Random.FRandRange(0,360),0)),Limestone);

        for (int32 Patch = 0; Patch < 12; ++Patch)
        {
            const double Angle = (Patch + Random.FRandRange(-.32f,.32f)) * UE_TWO_PI / 12;
            const double Distance = Random.FRandRange(130,335) * Scale;
            const double X = Centre.X + FMath::Cos(Angle) * Distance;
            const double Y = Centre.Y + FMath::Sin(Angle) * Distance;
            const FVector Soil(X,Y,Seabed(X,Y)-10);
            UStaticMesh* Types[] = {Rock,Shelf,Coral,Plate,Sponge,Grass};
            const int32 Type = (Patch + 2 * Index) % UE_ARRAY_COUNT(Types);
            UStaticMesh* Mesh = Types[Type];
            const double Size = Random.FRandRange(58,146) * FMath::Sqrt(Scale);
            ApplyMaterial(PlaceMesh(World,Mesh,Soil,ScaleToSize(Mesh,FVector(Size,Size,Size*(Type==5?.67:1.05))),
                FRotator(0,Random.FRandRange(0,360),0),Type != 5),
                Type < 2 ? Limestone : Type == 5 ? Green : CoralColors[(Index+Patch)%3]);
        }

        if (Index % 2 == 0)
        {
            const FVector2D Site = Centre + FVector2D(140,150);
            ApplyMaterial(PlaceMesh(World,Kelp,FVector(Site.X,Site.Y,Seabed(Site.X,Site.Y)-6),
                ScaleToSize(Kelp,FVector(130,120,225)*Scale), FRotator(0,Index*19,0),false),Green);
        }
    }

    const FVector2D Cliffs[] = {{-120,-960},{310,-1220},{420,940},{850,1380},
        {1710,-1640},{2460,960},{3240,200}};
    for (int32 Index=0; Index<UE_ARRAY_COUNT(Cliffs); ++Index)
    {
        const FVector2D Site = Cliffs[Index];
        const double Height = 395 + Index*53;
        const double Bed = Seabed(Site.X,Site.Y);
        ApplyMaterial(PlaceMesh(World,Rock,FVector(Site.X,Site.Y,Bed-42),
            ScaleToSize(Rock,FVector(470,420,Height)),FRotator(0,Index*71,0)),Limestone);
        ApplyMaterial(PlaceMesh(World,Shelf,FVector(Site.X-43,Site.Y+25,Bed+Height*.42),
            ScaleToSize(Shelf,FVector(390,270,110)),FRotator(0,Index*33,0)),Limestone);
    }


    UStaticMesh* Prey = FindMesh(ClownfishPath, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    const FVector Homes[] = {{-820,35,-378},{-295,-390,-337},{310,320,-295},{850,15,-328},{1860,-510,-487}};
    for (int32 Index = 0; Index < 40; ++Index)
    {
        const int32 Group = Index / 8;
        FVector Point = Homes[Group] + FVector(Random.FRandRange(-122,122),Random.FRandRange(-113,113),Random.FRandRange(-58,58));
        AStaticMeshActor* Target = PlaceMesh(World, Prey, Point, FVector(ScaleToLength(Prey, 42)),
            FRotator(0,FishYaw(Prey) + 18 * (Index % 3),0), false);
        Target->Tags.Add(PreyTag);
        ReefFish.Add({Target,Homes[Group],FVector::ForwardVector,static_cast<float>(Random.FRandRange(0,UE_TWO_PI)),Group});
        UStaticMeshComponent* Query = Target->GetStaticMeshComponent();
        Query->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Query->SetCollisionResponseToAllChannels(ECR_Ignore);
        Query->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    }

    AStaticMeshActor* Water = PlaceMesh(World, FindMesh(TEXT("/Engine/BasicShapes/Plane.Plane")),
        FVector(0,0,100), FVector(130,130,1), FRotator(180,0,0), false);
    Water->GetStaticMeshComponent()->SetCastShadow(false);
    ApplyMaterial(Water,WaterPath);

    World->SpawnActor<ASkyAtmosphere>();
    ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(-54,-29,0));
    auto* SunLight = Sun->GetComponent();
    SunLight->SetMobility(EComponentMobility::Movable);
    SunLight->SetIntensity(9);
    SunLight->SetLightColor(FLinearColor(.64f,.87f,1));
    SunLight->SetVolumetricScatteringIntensity(2.2f);

    ASkyLight* Sky = World->SpawnActor<ASkyLight>();
    Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Sky->GetLightComponent()->SetIntensity(.48f);

    AExponentialHeightFog* FogActor = World->SpawnActor<AExponentialHeightFog>(FVector(0,0,100), FRotator::ZeroRotator);
    UExponentialHeightFogComponent* Fog = FogActor->GetComponent();
    Fog->SetFogDensity(.066f);
    Fog->SetFogHeightFalloff(.075f);
    Fog->SetFogInscatteringColor(FLinearColor(.013f,.122f,.191f));
    Fog->SetVolumetricFog(true);
    Fog->SetVolumetricFogAlbedo(FColor(55,153,191));
    Fog->SetVolumetricFogScatteringDistribution(.34f);
    Fog->SetVolumetricFogExtinctionScale(1.45f);
    Fog->SetVolumetricFogDistance(6500);

    if (FParse::Param(FCommandLine::Get(), TEXT("NurserySmoke")))
    {
        const bool bHasFish = LoadObject<UStaticMesh>(nullptr, ClownfishPath) != nullptr;
        const bool bHasWater = LoadObject<UMaterialInterface>(nullptr,WaterPath) != nullptr;
        AStaticMeshActor* First = ReefFish[0].Actor.Get();
        const FVector Prior = First->GetActorLocation();
        AdvanceSchool(.05f,nullptr);
        const bool bSchoolMoves = !Prior.Equals(First->GetActorLocation(),.1);
        const FVector TestPlayer = First->GetActorLocation() - FVector(90,0,0);
        const double BeforeFlee = FVector::DistSquared(First->GetActorLocation(),TestPlayer);
        for (int32 Step=0; Step<8; ++Step) AdvanceSchool(.05f,&TestPlayer);
        const bool bSchoolFlees = FVector::DistSquared(First->GetActorLocation(),TestPlayer) > BeforeFlee;
        const bool bReady = bHasFish && bHasWater && ReefFish.Num() == 40 && bSchoolMoves && bSchoolFlees;
        UE_LOG(LogTemp, Display, TEXT("NURSERY_WORLD_%s (fish=%d, moving=%d, fleeing=%d)"),
            bReady ? TEXT("READY") : TEXT("INCOMPLETE"),ReefFish.Num(),bSchoolMoves,bSchoolFlees);
        FPlatformMisc::RequestExitWithStatus(false,bReady ? 0 : 1);
    }
}

void ANurseryPreviewMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (const APlayerController* Controller = GetWorld()->GetFirstPlayerController())
    {
        if (const APawn* Player = Controller->GetPawn())
        {
            const FVector Position = Player->GetActorLocation();
            AdvanceSchool(FMath::Min(.05f,DeltaSeconds),&Position);
            return;
        }
    }
    AdvanceSchool(FMath::Min(.05f,DeltaSeconds),nullptr);
}

void ANurseryPreviewMode::AdvanceSchool(float DeltaSeconds,const FVector* Player)
{
    const float Time = GetWorld()->GetTimeSeconds();
    for (auto& Fish : ReefFish)
    {
        AStaticMeshActor* Actor = Fish.Actor.Get();
        if (!Actor) continue;
        const FVector Position = Actor->GetActorLocation();
        const bool bFlee = Player && FVector::DistSquared(*Player,Position) < FMath::Square(310.);
        FVector Centre = FVector::ZeroVector, Alignment = FVector::ZeroVector, Separation = FVector::ZeroVector;
        int32 Neighbours = 0;
        for (const auto& Other : ReefFish)
        {
            if (&Fish == &Other || Other.School != Fish.School || !Other.Actor.IsValid()) continue;
            const FVector Offset = Other.Actor->GetActorLocation() - Position;
            const double Distance = Offset.SizeSquared();
            if (Distance > FMath::Square(265.)) continue;
            Centre += Offset;
            Alignment += Other.Heading;
            ++Neighbours;
            if (Distance < FMath::Square(68.)) Separation -= Offset.GetSafeNormal();
        }
        const float Phase = Time*.29f + Fish.School;
        const FVector Lure = Fish.Home + FVector(154*FMath::Sin(Phase),132*FMath::Cos(Phase),
            39*FMath::Sin(Phase*1.3f+Fish.Phase));
        FVector Direction = (Lure - Position).GetSafeNormal() + Separation*.82;
        if (Neighbours > 0)
            Direction += (Centre / Neighbours).GetSafeNormal()*.42 + Alignment.GetSafeNormal()*.48;
        if (bFlee) Direction = (Position - *Player).GetSafeNormal()*2.2 + Separation*.5;
        Direction = Direction.GetSafeNormal();
        FHitResult Hit;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(NurseryFishAvoid),false,Actor);
        if (GetWorld()->SweepSingleByChannel(Hit,Position,Position + Direction*115,FQuat::Identity,
            ECC_WorldStatic,FCollisionShape::MakeSphere(15),Query))
        {
            const FVector Slide = FVector::VectorPlaneProject(Direction,Hit.ImpactNormal);
            Direction = (Slide + Hit.ImpactNormal*.58 + FVector::UpVector*.28).GetSafeNormal();
        }

        Fish.Heading = FMath::VInterpTo(Fish.Heading,Direction,DeltaSeconds,bFlee ? 7 : 3).GetSafeNormal();
        FVector Next = Position + Fish.Heading * DeltaSeconds * (bFlee ? 246 : 96);
        if (Next.X < -3800 || Next.X > 3800 || FMath::Abs(Next.Y) > 3800)
        {
            Fish.Heading = (Fish.Home - Position).GetSafeNormal();
            Next = Position;
        }
        Next.Z = FMath::Clamp(Next.Z,Seabed(Next.X,Next.Y) + 56.,-91.);
        if (!GetWorld()->SweepTestByChannel(Position,Next,FQuat::Identity,ECC_WorldStatic,
            FCollisionShape::MakeSphere(12),Query))
            Actor->SetActorLocation(Next);
        FRotator Facing = Fish.Heading.Rotation();
        Facing.Yaw += FishYaw(Actor->GetStaticMeshComponent()->GetStaticMesh());
        Facing.Roll = 5 * FMath::Sin(Time*7 + Fish.Phase);
        Actor->SetActorRotation(Facing);
    }
}
