// Copyright Epic Games, Inc. All Rights Reserved.

#include "CivilianVictim.h"
#include "FireHintSubsystem.h"
#include "FirefighterCharacter.h"
#include "FireActor.h"
#include "FireMissionManager.h"
#include "FireAudioHelper.h"
#include "VictimAnimInstance.h"
#include "AmbulanceActor.h"
#include "EvacuationZone.h"
#include "Components/SphereComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "DrawDebugHelpers.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"

namespace
{
	/** Aktör merkezinin zeminden yüksekliği (cm): model ayakları tam zemine basar */
	constexpr float VictimGroundOffset = 86.0f;
	/** Yürüyüş animasyonlarının doğal hızı (cm/sn) */
	constexpr float DazedWalkNaturalSpeed = 64.0f;
	constexpr float InjuredWalkNaturalSpeed = 67.0f;
	/** LieDownAnim içinde diz çökme anı (sn) ve toplam süre */
	constexpr float KneelTime = 2.35f;
	constexpr float LieDownEnd = 5.45f;
	/** GetUpAnim içinde dizden doğrulma anı (sn) ve toplam süre */
	constexpr float GetUpFromKneel = 4.4f;
	constexpr float GetUpEnd = 8.0f;
	/** Yatma animasyonunun bittiği yer ile kalkma animasyonunun başladığı yer arasındaki fark (aktör ekseninde) */
	const FVector LyingToGetUpOffset(124.0f, -34.0f, 0.0f);
	/** BedGetUpAnim içinde ayakta durma anı (sn) ve geriye oynatma hızı */
	constexpr float BedStandTime = 4.9f;
	constexpr float BedLieDownRate = 1.1f;
	/** Yatak animasyonları bu yükseklikte bir yatağa göre yapıldı (cm) */
	constexpr float BedAnimHeight = 50.0f;
}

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
	VictimSkeletalMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -VictimGroundOffset));
	VictimSkeletalMesh->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));

	VoiceAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("VoiceAudio"));
	VoiceAudio->SetupAttachment(RootComponent);
	VoiceAudio->bAutoActivate = false;
}

