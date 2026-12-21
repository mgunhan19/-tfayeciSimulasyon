// Copyright Epic Games, Inc. All Rights Reserved.

#include "FireGearLockerActor.h"
#include "FirefighterCharacter.h"
#include "FireMissionManager.h"
#include "FireAudioHelper.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"

AFireGearLockerActor::AFireGearLockerActor()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	// Açık kırmızı itfaiyeci teçhizat dolabı çerçevesi (sırt + yan duvarlar + üst raf)
	LockerBackMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LockerBackMesh"));
	LockerBackMesh->SetupAttachment(RootComponent);
	LockerBackMesh->SetRelativeLocation(FVector(-26.0f, 0.0f, 105.0f));
	LockerBackMesh->SetRelativeScale3D(FVector(0.08f, 1.10f, 2.10f));
	LockerBackMesh->SetCollisionProfileName(TEXT("BlockAll"));

	LockerSideLeftMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LockerSideLeftMesh"));
	LockerSideLeftMesh->SetupAttachment(RootComponent);
	LockerSideLeftMesh->SetRelativeLocation(FVector(0.0f, -54.0f, 105.0f));
	LockerSideLeftMesh->SetRelativeScale3D(FVector(0.56f, 0.06f, 2.10f));
	LockerSideLeftMesh->SetCollisionProfileName(TEXT("NoCollision"));

	LockerSideRightMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LockerSideRightMesh"));
	LockerSideRightMesh->SetupAttachment(RootComponent);
	LockerSideRightMesh->SetRelativeLocation(FVector(0.0f, 54.0f, 105.0f));
	LockerSideRightMesh->SetRelativeScale3D(FVector(0.56f, 0.06f, 2.10f));
	LockerSideRightMesh->SetCollisionProfileName(TEXT("NoCollision"));

	LockerShelfMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LockerShelfMesh"));
	LockerShelfMesh->SetupAttachment(RootComponent);
	LockerShelfMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 162.0f));
	LockerShelfMesh->SetRelativeScale3D(FVector(0.54f, 1.06f, 0.05f));
	LockerShelfMesh->SetCollisionProfileName(TEXT("NoCollision"));

	// Askıda duran yanmaz koyu lacivert ceket + reflektör şerit
	HangingJacketMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HangingJacketMesh"));
	HangingJacketMesh->SetupAttachment(RootComponent);
	HangingJacketMesh->SetRelativeLocation(FVector(-2.0f, -14.0f, 108.0f));
	HangingJacketMesh->SetRelativeScale3D(FVector(0.18f, 0.44f, 0.78f));
	HangingJacketMesh->SetCollisionProfileName(TEXT("NoCollision"));

	JacketStripeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("JacketStripeMesh"));
	JacketStripeMesh->SetupAttachment(HangingJacketMesh);
	JacketStripeMesh->SetRelativeLocation(FVector(4.0f, 0.0f, -10.0f));
	JacketStripeMesh->SetRelativeScale3D(FVector(1.04f, 1.04f, 0.14f));
	JacketStripeMesh->SetCollisionProfileName(TEXT("NoCollision"));

	// Üst rafta parlayan kırmızı itfaiye kaskı
	RackHelmetDomeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RackHelmetDomeMesh"));
	RackHelmetDomeMesh->SetupAttachment(RootComponent);
	RackHelmetDomeMesh->SetRelativeLocation(FVector(2.0f, 0.0f, 178.0f));
	RackHelmetDomeMesh->SetRelativeScale3D(FVector(0.28f, 0.26f, 0.26f));
	RackHelmetDomeMesh->SetCollisionProfileName(TEXT("NoCollision"));

	RackHelmetBrimMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RackHelmetBrimMesh"));
	RackHelmetBrimMesh->SetupAttachment(RootComponent);
	RackHelmetBrimMesh->SetRelativeLocation(FVector(4.0f, 0.0f, 169.0f));
	RackHelmetBrimMesh->SetRelativeScale3D(FVector(0.38f, 0.34f, 0.03f));
	RackHelmetBrimMesh->SetCollisionProfileName(TEXT("NoCollision"));

	// Dolap sağ köşesinde SCBA oksijen tüpü
	RackSCBATankMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RackSCBATankMesh"));
	RackSCBATankMesh->SetupAttachment(RootComponent);
	RackSCBATankMesh->SetRelativeLocation(FVector(2.0f, 26.0f, 92.0f));
	RackSCBATankMesh->SetRelativeScale3D(FVector(0.16f, 0.16f, 0.52f));
	RackSCBATankMesh->SetCollisionProfileName(TEXT("NoCollision"));

	LockerLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("LockerLight"));
	LockerLight->SetupAttachment(RootComponent);
	LockerLight->SetRelativeLocation(FVector(55.0f, 0.0f, 185.0f));
	LockerLight->SetLightColor(FLinearColor(0.25f, 0.90f, 1.0f));
	LockerLight->IntensityUnits = ELightUnits::Candelas;
	LockerLight->Intensity = 42.0f;
	LockerLight->AttenuationRadius = 420.0f;
	LockerLight->SetCastShadows(false);
}

