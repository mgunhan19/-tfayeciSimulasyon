// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TrappedVehicleActor.generated.h"

class UStaticMeshComponent;
class UNiagaraComponent;

UENUM(BlueprintType)
enum class EExtricationStep : uint8
{
	StabilizeChocks   UMETA(DisplayName = "1. Teker Takozu Sabitleme"),
	DisconnectBattery UMETA(DisplayName = "2. Akü Kutup Başı Kesme"),
	BreakGlass        UMETA(DisplayName = "3. Camı Güvenle Kırma"),
	HydraulicCutDoor  UMETA(DisplayName = "4. Hidrolik Kesici (Jaws of Life)"),
	Completed         UMETA(DisplayName = "Tamamlandı — Sürücü Serbest")
};

/**
 * Senaryo D (Trafik Kazası & Araç Yangını — Aşama 6):
 * Gerçekçi 4 aşamalı itfaiye trafik kazası kurtarma protokolü:
 * 1) Teker takozu sabitleme -> 2) Akü bağlantısını kesme (airbag/kıvılcım koruması)
 * -> 3) Kontrollü cam kırma -> 4) Kıvılcımlı hidrolik kesici ile sıkışmış kapıyı sökme.
 */
UCLASS()
class SIMULASYON_GAME_API ATrappedVehicleActor : public AActor
{
	GENERATED_BODY()

public:
	ATrappedVehicleActor();

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Accident|Components")
	TObjectPtr<UStaticMeshComponent> CarBodyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Accident|Components")
	TObjectPtr<UStaticMeshComponent> JammedDoorMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Accident|Components")
	TObjectPtr<UStaticMeshComponent> WheelChockFrontMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Accident|Components")
	TObjectPtr<UStaticMeshComponent> WheelChockRearMesh;

	/** Hidrolik kesici metal kesme kıvılcımları */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Accident|Components")
	TObjectPtr<UNiagaraComponent> CuttingSparksNiagara;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Accident|Config", meta = (ClampMin = "1.0", ClampMax = "10.0"))
	float CutDurationSeconds = 3.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Accident|State")
	EExtricationStep CurrentStep = EExtricationStep::StabilizeChocks;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Accident|State")
	float StepProgress = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Accident|State")
	float CutProgress = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Accident|State")
	bool bDoorCutOpen = false;

	virtual void Tick(float DeltaTime) override;

private:
	float SparkSoundCooldown = 0.0f;

	/** Yakındaki kazazedeyi sürücü koltuğuna oturt (ilk Tick'te, kazazedenin BeginPlay'inden sonra) */
	bool bVictimSeated = false;
	void SeatVictimInside();

	/** Gerçekçi otomobil modeli kullanılıyor mu? */
	bool bUsingRealCar = false;
	void ApplyRealCar();
};
