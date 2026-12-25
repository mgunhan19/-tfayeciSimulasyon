// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EFireTypes.h"
#include "FireMissionManager.generated.h"

struct FPriorityStepDef;
enum class EGuidanceLevel : uint8;
enum class EPriorityTaskType : uint8;

class AFireActor;
class ACivilianVictim;
class AElectricPanelActor;
class AGasValveActor;
class AEmergencyMedKitActor;
class ABreachDoorActor;
class APriorityGuidanceBeacon;
class ATrainingDirector;
class UExponentialHeightFogComponent;
class APostProcessVolume;

UENUM(BlueprintType)
enum class EMissionStatus : uint8
{
	SelectingScenario UMETA(DisplayName = "Ana Menü / Senaryo Seçimi"),
	IntroCinematic    UMETA(DisplayName = "Giriş Sinematiği"),
	InProgress        UMETA(DisplayName = "Operasyon Sürüyor"),
	Victory           UMETA(DisplayName = "Başarılı: Bütün Görevler Tamamlandı"),
	Failed            UMETA(DisplayName = "Başarısız: Oksijen Bitti / Süre Doldu")
};

/**
 * Seçilebilir Özgün Yangın & Kurtarma Senaryoları
 */
UENUM(BlueprintType)
enum class EMissionScenario : uint8
{
	Random            UMETA(DisplayName = "Rastgele Senaryo"),
	KitchenFire       UMETA(DisplayName = "Mutfak Yağ Yangını (Klasik)"),
	ElectricalFire    UMETA(DisplayName = "Elektrik Pano & Sunucu Odası"),
	GasLeakEmergency  UMETA(DisplayName = "Doğalgaz Kaçağı & Patlama Riski"),
	WarehouseChemical UMETA(DisplayName = "Depo & Atölye Kimyasal Yangını"),
	NightMultiVictim  UMETA(DisplayName = "Gece Yoğun Duman & Çoklu Kurtarma"),
	ForestWildfire    UMETA(DisplayName = "Senaryo A: Orman Yangını"),
	CatRescue         UMETA(DisplayName = "Senaryo B: Ağaçtaki Kediyi Kurtarma"),
	ApartmentFire     UMETA(DisplayName = "Senaryo C: Apartman Dairesi Yangını"),
	TrafficAccident   UMETA(DisplayName = "Senaryo D: Trafik Kazası & Araç Yangını"),
	ChemicalFactory   UMETA(DisplayName = "Senaryo E: Fabrika Kimyasal Yangını"),
	Training          UMETA(DisplayName = "Eğitim")
};

/**
 * Operasyon Zorluk Seviyeleri
 */
UENUM(BlueprintType)
enum class EMissionDifficulty : uint8
{
	Easy   UMETA(DisplayName = "Kolay (Eğitim)"),
	Normal UMETA(DisplayName = "Normal (Standart)"),
	Hard   UMETA(DisplayName = "Zor (Gerçekçi)")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMissionStateChangedSignature, EMissionStatus, NewStatus);

/**
 * Yangın ve İlk Müdahale Görev / Operasyon Yöneticisi
 * Yangın söndürme, sivil tahliyesi, elektrik şalteri, doğalgaz vanası ve ilk yardım çantası görevlerini yönetir.
 */
UCLASS()
class SIMULASYON_GAME_API AFireMissionManager : public AActor
{
	GENERATED_BODY()

public:
	AFireMissionManager();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;

	// ----------------- HEDEFLER & İSTATİSTİKLER -----------------
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Stats")
	int32 TotalFires = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Stats")
	int32 ExtinguishedFires = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Stats")
	int32 TotalCivilians = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Stats")
	int32 RescuedCivilians = 0;

	/** Ana elektrik şalteri kapatıldı mı? */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Stats")
	bool bElectricCut = false;

	/** Ana doğalgaz vanası kapatıldı mı? */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Stats")
	bool bGasCut = false;

	/** Acil durum ilk yardım çantası ambulansa teslim edildi mi? */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Stats")
	bool bMedKitDelivered = false;

