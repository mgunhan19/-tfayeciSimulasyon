// Copyright Epic Games, Inc. All Rights Reserved.

#include "ScenarioIntroDirector.h"
#include "ScenarioDataAsset.h"
#include "FireMissionManager.h"
#include "FireAudioHelper.h"
#include "FireTruckVehicle.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "LevelSequence.h"
#include "LevelSequencePlayer.h"
#include "LevelSequenceActor.h"
#include "EngineUtils.h"

AScenarioIntroDirector::AScenarioIntroDirector()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	IntroCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("IntroCamera"));
	IntroCamera->SetupAttachment(RootComponent);
	IntroCamera->FieldOfView = 72.0f;
	IntroCamera->PostProcessSettings.bOverride_VignetteIntensity = true;
	IntroCamera->PostProcessSettings.VignetteIntensity = 0.42f;
	IntroCamera->PostProcessSettings.bOverride_BloomIntensity = true;
	IntroCamera->PostProcessSettings.BloomIntensity = 0.15f;

	RadioAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("RadioAudio"));
	RadioAudio->SetupAttachment(RootComponent);
	RadioAudio->bAutoActivate = false;
	RadioAudio->bAllowSpatialization = false;

	SirenAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("SirenAudio"));
	SirenAudio->SetupAttachment(RootComponent);
	SirenAudio->bAutoActivate = false;
	SirenAudio->bAllowSpatialization = false;
}

void AScenarioIntroDirector::StartIntro(UScenarioDataAsset* ScenarioData, AFireMissionManager* MissionManager)
{
	CachedScenario = ScenarioData;
	CachedManager = MissionManager;
	ElapsedTime = 0.0f;
	bIsPlaying = true;
	bRadioPlayed = false;
	bUsingLevelSequence = false;

	DurationSeconds = ScenarioData ? FMath::Clamp(ScenarioData->IntroDurationSeconds, 4.0f, 20.0f) : 10.0f;
	DisplayTitle = ScenarioData ? ScenarioData->ScenarioName.ToString() : TEXT("ACİL MÜDAHALE OPERASYONU");
	DisplaySubtitle = ScenarioData ? ScenarioData->LocationSubtitle.ToString() : TEXT("Olay Yeri İntikali");

	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (PC)
	{
		PC->SetIgnoreMoveInput(true);
		PC->SetIgnoreLookInput(true);
		PC->bShowMouseCursor = false;
		PC->SetInputMode(FInputModeGameOnly());
	}

	// 1. Öncelik: Level Sequence varlığı atanmışsa gerçek Sequencer oynat
	if (ScenarioData && !ScenarioData->IntroSequence.IsNull())
	{
		if (ULevelSequence* LoadedSeq = ScenarioData->IntroSequence.LoadSynchronous())
		{
			FMovieSceneSequencePlaybackSettings Settings;
			Settings.bAutoPlay = true;
			Settings.bPauseAtEnd = false;
			ALevelSequenceActor* OutActor = nullptr;
			SequencePlayer = ULevelSequencePlayer::CreateLevelSequencePlayer(GetWorld(), LoadedSeq, Settings, OutActor);
			SequenceActor = OutActor;
			if (SequencePlayer)
			{
				bUsingLevelSequence = true;
				SequencePlayer->Play();
			}
		}
	}

	// 2. Yedek/Tamamlayıcı: Pürüzsüz 3 noktalı sinematik dolly/crane kamera rayı
	if (!bUsingLevelSequence)
	{
		const FVector StartPos = EvaluateCameraRail(0.0f);
		const FVector FocusPt = CachedScenario ? CachedScenario->CamFocusTarget : FVector::ZeroVector;
		SetActorLocationAndRotation(StartPos, (FocusPt - StartPos).Rotation());

		if (PC)
		{
			PC->SetViewTargetWithBlend(this, 0.0f);
		}
	}

	// Sinematik ses atmosferi: uzak itfaiye sireni (hafif) + telsiz anonsu
	if (SirenAudio && UFireAudioHelper::GetFireTruckSirenSound())
	{
		SirenAudio->SetSound(UFireAudioHelper::GetFireTruckSirenSound());
		SirenAudio->SetVolumeMultiplier(0.28f * UFireAudioHelper::GetEffectiveVolume());
		SirenAudio->Play();
	}
}

