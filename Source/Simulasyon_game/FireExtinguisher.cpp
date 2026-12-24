// Copyright Epic Games, Inc. All Rights Reserved.

#include "FireExtinguisher.h"
#include "FireActor.h"
#include "FireTruckVehicle.h"
#include "FireMissionManager.h"
#include "FirefighterCharacter.h"
#include "FlammableComponent.h"
#include "FireClassificationDataAsset.h"
#include "Scenarios/WildfireWindController.h"
#include "Scenarios/ForestAnimalActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/AudioComponent.h"
#include "Components/SplineMeshComponent.h"
#include "Components/DecalComponent.h"
#include "Engine/DecalActor.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/OverlapResult.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Engine/World.h"
#include "Engine/HitResult.h"
#include "CollisionQueryParams.h"
#include "DrawDebugHelpers.h"
#include "EngineUtils.h"
#include "FireAudioHelper.h"
#include "FireHintSubsystem.h"

AFireExtinguisher::AFireExtinguisher()
{
	PrimaryActorTick.bCanEverTick = true;

	ExtinguisherMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ExtinguisherMesh"));
	RootComponent = ExtinguisherMesh;
	ExtinguisherMesh->SetCollisionProfileName(TEXT("NoCollision"));
	ExtinguisherMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	NozzlePoint = CreateDefaultSubobject<USceneComponent>(TEXT("NozzlePoint"));
	NozzlePoint->SetupAttachment(RootComponent);
	NozzlePoint->SetRelativeLocation(FVector(0.0f, 0.0f, 60.0f));

	SprayNiagaraComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("SprayNiagaraComponent"));
	SprayNiagaraComponent->SetupAttachment(NozzlePoint);
	SprayNiagaraComponent->bAutoActivate = false;
	// Tüpün ezik ölçeği su zerrelerini bozmasın
	SprayNiagaraComponent->SetUsingAbsoluteLocation(true);
	SprayNiagaraComponent->SetUsingAbsoluteRotation(true);
	SprayNiagaraComponent->SetUsingAbsoluteScale(true);

	ImpactSplashNiagaraComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("ImpactSplashNiagaraComponent"));
	ImpactSplashNiagaraComponent->SetupAttachment(RootComponent);
	ImpactSplashNiagaraComponent->SetUsingAbsoluteLocation(true);
	ImpactSplashNiagaraComponent->SetUsingAbsoluteRotation(true);
	ImpactSplashNiagaraComponent->SetUsingAbsoluteScale(true);
	ImpactSplashNiagaraComponent->bAutoActivate = false;

	SprayAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("SprayAudio"));
	SprayAudio->SetupAttachment(NozzlePoint);
	SprayAudio->bAutoActivate = false;
}

void AFireExtinguisher::BeginPlay()
{
	Super::BeginPlay();

	// Varsayılan Niagara sistemlerini yükle (Su, AFFF Köpük, Kuru Toz, Yüzey Sıçraması)
	if (!FoamSprayNiagaraAsset)
	{
		FoamSprayNiagaraAsset = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FireSimulation/VFX/DumanYanik/NS_Su.NS_Su"));
	}
	if (!WaterSprayNiagaraAsset)
	{
		WaterSprayNiagaraAsset = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FireSimulation/VFX/DumanYanik/NS_Su.NS_Su"));
	}
	if (!DryChemSprayNiagaraAsset)
	{
		DryChemSprayNiagaraAsset = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FireSimulation/VFX/DumanYanik/NS_Su.NS_Su"));
	}
	if (!ImpactSplashNiagaraAsset)
	{
		ImpactSplashNiagaraAsset = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FireSimulation/VFX/DumanYanik/NS_SuSicrama.NS_SuSicrama"));
	}
	if (ImpactSplashNiagaraComponent && ImpactSplashNiagaraAsset)
	{
		ImpactSplashNiagaraComponent->SetAsset(ImpactSplashNiagaraAsset);
	}

	// Yüzey tepki decalleri (Islak zemin & AFFF köpük tabakası)
	if (!WetPuddleDecalMaterial)
	{
		WetPuddleDecalMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FireSimulation/Materials/M_Decal_WetPuddle.M_Decal_WetPuddle"));
	}
	if (!FoamBlanketDecalMaterial)
	{
		FoamBlanketDecalMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FireSimulation/Materials/M_Decal_FoamBlanket.M_Decal_FoamBlanket"));
	}

	// 3D Parabolik Akışkan Hüzmesi Materyal & Mesh Varlıkları
	WaterStreamMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FireSimulation/Materials/M_Spray_Water.M_Spray_Water"));
	FoamStreamMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FireSimulation/Materials/M_Spray_Foam.M_Spray_Foam"));
	DryChemStreamMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FireSimulation/Materials/M_Spray_DryChem.M_Spray_DryChem"));
	StreamSegmentMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/FireSimulation/Models/SM_HoseSegment.SM_HoseSegment"));

	InitializeSprayStreamMeshes();

	// Otomatik Görünürlük: Eğer henüz Blueprint'te mesh seçilmemişse, motorun silindirini kırmızı boyayarak tüp yap
	if (ExtinguisherMesh && ExtinguisherMesh->GetStaticMesh() == nullptr)
	{
		UStaticMesh* DefaultCylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		if (DefaultCylinder)
		{
			ExtinguisherMesh->SetStaticMesh(DefaultCylinder);
			ExtinguisherMesh->SetRelativeScale3D(FVector(0.18f, 0.18f, 0.55f));

			UMaterialInterface* BasicMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
			if (BasicMat)
			{
				UMaterialInstanceDynamic* DynMat = UMaterialInstanceDynamic::Create(BasicMat, this);
				if (DynMat)
				{
					DynMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.85f, 0.05f, 0.05f));
					ExtinguisherMesh->SetMaterial(0, DynMat);
				}
			}
		}
	}
}