	/** Apartman kilitli giriş kapısı zorlanarak açıldı mı? */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Stats")
	bool bEntryDoorBreached = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Actors")
	AElectricPanelActor* ElectricPanelActor = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Actors")
	AGasValveActor* GasValveActor = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Actors")
	AEmergencyMedKitActor* MedKitActor = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Actors")
	ABreachDoorActor* EntryBreachDoor = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Guidance")
	APriorityGuidanceBeacon* GuidanceBeacon = nullptr;

	/** Eğitim haritasında adımları yöneten aktör; diğer haritalarda boştur */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Training")
	ATrainingDirector* TrainingDirector = nullptr;

	/** Eğitim bitince senaryoların kilidini açar ve sonuç ekranını gösterir */
	void CompleteTraining();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Stats")
	EMissionStatus MissionStatus = EMissionStatus::InProgress;

	/** Görevin başarısız olma sebebi (Yeniden Başlama ekranında gösterilir) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Stats")
	FString FailureReason = TEXT("Operasyon süresi doldu.");

	UFUNCTION(BlueprintCallable, Category = "Mission")
	void TriggerMissionFailure(const FString& Reason);

	UFUNCTION(BlueprintCallable, Category = "Mission")
	void RestartCurrentScenario();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mission|Config")
	float MaxMissionTime = 240.0f; // 4 dakika (240 saniye) operasyon süresi

	/** Seçili senaryo (Random ise BeginPlay'de rastgele belirlenir) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mission|Scenario")
	EMissionScenario SelectedScenario = EMissionScenario::Random;

	/** Aktif çalışan senaryo */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Scenario")
	EMissionScenario ActiveScenario = EMissionScenario::KitchenFire;

	/** Operasyon zorluk seviyesi */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mission|Scenario")
	EMissionDifficulty Difficulty = EMissionDifficulty::Normal;

	/** Toplam operasyon skoru */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Score")
	int32 TotalScore = 0;

	/** Yapısal çatırdama sesi aralığı (sn - Tam gelişmiş yangın varken) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mission|Atmosphere", meta = (ClampMin = "4.0", ClampMax = "40.0"))
	float StructuralCreakInterval = 14.0f;

	/** Bina yapısal bütünlüğü (%100 -> %0; tam gelişmiş iç mekan yangınında düşer, eşiklerde tavan kirişi çöker) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Atmosphere")
	float StructuralIntegrityPercent = 100.0f;

	/** Taktik havalandırma için kırılan pencere sayısı */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Atmosphere")
	int32 BrokenWindowsCount = 0;

	/** Havalandırmanın duman tahliye katkısı (0.0 - 0.55) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Atmosphere")
	float VentilationSmokeReduction = 0.0f;

	/** Pencere kırıldığında taktik havalandırmayı kaydet (dumanı azaltır, aktif alev varsa taze oksijenle besler!) */
	UFUNCTION(BlueprintCallable, Category = "Mission|Atmosphere")
	void RegisterVentilationOpening(const FVector& WindowLocation);

	// ----------------- AŞAMA 6: HAZMAT / BLEVE & 112 OLAY SONRASI RAPOR (AAR) TELEMETRİSİ -----------------
	/** Kimyasal fabrika / depo varil basıncı ve BLEVE patlama riski (%0 - %100) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|HAZMAT")
	float BLEVEPressurePercent = 0.0f;

	/** Olay yerine varış süresi (sn - ihbardan olay yerine varışa kadar) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|AAR")
	float ArrivalTimeSeconds = 0.0f;

	/** Operasyon boyunca harcanan toplam su miktarı (Litre) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|AAR")
	float TotalWaterUsedLiters = 0.0f;

	/** Operasyon boyunca harcanan toplam AFFF köpük miktarı (Litre) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|AAR")
	float TotalFoamUsedLiters = 0.0f;

	/** Başarıyla soğutulan köz (Overhaul) sayısı */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|AAR")
	int32 OverhaulsCompletedCount = 0;

