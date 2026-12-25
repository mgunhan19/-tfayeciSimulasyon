// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "FireMissionManager.h"
#include "FireSimGameInstance.generated.h"

class UScenarioDataAsset;

/**
 * Seçilen senaryoyu, zorluk seviyesini, kullanıcı ayarlarını ve en yüksek skorları
 * haritalar (OpenLevel) arasında güvenle taşıyan GameInstance sınıfı.
 */
UCLASS()
class SIMULASYON_GAME_API UFireSimGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;
	virtual void Shutdown() override;

	// ----------------- AKTİF SENARYO DURUMU -----------------
	UPROPERTY(BlueprintReadWrite, Category = "Scenario")
	TObjectPtr<UScenarioDataAsset> ActiveScenarioAsset = nullptr;

	UPROPERTY(BlueprintReadWrite, Category = "Scenario")
	EMissionScenario SelectedScenarioType = EMissionScenario::ForestWildfire;

	UPROPERTY(BlueprintReadWrite, Category = "Scenario")
	EMissionDifficulty SelectedDifficulty = EMissionDifficulty::Normal;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scenario")
	bool bPlayIntroCinematic = false;

	/** Ana menü haritasının paket yolu */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scenario")
	FString MainMenuLevelPath = TEXT("/Game/FireSimulation/Levels/Lvl_MainMenu");

	/** Kayıtlı tüm senaryo DataAsset listesi */
	UPROPERTY(BlueprintReadOnly, Category = "Scenario")
	TArray<TObjectPtr<UScenarioDataAsset>> RegisteredScenarios;

	// ----------------- SKOR REKORLARI & AYARLAR -----------------
	UPROPERTY(BlueprintReadWrite, Category = "Progress")
	TMap<FName, int32> BestScoreByScenario;

	UPROPERTY(BlueprintReadWrite, Category = "Progress")
	TMap<FName, float> BestTimeByScenario;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MasterVolume = 1.0f;

	/** 0: Düşük, 1: Orta, 2: Yüksek, 3: Epik */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings", meta = (ClampMin = "0", ClampMax = "3"))
	int32 GraphicsQualityLevel = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings", meta = (ClampMin = "0.25", ClampMax = "3.0"))
	float MouseSensitivity = 1.0f;

	/** Eğitim bir kez tamamlandı mı? */
	UPROPERTY(BlueprintReadOnly, Category = "Progress")
	bool bTrainingCompleted = false;

	/** Eğitimin senaryo listesindeki yeri: beş senaryodan sonra gelir */
	static constexpr int32 TrainingIndex = 5;

	// ----------------- İŞLEVLER -----------------
	/** Menü açılınca seçili gelen kayıt: eğitim bitmediyse eğitim, bittiyse ilk senaryo */
	UFUNCTION(BlueprintPure, Category = "Scenario")
	int32 GetFirstMenuIndex() const { return bTrainingCompleted ? 0 : TrainingIndex; }

	UFUNCTION(BlueprintCallable, Category = "Progress")
	void MarkTrainingCompleted();

	/** Kilide bakmadan haritayı açar (yeniden başlatma için) */
	void LaunchScenario(UScenarioDataAsset* ScenarioAsset, EMissionDifficulty Difficulty);

	UFUNCTION(BlueprintCallable, Category = "Scenario")
	void RefreshScenarioCatalog();

	UFUNCTION(BlueprintCallable, Category = "Scenario")
	void SelectAndLaunchScenario(UScenarioDataAsset* ScenarioAsset, EMissionDifficulty Difficulty);

	UFUNCTION(BlueprintCallable, Category = "Scenario")
	void ReturnToMainMenu();

	UFUNCTION(BlueprintCallable, Category = "Progress")
	void RecordMissionResult(FName ScenarioId, int32 FinalScore, float ElapsedSeconds);

	UFUNCTION(BlueprintPure, Category = "Progress")
	int32 GetBestScore(FName ScenarioId) const;

	UFUNCTION(BlueprintPure, Category = "Progress")
	float GetBestTime(FName ScenarioId) const;

	UFUNCTION(BlueprintCallable, Category = "Settings")
	void ApplyUserSettings();

	/** Senaryo rekorlarını ve kullanıcı ayarlarını diske kaydeder */
	UFUNCTION(BlueprintCallable, Category = "Save")
	bool SaveProgress();

	/** Diske kaydedilmiş senaryo rekorlarını ve kullanıcı ayarlarını yükler */
	UFUNCTION(BlueprintCallable, Category = "Save")
	void LoadProgress();

	UFUNCTION(BlueprintPure, Category = "Scenario")
	UScenarioDataAsset* FindScenarioByMapName(const FString& MapName) const;

private:
	UScenarioDataAsset* CreateRuntimeFallbackScenario(
		FName Id,
		EMissionScenario Type,
		const FString& Name,
		const FString& Location,
		const FString& Desc,
		const FString& Hint,
		const FString& Radio,
		const FString& LevelPath,
		const FLinearColor& Accent,
		float TimeLimit,
		const TArray<FString>& Objectives,
		bool bDormitory,
		bool bHasFire,
		bool bHasCat,
		bool bHasTraffic,
		float SmokeMult,
		float WindStr,
		const FVector& CamStart,
		const FVector& CamMid,
		const FVector& CamEnd,
		const FVector& CamTarget);
};
