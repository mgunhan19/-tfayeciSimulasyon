// Copyright Epic Games, Inc. All Rights Reserved.

#include "FireActor.h"
#include "FireClassificationDataAsset.h"
#include "FireMissionManager.h"
#include "FirefighterCharacter.h"
#include "FlammableComponent.h"
#include "FireExtinguisher.h"
#include "FireAudioHelper.h"
#include "EngineUtils.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/AudioComponent.h"
#include "Components/DecalComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/OverlapResult.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"

AFireActor::AFireActor()
{
	PrimaryActorTick.bCanEverTick = true;

	BaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BaseMesh"));
	RootComponent = BaseMesh;
	BaseMesh->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	BaseMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	BaseMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));
	InteractionSphere->SetupAttachment(RootComponent);
	InteractionSphere->SetSphereRadius(150.0f);
	InteractionSphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	InteractionSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractionSphere->SetCollisionResponseToAllChannels(ECR_Overlap);
	InteractionSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	// 1. Ana Hacimsel Alev Niagara bileşeni (Niagara Fluids 3D Gas Fire)
	FireNiagaraComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("FireNiagaraComponent"));
	FireNiagaraComponent->SetupAttachment(RootComponent);
	FireNiagaraComponent->bAutoActivate = true;

	// 1b. İkincil yüzey alevi (tek blok görünümü kırmak için ofsetli ikinci alev dili)
	SecondaryFlameNiagaraComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("SecondaryFlameNiagaraComponent"));
	SecondaryFlameNiagaraComponent->SetupAttachment(RootComponent);
	SecondaryFlameNiagaraComponent->SetRelativeLocation(FVector(28.0f, -22.0f, 4.0f));
	SecondaryFlameNiagaraComponent->SetRelativeScale3D(FVector(0.62f));
	SecondaryFlameNiagaraComponent->bAutoActivate = true;

	// 2. Kıvılcım ve kor Niagara bileşeni
	SparksNiagaraComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("SparksNiagaraComponent"));
	SparksNiagaraComponent->SetupAttachment(RootComponent);
	SparksNiagaraComponent->bAutoActivate = true;

	// 3. Tavanda biriken siyah sprite dumanı kaldırıldı (devre dışı)
	SmokeNiagaraComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("SmokeNiagaraComponent"));
	SmokeNiagaraComponent->SetupAttachment(RootComponent);
	SmokeNiagaraComponent->bAutoActivate = false;
	SmokeNiagaraComponent->SetVisibility(false);

	// 4. Su sıcak aleve değince yükselen beyaz sıcak buhar patlaması (Steam Conversion)
	SteamNiagaraComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("SteamNiagaraComponent"));
	SteamNiagaraComponent->SetupAttachment(RootComponent);
	SteamNiagaraComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 35.0f));
	SteamNiagaraComponent->SetRelativeScale3D(FVector(1.35f));
	SteamNiagaraComponent->bAutoActivate = false;

	// 5. Köz / soğutma (Smoldering) evresi kor ve ince duman
	SmolderNiagaraComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("SmolderNiagaraComponent"));
	SmolderNiagaraComponent->SetupAttachment(RootComponent);
	SmolderNiagaraComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 12.0f));
	SmolderNiagaraComponent->SetRelativeScale3D(FVector(0.65f));
	SmolderNiagaraComponent->bAutoActivate = false;

	// 6. Zemin yanık izi decali kaldırıldı (odadaki siyah kare görünümünü önlemek için devre dışı)
	ScorchEmberDecal = CreateDefaultSubobject<UDecalComponent>(TEXT("ScorchEmberDecal"));
	ScorchEmberDecal->SetupAttachment(RootComponent);
	ScorchEmberDecal->SetRelativeLocation(FVector(0.0f, 0.0f, 5.0f));
	ScorchEmberDecal->SetRelativeRotation(FRotator(-90.0f, 0.0f, 0.0f));
	ScorchEmberDecal->DecalSize = FVector(65.0f, 145.0f, 145.0f);
	ScorchEmberDecal->SetFadeScreenSize(0.001f);
	ScorchEmberDecal->SetVisibility(false);
	ScorchEmberDecal->SetHiddenInGame(true);

	// Dinamik alev ışığı (Fiziksel Candelas, gerçekçi gölge, sıcak turuncu-altın duvar aydınlatması)
	FireLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("FireLight"));
	FireLight->SetupAttachment(RootComponent);
	FireLight->SetRelativeLocation(FVector(0.0f, 0.0f, 75.0f));
	FireLight->SetLightColor(FLinearColor(1.0f, 0.42f, 0.08f));
	FireLight->IntensityUnits = ELightUnits::Candelas;
	FireLight->bUseInverseSquaredFalloff = true;
	FireLight->Intensity = 55.0f;
	FireLight->AttenuationRadius = 700.0f;
	FireLight->SetCastShadows(true);
	FireLight->VolumetricScatteringIntensity = 1.1f;
	FireLight->SourceRadius = 18.0f;
	FireLight->SoftSourceRadius = 35.0f;

	FireAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("FireAudio"));
	FireAudio->SetupAttachment(RootComponent);
	FireAudio->bAutoActivate = false;

	CrackleAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("CrackleAudio"));
	CrackleAudio->SetupAttachment(RootComponent);
	CrackleAudio->bAutoActivate = false;

	SizzleAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("SizzleAudio"));
	SizzleAudio->SetupAttachment(RootComponent);
	SizzleAudio->bAutoActivate = false;
}

void AFireActor::BeginPlay()
{
	Super::BeginPlay();

	// Her yangın aktörü kendi fazıyla ve mikro perde farkıyla çalışsın (faz çakışmasını önler)
	FlickerTime = FMath::FRandRange(0.0f, 100.0f);
	PitchSeedOffset = FMath::FRandRange(-0.06f, 0.06f);
	PopBurstTimer = FMath::FRandRange(PopBurstMinInterval, PopBurstMaxInterval);

	// Başlangıç evresini ve şiddetini ayarla
	FireStage = InitialStage;
	if (FireState != EFireState::Extinguished)
	{
		switch (InitialStage)
		{
		case EFireStage::Incipient:
			CurrentIntensity = FMath::Clamp(CurrentIntensity, 10.0f, GrowthStageThreshold - 1.0f);
			break;
		case EFireStage::Growth:
			CurrentIntensity = FMath::Clamp(CurrentIntensity, GrowthStageThreshold, FullyDevelopedThreshold - 1.0f);
			break;
		case EFireStage::FullyDeveloped:
			CurrentIntensity = FMath::Clamp(CurrentIntensity, FullyDevelopedThreshold, MaxIntensity);
			break;
		case EFireStage::Decay:
			CurrentFuel = FMath::Min(CurrentFuel, MaxFuel * (DecayFuelThresholdPercent / 100.0f));
			break;
		}
	}

	DetectCeilingHeight();
	InitializeNiagaraSystems();

	if (FireAudio)
	{
		UFireAudioHelper::ConfigureAudioComponent(FireAudio, EFireAudioCategory::Fire);
		FireAudio->SetSound(UFireAudioHelper::GetFireRumbleSound());
		FireAudio->SetVolumeMultiplier(0.0f);
	}

	if (CrackleAudio)
	{
		UFireAudioHelper::ConfigureAudioComponent(CrackleAudio, EFireAudioCategory::Fire);
		CrackleAudio->SetSound(UFireAudioHelper::GetFireCrackleSound());
		CrackleAudio->SetVolumeMultiplier(0.0f);
	}

	if (SizzleAudio)
	{
		UFireAudioHelper::ConfigureAudioComponent(SizzleAudio, EFireAudioCategory::Fire);
		SizzleAudio->SetSound(UFireAudioHelper::GetFireSizzleSound());
		SizzleAudio->SetVolumeMultiplier(0.0f);
	}

	if (bCanSpread && SpreadInterval > 0.0f)
	{
		GetWorldTimerManager().SetTimer(SpreadTimerHandle, this, &AFireActor::AttemptSpreadFire, SpreadInterval, true);
	}

	UpdateVisualsAndSound();
}

