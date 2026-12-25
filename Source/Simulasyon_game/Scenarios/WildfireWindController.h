// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WildfireWindController.generated.h"

class AFireActor;
class UStaticMeshComponent;

/**
 * Orman zemin / bitki örtüsü yakıt türü (yayılma hızını belirler)
 */
UENUM(BlueprintType)
enum class EWildfireGroundFuel : uint8
{
	DryBrush     UMETA(DisplayName = "Kuru Çalı (Çok Hızlı Tutuşma)"),
	ForestTrees  UMETA(DisplayName = "Çam / Ağaç Örtüsü (Hızlı)"),
	BareGround   UMETA(DisplayName = "Çıplak Zemin / Kaya (Çok Yavaş)"),
	WetFirebreak UMETA(DisplayName = "Islatılmış Yangın Hattı (Yayılmayı Durdurur)")
};

/**
 * Performanslı Grid Tabanlı Orman Yangını Hücresi
 */
USTRUCT()
struct FWildfireGridCell
{
	GENERATED_BODY()

	FIntPoint Coord = FIntPoint::ZeroValue;
	FVector WorldCenter = FVector::ZeroVector;
	EWildfireGroundFuel FuelType = EWildfireGroundFuel::DryBrush;
	float Moisture = 0.0f;      // 0 = Kuru, 1 = Tam ıslak (yangın hattı)
	float HeatAccum = 0.0f;     // 0..100 -> 100 olunca tutuşur
	bool bHasFire = false;
	bool bSimplifiedFar = false;
	bool bBurnable = true;      // false = hortumun yetişemeyeceği yükseklik, burada yangın çıkmaz
};

/**
 * Havada süzülen kıvılcım / kor (Ember Spotting)
 */
USTRUCT()
struct FAirborneEmber
{
	GENERATED_BODY()

	FVector Location = FVector::ZeroVector;
	FVector Velocity = FVector::ZeroVector;
	float LifeRemaining = 0.0f;
};

/**
 * Senaryo A (Orman Yangını):
 * - Dinamik rüzgâr sistemi (yön, hız km/s, esinti/gust dalgalanmaları)
 * - Grid tabanlı hafif yangın yayılma simülasyonu (rüzgâr yönünde hızlı, ters yönde yavaş)
 * - Kuru çalı/ağaç vs ıslak/çıplak zemin yakıt katsayıları
 * - Havada kıvılcım/kor (ember) atlaması ve uzak noktalarda yeni odaklar
 * - Rüzgâr yönünde savrulan yoğun duman ve görüş düşüşü
 * - Hortumla ıslatma / yangın hattı (firebreak) açma & dere/hidrant su ikmal noktası
 * - Helikopter su atma desteği
 */
UCLASS()
class SIMULASYON_GAME_API AWildfireWindController : public AActor
{
	GENERATED_BODY()

public:
	AWildfireWindController();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;

	// ----------------- DİNAMİK RÜZGÂR PARAMETRELERİ -----------------
	/** Güncel rüzgâr yön vektörü (normalize 2D) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildfire|Wind")
	FVector WindDirection = FVector(1.0f, 0.30f, 0.0f);

	/** Güncel normalize rüzgâr şiddeti (0.0 - 1.0) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildfire|Wind", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float WindStrength = 0.65f;

	/** Taban rüzgâr hızı (km/s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildfire|Wind", meta = (ClampMin = "0.0", ClampMax = "120.0"))
	float BaseWindSpeedKmH = 44.0f;

	/** Anlık esinti dahil rüzgâr hızı (km/s - HUD'da gösterilir) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wildfire|Wind")
	float CurrentWindSpeedKmH = 44.0f;

	/** Esinti (gust) sıklığı (sn) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildfire|Wind", meta = (ClampMin = "5.0", ClampMax = "90.0"))
	float GustIntervalSeconds = 12.0f;

	/** Esinti süresi (sn) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildfire|Wind", meta = (ClampMin = "2.0", ClampMax = "20.0"))
	float GustDurationSeconds = 7.0f;

	/** Esinti anında eklenen hız çarpanı */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildfire|Wind", meta = (ClampMin = "1.0", ClampMax = "2.5"))
	float GustSpeedMultiplier = 1.65f;

