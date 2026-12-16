// Copyright Epic Games, Inc. All Rights Reserved.

#include "CivilianVictim.h"
#include "FirefighterCharacter.h"
#include "FireActor.h"
#include "FireAudioHelper.h"
#include "EvacuationZone.h"
#include "Components/SphereComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Animation/AnimSequence.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "DrawDebugHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"

ACivilianVictim::ACivilianVictim()
{
	PrimaryActorTick.bCanEverTick = true;

	InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));
	RootComponent = InteractionSphere;
	InteractionSphere->SetSphereRadius(160.0f);
	InteractionSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractionSphere->SetCollisionResponseToAllChannels(ECR_Overlap);

	VictimSkeletalMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("VictimSkeletalMesh"));
	VictimSkeletalMesh->SetupAttachment(RootComponent);
	VictimSkeletalMesh->SetCollisionProfileName(TEXT("NoCollision"));
	VictimSkeletalMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);

	VoiceAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("VoiceAudio"));
	VoiceAudio->SetupAttachment(RootComponent);
	VoiceAudio->bAutoActivate = false;
}

void ACivilianVictim::BeginPlay()
{
	Super::BeginPlay();

	// Animasyon sekanslarını yükle
	WalkAnim = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Fwd"));
	IdleAnim = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"));
	InjuredLyingAnim = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Death/MM_Death_Back_01.MM_Death_Back_01"));

	// Gerçek insan karakter modeli yükleme (SKM_Quinn veya SKM_Manny)
	if (VictimSkeletalMesh && VictimSkeletalMesh->GetSkeletalMeshAsset() == nullptr)
	{
		USkeletalMesh* HumanMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
		if (!HumanMesh)
		{
			HumanMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
		}

		if (HumanMesh)
		{
			VictimSkeletalMesh->SetSkeletalMeshAsset(HumanMesh);
			VictimSkeletalMesh->SetRelativeScale3D(FVector(1.0f, 1.0f, 1.0f));
		}
	}

	// Yatarken veya duvar köşelerinde frustum culling nedeniyle kaybolmayı kesinlikle engelle!
	if (VictimSkeletalMesh)
	{
		VictimSkeletalMesh->SetBoundsScale(8.0f);
		VictimSkeletalMesh->bUseAttachParentBound = false;
		VictimSkeletalMesh->SetVisibility(true, true);
		VictimSkeletalMesh->bAlwaysCreatePhysicsState = false;
	}
	SetActorHiddenInGame(false);

	// Gerçek zemin seviyesini tespit et ve kazazedeyi zeminin tam üstüne (+86 cm) oturt (asla yerin altına gömülmez!)
	if (GetWorld())
	{
		FHitResult GroundHit;
		FCollisionQueryParams GParams;
		GParams.AddIgnoredActor(this);
		const FVector GStart = GetActorLocation() + FVector(0.0f, 0.0f, 220.0f);
		const FVector GEnd = GetActorLocation() - FVector(0.0f, 0.0f, 450.0f);
		if (GetWorld()->LineTraceSingleByChannel(GroundHit, GStart, GEnd, ECC_WorldStatic, GParams))
		{
			FVector FixedLoc = GetActorLocation();
			FixedLoc.Z = GroundHit.ImpactPoint.Z + 86.0f;
			SetActorLocation(FixedLoc, false, nullptr, ETeleportType::TeleportPhysics);
		}
	}

	// 3D sesli çağrı bileşenini doğal duvar occlusion'ı ile yapılandır
	if (VoiceAudio)
	{
		UFireAudioHelper::ConfigureAudioComponent(VoiceAudio, EFireAudioCategory::Voice);
	}

	// Profil otomatik seçimi (Yatak odasındaki kazazede yaralı/yardım isteyen, salondaki panikle kaçmaya çalışan)
	if (Archetype == ECivilianArchetype::AutoFromOutfit)
	{
		Archetype = (OutfitStyle == 0) ? ECivilianArchetype::CrouchedCalling : ECivilianArchetype::PanicEscaper;
	}

	FindEscapeTarget();
	VocalCallTimer = FMath::FRandRange(1.5f, VocalCallMinInterval);

	// Başlangıç davranış durumu
	switch (Archetype)
	{
	case ECivilianArchetype::PanicEscaper:
	case ECivilianArchetype::SlowVulnerable:
		SetBehaviorState(ECivilianBehaviorState::Escaping);
		break;
	case ECivilianArchetype::UnconsciousLying:
		Consciousness = 15.0f;
		SetBehaviorState(ECivilianBehaviorState::Unconscious);
		break;
	case ECivilianArchetype::ImmobileInjured:
	case ECivilianArchetype::CrouchedCalling:
	default:
		SetBehaviorState(ECivilianBehaviorState::CallingForHelp);
		break;
	}

	ApplyCivilianClothing();
}