void AFireActor::InitializeNiagaraSystems()
{
	// 1. Birincil 360° Blazing Blackbody HDR Alev (M_PhotorealFire: 3400K Blackbody + 3D Türbülans + DepthFade)
	if (!FlameNiagaraAsset)
	{
		if (bUseVolumetricFluids)
		{
			FlameNiagaraAsset = LoadObject<UNiagaraSystem>(nullptr, TEXT("/NiagaraFluids/Templates/Gas/3D/Systems/Grid3D_Gas_Fire.Grid3D_Gas_Fire"));
		}
		if (!FlameNiagaraAsset)
		{
			FlameNiagaraAsset = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FireSimulation/VFX/NS_Fire_Flame.NS_Fire_Flame"));
		}
	}

	// İkincil alev katmanı: siyah duman üreten Grid2D_Gas_SmokeFire yerine temiz alev varlığı kullanılır
	if (!FarLODFlameAsset)
	{
		FarLODFlameAsset = FlameNiagaraAsset;
	}

	if (!SparksNiagaraAsset)
	{
		SparksNiagaraAsset = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FireSimulation/VFX/NS_Fire_Sparks.NS_Fire_Sparks"));
	}

	if (FireNiagaraComponent && FlameNiagaraAsset)
	{
		FireNiagaraComponent->SetAsset(FlameNiagaraAsset);
		FireNiagaraComponent->Activate(true);
	}

	if (SecondaryFlameNiagaraComponent && FarLODFlameAsset)
	{
		// Yüzey yayılımı için rastgele ofsetli ikincil alev dili
		SecondaryFlameNiagaraComponent->SetRelativeLocation(FVector(FMath::FRandRange(-32.0f, 32.0f), FMath::FRandRange(-32.0f, 32.0f), 4.0f));
		SecondaryFlameNiagaraComponent->SetAsset(FarLODFlameAsset);
		SecondaryFlameNiagaraComponent->Activate(true);
	}

	if (SparksNiagaraComponent && SparksNiagaraAsset)
	{
		SparksNiagaraComponent->SetAsset(SparksNiagaraAsset);
		SparksNiagaraComponent->Activate(true);
	}

	if (SmokeNiagaraComponent)
	{
		SmokeNiagaraComponent->DeactivateImmediate();
		SmokeNiagaraComponent->SetAsset(nullptr);
		SmokeNiagaraComponent->SetVisibility(false);
		SmokeNiagaraComponent->SetHiddenInGame(true);
	}

	// Buhar, köz dumanı ve kalıcı 2D gaz dumanı (Backdraft Grid2D) parçacıkları kaldırıldı
	if (SteamNiagaraComponent)
	{
		SteamNiagaraComponent->DeactivateImmediate();
		SteamNiagaraComponent->SetAsset(nullptr);
		SteamNiagaraComponent->SetVisibility(false);
		SteamNiagaraComponent->SetHiddenInGame(true);
	}
	BackdraftNiagaraAsset = nullptr;
	if (SmolderNiagaraComponent)
	{
		SmolderNiagaraComponent->DeactivateImmediate();
		SmolderNiagaraComponent->SetAsset(nullptr);
		SmolderNiagaraComponent->SetVisibility(false);
		SmolderNiagaraComponent->SetHiddenInGame(true);
	}

	// Kapalı iç mekan odası otomatik algılama: yakınında kapalı bir kapı varsa Backdraft oksijen dinamiğini etkinleştir
	if (!bIsEnclosedRoom && GetWorld() && DetectedCeilingOffset < 420.0f)
	{
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			AActor* Candidate = *It;
			if (!Candidate || Candidate->IsHidden()) continue;
#if WITH_EDITOR
			const FString Lbl = Candidate->GetActorLabel();
#else
			const FString Lbl = Candidate->GetName();
#endif
			if (Lbl.Contains(TEXT("Door"), ESearchCase::IgnoreCase) && !Lbl.Contains(TEXT("Doorway"), ESearchCase::IgnoreCase))
			{
				if (FVector::Dist(Candidate->GetActorLocation(), GetActorLocation()) < 580.0f)
				{
					bIsEnclosedRoom = true;
					RoomOxygenLevel = FMath::Min(RoomOxygenLevel, 46.0f);
					break;
				}
			}
		}
	}

	if (ScorchEmberDecal)
	{
		ScorchEmberDecal->SetDecalMaterial(nullptr);
		ScorchEmberDecal->SetVisibility(false);
		ScorchEmberDecal->SetHiddenInGame(true);
		ScorchDecalDynMat = nullptr;
	}

	if (FireLight)
	{
		FireLight->IntensityUnits = ELightUnits::Candelas;
		FireLight->bUseInverseSquaredFalloff = true;
		FireLight->SetCastShadows(bCastFireShadows);
	}
}

void AFireActor::DetectCeilingHeight()
{
	DetectedCeilingOffset = DefaultCeilingHeight;
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FHitResult HitResult;
	const FVector Start = GetActorLocation() + FVector(0.0f, 0.0f, 30.0f);
	const FVector End = Start + FVector(0.0f, 0.0f, 600.0f);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	if (World->LineTraceSingleByChannel(HitResult, Start, End, ECC_Visibility, QueryParams))
	{
		// Tavanın 25 cm altına birikme yüksekliğini ayarla
		DetectedCeilingOffset = FMath::Clamp(HitResult.Distance + 5.0f, 90.0f, 550.0f);
	}
}

void AFireActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (WrongAgentFeedbackCooldown > 0.0f)
	{
		WrongAgentFeedbackCooldown -= DeltaTime;
	}

	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
	const float DistToPlayer = PlayerPawn ? FVector::Dist(PlayerPawn->GetActorLocation(), GetActorLocation()) : 100000.0f;

	UpdateDynamicAudio(DeltaTime, DistToPlayer);
	UpdateScorchAndSmolder(DeltaTime, DistToPlayer);

	if (FireState == EFireState::Active || FireState == EFireState::Extinguishing)
	{
		// Söndürme teması kesildiyse tekrar aktif yanma durumuna dön
		TimeSinceExtinguishHit += DeltaTime;
		if (FireState == EFireState::Extinguishing && TimeSinceExtinguishHit > 0.35f)
		{
			FireState = EFireState::Active;
			if (SizzleAudio && SizzleAudio->IsPlaying())
			{
				SizzleAudio->Stop();
			}
		}

		// Evre ve yakıt gelişimi
		UpdateFireStageAndFuel(DeltaTime);

		// Aktif yanarken kor/köz sıcaklığını besle
		EmberHeatCelsius = FMath::Lerp(EmberHeatCelsius, FMath::Clamp(TemperatureCelsius * 0.45f, 160.0f, 320.0f), DeltaTime * 0.6f);

		// Yakındaki yanıcı mobilyalara ısı aktarımı (saniyede 4 kez)
		if (bCanSpread && FireState == EFireState::Active && FireStage != EFireStage::Decay)
		{
			HeatSpreadTimer += DeltaTime;
			if (HeatSpreadTimer >= 0.25f)
			{
				TransferHeatToNearbyFlammables(HeatSpreadTimer);
				HeatSpreadTimer = 0.0f;
			}
		}

		UpdateDynamicLighting(DeltaTime);
		UpdateNiagaraParameters(DistToPlayer);
	}

	if (bShowDebugVisuals)
	{
		DrawOptionalDebugVisuals(DeltaTime, DistToPlayer);
	}
	else if (GetWorld() && DistToPlayer < 380.0f)
	{
		// Sadece oyuncu yaklaştığında minimal evre ve şiddet bilgisi
		if (FireState == EFireState::Active || FireState == EFireState::Extinguishing)
		{
			DrawDebugString(GetWorld(), GetActorLocation() + FVector(0.0f, 0.0f, 115.0f),
				FString::Printf(TEXT("[YANGIN] %s | %%%.0f | %.0f C"), *GetStageDisplayName(), CurrentIntensity, TemperatureCelsius),
				nullptr, FColor::Orange, 0.05f, false, 0.8f);
		}
		else if (FireState == EFireState::Smoldering)
		{
			DrawDebugString(GetWorld(), GetActorLocation() + FVector(0.0f, 0.0f, 75.0f),
				FString::Printf(TEXT("[KOZ SOGUTMA] %.0f C (Su/Kopuk sik!)"), EmberHeatCelsius),
				nullptr, FColor(255, 130, 35), 0.05f, false, 0.85f);
		}
		else if (FireState == EFireState::Extinguished)
		{
			DrawDebugString(GetWorld(), GetActorLocation() + FVector(0.0f, 0.0f, 35.0f),
				TEXT("[OK] Sonduruldu & Sogutuldu"), nullptr, FColor(60, 240, 120), 0.05f, false, 0.75f);
		}
	}
}

