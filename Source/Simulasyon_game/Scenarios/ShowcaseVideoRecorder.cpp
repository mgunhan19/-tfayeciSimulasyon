// Copyright Epic Games, Inc. All Rights Reserved.

#include "Scenarios/ShowcaseVideoRecorder.h"
#include "FireSimulationHUD.h"
#include "FirefighterCharacter.h"
#include "FireTruckVehicle.h"
#include "FireExtinguisher.h"
#include "FireGearLockerActor.h"
#include "FireMissionManager.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Slate/SceneViewport.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformMisc.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"

AShowcaseVideoRecorder::AShowcaseVideoRecorder()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
}

AShowcaseVideoRecorder::~AShowcaseVideoRecorder()
{
	if (bCaptureStarted && !bFinalized)
	{
		StopCaptureAndExit();
	}
}

void AShowcaseVideoRecorder::BeginPlay()
{
	Super::BeginPlay();

	FParse::Value(FCommandLine::Get(), TEXT("ShowcaseCapture="), ClipName);
	FParse::Value(FCommandLine::Get(), TEXT("ShowcaseMode="), ShowcaseMode);
	FParse::Value(FCommandLine::Get(), TEXT("ShowcaseDuration="), TargetDuration);

	if (ClipName.IsEmpty())
	{
		Destroy();
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("SHOWCASE_REC: Armed Clip='%s' Mode='%s' Duration=%.1fs"), *ClipName, *ShowcaseMode, TargetDuration);
}

void AShowcaseVideoRecorder::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (bCaptureStarted && !bFinalized)
	{
		bFinalized = true;
		if (FrameGrabber.IsValid())
		{
			FrameGrabber->StopCapturingFrames();
			FrameGrabber->Shutdown();
			FrameGrabber.Reset();
		}
		if (FFmpegPipe)
		{
			_pclose(FFmpegPipe);
			FFmpegPipe = nullptr;
		}
	}
	Super::EndPlay(EndPlayReason);
}

void AShowcaseVideoRecorder::StartCapture()
{
	if (bCaptureStarted || !GEngine || !GEngine->GameViewport) return;

	FSceneViewport* RawSceneVP = GEngine->GameViewport->GetGameViewport();
	if (!RawSceneVP) return;

	const FIntPoint VPSize = RawSceneVP->GetSize();
	if (VPSize.X < 640 || VPSize.Y < 360) return;

	CaptureSize = FIntPoint(VPSize.X & ~1, VPSize.Y & ~1);
	const FString OutDir = TEXT("C:\\Users\\mgunh\\Desktop\\Simulasyon_game\\YouTube_Export\\Showcase_Clips");
	IFileManager::Get().MakeDirectory(*OutDir, true);

	const FString OutMp4 = FPaths::Combine(OutDir, ClipName + TEXT(".mp4"));
	const FString PipeBat = FPaths::Combine(OutDir, TEXT("_pipe_") + ClipName + TEXT(".cmd"));

	const FString BatContent = FString::Printf(
		TEXT("@echo off\r\nffmpeg -y -hide_banner -loglevel error -f rawvideo -pix_fmt bgra -s %dx%d -r 30 -i - -c:v libx264 -preset veryfast -crf 17 -pix_fmt yuv420p \"%s\"\r\n"),
		CaptureSize.X, CaptureSize.Y, *OutMp4);
	FFileHelper::SaveStringToFile(BatContent, *PipeBat, FFileHelper::EEncodingOptions::ForceAnsi);

	FFmpegPipe = _popen(TCHAR_TO_ANSI(*PipeBat), "wb");
	if (!FFmpegPipe) return;

	TSharedRef<FSceneViewport> SceneVPShared = MakeShareable(RawSceneVP, [](FSceneViewport*) {});
	FrameGrabber = MakeUnique<FFrameGrabber>(SceneVPShared, CaptureSize, PF_B8G8R8A8, 4);
	FrameGrabber->StartCapturingFrames();

	bCaptureStarted = true;
	LastFrameWallTime = FPlatformTime::Seconds() - 0.05;
}

