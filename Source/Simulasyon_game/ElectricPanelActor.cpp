// Copyright Epic Games, Inc. All Rights Reserved.

#include "ElectricPanelActor.h"
#include "FirefighterCharacter.h"
#include "FireMissionManager.h"
#include "FireActor.h"
#include "FireAudioHelper.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "DrawDebugHelpers.h"

AElectricPanelActor::AElectricPanelActor()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	PanelBody = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PanelBody"));
	PanelBody->SetupAttachment(RootComponent);
	PanelBody->SetRelativeScale3D(FVector(0.15f, 0.45f, 0.65f));
	PanelBody->SetCollisionProfileName(TEXT("BlockAll"));

	SwitchLever = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SwitchLever"));
	SwitchLever->SetupAttachment(PanelBody);
	SwitchLever->SetRelativeLocation(FVector(0.5f, 0.0f, 0.0f));
	SwitchLever->SetRelativeScale3D(FVector(0.5f, 0.2f, 0.35f));
	SwitchLever->SetCollisionProfileName(TEXT("NoCollision"));

	StatusLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("StatusLight"));
	StatusLight->SetupAttachment(PanelBody);
	StatusLight->SetRelativeLocation(FVector(1.0f, 0.0f, 0.35f));
	StatusLight->SetLightColor(FLinearColor(1.0f, 0.1f, 0.1f));
	StatusLight->Intensity = 120.0f;
	StatusLight->AttenuationRadius = 150.0f;
	StatusLight->SetCastShadows(false);

	InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));
	InteractionSphere->SetupAttachment(RootComponent);
	InteractionSphere->SetSphereRadius(180.0f);
	InteractionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractionSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	ArcAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("ArcAudio"));
	ArcAudio->SetupAttachment(RootComponent);
	ArcAudio->bAutoActivate = false;
}

void AElectricPanelActor::BeginPlay()
{
	Super::BeginPlay();

	UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* DarkMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FireSimulation/Environment/FBX/metalDark.metalDark"));
	UMaterialInterface* WhiteMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FireSimulation/Environment/FBX/paintWhite.paintWhite"));

	if (CubeMesh)
	{
		if (PanelBody && !PanelBody->GetStaticMesh())
		{
			PanelBody->SetStaticMesh(CubeMesh);
			if (DarkMat) PanelBody->SetMaterial(0, DarkMat);
		}

		if (SwitchLever && !SwitchLever->GetStaticMesh())
		{
			SwitchLever->SetStaticMesh(CubeMesh);
			if (WhiteMat) SwitchLever->SetMaterial(0, WhiteMat);
		}
	}

	if (ArcAudio)
	{
		UFireAudioHelper::ConfigureAudioComponent(ArcAudio, EFireAudioCategory::Fire);
		ArcAudio->SetSound(UFireAudioHelper::GetElectricArcSound());
		ArcAudio->SetVolumeMultiplier(0.45f * UFireAudioHelper::GetEffectiveVolume());
	}

	UpdateVisuals();
}

void AElectricPanelActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (GetWorld())
	{
		// Elektrik kesilmediyse kısa devre ısınması ve elektrik yangını riski
		if (!bIsPowerCut && !bHasTriggeredElectricalFire && bEnableElectricalFireRisk && ElectricalFireDelaySeconds > 0.0f)
		{
			OverloadPercent = FMath::Clamp(OverloadPercent + (100.0f / ElectricalFireDelaySeconds) * DeltaTime, 0.0f, 100.0f);
			if (ArcAudio && OverloadPercent > 35.0f && !ArcAudio->IsPlaying())
			{
				ArcAudio->Play();
			}
			if (OverloadPercent >= 100.0f)
			{
				TriggerElectricalFire();
			}
		}

		APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
		const float DistToPlayer = PlayerPawn ? FVector::Dist(PlayerPawn->GetActorLocation(), GetActorLocation()) : 100000.0f;

		if (DistToPlayer < 280.0f)
		{
			const FVector TextLoc = GetActorLocation() + FVector(0.0f, 0.0f, 35.0f);

			if (!bIsPowerCut)
			{
				DrawDebugString(GetWorld(), TextLoc,
					FString::Printf(TEXT("⚡ Şalter Açık [E: Kes] | Ark Riski: %%%.0f"), OverloadPercent),
					nullptr, OverloadPercent > 65.0f ? FColor::Red : FColor(255, 215, 0), 0.05f, false, 0.75f);
			}
			else
			{
				DrawDebugString(GetWorld(), TextLoc,
					TEXT("✅ Elektrik Kesildi"),
					nullptr, FColor(50, 255, 120), 0.05f, false, 0.75f);
			}
		}
	}
}