void ACivilianVictim::FindEscapeTarget()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Önce apartman giriş kapısını bul (kapı eşiğine doğru kaçış)
	for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
	{
#if WITH_EDITOR
		const FString Label = It->GetActorLabel();
#else
		const FString Label = It->GetName();
#endif
		if (Label.Contains(TEXT("Apt_Door_Front")) || Label.Contains(TEXT("Apt_Doorway_Front")))
		{
			EscapeTargetLocation = It->GetActorLocation();
			EscapeTargetLocation.Z = GetActorLocation().Z;
			bHasEscapeTarget = true;
			return;
		}
	}

	// Alternatif: Tahliye bölgesi
	for (TActorIterator<AEvacuationZone> It(World); It; ++It)
	{
		EscapeTargetLocation = It->GetActorLocation();
		EscapeTargetLocation.Z = GetActorLocation().Z;
		bHasEscapeTarget = true;
		return;
	}
}

void ACivilianVictim::SetBehaviorState(ECivilianBehaviorState NewState)
{
	if (BehaviorState == NewState)
	{
		return;
	}

	const ECivilianBehaviorState OldState = BehaviorState;
	BehaviorState = NewState;
	ApplyPostureForState(NewState);
	OnCivilianStateChanged.Broadcast(this, OldState, NewState);
}

void ACivilianVictim::ApplyPostureForState(ECivilianBehaviorState State)
{
	if (!VictimSkeletalMesh)
	{
		return;
	}

	switch (State)
	{
	case ECivilianBehaviorState::Escaping:
	case ECivilianBehaviorState::Panicking:
		// Duman altında hafif öne eğik sendeleyerek kaçış duruşu
		VictimSkeletalMesh->SetRelativeRotation(FRotator(0.0f, -90.0f, 18.0f));
		VictimSkeletalMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -80.0f));
		if (WalkAnim)
		{
			VictimSkeletalMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
			VictimSkeletalMesh->PlayAnimation(WalkAnim, true);
			VictimSkeletalMesh->SetPlayRate(Archetype == ECivilianArchetype::SlowVulnerable ? 0.55f : 0.78f);
			bIsCurrentlyWalking = true;
		}
		break;

	case ECivilianBehaviorState::CallingForHelp:
		// Yere çökmüş / yaralı yardım bekleyen duruş
		VictimSkeletalMesh->SetRelativeRotation(FRotator(-35.0f, -90.0f, 0.0f));
		VictimSkeletalMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -72.0f));
		if (IdleAnim)
		{
			VictimSkeletalMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
			VictimSkeletalMesh->PlayAnimation(IdleAnim, true);
			VictimSkeletalMesh->SetPlayRate(0.85f);
			bIsCurrentlyWalking = false;
		}
		break;

	case ECivilianBehaviorState::Collapsing:
	case ECivilianBehaviorState::Unconscious:
		// Yerde baygın / yığılmış yatış duruşu
		VictimSkeletalMesh->SetRelativeRotation(FRotator(-90.0f, 0.0f, 0.0f));
		VictimSkeletalMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -60.0f));
		bIsCurrentlyWalking = false;
		if (InjuredLyingAnim)
		{
			VictimSkeletalMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
			VictimSkeletalMesh->PlayAnimation(InjuredLyingAnim, false);
		}
		else
		{
			VictimSkeletalMesh->Stop();
		}
		break;

	case ECivilianBehaviorState::BeingAssisted:
		VictimSkeletalMesh->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
		VictimSkeletalMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -80.0f));
		if (IdleAnim)
		{
			VictimSkeletalMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
			VictimSkeletalMesh->PlayAnimation(IdleAnim, true);
			VictimSkeletalMesh->SetPlayRate(0.7f);
			bIsCurrentlyWalking = false;
		}
		break;

	case ECivilianBehaviorState::Rescued:
		VictimSkeletalMesh->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
		VictimSkeletalMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -80.0f));
		if (IdleAnim)
		{
			VictimSkeletalMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
			VictimSkeletalMesh->PlayAnimation(IdleAnim, true);
			VictimSkeletalMesh->SetPlayRate(1.0f);
			bIsCurrentlyWalking = false;
		}
		break;
	}
}

