// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ElectricPanelActor.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class USphereComponent;
class UAudioComponent;
class AFirefighterCharacter;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnElectricCutSignature, AElectricPanelActor*, PanelActor);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnElectricalFireTriggeredSignature, AElectricPanelActor*, PanelActor);

/**
 * Giriş Holündeki Ana Elektrik Şalter Panosu
 * İtfaiyeci yangın müdahalesinde elektrik çarpması ve kıvılcım tehlikesini önlemek için ana şalteri indirir.
 */
UCLASS()
class SIMULASYON_GAME_API AElectricPanelActor : public AActor
{
	GENERATED_BODY()

public:
	AElectricPanelActor();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* PanelBody;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* SwitchLever;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UPointLightComponent* StatusLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USphereComponent* InteractionSphere;

	/** Kısa devre / elektrik ark sesi */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UAudioComponent* ArcAudio;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ElectricPanel|Status")
	bool bIsPowerCut = false;

	/** Şalter kapatılmazsa elektrik yangını riski etkin mi? */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElectricPanel|Hazard")
	bool bEnableElectricalFireRisk = true;

	/** Aşırı ısınma sonucu elektrik yangını çıkma süresi (sn) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElectricPanel|Hazard", meta = (ClampMin = "15.0", ClampMax = "300.0"))
	float ElectricalFireDelaySeconds = 80.0f;

	/** Pano aşırı yüklenme yüzdesi (0 - 100) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ElectricPanel|Hazard")
	float OverloadPercent = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ElectricPanel|Hazard")
	bool bHasTriggeredElectricalFire = false;

	UPROPERTY(BlueprintAssignable, Category = "ElectricPanel|Events")
	FOnElectricCutSignature OnElectricCut;

	UPROPERTY(BlueprintAssignable, Category = "ElectricPanel|Events")
	FOnElectricalFireTriggeredSignature OnElectricalFireTriggered;

	UFUNCTION(BlueprintCallable, Category = "ElectricPanel|Action")
	void CutPower(AFirefighterCharacter* Interactor = nullptr);

	UFUNCTION(BlueprintCallable, Category = "ElectricPanel|Hazard")
	void TriggerElectricalFire();

	void Interact(AFirefighterCharacter* Firefighter);

private:
	void UpdateVisuals();
};
