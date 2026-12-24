// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CivilianVictim.generated.h"

class USphereComponent;
class USkeletalMeshComponent;
class UAudioComponent;
class AFirefighterCharacter;
class UAnimSequence;

/**
 * Kazazede Davranış Durumları (AI Durum Makinesi)
 */
UENUM(BlueprintType)
enum class ECivilianBehaviorState : uint8
{
	Panicking      UMETA(DisplayName = "Panikte"),
	CallingForHelp UMETA(DisplayName = "Yardım İstiyor"),
	Escaping       UMETA(DisplayName = "Çıkışa Kaçıyor"),
	Collapsing     UMETA(DisplayName = "Yığılıyor"),
	Unconscious    UMETA(DisplayName = "Bilinçsiz / Baygın"),
	BeingAssisted  UMETA(DisplayName = "Taşınıyor"),
	Rescued        UMETA(DisplayName = "Kurtarıldı")
};

/**
 * Kazazede Profili / Hareket Kabiliyeti Tipi
 */
UENUM(BlueprintType)
enum class ECivilianArchetype : uint8
{
	AutoFromOutfit   UMETA(DisplayName = "Otomatik (Kıyafete Göre)"),
	PanicEscaper     UMETA(DisplayName = "Panikle Kaçan"),
	CrouchedCalling  UMETA(DisplayName = "Çöküp Yardım İsteyen"),
	ImmobileInjured  UMETA(DisplayName = "Hareket Edemeyen Yaralı"),
	UnconsciousLying UMETA(DisplayName = "Bilinçsiz Yatan"),
	SlowVulnerable   UMETA(DisplayName = "Yaşlı / Çocuk (Yavaş)")
};

/**
 * Triyaj Öncelik Seviyesi
 */
UENUM(BlueprintType)
enum class ETriagePriority : uint8
{
	Critical UMETA(DisplayName = "KIRMIZI - Kritik"),
	Serious  UMETA(DisplayName = "SARI - Ağır"),
	Minor    UMETA(DisplayName = "YEŞİL - Hafif")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCivilianRescuedSignature, ACivilianVictim*, Victim);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnCivilianStateChangedSignature, ACivilianVictim*, Victim, ECivilianBehaviorState, OldState, ECivilianBehaviorState, NewState);

/**
 * Yangın Mahallinde Kurtarılmayı Bekleyen Sivil / Kazazede
 * Duman/ısı maruziyetine göre bilinç kaybı, çıkışa sendeleyerek kaçış,
 * kapı eşiğinde yığılma, 3D sesli yardım/öksürük çağrıları ve triyaj sistemi içerir.
 */
UCLASS()
class SIMULASYON_GAME_API ACivilianVictim : public AActor
{
	GENERATED_BODY()

public:
	ACivilianVictim();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;

	// ----------------- BİLEŞENLER -----------------
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Civilian|Components")
	USphereComponent* InteractionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Civilian|Components")
	USkeletalMeshComponent* VictimSkeletalMesh;

	/** 3D spatialized yardım çağrısı ve öksürük ses bileşeni */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Civilian|Components")
	UAudioComponent* VoiceAudio;

	/** Karnını tutarak yaralı yürüyüş (kendi başına kaçarken) */
	UPROPERTY(Transient)
	UAnimSequence* InjuredWalkAnim = nullptr;

	/** Sendeleyen, yarı bilinçsiz yürüyüş ve duruş (itfaiyecinin desteğiyle) */
	UPROPERTY(Transient)
	UAnimSequence* DazedWalkAnim = nullptr;

	UPROPERTY(Transient)
	UAnimSequence* DazedIdleAnim = nullptr;

	/** Ayaktan diz çöküp yavaşça yere uzanma */
	UPROPERTY(Transient)
	UAnimSequence* LieDownAnim = nullptr;

	/** Yerden doğrulup ayağa kalkma */
	UPROPERTY(Transient)
	UAnimSequence* GetUpAnim = nullptr;

	/** Sedyeye uzanma: yataktan kalkma animasyonu geriye doğru oynatılır */
	UPROPERTY(Transient)
	UAnimSequence* BedGetUpAnim = nullptr;

	UPROPERTY(Transient)
	UAnimSequence* BedSleepAnim = nullptr;

