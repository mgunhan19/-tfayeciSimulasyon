// Copyright Epic Games, Inc. All Rights Reserved.

#include "FireStationPole.h"
#include "GameFramework/SpringArmComponent.h"
#include "FireHintSubsystem.h"
#include "FirefighterCharacter.h"
#include "FireMissionManager.h"
#include "FireAudioHelper.h"
#include "VictimAnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/AudioComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	/** Gövdenin direğe uzaklığı (cm): eller direği kavrar, göğüs değmez */
	constexpr float GripRadius = 33.0f;
	/** İnişten sonra direkten ayrılınan uzaklık (cm) */
	constexpr float StepOffRadius = 64.0f;
	constexpr float ReachTime = 0.55f;
	constexpr float LandTime = 0.70f;
	constexpr float StandHeight = 98.0f;
	/** Yere basana kadar kameranın döndüğü açı; kalanı direkten ayrılırken tamamlanır */
	constexpr float LandViewYaw = 105.0f;
}

AFireStationPole::AFireStationPole()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	// Parlak pirinç itfaiye direği modeli
	PoleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PoleMesh"));
	PoleMesh->SetupAttachment(RootComponent);
	PoleMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 230.0f));
	PoleMesh->SetRelativeScale3D(FVector(0.11f, 0.11f, 4.5f));
	PoleMesh->SetCollisionProfileName(TEXT("BlockAll"));
	PoleMesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore); // Direk kamerayı oyuncunun içine itmesin

	// Üst kat iniş tetikleyicisi
	TopTriggerZone = CreateDefaultSubobject<USphereComponent>(TEXT("TopTriggerZone"));
	TopTriggerZone->SetupAttachment(RootComponent);
	TopTriggerZone->SetRelativeLocation(FVector(0.0f, 0.0f, 440.0f));
	TopTriggerZone->SetSphereRadius(180.0f);
	TopTriggerZone->SetCollisionResponseToAllChannels(ECR_Ignore);
	TopTriggerZone->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	TopTriggerZone->OnComponentBeginOverlap.AddDynamic(this, &AFireStationPole::OnTopTriggerBeginOverlap);

	// Alt kat varış noktası
	BottomLandingZone = CreateDefaultSubobject<USphereComponent>(TEXT("BottomLandingZone"));
	BottomLandingZone->SetupAttachment(RootComponent);
	BottomLandingZone->SetRelativeLocation(FVector(0.0f, 0.0f, 30.0f));
	BottomLandingZone->SetSphereRadius(160.0f);
	BottomLandingZone->SetCollisionProfileName(TEXT("NoCollision"));

	// Acil Durum Yangın İhbar Lambası (göz almayan dengeli kırmızı çakar)
	AlarmBeaconLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("AlarmBeaconLight"));
	AlarmBeaconLight->SetupAttachment(RootComponent);
	AlarmBeaconLight->SetRelativeLocation(FVector(0.0f, 0.0f, 470.0f));
	AlarmBeaconLight->SetLightColor(FLinearColor(1.0f, 0.1f, 0.05f));
	AlarmBeaconLight->IntensityUnits = ELightUnits::Candelas;
	AlarmBeaconLight->Intensity = 0.0f;
	AlarmBeaconLight->AttenuationRadius = 650.0f;
	AlarmBeaconLight->SetCastShadows(false);

	// Direk sürtünme & kayma sesi
	SlideAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("SlideAudio"));
	SlideAudio->SetupAttachment(RootComponent);
	SlideAudio->bAutoActivate = false;
}

void AFireStationPole::BeginPlay()
{
	Super::BeginPlay();

	// Haritaya kayıtlı eski direklerde de geçerli olsun
	PoleMesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	UStaticMesh* CylinderMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	if (CylinderMesh && PoleMesh && !PoleMesh->GetStaticMesh())
	{
		PoleMesh->SetStaticMesh(CylinderMesh);
		if (BaseMat)
		{
			if (UMaterialInstanceDynamic* BrassMat = UMaterialInstanceDynamic::Create(BaseMat, this))
			{
				BrassMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.88f, 0.72f, 0.22f));
				PoleMesh->SetMaterial(0, BrassMat);
			}
		}
	}
}

void AFireStationPole::ActivateAlarm(bool bPlaySound)
{
	InitialCountdown = 0.0f;
	if (!bAlarmActive)
	{
		bAlarmActive = true;
		if (bPlaySound && GetWorld())
		{
			UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetStationAlarmSound(), GetActorLocation() + FVector(0.0f, 0.0f, TopZ), 0.6f * UFireAudioHelper::GetEffectiveVolume());
		}
	}
}

