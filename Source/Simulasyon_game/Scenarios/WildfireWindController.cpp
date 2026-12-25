// Copyright Epic Games, Inc. All Rights Reserved.

#include "WildfireWindController.h"
#include "FireHintSubsystem.h"
#include "ForestAnimalActor.h"
#include "FireActor.h"
#include "FireMissionManager.h"
#include "FirefighterCharacter.h"
#include "FireExtinguisher.h"
#include "FireTruckVehicle.h"
#include "FireAudioHelper.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "Components/SceneComponent.h"
#include "Components/DecalComponent.h"
#include "Engine/DecalActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/Engine.h"
#include "Engine/OverlapResult.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraComponent.h"
#include "Components/AudioComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "EngineUtils.h"
#include "DrawDebugHelpers.h"

AWildfireWindController::AWildfireWindController()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	// 3D Uçan Yangın Söndürme Helikopteri (Aşama 6)
	HeliRoot = CreateDefaultSubobject<USceneComponent>(TEXT("HeliRoot"));
	HeliRoot->SetupAttachment(RootComponent);
	HeliRoot->SetUsingAbsoluteLocation(true);
	HeliRoot->SetUsingAbsoluteRotation(true);
	HeliRoot->SetVisibility(false, true);

	HeliRealMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("HeliRealMesh"));
	HeliRealMesh->SetupAttachment(HeliRoot);
	HeliRealMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HeliRealMesh->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f)); // Model +Y yönüne bakar
	HeliRealMesh->SetRelativeScale3D(FVector(7.0f)); // Yaklaşık 16 m gövde
	HeliRealMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);

	HeliFuselage = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeliFuselage"));
	HeliFuselage->SetupAttachment(HeliRoot);
	HeliFuselage->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HeliFuselage->SetRelativeScale3D(FVector(5.2f, 1.9f, 1.8f));

	HeliTailBoom = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeliTailBoom"));
	HeliTailBoom->SetupAttachment(HeliRoot);
	HeliTailBoom->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HeliTailBoom->SetRelativeLocation(FVector(-410.0f, 0.0f, 35.0f));
	HeliTailBoom->SetRelativeScale3D(FVector(4.4f, 0.42f, 0.48f));

	HeliMainRotor = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeliMainRotor"));
	HeliMainRotor->SetupAttachment(HeliRoot);
	HeliMainRotor->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HeliMainRotor->SetRelativeLocation(FVector(0.0f, 0.0f, 135.0f));
	HeliMainRotor->SetRelativeScale3D(FVector(9.6f, 0.45f, 0.06f));

	HeliBambiBucket = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeliBambiBucket"));
	HeliBambiBucket->SetupAttachment(HeliRoot);
	HeliBambiBucket->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HeliBambiBucket->SetRelativeLocation(FVector(0.0f, 0.0f, -260.0f));
	HeliBambiBucket->SetRelativeScale3D(FVector(1.35f, 1.35f, 1.45f));
}

void AWildfireWindController::BeginPlay()
{
	Super::BeginPlay();
	BaseWindDirection = WindDirection.GetSafeNormal2D();
	if (BaseWindDirection.IsNearlyZero())
	{
		BaseWindDirection = FVector(1.0f, 0.25f, 0.0f).GetSafeNormal();
	}
	WindDirection = BaseWindDirection;
	CurrentWindSpeedKmH = BaseWindSpeedKmH;
	InitializeFireGrid();
	BuildHelicopterVisuals();

	// Sahnede henüz orman hayvanı yerleştirilmediyse otomatik olarak çeşitli orman sürüsü oluştur
	if (UWorld* World = GetWorld())
	{
		bool bHasAnimals = false;
		for (TActorIterator<AForestAnimalActor> It(World); It; ++It)
		{
			bHasAnimals = true;
			break;
		}
		if (!bHasAnimals)
		{
			const TArray<TPair<EForestAnimalSpecies, FVector>> Spawns = {
				{ EForestAnimalSpecies::Deer,   FVector(-820.0f, -240.0f, 0.0f) },
				{ EForestAnimalSpecies::Deer,   FVector( 380.0f, -420.0f, 0.0f) },
				{ EForestAnimalSpecies::Fox,    FVector(-520.0f,  260.0f, 0.0f) },
				{ EForestAnimalSpecies::Fox,    FVector( 240.0f, -150.0f, 0.0f) },
				{ EForestAnimalSpecies::Rabbit, FVector(-680.0f,  120.0f, 0.0f) },
				{ EForestAnimalSpecies::Rabbit, FVector(-260.0f, -260.0f, 0.0f) },
				{ EForestAnimalSpecies::Bird,   FVector(-450.0f,  -80.0f, 0.0f) },
				{ EForestAnimalSpecies::Bird,   FVector( 120.0f,  180.0f, 0.0f) }
			};
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			for (const auto& Item : Spawns)
			{
				const FVector Loc = GetActorLocation() + Item.Value;
				if (AForestAnimalActor* Animal = World->SpawnActor<AForestAnimalActor>(AForestAnimalActor::StaticClass(), Loc, FRotator::ZeroRotator, Params))
				{
					Animal->SetSpecies(Item.Key);
				}
			}
		}
	}
}

FIntPoint AWildfireWindController::WorldToGridCoord(const FVector& WorldPos) const
{
	const float CellSize = FMath::Max(100.0f, GridCellSizeCm);
	const FVector Rel = WorldPos - GetActorLocation();
	return FIntPoint(FMath::RoundToInt(Rel.X / CellSize), FMath::RoundToInt(Rel.Y / CellSize));
}