	/** Rüzgâr yönünün yavaşça sapma açısı (derece) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildfire|Wind", meta = (ClampMin = "0.0", ClampMax = "90.0"))
	float WindShiftMaxDegrees = 32.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wildfire|Wind")
	bool bIsGustActive = false;

	// ----------------- GRİD TABANLI YAYILMA & YAKIT -----------------
	/** Yayılma hücresi boyutu (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildfire|Grid", meta = (ClampMin = "150.0", ClampMax = "800.0"))
	float GridCellSizeCm = 320.0f;

	/** Grid yarı genişliği (hücre sayısı) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildfire|Grid", meta = (ClampMin = "4", ClampMax = "20"))
	int32 GridHalfExtentCells = 10;

	/** Yangının oturabileceği zemin aktörlerinin etiketi (ağaç, çadır, araç tepesi zemin sayılmaz) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildfire|Grid")
	FName GroundActorTag = FName(TEXT("YanginZemini"));

	/** Bu aktörün yüksekliğinden en fazla bu kadar yukarıda yangın çıkabilir (cm) — hortum yetişsin diye */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildfire|Grid", meta = (ClampMin = "50.0", ClampMax = "2000.0"))
	float MaxFireHeightCm = 350.0f;

	/** Yangın, haritadaki ilk yangınların çevresinden en fazla bu kadar uzağa yayılır (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildfire|Spread", meta = (ClampMin = "100.0"))
	float FireAreaMarginCm = 520.0f;

	/** Rüzgâr yönünde yayılma hız çarpanı */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildfire|Spread", meta = (ClampMin = "1.0", ClampMax = "8.0"))
	float DownwindSpreadMultiplier = 4.6f;

	/** Rüzgâra ters yönde yayılma hız çarpanı */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildfire|Spread", meta = (ClampMin = "0.05", ClampMax = "1.0"))
	float UpwindSpreadMultiplier = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildfire|Spread", meta = (ClampMin = "4.0", ClampMax = "60.0"))
	float WindSpreadInterval = 16.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildfire|Spread", meta = (ClampMin = "1", ClampMax = "40"))
	int32 MaxExtraWildfires = 12;

	/** Oyuncu olay yerine varmadan önce çıkabilecek en fazla ek yangın sayısı */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildfire|Spread", meta = (ClampMin = "0", ClampMax = "40"))
	int32 MaxWildfiresBeforeArrival = 2;

	/** İki yeni yangın arasında geçmesi gereken en kısa süre (sn) — yangınlar bir anda çoğalmasın */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildfire|Spread", meta = (ClampMin = "0.0", ClampMax = "60.0"))
	float MinSecondsBetweenNewFires = 15.0f;

	/** Oyuncu olay yerine bu kadar yaklaşınca (m) asıl yayılma başlar */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildfire|Spread", meta = (ClampMin = "5.0", ClampMax = "100.0"))
	float SpreadUnlockDistanceMeters = 30.0f;

