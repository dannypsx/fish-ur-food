#include "NurseryFishAnimInstance.h"

#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "AnimationRuntime.h"

void UNurseryFishAnimInstance::SetSwimClips(
    UAnimSequence* InIdle,
    UAnimSequence* InSlow,
    UAnimSequence* InFast,
    UAnimSequence* InTurnL,
    UAnimSequence* InTurnR,
    UAnimSequence* InBite)
{
    IdleClip = InIdle;
    SlowClip = InSlow;
    FastClip = InFast;
    TurnLClip = InTurnL;
    TurnRClip = InTurnR;
    BiteClip = InBite;
}

void UNurseryFishAnimInstance::SetSwimParameters(
    bool bInTitleIdle,
    float InSpeedFrac,
    bool bInFastSwim,
    float InTurnBend,
    float InBurstFactor,
    float InBiteElapsed)
{
    bTitleIdle = bInTitleIdle;
    SpeedFrac = FMath::Clamp(InSpeedFrac, 0.f, 1.25f);
    bFastSwim = bInFastSwim;
    TurnBend = FMath::Clamp(InTurnBend, -1.f, 1.f);
    BurstFactor = FMath::Clamp(InBurstFactor, 0.f, 1.f);
    BiteElapsed = InBiteElapsed;
}

FAnimInstanceProxy* UNurseryFishAnimInstance::CreateAnimInstanceProxy()
{
    return new FNurseryFishAnimProxy(this);
}

void UNurseryFishAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
    delete InProxy;
}

void FNurseryFishAnimProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
    FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);

    if (const UNurseryFishAnimInstance* Inst = Cast<UNurseryFishAnimInstance>(InAnimInstance))
    {
        ClipIdle = Inst->IdleClip.Get();
        ClipSlow = Inst->SlowClip.Get();
        ClipFast = Inst->FastClip.Get();
        ClipTurnL = Inst->TurnLClip.Get();
        ClipTurnR = Inst->TurnRClip.Get();
        ClipBite = Inst->BiteClip.Get();

        bTargetTitleIdle = Inst->bTitleIdle;
        TargetSpeedFrac = Inst->SpeedFrac;
        bTargetFastSwim = Inst->bFastSwim;
        TargetTurnBend = Inst->TurnBend;
        TargetBurstFactor = Inst->BurstFactor;
        TargetBiteElapsed = Inst->BiteElapsed;
    }
}

void FNurseryFishAnimProxy::Update(float DeltaSeconds)
{
    FAnimInstanceProxy::Update(DeltaSeconds);

    const float Dt = FMath::Clamp(DeltaSeconds, 0.f, 0.1f);

    // Biological Coral Hind tail-beat frequency (motion_spec.json: 0.75 Hz cruise -> 1.50 Hz burst)
    // modulated smoothly by Burst-and-Coast glide factor so strokes feel living instead of robotic!
    const float EffectiveSpeed = bTargetTitleIdle ? 0.f : TargetSpeedFrac;
    const float BaseHz = bTargetTitleIdle
        ? 0.62f
        : (bTargetFastSwim
            ? FMath::Lerp(1.18f, 1.58f, FMath::Clamp(EffectiveSpeed, 0.f, 1.f))
            : FMath::Lerp(0.60f, 1.10f, FMath::Clamp(EffectiveSpeed, 0.f, 1.f)) * FMath::Lerp(0.76f, 1.18f, TargetBurstFactor));

    LocomotionPhase = FMath::Fmod(LocomotionPhase + Dt * BaseHz, 1.0f);
    if (LocomotionPhase < 0.f)
        LocomotionPhase += 1.0f;

    // Continuous smooth blend weights across all 6 clips (ZERO hard cuts!)
    float GoalIdle = 0.f;
    float GoalSlow = 0.f;
    float GoalFast = 0.f;
    float GoalTurnL = 0.f;
    float GoalTurnR = 0.f;

    if (bTargetTitleIdle || EffectiveSpeed < 0.04f)
    {
        GoalIdle = 1.f;
    }
    else
    {
        const float CruiseMix = FMath::SmoothStep(0.03f, 0.24f, EffectiveSpeed);
        const float FastMix = bTargetFastSwim
            ? FMath::SmoothStep(0.28f, 0.72f, EffectiveSpeed)
            : FMath::SmoothStep(0.58f, 0.96f, EffectiveSpeed);
        GoalIdle = 1.f - CruiseMix;
        GoalFast = CruiseMix * FastMix;
        GoalSlow = CruiseMix * (1.f - FastMix);

        // Smooth proportional turn clip blend (no binary 0.45 threshold snapping!)
        const float AbsTurn = FMath::Abs(TargetTurnBend);
        const float TurnAlpha = FMath::SmoothStep(0.18f, 0.78f, AbsTurn) * 0.68f;
        if (TurnAlpha > 0.001f)
        {
            const float LocoKeep = 1.f - TurnAlpha;
            GoalIdle *= LocoKeep;
            GoalSlow *= LocoKeep;
            GoalFast *= LocoKeep;
            if (TargetTurnBend > 0.f)
                GoalTurnR = TurnAlpha;
            else
                GoalTurnL = TurnAlpha;
        }
    }

    const float GoalBite = (TargetBiteElapsed >= 0.f && ClipBite != nullptr) ? 0.92f : 0.f;
    if (TargetBiteElapsed >= 0.f)
    {
        BiteTimeSec = TargetBiteElapsed * 1.25f;
    }

    IdleW = FMath::FInterpTo(IdleW, GoalIdle, Dt, 7.0f);
    SlowW = FMath::FInterpTo(SlowW, GoalSlow, Dt, 7.0f);
    FastW = FMath::FInterpTo(FastW, GoalFast, Dt, 8.0f);
    TurnLW = FMath::FInterpTo(TurnLW, GoalTurnL, Dt, 9.5f);
    TurnRW = FMath::FInterpTo(TurnRW, GoalTurnR, Dt, 9.5f);
    BiteW = FMath::FInterpTo(BiteW, GoalBite, Dt, GoalBite > BiteW ? 20.f : 9.f);
}

