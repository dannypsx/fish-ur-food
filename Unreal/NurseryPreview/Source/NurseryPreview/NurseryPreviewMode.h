#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "NurseryPreviewMode.generated.h"

class UCameraComponent;
class UCapsuleComponent;
class UStaticMeshComponent;
class USpringArmComponent;
class AStaticMeshActor;

UCLASS()
class NURSERYPREVIEW_API ANurserySwimmer : public APawn
{
    GENERATED_BODY()

public:
    ANurserySwimmer();

protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

private:
    void Swim(float Value);
    void Strafe(float Value);
    void Turn(float Value);
    void LookUp(float Value);
    void Bite();

    UPROPERTY(VisibleAnywhere) TObjectPtr<UCapsuleComponent> Body;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Fish;
    UPROPERTY(VisibleAnywhere) TObjectPtr<USpringArmComponent> Boom;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
    FVector2D SwimInput = FVector2D::ZeroVector;
    double NextBiteTime = 0;
};

UCLASS()
class NURSERYPREVIEW_API ANurseryPreviewMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ANurseryPreviewMode();

protected:
    virtual void BeginPlay() override;
    virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
    virtual void Tick(float DeltaSeconds) override;

private:
    struct FReefFish
    {
        TWeakObjectPtr<AStaticMeshActor> Actor;
        FVector Home;
        FVector Heading;
        float Phase;
        int32 School;
    };
    TArray<FReefFish> ReefFish;
    void AdvanceSchool(float DeltaSeconds, const FVector* Player);
};
