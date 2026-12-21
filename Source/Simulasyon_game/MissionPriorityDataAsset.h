// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "FireMissionManager.h"
#include "MissionPriorityDataAsset.generated.h"

/**
 * İtfaiye Operasyonu Öncelik Görev Türleri
 */
UENUM(BlueprintType)
enum class EPriorityTaskType : uint8
{
	EquipTurnoutGear        UMETA(DisplayName = "0. İtfaiye Kıyafeti, SCBA ve Kaskı Giy"),
	EnsureSafetyAndApproach UMETA(DisplayName = "1. Güvenli Yaklaşma & Ekipman Hazırlığı"),
	BreachEntryDoor         UMETA(DisplayName = "1b. Kilitli Giriş Kapısını Zorla Aç"),
	ShutOffGas              UMETA(DisplayName = "2. Ana Doğalgaz Vanasını Kapat"),
	ShutOffElectricity      UMETA(DisplayName = "3. Ana Elektrik Şalterini Kapat"),
	RescueCivilians         UMETA(DisplayName = "4. Can Kurtarma (Sivil Tahliye)"),
	RescueAnimals           UMETA(DisplayName = "4b. Hayvan Tahliyesi / Yönlendirme"),
	RescueCat               UMETA(DisplayName = "4c. Ağaçtaki Kediyi Kurtar"),
	CreateFirebreak         UMETA(DisplayName = "4d. Yangın Hattı / Koruma Islatması"),
	VehicleExtrication      UMETA(DisplayName = "4e. Hidrolik Kesici ile Araç Kurtarma"),
	ExtinguishFires         UMETA(DisplayName = "5. Yangın Söndürme & Yayılmayı Durdur"),
	CoolingAndSafetyCheck   UMETA(DisplayName = "6. Soğutma / Emniyet Kontrolü ve Bitir")
};

/**
 * Rehber / İpucu Zorluk Seviyesi
 */
UENUM(BlueprintType)
enum class EGuidanceLevel : uint8
{
	Beginner  UMETA(DisplayName = "Yeni Başlayan (Tam Rehber)"),
	Realistic UMETA(DisplayName = "Gerçekçi (Az Rehber)"),
	Expert    UMETA(DisplayName = "Uzman (Rehber Yok)")
};

/**
 * Tek bir öncelik adımı tanımı (Data Asset üzerinden düzenlenebilir)
 */
USTRUCT(BlueprintType)
struct SIMULASYON_GAME_API FPriorityStepDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Priority")
	EPriorityTaskType TaskType = EPriorityTaskType::EnsureSafetyAndApproach;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Priority")
	FString StepTitle;

	/** (a) Kademeli ipucu 1: Telsiz komutanının sözlü/yazılı hatırlatması */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Priority|Guidance")
	FString RadioReminderText;

	/** (b) Kademeli ipucu 2: Nesne konum tarifi */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Priority|Guidance")
	FString LocationHintText;

	/** Telsiz hatırlatması gecikmesi (sn) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Priority|Guidance", meta = (ClampMin = "1.0", ClampMax = "120.0"))
	float RadioHintDelaySec = 6.0f;

	/** Ekranda soluk işaretleme/vurgu gecikmesi (sn) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Priority|Guidance", meta = (ClampMin = "2.0", ClampMax = "180.0"))
	float HighlightHintDelaySec = 14.0f;

	/** Yönlendirme oku gecikmesi (sn) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Priority|Guidance", meta = (ClampMin = "4.0", ClampMax = "240.0"))
	float ArrowHintDelaySec = 24.0f;

	/** Doğru sırada tamamlanırsa verilen skor bonusu */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Priority|Score", meta = (ClampMin = "0", ClampMax = "1000"))
	int32 ProperOrderBonus = 120;

	/** Sıra ihlali yapılırsa düşülecek puan */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Priority|Score", meta = (ClampMin = "0", ClampMax = "1000"))
	int32 ViolationPenalty = 100;

	/** Çalışma zamanı durumu */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Priority|Runtime")
	bool bCompleted = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Priority|Runtime")
	bool bCompletedInOrder = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Priority|Runtime")
	bool bSequenceViolated = false;
};

/**
 * Her senaryo için öncelik sırası ve rehberlik parametrelerini tutan Data Asset.
 */
UCLASS(BlueprintType)
class SIMULASYON_GAME_API UMissionPriorityDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Priority")
	EMissionScenario TargetScenario = EMissionScenario::ApartmentFire;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Priority")
	TArray<FPriorityStepDef> PrioritySteps;

	/** İpucu kademesi tetiklendiğinde skor düşüşü (az etki) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Priority|Scoring", meta = (ClampMin = "0", ClampMax = "100"))
	int32 HintUsageScorePenalty = 15;

	/** Tüm görevler doğru sırada bitirilirse ekstra bonus */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Priority|Scoring", meta = (ClampMin = "0", ClampMax = "2000"))
	int32 PerfectSequenceBonus = 300;

	/** Senaryoya özgü varsayılan öncelik listesini oluşturur */
	UFUNCTION(BlueprintCallable, Category = "Priority")
	static TArray<FPriorityStepDef> BuildDefaultPriorityStepsForScenario(EMissionScenario Scenario);

	/** Rehber seviyesinin Türkçe adını döndürür */
	UFUNCTION(BlueprintPure, Category = "Priority")
	static FString GetGuidanceLevelDisplayName(EGuidanceLevel Level);

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("MissionPriority"), GetFName());
	}
};
