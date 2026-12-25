// Copyright Epic Games, Inc. All Rights Reserved.

#include "FlammableComponent.h"
#include "FireActor.h"
#include "FireMissionManager.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "EngineUtils.h"

UFlammableComponent::UFlammableComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.25f;
}

void UFlammableComponent::BeginPlay()
{
	Super::BeginPlay();

	if (bUseMaterialDefaults)
	{
		ApplyMaterialDefaults();
	}

	CurrentTemperature = AmbientTemperature;
}

void UFlammableComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (MaterialType == EFlammableMaterialType::NonFlammable)
	{
		return;
	}

	// Kömürleşme / simsiyah kararma görseli devre dışı (odadaki duvar/zemin/mobilyaların simsiyah görünmesini önler)
	if (false && bEnableCharringVisual && (bIsIgnited || GetIgnitionProgress() > 0.35f))
	{
		UpdateCharringVisual(DeltaTime);
	}

	if (bIsIgnited)
	{
		return;
	}

	// Isı kaynağı kesildiyse zamanla ortam sıcaklığına soğusun
	TimeSinceLastHeat += DeltaTime;
	if (TimeSinceLastHeat > 0.5f && CurrentTemperature > AmbientTemperature)
	{
		CurrentTemperature = FMath::Max(AmbientTemperature, CurrentTemperature - (CoolingRate * DeltaTime));
	}
}

void UFlammableComponent::UpdateCharringVisual(float DeltaTime)
{
	if (!bCharMaterialsInitialized)
	{
		bCharMaterialsInitialized = true;
		if (AActor* Owner = GetOwner())
		{
			TArray<UStaticMeshComponent*> MeshComps;
			Owner->GetComponents<UStaticMeshComponent>(MeshComps);
			for (UStaticMeshComponent* Mesh : MeshComps)
			{
				if (!Mesh) continue;
				const int32 NumMats = Mesh->GetNumMaterials();
				for (int32 i = 0; i < NumMats; ++i)
				{
					if (UMaterialInstanceDynamic* DMI = Mesh->CreateAndSetMaterialInstanceDynamic(i))
					{
						CharDynamicMaterials.Add(DMI);
					}
				}
			}
		}
	}

	const float Rate = bIsIgnited ? CharRate : (CharRate * 0.25f);
	CharAmount = FMath::Clamp(CharAmount + Rate * DeltaTime, 0.0f, 1.0f);

	// Temiz renkten kömürleşmiş siyaha geçiş + aktif yanarken hafif kor parıltısı
	const FLinearColor CharTint = FMath::Lerp(FLinearColor::White, FLinearColor(0.06f, 0.05f, 0.05f, 1.0f), CharAmount);
	const FLinearColor EmberColor = bIsIgnited
		? FLinearColor(1.0f, 0.22f, 0.02f, 1.0f) * (CharAmount * 1.4f)
		: FLinearColor::Black;

	for (UMaterialInstanceDynamic* DMI : CharDynamicMaterials)
	{
		if (!DMI) continue;
		DMI->SetVectorParameterValue(FName(TEXT("BaseColor")), CharTint);
		DMI->SetVectorParameterValue(FName(TEXT("Color")), CharTint);
		DMI->SetVectorParameterValue(FName(TEXT("Tint")), CharTint);
		DMI->SetVectorParameterValue(FName(TEXT("EmissiveColor")), EmberColor);
		DMI->SetScalarParameterValue(FName(TEXT("Roughness")), FMath::Lerp(0.55f, 0.96f, CharAmount));
	}
}

