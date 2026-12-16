// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FireSceneBuilder.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class AFireActor;
class ACivilianVictim;
class ASmokeHazardVolume;
class AEvacuationZone;

/**
 * Yangın ve Kurtarma Simülasyonu Sahne / Ortam Oluşturucu
 * Hiyerarşik düzen, gerçekçi ölçekler ve geniş yürüme koridorları ile
 * yanan daire, mobilyalar ve dış acil müdahale alanını kurar.
 */
UCLASS()
class SIMULASYON_GAME_API AFireSceneBuilder : public AActor
{
	GENERATED_BODY()

public:
	AFireSceneBuilder();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;

	/** Sahnenin otomatik oluşturulup oluşturulmayacağı */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SceneBuilder|Config")
	bool bAutoBuildOnBeginPlay = false;

	/** Sahneyi hiyerarşik olarak inşa et */
	UFUNCTION(BlueprintCallable, Category = "SceneBuilder|Actions")
	void BuildFireRescueScene();

	// ----------------- HİYERARŞİK DÜZEN KÖKLERİ -----------------
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SceneBuilder|Hierarchy")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SceneBuilder|Hierarchy")
	USceneComponent* BuildingRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SceneBuilder|Hierarchy")
	USceneComponent* OutsideStreetRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SceneBuilder|Hierarchy")
	USceneComponent* LivingRoomRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SceneBuilder|Hierarchy")
	USceneComponent* KitchenRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SceneBuilder|Hierarchy")
	USceneComponent* BedroomRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SceneBuilder|Hierarchy")
	USceneComponent* BathroomRoot;

private:
	UStaticMeshComponent* AddWallOrFloor(USceneComponent* Parent, const FVector& Loc, const FVector& Scale, UMaterialInterface* Mat = nullptr);
	UStaticMeshComponent* AddProp(USceneComponent* Parent, const FString& MeshPath, const FVector& Loc, const FRotator& Rot = FRotator::ZeroRotator, const FVector& Scale = FVector(1.0f, 1.0f, 1.0f), bool bBlockPlayer = true);
	USceneComponent* SpawnEmergencyVehicle(USceneComponent* Parent, const FVector& Loc, const FRotator& Rot, bool bIsAmbulance);

	void BuildApartmentArchitecture();
	void FurnishLivingRoom();
	void FurnishKitchen();
	void FurnishBedroom();
	void FurnishBathroom();
	void SpawnHazardsAndVictims();
	void BuildOutsideEmergencyArea();

	float BeaconFlashTimer = 0.0f;
	TArray<UPointLightComponent*> EmergencyLights;

	UPROPERTY(Transient)
	UStaticMeshComponent* BedMeshComp = nullptr;
};