void AShowcaseVideoRecorder::PumpCapture()
{
	if (!bCaptureStarted)
	{
		StartCapture();
		if (!bCaptureStarted) return;
	}

	if (!FrameGrabber.IsValid() || !FFmpegPipe) return;

	TArray<FCapturedFrameData> Frames = FrameGrabber->GetCapturedFrames();
	const int32 ExpectedPixels = CaptureSize.X * CaptureSize.Y;
	for (FCapturedFrameData& Frame : Frames)
	{
		if (Frame.ColorBuffer.Num() == ExpectedPixels)
		{
			fwrite(Frame.ColorBuffer.GetData(), 1, ExpectedPixels * sizeof(FColor), FFmpegPipe);
			CapturedFrames++;
		}
	}

	const double Now = FPlatformTime::Seconds();
	if (Now - LastFrameWallTime >= (1.0 / 30.0))
	{
		LastFrameWallTime = Now;
		FrameGrabber->CaptureThisFrame(FFramePayloadPtr());
	}
}

void AShowcaseVideoRecorder::RunShowcaseChoreography(float Elapsed)
{
	UWorld* World = GetWorld();
	if (!World) return;
	APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);

	// 1. ANA MENÜ: 4.5 sn 112 Komuta Kiosku -> Senaryo Seçim Ekranı
	if (ShowcaseMode.Equals(TEXT("Menu"), ESearchCase::IgnoreCase))
	{
		if (PC)
		{
			if (AFireSimulationHUD* HUD = Cast<AFireSimulationHUD>(PC->GetHUD()))
			{
				if (Elapsed < 4.5f) HUD->SetShowcaseMenuState(0, 0);
				else HUD->SetShowcaseMenuState(1, FMath::Clamp(FMath::FloorToInt((Elapsed - 4.5f) / 1.3f), 0, 4));
			}
		}
		return;
	}

	// 2. İSTASYON HAZIRLIK & SÜRÜŞ: Yataktan Kalk -> Dolaptan Üniforma/Kask/SCBA Giy -> Kırmızı İtfaiye Aracıyla Sürüş!
	if (ShowcaseMode.Equals(TEXT("StationDrive"), ESearchCase::IgnoreCase))
	{
		AFirefighterCharacter* FF = Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
		AFireTruckVehicle* Truck = nullptr;
		for (TActorIterator<AFireTruckVehicle> It(World); It; ++It) { Truck = *It; break; }
		AFireGearLockerActor* Locker = nullptr;
		for (TActorIterator<AFireGearLockerActor> It(World); It; ++It) { Locker = *It; break; }

		if (Elapsed >= 0.8f && !bStep1Done && FF)
		{
			bStep1Done = true;
			FF->WakeUpFromBed();
			if (Locker && PC)
			{
				const FVector LLoc = Locker->GetActorLocation();
				const FVector StandLoc = LLoc - Locker->GetActorForwardVector() * 145.0f;
				FF->SetActorLocation(FVector(StandLoc.X, StandLoc.Y, FF->GetActorLocation().Z), false);
				const FRotator LookRot = (LLoc - FF->GetActorLocation()).Rotation();
				FF->SetActorRotation(FRotator(0.0f, LookRot.Yaw, 0.0f));
				PC->SetControlRotation(FRotator(-8.0f, LookRot.Yaw, 0.0f));
				Locker->StartEquippingGear(FF);
			}
		}
		if (Elapsed >= 4.2f && !bStep2Done && FF && Truck)
		{
			bStep2Done = true;
			Truck->EnterVehicle(FF);
			Truck->bAutoPilotDriving = true;
			Truck->AutoThrottle = 0.88f;
			Truck->AutoSteering = 0.0f;
		}
		return;
	}

	// 3. OLAY YERİ SİNEMATİK GEZİNTİ (Orman / Kedi / Apartman / Trafik Kazası / Kimyasal Fabrika)
	if (ShowcaseMode.StartsWith(TEXT("Scene"), ESearchCase::IgnoreCase))
	{
		if (!bStep1Done)
		{
			bStep1Done = true;
			if (AFirefighterCharacter* FF = Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)))
			{
				FF->WakeUpFromBed();
				FF->ApplyFirefighterUniform();
				FF->SetupFirefighterEquipment();
			}
			FActorSpawnParameters CamParams;
			CamParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			OrbitCamera = World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, CamParams);
			if (OrbitCamera && PC)
			{
				if (UCameraComponent* CC = OrbitCamera->GetCameraComponent())
				{
					CC->FieldOfView = 78.0f;
				}
				PC->SetViewTarget(OrbitCamera);
			}
		}

		if (OrbitCamera)
		{
			FVector FocusTarget(350.0f, 0.0f, 120.0f);
			float Radius = 950.0f;
			float Height = 360.0f;
			float StartAngle = -140.0f;
			float EndAngle = -40.0f;

			if (ShowcaseMode.Equals(TEXT("SceneForest"), ESearchCase::IgnoreCase))
			{
				FocusTarget = FVector(450.0f, 0.0f, 110.0f);
				Radius = 1150.0f;
				Height = 420.0f;
				StartAngle = -155.0f;
				EndAngle = -55.0f;
			}
			else if (ShowcaseMode.Equals(TEXT("SceneCat"), ESearchCase::IgnoreCase))
			{
				FocusTarget = FVector(260.0f, 0.0f, 340.0f);
				Radius = 820.0f;
				Height = 430.0f;
				StartAngle = -150.0f;
				EndAngle = -50.0f;
			}
			else if (ShowcaseMode.Equals(TEXT("SceneApartment"), ESearchCase::IgnoreCase))
			{
				FocusTarget = FVector(120.0f, 0.0f, 220.0f);
				Radius = 1250.0f;
				Height = 440.0f;
				StartAngle = -165.0f;
				EndAngle = -105.0f;
			}
			else if (ShowcaseMode.Equals(TEXT("SceneTraffic"), ESearchCase::IgnoreCase))
			{
				FocusTarget = FVector(260.0f, 20.0f, 90.0f);
				Radius = 780.0f;
				Height = 290.0f;
				StartAngle = -150.0f;
				EndAngle = -45.0f;
			}
			else if (ShowcaseMode.Equals(TEXT("SceneChemical"), ESearchCase::IgnoreCase))
			{
				FocusTarget = FVector(580.0f, 0.0f, 160.0f);
				Radius = 920.0f;
				Height = 320.0f;
				StartAngle = -160.0f;
				EndAngle = -110.0f;
			}

			const float Alpha = FMath::Clamp(Elapsed / FMath::Max(1.0f, TargetDuration), 0.0f, 1.0f);
			const float AngleRad = FMath::DegreesToRadians(FMath::Lerp(StartAngle, EndAngle, Alpha));
			const FVector CamPos(
				FocusTarget.X + FMath::Cos(AngleRad) * Radius,
				FocusTarget.Y + FMath::Sin(AngleRad) * Radius,
				Height + FMath::Sin(Alpha * PI) * 55.0f
			);
			const FRotator LookRot = (FocusTarget - CamPos).Rotation();
			OrbitCamera->SetActorLocationAndRotation(CamPos, LookRot);
		}
	}
}

