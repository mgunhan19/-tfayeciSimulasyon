// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FireStationPole.generated.h"

class UStaticMeshComponent;
class USphereComponent;
class UPointLightComponent;
class UAudioComponent;
class AFirefighterCharacter;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPoleSlidSignature, AFirefighterCharacter*, Firefighter);

/**
 * AŞAMA 5: İtfaiye İstasyonu Direği / İniş Borusu (Fire Station Sliding Pole)
 * - İhbar geldiğinde üst kattan yaklaşık 3.5-4.5 saniyelik kontrollü kayma animasyonu
 * - Hafif kamera sallantısı, sürtünme sesi ve eldiven sürtünme efekti
 * - Güvenli sınırlar içinde oyuncu hız kontrolü ([S]/[F] hızlan, [W] eldiven freni)
 * - İniş sonunda kontrol serbest kalır; alternatif olarak merdiven/atlama seçeneği açıktır.
 */
UCLASS()
class SIMULASYON_GAME_API AFireStationPole : public AActor
{
	GENERATED_BODY()

public:
	AFireStationPole();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* PoleMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USphereComponent* TopTriggerZone;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USphereComponent* BottomLandingZone;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UPointLightComponent* AlarmBeaconLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UAudioComponent* SlideAudio;

	// ----------------- DÜZENLENEBİLİR AYARLAR -----------------
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pole|Config")
	float TopZ = 440.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pole|Config")
	float BottomZ = 20.0f;

	/** Varsayılan kayma hızı (~85 cm/sn -> 400 cm yükseklik için ~4.6 saniye akıcı yavaş iniş) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pole|Config", meta = (ClampMin = "50.0", ClampMax = "300.0"))
	float SlideSpeed = 85.0f;

	/** Eldiven freni ile minimum güvenli iniş hızı (cm/sn) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pole|Config", meta = (ClampMin = "40.0", ClampMax = "150.0"))
	float MinSafeSlideSpeed = 58.0f;

	/** Hızlandırma tuşuyla maksimum güvenli iniş hızı (cm/sn) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pole|Config", meta = (ClampMin = "100.0", ClampMax = "320.0"))
	float MaxSafeSlideSpeed = 135.0f;

	/** Kayma sırasında hafif kamera sallantısı genliği (derece) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pole|Effects", meta = (ClampMin = "0.0", ClampMax = "4.0"))
	float CameraShakeAmplitudeDeg = 1.15f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pole|Status")
	bool bIsSliding = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pole|Status")
	AFirefighterCharacter* SlidingCharacter = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pole|Alarm")
	bool bAlarmActive = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pole|Alarm")
	float InitialCountdown = 2.0f;

	UFUNCTION(BlueprintCallable, Category = "Pole|Alarm")
	void ActivateAlarm(bool bPlaySound = false);

	UPROPERTY(BlueprintAssignable, Category = "Pole|Events")
	FOnPoleSlidSignature OnPoleSlid;

	UFUNCTION(BlueprintCallable, Category = "Pole|Actions")
	void StartSlide(AFirefighterCharacter* Firefighter);

	UFUNCTION(BlueprintCallable, Category = "Pole|Actions")
	void EndSlide();

	UFUNCTION()
	void OnTopTriggerBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

private:
	float CurrentSlideZ = 0.0f;
	float CurrentSlideSpeed = 110.0f;
	float SlideElapsed = 0.0f;

	/** Direğe uzanıp tutunma, dönerek kayma, yere basıp direkten ayrılma */
	enum class ESlidePhase : uint8 { Reach, Slide, Land };
	ESlidePhase SlidePhase = ESlidePhase::Reach;
	float PhaseTime = 0.0f;
	FVector ReachStart = FVector::ZeroVector;
	FRotator ReachStartRotation = FRotator::ZeroRotator;
	float SlideStartZ = 0.0f;
	/** Direğin çevresindeki açı (derece). İniş her zaman 0 derecede, garaja bakan yanda biter */
	float StartAngle = 180.0f;
	float SpinDegrees = 360.0f;
	float CurrentAngle = 180.0f;
	TSubclassOf<class UAnimInstance> SavedAnimClass;

	class UVictimAnimInstance* GetPoleAnim() const;
	void PlaceOnPole(float AngleDegrees, float Radius, float Z);
	void UpdateGrip(float Alpha);
	float AlarmLightPulse = 0.0f;
	FRotator SavedControlRotation = FRotator::ZeroRotator;
};
