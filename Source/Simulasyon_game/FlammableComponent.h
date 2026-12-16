// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EFireTypes.h"
#include "FlammableComponent.generated.h"

class AFireActor;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnFlammableIgnitedSignature, UFlammableComponent*, FlammableComp, AFireActor*, SpawnedFire);

/**
 * Yanıcı Nesne Bileşeni
 * Sahnedeki mobilya ve nesnelere malzeme tipine göre tutuşma sıcaklığı,
 * yanma hızı ve yayılma davranışı kazandırır.
 */
UCLASS(ClassGroup = (FireSimulation), meta = (BlueprintSpawnableComponent))
class SIMULASYON_GAME_API UFlammableComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFlammableComponent();

protected:
	virtual void BeginPlay() override;

public:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// ----------------- MALZEME & YANMA AYARLARI -----------------
	/** Nesnenin malzeme tipi */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flammable|Properties")
	EFlammableMaterialType MaterialType = EFlammableMaterialType::Wood;

	/** BeginPlay'de malzeme tipine göre varsayılan değerleri otomatik uygula */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flammable|Properties")
	bool bUseMaterialDefaults = true;

	/** Tutuşma eşiği sıcaklığı (Santigrat derece) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flammable|Properties", meta = (ClampMin = "50.0", ClampMax = "1200.0"))
	float IgnitionTemperature = 280.0f;

	/** Ortam sıcaklığı (Santigrat derece) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flammable|Properties")
	float AmbientTemperature = 22.0f;

	/** Isı emme katsayısı (Malzemeye göre ne kadar hızlı ısındığı) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flammable|Properties", meta = (ClampMin = "0.1", ClampMax = "5.0"))
	float HeatAbsorptionRate = 1.0f;

	/** Isı kaynağı uzaklaştığında saniyedeki soğuma miktarı (°C/sn) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flammable|Properties", meta = (ClampMin = "0.5", ClampMax = "100.0"))
	float CoolingRate = 8.0f;

	/** Tutuştuğunda oluşan yangının büyüme hızı çarpanı */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flammable|Properties", meta = (ClampMin = "0.2", ClampMax = "4.0"))
	float BurnRateMultiplier = 1.0f;

	/** Bu nesnenin yakıt kapasitesi (Yeni oluşan FireActor'a aktarılır) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flammable|Properties", meta = (ClampMin = "10.0", ClampMax = "500.0"))
	float FuelAmount = 100.0f;

	/** Tutuştuğunda duman yoğunluğu çarpanı (Plastik/Kumaş daha yoğun duman üretir) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flammable|Properties", meta = (ClampMin = "0.2", ClampMax = "3.0"))
	float SmokeMultiplier = 1.0f;

	/** Tutuşma anında üretilecek yangın aktörü sınıfı */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flammable|Properties")
	TSubclassOf<AFireActor> FireActorClass;

	/** Yanarken saniyedeki kömürleşme/kararma hızı (0..1) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flammable|Charring", meta = (ClampMin = "0.01", ClampMax = "0.5"))
	float CharRate = 0.06f;

	/** Kömürleşme görsel kararma geçişini etkinleştir */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flammable|Charring")
	bool bEnableCharringVisual = true;

	// ----------------- ANLIK DURUM -----------------
	/** Nesnenin mevcut sıcaklığı (°C) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Flammable|State")
	float CurrentTemperature = 22.0f;

	/** Kömürleşme / kararma oranı (0: Temiz, 1: Tamamen kömürleşmiş) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Flammable|Charring")
	float CharAmount = 0.0f;

	/** Nesne şu an yanıyor mu? */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Flammable|State")
	bool bIsIgnited = false;

	/** Bu nesne tamamen yanıp kül olduysa tekrar tutuşmasın */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Flammable|State")
	bool bHasBurnedOut = false;

	/** Bu nesne üzerinde yanan aktif yangın aktörü */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Flammable|State")
	TWeakObjectPtr<AFireActor> ActiveFireActor;

	// ----------------- OLAYLAR -----------------
	UPROPERTY(BlueprintAssignable, Category = "Flammable|Events")
	FOnFlammableIgnitedSignature OnFlammableIgnited;

	// ----------------- FONKSİYONLAR -----------------
	/** Seçili MaterialType'a göre gerçekçi fiziksel varsayılanları uygula */
	UFUNCTION(BlueprintCallable, Category = "Flammable|Actions")
	void ApplyMaterialDefaults();

	/** Yakındaki bir yangından ısı aktarımı al; tutuşma eşiğine ulaşırsa alev al */
	UFUNCTION(BlueprintCallable, Category = "Flammable|Actions")
	bool ReceiveHeat(float HeatAmount, float DeltaTime, AFireActor* SourceFire = nullptr);

	/** Tutuşmaya ne kadar yaklaşıldığını döndür (0.0 - 1.0) */
	UFUNCTION(BlueprintPure, Category = "Flammable|State")
	float GetIgnitionProgress() const;

	/** Bu nesne şu an tutuşabilir durumda mı? */
	UFUNCTION(BlueprintPure, Category = "Flammable|State")
	bool CanIgnite() const;

	/** Aktör adına/etiketine göre uygun malzeme tipini tahmin et */
	static EFlammableMaterialType GuessMaterialFromActorName(const FString& ActorLabel);

private:
	/** Son ısı alımından bu yana geçen süre (soğuma gecikmesi için) */
	float TimeSinceLastHeat = 0.0f;

	/** Kömürleşme için önbelleğe alınmış dinamik materyaller */
	UPROPERTY(Transient)
	TArray<class UMaterialInstanceDynamic*> CharDynamicMaterials;

	bool bCharMaterialsInitialized = false;

	/** Dinamik materyalleri hazırla ve kömürleşme oranını uygula */
	void UpdateCharringVisual(float DeltaTime);

	/** Tutuşma gerçekleştiğinde yeni bir FireActor spawn et */
	void IgniteObject(AFireActor* SourceFire);

	/** Oluşturulan yangın söndüğünde durumu güncelle */
	UFUNCTION()
	void HandleSpawnedFireExtinguished(AFireActor* ExtinguishedFire);
};
