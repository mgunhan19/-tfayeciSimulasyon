// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StructuralDebrisActor.generated.h"

class UStaticMeshComponent;
class UBoxComponent;
class UNiagaraComponent;

/**
 * Yapısal Çökme Enkazı / Yanan Tavan Kirişi (Aşama 2)
 * Tam gelişmiş yangın altındaki tavandan 1.8 sn uyarılı olarak düşer,
 * yolu tıkayabilir ve [2] İtfaiye Baltası ile 2 darbede parçalanıp temizlenir.
 */
UCLASS()
class SIMULASYON_GAME_API AStructuralDebrisActor : public AActor
{
	GENERATED_BODY()

public:
	AStructuralDebrisActor();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Debris|Components")
	UBoxComponent* CollisionBox = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Debris|Components")
	UStaticMeshComponent* BeamMesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Debris|Components")
	UStaticMeshComponent* RubbleMeshA = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Debris|Components")
	UStaticMeshComponent* RubbleMeshB = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Debris|Components")
	UNiagaraComponent* DustEmberNiagara = nullptr;

	/** Enkazı balta ile temizlemek için gereken darbe sayısı */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debris|Config")
	int32 HitsToClear = 2;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Debris|State")
	int32 CurrentHits = 0;

	/** Düşmeden önceki uyarı süresi (sn) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debris|Config")
	float WarningDurationSeconds = 1.8f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Debris|State")
	bool bHasLanded = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Debris|State")
	bool bIsFalling = false;

	/** İtfaiye baltası darbesi uygula; tamamen parçalanırsa true döndürür */
	UFUNCTION(BlueprintCallable, Category = "Debris|Actions")
	bool ApplyAxeHit(const FVector& HitLocation);

private:
	float WarningRemaining = 1.8f;
	float TargetFloorZ = 18.0f;
	float FallSpeedZ = 0.0f;
	FRotator LandedRotation = FRotator::ZeroRotator;

	void DetectFloorHeight();
	void OnImpactFloor();
};
