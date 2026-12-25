// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TelescopicLadderActor.generated.h"

class UStaticMeshComponent;
class UMaterialInstanceDynamic;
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
 * İki kademeli alüminyum itfaiye merdiveni (her kademe 4 m, basamaklar 30 cm'de bir):
 * - İtfaiye aracının tavanında durur (MountedOnTruck)
 * - [K] ile indirilir, sağ omuzda taşınır; kurulacağı yer renkli önizlemeyle gösterilir (CarriedByPlayer)
 * - [K] ile kurulur: dikilir, üst kademe uzar ve hedefe 70 derece açıyla yaslanır (PlacedReady)
 * - [F] ile çıkılır, [W/S] basamak basamak yukarı / aşağı, [F] aşağı kadar iner (Climbing)
 */
UCLASS()
class SIMULASYON_GAME_API ATelescopicLadderActor : public AActor
{
	GENERATED_BODY()

public:
	ATelescopicLadderActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ladder|Components")
	TObjectPtr<USceneComponent> LadderPivot;

	/** Alt kademe: lastik ayaklar, makara ve ip */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ladder|Components")
	TObjectPtr<UStaticMeshComponent> BaseSection;

	/** Üst kademe: alt kademenin üzerinde kayar */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ladder|Components")
	TObjectPtr<UStaticMeshComponent> FlySection;

	/** Yaslanacağı nokta. Haritada kedi varsa kullanılmaz: merdiven kedinin yanına kurulur */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ladder|Config")
	FVector TargetBranchLocation = FVector(190.0f, 0.0f, 458.0f);

	/** Merdivenin baktığı yatay yön. Sıfırsa oyuncunun geldiği yönden kurulur */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ladder|Config")
	FVector LeanDirection = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ladder|State")
	ELadderState LadderState = ELadderState::MountedOnTruck;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ladder|State")
	bool bPlacementStable = false;

	/** Tırmanılan yolun oranı: 0 = yerde, 1 = en üst basamakta */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ladder|State")
	float ClimbAlpha = 0.0f;

	/** Merdivenin ayağının konacağı yer (elde taşınırken) */
	FVector GetPlacementSpot() const { return PlannedFoot; }

	/** Bu kişi merdivende ve kediye uzanabilecek yükseklikte mi? */
	bool IsClimberAtTop(const AFirefighterCharacter* Player) const;
	bool IsClimber(const AFirefighterCharacter* Player) const { return LadderState == ELadderState::Climbing && ActivePlayer == Player; }

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	enum class EClimbPhase : uint8 { Mount, Climb, Dismount };

	UPROPERTY()
	TObjectPtr<AFirefighterCharacter> ActivePlayer = nullptr;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> GhostBase = nullptr;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> GhostFly = nullptr;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> GhostMaterial = nullptr;

	void SetPose(const FVector& Base, const FRotator& Rotation, float Extension);
	bool PlanPlacement(const AFirefighterCharacter* Player);
	void ShowGhost(bool bShow);
	void TakeLadder(AFirefighterCharacter* Player);
	void UpdateCarry();
	void UpdateRaise(float DeltaTime);
	void StartClimbing(AFirefighterCharacter* Player);
	void UpdateClimbing(float DeltaTime, float Input);
	void FinishClimbing();
	void PlaceClimber(float S, FVector& OutLocation, FRotator& OutRotation) const;
	void FeedClimbPose(float Alpha);

	/** Kurulum planı */
	FVector PlannedFoot = FVector::ZeroVector;
	float PlannedYaw = 0.0f;
	float PlannedExtension = 0.0f;
	float PlannedClimb = 0.0f;

	/** Dikme ve uzatma hareketi: 0 = yerde yatık, 1 = kurulu */
	float RaiseTime = -1.0f;
	float ExtensionCm = 0.0f;

	EClimbPhase ClimbPhase = EClimbPhase::Mount;
	float PhaseTime = 0.0f;
	float ClimbS = 0.0f;
	float ClimbMax = 0.0f;
	int32 LastStep = 0;
	bool bDescend = false;
	float ViewSide = 1.0f;
	FVector PhaseStart = FVector::ZeroVector;
	FRotator PhaseStartRotation = FRotator::ZeroRotator;
};
