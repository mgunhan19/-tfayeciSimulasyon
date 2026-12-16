// Copyright Epic Games, Inc. All Rights Reserved.

#include "Scenario_02_ElectricalServerRoom.h"

FScenarioDefinition FScenario_ElectricalServerRoom::BuildDefinition()
{
	FScenarioDefinition Def;
	Def.ScenarioId = EMissionScenario::ElectricalFire;
	Def.LevelPath = TEXT("/Game/FireSimulation/Levels/Lvl_Scenario02_ElectricalServerRoom");
	Def.ShortCode = TEXT("SENARYO 2");
	Def.Title = TEXT("Elektrik Pano & Sunucu Odası");
	Def.LocationTag = TEXT("Veri Merkezi & Teknik Ofis Katı");
	Def.HazardBadge = TEXT("SINIF C ELEKTRİK | 5 YANGIN | 2 SİVİL | 04:00");
	Def.Description = TEXT("Sunucu kabinlerinde aşırı yüklenme sonucu elektrik arkı ve Sınıf C yangın çıktı. Enerji kesilmeden su müdahalesi tehlikelidir!");
	Def.TacticalTip = TEXT("İpucu: Giriş holündeki ana elektrik şalterini DERHAL indirin! Ardından sunucu koridorundaki 5 elektrik odağını söndürün.");
	Def.DispatchRadioMessage = TEXT("📻 [MERKEZ] Teknik ofis sunucu odasında yüksek voltaj yangını! Önce ana şalteri kesin!");
	Def.AccentColor = FLinearColor(0.18f, 0.72f, 1.0f, 1.0f);

	Def.DefaultMissionTime = 240.0f;
	Def.SmokeDensityMultiplier = 1.05f;
	Def.DirectionalLightIntensity = 0.75f;
	Def.SkyLightIntensity = 0.35f;
	Def.GasExplosionCountdown = 180.0f;
	Def.ElectricFireDelay = 75.0f; // Hızlandırılmış kısa devre riski!

	Def.ElectricPanelLocation = FVector(-585.0f, 80.0f, 140.0f);
	Def.GasValveLocation = FVector(-450.0f, 785.0f, 110.0f);
	Def.MedKitLocation = FVector(120.0f, -180.0f, 45.0f);

	auto AddProp = [&](const FString& Lbl, const FString& Mesh, const FString& Mat, const FVector& Loc, const FRotator& Rot, const FVector& Scale, bool bBlock = false, bool bLight = false, FLinearColor LCol = FLinearColor::White, float LInt = 2200.0f)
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
		P.LightRadius = 600.0f;
		Def.SceneProps.Add(P);
	};

	// ---- SENARYO 2 SAHNE ASSETLERİ (Sunucu Kabinleri, Kablo Kanalları & Teknik Masalar) ----
	// Salonda 4 adet koyu metal sunucu rack kabini + mavi/kırmızı durum LED ışıkları
	const float RackXs[] = { -420.0f, -290.0f, -160.0f, -30.0f };
	for (int32 i = 0; i < 4; ++i)
	{
		AddProp(FString::Printf(TEXT("S2_ServerRack_South_%d"), i),
			TEXT("/Game/FireSimulation/Environment/FBX/bookcaseClosedDoors.bookcaseClosedDoors"),
			TEXT("/Game/FireSimulation/Models/M_DarkMetal.M_DarkMetal"),
			FVector(RackXs[i], -735.0f, 0.0f), FRotator(0.0f, 0.0f, 0.0f), FVector(0.24f, 0.24f, 0.25f),
			false, (i % 2 == 0), (i == 0 ? FLinearColor(1.0f, 0.15f, 0.15f) : FLinearColor(0.15f, 0.65f, 1.0f)), 2400.0f);
	}

	// Arka odada 2 ek UPS / Güç Dağıtım Kabini
	AddProp(TEXT("S2_UPS_Cabinet_1"), TEXT("/Game/FireSimulation/Environment/FBX/bookcaseClosedDoors.bookcaseClosedDoors"),
		TEXT("/Game/FireSimulation/Models/M_DarkMetal.M_DarkMetal"),
		FVector(1260.0f, 340.0f, 0.0f), FRotator(0.0f, -90.0f, 0.0f), FVector(0.25f, 0.25f, 0.26f), false, true, FLinearColor(0.2f, 0.7f, 1.0f), 2600.0f);
	AddProp(TEXT("S2_UPS_Cabinet_2"), TEXT("/Game/FireSimulation/Environment/FBX/bookcaseClosedDoors.bookcaseClosedDoors"),
		TEXT("/Game/FireSimulation/Models/M_DarkMetal.M_DarkMetal"),
		FVector(1260.0f, 520.0f, 0.0f), FRotator(0.0f, -90.0f, 0.0f), FVector(0.25f, 0.25f, 0.26f), false, true, FLinearColor(1.0f, 0.25f, 0.1f), 2600.0f);

	// Sarı yüksek voltaj zemin kablo kanalı (girişten sunucu sırasına)
	AddProp(TEXT("S2_CableTray_Floor"), TEXT("/Engine/BasicShapes/Cube.Cube"),
		TEXT("/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow"),
		FVector(-220.0f, -400.0f, 3.0f), FRotator::ZeroRotator, FVector(5.2f, 0.35f, 0.05f));

	// Teknik kontrol masası ve monitörler
	AddProp(TEXT("S2_TechDesk_1"), TEXT("/Game/FireSimulation/Environment/FBX/desk.desk"), TEXT("/Game/FireSimulation/Models/M_DarkMetal.M_DarkMetal"),
		FVector(150.0f, -520.0f, 0.0f), FRotator(0.0f, 90.0f, 0.0f), FVector(0.22f, 0.22f, 0.22f));
	AddProp(TEXT("S2_TechMonitor_1"), TEXT("/Game/FireSimulation/Environment/FBX/televisionModern.televisionModern"), TEXT(""),
		FVector(150.0f, -520.0f, 76.0f), FRotator(0.0f, 90.0f, 0.0f), FVector(0.16f, 0.16f, 0.16f));

	// ---- YANGIN ODAKLARI (5 SINIF C ELEKTRİK ODAĞI) ----
	Def.Fires.Add({ TEXT("FireActor_ServerRack_West"), FVector(-410.0f, -680.0f, 45.0f), EFireClass::ClassC_Electrical, EFireStage::FullyDeveloped, 92.0f, 2.3f });
	Def.Fires.Add({ TEXT("FireActor_ServerRack_East"), FVector(-50.0f, -680.0f, 45.0f), EFireClass::ClassC_Electrical, EFireStage::Growth, 84.0f, 2.1f });
	Def.Fires.Add({ TEXT("FireActor_Hallway_Breaker"), FVector(-520.0f, -260.0f, 35.0f), EFireClass::ClassC_Electrical, EFireStage::Growth, 75.0f, 1.9f });
	Def.Fires.Add({ TEXT("FireActor_Kitchen_Switchboard"), FVector(-340.0f, 720.0f, 40.0f), EFireClass::ClassC_Electrical, EFireStage::Growth, 78.0f, 1.9f });
	Def.Fires.Add({ TEXT("FireActor_Bedroom_UPS"), FVector(1200.0f, 520.0f, 40.0f), EFireClass::ClassC_Electrical, EFireStage::FullyDeveloped, 90.0f, 2.2f });

	// ---- MAHSUR TEKNİSYENLER (2 SİVİL) ----
	Def.Victims.Add({ TEXT("CivilianVictim_TechHall"), FVector(20.0f, -380.0f, 25.0f), FRotator(0.0f, -45.0f, 0.0f), 1, ECivilianArchetype::CrouchedCalling, 76.0f });
	Def.Victims.Add({ TEXT("CivilianVictim_ServerBack"), FVector(920.0f, 560.0f, 25.0f), FRotator(0.0f, 180.0f, 0.0f), 0, ECivilianArchetype::UnconsciousLying, 68.0f });

	return Def;
}
