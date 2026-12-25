// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Simulasyon_gameCharacter.h"
#include "FirefighterCharacter.generated.h"

class UAnimInstance;
class AFireExtinguisher;
class ACivilianVictim;
class UAudioComponent;
class UStaticMeshComponent;
class USplineMeshComponent;
class UMaterialInstanceDynamic;

/**
 * İtfaiyeci Aktif Ekipman Slotu
 */
UENUM(BlueprintType)
enum class EFirefighterTool : uint8
{
	Extinguisher  UMETA(DisplayName = "Yangın Söndürücü / Hortum"),
	FireAxe       UMETA(DisplayName = "İtfaiye Baltası (Kapı Kırma)"),
	ThermalCamera UMETA(DisplayName = "Termal Kamera Modu")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnOxygenDepletedSignature, AFirefighterCharacter*, Firefighter);

/**
 * İtfaiye ve İlk Müdahale Karakteri
 */
UCLASS()
class SIMULASYON_GAME_API AFirefighterCharacter : public ASimulasyon_gameCharacter
{
	GENERATED_BODY()

public:
	AFirefighterCharacter();

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

public:
	virtual void Tick(float DeltaTime) override;

	// ----------------- OKSİJEN & DAYANIKLILIK -----------------
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Firefighter|Oxygen")
	float OxygenPercent = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Firefighter|Oxygen")
	float MaxOxygenPercent = 100.0f;

	/** Dumanlı ortamda saniyede tükenen oksijen yüzdesi */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Firefighter|Oxygen")
	float OxygenDepletionRate = 2.0f;

	/** Karakter şu anda duman veya zehirli gaz bölgesinde mi? */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Firefighter|Oxygen")
	bool bIsInSmokeZone = false;

	// ----------------- SICAKLIK & SAĞLIK -----------------
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Firefighter|Health", meta = (ClampMin = "0.0", ClampMax = "100.0"))
	float Health = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Firefighter|Health", meta = (ClampMin = "10.0", ClampMax = "200.0"))
	float MaxHealth = 100.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Firefighter|Health")
	float BodyTemperature = 37.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Firefighter|Health")
	float MaxSafeTemperature = 65.0f;

	/** Aşırı ısıda saniyedeki sağlık kaybı */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Firefighter|Health")
	float HeatDamageRate = 4.5f;

	/** Oksijen tükendiğinde dumanda saniyedeki sağlık kaybı */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Firefighter|Health")
	float SmokeNoOxygenDamageRate = 6.0f;

	/** Ateşten uzaklaşınca saniyedeki soğuma (°C/sn) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Firefighter|Health")
	float CoolingRecoveryRate = 4.5f;

	// ----------------- FİZYOLOJİ: YORGUNLUK, NABIZ, VİZÖR & PASS ALARMI (AŞAMA 3) -----------------
	/** İtfaiyeci fiziksel dayanıklılığı / yorgunluk (0 - 100) */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Firefighter|Physiology")
	float StaminaPercent = 100.0f;

	/** Anlık kalp atış hızı (BPM: 72 dinlenme -> 185 yüksek stres/yorgunluk) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Physiology")
	float HeartRateBPM = 74.0f;

	/** SCBA kask vizörü buğulanma seviyesi (0 - 1; sıcak/buharda artar, [C] eldivenle temizlenir) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Physiology")
	float VisorFogAmount = 0.0f;

	/** SCBA kask vizörü is/kurum birikimi (0 - 1; yoğun dumanda birikir, [C] eldivenle temizlenir) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Physiology")
	float VisorSootAmount = 0.0f;

	/** NFPA PASS güvenlik alarmı şu an çalıyor mu? (Oksijen <= %25, Sağlık <= %25 veya tehlikede 14 sn hareketsizlik) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Physiology")
	bool bIsPASSAlarmActive = false;

	/** PASS alarmı aktif olma sebebi (HUD uyarısı için) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Physiology")
	FString PASSAlarmReason;

	/** Tehlike bölgesinde hareketsiz kalınan süre (sn) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Physiology")
	float MotionlessHazardSeconds = 0.0f;

	/** FLIR termal kamera nişangâhının baktığı noktanın anlık sıcaklığı (°C) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Thermal")
	float ThermalSpotTemperatureC = 22.0f;

	/** SCBA PASS güvenlik alarmı ses bileşeni */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Components")
	UAudioComponent* PASSAlarmAudio = nullptr;

	/** Yüksek nabızda kalp atışı ses bileşeni */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Components")
	UAudioComponent* HeartbeatAudio = nullptr;