void ACivilianVictim::BeginPlay()
{
	Super::BeginPlay();

	// Kamera canlılara çarpıp sıçramasın
	GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		TInlineComponentArray<UPrimitiveComponent*> Parts(this);
		for (UPrimitiveComponent* Part : Parts)
		{
			Part->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		}
	}));

	// Animasyon sekanslarını yükle
	auto LoadAnim = [](const TCHAR* Path, const TCHAR* FallbackPath) -> UAnimSequence*
	{
		UAnimSequence* Anim = LoadObject<UAnimSequence>(nullptr, Path);
		return Anim ? Anim : LoadObject<UAnimSequence>(nullptr, FallbackPath);
	};
	const TCHAR* FallbackWalk = TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Fwd");
	const TCHAR* FallbackIdle = TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle");
	const TCHAR* FallbackLie = TEXT("/Game/Characters/Mannequins/Anims/Death/MM_Death_Back_01.MM_Death_Back_01");
	InjuredWalkAnim = LoadAnim(TEXT("/Game/MC_Sample/Animations/Injured/am_InjuredBelly_Loco_Walk_Fwd_NoRM.am_InjuredBelly_Loco_Walk_Fwd_NoRM"), FallbackWalk);
	DazedWalkAnim = LoadAnim(TEXT("/Game/MC_Sample/Animations/Drunk/am_Drunk_Loco_Walk_01_NoRM.am_Drunk_Loco_Walk_01_NoRM"), FallbackWalk);
	DazedIdleAnim = LoadAnim(TEXT("/Game/MC_Sample/Animations/Drunk/am_StandDrunk_Idle_01.am_StandDrunk_Idle_01"), FallbackIdle);
	LieDownAnim = LoadAnim(TEXT("/Game/MC_Sample/Animations/Injured/am_InjuredBelly_DropToFloor.am_InjuredBelly_DropToFloor"), FallbackLie);
	GetUpAnim = LoadAnim(TEXT("/Game/MC_Sample/Animations/Injured/am_InjuredBelly_DropToFloor_GetUp.am_InjuredBelly_DropToFloor_GetUp"), FallbackIdle);
	BedGetUpAnim = LoadAnim(TEXT("/Game/FireSimulation/Animations/AS_YatakKalkis_Sol.AS_YatakKalkis_Sol"), FallbackLie);
	BedSleepAnim = LoadAnim(TEXT("/Game/FireSimulation/Animations/AS_YatakUyku_Sol.AS_YatakUyku_Sol"), FallbackLie);
	CarSeatAnim = LoadAnim(TEXT("/Game/FireSimulation/Animations/AS_Kazazede_AracKoltuk.AS_Kazazede_AracKoltuk"), FallbackIdle);

	// Gerçekçi sivil modelleri: OutfitStyle 0 = kadın, diğerleri = erkek (paket yoksa Quinn/Manny kullanılır)
	if (VictimSkeletalMesh)
	{
		const bool bFemale = (OutfitStyle == 0);
		USkeletalMesh* RealHuman = bFemale
			? LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/civilian_girl/meshes/SKM_army_girl.SKM_army_girl"))
			: LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Survival_Character/Meshes/SK_Survival_Character.SK_Survival_Character"));
		if (RealHuman)
		{
			VictimSkeletalMesh->EmptyOverrideMaterials();
			VictimSkeletalMesh->SetSkeletalMeshAsset(RealHuman);
			// Kadın modeli 197 cm: gerçekçi boya küçült
			VictimSkeletalMesh->SetRelativeScale3D(FVector(bFemale ? 0.88f : 0.96f));
			bUsingRealHuman = true;
		}
	}

	// Yedek insan modeli (SKM_Quinn veya SKM_Manny)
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

	// Animasyon paketleri farklı iskelet dosyaları kullanır (kemik adları aynı): hepsini uyumlu say
	if (VictimSkeletalMesh && VictimSkeletalMesh->GetSkeletalMeshAsset())
	{
		if (USkeleton* HumanSkeleton = VictimSkeletalMesh->GetSkeletalMeshAsset()->GetSkeleton())
		{
			for (UAnimSequence* Anim : { InjuredWalkAnim, DazedWalkAnim, DazedIdleAnim, LieDownAnim, GetUpAnim, CarSeatAnim, BedGetUpAnim, BedSleepAnim })
			{
				if (Anim && Anim->GetSkeleton() && Anim->GetSkeleton() != HumanSkeleton)
				{
					HumanSkeleton->AddCompatibleSkeleton(Anim->GetSkeleton());
				}
			}
		}
		VictimSkeletalMesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		VictimSkeletalMesh->SetAnimInstanceClass(UVictimAnimInstance::StaticClass());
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
		const FVector GStart = GetActorLocation() + FVector(0.0f, 0.0f, 60.0f); // Tavanın üstünden başlamasın
		const FVector GEnd = GetActorLocation() - FVector(0.0f, 0.0f, 450.0f);
		if (GetWorld()->LineTraceSingleByChannel(GroundHit, GStart, GEnd, ECC_WorldStatic, GParams))
		{
			FVector FixedLoc = GetActorLocation();
			FixedLoc.Z = GroundHit.ImpactPoint.Z + VictimGroundOffset;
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
	ApplyPostureForState(BehaviorState);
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

void ACivilianVictim::PlayPose(UAnimSequence* Sequence, float StartTime, bool bLoop, float Rate, float BlendTime)
{
	bKneeling = false;
	if (UVictimAnimInstance* Anim = VictimSkeletalMesh ? Cast<UVictimAnimInstance>(VictimSkeletalMesh->GetAnimInstance()) : nullptr)
	{
		Anim->PlayPose(Sequence, StartTime, bLoop, Rate, BlendTime);
	}
}

void ACivilianVictim::PlayKneelingPose(float BlendTime)
{
	PlayPose(LieDownAnim, KneelTime, false, 0.0f, BlendTime);
	bKneeling = true;
	bLyingOnGround = false;
}

void ACivilianVictim::ApplyPostureForState(ECivilianBehaviorState State)
{
	if (!VictimSkeletalMesh)
	{
		return;
	}

	bIsCurrentlyWalking = false;

	// Araç koltuğundaki kazazedenin duruşu bilinç durumundan bağımsızdır
	if (bTrappedInVehicle)
	{
		PlayPose(CarSeatAnim, 0.0f, true, 1.0f, 0.0f);
		return;
	}

	// Kaldırma, taşıma ve yatırma kendi animasyonlarını oynatır
	if (Motion != EVictimMotion::None)
	{
		return;
	}

	switch (State)
	{
	case ECivilianBehaviorState::Escaping:
	case ECivilianBehaviorState::Panicking:
		bLyingOnGround = false;
		bIsCurrentlyWalking = true;
		PlayPose(InjuredWalkAnim, 0.0f, true, EscapeWalkSpeed / InjuredWalkNaturalSpeed, 0.4f);
		break;

	case ECivilianBehaviorState::CallingForHelp:
		if (!bLyingOnGround)
		{
			PlayKneelingPose(0.5f);
		}
		break;

	case ECivilianBehaviorState::Collapsing:
		if (!bLyingOnGround)
		{
			// Dizlerinin üstündeyse oradan, ayaktaysa baştan yığılır
			PlayPose(LieDownAnim, bKneeling ? KneelTime : 0.9f, false, 1.6f, 0.35f);
			bLyingOnGround = true;
		}
		break;

	case ECivilianBehaviorState::Unconscious:
		if (!bLyingOnGround)
		{
			PlayPose(LieDownAnim, LieDownEnd, false, 0.0f, 0.0f);
			bLyingOnGround = true;
		}
		break;

	case ECivilianBehaviorState::BeingAssisted:
	case ECivilianBehaviorState::Rescued:
		break;
	}
}

bool ACivilianVictim::FindGround(const FVector& Around, FVector& OutGround) const
{
	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	if (AssistingFirefighter)
	{
		Params.AddIgnoredActor(AssistingFirefighter);
	}
	if (GetWorld() && GetWorld()->LineTraceSingleByChannel(Hit, Around + FVector(0.0f, 0.0f, 60.0f), Around - FVector(0.0f, 0.0f, 260.0f), ECC_WorldStatic, Params))
	{
		OutGround = Hit.ImpactPoint;
		return true;
	}
	return false;
}

float ACivilianVictim::FindClearYaw(float PreferredYaw) const
{
	// Yatma animasyonu ~170 cm öne uzanır: önü en açık yönü seç
	float BestYaw = PreferredYaw;
	float BestFree = -1.0f;
	const FVector Start = GetActorLocation() - FVector(0.0f, 0.0f, 50.0f);
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	if (AssistingFirefighter)
	{
		Params.AddIgnoredActor(AssistingFirefighter);
	}
	for (const float Offset : { 0.0f, 45.0f, -45.0f, 90.0f, -90.0f, 135.0f, -135.0f, 180.0f })
	{
		const FVector Dir = FRotator(0.0f, PreferredYaw + Offset, 0.0f).Vector();
		FHitResult Hit;
		const bool bHit = GetWorld() && GetWorld()->SweepSingleByChannel(Hit, Start, Start + Dir * 190.0f, FQuat::Identity,
			ECC_WorldStatic, FCollisionShape::MakeSphere(18.0f), Params);
		const float Free = bHit ? Hit.Distance : 190.0f;
		if (Free >= 189.0f)
		{
			return PreferredYaw + Offset;
		}
		if (Free > BestFree)
		{
			BestFree = Free;
			BestYaw = PreferredYaw + Offset;
		}
	}
	return BestYaw;
}

void ACivilianVictim::SetSeatedInVehicle(const FVector& SeatFloor, float SeatYaw, const FVector& ExitGround, float ExitYaw)
{
	bTrappedInVehicle = true;
	bLyingOnGround = false;
	bKneeling = false;
	VehicleExitGround = ExitGround;
	VehicleExitYaw = ExitYaw;
	SetActorLocationAndRotation(SeatFloor + FVector(0.0f, 0.0f, VictimGroundOffset), FRotator(0.0f, SeatYaw, 0.0f),
		false, nullptr, ETeleportType::TeleportPhysics);
	if (BehaviorState == ECivilianBehaviorState::Escaping || BehaviorState == ECivilianBehaviorState::Panicking)
	{
		SetBehaviorState(ECivilianBehaviorState::CallingForHelp);
	}
	ApplyPostureForState(BehaviorState);
}

void ACivilianVictim::BeginLayingDown(AFirefighterCharacter* Helper)
{
	FVector Ground;
	FVector NewLocation = GetActorLocation();
	if (FindGround(NewLocation, Ground))
	{
		NewLocation.Z = Ground.Z + VictimGroundOffset;
	}
	const float Yaw = FindClearYaw(GetActorRotation().Yaw);
	SetActorLocationAndRotation(NewLocation, FRotator(0.0f, Yaw, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);

	// Önce diz çöker, sonra yavaşça yere uzanır
	constexpr float StartTime = 0.9f;
	constexpr float Rate = 1.45f;
	Motion = EVictimMotion::LayingDown;
	MotionElapsed = 0.0f;
	MotionDuration = (LieDownEnd - StartTime) / Rate;
	bExtractingFromVehicle = false;
	PlayPose(LieDownAnim, StartTime, false, Rate, 0.45f);
	bLyingOnGround = true;

	if (Helper)
	{
		Helper->PlayVictimHandlingAnimation(NewLocation + FRotator(0.0f, Yaw, 0.0f).Vector() * 50.0f, MotionDuration);
	}
}

void ACivilianVictim::UpdateMotion(float DeltaTime)
{
	if (bKneeling)
	{
		// Diz çökmüş duruşta nefes alıp verme salınımı
		KneelBreathPhase += DeltaTime * 1.7f;
		if (UVictimAnimInstance* Anim = VictimSkeletalMesh ? Cast<UVictimAnimInstance>(VictimSkeletalMesh->GetAnimInstance()) : nullptr)
		{
			Anim->SetPoseTime(KneelTime + 0.09f * FMath::Sin(KneelBreathPhase));
		}
	}

	if (Motion == EVictimMotion::None)
	{
		return;
	}

	MotionElapsed += DeltaTime;

	if (Motion == EVictimMotion::Lifting)
	{
		if (bExtractingFromVehicle)
		{
			const float Alpha = FMath::SmoothStep(0.0f, 1.0f, FMath::Clamp(MotionElapsed / 1.4f, 0.0f, 1.0f));
			const FVector Target = VehicleExitGround + FVector(0.0f, 0.0f, VictimGroundOffset);
			SetActorLocation(FMath::Lerp(ExtractStart, Target, Alpha));
			if (Motion != EVictimMotion::Lifting)
			{
				return; // Alan tetiklendi: kazazede kurtarıldı, yatırma başladı
			}
			SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0.0f, VehicleExitYaw, 0.0f), DeltaTime, 3.5f));
		}
		if (MotionElapsed >= MotionDuration)
		{
			bExtractingFromVehicle = false;
			Motion = EVictimMotion::Carried;
			bIsCurrentlyWalking = false;
			PlayPose(DazedIdleAnim, 0.0f, true, 0.8f, 0.45f);
		}
	}
	else if (Motion == EVictimMotion::Carried)
	{
		UpdateCarried(DeltaTime);
	}
	else if (Motion == EVictimMotion::WalkingToStretcher || Motion == EVictimMotion::LyingOnStretcher)
	{
		UpdateStretcher(DeltaTime);
	}
	else if (Motion == EVictimMotion::LayingDown && MotionElapsed >= MotionDuration)
	{
		Motion = EVictimMotion::None;
		if (bRescueBroadcastPending)
		{
			bRescueBroadcastPending = false;
			OnCivilianRescued.Broadcast(this);
		}
	}
}

