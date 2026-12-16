// Copyright Epic Games, Inc. All Rights Reserved.

#include "FireScenarioManager.h"
#include "Scenario_01_KitchenGrease.h"
#include "Scenario_02_ElectricalServerRoom.h"
#include "Scenario_03_GasLeakEmergency.h"
#include "Scenario_04_WarehouseChemical.h"
#include "Scenario_05_NightMultiVictim.h"
#include "FireMissionManager.h"
#include "FireActor.h"
#include "CivilianVictim.h"
#include "ElectricPanelActor.h"
#include "GasValveActor.h"
#include "EmergencyMedKitActor.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInterface.h"
#include "EngineUtils.h"

static const FName ScenarioPropTag(TEXT("FireScenarioProp"));

TArray<FScenarioDefinition> FFireScenarioManager::GetAllScenarios()
{
	TArray<FScenarioDefinition> List;
	List.Reserve(5);
	List.Add(FScenario_KitchenGrease::BuildDefinition());
	List.Add(FScenario_ElectricalServerRoom::BuildDefinition());
	List.Add(FScenario_GasLeakEmergency::BuildDefinition());
	List.Add(FScenario_WarehouseChemical::BuildDefinition());
	List.Add(FScenario_NightMultiVictim::BuildDefinition());
	return List;
}

FScenarioDefinition FFireScenarioManager::GetScenarioDefinition(EMissionScenario ScenarioId)
{
	switch (ScenarioId)
	{
	case EMissionScenario::ElectricalFire:    return FScenario_ElectricalServerRoom::BuildDefinition();
	case EMissionScenario::GasLeakEmergency:  return FScenario_GasLeakEmergency::BuildDefinition();
	case EMissionScenario::WarehouseChemical: return FScenario_WarehouseChemical::BuildDefinition();
	case EMissionScenario::NightMultiVictim:  return FScenario_NightMultiVictim::BuildDefinition();
	case EMissionScenario::KitchenFire:
	default:                                  return FScenario_KitchenGrease::BuildDefinition();
	}
}

