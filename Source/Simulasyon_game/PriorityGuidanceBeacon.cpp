// Copyright Epic Games, Inc. All Rights Reserved.

#include "PriorityGuidanceBeacon.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

APriorityGuidanceBeacon::APriorityGuidanceBeacon()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	ArrowPivot = CreateDefaultSubobject<USceneComponent>(TEXT("ArrowPivot"));
	ArrowPivot->SetupAttachment(RootComponent);
	ArrowPivot->SetRelativeLocation(FVector(0.0f, 0.0f, 145.0f));

	// 3D Aşağı Bakan Ok Gövdesi (Silindir)
	ArrowShaftMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ArrowShaftMesh"));
	ArrowShaftMesh->SetupAttachment(ArrowPivot);
	ArrowShaftMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 44.0f));
	ArrowShaftMesh->SetRelativeScale3D(FVector(0.16f, 0.16f, 0.52f));
	ArrowShaftMesh->SetCollisionProfileName(TEXT("NoCollision"));
	ArrowShaftMesh->SetCastShadow(false);

	// 3D Aşağı Bakan Ok Ucu (Ters Konik)
	ArrowHeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ArrowHeadMesh"));
	ArrowHeadMesh->SetupAttachment(ArrowPivot);
	ArrowHeadMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 2.0f));
	ArrowHeadMesh->SetRelativeRotation(FRotator(180.0f, 0.0f, 0.0f));
	ArrowHeadMesh->SetRelativeScale3D(FVector(0.46f, 0.46f, 0.52f));
	ArrowHeadMesh->SetCollisionProfileName(TEXT("NoCollision"));
	ArrowHeadMesh->SetCastShadow(false);

	// Dikey Parlak Işık Sütunu
	LightBeamMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LightBeamMesh"));
	LightBeamMesh->SetupAttachment(RootComponent);
	LightBeamMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 220.0f));
	LightBeamMesh->SetRelativeScale3D(FVector(0.08f, 0.08f, 4.4f));
	LightBeamMesh->SetCollisionProfileName(TEXT("NoCollision"));
	LightBeamMesh->SetCastShadow(false);

	// Zeminde Parlayan Hedef Halkası
	GroundRingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GroundRingMesh"));
	GroundRingMesh->SetupAttachment(RootComponent);
	GroundRingMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 6.0f));
	GroundRingMesh->SetRelativeScale3D(FVector(1.05f, 1.05f, 0.03f));
	GroundRingMesh->SetCollisionProfileName(TEXT("NoCollision"));
	GroundRingMesh->SetCastShadow(false);

	// Hedef Nesneyi Gerçek Zamanlı Aydınlatan Renkli Işık
	BeaconLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BeaconLight"));
	BeaconLight->SetupAttachment(RootComponent);
	BeaconLight->SetRelativeLocation(FVector(0.0f, 0.0f, 95.0f));
	BeaconLight->IntensityUnits = ELightUnits::Candelas;
	BeaconLight->Intensity = 85.0f;
	BeaconLight->AttenuationRadius = 520.0f;
	BeaconLight->SetCastShadows(false);

	// Oyuncudan Hedefe Giden 3D Yönlendirme Ok İzi (6 adet)
	TrailArrowMeshes.Reserve(NumTrailArrows);
	for (int32 i = 0; i < NumTrailArrows; ++i)
	{
		const FName CompName(*FString::Printf(TEXT("TrailArrow_%d"), i));
		UStaticMeshComponent* TrailComp = CreateDefaultSubobject<UStaticMeshComponent>(CompName);
		TrailComp->SetupAttachment(RootComponent);
		TrailComp->SetCollisionProfileName(TEXT("NoCollision"));
		TrailComp->SetCastShadow(false);
		TrailComp->SetVisibility(false);
		TrailArrowMeshes.Add(TrailComp);
	}
}

void APriorityGuidanceBeacon::BeginPlay()
{
	Super::BeginPlay();

	UStaticMesh* CylMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UStaticMesh* ConeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone"));
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	if (BaseMat)
	{
		BeaconDynMat = UMaterialInstanceDynamic::Create(BaseMat, this);
	}

	if (CylMesh && ArrowShaftMesh)
	{
		ArrowShaftMesh->SetStaticMesh(CylMesh);
		if (BeaconDynMat) ArrowShaftMesh->SetMaterial(0, BeaconDynMat);
	}
	if (ConeMesh && ArrowHeadMesh)
	{
		ArrowHeadMesh->SetStaticMesh(ConeMesh);
		if (BeaconDynMat) ArrowHeadMesh->SetMaterial(0, BeaconDynMat);
	}
	if (CylMesh && LightBeamMesh)
	{
		LightBeamMesh->SetStaticMesh(CylMesh);
		if (BeaconDynMat) LightBeamMesh->SetMaterial(0, BeaconDynMat);
	}
	if (CylMesh && GroundRingMesh)
	{
		GroundRingMesh->SetStaticMesh(CylMesh);
		if (BeaconDynMat) GroundRingMesh->SetMaterial(0, BeaconDynMat);
	}

	TrailDynMats.Empty();
	for (int32 i = 0; i < TrailArrowMeshes.Num(); ++i)
	{
		UStaticMeshComponent* TrailComp = TrailArrowMeshes[i];
		if (!TrailComp) continue;

		if (ConeMesh)
		{
			TrailComp->SetStaticMesh(ConeMesh);
		}
		if (BaseMat)
		{
			UMaterialInstanceDynamic* TrailMat = UMaterialInstanceDynamic::Create(BaseMat, this);
			TrailDynMats.Add(TrailMat);
			if (TrailMat)
			{
				TrailComp->SetMaterial(0, TrailMat);
			}
		}
	}

	ApplyDynamicColor(CurrentColor, 3.2f);
	SetActorHiddenInGame(true);
}