bool ACivilianVictim::TryWalkToStretcher(const FVector& SafeLocation)
{
	AAmbulanceActor* Nearest = nullptr;
	float NearestDist = 2500.0f;
	for (TActorIterator<AAmbulanceActor> It(GetWorld()); It; ++It)
	{
		const float Dist = FVector::Dist2D(It->GetActorLocation(), SafeLocation);
		if (Dist < NearestDist)
		{
			NearestDist = Dist;
			Nearest = *It;
		}
	}

	FVector StandGround;
	if (!Nearest || !Nearest->ReserveStretcher(StandGround, StretcherStandYaw))
	{
		return false;
	}

	StretcherStandLocation = StandGround + FVector(0.0f, 0.0f, VictimGroundOffset);
	Motion = EVictimMotion::WalkingToStretcher;
	MotionElapsed = 0.0f;
	bLyingOnGround = false;
	PlayPose(DazedWalkAnim, 0.0f, true, 1.6f, 0.3f);
	return true;
}

void ACivilianVictim::UpdateStretcher(float DeltaTime)
{
	if (Motion == EVictimMotion::WalkingToStretcher)
	{
		constexpr float WalkSpeed = 105.0f;
		const FVector ToStand = StretcherStandLocation - GetActorLocation();
		const FVector NewLocation = FMath::VInterpConstantTo(GetActorLocation(), StretcherStandLocation, DeltaTime, WalkSpeed);
		SetActorLocation(NewLocation);

		// Yaklaşınca sırtını sedyeye döner
		const bool bNear = ToStand.Size2D() < 55.0f;
		const float TargetYaw = bNear ? StretcherStandYaw : ToStand.Rotation().Yaw;
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0.0f, TargetYaw, 0.0f), DeltaTime, 5.0f));

		const float YawError = FMath::Abs(FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw, StretcherStandYaw));
		if ((ToStand.Size2D() < 2.0f && YawError < 4.0f) || MotionElapsed > 12.0f)
		{
			SetActorLocationAndRotation(StretcherStandLocation, FRotator(0.0f, StretcherStandYaw, 0.0f));
			Motion = EVictimMotion::LyingOnStretcher;
			MotionElapsed = 0.0f;
			MotionDuration = BedStandTime / BedLieDownRate;
			PlayPose(BedGetUpAnim, BedStandTime, false, -BedLieDownRate, 0.4f);
		}
		return;
	}

	// Kenara oturur, bacaklarını kaldırır, sırtüstü uzanır. Model, sedyenin yüksekliğine oturma sırasında alınır
	const float Scale = VictimSkeletalMesh ? VictimSkeletalMesh->GetRelativeScale3D().X : 1.0f;
	const float LiftAlpha = FMath::SmoothStep(0.25f, 0.65f, MotionElapsed / FMath::Max(0.1f, MotionDuration));
	const float Lift = AAmbulanceActor::StretcherTopHeight - BedAnimHeight * Scale;
	if (VictimSkeletalMesh)
	{
		// Küçük ölçekli modelde yatma mesafesi de kısalır: farkı kapat
		const float Back = -87.0f * (1.0f - Scale) * LiftAlpha;
		VictimSkeletalMesh->SetRelativeLocation(FVector(Back, 0.0f, -VictimGroundOffset + Lift * LiftAlpha));
	}

	if (MotionElapsed >= MotionDuration)
	{
		Motion = EVictimMotion::None;
		bLyingOnGround = true;
		PlayPose(BedSleepAnim, 0.0f, true, 1.0f, 0.4f);
		if (bRescueBroadcastPending)
		{
			bRescueBroadcastPending = false;
			OnCivilianRescued.Broadcast(this);
		}
	}
}