void FFireScenarioManager::ApplyScenarioToWorld(UWorld* World, AFireMissionManager* MissionManager, EMissionScenario ScenarioId, EMissionDifficulty Difficulty)
{
	if (!World || !MissionManager)
	{
		return;
	}

	if (ScenarioId == EMissionScenario::Random)
	{
		const EMissionScenario Pool[] = {
			EMissionScenario::KitchenFire,
			EMissionScenario::ElectricalFire,
			EMissionScenario::GasLeakEmergency,
			EMissionScenario::WarehouseChemical,
			EMissionScenario::NightMultiVictim
		};
		ScenarioId = Pool[FMath::RandRange(0, 4)];
	}

	const FScenarioDefinition Def = GetScenarioDefinition(ScenarioId);

	// 1. Önceki senaryodan kalan prop, yangın ve kazazedeleri temizle
	TArray<AActor*> ActorsToDestroy;
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* A = *It;
		if (!A) continue;
		if (A->Tags.Contains(ScenarioPropTag) || A->IsA<AFireActor>() || A->IsA<ACivilianVictim>())
		{
			ActorsToDestroy.Add(A);
		}
	}
	for (AActor* A : ActorsToDestroy)
	{
		if (IsValid(A))
		{
			A->Destroy();
		}
	}

	// Zorluk çarpanları
	float TimeMult = 1.0f;
	float FireGrowthMult = 1.0f;
	float HazardCountdownMult = 1.0f;
	switch (Difficulty)
	{
	case EMissionDifficulty::Easy:
		TimeMult = 1.25f;
		FireGrowthMult = 0.70f;
		HazardCountdownMult = 1.45f;
		break;
	case EMissionDifficulty::Hard:
		TimeMult = 0.78f;
		FireGrowthMult = 1.38f;
		HazardCountdownMult = 0.72f;
		break;
	case EMissionDifficulty::Normal:
	default:
		break;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// 2. Senaryoya özel sahne assetlerini / proplarını yerleştir
	for (const FScenarioPropSpec& Spec : Def.SceneProps)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *Spec.MeshPath);
		if (!Mesh)
		{
			continue;
		}

		AStaticMeshActor* PropActor = World->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), Spec.Location, Spec.Rotation, SpawnParams);
		if (!PropActor)
		{
			continue;
		}

		PropActor->Tags.Add(ScenarioPropTag);
		PropActor->SetMobility(EComponentMobility::Movable);

		if (UStaticMeshComponent* SMC = PropActor->GetStaticMeshComponent())
		{
			SMC->SetMobility(EComponentMobility::Movable);
			SMC->SetStaticMesh(Mesh);
			SMC->SetWorldScale3D(Spec.Scale);

			if (!Spec.MaterialPath.IsEmpty())
			{
				if (UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, *Spec.MaterialPath))
				{
					SMC->SetMaterial(0, Mat);
				}
			}

			if (Spec.bBlockPlayer)
			{
				SMC->SetCollisionProfileName(TEXT("BlockAll"));
				SMC->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
			}
			else
			{
				SMC->SetCollisionProfileName(TEXT("NoCollision"));
				SMC->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			}

			if (Spec.bAttachLight)
			{
				UPointLightComponent* Light = NewObject<UPointLightComponent>(PropActor);
				Light->SetupAttachment(SMC);
				Light->SetRelativeLocation(Spec.LightOffset);
				Light->SetLightColor(Spec.LightColor);
				Light->IntensityUnits = ELightUnits::Candelas;
				Light->Intensity = FMath::Clamp(Spec.LightIntensity * 0.025f, 15.0f, 95.0f);
				Light->AttenuationRadius = Spec.LightRadius;
				Light->SetCastShadows(false);
				Light->RegisterComponent();
			}
		}
	}

	// 3. Senaryoya özel yangın odaklarını spawn et ve MissionManager'a kaydet
	MissionManager->TotalFires = 0;
	MissionManager->ExtinguishedFires = 0;

	for (const FScenarioFireSpec& FireSpec : Def.Fires)
	{
		AFireActor* NewFire = World->SpawnActor<AFireActor>(AFireActor::StaticClass(), FireSpec.Location, FRotator::ZeroRotator, SpawnParams);
		if (NewFire)
		{
			NewFire->FireClass = FireSpec.FireClass;
			NewFire->CurrentIntensity = FireSpec.InitialIntensity;
			NewFire->BurnGrowthRate = FireSpec.BurnGrowthRate * FireGrowthMult;
			NewFire->SetFireStage(FireSpec.InitialStage);
			MissionManager->RegisterFireActorSilent(NewFire);
		}
	}

	// 4. Senaryoya özel mahsur kazazedeleri spawn et ve MissionManager'a kaydet
	MissionManager->TotalCivilians = 0;
	MissionManager->RescuedCivilians = 0;

	for (const FScenarioVictimSpec& VicSpec : Def.Victims)
	{
		ACivilianVictim* Victim = World->SpawnActor<ACivilianVictim>(ACivilianVictim::StaticClass(), VicSpec.Location, VicSpec.Rotation, SpawnParams);
		if (Victim)
		{
			Victim->OutfitStyle = VicSpec.OutfitStyle;
			Victim->Archetype = VicSpec.Archetype;
			Victim->Consciousness = VicSpec.InitialConsciousness;
			Victim->ApplyCivilianClothing();
			MissionManager->RegisterCivilianVictim(Victim);
		}
	}

	// 5. Elektrik Şalteri, Doğalgaz Vanası ve İlk Yardım Çantasını senaryo konum ve sürelerine ayarla
	if (MissionManager->ElectricPanelActor)
	{
		MissionManager->ElectricPanelActor->SetActorLocationAndRotation(Def.ElectricPanelLocation, Def.ElectricPanelRotation);
		MissionManager->ElectricPanelActor->ElectricalFireDelaySeconds = Def.ElectricFireDelay * HazardCountdownMult;
		MissionManager->bElectricCut = MissionManager->ElectricPanelActor->bIsPowerCut;
	}

	if (MissionManager->GasValveActor)
	{
		MissionManager->GasValveActor->SetActorLocationAndRotation(Def.GasValveLocation, Def.GasValveRotation);
		MissionManager->GasValveActor->ExplosionCountdownSeconds = Def.GasExplosionCountdown * HazardCountdownMult;
		MissionManager->bGasCut = MissionManager->GasValveActor->bIsGasCut;
	}

	if (MissionManager->MedKitActor)
	{
		MissionManager->MedKitActor->SetActorLocation(Def.MedKitLocation);
		MissionManager->bMedKitDelivered = (MissionManager->MedKitActor->KitState == EMedKitState::Delivered);
	}

	// 6. Senaryo ışıklandırma & atmosferini uygula
	for (TActorIterator<ADirectionalLight> It(World); It; ++It)
	{
		if (UDirectionalLightComponent* DLC = It->GetComponentByClass<UDirectionalLightComponent>())
		{
			DLC->SetIntensity(Def.DirectionalLightIntensity);
		}
	}
	for (TActorIterator<ASkyLight> It(World); It; ++It)
	{
		if (USkyLightComponent* SLC = It->GetComponentByClass<USkyLightComponent>())
		{
			SLC->SetIntensity(Def.SkyLightIntensity);
		}
	}

	// 7. MissionManager metaverilerini güncelle
	MissionManager->ActiveScenario = ScenarioId;
	MissionManager->SelectedScenario = ScenarioId;
	MissionManager->Difficulty = Difficulty;
	MissionManager->MaxMissionTime = FMath::RoundToFloat(Def.DefaultMissionTime * TimeMult);
	MissionManager->ScenarioSmokeMultiplier = Def.SmokeDensityMultiplier;
	MissionManager->ActiveDispatchMessage = Def.DispatchRadioMessage;
	MissionManager->ElapsedTime = 0.0f;
	MissionManager->InitialTimer = 0.0f;
	MissionManager->bIsDispatchActive = false;

	UE_LOG(LogTemp, Warning, TEXT("SCENARIO LOADED: [%s] %s | Fires=%d | Civilians=%d | Props=%d | Time=%.0fs"),
		*Def.ShortCode, *Def.Title, MissionManager->TotalFires, MissionManager->TotalCivilians, Def.SceneProps.Num(), MissionManager->MaxMissionTime);
}
