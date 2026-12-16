// Copyright Epic Games, Inc. All Rights Reserved.

#include "Scenario_04_WarehouseChemical.h"

FScenarioDefinition FScenario_WarehouseChemical::BuildDefinition()
{
	FScenarioDefinition Def;
	Def.ScenarioId = EMissionScenario::WarehouseChemical;
	Def.LevelPath = TEXT("/Game/FireSimulation/Levels/Lvl_Scenario04_WarehouseChemical");
	Def.ShortCode = TEXT("SENARYO 4");
	Def.Title = TEXT("Depo & Atölye Kimyasal Yangını");
	Def.LocationTag = TEXT("Sanayi Sitesi — Kimyasal Boya & Depo Hangarı");
	Def.HazardBadge = TEXT("SINIF A+B KİMYASAL | 6 YANGIN | 2 SİVİL | 04:30");
	Def.Description = TEXT("Endüstriyel depoda yanıcı solvent varilleri, lastik istifleri ve ahşap raflar tutuştu. 6 ayrı odak hızla yayılıyor!");
	Def.TacticalTip = TEXT("İpucu: İtfaiye aracından yüksek basınçlı su hortumunu mutlaka çekin (2000L tank). Varil kümelerindeki 6 odağı sırayla bastırın.");
	Def.DispatchRadioMessage = TEXT("📻 [MERKEZ] Sanayi deposunda kimyasal varil yangını! Yüksek ısı ve yoğun alev yayılımı mevcut!");
	Def.AccentColor = FLinearColor(0.95f, 0.25f, 0.35f, 1.0f);

	Def.DefaultMissionTime = 270.0f;
	Def.SmokeDensityMultiplier = 1.20f;
	Def.DirectionalLightIntensity = 0.90f;
	Def.SkyLightIntensity = 0.42f;
	Def.GasExplosionCountdown = 140.0f;
	Def.ElectricFireDelay = 115.0f;

	Def.ElectricPanelLocation = FVector(-585.0f, 80.0f, 140.0f);
	Def.GasValveLocation = FVector(-450.0f, 785.0f, 110.0f);
	Def.MedKitLocation = FVector(650.0f, -260.0f, 45.0f);

	auto AddProp = [&](const FString& Lbl, const FString& Mesh, const FString& Mat, const FVector& Loc, const FRotator& Rot, const FVector& Scale, bool bBlock = false, bool bLight = false, FLinearColor LCol = FLinearColor::White, float LInt = 2500.0f)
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
		P.LightRadius = 700.0f;
		Def.SceneProps.Add(P);
	};

	// ---- SENARYO 4 SAHNE ASSETLERİ (Kimyasal Varil İstifleri, Lastikler, Endüstriyel Raflar) ----
	// Salon bölgesi -> Kimyasal Varil İstifi 1 (Kırmızı & Sarı Tehlike Varilleri)
	AddProp(TEXT("S4_ChemBarrel_A1"), TEXT("/Game/FireSimulation/Models/Barrel_Middle.Barrel_Middle"), TEXT("/Game/FireSimulation/Models/M_FireRed.M_FireRed"),
		FVector(-440.0f, -680.0f, 0.0f), FRotator::ZeroRotator, FVector(0.85f, 0.85f, 0.90f));
	AddProp(TEXT("S4_ChemBarrel_A2"), TEXT("/Game/FireSimulation/Models/Barrel_Upper.Barrel_Upper"), TEXT("/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow"),
		FVector(-360.0f, -700.0f, 0.0f), FRotator(0.0f, 25.0f, 0.0f), FVector(0.85f, 0.85f, 0.90f));
	AddProp(TEXT("S4_ChemBarrel_A3"), TEXT("/Game/FireSimulation/Models/Barrel_Lower.Barrel_Lower"), TEXT("/Game/FireSimulation/Models/M_FireRed.M_FireRed"),
		FVector(-280.0f, -680.0f, 0.0f), FRotator(0.0f, -15.0f, 0.0f), FVector(0.85f, 0.85f, 0.90f), false, true, FLinearColor(1.0f, 0.3f, 0.05f), 3200.0f);

	// Mutfak bölgesi -> Solvent Varil İstifi 2
	AddProp(TEXT("S4_ChemBarrel_B1"), TEXT("/Game/FireSimulation/Models/Barrel_Middle.Barrel_Middle"), TEXT("/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow"),
		FVector(-380.0f, 680.0f, 0.0f), FRotator::ZeroRotator, FVector(0.85f, 0.85f, 0.90f));
	AddProp(TEXT("S4_ChemBarrel_B2"), TEXT("/Game/FireSimulation/Models/Barrel_Upper.Barrel_Upper"), TEXT("/Game/FireSimulation/Models/M_FireRed.M_FireRed"),
		FVector(-290.0f, 680.0f, 0.0f), FRotator(0.0f, 50.0f, 0.0f), FVector(0.85f, 0.85f, 0.90f));
	AddProp(TEXT("S4_ChemBarrel_B3"), TEXT("/Game/FireSimulation/Models/Barrel_Lower.Barrel_Lower"), TEXT("/Game/FireSimulation/Models/M_DarkMetal.M_DarkMetal"),
		FVector(-210.0f, 680.0f, 0.0f), FRotator::ZeroRotator, FVector(0.85f, 0.85f, 0.90f));

	// Arka Depo -> Lastik Yığınları & Endüstriyel Raf Dolapları
	AddProp(TEXT("S4_TireStack_1"), TEXT("/Game/FireSimulation/Environment/FBX/wheel_frontLeft.wheel_frontLeft"), TEXT("/Game/FireSimulation/Models/M_RubberBlack.M_RubberBlack"),
		FVector(780.0f, -620.0f, 20.0f), FRotator(90.0f, 0.0f, 0.0f), FVector(0.85f, 0.85f, 0.85f));
	AddProp(TEXT("S4_TireStack_2"), TEXT("/Game/FireSimulation/Environment/FBX/wheel_frontLeft.wheel_frontLeft"), TEXT("/Game/FireSimulation/Models/M_RubberBlack.M_RubberBlack"),
		FVector(860.0f, -640.0f, 20.0f), FRotator(90.0f, 40.0f, 0.0f), FVector(0.85f, 0.85f, 0.85f));
	AddProp(TEXT("S4_WarehouseRack_East"), TEXT("/Game/FireSimulation/Environment/FBX/bookcaseClosedDoors.bookcaseClosedDoors"),
		TEXT("/Game/FireSimulation/Environment/FBX/wood.wood"),
		FVector(1290.0f, -450.0f, 0.0f), FRotator(0.0f, -90.0f, 0.0f), FVector(0.28f, 0.28f, 0.28f));

	// Arka oda kimyasal varil grubu
	AddProp(TEXT("S4_ChemBarrel_C1"), TEXT("/Game/FireSimulation/Models/Barrel_Middle.Barrel_Middle"), TEXT("/Game/FireSimulation/Models/M_FireRed.M_FireRed"),
		FVector(1180.0f, 620.0f, 0.0f), FRotator::ZeroRotator, FVector(0.85f, 0.85f, 0.90f), false, true, FLinearColor(1.0f, 0.25f, 0.05f), 3000.0f);
	AddProp(TEXT("S4_ChemBarrel_C2"), TEXT("/Game/FireSimulation/Models/Barrel_Upper.Barrel_Upper"), TEXT("/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow"),
		FVector(1180.0f, 520.0f, 0.0f), FRotator::ZeroRotator, FVector(0.85f, 0.85f, 0.90f));

	// Dışarıda endüstriyel hidrant
	AddProp(TEXT("S4_Outside_IndHydrant"), TEXT("/Game/FireSimulation/Models/Hydrant_Body.Hydrant_Body"), TEXT("/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow"),
		FVector(-840.0f, -240.0f, 0.0f), FRotator::ZeroRotator, FVector(1.15f, 1.15f, 1.15f), true);

	// ---- YANGIN ODAKLARI (6 ENDÜSTRİYEL ODAK) ----
	Def.Fires.Add({ TEXT("FireActor_Depot_SouthBarrels"), FVector(-360.0f, -660.0f, 45.0f), EFireClass::ClassB_Liquid, EFireStage::FullyDeveloped, 95.0f, 2.4f });
	Def.Fires.Add({ TEXT("FireActor_Depot_EntryCrate"), FVector(-520.0f, -280.0f, 35.0f), EFireClass::ClassA_Solid, EFireStage::Growth, 78.0f, 2.0f });
	Def.Fires.Add({ TEXT("FireActor_Depot_SolventNorth"), FVector(-300.0f, 660.0f, 45.0f), EFireClass::ClassB_Liquid, EFireStage::FullyDeveloped, 92.0f, 2.3f });
	Def.Fires.Add({ TEXT("FireActor_Depot_CenterPassage"), FVector(210.0f, 160.0f, 30.0f), EFireClass::ClassA_Solid, EFireStage::Growth, 74.0f, 1.8f });
	Def.Fires.Add({ TEXT("FireActor_Depot_TireBay"), FVector(820.0f, -620.0f, 35.0f), EFireClass::ClassB_Liquid, EFireStage::Growth, 86.0f, 2.1f });
	Def.Fires.Add({ TEXT("FireActor_Depot_EastBarrels"), FVector(1150.0f, 580.0f, 45.0f), EFireClass::ClassB_Liquid, EFireStage::FullyDeveloped, 95.0f, 2.4f });

	// ---- MAHSUR DEPO ÇALIŞANLARI (2 SİVİL) ----
	Def.Victims.Add({ TEXT("CivilianVictim_Worker1"), FVector(-110.0f, -440.0f, 25.0f), FRotator(0.0f, 45.0f, 0.0f), 1, ECivilianArchetype::ImmobileInjured, 75.0f });
	Def.Victims.Add({ TEXT("CivilianVictim_Worker2"), FVector(960.0f, 420.0f, 25.0f), FRotator(0.0f, -120.0f, 0.0f), 0, ECivilianArchetype::CrouchedCalling, 70.0f });

	return Def;
}