void AFireActor::UpdateFireStageAndFuel(float DeltaTime)
{
	if (FireState == EFireState::Extinguished)
	{
		return;
	}

	const float Ratio = GetIntensityRatio();

	// Yakıt tüketimi (Söndürme uygulanmıyorken)
	if (FireState == EFireState::Active && FuelConsumptionRate > 0.0f)
	{
		CurrentFuel = FMath::Max(0.0f, CurrentFuel - (FuelConsumptionRate * FMath::Max(0.25f, Ratio) * DeltaTime));
	}

	const float FuelPercent = GetFuelRatio() * 100.0f;

	// Evre geçiş mantığı
	if (FuelPercent <= DecayFuelThresholdPercent)
	{
		SetFireStage(EFireStage::Decay);
	}
	else if (CurrentIntensity >= FullyDevelopedThreshold)
	{
		SetFireStage(EFireStage::FullyDeveloped);
	}
	else if (CurrentIntensity >= GrowthStageThreshold)
	{
		SetFireStage(EFireStage::Growth);
	}
	else
	{
		SetFireStage(EFireStage::Incipient);
	}

	// Evreye göre şiddet değişimi (sadece aktif yanarken, söndürme altında değilken)
	VentilationOxygenBoost = FMath::FInterpTo(VentilationOxygenBoost, 1.0f, DeltaTime, 0.045f);
	if (FireState == EFireState::Active)
	{
		const float EffGrowth = BurnGrowthRate * VentilationOxygenBoost;
		switch (FireStage)
		{
		case EFireStage::Incipient:
			// Başlangıç evresinde yavaş ve istikrarlı büyüme
			CurrentIntensity = FMath::Min(MaxIntensity, CurrentIntensity + (EffGrowth * 0.65f * DeltaTime));
			break;

		case EFireStage::Growth:
			// Yayılma evresinde hızlanan büyüme
			CurrentIntensity = FMath::Min(MaxIntensity, CurrentIntensity + (EffGrowth * 1.15f * DeltaTime));
			break;

		case EFireStage::FullyDeveloped:
			// Tam gelişmiş evrede maksimuma yakın sabit güçlü yanma
			CurrentIntensity = FMath::Min(MaxIntensity, CurrentIntensity + (EffGrowth * 0.35f * DeltaTime));
			break;

		case EFireStage::Decay:
			// Yakıt azaldıkça sönme
			CurrentIntensity = FMath::Max(0.0f, CurrentIntensity - (DecayRate * DeltaTime));
			if (CurrentIntensity <= 0.5f || CurrentFuel <= 0.0f)
			{
				ExtinguishCompletely();
				return;
			}
			break;
		}

		// Kapalı odada oksijen tüketimi -> Düşük oksijen + ani kapı kırılması Backdraft tetikler
		if (bIsEnclosedRoom && !bGasCooledSafely)
		{
			RoomOxygenLevel = FMath::Max(16.0f, RoomOxygenLevel - (1.85f * FMath::Max(0.35f, Ratio) * DeltaTime));
		}
	}

	// Evreye göre dinamik sıcaklık hesabı (°C)
	float StageTempFactor = 1.0f;
	switch (FireStage)
	{
	case EFireStage::Incipient:      StageTempFactor = 0.35f; break;
	case EFireStage::Growth:         StageTempFactor = 0.70f; break;
	case EFireStage::FullyDeveloped: StageTempFactor = 1.00f; break;
	case EFireStage::Decay:          StageTempFactor = 0.30f; break;
	}

	const float TargetTemp = FMath::Lerp(60.0f, PeakTemperatureCelsius * StageTempFactor, FMath::Max(0.2f, GetIntensityRatio()));
	TemperatureCelsius = FMath::FInterpTo(TemperatureCelsius, TargetTemp, DeltaTime, 1.5f);
}

void AFireActor::TransferHeatToNearbyFlammables(float DeltaTime)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Evreye göre yayılma menzili ve ısı gücü çarpanı
	float StageSpreadMultiplier = 1.0f;
	switch (FireStage)
	{
	case EFireStage::Incipient:      StageSpreadMultiplier = 0.25f; break;
	case EFireStage::Growth:         StageSpreadMultiplier = 0.85f; break;
	case EFireStage::FullyDeveloped: StageSpreadMultiplier = 1.35f; break;
	case EFireStage::Decay:          StageSpreadMultiplier = 0.0f;  break;
	}

	if (StageSpreadMultiplier <= 0.0f)
	{
		return;
	}

	const float EffectiveRadius = SpreadRadius * FMath::Lerp(0.6f, 1.15f, GetIntensityRatio());
	TArray<FOverlapResult> OverlapResults;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	const bool bHit = World->OverlapMultiByChannel(
		OverlapResults,
		GetActorLocation(),
		FQuat::Identity,
		ECC_WorldStatic,
		FCollisionShape::MakeSphere(EffectiveRadius),
		QueryParams
	);

	if (!bHit)
	{
		return;
	}

	TSet<AActor*> ProcessedActors;
	for (const FOverlapResult& Overlap : OverlapResults)
	{
		AActor* HitActor = Overlap.GetActor();
		if (!HitActor || ProcessedActors.Contains(HitActor))
		{
			continue;
		}
		ProcessedActors.Add(HitActor);

		UFlammableComponent* Flammable = HitActor->FindComponentByClass<UFlammableComponent>();
		if (!Flammable || !Flammable->CanIgnite())
		{
			continue;
		}

		const float Distance = FVector::Dist(GetActorLocation(), HitActor->GetActorLocation());
		if (Distance > EffectiveRadius)
		{
			continue;
		}

		// Mesafeye bağlı karesel ısı düşüşü
		const float DistanceFactor = FMath::Pow(1.0f - (Distance / EffectiveRadius), 1.5f);
		const float DeliveredHeat = HeatTransferPower * StageSpreadMultiplier * GetIntensityRatio() * DistanceFactor;

		Flammable->ReceiveHeat(DeliveredHeat, DeltaTime, this);
	}
}

