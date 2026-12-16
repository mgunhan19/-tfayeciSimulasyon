// Copyright Epic Games, Inc. All Rights Reserved.

#include "FireMissionManager.h"
#include "FireClassificationDataAsset.h"
#include "MissionPriorityDataAsset.h"
#include "FireActor.h"
#include "Scenarios/RescueCatActor.h"
#include "Scenarios/TrappedVehicleActor.h"
#include "Scenarios/ForestAnimalActor.h"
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

	// Zorluk seviyesine göre başlangıç rehber seviyesi: Kolay ve Normal'de tam ok/yönlendirme açık (0), Zor'da Uzman (2)
	GuidanceLevelIndex = (Difficulty == EMissionDifficulty::Hard) ? 2 : 0;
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
	return FMath::Clamp(Ratio * 100.0f, 0.0f, 100.0f);
}

void AFireMissionManager::UpdateDynamicSmoke(float DeltaTime)
{
	CurrentSmokePercent = GetSmokePercentage();
	const float SmokeRatio = CurrentSmokePercent / 100.0f; // 1.0 -> 0.0

	// 1. ExponentialHeightFog Güncellemesi
	if (!CachedFogComp && GetWorld())
	{
		for (TActorIterator<AExponentialHeightFog> It(GetWorld()); It; ++It)
		{
			CachedFogComp = It->GetComponent();
			if (CachedFogComp)
			{
				CachedFogComp->SetVolumetricFog(true);
				CachedFogComp->SetVolumetricFogScatteringDistribution(0.65f);
				CachedFogComp->SetVolumetricFogExtinctionScale(1.35f);
				CachedFogComp->FogInscatteringLuminance = FLinearColor(0.05f, 0.045f, 0.045f, 1.0f);
				break;
			}
		}
	}

	if (CachedFogComp)
	{
		if (SmokeRatio <= 0.001f)
		{
			// Son yangın söndü: TÜM DUMAN BİTTİ!
			CachedFogComp->SetFogDensity(0.0f);
			if (CachedFogComp->GetOwner())
			{
				CachedFogComp->GetOwner()->SetActorHiddenInGame(true);
			}
			CachedFogComp->SetVisibility(false);
		}
		else
		{
			if (CachedFogComp->GetOwner() && CachedFogComp->GetOwner()->IsHidden())
			{
				CachedFogComp->GetOwner()->SetActorHiddenInGame(false);
			}
			if (!CachedFogComp->IsVisible())
			{
				CachedFogComp->SetVisibility(true);
			}

			// Ateş söndükçe azalan dinamik duman yoğunluğu (senaryo çarpanı dahil)
			const float TargetDensity = 0.016f * FMath::Clamp(ScenarioSmokeMultiplier, 0.5f, 2.0f) * SmokeRatio;
			const float NewDensity = FMath::FInterpTo(CachedFogComp->FogDensity, TargetDensity, DeltaTime, 2.5f);
			CachedFogComp->SetFogDensity(NewDensity);
		}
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

		Settings.VignetteIntensity = FMath::Clamp((0.35f * SmokeRatio) + (0.30f * HeatPulse), 0.0f, 0.75f);
	}
}

void AFireMissionManager::UpdateStructuralCreaks(float DeltaTime)
{
	if (!GetWorld())
	{
		return;
	}

	StructuralCreakTimer -= DeltaTime;
	if (StructuralCreakTimer > 0.0f)
	{
		return;
	}

	StructuralCreakTimer = FMath::FRandRange(StructuralCreakInterval * 0.7f, StructuralCreakInterval * 1.3f);

	for (TActorIterator<AFireActor> It(GetWorld()); It; ++It)
	{
		if (!It->IsExtinguished() && It->FireStage == EFireStage::FullyDeveloped)
		{
			UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetStructureCreakSound(),
				It->GetActorLocation() + FVector(0, 0, 180.0f), 0.75f * UFireAudioHelper::GetEffectiveVolume(), FMath::FRandRange(0.88f, 1.12f));
			break;
		}
	}
}

// =========================================================================
// AŞAMA 2: ÖNCELİKLENDİRME, KADEMELİ REHBER (TELSİZ KOMUTANI) & SKORLAMA
// =========================================================================

