// Copyright Epic Games, Inc. All Rights Reserved.

#include "GasValveActor.h"
#include "FirefighterCharacter.h"
#include "FireMissionManager.h"
#include "FireActor.h"
#include "FireAudioHelper.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "DrawDebugHelpers.h"

AGasValveActor::AGasValveActor()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	PipeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PipeMesh"));
	PipeMesh->SetupAttachment(RootComponent);
	PipeMesh->SetRelativeScale3D(FVector(0.12f, 0.12f, 0.5f));
	PipeMesh->SetCollisionProfileName(TEXT("BlockAll"));

	ValveHandle = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ValveHandle"));
	ValveHandle->SetupAttachment(PipeMesh);
	ValveHandle->SetRelativeLocation(FVector(0.0f, 0.0f, 0.2f));
	ValveHandle->SetRelativeScale3D(FVector(1.8f, 1.8f, 0.15f));
	ValveHandle->SetCollisionProfileName(TEXT("NoCollision"));

	StatusLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("StatusLight"));
	StatusLight->SetupAttachment(RootComponent);
	StatusLight->SetRelativeLocation(FVector(0.0f, 0.0f, 35.0f));
	StatusLight->SetLightColor(FLinearColor(1.0f, 0.3f, 0.0f));
	StatusLight->Intensity = 120.0f;
	StatusLight->AttenuationRadius = 150.0f;
	StatusLight->SetCastShadows(false);

	InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));
	InteractionSphere->SetupAttachment(RootComponent);
	InteractionSphere->SetSphereRadius(180.0f);
	InteractionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractionSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
}

void AGasValveActor::BeginPlay()
{
	Super::BeginPlay();

	UStaticMesh* CylinderMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UMaterialInterface* DarkMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FireSimulation/Environment/FBX/metalDark.metalDark"));

	if (CylinderMesh)
	{
		if (PipeMesh && !PipeMesh->GetStaticMesh())
		{
			PipeMesh->SetStaticMesh(CylinderMesh);
			if (DarkMat) PipeMesh->SetMaterial(0, DarkMat);
		}

		if (ValveHandle && !ValveHandle->GetStaticMesh())
		{
			ValveHandle->SetStaticMesh(CylinderMesh);
			if (DarkMat) ValveHandle->SetMaterial(0, DarkMat);
		}
	}

	UpdateVisuals();
}

void AGasValveActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (GetWorld())
	{
		// Gaz vanası açıksa ve yakında aktif yangın varsa gaz birikmesi / patlama riski
		if (!bIsGasCut && !bHasExploded && bEnableExplosionRisk && ExplosionCountdownSeconds > 0.0f)
		{
			bool bFireNearby = false;
			for (TActorIterator<AFireActor> It(GetWorld()); It; ++It)
			{
				if (!It->IsExtinguished() && FVector::Dist(It->GetActorLocation(), GetActorLocation()) <= FireDetectionRadius)
				{
					bFireNearby = true;
					break;
				}
			}

			if (bFireNearby)
			{
				GasLeakPercent = FMath::Clamp(GasLeakPercent + (100.0f / ExplosionCountdownSeconds) * DeltaTime, 0.0f, 100.0f);
				if (GasLeakPercent >= 100.0f)
				{
					TriggerGasExplosion();
				}
			}
		}

		APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
		const float DistToPlayer = PlayerPawn ? FVector::Dist(PlayerPawn->GetActorLocation(), GetActorLocation()) : 100000.0f;

		if (DistToPlayer < 280.0f)
		{
			const FVector TextLoc = GetActorLocation() + FVector(0.0f, 0.0f, 35.0f);

			if (!bIsGasCut)
			{
				DrawDebugString(GetWorld(), TextLoc,
					FString::Printf(TEXT("🎛️ Gaz Vanası Açık [E: Kapat] | Risk: %%%.0f"), GasLeakPercent),
					nullptr, GasLeakPercent > 65.0f ? FColor::Red : FColor(255, 130, 20), 0.05f, false, 0.75f);
			}
			else
			{
				DrawDebugString(GetWorld(), TextLoc,
					TEXT("✅ Gaz Kapatıldı"),
					nullptr, FColor(50, 255, 120), 0.05f, false, 0.75f);
			}
		}
	}
}

void AGasValveActor::TriggerGasExplosion()
{
	if (bHasExploded || bIsGasCut || !GetWorld())
	{
		return;
	}

	bHasExploded = true;
	UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetGasExplosionSound(), GetActorLocation(), 1.4f);

	// Mutfak gaz hattında yeni bir Sınıf B (Gaz/Sıvı) alev parlaması oluştur
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AFireActor* GasFire = GetWorld()->SpawnActor<AFireActor>(AFireActor::StaticClass(), GetActorLocation() + FVector(0.0f, 0.0f, 20.0f), FRotator::ZeroRotator, SpawnParams);
	if (GasFire)
	{
		GasFire->FireClass = EFireClass::ClassB_Liquid;
		GasFire->InitialStage = EFireStage::FullyDeveloped;
		GasFire->CurrentIntensity = 95.0f;
		GasFire->SetFireStage(EFireStage::FullyDeveloped);

		for (TActorIterator<AFireMissionManager> It(GetWorld()); It; ++It)
		{
			It->RegisterFireActor(GasFire);
			break;
		}
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(33, 7.0f, FColor::Red,
			TEXT("💥 [GAZ PATLAMASI!] Doğalgaz vanası kapatılmadığı için mutfakta gaz parlaması meydana geldi!"));
	}

	OnGasExplosion.Broadcast(this);
}

void AGasValveActor::Interact(AFirefighterCharacter* Firefighter)
{
	if (!bIsGasCut)
	{
		ShutOffGas(Firefighter);
	}
}

void AGasValveActor::ShutOffGas(AFirefighterCharacter* Interactor)
{
	if (bIsGasCut)
	{
		return;
	}

	bIsGasCut = true;
	UpdateVisuals();

	if (GetWorld())
	{
		UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetFireExtinguishedSound(), GetActorLocation(), 1.0f);
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(32, 5.0f, FColor::Emerald,
			TEXT("🎛️ [DOĞALGAZ VANASI KAPATILDI] Mutfaktaki doğalgaz hattı güvenle kesildi! Patlama riski sıfırlandı."));
	}

	OnGasCut.Broadcast(this);

	for (TActorIterator<AFireMissionManager> It(GetWorld()); It; ++It)
	{
		It->HandleGasCut();
		break;
	}
}

void AGasValveActor::UpdateVisuals()
{
	if (StatusLight)
	{
		if (bIsGasCut)
		{
			StatusLight->SetLightColor(FLinearColor(0.1f, 1.0f, 0.3f));
			StatusLight->Intensity = 80.0f;
		}
		else
		{
			StatusLight->SetLightColor(FLinearColor(1.0f, 0.3f, 0.0f));
			StatusLight->Intensity = 150.0f;
		}
	}

	if (ValveHandle)
	{
		ValveHandle->SetRelativeRotation(bIsGasCut ? FRotator(0.0f, 90.0f, 0.0f) : FRotator(0.0f, 0.0f, 0.0f));
	}
}