void AFireActor::UpdateDynamicLighting(float DeltaTime)
{
	if (!FireLight)
	{
		return;
	}

	FlickerTime += DeltaTime * LightFlickerSpeed;
	const float Ratio = GetIntensityRatio();

	// Organik çok frekanslı alev titremesi
	const float Wave1 = FMath::Sin(FlickerTime);
	const float Wave2 = FMath::Sin(FlickerTime * 2.37f + 1.1f) * 0.5f;
	const float Wave3 = FMath::Cos(FlickerTime * 4.13f + 2.7f) * 0.25f;
	const float MicroJitter = FMath::FRandRange(-0.08f, 0.08f);
	const float FlickerFactor = 1.0f + ((Wave1 + Wave2 + Wave3) * 0.55f + MicroJitter) * LightFlickerAmplitude;

	const float BaseIntensity = FMath::Lerp(MinLightIntensity, MaxLightIntensity, Ratio);
	FireLight->SetIntensity(FMath::Max(0.0f, BaseIntensity * FlickerFactor));

	// Evreye göre renk sıcaklığı ve aydınlatma yarıçapı
	FLinearColor TargetColor(1.0f, 0.42f, 0.08f);
	float TargetRadius = 550.0f;

	switch (FireStage)
	{
	case EFireStage::Incipient:
		TargetColor = FLinearColor(1.0f, 0.30f, 0.05f);
		TargetRadius = 380.0f;
		break;
	case EFireStage::Growth:
		TargetColor = FLinearColor(1.0f, 0.45f, 0.10f);
		TargetRadius = 620.0f;
		break;
	case EFireStage::FullyDeveloped:
		TargetColor = FLinearColor(1.0f, 0.62f, 0.18f);
		TargetRadius = 850.0f;
		break;
	case EFireStage::Decay:
		TargetColor = FLinearColor(0.95f, 0.22f, 0.04f);
		TargetRadius = 320.0f;
		break;
	}

	FireLight->SetLightColor(TargetColor);
	FireLight->SetAttenuationRadius(TargetRadius * FMath::Lerp(0.6f, 1.1f, Ratio));
}

void AFireActor::UpdateDynamicAudio(float DeltaTime, float DistToPlayer)
{
	const bool bOutOfRangeOrDead = (DistToPlayer > AudioHearingRadius || FireState == EFireState::Extinguished);
	if (bOutOfRangeOrDead)
	{
		if (FireAudio && FireAudio->IsPlaying())
		{
			FireAudio->SetVolumeMultiplier(0.0f);
		}
		if (CrackleAudio && CrackleAudio->IsPlaying())
		{
			CrackleAudio->SetVolumeMultiplier(0.0f);
		}
		return;
	}

	const float Ratio = GetIntensityRatio();
	const float MasterEff = UFireAudioHelper::GetEffectiveVolume();

	// Evreye göre katman dengesi ve organik perde modülasyonu
	float RumbleStageMult = 1.0f;
	float CrackleStageMult = 1.0f;
	float StagePitch = 1.0f;
	switch (FireStage)
	{
	case EFireStage::Incipient:
		RumbleStageMult = 0.35f;
		CrackleStageMult = 0.85f; // Başlangıçta çıtırtı ön planda
		StagePitch = 1.10f;
		break;
	case EFireStage::Growth:
		RumbleStageMult = 0.85f;
		CrackleStageMult = 1.05f;
		StagePitch = 1.02f;
		break;
	case EFireStage::FullyDeveloped:
		RumbleStageMult = 1.30f; // Tam gelişmişte güçlü alçak uğultu + yoğun çıtırtı
		CrackleStageMult = 1.25f;
		StagePitch = 0.92f;
		break;
	case EFireStage::Decay:
		RumbleStageMult = 0.25f;
		CrackleStageMult = 0.70f;
		StagePitch = 1.08f;
		break;
	}

	// Katman 1: Sıcak yangın uğultusu (3D attenuation + occlusion motor tarafından uygulanır)
	if (FireAudio)
	{
		FireAudio->SetVolumeMultiplier(FMath::Max(0.12f, Ratio) * RumbleStageMult * RumbleLayerVolume * MasterEff);
		FireAudio->SetPitchMultiplier(FMath::Clamp(StagePitch + PitchSeedOffset, 0.75f, 1.35f));
		if (!FireAudio->IsPlaying())
		{
			FireAudio->Play();
		}
	}

	// Katman 2: Parlak ahşap/kor çıtırtısı
	if (CrackleAudio)
	{
		CrackleAudio->SetVolumeMultiplier(FMath::Max(0.18f, Ratio) * CrackleStageMult * CrackleLayerVolume * MasterEff);
		CrackleAudio->SetPitchMultiplier(FMath::Clamp(1.0f + PitchSeedOffset * 1.4f + FMath::Sin(FlickerTime * 0.25f) * 0.04f, 0.85f, 1.25f));
		if (!CrackleAudio->IsPlaying())
		{
			CrackleAudio->Play();
		}
	}

	// Katman 3: Ara sıra rastgele alev patlaması / üflemesi (sadece oyuncu yakın menzildeyken)
	if (DistToPlayer < AudioHearingRadius * 0.75f && Ratio > 0.25f)
	{
		PopBurstTimer -= DeltaTime;
		if (PopBurstTimer <= 0.0f)
		{
			PopBurstTimer = FMath::FRandRange(PopBurstMinInterval, PopBurstMaxInterval) / FMath::Max(0.5f, Ratio);
			const bool bUseWhoosh = (FireStage == EFireStage::FullyDeveloped && FMath::FRand() < 0.35f);
			USoundWaveProcedural* BurstSound = bUseWhoosh ? UFireAudioHelper::GetFireWhooshSound() : UFireAudioHelper::GetFirePopSound();
			if (BurstSound && GetWorld())
			{
				const float BurstVol = FMath::FRandRange(0.45f, 0.85f) * Ratio * MasterEff;
				const float BurstPitch = FMath::FRandRange(0.86f, 1.18f);
				UGameplayStatics::PlaySoundAtLocation(this, BurstSound, GetActorLocation() + FVector(0.0f, 0.0f, 40.0f), BurstVol, BurstPitch);
			}
		}
	}
}

void AFireActor::UpdateNiagaraParameters(float DistToPlayer)
{
	const float Ratio = GetIntensityRatio();
	const float FlameScale = FMath::Lerp(0.35f, 1.85f, Ratio);
	const float SmokeDensity = GetSmokeVisibilityFactor() * SmokeDensityMultiplier;

	// Performans LOD: Oyuncu çok uzaktayken (ör. itfaiye istasyonunda/yoldayken) Niagara simülasyonunu hafiflet
	const bool bCulled = (DistToPlayer > LODCullDistance);
	const bool bMidLOD = (DistToPlayer > LODMidDistance);

	if (FireNiagaraComponent)
	{
		FireNiagaraComponent->SetVisibility(!bCulled);
		if (!bCulled)
		{
			FireNiagaraComponent->SetVariableFloat(TEXT("FireIntensity"), Ratio);
			FireNiagaraComponent->SetVariableFloat(TEXT("FlameScale"), FlameScale);
			FireNiagaraComponent->SetRelativeScale3D(FVector(FMath::Lerp(0.75f, 1.85f, Ratio)));
		}
	}

	if (SecondaryFlameNiagaraComponent)
	{
		const bool bShowSecondary = (!bCulled && !bMidLOD && Ratio > 0.25f);
		SecondaryFlameNiagaraComponent->SetVisibility(bShowSecondary);
		if (bShowSecondary)
		{
			SecondaryFlameNiagaraComponent->SetRelativeRotation(FRotator(0.0f, 45.0f, 0.0f));
			SecondaryFlameNiagaraComponent->SetRelativeScale3D(FVector(FMath::Lerp(0.32f, 0.58f, Ratio)));
		}
	}

	if (SparksNiagaraComponent)
	{
		const bool bShowSparks = (!bCulled && !bMidLOD);
		SparksNiagaraComponent->SetVisibility(bShowSparks);
		if (bShowSparks)
		{
			const float SparkMultiplier = (FireStage == EFireStage::FullyDeveloped) ? 1.6f : (FireStage == EFireStage::Incipient ? 0.4f : 1.0f);
			SparksNiagaraComponent->SetVariableFloat(TEXT("FireIntensity"), Ratio * SparkMultiplier);
			SparksNiagaraComponent->SetRelativeScale3D(FVector(FMath::Lerp(0.5f, 1.5f, Ratio)));
		}
	}

	if (SmokeNiagaraComponent)
	{
		SmokeNiagaraComponent->DeactivateImmediate();
		SmokeNiagaraComponent->SetVisibility(false);
		SmokeNiagaraComponent->SetHiddenInGame(true);
	}
}