bool AWildfireWindController::FindReachableGround(const FVector& WorldLocation, FVector& OutGround) const
{
	const float BaseZ = GetActorLocation().Z;
	OutGround = FVector(WorldLocation.X, WorldLocation.Y, BaseZ);

	UWorld* World = GetWorld();
	if (!World)
	{
		return true;
	}

	const FVector TraceStart(WorldLocation.X, WorldLocation.Y, BaseZ + 1800.0f);
	const FVector TraceEnd(WorldLocation.X, WorldLocation.Y, BaseZ - 1200.0f);
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	// Yukarıdan aşağı in; zemin etiketi taşımayan her şeyi (ağaç, çadır, araç) atla
	for (int32 Attempt = 0; Attempt < 24; ++Attempt)
	{
		FHitResult Hit;
		if (!World->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_WorldStatic, Params))
		{
			break;
		}

		AActor* HitActor = Hit.GetActor();
		if (!HitActor)
		{
			break;
		}

		if (HitActor->ActorHasTag(GroundActorTag))
		{
			OutGround.Z = Hit.ImpactPoint.Z;
			return (OutGround.Z - BaseZ) <= MaxFireHeightCm;
		}

		Params.AddIgnoredActor(HitActor);
	}

	// Etiketli zemin yoksa bu aktörün kendi yüksekliği zemin kabul edilir
	return true;
}

bool AWildfireWindController::IsInsideFireArea(const FVector& WorldLocation) const
{
	return !FireArea.bIsValid || FireArea.IsInside(FVector2D(WorldLocation));
}

void AWildfireWindController::InitializeFireGrid()
{
	FireGrid.Empty();
	FireArea = FBox2D(ForceInit);
	for (TActorIterator<AFireActor> It(GetWorld()); It; ++It)
	{
		FireArea += FVector2D(It->GetActorLocation());
	}
	if (FireArea.bIsValid)
	{
		FireArea = FireArea.ExpandBy(FireAreaMarginCm);
	}
	const FVector Origin = GetActorLocation();
	const float CellSize = FMath::Max(100.0f, GridCellSizeCm);

	for (int32 GX = -GridHalfExtentCells; GX <= GridHalfExtentCells; ++GX)
	{
		for (int32 GY = -GridHalfExtentCells; GY <= GridHalfExtentCells; ++GY)
		{
			FWildfireGridCell Cell;
			Cell.Coord = FIntPoint(GX, GY);
			Cell.WorldCenter = Origin + FVector(GX * CellSize, GY * CellSize, 0.0f);

			// Gerçek arazi yüksekliğini (Z) örnekle — yokuş yukarı yangın fiziği (topografya) için!
			FVector GroundPoint = Cell.WorldCenter;
			Cell.bBurnable = IsInsideFireArea(Cell.WorldCenter) && FindReachableGround(Cell.WorldCenter, GroundPoint);
			Cell.WorldCenter.Z = GroundPoint.Z;

			// Dere yakını doğal olarak ıslak/çıplak zemin; diğer alanlar kuru çalı veya orman örtüsü
			const float DistToWater = FVector::Dist2D(Cell.WorldCenter, WaterSourceLocation);
			if (DistToWater < WaterRefillRadius * 1.15f)
			{
				Cell.FuelType = EWildfireGroundFuel::BareGround;
				Cell.Moisture = 0.85f;
			}
			else
			{
				const uint32 Hash = HashCombine(GetTypeHash(GX * 73), GetTypeHash(GY * 137));
				const int32 Roll = Hash % 10;
				if (Roll < 5)
				{
					Cell.FuelType = EWildfireGroundFuel::DryBrush;
				}
				else if (Roll < 8)
				{
					Cell.FuelType = EWildfireGroundFuel::ForestTrees;
				}
				else
				{
					Cell.FuelType = EWildfireGroundFuel::BareGround;
				}
			}

			FireGrid.Add(Cell.Coord, Cell);
		}
	}
}

void AWildfireWindController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!GetWorld()) return;

	// Sadece aktif oynanış sırasında çalış
	AFireMissionManager* Mgr = nullptr;
	for (TActorIterator<AFireMissionManager> It(GetWorld()); It; ++It)
	{
		Mgr = *It;
		break;
	}
	if (Mgr && Mgr->MissionStatus != EMissionStatus::InProgress)
	{
		return;
	}

	// Oyuncu olay yerine yaklaşınca asıl yayılmayı aç (bir kez açılır, bir daha kapanmaz)
	if (!bFullSpreadUnlocked)
	{
		const bool bHasPlayer = (UGameplayStatics::GetPlayerPawn(GetWorld(), 0) != nullptr);
		if (!Mgr || Mgr->bArrivedAtScene || (bHasPlayer && Mgr->GetDistanceToIncidentMeters() <= SpreadUnlockDistanceMeters))
		{
			bFullSpreadUnlocked = true;
		}
	}

	// 1. Dinamik rüzgâr yönü ve esintileri (gust)
	UpdateDynamicWind(DeltaTime);

	// 2. Grid tabanlı hafif yayılma simülasyonu (saniyede 2 kez — performans dostu)
	GridSimTimer += DeltaTime;
	if (GridSimTimer >= 0.5f)
	{
		// Varış öncesi sınır dolduysa hücreleri ısıtma; yoksa varışta hepsi aynı anda tutuşur
		if (bFullSpreadUnlocked || SpawnedWildfireCount < GetCurrentWildfireLimit())
		{
			UpdateFireGridSimulation(GridSimTimer);
		}
		GridSimTimer = 0.0f;
	}

	// 3. Rüzgâr yönünde doğrudan yayılma
	SpreadTimer -= DeltaTime;
	if (SpreadTimer <= 0.0f)
	{
		const float EffectiveWind = FMath::Max(0.30f, WindStrength * (bIsGustActive ? 1.45f : 1.0f));
		SpreadTimer = WindSpreadInterval / EffectiveWind;
		TryWindDrivenSpread();
	}

	// 4. Havada kıvılcım / kor (Ember) atlaması
	UpdateEmbers(DeltaTime);

	// 5. Yoğun dumanın rüzgâr yönünde savrulması ve görüş etkisi
	UpdateDownwindSmokeDrift(DeltaTime);

	// 6. Helikopter su atma desteği
	if (bEnableHelicopterSupport)
	{
		HeliTimer -= DeltaTime;
		if (HeliTimer <= 0.0f)
		{
			HeliTimer = HelicopterDropInterval;
			TriggerHelicopterWaterDrop();
		}
	}

	// 6b. 3D Helikopter uçuş ve Bambi Bucket su bırakma animasyonu
	UpdateHelicopterFlight(DeltaTime);

	// 7. Dere / hidrant su ikmal noktası (hem hortum hem araç deposu)
	CheckWaterSourceRefill(DeltaTime);
}