bool ACivilianVictim::IsBodyPathClear(const FVector& From, const FVector& To) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return true;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(VictimBodyPath), false, this);
	if (AssistingFirefighter)
	{
		Params.AddIgnoredActor(AssistingFirefighter);
	}
	for (TActorIterator<ACivilianVictim> It(World); It; ++It)
	{
		Params.AddIgnoredActor(*It);
	}
	for (TActorIterator<AFireActor> It(World); It; ++It)
	{
		Params.AddIgnoredActor(*It);
	}

	// Bel hizası: halı ve eşik engel sayılmaz, duvar ve mobilya sayılır
	FHitResult Hit;
	return !World->SweepSingleByChannel(Hit, From, To + FVector(0.0f, 0.0f, 0.1f), FQuat::Identity,
		ECC_WorldStatic, FCollisionShape::MakeSphere(24.0f), Params) || Hit.bStartPenetrating;
}

void ACivilianVictim::UpdateCarried(float DeltaTime)
{
	if (!AssistingFirefighter)
	{
		return;
	}

	// İtfaiyecinin hemen yanında, onun yardımıyla sendeleyerek yürür
	const UCapsuleComponent* Capsule = AssistingFirefighter->GetCapsuleComponent();
	const float HalfHeight = Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 96.0f;
	FVector Desired = AssistingFirefighter->GetActorLocation() - AssistingFirefighter->GetActorRightVector() * 52.0f
		- AssistingFirefighter->GetActorForwardVector() * 8.0f;
	Desired.Z += VictimGroundOffset - HalfHeight;

	FVector HelperPoint = AssistingFirefighter->GetActorLocation();
	HelperPoint.Z += VictimGroundOffset - HalfHeight;
	if (CarryTrail.IsEmpty() || FVector::Dist(CarryTrail.Last(), HelperPoint) > 25.0f)
	{
		CarryTrail.Add(HelperPoint);
		if (CarryTrail.Num() > 40)
		{
			CarryTrail.RemoveAt(0);
		}
	}

	// Yan taraf duvarsa (dar koridor, kapı) itfaiyecinin arkasına geç
	if (!IsBodyPathClear(HelperPoint, Desired))
	{
		Desired = HelperPoint - AssistingFirefighter->GetActorForwardVector() * 58.0f;
		if (!IsBodyPathClear(HelperPoint, Desired))
		{
			for (int32 i = CarryTrail.Num() - 1; i >= 0; --i)
			{
				Desired = CarryTrail[i];
				if (FVector::Dist2D(Desired, HelperPoint) >= 48.0f)
				{
					break;
				}
			}
		}
	}

	const FVector OldLocation = GetActorLocation();

	// Araya duvar girdiyse köşeyi kesme, itfaiyecinin geçtiği yolu izle
	if (IsBodyPathClear(OldLocation, Desired))
	{
		CarryBlockedTime = 0.0f;
	}
	else
	{
		bool bFoundStep = false;
		for (int32 i = CarryTrail.Num() - 1; i >= 0; --i)
		{
			if (FVector::Dist2D(CarryTrail[i], OldLocation) > 12.0f && IsBodyPathClear(OldLocation, CarryTrail[i]))
			{
				Desired = CarryTrail[i];
				bFoundStep = true;
				break;
			}
		}
		CarryBlockedTime = bFoundStep ? 0.0f : CarryBlockedTime + DeltaTime;
		if (!bFoundStep)
		{
			if (CarryBlockedTime < 0.8f)
			{
				Desired = OldLocation;
			}
			else
			{
				// Sıkıştıysa itfaiyecinin yanındaki açık noktaya al
				CarryBlockedTime = 0.0f;
				SetActorLocation(Desired);
				return;
			}
		}
	}
	const float FollowSpeed = AssistingFirefighter->GetVelocity().Size2D() + 90.0f;
	FVector NewLocation = FMath::VInterpConstantTo(OldLocation, Desired, DeltaTime, FollowSpeed);
	NewLocation.Z = FMath::FInterpTo(OldLocation.Z, Desired.Z, DeltaTime, 10.0f);
	SetActorLocation(NewLocation);

	// Taşınırken ambulans alanına girildiyse CompleteRescue bu satırda çalışır ve itfaiyeci bağlantısını keser
	if (Motion != EVictimMotion::Carried || !AssistingFirefighter)
	{
		return;
	}
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0.0f, AssistingFirefighter->GetActorRotation().Yaw, 0.0f), DeltaTime, 5.0f));

	const float OwnSpeed = (DeltaTime > KINDA_SMALL_NUMBER) ? FVector::Dist2D(OldLocation, NewLocation) / DeltaTime : 0.0f;
	const bool bShouldWalk = bIsCurrentlyWalking ? (OwnSpeed > 12.0f) : (OwnSpeed > 30.0f);
	if (bShouldWalk != bIsCurrentlyWalking)
	{
		bIsCurrentlyWalking = bShouldWalk;
		PlayPose(bShouldWalk ? DazedWalkAnim : DazedIdleAnim, 0.0f, true, bShouldWalk ? 1.2f : 0.8f, 0.4f);
	}
	if (bIsCurrentlyWalking)
	{
		if (UVictimAnimInstance* Anim = VictimSkeletalMesh ? Cast<UVictimAnimInstance>(VictimSkeletalMesh->GetAnimInstance()) : nullptr)
		{
			Anim->SetPoseRate(FMath::Clamp(OwnSpeed / DazedWalkNaturalSpeed, 0.8f, 2.4f));
		}
	}
}