void APriorityGuidanceBeacon::ApplyDynamicColor(const FLinearColor& Color, float EmissiveBoost)
{
	const FLinearColor EmissiveCol(Color.R * EmissiveBoost, Color.G * EmissiveBoost, Color.B * EmissiveBoost, 1.0f);

	if (BeaconDynMat)
	{
		BeaconDynMat->SetVectorParameterValue(FName(TEXT("Color")), Color);
		BeaconDynMat->SetVectorParameterValue(FName(TEXT("BaseColor")), Color);
		BeaconDynMat->SetVectorParameterValue(FName(TEXT("EmissiveColor")), EmissiveCol);
	}

	if (BeaconLight)
	{
		BeaconLight->SetLightColor(Color);
	}
}

void APriorityGuidanceBeacon::UpdateBeaconState(
	bool bVisible,
	const FVector& TargetWorldLoc,
	const FLinearColor& AccentColor,
	bool bShowArrowAndTrail,
	const FVector& PlayerWorldLoc)
{
	bIsBeaconVisible = bVisible;
	bShowTrailArrows = bShowArrowAndTrail;
	CachedPlayerLocation = PlayerWorldLoc;

	if (!bVisible)
	{
		if (!IsHidden())
		{
			SetActorHiddenInGame(true);
		}
		return;
	}

	if (IsHidden())
	{
		SetActorHiddenInGame(false);
	}

	CurrentTargetLocation = TargetWorldLoc;
	CurrentColor = AccentColor;

	// Zemini bularak hedef halkasının ve ışık sütununun tam tabana oturmasını sağla
	FVector GroundLoc = TargetWorldLoc;
	if (UWorld* World = GetWorld())
	{
		FHitResult GroundHit;
		FCollisionQueryParams QParams;
		QParams.AddIgnoredActor(this);
		const FVector TraceStart = TargetWorldLoc + FVector(0.0f, 0.0f, 40.0f);
		const FVector TraceEnd = TargetWorldLoc - FVector(0.0f, 0.0f, 380.0f);
		if (World->LineTraceSingleByChannel(GroundHit, TraceStart, TraceEnd, ECC_WorldStatic, QParams))
		{
			GroundLoc.Z = GroundHit.ImpactPoint.Z;
		}
		else
		{
			GroundLoc.Z = FMath::Max(0.0f, TargetWorldLoc.Z - 90.0f);
		}
	}

	SetActorLocation(GroundLoc);

	if (ArrowPivot)
	{
		ArrowPivot->SetVisibility(bShowArrowAndTrail, true);
	}
}

