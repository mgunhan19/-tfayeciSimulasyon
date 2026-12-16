// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EFireTypes.h"
#include "FireActor.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UNiagaraComponent;
class UNiagaraSystem;
class UAudioComponent;
class UPointLightComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFireExtinguishedSignature, AFireActor*, ExtinguishedFire);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDangerousReactionSignature, AFireActor*, FireActor, FString, WarningMessage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnFireStageChangedSignature, AFireActor*, FireActor, EFireStage, OldStage, EFireStage, NewStage);

/**
 * Yangın ve Alev Odağı Aktörü
 * Evre tabanlı yanma dinamiği (Başlangıç, Yayılma, Tam Gelişmiş, Sönme),
 * malzeme bazlı ısı yayılımı, Niagara alev/kıvılcım/tavan dumanı, dinamik ışık ve ses içerir.
 */
UCLASS()
class SIMULASYON_GAME_API AFireActor : public AActor
{
	GENERATED_BODY()

public:
	AFireActor();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;

	// ----------------- BİLEŞENLER -----------------
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fire|Components")
	USphereComponent* InteractionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fire|Components")
	UStaticMeshComponent* BaseMesh;

	/** Ana alev Niagara bileşeni (Yakın/Orta: 3D Niagara Fluids Hacimsel Gaz Yangını) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fire|Components")
	UNiagaraComponent* FireNiagaraComponent;

	/** İkincil yüzey yayılım alev noktası (tek blok görünümü kırmak için) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fire|Components")
	UNiagaraComponent* SecondaryFlameNiagaraComponent;

	/** Yükselen kıvılcım ve kor (ember) Niagara bileşeni */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fire|Components")
	UNiagaraComponent* SparksNiagaraComponent;

	/** Tavanda biriken hacimli duman Niagara bileşeni */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fire|Components")
	UNiagaraComponent* SmokeNiagaraComponent;

	/** Uzak mesafe performans LOD alevi (2D Gas / Flipbook) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|VFX")
	UNiagaraSystem* FarLODFlameAsset = nullptr;

	/** 3D Niagara Fluids hacimsel yangın simülasyonunu kullan (false: yüksek FPS 2D Niagara Fluids akışkan yangın + duman) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|VFX")
	bool bUseVolumetricFluids = false;

	/** Alev ışığı dinamik gölge üretsin (duvar ve mobilyalarda gerçekçi titrek gölge) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Lighting & Audio")
	bool bCastFireShadows = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fire|Components")
	UPointLightComponent* FireLight;

	/** Katman 1: Alçak frekanslı sıcak yangın uğultusu */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fire|Components")
	UAudioComponent* FireAudio;

	/** Katman 2: Parlak ahşap/alev çıtırtısı */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fire|Components")
	UAudioComponent* CrackleAudio;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fire|Components")
	UAudioComponent* SizzleAudio;

	// ----------------- NİAGARA VFX VARLIKLARI -----------------
	/** Alev Niagara sistemi (Boş bırakılırsa /Game/FireSimulation/VFX/NS_Fire_Flame otomatik yüklenir) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|VFX")
	UNiagaraSystem* FlameNiagaraAsset = nullptr;

	/** Kıvılcım Niagara sistemi (Boş bırakılırsa /Game/FireSimulation/VFX/NS_Fire_Sparks otomatik yüklenir) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|VFX")
	UNiagaraSystem* SparksNiagaraAsset = nullptr;

	/** Tavanda biriken duman Niagara sistemi (Boş bırakılırsa /Game/FireSimulation/VFX/NS_Fire_CeilingSmoke otomatik yüklenir) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|VFX")
	UNiagaraSystem* SmokeNiagaraAsset = nullptr;

	/** Duman yoğunluğu çarpanı */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|VFX", meta = (ClampMin = "0.0", ClampMax = "3.0"))
	float SmokeDensityMultiplier = 1.0f;

	/** Tavan raycast başarısız olursa kullanılacak varsayılan tavan yüksekliği (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|VFX", meta = (ClampMin = "80.0", ClampMax = "600.0"))
	float DefaultCeilingHeight = 260.0f;

	/** Eski geçici Debug küre çizimlerini göster (Niagara aktifken varsayılan kapalı) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|VFX")
	bool bShowDebugVisuals = false;

	// ----------------- YANGIN PARAMETRELERİ -----------------
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Properties")
	EFireClass FireClass = EFireClass::ClassA_Solid;

	/** Opsiyonel yangın sınıflandırma Data Asset'i (Boşsa varsayılan uluslararası matris kullanılır) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Properties")
	TObjectPtr<class UFireClassificationDataAsset> FireClassificationData = nullptr;

	/** Gaz vanası açıkken müdahale sonucu biriken yeniden tutuşma / patlama riski (0-100) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fire|Properties")
	float GasExplosionRiskAccum = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fire|Properties")
	EFireState FireState = EFireState::Active;

	/** Mevcut yangın gelişim evresi */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fire|Stages")
	EFireStage FireStage = EFireStage::Growth;

