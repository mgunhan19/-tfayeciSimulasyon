// Copyright Epic Games, Inc. All Rights Reserved.

#include "Scenario_01_KitchenGrease.h"

FScenarioDefinition FScenario_KitchenGrease::BuildDefinition()
{
	FScenarioDefinition Def;
	Def.ScenarioId = EMissionScenario::KitchenFire;
	Def.LevelPath = TEXT("/Game/FireSimulation/Levels/Lvl_Scenario01_KitchenFire");
	Def.ShortCode = TEXT("SENARYO 1");
	Def.Title = TEXT("Mutfak Yağ Yangını");
	Def.LocationTag = TEXT("Gül Apartmanı — 1. Kat Konut Dairesi");
	Def.HazardBadge = TEXT("SINIF B YAĞ | 4 YANGIN | 2 SİVİL | 04:00");
	Def.Description = TEXT("Mutfak ocağında unutulan kızgın yağ alev aldı ve mutfak dolaplarından salona sıçradı. Doğalgaz vanasını kapatıp iki aile bireyini tahliye edin.");
	Def.TacticalTip = TEXT("İpucu: Önce elektrik şalterini ve mutfaktaki doğalgaz vanasını kapatın, ardından araç hortumuyla mutfak ve salon alevlerini bastırın.");
	Def.DispatchRadioMessage = TEXT("📻 [MERKEZ] Gül Apartmanı 1. katta şiddetli mutfak yağ yangını! 2 sivil içeride mahsur!");
	Def.AccentColor = FLinearColor(1.0f, 0.48f, 0.10f, 1.0f);

	Def.DefaultMissionTime = 240.0f;
	Def.SmokeDensityMultiplier = 1.0f;
	Def.DirectionalLightIntensity = 1.35f;
	Def.SkyLightIntensity = 0.65f;
	Def.GasExplosionCountdown = 150.0f;
	Def.ElectricFireDelay = 135.0f;

	Def.ElectricPanelLocation = FVector(-585.0f, 80.0f, 140.0f);
	Def.GasValveLocation = FVector(-450.0f, 785.0f, 110.0f);
	Def.MedKitLocation = FVector(-280.0f, -220.0f, 45.0f);

	// ---- SENARYO 1 SAHNE ASSETLERİ (Mutfak & Konut Detayları) ----
	auto AddProp = [&](const FString& Lbl, const FString& Mesh, const FString& Mat, const FVector& Loc, const FRotator& Rot, const FVector& Scale, bool bBlock = false, bool bLight = false, FLinearColor LCol = FLinearColor::White, float LInt = 2000.0f)
	{
		FScenarioPropSpec P;
		P.Label = Lbl;
		P.MeshPath = Mesh;
		P.MaterialPath = Mat;
		P.Location = Loc;
		P.Rotation = Rot;
		P.Scale = Scale;
		P.bBlockPlayer = bBlock;
		P.bAttachLight = bLight;
		P.LightColor = LCol;
		P.LightIntensity = LInt;
		P.LightRadius = 650.0f;
		Def.SceneProps.Add(P);
	};

	// Mutfak ocak başı ek kızartma tezgahı ve yanmış mutfak adası
	AddProp(TEXT("S1_Kitchen_FryerStation"), TEXT("/Game/FireSimulation/Environment/FBX/grill.grill"), TEXT(""),
		FVector(-260.0f, 750.0f, 0.0f), FRotator(0.0f, 180.0f, 0.0f), FVector(0.22f, 0.22f, 0.22f), false, true, FLinearColor(1.0f, 0.42f, 0.08f), 3200.0f);

	// Mutfakta yanıcı yemeklik yağ bidonları (Barrel asset)
	AddProp(TEXT("S1_Kitchen_OilDrum1"), TEXT("/Game/FireSimulation/Models/Barrel_Middle.Barrel_Middle"), TEXT("/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow"),
		FVector(-510.0f, 710.0f, 0.0f), FRotator::ZeroRotator, FVector(0.55f, 0.55f, 0.60f));
	AddProp(TEXT("S1_Kitchen_OilDrum2"), TEXT("/Game/FireSimulation/Models/Barrel_Upper.Barrel_Upper"), TEXT("/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow"),
		FVector(-510.0f, 640.0f, 0.0f), FRotator(0.0f, 35.0f, 0.0f), FVector(0.50f, 0.50f, 0.55f));

	// Devrilmiş mutfak sandalyesi (panikle kaçış izi)
	AddProp(TEXT("S1_Kitchen_FallenChair"), TEXT("/Game/FireSimulation/Environment/FBX/chair.chair"), TEXT(""),
		FVector(-120.0f, 430.0f, 18.0f), FRotator(85.0f, 40.0f, 15.0f), FVector(0.20f, 0.20f, 0.20f));

	// Dışarıda acil müdahale yangın hidrantı + yedek tüp
	AddProp(TEXT("S1_Outside_Hydrant"), TEXT("/Game/FireSimulation/Models/Hydrant_Body.Hydrant_Body"), TEXT("/Game/FireSimulation/Models/M_FireRed.M_FireRed"),
		FVector(-860.0f, 240.0f, 0.0f), FRotator::ZeroRotator, FVector(1.05f, 1.05f, 1.05f), true);

	// ---- YANGIN ODAKLARI (4 ODAK) ----
	Def.Fires.Add({ TEXT("FireActor_Kitchen_Stove"), FVector(-350.0f, 740.0f, 45.0f), EFireClass::ClassB_Liquid, EFireStage::FullyDeveloped, 95.0f, 2.4f });
	Def.Fires.Add({ TEXT("FireActor_Kitchen_Counter"), FVector(-170.0f, 740.0f, 40.0f), EFireClass::ClassB_Liquid, EFireStage::Growth, 78.0f, 2.0f });
	Def.Fires.Add({ TEXT("FireActor_LivingRoom_TV"), FVector(-150.0f, -740.0f, 35.0f), EFireClass::ClassA_Solid, EFireStage::Growth, 75.0f, 1.8f });
	Def.Fires.Add({ TEXT("FireActor_Hallway_Bookcase"), FVector(-550.0f, -300.0f, 35.0f), EFireClass::ClassA_Solid, EFireStage::Incipient, 65.0f, 1.6f });

	// ---- MAHSUR KAZAZEDELER (2 SİVİL) ----
	Def.Victims.Add({ TEXT("CivilianVictim_LivingRoom"), FVector(-150.0f, -540.0f, 25.0f), FRotator(0.0f, 90.0f, 0.0f), 1, ECivilianArchetype::PanicEscaper, 82.0f });
	Def.Victims.Add({ TEXT("CivilianVictim_Bedroom"), FVector(1022.0f, 652.0f, 55.0f), FRotator(0.0f, 90.0f, 0.0f), 0, ECivilianArchetype::CrouchedCalling, 78.0f });

	return Def;
}
