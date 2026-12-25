// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "FireSimSaveGame.generated.h"

/**
 * Senaryo rekorlarını ve kullanıcı ayarlarını diske kalıcı olarak saklayan SaveGame sınıfı.
 */
UCLASS()
class SIMULASYON_GAME_API UFireSimSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	TMap<FName, int32> BestScoreByScenario;

	UPROPERTY()
	TMap<FName, float> BestTimeByScenario;

	/** Senaryo başına kazanılan en çok yıldız (0-3) */
	UPROPERTY()
	TMap<FName, int32> StarsByScenario;

	/** Bütün görevlerden biriken hizmet puanı; rütbeyi belirler */
	UPROPERTY()
	int32 ServicePoints = 0;

	UPROPERTY()
	float MasterVolume = 1.0f;

	UPROPERTY()
	int32 GraphicsQualityLevel = 2;

	UPROPERTY()
	float MouseSensitivity = 1.0f;

	/** Eğitim bir kez tamamlandı mı? Tamamlanmadan senaryolar açılmaz */
	UPROPERTY()
	bool bTrainingCompleted = false;
};