void ACivilianVictim::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsBeingAssisted && AssistingFirefighter && GetWorld())
	{
		// İtfaiyecinin yanında (sol kolunda) adımlama ve takip konumu
		const FVector DesiredLoc = AssistingFirefighter->GetActorLocation() - (AssistingFirefighter->GetActorRightVector() * 65.0f);

		FRotator DesiredRot = AssistingFirefighter->GetActorRotation();
		DesiredRot.Pitch = -16.0f;
		DesiredRot.Roll = 6.0f;

		SetActorLocation(FMath::VInterpTo(GetActorLocation(), DesiredLoc, DeltaTime, 12.0f));
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), DesiredRot, DeltaTime, 10.0f));

		const bool bIsMoving = AssistingFirefighter && (
			AssistingFirefighter->GetVelocity().SizeSquared() > 50.0f ||
			AssistingFirefighter->GetLastMovementInputVector().SizeSquared() > 0.01f
		);

		if (bIsMoving)
		{
			if (!bIsCurrentlyWalking && WalkAnim && VictimSkeletalMesh)
			{
				bIsCurrentlyWalking = true;
				VictimSkeletalMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
				VictimSkeletalMesh->PlayAnimation(WalkAnim, true);
				VictimSkeletalMesh->SetPlayRate(0.62f);
			}
		}
		else
		{
			if (bIsCurrentlyWalking && IdleAnim && VictimSkeletalMesh)
			{
				bIsCurrentlyWalking = false;
				VictimSkeletalMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
				VictimSkeletalMesh->PlayAnimation(IdleAnim, true);
				VictimSkeletalMesh->SetPlayRate(0.7f);
			}
		}

		APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
		const float DistToPlayer = PlayerPawn ? FVector::Dist(PlayerPawn->GetActorLocation(), GetActorLocation()) : 100000.0f;
		if (DistToPlayer < 300.0f)
		{
			DrawDebugString(GetWorld(), GetActorLocation() + FVector(0.0f, 0.0f, 55.0f),
				FString::Printf(TEXT("🚑 Taşınıyor [%s] -> Ambulansa Götür"), *GetTriageLabel()),
				nullptr, FColor::Emerald, 0.05f, false, 0.75f);
		}
	}
	else if (!bIsRescued && GetWorld())
	{
		UpdateHazardExposure(DeltaTime);
		UpdateAIBehavior(DeltaTime);
		UpdateVocalCalls(DeltaTime);

		APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
		const float DistToPlayer = PlayerPawn ? FVector::Dist(PlayerPawn->GetActorLocation(), GetActorLocation()) : 100000.0f;
		if (DistToPlayer < 350.0f)
		{
			const ETriagePriority Priority = GetTriagePriority();
			const FColor TriageColor = (Priority == ETriagePriority::Critical) ? FColor::Red :
				(Priority == ETriagePriority::Serious ? FColor::Yellow : FColor::Green);

			DrawDebugString(GetWorld(), GetActorLocation() + FVector(0.0f, 0.0f, 45.0f),
				FString::Printf(TEXT("🚑 %s | %s | Sağlık: %%%.0f [E: Kurtar]"),
					*GetTriageLabel(), *GetBehaviorStateLabel(), Health),
				nullptr, TriageColor, 0.05f, false, 0.78f);
		}
	}
	else if (bIsRescued && GetWorld())
	{
		APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
		const float DistToPlayer = PlayerPawn ? FVector::Dist(PlayerPawn->GetActorLocation(), GetActorLocation()) : 100000.0f;
		if (DistToPlayer < 300.0f)
		{
			DrawDebugString(GetWorld(), GetActorLocation() + FVector(0.0f, 0.0f, 40.0f),
				TEXT("✅ Ambulansta Güvende"),
				nullptr, FColor::Green, 0.05f, false, 0.75f);
		}
	}
}

