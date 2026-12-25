// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "VictimAnimInstance.generated.h"

class UAnimSequence;

/** Merdiven ve taşıma duruşları. Konumlar gövde uzayındadır (gövde +Y yönüne bakar, sağ taraf -X). */
struct FCarryPoseInputs
{
	/** Merdivende tırmanma: 0 = kapalı, 1 = eller ve ayaklar basamaklarda */
	float LadderAlpha = 0.0f;
	FVector LadderBase = FVector::ZeroVector;
	FVector LadderDir = FVector::UpVector;
	/** Merdivenin tırmanan kişiye bakan yüzü */
	FVector LadderNormal = FVector(0.0f, -1.0f, 0.0f);
	/** Tırmanılan yol (cm), üst kademenin başladığı yer ve elin tutabileceği en üst basamak */
	float LadderS = 0.0f;
	float FlyStart = 1000.0f;
	float TopRung = 1000.0f;

	/** Sağ elin uzandığı kedi */
	float ReachAlpha = 0.0f;
	FVector ReachPoint = FVector::ZeroVector;
	/** Kediyi göğüste tutma: sağ kol ve sol kol ayrı ayrı */
	float CradleRight = 0.0f;
	float CradleLeft = 0.0f;
	/** Yere bırakırken çömelme */
	float Crouch = 0.0f;
	/** Merdiveni sağ omuzda taşıma */
	float Shoulder = 0.0f;

	static constexpr float RungStep = 30.0f;
	static constexpr float FlyOffset = 6.0f;
	bool IsActive() const { return LadderAlpha > 0.001f || ReachAlpha > 0.001f || CradleRight > 0.001f || CradleLeft > 0.001f || Crouch > 0.001f || Shoulder > 0.001f; }
};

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

	/** İstasyon direğine tutunma: 0 = kapalı, 1 = eller direkte, bacaklar direğe sarılı */
	float PoleGripAlpha = 0.0f;
	/** Direğin gövde uzayındaki yatay konumu (gövde +Y yönüne bakar) */
	FVector PoleLocal = FVector(0.0f, 33.0f, 0.0f);
	/** Ellerin kayması ve hafif salınım için geçen süre */
	float PoleTime = 0.0f;

	/** Sağ kolla bir noktayı gösterme: 0 = kapalı */
	float PointAlpha = 0.0f;
	/** Gösterilen nokta (gövde uzayında) */
	FVector PointLocal = FVector(0.0f, 300.0f, 140.0f);

	/** Merdiven, kedi ve omuzda taşıma duruşları */
	FCarryPoseInputs Carry;

	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
};