	/** Araç koltuğunda direksiyona yığılmış baygın oturuş */
	UPROPERTY(Transient)
	UAnimSequence* CarSeatAnim = nullptr;

	bool bIsCurrentlyWalking = false;

	// ----------------- PROFİL & DAVRANIŞ AYARLARI -----------------
	/** Kazazede tipi (AutoFromOutfit: 0=Yaralı/Yardım İsteyen, 1=Panikle Kaçan) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Civilian|AI")
	ECivilianArchetype Archetype = ECivilianArchetype::AutoFromOutfit;

	/** Güncel AI davranış durumu */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Civilian|AI")
	ECivilianBehaviorState BehaviorState = ECivilianBehaviorState::CallingForHelp;

	/** Kaçış hızı (cm/sn) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Civilian|AI", meta = (ClampMin = "20.0", ClampMax = "250.0"))
	float EscapeWalkSpeed = 85.0f;

	/** Bilinç düzeyi (0: Tamamen baygın, 100: Tam açık) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Civilian|Status", meta = (ClampMin = "0.0", ClampMax = "100.0"))
	float Consciousness = 100.0f;

	/** Bilinç kaybı / bayılma eşiği */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Civilian|Status", meta = (ClampMin = "5.0", ClampMax = "60.0"))
	float CollapseConsciousnessThreshold = 30.0f;

	/** Yardım / öksürük ses çağrısı aralığı (sn) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Civilian|Audio", meta = (ClampMin = "2.0", ClampMax = "20.0"))
	float VocalCallMinInterval = 4.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Civilian|Audio", meta = (ClampMin = "3.0", ClampMax = "30.0"))
	float VocalCallMaxInterval = 9.0f;

	/** Kazazede güvenli tahliye bölgesine ulaştırıldı mı? */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Civilian|Status")
	bool bIsRescued = false;

	/** Kazazede kıyafet tipi: 0 = Gece Pijaması (Yataktaki kazazede), 1 = Günlük Kazak & Jean (Salondaki kazazede) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Civilian|Visuals")
	int32 OutfitStyle = 0;

	/** Kazazedeye seçilen stile uygun kumaş ve kıyafet materyali giydir */
	UFUNCTION(BlueprintCallable, Category = "Civilian|Visuals")
	void ApplyCivilianClothing();

	/** Şu anda itfaiyeci tarafından koluna girilerek tahliye ediliyor mu? */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Civilian|Status")
	bool bIsBeingAssisted = false;

	/** Kazazede sağlık durumu (0 - 100) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Civilian|Status", meta = (ClampMin = "0.0", ClampMax = "100.0"))
	float Health = 100.0f;

	/** Duman zehirlenmesi taban hızı (can/sn) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Civilian|Status", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float SmokeDamageRate = 0.65f;

	/** Yakındaki yangınlardan alınan ek ısı hasarı çarpanı */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Civilian|Status", meta = (ClampMin = "0.0", ClampMax = "5.0"))
	float FireHeatDamageMultiplier = 1.2f;

	/** Destek olan itfaiyeci referansı */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Civilian|Status")
	AFirefighterCharacter* AssistingFirefighter = nullptr;

	// ----------------- OLAYLAR -----------------
	UPROPERTY(BlueprintAssignable, Category = "Civilian|Events")
	FOnCivilianRescuedSignature OnCivilianRescued;

	UPROPERTY(BlueprintAssignable, Category = "Civilian|Events")
	FOnCivilianStateChangedSignature OnCivilianStateChanged;

	// ----------------- FONKSİYONLAR -----------------
	/** İtfaiyecinin koluna girerek tahliye edilmeye başla */
	UFUNCTION(BlueprintCallable, Category = "Civilian|Actions")
	void StartAssisting(AFirefighterCharacter* Firefighter);

	/** İtfaiyeciden ayrıl / yere otur */
	UFUNCTION(BlueprintCallable, Category = "Civilian|Actions")
	void StopAssisting();

	/** Kazazedeyi araç koltuğuna oturt. Kapı kesilene kadar içeride kalır; çıkarılınca ExitGround noktasına alınır */
	void SetSeatedInVehicle(const FVector& SeatFloor, float SeatYaw, const FVector& ExitGround, float ExitYaw);

	/** Hâlâ araç koltuğunda mı? */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Civilian|Status")
	bool bTrappedInVehicle = false;