void UFlammableComponent::ApplyMaterialDefaults()
{
	switch (MaterialType)
	{
	case EFlammableMaterialType::NonFlammable:
		IgnitionTemperature = 9999.0f;
		HeatAbsorptionRate = 0.0f;
		BurnRateMultiplier = 0.0f;
		FuelAmount = 0.0f;
		SmokeMultiplier = 0.0f;
		break;

	case EFlammableMaterialType::Paper:
		IgnitionTemperature = 190.0f;
		HeatAbsorptionRate = 1.6f;
		CoolingRate = 10.0f;
		BurnRateMultiplier = 1.6f;
		FuelAmount = 65.0f;
		SmokeMultiplier = 0.9f;
		break;

	case EFlammableMaterialType::Fabric:
		IgnitionTemperature = 220.0f;
		HeatAbsorptionRate = 1.35f;
		CoolingRate = 8.0f;
		BurnRateMultiplier = 1.35f;
		FuelAmount = 95.0f;
		SmokeMultiplier = 1.4f;
		break;

	case EFlammableMaterialType::Plastic:
		IgnitionTemperature = 250.0f;
		HeatAbsorptionRate = 1.15f;
		CoolingRate = 7.0f;
		BurnRateMultiplier = 1.2f;
		FuelAmount = 110.0f;
		SmokeMultiplier = 1.8f; // Plastik yoğun siyah duman çıkarır
		break;

	case EFlammableMaterialType::Wood:
		IgnitionTemperature = 290.0f;
		HeatAbsorptionRate = 1.0f;
		CoolingRate = 6.0f;
		BurnRateMultiplier = 1.0f;
		FuelAmount = 140.0f;
		SmokeMultiplier = 1.1f;
		break;

	case EFlammableMaterialType::FlammableLiquid:
		IgnitionTemperature = 150.0f;
		HeatAbsorptionRate = 2.0f;
		CoolingRate = 5.0f;
		BurnRateMultiplier = 2.0f;
		FuelAmount = 120.0f;
		SmokeMultiplier = 1.6f;
		break;
	}
}

bool UFlammableComponent::CanIgnite() const
{
	return MaterialType != EFlammableMaterialType::NonFlammable
		&& !bIsIgnited
		&& !bHasBurnedOut
		&& !ActiveFireActor.IsValid();
}

float UFlammableComponent::GetIgnitionProgress() const
{
	if (MaterialType == EFlammableMaterialType::NonFlammable || IgnitionTemperature <= AmbientTemperature)
	{
		return 0.0f;
	}
	return FMath::Clamp((CurrentTemperature - AmbientTemperature) / (IgnitionTemperature - AmbientTemperature), 0.0f, 1.0f);
}

bool UFlammableComponent::ReceiveHeat(float HeatAmount, float DeltaTime, AFireActor* SourceFire)
{
	if (!CanIgnite() || HeatAmount <= 0.0f)
	{
		return false;
	}

	TimeSinceLastHeat = 0.0f;
	CurrentTemperature += HeatAmount * HeatAbsorptionRate * DeltaTime;

	if (CurrentTemperature >= IgnitionTemperature)
	{
		// Eşyalar aynı anda değil, sırayla tutuşur. Sırası gelmeyen eşya tutuşma sınırında bekler
		if (!AFireMissionManager::ReserveFurnitureFire(GetWorld()))
		{
			CurrentTemperature = IgnitionTemperature - 1.0f;
			return false;
		}
		IgniteObject(SourceFire);
		return true;
	}

	return false;
}

void UFlammableComponent::IgniteObject(AFireActor* SourceFire)
{
	UWorld* World = GetWorld();
	AActor* Owner = GetOwner();
	if (!World || !Owner)
	{
		return;
	}

	// Sahnedeki toplam aktif yangın limiti kontrolü (performans koruması)
	const int32 MaxFires = SourceFire ? SourceFire->MaxActiveFiresInWorld : 12;
	int32 ActiveFireCount = 0;
	for (TActorIterator<AFireActor> It(World); It; ++It)
	{
		if (!It->IsExtinguished())
		{
			ActiveFireCount++;
		}
	}
	if (ActiveFireCount >= MaxFires)
	{
		return;
	}

	bIsIgnited = true;

	// Nesnenin üst merkez noktasında yeni yangın aktörü oluştur
	FVector Origin, BoxExtent;
	Owner->GetActorBounds(true, Origin, BoxExtent);
	const FVector SpawnLocation = FVector(Origin.X, Origin.Y, Origin.Z + FMath::Min(BoxExtent.Z * 0.5f, 35.0f));

	TSubclassOf<AFireActor> SpawnClass = FireActorClass ? FireActorClass : TSubclassOf<AFireActor>(AFireActor::StaticClass());
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AFireActor* NewFire = World->SpawnActor<AFireActor>(SpawnClass, SpawnLocation, FRotator::ZeroRotator, SpawnParams);
	if (NewFire)
	{
		// Malzeme tipine göre yangın sınıfı ve parametreleri ayarla
		if (MaterialType == EFlammableMaterialType::FlammableLiquid)
		{
			NewFire->FireClass = EFireClass::ClassB_Liquid;
		}
		else if (MaterialType == EFlammableMaterialType::Plastic)
		{
			NewFire->FireClass = EFireClass::ClassA_Solid;
		}
		else
		{
			NewFire->FireClass = EFireClass::ClassA_Solid;
		}

		NewFire->InitialStage = EFireStage::Incipient;
		NewFire->CurrentIntensity = 15.0f;
		NewFire->MaxFuel = FuelAmount;
		NewFire->CurrentFuel = FuelAmount;
		NewFire->BurnGrowthRate *= BurnRateMultiplier;
		NewFire->SmokeDensityMultiplier *= SmokeMultiplier;
		NewFire->SetFireStage(EFireStage::Incipient);

		ActiveFireActor = NewFire;
		NewFire->OnFireExtinguished.AddDynamic(this, &UFlammableComponent::HandleSpawnedFireExtinguished);

		// Görev yöneticisine dinamik olarak yeni yangını kaydet
		for (TActorIterator<AFireMissionManager> It(World); It; ++It)
		{
			It->RegisterFireActor(NewFire);
			break;
		}

		OnFlammableIgnited.Broadcast(this, NewFire);
	}
}

