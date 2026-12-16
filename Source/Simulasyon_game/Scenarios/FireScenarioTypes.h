// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "EFireTypes.h"
#include "CivilianVictim.h"
#include "FireMissionManager.h"

/**
 * Bir senaryo sahnesine eklenecek statik varlık / mobilya / tehlike prop tanımı.
 */
struct FScenarioPropSpec
{
	FString Label;
	FString MeshPath;
	FString MaterialPath; // Boş bırakılırsa mesh'in varsayılan materyali korunur
	FVector Location = FVector::ZeroVector;
	FRotator Rotation = FRotator::ZeroRotator;
	FVector Scale = FVector(1.0f, 1.0f, 1.0f);
	bool bBlockPlayer = false;

	// Opsiyonel dinamik nokta ışığı (çakar, sunucu LED'i, projektör vb.)
	bool bAttachLight = false;
	FLinearColor LightColor = FLinearColor(1.0f, 0.45f, 0.1f);
	float LightIntensity = 2500.0f;
	float LightRadius = 700.0f;
	FVector LightOffset = FVector(0.0f, 0.0f, 120.0f);
};

/**
 * Senaryoya özel yangın odağı tanımı.
 */
struct FScenarioFireSpec
{
	FString Label;
	FVector Location = FVector::ZeroVector;
	EFireClass FireClass = EFireClass::ClassA_Solid;
	EFireStage InitialStage = EFireStage::Growth;
	float InitialIntensity = 85.0f;
	float BurnGrowthRate = 2.2f;
};

/**
 * Senaryoya özel mahsur kazazede tanımı.
 */
struct FScenarioVictimSpec
{
	FString Label;
	FVector Location = FVector::ZeroVector;
	FRotator Rotation = FRotator::ZeroRotator;
	int32 OutfitStyle = 0;
	ECivilianArchetype Archetype = ECivilianArchetype::AutoFromOutfit;
	float InitialConsciousness = 85.0f;
};

/**
 * Tek bir oynanabilir itfaiye senaryosunun tüm veri ve sahne kurulum paketi.
 */
struct FScenarioDefinition
{
	EMissionScenario ScenarioId = EMissionScenario::KitchenFire;
	FString LevelPath;             // Örn: "/Game/FireSimulation/Levels/Lvl_Scenario01_KitchenFire"
	FString ShortCode;             // Örn: "SENARYO 1"
	FString Title;                 // Örn: "Mutfak Yağ Yangını"
	FString LocationTag;           // Örn: "Gül Apartmanı — 1. Kat Daire"
	FString HazardBadge;           // Örn: "SINIF B YAĞ | 4 ODAK | 2 SİVİL"
	FString Description;           // Menüde gösterilecek taktik brifing
	FString TacticalTip;           // Önerilen müdahale ipucu
	FString DispatchRadioMessage;  // Operasyon başlangıcında telsiz ihbarı

	FLinearColor AccentColor = FLinearColor(1.0f, 0.45f, 0.12f, 1.0f);

	float DefaultMissionTime = 240.0f;
	float SmokeDensityMultiplier = 1.0f;
	float DirectionalLightIntensity = 1.2f;
	float SkyLightIntensity = 0.55f;
	float GasExplosionCountdown = 150.0f;
	float ElectricFireDelay = 120.0f;

	FVector ElectricPanelLocation = FVector(-585.0f, 80.0f, 140.0f);
	FRotator ElectricPanelRotation = FRotator::ZeroRotator;

	FVector GasValveLocation = FVector(-450.0f, 785.0f, 110.0f);
	FRotator GasValveRotation = FRotator(0.0f, -90.0f, 0.0f);

	FVector MedKitLocation = FVector(-280.0f, -220.0f, 45.0f);

	TArray<FScenarioPropSpec> SceneProps;
	TArray<FScenarioFireSpec> Fires;
	TArray<FScenarioVictimSpec> Victims;
};