float AFireExtinguisher::GetActiveAgentCapacity() const
{
	if (bIsHoseConnectedToTruck)
	{
		switch (AgentType)
		{
		case EExtinguisherAgentType::Foam:              return CurrentFoamCapacity;
		case EExtinguisherAgentType::DryChemicalPowder: return CurrentDryChemCapacity;
		case EExtinguisherAgentType::Water:
		default:                                        return CurrentCapacity;
		}
	}
	return CurrentCapacity;
}

float AFireExtinguisher::GetActiveAgentMaxCapacity() const
{
	if (bIsHoseConnectedToTruck)
	{
		switch (AgentType)
		{
		case EExtinguisherAgentType::Foam:              return MaxFoamCapacity;
		case EExtinguisherAgentType::DryChemicalPowder: return MaxDryChemCapacity;
		case EExtinguisherAgentType::Water:
		default:                                        return MaxCapacity;
		}
	}
	return MaxCapacity;
}

void AFireExtinguisher::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsSpraying)
	{
		if (GetActiveAgentCapacity() <= 0.0f)
		{
			StopSpray();
			OnExtinguisherDepleted.Broadcast(this);
			if (GEngine)
			{
				UFireHintSubsystem::Show(this, 2, 3.0f, FColor::Red,
					FString::Printf(TEXT("⚠️ [%s TANKI BOŞALDI!] [Q] ile başka madde seçin veya su kaynağından doldurun!"),
						*UFireClassificationDataAsset::GetAgentShortName(AgentType)));
			}
			return;
		}

		// Seçili söndürme maddesine göre tank tüketimi, araç tankı senkronizasyonu ve AAR su/köpük telemetrisi
		if (bIsHoseConnectedToTruck && AgentType == EExtinguisherAgentType::Foam)
		{
			const float UsedFoam = FoamDischargeRate * DeltaTime;
			CurrentFoamCapacity = FMath::Max(0.0f, CurrentFoamCapacity - UsedFoam);
			if (ConnectedTruck)
			{
				ConnectedTruck->CurrentFoamTankLiters = CurrentFoamCapacity;
			}
			if (GetWorld())
			{
				for (TActorIterator<AFireMissionManager> MIt(GetWorld()); MIt; ++MIt)
				{
					MIt->TotalFoamUsedLiters += UsedFoam;
					break;
				}
			}
		}
		else if (bIsHoseConnectedToTruck && AgentType == EExtinguisherAgentType::DryChemicalPowder)
		{
			CurrentDryChemCapacity = FMath::Max(0.0f, CurrentDryChemCapacity - (DryChemDischargeRate * DeltaTime));
		}
		else
		{
			const float UsedWater = DischargeRate * DeltaTime;
			CurrentCapacity = FMath::Max(0.0f, CurrentCapacity - UsedWater);
			if (ConnectedTruck)
			{
				ConnectedTruck->CurrentWaterTankLiters = CurrentCapacity;
			}
			if (GetWorld())
			{
				for (TActorIterator<AFireMissionManager> MIt(GetWorld()); MIt; ++MIt)
				{
					MIt->TotalWaterUsedLiters += UsedWater;
					break;
				}
			}
		}

		CurrentPressureBar = MaxPressureBar * GetPressureFactor();

		// Alev etkileşimi için konik iz sürme
		PerformSprayTrace(DeltaTime);
	}
	else
	{
		CurrentPressureBar = MaxPressureBar * GetPressureFactor();
	}
}

float AFireExtinguisher::GetPressureFactor() const
{
	const float ActiveMax = GetActiveAgentMaxCapacity();
	const float Ratio = (ActiveMax > 0.0f) ? FMath::Clamp(GetActiveAgentCapacity() / ActiveMax, 0.0f, 1.0f) : 0.0f;
	float BaseFactor = 1.0f;
	if (Ratio < 0.40f)
	{
		// Depo %40 altına indikçe basınç, menzil ve söndürme etkisi kademeli düşer
		const float LowAlpha = FMath::Clamp(Ratio / 0.40f, 0.0f, 1.0f);
		BaseFactor = FMath::Lerp(MinLowTankPressureFactor, 1.0f, LowAlpha);
	}
	return FMath::Clamp(BaseFactor * FMath::Clamp(ExternalPressureMultiplier, 0.30f, 1.0f), 0.15f, 1.0f);
}

