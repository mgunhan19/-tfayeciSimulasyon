// Copyright Epic Games, Inc. All Rights Reserved.

#include "Scenario_05_NightMultiVictim.h"

FScenarioDefinition FScenario_NightMultiVictim::BuildDefinition()
{
	FScenarioDefinition Def;
	Def.ScenarioId = EMissionScenario::NightMultiVictim;
	Def.LevelPath = TEXT("/Game/FireSimulation/Levels/Lvl_Scenario05_NightMultiVictim");
	Def.ShortCode = TEXT("SENARYO 5");
	Def.Title = TEXT("Gece Yoğun Duman & Çoklu Kurtarma");
	Def.LocationTag = TEXT("Gece 03:15 — Çoklu Aile Konutu (Kritik)");
	Def.HazardBadge = TEXT("GECE OPERASYONU | 5 YANGIN | 3 SİVİL | 04:40");
	Def.Description = TEXT("Gece yarısı çıkan yangında bina yoğun dumanla doldu ve 3 sivil farklı odalarda mahsur kaldı! Termal kamera ile ısı izlerini takip edin.");
	Def.TacticalTip = TEXT("İpucu: [N] veya [3] ile Termal Kamerayı açıp duman arkasındaki 3 sivilin ve alevlerin yerini tespit edin, [Ctrl] ile eğilerek ilerleyin.");
	Def.DispatchRadioMessage = TEXT("📻 [MERKEZ] KRİTİK GECE İHBARI! Yoğun duman altında 3 sivil mahsur! Termal kamera ve SCBA zorunlu!");
	Def.AccentColor = FLinearColor(0.75f, 0.35f, 1.0f, 1.0f);

	Def.DefaultMissionTime = 280.0f;
	Def.SmokeDensityMultiplier = 1.35f; // Yoğun gece dumanı
	Def.DirectionalLightIntensity = 0.18f; // Zifiri gece karanlığı!
	Def.SkyLightIntensity = 0.14f;
	Def.GasExplosionCountdown = 135.0f;
	Def.ElectricFireDelay = 110.0f;

	Def.ElectricPanelLocation = FVector(-585.0f, 80.0f, 140.0f);
	Def.GasValveLocation = FVector(-450.0f, 785.0f, 110.0f);
	Def.MedKitLocation = FVector(-280.0f, -220.0f, 45.0f);

	auto AddProp = [&](const FString& Lbl, const FString& Mesh, const FString& Mat, const FVector& Loc, const FRotator& Rot, const FVector& Scale, bool bBlock = false, bool bLight = false, FLinearColor LCol = FLinearColor::White, float LInt = 4500.0f)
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
		P.LightRadius = 1100.0f;
		Def.SceneProps.Add(P);
	};

	// ---- SENARYO 5 SAHNE ASSETLERİ (Gece Projektör Kuleleri, Enkaz/Devrilmiş Mobilyalar & Ek Ambulans) ----
	// Dışarıda 2 yüksek güçlü gece müdahale projektör kulesi (girişi aydınlatır)
	AddProp(TEXT("S5_FloodlightTower_Left"), TEXT("/Game/FireSimulation/Environment/FBX/lampRoundFloor.lampRoundFloor"),
		TEXT("/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow"),
		FVector(-790.0f, -210.0f, 0.0f), FRotator::ZeroRotator, FVector(0.28f, 0.28f, 0.34f), false, true, FLinearColor(0.95f, 0.97f, 1.0f), 8500.0f);
	AddProp(TEXT("S5_FloodlightTower_Right"), TEXT("/Game/FireSimulation/Environment/FBX/lampRoundFloor.lampRoundFloor"),
		TEXT("/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow"),
		FVector(-790.0f, 210.0f, 0.0f), FRotator::ZeroRotator, FVector(0.28f, 0.28f, 0.34f), false, true, FLinearColor(0.95f, 0.97f, 1.0f), 8500.0f);

	// Dışarıda tahliye noktasının yanında ek destek ambulans gövdesi (mavi çakarlı)
	AddProp(TEXT("S5_SupportAmbulance_Body"), TEXT("/Game/FireSimulation/Environment/FBX/body.body"),
		TEXT("/Game/FireSimulation/Environment/FBX/paintWhite.paintWhite"),
		FVector(-1180.0f, -480.0f, 12.0f), FRotator(0.0f, 25.0f, 0.0f), FVector(0.85f, 0.85f, 0.85f), true, true, FLinearColor(0.15f, 0.55f, 1.0f), 7000.0f);

	// Ev içinde devrilmiş mobilya & kapı enkazı (gece tahliye atmosferi, yürüme koridorunu tıkamaz)
	AddProp(TEXT("S5_Debris_FallenDoor"), TEXT("/Game/FireSimulation/Environment/FBX/door.door"), TEXT("/Game/FireSimulation/Environment/FBX/wood.wood"),
		FVector(-320.0f, -150.0f, 10.0f), FRotator(86.0f, 25.0f, 0.0f), FVector(0.20f, 0.20f, 0.20f));
	AddProp(TEXT("S5_Debris_OverturnedTable"), TEXT("/Game/FireSimulation/Environment/FBX/table.table"), TEXT("/Game/FireSimulation/Environment/FBX/wood.wood"),
		FVector(690.0f, 240.0f, 22.0f), FRotator(75.0f, -35.0f, 15.0f), FVector(0.18f, 0.18f, 0.18f));
	AddProp(TEXT("S5_Debris_FallenChair"), TEXT("/Game/FireSimulation/Environment/FBX/chair.chair"), TEXT(""),
		FVector(780.0f, -260.0f, 16.0f), FRotator(85.0f, 110.0f, 0.0f), FVector(0.20f, 0.20f, 0.20f));

	// ---- YANGIN ODAKLARI (5 TAM GELİŞMİŞ GECE YANGINI) ----
	Def.Fires.Add({ TEXT("FireActor_Night_Hallway"), FVector(-530.0f, -290.0f, 35.0f), EFireClass::ClassA_Solid, EFireStage::FullyDeveloped, 90.0f, 2.2f });
	Def.Fires.Add({ TEXT("FireActor_Night_LivingRoom"), FVector(-160.0f, -730.0f, 35.0f), EFireClass::ClassA_Solid, EFireStage::FullyDeveloped, 95.0f, 2.3f });
	Def.Fires.Add({ TEXT("FireActor_Night_Kitchen"), FVector(-360.0f, 740.0f, 45.0f), EFireClass::ClassB_Liquid, EFireStage::FullyDeveloped, 92.0f, 2.3f });
	Def.Fires.Add({ TEXT("FireActor_Night_Bedroom"), FVector(1220.0f, 670.0f, 35.0f), EFireClass::ClassC_Electrical, EFireStage::Growth, 85.0f, 2.1f });
	Def.Fires.Add({ TEXT("FireActor_Night_Bathroom"), FVector(740.0f, -680.0f, 30.0f), EFireClass::ClassC_Electrical, EFireStage::Growth, 82.0f, 2.0f });

	// ---- MAHSUR KAZAZEDELER (3 SİVİL — SALON, YATAK ODASI, BANYO/ARKA ODA!) ----
	Def.Victims.Add({ TEXT("CivilianVictim_Night_Living"), FVector(-150.0f, -540.0f, 25.0f), FRotator(0.0f, 90.0f, 0.0f), 1, ECivilianArchetype::PanicEscaper, 78.0f });
	Def.Victims.Add({ TEXT("CivilianVictim_Night_Bedroom"), FVector(1022.0f, 652.0f, 55.0f), FRotator(0.0f, 90.0f, 0.0f), 0, ECivilianArchetype::UnconsciousLying, 64.0f });
	Def.Victims.Add({ TEXT("CivilianVictim_Night_Bath"), FVector(940.0f, -480.0f, 25.0f), FRotator(0.0f, -90.0f, 0.0f), 1, ECivilianArchetype::CrouchedCalling, 70.0f });

	return Def;
}
