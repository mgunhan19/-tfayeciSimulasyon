// Copyright Epic Games, Inc. All Rights Reserved.

#include "FireMissionManager.h"
#include "Engine/Engine.h"
#include "FireClassificationDataAsset.h"
#include "MissionPriorityDataAsset.h"
#include "FireActor.h"
#include "StructuralDebrisActor.h"
#include "AITrafficVehicleActor.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Scenarios/RescueCatActor.h"
#include "Scenarios/TrappedVehicleActor.h"
#include "Scenarios/ForestAnimalActor.h"
#include "Scenarios/TelescopicLadderActor.h"
#include "BreachDoorActor.h"
#include "FireGearLockerActor.h"
#include "PriorityGuidanceBeacon.h"
#include "EvacuationZone.h"
#include "Components/StaticMeshComponent.h"
#include "FlammableComponent.h"
#include "CivilianVictim.h"
#include "ElectricPanelActor.h"
#include "GasValveActor.h"
#include "EmergencyMedKitActor.h"
#include "FirefighterCharacter.h"
#include "FireExtinguisher.h"
#include "FireSceneBuilder.h"
#include "FireAudioHelper.h"
#include "FireGameplayDemoDirector.h"
#include "FireScenarioManager.h"
#include "FireSimGameInstance.h"
#include "Scenarios/ScenarioDataAsset.h"
#include "Scenarios/ScenarioIntroDirector.h"
#include "Scenarios/ShowcaseVideoRecorder.h"
#include "Misc/CommandLine.h"
#include "Scenarios/RescueCatActor.h"
#include "FireTruckVehicle.h"
#include "FireStationPole.h"
#include "DrawDebugHelpers.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/PackageName.h"
#include "GameFramework/GameModeBase.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/PointLight.h"
#include "Components/PointLightComponent.h"

AFireMissionManager::AFireMissionManager()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
}

void AFireMissionManager::BeginPlay()
{
	Super::BeginPlay();

	// Komut satırında -ShowcaseCapture=<KlipAdi> varsa motor içi 1080p vitrin kaydediciyi başlat
	if (GetWorld() && FParse::Param(FCommandLine::Get(), TEXT("ShowcaseCapture")) == false)
	{
		FString ShowcaseClip;
		if (FParse::Value(FCommandLine::Get(), TEXT("ShowcaseCapture="), ShowcaseClip) && !ShowcaseClip.IsEmpty())
		{
			FActorSpawnParameters RecParams;
			RecParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			GetWorld()->SpawnActor<AShowcaseVideoRecorder>(AShowcaseVideoRecorder::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, RecParams);
		}
	}

	// Sahnede henüz AFireSceneBuilder yoksa ve yangın/kazazede yoksa sahne oluşturucuyu spawn et
	bool bHasSceneBuilder = false;
	for (TActorIterator<AFireSceneBuilder> It(GetWorld()); It; ++It)
	{
		bHasSceneBuilder = true;
		break;
	}

	if (!bHasSceneBuilder)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		GetWorld()->SpawnActor<AFireSceneBuilder>(AFireSceneBuilder::StaticClass(), FVector(0.0f, 0.0f, 0.0f), FRotator::ZeroRotator, SpawnParams);
	}

	TotalFires = 0;
	ExtinguishedFires = 0;
	TotalCivilians = 0;
	RescuedCivilians = 0;

	// Sahnedeki tüm yangın odaklarını tara ve olaylarını dinle
	for (TActorIterator<AFireActor> It(GetWorld()); It; ++It)
	{
		TotalFires++;
		It->OnFireExtinguished.AddDynamic(this, &AFireMissionManager::HandleFireExtinguished);
	}

	// Sahnedeki tüm kazazedeleri tara ve olaylarını dinle
	for (TActorIterator<ACivilianVictim> It(GetWorld()); It; ++It)
	{
		TotalCivilians++;
		It->OnCivilianRescued.AddDynamic(this, &AFireMissionManager::HandleCivilianRescued);
	}

	// Yeni görev aktörlerini bağla
	for (TActorIterator<AElectricPanelActor> It(GetWorld()); It; ++It)
	{
		ElectricPanelActor = *It;
		bElectricCut = ElectricPanelActor->bIsPowerCut;
		break;
	}

	for (TActorIterator<AGasValveActor> It(GetWorld()); It; ++It)
	{
		GasValveActor = *It;
		bGasCut = GasValveActor->bIsGasCut;
		break;
	}

	// İlk yardım çantası tüm senaryolardan kaldırıldı: sahnede kalan varsa temizle
	TArray<AEmergencyMedKitActor*> OldMedKits;
	for (TActorIterator<AEmergencyMedKitActor> It(GetWorld()); It; ++It)
	{
		OldMedKits.Add(*It);
	}
	for (AEmergencyMedKitActor* MK : OldMedKits)
	{
		if (IsValid(MK)) MK->Destroy();
	}
	MedKitActor = nullptr;
	bMedKitDelivered = true;

	// Sahnedeki yanıcı apartman mobilyalarına malzeme bazlı yanıcı bileşen ekle
	InitializeFlammableSceneActors();

	// Sadece -AutoGameplayDemo komut satırı parametresiyle başlatıldığında menüyü atlayıp otomatik oynanış yönetmenini oluştur
	if (FParse::Param(FCommandLine::Get(), TEXT("AutoGameplayDemo")) && GetWorld())
	{
		ApplyScenarioAndDifficulty();
		MissionStatus = EMissionStatus::InProgress;
		FActorSpawnParameters DemoSpawnParams;
		DemoSpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		GetWorld()->SpawnActor<AFireGameplayDemoDirector>(AFireGameplayDemoDirector::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, DemoSpawnParams);
	}
	else if (GetWorld())
	{
		const FString MapName = UGameplayStatics::GetCurrentLevelName(GetWorld(), true);
		const FString Options = GetWorld()->GetAuthGameMode() ? GetWorld()->GetAuthGameMode()->OptionsString : FString();
		UFireSimGameInstance* GI = Cast<UFireSimGameInstance>(GetGameInstance());

		const bool bIsMenuMap = MapName.Equals(TEXT("Lvl_MainMenu"), ESearchCase::IgnoreCase)
			|| (MapName.Equals(TEXT("Lvl_ThirdPerson"), ESearchCase::IgnoreCase) && !UGameplayStatics::HasOption(Options, TEXT("Scenario")));

		if (!bIsMenuMap)
		{
			// 1. Aktif ScenarioDataAsset'i GameInstance'dan veya harita adından çöz
			if (GI)
			{
				ActiveScenarioData = GI->FindScenarioByMapName(MapName);
				if (!ActiveScenarioData && GI->ActiveScenarioAsset)
				{
					ActiveScenarioData = GI->ActiveScenarioAsset;
				}
				Difficulty = GI->SelectedDifficulty;
			}

			if (ActiveScenarioData)
			{
				ActiveScenario = ActiveScenarioData->ScenarioType;
				SelectedScenario = ActiveScenario;
				const float TimeMult = (Difficulty == EMissionDifficulty::Easy) ? 1.25f : ((Difficulty == EMissionDifficulty::Hard) ? 0.78f : 1.0f);
				MaxMissionTime = FMath::RoundToFloat(ActiveScenarioData->DefaultTimeLimitSeconds * TimeMult);
				ScenarioSmokeMultiplier = ActiveScenarioData->SmokeDensityMultiplier;
				ActiveDispatchMessage = ActiveScenarioData->DispatchRadioMessage.ToString();
				bRequiresCatRescue = ActiveScenarioData->bHasCatRescueObjective;
				bRequiresVehicleExtrication = ActiveScenarioData->bHasVehicleExtricationObjective;
			}
			else
			{
				// Harita adından aktif senaryoyu kesin olarak tanı
				if (MapName.Contains(TEXT("ForestWildfire"), ESearchCase::IgnoreCase)) ActiveScenario = EMissionScenario::ForestWildfire;
				else if (MapName.Contains(TEXT("CatRescue"), ESearchCase::IgnoreCase)) ActiveScenario = EMissionScenario::CatRescue;
				else if (MapName.Contains(TEXT("ApartmentFire"), ESearchCase::IgnoreCase)) ActiveScenario = EMissionScenario::ApartmentFire;
				else if (MapName.Contains(TEXT("TrafficAccident"), ESearchCase::IgnoreCase)) ActiveScenario = EMissionScenario::TrafficAccident;
				else if (MapName.Contains(TEXT("ChemicalFactory"), ESearchCase::IgnoreCase)) ActiveScenario = EMissionScenario::ChemicalFactory;
				else if (MapName.Contains(TEXT("Scenario02"))) ActiveScenario = EMissionScenario::ElectricalFire;
				else if (MapName.Contains(TEXT("Scenario03"))) ActiveScenario = EMissionScenario::GasLeakEmergency;
				else if (MapName.Contains(TEXT("Scenario04"))) ActiveScenario = EMissionScenario::WarehouseChemical;
				else if (MapName.Contains(TEXT("Scenario05"))) ActiveScenario = EMissionScenario::NightMultiVictim;
				else ActiveScenario = EMissionScenario::KitchenFire;
				SelectedScenario = ActiveScenario;
			}

			// Şehir & Otoyol senaryolarında sirene sağa çekip yol veren AI sivil trafik araçlarını yerleştir (Aşama 4)
			if (ActiveScenario == EMissionScenario::ApartmentFire ||
				ActiveScenario == EMissionScenario::TrafficAccident ||
				ActiveScenario == EMissionScenario::ChemicalFactory)
			{
				for (TActorIterator<AFireTruckVehicle> TruckIt(GetWorld()); TruckIt; ++TruckIt)
				{
					const FVector TruckLoc = TruckIt->GetActorLocation();
					const FVector ToScene = (IncidentLocation - TruckLoc).GetSafeNormal2D();
					const FVector RoadFwd = ToScene.IsNearlyZero() ? FVector::ForwardVector : ToScene;
					const FVector RoadRight = FVector::CrossProduct(FVector::UpVector, RoadFwd).GetSafeNormal();
					const float RoadDist = FVector::Dist2D(TruckLoc, IncidentLocation);

					if (RoadDist > 2200.0f)
					{
						const FLinearColor CarColors[2] = {
							FLinearColor(0.86f, 0.88f, 0.92f, 1.0f),
							FLinearColor(0.14f, 0.24f, 0.42f, 1.0f)
						};
						for (int32 c = 0; c < 2; ++c)
						{
							const float Along = FMath::Lerp(1100.0f, RoadDist * 0.65f, c * 0.65f);
							const FVector SpawnPos = TruckLoc + RoadFwd * Along + RoadRight * 260.0f + FVector(0.0f, 0.0f, 40.0f);
							FActorSpawnParameters TParams;
							TParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
							if (AAITrafficVehicleActor* Car = GetWorld()->SpawnActor<AAITrafficVehicleActor>(AAITrafficVehicleActor::StaticClass(), SpawnPos, RoadFwd.Rotation(), TParams))
							{
								Car->PaintColor = CarColors[c];
								Car->LanePatrolDistance = FMath::Max(3200.0f, RoadDist * 0.55f);
							}
						}
					}
					break;
				}
			}

			// Apartman / bina yangınlarında başlangıçta kilitli/sıkışmış giriş kapısını kur ve 3D yönlendirme ışığını hazırla
			SetupApartmentBreachDoor();
			EnsureGuidanceBeaconSpawned();

			// Senaryo kesinleştikten SONRA zorluk, yangın sınıfı ve öncelik listesini başlat!
			ApplyScenarioAndDifficulty();

			// 2. Her senaryo doğrudan istasyon nöbet odasında yataktan kalkma ve ihbar anından başlar!
			const bool bWantIntro = (GI && GI->bPlayIntroCinematic);
			if (bWantIntro && ActiveScenarioData)
			{
				MissionStatus = EMissionStatus::IntroCinematic;
				UGameplayStatics::SetGamePaused(GetWorld(), false);

				FActorSpawnParameters IntroParams;
				IntroParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				if (AScenarioIntroDirector* Director = GetWorld()->SpawnActor<AScenarioIntroDirector>(AScenarioIntroDirector::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, IntroParams))
				{
					Director->StartIntro(ActiveScenarioData, this);
				}
				else
				{
					FinishIntroCinematic();
				}
			}
			else
			{
				FinishIntroCinematic();
			}
		}
		else
		{
			// Ana Menü / Senaryo Seçim ekranı (canlı 3D arka plan çalışır durumda!)
			MissionStatus = EMissionStatus::SelectingScenario;
			if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
			{
				PC->SetIgnoreMoveInput(true);
				PC->SetIgnoreLookInput(true);
				PC->bShowMouseCursor = true;
				PC->SetInputMode(FInputModeGameAndUI());
			}
		}
	}

	// Tüm haritalarda (Ana Menü dahil) aşırı parlak ışıkları ve AutoExposure/Bloom pozlamasını dengeli seviyeye sabitle
	ApplyBalancedLightingAndExposure();
}