void AElectricPanelActor::TriggerElectricalFire()
{
	if (bHasTriggeredElectricalFire || bIsPowerCut || !GetWorld())
	{
		return;
	}

	bHasTriggeredElectricalFire = true;
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AFireActor* ElecFire = GetWorld()->SpawnActor<AFireActor>(AFireActor::StaticClass(), GetActorLocation() + FVector(25.0f, 0.0f, -20.0f), FRotator::ZeroRotator, SpawnParams);
	if (ElecFire)
	{
		ElecFire->FireClass = EFireClass::ClassC_Electrical;
		ElecFire->InitialStage = EFireStage::Growth;
		ElecFire->CurrentIntensity = 55.0f;
		ElecFire->SetFireStage(EFireStage::Growth);

		for (TActorIterator<AFireMissionManager> It(GetWorld()); It; ++It)
		{
			It->RegisterFireActor(ElecFire);
			break;
		}
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(34, 7.0f, FColor::Red,
			TEXT("⚡🔥 [ELEKTRİK YANGINI!] Şalter indirilmediği için elektrik panosu tutuştu! Su sıkmayın, önce şalteri kesin!"));
	}

	OnElectricalFireTriggered.Broadcast(this);
}

void AElectricPanelActor::Interact(AFirefighterCharacter* Firefighter)
{
	if (!bIsPowerCut)
	{
		CutPower(Firefighter);
	}
}

void AElectricPanelActor::CutPower(AFirefighterCharacter* Interactor)
{
	if (bIsPowerCut)
	{
		return;
	}

	bIsPowerCut = true;
	if (ArcAudio && ArcAudio->IsPlaying())
	{
		ArcAudio->Stop();
	}

	// Elektrik kesildiği için sahnedeki Sınıf C elektrik yangınları artık suyla güvenle söndürülebilir
	if (GetWorld())
	{
		for (TActorIterator<AFireActor> It(GetWorld()); It; ++It)
		{
			if (It->FireClass == EFireClass::ClassC_Electrical)
			{
				It->FireClass = EFireClass::ClassA_Solid;
			}
		}
	}

	UpdateVisuals();

	if (GetWorld())
	{
		UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetFireExtinguishedSound(), GetActorLocation(), 1.0f);
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(31, 5.0f, FColor::Emerald,
			TEXT("⚡ [ANA ELEKTRİK ŞALTERİ İNDİRİLDİ] Binanın elektriği başarıyla kesildi! Elektrik çarpması tehlikesi önlendi."));
	}

	OnElectricCut.Broadcast(this);

	for (TActorIterator<AFireMissionManager> It(GetWorld()); It; ++It)
	{
		It->HandleElectricCut();
		break;
	}
}

void AElectricPanelActor::UpdateVisuals()
{
	if (StatusLight)
	{
		if (bIsPowerCut)
		{
			StatusLight->SetLightColor(FLinearColor(0.1f, 1.0f, 0.3f));
			StatusLight->Intensity = 80.0f;
		}
		else
		{
			StatusLight->SetLightColor(FLinearColor(1.0f, 0.1f, 0.1f));
			StatusLight->Intensity = 150.0f;
		}
	}

	if (SwitchLever)
	{
		SwitchLever->SetRelativeRotation(bIsPowerCut ? FRotator(35.0f, 0.0f, 0.0f) : FRotator(-35.0f, 0.0f, 0.0f));
	}
}
