// Copyright Epic Games, Inc. All Rights Reserved.

#include "AITrafficVehicleActor.h"
#include "FireTruckVehicle.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

AAITrafficVehicleActor::AAITrafficVehicleActor()
{
	PrimaryActorTick.bCanEverTick = true;

	CollisionBox = CreateDefaultSubobject<UBoxComponent>(TEXT("CollisionBox"));
	RootComponent = CollisionBox;
	CollisionBox->SetBoxExtent(FVector(210.0f, 92.0f, 65.0f));
	CollisionBox->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	CollisionBox->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(RootComponent);
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -14.0f));
	BodyMesh->SetRelativeScale3D(FVector(4.1f, 1.82f, 0.72f));

	CabinMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CabinMesh"));
	CabinMesh->SetupAttachment(RootComponent);
	CabinMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CabinMesh->SetRelativeLocation(FVector(-18.0f, 0.0f, 44.0f));
	CabinMesh->SetRelativeScale3D(FVector(2.15f, 1.56f, 0.56f));

	RightTurnSignalLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("RightTurnSignalLight"));
	RightTurnSignalLight->SetupAttachment(RootComponent);
	RightTurnSignalLight->SetRelativeLocation(FVector(-195.0f, 82.0f, -6.0f));
	RightTurnSignalLight->SetLightColor(FLinearColor(1.0f, 0.52f, 0.04f));
	RightTurnSignalLight->IntensityUnits = ELightUnits::Candelas;
	RightTurnSignalLight->Intensity = 0.0f;
	RightTurnSignalLight->AttenuationRadius = 280.0f;
	RightTurnSignalLight->SetCastShadows(false);

	BrakeLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BrakeLight"));
	BrakeLight->SetupAttachment(RootComponent);
	BrakeLight->SetRelativeLocation(FVector(-212.0f, 0.0f, -4.0f));
	BrakeLight->SetLightColor(FLinearColor(1.0f, 0.04f, 0.02f));
	BrakeLight->IntensityUnits = ELightUnits::Candelas;
	BrakeLight->Intensity = 0.0f;
	BrakeLight->AttenuationRadius = 320.0f;
	BrakeLight->SetCastShadows(false);
}

void AAITrafficVehicleActor::BeginPlay()
{
	Super::BeginPlay();

	LaneOrigin = GetActorLocation();
	LaneForward = GetActorForwardVector().GetSafeNormal2D();
	if (LaneForward.IsNearlyZero()) LaneForward = FVector::ForwardVector;
	LaneRight = FVector::CrossProduct(FVector::UpVector, LaneForward).GetSafeNormal();
	CurrentSpeed = CruiseSpeed * 0.65f;

	BuildVehicleVisuals();
}

void AAITrafficVehicleActor::BuildVehicleVisuals()
{
	// Gerçekçi otomobil modelleri (Vehicle Variety Pack). Paket yoksa aşağıdaki basit şekiller kullanılır.
	static const TCHAR* RealCars[] = { TEXT("SM_Hatchback"), TEXT("SM_SUV"), TEXT("SM_Pickup"), TEXT("SM_SportsCar") };
	const int32 CarIdx = FMath::RandRange(0, UE_ARRAY_COUNT(RealCars) - 1);
	UStaticMesh* RealCar = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/VehicleVarietyPack/Meshes/%s.%s"), RealCars[CarIdx], RealCars[CarIdx]));
	if (BodyMesh && RealCar)
	{
		BodyMesh->SetStaticMesh(RealCar);
		BodyMesh->EmptyOverrideMaterials();
		BodyMesh->SetRelativeScale3D(FVector::OneVector);
		BodyMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -69.0f)); // Aktör merkezi yerden 68 cm yukarıda
		if (CabinMesh) CabinMesh->SetVisibility(false);
		return;
	}

	UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* CylMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	auto MakeMat = [&](const FLinearColor& Col, float Rough) -> UMaterialInstanceDynamic*
	{
		if (!BaseMat) return nullptr;
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(BaseMat, this);
		if (M)
		{
			M->SetVectorParameterValue(TEXT("Color"), Col);
			M->SetScalarParameterValue(TEXT("Roughness"), Rough);
		}
		return M;
	};

	if (BodyMesh && CubeMesh)
	{
		BodyMesh->SetStaticMesh(CubeMesh);
		if (UMaterialInstanceDynamic* M = MakeMat(PaintColor, 0.24f)) BodyMesh->SetMaterial(0, M);
	}
	if (CabinMesh && CubeMesh)
	{
		CabinMesh->SetStaticMesh(CubeMesh);
		if (UMaterialInstanceDynamic* M = MakeMat(FLinearColor(0.06f, 0.10f, 0.14f, 1.0f), 0.08f)) CabinMesh->SetMaterial(0, M);
	}

	// 4 Tekerlek ekle
	if (CylMesh)
	{
		UMaterialInstanceDynamic* TireMat = MakeMat(FLinearColor(0.035f, 0.035f, 0.04f, 1.0f), 0.85f);
		const FVector WheelOffsets[4] = {
			FVector(128.0f, -88.0f, -44.0f),
			FVector(128.0f,  88.0f, -44.0f),
			FVector(-128.0f, -88.0f, -44.0f),
			FVector(-128.0f,  88.0f, -44.0f)
		};
		for (int32 i = 0; i < 4; ++i)
		{
			UStaticMeshComponent* Wheel = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("TrafficWheel_%d"), i));
			if (!Wheel) continue;
			Wheel->SetStaticMesh(CylMesh);
			Wheel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Wheel->SetupAttachment(RootComponent);
			Wheel->SetRelativeLocation(WheelOffsets[i]);
			Wheel->SetRelativeRotation(FRotator(0.0f, 0.0f, 90.0f));
			Wheel->SetRelativeScale3D(FVector(0.68f, 0.68f, 0.24f));
			if (TireMat) Wheel->SetMaterial(0, TireMat);
			Wheel->RegisterComponent();
		}
	}
}

void AAITrafficVehicleActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!GetWorld())
	{
		return;
	}

	// 1. Yakında Sireni Açık İtfaiye Aracı Var mı? (28m algılama -> Sağa çekil & dur!)
	bool bSirenNearby = false;
	for (TActorIterator<AFireTruckVehicle> TruckIt(GetWorld()); TruckIt; ++TruckIt)
	{
		if (TruckIt->bSirensActive)
		{
			const float Dist = FVector::Dist2D(GetActorLocation(), TruckIt->GetActorLocation());
			const float Threshold = (TrafficState == ETrafficAIState::YieldedStopped || TrafficState == ETrafficAIState::PullingOver)
				? (SirenDetectRadius + 500.0f) : SirenDetectRadius;
			if (Dist < Threshold)
			{
				bSirenNearby = true;
				break;
			}
		}
	}

	// 2. Önde Engel / Araç / Yaya Var mı? (Güvenli frenleme)
	bool bObstacleAhead = false;
	FHitResult FrontHit;
	FCollisionQueryParams QParams;
	QParams.AddIgnoredActor(this);
	const FVector FStart = GetActorLocation() + LaneForward * 225.0f + FVector(0.0f, 0.0f, 10.0f);
	const FVector FEnd = FStart + LaneForward * 460.0f;
	if (GetWorld()->LineTraceSingleByChannel(FrontHit, FStart, FEnd, ECC_Visibility, QParams))
	{
		bObstacleAhead = true;
	}

	// 3. Durum Makinesi (Cruising -> PullingOver -> YieldedStopped -> ResumingLane)
	float TargetSpeed = CruiseSpeed;
	float TargetLateral = 0.0f;

	if (bSirenNearby)
	{
		TargetLateral = PullOverOffsetCm;
		if (FMath::Abs(CurrentLateralOffset - PullOverOffsetCm) < 28.0f)
		{
			TrafficState = ETrafficAIState::YieldedStopped;
			TargetSpeed = 0.0f;
		}
		else
		{
			TrafficState = ETrafficAIState::PullingOver;
			TargetSpeed = CruiseSpeed * 0.35f;
		}
	}
	else if (CurrentLateralOffset > 15.0f)
	{
		TrafficState = ETrafficAIState::ResumingLane;
		TargetLateral = 0.0f;
		TargetSpeed = CruiseSpeed * 0.65f;
	}
	else
	{
		TrafficState = ETrafficAIState::Cruising;
		TargetLateral = 0.0f;
		TargetSpeed = CruiseSpeed;
	}

	if (bObstacleAhead)
	{
		TargetSpeed = 0.0f;
	}

	const float Accel = (TargetSpeed < CurrentSpeed) ? 620.0f : 340.0f;
	CurrentSpeed = FMath::FInterpConstantTo(CurrentSpeed, TargetSpeed, DeltaTime, Accel);

	const float LatSpeed = (CurrentSpeed > 40.0f || TrafficState == ETrafficAIState::PullingOver) ? 145.0f : 65.0f;
	const float PrevLat = CurrentLateralOffset;
	CurrentLateralOffset = FMath::FInterpConstantTo(CurrentLateralOffset, TargetLateral, DeltaTime, LatSpeed);

	DistanceAlongLane += CurrentSpeed * DeltaTime;
	if (DistanceAlongLane > LanePatrolDistance)
	{
		DistanceAlongLane = 0.0f;
	}

	// 4. Konumu ve Direksiyon Açısını Güncelle
	FVector NewPos = LaneOrigin + (LaneForward * DistanceAlongLane) + (LaneRight * CurrentLateralOffset);
	FHitResult GroundHit;
	if (GetWorld()->LineTraceSingleByChannel(GroundHit, NewPos + FVector(0, 0, 140.0f), NewPos - FVector(0, 0, 320.0f), ECC_WorldStatic, QParams))
	{
		NewPos.Z = GroundHit.ImpactPoint.Z + 68.0f;
	}

	const float LatVel = (DeltaTime > SMALL_NUMBER) ? ((CurrentLateralOffset - PrevLat) / DeltaTime) : 0.0f;
	const float SteerYawOffset = FMath::Clamp(LatVel * 0.09f, -14.0f, 14.0f);
	FRotator NewRot = LaneForward.Rotation();
	NewRot.Yaw += SteerYawOffset;

	SetActorLocationAndRotation(NewPos, NewRot, false);

	// 5. Sağ Sinyal & Fren Lambaları
	BlinkTimer += DeltaTime * 3.8f;
	const bool bBlink = FMath::Fmod(BlinkTimer, 2.0f) < 1.0f;
	if (RightTurnSignalLight)
	{
		const bool bShowRightSig = (TrafficState == ETrafficAIState::PullingOver || TrafficState == ETrafficAIState::YieldedStopped);
		RightTurnSignalLight->SetIntensity((bShowRightSig && bBlink) ? 26.0f : 0.0f);
	}
	if (BrakeLight)
	{
		const bool bBrakingNow = (TargetSpeed < CurrentSpeed - 15.0f) || (CurrentSpeed < 20.0f);
		BrakeLight->SetIntensity(bBrakingNow ? 18.0f : 2.0f);
	}
}