	/** Uzaktaki yangınların basitleştirilmiş simülasyona geçme mesafesi (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildfire|Performance", meta = (ClampMin = "1500.0", ClampMax = "12000.0"))
	float SimplifiedFarDistanceCm = 4200.0f;

	// ----------------- KIVILCIM / KOR (EMBER) ATLAMASI -----------------
	/** Havada kıvılcım/kor fırlatma aralığı (sn) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildfire|Embers", meta = (ClampMin = "2.0", ClampMax = "45.0"))
	float EmberLaunchInterval = 4.5f;

	/** Korun yere indiğinde kuru alanda yeni yangın başlatma olasılığı (0-1) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildfire|Embers", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float EmberIgnitionChance = 0.30f;

	// ----------------- DUMAN & GÖRÜŞ ETKİSİ -----------------
	/** Oyuncu rüzgâr altı yoğun duman içindeyken hesaplanan görüş düşüşü (0-1) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wildfire|Smoke")
	float DownwindSmokeVisibilityPenalty = 0.0f;

	// ----------------- YANGIN HATTI & SU KAYNAĞI -----------------
	/** Dere / Hidrant su ikmal noktası konumu */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildfire|WaterSource")
	FVector WaterSourceLocation = FVector(-650.0f, -850.0f, 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildfire|WaterSource", meta = (ClampMin = "150.0", ClampMax = "1000.0"))
	float WaterRefillRadius = 420.0f;

	/** Islatılan yangın hattı hücresi sayısı (görev ve HUD geri bildirimi için) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wildfire|Firebreak")
	int32 WettedFirebreakCellCount = 0;

	/** Helikopter su atma desteği aktif mi? */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildfire|Helicopter")
	bool bEnableHelicopterSupport = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildfire|Helicopter", meta = (ClampMin = "20.0", ClampMax = "120.0"))
	float HelicopterDropInterval = 45.0f;

	/** Arazi eğimi (topografya) yokuş yukarı yayılma çarpanı (Gerçek orman yangını fiziği) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildfire|Spread", meta = (ClampMin = "1.0", ClampMax = "3.5"))
	float UphillSlopeMaxMultiplier = 2.4f;

	/** 3D Uçan Yangın Söndürme Helikopteri Bileşenleri */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wildfire|Helicopter")
	class USceneComponent* HeliRoot = nullptr;

	/** Gerçekçi helikopter (AW101, rotor animasyonlu). Paket yoksa aşağıdaki basit parçalar kullanılır. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wildfire|Helicopter")
	class USkeletalMeshComponent* HeliRealMesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wildfire|Helicopter")
	UStaticMeshComponent* HeliFuselage = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wildfire|Helicopter")
	UStaticMeshComponent* HeliTailBoom = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wildfire|Helicopter")
	UStaticMeshComponent* HeliMainRotor = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wildfire|Helicopter")
	UStaticMeshComponent* HeliBambiBucket = nullptr;

	// ----------------- API FONKSİYONLARI -----------------
	/** Hortumla belirli bir dünya konumunu ıslat -> Yangın hattı (firebreak) oluşturur */
	UFUNCTION(BlueprintCallable, Category = "Wildfire|Firebreak")
	void WetGroundAtLocation(const FVector& WorldLocation, float WetAmount = 0.45f, float RadiusCm = 280.0f);

	/** Verilen dünya konumundaki nem/ıslaklık oranını döndür (0-1) */
	UFUNCTION(BlueprintPure, Category = "Wildfire|Firebreak")
	float GetGroundMoistureAtLocation(const FVector& WorldLocation) const;

	/** Verilen dünya konumunda yeni bir orman yangını odağı başlat (ör. yanan hayvan veya kor) */
	UFUNCTION(BlueprintCallable, Category = "Wildfire|Spread")
	/** Nokta oyuncunun ulaşabildiği yangın alanında mı? Kayalığın arkasını ve içini eler */
	bool IsInsideFireArea(const FVector& WorldLocation) const;

	FBox2D FireArea = FBox2D(ForceInit);

	AFireActor* IgniteWildfireSpot(const FVector& WorldLocation, float InitialIntensity = 52.0f);

	/** Rüzgâr yönünün pusula adını döndür (K, KD, D, GD, G, GB, B, KB) */
	UFUNCTION(BlueprintPure, Category = "Wildfire|Wind")
	FString GetWindCompassLabel() const;

private:
	FVector BaseWindDirection = FVector(1.0f, 0.30f, 0.0f);
	float WindTime = 0.0f;
	float GustCooldown = 8.0f;
	float GustActiveRemaining = 0.0f;
	float SpreadTimer = 7.0f;
	float GridSimTimer = 0.0f;
	float EmberTimer = 4.0f;
	float HeliTimer = 32.0f;
	int32 SpawnedWildfireCount = 0;
	bool bFullSpreadUnlocked = false;
	double LastWildfireSpawnTime = -1000.0;
	bool bTriggeredArrivalAnimalIgnition = false;

	// 3D Helikopter uçuş geçiş durumu
	bool bHeliPassActive = false;
	TWeakObjectPtr<class UAudioComponent> HeliAudio;
	bool bHeliDroppedWater = false;
	float HeliPassAlpha = 0.0f;
	FVector HeliStartLoc = FVector::ZeroVector;
	FVector HeliEndLoc = FVector::ZeroVector;
	FVector HeliDropTarget = FVector::ZeroVector;

	void BuildHelicopterVisuals();
	void UpdateHelicopterFlight(float DeltaTime);
	void ExecuteHelicopterWaterRelease();

	TMap<FIntPoint, FWildfireGridCell> FireGrid;
	TArray<FAirborneEmber> ActiveEmbers;

	FIntPoint WorldToGridCoord(const FVector& WorldPos) const;
	/** Verilen XY noktasındaki gerçek zemini bulur (ağaç tepelerini atlar). Hortum yetişemeyecek kadar yüksekse false döner */
	bool FindReachableGround(const FVector& WorldLocation, FVector& OutGround) const;
	void InitializeFireGrid();
	void UpdateDynamicWind(float DeltaTime);
	void UpdateFireGridSimulation(float DeltaTime);
	void UpdateEmbers(float DeltaTime);
	void UpdateDownwindSmokeDrift(float DeltaTime);
	void TryWindDrivenSpread();

	/** Şu an geçerli ek yangın sınırı: varıştan önce düşük, sonra tam */
	int32 GetCurrentWildfireLimit() const;
	void TriggerHelicopterWaterDrop();
	void CheckWaterSourceRefill(float DeltaTime);
};