void AFireMissionManager::ApplyBalancedLightingAndExposure()
{
	UWorld* World = GetWorld();
	if (!World) return;

	// 1. Aşırı parlak PointLight aktörlerini göz yormayan fiziksel Candelas aralığına çek
	for (TActorIterator<APointLight> It(World); It; ++It)
	{
		UPointLightComponent* PLC = It->PointLightComponent;
		if (!PLC) continue;

#if WITH_EDITOR
		const FString Lbl = It->GetActorLabel();
#else
		const FString Lbl = It->GetName();
#endif
		// Eski 1000+ cd (lumen sanılarak girilmiş) ışıkları fiziksel candelas aralığına indirge
		if (PLC->Intensity > 220.0f)
		{
			const float Clamped = FMath::Clamp(PLC->Intensity * 0.045f, 32.0f, 135.0f);
			PLC->SetIntensityUnits(ELightUnits::Candelas);
			PLC->SetIntensity(Clamped);
		}
		else if (Lbl.StartsWith(TEXT("Light_")) && !Lbl.Contains(TEXT("Station")) && !Lbl.Contains(TEXT("Street")))
		{
			PLC->SetIntensity(FMath::Min(PLC->Intensity, 45.0f));
		}
	}

	// 2. Unbound PostProcessVolume üzerinde temiz EV100 AutoExposure + düşük Bloom ayarla
	if (!CachedPostProcess)
	{
		for (TActorIterator<APostProcessVolume> It(World); It; ++It)
		{
			CachedPostProcess = *It;
			break;
		}
	}
	if (!CachedPostProcess)
	{
		FActorSpawnParameters PPVParams;
		PPVParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		CachedPostProcess = World->SpawnActor<APostProcessVolume>(APostProcessVolume::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, PPVParams);
	}
	if (CachedPostProcess)
	{
		CachedPostProcess->bUnbound = true;
		FPostProcessSettings& Settings = CachedPostProcess->Settings;
		Settings.bOverride_AutoExposureMethod = true;
		Settings.AutoExposureMethod = EAutoExposureMethod::AEM_Histogram;
		Settings.bOverride_AutoExposureMinBrightness = true;
		Settings.AutoExposureMinBrightness = 0.45f;
		Settings.bOverride_AutoExposureMaxBrightness = true;
		Settings.AutoExposureMaxBrightness = 8.50f;
		Settings.bOverride_AutoExposureBias = true;
		Settings.AutoExposureBias = -0.35f;
		Settings.bOverride_BloomIntensity = true;
		Settings.BloomIntensity = 0.12f;
		Settings.bOverride_BloomThreshold = true;
		Settings.BloomThreshold = 1.85f;
	}
}

void AFireMissionManager::ApplyScenarioAndDifficulty()
{
	if (SelectedScenario == EMissionScenario::Random)
	{
		const int32 Pick = FMath::RandRange(0, 2);
		ActiveScenario = (Pick == 0) ? EMissionScenario::KitchenFire
			: ((Pick == 1) ? EMissionScenario::ElectricalFire : EMissionScenario::GasLeakEmergency);
	}
	else
	{
		ActiveScenario = SelectedScenario;
	}

	// Zorluk seviyesi çarpanları
	float FireGrowthMult = 1.0f;
	float HazardCountdownMult = 1.0f;
	switch (Difficulty)
	{
	case EMissionDifficulty::Easy:
		MaxMissionTime = 300.0f;
		FireGrowthMult = 0.70f;
		HazardCountdownMult = 1.45f;
		break;
	case EMissionDifficulty::Hard:
		MaxMissionTime = 180.0f;
		FireGrowthMult = 1.40f;
		HazardCountdownMult = 0.70f;
		break;
	case EMissionDifficulty::Normal:
	default:
		MaxMissionTime = 240.0f;
		FireGrowthMult = 1.0f;
		HazardCountdownMult = 1.0f;
		break;
	}

	// İhbar yangın sınıfı ve olay açıklamasını belirle
	if (ActiveScenarioData && !ActiveScenarioData->IncidentClassDescription.IsEmpty())
	{
		ActiveFireClass = ActiveScenarioData->PrimaryFireClass;
		ActiveIncidentClassDescription = ActiveScenarioData->IncidentClassDescription.ToString();
	}
	else
	{
		switch (ActiveScenario)
		{
		case EMissionScenario::KitchenFire:
			ActiveFireClass = EFireClass::ClassK_KitchenOil;
			ActiveIncidentClassDescription = TEXT("Mutfakta yağ yangını — SU sıçratır, [Q] ile KÖPÜK seçin!");
			break;
		case EMissionScenario::ElectricalFire:
			ActiveFireClass = EFireClass::ClassC_Electrical;
			ActiveIncidentClassDescription = TEXT("Trafo / elektrik panosu yangını — Önce elektriği kapatın!");
			break;
		case EMissionScenario::GasLeakEmergency:
			ActiveFireClass = EFireClass::ClassC_Gas;
			ActiveIncidentClassDescription = TEXT("Gaz kaçağı kaynaklı yangın — Önce ana gaz vanasını kapatın!");
			break;
		case EMissionScenario::TrafficAccident:
			ActiveFireClass = EFireClass::ClassB_Liquid;
			ActiveIncidentClassDescription = TEXT("Araç yakıt yangını (Sınıf B) — [Q] ile KÖPÜK kullanın!");
			break;
		case EMissionScenario::ChemicalFactory:
		case EMissionScenario::WarehouseChemical:
			ActiveFireClass = EFireClass::ClassD_MetalChemical;
			ActiveIncidentClassDescription = TEXT("Metal / kimyasal yangını — SU kullanmayın, KURU TOZ veya KÖPÜK seçin!");
			break;
		case EMissionScenario::ForestWildfire:
			ActiveFireClass = EFireClass::ClassA_Solid;
			ActiveIncidentClassDescription = TEXT("Orman / çalılık yangını (Sınıf A) — Basınçlı SU ile müdahale edin!");
			break;
		default:
			ActiveFireClass = EFireClass::ClassA_Solid;
			ActiveIncidentClassDescription = UFireClassificationDataAsset::GetSampleDispatchForClass(ActiveFireClass);
			break;
		}
	}

	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AFireActor> It(World); It; ++It)
		{
			It->BurnGrowthRate *= FireGrowthMult;

			if (ActiveScenario == EMissionScenario::KitchenFire)
			{
#if WITH_EDITOR
				const FString Lbl = It->GetActorLabel();
#else
				const FString Lbl = It->GetName();
#endif
				if (Lbl.Contains(TEXT("Kitchen"), ESearchCase::IgnoreCase))
				{
					It->FireClass = EFireClass::ClassK_KitchenOil;
					It->CurrentIntensity = 80.0f;
					It->SetFireStage(EFireStage::FullyDeveloped);
				}
			}
			else if (ActiveScenario == EMissionScenario::ElectricalFire)
			{
				It->FireClass = EFireClass::ClassC_Electrical;
			}
			else if (ActiveScenario == EMissionScenario::GasLeakEmergency)
			{
				It->FireClass = EFireClass::ClassC_Gas;
			}
			else if (ActiveScenario == EMissionScenario::TrafficAccident)
			{
				It->FireClass = EFireClass::ClassB_Liquid;
			}
			else if (ActiveScenario == EMissionScenario::ChemicalFactory || ActiveScenario == EMissionScenario::WarehouseChemical)
			{
				It->FireClass = EFireClass::ClassD_MetalChemical;
			}
		}

		if (GasValveActor)
		{
			GasValveActor->ExplosionCountdownSeconds *= HazardCountdownMult;
			if (ActiveScenario == EMissionScenario::GasLeakEmergency)
			{
				GasValveActor->ExplosionCountdownSeconds *= 0.65f;
			}
		}

		if (ElectricPanelActor)
		{
			ElectricPanelActor->ElectricalFireDelaySeconds *= HazardCountdownMult;
			if (ActiveScenario == EMissionScenario::ElectricalFire)
			{
				ElectricPanelActor->ElectricalFireDelaySeconds *= 0.65f;
			}
		}
	}

	// Zorluk seviyesine göre başlangıç rehber seviyesi:
	// Kolay & Normal -> Tam Rehber (0: 3D Ok + Işık Sütunu + Yer Ok İzi + HUD İşaretçi)
	// Zor -> Gerçekçi (1: Hedef Işığı + Telsiz + HUD Öncelik Listesi; [J] ile Uzman/Kapalı yapılabilir)
	GuidanceLevelIndex = (Difficulty == EMissionDifficulty::Hard) ? 1 : 0;
	InitializePriorityList();
}

FString AFireMissionManager::GetScenarioDisplayName() const
{
	if (ActiveScenarioData && !ActiveScenarioData->ScenarioName.IsEmpty())
	{
		return ActiveScenarioData->ScenarioName.ToString();
	}

	switch (ActiveScenario)
	{
	case EMissionScenario::ForestWildfire:    return TEXT("Orman Yangını — Dağ Yamacı");
	case EMissionScenario::CatRescue:         return TEXT("Ağaçtaki Kediyi Kurtarma");
	case EMissionScenario::ApartmentFire:     return TEXT("Apartman Dairesi Yangını");
	case EMissionScenario::TrafficAccident:   return TEXT("Trafik Kazası & Araç Yangını");
	case EMissionScenario::ChemicalFactory:   return TEXT("Fabrika Kimyasal Depo Yangını");
	case EMissionScenario::KitchenFire:       return TEXT("Mutfak Yağ Yangını");
	case EMissionScenario::ElectricalFire:    return TEXT("Elektrik Pano & Sunucu Odası");
	case EMissionScenario::GasLeakEmergency:  return TEXT("Doğalgaz Kaçağı & Patlama Riski");
	case EMissionScenario::WarehouseChemical: return TEXT("Depo & Atölye Kimyasal Yangını");
	case EMissionScenario::NightMultiVictim:  return TEXT("Gece Yoğun Duman & Çoklu Kurtarma");
	default:                                  return TEXT("Standart Yangın");
	}
}

void AFireMissionManager::FinishIntroCinematic()
{
	MissionStatus = EMissionStatus::InProgress;
	ElapsedTime = 0.0f;
	InitialTimer = 0.0f;
	bIsDispatchActive = false;
	bArrivedAtScene = false;
	DispatchCardTimer = 0.0f;
	ArrivalBannerTimer = 0.0f;
	OnMissionStateChanged.Broadcast(MissionStatus);

	// Olay yeri merkezini sahnedeki yangınlardan veya kediden otomatik hesapla
	if (GetWorld())
	{
		FVector SumLoc = FVector::ZeroVector;
		int32 Count = 0;
		for (TActorIterator<AFireActor> It(GetWorld()); It; ++It)
		{
			SumLoc += It->GetActorLocation();
			Count++;
		}
		if (Count == 0)
		{
			for (TActorIterator<ARescueCatActor> CatIt(GetWorld()); CatIt; ++CatIt)
			{
				SumLoc += CatIt->GetActorLocation();
				Count++;
			}
		}
		if (Count > 0)
		{
			IncidentLocation = SumLoc / (float)Count;
		}

		UGameplayStatics::SetGamePaused(GetWorld(), false);
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
		{
			PC->SetIgnoreMoveInput(false);
			PC->SetIgnoreLookInput(false);
			PC->bShowMouseCursor = false;
			PC->SetInputMode(FInputModeGameOnly());
		}

		// İstasyon direği alarm sayacını ihbar gecikmesiyle eşitle
		for (TActorIterator<AFireStationPole> PoleIt(GetWorld()); PoleIt; ++PoleIt)
		{
			PoleIt->bAlarmActive = false;
			PoleIt->InitialCountdown = DispatchDelay + 0.5f;
		}
	}
}

void AFireMissionManager::TriggerDispatchAlarm()
{
	if (bIsDispatchActive)
	{
		return;
	}

	bIsDispatchActive = true;
	DispatchCardTimer = 9.0f;

	if (UWorld* World = GetWorld())
	{
		if (USoundWave* AlarmSnd = UFireAudioHelper::GetStationAlarmSound())
		{
			UGameplayStatics::PlaySound2D(this, AlarmSnd, 1.35f * UFireAudioHelper::GetEffectiveVolume());
		}
		if (USoundWave* RadioSnd = UFireAudioHelper::GetRadioStaticSound())
		{
			UGameplayStatics::PlaySound2D(this, RadioSnd, 0.70f * UFireAudioHelper::GetEffectiveVolume());
		}

		// Tüm istasyon kayma direklerinin kırmızı alarm ışıklarını senkronize yak
		for (TActorIterator<AFireStationPole> PoleIt(World); PoleIt; ++PoleIt)
		{
			PoleIt->ActivateAlarm(false);
		}
	}

	const FString DispatchText = !ActiveDispatchMessage.IsEmpty()
		? ActiveDispatchMessage
		: FString::Printf(TEXT("🚨 [ACİL İHBAR GELDİ!] %s — Yataktan kalkın ([T]), direkten inin ([F]) ve olay yerine intikal edin!"), *GetScenarioDisplayName());

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(10, 8.0f, FColor::Red, DispatchText);
	}
}

float AFireMissionManager::GetDistanceToIncidentMeters() const
{
	if (!GetWorld()) return 0.0f;
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
	{
		if (APawn* P = PC->GetPawn())
		{
			return FVector::Dist2D(P->GetActorLocation(), IncidentLocation) * 0.01f;
		}
	}
	return 0.0f;
}

void AFireMissionManager::NotifyCatRescued()
{
	if (!bCatRescued)
	{
		bCatRescued = true;
		TotalScore += 1500;
		CheckMissionSuccess();
	}
}

void AFireMissionManager::NotifyVehicleDoorCut()
{
	if (!bVehicleDoorCut)
	{
		bVehicleDoorCut = true;
		TotalScore += 500;
		CheckMissionSuccess();
	}
}

void AFireMissionManager::StartSelectedScenario(EMissionScenario ChosenScenario, EMissionDifficulty ChosenDifficulty)
{
	if (!GetWorld())
	{
		return;
	}

	const FScenarioDefinition Def = FFireScenarioManager::GetScenarioDefinition(ChosenScenario);

	// Senaryoya ait ayrı .umap level dosyası mevcutsa doğrudan o leveli aç!
	if (!Def.LevelPath.IsEmpty() && FPackageName::DoesPackageExist(Def.LevelPath))
	{
		UGameplayStatics::SetGamePaused(GetWorld(), false);
		const FString TravelOptions = FString::Printf(TEXT("Scenario=%d?Difficulty=%d"), (int32)ChosenScenario, (int32)ChosenDifficulty);
		UGameplayStatics::OpenLevel(GetWorld(), FName(*Def.LevelPath), true, TravelOptions);
		return;
	}

	// Yedek (Fallback): Level henüz oluşturulmadıysa mevcut haritada runtime olarak kur
	FFireScenarioManager::ApplyScenarioToWorld(GetWorld(), this, ChosenScenario, ChosenDifficulty);

	MissionStatus = EMissionStatus::InProgress;
	OnMissionStateChanged.Broadcast(MissionStatus);

	UGameplayStatics::SetGamePaused(GetWorld(), false);

	if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
	{
		PC->SetIgnoreMoveInput(false);
		PC->SetIgnoreLookInput(false);
		PC->bShowMouseCursor = false;
		PC->SetInputMode(FInputModeGameOnly());
	}

	if (GEngine && !ActiveDispatchMessage.IsEmpty())
	{
		GEngine->AddOnScreenDebugMessage(90, 7.0f, FColor::Orange, ActiveDispatchMessage);
	}
}

