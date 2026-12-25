// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TrainingDirector.generated.h"

class AFireMissionManager;
class AFirefighterCharacter;
class AFireActor;
class AFireTruckVehicle;
class ACivilianVictim;
class ATelescopicLadderActor;
class USkeletalMeshComponent;
class UVictimAnimInstance;

/** Eğitim adımları: oyuncu her adımı bir kez yapar, sonra sıradaki açılır */
enum class ETrainingStep : uint8
{
	WakeUp,
	Move,
	Dress,
	Pole,
	EnterTruck,
	Drive,
	ExitTruck,
	TakeHose,
	FireWater,
	FireFoam,
	DropHose,
	Panel,
	Thermal,
	Door,
	TakeVictim,
	DeliverVictim,
	TakeLadder,
	PlaceLadder,
	ClimbLadder,
	Finished
};

/**
 * Eğitmen: müdahale kıyafetli bir itfaiyeci. Sıradaki işin yanına yürür, hedefi eliyle gösterir, sonra oyuncuya döner.
 */
UCLASS()
class SIMULASYON_GAME_API ATrainingInstructor : public AActor
{
	GENERATED_BODY()

public:
	ATrainingInstructor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	/** Durulacak zemin noktası ve gösterilecek hedef. Çok uzaksa ve görünmüyorsa doğrudan orada belirir */
	void SetPost(const FVector& Ground, const FVector& PointTarget, bool bHasPointTarget);

private:
	UPROPERTY(VisibleAnywhere, Category = "Egitmen")
	TObjectPtr<USkeletalMeshComponent> Body;

	enum class EMotion : uint8 { None, Idle, Walk, Run };

	FVector Post = FVector::ZeroVector;
	FVector PointAt = FVector::ZeroVector;
	bool bHasPost = false;
	bool bHasPoint = false;
	float ArrivedTime = 0.0f;
	EMotion Motion = EMotion::None;

	void DressUp();
	void SetMotion(EMotion NewMotion);
	bool SnapToGround(FVector& InOut) const;
	UVictimAnimInstance* GetAnim() const;
};

/**
 * Eğitim modu: Lvl_Egitim haritasında adımları sırayla açar.
 * Metinleri HUD, ok ve ışık hedefini FireMissionManager buradan okur.
 */
UCLASS()
class SIMULASYON_GAME_API ATrainingDirector : public AActor
{
	GENERATED_BODY()

public:
	ATrainingDirector();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	void Initialize(AFireMissionManager* InManager);

	/** Aracın park edileceği nokta (eğitim alanının girişi) */
	static FVector GetParkLocation() { return FVector(-21200.0f, -4900.0f, 0.0f); }

	int32 GetStepNumber() const { return FMath::Min(static_cast<int32>(Step) + 1, GetStepCount()); }
	static int32 GetStepCount() { return static_cast<int32>(ETrainingStep::Finished); }
	bool IsTruckStep() const { return Step <= ETrainingStep::Drive; }
	bool IsLadderUnlocked() const { return Step >= ETrainingStep::TakeLadder; }
	bool IsFinished() const { return Step == ETrainingStep::Finished; }

	/** Yapılacak iş ve basılacak tuş */
	FString GetInstruction() const;
	/** İşin neden ve nasıl yapıldığı */
	FString GetExplanation() const;
	/** Ok ve ışık sütununun hedefi. Hedefi olmayan adımda false döner */
	bool GetTarget(FVector& OutLocation, FString& OutLabel, FLinearColor& OutColor) const;

private:
	UPROPERTY(Transient)
	TObjectPtr<AFireMissionManager> Manager = nullptr;
	UPROPERTY(Transient)
	TObjectPtr<ATrainingInstructor> Instructor = nullptr;
	UPROPERTY(Transient)
	TObjectPtr<AFireActor> FireA = nullptr;
	UPROPERTY(Transient)
	TObjectPtr<AFireActor> FireB = nullptr;
	UPROPERTY(Transient)
	TObjectPtr<AFireTruckVehicle> Truck = nullptr;
	UPROPERTY(Transient)
	TObjectPtr<ACivilianVictim> Victim = nullptr;
	UPROPERTY(Transient)
	TObjectPtr<ATelescopicLadderActor> Ladder = nullptr;

	ETrainingStep Step = ETrainingStep::WakeUp;
	float StepTime = 0.0f;
	float WalkedCm = 0.0f;
	float LookedDeg = 0.0f;
	float ThermalTime = 0.0f;
	float FinishDelay = 0.0f;
	bool bCompleted = false;
	FVector LastPlayerLocation = FVector::ZeroVector;
	FRotator LastView = FRotator::ZeroRotator;

	AFirefighterCharacter* GetFirefighter() const;
	bool IsStepDone() const;
	void EnterStep(ETrainingStep NewStep);
	FVector GetInstructorPost() const;
};