void AWildfireWindController::UpdateDynamicWind(float DeltaTime)
{
	WindTime += DeltaTime;

	// Yavaş sinüzoidal rüzgâr yönü değişimi
	const float ShiftDeg = FMath::Sin(WindTime * 0.08f) * WindShiftMaxDegrees
		+ FMath::Sin(WindTime * 0.21f) * (WindShiftMaxDegrees * 0.35f);
	WindDirection = BaseWindDirection.RotateAngleAxis(ShiftDeg, FVector::UpVector).GetSafeNormal2D();

	// Esinti (Gust) döngüsü
	if (bIsGustActive)
	{
		GustActiveRemaining -= DeltaTime;
		if (GustActiveRemaining <= 0.0f)
		{
			bIsGustActive = false;
			GustCooldown = FMath::FRandRange(GustIntervalSeconds * 0.7f, GustIntervalSeconds * 1.35f);
		}
	}
	else
	{
		GustCooldown -= DeltaTime;
		if (GustCooldown <= 0.0f)
		{
			bIsGustActive = true;
			GustActiveRemaining = FMath::FRandRange(GustDurationSeconds * 0.8f, GustDurationSeconds * 1.3f);
		}
	}

	const float TargetSpeed = BaseWindSpeedKmH * (bIsGustActive ? GustSpeedMultiplier : (0.88f + 0.22f * FMath::Sin(WindTime * 0.37f)));
	CurrentWindSpeedKmH = FMath::FInterpTo(CurrentWindSpeedKmH, TargetSpeed, DeltaTime, 2.2f);
	WindStrength = FMath::Clamp(CurrentWindSpeedKmH / 65.0f, 0.15f, 1.0f);
}

void AWildfireWindController::UpdateFireGridSimulation(float DeltaTime)
{
	UWorld* World = GetWorld();
	if (!World) return;

	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(World, 0);
	const FVector PlayerLoc = PlayerPawn ? PlayerPawn->GetActorLocation() : FVector::ZeroVector;
	const FVector WindDir2D = WindDirection.GetSafeNormal2D();

	// Aktif yangınları hücrelere işle ve uzak yangınlara performans LOD uygula
	for (TActorIterator<AFireActor> It(World); It; ++It)
	{
		AFireActor* Fire = *It;
		if (!Fire || Fire->IsExtinguished()) continue;

		const float DistToPlayer = FVector::Dist2D(PlayerLoc, Fire->GetActorLocation());
		const bool bFar = (DistToPlayer > SimplifiedFarDistanceCm);

		const FIntPoint FireCoord = WorldToGridCoord(Fire->GetActorLocation());
		if (FWildfireGridCell* CenterCell = FireGrid.Find(FireCoord))
		{
			CenterCell->bHasFire = true;
			CenterCell->bSimplifiedFar = bFar;
		}

		// Komşu 8 hücreye rüzgâr yönü ve yakıt türüne göre ısı aktar
		for (int32 DX = -1; DX <= 1; ++DX)
		{
			for (int32 DY = -1; DY <= 1; ++DY)
			{
				if (DX == 0 && DY == 0) continue;
				FWildfireGridCell* Neighbor = FireGrid.Find(FIntPoint(FireCoord.X + DX, FireCoord.Y + DY));
				if (!Neighbor || Neighbor->bHasFire || !Neighbor->bBurnable) continue;

				const FVector DirToNeighbor = FVector(static_cast<float>(DX), static_cast<float>(DY), 0.0f).GetSafeNormal();
				const float WindAlignment = FVector::DotProduct(WindDir2D, DirToNeighbor); // -1..+1
				const float WindFactor = (WindAlignment >= 0.0f)
					? FMath::Lerp(1.0f, DownwindSpreadMultiplier, WindAlignment * WindStrength)
					: FMath::Lerp(1.0f, UpwindSpreadMultiplier, -WindAlignment * WindStrength);

				// Yakıt katsayısı (kuru çalı çok hızlı, çıplak zemin yavaş, ıslak yangın hattı neredeyse durdurur)
				float FuelFactor = 1.0f;
				switch (Neighbor->FuelType)
				{
				case EWildfireGroundFuel::DryBrush:     FuelFactor = 1.65f; break;
				case EWildfireGroundFuel::ForestTrees:  FuelFactor = 1.25f; break;
				case EWildfireGroundFuel::BareGround:   FuelFactor = 0.25f; break;
				case EWildfireGroundFuel::WetFirebreak: FuelFactor = 0.08f; break;
				}

				// Arazi eğimi (topografya) katsayısı: Yokuş yukarı yangın 2.4 kata kadar daha hızlı tırmanır!
				const float CenterZ = Fire->GetActorLocation().Z;
				const float SlopeRise = (Neighbor->WorldCenter.Z - CenterZ) / FMath::Max(100.0f, GridCellSizeCm);
				const float SlopeFactor = (SlopeRise >= 0.0f)
					? FMath::Lerp(1.0f, UphillSlopeMaxMultiplier, FMath::Clamp(SlopeRise * 1.4f, 0.0f, 1.0f))
					: FMath::Lerp(1.0f, 0.55f, FMath::Clamp(-SlopeRise * 1.2f, 0.0f, 1.0f));

				const float MoistureDamp = FMath::Lerp(1.0f, 0.05f, FMath::Clamp(Neighbor->Moisture, 0.0f, 1.0f));
				const float HeatGain = 9.5f * Fire->GetIntensityRatio() * WindFactor * FuelFactor * SlopeFactor * MoistureDamp * DeltaTime;
				Neighbor->HeatAccum = FMath::Clamp(Neighbor->HeatAccum + HeatGain, 0.0f, 100.0f);

				// Islatılmış yangın hattı zamanla hafif kurur
				if (Neighbor->Moisture > 0.0f)
				{
					Neighbor->Moisture = FMath::Max(0.0f, Neighbor->Moisture - 0.008f * DeltaTime);
				}

				// Isı %100'e ulaşırsa yeni yangın odağı tutuşur!
				if (Neighbor->HeatAccum >= 100.0f && SpawnedWildfireCount < GetCurrentWildfireLimit())
				{
					// Süre sınırı yüzünden tutuşmadıysa hücre sıcak kalır ve sırası gelince yanar
					Neighbor->bHasFire = (IgniteWildfireSpot(Neighbor->WorldCenter, 54.0f) != nullptr);
				}
			}
		}
	}
}

