// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RescueCatActor.generated.h"

class UStaticMeshComponent;
class USkeletalMeshComponent;
class UAnimSequence;
class AFirefighterCharacter;
class USoundWave;

UENUM(BlueprintType)
enum class ECatRescueState : uint8
{
	ScaredOnBranch,
	CalmedReady,
	CarriedByFirefighter,
	DeliveredToOwner
};

/**
 * Senaryo B: Ağaç dalında mahsur kalan gerçekçi 3D kedi aktörü.
 * Poly Haven CC0 3D kedi modeli (turuncu tekir) + kulak/kuyruk yedeği,
 * miyavlama sesi (Cat_Meow.wav), korkma/titreme, [E] ile kucağa alma ve sahibine teslim.
 */
UCLASS()
class SIMULASYON_GAME_API ARescueCatActor : public AActor
{
	GENERATED_BODY()

public:
	ARescueCatActor();

	/** Gerçekçi, yürüme/koşma animasyonlu kedi (Fab: Cat long haired) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cat|Components")
	TObjectPtr<USkeletalMeshComponent> RealCatMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cat|Components")
	TObjectPtr<UStaticMeshComponent> CatModelMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cat|Components")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cat|Components")
	TObjectPtr<UStaticMeshComponent> HeadMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cat|Components")
	TObjectPtr<UStaticMeshComponent> EarLeftMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cat|Components")
	TObjectPtr<UStaticMeshComponent> EarRightMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cat|Components")
	TObjectPtr<UStaticMeshComponent> TailMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cat|Components")
	TObjectPtr<USceneComponent> BodyPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cat|Components")
	TObjectPtr<USceneComponent> LegPivotFL;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cat|Components")
	TObjectPtr<USceneComponent> LegPivotFR;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cat|Components")
	TObjectPtr<USceneComponent> LegPivotBL;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cat|Components")
	TObjectPtr<USceneComponent> LegPivotBR;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cat|Components")
	TObjectPtr<UStaticMeshComponent> LegMeshFL;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cat|Components")
	TObjectPtr<UStaticMeshComponent> LegMeshFR;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cat|Components")
	TObjectPtr<UStaticMeshComponent> LegMeshBL;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cat|Components")
	TObjectPtr<UStaticMeshComponent> LegMeshBR;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cat|Config")
	FVector OwnerDeliveryLocation = FVector(-220.0f, 360.0f, 40.0f);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cat|State")
	ECatRescueState CatState = ECatRescueState::ScaredOnBranch;

	virtual void OnConstruction(const FTransform& Transform) override;
	/** Dal üzerinden alınıp göğse çekilene kadar geçen hareket sürüyor mu? */
	bool IsBeingPicked() const { return CatState == ECatRescueState::CarriedByFirefighter && PickTime < PickSeconds; }

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	static constexpr float ReachSeconds = 0.75f;
	static constexpr float PickSeconds = 1.95f;
	static constexpr float DropSeconds = 2.1f;

	/** Alma ve yere bırakma hareketlerinin süresi (DropTime < 0: bırakma başlamadı) */
	float PickTime = 0.0f;
	float DropTime = -1.0f;
	float LeftArm = 0.0f;
	FVector PickedFrom = FVector::ZeroVector;
	FQuat PickedRotation = FQuat::Identity;
	FVector DropSpot = FVector::ZeroVector;
	void UpdateCarried(float DeltaTime);

	UPROPERTY()
	TObjectPtr<AFirefighterCharacter> Carrier = nullptr;

	UPROPERTY()
	TObjectPtr<USoundWave> CatMeowSound = nullptr;

	float MeowTimer = 2.0f;
	float ShiverPhase = 0.0f;
	float WalkAnimPhase = 0.0f;
	float DeliveryOrbitAngle = 0.0f;
	FVector BranchBaseLoc = FVector::ZeroVector;
	bool bBaseSaved = false;
	bool bUsingStatueMesh = false;

	/** Gerçekçi kedi modeli yüklendi mi? */
	bool bUsingRealCat = false;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> CatWalkAnim = nullptr;

	bool ApplyRealCat();

	void UpdateCatAnimation(float DeltaTime, float MoveSpeed);
};