	/** Soğutulmadığı için yeniden tutuşma (Re-ignition) sayısı */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|AAR")
	int32 ReignitionEventsCount = 0;

	/** Gerçekleşen BLEVE patlaması sayısı */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|AAR")
	int32 BLEVEExplosionsCount = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Stats")
	float ElapsedTime = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Dispatch")
	bool bIsDispatchActive = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mission|Dispatch")
	float DispatchDelay = 2.0f;

	/** Acil ihbarı ve istasyon alarmını tetikle (her senaryonun yataktan kalkış anı) */
	UFUNCTION(BlueprintCallable, Category = "Mission|Dispatch")
	void TriggerDispatchAlarm();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Dispatch")
	float InitialTimer = 0.0f;

	/** Olay yerinin dünya koordinatı (GPS mesafe ve varış tetikleyicisi için) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mission|Dispatch")
	FVector IncidentLocation = FVector(150.0f, 0.0f, 0.0f);

	/** Olay yerine varış yarıçapı (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mission|Dispatch", meta = (ClampMin = "300.0", ClampMax = "2500.0"))
	float ArrivalRadiusCm = 1200.0f;

	/** Oyuncu / itfaiye aracı olay yerine ulaştı mı? */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Dispatch")
	bool bArrivedAtScene = false;

	/** Oyuncu itfaiye aracıyla yola çıktı mı? Çıktıktan sonra yön okları ve hedef işareti gösterilmez */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Status")
	bool bLeftStation = false;

	/** Senaryonun ortam sesi */
	UPROPERTY(Transient)
	TObjectPtr<class UAudioComponent> AmbienceAudio = nullptr;
	float AmbienceLevel = 0.05f;
	void UpdateAmbience(float DeltaTime);

	/** Oyuncu olay yerine vardı mı? Görev yöneticisi yoksa true döner */
	static bool HasPlayerReachedScene(const UWorld* World);

	/** Yeni bir eşya tutuşabilir mi? İzin verirse sayacı başlatır; iki tutuşma arasında süre ve toplam sınır vardır */
	static bool ReserveFurnitureFire(const UWorld* World);

	/** Olay yerine varıştan ve son tutuşmadan sonra geçmesi gereken en kısa süre (sn) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mission|Fire", meta = (ClampMin = "0.0", ClampMax = "120.0"))
	float SecondsBetweenFurnitureFires = 18.0f;

	/** Bir görevde sonradan tutuşabilecek en fazla eşya sayısı */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mission|Fire", meta = (ClampMin = "0", ClampMax = "30"))
	int32 MaxFurnitureFires = 6;

	/** Hayvanlar aynı anda değil, sırayla tutuşur */
	static bool ReserveAnimalFire(const UWorld* World);
	static constexpr float SecondsBetweenAnimalFires = 12.0f;
	float NextAnimalFireTime = -1.0f;

	float NextFurnitureFireTime = -1.0f;
	int32 FurnitureFireCount = 0;

	// ----------------- YILDIZLAR -----------------
	/** Üçüncü yıldız için görev sonunda kalması gereken süre (sn) */
	static constexpr int32 StarSecondsLeft = 45;

	/** Yapılan bütün hataların toplamı */
	int32 GetMistakeCount() const;

	/** 0: görevi tamamla, 1: hata yapma, 2: süre kalsın */
	bool IsStarEarned(int32 Index) const;
	int32 GetEarnedStars() const;
	static FString GetStarGoal(int32 Index);

	/** Merkez ihbar bildirim kartı görünürlük sayacı (sn) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Dispatch")
	float DispatchCardTimer = 0.0f;

	/** Olay yerine ulaşıldı bildirim sayacı (sn) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Dispatch")
	float ArrivalBannerTimer = 0.0f;

	/** Oyuncunun olay yerine kalan mesafesini (metre) döndürür */
	UFUNCTION(BlueprintPure, Category = "Mission|Dispatch")
	float GetDistanceToIncidentMeters() const;