void UFlammableComponent::HandleSpawnedFireExtinguished(AFireActor* ExtinguishedFire)
{
	bIsIgnited = false;
	bHasBurnedOut = true;
	ActiveFireActor = nullptr;
	CurrentTemperature = AmbientTemperature;
}

EFlammableMaterialType UFlammableComponent::GuessMaterialFromActorName(const FString& ActorLabel)
{
	const FString Lower = ActorLabel.ToLower();

	// Yanmaz mimari yapılar (duvar, zemin, tavan, yol, pencere, hidrant)
	if (Lower.Contains(TEXT("wall")) || Lower.Contains(TEXT("floor")) || Lower.Contains(TEXT("ceiling")) ||
		Lower.Contains(TEXT("road")) || Lower.Contains(TEXT("curb")) || Lower.Contains(TEXT("window")) ||
		Lower.Contains(TEXT("hydrant")) || Lower.Contains(TEXT("roof")) || Lower.Contains(TEXT("railing")) ||
		Lower.Contains(TEXT("sky")) || Lower.Contains(TEXT("light")) || Lower.Contains(TEXT("station_")))
	{
		return EFlammableMaterialType::NonFlammable;
	}

	// Kumaş / Tekstil
	if (Lower.Contains(TEXT("bed")) || Lower.Contains(TEXT("pillow")) || Lower.Contains(TEXT("cover")) ||
		Lower.Contains(TEXT("carpet")) || Lower.Contains(TEXT("lounge")) || Lower.Contains(TEXT("sofa")) ||
		Lower.Contains(TEXT("curtain")))
	{
		return EFlammableMaterialType::Fabric;
	}

	// Kağıt / Kitaplık
	if (Lower.Contains(TEXT("book")) || Lower.Contains(TEXT("paper")))
	{
		return EFlammableMaterialType::Paper;
	}

	// Plastik / Elektronik
	if (Lower.Contains(TEXT("tv")) || Lower.Contains(TEXT("lamp")) || Lower.Contains(TEXT("mirror")))
	{
		return EFlammableMaterialType::Plastic;
	}

	// Mutfak / Ocak
	if (Lower.Contains(TEXT("stove")) || Lower.Contains(TEXT("grill")))
	{
		return EFlammableMaterialType::FlammableLiquid;
	}

	// Ahşap mobilya / kapılar
	if (Lower.Contains(TEXT("table")) || Lower.Contains(TEXT("chair")) || Lower.Contains(TEXT("desk")) ||
		Lower.Contains(TEXT("wardrobe")) || Lower.Contains(TEXT("cabinet")) || Lower.Contains(TEXT("drawer")) ||
		Lower.Contains(TEXT("nightstand")) || Lower.Contains(TEXT("door")) || Lower.Contains(TEXT("vanity")))
	{
		return EFlammableMaterialType::Wood;
	}

	return EFlammableMaterialType::NonFlammable;
}
