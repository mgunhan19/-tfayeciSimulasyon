// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ForestAnimalActor.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class USkeletalMeshComponent;
class UAnimSequence;
class UNiagaraComponent;
class UPointLightComponent;
class UAudioComponent;

/**
 * Orman Hayvanı Türü
 */
UENUM(BlueprintType)
enum class EForestAnimalSpecies : uint8
{
	Deer   UMETA(DisplayName = "Geyik"),
	Fox    UMETA(DisplayName = "Tilki"),
	Rabbit UMETA(DisplayName = "Yavru Geyik"),
	Bird   UMETA(DisplayName = "Orman Kuşu")
};

/**
 * Orman Hayvanı Yapay Zekâ Durumu (State Machine)
 */
UENUM(BlueprintType)
enum class EForestAnimalAIState : uint8
{
	Grazing        UMETA(DisplayName = "Otlama / Sakin"),
	Wandering      UMETA(DisplayName = "Dolaşma"),
	Panicking      UMETA(DisplayName = "Panik"),
	Fleeing        UMETA(DisplayName = "Yangından Kaçış"),
	Trapped        UMETA(DisplayName = "Tuzağa Düşmüş / Sıkışmış"),
	GuidedToSafety UMETA(DisplayName = "Oyuncu Yönlendirmesiyle Güvenli Alana Gidiyor"),
	Rescued        UMETA(DisplayName = "Güvenli Bölgeye Ulaştı (Kurtarıldı)"),
	Dead           UMETA(DisplayName = "Kaybedildi")
};

/**
 * AŞAMA 4: Orman Senaryosu Hayvan AI ve Yönlendirme Aktörü
 * - Normalde dolaşır ve otlar; yangın/duman algılayınca panikleyip kaçar.
 * - Engel/yangın çemberinde sıkışırsa (Trapped) güvenli koridor veya yönlendirme bekler.
 * - Oyuncu korna/siren/bağırma sinyali ([H] veya araç sireni) ve ıslak koridorla hayvanı güvenli bölgeye yönlendirebilir.
 * - Yanan hayvan panik içinde koşarken geçtiği kuru alanları tutuşturur; hortumla söndürülebilir!
 */
UCLASS()
class SIMULASYON_GAME_API AForestAnimalActor : public AActor
{
	GENERATED_BODY()

public:
	AForestAnimalActor();
	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;

	// ----------------- BİLEŞENLER -----------------
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	USphereComponent* CollisionSphere;

	/** Gerçekçi, animasyonlu hayvan modeli (AnimalVarietyPack). Paket yoksa basit parçalı yedek görünüm kullanılır. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	USkeletalMeshComponent* RealMesh;

	/** Ölçeklenmemiş ana gövde pivotu (alt bileşenlerde non-uniform ölçek bozulmasını önler) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	USceneComponent* BodyPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	UStaticMeshComponent* BodyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	UStaticMeshComponent* BellyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	USceneComponent* NeckPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	UStaticMeshComponent* NeckMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	UStaticMeshComponent* HeadMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	UStaticMeshComponent* SnoutMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	UStaticMeshComponent* NoseMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	UStaticMeshComponent* EyeLeftMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	UStaticMeshComponent* EyeRightMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	UStaticMeshComponent* EarLeftMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	UStaticMeshComponent* EarRightMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	UStaticMeshComponent* AntlerBranchLeft;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	UStaticMeshComponent* AntlerBranchRight;

	/** Kalça / omuz eklem pivotları (bacak ve kanat salınımı doğrudan eklemden döner!) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	USceneComponent* HipFL;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	USceneComponent* HipFR;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	USceneComponent* HipBL;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	USceneComponent* HipBR;

	/** Diz eklem pivotları (koşma ve yürüme sırasında gerçekçi bacak bükülmesi!) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	USceneComponent* KneeFL;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	USceneComponent* KneeFR;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	USceneComponent* KneeBL;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	USceneComponent* KneeBR;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	UStaticMeshComponent* LegFL;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	UStaticMeshComponent* LegFR;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	UStaticMeshComponent* LegBL;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	UStaticMeshComponent* LegBR;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	UStaticMeshComponent* LowerLegFL;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	UStaticMeshComponent* LowerLegFR;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	UStaticMeshComponent* LowerLegBL;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	UStaticMeshComponent* LowerLegBR;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	USceneComponent* TailPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	UStaticMeshComponent* TailMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	UStaticMeshComponent* TailTipMesh;

	/** Hayvan tutuştuğunda aktif olan alev Niagara efekti */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	UNiagaraComponent* BurnFlameNiagara;

	/** Hayvan tutuştuğunda aktif olan kıvılcım Niagara efekti */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	UNiagaraComponent* BurnSparksNiagara;

	/** Hayvanın sırtında anında görünen titrek alev çekirdeği */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	UStaticMeshComponent* BurnFlameCoreMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	UPointLightComponent* BurnLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Components")
	UAudioComponent* AnimalAudio;

