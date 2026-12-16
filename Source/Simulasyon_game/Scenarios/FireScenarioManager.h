// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "FireScenarioTypes.h"

class UWorld;
class AFireMissionManager;

/**
 * 5 farklı senaryonun tanımlarını yöneten ve seçilen senaryoyu çalışma zamanında
 * kendi varlıkları (asset/prop), yangın odakları, kazazedeleri ve atmosferiyle sahneye kuran yönetici.
 */
class SIMULASYON_GAME_API FFireScenarioManager
{
public:
	/** Tüm 5 oynanabilir senaryonun tanım listesini döndürür */
	static TArray<FScenarioDefinition> GetAllScenarios();

	/** Belirli bir senaryo ID'sine göre tanımı döndürür */
	static FScenarioDefinition GetScenarioDefinition(EMissionScenario ScenarioId);

	/** Seçilen senaryoyu dünyaya uygular (önceki odakları/varlıkları temizler, yenilerini spawn eder ve MissionManager'ı günceller) */
	static void ApplyScenarioToWorld(UWorld* World, AFireMissionManager* MissionManager, EMissionScenario ScenarioId, EMissionDifficulty Difficulty);
};