	/** [C] Eldivenle kask vizöründeki buğuyu ve isi temizle */
	UFUNCTION(BlueprintCallable, Category = "Firefighter|Actions")
	void WipeVisorWithGlove();

	UFUNCTION(BlueprintPure, Category = "Firefighter|Status")
	float GetStaminaRatio() const { return FMath::Clamp(StaminaPercent / 100.0f, 0.0f, 1.0f); }

	// ----------------- HAREKET HIZLARI & EĞİLME -----------------
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Firefighter|Movement")
	float NormalWalkSpeed = 550.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Firefighter|Movement")
	float HeavyHoseWalkSpeed = 420.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Firefighter|Movement")
	float CarryVictimWalkSpeed = 150.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Firefighter|Movement")
	float CrouchWalkSpeed = 270.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Movement")
	bool bIsCrouchingLow = false;

	// ----------------- EKİPMAN & TERMAL & TELSİZ -----------------
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Equipment")
	EFirefighterTool ActiveTool = EFirefighterTool::Extinguisher;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Equipment")
	bool bIsThermalVisionActive = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Firefighter|Equipment", meta = (ClampMin = "80.0", ClampMax = "400.0"))
	float AxeReachDistance = 220.0f;

	/** SCBA oksijen maskesi nefes sesi */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Components")
	UAudioComponent* SCBABreathAudio;

	/** Aktif telsiz mesajı (HUD'da gösterilir) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Radio")
	FString LastRadioMessage;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Radio")
	float RadioMessageTimer = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Equipment")
	AFireExtinguisher* EquippedExtinguisher;

	/** Ekipmanın takılacağı soket adı */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firefighter|Equipment")
	FName WeaponAttachSocket = TEXT("hand_r");

	/** Ortamı yangın ve fener için loş/gece yap */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Firefighter|Atmosphere")
	bool bMakeEnvironmentDark = true;

	bool bIsSprayingExtinguisher = false;

	/** Otomatik oynanış kaydı (Demo Director) aktifken manuel fare bırakma kontrolünü devre dışı bırakır */
	bool bAutoDemoActive = false;

	// ----------------- KAZAZEDE TAHLİYE / DESTEK -----------------
	/** Şu anda kolunda taşınan / destek olunan yaralı sivil */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Rescue")
	ACivilianVictim* AssistedVictim = nullptr;

	/** Şu anda taşınan acil ilk yardım çantası */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Rescue")
	class AEmergencyMedKitActor* CarriedMedKit = nullptr;

	/** Yangın hortumunun bağlı olduğu itfaiye aracı */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Equipment")
	class AFireTruckVehicle* ConnectedFireTruck = nullptr;

	/** Karakter elinde araçtan çekilmiş yüksek basınçlı hortum tutuyor mu? */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Equipment")
	bool bHasTruckHose = false;

	/** Araç hortumunun maksimum uzama uzunluğu (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Firefighter|Equipment", meta = (ClampMin = "1500.0", ClampMax = "8000.0"))
	float MaxHoseLengthCm = 8000.0f;

	/** Hortum su vanası açık mı? */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Equipment")
	bool bHoseValveOpen = true;

	/** Hortum ucu yere bırakıldı mı? (İkinci [R] ile bırakılır, yanına gidip tekrar [R] ile alınır) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Equipment")
	bool bHoseDroppedOnGround = false;

	/** Hortumun yere bırakıldığı dünya koordinatı */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Equipment")
	FVector DroppedHoseLocation = FVector::ZeroVector;

	/** Hortum keskin köşede büküldü / kıvrıldı mı? (Basınç geçici düşer) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Equipment")
	bool bIsHoseKinked = false;

	/** Hortumun mevcut toplam yol uzunluğu (cm - köşeler dahil) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Equipment")
	float CurrentHosePathLengthCm = 0.0f;

	/** Sıcak aleve su değince oluşan anlık buhar görüş perdesi (0 - 1) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Atmosphere")
	float SteamVeilIntensity = 0.0f;

	/** Şu an kapalı bir kapıya mı bakılıyor? ([T] Kapı Isı Testi ipucu için) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Tactics")
	bool bIsLookingAtClosedDoor = false;

	/** Son Kapı El/Isı Testi sonucu mesajı (HUD'da gösterilir) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Tactics")
	FString DoorHeatCheckMessage;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Tactics")
	FLinearColor DoorHeatCheckColor = FLinearColor(0.25f, 0.92f, 0.45f, 1.0f);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Tactics")
	float DoorHeatCheckTimer = 0.0f;

	/** Kapalı kapıya el/termal ısı testi uygula (Backdraft riskini kırmadan önce tespit et!) */
	UFUNCTION(BlueprintCallable, Category = "Firefighter|Tactics")
	void PerformDoorHeatCheck();