void AWildfireWindController::UpdateEmbers(float DeltaTime)
{
	UWorld* World = GetWorld();
	if (!World) return;

	// 1. Periyodik olarak aktif bir yangından rüzgâr yönüne kor (ember) fırlat
	EmberTimer -= DeltaTime;
	if (EmberTimer <= 0.0f)
	{
		EmberTimer = EmberLaunchInterval / FMath::Max(0.4f, WindStrength * (bIsGustActive ? 1.5f : 1.0f));

		TArray<AFireActor*> ActiveFires;
		for (TActorIterator<AFireActor> It(World); It; ++It)
		{
			if (*It && !It->IsExtinguished() && It->CurrentIntensity > 45.0f)
			{
				ActiveFires.Add(*It);
			}
		}

		if (ActiveFires.Num() > 0)
		{
			AFireActor* Src = ActiveFires[FMath::RandRange(0, ActiveFires.Num() - 1)];
			const int32 BurstCount = bIsGustActive ? 6 : 3;
			for (int32 i = 0; i < BurstCount; ++i)
			{
				FAirborneEmber Ember;
				Ember.Location = Src->GetActorLocation() + FVector(FMath::FRandRange(-45.0f, 45.0f), FMath::FRandRange(-45.0f, 45.0f), 115.0f);
				const FVector WindVel = WindDirection.GetSafeNormal2D() * FMath::FRandRange(340.0f, 620.0f) * FMath::Max(0.45f, WindStrength);
				Ember.Velocity = WindVel + FVector(FMath::FRandRange(-75.0f, 75.0f), FMath::FRandRange(-75.0f, 75.0f), FMath::FRandRange(130.0f, 240.0f));
				Ember.LifeRemaining = FMath::FRandRange(2.4f, 4.4f);
				ActiveEmbers.Add(Ember);
			}

			// Oyuncu orman bölgesine yaklaştığında rüzgârla savrulan kıvılcımlar 2 hayvanı tutuşturup panik kaçışı ve yangın yayılımını başlatır!
			if (!bTriggeredArrivalAnimalIgnition)
			{
				if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(World, 0))
				{
					if (FVector::Dist2D(PlayerPawn->GetActorLocation(), Src->GetActorLocation()) < 3200.0f)
					{
						int32 IgnitedCount = 0;
						for (TActorIterator<AForestAnimalActor> AIt(World); AIt && IgnitedCount < 2; ++AIt)
						{
							if (*AIt && !AIt->bIsOnFire && AIt->AIState != EForestAnimalAIState::Dead && AIt->AIState != EForestAnimalAIState::Rescued && AIt->Species != EForestAnimalSpecies::Bird)
							{
								AIt->IgniteAnimal();
								IgnitedCount++;
							}
						}
						if (IgnitedCount > 0)
						{
							bTriggeredArrivalAnimalIgnition = true;
						}
					}
				}
			}
		}
	}

	// 2. Havadaki korları hareket ettir, çiz ve yere inince tutuşma + hayvan tutuşturma kontrolü yap
	for (int32 i = ActiveEmbers.Num() - 1; i >= 0; --i)
	{
		FAirborneEmber& Ember = ActiveEmbers[i];
		Ember.LifeRemaining -= DeltaTime;
		Ember.Velocity.Z -= 140.0f * DeltaTime; // Hafif yerçekimi (kor havada süzülür)
		Ember.Velocity += WindDirection.GetSafeNormal2D() * (65.0f * WindStrength * DeltaTime);
		Ember.Location += Ember.Velocity * DeltaTime;

		DrawDebugPoint(World, Ember.Location, 11.0f, FColor(255, 130, 20), false, 0.10f);

		const bool bLanded = (Ember.Location.Z <= GetActorLocation().Z + 25.0f) || (Ember.LifeRemaining <= 0.0f);
		if (bLanded)
		{
			// Kıvılcım yakındaki bir orman hayvanının üzerine düşerse hayvan tutuşup yanarak kaçar!
			for (TActorIterator<AForestAnimalActor> AIt(World); AIt; ++AIt)
			{
				if (*AIt && !AIt->bIsOnFire && AIt->AIState != EForestAnimalAIState::Dead && AIt->AIState != EForestAnimalAIState::Rescued)
				{
					if (FVector::Dist2D(AIt->GetActorLocation(), Ember.Location) < 190.0f)
					{
						AIt->IgniteAnimal();
						break;
					}
				}
			}

			const float Moisture = GetGroundMoistureAtLocation(Ember.Location);
			if (Moisture < 0.35f && SpawnedWildfireCount < GetCurrentWildfireLimit() && FMath::FRand() < EmberIgnitionChance)
			{
				const FVector GroundSpot(Ember.Location.X, Ember.Location.Y, GetActorLocation().Z);
				if (IgniteWildfireSpot(GroundSpot, 52.0f))
				{
				}
			}
			ActiveEmbers.RemoveAtSwap(i);
		}
	}
}

