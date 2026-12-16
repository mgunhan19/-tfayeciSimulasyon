// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "EFireTypes.h"
#include "FireClassificationDataAsset.generated.h"

/**
 * Tek bir yangın sınıfı için söndürme maddesi etkinlikleri ve tehlikeli reaksiyon kuralları.
 * Editör üzerinden Data Asset ile tamamen düzenlenebilir.
 */
USTRUCT(BlueprintType)
struct SIMULASYON_GAME_API FFireClassRule
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FireClass")
	EFireClass FireClass = EFireClass::ClassA_Solid;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FireClass")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FireClass")
	FString ShortCode = TEXT("SINIF A");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FireClass", meta = (MultiLine = true))
	FText SampleDispatchDescription;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FireClass")
	EExtinguisherAgentType RecommendedAgent = EExtinguisherAgentType::Water;

	/** Söndürme maddesi etkinlik çarpanları */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FireClass|Effectiveness", meta = (ClampMin = "0.0", ClampMax = "3.0"))
	float WaterEffectiveness = 1.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FireClass|Effectiveness", meta = (ClampMin = "0.0", ClampMax = "3.0"))
	float FoamEffectiveness = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FireClass|Effectiveness", meta = (ClampMin = "0.0", ClampMax = "3.0"))
	float DryChemicalEffectiveness = 1.15f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FireClass|Effectiveness", meta = (ClampMin = "0.0", ClampMax = "3.0"))
	float CO2Effectiveness = 0.85f;

	/** Su kullanıldığında sıçrama ve alev büyümesi tetiklenir mi? (Sıvı, Mutfak Yağı, Metal) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FireClass|Hazards")
	bool bWaterCausesFlareUp = false;

	/** Sıçrama anında saniyede alev şiddetine eklenen artış */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FireClass|Hazards", meta = (ClampMin = "0.0", ClampMax = "120.0"))
	float FlareUpIntensityBoost = 32.0f;

	/** Sıçrama anında çevreye yeni alev odağı yayma olasılığı (saniye başına) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FireClass|Hazards", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FlareUpSpreadChancePerSec = 0.45f;

	/** Elektrik kesilmeden su/köpük kullanıldığında elektrik çarpması olur mu? */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FireClass|Hazards")
	bool bWaterCausesElectrocution = false;

	/** Elektrik çarpmasında oyuncunun saniyede kaybettiği sağlık */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FireClass|Hazards", meta = (ClampMin = "0.0", ClampMax = "80.0"))
	float ElectrocutionDamagePerSec = 18.0f;

	/** Gaz vanası kapatılmadan söndürmeye çalışılırsa yeniden tutuşma / patlama riski oluşur mu? */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FireClass|Hazards")
	bool bRequiresGasShutoff = false;

	/** Gaz vanası açıkken müdahalede saniyede biriken patlama riski (0-100) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FireClass|Hazards", meta = (ClampMin = "0.0", ClampMax = "100.0"))
	float GasExplosionRiskPerSec = 28.0f;

	/** Yanlış madde kullanımında HUD'da gösterilecek uyarı metni */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FireClass|Feedback")
	FString WrongAgentWarning;
};

/**
 * Söndürme maddesi değerlendirme sonucu
 */
USTRUCT(BlueprintType)
struct SIMULASYON_GAME_API FAgentEvaluationResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "FireClass")
	EAgentReactionType ReactionType = EAgentReactionType::Effective;

	UPROPERTY(BlueprintReadOnly, Category = "FireClass")
	float EffectivenessMultiplier = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "FireClass")
	float FlareUpIntensityPerSec = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "FireClass")
	float SpreadChancePerSec = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "FireClass")
	float ElectrocutionDamagePerSec = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "FireClass")
	float GasExplosionRiskPerSec = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "FireClass")
	bool bIsWrongAgentMistake = false;

	UPROPERTY(BlueprintReadOnly, Category = "FireClass")
	FString FeedbackMessage;
};

/**
 * Yangın Sınıflandırma ve Söndürme Maddesi Matrisi Data Asset'i
 * Tüm yangın sınıfları ve söndürme ajanları arasındaki ilişkileri veri odaklı yönetir.
 */
UCLASS(BlueprintType)
class SIMULASYON_GAME_API UFireClassificationDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UFireClassificationDataAsset();

	/** Tüm yangın sınıflarının kuralları (Editör'de özelleştirilebilir) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FireClassification")
	TMap<EFireClass, FFireClassRule> FireClassRules;

	/** Yanlış madde hatası başına düşülecek skor puanı */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FireClassification|Scoring", meta = (ClampMin = "0", ClampMax = "500"))
	int32 WrongAgentScorePenalty = 75;

	/** Belirli bir yangın sınıfının kuralını getir (yoksa varsayılan matristen döner) */
	UFUNCTION(BlueprintPure, Category = "FireClassification")
	FFireClassRule GetRuleForFireClass(EFireClass FireClass) const;

	/** Söndürme maddesi ile yangın sınıfı etkileşimini değerlendir */
	UFUNCTION(BlueprintPure, Category = "FireClassification")
	static FAgentEvaluationResult EvaluateFireAgent(
		EFireClass FireClass,
		EExtinguisherAgentType AgentType,
		bool bElectricPowerCut,
		bool bGasValveCut,
		const UFireClassificationDataAsset* OptionalAsset = nullptr);

	/** Varsayılan kural tablosundan tek bir sınıf kuralını döndür */
	UFUNCTION(BlueprintPure, Category = "FireClassification")
	static FFireClassRule GetDefaultRuleForClass(EFireClass FireClass);

	/** Yangın sınıfının kısa Türkçe adını döndür */
	UFUNCTION(BlueprintPure, Category = "FireClassification")
	static FString GetFireClassShortName(EFireClass FireClass);

	/** Söndürme maddesinin kısa Türkçe adını döndür */
	UFUNCTION(BlueprintPure, Category = "FireClassification")
	static FString GetAgentShortName(EExtinguisherAgentType AgentType);

	/** İhbar örneği metnini döndür */
	UFUNCTION(BlueprintPure, Category = "FireClassification")
	static FString GetSampleDispatchForClass(EFireClass FireClass);

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("FireClassification"), TEXT("DA_FireClassificationRules"));
	}

private:
	void PopulateDefaultRules();
};