void ACivilianVictim::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateMotion(DeltaTime);

	if (bIsBeingAssisted && AssistingFirefighter && GetWorld())
	{
		APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
		const float DistToPlayer = PlayerPawn ? FVector::Dist(PlayerPawn->GetActorLocation(), GetActorLocation()) : 100000.0f;
		if (DistToPlayer < 300.0f)
		{
		}
	}
	else if (IsBeingLaidDown())
	{
		// Yere yerleşirken yazı gösterme, durum değiştirme
	}
	else if (!bIsRescued && GetWorld())
	{
		// Oyuncu yoldayken kazazedenin durumu kötüleşmez
		if (AFireMissionManager::HasPlayerReachedScene(GetWorld()))
		{
			UpdateHazardExposure(DeltaTime);
		}
		UpdateAIBehavior(DeltaTime);
		UpdateVocalCalls(DeltaTime);

		APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
		const float DistToPlayer = PlayerPawn ? FVector::Dist(PlayerPawn->GetActorLocation(), GetActorLocation()) : 100000.0f;
		if (DistToPlayer < 350.0f)
		{
			const ETriagePriority Priority = GetTriagePriority();
			const FColor TriageColor = (Priority == ETriagePriority::Critical) ? FColor::Red :
				(Priority == ETriagePriority::Serious ? FColor::Yellow : FColor::Green);

		}
	}
	else if (bIsRescued && GetWorld())
	{
		APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
		const float DistToPlayer = PlayerPawn ? FVector::Dist(PlayerPawn->GetActorLocation(), GetActorLocation()) : 100000.0f;
		if (DistToPlayer < 300.0f)
		{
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
		CollapseAnimTimer = 2.9f;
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

	if (BehaviorState != ECivilianBehaviorState::Escaping || !bHasEscapeTarget || bTrappedInVehicle)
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
		CollapseAnimTimer = 2.9f;
		return;
	}

	const FVector Dir = ToTarget.GetSafeNormal();
	StumblePhase += DeltaTime * 3.8f;

	// Sendeleme salınımı ve sağlık azaldıkça yavaşlama
	const float HealthSpeedFactor = FMath::Lerp(0.45f, 1.0f, Health / 100.0f);
	const float ArchetypeSpeedMult = (Archetype == ECivilianArchetype::SlowVulnerable) ? 0.55f : 1.0f;
	const float Speed = EscapeWalkSpeed * HealthSpeedFactor * ArchetypeSpeedMult;

	const FVector SideSway = FVector(-Dir.Y, Dir.X, 0.0f) * FMath::Sin(StumblePhase) * 14.0f * DeltaTime;
	FVector NextLoc = CurrentLoc + (Dir * Speed * DeltaTime) + SideSway;

	// Ayaklar hep zemine bassın
	FVector Ground;
	if (FindGround(NextLoc, Ground))
	{
		NextLoc.Z = FMath::FInterpTo(CurrentLoc.Z, Ground.Z + VictimGroundOffset, DeltaTime, 10.0f);
	}

	// Önünde duvar veya engel varsa durup yardım isteme durumuna geç
	const bool bBlocked = !IsBodyPathClear(CurrentLoc, FVector(NextLoc.X, NextLoc.Y, CurrentLoc.Z) + Dir * 30.0f);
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
	USoundWave* VocalSound = bPlayCough ? UFireAudioHelper::GetCivilianCoughSound() : UFireAudioHelper::GetCivilianHelpSound();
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
	if (!Firefighter || bIsRescued || bIsBeingAssisted || IsBeingLaidDown())
	{
		return;
	}

	bIsBeingAssisted = true;
	AssistingFirefighter = Firefighter;
	bIsCurrentlyWalking = false;
	Motion = EVictimMotion::Lifting;
	MotionElapsed = 0.0f;
	CarryTrail.Reset();
	CarryBlockedTime = 0.0f;

	FVector HelpPoint = GetActorLocation();
	if (bTrappedInVehicle)
	{
		// Koltuktan kapı dışına çek, dizlerinin üstüne al, ayağa kaldır
		bTrappedInVehicle = false;
		bExtractingFromVehicle = true;
		ExtractStart = GetActorLocation();
		constexpr float Rate = 0.95f;
		MotionDuration = (GetUpEnd - GetUpFromKneel) / Rate;
		PlayPose(GetUpAnim, GetUpFromKneel, false, Rate, 1.1f);
	}
	else if (bLyingOnGround)
	{
		// Kalkma animasyonu kendi başlangıç noktasından oynar: aktörü o noktaya kaydır, görüntü yerinde kalır
		const float Scale = VictimSkeletalMesh ? VictimSkeletalMesh->GetRelativeScale3D().X : 1.0f;
		HelpPoint = GetActorLocation() + GetActorRotation().RotateVector(FVector(90.0f, 0.0f, 0.0f) * Scale);
		SetActorLocation(GetActorLocation() + GetActorRotation().RotateVector(LyingToGetUpOffset * Scale));
		constexpr float Rate = 1.75f;
		MotionDuration = GetUpEnd / Rate;
		PlayPose(GetUpAnim, 0.0f, false, Rate, 0.0f);
	}
	else if (bKneeling)
	{
		constexpr float Rate = 1.35f;
		MotionDuration = (GetUpEnd - GetUpFromKneel) / Rate;
		PlayPose(GetUpAnim, GetUpFromKneel, false, Rate, 0.45f);
	}
	else
	{
		MotionDuration = 0.6f;
		PlayPose(DazedIdleAnim, 0.0f, true, 0.8f, 0.5f);
	}
	bLyingOnGround = false;

	SetBehaviorState(ECivilianBehaviorState::BeingAssisted);
	Firefighter->PlayVictimHandlingAnimation(HelpPoint, MotionDuration);
}