void AFireMissionManager::RegisterFireActorSilent(AFireActor* NewFire)
{
	if (!NewFire)
	{
		return;
	}
	if (!NewFire->OnFireExtinguished.IsAlreadyBound(this, &AFireMissionManager::HandleFireExtinguished))
	{
		NewFire->OnFireExtinguished.AddDynamic(this, &AFireMissionManager::HandleFireExtinguished);
		TotalFires++;
	}
}

void AFireMissionManager::RegisterCivilianVictim(ACivilianVictim* Victim)
{
	if (!Victim)
	{
		return;
	}
	if (!Victim->OnCivilianRescued.IsAlreadyBound(this, &AFireMissionManager::HandleCivilianRescued))
	{
		Victim->OnCivilianRescued.AddDynamic(this, &AFireMissionManager::HandleCivilianRescued);
		TotalCivilians++;
	}
}

FString AFireMissionManager::GetDifficultyDisplayName() const
{
	switch (Difficulty)
	{
	case EMissionDifficulty::Easy:   return TEXT("Kolay");
	case EMissionDifficulty::Hard:   return TEXT("Zor");
	case EMissionDifficulty::Normal:
	default:                         return TEXT("Normal");
	}
}

FString AFireMissionManager::GetScoreGrade() const
{
	if (TotalScore >= 2200) return TEXT("S (Üstün Başarı)");
	if (TotalScore >= 1700) return TEXT("A (Çok İyi)");
	if (TotalScore >= 1200) return TEXT("B (İyi)");
	return TEXT("C (Geliştirilebilir)");
}

void AFireMissionManager::RegisterFireActor(AFireActor* NewFire)
{
	if (!NewFire)
	{
		return;
	}

	if (!NewFire->OnFireExtinguished.IsAlreadyBound(this, &AFireMissionManager::HandleFireExtinguished))
	{
		NewFire->OnFireExtinguished.AddDynamic(this, &AFireMissionManager::HandleFireExtinguished);
		TotalFires++;

		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Orange,
				FString::Printf(TEXT("🔥 UYARI: Yangın yakındaki mobilyaya sıçradı! (Aktif Hedef: %d / %d)"), ExtinguishedFires, TotalFires));
		}
	}
}

void AFireMissionManager::InitializeFlammableSceneActors()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
	{
		AStaticMeshActor* MeshActor = *It;
		if (!MeshActor || MeshActor->FindComponentByClass<UFlammableComponent>())
		{
			continue;
		}

		// Sadece apartman içi mobilya/kapı gibi etiketli yanıcı nesneleri hedefle
#if WITH_EDITOR
		const FString Label = MeshActor->GetActorLabel();
#else
		const FString Label = MeshActor->GetName();
#endif
		if (!Label.StartsWith(TEXT("Apt_")))
		{
			continue;
		}

		const EFlammableMaterialType MatType = UFlammableComponent::GuessMaterialFromActorName(Label);
		if (MatType == EFlammableMaterialType::NonFlammable)
		{
			continue;
		}

		UFlammableComponent* FlammableComp = NewObject<UFlammableComponent>(MeshActor, TEXT("AutoFlammableComponent"));
		if (FlammableComp)
		{
			FlammableComp->MaterialType = MatType;
			FlammableComp->bUseMaterialDefaults = true;
			FlammableComp->RegisterComponent();
		}
	}
}

void AFireMissionManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (MissionStatus == EMissionStatus::SelectingScenario || MissionStatus == EMissionStatus::IntroCinematic)
	{
		return;
	}

	// Merkez ihbar & olay yeri varış bildirim sayaçları + varış tetikleyicisi
	if (DispatchCardTimer > 0.0f) DispatchCardTimer = FMath::Max(0.0f, DispatchCardTimer - DeltaTime);
	if (ArrivalBannerTimer > 0.0f) ArrivalBannerTimer = FMath::Max(0.0f, ArrivalBannerTimer - DeltaTime);
	if (HUDWarningTimer > 0.0f) HUDWarningTimer = FMath::Max(0.0f, HUDWarningTimer - DeltaTime);
	if (CommanderRadioTimer > 0.0f) CommanderRadioTimer = FMath::Max(0.0f, CommanderRadioTimer - DeltaTime);

	// AŞAMA 2: Önceliklendirme & Kademeli Yönlendirme (Rehber) güncellemesi
	if (MissionStatus == EMissionStatus::InProgress)
	{
		if (!bPriorityListInitialized)
		{
			InitializePriorityList();
		}
		UpdatePriorityAndGuidance(DeltaTime);
	}

	if (!bArrivedAtScene && MissionStatus == EMissionStatus::InProgress)
	{
		const float DistCm = GetDistanceToIncidentMeters() * 100.0f;
		if (DistCm <= ArrivalRadiusCm)
		{
			bArrivedAtScene = true;
			ArrivalTimeSeconds = ElapsedTime;
			ArrivalBannerTimer = 5.5f;
			if (USoundWave* RadioSnd = UFireAudioHelper::GetRadioStaticSound())
			{
				UGameplayStatics::PlaySound2D(this, RadioSnd, 0.65f * UFireAudioHelper::GetEffectiveVolume(), 1.15f);
			}
			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(91, 6.0f, FColor::Emerald,
					TEXT("✅ [OLAY YERİNE ULAŞILDI!] Araçtan inin ([E]), hortumu ([R]) veya merdiveni ([K]) kullanın!"));
			}
		}
	}

	// Eğer başlangıçta sahne oluşturucu gecikmeli spawn olduysa listeyi senkronize et
	if (TotalFires == 0 || TotalCivilians == 0)
	{
		int32 FoundFires = 0;
		for (TActorIterator<AFireActor> It(GetWorld()); It; ++It)
		{
			FoundFires++;
			if (!It->OnFireExtinguished.IsAlreadyBound(this, &AFireMissionManager::HandleFireExtinguished))
			{
				It->OnFireExtinguished.AddDynamic(this, &AFireMissionManager::HandleFireExtinguished);
			}
		}
		if (FoundFires > TotalFires)
		{
			TotalFires = FoundFires;
		}

		int32 FoundCivilians = 0;
		for (TActorIterator<ACivilianVictim> It(GetWorld()); It; ++It)
		{
			FoundCivilians++;
			if (!It->OnCivilianRescued.IsAlreadyBound(this, &AFireMissionManager::HandleCivilianRescued))
			{
				It->OnCivilianRescued.AddDynamic(this, &AFireMissionManager::HandleCivilianRescued);
			}
		}
		if (FoundCivilians > TotalCivilians)
		{
			TotalCivilians = FoundCivilians;
		}
	}

	if (MissionStatus == EMissionStatus::Victory || MissionStatus == EMissionStatus::Failed)
	{
		if (IsValid(GuidanceBeacon))
		{
			GuidanceBeacon->UpdateBeaconState(false, FVector::ZeroVector, ActiveGuidanceColor, false, FVector::ZeroVector);
		}
	}

	if (MissionStatus == EMissionStatus::Victory)
	{
		const int32 Minutes = FMath::RoundToInt(ElapsedTime) / 60;
		const int32 Seconds = FMath::RoundToInt(ElapsedTime) % 60;

		const FString VictoryMsg = FString::Printf(
			TEXT("═══════════════════════════════════════════════════════════════════════════════════════\n")
			TEXT("  🎉🏆 [GÖREV BAŞARIYLA TAMAMLANDI - BİTTİ! TEBRİKLER!] 🏆🎉\n")
			TEXT("───────────────────────────────────────────────────────────────────────────────────────\n")
			TEXT("  🔥 Söndürülen Yangın Odakları      : %d / %d  [%%100 SÖNDÜRÜLDÜ]\n")
			TEXT("  💨 Ev İçi Duman Tahliyesi          : %%0  [TAMAMEN TEMİZLENDİ]\n")
			TEXT("  🚑 Kurtarılan Kazazedeler          : %d / %d  [HER İKİ SİVİL DE AMBULANSTA GÜVENDE]\n")
			TEXT("  ⚡ Ana Elektrik Şalteri            : [KESİLDİ - ELEKTRİK GÜVENLİĞİ SAĞLANDI]\n")
			TEXT("  🎛️ Ana Doğalgaz Vanası             : [KAPATILDI - PATLAMA RİSKİ ÖNLENDİ]\n")
			TEXT("  📦 Acil Medikal İlk Yardım Çantası : [AMBULANS EKİBİNE TESLİM EDİLDİ]\n")
			TEXT("  ⏱️ Toplam Operasyon Süresi        : %02d:%02d\n")
			TEXT("───────────────────────────────────────────────────────────────────────────────────────\n")
			TEXT("  👏 HARİKA BİR KURTARMA OPERASYONU YÖNETTİNİZ! EV VE TÜM CANLAR KURTARILDI!\n")
			TEXT("═══════════════════════════════════════════════════════════════════════════════════════"),
			ExtinguishedFires, TotalFires,
			RescuedCivilians, TotalCivilians,
			Minutes, Seconds
		);
	}
	else if (MissionStatus == EMissionStatus::InProgress)
	{
		// 1. Simülasyon Başlangıcı: Yatakta kısa nöbet anı -> İhbar alarmı çalar ve görev başlar!
		if (!bIsDispatchActive)
		{
			InitialTimer += DeltaTime;
			if (InitialTimer < DispatchDelay)
			{
				return;
			}

			TriggerDispatchAlarm();
		}

		ElapsedTime += DeltaTime;

		// Dinamik Duman & Isı Post-Process + Yapısal Çatırdama Güncellemesi
		UpdateDynamicSmoke(DeltaTime);
		UpdateStructuralCreaks(DeltaTime);
		UpdateChemicalBLEVE(DeltaTime);

		// Oyuncu Sağlık veya Oksijen sıfırlandığında görevi hemen kaybet ve Yeniden Başlama ekranını aç!
		if (AFirefighterCharacter* Player = Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0)))
		{
			if (Player->Health <= 0.0f)
			{
				TriggerMissionFailure(TEXT("SAGLIK SIFIRLANDI! Asiri isi ve alev maruziyeti nedeniyle personel devre disi kaldi."));
				return;
			}
			if (Player->OxygenPercent <= 0.0f)
			{
				TriggerMissionFailure(TEXT("OKSIJEN REZERVI TUKENDI! SCBA tupu bosaldi, operasyon durduruldu."));
				return;
			}
		}

		if (ElapsedTime >= MaxMissionTime)
		{
			TriggerMissionFailure(TEXT("OPERASYON SURESI DOLDU! Yanginlar zamaninda kontrol altina alinamadi."));
			return;
		}
	}
}

void AFireMissionManager::TriggerMissionFailure(const FString& Reason)
{
	if (MissionStatus == EMissionStatus::Failed || MissionStatus == EMissionStatus::Victory)
	{
		return;
	}

	FailureReason = Reason;
	MissionStatus = EMissionStatus::Failed;
	OnMissionStateChanged.Broadcast(MissionStatus);

	if (AFirefighterCharacter* Player = Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0)))
	{
		Player->StopExtinguishAction();
	}

	UGameplayStatics::SetGamePaused(GetWorld(), true);
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
	{
		PC->SetIgnoreMoveInput(true);
		PC->SetIgnoreLookInput(true);
		PC->bShowMouseCursor = true;
		PC->SetInputMode(FInputModeGameAndUI());
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(11, 10.0f, FColor::Red, FString::Printf(TEXT("❌ OPERASYON BAŞARISIZ: %s"), *Reason));
	}
}

void AFireMissionManager::RestartCurrentScenario()
{
	if (!GetWorld()) return;
	UGameplayStatics::SetGamePaused(GetWorld(), false);

	if (UFireSimGameInstance* GI = Cast<UFireSimGameInstance>(GetGameInstance()))
	{
		if (ActiveScenarioData)
		{
			GI->SelectAndLaunchScenario(ActiveScenarioData, Difficulty);
			return;
		}
	}

	FString MapName = GetWorld()->GetMapName();
	MapName.RemoveFromStart(GetWorld()->StreamingLevelsPrefix);
	UGameplayStatics::OpenLevel(GetWorld(), FName(*MapName));
}

void AFireMissionManager::HandleFireExtinguished(AFireActor* ExtinguishedFire)
{
	ExtinguishedFires++;
	TotalScore += 200;
	CurrentSmokePercent = GetSmokePercentage();

	if (GEngine)
	{
		if (ExtinguishedFires >= TotalFires || CurrentSmokePercent <= 0.01f)
		{
			GEngine->AddOnScreenDebugMessage(8, 7.0f, FColor::Emerald,
				TEXT("✨ SON YANGIN SÖNDÜRÜLDÜ! Evdeki tüm duman tamamen bitti ve hava temizlendi!"));
		}
		else
		{
			GEngine->AddOnScreenDebugMessage(8, 4.0f, FColor::Cyan,
				FString::Printf(TEXT("💨 Yangın söndürüldü! Duman azalıyor... Kalan Duman: %%%.0f"), CurrentSmokePercent));
		}
	}

	CheckMissionSuccess();
}

void AFireMissionManager::HandleCivilianRescued(ACivilianVictim* RescuedVictim)
{
	RescuedCivilians++;
	TotalScore += RescuedVictim ? RescuedVictim->GetRescueScoreValue() : 300;
	CheckMissionSuccess();
}

void AFireMissionManager::HandleElectricCut()
{
	if (!bElectricCut)
	{
		TotalScore += 150;
	}
	bElectricCut = true;
	CheckMissionSuccess();
}

