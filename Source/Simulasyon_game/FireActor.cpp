// Copyright Epic Games, Inc. All Rights Reserved.

#include "FireActor.h"
#include "FireClassificationDataAsset.h"
#include "FireMissionManager.h"
#include "FirefighterCharacter.h"
#include "FlammableComponent.h"
#include "FireAudioHelper.h"
#include "EngineUtils.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/AudioComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "TimerManager.h"
#include "Engine/World.h"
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

	// 3. Tavanda biriken hacimli duman Niagara bileşeni
	SmokeNiagaraComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("SmokeNiagaraComponent"));
	SmokeNiagaraComponent->SetupAttachment(RootComponent);
	SmokeNiagaraComponent->bAutoActivate = true;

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

	// İkincil akışkan duman/alev katmanı (Niagara Fluids Navier-Stokes 2D Gas)
	if (!FarLODFlameAsset)
	{
		FarLODFlameAsset = LoadObject<UNiagaraSystem>(nullptr, TEXT("/NiagaraFluids/Templates/Gas/2D/Systems/Grid2D_Gas_SmokeFire.Grid2D_Gas_SmokeFire"));
	}

	if (!SparksNiagaraAsset)
	{
		SparksNiagaraAsset = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FireSimulation/VFX/NS_Fire_Sparks.NS_Fire_Sparks"));
	}

	if (!SmokeNiagaraAsset)
	{
		SmokeNiagaraAsset = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FireSimulation/VFX/NS_Fire_CeilingSmoke.NS_Fire_CeilingSmoke"));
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

	if (SmokeNiagaraComponent && SmokeNiagaraAsset)
	{
		SmokeNiagaraComponent->SetAsset(SmokeNiagaraAsset);
		SmokeNiagaraComponent->Activate(true);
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
	else if (GetWorld() && DistToPlayer < 350.0f)
	{
		// Sadece oyuncu yaklaştığında minimal evre ve şiddet bilgisi
		if (FireState == EFireState::Active || FireState == EFireState::Extinguishing)
		{
			DrawDebugString(GetWorld(), GetActorLocation() + FVector(0.0f, 0.0f, 115.0f),
				FString::Printf(TEXT("🔥 %s | %%%.0f | %.0f°C"), *GetStageDisplayName(), CurrentIntensity, TemperatureCelsius),
				nullptr, FColor::Orange, 0.05f, false, 0.8f);
		}
		else if (FireState == EFireState::Extinguished)
		{
			DrawDebugString(GetWorld(), GetActorLocation() + FVector(0.0f, 0.0f, 35.0f),
				TEXT("✅ Söndürüldü"), nullptr, FColor(60, 240, 120), 0.05f, false, 0.75f);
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
	if (FireState == EFireState::Active)
	{
		switch (FireStage)
		{
		case EFireStage::Incipient:
			// Başlangıç evresinde yavaş ve istikrarlı büyüme
			CurrentIntensity = FMath::Min(MaxIntensity, CurrentIntensity + (BurnGrowthRate * 0.65f * DeltaTime));
			break;

		case EFireStage::Growth:
			// Yayılma evresinde hızlanan büyüme
			CurrentIntensity = FMath::Min(MaxIntensity, CurrentIntensity + (BurnGrowthRate * 1.15f * DeltaTime));
			break;

		case EFireStage::FullyDeveloped:
			// Tam gelişmiş evrede maksimuma yakın sabit güçlü yanma
			CurrentIntensity = FMath::Min(MaxIntensity, CurrentIntensity + (BurnGrowthRate * 0.35f * DeltaTime));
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
		SmokeNiagaraComponent->SetVisibility(!bCulled);
		if (!bCulled)
		{
			SmokeNiagaraComponent->SetVariableFloat(TEXT("SmokeDensity"), SmokeDensity);
			SmokeNiagaraComponent->SetVariableFloat(TEXT("CeilingHeight"), DetectedCeilingOffset);
			SmokeNiagaraComponent->SetRelativeLocation(FVector(0.0f, 0.0f, DetectedCeilingOffset * 0.78f));
			SmokeNiagaraComponent->SetRelativeScale3D(FVector(FMath::Lerp(0.7f, 2.2f, SmokeDensity), FMath::Lerp(0.7f, 2.2f, SmokeDensity), FMath::Lerp(0.5f, 1.3f, SmokeDensity)));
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
	RoomOxygenLevel = 100.0f;
	CurrentIntensity = MaxIntensity;
	TemperatureCelsius = PeakTemperatureCelsius * 1.15f;
	SetFireStage(EFireStage::FullyDeveloped);

	if (GetWorld())
	{
		UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetFireWhooshSound(), GetActorLocation(), 1.35f, 0.9f);
		UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetGasExplosionSound(), GetActorLocation(), 0.85f, 1.1f);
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

		// Görsel sıçrama patlaması
		if (GetWorld())
		{
			for (int32 i = 0; i < 4; ++i)
			{
				const FVector SplashPos = GetActorLocation() + FVector(FMath::FRandRange(-110.0f, 110.0f), FMath::FRandRange(-110.0f, 110.0f), FMath::FRandRange(30.0f, 160.0f));
				DrawDebugSphere(GetWorld(), SplashPos, FMath::FRandRange(18.0f, 38.0f), 6, FColor(255, 95, 10), false, 0.22f, 0, 2.5f);
			}
		}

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
		// Oyuncuya elektrik çarpması hasarı uygula
		if (AFirefighterCharacter* Firefighter = Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0)))
		{
			Firefighter->Health = FMath::Max(0.0f, Firefighter->Health - Eval.ElectrocutionDamagePerSec * DeltaTime);
			if (GetWorld())
			{
				const FVector Mid = (GetActorLocation() + Firefighter->GetActorLocation()) * 0.5f + FVector(FMath::FRandRange(-25.0f, 25.0f), FMath::FRandRange(-25.0f, 25.0f), FMath::FRandRange(20.0f, 80.0f));
				DrawDebugLine(GetWorld(), GetActorLocation() + FVector(0, 0, 60.0f), Mid, FColor(80, 195, 255), false, 0.12f, 0, 4.0f);
				DrawDebugLine(GetWorld(), Mid, Firefighter->GetActorLocation() + FVector(0, 0, 40.0f), FColor(200, 240, 255), false, 0.12f, 0, 3.0f);
			}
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
		SmokeNiagaraComponent->Activate(true);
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

			SmokeTimer += DeltaTime * 2.2f;
			const int32 NumPuffs = FMath::Clamp(FMath::CeilToInt(3.0f * Ratio), 1, 3);
			for (int32 p = 0; p < NumPuffs; ++p)
			{
				const float TimeOffset = (float)p * 0.65f;
				const float Phase = FMath::Fmod(SmokeTimer + TimeOffset, 1.8f) / 1.8f;
				const float PuffZ = FlameHeight + (Phase * 75.0f * Ratio) + 10.0f;
				const float PuffRadius = (16.0f + (Phase * 20.0f)) * Ratio;
				const float DriftX = FMath::Sin(SmokeTimer * 1.2f + (float)p) * 8.0f * Ratio;
				const float DriftY = FMath::Cos(SmokeTimer * 1.2f + (float)p) * 8.0f * Ratio;
				const FVector PuffLoc = GetActorLocation() + FVector(DriftX, DriftY, PuffZ);

				DrawDebugSphere(GetWorld(), PuffLoc, PuffRadius, 8, FColor(45, 45, 50), false, 0.05f, 0, 1.4f);
			}
		}
	}
}