void ACivilianVictim::StopAssisting()
{
	AFirefighterCharacter* Helper = AssistingFirefighter;
	bIsBeingAssisted = false; // Yatırma sırasındaki konum değişimi kurtarmayı ikinci kez tetiklemesin
	BeginLayingDown(Helper);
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

	AFirefighterCharacter* Helper = AssistingFirefighter;
	bIsRescued = true;
	bTrappedInVehicle = false;

	if (VoiceAudio && VoiceAudio->IsPlaying())
	{
		VoiceAudio->Stop();
	}

	// Alana yürüyerek girdiyse olduğu yere yatırılır; uzaktaysa ambulansın yanına alınır
	if (FVector::Dist2D(GetActorLocation(), SafeLocation) > 900.0f)
	{
		static int32 RescuedCount = 0;
		RescuedCount++;
		const float OffsetY = (RescuedCount % 2 == 1) ? 90.0f : -90.0f;
		SetActorLocation(SafeLocation + FVector(0.0f, OffsetY, 85.0f));
	}

	// Önce boş sedyeye yatır; ambulans ya da boş sedye yoksa yere yerleştir
	bRescueBroadcastPending = true;
	bIsBeingAssisted = false;
	bExtractingFromVehicle = false;
	if (!TryWalkToStretcher(SafeLocation))
	{
		BeginLayingDown(Helper);
	}

	bIsBeingAssisted = false;
	AssistingFirefighter = nullptr;
	bIsCurrentlyWalking = false;
	if (Helper && Helper->AssistedVictim == this)
	{
		Helper->AssistedVictim = nullptr;
	}

	// Görev yöneticisine, kazazede yere tam yerleşince haber verilir (UpdateMotion)
	SetBehaviorState(ECivilianBehaviorState::Rescued);
}

void ACivilianVictim::ApplyCivilianClothing()
{
	// Gerçekçi modellerin kendi kıyafet dokusu var
	if (!VictimSkeletalMesh || bUsingRealHuman)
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
