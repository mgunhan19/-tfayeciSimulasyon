// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PriorityGuidanceBeacon.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;

/**
 * 3D Işıklı ve Oklu Öncelik Yönlendirme İşaretçisi (Beacon + Yer Ok İzi)
 * - Aktif öncelik hedefinin tam üzerinde süzülen parlak 3D ok, dikey ışık sütunu,
 *   zeminde nabız atan hedef halkası ve gerçek dinamik aydınlatma ışığı oluşturur.
 * - Oyuncudan hedefe doğru yerde sırayla parlayan 3D yönlendirme ok izi (breadcrumb trail) çizer.
 */
UCLASS()
class SIMULASYON_GAME_API APriorityGuidanceBeacon : public AActor
{
	GENERATED_BODY()

public:
	APriorityGuidanceBeacon();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Beacon|Components")
	USceneComponent* SceneRoot = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Beacon|Components")
	USceneComponent* ArrowPivot = nullptr;

	/** Yukarıdan hedefi gösteren 3D ok gövdesi */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Beacon|Components")
	UStaticMeshComponent* ArrowShaftMesh = nullptr;

	/** Aşağı bakan 3D ok ucu konisi */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Beacon|Components")
	UStaticMeshComponent* ArrowHeadMesh = nullptr;

	/** Dikey ince ışık sütunu (uzaktan hedefi anında belli eder) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Beacon|Components")
	UStaticMeshComponent* LightBeamMesh = nullptr;

	/** Hedefin zeminindeki nabız atan parlak halka/disk */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Beacon|Components")
	UStaticMeshComponent* GroundRingMesh = nullptr;

	/** Hedef nesneyi gerçek zamanlı aydınlatan renkli ışık */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Beacon|Components")
	UPointLightComponent* BeaconLight = nullptr;

	/** Oyuncudan hedefe giden yerdeki 3D ok izi bileşenleri */
	static constexpr int32 NumTrailArrows = 6;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Beacon|Components")
	TArray<TObjectPtr<UStaticMeshComponent>> TrailArrowMeshes;

	/** Her karede MissionManager tarafından aktif hedef konumu, rengi ve görünürlük modu güncellenir */
	void UpdateBeaconState(
		bool bVisible,
		const FVector& TargetWorldLoc,
		const FLinearColor& AccentColor,
		bool bShowArrowAndTrail,
		const FVector& PlayerWorldLoc);

private:
	void ApplyDynamicColor(const FLinearColor& Color, float EmissiveBoost);

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BeaconDynMat = nullptr;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> TrailDynMats;

	bool bIsBeaconVisible = false;
	bool bShowTrailArrows = true;
	FVector CurrentTargetLocation = FVector::ZeroVector;
	FVector CachedPlayerLocation = FVector::ZeroVector;
	FLinearColor CurrentColor = FLinearColor(1.0f, 0.82f, 0.15f, 1.0f);
	float AnimTime = 0.0f;
};