	// ----------------- DÜZENLENEBİLİR AYARLAR -----------------
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animal|Config")
	EForestAnimalSpecies Species = EForestAnimalSpecies::Deer;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|State")
	EForestAnimalAIState AIState = EForestAnimalAIState::Grazing;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animal|Health", meta = (ClampMin = "10.0", ClampMax = "200.0"))
	float MaxHealth = 100.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Health")
	float Health = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animal|Movement", meta = (ClampMin = "40.0", ClampMax = "400.0"))
	float WalkSpeed = 140.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animal|Movement", meta = (ClampMin = "150.0", ClampMax = "750.0"))
	float FleeSpeed = 380.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animal|AI", meta = (ClampMin = "300.0", ClampMax = "2500.0"))
	float FireDetectionRadius = 1150.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animal|AI", meta = (ClampMin = "100.0", ClampMax = "600.0"))
	float IgnitionDistanceCm = 210.0f;

	/** Güvenli tahliye bölgesi koordinatı */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animal|Rescue")
	FVector SafeZoneLocation = FVector(-1400.0f, -950.0f, 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animal|Rescue", meta = (ClampMin = "150.0", ClampMax = "1200.0"))
	float SafeZoneRadius = 480.0f;

	// Yanan hayvanın koşarken yeni yangın tutuşturma aralığı (sn)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animal|Burning", meta = (ClampMin = "1.0", ClampMax = "15.0"))
	float BurningSpreadInterval = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animal|Health", meta = (ClampMin = "0.5", ClampMax = "30.0"))
	float BurningDamagePerSec = 1.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animal|Health", meta = (ClampMin = "0.2", ClampMax = "15.0"))
	float SmokeHeatDamagePerSec = 0.5f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Burning")
	bool bIsOnFire = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animal|Burning")
	float BurnIntensity = 0.0f;

	// ----------------- API FONKSİYONLARI -----------------
	/** Türü ayarla ve görsel/animasyon oranlarını hemen yenile */
	UFUNCTION(BlueprintCallable, Category = "Animal|Config")
	void SetSpecies(EForestAnimalSpecies NewSpecies);

	/** Oyuncu yönlendirme sinyali (korna / siren / bağırma) aldığında çağrılır */
	UFUNCTION(BlueprintCallable, Category = "Animal|Herding")
	void ReceiveHerdingSignal(const FVector& SignalOrigin, const FVector& SafeTargetLoc);

	/** Hayvanı tutuştur (ateşle temas sonucu) */
	UFUNCTION(BlueprintCallable, Category = "Animal|Burning")
	void IgniteAnimal();

	/** Yanan hayvanı hortumla söndür */
	UFUNCTION(BlueprintCallable, Category = "Animal|Burning")
	bool ExtinguishAnimalFire(float Power, float DeltaTime);

	UFUNCTION(BlueprintPure, Category = "Animal|Info")
	FString GetSpeciesDisplayName() const;

	UFUNCTION(BlueprintPure, Category = "Animal|Info")
	FString GetStateDisplayName() const;

	UFUNCTION(BlueprintPure, Category = "Animal|Health")
	float GetHealthRatio() const { return (MaxHealth > 0.0f) ? FMath::Clamp(Health / MaxHealth, 0.0f, 1.0f) : 0.0f; }

private:
	float StateTimer = 3.0f;
	float AnimTime = 0.0f;
	float GaitCyclePhase = 0.0f;
	float CurrentMoveSpeed = 0.0f;
	float GaitBlendAlpha = 0.0f;
	float RunBlendAlpha = 0.0f;
	float GuidedTimer = 0.0f;
	float BurnSpreadTimer = 2.5f;
	float PanicSoundCooldown = 0.0f;
	FVector MoveDirection = FVector::ForwardVector;
	FVector GuidedTarget = FVector::ZeroVector;
	float BaseGroundZ = 0.0f;
	float BaseBodyZ = 78.0f;
	float UpperLegLength = 34.0f;
	float LowerLegLength = 32.0f;
	float HipFrontX = 36.0f;
	float HipBackX = -36.0f;
	float HipOffsetY = 18.0f;
	float HipOffsetZ = -12.0f;
	FVector BaseNeckLoc = FVector(46.0f, 0.0f, 16.0f);
	FRotator BaseNeckRot = FRotator(22.0f, 0.0f, 0.0f);
	bool bRegisteredWithManager = false;

	/** Gerçekçi model yüklendi mi? */
	bool bUsingRealMesh = false;
	float RealWalkAnimSpeed = 150.0f;
	float RealRunAnimSpeed = 550.0f;
	float BirdFlightHeight = 185.0f;
	float BirdHeight = 185.0f;

	UPROPERTY(Transient)
	UAnimSequence* WalkAnim = nullptr;
	UPROPERTY(Transient)
	UAnimSequence* RunAnim = nullptr;
	UPROPERTY(Transient)
	UAnimSequence* GrazeAnim = nullptr;
	UPROPERTY(Transient)
	UAnimSequence* LookAnim = nullptr;
	UPROPERTY(Transient)
	UAnimSequence* DeathAnim = nullptr;
	UPROPERTY(Transient)
	UAnimSequence* CurrentAnim = nullptr;

	bool TryBuildRealAppearance();
	void PlayRealAnim(UAnimSequence* Anim, bool bLoop, float Rate);
	void UpdateRealAnimation(float DeltaTime);
	void BuildVisualAppearance();
	void UpdateAI(float DeltaTime);
	void UpdateMovementAndObstacles(float DeltaTime);
	void UpdateProceduralAnimation(float DeltaTime);
	void UpdateHealthAndBurning(float DeltaTime);
	void HandleRescued();
	void HandleDeath();
};
