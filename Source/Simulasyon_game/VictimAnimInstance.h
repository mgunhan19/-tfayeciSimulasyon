// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "VictimAnimInstance.generated.h"

class UAnimSequence;

/**
 * Kazazede animasyon oynatıcısı.
 * Tek bir animasyonu oynatır; yeni animasyona geçerken iki pozu yumuşakça harmanlar.
 */
UCLASS(Transient, NotBlueprintable)
class SIMULASYON_GAME_API UVictimAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	/** Yeni animasyona geç. Rate 0 ise poz donuk kalır (SetPoseTime ile oynatılabilir). */
	void PlayPose(UAnimSequence* Sequence, float StartTime, bool bLoop, float Rate, float BlendTime);

	void SetPoseRate(float Rate) { CurrentRate = Rate; }
	void SetPoseTime(float Time) { CurrentTime = Time; }

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> CurrentSequence = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> PreviousSequence = nullptr;

	float CurrentTime = 0.0f;
	float CurrentRate = 1.0f;
	bool bCurrentLoop = false;

	float PreviousTime = 0.0f;
	float PreviousRate = 1.0f;
	bool bPreviousLoop = false;

	float BlendDuration = 0.0f;
	float BlendElapsed = 0.0f;

	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
};
