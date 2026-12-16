// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EFireTypes.h"
#include "FireExtinguisher.generated.h"

class UStaticMeshComponent;
class USceneComponent;
class UNiagaraComponent;
class UAudioComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnExtinguisherDepletedSignature, AFireExtinguisher*, Extinguisher);

/**
 * Yangın Söndürücü Ekipman Aktörü (KKT, CO2, Su veya Köpük)
 */
UCLASS()
class SIMULASYON_GAME_API AFireExtinguisher : public AActor
{
	GENERATED_BODY()

public:
	AFireExtinguisher();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;

	// ----------------- BİLEŞENLER -----------------
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Extinguisher|Components")
	UStaticMeshComponent* ExtinguisherMesh;

	/** Püskürtme nozulu çıkış noktası */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Extinguisher|Components")
	USceneComponent* NozzlePoint;

	/** Püskürtme duman/toz/su görseli */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Extinguisher|Components")
	UNiagaraComponent* SprayNiagaraComponent;

	/** Su püskürtme Niagara sistemi (isteğe bağlı özel varlık) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extinguisher|VFX")
	class UNiagaraSystem* WaterSprayNiagaraAsset = nullptr;

	/** Köpük (AFFF) püskürtme Niagara sistemi (ayrı Niagara efekti) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extinguisher|VFX")
	class UNiagaraSystem* FoamSprayNiagaraAsset = nullptr;

	/** Kuru kimyevi toz püskürtme Niagara sistemi */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extinguisher|VFX")
	class UNiagaraSystem* DryChemSprayNiagaraAsset = nullptr;

	/** Püskürtme sesi (Gaz fısıltısı / Tazyikli su / Köpük sesi) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Extinguisher|Components")
	UAudioComponent* SprayAudio;

	// ----------------- ÖZELLİKLER -----------------
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extinguisher|Config")
	EExtinguisherAgentType AgentType = EExtinguisherAgentType::DryChemicalPowder;

	/** Kalan su / ana söndürücü madde miktarı (Kg veya Litre) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extinguisher|Config")
	float CurrentCapacity = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extinguisher|Config")
	float MaxCapacity = 100.0f;

	/** Araç AFFF köpük tankı seviyesi (Litre) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extinguisher|Foam", meta = (ClampMin = "0.0", ClampMax = "3000.0"))
	float CurrentFoamCapacity = 450.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extinguisher|Foam", meta = (ClampMin = "50.0", ClampMax = "3000.0"))
	float MaxFoamCapacity = 450.0f;

	/** Köpük tüketim hızı (L/sn) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extinguisher|Foam", meta = (ClampMin = "1.0", ClampMax = "80.0"))
	float FoamDischargeRate = 14.0f;

	/** Kuru kimyevi toz kapasitesi (Kg) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extinguisher|DryChem", meta = (ClampMin = "0.0", ClampMax = "500.0"))
	float CurrentDryChemCapacity = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extinguisher|DryChem", meta = (ClampMin = "10.0", ClampMax = "500.0"))
	float MaxDryChemCapacity = 120.0f;

	/** Kuru toz tüketim hızı (Kg/sn) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extinguisher|DryChem", meta = (ClampMin = "1.0", ClampMax = "40.0"))
	float DryChemDischargeRate = 8.0f;

	/** Bağlı itfaiye aracı (su ve köpük tankı senkronizasyonu için) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Extinguisher|Status")
	class AFireTruckVehicle* ConnectedTruck = nullptr;

	/** Saniyede harcanan miktar */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extinguisher|Config")
	float DischargeRate = 0.35f;

	/** Söndürme gücü / etkisi */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extinguisher|Config")
	float ExtinguishPower = 130.0f;

	/** Etkili püskürtme menzili (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extinguisher|Config")
	float SprayRange = 900.0f;

	/** Püskürtme genişlik yarıçapı */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extinguisher|Config")
	float SprayRadius = 60.0f;

	/** Nominal su/tüp basıncı (Bar) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extinguisher|Config", meta = (ClampMin = "1.0", ClampMax = "25.0"))
	float MaxPressureBar = 8.0f;

	/** Depo azaldığında düşebilecek minimum basınç/etki oranı (0.1 - 1.0) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extinguisher|Config", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float MinLowTankPressureFactor = 0.30f;

	/** Anlık efektif basınç (Bar - depo azaldıkça düşer) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Extinguisher|State")
	float CurrentPressureBar = 8.0f;

	/** Şu anda tetiğe basılıyor mu? */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Extinguisher|State")
	bool bIsSpraying = false;

	/** Bu söndürücü doğrudan itfaiye aracı su pompasına bağlı yüksek basınçlı hortum mu? */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Extinguisher|Status")
	bool bIsHoseConnectedToTruck = false;

	// ----------------- OLAYLAR -----------------
	UPROPERTY(BlueprintAssignable, Category = "Extinguisher|Events")
	FOnExtinguisherDepletedSignature OnExtinguisherDepleted;

	// ----------------- FONKSİYONLAR -----------------
	UFUNCTION(BlueprintCallable, Category = "Extinguisher|Actions")
	void ConnectToFireTruckPump(class AFireTruckVehicle* InTruck = nullptr);

	/** Hortum ucundaki söndürme maddesini seç (Su / Köpük / Kuru Toz) */
	UFUNCTION(BlueprintCallable, Category = "Extinguisher|Actions")
	void SetNozzleAgent(EExtinguisherAgentType NewAgent);

	/** Hortum ucundaki maddeyi sırayla değiştir (Su -> Köpük -> Kuru Toz) */
	UFUNCTION(BlueprintCallable, Category = "Extinguisher|Actions")
	EExtinguisherAgentType CycleNozzleAgent();

	UFUNCTION(BlueprintPure, Category = "Extinguisher|Status")
	float GetFoamCapacityRatio() const { return (MaxFoamCapacity > 0.0f) ? FMath::Clamp(CurrentFoamCapacity / MaxFoamCapacity, 0.0f, 1.0f) : 0.0f; }

	UFUNCTION(BlueprintPure, Category = "Extinguisher|Status")
	float GetDryChemCapacityRatio() const { return (MaxDryChemCapacity > 0.0f) ? FMath::Clamp(CurrentDryChemCapacity / MaxDryChemCapacity, 0.0f, 1.0f) : 0.0f; }

	UFUNCTION(BlueprintPure, Category = "Extinguisher|Status")
	float GetActiveAgentCapacity() const;

	UFUNCTION(BlueprintPure, Category = "Extinguisher|Status")
	float GetActiveAgentMaxCapacity() const;

	UFUNCTION(BlueprintCallable, Category = "Extinguisher|Actions")
	void StartSpray();

	UFUNCTION(BlueprintCallable, Category = "Extinguisher|Actions")
	void StopSpray();

	UFUNCTION(BlueprintCallable, Category = "Extinguisher|Actions")
	void Refill(float Amount);

	UFUNCTION(BlueprintPure, Category = "Extinguisher|Status")
	float GetCapacityRatio() const { return (MaxCapacity > 0.0f) ? FMath::Clamp(CurrentCapacity / MaxCapacity, 0.0f, 1.0f) : 0.0f; }

	/** Depo seviyesine bağlı anlık basınç faktörünü döndür (0.30 - 1.0) */
	UFUNCTION(BlueprintPure, Category = "Extinguisher|Status")
	float GetPressureFactor() const;

	UFUNCTION(BlueprintPure, Category = "Extinguisher|Status")
	bool HasAgentLeft() const { return CurrentCapacity > 0.0f; }

private:
	void PerformSprayTrace(float DeltaTime);
};