	/** Kalan duman yüzdesi (Ateşler söndükçe azalır, son ateş sönünce 0 olur) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Atmosphere")
	float CurrentSmokePercent = 100.0f;

	/** Senaryoya özel duman yoğunluğu çarpanı */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mission|Atmosphere")
	float ScenarioSmokeMultiplier = 1.0f;

	/** Aktif senaryonun telsiz ihbar mesajı */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Scenario")
	FString ActiveDispatchMessage;

	/** Aktif ihbarın birincil yangın sınıfı */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mission|FireClass")
	EFireClass ActiveFireClass = EFireClass::ClassA_Solid;

	/** İhbar yangın sınıfı açıklaması ("Mutfakta yağ yangını", "Trafo yangını" vb.) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mission|FireClass")
	FString ActiveIncidentClassDescription;

	/** Yanlış söndürme maddesi kullanım sayısı (Skor cezası için) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Score")
	int32 WrongAgentMistakeCount = 0;

	/** Ekranda üst-ortada gösterilen acil uyarı bandı */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Feedback")
	FString HUDWarningMessage;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Feedback")
	float HUDWarningTimer = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Feedback")
	FLinearColor HUDWarningColor = FLinearColor(1.0f, 0.18f, 0.12f, 1.0f);

	/** HUD üzerinde yüksek görünürlüklü uyarı göster */
	UFUNCTION(BlueprintCallable, Category = "Mission|Feedback")
	void ShowHUDWarning(const FString& Message, float Duration = 3.5f, FLinearColor Color = FLinearColor(1.0f, 0.18f, 0.12f, 1.0f));

	/** Yanlış söndürme maddesi veya tehlikeli müdahale hatası kaydet */
	UFUNCTION(BlueprintCallable, Category = "Mission|Feedback")
	void RecordWrongAgentMistake(const FString& WarningMessage, int32 ScorePenalty = 75);

	// ----------------- AŞAMA 2: ÖNCELİKLENDİRME & REHBER SİSTEMİ -----------------
	/** Rehber / İpucu Zorluk Seviyesi (0: Yeni Başlayan, 1: Gerçekçi, 2: Uzman) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mission|Guidance", meta = (ClampMin = "0", ClampMax = "2"))
	int32 GuidanceLevelIndex = 0;

	/** Aktif öncelik adımı indeksi */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Guidance")
	int32 ActivePriorityIndex = 0;

	/** Kademeli ipucu seviyesi: 0=Yok, 1=Telsiz Hatırlatma, 2=Soluk Hedef Vurgu, 3=Yönlendirme Oku */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Guidance")
	int32 CurrentHintStage = 0;

	/** Mevcut öncelik adımında geçen süre (sn) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Guidance")
	float TimeOnCurrentPriorityStep = 0.0f;

	/** Telsiz Komutanı aktif mesajı */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Guidance")
	FString ActiveCommanderRadioText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Guidance")
	float CommanderRadioTimer = 0.0f;

	/** Aktif öncelik hedef nesnesinin 3D dünya konumu (vurgu ve ok için) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Guidance")
	FVector ActivePriorityTargetLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Guidance")
	bool bHasPriorityTargetLocation = false;

	/** Aktif yönlendirme işaretçisinin kısa eylem etiketi (HUD ok/işaretçi üstünde görünür) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Guidance")
	FString ActiveWaypointLabel;

	/** Aktif yönlendirme işaretçisi ve 3D ışık sütununun vurgu rengi */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Guidance")
	FLinearColor ActiveGuidanceColor = FLinearColor(1.0f, 0.82f, 0.15f, 1.0f);

	/** HUD üst bandı için mevcut adım numarası (1 tabanlı) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Guidance")
	int32 ActivePriorityStepNumber = 1;

	/** Skorlama istatistikleri */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Score")
	int32 SequenceViolationCount = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Score")
	int32 HintsUsedCount = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Score")
	int32 ProperSequenceBonusEarned = 0;