void AFireExtinguisher::ConnectToFireTruckPump(AFireTruckVehicle* InTruck)
{
	bIsHoseConnectedToTruck = true;
	ConnectedTruck = InTruck;
	if (AgentType != EExtinguisherAgentType::Water && AgentType != EExtinguisherAgentType::Foam && AgentType != EExtinguisherAgentType::DryChemicalPowder)
	{
		AgentType = EExtinguisherAgentType::Water;
	}
	ExtinguishPower = 220.0f;
	SprayRange = 1800.0f;
	SprayRadius = 85.0f;
	MaxPressureBar = 12.0f;
	CurrentPressureBar = 12.0f;
	DischargeRate = 18.0f;
	if (ConnectedTruck)
	{
		MaxCapacity = ConnectedTruck->MaxWaterTankLiters;
		CurrentCapacity = ConnectedTruck->CurrentWaterTankLiters;
		MaxFoamCapacity = ConnectedTruck->MaxFoamTankLiters;
		CurrentFoamCapacity = ConnectedTruck->CurrentFoamTankLiters;
	}
	else
	{
		CurrentCapacity = 2000.0f;
		MaxCapacity = 2000.0f;
		CurrentFoamCapacity = 450.0f;
		MaxFoamCapacity = 450.0f;
	}
}

void AFireExtinguisher::SetNozzleAgent(EExtinguisherAgentType NewAgent)
{
	const bool bWasSpraying = bIsSpraying;
	if (bWasSpraying)
	{
		StopSpray();
	}

	AgentType = NewAgent;

	// Seçili maddeye göre ayrı Niagara efektini ata
	if (SprayNiagaraComponent)
	{
		UNiagaraSystem* TargetSys = WaterSprayNiagaraAsset;
		FLinearColor AgentColor(0.65f, 0.88f, 1.0f, 1.0f);

		if (AgentType == EExtinguisherAgentType::Foam)
		{
			TargetSys = FoamSprayNiagaraAsset ? FoamSprayNiagaraAsset : WaterSprayNiagaraAsset;
			AgentColor = FLinearColor(0.98f, 0.99f, 0.92f, 1.0f);
		}
		else if (AgentType == EExtinguisherAgentType::DryChemicalPowder)
		{
			TargetSys = DryChemSprayNiagaraAsset ? DryChemSprayNiagaraAsset : WaterSprayNiagaraAsset;
			AgentColor = FLinearColor(1.0f, 0.94f, 0.65f, 1.0f);
		}

		if (TargetSys)
		{
			SprayNiagaraComponent->SetAsset(TargetSys);
		}
		SprayNiagaraComponent->SetVariableLinearColor(TEXT("SprayColor"), AgentColor);
	}

	if (bWasSpraying && GetActiveAgentCapacity() > 0.0f)
	{
		StartSpray();
	}
}

EExtinguisherAgentType AFireExtinguisher::CycleNozzleAgent()
{
	EExtinguisherAgentType NextAgent = EExtinguisherAgentType::Water;
	switch (AgentType)
	{
	case EExtinguisherAgentType::Water:
		NextAgent = EExtinguisherAgentType::Foam;
		break;
	case EExtinguisherAgentType::Foam:
		NextAgent = EExtinguisherAgentType::DryChemicalPowder;
		break;
	case EExtinguisherAgentType::DryChemicalPowder:
	default:
		NextAgent = EExtinguisherAgentType::Water;
		break;
	}

	SetNozzleAgent(NextAgent);
	return NextAgent;
}

ENozzleSprayPattern AFireExtinguisher::ToggleSprayPattern()
{
	SprayPattern = (SprayPattern == ENozzleSprayPattern::StraightJet)
		? ENozzleSprayPattern::FogCone
		: ENozzleSprayPattern::StraightJet;
	return SprayPattern;
}

float AFireExtinguisher::GetFogHeatShieldProtection() const
{
	if (bIsSpraying && SprayPattern == ENozzleSprayPattern::FogCone &&
		(AgentType == EExtinguisherAgentType::Water || AgentType == EExtinguisherAgentType::Foam))
	{
		return 0.65f * GetPressureFactor();
	}
	return 0.0f;
}

void AFireExtinguisher::StartSpray()
{
	if (GetActiveAgentCapacity() <= 0.0f)
	{
		return;
	}

	bIsSpraying = true;

	if (SprayNiagaraComponent)
	{
		if (AgentType == EExtinguisherAgentType::Foam && FoamSprayNiagaraAsset)
		{
			SprayNiagaraComponent->SetAsset(FoamSprayNiagaraAsset);
		}
		else if (AgentType == EExtinguisherAgentType::DryChemicalPowder && DryChemSprayNiagaraAsset)
		{
			SprayNiagaraComponent->SetAsset(DryChemSprayNiagaraAsset);
		}
		else if (WaterSprayNiagaraAsset)
		{
			SprayNiagaraComponent->SetAsset(WaterSprayNiagaraAsset);
		}
		SprayNiagaraComponent->Activate(true);
	}

	if (SprayAudio)
	{
		UFireAudioHelper::ConfigureAudioComponent(SprayAudio, EFireAudioCategory::Equipment);
		USoundWave* ChosenSound = nullptr;
		if (AgentType == EExtinguisherAgentType::Foam)
		{
			ChosenSound = UFireAudioHelper::GetFoamSpraySound();
		}
		else if (AgentType == EExtinguisherAgentType::DryChemicalPowder)
		{
			ChosenSound = UFireAudioHelper::GetDryChemSpraySound();
		}
		else
		{
			ChosenSound = bIsHoseConnectedToTruck
				? UFireAudioHelper::GetHoseWaterSpraySound()
				: UFireAudioHelper::GetExtinguisherSpraySound();
		}

		SprayAudio->SetSound(ChosenSound);
		if (!SprayAudio->IsPlaying())
		{
			SprayAudio->Play();
		}
	}
}

