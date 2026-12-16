// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NavigationArrow.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;

/**
 * Yoldaki 3D Işıklı Yönlendirme Oku
 * İtfaiye aracıyla seyir halindeyken olay yeri istikametini gösterir.
 */
UCLASS()
class SIMULASYON_GAME_API ANavigationArrow : public AActor
{
	GENERATED_BODY()

public:
	ANavigationArrow();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* ArrowMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UPointLightComponent* GlowLight;

private:
	float FloatTimer = 0.0f;
	FVector InitialLocation;
};