	/** Yere yatırma sürüyor mu? (Bu sırada yeniden kaldırılamaz) */
	bool IsBeingLaidDown() const { return Motion == EVictimMotion::LayingDown || Motion == EVictimMotion::WalkingToStretcher || Motion == EVictimMotion::LyingOnStretcher; }

	/** Güvenli alana ulaşıldığında tahliyeyi tamamla */
	UFUNCTION(BlueprintCallable, Category = "Civilian|Actions")
	void CompleteRescue(FVector SafeLocation);

	/** Mevcut sağlık ve bilinç durumuna göre triyaj önceliğini hesapla */
	UFUNCTION(BlueprintPure, Category = "Civilian|Triage")
	ETriagePriority GetTriagePriority() const;

	/** Triyaj önceliğinin Türkçe etiketini döndür */
	UFUNCTION(BlueprintPure, Category = "Civilian|Triage")
	FString GetTriageLabel() const;

	/** Mevcut davranış durumunun Türkçe etiketini döndür */
	UFUNCTION(BlueprintPure, Category = "Civilian|AI")
	FString GetBehaviorStateLabel() const;

	/** Teslim anında kazanılacak kurtarma puanını hesapla */
	UFUNCTION(BlueprintPure, Category = "Civilian|Triage")
	int32 GetRescueScoreValue() const;

private:
	/** Gerçekçi sivil modeli kullanılıyor mu? (Kıyafet boyama adımı atlanır) */
	bool bUsingRealHuman = false;

	/** Kaldırma / taşıma / yatırma aşaması */
	enum class EVictimMotion : uint8 { None, Lifting, Carried, LayingDown, WalkingToStretcher, LyingOnStretcher };
	EVictimMotion Motion = EVictimMotion::None;
	float MotionElapsed = 0.0f;
	float MotionDuration = 0.0f;

	/** Kazazede şu an yerde yatıyor mu / diz çökmüş mü? */
	bool bLyingOnGround = false;
	bool bKneeling = false;
	float KneelBreathPhase = 0.0f;

	/** Araçtan çıkarma: koltuktan kapı dışına kayma */
	bool bExtractingFromVehicle = false;
	FVector ExtractStart = FVector::ZeroVector;
	FVector VehicleExitGround = FVector::ZeroVector;
	float VehicleExitYaw = 0.0f;

	/** Sedyenin yanındaki durma noktası (aktör merkezi) ve yönü */
	FVector StretcherStandLocation = FVector::ZeroVector;
	float StretcherStandYaw = 0.0f;
	bool TryWalkToStretcher(const FVector& SafeLocation);
	void UpdateStretcher(float DeltaTime);

	/** Ambulansta yere yatırma bitince görev yöneticisine haber verilir */
	bool bRescueBroadcastPending = false;

	void PlayPose(UAnimSequence* Sequence, float StartTime, bool bLoop, float Rate, float BlendTime);
	void PlayKneelingPose(float BlendTime);
	void BeginLayingDown(AFirefighterCharacter* Helper);
	void UpdateMotion(float DeltaTime);
	void UpdateCarried(float DeltaTime);
	float FindClearYaw(float PreferredYaw) const;

	/** İki nokta arasında kazazedenin gövdesini durduracak duvar veya engel yok mu? */
	bool IsBodyPathClear(const FVector& From, const FVector& To) const;
	/** Taşıyan itfaiyecinin geçtiği noktalar: kazazede köşelerde duvarı kesmez, bu yolu izler */
	TArray<FVector> CarryTrail;
	float CarryBlockedTime = 0.0f;
	bool FindGround(const FVector& Around, FVector& OutGround) const;

	FVector EscapeTargetLocation = FVector::ZeroVector;
	bool bHasEscapeTarget = false;
	float VocalCallTimer = 3.0f;
	float CollapseAnimTimer = 0.0f;
	float StumblePhase = 0.0f;

	void SetBehaviorState(ECivilianBehaviorState NewState);
	void FindEscapeTarget();
	void UpdateHazardExposure(float DeltaTime);
	void UpdateAIBehavior(float DeltaTime);
	void UpdateVocalCalls(float DeltaTime);
	void ApplyPostureForState(ECivilianBehaviorState State);
};
