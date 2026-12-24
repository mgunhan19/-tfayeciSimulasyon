// Copyright Epic Games, Inc. All Rights Reserved.

#include "FireStationPole.h"
#include "GameFramework/SpringArmComponent.h"
#include "FireHintSubsystem.h"
#include "FirefighterCharacter.h"
#include "FireMissionManager.h"
#include "FireAudioHelper.h"
#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/AudioComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"
#include "Kismet/GameplayStatics.h"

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

	// İstasyon Direğinden Yavaş & Kontrollü Kayma Süreci (3.5 - 4.5 sn)
	if (bIsSliding && SlidingCharacter)
	{
		SlideElapsed += DeltaTime;

		// İsteğe bağlı hız kontrolü: [S] veya [F] basılı tut -> güvenli sınırda hızlan, [W] basılı tut -> eldiven freni
		float TargetSpeed = SlideSpeed;
		APlayerController* PC = Cast<APlayerController>(SlidingCharacter->GetController());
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

		// İnişe yaklaşırken otomatik yumuşak yavaşlama (bacaklarla frenleme — ayaklar zemine tam basar!)
		const float GroundTargetZ = GetActorLocation().Z + 98.0f;
		const float RemainingZ = FMath::Max(0.0f, CurrentSlideZ - GroundTargetZ);
		if (RemainingZ < 95.0f)
		{
			TargetSpeed = FMath::Lerp(48.0f, TargetSpeed, RemainingZ / 95.0f);
		}

		CurrentSlideSpeed = FMath::FInterpTo(CurrentSlideSpeed, TargetSpeed, DeltaTime, 5.0f);
		CurrentSlideZ -= CurrentSlideSpeed * DeltaTime;

		// Direğe tutunma pozisyonu + hafif spiral/dikey hareket
		FVector NewLoc = GetActorLocation();
		NewLoc.X += 34.0f;
		NewLoc.Z = CurrentSlideZ;
		SlidingCharacter->SetActorLocation(NewLoc, false, nullptr, ETeleportType::TeleportPhysics);

		// Direğe dönük duruş
		const FRotator FacingPole = (GetActorLocation() - NewLoc).GetSafeNormal2D().Rotation();
		SlidingCharacter->SetActorRotation(FacingPole);

		// Hafif kamera sallantısı (sürtünme titreşimi)
		if (PC && CameraShakeAmplitudeDeg > 0.0f)
		{
			const float SpeedNorm = FMath::Clamp(CurrentSlideSpeed / MaxSafeSlideSpeed, 0.3f, 1.0f);
			const float RollWobble = FMath::Sin(SlideElapsed * 16.0f) * CameraShakeAmplitudeDeg * SpeedNorm;
			const float PitchWobble = FMath::Cos(SlideElapsed * 11.0f) * (CameraShakeAmplitudeDeg * 0.45f) * SpeedNorm;
			FRotator ShakeRot = SavedControlRotation;
			ShakeRot.Roll += RollWobble;
			ShakeRot.Pitch += PitchWobble;
			PC->SetControlRotation(ShakeRot);
		}

		// Eldiven sürtünme efekti (el hizasında hafif toz/sürtünme parçacıkları)
		if (GetWorld() && FMath::FRand() < 0.55f)
		{
			const FVector GlovePos = GetActorLocation() + FVector(16.0f, FMath::FRandRange(-8.0f, 8.0f), (CurrentSlideZ - GetActorLocation().Z) + 42.0f);
			DrawDebugPoint(GetWorld(), GlovePos, 6.0f, FColor(235, 220, 185), false, 0.14f);
		}

		if (SlideAudio && SlideAudio->IsPlaying())
		{
			SlideAudio->SetPitchMultiplier(FMath::Lerp(0.85f, 1.25f, FMath::Clamp((CurrentSlideSpeed - MinSafeSlideSpeed) / FMath::Max(1.0f, MaxSafeSlideSpeed - MinSafeSlideSpeed), 0.0f, 1.0f)));
		}

		if (GEngine)
		{
			const float ProgressPct = FMath::Clamp(1.0f - (RemainingZ / FMath::Max(1.0f, TopZ - BottomZ)), 0.0f, 1.0f) * 100.0f;
			UFireHintSubsystem::Show(this, 53, 0.1f, FColor::Cyan,
				FString::Printf(TEXT("🚒 [DİREKTEN İNİŞ: %%%.0f] [S/F] Hızlan  |  [W] Eldiven Freni"), ProgressPct));
		}

		if (CurrentSlideZ <= GroundTargetZ)
		{
			EndSlide();
		}
	}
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
	CurrentSlideSpeed = SlideSpeed;
	CurrentSlideZ = FMath::Max(Firefighter->GetActorLocation().Z, GetActorLocation().Z + TopZ + 44.0f);

	if (APlayerController* PC = Cast<APlayerController>(SlidingCharacter->GetController()))
	{
		// Kamera karakterin arkasında, kat boşluğunun içinde iner
		SavedControlRotation = FRotator(-6.0f, 180.0f, 0.0f);
		PC->SetControlRotation(SavedControlRotation);
	}

	if (SlidingCharacter->GetCharacterMovement())
	{
		SlidingCharacter->GetCharacterMovement()->DisableMovement();
		SlidingCharacter->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	}

	if (USpringArmComponent* Boom = SlidingCharacter->GetCameraBoom())
	{
		Boom->TargetArmLength = 210.0f;
		Boom->SocketOffset = FVector(0.0f, 22.0f, 35.0f);
		Boom->ProbeSize = 6.0f;
		Boom->bEnableCameraLag = false;
	}

	if (SlideAudio)
	{
		UFireAudioHelper::ConfigureAudioComponent(SlideAudio, EFireAudioCategory::Equipment);
		SlideAudio->SetSound(UFireAudioHelper::GetPoleSlideSound());
		SlideAudio->SetVolumeMultiplier(0.95f * UFireAudioHelper::GetEffectiveVolume());
		SlideAudio->Play();
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(50, 5.0f, FColor::Yellow,
			TEXT("🚒 [İSTASYON DİREĞİNDEN İNİLİYOR] [S/F] Hızlan | [W] Eldiven Freni — Garaja iniş..."));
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
		FRotator CleanRot = PC->GetControlRotation();
		CleanRot.Roll = 0.0f;
		CleanRot.Yaw = 0.0f;
		PC->SetControlRotation(CleanRot);
	}
	if (USpringArmComponent* Boom = SlidingCharacter->GetCameraBoom())
	{
		Boom->TargetArmLength = 260.0f;
		Boom->SocketOffset = FVector(0.0f, 45.0f, 45.0f);
		Boom->ProbeSize = 12.0f;
		Boom->bEnableCameraLag = true;
	}

	// Garajda itfaiye aracının yanındaki temiz alana indir (ayaklar tam zemine basar, araca dönük!)
	const FVector LandingLoc = GetActorLocation() + FVector(135.0f, 0.0f, 98.0f);
	SlidingCharacter->SetActorLocationAndRotation(LandingLoc, FRotator(0.0f, 0.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);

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
