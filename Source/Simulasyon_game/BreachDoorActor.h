// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BreachDoorActor.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class UBoxComponent;
class UPointLightComponent;
class UNiagaraComponent;
class AFirefighterCharacter;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDoorBreachedSignature, ABreachDoorActor*, BreachedDoor);

/**
 * Gerçekçi Kilitli / Sıkışmış Apartman Giriş Kapısı
 * - Başlangıçta kapalı ve kilitlidir; itfaiyeci içeri doğrudan yürüyemez.
 * - İlk [E] denemesinde kapı kolu zorlanır ancak açılmaz (ısıdan genleşmiş / kilitli).
 * - [T] ile kapı ısı / Backdraft testi yapılabilir (+75 Puan Taktik Bonus).
 * - [E] tuşuna basılı tutarak omuz/levye ile zorlayarak VEYA [2] İtfaiye Baltası darbeleriyle kırılıp açılır.
 */
UCLASS()
class SIMULASYON_GAME_API ABreachDoorActor : public AActor
{
	GENERATED_BODY()

public:
	ABreachDoorActor();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door|Components")
	USceneComponent* SceneRoot = nullptr;

	/** Menteşe ekseni (kapı açılırken bu pivot etrafında yumuşakça döner) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door|Components")
	USceneComponent* DoorHingePivot = nullptr;

	/** Görsel kapı kanadı mesh'i */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door|Components")
	UStaticMeshComponent* DoorLeafMesh = nullptr;

	/** Kapalıyken geçişi kesin olarak engelleyen fiziksel çarpışma kutusu */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door|Components")
	UBoxComponent* BlockingCollider = nullptr;

	/** Kapı eşiği sıcak / uyarı ışığı (kırılana kadar hafif nabız atar) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door|Components")
	UPointLightComponent* DoorAlertLight = nullptr;

	/** Zorlama / balta darbesi kıvılcım ve toz efekti */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door|Components")
	UNiagaraComponent* BreachSparksNiagara = nullptr;

	// ----------------- DURUM & AYARLAR -----------------
	/** Kapı kırılıp tamamen açıldı mı? */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door|State")
	bool bIsBreached = false;

	/** Oyuncu kapıyı en az bir kez açmayı deneyip kilitli olduğunu fark etti mi? */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door|State")
	bool bTriedOpeningOnce = false;

	/** Oyuncu kapıya [T] ısı testi uyguladı mı? */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door|State")
	bool bHeatCheckPerformed = false;

	/** Zorlama / kırma ilerlemesi (%0 - %100) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door|State")
	float BreachProgressPercent = 0.0f;

	/** Şu an oyuncu [E] basılı tutarak kapıyı zorluyor mu? */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door|State")
	bool bIsPlayerForcing = false;

	/** [E] basılı tutarak kapıyı kırmak için gereken tekme sayısı */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Config", meta = (ClampMin = "1", ClampMax = "8"))
	int32 KicksToBreach = 3;

	/** Kapı etkileşim yarıçapı (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Config", meta = (ClampMin = "120.0", ClampMax = "400.0"))
	float InteractionRadiusCm = 240.0f;

	/** Kapı açıldığında menteşenin döneceği hedef açı (derece) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Config")
	float OpenSwingYawOffset = 95.0f;

	/** Oyuncu kapıya yakın mı? (HUD ipucu ve ilerleme çubuğu için) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door|State")
	bool bIsPlayerNearby = false;

	UPROPERTY(BlueprintAssignable, Category = "Door|Events")
	FOnDoorBreachedSignature OnDoorBreached;

	/** Mevcut bir statik kapı mesh/transform bilgisine tam uyacak şekilde başlat */
	void ConfigureFromExistingDoor(UStaticMesh* ExistingMesh, const FVector& LeafScale, bool bUseFallbackBox = false);

	/** İlk [E] basışında kapı kolunu dene / sıkıştığını bildir */
	UFUNCTION(BlueprintCallable, Category = "Door|Actions")
	void TryOpenOrRattle(AFirefighterCharacter* Firefighter);

	/** İtfaiye baltası darbesi uygula (3 darbede kapıyı kırar) */
	UFUNCTION(BlueprintCallable, Category = "Door|Actions")
	void ApplyAxeHit(const FVector& ImpactPoint);

	/** [T] Kapı ısı testi yapıldığını kaydet (+75 Taktik Bonus) */
	UFUNCTION(BlueprintCallable, Category = "Door|Actions")
	void MarkHeatChecked();

	/** Kapı merkezinin dünya koordinatını döndür (yönlendirme oku / ışık için) */
	UFUNCTION(BlueprintPure, Category = "Door|State")
	FVector GetDoorCenterWorldLocation() const;

private:
	void CompleteBreach(bool bByAxe);
	void TriggerStrainImpact(const FVector& ImpactPos, float Pitch);

	float CurrentSwingYaw = 0.0f;
	float ShakeTimer = 0.0f;
	/** Tekmenin kapıya değmesine kalan süre (sn) */
	float KickImpactTimer = 0.0f;
	/** Kapının kırılırken savrulma hızı */
	float SwingInterpSpeed = 4.8f;
	bool bUsingCustomLeafMesh = false;
};
