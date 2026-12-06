#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "NurseryFishAnimInstance.generated.h"

class UAnimSequence;

USTRUCT()
struct FNurseryFishAnimProxy : public FAnimInstanceProxy
{
    GENERATED_BODY()

    FNurseryFishAnimProxy() = default;
    explicit FNurseryFishAnimProxy(UAnimInstance* InAnimInstance)
        : FAnimInstanceProxy(InAnimInstance)
    {
    }

    // Worker-thread cached clips (copied safely in PreUpdate on game thread)
    const UAnimSequence* ClipIdle = nullptr;
    const UAnimSequence* ClipSlow = nullptr;
    const UAnimSequence* ClipFast = nullptr;
    const UAnimSequence* ClipTurnL = nullptr;
    const UAnimSequence* ClipTurnR = nullptr;
    const UAnimSequence* ClipBite = nullptr;

    // Smoothed blend weights (ZERO hard snap cuts!)
    float IdleW = 1.f;
    float SlowW = 0.f;
    float FastW = 0.f;
    float TurnLW = 0.f;
    float TurnRW = 0.f;
    float BiteW = 0.f;

    // Continuous phase-locked locomotion clock [0..1) + bite clock
    float LocomotionPhase = 0.f;
    float BiteTimeSec = 0.f;

    // Targets pushed from game thread in PreUpdate
    float TargetSpeedFrac = 0.f;
    float TargetTurnBend = 0.f;
    float TargetBurstFactor = 0.5f;
    float TargetBiteElapsed = -1.f;
    bool bTargetFastSwim = false;
    bool bTargetTitleIdle = true;

protected:
    virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override;
    virtual void Update(float DeltaSeconds) override;
    virtual bool Evaluate(FPoseContext& Output) override;
};

UCLASS(Transient)
class NURSERYPREVIEW_API UNurseryFishAnimInstance : public UAnimInstance
{
    GENERATED_BODY()

public:
    void SetSwimClips(
        UAnimSequence* InIdle,
        UAnimSequence* InSlow,
        UAnimSequence* InFast,
        UAnimSequence* InTurnL,
        UAnimSequence* InTurnR,
        UAnimSequence* InBite);

    void SetSwimParameters(
        bool bInTitleIdle,
        float InSpeedFrac,
        bool bInFastSwim,
        float InTurnBend,
        float InBurstFactor,
        float InBiteElapsed);

    bool HasValidClips() const { return IdleClip != nullptr || SlowClip != nullptr; }

protected:
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
    virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;

    friend struct FNurseryFishAnimProxy;

    UPROPERTY(Transient) TObjectPtr<UAnimSequence> IdleClip = nullptr;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> SlowClip = nullptr;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> FastClip = nullptr;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> TurnLClip = nullptr;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> TurnRClip = nullptr;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> BiteClip = nullptr;

    bool bTitleIdle = true;
    float SpeedFrac = 0.f;
    bool bFastSwim = false;
    float TurnBend = 0.f;
    float BurstFactor = 0.5f;
    float BiteElapsed = -1.f;
};
