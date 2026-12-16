// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "FireTruckVehicle.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class USpringArmComponent;
class UCameraComponent;
class USpotLightComponent;
class UPointLightComponent;
class USphereComponent;
class UAudioComponent;
class AFirefighterCharacter;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnVehicleDriverChangedSignature, AFirefighterCharacter*, Driver);

/**
 * Gerçekçi İtfaiye Aracı (Pumper Fire Engine)
 * İtfaiye merkezinden olay yerine sürüş, sirenler, tepe flaşörleri ve yangın hortumu bağlantısını yönetir.
 */
UCLASS()
class SIMULASYON_GAME_API AFireTruckVehicle : public APawn
{
	GENERATED_BODY()

public:
	AFireTruckVehicle();

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

public:
	virtual void Tick(float DeltaTime) override;

	// ----------------- BİLEŞENLER -----------------
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UBoxComponent* BoxCollision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* TruckMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USpringArmComponent* CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UCameraComponent* FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UCameraComponent* HoodCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Vehicle|Camera")
	bool bIsHoodCamActive = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USpotLightComponent* HeadlightLeft;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USpotLightComponent* HeadlightRight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UPointLightComponent* SirenLightRed;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UPointLightComponent* SirenLightBlue;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UAudioComponent* SirenAudio;

	/** Dizel itfaiye aracı motor sesi (Hıza göre devir/pitch değişir) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UAudioComponent* EngineAudio;

	/** Araç su tankı kapasitesi (Litre) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Pump", meta = (ClampMin = "200.0", ClampMax = "10000.0"))
	float MaxWaterTankLiters = 2000.0f;

	/** Mevcut araç su tankı seviyesi (Litre) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Pump", meta = (ClampMin = "0.0", ClampMax = "10000.0"))
	float CurrentWaterTankLiters = 2000.0f;

	/** Araç AFFF köpük tankı kapasitesi (Litre) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Pump", meta = (ClampMin = "50.0", ClampMax = "3000.0"))
	float MaxFoamTankLiters = 450.0f;

	/** Mevcut araç köpük tankı seviyesi (Litre) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Pump", meta = (ClampMin = "0.0", ClampMax = "3000.0"))
	float CurrentFoamTankLiters = 450.0f;

	/** Araç su pompası basıncı (Bar) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Pump", meta = (ClampMin = "4.0", ClampMax = "20.0"))
	float PumpPressureBar = 12.0f;

	UFUNCTION(BlueprintPure, Category = "Vehicle|Pump")
	float GetWaterTankRatio() const { return (MaxWaterTankLiters > 0.0f) ? FMath::Clamp(CurrentWaterTankLiters / MaxWaterTankLiters, 0.0f, 1.0f) : 0.0f; }

	UFUNCTION(BlueprintPure, Category = "Vehicle|Pump")
	float GetFoamTankRatio() const { return (MaxFoamTankLiters > 0.0f) ? FMath::Clamp(CurrentFoamTankLiters / MaxFoamTankLiters, 0.0f, 1.0f) : 0.0f; }

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USphereComponent* DriverDoorZone;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USphereComponent* HoseReelZone;

	// ----------------- SÜRÜŞ & HAREKET -----------------
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Vehicle|Movement")
	float CurrentSpeed = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Movement")
	float MaxForwardSpeed = 1250.0f; // ~45 km/h (gerçekçi itfaiye aracı sürüş hissiyatı)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Movement")
	float MaxReverseSpeed = -600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Movement")
	float AccelerationRate = 1400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Movement")
	float DecelerationRate = 900.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Movement")
	float TurnRate = 45.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Vehicle|Status")
	bool bIsDriven = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Vehicle|Status")
	float EntryExitCooldown = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Vehicle|Status")
	bool bSirensActive = true;

	/** Otomatik oynanış kaydı için otopilot sürüş kontrolü (normal oyunda her zaman false) */
	bool bAutoPilotDriving = false;
	float AutoThrottle = 0.0f;
	float AutoSteering = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Vehicle|Status")
	AFirefighterCharacter* CurrentDriver = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Vehicle|Model")
	AActor* AttachedUserTruck = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Proximity")
	FVector TargetHouseLocation = FVector(200.0f, 0.0f, 0.0f);

	UPROPERTY(BlueprintAssignable, Category = "Vehicle|Events")
	FOnVehicleDriverChangedSignature OnDriverEntered;

	UPROPERTY(BlueprintAssignable, Category = "Vehicle|Events")
	FOnVehicleDriverChangedSignature OnDriverExited;

	// ----------------- FONKSİYONLAR -----------------
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Actions")
	void EnterVehicle(AFirefighterCharacter* Driver);

	UFUNCTION(BlueprintCallable, Category = "Vehicle|Actions")
	void ExitVehicle();

	UFUNCTION(BlueprintCallable, Category = "Vehicle|Actions")
	void ToggleSirens();

	UFUNCTION(BlueprintCallable, Category = "Vehicle|Camera")
	void ToggleCameraView();

	UFUNCTION(BlueprintCallable, Category = "Vehicle|Actions")
	void DeployHose(AFirefighterCharacter* Firefighter);

	UFUNCTION(BlueprintCallable, Category = "Vehicle|Audio")
	void UpdateProximitySounds(float ProximityFactor);

	/** Gercekci_itfaye aracının tüm 22 materyal slotunu gerçekçi PBR renk/parlaklık/emissive ile düzelt */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Visuals")
	void ApplyRealisticTruckMaterials();

	UFUNCTION(BlueprintPure, Category = "Vehicle|Stats")
	float GetSpeedKmH() const { return FMath::Abs(CurrentSpeed) * 0.036f; }

private:
	float ThrottleInput = 0.0f;
	float SteeringInput = 0.0f;
	float SirenFlashTimer = 0.0f;
	float CalculatedBoxZ = 120.0f;

	void MoveForwardInput(float Value);
	void MoveRightInput(float Value);
};
