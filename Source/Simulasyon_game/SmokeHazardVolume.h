// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SmokeHazardVolume.generated.h"

class UBoxComponent;
class UPostProcessComponent;

/**
 * Yoğun Duman ve Zehirli Gaz Tehlike Bölgesi
 */
UCLASS()
class SIMULASYON_GAME_API ASmokeHazardVolume : public AActor
{
	GENERATED_BODY()

public:
	ASmokeHazardVolume();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Smoke|Components")
	UBoxComponent* SmokeBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Smoke|Components")
	UPostProcessComponent* SmokePostProcess;

	/** Duman yoğunluğu (Görüş ve oksijen tüketim katsayısı) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Smoke|Config")
	float SmokeDensity = 1.5f;

	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);
};