void ACivilianVictim::UpdateHazardExposure(float DeltaTime)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	float NearbyHeatExposure = 0.0f;
	float NearbySmokeExposure = 0.0f;

	for (TActorIterator<AFireActor> It(World); It; ++It)
	{
		if (It->IsExtinguished())
		{
			continue;
		}

		const float Dist = FVector::Dist(GetActorLocation(), It->GetActorLocation());
		if (Dist < 700.0f)
		{
			const float Factor = FMath::Clamp(1.0f - (Dist / 700.0f), 0.0f, 1.0f);
			NearbyHeatExposure += Factor * It->GetIntensityRatio();
		}
		if (Dist < 1200.0f)
		{
			NearbySmokeExposure += It->GetSmokeVisibilityFactor() * FMath::Clamp(1.0f - (Dist / 1200.0f), 0.1f, 1.0f);
		}
	}

	const float TotalHealthDrain = (SmokeDamageRate * FMath::Max(0.35f, NearbySmokeExposure)) + (NearbyHeatExposure * FireHeatDamageMultiplier);
	Health = FMath::Max(0.0f, Health - TotalHealthDrain * DeltaTime);

	// Duman maruziyeti bilinci azaltır
	const float ConsciousnessDrain = (SmokeDamageRate * 1.15f * FMath::Max(0.35f, NearbySmokeExposure)) + (NearbyHeatExposure * 0.9f);
	Consciousness = FMath::Max(0.0f, Consciousness - ConsciousnessDrain * DeltaTime);

	// Bilinç eşiği düştüyse bayılma/yığılma durumuna geç
	if ((Consciousness <= CollapseConsciousnessThreshold || Health <= 25.0f) &&
		BehaviorState != ECivilianBehaviorState::Unconscious &&
		BehaviorState != ECivilianBehaviorState::Collapsing)
	{
		SetBehaviorState(ECivilianBehaviorState::Collapsing);
		CollapseAnimTimer = 1.2f;
	}
}

void ACivilianVictim::UpdateAIBehavior(float DeltaTime)
{
	if (BehaviorState == ECivilianBehaviorState::Collapsing)
	{
		CollapseAnimTimer -= DeltaTime;
		if (CollapseAnimTimer <= 0.0f)
		{
			SetBehaviorState(ECivilianBehaviorState::Unconscious);
		}
		return;
	}

	if (BehaviorState != ECivilianBehaviorState::Escaping || !bHasEscapeTarget)
	{
		return;
	}

	// Çıkış kapısına doğru sendeleyerek kaçış
	const FVector CurrentLoc = GetActorLocation();
	FVector ToTarget = EscapeTargetLocation - CurrentLoc;
	ToTarget.Z = 0.0f;
	const float DistToExit = ToTarget.Size();

	// Kapı eşiğine (~130 cm) ulaştığında duman yoğunluğundan yığılıp kalabilir
	if (DistToExit < 130.0f)
	{
		Consciousness = FMath::Min(Consciousness, CollapseConsciousnessThreshold);
		SetBehaviorState(ECivilianBehaviorState::Collapsing);
		CollapseAnimTimer = 1.0f;
		return;
	}

	const FVector Dir = ToTarget.GetSafeNormal();
	StumblePhase += DeltaTime * 3.8f;

	// Sendeleme salınımı ve sağlık azaldıkça yavaşlama
	const float HealthSpeedFactor = FMath::Lerp(0.45f, 1.0f, Health / 100.0f);
	const float ArchetypeSpeedMult = (Archetype == ECivilianArchetype::SlowVulnerable) ? 0.55f : 1.0f;
	const float Speed = EscapeWalkSpeed * HealthSpeedFactor * ArchetypeSpeedMult;

	const FVector SideSway = FVector(-Dir.Y, Dir.X, 0.0f) * FMath::Sin(StumblePhase) * 14.0f * DeltaTime;
	const FVector NextLoc = CurrentLoc + (Dir * Speed * DeltaTime) + SideSway;

	// Önünde duvar veya engel varsa durup yardım isteme durumuna geç
	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	const bool bBlocked = GetWorld()->LineTraceSingleByChannel(Hit, CurrentLoc + FVector(0, 0, 35), NextLoc + Dir * 40.0f + FVector(0, 0, 35), ECC_WorldStatic, Params);
	if (!bBlocked)
	{
		SetActorLocation(NextLoc);
		const FRotator TargetRot = Dir.Rotation();
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), TargetRot, DeltaTime, 6.0f));
	}
	else
	{
		SetBehaviorState(ECivilianBehaviorState::CallingForHelp);
	}
}