	/** Yangının oyuna başlayacağı ilk evre */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Stages")
	EFireStage InitialStage = EFireStage::Growth;

	/** Mevcut alev gücü (0: Söndü, 100: Tam alev) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Properties", meta = (ClampMin = "0.0", ClampMax = "100.0"))
	float CurrentIntensity = 45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Properties", meta = (ClampMin = "10.0", ClampMax = "200.0"))
	float MaxIntensity = 100.0f;

	/** Yangının çevresine verdiği anlık ısı (Santigrat derece - evreye göre güncellenir) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Properties")
	float TemperatureCelsius = 450.0f;

	/** Tam gelişmiş evredeki tepe sıcaklık (°C) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Properties", meta = (ClampMin = "200.0", ClampMax = "1200.0"))
	float PeakTemperatureCelsius = 780.0f;

	/** Söndürme zorluk katsayısı */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Properties", meta = (ClampMin = "0.1", ClampMax = "5.0"))
	float ExtinguishResistance = 1.0f;

	// ----------------- EVRE VE YAKIT DİNAMİĞİ -----------------
	/** Yangının saniyede büyüme hızı (şiddet/sn) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Stages", meta = (ClampMin = "0.0", ClampMax = "25.0"))
	float BurnGrowthRate = 2.8f;

	/** Sönme (Decay) evresinde saniyedeki şiddet düşüş hızı */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Stages", meta = (ClampMin = "0.1", ClampMax = "20.0"))
	float DecayRate = 1.5f;

	/** Kalan yanıcı yakıt miktarı */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Stages", meta = (ClampMin = "0.0", ClampMax = "1000.0"))
	float CurrentFuel = 180.0f;

	/** Başlangıç maksimum yakıt miktarı */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Stages", meta = (ClampMin = "10.0", ClampMax = "1000.0"))
	float MaxFuel = 180.0f;

	/** Tam şiddette saniyede tüketilen yakıt */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Stages", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float FuelConsumptionRate = 0.45f;

	/** Yayılma (Growth) evresine geçiş şiddet yüzdesi (%) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Stages", meta = (ClampMin = "5.0", ClampMax = "90.0"))
	float GrowthStageThreshold = 30.0f;

	/** Tam Gelişmiş (FullyDeveloped) evresine geçiş şiddet yüzdesi (%) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Stages", meta = (ClampMin = "20.0", ClampMax = "100.0"))
	float FullyDevelopedThreshold = 75.0f;

	/** Sönme (Decay) evresine geçiş için kalan yakıt yüzdesi (%) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Stages", meta = (ClampMin = "1.0", ClampMax = "50.0"))
	float DecayFuelThresholdPercent = 15.0f;

	// ----------------- YAYILMA PARAMETRELERİ -----------------
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Spread")
	bool bCanSpread = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Spread", meta = (ClampMin = "50.0", ClampMax = "1000.0"))
	float SpreadRadius = 320.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Spread", meta = (ClampMin = "1.0", ClampMax = "60.0"))
	float SpreadInterval = 8.0f;

	/** Yakındaki yanıcı nesnelere saniyede aktarılan taban ısı gücü (°C/sn) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Spread", meta = (ClampMin = "5.0", ClampMax = "250.0"))
	float HeatTransferPower = 48.0f;

	/** Sahnede aynı anda bulunabilecek maksimum aktif yangın sayısı (performans koruması) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Spread", meta = (ClampMin = "1", ClampMax = "30"))
	int32 MaxActiveFiresInWorld = 12;

	// ----------------- IŞIK & SES PARAMETRELERİ -----------------
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Lighting & Audio", meta = (ClampMin = "1.0", ClampMax = "500.0"))
	float MinLightIntensity = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Lighting & Audio", meta = (ClampMin = "5.0", ClampMax = "1000.0"))
	float MaxLightIntensity = 42.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Lighting & Audio", meta = (ClampMin = "1.0", ClampMax = "30.0"))
	float LightFlickerSpeed = 9.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Lighting & Audio", meta = (ClampMin = "0.0", ClampMax = "0.6"))
	float LightFlickerAmplitude = 0.22f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Lighting & Audio", meta = (ClampMin = "400.0", ClampMax = "5000.0"))
	float AudioHearingRadius = 2200.0f;

	/** Katman 1 (Uğultu) ses seviyesi çarpanı */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Lighting & Audio", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float RumbleLayerVolume = 0.85f;

	/** Katman 2 (Çıtırtı) ses seviyesi çarpanı */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Lighting & Audio", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float CrackleLayerVolume = 1.0f;