FVector AScenarioIntroDirector::EvaluateCameraRail(float Alpha) const
{
	const FVector P0 = CachedScenario ? CachedScenario->CamStartLocation : FVector(-2000.0f, -1000.0f, 850.0f);
	const FVector P1 = CachedScenario ? CachedScenario->CamMidLocation : FVector(-900.0f, 700.0f, 450.0f);
	const FVector P2 = CachedScenario ? CachedScenario->CamEndLocation : FVector(-800.0f, -200.0f, 240.0f);

	// Kuadratik Bezier eğrisi + yumuşak SmoothStep zamanlama
	const float T = FMath::SmoothStep(0.0f, 1.0f, FMath::Clamp(Alpha, 0.0f, 1.0f));
	const float Inv = 1.0f - T;
	return (Inv * Inv) * P0 + (2.0f * Inv * T) * P1 + (T * T) * P2;
}

void AScenarioIntroDirector::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bIsPlaying)
	{
		return;
	}

	ElapsedTime += DeltaTime;

	// 1.5 saniyede ihbar telsiz sesini çal
	if (!bRadioPlayed && ElapsedTime >= 1.4f)
	{
		bRadioPlayed = true;
		if (RadioAudio && UFireAudioHelper::GetRadioStaticSound())
		{
			RadioAudio->SetSound(UFireAudioHelper::GetRadioStaticSound());
			RadioAudio->SetVolumeMultiplier(0.55f * UFireAudioHelper::GetEffectiveVolume());
			RadioAudio->Play();
		}
	}

	// Space / Enter ile sinematiği anında atlama
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
	{
		if (ElapsedTime > 0.45f && (PC->WasInputKeyJustPressed(EKeys::SpaceBar) || PC->WasInputKeyJustPressed(EKeys::Enter)))
		{
			SkipOrFinishIntro();
			return;
		}
	}

	const float Alpha = FMath::Clamp(ElapsedTime / FMath::Max(1.0f, DurationSeconds), 0.0f, 1.0f);

	// Siren sesini son 2 saniyede yumuşakça azalt
	if (SirenAudio && SirenAudio->IsPlaying() && Alpha > 0.78f)
	{
		const float FadeOut = FMath::Clamp((1.0f - Alpha) / 0.22f, 0.0f, 1.0f);
		SirenAudio->SetVolumeMultiplier(0.28f * FadeOut * UFireAudioHelper::GetEffectiveVolume());
	}

	if (!bUsingLevelSequence)
	{
		const FVector BasePos = EvaluateCameraRail(Alpha);
		// Hafif el kamerası sallantısı (sinematik gerçekçilik)
		const float ShakeX = FMath::PerlinNoise1D(ElapsedTime * 2.4f) * HandheldShakeAmplitude;
		const float ShakeY = FMath::PerlinNoise1D(ElapsedTime * 2.4f + 13.7f) * HandheldShakeAmplitude;
		const float ShakeZ = FMath::PerlinNoise1D(ElapsedTime * 1.9f + 29.3f) * HandheldShakeAmplitude * 0.7f;

		const FVector FinalPos = BasePos + FVector(ShakeX, ShakeY, ShakeZ);
		const FVector FocusPt = CachedScenario ? CachedScenario->CamFocusTarget : FVector::ZeroVector;
		FRotator LookRot = (FocusPt - FinalPos).Rotation();
		LookRot.Roll = FMath::Sin(ElapsedTime * 1.3f) * 0.65f;

		SetActorLocationAndRotation(FinalPos, LookRot);
	}

	if (ElapsedTime >= DurationSeconds)
	{
		SkipOrFinishIntro();
	}
}

void AScenarioIntroDirector::SkipOrFinishIntro()
{
	if (!bIsPlaying)
	{
		return;
	}
	bIsPlaying = false;

	if (SequencePlayer)
	{
		SequencePlayer->Stop();
		SequencePlayer = nullptr;
	}
	if (SirenAudio) SirenAudio->Stop();
	if (RadioAudio) RadioAudio->Stop();

	if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
	{
		if (APawn* PlayerPawn = PC->GetPawn())
		{
			PC->SetViewTargetWithBlend(PlayerPawn, 0.65f, VTBlend_Cubic);
		}
		PC->SetIgnoreMoveInput(false);
		PC->SetIgnoreLookInput(false);
		PC->bShowMouseCursor = false;
		PC->SetInputMode(FInputModeGameOnly());
	}

	if (CachedManager)
	{
		CachedManager->FinishIntroCinematic();
	}

	SetLifeSpan(1.0f);
}