void ACivilianVictim::UpdateVocalCalls(float DeltaTime)
{
	// Bilinçsiz kazazede ses çıkaramaz (sessizlik acil durum işareti!)
	if (!VoiceAudio || BehaviorState == ECivilianBehaviorState::Unconscious || BehaviorState == ECivilianBehaviorState::Collapsing)
	{
		return;
	}

	VocalCallTimer -= DeltaTime;
	if (VocalCallTimer > 0.0f)
	{
		return;
	}

	VocalCallTimer = FMath::FRandRange(VocalCallMinInterval, VocalCallMaxInterval);

	// Kaçarken daha çok öksürük, yardım beklerken daha çok yardım çağrısı
	const bool bPlayCough = (BehaviorState == ECivilianBehaviorState::Escaping) ? (FMath::FRand() < 0.65f) : (FMath::FRand() < 0.40f);
	USoundWaveProcedural* VocalSound = bPlayCough ? UFireAudioHelper::GetCivilianCoughSound() : UFireAudioHelper::GetCivilianHelpSound();
	if (VocalSound)
	{
		VoiceAudio->SetSound(VocalSound);
		VoiceAudio->SetVolumeMultiplier(FMath::FRandRange(0.75f, 1.0f) * UFireAudioHelper::GetEffectiveVolume());
		VoiceAudio->SetPitchMultiplier(OutfitStyle == 0 ? FMath::FRandRange(0.96f, 1.08f) : FMath::FRandRange(0.88f, 1.0f));
		VoiceAudio->Play();
	}
}

ETriagePriority ACivilianVictim::GetTriagePriority() const
{
	if (Health <= 35.0f || Consciousness <= 35.0f || BehaviorState == ECivilianBehaviorState::Unconscious)
	{
		return ETriagePriority::Critical;
	}
	if (Health <= 70.0f || Consciousness <= 70.0f)
	{
		return ETriagePriority::Serious;
	}
	return ETriagePriority::Minor;
}

FString ACivilianVictim::GetTriageLabel() const
{
	switch (GetTriagePriority())
	{
	case ETriagePriority::Critical: return TEXT("KRİTİK");
	case ETriagePriority::Serious:  return TEXT("AĞIR");
	case ETriagePriority::Minor:    return TEXT("HAFİF");
	default:                        return TEXT("NORMAL");
	}
}

FString ACivilianVictim::GetBehaviorStateLabel() const
{
	switch (BehaviorState)
	{
	case ECivilianBehaviorState::Panicking:      return TEXT("Panikte");
	case ECivilianBehaviorState::CallingForHelp: return TEXT("Yardım İstiyor");
	case ECivilianBehaviorState::Escaping:       return TEXT("Çıkışa Kaçıyor");
	case ECivilianBehaviorState::Collapsing:     return TEXT("Yığılıyor");
	case ECivilianBehaviorState::Unconscious:    return TEXT("Bilinçsiz");
	case ECivilianBehaviorState::BeingAssisted:  return TEXT("Taşınıyor");
	case ECivilianBehaviorState::Rescued:        return TEXT("Güvende");
	default:                                     return TEXT("Bekliyor");
	}
}

