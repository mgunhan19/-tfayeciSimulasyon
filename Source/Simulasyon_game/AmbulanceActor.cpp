// Copyright Epic Games, Inc. All Rights Reserved.

#include "AmbulanceActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"

namespace
{
	/** Sedyelerin araca göre yeri: arka kapıların önünde yan yana */
	const FVector StretcherOffsets[] = { FVector(-440.0f, 0.0f, 0.0f), FVector(-440.0f, -200.0f, 0.0f) };
	/** Kazazede sedyenin +Y yanında durur; yatma animasyonu gövdeyi 87 cm arkaya yatırır */
	constexpr float StandDistance = 87.0f;
}

AAmbulanceActor::AAmbulanceActor()
{
	PrimaryActorTick.bCanEverTick = true;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(RootComponent);
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	// Kaynak model dikeyde uzatılmış geldi: tekerlekler yuvarlak, boy 6,3 m, yükseklik 2,6 m olsun
	BodyMesh->SetRelativeScale3D(FVector(1.40f, 1.0f, 0.73f));

	BodyCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("BodyCollision"));
	BodyCollision->SetupAttachment(RootComponent);
	BodyCollision->SetRelativeLocation(FVector(12.0f, 0.0f, 130.0f));
	BodyCollision->SetBoxExtent(FVector(312.0f, 100.0f, 130.0f));
	BodyCollision->SetCollisionProfileName(TEXT("BlockAll"));

	auto MakeBeacon = [this](const TCHAR* Name, float SideY) -> UPointLightComponent*
	{
		UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(Name);
		Light->SetupAttachment(RootComponent);
		Light->SetRelativeLocation(FVector(65.0f, SideY, 305.0f));
		Light->SetLightColor(FLinearColor(0.05f, 0.20f, 1.0f));
		Light->IntensityUnits = ELightUnits::Candelas;
		Light->Intensity = 0.0f;
		Light->AttenuationRadius = 1100.0f;
		Light->SetCastShadows(false);
		return Light;
	};
	BeaconLeft = MakeBeacon(TEXT("BeaconLeft"), -60.0f);
	BeaconRight = MakeBeacon(TEXT("BeaconRight"), 60.0f);

	for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(StretcherOffsets)); ++Index)
	{
		UStaticMeshComponent* Stretcher = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Stretcher%d"), Index));
		Stretcher->SetupAttachment(RootComponent);
		Stretcher->SetRelativeLocation(StretcherOffsets[Index]);
		Stretcher->SetRelativeScale3D(FVector(0.72f, 0.60f, 0.62f));
		Stretcher->SetCollisionProfileName(TEXT("BlockAll"));
		StretcherMeshes.Add(Stretcher);
	}
}

void AAmbulanceActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	UStaticMesh* Van = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Fab/Ambulance/Unity2Skfb/StaticMeshes/Unity2Skfb.Unity2Skfb"));
	if (Van && BodyMesh)
	{
		BodyMesh->SetStaticMesh(Van);
		// 0: modelle gelen zemin parçası (gizli), 1: gövde boyası (112 kaplaması)
		if (UMaterialInterface* Hidden = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FireSimulation/Models/Kedi/M_KediGizli.M_KediGizli")))
		{
			BodyMesh->SetMaterial(0, Hidden);
		}
		if (UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FireSimulation/Models/Ambulans/M_AmbulansBoya.M_AmbulansBoya")))
		{
			BodyMesh->SetMaterial(1, Paint);
		}
	}

	UStaticMesh* Bed = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Fab/HOSPITAL_BED_LOW_POLY/theappxr_HospitalBed_NODRACO_standard/StaticMeshes/theappxr_HospitalBed_NODRACO_standard.theappxr_HospitalBed_NODRACO_standard"));
	UMaterialInterface* BedMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FireSimulation/Models/Ambulans/M_Sedye.M_Sedye"));
	for (int32 Index = 0; Index < StretcherMeshes.Num(); ++Index)
	{
		UStaticMeshComponent* Stretcher = StretcherMeshes[Index];
		if (!Stretcher)
		{
			continue;
		}
		const bool bUsed = Bed && Index < NumStretchers;
		Stretcher->SetStaticMesh(bUsed ? Bed : nullptr);
		if (bUsed && BedMaterial)
		{
			Stretcher->SetMaterial(0, BedMaterial);
		}
		Stretcher->SetVisibility(bUsed);
		Stretcher->SetCollisionEnabled(bUsed ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	}
}

void AAmbulanceActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Çift çakışlı mavi tepe lambası
	BeaconPhase = FMath::Fmod(BeaconPhase + DeltaTime * 1.6f, 1.0f);
	auto Flash = [](float Phase) { return (Phase < 0.10f || (Phase > 0.18f && Phase < 0.28f)) ? 260.0f : 0.0f; };
	if (BeaconLeft)
	{
		BeaconLeft->SetIntensity(bBeaconsOn ? Flash(BeaconPhase) : 0.0f);
	}
	if (BeaconRight)
	{
		BeaconRight->SetIntensity(bBeaconsOn ? Flash(FMath::Fmod(BeaconPhase + 0.5f, 1.0f)) : 0.0f);
	}
}

bool AAmbulanceActor::ReserveStretcher(FVector& OutStandGround, float& OutStandYaw)
{
	if (ReservedStretchers >= FMath::Min(NumStretchers, StretcherMeshes.Num()))
	{
		return false;
	}

	const UStaticMeshComponent* Stretcher = StretcherMeshes[ReservedStretchers];
	if (!Stretcher || !Stretcher->GetStaticMesh())
	{
		return false;
	}
	++ReservedStretchers;

	const FVector Side = GetActorRotation().RotateVector(FVector(0.0f, 1.0f, 0.0f));
	OutStandGround = Stretcher->GetComponentLocation() + Side * StandDistance;
	OutStandYaw = Side.Rotation().Yaw;
	return true;
}