void AFireExtinguisher::StopSpray()
{
	bIsSpraying = false;
	bHasValidImpact = false;

	if (SprayNiagaraComponent)
	{
		SprayNiagaraComponent->Deactivate();
	}
	if (ImpactSplashNiagaraComponent)
	{
		ImpactSplashNiagaraComponent->Deactivate();
	}
	HideSprayStreamMeshes();

	if (SprayAudio)
	{
		SprayAudio->Stop();
	}
}

void AFireExtinguisher::InitializeSprayStreamMeshes()
{
	if (!StreamSegmentMesh)
	{
		return;
	}

	SprayStreamSegments.Empty();
	for (int32 i = 0; i < NumStreamSplineSegments; ++i)
	{
		USplineMeshComponent* Seg = NewObject<USplineMeshComponent>(this, *FString::Printf(TEXT("SprayStreamSeg_%d"), i));
		if (!Seg)
		{
			continue;
		}
		Seg->SetMobility(EComponentMobility::Movable);
		Seg->bDisallowNanite = true; // Saydam malzeme Nanite ile çizilmez
		Seg->SetStaticMesh(StreamSegmentMesh);
		Seg->SetForwardAxis(ESplineMeshAxis::X, false);
		Seg->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Seg->SetCastShadow(false);
		Seg->SetUsingAbsoluteLocation(true);
		Seg->SetUsingAbsoluteRotation(true);
		Seg->SetUsingAbsoluteScale(true);
		Seg->SetupAttachment(RootComponent);
		Seg->RegisterComponent();
		Seg->SetVisibility(false);
		SprayStreamSegments.Add(Seg);
	}
}

void AFireExtinguisher::HideSprayStreamMeshes()
{
	for (USplineMeshComponent* Seg : SprayStreamSegments)
	{
		if (Seg)
		{
			Seg->SetVisibility(false);
		}
	}
}

void AFireExtinguisher::UpdateSprayStreamVisual(const TArray<FVector>& ArcPoints, float PressureFactor, float DeltaTime)
{
	if (ArcPoints.Num() < 2 || SprayStreamSegments.Num() == 0)
	{
		HideSprayStreamMeshes();
		return;
	}

	UMaterialInterface* ActiveMat = WaterStreamMaterial;
	const bool bIsFog = (SprayPattern == ENozzleSprayPattern::FogCone);
	// Düz tazyikte asıl görüntüyü su zerreleri verir; hüzme yalnızca ince çekirdektir
	float BaseRadiusScale = bIsFog ? 1.15f : 0.30f;
	float FlareMultiplier = bIsFog ? 7.8f : 1.6f;

	if (AgentType == EExtinguisherAgentType::Foam)
	{
		ActiveMat = FoamStreamMaterial ? FoamStreamMaterial : WaterStreamMaterial;
		BaseRadiusScale = bIsFog ? 1.35f : 0.50f;
		FlareMultiplier = bIsFog ? 8.2f : 2.2f;
	}
	else if (AgentType == EExtinguisherAgentType::DryChemicalPowder)
	{
		ActiveMat = DryChemStreamMaterial ? DryChemStreamMaterial : WaterStreamMaterial;
		BaseRadiusScale = 0.55f;
		FlareMultiplier = 3.0f;
	}

	const int32 ActiveSegCount = FMath::Min(SprayStreamSegments.Num(), ArcPoints.Num() - 1);
	const float Pulse = 1.0f + FMath::Sin(RecoilAnimTime * 34.0f) * 0.08f;

	for (int32 i = 0; i < SprayStreamSegments.Num(); ++i)
	{
		USplineMeshComponent* Seg = SprayStreamSegments[i];
		if (!Seg)
		{
			continue;
		}
		if (i >= ActiveSegCount)
		{
			Seg->SetVisibility(false);
			continue;
		}

		const FVector P0 = ArcPoints[i];
		const FVector P1 = ArcPoints[i + 1];
		const FVector SegVec = P1 - P0;
		const float SegLen = SegVec.Size();
		if (SegLen < 2.0f)
		{
			Seg->SetVisibility(false);
			continue;
		}

		// Komşu noktalardan akıcı parabolik tanjant hesapla
		const FVector Tan0 = (i > 0) ? ((P1 - ArcPoints[i - 1]) * 0.5f) : SegVec;
		const FVector Tan1 = (i + 2 < ArcPoints.Num()) ? ((ArcPoints[i + 2] - P0) * 0.5f) : SegVec;

		const float Alpha0 = static_cast<float>(i) / static_cast<float>(FMath::Max(1, ActiveSegCount));
		const float Alpha1 = static_cast<float>(i + 1) / static_cast<float>(FMath::Max(1, ActiveSegCount));

		const float Scale0 = BaseRadiusScale * FMath::Lerp(0.55f, FlareMultiplier, Alpha0) * FMath::Lerp(0.65f, 1.0f, PressureFactor) * Pulse;
		const float Scale1 = BaseRadiusScale * FMath::Lerp(0.55f, FlareMultiplier, Alpha1) * FMath::Lerp(0.65f, 1.0f, PressureFactor) * Pulse;

		if (ActiveMat && Seg->GetMaterial(0) != ActiveMat)
		{
			Seg->SetMaterial(0, ActiveMat);
		}
		Seg->SetWorldLocation(FVector::ZeroVector);
		Seg->SetWorldRotation(FRotator::ZeroRotator);
		Seg->SetWorldScale3D(FVector::OneVector);
		Seg->SetStartAndEnd(P0, Tan0, P1, Tan1, false);
		Seg->SetStartScale(FVector2D(Scale0, Scale0), false);
		Seg->SetEndScale(FVector2D(Scale1, Scale1), true);
		Seg->SetVisibility(true);
	}
}