	/** Hortum nozulunu Düz Tazyik (Jet) <-> Geniş Sis Perdesi (Fog) arasında değiştir */
	UFUNCTION(BlueprintCallable, Category = "Firefighter|Equipment")
	void ToggleNozzleSprayPattern();

	/** Gerçek 3D Pirinç/Alüminyum İtfaiye Hortumu Lansı (Nozul) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Components")
	UStaticMeshComponent* HoseNozzleMesh = nullptr;

	/** 3D pirinç lans ucunun dünya konumu (su/köpük çıkış noktası) */
	UFUNCTION(BlueprintPure, Category = "Firefighter|Equipment")
	FVector GetNozzleTipWorldLocation() const;

	/** 3D pirinç lans bağlantısının (hortum girişi) dünya konumu */
	UFUNCTION(BlueprintPure, Category = "Firefighter|Equipment")
	FVector GetNozzleCouplingWorldLocation() const;

	/** Araçtan indikten sonra hemen geri binmeyi önleyen bekleme süresi */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Vehicle")
	float VehicleInteractCooldown = 0.0f;

	// ----------------- İSTASYON BAŞLANGIÇ DURUMU -----------------
	/** Her senaryo istasyon nöbet odasında yatakta başlar; ihbar gelince [T] ile kalkılır */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|State")
	bool bIsSleepingInBed = false;

	/** Oyuncu dolaptan itfaiye koruyucu kıyafetini, kaskını ve SCBA tüpünü giydi mi? */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|State")
	bool bHasEquippedTurnoutGear = true;

	/** İstasyon nöbet odasında sade istasyon kıyafeti uygula (kask/tüp/reflektörsüz) */
	UFUNCTION(BlueprintCallable, Category = "Firefighter|Visuals")
	void ApplyStationDutyUniform();

	/** Teçhizat dolabından kademeli giyinme: 1=Tulum, 2=SCBA+Maske+Telsiz, 3=Kask+Hazır */
	UFUNCTION(BlueprintCallable, Category = "Firefighter|Visuals")
	void EquipTurnoutGearStage(int32 Stage);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|State")
	FVector SavedBedWakeUpLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|State")
	FRotator SavedBedWakeUpRotation = FRotator::ZeroRotator;

	UFUNCTION(BlueprintCallable, Category = "Firefighter|Actions")
	void WakeUpFromBed();

	UFUNCTION(BlueprintCallable, Category = "Firefighter|Equipment")
	void EquipFireHoseFromTruck(class AFireTruckVehicle* Truck);

	/** Hortum ucundaki söndürme maddesini (Su / Köpük / Kuru Toz) değiştir */
	UFUNCTION(BlueprintCallable, Category = "Firefighter|Equipment")
	void CycleHoseNozzleAgent();

	/** Orman hayvanlarını güvenli bölgeye yönlendirme sinyali (korna / bağırma) */
	UFUNCTION(BlueprintCallable, Category = "Firefighter|Wildlife")
	void TriggerAnimalHerdingSignal();

	// ----------------- FENER / AYDINLATMA -----------------
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Firefighter|Components")
	class USpotLightComponent* Flashlight;

	/** Başlangıçta karakterin elinde doğacak söndürücü sınıfı */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Firefighter|Equipment")
	TSubclassOf<AFireExtinguisher> DefaultExtinguisherClass;

	// ----------------- OLAYLAR -----------------
	UPROPERTY(BlueprintAssignable, Category = "Firefighter|Events")
	FOnOxygenDepletedSignature OnOxygenDepleted;

	// ----------------- FONKSİYONLAR -----------------
	/** Yangın tüpünü / hortumu kuşan */
	UFUNCTION(BlueprintCallable, Category = "Firefighter|Actions")
	void EquipExtinguisher(AFireExtinguisher* NewExtinguisher);

	/** Söndürme tetiğine bas */
	UFUNCTION(BlueprintCallable, Category = "Firefighter|Actions")
	void StartExtinguishAction();

	/** Söndürme tetiğini bırak */
	UFUNCTION(BlueprintCallable, Category = "Firefighter|Actions")
	void StopExtinguishAction();

	/** Feneri aç / kapa */
	UFUNCTION(BlueprintCallable, Category = "Firefighter|Actions")
	void ToggleFlashlight();

	/** Aktif ekipmanı seç (1: Söndürücü, 2: Balta, 3: Termal Kamera) */
	UFUNCTION(BlueprintCallable, Category = "Firefighter|Actions")
	void SelectTool(EFirefighterTool NewTool);

