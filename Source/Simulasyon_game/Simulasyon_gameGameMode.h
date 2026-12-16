// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Simulasyon_gameGameMode.generated.h"

/**
 * Yangın ve Kurtarma Simülasyonu GameMode
 */
UCLASS()
class SIMULASYON_GAME_API ASimulasyon_gameGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASimulasyon_gameGameMode();

protected:
	virtual void BeginPlay() override;
};