void AFireExtinguisher::SpawnSurfaceReactionDecal(const FVector& HitLoc, const FVector& HitNormal)
{
	if (!GetWorld() || SurfaceDecalCooldown > 0.0f)
	{
		return;
	}

	UMaterialInterface* DecalMat = nullptr;
	float DecalRadius = 85.0f;
	float DecalLife = 32.0f;

	if (AgentType == EExtinguisherAgentType::Water)
	{
		DecalMat = WetPuddleDecalMaterial;
		DecalRadius = FMath::FRandRange(75.0f, 125.0f);
		DecalLife = 30.0f;
		SurfaceDecalCooldown = 0.24f;
	}
	else if (AgentType == EExtinguisherAgentType::Foam)
	{
		DecalMat = FoamBlanketDecalMaterial;
		DecalRadius = FMath::FRandRange(95.0f, 150.0f);
		DecalLife = 50.0f;
		SurfaceDecalCooldown = 0.20f;
	}
	else
	{
		return;
	}

	if (!DecalMat)
	{
		return;
	}

	// Ölü referansları temizle ve havuz limiti aşılırsa en eski decali kaldır
	SpawnedSurfaceDecals.RemoveAll([](const TWeakObjectPtr<ADecalActor>& Ptr) { return !Ptr.IsValid(); });
	if (SpawnedSurfaceDecals.Num() >= MaxActiveSurfaceDecals)
	{
		if (ADecalActor* Oldest = SpawnedSurfaceDecals[0].Get())
		{
			Oldest->Destroy();
		}
		SpawnedSurfaceDecals.RemoveAt(0);
	}

	FRotator DecalRot = (-HitNormal).Rotation();
	DecalRot.Roll = FMath::FRandRange(0.0f, 360.0f);

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ADecalActor* Decal = GetWorld()->SpawnActor<ADecalActor>(HitLoc + HitNormal * 2.0f, DecalRot, SpawnParams);
	if (Decal && Decal->GetDecal())
	{
		Decal->SetDecalMaterial(DecalMat);
		Decal->GetDecal()->DecalSize = FVector(38.0f, DecalRadius, DecalRadius);
		Decal->GetDecal()->SetFadeScreenSize(0.001f);
		Decal->GetDecal()->SetFadeOut(DecalLife * 0.65f, DecalLife * 0.35f, true);
		Decal->SetLifeSpan(DecalLife + 1.0f);
		SpawnedSurfaceDecals.Add(Decal);
	}
}

void AFireExtinguisher::ApplyNozzleRecoil(const FVector& AimDir, float PressureFactor, float DeltaTime)
{
	if (!bIsHoseConnectedToTruck || RecoilPushbackStrength <= 0.0f)
	{
		return;
	}

	ACharacter* OwnerChar = Cast<ACharacter>(GetOwner());
	if (!OwnerChar)
	{
		return;
	}

	// 1. Yüksek basınçlı su hattında hafif geriye doğru itme (karakter ayakta ve eğilmemişken daha belirgin)
	if (UCharacterMovementComponent* MoveComp = OwnerChar->GetCharacterMovement())
	{
		if (MoveComp->IsMovingOnGround())
		{
			const FVector PushBack2D = -FVector(AimDir.X, AimDir.Y, 0.0f).GetSafeNormal();
			const float StanceScale = (OwnerChar->bIsCrouched) ? 0.35f : 1.0f;
			MoveComp->AddForce(PushBack2D * RecoilPushbackStrength * 120.0f * PressureFactor * StanceScale);
		}
	}

	// 2. Hafif organik nozul titreşimi (kamera pitch/yaw mikro sallantısı)
	if (APlayerController* PC = Cast<APlayerController>(OwnerChar->GetController()))
	{
		const float ShakeAmp = 0.09f * PressureFactor;
		const float PitchJitter = FMath::Sin(RecoilAnimTime * 29.0f) * ShakeAmp * DeltaTime * 18.0f;
		const float YawJitter = FMath::Cos(RecoilAnimTime * 23.0f) * ShakeAmp * 0.65f * DeltaTime * 18.0f;
		PC->AddPitchInput(-FMath::Abs(PitchJitter) * 0.12f + PitchJitter * 0.5f);
		PC->AddYawInput(YawJitter);
	}
}