void AFireGearLockerActor::BeginPlay()
{
	Super::BeginPlay();

	UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* SphereMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UStaticMesh* CylMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	auto MakeMat = [&](const FLinearColor& Col, float Met, float Rough, const FLinearColor& Emissive = FLinearColor::Black) -> UMaterialInstanceDynamic*
	{
		if (!BaseMat) return nullptr;
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(BaseMat, this);
		if (M)
		{
			M->SetVectorParameterValue(FName(TEXT("Color")), Col);
			M->SetVectorParameterValue(FName(TEXT("BaseColor")), Col);
			M->SetVectorParameterValue(FName(TEXT("EmissiveColor")), Emissive);
			M->SetScalarParameterValue(FName(TEXT("Metallic")), Met);
			M->SetScalarParameterValue(FName(TEXT("Roughness")), Rough);
		}
		return M;
	};

	UMaterialInstanceDynamic* LockerRedMat = MakeMat(FLinearColor(0.62f, 0.06f, 0.05f), 0.35f, 0.45f);
	UMaterialInstanceDynamic* ShelfMetalMat = MakeMat(FLinearColor(0.18f, 0.20f, 0.24f), 0.65f, 0.35f);
	UMaterialInstanceDynamic* JacketNavyMat = MakeMat(FLinearColor(0.05f, 0.07f, 0.12f), 0.05f, 0.85f);
	UMaterialInstanceDynamic* NeonYellowMat = MakeMat(FLinearColor(0.95f, 0.92f, 0.12f), 0.10f, 0.35f, FLinearColor(0.55f, 0.55f, 0.05f));
	UMaterialInstanceDynamic* HelmetRedMat = MakeMat(FLinearColor(0.92f, 0.05f, 0.04f), 0.25f, 0.20f);
	UMaterialInstanceDynamic* TankMat = MakeMat(FLinearColor(0.12f, 0.16f, 0.22f), 0.65f, 0.28f);

	if (CubeMesh)
	{
		if (LockerBackMesh) { LockerBackMesh->SetStaticMesh(CubeMesh); if (LockerRedMat) LockerBackMesh->SetMaterial(0, LockerRedMat); }
		if (LockerSideLeftMesh) { LockerSideLeftMesh->SetStaticMesh(CubeMesh); if (LockerRedMat) LockerSideLeftMesh->SetMaterial(0, LockerRedMat); }
		if (LockerSideRightMesh) { LockerSideRightMesh->SetStaticMesh(CubeMesh); if (LockerRedMat) LockerSideRightMesh->SetMaterial(0, LockerRedMat); }
		if (LockerShelfMesh) { LockerShelfMesh->SetStaticMesh(CubeMesh); if (ShelfMetalMat) LockerShelfMesh->SetMaterial(0, ShelfMetalMat); }
		if (HangingJacketMesh) { HangingJacketMesh->SetStaticMesh(CubeMesh); if (JacketNavyMat) HangingJacketMesh->SetMaterial(0, JacketNavyMat); }
		if (JacketStripeMesh) { JacketStripeMesh->SetStaticMesh(CubeMesh); if (NeonYellowMat) JacketStripeMesh->SetMaterial(0, NeonYellowMat); }
	}
	if (SphereMesh && RackHelmetDomeMesh)
	{
		RackHelmetDomeMesh->SetStaticMesh(SphereMesh);
		if (HelmetRedMat) RackHelmetDomeMesh->SetMaterial(0, HelmetRedMat);
	}
	if (CylMesh && RackHelmetBrimMesh)
	{
		RackHelmetBrimMesh->SetStaticMesh(CylMesh);
		if (HelmetRedMat) RackHelmetBrimMesh->SetMaterial(0, HelmetRedMat);
	}
	if (CylMesh && RackSCBATankMesh)
	{
		RackSCBATankMesh->SetStaticMesh(CylMesh);
		if (TankMat) RackSCBATankMesh->SetMaterial(0, TankMat);
	}
}

