// Copyright Epic Games, Inc. All Rights Reserved.

#include "FireExtinguisher.h"
#include "FireActor.h"
#include "FireTruckVehicle.h"
#include "FireClassificationDataAsset.h"
#include "Scenarios/WildfireWindController.h"
#include "Scenarios/ForestAnimalActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/AudioComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Engine/World.h"
#include "Engine/HitResult.h"
#include "CollisionQueryParams.h"
#include "DrawDebugHelpers.h"
#include "EngineUtils.h"
#include "FireAudioHelper.h"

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

	SprayAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("SprayAudio"));
	SprayAudio->SetupAttachment(NozzlePoint);
	SprayAudio->bAutoActivate = false;
}

void AFireExtinguisher::BeginPlay()
{
	Super::BeginPlay();

	// Varsayılan Niagara sistemlerini (varsa) yükle — Köpük için ayrı Niagara desteği
	if (!FoamSprayNiagaraAsset)
	{
		FoamSprayNiagaraAsset = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FireSimulation/VFX/NS_Foam_Spray.NS_Foam_Spray"));
	}
	if (!WaterSprayNiagaraAsset)
	{
		WaterSprayNiagaraAsset = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FireSimulation/VFX/NS_Water_Spray.NS_Water_Spray"));
	}
	if (!DryChemSprayNiagaraAsset)
	{
		DryChemSprayNiagaraAsset = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FireSimulation/VFX/NS_DryChem_Spray.NS_DryChem_Spray"));
	}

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
				GEngine->AddOnScreenDebugMessage(2, 3.0f, FColor::Red,
					FString::Printf(TEXT("⚠️ [%s TANKI BOŞALDI!] [Q] ile başka madde seçin veya su kaynağından doldurun!"),
						*UFireClassificationDataAsset::GetAgentShortName(AgentType)));
			}
			return;
		}

		// Seçili söndürme maddesine göre tank tüketimi ve araç tankı senkronizasyonu
		if (bIsHoseConnectedToTruck && AgentType == EExtinguisherAgentType::Foam)
		{
			CurrentFoamCapacity = FMath::Max(0.0f, CurrentFoamCapacity - (FoamDischargeRate * DeltaTime));
			if (ConnectedTruck)
			{
				ConnectedTruck->CurrentFoamTankLiters = CurrentFoamCapacity;
			}
		}
		else if (bIsHoseConnectedToTruck && AgentType == EExtinguisherAgentType::DryChemicalPowder)
		{
			CurrentDryChemCapacity = FMath::Max(0.0f, CurrentDryChemCapacity - (DryChemDischargeRate * DeltaTime));
		}
		else
		{
			CurrentCapacity = FMath::Max(0.0f, CurrentCapacity - (DischargeRate * DeltaTime));
			if (ConnectedTruck)
			{
				ConnectedTruck->CurrentWaterTankLiters = CurrentCapacity;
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
	if (Ratio >= 0.40f)
	{
		return 1.0f;
	}
	// Depo %40 altına indikçe basınç, menzil ve söndürme etkisi kademeli düşer
	const float LowAlpha = FMath::Clamp(Ratio / 0.40f, 0.0f, 1.0f);
	return FMath::Lerp(MinLowTankPressureFactor, 1.0f, LowAlpha);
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
	SprayRange = 1250.0f;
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
		USoundWaveProcedural* ChosenSound = nullptr;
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

	if (SprayNiagaraComponent)
	{
		SprayNiagaraComponent->Deactivate();
	}

	if (SprayAudio)
	{
		SprayAudio->Stop();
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

	const float PressureFactor = GetPressureFactor();
	const float EffectiveRange = SprayRange * FMath::Lerp(0.45f, 1.0f, PressureFactor);
	const float EffectivePower = ExtinguishPower * PressureFactor;

	const FVector Start = NozzlePoint ? NozzlePoint->GetComponentLocation() : GetActorLocation();
	const FVector Forward = GetOwner() ? GetOwner()->GetActorForwardVector() : (NozzlePoint ? NozzlePoint->GetForwardVector() : GetActorForwardVector());

	// 1. Görsel Su / Köpük / Kuru Toz Püskürtme Efekti (Her maddeye özgün renk, yoğunluk ve parçacık boyutu)
	FColor JetColor = FColor(150, 215, 255);
	int32 ParticleCount = 8;
	float ConeAngleDeg = 16.0f;
	float MinRadius = 14.0f;
	float MaxRadius = 28.0f;

	if (AgentType == EExtinguisherAgentType::Foam)
	{
		// AFFF Köpük: kalın, yoğun krem-beyaz köpük kabarcıkları ve geniş kaplama konisi
		JetColor = FColor(250, 252, 240);
		ParticleCount = 12;
		ConeAngleDeg = 22.0f;
		MinRadius = 20.0f;
		MaxRadius = 42.0f;
	}
	else if (AgentType == EExtinguisherAgentType::DryChemicalPowder)
	{
		// Kuru Kimyevi Toz: sarımsı-beyaz yoğun toz bulutu
		JetColor = FColor(255, 240, 175);
		ParticleCount = 11;
		ConeAngleDeg = 24.0f;
		MinRadius = 18.0f;
		MaxRadius = 36.0f;
	}

	DrawDebugCone(GetWorld(), Start, Forward, EffectiveRange, FMath::DegreesToRadians(ConeAngleDeg), FMath::DegreesToRadians(ConeAngleDeg), 12, JetColor, false, 0.05f, 0, 2.0f);

	for (int32 i = 0; i < ParticleCount; ++i)
	{
		const float Dist = FMath::FRandRange(80.0f, FMath::Max(100.0f, EffectiveRange));
		const float Spread = (Dist / FMath::Max(100.0f, EffectiveRange)) * (AgentType == EExtinguisherAgentType::Water ? 85.0f : 135.0f);
		const FVector DropPos = Start + (Forward * Dist) + FVector(FMath::FRandRange(-Spread, Spread), FMath::FRandRange(-Spread, Spread), FMath::FRandRange(-Spread * 0.5f, Spread * 0.5f));
		const float DropSize = FMath::FRandRange(MinRadius, MaxRadius) * PressureFactor;
		DrawDebugSphere(GetWorld(), DropPos, DropSize, 6, JetColor, false, 0.09f, 0, 1.6f);
	}

	if (GEngine)
	{
		const FString AgentLabel = UFireClassificationDataAsset::GetAgentShortName(AgentType);
		const FString Unit = (AgentType == EExtinguisherAgentType::DryChemicalPowder) ? TEXT("kg") : TEXT("L");
		GEngine->AddOnScreenDebugMessage(2, 0.1f, PressureFactor < 0.7f ? FColor::Orange : FColor::Cyan,
			FString::Printf(TEXT("💧 [%s | %.1f Bar] Kalan: %.0f / %.0f %s (Etki: %%%.0f)"),
				*AgentLabel, CurrentPressureBar, GetActiveAgentCapacity(), GetActiveAgentMaxCapacity(), *Unit, PressureFactor * 100.0f));
	}

	// 2. Koni İçindeki Yangın Odaklarını Bul ve Seçili Madde ile Müdahale Et
	const FVector Forward2D = FVector(Forward.X, Forward.Y, 0.0f).GetSafeNormal();
	for (TActorIterator<AFireActor> It(GetWorld()); It; ++It)
	{
		AFireActor* Fire = *It;
		if (Fire && !Fire->IsExtinguished())
		{
			const FVector ToFire = Fire->GetActorLocation() - Start;
			const float Distance = ToFire.Size();
			const float Dist2D = FVector::Dist2D(Fire->GetActorLocation(), Start);

			if (Distance <= EffectiveRange + 220.0f)
			{
				const FVector DirToFire = ToFire.GetSafeNormal();
				const FVector DirToFire2D = FVector(ToFire.X, ToFire.Y, 0.0f).GetSafeNormal();
				const float Dot3D = FVector::DotProduct(Forward, DirToFire);
				const float Dot2D = FVector::DotProduct(Forward2D, DirToFire2D);

				const bool bInCone = (Dot3D > 0.70f) || (Dot2D > 0.74f && FMath::Abs(ToFire.Z) < 280.0f) || (Dist2D < 260.0f && Dot2D > 0.40f);
				if (bInCone)
				{
					Fire->ApplyExtinguishAgent(AgentType, EffectivePower, DeltaTime);
				}
			}
		}
	}

	// 3. Orman Yangını Hattı (Firebreak) & Yanan Hayvanları Söndürme
	if (AgentType == EExtinguisherAgentType::Water || AgentType == EExtinguisherAgentType::Foam)
	{
		for (TActorIterator<AWildfireWindController> WindIt(GetWorld()); WindIt; ++WindIt)
		{
			const FVector WetTarget = Start + Forward * FMath::Min(EffectiveRange * 0.55f, 520.0f);
			WindIt->WetGroundAtLocation(WetTarget, 0.55f * DeltaTime, 280.0f);
			break;
		}

		for (TActorIterator<AForestAnimalActor> AnimIt(GetWorld()); AnimIt; ++AnimIt)
		{
			if (AnimIt->bIsOnFire && FVector::Dist(AnimIt->GetActorLocation(), Start) <= EffectiveRange + 220.0f)
			{
				const FVector DirToAnim = (AnimIt->GetActorLocation() - Start).GetSafeNormal2D();
				if (FVector::DotProduct(Forward2D, DirToAnim) > 0.62f)
				{
					AnimIt->ExtinguishAnimalFire(EffectivePower, DeltaTime);
				}
			}
		}
	}
}