void AFireMissionManager::HandleGasCut()
{
	if (!bGasCut)
	{
		TotalScore += 150;
	}
	bGasCut = true;
	CheckMissionSuccess();
}

void AFireMissionManager::HandleMedKitDelivered()
{
	if (!bMedKitDelivered)
	{
		TotalScore += 150;
	}
	bMedKitDelivered = true;
	CheckMissionSuccess();
}

void AFireMissionManager::HandleEntryDoorBreached()
{
	if (!bEntryDoorBreached)
	{
		TotalScore += 120;
	}
	bEntryDoorBreached = true;
	ShowHUDWarning(
		TEXT("🚪 KAPI AÇILDI! Şimdi ÖNCE giriş holündeki ANA ELEKTRİK ŞALTERİNİ [E] ile kapatın!"),
		4.2f, FLinearColor(1.0f, 0.88f, 0.15f, 1.0f));
}

void AFireMissionManager::ShowHUDWarning(const FString& Message, float Duration, FLinearColor Color)
{
	HUDWarningMessage = Message;
	HUDWarningTimer = FMath::Max(HUDWarningTimer, Duration);
	HUDWarningColor = Color;
}

void AFireMissionManager::RecordWrongAgentMistake(const FString& WarningMessage, int32 ScorePenalty)
{
	WrongAgentMistakeCount++;
	TotalScore = FMath::Max(0, TotalScore - ScorePenalty);
	ShowHUDWarning(WarningMessage, 4.0f, FLinearColor(1.0f, 0.16f, 0.10f, 1.0f));
}

void AFireMissionManager::CheckMissionSuccess()
{
	// Canlı dünyadaki tüm yangın odaklarını doğrudan doğrula — 1 tane bile aktif alev varken görev ASLA bitmez!
	int32 LiveTotalFires = 0;
	int32 LiveExtinguishedFires = 0;
	if (GetWorld())
	{
		for (TActorIterator<AFireActor> It(GetWorld()); It; ++It)
		{
			LiveTotalFires++;
			if (It->IsExtinguished())
			{
				LiveExtinguishedFires++;
			}
		}
	}
	if (LiveTotalFires > 0)
	{
		TotalFires = LiveTotalFires;
		ExtinguishedFires = LiveExtinguishedFires;
	}

	const bool bAllFiresOut = (LiveTotalFires == 0 || LiveExtinguishedFires >= LiveTotalFires);
	const bool bAllCiviliansSaved = (TotalCivilians == 0 || RescuedCivilians >= TotalCivilians);
	const bool bElectricDone = (ElectricPanelActor == nullptr || bElectricCut);
	const bool bGasDone = (GasValveActor == nullptr || bGasCut);
	const bool bMedKitDone = true; // İlk yardım çantası görevi kaldırıldı
	const bool bCatDone = (!bRequiresCatRescue || bCatRescued);
	const bool bExtricationDone = (!bRequiresVehicleExtrication || bVehicleDoorCut);

	if (bAllFiresOut && bAllCiviliansSaved && bElectricDone && bGasDone && bMedKitDone && bCatDone && bExtricationDone)
	{
		// Kalan süre bonusu + gaz/elektrik patlamadıysa güvenlik bonusu
		const int32 RemSec = FMath::Max(0, FMath::RoundToInt(MaxMissionTime - ElapsedTime));
		TotalScore += RemSec * 3;
		if (GasValveActor && !GasValveActor->bHasExploded) TotalScore += 150;
		if (ElectricPanelActor && !ElectricPanelActor->bHasTriggeredElectricalFire) TotalScore += 150;

		if (UFireSimGameInstance* GI = Cast<UFireSimGameInstance>(GetGameInstance()))
		{
			const FName ScId = ActiveScenarioData ? ActiveScenarioData->ScenarioId : FName(*GetScenarioDisplayName());
			GI->RecordMissionResult(ScId, TotalScore, ElapsedTime);
		}

		MissionStatus = EMissionStatus::Victory;
		OnMissionStateChanged.Broadcast(MissionStatus);

		// Oyuncunun söndürücüsünü durdur
		if (AFirefighterCharacter* Player = Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0)))
		{
			Player->StopExtinguishAction();
		}

		// Oyun sonu: Ekranın ortasında zafer paneli çıkarken oyun içi dünyadaki her şeyi dondur / durdur!
		UGameplayStatics::SetGamePaused(GetWorld(), true);

		if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
		{
			PC->SetIgnoreMoveInput(true);
			PC->SetIgnoreLookInput(true);
			PC->bShowMouseCursor = true;
			PC->SetInputMode(FInputModeGameAndUI());
		}
	}
}

void AFireMissionManager::DisplayHUD(float DeltaTime)
{
	if (!GEngine)
	{
		return;
	}

	float OxygenVal = 100.0f;
	float ExtinguisherVal = 100.0f;
	FString VictimStatusStr = TEXT("⚠️ 2 Kazazede Mahsur (Biri Yatakta, Biri Salonda) [E ile Koluna Gir]");

	AFirefighterCharacter* Firefighter = Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));
	if (Firefighter)
	{
		OxygenVal = Firefighter->OxygenPercent;

		if (Firefighter->EquippedExtinguisher)
		{
			ExtinguisherVal = Firefighter->EquippedExtinguisher->CurrentCapacity;
		}

		if (Firefighter->AssistedVictim)
		{
			VictimStatusStr = TEXT("🏃 Kazazede Taşınıyor -> DIŞARIDAKİ AMBULANSA GÖTÜR");
		}
		else if (RescuedCivilians == 0)
		{
			VictimStatusStr = TEXT("⚠️ 2 Kazazede Mahsur (Biri Yatakta, Biri Salonda) [E ile Koluna Gir]");
		}
		else if (RescuedCivilians == 1)
		{
			VictimStatusStr = TEXT("⚠️ 1 Kazazede Kurtarıldı, 1 Kazazede Daha Evde Mahsur!");
		}
		else if (RescuedCivilians >= TotalCivilians && TotalCivilians > 0)
		{
			VictimStatusStr = TEXT("✅ Her İki Kazazede de Ambulansta Güvende!");
		}
	}

	const int32 RemainingSeconds = FMath::Max(0, FMath::RoundToInt(MaxMissionTime - ElapsedTime));
	const int32 ExtinguishPct = FMath::RoundToInt(GetExtinguishPercentage());
	const int32 OxygenInt = FMath::RoundToInt(OxygenVal);
	const int32 Minutes = RemainingSeconds / 60;
	const int32 Seconds = RemainingSeconds % 60;

	const float SmokePct = GetSmokePercentage();
	const FString SmokeStatusStr = (SmokePct <= 0.01f)
		? TEXT("0%  [TÜM DUMAN TAHLİYE OLDU!]")
		: FString::Printf(TEXT("%%%.0f  [Yangın Söndükçe Azalır]"), SmokePct);

	const FString ElectricStr = bElectricCut ? TEXT("✅ KESİLDİ - GÜVENLİ") : TEXT("⚠️ AÇIK - KESİLMELİ [Giriş Holü]");
	const FString GasStr = bGasCut ? TEXT("✅ KAPATILDI - GÜVENLİ") : TEXT("⚠️ AÇIK - PATLAMA RİSKİ [Mutfak]");
	const FString MedKitStr = bMedKitDelivered ? TEXT("✅ AMBULANSA TESLİM EDİLDİ") : (Firefighter && Firefighter->CarriedMedKit ? TEXT("🏃 TAŞINIYOR -> Ambulansa") : TEXT("⚠️ EVDE [Al -> Ambulansa Götür]"));

	const FString HudText = FString::Printf(
		TEXT("═══════════════════════════════════════════════════════════\n")
		TEXT(" 🚒 İTFAİYE İLK MÜDAHALE & KURTARMA OPERASYONU\n")
		TEXT("───────────────────────────────────────────────────────────\n")
		TEXT(" 🔥 Söndürülen Yangın : %d / %d  (%%%d)\n")
		TEXT(" 💨 Kalan Duman       : %s\n")
		TEXT(" 🚑 Kurtarılan Sivil  : %d / %d  [Hedef: Dışarıdaki Ambulans]\n")
		TEXT(" ⚡ Ana Şalter        : %s\n")
		TEXT(" 🎛️ Doğalgaz Vanası   : %s\n")
		TEXT(" 📦 İlk Yardım Çantası: %s\n")
		TEXT("───────────────────────────────────────────────────────────\n")
		TEXT(" 🧯 Yangın Söndürücü  : %.1f kg / 100 kg  [R: Doldur]\n")
		TEXT(" 🫁 SCBA Oksijen      : %%%d\n")
		TEXT(" ⏱️ Kalan Süre        : %02d:%02d\n")
		TEXT("═══════════════════════════════════════════════════════════"),
		ExtinguishedFires, TotalFires, ExtinguishPct,
		*SmokeStatusStr,
		RescuedCivilians, TotalCivilians,
		*ElectricStr,
		*GasStr,
		*MedKitStr,
		ExtinguisherVal,
		OxygenInt,
		Minutes, Seconds
	);

	FColor HudColor = FColor::Cyan;
	if (OxygenVal < 25.0f || ExtinguisherVal < 15.0f)
	{
		HudColor = FColor::Red;
	}
	else if (OxygenVal < 50.0f || ExtinguisherVal < 35.0f)
	{
		HudColor = FColor::Yellow;
	}
}

float AFireMissionManager::GetSmokePercentage() const
{
	if (TotalFires == 0 || ExtinguishedFires >= TotalFires)
	{
		return 0.0f;
	}

	float TotalCurrentIntensity = 0.0f;
	float TotalPossibleIntensity = (float)TotalFires * 100.0f;

	if (GetWorld())
	{
		for (TActorIterator<AFireActor> It(GetWorld()); It; ++It)
		{
			if (It->FireState != EFireState::Extinguished)
			{
				TotalCurrentIntensity += FMath::Clamp(It->CurrentIntensity, 0.0f, 100.0f);
			}
		}
	}

	const float Ratio = (TotalPossibleIntensity > 0.0f) ? (TotalCurrentIntensity / TotalPossibleIntensity) : 0.0f;
	const float VentFactor = FMath::Clamp(1.0f - VentilationSmokeReduction, 0.35f, 1.0f);
	return FMath::Clamp(Ratio * 100.0f * VentFactor, 0.0f, 100.0f);
}

void AFireMissionManager::RegisterVentilationOpening(const FVector& WindowLocation)
{
	BrokenWindowsCount++;
	VentilationSmokeReduction = FMath::Clamp(VentilationSmokeReduction + 0.22f, 0.0f, 0.55f);

	int32 FueledFires = 0;
	if (GetWorld())
	{
		for (TActorIterator<AFireActor> It(GetWorld()); It; ++It)
		{
			if (!It->IsExtinguished() && !It->IsSmoldering())
			{
				const float Dist = FVector::Dist(It->GetActorLocation(), WindowLocation);
				if (Dist < 1500.0f)
				{
					// Aktif ve kontrol altına alınmamış alevler taze oksijenle beslenir!
					if (It->CurrentIntensity > 35.0f && It->FireState == EFireState::Active)
					{
						It->VentilationOxygenBoost = FMath::Max(It->VentilationOxygenBoost, 1.38f);
						FueledFires++;
					}
					// Kapalı oda basıncı tahliye olduğu için Backdraft riski düşer
					if (It->bIsEnclosedRoom)
					{
						It->RoomOxygenLevel = FMath::Min(100.0f, It->RoomOxygenLevel + 35.0f);
						It->bGasCooledSafely = true;
					}
				}
			}
		}
	}

	if (FueledFires > 0)
	{
		ShowHUDWarning(
			TEXT("⚠️ HAVALANDIRMA RİSKİ: Duman tahliye oluyor AMA taze oksijen alevleri besliyor! Hemen su/sis sıkın!"),
			4.5f, FLinearColor(1.0f, 0.55f, 0.10f, 1.0f));
	}
	else
	{
		TotalScore += 50;
		ShowHUDWarning(
			TEXT("💨 TAKTİK HAVALANDIRMA BAŞARILI (+50): Duman tahliyesi hızlandı, görüş açılıyor!"),
			4.0f, FLinearColor(0.20f, 0.88f, 1.0f, 1.0f));
	}
}

void AFireMissionManager::UpdateDynamicSmoke(float DeltaTime)
{
	CurrentSmokePercent = GetSmokePercentage();
	const float SmokeRatio = CurrentSmokePercent / 100.0f; // 1.0 -> 0.0

	// 1. ExponentialHeightFog: Odada siyah sis/karanlık birikimini önlemek için temiz ve kapalı tutulur
	if (!CachedFogComp && GetWorld())
	{
		for (TActorIterator<AExponentialHeightFog> It(GetWorld()); It; ++It)
		{
			CachedFogComp = It->GetComponent();
			if (CachedFogComp)
			{
				CachedFogComp->SetVolumetricFog(false);
				CachedFogComp->SetFogDensity(0.0f);
				CachedFogComp->SetVisibility(false);
				if (CachedFogComp->GetOwner())
				{
					CachedFogComp->GetOwner()->SetActorHiddenInGame(true);
				}
				break;
			}
		}
	}

	if (CachedFogComp)
	{
		CachedFogComp->SetFogDensity(0.0f);
		CachedFogComp->SetVisibility(false);
	}

	// 2. PostProcess Volume Duman Kararması (Vignette) Güncellemesi
	if (!CachedPostProcess && GetWorld())
	{
		for (TActorIterator<APostProcessVolume> It(GetWorld()); It; ++It)
		{
			CachedPostProcess = *It;
			break;
		}
	}

	if (CachedPostProcess)
	{
		FPostProcessSettings& Settings = CachedPostProcess->Settings;

		// Dengeli EV100 pozlama ve düşük Bloom (aşırı parlama ve beyaz patlamayı kesin olarak önler)
		Settings.bOverride_AutoExposureMethod = true;
		Settings.AutoExposureMethod = EAutoExposureMethod::AEM_Histogram;
		Settings.bOverride_AutoExposureMinBrightness = true;
		Settings.AutoExposureMinBrightness = 0.45f;
		Settings.bOverride_AutoExposureMaxBrightness = true;
		Settings.AutoExposureMaxBrightness = 8.50f;
		Settings.bOverride_AutoExposureBias = true;
		Settings.AutoExposureBias = -0.35f;
		Settings.bOverride_BloomIntensity = true;
		Settings.BloomIntensity = 0.12f;
		Settings.bOverride_BloomThreshold = true;
		Settings.BloomThreshold = 1.85f;

		Settings.bOverride_VignetteIntensity = true;

		// İtfaiyeci vücut ısısı yükseldiğinde ısı dalgalanması / kenar kızarıklığı + duman görüş daralması
		float HeatPulse = 0.0f;
		if (AFirefighterCharacter* FF = Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0)))
		{
			if (!FF->bIsThermalVisionActive && FF->BodyTemperature > 46.0f)
			{
				HeatPulse = FMath::Clamp((FF->BodyTemperature - 46.0f) / 30.0f, 0.0f, 1.0f);
				Settings.bOverride_SceneFringeIntensity = true;
				Settings.SceneFringeIntensity = HeatPulse * 1.8f;
				Settings.bOverride_BloomIntensity = true;
				Settings.BloomIntensity = 0.20f + (HeatPulse * 0.35f);
			}
			else if (!FF->bIsThermalVisionActive)
			{
				Settings.bOverride_SceneFringeIntensity = false;
				Settings.bOverride_BloomIntensity = true;
				Settings.BloomIntensity = 0.12f;
			}
		}

		// Kenar kararmasını çok hafif tutarak iç mekanların karanlık/siyah görünmesini önle
		Settings.VignetteIntensity = FMath::Clamp(0.12f * HeatPulse, 0.0f, 0.14f);
	}
}

