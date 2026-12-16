// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TelescopicLadderActor.generated.h"

class UStaticMeshComponent;
class AFirefighterCharacter;
class ARescueCatActor;

UENUM(BlueprintType)
enum class ELadderState : uint8
{
	MountedOnTruck,
	CarriedByPlayer,
	PlacedReady,
	Climbing
};

/**
 * Senaryo B (Ağaçtaki Kediyi Kurtarma — AŞAMA 4):
 * - İtfaiye aracının tavan rafında taşınır (MountedOnTruck)
 * - [K] ile araçtan indirip elde taşınır + canlı hayalet önizleme (Ghost Preview) + stabilite kontrolü (CarriedByPlayer)
 * - [K] ile ağaca sabitlenir (PlacedReady), yanlış konumda kırmızı uyarı gösterir ve tırmanmaya izin vermez
 * - [F] ile tırmanma başlar, [W/S] yukarı/aşağı hareket, [E] kediyi kucağa alma
 */
UCLASS()
class SIMULASYON_GAME_API ATelescopicLadderActor : public AActor
{
	GENERATED_BODY()

public:
	ATelescopicLadderActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ladder|Components")
	TObjectPtr<USceneComponent> LadderPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ladder|Components")
	TObjectPtr<UStaticMeshComponent> BaseRailLeft;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ladder|Components")
	TObjectPtr<UStaticMeshComponent> BaseRailRight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ladder|Components")
	TObjectPtr<UStaticMeshComponent> ExtensionSection;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ladder|Config", meta = (ClampMin = "20.0", ClampMax = "78.0"))
	float LadderPitchDegrees = 48.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ladder|Config", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ExtensionAlpha = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ladder|Config")
	float MinLengthCm = 240.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ladder|Config")
	float MaxLengthCm = 1100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ladder|Config")
	FVector TargetBranchLocation = FVector(190.0f, 0.0f, 458.0f);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ladder|State")
	ELadderState LadderState = ELadderState::MountedOnTruck;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ladder|State")
	bool bPlacementStable = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ladder|State")
	float ClimbAlpha = 0.0f;

	UFUNCTION(BlueprintPure, Category = "Ladder|State")
	FVector GetLadderTipWorldLocation() const;

	virtual void Tick(float DeltaTime) override;

private:
	UPROPERTY()
	TObjectPtr<AFirefighterCharacter> ActivePlayer = nullptr;

	void UpdateLadderGeometry();
	void StartClimbing(AFirefighterCharacter* Player);
	void StopClimbing();
};