	/** Termal kamera modunu aç / kapa */
	UFUNCTION(BlueprintCallable, Category = "Firefighter|Actions")
	void ToggleThermalCamera();

	/** İtfaiye baltası ile kapı / engel kırma saldırısı */
	UFUNCTION(BlueprintCallable, Category = "Firefighter|Actions")
	void SwingFireAxe();

	// ----------------- HAREKET ANİMASYONLARI -----------------
	/** Bir hareket animasyonu sürüyor mu? (Bu sırada yürüme ve etkileşim kilitlidir) */
	bool IsActionLocked() const { return ActionLockTimer > 0.0f || bWorkPose; }

	/** Kapıya tekme at. Tekmenin süresini döndürür; zaten bir hareket sürüyorsa 0 döner */
	float PlayDoorKick(const FVector& DoorCenter);

	/** Dolaptan ceket, tüp ve kask giyme hareketi. Süreyi (sn) döndürür */
	float PlayDressingAnimation(const FVector& LockerLocation);

	/** Kazazedenin üzerine eğilip kaldırma / yere bırakma hareketi */
	void PlayVictimHandlingAnimation(const FVector& FocusPoint, float Duration);

	/** Her karede çağrıldığı sürece eğilip iki elle çalışma duruşu (takoz, akü, hidrolik kesici) */
	void HoldWorkAnimation(const FVector& FocusPoint);

	/** İki elin orta noktası (elde taşınan ekipman için) */
	FVector GetHandsMidpoint() const;

	/** Duman altında eğilme modunu aç / kapa */
	UFUNCTION(BlueprintCallable, Category = "Firefighter|Actions")
	void ToggleLowCrouch();

	// ----------------- MERDİVEN VE TAŞIMA DURUŞU -----------------
	/** Merdiven veya kedi gibi bir iş sürerken gövdeyi sade animasyon oynatıcıya geçir; son iş bitince eski haline döner */
	class UVictimAnimInstance* SetPoseOverride(FName Reason, bool bEnable);
	/** Duruş oynatıcısı açıksa onu döndürür */
	class UVictimAnimInstance* GetPoseAnim() const;
	/** Merdivendeyken yürüyüş animasyonu oynatılmaz ve kamera geri açılır */
	bool bOnLadder = false;

	/** Kısa telsiz durum raporu / komut yayını */
	UFUNCTION(BlueprintCallable, Category = "Firefighter|Actions")
	void TriggerRadioReport();

	UFUNCTION(BlueprintPure, Category = "Firefighter|Status")
	float GetHealthRatio() const { return (MaxHealth > 0.0f) ? FMath::Clamp(Health / MaxHealth, 0.0f, 1.0f) : 0.0f; }

	/** Yakındaki söndürücü veya sivil ile etkileşime geç */
	UFUNCTION(BlueprintCallable, Category = "Firefighter|Actions")
	void InteractWithNearbyExtinguisher();

	/** Duman bölgesine giriş / çıkış */
	UFUNCTION(BlueprintCallable, Category = "Firefighter|Status")
	void SetInSmokeZone(bool bInSmoke) { bIsInSmokeZone = bInSmoke; }

	UFUNCTION(BlueprintPure, Category = "Firefighter|Status")
	float GetOxygenRatio() const { return FMath::Clamp(OxygenPercent / MaxOxygenPercent, 0.0f, 1.0f); }

	/** İtfaiyeci reflektörlü müdahale üniforması ve ekipman giysisini uygula */
	UFUNCTION(BlueprintCallable, Category = "Firefighter|Visuals")
	void ApplyFirefighterUniform();

	/** Kask, SCBA sırt oksijen tüpü ve teçhizat donanımını ekle */
	UFUNCTION(BlueprintCallable, Category = "Firefighter|Visuals")
	void SetupFirefighterEquipment();

private:
	static constexpr int32 NumPhysicalHoseSegments = 40;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USplineMeshComponent>> PhysicalHoseSegments;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> HelmetGearComponents;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> SCBAGearComponents;

	void SetGearComponentsVisibility(bool bShowSCBA, bool bShowHelmet);

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> HoseCanvasDynMat = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<class UMaterialInterface> FLIRPostProcessMaterial = nullptr;

	float VisorWipeCooldown = 0.0f;
	void UpdateThermalTargetsAndSpotTemp();

