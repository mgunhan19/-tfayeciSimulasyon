// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AITrafficVehicleActor.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;

UENUM(BlueprintType)
enum class ETrafficAIState : uint8
{
	Cruising       UMETA(DisplayName = "Seyir Halinde"),
	PullingOver    UMETA(DisplayName = "Sirene Sağa Çekiliyor"),
	YieldedStopped UMETA(DisplayName = "Yol Verdi — Duruyor"),
	ResumingLane   UMETA(DisplayName = "Şeride Dönüyor")
};

/**
 * Sirene Sağa Çekip Yol Veren AI Sivil Trafik Aracı (Aşama 4)
 * Şehir ve otoyol şeritlerinde akıcı ilerler; itfaiye aracının sirenini
 * 28m mesafeden algıladığında sağ sinyalini yakıp emniyet şeridine çekilerek yol verir.
 */
UCLASS()
class SIMULASYON_GAME_API AAITrafficVehicleActor : public AActor
{
	GENERATED_BODY()

public:
	AAITrafficVehicleActor();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Traffic|Components")
	UBoxComponent* CollisionBox = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Traffic|Components")
	UStaticMeshComponent* BodyMesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Traffic|Components")
	UStaticMeshComponent* CabinMesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Traffic|Components")
	UPointLightComponent* RightTurnSignalLight = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Traffic|Components")
	UPointLightComponent* BrakeLight = nullptr;

	/** Normal seyir hızı (cm/sn) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic|Config")
	float CruiseSpeed = 520.0f;

	/** Başlangıç noktasından ileri gidip döneceği toplam şerit mesafesi (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic|Config")
	float LanePatrolDistance = 7500.0f;

	/** Sireni algılayıp yol verme mesafesi (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic|Config")
	float SirenDetectRadius = 2800.0f;

	/** Sağa çekilme yanal mesafesi (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic|Config")
	float PullOverOffsetCm = 240.0f;

	/** Araç gövde rengi (seçilmezse rastgele gerçekçi otomobil rengi atanır) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic|Visuals")
	FLinearColor PaintColor = FLinearColor(0.85f, 0.87f, 0.90f, 1.0f);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Traffic|State")
	ETrafficAIState TrafficState = ETrafficAIState::Cruising;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Traffic|State")
	float CurrentSpeed = 0.0f;

private:
	FVector LaneOrigin = FVector::ZeroVector;
	FVector LaneForward = FVector::ForwardVector;
	FVector LaneRight = FVector::RightVector;
	float DistanceAlongLane = 0.0f;
	float CurrentLateralOffset = 0.0f;
	float BlinkTimer = 0.0f;

	void BuildVehicleVisuals();
};