bool FNurseryFishAnimProxy::Evaluate(FPoseContext& Output)
{
    struct FWeightedClip
    {
        const UAnimSequence* Seq = nullptr;
        float Weight = 0.f;
        float SampleTime = 0.f;
    };

    TArray<FWeightedClip, TInlineAllocator<6>> Active;
    auto TryAdd = [&](const UAnimSequence* Seq, float Weight, bool bUseBiteClock)
    {
        if (!Seq || Weight <= 0.005f)
            return;
        const float PlayLen = FMath::Max(0.01f, Seq->GetPlayLength());
        const float Time = bUseBiteClock
            ? FMath::Clamp(BiteTimeSec, 0.f, PlayLen)
            : FMath::Fmod(LocomotionPhase * PlayLen, PlayLen);
        Active.Add({ Seq, Weight, Time });
    };

    const float LocoScale = FMath::Clamp(1.f - BiteW * 0.72f, 0.15f, 1.f);
    TryAdd(ClipIdle, IdleW * LocoScale, false);
    TryAdd(ClipSlow, SlowW * LocoScale, false);
    TryAdd(ClipFast, FastW * LocoScale, false);
    TryAdd(ClipTurnL, TurnLW * LocoScale, false);
    TryAdd(ClipTurnR, TurnRW * LocoScale, false);
    TryAdd(ClipBite, BiteW, true);

    if (Active.Num() == 0)
    {
        if (ClipIdle)
        {
            const float PlayLen = FMath::Max(0.01f, ClipIdle->GetPlayLength());
            FAnimationPoseData OutData(Output);
            ClipIdle->GetAnimationPose(OutData, FAnimExtractContext(static_cast<double>(FMath::Fmod(LocomotionPhase * PlayLen, PlayLen)), false));
            return true;
        }
        Output.ResetToRefPose();
        return true;
    }

    if (Active.Num() == 1)
    {
        FAnimationPoseData OutData(Output);
        Active[0].Seq->GetAnimationPose(OutData, FAnimExtractContext(static_cast<double>(Active[0].SampleTime), false));
        return true;
    }

    float WeightSum = 0.f;
    for (const FWeightedClip& Item : Active)
        WeightSum += Item.Weight;
    if (WeightSum <= KINDA_SMALL_NUMBER)
    {
        Output.ResetToRefPose();
        return true;
    }

    const int32 NumPoses = Active.Num();
    TArray<FCompactPose, TInlineAllocator<6>> SourcePoses;
    TArray<FBlendedCurve, TInlineAllocator<6>> SourceCurves;
    TArray<UE::Anim::FStackAttributeContainer, TInlineAllocator<6>> SourceAttrs;
    TArray<float, TInlineAllocator<6>> Weights;

    SourcePoses.SetNum(NumPoses);
    SourceCurves.SetNum(NumPoses);
    SourceAttrs.SetNum(NumPoses);
    Weights.SetNum(NumPoses);

    const FBoneContainer& BoneContainer = Output.Pose.GetBoneContainer();
    for (int32 i = 0; i < NumPoses; ++i)
    {
        SourcePoses[i].SetBoneContainer(&BoneContainer);
        SourceCurves[i].InitFrom(Output.Curve);
        FAnimationPoseData PoseData(SourcePoses[i], SourceCurves[i], SourceAttrs[i]);
        Active[i].Seq->GetAnimationPose(PoseData, FAnimExtractContext(static_cast<double>(Active[i].SampleTime), false));
        Weights[i] = Active[i].Weight / WeightSum;
    }

    FAnimationPoseData OutData(Output);
    FAnimationRuntime::BlendPosesTogether(
        MakeArrayView(SourcePoses),
        MakeArrayView(SourceCurves),
        MakeArrayView(SourceAttrs),
        MakeArrayView(Weights),
        OutData);
    return true;
}