void AFireActor::CoolHotGasesWithFog(float DeltaTime)
{
	if (FireState == EFireState::Extinguished)
	{
		return;
	}

	const bool bHadRisk = HasBackdraftRisk();
	TemperatureCelsius = FMath::Max(120.0f, TemperatureCelsius - 175.0f * DeltaTime);
	RoomOxygenLevel = FMath::Min(100.0f, RoomOxygenLevel + 28.0f * DeltaTime);
	TriggerSteamBurst(0.55f);

	if (bIsEnclosedRoom && RoomOxygenLevel > BackdraftOxygenThreshold + 18.0f)
	{
		bGasCooledSafely = true;
		if (bHadRisk && GetWorld())
		{
			for (TActorIterator<AFireMissionManager> It(GetWorld()); It; ++It)
			{
				It->ShowHUDWarning(TEXT("❄️ GAZ SOĞUTMA BAŞARILI! Sis perdesi oda gazlarını soğuttu — Backdraft riski giderildi!"), 4.0f, FLinearColor(0.22f, 0.85f, 1.0f, 1.0f));
				break;
			}
		}
	}
}

void AFireActor::TriggerBackdraft()
{
	if (FireState == EFireState::Extinguished)
	{
		return;
	}

	bIsEnclosedRoom = false;
	bGasCooledSafely = true;
	RoomOxygenLevel = 100.0f;
	CurrentIntensity = MaxIntensity;
	TemperatureCelsius = PeakTemperatureCelsius * 1.18f;
	SetFireStage(EFireStage::FullyDeveloped);

	if (GetWorld())
	{
		// 1. Kısa kıvılcım ve ışık parlaması (kalıcı siyah Grid2D duman karesi spawn edilmez)
		if (SparksNiagaraComponent)
		{
			SparksNiagaraComponent->Activate(true);
		}
		if (FireLight)
		{
			FireLight->SetIntensity(MaxLightIntensity * 3.8f);
			FireLight->SetLightColor(FLinearColor(1.0f, 0.72f, 0.25f));
		}

		UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetFireWhooshSound(), GetActorLocation(), 1.45f, 0.88f);
		UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetGasExplosionSound(), GetActorLocation(), 1.05f, 1.05f);

		// 2. Yakındaki itfaiyeciye şok dalgası geri itmesi ve yanık hasarı (Sis Perdesi %65, Eğilme %40 korur!)
		if (AFirefighterCharacter* FF = Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0)))
		{
			const float Dist = FVector::Dist(FF->GetActorLocation(), GetActorLocation());
			if (Dist < 680.0f)
			{
				const float Prox = FMath::Clamp(1.0f - (Dist / 680.0f), 0.15f, 1.0f);
				const float FogShield = (FF->EquippedExtinguisher) ? FF->EquippedExtinguisher->GetFogHeatShieldProtection() : 0.0f;
				const float CrouchMult = FF->bIsCrouchingLow ? 0.60f : 1.0f;
				const float Damage = 34.0f * Prox * (1.0f - FogShield) * CrouchMult;
				FF->Health = FMath::Max(5.0f, FF->Health - Damage);
				FF->BodyTemperature = FMath::Min(95.0f, FF->BodyTemperature + 22.0f * Prox * (1.0f - FogShield));

				const FVector KnockDir = (FF->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
				FF->LaunchCharacter(KnockDir * (680.0f * Prox) + FVector(0.0f, 0.0f, 180.0f * Prox), true, false);
			}
		}

		for (TActorIterator<AFireMissionManager> It(GetWorld()); It; ++It)
		{
			It->ShowHUDWarning(TEXT("💥 BACKDRAFT PATLAMASI! Kapalı sıcak kapıyı soğutmadan kırdınız!"), 5.0f, FLinearColor(1.0f, 0.20f, 0.05f, 1.0f));
			break;
		}
	}

	OnDangerousReaction.Broadcast(this, TEXT("💥 BACKDRAFT! Kapalı odaya ani oksijen girişiyle alev patlaması oluştu!"));
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(15, 6.0f, FColor::Red, TEXT("💥 TEHLİKE: BACKDRAFT! Ani oksijen girişiyle alev parladı!"));
	}

	UpdateVisualsAndSound();
}

void AFireActor::SetFireStage(EFireStage NewStage)
{
	if (FireStage == NewStage)
	{
		return;
	}

	const EFireStage OldStage = FireStage;
	FireStage = NewStage;
	OnFireStageChanged.Broadcast(this, OldStage, NewStage);
}

float AFireActor::GetSmokeVisibilityFactor() const
{
	if (FireState == EFireState::Extinguished)
	{
		return 0.0f;
	}

	const float Ratio = GetIntensityRatio();
	switch (FireStage)
	{
	case EFireStage::Incipient:      return 0.25f * Ratio;
	case EFireStage::Growth:         return 0.70f * Ratio;
	case EFireStage::FullyDeveloped: return 1.00f * Ratio;
	case EFireStage::Decay:          return 0.45f * Ratio;
	default:                         return Ratio;
	}
}

FString AFireActor::GetStageDisplayName() const
{
	switch (FireStage)
	{
	case EFireStage::Incipient:      return TEXT("Başlangıç");
	case EFireStage::Growth:         return TEXT("Yayılma");
	case EFireStage::FullyDeveloped: return TEXT("Tam Gelişmiş");
	case EFireStage::Decay:          return TEXT("Sönme");
	default:                         return TEXT("Aktif");
	}
}