void AFireMissionManager::UpdateStructuralCreaks(float DeltaTime)
{
	if (!GetWorld())
	{
		return;
	}

	// 1. Tam gelişmiş iç mekan yangınları yapısal bütünlüğü aşındırır
	AFireActor* WorstIndoorFire = nullptr;
	int32 FullyDevIndoorCount = 0;
	for (TActorIterator<AFireActor> It(GetWorld()); It; ++It)
	{
		if (!It->IsExtinguished() && !It->IsSmoldering() && It->FireStage == EFireStage::FullyDeveloped)
		{
			// Açık hava orman yangını değil (tavanı olan iç mekan yangını)
			if (ActiveScenario != EMissionScenario::ForestWildfire && ActiveScenario != EMissionScenario::TrafficAccident && ActiveScenario != EMissionScenario::CatRescue)
			{
				FullyDevIndoorCount++;
				if (!WorstIndoorFire || It->CurrentIntensity > WorstIndoorFire->CurrentIntensity)
				{
					WorstIndoorFire = *It;
				}
			}
		}
	}

	if (FullyDevIndoorCount > 0 && WorstIndoorFire)
	{
		const float ErosionRate = FMath::Min(1.35f, 0.48f * static_cast<float>(FullyDevIndoorCount));
		StructuralIntegrityPercent = FMath::Max(0.0f, StructuralIntegrityPercent - ErosionRate * DeltaTime);

		// Yapısal bütünlük yalnızca uyarı olarak bildirilir; dev siyah enkaz/kaya kütleleri (AStructuralDebrisActor) spawn edilmez
		const float Thresholds[3] = { 70.0f, 45.0f, 20.0f };
		if (CollapseStagesTriggered < 3 && StructuralIntegrityPercent <= Thresholds[CollapseStagesTriggered])
		{
			CollapseStagesTriggered++;
			ShowHUDWarning(
				FString::Printf(TEXT("YAPISAL UYARI! Yapisal Butunluk: %%%.0f - Yangini hizla kontrol altina alin!"), StructuralIntegrityPercent),
				3.5f, FLinearColor(1.0f, 0.45f, 0.08f, 1.0f));
		}
	}

	// 2. Periyodik yapısal çatırdama sesi
	StructuralCreakTimer -= DeltaTime;
	if (StructuralCreakTimer > 0.0f)
	{
		return;
	}

	StructuralCreakTimer = FMath::FRandRange(StructuralCreakInterval * 0.7f, StructuralCreakInterval * 1.3f);

	if (WorstIndoorFire)
	{
		UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetStructureCreakSound(),
			WorstIndoorFire->GetActorLocation() + FVector(0, 0, 180.0f), 0.85f * UFireAudioHelper::GetEffectiveVolume(), FMath::FRandRange(0.88f, 1.12f));
	}
}

void AFireMissionManager::UpdateChemicalBLEVE(float DeltaTime)
{
	if (!GetWorld())
	{
		return;
	}
	if (ActiveScenario != EMissionScenario::ChemicalFactory && ActiveScenario != EMissionScenario::WarehouseChemical)
	{
		BLEVEPressurePercent = 0.0f;
		return;
	}

	// Kimyasal fabrika / depoda yoğun yanan alevler solvent varillerinde BLEVE basıncı biriktirir
	AFireActor* HottestChemFire = nullptr;
	int32 IntenseChemFires = 0;
	for (TActorIterator<AFireActor> It(GetWorld()); It; ++It)
	{
		if (!It->IsExtinguished() && !It->IsSmoldering() && It->CurrentIntensity > 52.0f)
		{
			IntenseChemFires++;
			if (!HottestChemFire || It->CurrentIntensity > HottestChemFire->CurrentIntensity)
			{
				HottestChemFire = *It;
			}
		}
	}

	if (IntenseChemFires > 0 && HottestChemFire)
	{
		const float PressureGain = FMath::Min(2.4f, 0.72f * static_cast<float>(IntenseChemFires));
		BLEVEPressurePercent = FMath::Clamp(BLEVEPressurePercent + PressureGain * DeltaTime, 0.0f, 100.0f);

		// %60 üzerinde yüksek frekanslı tahliye valfi ıslığı uyarısı!
		if (BLEVEPressurePercent >= 60.0f)
		{
			BLEVEValveHissTimer -= DeltaTime;
			if (BLEVEValveHissTimer <= 0.0f)
			{
				BLEVEValveHissTimer = FMath::Lerp(4.2f, 1.4f, (BLEVEPressurePercent - 60.0f) / 40.0f);
				UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetFireSizzleSound(),
					HottestChemFire->GetActorLocation(), 1.15f * UFireAudioHelper::GetEffectiveVolume(), 1.65f);
			}
		}

		// %100'e ulaşırsa gerçek BLEVE varil patlaması!
		if (BLEVEPressurePercent >= 100.0f)
		{
			BLEVEExplosionsCount++;
			BLEVEPressurePercent = 30.0f;
			const FVector BlastLoc = HottestChemFire->GetActorLocation();

			if (UNiagaraSystem* BlastSys = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FireSimulation/VFX/NS_Fire_Sparks.NS_Fire_Sparks")))
			{
				UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), BlastSys, BlastLoc + FVector(0, 0, 80.0f), FRotator::ZeroRotator, FVector(2.8f), true, true);
			}
			UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetGasExplosionSound(), BlastLoc, 1.4f * UFireAudioHelper::GetEffectiveVolume(), 0.90f);

			if (AFirefighterCharacter* FF = Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0)))
			{
				const float D = FVector::Dist(FF->GetActorLocation(), BlastLoc);
				if (D < 850.0f)
				{
					const float P = FMath::Clamp(1.0f - (D / 850.0f), 0.15f, 1.0f);
					FF->Health = FMath::Max(5.0f, FF->Health - 28.0f * P);
					const FVector Dir = (FF->GetActorLocation() - BlastLoc).GetSafeNormal2D();
					FF->LaunchCharacter((Dir.IsNearlyZero() ? FVector(1, 0, 0) : Dir) * (580.0f * P) + FVector(0, 0, 140.0f * P), true, false);
				}
			}

			ShowHUDWarning(TEXT("☣️ BLEVE PATLAMASI! Aşırı ısınan kimyasal varil infilak etti — KÖPÜK / KURU TOZ ile soğutun!"), 5.5f, FLinearColor(1.0f, 0.15f, 0.05f, 1.0f));
		}
	}
	else
	{
		BLEVEPressurePercent = FMath::Max(0.0f, BLEVEPressurePercent - 6.5f * DeltaTime);
	}
}

// =========================================================================
// AŞAMA 2: ÖNCELİKLENDİRME, KADEMELİ REHBER (TELSİZ KOMUTANI), KİLİTLİ KAPI & 3D BEACON
// =========================================================================

void AFireMissionManager::SetupApartmentBreachDoor()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Sadece apartman / bina içi yangın senaryolarında başlangıçta kapalı & kilitli giriş kapısı oluştur
	const bool bIsBuildingScenario =
		(ActiveScenario == EMissionScenario::ApartmentFire) ||
		(ActiveScenario == EMissionScenario::KitchenFire) ||
		(ActiveScenario == EMissionScenario::ElectricalFire) ||
		(ActiveScenario == EMissionScenario::GasLeakEmergency) ||
		(ActiveScenario == EMissionScenario::NightMultiVictim);

	if (!bIsBuildingScenario)
	{
		EntryBreachDoor = nullptr;
		bEntryDoorBreached = true;
		return;
	}

	// Sahnede zaten yerleştirilmiş bir ABreachDoorActor varsa doğrudan onu kullan
	for (TActorIterator<ABreachDoorActor> It(World); It; ++It)
	{
		EntryBreachDoor = *It;
		bEntryDoorBreached = EntryBreachDoor->bIsBreached;
		return;
	}

	AStaticMeshActor* ExistingFrontDoor = nullptr;
	AStaticMeshActor* ExistingFrontDoorway = nullptr;
	for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
	{
#if WITH_EDITOR
		const FString Lbl = It->GetActorLabel();
#else
		const FString Lbl = It->GetName();
#endif
		if (!ExistingFrontDoor && Lbl.Contains(TEXT("Apt_Door_Front"), ESearchCase::IgnoreCase))
		{
			ExistingFrontDoor = *It;
		}
		else if (!ExistingFrontDoorway && Lbl.Contains(TEXT("Apt_Doorway_Front"), ESearchCase::IgnoreCase))
		{
			ExistingFrontDoorway = *It;
		}
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (ExistingFrontDoor)
	{
		// Mevcut aralık duran Apt_Door_Front statik kapısını gizle ve tam kasa hizasında KAPALI (yaw = kasa yaw'ı) olarak kilitli kapıyı yerleştir
		const FVector DoorLoc = ExistingFrontDoor->GetActorLocation();
		const FRotator ClosedRot = ExistingFrontDoorway
			? ExistingFrontDoorway->GetActorRotation()
			: FRotator(0.0f, 90.0f, 0.0f);
		const FVector DoorScale = ExistingFrontDoor->GetActorScale3D();
		UStaticMesh* DoorMesh = ExistingFrontDoor->GetStaticMeshComponent() ? ExistingFrontDoor->GetStaticMeshComponent()->GetStaticMesh() : nullptr;

		ExistingFrontDoor->SetActorEnableCollision(false);
		ExistingFrontDoor->SetActorHiddenInGame(true);

		EntryBreachDoor = World->SpawnActor<ABreachDoorActor>(ABreachDoorActor::StaticClass(), DoorLoc, ClosedRot, SpawnParams);
		if (EntryBreachDoor)
		{
			EntryBreachDoor->ConfigureFromExistingDoor(DoorMesh, DoorScale, false);
			EntryBreachDoor->OpenSwingYawOffset = 92.0f; // İçeriye doğru açılır
			bEntryDoorBreached = false;
		}
	}
	else if (ExistingFrontDoorway)
	{
		const FVector DoorLoc = ExistingFrontDoorway->GetActorLocation();
		const FRotator ClosedRot = ExistingFrontDoorway->GetActorRotation();
		UStaticMesh* DoorMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/FireSimulation/Environment/FBX/door.door"));

		EntryBreachDoor = World->SpawnActor<ABreachDoorActor>(ABreachDoorActor::StaticClass(), DoorLoc, ClosedRot, SpawnParams);
		if (EntryBreachDoor)
		{
			EntryBreachDoor->ConfigureFromExistingDoor(DoorMesh, ExistingFrontDoorway->GetActorScale3D(), DoorMesh == nullptr);
			EntryBreachDoor->OpenSwingYawOffset = 92.0f;
			bEntryDoorBreached = false;
		}
	}
	else
	{
		// Prosedürel FireSceneBuilder apartmanı (X = -600, Y = 0 giriş kapısı)
		const FVector FallbackLoc(-600.0f, 0.0f, 0.0f);
		EntryBreachDoor = World->SpawnActor<ABreachDoorActor>(ABreachDoorActor::StaticClass(), FallbackLoc, FRotator::ZeroRotator, SpawnParams);
		if (EntryBreachDoor)
		{
			EntryBreachDoor->ConfigureFromExistingDoor(nullptr, FVector::OneVector, true);
			EntryBreachDoor->OpenSwingYawOffset = 95.0f;
			bEntryDoorBreached = false;
		}
	}
}