	/** Hayvan kurtarma istatistikleri (Aşama 4 ile entegre) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Wildlife")
	int32 TotalForestAnimals = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Wildlife")
	int32 RescuedForestAnimals = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Wildlife")
	int32 LostForestAnimals = 0;

	/** Öncelik listesini senaryoya göre başlat */
	UFUNCTION(BlueprintCallable, Category = "Mission|Guidance")
	void InitializePriorityList();

	/** Rehber seviyesini döngüsel değiştir (Yeni Başlayan -> Gerçekçi -> Uzman) */
	UFUNCTION(BlueprintCallable, Category = "Mission|Guidance")
	void CycleGuidanceLevel();

	/** Öncelik sırası ihlali kaydet (komutan uyarısı + puan düşüşü) */
	UFUNCTION(BlueprintCallable, Category = "Mission|Guidance")
	void RecordSequenceViolation(const FString& CommanderWarning, int32 ScorePenalty = 100);

	/** Görev paneli için öncelik adımı sayısını ve bilgilerini döndür */
	int32 GetPriorityStepCount() const;
	bool GetPriorityStepInfo(int32 Index, FString& OutTitle, FString& OutLocationHint, bool& OutCompleted, bool& OutActive, bool& OutViolated) const;
	FString GetGuidanceLevelLabel() const;

	/** Oyuncuya o an ne yapması ve hangi maddeyi/tuşu kullanması gerektiğini net döndürür */
	UFUNCTION(BlueprintPure, Category = "Mission|Guidance")
	FString GetCurrentActionInstruction() const;

	UFUNCTION(BlueprintPure, Category = "Mission|Guidance")
	FString GetRecommendedToolInstruction() const;

	/** Aktif UScenarioDataAsset referansı (GameInstance'dan alınır) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Scenario")
	TObjectPtr<class UScenarioDataAsset> ActiveScenarioData = nullptr;

	/** Senaryo B (Kedi Kurtarma) hedef durumu */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|SpecialObjectives")
	bool bRequiresCatRescue = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|SpecialObjectives")
	bool bCatRescued = false;

	/** Senaryo D (Trafik Kazası Hidrolik Kesici) hedef durumu */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|SpecialObjectives")
	bool bRequiresVehicleExtrication = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|SpecialObjectives")
	bool bVehicleDoorCut = false;

	/** Sinematik bittiğinde veya atlandığında oyunu başlat */
	UFUNCTION(BlueprintCallable, Category = "Mission|Cinematic")
	void FinishIntroCinematic();

	/** Özel senaryo görevlerini tamamlandı olarak işaretle */
	UFUNCTION(BlueprintCallable, Category = "Mission|SpecialObjectives")
	void NotifyCatRescued();

	UFUNCTION(BlueprintCallable, Category = "Mission|SpecialObjectives")
	void NotifyVehicleDoorCut();

	UPROPERTY(BlueprintAssignable, Category = "Mission|Events")
	FOnMissionStateChangedSignature OnMissionStateChanged;

	// ----------------- FONKSİYONLAR -----------------
	/** Başlangıç menüsünden seçilen senaryo ve zorlukla operasyonu başlat */
	UFUNCTION(BlueprintCallable, Category = "Mission|Scenario")
	void StartSelectedScenario(EMissionScenario ChosenScenario, EMissionDifficulty ChosenDifficulty);

	/** Sahneye sonradan (yayılma ile) eklenen yangın aktörünü göreve kaydet */
	UFUNCTION(BlueprintCallable, Category = "Mission|Handlers")
	void RegisterFireActor(AFireActor* NewFire);

	/** Senaryo kurulumunda ekrana sıçrama uyarısı basmadan yangın aktörü kaydet */
	void RegisterFireActorSilent(AFireActor* NewFire);

	/** Senaryo kurulumunda kazazede aktörü kaydet */
	void RegisterCivilianVictim(ACivilianVictim* Victim);