void APriorityGuidanceBeacon::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bIsBeaconVisible || IsHidden())
	{
		return;
	}

	AnimTime += DeltaTime;
	const float Pulse01 = 0.5f + 0.5f * FMath::Sin(AnimTime * 4.5f);
	const float Dist2D = FVector::Dist2D(CachedPlayerLocation, CurrentTargetLocation);

	// 1. Renk ve nabızlı ışık gücü
	ApplyDynamicColor(CurrentColor, 2.2f + Pulse01 * 2.2f);
	if (BeaconLight)
	{
		BeaconLight->SetIntensity(62.0f + 52.0f * Pulse01);
	}

	// 2. Süzülen ve dönen 3D ok (daha yüksek ve net görüş hizasında)
	if (ArrowPivot && bShowTrailArrows)
	{
		const float HeightAboveGround = FMath::Clamp((CurrentTargetLocation.Z - GetActorLocation().Z) + 190.0f, 210.0f, 410.0f);
		const float Bob = 24.0f * FMath::Sin(AnimTime * 4.2f);
		ArrowPivot->SetRelativeLocation(FVector(0.0f, 0.0f, HeightAboveGround + Bob));
		ArrowPivot->SetRelativeRotation(FRotator(0.0f, AnimTime * 95.0f, 0.0f));
	}

	// 3. Dikey ışık sütunu — yaklaşınca inceleyip görüşü engellemez, uzakta net parlar
	if (LightBeamMesh)
	{
		const float DistFactor = FMath::Clamp((Dist2D - 180.0f) / 1100.0f, 0.25f, 1.35f);
		const float BeamHeightScale = FMath::Lerp(2.4f, 6.2f, FMath::Clamp(Dist2D / 2200.0f, 0.0f, 1.0f));
		const float BeamRadius = (0.055f + 0.025f * Pulse01) * DistFactor;
		LightBeamMesh->SetRelativeLocation(FVector(0.0f, 0.0f, BeamHeightScale * 50.0f));
		LightBeamMesh->SetRelativeScale3D(FVector(BeamRadius, BeamRadius, BeamHeightScale));
	}

	// 4. Zeminde nabız atan hedef halkası
	if (GroundRingMesh)
	{
		const float RingScale = 0.85f + 0.28f * Pulse01;
		GroundRingMesh->SetRelativeScale3D(FVector(RingScale, RingScale, 0.025f));
	}

	// 5. Oyuncudan hedefe giden yerdeki 3D ok izi (koşu pisti gibi dalga halinde parlar!)
	const bool bDrawTrail = bShowTrailArrows && (Dist2D > 280.0f) && (Dist2D < 6500.0f);
	const FVector ToTarget2D = (CurrentTargetLocation - CachedPlayerLocation).GetSafeNormal2D();
	const FRotator ArrowDirRot = ToTarget2D.IsNearlyZero() ? FRotator::ZeroRotator : ToTarget2D.Rotation();
	// BasicShapes Cone ucunun +Z'den +X'e yatması için Pitch = -90 derece
	const FRotator WorldConeRot = (ArrowDirRot.Quaternion() * FRotator(-90.0f, 0.0f, 0.0f).Quaternion()).Rotator();

	UWorld* World = GetWorld();
	for (int32 i = 0; i < TrailArrowMeshes.Num(); ++i)
	{
		UStaticMeshComponent* TrailComp = TrailArrowMeshes[i];
		if (!TrailComp) continue;

		if (!bDrawTrail || ToTarget2D.IsNearlyZero())
		{
			TrailComp->SetVisibility(false);
			continue;
		}

		// Oyuncudan 160cm ileride başlayıp hedefe doğru eşit aralıklarla diz (max 1500cm)
		const float MaxSpan = FMath::Min(Dist2D - 150.0f, 1500.0f);
		const float Spacing = MaxSpan / static_cast<float>(NumTrailArrows);
		const float StepDist = 150.0f + Spacing * static_cast<float>(i);

		if (StepDist >= Dist2D - 100.0f || Spacing < 65.0f)
		{
			TrailComp->SetVisibility(false);
			continue;
		}

		FVector ArrowWorldPos = CachedPlayerLocation + ToTarget2D * StepDist;
		ArrowWorldPos.Z = CachedPlayerLocation.Z + 12.0f;

		if (World)
		{
			FHitResult FloorHit;
			FCollisionQueryParams FloorQ;
			FloorQ.AddIgnoredActor(this);
			if (World->LineTraceSingleByChannel(
				FloorHit,
				FVector(ArrowWorldPos.X, ArrowWorldPos.Y, CachedPlayerLocation.Z + 80.0f),
				FVector(ArrowWorldPos.X, ArrowWorldPos.Y, CachedPlayerLocation.Z - 260.0f),
				ECC_WorldStatic,
				FloorQ))
			{
				ArrowWorldPos.Z = FloorHit.ImpactPoint.Z + 95.0f;
			}
		}

		// Sırayla ilerleyen parlama dalgası (oyuncudan hedefe doğru akar!)
		const float WavePhase = FMath::Fmod(AnimTime * 3.2f - i * 0.55f, 6.28318f);
		const float Wave01 = 0.5f + 0.5f * FMath::Sin(WavePhase);
		const float S = 0.17f + 0.09f * Wave01;

		TrailComp->SetVisibility(true);
		TrailComp->SetWorldLocation(ArrowWorldPos + FVector(0.0f, 0.0f, Wave01 * 8.0f));
		TrailComp->SetWorldRotation(WorldConeRot);
		TrailComp->SetWorldScale3D(FVector(S, S, S * 1.65f));

		if (TrailDynMats.IsValidIndex(i) && TrailDynMats[i])
		{
			const float Boost = 1.1f + 3.2f * Wave01;
			TrailDynMats[i]->SetVectorParameterValue(FName(TEXT("Color")), CurrentColor);
			TrailDynMats[i]->SetVectorParameterValue(FName(TEXT("BaseColor")), CurrentColor);
			TrailDynMats[i]->SetVectorParameterValue(
				FName(TEXT("EmissiveColor")),
				FLinearColor(CurrentColor.R * Boost, CurrentColor.G * Boost, CurrentColor.B * Boost, 1.0f));
		}
	}
}
