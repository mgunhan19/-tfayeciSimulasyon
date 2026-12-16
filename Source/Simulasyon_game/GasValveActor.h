// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GasValveActor.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class USphereComponent;
class AFirefighterCharacter;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGasCutSignature, AGasValveActor*, ValveActor);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGasExplosionSignature, AGasValveActor*, ValveActor);

/**
 * Mutfaktaki Ana Doğalgaz Kesme Vanası
 * İtfaiyeci patlama ve alev beslenmesi riskini önlemek için ana gaz vanasını kapatır.
 */
UCLASS()
class SIMULASYON_GAME_API AGasValveActor : public AActor
{
	GENERATED_BODY()

public:
	AGasValveActor();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* PipeMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* ValveHandle;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UPointLightComponent* StatusLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USphereComponent* InteractionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GasValve|Status")
	bool bIsGasCut = false;

	/** Gaz kaçağı patlama tehlikesi etkin mi? */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GasValve|Hazard")
	bool bEnableExplosionRisk = true;

	/** Yakında aktif yangın varken patlamaya kadar geçen süre (sn) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GasValve|Hazard", meta = (ClampMin = "15.0", ClampMax = "300.0"))
	float ExplosionCountdownSeconds = 90.0f;

	/** Gazın ateşle temas edip birikme yarıçapı (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GasValve|Hazard", meta = (ClampMin = "150.0", ClampMax = "1500.0"))
	float FireDetectionRadius = 600.0f;

	/** Mevcut gaz birikme yüzdesi (0 - 100) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GasValve|Hazard")
	float GasLeakPercent = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GasValve|Hazard")
	bool bHasExploded = false;

	UPROPERTY(BlueprintAssignable, Category = "GasValve|Events")
	FOnGasCutSignature OnGasCut;

	UPROPERTY(BlueprintAssignable, Category = "GasValve|Events")
	FOnGasExplosionSignature OnGasExplosion;

	UFUNCTION(BlueprintCallable, Category = "GasValve|Action")
	void ShutOffGas(AFirefighterCharacter* Interactor = nullptr);

	UFUNCTION(BlueprintCallable, Category = "GasValve|Hazard")
	void TriggerGasExplosion();

	void Interact(AFirefighterCharacter* Firefighter);

private:
	void UpdateVisuals();
};