bool AFireActor::ApplyExtinguishAgent(EExtinguisherAgentType AgentType, float ExtinguishPower, float DeltaTime)
{
	if (FireState == EFireState::Extinguished)
	{
		return false;
	}

	// KÖZ / SOĞUTMA (SMOLDERING OVERHAUL) EVRESİNDEYSE: Su veya Köpük ile kor sıcaklığını güvenli eşiğe düşür!
	if (FireState == EFireState::Smoldering)
	{
		TimeSinceExtinguishHit = 0.0f;
		const float CoolRate = (AgentType == EExtinguisherAgentType::Foam) ? 260.0f
			: ((AgentType == EExtinguisherAgentType::DryChemicalPowder) ? 210.0f : 145.0f);
		EmberHeatCelsius = FMath::Max(22.0f, EmberHeatCelsius - CoolRate * DeltaTime);
		TemperatureCelsius = EmberHeatCelsius;

		if (AgentType == EExtinguisherAgentType::Water)
		{
			TriggerSteamBurst(0.65f);
		}
		if (SizzleAudio && !SizzleAudio->IsPlaying())
		{
			SizzleAudio->SetVolumeMultiplier(UFireAudioHelper::GetEffectiveVolume() * 0.85f);
			SizzleAudio->Play();
		}

		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(3, 0.2f, FColor(255, 190, 75),
				FString::Printf(TEXT("💨 [KÖZ SOĞUTMA / OVERHAUL] Sıcaklık: %.0f°C → Hedef: <%.0f°C (%%%0.f)"),
					EmberHeatCelsius, SafeCoolTemperatureCelsius, GetEmberCoolRatio() * 100.0f));
		}

		if (EmberHeatCelsius <= SafeCoolTemperatureCelsius)
		{
			if (GetWorld())
			{
				for (TActorIterator<AFireMissionManager> MIt(GetWorld()); MIt; ++MIt)
				{
					MIt->OverhaulsCompletedCount++;
					break;
				}
			}
			ExtinguishCompletely();
			return true;
		}
		return false;
	}

	// Sahnedeki MissionManager üzerinden elektrik ve gaz kesme durumlarını oku
	AFireMissionManager* MissionMgr = nullptr;
	bool bElectricCut = true;
	bool bGasCut = true;
	if (GetWorld())
	{
		for (TActorIterator<AFireMissionManager> It(GetWorld()); It; ++It)
		{
			MissionMgr = *It;
			bElectricCut = MissionMgr->bElectricCut || (MissionMgr->ElectricPanelActor == nullptr && FireClass != EFireClass::ClassC_Electrical);
			bGasCut = MissionMgr->bGasCut || (MissionMgr->GasValveActor == nullptr && FireClass != EFireClass::ClassC_Gas);
			break;
		}
	}

	// Data Asset tabanlı yangın sınıfı & söndürme maddesi değerlendirmesi
	const FAgentEvaluationResult Eval = UFireClassificationDataAsset::EvaluateFireAgent(
		FireClass, AgentType, bElectricCut, bGasCut, FireClassificationData);

	// 1. TEHLİKELİ REAKSİYON: SIVI / MUTFAK YAĞI / METAL YANGININA SU -> Sıçrama ve Alev Büyümesi!
	if (Eval.ReactionType == EAgentReactionType::FlareUpSplash)
	{
		CurrentIntensity = FMath::Clamp(CurrentIntensity + Eval.FlareUpIntensityPerSec * DeltaTime, 0.0f, MaxIntensity);
		TemperatureCelsius = FMath::Min(PeakTemperatureCelsius * 1.25f, TemperatureCelsius + 90.0f * DeltaTime);

		// Görsel sıçrama patlaması (Niagara alev + kıvılcım + ani ışık parlaması; debug küre yok!)
		if (SparksNiagaraComponent)
		{
			SparksNiagaraComponent->Activate(true);
		}
		if (FireLight)
		{
			FireLight->SetIntensity(MaxLightIntensity * 2.1f);
			FireLight->SetLightColor(FLinearColor(1.0f, 0.55f, 0.12f));
		}
		TriggerSteamBurst(1.1f);

		// Sıçrama nedeniyle yangını çevreye yayma olasılığı
		if (bCanSpread && FMath::FRand() < (Eval.SpreadChancePerSec * DeltaTime))
		{
			AttemptSpreadFire();
		}

		if (WrongAgentFeedbackCooldown <= 0.0f)
		{
			WrongAgentFeedbackCooldown = 1.6f;
			if (GetWorld())
			{
				UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetFireWhooshSound(), GetActorLocation(), 1.2f, 1.05f);
			}
			OnDangerousReaction.Broadcast(this, Eval.FeedbackMessage);
			if (MissionMgr)
			{
				MissionMgr->RecordWrongAgentMistake(Eval.FeedbackMessage, FireClassificationData ? FireClassificationData->WrongAgentScorePenalty : 75);
			}
		}

		UpdateVisualsAndSound();
		return false;
	}

	// 2. TEHLİKELİ REAKSİYON: ELEKTRİK YANGINI (Enerji kesilmeden Su/Köpük) -> Elektrik Çarpması!
	if (Eval.ReactionType == EAgentReactionType::Electrocution)
	{
		// Oyuncuya elektrik çarpması hasarı ve mavi elektrik arkı ışık parlaması uygula
		if (AFirefighterCharacter* Firefighter = Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0)))
		{
			Firefighter->Health = FMath::Max(0.0f, Firefighter->Health - Eval.ElectrocutionDamagePerSec * DeltaTime);
		}
		if (FireLight)
		{
			FireLight->SetLightColor(FLinearColor(0.30f, 0.78f, 1.0f));
			FireLight->SetIntensity(MaxLightIntensity * 2.4f);
		}
		if (SparksNiagaraComponent)
		{
			SparksNiagaraComponent->Activate(true);
		}

		if (WrongAgentFeedbackCooldown <= 0.0f)
		{
			WrongAgentFeedbackCooldown = 1.5f;
			if (GetWorld())
			{
				UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetElectricArcSound(), GetActorLocation(), 1.15f, 1.0f);
			}
			OnDangerousReaction.Broadcast(this, Eval.FeedbackMessage);
			if (MissionMgr)
			{
				MissionMgr->RecordWrongAgentMistake(Eval.FeedbackMessage, FireClassificationData ? FireClassificationData->WrongAgentScorePenalty : 85);
			}
		}
		return false;
	}

	// 3. TEHLİKELİ REAKSİYON: GAZ YANGINI (Vana kapatılmadan söndürme) -> Yeniden Tutuşma & Patlama Riski!
	if (Eval.ReactionType == EAgentReactionType::GasReignitionExplosion)
	{
		GasExplosionRiskAccum = FMath::Clamp(GasExplosionRiskAccum + Eval.GasExplosionRiskPerSec * DeltaTime, 0.0f, 100.0f);
		// Alev gaz beslemesi nedeniyle sürekli yeniden parlar
		CurrentIntensity = FMath::Clamp(CurrentIntensity + 12.0f * DeltaTime, 25.0f, MaxIntensity);

		if (WrongAgentFeedbackCooldown <= 0.0f)
		{
			WrongAgentFeedbackCooldown = 1.8f;
			const FString RiskMsg = FString::Printf(TEXT("%s (Patlama Riski: %%%.0f)"), *Eval.FeedbackMessage, GasExplosionRiskAccum);
			OnDangerousReaction.Broadcast(this, RiskMsg);
			if (MissionMgr)
			{
				MissionMgr->RecordWrongAgentMistake(RiskMsg, 60);
			}
		}

		// %100 patlama riskine ulaşılırsa gaz parlaması / patlama tetiklenir!
		if (GasExplosionRiskAccum >= 100.0f)
		{
			GasExplosionRiskAccum = 20.0f;
			TriggerBackdraft();
			if (AFirefighterCharacter* Firefighter = Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0)))
			{
				if (FVector::Dist(Firefighter->GetActorLocation(), GetActorLocation()) < 800.0f)
				{
					Firefighter->Health = FMath::Max(0.0f, Firefighter->Health - 25.0f);
				}
			}
		}

		UpdateVisualsAndSound();
		return false;
	}

	// 4. ETKİLİ SÖNDÜRME
	const float Effectiveness = Eval.EffectivenessMultiplier;
	FireState = EFireState::Extinguishing;
	TimeSinceExtinguishHit = 0.0f;

	const float DamageToFire = (ExtinguishPower * Effectiveness / FMath::Max(0.1f, ExtinguishResistance)) * DeltaTime;
	CurrentIntensity = FMath::Clamp(CurrentIntensity - DamageToFire, 0.0f, MaxIntensity);

	// Su sıcak aleve çarptığında beyaz sıcak buhar patlaması (Steam Conversion) oluştur!
	if (AgentType == EExtinguisherAgentType::Water && TemperatureCelsius > 180.0f)
	{
		TriggerSteamBurst(FMath::Clamp(GetIntensityRatio() * 1.15f, 0.45f, 1.0f));
	}
	else if (AgentType == EExtinguisherAgentType::Foam)
	{
		// AFFF köpük yüzeyi boğduğu için köz ısısını da hızla düşürür
		EmberHeatCelsius = FMath::Max(50.0f, EmberHeatCelsius - 95.0f * DeltaTime);
	}

	// Söndürme köpüğü/suyu temas ettiğinde buharlaşma cızırtısı
	if (SizzleAudio && !SizzleAudio->IsPlaying())
	{
		SizzleAudio->SetVolumeMultiplier(UFireAudioHelper::GetEffectiveVolume());
		SizzleAudio->Play();
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(3, 0.2f, FColor::Green,
			FString::Printf(TEXT("💦 [%s] Söndürülüyor (%s x%.1f): Kalan %%%.0f"),
				*UFireClassificationDataAsset::GetFireClassShortName(FireClass),
				*UFireClassificationDataAsset::GetAgentShortName(AgentType),
				Effectiveness,
				CurrentIntensity));
	}

	UpdateVisualsAndSound();

	if (CurrentIntensity <= 0.0f)
	{
		// Su ile söndürülen yüksek sıcaklıktaki yangınlarda köz/soğutma (Overhaul) evresi!
		const bool bNeedsOverhaul = bEnableSmolderingOverhaul
			&& (AgentType == EExtinguisherAgentType::Water)
			&& (FireClass == EFireClass::ClassA_Solid || FireClass == EFireClass::ClassD_MetalChemical)
			&& (EmberHeatCelsius > SafeCoolTemperatureCelsius + 30.0f)
			&& (CurrentFuel > 12.0f);

		if (bNeedsOverhaul)
		{
			EnterSmolderingState();
			return false;
		}

		ExtinguishCompletely();
		return true;
	}

	return false;
}

