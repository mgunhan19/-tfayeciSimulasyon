// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EmergencyMedKitActor.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class USphereComponent;
class AFirefighterCharacter;

UENUM(BlueprintType)
enum class EMedKitState : uint8
{
	OnGround  UMETA(DisplayName = "Evde Alınmayı Bekliyor"),
	Carried   UMETA(DisplayName = "İtfaiyeci Tarafından Taşınıyor"),
	Delivered UMETA(DisplayName = "Ambulansa Teslim Edildi")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMedKitDeliveredSignature, AEmergencyMedKitActor*, MedKitActor);

/**
 * Ev İçindeki Acil Durum İlk Yardım / Medikal Çantası
 * İtfaiyeci bu çantayı alarak dışarıdaki acil sağlık / ambulans ekibine teslim eder.
 */
UCLASS()
class SIMULASYON_GAME_API AEmergencyMedKitActor : public AActor
{
	GENERATED_BODY()

public:
	AEmergencyMedKitActor();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* KitBody;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UPointLightComponent* BeaconLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USphereComponent* InteractionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MedKit|Status")
	EMedKitState KitState = EMedKitState::OnGround;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MedKit|Status")
	AFirefighterCharacter* CarryingFirefighter = nullptr;

	UPROPERTY(BlueprintAssignable, Category = "MedKit|Events")
	FOnMedKitDeliveredSignature OnMedKitDelivered;

	UFUNCTION(BlueprintCallable, Category = "MedKit|Action")
	void Pickup(AFirefighterCharacter* Firefighter);

	UFUNCTION(BlueprintCallable, Category = "MedKit|Action")
	void Drop();

	UFUNCTION(BlueprintCallable, Category = "MedKit|Action")
	void CompleteDelivery(const FVector& DeliveryLocation);

	void Interact(AFirefighterCharacter* Firefighter);

private:
	float BeaconPulse = 0.0f;
};