void AFireMissionManager::EnsureGuidanceBeaconSpawned()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (IsValid(GuidanceBeacon))
	{
		return;
	}

	for (TActorIterator<APriorityGuidanceBeacon> It(World); It; ++It)
	{
		GuidanceBeacon = *It;
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	GuidanceBeacon = World->SpawnActor<APriorityGuidanceBeacon>(APriorityGuidanceBeacon::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
}

void AFireMissionManager::InitializePriorityList()
{
	bPriorityListInitialized = true;
	ActivePrioritySteps.Empty();
	ActivePriorityIndex = 0;
	ActivePriorityStepNumber = 1;
	TimeOnCurrentPriorityStep = 0.0f;
	CurrentHintStage = 0;
	bHasPriorityTargetLocation = false;
	ActiveWaypointLabel.Empty();

	// Her senaryo için güncel, kıyafet giyme ve senaryoya özgü öncelik adımlarını oluştur
	TArray<FPriorityStepDef> SourceSteps = UMissionPriorityDataAsset::BuildDefaultPriorityStepsForScenario(ActiveScenario);

	for (const FPriorityStepDef& Def : SourceSteps)
	{
		// Sahne içeriğinde olmayan adımları otomatik süz
		if (Def.TaskType == EPriorityTaskType::BreachEntryDoor && EntryBreachDoor == nullptr)
		{
			continue;
		}
		if (Def.TaskType == EPriorityTaskType::ShutOffGas && GasValveActor == nullptr)
		{
			continue;
		}
		if (Def.TaskType == EPriorityTaskType::ShutOffElectricity && ElectricPanelActor == nullptr)
		{
			continue;
		}
		if (Def.TaskType == EPriorityTaskType::RescueCivilians && TotalCivilians <= 0)
		{
			continue;
		}
		if (Def.TaskType == EPriorityTaskType::RescueAnimals && TotalForestAnimals <= 0 && ActiveScenario != EMissionScenario::ForestWildfire)
		{
			continue;
		}
		if (Def.TaskType == EPriorityTaskType::RescueCat && !bRequiresCatRescue && ActiveScenario != EMissionScenario::CatRescue)
		{
			continue;
		}
		if (Def.TaskType == EPriorityTaskType::VehicleExtrication && !bRequiresVehicleExtrication && ActiveScenario != EMissionScenario::TrafficAccident)
		{
			continue;
		}

		FRuntimePriorityEntry Entry;
		Entry.TaskTypeRaw = static_cast<uint8>(Def.TaskType);
		Entry.StepTitle = Def.StepTitle;
		Entry.RadioReminderText = Def.RadioReminderText;
		Entry.LocationHintText = Def.LocationHintText;
		Entry.RadioHintDelaySec = Def.RadioHintDelaySec;
		Entry.HighlightHintDelaySec = Def.HighlightHintDelaySec;
		Entry.ArrowHintDelaySec = Def.ArrowHintDelaySec;
		Entry.ProperOrderBonus = Def.ProperOrderBonus;
		Entry.ViolationPenalty = Def.ViolationPenalty;
		ActivePrioritySteps.Add(Entry);
	}

	EnsureGuidanceBeaconSpawned();
}

void AFireMissionManager::CycleGuidanceLevel()
{
	GuidanceLevelIndex = (GuidanceLevelIndex + 1) % 3;
	CurrentHintStage = 0;
	TimeOnCurrentPriorityStep = 0.0f;
	ShowHUDWarning(FString::Printf(TEXT("REHBER SEVİYESİ: %s"), *GetGuidanceLevelLabel()), 2.5f, FLinearColor(0.25f, 0.85f, 1.0f, 1.0f));
}

void AFireMissionManager::RecordSequenceViolation(const FString& CommanderWarning, int32 ScorePenalty)
{
	SequenceViolationCount++;
	TotalScore = FMath::Max(0, TotalScore - ScorePenalty);
	ActiveCommanderRadioText = FString::Printf(TEXT("[!] SIRA IHLALI! %s (-%d Puan)"), *CommanderWarning, ScorePenalty);
	CommanderRadioTimer = 6.0f;
	ShowHUDWarning(ActiveCommanderRadioText, 4.5f, FLinearColor(1.0f, 0.45f, 0.10f, 1.0f));

	if (USoundWave* RadioSnd = UFireAudioHelper::GetRadioStaticSound())
	{
		UGameplayStatics::PlaySound2D(this, RadioSnd, 0.65f * UFireAudioHelper::GetEffectiveVolume(), 0.90f);
	}
}

bool AFireMissionManager::IsPriorityStepSatisfied(uint8 TaskTypeRaw) const
{
	const EPriorityTaskType TaskType = static_cast<EPriorityTaskType>(TaskTypeRaw);
	switch (TaskType)
	{
	case EPriorityTaskType::EquipTurnoutGear:
	{
		UWorld* World = GetWorld();
		if (!World) return true;
		if (AFirefighterCharacter* FF = Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)))
		{
			return FF->bHasEquippedTurnoutGear;
		}
		// Sürüşteyse (kamyona binmişse) kıyafet zaten giyilmiştir
		return true;
	}
	case EPriorityTaskType::EnsureSafetyAndApproach:
		return bArrivedAtScene;
	case EPriorityTaskType::BreachEntryDoor:
		return bEntryDoorBreached || (EntryBreachDoor == nullptr) || EntryBreachDoor->bIsBreached;
	case EPriorityTaskType::ShutOffGas:
		return bGasCut || (GasValveActor == nullptr);
	case EPriorityTaskType::ShutOffElectricity:
		return bElectricCut || (ElectricPanelActor == nullptr);
	case EPriorityTaskType::RescueCivilians:
		return (TotalCivilians <= 0) || (RescuedCivilians >= TotalCivilians);
	case EPriorityTaskType::RescueAnimals:
		return (TotalForestAnimals <= 0) || ((RescuedForestAnimals + LostForestAnimals) >= TotalForestAnimals);
	case EPriorityTaskType::RescueCat:
		return bCatRescued || !bRequiresCatRescue;
	case EPriorityTaskType::VehicleExtrication:
		return bVehicleDoorCut || !bRequiresVehicleExtrication;
	case EPriorityTaskType::ExtinguishFires:
		return (TotalFires <= 0) || (ExtinguishedFires >= TotalFires);
	case EPriorityTaskType::CreateFirebreak:
		return (ExtinguishedFires > 0) || (TotalFires <= 0);
	case EPriorityTaskType::CoolingAndSafetyCheck:
		return MissionStatus == EMissionStatus::Victory;
	default:
		return false;
	}
}

bool AFireMissionManager::ResolvePriorityTargetLocation(uint8 TaskTypeRaw, FVector& OutLoc) const
{
	FString DummyLabel;
	FLinearColor DummyColor;
	return ResolveActiveGuidanceTarget(TaskTypeRaw, OutLoc, DummyLabel, DummyColor);
}

bool AFireMissionManager::ResolveActiveGuidanceTarget(uint8 TaskTypeRaw, FVector& OutLoc, FString& OutLabel, FLinearColor& OutColor) const
{
	UWorld* World = GetWorld();
	if (!World) return false;

	const EPriorityTaskType TaskType = static_cast<EPriorityTaskType>(TaskTypeRaw);
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(World, 0);
	AFirefighterCharacter* FF = Cast<AFirefighterCharacter>(PlayerPawn);
	const FVector RefPos = PlayerPawn ? PlayerPawn->GetActorLocation() : FVector::ZeroVector;

	switch (TaskType)
	{
	case EPriorityTaskType::EquipTurnoutGear:
		for (TActorIterator<AFireGearLockerActor> LockerIt(World); LockerIt; ++LockerIt)
		{
			if (!LockerIt->bGearTaken)
			{
				OutLoc = LockerIt->GetActorLocation() + FVector(0.0f, 0.0f, 115.0f);
				OutLabel = (ActiveScenario == EMissionScenario::CatRescue)
					? TEXT("[E] KIYAFET, KASK VE ELDIVEN GIY")
					: TEXT("[E] KIYAFET, KASK VE SCBA GIY");
				OutColor = FLinearColor(0.20f, 0.90f, 1.0f, 1.0f);
				return true;
			}
		}
		return false;

	case EPriorityTaskType::EnsureSafetyAndApproach:
		OutLoc = IncidentLocation + FVector(0.0f, 0.0f, 120.0f);
		switch (ActiveScenario)
		{
		case EMissionScenario::ForestWildfire:    OutLabel = TEXT("ORMAN YANGININA INTIKAL ET (RUZGAR USTU)"); break;
		case EMissionScenario::CatRescue:         OutLabel = TEXT("CINAR AGACI KURTARMA ALANINA SUR"); break;
		case EMissionScenario::TrafficAccident:   OutLabel = TEXT("OTOYOL KAZA ALANINA INTIKAL ET"); break;
		case EMissionScenario::ChemicalFactory:
		case EMissionScenario::WarehouseChemical: OutLabel = TEXT("KIMYASAL HANGARA INTIKAL ET"); break;
		case EMissionScenario::ApartmentFire:     OutLabel = TEXT("GUL APARTMANINA INTIKAL ET"); break;
		default:                                  OutLabel = TEXT("OLAY YERINE INTIKAL ET"); break;
		}
		OutColor = FLinearColor(0.18f, 0.96f, 0.52f, 1.0f);
		return true;

	case EPriorityTaskType::BreachEntryDoor:
		if (EntryBreachDoor && !EntryBreachDoor->bIsBreached)
		{
			OutLoc = EntryBreachDoor->GetDoorCenterWorldLocation();
			OutLabel = EntryBreachDoor->bTriedOpeningOnce
				? TEXT("[E BASILI TUT / 2 BALTA] KAPIYI ZORLA AÇ")
				: TEXT("[E] APARTMAN KAPISINA GİT & AÇ");
			OutColor = FLinearColor(1.0f, 0.56f, 0.10f, 1.0f);
			return true;
		}
		return false;

	case EPriorityTaskType::ShutOffElectricity:
		if (ElectricPanelActor && !ElectricPanelActor->bIsPowerCut)
		{
			OutLoc = ElectricPanelActor->GetActorLocation() + FVector(0.0f, 0.0f, 45.0f);
			OutLabel = TEXT("[E] ÖNCE ELEKTRİK ŞALTERİNİ KAPAT");
			OutColor = FLinearColor(1.0f, 0.90f, 0.12f, 1.0f);
			return true;
		}
		return false;

	case EPriorityTaskType::ShutOffGas:
		if (GasValveActor && !GasValveActor->bIsGasCut)
		{
			OutLoc = GasValveActor->GetActorLocation() + FVector(0.0f, 0.0f, 45.0f);
			OutLabel = TEXT("[E] SONRA DOĞALGAZ VANASINI KAPAT");
			OutColor = FLinearColor(1.0f, 0.44f, 0.08f, 1.0f);
			return true;
		}
		return false;

	case EPriorityTaskType::RescueCivilians:
	{
		// Oyuncu şu an bir sivili taşıyorsa hedef oku doğrudan TAHLİYE ALANINA dönsün!
		if (FF && FF->AssistedVictim)
		{
			for (TActorIterator<AEvacuationZone> EvacIt(World); EvacIt; ++EvacIt)
			{
				OutLoc = EvacIt->GetActorLocation() + FVector(0.0f, 0.0f, 80.0f);
				OutLabel = TEXT("SİVİLİ TAHLİYE ALANINA BIRAK");
				OutColor = FLinearColor(0.15f, 1.0f, 0.42f, 1.0f);
				return true;
			}
		}

		float BestDist = FLT_MAX;
		bool bFound = false;
		for (TActorIterator<ACivilianVictim> It(World); It; ++It)
		{
			if (!It->bIsRescued)
			{
				const float D = FVector::Dist(RefPos, It->GetActorLocation());
				if (D < BestDist)
				{
					BestDist = D;
					OutLoc = It->GetActorLocation() + FVector(0.0f, 0.0f, 90.0f);
					bFound = true;
				}
			}
		}
		if (bFound)
		{
			OutLabel = TEXT("[E] MAHSUR SİVİLİ KURTAR");
			OutColor = FLinearColor(0.22f, 0.96f, 0.58f, 1.0f);
		}
		return bFound;
	}

	case EPriorityTaskType::RescueAnimals:
	{
		float BestDist = FLT_MAX;
		bool bFound = false;
		for (TActorIterator<AForestAnimalActor> It(World); It; ++It)
		{
			if (It->AIState != EForestAnimalAIState::Rescued && It->AIState != EForestAnimalAIState::Dead)
			{
				const float D = FVector::Dist(RefPos, It->GetActorLocation());
				if (D < BestDist)
				{
					BestDist = D;
					OutLoc = It->GetActorLocation() + FVector(0.0f, 0.0f, 85.0f);
					bFound = true;
				}
			}
		}
		if (bFound)
		{
			OutLabel = TEXT("[H] ORMAN HAYVANINI YÖNLENDİR");
			OutColor = FLinearColor(0.25f, 0.96f, 0.52f, 1.0f);
		}
		return bFound;
	}

	case EPriorityTaskType::RescueCat:
	{
		ARescueCatActor* Cat = nullptr;
		for (TActorIterator<ARescueCatActor> It(World); It; ++It)
		{
			Cat = *It;
			break;
		}
		ATelescopicLadderActor* Ladder = nullptr;
		for (TActorIterator<ATelescopicLadderActor> It(World); It; ++It)
		{
			Ladder = *It;
			break;
		}

		if (Cat && Cat->CatState == ECatRescueState::CarriedByFirefighter)
		{
			OutLoc = Cat->OwnerDeliveryLocation + FVector(0.0f, 0.0f, 65.0f);
			OutLabel = TEXT("KEDİYİ SAHİBİNE TESLİM ET");
			OutColor = FLinearColor(0.18f, 1.0f, 0.45f, 1.0f);
			return true;
		}

		if (Ladder && Ladder->LadderState == ELadderState::MountedOnTruck)
		{
			OutLoc = Ladder->GetActorLocation() + FVector(0.0f, 0.0f, 95.0f);
			OutLabel = TEXT("[K] MERDİVENİ ARAÇTAN İNDİR");
			OutColor = FLinearColor(0.18f, 0.88f, 1.0f, 1.0f);
			return true;
		}

		if (Ladder && Ladder->LadderState == ELadderState::CarriedByPlayer && Cat)
		{
			// Ağaç gövdesi altındaki ideal merdiven yerleştirme noktası
			OutLoc = FVector(Cat->GetActorLocation().X - 135.0f, Cat->GetActorLocation().Y, 55.0f);
			OutLabel = TEXT("[K] MERDİVENİ AĞACA SABİTLE");
			OutColor = FLinearColor(1.0f, 0.84f, 0.16f, 1.0f);
			return true;
		}

		if (Cat)
		{
			OutLoc = Cat->GetActorLocation() + FVector(0.0f, 0.0f, 45.0f);
			OutLabel = TEXT("[F] TIRMAN -> [E] KEDİYİ AL");
			OutColor = FLinearColor(1.0f, 0.72f, 0.14f, 1.0f);
			return true;
		}
		return false;
	}

	case EPriorityTaskType::VehicleExtrication:
		for (TActorIterator<ATrappedVehicleActor> It(World); It; ++It)
		{
			OutLoc = It->GetActorLocation() + FVector(0.0f, 0.0f, 105.0f);
			OutLabel = TEXT("[E BASILI TUT] HİDROLİK KESİCİ");
			OutColor = FLinearColor(0.18f, 0.88f, 1.0f, 1.0f);
			return true;
		}
		return false;

	case EPriorityTaskType::ExtinguishFires:
	case EPriorityTaskType::CreateFirebreak:
	{
		// Oyuncunun elinde hortum yoksa önce itfaiye aracına (veya yere bırakılmış lansa) yönlendir!
		if (FF && !FF->bHasTruckHose)
		{
			if (FF->bHoseDroppedOnGround && FF->ConnectedFireTruck)
			{
				OutLoc = FF->DroppedHoseLocation + FVector(0.0f, 0.0f, 45.0f);
				OutLabel = TEXT("[R] YERDEKİ HORTUMU AL");
				OutColor = FLinearColor(0.18f, 0.86f, 1.0f, 1.0f);
				return true;
			}
			for (TActorIterator<AFireTruckVehicle> TruckIt(World); TruckIt; ++TruckIt)
			{
				OutLoc = TruckIt->GetActorLocation() + FVector(0.0f, 0.0f, 180.0f);
				OutLabel = TEXT("[R] ARAÇTAN HORTUMU ÇEK");
				OutColor = FLinearColor(0.18f, 0.86f, 1.0f, 1.0f);
				return true;
			}
		}

		float BestDist = FLT_MAX;
		bool bFound = false;
		for (TActorIterator<AFireActor> It(World); It; ++It)
		{
			if (!It->IsExtinguished())
			{
				const float D = FVector::Dist(RefPos, It->GetActorLocation());
				if (D < BestDist)
				{
					BestDist = D;
					OutLoc = It->GetActorLocation() + FVector(0.0f, 0.0f, 90.0f);
					bFound = true;
				}
			}
		}
		if (bFound)
		{
			const FFireClassRule Rule = UFireClassificationDataAsset::GetDefaultRuleForClass(ActiveFireClass);
			const FString AgentTag = UFireClassificationDataAsset::GetAgentShortName(Rule.RecommendedAgent);
			if (ActiveScenario == EMissionScenario::ForestWildfire)
			{
				OutLabel = TEXT("[SOL TIK] ORMAN YANGININI SU ILE SONDUR");
			}
			else if (ActiveScenario == EMissionScenario::TrafficAccident)
			{
				OutLabel = TEXT("[Q: KOPUK] ARAC YAKIT YANGININI SONDUR");
			}
			else if (ActiveScenario == EMissionScenario::ChemicalFactory || ActiveScenario == EMissionScenario::WarehouseChemical)
			{
				OutLabel = TEXT("[Q: KURU TOZ/KOPUK] KIMYASAL VARILI SONDUR");
			}
			else
			{
				OutLabel = FString::Printf(TEXT("[Q: %s | SOL TIK] YANGINI SONDUR"), *AgentTag);
			}
			OutColor = FLinearColor(1.0f, 0.30f, 0.10f, 1.0f);
		}
		return bFound;
	}

	default:
		return false;
	}
}