void AFireExtinguisher::Refill(float Amount)
{
	CurrentCapacity = FMath::Clamp(CurrentCapacity + Amount, 0.0f, MaxCapacity);
	if (ConnectedTruck)
	{
		ConnectedTruck->CurrentWaterTankLiters = CurrentCapacity;
	}
}

void AFireExtinguisher::PerformSprayTrace(float DeltaTime)
{
	if (!GetWorld())
	{
		return;
	}

	RecoilAnimTime += DeltaTime;
	if (SurfaceDecalCooldown > 0.0f)
	{
		SurfaceDecalCooldown = FMath::Max(0.0f, SurfaceDecalCooldown - DeltaTime);
	}

	const float PressureFactor = GetPressureFactor();
	const bool bIsFogMode = (SprayPattern == ENozzleSprayPattern::FogCone && AgentType != EExtinguisherAgentType::DryChemicalPowder);
	const float RangePatternMult = bIsFogMode ? 0.54f : 1.0f;
	const float PowerPatternMult = bIsFogMode ? 0.72f : 1.0f;
	const float EffectiveRange = SprayRange * FMath::Lerp(0.45f, 1.0f, PressureFactor) * RangePatternMult;
	const float EffectivePower = ExtinguishPower * PressureFactor * PowerPatternMult;

	// 1. Püskürtme başlangıç noktası (3D pirinç lans ucu varsa oradan) ve kamera nişan doğrultusu
	FVector Start = NozzlePoint ? NozzlePoint->GetComponentLocation() : GetActorLocation();
	FVector AimDir = GetOwner() ? GetOwner()->GetActorForwardVector() : GetActorForwardVector();

	if (AFirefighterCharacter* FF = Cast<AFirefighterCharacter>(GetOwner()))
	{
		Start = FF->GetNozzleTipWorldLocation();
		if (APlayerController* PC = Cast<APlayerController>(FF->GetController()))
		{
			FVector CamLoc;
			FRotator CamRot;
			PC->GetPlayerViewPoint(CamLoc, CamRot);
			AimDir = CamRot.Vector().GetSafeNormal();
			// Hafif yukarı nişan telafisi (parabolik düşüşle çapraz nişangâha tam otursun)
			AimDir = (AimDir + FVector(0.0f, 0.0f, 0.06f)).GetSafeNormal();
		}
		else
		{
			AimDir = FF->GetActorForwardVector();
		}
	}

	// Niagara püskürtme bileşenini gerçek lans ucuna ve nişan yönüne hizala
	if (SprayNiagaraComponent)
	{
		SprayNiagaraComponent->SetWorldLocation(Start);
		// FountainLightweight varsayılan +Z eksenine fışkırır; +Z'yi AimDir yönüne çevir!
		const FQuat AlignZToAim = FQuat::FindBetweenNormals(FVector::UpVector, AimDir);
		SprayNiagaraComponent->SetWorldRotation(AlignZToAim);
		SprayNiagaraComponent->SetWorldScale3D(FVector(FMath::Lerp(0.55f, 1.15f, PressureFactor)));
	}

	// 2. Parabolik Balistik İzleme + Duvar / Zemin / Kapı Engel Çarpışması (Su artık duvar içinden geçmez!)
	const float LaunchSpeed = (AgentType == EExtinguisherAgentType::Water)
		? FMath::Lerp(1500.0f, 2700.0f, PressureFactor)
		: (AgentType == EExtinguisherAgentType::Foam
			? FMath::Lerp(1200.0f, 2100.0f, PressureFactor)
			: FMath::Lerp(850.0f, 1350.0f, PressureFactor));
	const float GravityZ = (AgentType == EExtinguisherAgentType::Water) ? -980.0f
		: (AgentType == EExtinguisherAgentType::Foam ? -760.0f : -260.0f);

	const float TotalFlightTime = EffectiveRange / FMath::Max(400.0f, LaunchSpeed);
	const int32 Steps = NumStreamSplineSegments;
	const float StepDt = TotalFlightTime / static_cast<float>(Steps);

	FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(FireSprayBallistic), true);
	TraceParams.AddIgnoredActor(this);
	if (GetOwner())
	{
		TraceParams.AddIgnoredActor(GetOwner());
	}
	if (ConnectedTruck)
	{
		TraceParams.AddIgnoredActor(ConnectedTruck);
	}
	// Alev aktörlerinin kendi küresi duvar gibi suyu kesmesin; duvar/zemin/mobilya kessin
	for (TActorIterator<AFireActor> FireIt(GetWorld()); FireIt; ++FireIt)
	{
		TraceParams.AddIgnoredActor(*FireIt);
	}

	TArray<FVector> ArcPoints;
	ArcPoints.Reserve(Steps + 1);
	ArcPoints.Add(Start);

	FVector PrevPt = Start;
	FVector ImpactPoint = Start + AimDir * EffectiveRange;
	FVector ImpactNormal = FVector::UpVector;
	bool bHitObstacle = false;

	for (int32 s = 1; s <= Steps; ++s)
	{
		const float T = StepDt * static_cast<float>(s);
		const FVector NextPt = Start + (AimDir * LaunchSpeed * T) + FVector(0.0f, 0.0f, 0.5f * GravityZ * T * T);

		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByChannel(Hit, PrevPt, NextPt, ECC_Visibility, TraceParams))
		{
			ImpactPoint = Hit.ImpactPoint;
			ImpactNormal = Hit.ImpactNormal.IsNearlyZero() ? FVector::UpVector : Hit.ImpactNormal;
			ArcPoints.Add(ImpactPoint);
			bHitObstacle = true;
			break;
		}

		ArcPoints.Add(NextPt);
		PrevPt = NextPt;
		ImpactPoint = NextPt;
	}

	LastImpactLocation = ImpactPoint;
	LastImpactNormal = ImpactNormal;
	bHasValidImpact = bHitObstacle;

	// 3. 3D Parabolik Akışkan Hüzmesi, Sıçrama VFX & Yüzey Islaklık/Köpük Decali
	UpdateSprayStreamVisual(ArcPoints, PressureFactor, DeltaTime);

	// Zerreler çarpma noktasında biter; duvarın arkasına geçmez
	if (SprayNiagaraComponent)
	{
		float ArcLength = 0.0f;
		for (int32 i = 0; i + 1 < ArcPoints.Num(); ++i)
		{
			ArcLength += FVector::Dist(ArcPoints[i], ArcPoints[i + 1]);
		}
		const float FlightTime = FMath::Clamp(ArcLength / 2200.0f, 0.06f, 1.1f);
		FLinearColor DropColor(1.15f, 1.25f, 1.35f, 0.68f);
		if (AgentType == EExtinguisherAgentType::Foam)
		{
			DropColor = FLinearColor(1.5f, 1.5f, 1.45f, 0.75f);
		}
		else if (AgentType == EExtinguisherAgentType::DryChemicalPowder)
		{
			DropColor = FLinearColor(1.0f, 0.96f, 0.82f, 0.5f);
		}
		SprayNiagaraComponent->SetVariableLinearColor(TEXT("DumanRengi"), DropColor);
		SprayNiagaraComponent->SetVariableFloat(TEXT("DumanOmruEnAz"), FlightTime * 0.92f);
		SprayNiagaraComponent->SetVariableFloat(TEXT("DumanOmruEnCok"), FlightTime * 1.04f);
		if (ImpactSplashNiagaraComponent)
		{
			ImpactSplashNiagaraComponent->SetVariableLinearColor(TEXT("DumanRengi"), DropColor);
		}
	}

	if (ImpactSplashNiagaraComponent)
	{
		if (bHitObstacle)
		{
			ImpactSplashNiagaraComponent->SetWorldLocation(ImpactPoint + ImpactNormal * 4.0f);
			ImpactSplashNiagaraComponent->SetWorldRotation(FQuat::FindBetweenNormals(FVector::UpVector, ImpactNormal));
			if (!ImpactSplashNiagaraComponent->IsActive())
			{
				ImpactSplashNiagaraComponent->Activate(true);
			}
		}
		else if (ImpactSplashNiagaraComponent->IsActive())
		{
			ImpactSplashNiagaraComponent->Deactivate();
		}
	}

	if (bHitObstacle)
	{
		SpawnSurfaceReactionDecal(ImpactPoint, ImpactNormal);
	}

	// Opsiyonel debug çizimi (varsayılan kapalı)
	if (bShowDebugSprayArc)
	{
		for (int32 i = 0; i + 1 < ArcPoints.Num(); ++i)
		{
			DrawDebugLine(GetWorld(), ArcPoints[i], ArcPoints[i + 1], FColor::Cyan, false, 0.05f, 0, 3.0f);
		}
	}

	// 4. Yüksek Basınçlı Nozul Geri Tepmesi (Sis perdesinde geri tepme daha yumuşak)
	ApplyNozzleRecoil(AimDir, bIsFogMode ? (PressureFactor * 0.45f) : PressureFactor, DeltaTime);

	if (GEngine)
	{
		const FString AgentLabel = UFireClassificationDataAsset::GetAgentShortName(AgentType);
		const FString PatternLabel = bIsFogMode ? TEXT("SİS PERDESİ") : TEXT("DÜZ TAZYİK");
		const FString Unit = (AgentType == EExtinguisherAgentType::DryChemicalPowder) ? TEXT("kg") : TEXT("L");
		GEngine->AddOnScreenDebugMessage(2, 0.1f, PressureFactor < 0.7f ? FColor::Orange : FColor::Cyan,
			FString::Printf(TEXT("💧 [%s | %s | %.1f Bar] Kalan: %.0f / %.0f %s (Etki: %%%.0f)"),
				*AgentLabel, *PatternLabel, CurrentPressureBar, GetActiveAgentCapacity(), GetActiveAgentMaxCapacity(), *Unit, PressureFactor * 100.0f));
	}

	// 5. Engellenmemiş Balistik Yay Boyunca Yangın Odaklarını Bul ve Müdahale Et (Duvar arkasını SÖNDÜRMEZ!)
	//    Not: SİS PERDESİ modunda kapalı kapıya sıkıldığında kapı arkasındaki sıcak gazları soğutup Backdraft riskini giderir!
	const float HitTubeRadius = bIsFogMode ? 245.0f : ((AgentType == EExtinguisherAgentType::Water) ? 145.0f : 185.0f);
	for (TActorIterator<AFireActor> It(GetWorld()); It; ++It)
	{
		AFireActor* Fire = *It;
		if (!Fire || Fire->IsExtinguished())
		{
			continue;
		}

		// Sis perdesi ile sıcak kapı / tavan gazı soğutma (Backdraft engelleme)
		if (bIsFogMode && bHitObstacle && Fire->bIsEnclosedRoom && FVector::Dist(ImpactPoint, Fire->GetActorLocation()) < 580.0f)
		{
			Fire->CoolHotGasesWithFog(DeltaTime);
		}

		// Alev bir nokta değil dikey bir sütundur: su alevin tepesine değse de söndürür
		const FVector FlameBase = Fire->GetActorLocation() + FVector(0.0f, 0.0f, 35.0f);
		const FVector FlameTop = FlameBase + FVector(0.0f, 0.0f, FMath::Lerp(50.0f, 230.0f, Fire->GetIntensityRatio()));
		bool bFireHitByArc = false;

		for (int32 i = 0; i + 1 < ArcPoints.Num(); ++i)
		{
			FVector ClosestPt;
			FVector FirePos;
			FMath::SegmentDistToSegmentSafe(ArcPoints[i], ArcPoints[i + 1], FlameBase, FlameTop, ClosestPt, FirePos);
			const float DistToJet = FVector::Dist(FirePos, ClosestPt);
			if (DistToJet <= HitTubeRadius)
			{
				// Ek güvenlik: ClosestPt ile Fire arasında kalın duvar var mı?
				FHitResult WallCheck;
				if (!GetWorld()->LineTraceSingleByChannel(WallCheck, ClosestPt, FirePos, ECC_Visibility, TraceParams) ||
					FVector::Dist(WallCheck.ImpactPoint, FirePos) < 95.0f)
				{
					bFireHitByArc = true;
					break;
				}
			}
		}

		if (bFireHitByArc)
		{
			Fire->ApplyExtinguishAgent(AgentType, EffectivePower, DeltaTime);
			if (bIsFogMode)
			{
				Fire->CoolHotGasesWithFog(DeltaTime * 1.4f);
			}
		}
	}

	// 6. Ön Islatma / Soğutma: Çarpma noktası civarındaki yanıcı mobilyaların sıcaklığını düşür (Exposure Protection)
	if (AgentType == EExtinguisherAgentType::Water || AgentType == EExtinguisherAgentType::Foam)
	{
		TArray<FOverlapResult> Overlaps;
		FCollisionObjectQueryParams ObjParams;
		ObjParams.AddObjectTypesToQuery(ECC_WorldDynamic);
		ObjParams.AddObjectTypesToQuery(ECC_WorldStatic);
		if (GetWorld()->OverlapMultiByObjectType(Overlaps, ImpactPoint, FQuat::Identity, ObjParams, FCollisionShape::MakeSphere(220.0f)))
		{
			for (const FOverlapResult& Ov : Overlaps)
			{
				if (AActor* HitAct = Ov.GetActor())
				{
					if (UFlammableComponent* Flam = HitAct->FindComponentByClass<UFlammableComponent>())
					{
						Flam->CurrentTemperature = FMath::Max(Flam->AmbientTemperature, Flam->CurrentTemperature - 140.0f * DeltaTime);
					}
				}
			}
		}

		// 7. Orman Yangını Hattı (Firebreak) & Yanan Hayvanları Söndürme (gerçek çarpma noktasında!)
		for (TActorIterator<AWildfireWindController> WindIt(GetWorld()); WindIt; ++WindIt)
		{
			WindIt->WetGroundAtLocation(ImpactPoint, 0.70f * DeltaTime, 280.0f);
			break;
		}

		for (TActorIterator<AForestAnimalActor> AnimIt(GetWorld()); AnimIt; ++AnimIt)
		{
			if (AnimIt->bIsOnFire)
			{
				for (int32 i = 0; i + 1 < ArcPoints.Num(); ++i)
				{
					const FVector ClosestPt = FMath::ClosestPointOnSegment(AnimIt->GetActorLocation(), ArcPoints[i], ArcPoints[i + 1]);
					if (FVector::Dist(AnimIt->GetActorLocation(), ClosestPt) <= HitTubeRadius + 40.0f)
					{
						AnimIt->ExtinguishAnimalFire(EffectivePower, DeltaTime);
						break;
					}
				}
			}
		}
	}
}
