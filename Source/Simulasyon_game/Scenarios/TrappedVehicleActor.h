// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TrappedVehicleActor.generated.h"

class UStaticMeshComponent;

/**
 * Senaryo D (Trafik Kazası & Araç Yangını):
 * Kaza yapmış sıkışık araç. Oyuncu hidrolik kesici / [E] ile sıkışmış kapıyı kesip
 * içerideki yaralı sürücüyü kurtarır.
 */
UCLASS()
class SIMULASYON_GAME_API ATrappedVehicleActor : public AActor
{
	GENERATED_BODY()

public:
	ATrappedVehicleActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Accident|Components")
	TObjectPtr<UStaticMeshComponent> CarBodyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Accident|Components")
	TObjectPtr<UStaticMeshComponent> JammedDoorMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Accident|Config", meta = (ClampMin = "1.0", ClampMax = "10.0"))
	float CutDurationSeconds = 3.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Accident|State")
	float CutProgress = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Accident|State")
	bool bDoorCutOpen = false;

	virtual void Tick(float DeltaTime) override;
};