int32 ACivilianVictim::GetRescueScoreValue() const
{
	// Kalan sağlığa ve triyaj zorluğuna göre kurtarma puanı
	const int32 BaseScore = 250;
	const int32 HealthBonus = FMath::RoundToInt(Health * 2.5f);
	return BaseScore + HealthBonus;
}

void ACivilianVictim::StartAssisting(AFirefighterCharacter* Firefighter)
{
	if (!Firefighter || bIsRescued)
	{
		return;
	}

	bIsBeingAssisted = true;
	AssistingFirefighter = Firefighter;
	bIsCurrentlyWalking = false;
	SetBehaviorState(ECivilianBehaviorState::BeingAssisted);

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(10, 6.0f, FColor::Emerald,
			FString::Printf(TEXT("🚑 [KOLUNA GİRİLDİ - %s] Kazazedeyi dışarıdaki YEŞİL AMBULANS BÖLGESİNE götür!"), *GetTriageLabel()));
	}
}

void ACivilianVictim::StopAssisting()
{
	bIsBeingAssisted = false;
	AssistingFirefighter = nullptr;
	bIsCurrentlyWalking = false;
	SetBehaviorState((Consciousness <= CollapseConsciousnessThreshold) ? ECivilianBehaviorState::Unconscious : ECivilianBehaviorState::CallingForHelp);
}

void ACivilianVictim::CompleteRescue(FVector SafeLocation)
{
	if (bIsRescued)
	{
		return;
	}

	bIsRescued = true;
	bIsBeingAssisted = false;
	AssistingFirefighter = nullptr;
	bIsCurrentlyWalking = false;

	if (VoiceAudio && VoiceAudio->IsPlaying())
	{
		VoiceAudio->Stop();
	}

	static int32 RescuedCount = 0;
	RescuedCount++;
	const float OffsetY = (RescuedCount % 2 == 1) ? 90.0f : -90.0f;

	SetActorLocation(SafeLocation + FVector(0.0f, OffsetY, 85.0f));
	SetActorRotation(FRotator(0.0f, GetActorRotation().Yaw, 0.0f));
	SetBehaviorState(ECivilianBehaviorState::Rescued);

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(10, 8.0f, FColor::Emerald,
			FString::Printf(TEXT("🎉 [TAHLİYE BAŞARILI] %d. KAZAZEDE AMBULANSA TESLİM EDİLDİ! (+%d Puan)"), RescuedCount, GetRescueScoreValue()));
	}

	OnCivilianRescued.Broadcast(this);
}