	/** Katman 3 (Rastgele alev patlaması) minimum/maksimum aralık (sn) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Lighting & Audio", meta = (ClampMin = "0.5", ClampMax = "20.0"))
	float PopBurstMinInterval = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Lighting & Audio", meta = (ClampMin = "1.0", ClampMax = "30.0"))
	float PopBurstMaxInterval = 6.5f;

	// ----------------- BACKDRAFT & PERFORMANS (LOD) -----------------
	/** Kapalı oda oksijen yüzdesi (Düşük oksijen + ani kapı açılması backdraft tetikler) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Backdraft", meta = (ClampMin = "0.0", ClampMax = "100.0"))
	float RoomOxygenLevel = 100.0f;

	/** Bu yangın kapalı/havasız bir odada mı? */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Backdraft")
	bool bIsEnclosedRoom = false;

	/** Backdraft tetiklenmesi için oksijen eşiği (%) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Backdraft", meta = (ClampMin = "5.0", ClampMax = "60.0"))
	float BackdraftOxygenThreshold = 35.0f;

	/** Niagara kıvılcım LOD kapatma mesafesi (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Performance")
	float LODMidDistance = 2400.0f;

	/** Niagara tüm efektleri duraklatma mesafesi (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire|Performance")
	float LODCullDistance = 4500.0f;

	// ----------------- OLAYLAR / DELEGATES -----------------
	UPROPERTY(BlueprintAssignable, Category = "Fire|Events")
	FOnFireExtinguishedSignature OnFireExtinguished;

	UPROPERTY(BlueprintAssignable, Category = "Fire|Events")
	FOnDangerousReactionSignature OnDangerousReaction;

	UPROPERTY(BlueprintAssignable, Category = "Fire|Events")
	FOnFireStageChangedSignature OnFireStageChanged;

	// ----------------- FONKSİYONLAR -----------------
	/** Söndürücü müdahalesini uygula */
	UFUNCTION(BlueprintCallable, Category = "Fire|Interactions")
	bool ApplyExtinguishAgent(EExtinguisherAgentType AgentType, float ExtinguishPower, float DeltaTime);

	/** Yangını alevlendir / başlat */
	UFUNCTION(BlueprintCallable, Category = "Fire|Interactions")
	void Ignite();

	/** Yangını tamamen söndür */
	UFUNCTION(BlueprintCallable, Category = "Fire|Interactions")
	void ExtinguishCompletely();

	/** Çevreye alev sıçrat */
	UFUNCTION(BlueprintCallable, Category = "Fire|Interactions")
	void AttemptSpreadFire();

	/** Yangın evresini açıkça ayarla ve olayı yayınla */
	UFUNCTION(BlueprintCallable, Category = "Fire|Stages")
	void SetFireStage(EFireStage NewStage);

	/** Kapalı odaya ani oksijen girişinde Backdraft (ters alev patlaması) tetikle */
	UFUNCTION(BlueprintCallable, Category = "Fire|Backdraft")
	void TriggerBackdraft();

	/** Yangın tamamen sönmüş mü? */
	UFUNCTION(BlueprintPure, Category = "Fire|Properties")
	bool IsExtinguished() const { return FireState == EFireState::Extinguished; }

	/** Mevcut alev oranını döndür (0.0 - 1.0) */
	UFUNCTION(BlueprintPure, Category = "Fire|Properties")
	float GetIntensityRatio() const { return (MaxIntensity > 0.0f) ? FMath::Clamp(CurrentIntensity / MaxIntensity, 0.0f, 1.0f) : 0.0f; }

	/** Kalan yakıt oranını döndür (0.0 - 1.0) */
	UFUNCTION(BlueprintPure, Category = "Fire|Stages")
	float GetFuelRatio() const { return (MaxFuel > 0.0f) ? FMath::Clamp(CurrentFuel / MaxFuel, 0.0f, 1.0f) : 0.0f; }

	/** Bu yangının ürettiği dumanın görüş azaltma katkısı (0.0 - 1.0) */
	UFUNCTION(BlueprintPure, Category = "Fire|VFX")
	float GetSmokeVisibilityFactor() const;

	/** Mevcut evrenin Türkçe adını döndür */
	UFUNCTION(BlueprintPure, Category = "Fire|Stages")
	FString GetStageDisplayName() const;

private:
	FTimerHandle SpreadTimerHandle;
	float FlickerTime = 0.0f;
	float HeatSpreadTimer = 0.0f;
	float TimeSinceExtinguishHit = 999.0f;
	float DetectedCeilingOffset = 260.0f;
	float SmokeTimer = 0.0f;
	float PopBurstTimer = 3.0f;
	float PitchSeedOffset = 0.0f;
	float WrongAgentFeedbackCooldown = 0.0f;

	void InitializeNiagaraSystems();
	void DetectCeilingHeight();
	void UpdateFireStageAndFuel(float DeltaTime);
	void TransferHeatToNearbyFlammables(float DeltaTime);
	void UpdateDynamicLighting(float DeltaTime);
	void UpdateDynamicAudio(float DeltaTime, float DistToPlayer);
	void UpdateNiagaraParameters(float DistToPlayer);
	void UpdateVisualsAndSound();
	void DrawOptionalDebugVisuals(float DeltaTime, float DistToPlayer);
};
