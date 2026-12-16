// Copyright Epic Games, Inc. All Rights Reserved.

#include "Scenario_03_GasLeakEmergency.h"

FScenarioDefinition FScenario_GasLeakEmergency::BuildDefinition()
{
	FScenarioDefinition Def;
	Def.ScenarioId = EMissionScenario::GasLeakEmergency;
	Def.LevelPath = TEXT("/Game/FireSimulation/Levels/Lvl_Scenario03_GasLeakEmergency");
	Def.ShortCode = TEXT("SENARYO 3");
	Def.Title = TEXT("Doğalgaz Kaçağı & Patlama Riski");
	Def.LocationTag = TEXT("Kazan Dairesi & Zemin Kat Daire");
	Def.HazardBadge = TEXT("GAZ KAÇAĞI | 4 YANGIN | 2 SİVİL | 03:40");
	Def.Description = TEXT("Doğalgaz boru hattında kritik sızıntı tespit edildi! Mutfaktaki ana gaz vanası zamanında kapatılmazsa şiddetli patlama yaşanacak.");
	Def.TacticalTip = TEXT("İpucu: Zamanla yarışıyorsunuz! Hızla mutfağa ulaşıp ana doğalgaz vanasını kapatın, ardından yangınları söndürüp sivilleri tahliye edin.");
	Def.DispatchRadioMessage = TEXT("📻 [MERKEZ] ACİL! Yüksek basınçlı doğalgaz kaçağı ve tutuşma! Patlamadan önce vanayı kapatın!");
	Def.AccentColor = FLinearColor(1.0f, 0.82f, 0.12f, 1.0f);

	Def.DefaultMissionTime = 220.0f;
	Def.SmokeDensityMultiplier = 1.15f;
	Def.DirectionalLightIntensity = 1.05f;
	Def.SkyLightIntensity = 0.50f;
	Def.GasExplosionCountdown = 85.0f; // Kritik gaz patlama geri sayımı!
	Def.ElectricFireDelay = 130.0f;

	Def.ElectricPanelLocation = FVector(-585.0f, 80.0f, 140.0f);
	Def.GasValveLocation = FVector(-450.0f, 785.0f, 110.0f);
	Def.MedKitLocation = FVector(-300.0f, 340.0f, 45.0f);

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

	// ---- SENARYO 3 SAHNE ASSETLERİ (Sarı Doğalgaz Boru Hattı, Basınç Tankları & Güvenlik Bariyerleri) ----
	// Mutfak duvarı boyunca sarı doğalgaz ana borusu
	AddProp(TEXT("S3_GasPipe_MainNorth"), TEXT("/Engine/BasicShapes/Cylinder.Cylinder"),
		TEXT("/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow"),
		FVector(-220.0f, 775.0f, 130.0f), FRotator(90.0f, 0.0f, 0.0f), FVector(0.16f, 0.16f, 5.2f), false, true, FLinearColor(1.0f, 0.78f, 0.10f), 2800.0f);

	// Dikey gaz kollektör borusu
	AddProp(TEXT("S3_GasPipe_Riser"), TEXT("/Engine/BasicShapes/Cylinder.Cylinder"),
		TEXT("/Game/FireSimulation/Models/M_SteelChrome.M_SteelChrome"),
		FVector(-470.0f, 770.0f, 110.0f), FRotator::ZeroRotator, FVector(0.22f, 0.22f, 2.2f));

	// Mutfak köşesinde basınçlı LPG / gaz tüpleri (Extinguisher_Tank modeli büyük ölçekte)
	AddProp(TEXT("S3_GasCylinder_1"), TEXT("/Game/FireSimulation/Models/Extinguisher_Tank.Extinguisher_Tank"),
		TEXT("/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow"),
		FVector(-530.0f, 730.0f, 0.0f), FRotator::ZeroRotator, FVector(1.8f, 1.8f, 1.8f));
	AddProp(TEXT("S3_GasCylinder_2"), TEXT("/Game/FireSimulation/Models/Extinguisher_Tank.Extinguisher_Tank"),
		TEXT("/Game/FireSimulation/Models/M_FireRed.M_FireRed"),
		FVector(-530.0f, 670.0f, 0.0f), FRotator::ZeroRotator, FVector(1.8f, 1.8f, 1.8f));

	// Dış sokakta sarı güvenlik uyarı varilleri (patlama emniyet şeridi)
	AddProp(TEXT("S3_Street_HazardBarrel1"), TEXT("/Game/FireSimulation/Models/Barrel_Middle.Barrel_Middle"),
		TEXT("/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow"),
		FVector(-820.0f, -180.0f, 0.0f), FRotator::ZeroRotator, FVector(0.75f, 0.75f, 0.85f), false, true, FLinearColor(1.0f, 0.65f, 0.05f), 3000.0f);
	AddProp(TEXT("S3_Street_HazardBarrel2"), TEXT("/Game/FireSimulation/Models/Barrel_Middle.Barrel_Middle"),
		TEXT("/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow"),
		FVector(-820.0f, 180.0f, 0.0f), FRotator::ZeroRotator, FVector(0.75f, 0.75f, 0.85f), false, true, FLinearColor(1.0f, 0.65f, 0.05f), 3000.0f);

	// ---- YANGIN ODAKLARI (4 ODAK — GAZ HATTI MERKEZLİ) ----
	Def.Fires.Add({ TEXT("FireActor_GasManifold_Kitchen"), FVector(-390.0f, 740.0f, 45.0f), EFireClass::ClassC_Electrical, EFireStage::FullyDeveloped, 98.0f, 2.5f });
	Def.Fires.Add({ TEXT("FireActor_Kitchen_Entry"), FVector(-80.0f, 640.0f, 35.0f), EFireClass::ClassC_Electrical, EFireStage::Growth, 82.0f, 2.1f });
	Def.Fires.Add({ TEXT("FireActor_LivingRoom_Spark"), FVector(-220.0f, -680.0f, 35.0f), EFireClass::ClassA_Solid, EFireStage::Growth, 75.0f, 1.8f });
	Def.Fires.Add({ TEXT("FireActor_Bedroom_Pipe"), FVector(1150.0f, 680.0f, 35.0f), EFireClass::ClassC_Electrical, EFireStage::Growth, 78.0f, 1.9f });

	// ---- MAHSUR KAZAZEDELER (2 SİVİL) ----
	Def.Victims.Add({ TEXT("CivilianVictim_KitchenFloor"), FVector(-140.0f, 340.0f, 25.0f), FRotator(0.0f, -90.0f, 0.0f), 1, ECivilianArchetype::SlowVulnerable, 72.0f });
	Def.Victims.Add({ TEXT("CivilianVictim_BedroomGas"), FVector(1022.0f, 652.0f, 55.0f), FRotator(0.0f, 90.0f, 0.0f), 0, ECivilianArchetype::UnconsciousLying, 66.0f });

	return Def;
}
