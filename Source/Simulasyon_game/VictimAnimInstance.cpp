// Copyright Epic Games, Inc. All Rights Reserved.

#include "VictimAnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"

namespace
{
	float AdvancePoseTime(const UAnimSequence* Sequence, float Time, float Rate, bool bLoop, float DeltaSeconds)
	{
		if (!Sequence)
		{
			return 0.0f;
		}
		const float Length = FMath::Max(0.01f, Sequence->GetPlayLength());
		const float NewTime = Time + Rate * DeltaSeconds;
		return bLoop ? FMath::Fmod(FMath::Max(0.0f, NewTime), Length) : FMath::Clamp(NewTime, 0.0f, Length);
	}
}

/** Pozları iş parçacığında hesaplayan vekil: veriler PreUpdate'te oyun iş parçacığından kopyalanır */
struct FVictimAnimProxy : public FAnimInstanceProxy
{
	FVictimAnimProxy(UAnimInstance* Instance)
		: FAnimInstanceProxy(Instance)
	{
	}

	UAnimSequence* Current = nullptr;
	UAnimSequence* Previous = nullptr;
	float CurrentTime = 0.0f;
	float PreviousTime = 0.0f;
	bool bCurrentLoop = false;
	bool bPreviousLoop = false;
	float CurrentWeight = 1.0f;

	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override
	{
		FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);

		if (const UVictimAnimInstance* Victim = Cast<UVictimAnimInstance>(InAnimInstance))
		{
			Current = Victim->CurrentSequence;
			Previous = Victim->PreviousSequence;
			CurrentTime = Victim->CurrentTime;
			PreviousTime = Victim->PreviousTime;
			bCurrentLoop = Victim->bCurrentLoop;
			bPreviousLoop = Victim->bPreviousLoop;
			const float Alpha = (Previous && Victim->BlendDuration > KINDA_SMALL_NUMBER)
				? FMath::Clamp(Victim->BlendElapsed / Victim->BlendDuration, 0.0f, 1.0f)
				: 1.0f;
			CurrentWeight = FMath::SmoothStep(0.0f, 1.0f, Alpha);
		}
	}

	virtual bool Evaluate(FPoseContext& Output) override
	{
		if (!Current)
		{
			Output.ResetToRefPose();
			return true;
		}

		const FAnimExtractContext CurrentContext(static_cast<double>(CurrentTime), false, FDeltaTimeRecord(), bCurrentLoop);
		if (!Previous || CurrentWeight >= 0.999f)
		{
			Output.ResetToRefPose();
			FAnimationPoseData OutData(Output);
			Current->GetAnimationPose(OutData, CurrentContext);
			return true;
		}

		FPoseContext CurrentPose(Output);
		CurrentPose.ResetToRefPose();
		FAnimationPoseData CurrentData(CurrentPose);
		Current->GetAnimationPose(CurrentData, CurrentContext);

		FPoseContext PreviousPose(Output);
		PreviousPose.ResetToRefPose();
		FAnimationPoseData PreviousData(PreviousPose);
		const FAnimExtractContext PreviousContext(static_cast<double>(PreviousTime), false, FDeltaTimeRecord(), bPreviousLoop);
		Previous->GetAnimationPose(PreviousData, PreviousContext);

		FAnimationPoseData OutData(Output);
		FAnimationRuntime::BlendTwoPosesTogether(CurrentData, PreviousData, CurrentWeight, OutData);
		return true;
	}
};

FAnimInstanceProxy* UVictimAnimInstance::CreateAnimInstanceProxy()
{
	return new FVictimAnimProxy(this);
}

void UVictimAnimInstance::PlayPose(UAnimSequence* Sequence, float StartTime, bool bLoop, float Rate, float BlendTime)
{
	if (!Sequence)
	{
		return;
	}

	PreviousSequence = (BlendTime > 0.0f) ? CurrentSequence : nullptr;
	PreviousTime = CurrentTime;
	PreviousRate = CurrentRate;
	bPreviousLoop = bCurrentLoop;

	CurrentSequence = Sequence;
	CurrentTime = StartTime;
	CurrentRate = Rate;
	bCurrentLoop = bLoop;

	BlendDuration = BlendTime;
	BlendElapsed = 0.0f;
}

void UVictimAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	CurrentTime = AdvancePoseTime(CurrentSequence, CurrentTime, CurrentRate, bCurrentLoop, DeltaSeconds);
	if (PreviousSequence)
	{
		PreviousTime = AdvancePoseTime(PreviousSequence, PreviousTime, PreviousRate, bPreviousLoop, DeltaSeconds);
		BlendElapsed += DeltaSeconds;
		if (BlendElapsed >= BlendDuration)
		{
			PreviousSequence = nullptr;
		}
	}
}