void ACivilianVictim::ApplyCivilianClothing()
{
	if (!VictimSkeletalMesh)
	{
		return;
	}

	auto SetupDynamicMaterial = [this](int32 SlotIdx, const FString& DefaultMatPath) -> UMaterialInstanceDynamic*
	{
		UMaterialInterface* ExistingMat = VictimSkeletalMesh->GetMaterial(SlotIdx);
		if (!ExistingMat)
		{
			ExistingMat = LoadObject<UMaterialInterface>(nullptr, *DefaultMatPath);
			if (ExistingMat)
			{
				VictimSkeletalMesh->SetMaterial(SlotIdx, ExistingMat);
			}
		}

		UMaterialInstanceDynamic* DMI = Cast<UMaterialInstanceDynamic>(VictimSkeletalMesh->GetMaterial(SlotIdx));
		if (!DMI && ExistingMat)
		{
			DMI = VictimSkeletalMesh->CreateDynamicMaterialInstance(SlotIdx, ExistingMat);
		}
		return DMI;
	};

	auto LoadTexture = [](const FString& RelPath) -> UTexture2D*
	{
		const FString FullPath = FPaths::Combine(FPaths::ProjectContentDir(), RelPath);
		if (FPaths::FileExists(FullPath))
		{
			return FImageUtils::ImportFileAsTexture2D(FullPath);
		}
		return nullptr;
	};

	auto ApplyFabricTexture = [](UMaterialInstanceDynamic* Mat, UTexture2D* DiffuseTex, UTexture2D* NormalTex)
	{
		if (!Mat) return;

		if (DiffuseTex)
		{
			Mat->SetTextureParameterValue(FName(TEXT("Base Texture")), DiffuseTex);
			Mat->SetTextureParameterValue(FName(TEXT("BaseTexture")), DiffuseTex);
			Mat->SetTextureParameterValue(FName(TEXT("Diffuse")), DiffuseTex);
			Mat->SetTextureParameterValue(FName(TEXT("Texture")), DiffuseTex);
			Mat->SetTextureParameterValue(FName(TEXT("Base Color")), DiffuseTex);
			Mat->SetTextureParameterValue(FName(TEXT("BaseColor")), DiffuseTex);
		}

		if (NormalTex)
		{
			Mat->SetTextureParameterValue(FName(TEXT("BNormal")), NormalTex);
			Mat->SetTextureParameterValue(FName(TEXT("Normal")), NormalTex);
			Mat->SetTextureParameterValue(FName(TEXT("NormalMap")), NormalTex);
		}

		Mat->SetVectorParameterValue(FName(TEXT("Paint Tint")), FLinearColor::White);
		Mat->SetVectorParameterValue(FName(TEXT("Tint")), FLinearColor::White);
		Mat->SetVectorParameterValue(FName(TEXT("BaseColor")), FLinearColor::White);
		Mat->SetVectorParameterValue(FName(TEXT("Color")), FLinearColor::White);

		Mat->SetScalarParameterValue(FName(TEXT("Roughness")), 0.95f);
		Mat->SetScalarParameterValue(FName(TEXT("Metallic")), 0.0f);
		Mat->SetScalarParameterValue(FName(TEXT("MetalPaintRoughness")), 0.95f);
		Mat->SetScalarParameterValue(FName(TEXT("MetalPaintMetallic")), 0.0f);
		Mat->SetVectorParameterValue(FName(TEXT("EmissiveColor")), FLinearColor::Black);
		Mat->SetScalarParameterValue(FName(TEXT("EmissivePower")), 0.0f);
	};

	UMaterialInstanceDynamic* DynMat0 = SetupDynamicMaterial(0, TEXT("/Game/Characters/Mannequins/Materials/Quinn/MI_Quinn_01.MI_Quinn_01"));
	UMaterialInstanceDynamic* DynMat1 = SetupDynamicMaterial(1, TEXT("/Game/Characters/Mannequins/Materials/Quinn/MI_Quinn_02.MI_Quinn_02"));

	if (OutfitStyle == 0)
	{
		UTexture2D* PajamaTopTex = LoadTexture(TEXT("FireSimulation/Textures/T_Victim1_Upper_D.png"));
		UTexture2D* PajamaTopNormal = LoadTexture(TEXT("FireSimulation/Textures/T_Victim1_Upper_N.png"));
		ApplyFabricTexture(DynMat0, PajamaTopTex, PajamaTopNormal);

		UTexture2D* PajamaBottomTex = LoadTexture(TEXT("FireSimulation/Textures/T_Victim1_Lower_D.png"));
		UTexture2D* PajamaBottomNormal = LoadTexture(TEXT("FireSimulation/Textures/T_Victim1_Lower_N.png"));
		ApplyFabricTexture(DynMat1, PajamaBottomTex, PajamaBottomNormal);
	}
	else
	{
		UTexture2D* SweaterTex = LoadTexture(TEXT("FireSimulation/Textures/T_Victim2_Upper_D.png"));
		UTexture2D* SweaterNormal = LoadTexture(TEXT("FireSimulation/Textures/T_Victim2_Upper_N.png"));
		ApplyFabricTexture(DynMat0, SweaterTex, SweaterNormal);

		UTexture2D* JeansTex = LoadTexture(TEXT("FireSimulation/Textures/T_Victim2_Lower_D.png"));
		UTexture2D* JeansNormal = LoadTexture(TEXT("FireSimulation/Textures/T_Victim2_Lower_N.png"));
		ApplyFabricTexture(DynMat1, JeansTex, JeansNormal);
	}
}
