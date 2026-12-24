// Copyright Epic Games, Inc. All Rights Reserved.

#include "FireGearLockerActor.h"
#include "FirefighterCharacter.h"
#include "FireMissionManager.h"
#include "FireAudioHelper.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Sound/SoundWaveProcedural.h"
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
	LockerLight->SetLightColor(FLinearColor(1.0f, 0.90f, 0.72f));
	LockerLight->IntensityUnits = ELightUnits::Candelas;
	LockerLight->Intensity = 7.0f;
	LockerLight->AttenuationRadius = 300.0f;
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
	// Rafta karakterin taktığı gerçek kask dursun (paket yoksa basit şekil kalır)
	UStaticMesh* RealHelmet = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Fab/Firefighter_Helmet/base.base"));
	UMaterialInterface* RealHelmetMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FireSimulation/Models/Kask/M_ItfaiyeKaski.M_ItfaiyeKaski"));
	if (RealHelmet && RealHelmetMat && RackHelmetDomeMesh)
	{
		bUsingRealHelmet = true;
		RackHelmetDomeMesh->SetStaticMesh(RealHelmet);
		RackHelmetDomeMesh->SetMaterial(0, RealHelmetMat);
		RackHelmetDomeMesh->SetRelativeLocation(FVector(2.0f, 0.0f, 166.0f));
		RackHelmetDomeMesh->SetRelativeScale3D(FVector(0.19f));
	}
	if (CylMesh && RackHelmetBrimMesh && !bUsingRealHelmet)
	{
		RackHelmetBrimMesh->SetStaticMesh(CylMesh);
		if (HelmetRedMat) RackHelmetBrimMesh->SetMaterial(0, HelmetRedMat);
	}
	if (CylMesh && RackSCBATankMesh)
	{
		RackSCBATankMesh->SetStaticMesh(CylMesh);
		if (TankMat) RackSCBATankMesh->SetMaterial(0, TankMat);
	}

	// İstasyonla aynı tarzdaki gerçek dolap, ceket ve tüp modelleri (yoksa basit şekiller kalır)
	auto UseModel = [](UStaticMeshComponent* Comp, UStaticMesh* Model, const FVector& Location, float Scale)
	{
		if (!Comp || !Model) return;
		Comp->SetStaticMesh(Model);
		Comp->EmptyOverrideMaterials();
		Comp->SetRelativeLocation(Location);
		Comp->SetRelativeScale3D(FVector(Scale));
	};
	UStaticMesh* LockerModel = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/FireSimulation/Istasyon/Modeller/SM_GiyinmeDolabi.SM_GiyinmeDolabi"));
	UStaticMesh* JacketModel = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/FireSimulation/Istasyon/Modeller/SM_ItfaiyeciCeketi.SM_ItfaiyeciCeketi"));
	UStaticMesh* TankModel = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/FireSimulation/Istasyon/Modeller/SM_OksijenTupu.SM_OksijenTupu"));
	if (LockerModel && JacketModel && TankModel)
	{
		UseModel(LockerBackMesh, LockerModel, FVector::ZeroVector, 1.0f);
		UseModel(HangingJacketMesh, JacketModel, FVector(-1.0f, 12.0f, 107.0f), 0.92f);
		UseModel(RackSCBATankMesh, TankModel, FVector(-12.0f, -36.0f, 90.0f), 1.0f);
		for (UStaticMeshComponent* Old : { LockerSideLeftMesh, LockerSideRightMesh, LockerShelfMesh, JacketStripeMesh })
		{
			if (Old) Old->SetStaticMesh(nullptr);
		}
		if (RackHelmetDomeMesh)
		{
			RackHelmetDomeMesh->AddRelativeLocation(FVector(0.0f, 0.0f, 5.0f));
		}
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
	PlayedSoundCues = 0;
	CurrentDressingStepLabel = TEXT("1/3 Yanmaz itfaiye tulumu giyiliyor...");
	DressingDuration = Firefighter->PlayDressingAnimation(GetActorLocation());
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
		if (LockerLight && LockerLight->Intensity > 2.1f)
		{
			LockerLight->SetIntensity(FMath::FInterpTo(LockerLight->Intensity, 2.0f, DeltaTime, 4.0f));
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
		const float Pulse = 7.0f + 3.0f * FMath::Sin(World->GetTimeSeconds() * 3.0f);
		LockerLight->SetIntensity(Pulse);
	}

	if (!bIsDressing || !IsValid(DressingPlayer))
	{
		return;
	}

	DressingElapsed += DeltaTime;
	DressingProgressPercent = FMath::Clamp((DressingElapsed / FMath::Max(0.1f, DressingDuration)) * 100.0f, 0.0f, 100.0f);

	// Sesler, animasyondaki el hareketleriyle aynı anda çalar
	enum class EGearSound : uint8 { Cloth, Zip, Buckle };
	struct FGearCue { float Time; EGearSound Sound; float Pitch; };
	static const FGearCue Cues[] = {
		{ 0.55f, EGearSound::Cloth, 1.0f }, { 1.35f, EGearSound::Cloth, 1.1f }, { 2.15f, EGearSound::Cloth, 0.95f },
		{ 3.00f, EGearSound::Zip, 1.0f },   { 4.00f, EGearSound::Buckle, 0.75f }, { 4.45f, EGearSound::Cloth, 0.8f },
		{ 5.10f, EGearSound::Cloth, 1.2f }, { 5.65f, EGearSound::Buckle, 1.0f },  { 6.65f, EGearSound::Cloth, 1.3f },
		{ 7.30f, EGearSound::Buckle, 1.25f }
	};
	while (PlayedSoundCues < static_cast<int32>(UE_ARRAY_COUNT(Cues)) && DressingElapsed >= Cues[PlayedSoundCues].Time)
	{
		const FGearCue& Cue = Cues[PlayedSoundCues++];
		USoundWave* Sound = (Cue.Sound == EGearSound::Cloth) ? UFireAudioHelper::GetGearClothSound()
			: (Cue.Sound == EGearSound::Zip ? UFireAudioHelper::GetGearZipSound() : UFireAudioHelper::GetGearBuckleSound());
		UGameplayStatics::PlaySoundAtLocation(this, Sound, DressingPlayer->GetActorLocation(),
			0.8f * UFireAudioHelper::GetEffectiveVolume(), Cue.Pitch);
	}

	// Ceket askıdan alındı
	if (HangingJacketMesh && HangingJacketMesh->GetVisibleFlag() && DressingElapsed >= 0.60f)
	{
		HangingJacketMesh->SetVisibility(false, true);
	}

	// Aşama 1: Kollar geçti, reflektörlü yanmaz tulum üstünde
	if (AppliedStage < 1 && DressingElapsed >= 1.55f)
	{
		AppliedStage = 1;
		DressingPlayer->EquipTurnoutGearStage(1);
	}

	// Tüp eldeyken elleri izler, sonra sırta geçer
	if (AppliedStage < 2 && DressingElapsed >= 3.95f)
	{
		CurrentDressingStepLabel = TEXT("2/3 Oksijen tüpü ve maske takılıyor...");
		if (RackSCBATankMesh)
		{
			RackSCBATankMesh->SetWorldLocation(DressingPlayer->GetHandsMidpoint());
		}
	}
	if (AppliedStage < 2 && DressingElapsed >= 4.65f)
	{
		AppliedStage = 2;
		DressingPlayer->EquipTurnoutGearStage(2);
		if (RackSCBATankMesh) RackSCBATankMesh->SetVisibility(false);
	}

	// Kask raftan alınıp başa geçirilir
	if (AppliedStage < 3 && DressingElapsed >= 6.10f)
	{
		CurrentDressingStepLabel = TEXT("3/3 Kask ve fener takılıyor...");
		if (RackHelmetDomeMesh)
		{
			RackHelmetDomeMesh->SetWorldLocation(DressingPlayer->GetHandsMidpoint());
			RackHelmetDomeMesh->SetWorldRotation(DressingPlayer->GetActorRotation());
		}
		if (RackHelmetBrimMesh) RackHelmetBrimMesh->SetVisibility(false);
	}
	if (AppliedStage < 3 && DressingElapsed >= 6.70f)
	{
		AppliedStage = 3;
		DressingPlayer->EquipTurnoutGearStage(3);
		if (RackHelmetDomeMesh) RackHelmetDomeMesh->SetVisibility(false);
	}

	// Çene kayışı da bağlandı -> Operasyona hazır!
	if (DressingElapsed >= DressingDuration)
	{
		bIsDressing = false;
		bGearTaken = true;
		DressingProgressPercent = 100.0f;
		for (TActorIterator<AFireMissionManager> MgrIt(World); MgrIt; ++MgrIt)
		{
			// Öncelik adım sistemi aktifse puan & telsiz onayını FireMissionManager verir; değilse yedek olarak bildir
			if (MgrIt->GetPriorityStepCount() == 0)
			{
				MgrIt->TotalScore += 100;
			}
			break;
		}
	}
}
