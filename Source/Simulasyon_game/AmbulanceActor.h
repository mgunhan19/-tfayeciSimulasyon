// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AmbulanceActor.generated.h"

class UStaticMeshComponent;
class UBoxComponent;
class UPointLightComponent;

/**
 * Olay yerinde bekleyen 112 ambulansı ve arkasındaki tekerlekli sedyeler.
 * Kazazede sedyenin açık yanına yürür, kenarına oturup sırtüstü uzanır (CivilianVictim).
 * Aktörün merkezi aracın altındaki zemin noktasıdır; aracın burnu +X yönündedir.
 */
UCLASS()
class SIMULASYON_GAME_API AAmbulanceActor : public AActor
{
	GENERATED_BODY()

public:
	AAmbulanceActor();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ambulance|Components")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ambulance|Components")
	TObjectPtr<UBoxComponent> BodyCollision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ambulance|Components")
	TObjectPtr<UPointLightComponent> BeaconLeft;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ambulance|Components")
	TObjectPtr<UPointLightComponent> BeaconRight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ambulance|Components")
	TArray<TObjectPtr<UStaticMeshComponent>> StretcherMeshes;

	/** Sedye sayısı (senaryodaki kazazede sayısı kadar) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambulance|Config", meta = (ClampMin = "0", ClampMax = "2"))
	int32 NumStretchers = 1;

	/** Tepe lambaları yanıp sönsün mü? */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambulance|Config")
	bool bBeaconsOn = true;

	/** Boş bir sedyeyi ayırır. Kazazedenin duracağı zemin noktasını ve bakacağı yönü verir */
	bool ReserveStretcher(FVector& OutStandGround, float& OutStandYaw);

	/** Sedyenin yatak yüzeyi zeminden bu kadar yüksektir (cm) */
	static constexpr float StretcherTopHeight = 52.0f;

private:
	int32 ReservedStretchers = 0;
	float BeaconPhase = 0.0f;
};