void AWildfireWindController::UpdateDownwindSmokeDrift(float DeltaTime)
{
	UWorld* World = GetWorld();
	if (!World) return;

	const FVector WindDir2D = WindDirection.GetSafeNormal2D();
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(World, 0);
	const FVector PlayerLoc = PlayerPawn ? PlayerPawn->GetActorLocation() : FVector::ZeroVector;

	float MaxSmokeHit = 0.0f;
	for (TActorIterator<AFireActor> It(World); It; ++It)
	{
		AFireActor* Fire = *It;
		if (!Fire || Fire->IsExtinguished()) continue;

		// Duman Niagara bileşenini rüzgâr yönünde hafifçe savur
		if (Fire->SmokeNiagaraComponent)
		{
			const FVector DriftOffset = WindDir2D * (140.0f * WindStrength * Fire->GetIntensityRatio());
			Fire->SmokeNiagaraComponent->SetRelativeLocation(FVector(DriftOffset.X, DriftOffset.Y, 210.0f));
		}

		// Oyuncu yangının rüzgâr altı tarafındaysa görüş düşer ve duman uyarısı tetiklenir
		const FVector FireToPlayer = PlayerLoc - Fire->GetActorLocation();
		const float Dist = FireToPlayer.Size2D();
		if (Dist > 60.0f && Dist < 1600.0f)
		{
			const float Align = FVector::DotProduct(WindDir2D, FireToPlayer.GetSafeNormal2D());
			if (Align > 0.45f)
			{
				const float Hit = Align * (1.0f - Dist / 1600.0f) * Fire->GetIntensityRatio() * WindStrength;
				MaxSmokeHit = FMath::Max(MaxSmokeHit, Hit);
			}
		}
	}

	DownwindSmokeVisibilityPenalty = FMath::FInterpTo(DownwindSmokeVisibilityPenalty, FMath::Clamp(MaxSmokeHit, 0.0f, 1.0f), DeltaTime, 2.0f);

	if (AFirefighterCharacter* FF = Cast<AFirefighterCharacter>(PlayerPawn))
	{
		if (DownwindSmokeVisibilityPenalty > 0.28f)
		{
			FF->SetInSmokeZone(true);
		}
	}
}

void AWildfireWindController::WetGroundAtLocation(const FVector& WorldLocation, float WetAmount, float RadiusCm)
{
	const FIntPoint CenterCoord = WorldToGridCoord(WorldLocation);
	const int32 CellSpan = FMath::Max(1, FMath::CeilToInt(RadiusCm / FMath::Max(100.0f, GridCellSizeCm)));

	for (int32 DX = -CellSpan; DX <= CellSpan; ++DX)
	{
		for (int32 DY = -CellSpan; DY <= CellSpan; ++DY)
		{
			FWildfireGridCell* Cell = FireGrid.Find(FIntPoint(CenterCoord.X + DX, CenterCoord.Y + DY));
			if (!Cell) continue;

			if (FVector::Dist2D(Cell->WorldCenter, WorldLocation) <= RadiusCm)
			{
				const bool bWasFirebreak = (Cell->FuelType == EWildfireGroundFuel::WetFirebreak);
				Cell->Moisture = FMath::Clamp(Cell->Moisture + WetAmount, 0.0f, 1.0f);
				Cell->HeatAccum = FMath::Max(0.0f, Cell->HeatAccum - 40.0f * WetAmount);
				if (Cell->Moisture >= 0.55f)
				{
					Cell->FuelType = EWildfireGroundFuel::WetFirebreak;
					if (!bWasFirebreak)
					{
						WettedFirebreakCellCount++;
					}
				}
			}
		}
	}

	// Islaklık decali artık FireExtinguisher ve helikopter tarafından gerçek PBR decal olarak bırakılır (debug çember kaldırıldı)
}