	/** Duvar/kapı köşelerine sarılan dinamik hortum düğüm noktaları */
	TArray<FVector> HoseCornerAnchors;
	/** Son düğümü engelsiz gören en son hortum ucu konumu: araya duvar girince yeni düğüm buraya konur */
	FVector HoseLastClearPoint = FVector::ZeroVector;
	bool bHoseLastClearValid = false;

	// ----------------- HORTUM TUTUŞU -----------------
	/** 0 = yok, 1 = durma, 2-5 = yürüme (ileri, geri, sol, sağ) */
	int32 HoseHoldState = 0;
	UPROPERTY(Transient)
	TObjectPtr<class UAnimMontage> HoseHoldMontage = nullptr;
	void UpdateHoseHoldAnimation(float DeltaTime);

	// ----------------- KAMERA -----------------
	bool bBodyHiddenFromCamera = false;
	bool bCarryCameraActive = false;
	TWeakObjectPtr<class ACivilianVictim> CameraHiddenVictim;
	/** Kamera gövdenin içine girerse gövdeyi oyuncuya gizle; kazazede taşırken kamerayı aç */
	void UpdateCameraView(float DeltaTime);

	float AxeCooldown = 0.0f;
	float AxeImpactTimer = 0.0f;
	void PerformAxeImpact();

	/** Elde görünen itfaiye baltası */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> AxeMeshComponent = nullptr;

	/** Sırayla oynatılan tek hareket parçası */
	struct FActionClip
	{
		const TCHAR* Path = nullptr;
		float Start = 0.0f;
		float Duration = 1.0f;
		float Rate = 1.0f;
		bool bLoop = false;
	};
	TArray<FActionClip> ActionQueue;
	float ActionClipTimer = 0.0f;
	float ActionLockTimer = 0.0f;
	bool bWorkPose = false;
	float WorkHoldTimer = 0.0f;
	bool bHasActionFocus = false;
	FVector ActionFocus = FVector::ZeroVector;
	bool bHasActionMoveTarget = false;
	FVector ActionMoveTarget = FVector::ZeroVector;
	float ActionViewTimer = 0.0f;
	float ActionViewYaw = 0.0f;

	UPROPERTY(Transient)
	TObjectPtr<class UAnimMontage> ActiveActionMontage = nullptr;

	bool PlayActionClip(const FActionClip& Clip);
	void StartActionSequence(const TArray<FActionClip>& Clips, const FVector* FocusPoint);
	void UpdateActionAnimations(float DeltaTime);
	void InitializeAxeMesh();

	/** [V] ile yakındaki itfaiye aracına bin */
	void TryEnterFireTruck();

	// ----------------- YATAK -----------------
	/** Yatakta uyuma döngüsünü başlat: kapsül yatağın yanında durur, gövdeyi animasyon yatağa yatırır */
	void BeginSleepInBed(const FVector& BedCenter, const FVector& HeadDirection, float BedLength, float MattressTopZ, float FloorZ, const FVector& PreferredSide, const TArray<AActor*>& BedActors);
	void UpdateBedAnimation(float DeltaTime);

	TSet<FName> PoseReasons;
	UPROPERTY(Transient)
	TSubclassOf<UAnimInstance> PoseSavedAnimClass;
	int32 PoseGait = -1;
	void UpdatePoseGait();

	UPROPERTY(Transient)
	TSubclassOf<UAnimInstance> SavedAnimClass;

	UPROPERTY(Transient)
	TObjectPtr<class UAnimSequence> BedGetUpSequence = nullptr;

	bool bGettingOutOfBed = false;
	float BedElapsed = 0.0f;
	float BedDuration = 0.0f;
	/** Yatağın animasyonda varsayılan yükseklikten farkı (cm) */
	float BedMeshLift = 0.0f;
	/** Kameranın yatan gövdeye bakması için kaydırma */
	FVector BedCameraOffset = FVector::ZeroVector;
	/** Yatakta ilk bakış yönü ve bu yönün kilitli kalacağı süre (menüden gelen fare hareketi kamerayı çevirmesin) */
	FRotator BedViewRotation = FRotator::ZeroRotator;
	float BedViewLockTimer = 0.0f;
	FVector BedStandLocation = FVector::ZeroVector;
	float KinkWarningCooldown = 0.0f;
	TWeakObjectPtr<AActor> LookedAtDoorActor;
	TWeakObjectPtr<AActor> LastCheckedCoolDoor;
	void UpdateLookedAtDoorCheck(float DeltaTime);
	void InitializePhysicalHoseVisuals();
	void UpdatePhysicalFireHose(float DeltaTime);
	void HidePhysicalFireHose();
	void UpdateVitalsAndEnvironment(float DeltaTime);
	void UpdateMovementSpeed();
};