void AFireStationPole::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// İhbar gelene kadar kırmızı ışık kapalı bekler; ihbar gelince senkronize yanıp söner
	if (!bAlarmActive && InitialCountdown > 0.0f)
	{
		InitialCountdown -= DeltaTime;
		if (AlarmBeaconLight)
		{
			AlarmBeaconLight->SetIntensity(0.0f);
		}

		if (InitialCountdown <= 0.0f)
		{
			ActivateAlarm(false);
		}
	}
	else if (bAlarmActive)
	{
		AlarmLightPulse += DeltaTime * 6.0f;
		if (AlarmBeaconLight)
		{
			AlarmBeaconLight->SetIntensity(18.0f + 16.0f * FMath::Sin(AlarmLightPulse));
		}
	}

	if (!bIsSliding || !SlidingCharacter)
	{
		return;
	}

	const float Step = FMath::Min(DeltaTime, 0.05f);
	SlideElapsed += Step;
	PhaseTime += Step;
	APlayerController* PC = Cast<APlayerController>(SlidingCharacter->GetController());

	// 1. Direğe uzan ve tutun
	if (SlidePhase == ESlidePhase::Reach)
	{
		const float Alpha = FMath::SmoothStep(0.0f, 1.0f, PhaseTime / ReachTime);
		const float Rad = FMath::DegreesToRadians(StartAngle);
		FVector OnPole = GetActorLocation() + FVector(FMath::Cos(Rad), FMath::Sin(Rad), 0.0f) * GripRadius;
		OnPole.Z = SlideStartZ;
		const FRotator FacePole(0.0f, StartAngle + 180.0f, 0.0f);
		SlidingCharacter->SetActorLocationAndRotation(FMath::Lerp(ReachStart, OnPole, Alpha),
			FQuat::Slerp(ReachStartRotation.Quaternion(), FacePole.Quaternion(), Alpha), false, nullptr, ETeleportType::TeleportPhysics);
		UpdateGrip(Alpha);
		if (PC)
		{
			PC->SetControlRotation(SavedControlRotation);
		}
		if (PhaseTime >= ReachTime)
		{
			SlidePhase = ESlidePhase::Slide;
			PhaseTime = 0.0f;
			if (SlideAudio)
			{
				SlideAudio->Play();
			}
		}
		return;
	}

	const float GroundZ = GetActorLocation().Z + StandHeight;

	// 2. Direğin çevresinde dönerek kay
	if (SlidePhase == ESlidePhase::Slide)
	{
		// [S] veya [F] basılı: hızlan, [W] veya boşluk basılı: eldivenle frenle
		float TargetSpeed = SlideSpeed;
		if (PC)
		{
			if (PC->IsInputKeyDown(EKeys::S) || PC->IsInputKeyDown(EKeys::F))
			{
				TargetSpeed = MaxSafeSlideSpeed;
			}
			else if (PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::SpaceBar))
			{
				TargetSpeed = MinSafeSlideSpeed;
			}
		}

		// Yere yaklaşınca bacaklarla frenler
		const float RemainingZ = FMath::Max(0.0f, CurrentSlideZ - GroundZ);
		if (RemainingZ < 95.0f)
		{
			TargetSpeed = FMath::Lerp(48.0f, TargetSpeed, RemainingZ / 95.0f);
		}
		CurrentSlideSpeed = FMath::FInterpTo(CurrentSlideSpeed, TargetSpeed, Step, 5.0f);
		CurrentSlideZ -= CurrentSlideSpeed * Step;

		const float Progress = FMath::Clamp((SlideStartZ - CurrentSlideZ) / FMath::Max(1.0f, SlideStartZ - GroundZ), 0.0f, 1.0f);
		CurrentAngle = StartAngle + SpinDegrees * FMath::InterpEaseInOut(0.0f, 1.0f, Progress, 1.3f);
		PlaceOnPole(CurrentAngle, GripRadius, CurrentSlideZ);
		UpdateGrip(1.0f);

		// Kamera karakterle dönmez; kat boşluğunun kirişinin altına inince garaja bakan yöne dönmeye başlar
		if (PC)
		{
			const float SpeedNorm = FMath::Clamp(CurrentSlideSpeed / MaxSafeSlideSpeed, 0.3f, 1.0f);
			FRotator View = SavedControlRotation;
			View.Yaw += LandViewYaw * FMath::SmoothStep(0.72f, 1.0f, Progress);
			View.Roll += FMath::Sin(SlideElapsed * 11.0f) * CameraShakeAmplitudeDeg * 0.35f * SpeedNorm;
			PC->SetControlRotation(View);
		}

		if (SlideAudio && SlideAudio->IsPlaying())
		{
			SlideAudio->SetPitchMultiplier(FMath::Lerp(0.85f, 1.25f, FMath::Clamp((CurrentSlideSpeed - MinSafeSlideSpeed) / FMath::Max(1.0f, MaxSafeSlideSpeed - MinSafeSlideSpeed), 0.0f, 1.0f)));
		}
		UFireHintSubsystem::Show(this, 53, 0.1f, FColor::Cyan, TEXT("[S] Hızlan   [W] Yavaşla"));

		if (CurrentSlideZ <= GroundZ)
		{
			CurrentSlideZ = GroundZ;
			SlidePhase = ESlidePhase::Land;
			PhaseTime = 0.0f;
			if (SlideAudio)
			{
				SlideAudio->Stop();
			}
			if (UVictimAnimInstance* Anim = GetPoleAnim())
			{
				Anim->PlayPose(LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jump/MM_Land.MM_Land")), 0.0f, false, 1.0f, 0.12f);
			}
		}
		return;
	}

	// 3. Yere bas, direği bırak ve garaja dön
	const float Alpha = FMath::Clamp(PhaseTime / LandTime, 0.0f, 1.0f);
	PlaceOnPole(0.0f, FMath::Lerp(GripRadius, StepOffRadius, FMath::SmoothStep(0.15f, 0.9f, Alpha)), GroundZ);
	SlidingCharacter->SetActorRotation(FRotator(0.0f, 180.0f + 180.0f * FMath::SmoothStep(0.25f, 1.0f, Alpha), 0.0f));
	UpdateGrip(1.0f - FMath::SmoothStep(0.0f, 0.45f, Alpha));
	if (PC)
	{
		PC->SetControlRotation(FRotator(FMath::Lerp(SavedControlRotation.Pitch, -8.0f, Alpha),
			SavedControlRotation.Yaw + FMath::Lerp(LandViewYaw, 180.0f, FMath::SmoothStep(0.0f, 1.0f, Alpha)), 0.0f));
	}
	if (Alpha >= 1.0f)
	{
		EndSlide();
	}
}

