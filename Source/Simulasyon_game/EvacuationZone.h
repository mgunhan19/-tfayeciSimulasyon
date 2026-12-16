// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EvacuationZone.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UAudioComponent;
class ACivilianVictim;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEvacuationCompletedSignature, ACivilianVictim*, RescuedVictim);

/**
 * Güvenli Ambulans ve Kazazede Tahliye Bölgesi
 */
UCLASS()
class SIMULASYON_GAME_API AEvacuationZone : public AActor
{
	GENERATED_BODY()

public:
	AEvacuationZone();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Evacuation|Components")
	USphereComponent* ZoneSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Evacuation|Components")
	UStaticMeshComponent* MarkerMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Evacuation|Components")
	UPointLightComponent* BeaconLight;

	/** 3D Ambulans acil durum siren sesi */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Evacuation|Components")
	UAudioComponent* AmbulanceSirenAudio;

	/** Ambulans siren sesini etkinleştir */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Evacuation|Audio")
	bool bEnableAmbulanceSiren = true;

	/** Teslim edilen kazazedelerin hastane sonuç raporları */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Evacuation|Medical")
	TArray<FString> HospitalOutcomeReports;

	/** Kazazedenin teslim anındaki sağlık durumuna göre hastane sonucunu değerlendir */
	UFUNCTION(BlueprintCallable, Category = "Evacuation|Medical")
	FString EvaluateHospitalOutcome(ACivilianVictim* Victim);

	UPROPERTY(BlueprintAssignable, Category = "Evacuation|Events")
	FOnEvacuationCompletedSignature OnEvacuationCompleted;

	UFUNCTION()
	void OnZoneBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

private:
	float PulseTimer = 0.0f;
};