void AFireActor::Ignite()
{
	FireState = EFireState::Active;
	CurrentIntensity = FMath::Max(20.0f, GrowthStageThreshold * 0.75f);
	CurrentFuel = MaxFuel;
	SetFireStage(EFireStage::Incipient);

	if (FireNiagaraComponent)
	{
		FireNiagaraComponent->Activate(true);
	}
	if (SparksNiagaraComponent)
	{
		SparksNiagaraComponent->Activate(true);
	}
	if (SmokeNiagaraComponent)
	{
		SmokeNiagaraComponent->Deactivate();
		SmokeNiagaraComponent->SetVisibility(false);
	}

	if (FireLight)
	{
		FireLight->SetVisibility(true);
	}

	if (FireAudio && !FireAudio->IsPlaying())
	{
		FireAudio->Play();
	}
	if (CrackleAudio && !CrackleAudio->IsPlaying())
	{
		CrackleAudio->Play();
	}

	if (bCanSpread && SpreadInterval > 0.0f && !GetWorldTimerManager().IsTimerActive(SpreadTimerHandle))
	{
		GetWorldTimerManager().SetTimer(SpreadTimerHandle, this, &AFireActor::AttemptSpreadFire, SpreadInterval, true);
	}

	UpdateVisualsAndSound();
}

void AFireActor::ExtinguishCompletely()
{
	if (FireState == EFireState::Extinguished)
	{
		return;
	}

	FireState = EFireState::Extinguished;
	CurrentIntensity = 0.0f;
	TemperatureCelsius = 22.0f;
	EmberHeatCelsius = 22.0f;

	GetWorldTimerManager().ClearTimer(SpreadTimerHandle);

	if (FireNiagaraComponent)
	{
		FireNiagaraComponent->Deactivate();
	}
	if (SecondaryFlameNiagaraComponent)
	{
		SecondaryFlameNiagaraComponent->Deactivate();
	}
	if (SparksNiagaraComponent)
	{
		SparksNiagaraComponent->Deactivate();
	}
	if (SmokeNiagaraComponent)
	{
		SmokeNiagaraComponent->Deactivate();
	}
	if (SmolderNiagaraComponent)
	{
		SmolderNiagaraComponent->Deactivate();
	}
	if (ScorchDecalDynMat)
	{
		ScorchDecalDynMat->SetScalarParameterValue(TEXT("EmberGlow"), 0.0f);
	}

	if (FireLight)
	{
		FireLight->SetVisibility(false);
	}

	if (FireAudio)
	{
		FireAudio->Stop();
	}
	if (CrackleAudio)
	{
		CrackleAudio->Stop();
	}

	if (SizzleAudio)
	{
		SizzleAudio->Stop();
	}

	if (GetWorld())
	{
		UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetFireExtinguishedSound(), GetActorLocation(), 1.3f);
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(4, 5.0f, FColor::Emerald, TEXT("✅ BAŞARILI: Yangın tamamen söndürüldü!"));
	}

	OnFireExtinguished.Broadcast(this);
}

void AFireActor::AttemptSpreadFire()
{
	if (FireState != EFireState::Active || !bCanSpread || FireStage == EFireStage::Incipient || FireStage == EFireStage::Decay)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TArray<FOverlapResult> OverlapResults;
	FCollisionShape SphereShape = FCollisionShape::MakeSphere(SpreadRadius);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	// 1. Öncelik: yakındaki sönmüş başka bir FireActor varsa (re-ignition)
	const bool bHitDynamic = World->OverlapMultiByChannel(
		OverlapResults,
		GetActorLocation(),
		FQuat::Identity,
		ECC_WorldDynamic,
		SphereShape,
		QueryParams
	);

	if (bHitDynamic)
	{
		for (const FOverlapResult& Overlap : OverlapResults)
		{
			AFireActor* OtherFire = Cast<AFireActor>(Overlap.GetActor());
			if (OtherFire && OtherFire->IsExtinguished() && OtherFire->CurrentFuel > 10.0f)
			{
				OtherFire->Ignite();
				return;
			}
		}
	}
}

void AFireActor::UpdateVisualsAndSound()
{
	const float Ratio = GetIntensityRatio();

	if (FireLight)
	{
		FireLight->SetIntensity(FMath::Lerp(MinLightIntensity, MaxLightIntensity, Ratio));
	}

	if (FireAudio)
	{
		FireAudio->SetVolumeMultiplier(Ratio * UFireAudioHelper::GetEffectiveVolume());
	}

	UpdateNiagaraParameters(0.0f);
}

void AFireActor::DrawOptionalDebugVisuals(float DeltaTime, float DistToPlayer)
{
	if (!GetWorld())
	{
		return;
	}

	if (FireState == EFireState::Active || FireState == EFireState::Extinguishing)
	{
		const float Ratio = GetIntensityRatio();
		if (Ratio > 0.01f)
		{
			const float FlameHeight = 40.0f + (90.0f * Ratio);
			const float FlameRadius = 45.0f * Ratio;

			DrawDebugSphere(GetWorld(), GetActorLocation() + FVector(0.0f, 0.0f, FlameHeight * 0.35f), FlameRadius * 0.65f, 10, FColor(255, 240, 30), false, 0.05f, 0, 3.5f);
			DrawDebugSphere(GetWorld(), GetActorLocation() + FVector(0.0f, 0.0f, FlameHeight * 0.75f), FlameRadius, 12, FColor(255, 110, 0), false, 0.05f, 0, 2.5f);
			DrawDebugSphere(GetWorld(), GetActorLocation() + FVector(0.0f, 0.0f, FlameHeight * 1.15f), FlameRadius * 0.6f, 8, FColor(255, 20, 0), false, 0.05f, 0, 2.0f);

			for (int32 k = 0; k < 4; ++k)
			{
				const FVector SparkPos = GetActorLocation() + FVector(FMath::FRandRange(-FlameRadius, FlameRadius), FMath::FRandRange(-FlameRadius, FlameRadius), FlameHeight + FMath::FRandRange(15.0f, 60.0f));
				DrawDebugPoint(GetWorld(), SparkPos, 7.0f, FColor(255, 210, 40), false, 0.05f);
			}
		}
	}
}

float AFireActor::GetEmberCoolRatio() const
{
	if (FireState == EFireState::Extinguished)
	{
		return 1.0f;
	}
	const float Span = FMath::Max(1.0f, ReignitionThresholdCelsius - SafeCoolTemperatureCelsius);
	return FMath::Clamp(1.0f - ((EmberHeatCelsius - SafeCoolTemperatureCelsius) / Span), 0.0f, 1.0f);
}

void AFireActor::TriggerSteamBurst(float Strength)
{
	SteamVisibilityIntensity = FMath::Clamp(FMath::Max(SteamVisibilityIntensity, Strength), 0.0f, 1.0f);
	SteamActiveTimer = FMath::Max(SteamActiveTimer, 0.65f);
}