void AFireMissionManager::UpdatePriorityAndGuidance(float DeltaTime)
{
	if (ActivePrioritySteps.Num() == 0)
	{
		return;
	}

	EnsureGuidanceBeaconSpawned();

	// 1. Tüm adımların tamamlanma durumunu ve sıra ihlallerini kontrol et
	for (int32 i = 0; i < ActivePrioritySteps.Num(); ++i)
	{
		FRuntimePriorityEntry& Step = ActivePrioritySteps[i];
		if (Step.bCompleted)
		{
			continue;
		}

		if (IsPriorityStepSatisfied(Step.TaskTypeRaw))
		{
			Step.bCompleted = true;
			if (i == ActivePriorityIndex)
			{
				// Doğru öncelik sırasında tamamlandı!
				Step.bCompletedInOrder = true;
				TotalScore += Step.ProperOrderBonus;
				ProperSequenceBonusEarned += Step.ProperOrderBonus;
				ActiveCommanderRadioText = FString::Printf(TEXT("[OK] KOMUTAN: \"%s\" dogru sirada tamamlandi! (+%d Puan)"), *Step.StepTitle, Step.ProperOrderBonus);
				CommanderRadioTimer = 4.5f;
			}
			else if (i > ActivePriorityIndex && ActivePriorityIndex < ActivePrioritySteps.Num())
			{
				// Önceki kritik adım atlanarak tamamlandı -> Sıra ihlali!
				const FRuntimePriorityEntry& SkippedStep = ActivePrioritySteps[ActivePriorityIndex];
				const EPriorityTaskType SkippedType = static_cast<EPriorityTaskType>(SkippedStep.TaskTypeRaw);
				if (!SkippedStep.bSequenceViolated &&
					(SkippedType == EPriorityTaskType::EquipTurnoutGear ||
					 SkippedType == EPriorityTaskType::BreachEntryDoor ||
					 SkippedType == EPriorityTaskType::ShutOffElectricity ||
					 SkippedType == EPriorityTaskType::ShutOffGas ||
					 SkippedType == EPriorityTaskType::ExtinguishFires))
				{
					ActivePrioritySteps[ActivePriorityIndex].bSequenceViolated = true;
					RecordSequenceViolation(FString::Printf(TEXT("Once \"%s\" tamamlanmaliydi!"), *SkippedStep.StepTitle), SkippedStep.ViolationPenalty);
				}
			}
		}
	}

	// 2. Aktif öncelik indeksini tamamlanmamış ilk adıma ilerlet
	const int32 PrevActive = ActivePriorityIndex;
	while (ActivePriorityIndex < ActivePrioritySteps.Num() && ActivePrioritySteps[ActivePriorityIndex].bCompleted)
	{
		ActivePriorityIndex++;
	}

	ActivePriorityStepNumber = FMath::Clamp(ActivePriorityIndex + 1, 1, FMath::Max(1, ActivePrioritySteps.Num()));

	if (ActivePriorityIndex != PrevActive)
	{
		TimeOnCurrentPriorityStep = 0.0f;
		CurrentHintStage = 0;
	}

	if (ActivePriorityIndex >= ActivePrioritySteps.Num())
	{
		bHasPriorityTargetLocation = false;
		ActiveWaypointLabel.Empty();
		if (IsValid(GuidanceBeacon))
		{
			GuidanceBeacon->UpdateBeaconState(false, FVector::ZeroVector, ActiveGuidanceColor, false, FVector::ZeroVector);
		}
		return;
	}

	// 3. Aktif adımın 3D hedef konumunu, kısa eylem etiketini ve ışık rengini çöz
	const FRuntimePriorityEntry& CurrentStep = ActivePrioritySteps[ActivePriorityIndex];
	bHasPriorityTargetLocation = false;
	ActiveWaypointLabel = CurrentStep.StepTitle;
	ActiveGuidanceColor = FLinearColor(1.0f, 0.82f, 0.15f, 1.0f);

	UWorld* World = GetWorld();
	APawn* PlayerPawn = World ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr;
	AFirefighterCharacter* FF = Cast<AFirefighterCharacter>(PlayerPawn);
	const FVector PlayerPos = PlayerPawn ? PlayerPawn->GetActorLocation() : FVector::ZeroVector;

	if (World)
	{
		// Yatakta uyuyorsa 3D beacon gizli (ekranda ihbar kutusu gösteriliyor)
		if (FF && FF->bIsSleepingInBed)
		{
			bHasPriorityTargetLocation = false;
			if (IsValid(GuidanceBeacon))
			{
				GuidanceBeacon->UpdateBeaconState(false, FVector::ZeroVector, ActiveGuidanceColor, false, PlayerPos);
			}
			return;
		}

		// Kıyafet, kask ve SCBA giyilmediyse (hangi katta olursa olsun) ÖNCE teçhizat dolabına mavi ışıklı ok göster!
		if (FF && !FF->bHasEquippedTurnoutGear)
		{
			for (TActorIterator<AFireGearLockerActor> LockerIt(World); LockerIt; ++LockerIt)
			{
				if (!LockerIt->bGearTaken)
				{
					ActivePriorityTargetLocation = LockerIt->GetActorLocation() + FVector(0.0f, 0.0f, 115.0f);
					ActiveWaypointLabel = (ActiveScenario == EMissionScenario::CatRescue)
						? TEXT("[E] KIYAFET, KASK VE ELDIVEN GIY")
						: TEXT("[E] KIYAFET, KASK VE SCBA GIY");
					ActiveGuidanceColor = FLinearColor(0.20f, 0.90f, 1.0f, 1.0f);
					bHasPriorityTargetLocation = true;
					break;
				}
			}
		}

		// Giyindikten sonra hâlâ üst kattaysa sarı ışıklı istasyon kayma direğine yönlendir!
		if (!bHasPriorityTargetLocation && FF && FF->GetActorLocation().Z > 240.0f)
		{
			for (TActorIterator<AFireStationPole> PoleIt(World); PoleIt; ++PoleIt)
			{
				ActivePriorityTargetLocation = PoleIt->GetActorLocation() + FVector(0.0f, 0.0f, PoleIt->TopZ + 45.0f);
				ActiveWaypointLabel = TEXT("[F] ISTASYON DIREGINDEN IN");
				ActiveGuidanceColor = FLinearColor(1.0f, 0.86f, 0.15f, 1.0f);
				bHasPriorityTargetLocation = true;
				break;
			}
		}

		// Garajda yaya ve olay yerine henüz ulaşmadıysa önce itfaiye aracına ışıklı ok göster!
		if (!bHasPriorityTargetLocation && !bArrivedAtScene && FF != nullptr)
		{
			for (TActorIterator<AFireTruckVehicle> TruckIt(World); TruckIt; ++TruckIt)
			{
				ActivePriorityTargetLocation = TruckIt->GetActorLocation() + FVector(0.0f, 0.0f, 210.0f);
				ActiveWaypointLabel = TEXT("[E] İTFAİYE ARACINA BİN");
				ActiveGuidanceColor = FLinearColor(0.15f, 0.88f, 1.0f, 1.0f);
				bHasPriorityTargetLocation = true;
				break;
			}
		}

		// Olay yerine ulaşıldı ama oyuncu hâlâ kamyonun içindeyse araçtan inmesini iste
		if (!bHasPriorityTargetLocation && bArrivedAtScene && FF == nullptr && PlayerPawn != nullptr)
		{
			ActivePriorityTargetLocation = PlayerPawn->GetActorLocation() + FVector(0.0f, 0.0f, 220.0f);
			ActiveWaypointLabel = TEXT("[E] İTFAİYE ARACINDAN İN");
			ActiveGuidanceColor = FLinearColor(0.20f, 1.0f, 0.50f, 1.0f);
			bHasPriorityTargetLocation = true;
		}

		if (!bHasPriorityTargetLocation)
		{
			bHasPriorityTargetLocation = ResolveActiveGuidanceTarget(
				CurrentStep.TaskTypeRaw,
				ActivePriorityTargetLocation,
				ActiveWaypointLabel,
				ActiveGuidanceColor);
		}

		// 3D Parlayan Işık Sütunu + Havada Süzülen 3D Ok + Zeminde Hedef Halkası + Yerdeki 3D Ok İzi!
		if (IsValid(GuidanceBeacon))
		{
			const bool bShowBeacon = bHasPriorityTargetLocation && (GuidanceLevelIndex < 2) && !(bArrivedAtScene && FF == nullptr);
			const bool bShowFullArrows = (GuidanceLevelIndex == 0);
			GuidanceBeacon->UpdateBeaconState(bShowBeacon, ActivePriorityTargetLocation, ActiveGuidanceColor, bShowFullArrows, PlayerPos);
		}
	}

	// 4. Rehber seviyesine göre ipucu kademelerini yönet:
	// 0 = Tam Rehber (anında 3D ok + ışık sütunu + yer ok izi + HUD işaretçi)
	// 1 = Gerçekçi (hedef ışığı + soluk HUD hedef işaretçi + telsiz hatırlatma)
	// 2 = Uzman (rehber tamamen kapalı)
	if (GuidanceLevelIndex >= 2)
	{
		CurrentHintStage = 0;
		return;
	}

	if (GuidanceLevelIndex == 0)
	{
		CurrentHintStage = 3;
	}
	else if (GuidanceLevelIndex == 1 && CurrentHintStage < 2)
	{
		CurrentHintStage = 2;
	}

	TimeOnCurrentPriorityStep += DeltaTime;
	const float DelayMult = (GuidanceLevelIndex == 0) ? 0.65f : 1.35f;
	const float RadioDelay = CurrentStep.RadioHintDelaySec * DelayMult;

	if (TimeOnCurrentPriorityStep >= RadioDelay && CommanderRadioTimer <= 0.0f && !CurrentStep.RadioReminderText.IsEmpty())
	{
		// Adım başına bir kez komutan telsiz hatırlatması ver
		if (TimeOnCurrentPriorityStep - DeltaTime < RadioDelay)
		{
			ActiveCommanderRadioText = FString::Printf(TEXT("[TELSIZ] %s"), *CurrentStep.RadioReminderText);
			CommanderRadioTimer = 6.5f;
			if (USoundWave* RadioSnd = UFireAudioHelper::GetRadioStaticSound())
			{
				UGameplayStatics::PlaySound2D(this, RadioSnd, 0.50f * UFireAudioHelper::GetEffectiveVolume(), 1.05f);
			}
		}
	}
}

int32 AFireMissionManager::GetPriorityStepCount() const
{
	return ActivePrioritySteps.Num();
}