	/** Sahnedeki yanıcı mobilyalara otomatik FlammableComponent ekle */
	UFUNCTION(BlueprintCallable, Category = "Mission|Setup")
	void InitializeFlammableSceneActors();

	UFUNCTION()
	void HandleFireExtinguished(AFireActor* ExtinguishedFire);

	UFUNCTION()
	void HandleCivilianRescued(ACivilianVictim* RescuedVictim);

	UFUNCTION(BlueprintCallable, Category = "Mission|Handlers")
	void HandleElectricCut();

	UFUNCTION(BlueprintCallable, Category = "Mission|Handlers")
	void HandleGasCut();

	UFUNCTION(BlueprintCallable, Category = "Mission|Handlers")
	void HandleMedKitDelivered();

	UFUNCTION(BlueprintCallable, Category = "Mission|Handlers")
	void HandleEntryDoorBreached();

	UFUNCTION(BlueprintPure, Category = "Mission|Stats")
	float GetExtinguishPercentage() const
	{
		return (TotalFires > 0) ? ((float)ExtinguishedFires / (float)TotalFires) * 100.0f : 100.0f;
	}

	UFUNCTION(BlueprintPure, Category = "Mission|Stats")
	float GetSmokePercentage() const;

	UFUNCTION(BlueprintPure, Category = "Mission|Stats")
	bool IsMissionComplete() const { return MissionStatus == EMissionStatus::Victory; }

	/** Senaryo ve zorluk ayarlarını uygula */
	UFUNCTION(BlueprintCallable, Category = "Mission|Scenario")
	void ApplyScenarioAndDifficulty();

	/** Operasyon skorunu ve harf notunu (S/A/B/C) hesapla */
	UFUNCTION(BlueprintPure, Category = "Mission|Score")
	FString GetScoreGrade() const;

	UFUNCTION(BlueprintPure, Category = "Mission|Scenario")
	FString GetScenarioDisplayName() const;

	UFUNCTION(BlueprintPure, Category = "Mission|Scenario")
	FString GetDifficultyDisplayName() const;

	void CheckMissionSuccess();

	/** Başarı durumuna geç, dünyayı durdur ve sonuç ekranı için fareyi aç */
	void EnterVictoryState();

private:
	void DisplayHUD(float DeltaTime);
	void ApplyBalancedLightingAndExposure();
	void UpdateDynamicSmoke(float DeltaTime);
	void UpdateStructuralCreaks(float DeltaTime);
	void UpdateChemicalBLEVE(float DeltaTime);
	void UpdatePriorityAndGuidance(float DeltaTime);
	void SetupApartmentBreachDoor();
	void EnsureGuidanceBeaconSpawned();
	bool IsPriorityStepSatisfied(uint8 TaskTypeRaw) const;
	bool ResolvePriorityTargetLocation(uint8 TaskTypeRaw, FVector& OutLoc) const;
	bool ResolveActiveGuidanceTarget(uint8 TaskTypeRaw, FVector& OutLoc, FString& OutLabel, FLinearColor& OutColor) const;

	struct FRuntimePriorityEntry
	{
		uint8 TaskTypeRaw = 0;
		FString StepTitle;
		FString RadioReminderText;
		FString LocationHintText;
		float RadioHintDelaySec = 6.0f;
		float HighlightHintDelaySec = 14.0f;
		float ArrowHintDelaySec = 24.0f;
		int32 ProperOrderBonus = 120;
		int32 ViolationPenalty = 100;
		bool bCompleted = false;
		bool bCompletedInOrder = false;
		bool bSequenceViolated = false;
	};

	TArray<FRuntimePriorityEntry> ActivePrioritySteps;
	bool bPriorityListInitialized = false;
	float StructuralCreakTimer = 10.0f;
	int32 CollapseStagesTriggered = 0;
	float BLEVEValveHissTimer = 0.0f;

	UPROPERTY()
	UExponentialHeightFogComponent* CachedFogComp = nullptr;

	UPROPERTY()
	APostProcessVolume* CachedPostProcess = nullptr;
};