void AFireGearLockerActor::StartEquippingGear(AFirefighterCharacter* Firefighter)
{
	if (!Firefighter || bGearTaken || bIsDressing)
	{
		return;
	}

	DressingPlayer = Firefighter;
	bIsDressing = true;
	DressingElapsed = 0.0f;
	DressingProgressPercent = 0.0f;
	AppliedStage = 0;
	CurrentDressingStepLabel = TEXT("1/3 Yanmaz itfaiye tulumu giyiliyor...");

	UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetRadioStaticSound(),
		GetActorLocation(), 0.55f * UFireAudioHelper::GetEffectiveVolume(), 1.25f);
}

void AFireGearLockerActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (bGearTaken)
	{
		bIsPlayerNearby = false;
		if (LockerLight && LockerLight->Intensity > 10.0f)
		{
			LockerLight->SetLightColor(FLinearColor(0.20f, 0.95f, 0.45f));
			LockerLight->SetIntensity(FMath::FInterpTo(LockerLight->Intensity, 10.0f, DeltaTime, 4.0f));
		}
		return;
	}

	AFirefighterCharacter* Player = Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
	if (!Player || Player->bIsSleepingInBed)
	{
		bIsPlayerNearby = false;
		return;
	}

	bIsPlayerNearby = (FVector::Dist2D(Player->GetActorLocation(), GetActorLocation()) <= InteractionRadiusCm);

	if (LockerLight)
	{
		const float Pulse = 36.0f + 22.0f * FMath::Sin(World->GetTimeSeconds() * 5.0f);
		LockerLight->SetIntensity(Pulse);
	}

	if (!bIsDressing || !IsValid(DressingPlayer))
	{
		return;
	}

	const float TotalDuration = 1.65f;
	DressingElapsed += DeltaTime;
	DressingProgressPercent = FMath::Clamp((DressingElapsed / TotalDuration) * 100.0f, 0.0f, 100.0f);

	// Aşama 1: Reflektörlü yanmaz tulum giyildi
	if (AppliedStage < 1 && DressingElapsed >= 0.45f)
	{
		AppliedStage = 1;
		DressingPlayer->EquipTurnoutGearStage(1);
		if (HangingJacketMesh) HangingJacketMesh->SetVisibility(false, true);
		CurrentDressingStepLabel = TEXT("2/3 SCBA oksijen tupu ve maske takiliyor...");
		UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetDoorBreachSound(),
			GetActorLocation(), 0.35f * UFireAudioHelper::GetEffectiveVolume(), 1.45f);
	}

	// Aşama 2: SCBA oksijen tüpü + maske + telsiz takıldı
	if (AppliedStage < 2 && DressingElapsed >= 1.05f)
	{
		AppliedStage = 2;
		DressingPlayer->EquipTurnoutGearStage(2);
		if (RackSCBATankMesh) RackSCBATankMesh->SetVisibility(false);
		CurrentDressingStepLabel = TEXT("3/3 Kirmizi itfaiye kaski ve fener takiliyor...");
		UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetDoorBreachSound(),
			GetActorLocation(), 0.38f * UFireAudioHelper::GetEffectiveVolume(), 1.60f);
	}

	// Aşama 3: Kask + fener takıldı -> Operasyona hazır!
	if (DressingElapsed >= TotalDuration)
	{
		AppliedStage = 3;
		bIsDressing = false;
		bGearTaken = true;
		DressingProgressPercent = 100.0f;
		DressingPlayer->EquipTurnoutGearStage(3);

		if (RackHelmetDomeMesh) RackHelmetDomeMesh->SetVisibility(false);
		if (RackHelmetBrimMesh) RackHelmetBrimMesh->SetVisibility(false);

		UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetFireExtinguishedSound(),
			GetActorLocation(), 0.85f * UFireAudioHelper::GetEffectiveVolume(), 1.15f);

		for (TActorIterator<AFireMissionManager> MgrIt(World); MgrIt; ++MgrIt)
		{
			// Öncelik adım sistemi aktifse puan & telsiz onayını FireMissionManager verir; değilse yedek olarak bildir
			if (MgrIt->GetPriorityStepCount() == 0)
			{
				MgrIt->TotalScore += 100;
				MgrIt->ActiveCommanderRadioText = TEXT("[OK] KOMUTAN: Kiyafet, kask ve SCBA hazir (+100 Puan)! Simdi istasyon direginden [F] ile garaja in!");
				MgrIt->CommanderRadioTimer = 5.0f;
			}
			break;
		}
	}
}