void AShowcaseVideoRecorder::StopCaptureAndExit()
{
	if (bFinalized) return;
	bFinalized = true;

	if (FrameGrabber.IsValid())
	{
		if (FFmpegPipe)
		{
			TArray<FCapturedFrameData> Remaining = FrameGrabber->GetCapturedFrames();
			const int32 ExpectedPixels = CaptureSize.X * CaptureSize.Y;
			for (FCapturedFrameData& Frame : Remaining)
			{
				if (Frame.ColorBuffer.Num() == ExpectedPixels)
				{
					fwrite(Frame.ColorBuffer.GetData(), 1, ExpectedPixels * sizeof(FColor), FFmpegPipe);
					CapturedFrames++;
				}
			}
		}
		FrameGrabber->StopCapturingFrames();
		FrameGrabber->Shutdown();
		FrameGrabber.Reset();
	}

	if (FFmpegPipe)
	{
		_pclose(FFmpegPipe);
		FFmpegPipe = nullptr;
	}

	UE_LOG(LogTemp, Warning, TEXT("SHOWCASE_REC: Finished '%s' (%d frames). Exiting UE cleanly."), *ClipName, CapturedFrames);
	FGenericPlatformMisc::RequestExit(false);
}

void AShowcaseVideoRecorder::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (bFinalized || ClipName.IsEmpty()) return;

	if (WarmupTime > 0.0f)
	{
		WarmupTime -= FMath::Min(DeltaTime, 0.05f);
		return;
	}

	PumpCapture();
	if (bCaptureStarted)
	{
		RecorderElapsed += FMath::Min(DeltaTime, 0.05f);
		RunShowcaseChoreography(RecorderElapsed);

		if (RecorderElapsed >= TargetDuration)
		{
			StopCaptureAndExit();
		}
	}
}
