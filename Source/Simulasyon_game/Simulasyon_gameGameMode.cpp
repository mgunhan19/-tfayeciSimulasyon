// Copyright Epic Games, Inc. All Rights Reserved.

#include "Simulasyon_gameGameMode.h"
#include "FirefighterCharacter.h"
#include "FireMissionManager.h"
#include "FireSimulationHUD.h"
#include "FireTruckVehicle.h"
#include "FireStationPole.h"
#include "EngineUtils.h"
#include "Engine/World.h"

ASimulasyon_gameGameMode::ASimulasyon_gameGameMode()
{
	DefaultPawnClass = AFirefighterCharacter::StaticClass();
	HUDClass = AFireSimulationHUD::StaticClass();
}

void ASimulasyon_gameGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (GetWorld())
	{
		// 1. Operasyon yöneticisi sahnede yoksa otomatik spawn et
		bool bManagerFound = false;
		for (TActorIterator<AFireMissionManager> It(GetWorld()); It; ++It)
		{
			bManagerFound = true;
			break;
		}

		if (!bManagerFound)
		{
			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			GetWorld()->SpawnActor<AFireMissionManager>(AFireMissionManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
		}

		// 2. İtfaiye Aracı sahnede yoksa otomatik oluştur ve Gercekci_itfaye modeline bağla
		bool bTruckFound = false;
		for (TActorIterator<AFireTruckVehicle> It(GetWorld()); It; ++It)
		{
			bTruckFound = true;
			break;
		}

		if (!bTruckFound)
		{
			AActor* UserTruck = nullptr;
			for (TActorIterator<AActor> It(GetWorld()); It; ++It)
			{
				AActor* A = *It;
				const FString Label = A->GetActorLabel();
				const FString Name = A->GetName();
				if (Label.Contains(TEXT("Gercekci_itfaye"), ESearchCase::IgnoreCase) ||
					Name.Contains(TEXT("Gercekci_itfaye"), ESearchCase::IgnoreCase) ||
					Label.Contains(TEXT("itfaye"), ESearchCase::IgnoreCase) ||
					Name.Contains(TEXT("itfaye"), ESearchCase::IgnoreCase) ||
					Label.Contains(TEXT("itfaiye"), ESearchCase::IgnoreCase) ||
					Name.Contains(TEXT("itfaiye"), ESearchCase::IgnoreCase))
				{
					UserTruck = A;
					break;
				}
			}

			FVector SpawnLoc = FVector(-4200.0f, -500.0f, 10.0f);
			FRotator SpawnRot = FRotator::ZeroRotator;
			if (UserTruck)
			{
				SpawnLoc = UserTruck->GetActorLocation();
				SpawnRot = UserTruck->GetActorRotation();
			}

			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			AFireTruckVehicle* SpawnedTruck = GetWorld()->SpawnActor<AFireTruckVehicle>(AFireTruckVehicle::StaticClass(), SpawnLoc, SpawnRot, SpawnParams);
			if (SpawnedTruck && UserTruck)
			{
				SpawnedTruck->AttachedUserTruck = UserTruck;
			}
		}

		// 3. İtfaiye Kayma Borusu: Yalnızca sahnede itfaiye istasyonu yatağı varsa spawn et
		bool bHasDormitory = false;
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
#if WITH_EDITOR
			const FString Lbl = It->GetActorLabel();
#else
			const FString Lbl = It->GetName();
#endif
			if (Lbl.Contains(TEXT("Station_Bed1"), ESearchCase::IgnoreCase))
			{
				bHasDormitory = true;
				break;
			}
		}

		bool bPoleFound = false;
		for (TActorIterator<AFireStationPole> It(GetWorld()); It; ++It)
		{
			bPoleFound = true;
			break;
		}

		if (bHasDormitory && !bPoleFound)
		{
			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			GetWorld()->SpawnActor<AFireStationPole>(AFireStationPole::StaticClass(), FVector(-4550.0f, 0.0f, 0.0f), FRotator::ZeroRotator, SpawnParams);
		}
	}
}