float AWildfireWindController::GetGroundMoistureAtLocation(const FVector& WorldLocation) const
{
	if (const FWildfireGridCell* Cell = FireGrid.Find(WorldToGridCoord(WorldLocation)))
	{
		return Cell->Moisture;
	}
	return 0.0f;
}

AFireActor* AWildfireWindController::IgniteWildfireSpot(const FVector& WorldLocation, float InitialIntensity)
{
	UWorld* World = GetWorld();
	if (!World || SpawnedWildfireCount >= GetCurrentWildfireLimit())
	{
		return nullptr;
	}

	// Yangınlar bir anda çoğalmasın: iki yeni odak arasında en az süre bırak
	if (World->GetTimeSeconds() - LastWildfireSpawnTime < MinSecondsBetweenNewFires)
	{
		return nullptr;
	}

	// Yangını gerçek zemine oturt; hortumun yetişemeyeceği yükseklikte yangın başlatma
	FVector SpawnLocation;
	if (!IsInsideFireArea(WorldLocation) || !FindReachableGround(WorldLocation, SpawnLocation))
	{
		return nullptr;
	}

	// Kayanın, çadırın veya binanın içinde yangın başlamasın: oyuncu oraya ulaşamaz
	TArray<FOverlapResult> Blockers;
	World->OverlapMultiByObjectType(Blockers, SpawnLocation + FVector(0.0f, 0.0f, 100.0f), FQuat::Identity,
		FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionShape::MakeSphere(55.0f));
	for (const FOverlapResult& Blocker : Blockers)
	{
		const UPrimitiveComponent* Part = Blocker.GetComponent();
		if (Part && Part->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block && Blocker.GetActor() && !Blocker.GetActor()->ActorHasTag(GroundActorTag))
		{
			return nullptr;
		}
	}
	SpawnLocation.Z += 20.0f;

	// Çok yakında zaten aktif yangın varsa tekrar oluşturma
	for (TActorIterator<AFireActor> It(World); It; ++It)
	{
		if (*It && !It->IsExtinguished() && FVector::Dist2D(It->GetActorLocation(), SpawnLocation) < 165.0f)
		{
			return nullptr;
		}
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AFireActor* NewFire = World->SpawnActor<AFireActor>(AFireActor::StaticClass(), SpawnLocation, FRotator::ZeroRotator, Params))
	{
		NewFire->FireClass = EFireClass::ClassA_Solid;
		NewFire->CurrentIntensity = InitialIntensity;
		NewFire->SetFireStage(EFireStage::Growth);
		SpawnedWildfireCount++;
		LastWildfireSpawnTime = World->GetTimeSeconds();

		for (TActorIterator<AFireMissionManager> It(World); It; ++It)
		{
			It->RegisterFireActor(NewFire);
			break;
		}
		return NewFire;
	}
	return nullptr;
}

FString AWildfireWindController::GetWindCompassLabel() const
{
	const FVector Dir = WindDirection.GetSafeNormal2D();
	float AngleDeg = FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X));
	if (AngleDeg < 0.0f) AngleDeg += 360.0f;

	static const TCHAR* Labels[8] = { TEXT("D"), TEXT("GD"), TEXT("G"), TEXT("GB"), TEXT("B"), TEXT("KB"), TEXT("K"), TEXT("KD") };
	const int32 Idx = FMath::RoundToInt(AngleDeg / 45.0f) % 8;
	return FString(Labels[Idx]);
}

int32 AWildfireWindController::GetCurrentWildfireLimit() const
{
	return bFullSpreadUnlocked ? MaxExtraWildfires : FMath::Min(MaxWildfiresBeforeArrival, MaxExtraWildfires);
}

void AWildfireWindController::TryWindDrivenSpread()
{
	if (SpawnedWildfireCount >= GetCurrentWildfireLimit() || !GetWorld())
	{
		return;
	}

	TArray<AFireActor*> ActiveFires;
	for (TActorIterator<AFireActor> It(GetWorld()); It; ++It)
	{
		if (*It && !It->IsExtinguished() && It->CurrentIntensity > 55.0f)
		{
			ActiveFires.Add(*It);
		}
	}

	if (ActiveFires.Num() == 0) return;

	AFireActor* SourceFire = ActiveFires[FMath::RandRange(0, ActiveFires.Num() - 1)];
	const FVector WindDir = WindDirection.GetSafeNormal2D();
	const FVector SpreadOffset = WindDir * FMath::FRandRange(260.0f, 460.0f) + FVector(FMath::FRandRange(-90.0f, 90.0f), FMath::FRandRange(-90.0f, 90.0f), 0.0f);
	const FVector NewLoc = SourceFire->GetActorLocation() + SpreadOffset;

	// Hedef nokta oyuncu tarafından ıslatılıp yangın hattı açıldıysa yayılmayı engelle!
	if (GetGroundMoistureAtLocation(NewLoc) >= 0.50f)
	{
		return;
	}

	IgniteWildfireSpot(NewLoc, 60.0f);
}