void AFireMissionManager::InitializePriorityList()
{
	bPriorityListInitialized = true;
	ActivePrioritySteps.Empty();
	ActivePriorityIndex = 0;
	TimeOnCurrentPriorityStep = 0.0f;
	CurrentHintStage = 0;
	bHasPriorityTargetLocation = false;

	TArray<FPriorityStepDef> SourceSteps;
	if (ActiveScenarioData && ActiveScenarioData->PriorityListAsset && ActiveScenarioData->PriorityListAsset->PrioritySteps.Num() > 0)
	{
		SourceSteps = ActiveScenarioData->PriorityListAsset->PrioritySteps;
	}
	else
	{
		SourceSteps = UMissionPriorityDataAsset::BuildDefaultPriorityStepsForScenario(ActiveScenario);
	}

	for (const FPriorityStepDef& Def : SourceSteps)
	{
		// Sahne içeriğinde olmayan adımları otomatik süz (ör. gaz vanası yoksa atla)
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
	ActiveCommanderRadioText = FString::Printf(TEXT("⚠️ SIRA İHLALİ! %s (-%d Puan)"), *CommanderWarning, ScorePenalty);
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
	case EPriorityTaskType::EnsureSafetyAndApproach:
		return bArrivedAtScene;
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
	UWorld* World = GetWorld();
	if (!World) return false;

	const EPriorityTaskType TaskType = static_cast<EPriorityTaskType>(TaskTypeRaw);
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(World, 0);
	const FVector RefPos = PlayerPawn ? PlayerPawn->GetActorLocation() : FVector::ZeroVector;

	switch (TaskType)
	{
	case EPriorityTaskType::EnsureSafetyAndApproach:
		OutLoc = IncidentLocation + FVector(0.0f, 0.0f, 120.0f);
		return true;

	case EPriorityTaskType::ShutOffGas:
		if (GasValveActor)
		{
			OutLoc = GasValveActor->GetActorLocation() + FVector(0.0f, 0.0f, 70.0f);
			return true;
		}
		return false;

	case EPriorityTaskType::ShutOffElectricity:
		if (ElectricPanelActor)
		{
			OutLoc = ElectricPanelActor->GetActorLocation() + FVector(0.0f, 0.0f, 70.0f);
			return true;
		}
		return false;

	case EPriorityTaskType::RescueCivilians:
	{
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
					OutLoc = It->GetActorLocation() + FVector(0.0f, 0.0f, 95.0f);
					bFound = true;
				}
			}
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
					OutLoc = It->GetActorLocation() + FVector(0.0f, 0.0f, 95.0f);
					bFound = true;
				}
			}
		}
		return bFound;
	}

	case EPriorityTaskType::RescueCat:
		for (TActorIterator<ARescueCatActor> It(World); It; ++It)
		{
			OutLoc = It->GetActorLocation() + FVector(0.0f, 0.0f, 55.0f);
			return true;
		}
		return false;

	case EPriorityTaskType::VehicleExtrication:
		for (TActorIterator<ATrappedVehicleActor> It(World); It; ++It)
		{
			OutLoc = It->GetActorLocation() + FVector(0.0f, 0.0f, 110.0f);
			return true;
		}
		return false;

	case EPriorityTaskType::ExtinguishFires:
	case EPriorityTaskType::CreateFirebreak:
	{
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
					OutLoc = It->GetActorLocation() + FVector(0.0f, 0.0f, 100.0f);
					bFound = true;
				}
			}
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
				ActiveCommanderRadioText = FString::Printf(TEXT("✅ KOMUTAN: \"%s\" doğru sırada tamamlandı! (+%d Puan)"), *Step.StepTitle, Step.ProperOrderBonus);
				CommanderRadioTimer = 4.5f;
			}
			else if (i > ActivePriorityIndex && ActivePriorityIndex < ActivePrioritySteps.Num())
			{
				// Önceki kritik adımlar atlanarak tamamlandı -> Sıra ihlali!
				const FRuntimePriorityEntry& SkippedStep = ActivePrioritySteps[ActivePriorityIndex];
				if (!SkippedStep.bSequenceViolated &&
					(SkippedStep.TaskTypeRaw == static_cast<uint8>(EPriorityTaskType::ShutOffGas) ||
					 SkippedStep.TaskTypeRaw == static_cast<uint8>(EPriorityTaskType::ShutOffElectricity)))
				{
					ActivePrioritySteps[ActivePriorityIndex].bSequenceViolated = true;
					RecordSequenceViolation(FString::Printf(TEXT("Önce \"%s\" tamamlanmalıydı!"), *SkippedStep.StepTitle), SkippedStep.ViolationPenalty);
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

	if (ActivePriorityIndex != PrevActive)
	{
		TimeOnCurrentPriorityStep = 0.0f;
		CurrentHintStage = 0;
	}

	if (ActivePriorityIndex >= ActivePrioritySteps.Num())
	{
		bHasPriorityTargetLocation = false;
		return;
	}

	// 3. Aktif adımın 3D hedef konumunu çöz (Üst katta direk -> Garajda kamyon -> Olay yeri -> Görev hedefi)
	const FRuntimePriorityEntry& CurrentStep = ActivePrioritySteps[ActivePriorityIndex];
	bHasPriorityTargetLocation = false;
	if (UWorld* World = GetWorld())
	{
		APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(World, 0);
		AFirefighterCharacter* FF = Cast<AFirefighterCharacter>(PlayerPawn);

		// Üst kattaysa önce istasyon direğine ok göster!
		if (FF && FF->GetActorLocation().Z > 240.0f)
		{
			for (TActorIterator<AFireStationPole> PoleIt(World); PoleIt; ++PoleIt)
			{
				ActivePriorityTargetLocation = PoleIt->GetActorLocation() + FVector(0.0f, 0.0f, PoleIt->TopZ + 80.0f);
				bHasPriorityTargetLocation = true;
				break;
			}
		}

		// Garajda yaya ve olay yerine ulaşmadıysa önce itfaiye aracına ok göster!
		if (!bHasPriorityTargetLocation && !bArrivedAtScene && FF != nullptr)
		{
			for (TActorIterator<AFireTruckVehicle> TruckIt(World); TruckIt; ++TruckIt)
			{
				ActivePriorityTargetLocation = TruckIt->GetActorLocation() + FVector(0.0f, 0.0f, 260.0f);
				bHasPriorityTargetLocation = true;
				break;
			}
		}

		if (!bHasPriorityTargetLocation)
		{
			bHasPriorityTargetLocation = ResolvePriorityTargetLocation(CurrentStep.TaskTypeRaw, ActivePriorityTargetLocation);
		}

		// 3D Dünya İçi Parlak Yönlendirme Oku (Yeni Başlayan & Gerçekçi modlarda hedef üstünde daima görünür!)
		if (bHasPriorityTargetLocation && GuidanceLevelIndex < 2)
		{
			const float Bob = 30.0f * FMath::Sin(World->GetTimeSeconds() * 4.5f);
			const FVector ArrowTop = ActivePriorityTargetLocation + FVector(0.0f, 0.0f, 210.0f + Bob);
			const FVector ArrowTip = ActivePriorityTargetLocation + FVector(0.0f, 0.0f, 65.0f + Bob);
			DrawDebugDirectionalArrow(World, ArrowTop, ArrowTip, 95.0f, FColor(255, 220, 30), false, 0.06f, 0, 8.0f);
		}
	}

	// 4. Rehber seviyesine göre kademeli ipucu ilerlet:
	// 0 = Yeni Başlayan (anında yönlendirme oku + telsiz + vurgu)
	// 1 = Gerçekçi (hedef vurgu + gecikmeli ok)
	// 2 = Uzman (rehber tamamen kapalı)
	if (GuidanceLevelIndex >= 2)
	{
		CurrentHintStage = 0;
		return;
	}

	// Yeni Başlayan modda 3D ok ve ekran yönlendirme oku hemen aktif olsun!
	if (GuidanceLevelIndex == 0 && CurrentHintStage < 3)
	{
		CurrentHintStage = 3;
	}

	TimeOnCurrentPriorityStep += DeltaTime;
	const float DelayMult = (GuidanceLevelIndex == 0) ? 0.5f : 1.5f;

	const float RadioDelay = CurrentStep.RadioHintDelaySec * DelayMult;
	const float HighlightDelay = CurrentStep.HighlightHintDelaySec * DelayMult;
	const float ArrowDelay = CurrentStep.ArrowHintDelaySec * DelayMult;

	if (CurrentHintStage < 1 && TimeOnCurrentPriorityStep >= RadioDelay)
	{
		CurrentHintStage = 1;
		HintsUsedCount++;
		TotalScore = FMath::Max(0, TotalScore - 10);
		ActiveCommanderRadioText = FString::Printf(TEXT("📻 %s"), *CurrentStep.RadioReminderText);
		CommanderRadioTimer = 7.0f;
		if (USoundWave* RadioSnd = UFireAudioHelper::GetRadioStaticSound())
		{
			UGameplayStatics::PlaySound2D(this, RadioSnd, 0.55f * UFireAudioHelper::GetEffectiveVolume(), 1.05f);
		}
	}
	else if (CurrentHintStage < 2 && TimeOnCurrentPriorityStep >= HighlightDelay)
	{
		CurrentHintStage = 2;
		HintsUsedCount++;
		TotalScore = FMath::Max(0, TotalScore - 10);
		ActiveCommanderRadioText = FString::Printf(TEXT("📍 KOMUTAN TARİFİ: %s"), *CurrentStep.LocationHintText);
		CommanderRadioTimer = 7.0f;
	}
	else if (CurrentHintStage < 3 && GuidanceLevelIndex == 0 && TimeOnCurrentPriorityStep >= ArrowDelay)
	{
		CurrentHintStage = 3;
		HintsUsedCount++;
		TotalScore = FMath::Max(0, TotalScore - 15);
		ActiveCommanderRadioText = FString::Printf(TEXT("🧭 YÖNLENDİRME OKU AKTİF: %s"), *CurrentStep.StepTitle);
		CommanderRadioTimer = 6.0f;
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

	if (FF && FF->GetActorLocation().Z > 240.0f)
	{
		for (TActorIterator<AFireStationPole> PoleIt(World); PoleIt; ++PoleIt)
		{
			return TEXT("1. ADIM: Sarı okun gösterdiği İSTASYON DİREĞİNE yaklaşıp [F] ile garaja in!");
		}
	}

	if (!bArrivedAtScene)
	{
		if (FF)
		{
			return TEXT("2. ADIM: Sarı okun gösterdiği İTFAİYE ARACINA [E] ile bin ve yoldaki yeşil okları takip et!");
		}
		return FString::Printf(TEXT("3. ADIM: Yeşil yönlendirme oklarını takip ederek olay yerine sür! (Kalan: %.0f m)"), GetDistanceToIncidentMeters());
	}

	if (ActivePrioritySteps.IsValidIndex(ActivePriorityIndex))
	{
		const FRuntimePriorityEntry& Step = ActivePrioritySteps[ActivePriorityIndex];
		const EPriorityTaskType T = static_cast<EPriorityTaskType>(Step.TaskTypeRaw);
		switch (T)
		{
		case EPriorityTaskType::ShutOffGas:
			return TEXT("ÖNCELİK: Önce ANA DOĞALGAZ VANASINI bulup [E] ile kapat (Patlama riskini önle)!");
		case EPriorityTaskType::ShutOffElectricity:
			return TEXT("ÖNCELİK: Önce ANA ELEKTRİK ŞALTERİNİ [E] ile kapat (Suyla çarpılma riski)!");
		case EPriorityTaskType::RescueAnimals:
			return TEXT("ÖNCELİK: Orman hayvanlarına yaklaşıp [H] ile yönlendirme sinyali ver ve güvenli alana sür!");
		case EPriorityTaskType::RescueCivilians:
			return TEXT("ÖNCELİK: Sivillere yaklaşıp [E] ile kucağına al ve yeşil tahliye bölgesine taşı!");
		case EPriorityTaskType::RescueCat:
			return TEXT("ÖNCELİK: Araçtan [K] ile merdiveni indir, ağaca sabitle, [F] ile tırmanıp [E] ile kediyi al!");
		case EPriorityTaskType::VehicleExtrication:
			return TEXT("ÖNCELİK: Sıkışmış aracın yanında [E] tuşuna basılı tutarak hidrolik kesiciyle kapıyı aç!");
		case EPriorityTaskType::ExtinguishFires:
			if (FF && !FF->bHasTruckHose)
			{
				return TEXT("ÖNCELİK: Önce itfaiye aracının yanına gidip [R] tuşuyla HORTUMU ÇEK!");
			}
			return TEXT("ÖNCELİK: Sol Tık ile yangın odaklarını söndür! (Aşağıdaki önerilen maddeyi [Q] ile seç)");
		default:
			return Step.StepTitle;
		}
	}

	return TEXT("Tüm görevler tamamlandı!");
}

FString AFireMissionManager::GetRecommendedToolInstruction() const
{
	if (ActiveScenario == EMissionScenario::CatRescue)
	{
		return TEXT("GEREKLİ EKİPMAN: [K] Teleskopik Merdiven  |  [F] Tırman  |  [E] Kediyi Al");
	}

	const FFireClassRule Rule = UFireClassificationDataAsset::GetDefaultRuleForClass(ActiveFireClass);
	const FString RecAgentName = UFireClassificationDataAsset::GetAgentShortName(Rule.RecommendedAgent);
	const FString FireClassTag = UFireClassificationDataAsset::GetFireClassShortName(ActiveFireClass);

	UWorld* World = GetWorld();
	AFirefighterCharacter* FF = World ? Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)) : nullptr;
	if (FF && FF->bHasTruckHose && FF->EquippedExtinguisher)
	{
		const EExtinguisherAgentType CurAgent = FF->EquippedExtinguisher->AgentType;
		const FString CurName = UFireClassificationDataAsset::GetAgentShortName(CurAgent);
		if (CurAgent != Rule.RecommendedAgent)
		{
			return FString::Printf(TEXT("⚠️ YANLIŞ SEÇİM (%s)! Bu %s yangını için [Q] tuşuyla [%s] seç!"), *CurName, *FireClassTag, *RecAgentName);
		}
		return FString::Printf(TEXT("✅ DOĞRU MADDE SEÇİLİ: [%s] (%s) — Sol Tık ile söndür!"), *RecAgentName, *FireClassTag);
	}

	return FString::Printf(TEXT("YANGIN SINIFI: %s  |  ÖNERİLEN MADDE: [%s] ([R] Hortum Çek -> [Q] Madde Seç)"), *FireClassTag, *RecAgentName);
}