UVictimAnimInstance* AFireStationPole::GetPoleAnim() const
{
	USkeletalMeshComponent* Body = SlidingCharacter ? SlidingCharacter->GetMesh() : nullptr;
	return Body ? Cast<UVictimAnimInstance>(Body->GetAnimInstance()) : nullptr;
}

void AFireStationPole::PlaceOnPole(float AngleDegrees, float Radius, float Z)
{
	const float Rad = FMath::DegreesToRadians(AngleDegrees);
	FVector Loc = GetActorLocation() + FVector(FMath::Cos(Rad), FMath::Sin(Rad), 0.0f) * Radius;
	Loc.Z = Z;
	SlidingCharacter->SetActorLocationAndRotation(Loc, FRotator(0.0f, FRotator::NormalizeAxis(AngleDegrees + 180.0f), 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
}

void AFireStationPole::UpdateGrip(float Alpha)
{
	UVictimAnimInstance* Anim = GetPoleAnim();
	if (!Anim)
	{
		return;
	}
	const FVector PoleAtBody(GetActorLocation().X, GetActorLocation().Y, SlidingCharacter->GetActorLocation().Z);
	Anim->PoleLocal = SlidingCharacter->GetMesh()->GetComponentTransform().InverseTransformPosition(PoleAtBody);
	Anim->PoleGripAlpha = FMath::Clamp(Alpha, 0.0f, 1.0f);
	Anim->PoleTime = SlideElapsed;
}

void AFireStationPole::OnTopTriggerBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// Otomatik kayma yok: Oyuncu direği [F] ile kullanabilir veya alternatif olarak merdiven/atlama yapabilir.
}

void AFireStationPole::StartSlide(AFirefighterCharacter* Firefighter)
{
	if (!Firefighter || bIsSliding) return;

	if (Firefighter->bIsSleepingInBed)
	{
		return;
	}

	// Önce dolaptan itfaiye koruyucu kıyafeti, kask ve SCBA oksijen tüpünü giymeden direğe inilmez!
	if (!Firefighter->bHasEquippedTurnoutGear)
	{
		if (GetWorld())
		{
			for (TActorIterator<AFireMissionManager> MgrIt(GetWorld()); MgrIt; ++MgrIt)
			{
				MgrIt->ShowHUDWarning(
					TEXT("TECHIZAT EKSIK! Once kirmizi dolaptan itfaiye kiyafeti, kask ve SCBA tupunu giy ([E])!"),
					4.0f, FLinearColor(1.0f, 0.55f, 0.12f, 1.0f));
				break;
			}
		}
		return;
	}

	// Yataktan kalkmış oyuncu direğe geldiğinde alarm gecikmesi kaymayı asla engellemesin
	if (InitialCountdown > 0.0f)
	{
		ActivateAlarm(false);
	}

	SlidingCharacter = Firefighter;
	bIsSliding = true;
	SlideElapsed = 0.0f;
	PhaseTime = 0.0f;
	SlidePhase = ESlidePhase::Reach;
	CurrentSlideSpeed = SlideSpeed;
	CurrentSlideZ = FMath::Max(Firefighter->GetActorLocation().Z, GetActorLocation().Z + TopZ + 44.0f);
	SlideStartZ = CurrentSlideZ;
	ReachStart = Firefighter->GetActorLocation();
	ReachStartRotation = Firefighter->GetActorRotation();

	// Oyuncu direğe hangi yandan geldiyse oradan tutunur; en az üçte iki tur döner ve garaja bakan yanda iner
	const FVector FromPole = ReachStart - GetActorLocation();
	StartAngle = FromPole.SizeSquared2D() > 25.0 ? FMath::RadiansToDegrees(FMath::Atan2(FromPole.Y, FromPole.X)) : 180.0f;
	SpinDegrees = FMath::Fmod(720.0f - StartAngle, 360.0f);
	if (SpinDegrees < 240.0f)
	{
		SpinDegrees += 360.0f;
	}
	CurrentAngle = StartAngle;

	if (APlayerController* PC = Cast<APlayerController>(SlidingCharacter->GetController()))
	{
		SavedControlRotation = FRotator(-6.0f, 180.0f, 0.0f);
		PC->SetControlRotation(SavedControlRotation);
	}

	if (SlidingCharacter->GetCharacterMovement())
	{
		SlidingCharacter->GetCharacterMovement()->DisableMovement();
		SlidingCharacter->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	}

	// Ayak IK'sı ayakları zemine çekmesin diye kayarken sade animasyon oynatıcı kullanılır
	if (USkeletalMeshComponent* Body = SlidingCharacter->GetMesh())
	{
		SavedAnimClass = Body->GetAnimClass();
		Body->SetAnimInstanceClass(UVictimAnimInstance::StaticClass());
		if (UVictimAnimInstance* Anim = GetPoleAnim())
		{
			Anim->PlayPose(LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle")), 0.0f, true, 1.0f, 0.0f);
		}
		UpdateGrip(0.0f);
	}

	if (USpringArmComponent* Boom = SlidingCharacter->GetCameraBoom())
	{
		Boom->TargetArmLength = 235.0f;
		Boom->SocketOffset = FVector(0.0f, 22.0f, 25.0f);
		Boom->ProbeSize = 6.0f;
		Boom->bEnableCameraLag = false;
	}

	if (SlideAudio)
	{
		UFireAudioHelper::ConfigureAudioComponent(SlideAudio, EFireAudioCategory::Equipment);
		SlideAudio->SetSound(UFireAudioHelper::GetPoleSlideSound());
		SlideAudio->SetVolumeMultiplier(0.95f * UFireAudioHelper::GetEffectiveVolume());
	}
}

void AFireStationPole::EndSlide()
{
	if (!SlidingCharacter) return;

	if (SlideAudio && SlideAudio->IsPlaying())
	{
		SlideAudio->Stop();
	}

	// Kamera roll açısını temizle ve kontrolü tamamen serbest bırak
	if (APlayerController* PC = Cast<APlayerController>(SlidingCharacter->GetController()))
	{
		PC->SetControlRotation(FRotator(-8.0f, 0.0f, 0.0f));
	}
	if (USpringArmComponent* Boom = SlidingCharacter->GetCameraBoom())
	{
		Boom->TargetArmLength = 260.0f;
		Boom->SocketOffset = FVector(0.0f, 45.0f, 45.0f);
		Boom->ProbeSize = 12.0f;
		Boom->bEnableCameraLag = true;
	}

	PlaceOnPole(0.0f, StepOffRadius, GetActorLocation().Z + StandHeight);
	SlidingCharacter->SetActorRotation(FRotator::ZeroRotator);
	if (USkeletalMeshComponent* Body = SlidingCharacter->GetMesh())
	{
		if (SavedAnimClass)
		{
			Body->SetAnimInstanceClass(SavedAnimClass);
		}
	}

	if (SlidingCharacter->GetCharacterMovement())
	{
		SlidingCharacter->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		SlidingCharacter->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	}

	AFirefighterCharacter* SlidChar = SlidingCharacter;
	bIsSliding = false;
	SlidingCharacter = nullptr;

	OnPoleSlid.Broadcast(SlidChar);
}
