// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FireGearLockerActor.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class AFirefighterCharacter;

/**
 * İstasyon Nöbet Odası İtfaiyeci Teçhizat Dolabı
 * - Oyuncu yataktan kalktıktan sonra borudan inmeden önce bu dolaptan [E] ile:
 *   1) Yanmaz reflektörlü itfaiye tulumunu
 *   2) SCBA oksijen tüpünü & maskesini
 *   3) Kırmızı itfaiye kaskını giyer.
 */
UCLASS()
class SIMULASYON_GAME_API AFireGearLockerActor : public AActor
{
	GENERATED_BODY()

public:
	AFireGearLockerActor();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GearLocker|Components")
	USceneComponent* SceneRoot = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GearLocker|Components")
	UStaticMeshComponent* LockerBackMesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GearLocker|Components")
	UStaticMeshComponent* LockerSideLeftMesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GearLocker|Components")
	UStaticMeshComponent* LockerSideRightMesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GearLocker|Components")
	UStaticMeshComponent* LockerShelfMesh = nullptr;

	/** Dolapta asılı duran yanmaz itfaiye ceketi & şeritleri */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GearLocker|Components")
	UStaticMeshComponent* HangingJacketMesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GearLocker|Components")
	UStaticMeshComponent* JacketStripeMesh = nullptr;

	/** Rafta duran kırmızı itfaiye kaskı */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GearLocker|Components")
	UStaticMeshComponent* RackHelmetDomeMesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GearLocker|Components")
	UStaticMeshComponent* RackHelmetBrimMesh = nullptr;

	/** Dolap içindeki SCBA sırt oksijen tüpü */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GearLocker|Components")
	UStaticMeshComponent* RackSCBATankMesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GearLocker|Components")
	UPointLightComponent* LockerLight = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GearLocker|Config")
	float InteractionRadiusCm = 240.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GearLocker|State")
	bool bGearTaken = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GearLocker|State")
	bool bIsDressing = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GearLocker|State")
	bool bIsPlayerNearby = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GearLocker|State")
	float DressingProgressPercent = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GearLocker|State")
	FString CurrentDressingStepLabel;

	/** [E] tuşuyla kıyafet, SCBA ve kask giyme sekansını başlat */
	UFUNCTION(BlueprintCallable, Category = "GearLocker|Actions")
	void StartEquippingGear(AFirefighterCharacter* Firefighter);

private:
	UPROPERTY()
	TObjectPtr<AFirefighterCharacter> DressingPlayer = nullptr;

	float DressingElapsed = 0.0f;
	float DressingDuration = 8.0f;
	int32 AppliedStage = 0;
	/** Sırayla çalınan giyinme seslerinden kaçı çalındı */
	int32 PlayedSoundCues = 0;
	bool bUsingRealHelmet = false;
};