void AWildfireWindController::BuildHelicopterVisuals()
{
	UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* CylMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	auto MakeMat = [&](const FLinearColor& Col) -> UMaterialInstanceDynamic*
	{
		if (!BaseMat) return nullptr;
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(BaseMat, this);
		if (M) M->SetVectorParameterValue(TEXT("Color"), Col);
		return M;
	};

	UMaterialInstanceDynamic* RedMat = MakeMat(FLinearColor(0.88f, 0.08f, 0.05f, 1.0f));
	UMaterialInstanceDynamic* WhiteMat = MakeMat(FLinearColor(0.95f, 0.96f, 0.98f, 1.0f));
	UMaterialInstanceDynamic* DarkMat = MakeMat(FLinearColor(0.06f, 0.07f, 0.09f, 1.0f));
	UMaterialInstanceDynamic* BucketMat = MakeMat(FLinearColor(0.98f, 0.55f, 0.04f, 1.0f));

	// Gerçekçi helikopter bulunursa kutu gövde hiç kurulmaz
	USkeletalMesh* RealHeli = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Fab/AgustaWestland_AW101_Animated/AW101_FBX.AW101_FBX"));
	if (HeliRealMesh && RealHeli)
	{
		HeliRealMesh->SetSkeletalMeshAsset(RealHeli);
		if (UAnimSequence* RotorAnim = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Fab/AgustaWestland_AW101_Animated/AW101_FBX_Anim.AW101_FBX_Anim")))
		{
			HeliRealMesh->PlayAnimation(RotorAnim, true);
		}
		if (HeliBambiBucket && CylMesh)
		{
			HeliBambiBucket->SetStaticMesh(CylMesh);
			HeliBambiBucket->SetRelativeLocation(FVector(0.0f, 0.0f, -800.0f)); // Kova gövdenin altında asılı
			if (BucketMat) HeliBambiBucket->SetMaterial(0, BucketMat);
		}
		if (HeliRoot) HeliRoot->SetVisibility(false, true);
		return;
	}

	if (HeliFuselage && CubeMesh) { HeliFuselage->SetStaticMesh(CubeMesh); if (RedMat) HeliFuselage->SetMaterial(0, RedMat); }
	if (HeliTailBoom && CubeMesh) { HeliTailBoom->SetStaticMesh(CubeMesh); if (WhiteMat) HeliTailBoom->SetMaterial(0, WhiteMat); }
	if (HeliMainRotor && CubeMesh) { HeliMainRotor->SetStaticMesh(CubeMesh); if (DarkMat) HeliMainRotor->SetMaterial(0, DarkMat); }
	if (HeliBambiBucket && CylMesh) { HeliBambiBucket->SetStaticMesh(CylMesh); if (BucketMat) HeliBambiBucket->SetMaterial(0, BucketMat); }

	if (HeliRoot) HeliRoot->SetVisibility(false, true);
}

void AWildfireWindController::TriggerHelicopterWaterDrop()
{
	if (!GetWorld() || bHeliPassActive) return;

	AFireActor* StrongestFire = nullptr;
	float BestInt = 0.0f;
	for (TActorIterator<AFireActor> It(GetWorld()); It; ++It)
	{
		if (*It && !It->IsExtinguished() && It->CurrentIntensity > BestInt)
		{
			BestInt = It->CurrentIntensity;
			StrongestFire = *It;
		}
	}
	if (!StrongestFire) return;

	// 3D Helikopter uçuş rotasını belirle: sıcak odağın 1100 cm üzerinden süzülerek geçip Bambi Bucket'ı boşaltır!
	HeliDropTarget = StrongestFire->GetActorLocation();
	const FVector FlightDir = WindDirection.GetSafeNormal2D().IsNearlyZero() ? FVector(1.0f, 0.0f, 0.0f) : WindDirection.GetSafeNormal2D();
	const float FlightAlt = HeliDropTarget.Z + 1080.0f;
	HeliStartLoc = FVector(HeliDropTarget.X, HeliDropTarget.Y, FlightAlt) - FlightDir * 4200.0f;
	HeliEndLoc = FVector(HeliDropTarget.X, HeliDropTarget.Y, FlightAlt) + FlightDir * 4200.0f;
	HeliPassAlpha = 0.0f;
	bHeliPassActive = true;
	bHeliDroppedWater = false;

	if (HeliRoot)
	{
		HeliRoot->SetWorldLocation(HeliStartLoc);
		HeliRoot->SetWorldRotation(FlightDir.Rotation());
		HeliRoot->SetVisibility(true, true);
	}
}

void AWildfireWindController::UpdateHelicopterFlight(float DeltaTime)
{
	if (!bHeliPassActive || !HeliRoot)
	{
		if (HeliAudio.IsValid())
		{
			HeliAudio->FadeOut(1.0f, 0.0f);
			HeliAudio.Reset();
		}
		return;
	}
	if (!HeliAudio.IsValid())
	{
		HeliAudio = UGameplayStatics::SpawnSoundAttached(UFireAudioHelper::GetHelicopterSound(), HeliRoot, NAME_None, FVector::ZeroVector, EAttachLocation::KeepRelativeOffset, true, 0.9f * UFireAudioHelper::GetEffectiveVolume());
	}

	// 6.5 saniyelik alçak irtifa su döküm geçişi
	HeliPassAlpha += DeltaTime / 6.5f;
	const FVector CurPos = FMath::Lerp(HeliStartLoc, HeliEndLoc, FMath::Clamp(HeliPassAlpha, 0.0f, 1.0f));
	const FVector FlightDir = (HeliEndLoc - HeliStartLoc).GetSafeNormal();
	FRotator FlightRot = FlightDir.Rotation();
	FlightRot.Pitch = -8.0f; // Hafif ileri burun eğimi

	HeliRoot->SetWorldLocation(CurPos);
	HeliRoot->SetWorldRotation(FlightRot);

	// Ana rotor hızlı dönüş animasyonu
	if (HeliMainRotor)
	{
		HeliMainRotor->AddRelativeRotation(FRotator(0.0f, 1080.0f * DeltaTime, 0.0f));
	}

	// Tam hedef üstünden geçerken (Alpha >= 0.48) Bambi Bucket su dökümünü başlat!
	if (!bHeliDroppedWater && HeliPassAlpha >= 0.48f)
	{
		bHeliDroppedWater = true;
		ExecuteHelicopterWaterRelease();
	}

	if (HeliPassAlpha >= 1.0f)
	{
		bHeliPassActive = false;
		HeliRoot->SetVisibility(false, true);
	}
}

void AWildfireWindController::ExecuteHelicopterWaterRelease()
{
	if (!GetWorld()) return;

	UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetFireWhooshSound(), HeliDropTarget + FVector(0, 0, 300.0f), 1.1f * UFireAudioHelper::GetEffectiveVolume(), 0.72f);

	// Gerçek Niagara Su Perdesi + Buhar + Islak Zemin Decali (DrawDebugSphere tamamen kaldırıldı!)
	// Su kütlesi ve ardından yükselen buhar; ikisi de kısa süre sonra kendiliğinden biter
	TArray<TWeakObjectPtr<UNiagaraComponent>> DropEffects;
	if (UNiagaraSystem* SplashSys = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FireSimulation/VFX/DumanYanik/NS_SuSicrama.NS_SuSicrama")))
	{
		for (int32 i = 0; i < 6; ++i)
		{
			const FVector P = HeliDropTarget + FVector(FMath::FRandRange(-260.0f, 260.0f), FMath::FRandRange(-260.0f, 260.0f), FMath::FRandRange(60.0f, 420.0f));
			DropEffects.Add(UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), SplashSys, P, FRotator(180.0f, 0.0f, 0.0f), FVector(3.0f), true, true));
		}
	}
	if (UNiagaraSystem* SteamSys = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FireSimulation/VFX/DumanYanik/NS_Duman.NS_Duman")))
	{
		if (UNiagaraComponent* Steam = UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), SteamSys, HeliDropTarget + FVector(0, 0, 50.0f), FRotator::ZeroRotator, FVector(4.0f), true, true))
		{
			Steam->SetVariableLinearColor(TEXT("DumanRengi"), FLinearColor(0.8f, 0.82f, 0.85f, 0.5f));
			Steam->SetVariableFloat(TEXT("DumanHizi"), 14.0f);
			Steam->SetVariableFloat(TEXT("DumanOmruEnAz"), 2.0f);
			Steam->SetVariableFloat(TEXT("DumanOmruEnCok"), 3.5f);
			DropEffects.Add(Steam);
		}
	}
	FTimerHandle DropEffectTimer;
	GetWorld()->GetTimerManager().SetTimer(DropEffectTimer, [DropEffects]()
	{
		for (const TWeakObjectPtr<UNiagaraComponent>& Effect : DropEffects)
		{
			if (Effect.IsValid())
			{
				Effect->Deactivate();
			}
		}
	}, 1.8f, false);
	if (UMaterialInterface* WetMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FireSimulation/Materials/M_Decal_WetPuddle.M_Decal_WetPuddle")))
	{
		FActorSpawnParameters DParams;
		DParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ADecalActor* Decal = GetWorld()->SpawnActor<ADecalActor>(HeliDropTarget + FVector(0, 0, 10.0f), FRotator(-90.0f, 0.0f, 0.0f), DParams))
		{
			Decal->SetDecalMaterial(WetMat);
			if (Decal->GetDecal())
			{
				Decal->GetDecal()->DecalSize = FVector(120.0f, 420.0f, 420.0f);
				Decal->GetDecal()->SetFadeOut(25.0f, 12.0f, true);
			}
			Decal->SetLifeSpan(38.0f);
		}
	}

	WetGroundAtLocation(HeliDropTarget, 0.90f, 520.0f);

	for (TActorIterator<AFireActor> It(GetWorld()); It; ++It)
	{
		if (*It && !It->IsExtinguished() && FVector::Dist2D(It->GetActorLocation(), HeliDropTarget) < 520.0f)
		{
			It->ApplyExtinguishAgent(EExtinguisherAgentType::Water, 68.0f, 1.0f);
		}
	}
}

void AWildfireWindController::CheckWaterSourceRefill(float DeltaTime)
{
	UWorld* World = GetWorld();
	if (!World) return;

	AFirefighterCharacter* FF = Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
	if (FF && FF->EquippedExtinguisher)
	{
		const float Dist = FVector::Dist2D(FF->GetActorLocation(), WaterSourceLocation);
		if (Dist <= WaterRefillRadius && FF->EquippedExtinguisher->CurrentCapacity < FF->EquippedExtinguisher->MaxCapacity)
		{
			FF->EquippedExtinguisher->Refill(95.0f * DeltaTime);
		}
	}

	// İtfaiye aracı da dere/hidrant yakınına park edildiyse tankını doldur
	for (TActorIterator<AFireTruckVehicle> It(World); It; ++It)
	{
		if (FVector::Dist2D(It->GetActorLocation(), WaterSourceLocation) <= WaterRefillRadius * 1.4f)
		{
			if (It->CurrentWaterTankLiters < It->MaxWaterTankLiters)
			{
				It->CurrentWaterTankLiters = FMath::Min(It->MaxWaterTankLiters, It->CurrentWaterTankLiters + 140.0f * DeltaTime);
			}
		}
	}
}
