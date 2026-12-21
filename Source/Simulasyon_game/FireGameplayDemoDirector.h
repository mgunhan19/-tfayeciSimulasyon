// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FrameGrabber.h"
#include <cstdio>
#include "FireGameplayDemoDirector.generated.h"

class AFirefighterCharacter;
class AFireTruckVehicle;
class AFireStationPole;
class AFireMissionManager;
class AFireActor;
class ACivilianVictim;
class AElectricPanelActor;
class AGasValveActor;
class AEmergencyMedKitActor;
class AEvacuationZone;
class AFireGearLockerActor;
class ABreachDoorActor;

/**
 * Otomatik Tam Görev Oynanış Yönetmeni (Sadece -AutoGameplayDemo parametresiyle aktif olur).
 * YouTube oynanış videosu kaydı için gerçek oyun mekaniklerini baştan sona pürüzsüzce oynar.
 */
UCLASS()
class SIMULASYON_GAME_API AFireGameplayDemoDirector : public AActor
{
	GENERATED_BODY()

public:
	AFireGameplayDemoDirector();
	virtual ~AFireGameplayDemoDirector() override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	virtual void Tick(float DeltaTime) override;

private:
	enum class EDemoPhase : uint8
	{
		WaitForAlarm,
		EquipGearAtLocker,
		RunToPole,
		SlidingDownPole,
		RunToTruck,
		DriveTruckToApartment,
		BrakeAndExitTruck,
		ApproachFrontDoor,
		BreachFrontDoor,
		CutElectricPanel,
		ExtinguishHallwayFire,
		ThermalShowcase,
		ExtinguishLivingRoomFire,
		PickUpLivingRoomVictim,
		EvacuateLivingRoomVictim,
		MoveToKitchen,
		CutGasValve,
		ExtinguishKitchenFire,
		MoveToBedroom,
		ExtinguishBedroomFire,
		ExtinguishAnyRemainingFires,
		PickUpBedroomVictim,
		EvacuateBedroomVictim,
		MoveToMedKit,
		DeliverMedKit,
		VictoryHold,
		Finished
	};

	EDemoPhase CurrentPhase = EDemoPhase::WaitForAlarm;
	float PhaseTimer = 0.0f;
	float TotalDemoTime = 0.0f;
	float StuckTimer = 0.0f;
	FVector LastProgressPos = FVector::ZeroVector;
	bool bDidHoodCamToggle = false;
	bool bDidHoodCamRestore = false;
	bool bDidRadioReport = false;
	bool bDidThermalToggleOn = false;

	TArray<FVector> CurrentPath;
	int32 PathIndex = 0;

	UPROPERTY()
	AFirefighterCharacter* Firefighter = nullptr;

	UPROPERTY()
	AFireTruckVehicle* FireTruck = nullptr;

	UPROPERTY()
	AFireStationPole* StationPole = nullptr;

	UPROPERTY()
	AFireMissionManager* MissionManager = nullptr;

	UPROPERTY()
	AElectricPanelActor* ElectricPanel = nullptr;

	UPROPERTY()
	AGasValveActor* GasValve = nullptr;

	UPROPERTY()
	AEmergencyMedKitActor* MedKit = nullptr;

	UPROPERTY()
	AEvacuationZone* EvacZone = nullptr;

	UPROPERTY()
	AFireActor* ActiveFireTarget = nullptr;

	UPROPERTY()
	ACivilianVictim* LivingRoomVictim = nullptr;

	UPROPERTY()
	ACivilianVictim* BedroomVictim = nullptr;

	UPROPERTY()
	AFireGearLockerActor* GearLocker = nullptr;

	UPROPERTY()
	ABreachDoorActor* FrontBreachDoor = nullptr;

	bool bStartedDressing = false;
	int32 DoorAxeHitsDone = 0;

	void CacheWorldActors();
	void SetPhase(EDemoPhase NewPhase, const FString& LogLabel);
	void SetPath(const TArray<FVector>& Points);
	bool FollowCurrentPath(float DeltaTime, float AcceptanceRadius = 85.0f, float CameraPitch = -6.0f);
	bool MoveTowardsPoint(const FVector& Target, float DeltaTime, float AcceptanceRadius = 85.0f, float CameraPitch = -6.0f);
	void SmoothLookAt(const FVector& TargetLocation, float DeltaTime, float InterpSpeed = 4.5f, float PitchOffset = -5.0f);
	AFireActor* FindFireByKeyword(const FString& Keyword) const;
	AFireActor* FindAnyActiveFire() const;
	ACivilianVictim* FindVictimByRegion(bool bBedroom) const;
	FVector GetEvacLocation() const;
	bool HandleExtinguishTarget(AFireActor* Fire, float DeltaTime, float DesiredDist = 310.0f);

	// ----------------- MOTOR İÇİ 1080P VİDEO + 48KHZ SES KAYDI -----------------
	TUniquePtr<FFrameGrabber> FrameGrabber;
	FILE* FFmpegPipe = nullptr;
	bool bCaptureStarted = false;
	bool bCaptureFinalized = false;
	int32 CapturedFrameCount = 0;
	double CaptureStartWallTime = 0.0;
	double LastCaptureWallTime = 0.0;
	FIntPoint CaptureSize = FIntPoint(1920, 1080);
	TArray<TPair<float, FString>> RecordedChapters;

	void StartInEngineCapture();
	void PumpInEngineCapture();
	void StopInEngineCapture();
};
