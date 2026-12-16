// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "EFireTypes.h"
#include "FireMissionManager.h"
#include "ScenarioDataAsset.generated.h"

class UWorld;
class ULevelSequence;
class UTexture2D;

/**
 * Her oynanabilir senaryo için Unreal Editor'den (Data Asset) veya C++'tan
 * düzenlenebilir tüm ayarları tutan birincil senaryo veri varlığı.
 */
UCLASS(BlueprintType)
class SIMULASYON_GAME_API UScenarioDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// ----------------- KİMLİK & SUNUM -----------------
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|Identity")
	FName ScenarioId = TEXT("ForestWildfire");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|Identity")
	EMissionScenario ScenarioType = EMissionScenario::ForestWildfire;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|Identity")
	FText ScenarioName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|Identity")
	FText LocationSubtitle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|Identity", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|Identity", meta = (MultiLine = true))
	FText TacticalHint;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|Identity")
	FText DispatchRadioMessage;

	/** İhbarın birincil yangın sınıfı (A/B/C-E/Gaz/D/F-K) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|FireClass")
	EFireClass PrimaryFireClass = EFireClass::ClassA_Solid;

	/** İhbar türüne özgü yangın olayı açıklaması (Örn: "Mutfakta yağ yangını") */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|FireClass")
	FText IncidentClassDescription;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|Identity")
	FLinearColor AccentColor = FLinearColor(1.0f, 0.42f, 0.12f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|Identity")
	TSoftObjectPtr<UTexture2D> Thumbnail;

	// ----------------- HARİTA & SİNEMATİK -----------------
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|Map")
	TSoftObjectPtr<UWorld> TargetLevel;

	/** Hızlı OpenLevel için paket yolu (Örn: /Game/FireSimulation/Levels/Lvl_ForestWildfire) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|Map")
	FString LevelPackagePath;

	/** Giriş sinematiği Level Sequence varlığı (10 sn) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|Cinematic")
	TSoftObjectPtr<ULevelSequence> IntroSequence;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|Cinematic", meta = (ClampMin = "3.0", ClampMax = "25.0"))
	float IntroDurationSeconds = 10.0f;

	/** Kamera yolları (Sequence bulunamazsa veya yedek sinematik yönetmen için) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|Cinematic")
	FVector CamStartLocation = FVector(-2200.0f, -1200.0f, 950.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|Cinematic")
	FVector CamMidLocation = FVector(-1200.0f, 650.0f, 520.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|Cinematic")
	FVector CamEndLocation = FVector(-750.0f, -180.0f, 240.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|Cinematic")
	FVector CamFocusTarget = FVector(0.0f, 0.0f, 140.0f);

	// ----------------- GÖREV & OYNANIŞ -----------------
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|Gameplay")
	TArray<FText> ObjectiveList;

	/** Opsiyonel özel öncelik sırası Data Asset'i (Boşsa senaryo türüne göre otomatik oluşturulur) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|Gameplay")
	TObjectPtr<class UMissionPriorityDataAsset> PriorityListAsset = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|Gameplay", meta = (ClampMin = "60.0", ClampMax = "900.0"))
	float DefaultTimeLimitSeconds = 240.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|Gameplay")
	EMissionDifficulty DefaultDifficulty = EMissionDifficulty::Normal;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|Gameplay")
	bool bStartInFireStationDormitory = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|Gameplay")
	bool bHasFireObjectives = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|Gameplay")
	bool bHasCatRescueObjective = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|Gameplay")
	bool bHasVehicleExtricationObjective = false;

	// ----------------- ATMOSFER & RÜZGAR -----------------
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|Atmosphere", meta = (ClampMin = "0.0", ClampMax = "2.5"))
	float SmokeDensityMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|Atmosphere", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float WindStrength = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario|Atmosphere")
	FVector WindDirection = FVector(1.0f, 0.25f, 0.0f);

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("ScenarioData"), ScenarioId);
	}
};