void AFireActor::EnterSmolderingState()
{
	if (FireState == EFireState::Smoldering || FireState == EFireState::Extinguished)
	{
		return;
	}

	FireState = EFireState::Smoldering;
	CurrentIntensity = 0.0f;
	EmberHeatCelsius = FMath::Clamp(EmberHeatCelsius, SafeCoolTemperatureCelsius + 95.0f, 260.0f);
	TemperatureCelsius = EmberHeatCelsius;
	TimeSinceExtinguishHit = 0.0f;

	GetWorldTimerManager().ClearTimer(SpreadTimerHandle);

	// Ana alevler ve yüksek uğultu kapanır; sıcak köz ve ince duman kalır
	if (FireNiagaraComponent)
	{
		FireNiagaraComponent->Deactivate();
	}
	if (SecondaryFlameNiagaraComponent)
	{
		SecondaryFlameNiagaraComponent->Deactivate();
	}
	if (SparksNiagaraComponent)
	{
		SparksNiagaraComponent->Deactivate();
	}
	if (SmokeNiagaraComponent)
	{
		SmokeNiagaraComponent->DeactivateImmediate();
		SmokeNiagaraComponent->SetVisibility(false);
	}
	if (SmolderNiagaraComponent)
	{
		SmolderNiagaraComponent->DeactivateImmediate();
		SmolderNiagaraComponent->SetVisibility(false);
	}
	if (FireAudio)
	{
		FireAudio->Stop();
	}
	TriggerSteamBurst(0.95f);

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(4, 4.0f, FColor(255, 165, 40),
			TEXT("🟠 [KÖZ / SOĞUTMA GEREKLİ] Alev bastırıldı ama kor hâlâ sıcak! Yeniden tutuşmaması için 1-2 sn soğutma suyu/köpük sıkın!"));
	}
}

void AFireActor::ReigniteFromEmbers()
{
	bWasReignited = true;
	FireState = EFireState::Active;
	CurrentIntensity = FMath::Max(32.0f, GrowthStageThreshold * 0.95f);
	TemperatureCelsius = 420.0f;
	SetFireStage(EFireStage::Growth);

	if (SmolderNiagaraComponent)
	{
		SmolderNiagaraComponent->Deactivate();
	}
	if (FireNiagaraComponent)
	{
		FireNiagaraComponent->Activate(true);
	}
	if (SecondaryFlameNiagaraComponent)
	{
		SecondaryFlameNiagaraComponent->Activate(true);
	}
	if (SparksNiagaraComponent)
	{
		SparksNiagaraComponent->Activate(true);
	}
	if (SmokeNiagaraComponent)
	{
		SmokeNiagaraComponent->Deactivate();
		SmokeNiagaraComponent->SetVisibility(false);
	}
	if (FireLight)
	{
		FireLight->SetVisibility(true);
	}
	if (GetWorld())
	{
		UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetFireWhooshSound(), GetActorLocation(), 1.25f, 0.95f);
		for (TActorIterator<AFireMissionManager> It(GetWorld()); It; ++It)
		{
			It->ReignitionEventsCount++;
			It->ShowHUDWarning(TEXT("🔥 YENİDEN TUTUŞMA! Soğutulmayan kor tekrar alev aldı — alev söndükten sonra soğutma (overhaul) yapın!"), 4.5f, FLinearColor(1.0f, 0.35f, 0.08f, 1.0f));
			break;
		}
	}

	if (bCanSpread && SpreadInterval > 0.0f && !GetWorldTimerManager().IsTimerActive(SpreadTimerHandle))
	{
		GetWorldTimerManager().SetTimer(SpreadTimerHandle, this, &AFireActor::AttemptSpreadFire, SpreadInterval, true);
	}
	UpdateVisualsAndSound();
}

void AFireActor::UpdateScorchAndSmolder(float DeltaTime, float DistToPlayer)
{
	// 1. Sıcak buhar bulutu sönümleme
	if (SteamActiveTimer > 0.0f)
	{
		SteamActiveTimer -= DeltaTime;
		if (SteamActiveTimer <= 0.0f && SteamNiagaraComponent && SteamNiagaraComponent->IsActive())
		{
			SteamNiagaraComponent->Deactivate();
		}
	}
	SteamVisibilityIntensity = FMath::Max(0.0f, SteamVisibilityIntensity - DeltaTime * 0.75f);

	// 2. Yanık & kor decal parlamasını sıcaklığa göre güncelle
	if (ScorchDecalDynMat)
	{
		float TargetGlow = 0.0f;
		if (FireState == EFireState::Active || FireState == EFireState::Extinguishing)
		{
			TargetGlow = FMath::Lerp(2.0f, 8.5f, GetIntensityRatio());
		}
		else if (FireState == EFireState::Smoldering)
		{
			const float Pulse = 0.72f + 0.28f * FMath::Sin(FlickerTime * 3.2f);
			const float HeatAlpha = FMath::Clamp((EmberHeatCelsius - SafeCoolTemperatureCelsius) / FMath::Max(1.0f, ReignitionThresholdCelsius - SafeCoolTemperatureCelsius), 0.0f, 1.0f);
			TargetGlow = FMath::Lerp(0.8f, 7.2f, HeatAlpha) * Pulse;
		}
		ScorchDecalDynMat->SetScalarParameterValue(TEXT("EmberGlow"), TargetGlow);
	}

	// 3. Köz (Smoldering) evresi dinamiği: Soğutulmazsa kor tekrar ısınır ve yeniden tutuşur!
	if (FireState == EFireState::Smoldering)
	{
		FlickerTime += DeltaTime * 4.5f;
		TimeSinceExtinguishHit += DeltaTime;

		if (TimeSinceExtinguishHit > 0.4f && SizzleAudio && SizzleAudio->IsPlaying())
		{
			SizzleAudio->Stop();
		}

		// Hafif sıcak kırmızı kor ışığı titremesi
		if (FireLight)
		{
			const float HeatAlpha = FMath::Clamp((EmberHeatCelsius - SafeCoolTemperatureCelsius) / FMath::Max(1.0f, ReignitionThresholdCelsius - SafeCoolTemperatureCelsius), 0.0f, 1.0f);
			const float Pulse = 0.80f + 0.20f * FMath::Sin(FlickerTime * 2.7f);
			FireLight->SetVisibility(DistToPlayer < LODCullDistance);
			FireLight->SetLightColor(FLinearColor(1.0f, 0.22f, 0.03f));
			FireLight->SetIntensity(FMath::Lerp(2.5f, 16.0f, HeatAlpha) * Pulse);
			FireLight->SetAttenuationRadius(280.0f);
		}

		// Hafif köz çıtırtısı
		if (CrackleAudio && DistToPlayer < AudioHearingRadius * 0.5f)
		{
			CrackleAudio->SetVolumeMultiplier(0.28f * UFireAudioHelper::GetEffectiveVolume());
			if (!CrackleAudio->IsPlaying())
			{
				CrackleAudio->Play();
			}
		}

		// Oyuncu 4.5 saniyedir soğutma yapmadıysa ve yakıt kaldıysa kor tekrar alevlenmeye başlar!
		if (TimeSinceExtinguishHit > 4.5f)
		{
			if (CurrentFuel > 8.0f)
			{
				EmberHeatCelsius += 14.0f * DeltaTime;
				TemperatureCelsius = EmberHeatCelsius;
				if (EmberHeatCelsius >= ReignitionThresholdCelsius)
				{
					ReigniteFromEmbers();
				}
			}
			else
			{
				// Yakıt bittiyse kendiliğinden soğur
				EmberHeatCelsius -= 18.0f * DeltaTime;
				if (EmberHeatCelsius <= SafeCoolTemperatureCelsius)
				{
					ExtinguishCompletely();
				}
			}
		}
	}
}