bool AFireMissionManager::GetPriorityStepInfo(int32 Index, FString& OutTitle, FString& OutLocationHint, bool& OutCompleted, bool& OutActive, bool& OutViolated) const
{
	if (!ActivePrioritySteps.IsValidIndex(Index))
	{
		return false;
	}
	const FRuntimePriorityEntry& Step = ActivePrioritySteps[Index];
	OutTitle = Step.StepTitle;
	OutLocationHint = Step.LocationHintText;
	OutCompleted = Step.bCompleted;
	OutActive = (Index == ActivePriorityIndex);
	OutViolated = Step.bSequenceViolated;
	return true;
}

FString AFireMissionManager::GetGuidanceLevelLabel() const
{
	return UMissionPriorityDataAsset::GetGuidanceLevelDisplayName(static_cast<EGuidanceLevel>(FMath::Clamp(GuidanceLevelIndex, 0, 2)));
}

FString AFireMissionManager::GetCurrentActionInstruction() const
{
	UWorld* World = GetWorld();
	if (!World) return TEXT("");

	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(World, 0);
	AFirefighterCharacter* FF = Cast<AFirefighterCharacter>(PlayerPawn);

	if (FF && FF->bIsSleepingInBed)
	{
		if (!bIsDispatchActive)
		{
			return TEXT("NÖBET ODASI: Acil ihbar bekleniyor... (Hemen kalkmak için [T] tuşuna basın)");
		}
		return TEXT("ACİL İHBAR GELDİ! [T] tuşuna basarak yataktan kalkın!");
	}

	if (FF && !FF->bHasEquippedTurnoutGear)
	{
		for (TActorIterator<AFireGearLockerActor> LockerIt(World); LockerIt; ++LockerIt)
		{
			if (!LockerIt->bGearTaken)
			{
				switch (ActiveScenario)
				{
				case EMissionScenario::ForestWildfire:
					return TEXT("ORMAN YANGINI: Once mavi isikli KIRMIZI DOLABA git ve [E] ile kiyafet, kask ve SCBA giy!");
				case EMissionScenario::CatRescue:
					return TEXT("KEDI KURTARMA: Once mavi isikli KIRMIZI DOLABA git ve [E] ile koruyucu kiyafet ve kaskini giy!");
				case EMissionScenario::TrafficAccident:
					return TEXT("TRAFIK KAZASI: Once mavi isikli KIRMIZI DOLABA git ve [E] ile kiyafet, kask ve SCBA giy!");
				case EMissionScenario::ChemicalFactory:
				case EMissionScenario::WarehouseChemical:
					return TEXT("KIMYASAL YANGIN: Zehirli gaz tehlikesi! Once mavi isikli dolaptan [E] ile SCBA ve kiyafet giy!");
				default:
					return TEXT("ISTASYON: Once mavi isikli KIRMIZI DOLABA git ve [E] ile kiyafet, kask ve SCBA tupunu giy!");
				}
			}
		}
	}

	if (FF && FF->GetActorLocation().Z > 240.0f)
	{
		for (TActorIterator<AFireStationPole> PoleIt(World); PoleIt; ++PoleIt)
		{
			return TEXT("ISTASYON: Techizat hazir! Sari isikli ISTASYON DIREGINE gidip [F] ile garaja in!");
		}
	}

	if (!bArrivedAtScene)
	{
		if (FF)
		{
			return FString::Printf(TEXT("INTIKAL (%s): Mavi isikli ITFAIYE ARACINA [E] ile bin!"), *GetScenarioDisplayName());
		}
		return FString::Printf(TEXT("INTIKAL (%s): Yesil yonlendirme oklarini takip ederek olay yerine sur! (Kalan: %.0f m)"), *GetScenarioDisplayName(), GetDistanceToIncidentMeters());
	}

	if (bArrivedAtScene && FF == nullptr)
	{
		return TEXT("OLAY YERINE ULASILDI! [E] tusuna basarak ITFAIYE ARACINDAN IN!");
	}

	if (ActivePrioritySteps.IsValidIndex(ActivePriorityIndex))
	{
		const FRuntimePriorityEntry& Step = ActivePrioritySteps[ActivePriorityIndex];
		const EPriorityTaskType T = static_cast<EPriorityTaskType>(Step.TaskTypeRaw);
		switch (T)
		{
		case EPriorityTaskType::BreachEntryDoor:
			if (EntryBreachDoor && EntryBreachDoor->bTriedOpeningOnce)
			{
				return TEXT("ONCELIK: Kapi sikismis! [E] BASILI TUTARAK zorla ac veya [2] Itfaiye Baltasi ile kir ([T]: Isi Testi)!");
			}
			return TEXT("ONCELIK: Turuncu isikli APARTMAN GIRIS KAPISINA git ve [E] ile acmayi dene!");

		case EPriorityTaskType::ShutOffElectricity:
			if (ActiveScenario == EMissionScenario::ChemicalFactory || ActiveScenario == EMissionScenario::WarehouseChemical)
			{
				return TEXT("ONCELIK: Hangar giris sol duvarindaki sari isikli ANA ELEKTRIK PANOSUNU [E] ile kapat!");
			}
			if (ActiveScenario == EMissionScenario::ElectricalFire)
			{
				return TEXT("KRITIK ONCELIK: Elektrik yanginina su sikmadan ONCE sari isikli ANA SALTERI [E] ile kes!");
			}
			return TEXT("ONCELIK: ILK ONCE sari isikli ANA ELEKTRIK SALTERINI [E] ile kapat (Carpilma riskini onle)!");

		case EPriorityTaskType::ShutOffGas:
			if (ActiveScenario == EMissionScenario::ChemicalFactory || ActiveScenario == EMissionScenario::WarehouseChemical)
			{
				return TEXT("ONCELIK: BLEVE patlama riskine karsi turuncu isikli KIMYASAL GAZ VANASINI [E] ile kapat!");
			}
			if (ActiveScenario == EMissionScenario::GasLeakEmergency)
			{
				return TEXT("KRITIK ONCELIK: Patlama riski! Ilk is turuncu isikli ANA DOGALGAZ VANASINI [E] ile kapat!");
			}
			return TEXT("ONCELIK: SIMDI turuncu isikli ANA DOGALGAZ VANASINI [E] ile kapat (Patlama riskini onle)!");

		case EPriorityTaskType::RescueAnimals:
			return TEXT("ORMAN ONCELIGI: Yesil isikli okun gosterdigi orman hayvanlarina yaklasip [H] ile guvenli alana yonlendir!");

		case EPriorityTaskType::RescueCivilians:
			if (FF && FF->AssistedVictim)
			{
				return TEXT("TASIYORSUN: Yarali sivili disaridaki YESIL ISIKLI TAHLIYE ALANINA gotur!");
			}
			if (ActiveScenario == EMissionScenario::NightMultiVictim)
			{
				return TEXT("GECE KURTARMA: [3] ile TERMAL KAMERAYI ac, yesil isikli sivilleri [E] ile alip tahliye alanina tasi!");
			}
			if (ActiveScenario == EMissionScenario::ForestWildfire)
			{
				return TEXT("ORMAN KURTARMA: Kamp cadirlarindaki mahsur kampcilari [E] ile alip yesil tahliye alanina tasi!");
			}
			if (ActiveScenario == EMissionScenario::TrafficAccident)
			{
				return TEXT("KAZA KURTARMA: Yarali surucuyu [E] ile omuzla ve yesil ambulans tahliye alanina tasi!");
			}
			if (ActiveScenario == EMissionScenario::ChemicalFactory || ActiveScenario == EMissionScenario::WarehouseChemical)
			{
				return TEXT("FABRIKA KURTARMA: Hangardaki iscileri [E] ile alip disaridaki yesil tahliye alanina cikar!");
			}
			return TEXT("ONCELIK: Yesil isikli okun gosterdigi sivile yaklas, [E] ile al ve tahliye alanina tasi!");

		case EPriorityTaskType::RescueCat:
		{
			ARescueCatActor* Cat = nullptr;
			for (TActorIterator<ARescueCatActor> It(World); It; ++It) { Cat = *It; break; }
			ATelescopicLadderActor* Ladder = nullptr;
			for (TActorIterator<ATelescopicLadderActor> It(World); It; ++It) { Ladder = *It; break; }

			if (Cat && Cat->CatState == ECatRescueState::CarriedByFirefighter)
			{
				return TEXT("SON ADIM: Kucagindaki kediyi yesil isikli SAHIBININ TESLIM ALANINA gotur!");
			}
			if (Ladder && Ladder->LadderState == ELadderState::MountedOnTruck)
			{
				return TEXT("KEDI KURTARMA: Itfaiye aracina yaklas ve [K] ile TELESKOPIK MERDIVENI indir!");
			}
			if (Ladder && Ladder->LadderState == ELadderState::CarriedByPlayer)
			{
				return TEXT("KEDI KURTARMA: Sari isikli cinar agaci dibine gel ve [K] ile MERDIVENI AGACA SABITLE!");
			}
			return TEXT("KEDI KURTARMA: Merdivenden [F] ile tirman, [W/S] yukari cik ve [E] ile kediyi kucagina al!");
		}

		case EPriorityTaskType::VehicleExtrication:
			return TEXT("OTOYOL KURTARMA: Mavi isikli sikismis aracin yaninda [E] BASILI TUTARAK takoz/aku/cam/hidrolik kesiciyi tamamla!");

		case EPriorityTaskType::ExtinguishFires:
			if (FF && !FF->bHasTruckHose)
			{
				if (FF->bHoseDroppedOnGround)
				{
					return TEXT("ONCELIK: Mavi isikli yerde biraktigin HORTUMU [R] ile tekrar al!");
				}
				return TEXT("ONCELIK: Once mavi isikli itfaiye aracinin yanina gidip [R] tusuyla HORTUMU CEK!");
			}
			if (ActiveScenario == EMissionScenario::ForestWildfire)
			{
				return TEXT("ORMAN YANGINI: Ruzgar ustunden yaklas, [Q] ile SU sec ve Sol Tik ile yangin hattini durdur!");
			}
			if (ActiveScenario == EMissionScenario::TrafficAccident)
			{
				return TEXT("ARAC YANGINI: Yakit alevinde SU kullanma! [Q] ile KOPUK sec ve Sol Tik ile araclari sondur!");
			}
			if (ActiveScenario == EMissionScenario::ChemicalFactory || ActiveScenario == EMissionScenario::WarehouseChemical)
			{
				return TEXT("KIMYASAL YANGIN: SU tepkime yapar! [Q] ile KURU TOZ/KOPUK sec ve Sol Tik ile varilleri sondur!");
			}
			if (ActiveScenario == EMissionScenario::KitchenFire)
			{
				return TEXT("MUTFAK YAG YANGINI: ASLA SU SIKMA! [Q] ile KOPUK veya KURU TOZ secip ocagi sondur!");
			}
			if (ActiveScenario == EMissionScenario::ElectricalFire)
			{
				return TEXT("ELEKTRIK YANGINI: [Q] ile KURU TOZ secip Sol Tik ile pano yanginini sondur!");
			}
			return TEXT("ONCELIK: Kirmizi isikli yangin odagina Sol Tik ile mudahale et! (Asagidaki onerilen maddeyi [Q] ile sec)");

		default:
			return Step.StepTitle;
		}
	}

	return TEXT("Tum gorevler tamamlandi!");
}

FString AFireMissionManager::GetRecommendedToolInstruction() const
{
	UWorld* World = GetWorld();
	AFirefighterCharacter* FF = World ? Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)) : nullptr;

	// Kıyafet giyme aşamasındaysa senaryo ekipman hazırlığı göster
	if (FF && !FF->bHasEquippedTurnoutGear)
	{
		return TEXT("HAZIRLIK: [E] Kirmizi Dolaptan Kiyafet/SCBA/Kask Giy  ->  [F] Direkten In  ->  [E] Araca Bin");
	}

	if (ActiveScenario == EMissionScenario::CatRescue)
	{
		return TEXT("GEREKLI EKIPMAN: [K] Teleskopik Merdiven  |  [F] Tirman  |  [E] Kediyi Al (Hortum gerekmez)");
	}

	if (ActiveScenario == EMissionScenario::TrafficAccident && !bVehicleDoorCut && ExtinguishedFires >= TotalFires && TotalFires > 0)
	{
		return TEXT("GEREKLI EKIPMAN: [E] Basili Tut -> Takoz / Aku / Cam Kirma / Hidrolik Kapi Kesici");
	}

	if (ActiveScenario == EMissionScenario::NightMultiVictim && RescuedCivilians < TotalCivilians)
	{
		return TEXT("GECE EKIPMANI: [3] FLIR Termal Kamera (Sivilleri bul)  |  [E] Sivil Kurtar  |  [R] Hortum");
	}

	const FFireClassRule Rule = UFireClassificationDataAsset::GetDefaultRuleForClass(ActiveFireClass);
	const FString RecAgentName = UFireClassificationDataAsset::GetAgentShortName(Rule.RecommendedAgent);
	const FString FireClassTag = UFireClassificationDataAsset::GetFireClassShortName(ActiveFireClass);

	if (FF && FF->bHasTruckHose && FF->EquippedExtinguisher)
	{
		const EExtinguisherAgentType CurAgent = FF->EquippedExtinguisher->AgentType;
		const FString CurName = UFireClassificationDataAsset::GetAgentShortName(CurAgent);
		if (CurAgent != Rule.RecommendedAgent)
		{
			return FString::Printf(TEXT("[!] YANLIS SECIM (%s)! Bu %s yangini icin [Q] tusuyla [%s] sec!"), *CurName, *FireClassTag, *RecAgentName);
		}
		return FString::Printf(TEXT("[OK] DOGRU MADDE SECILI: [%s] (%s) - Sol Tik ile sondur!"), *RecAgentName, *FireClassTag);
	}

	return FString::Printf(TEXT("YANGIN SINIFI: %s  |  ONERILEN MADDE: [%s] ([R] Hortum Cek -> [Q] Madde Sec)"), *FireClassTag, *RecAgentName);
}

