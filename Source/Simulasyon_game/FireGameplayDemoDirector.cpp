// Copyright Epic Games, Inc. All Rights Reserved.

#include "FireGameplayDemoDirector.h"
#include "FirefighterCharacter.h"
#include "FireTruckVehicle.h"
#include "FireStationPole.h"
#include "FireMissionManager.h"
#include "FireActor.h"
#include "FireExtinguisher.h"
#include "CivilianVictim.h"
#include "ElectricPanelActor.h"
#include "GasValveActor.h"
#include "EmergencyMedKitActor.h"
#include "EvacuationZone.h"
#include "FireGearLockerActor.h"
#include "BreachDoorActor.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GenericPlatform/GenericPlatformMisc.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Slate/SceneViewport.h"
#include "FrameGrabber.h"
#include "AudioMixerBlueprintLibrary.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

AFireGameplayDemoDirector::AFireGameplayDemoDirector()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
}

AFireGameplayDemoDirector::~AFireGameplayDemoDirector()
{
	StopInEngineCapture();
}

void AFireGameplayDemoDirector::BeginPlay()
{
	Super::BeginPlay();

	CacheWorldActors();

	if (Firefighter)
	{
		Firefighter->bAutoDemoActive = true;
		LastProgressPos = Firefighter->GetActorLocation();
	}

	RecordedChapters.Add(TPair<float, FString>(0.0f, TEXT("START - Fire Station Dormitory & Dispatch Alarm")));
	UE_LOG(LogTemp, Warning, TEXT("DEMO_PHASE [0.0s]: START - Fire Station Dormitory & Dispatch Alarm"));
}

void AFireGameplayDemoDirector::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopInEngineCapture();
	Super::EndPlay(EndPlayReason);
}

void AFireGameplayDemoDirector::StartInEngineCapture()
{
	if (bCaptureStarted || !GEngine || !GEngine->GameViewport)
	{
		return;
	}

	FSceneViewport* RawSceneVP = GEngine->GameViewport->GetGameViewport();
	if (!RawSceneVP)
	{
		return;
	}

	const FIntPoint VPSize = RawSceneVP->GetSize();
	if (VPSize.X < 640 || VPSize.Y < 360)
	{
		return;
	}

	CaptureSize = FIntPoint(VPSize.X & ~1, VPSize.Y & ~1); // H.264 için çift sayı boyut garantisi
	const FString OutDir = TEXT("C:\\Users\\mgunh\\Desktop\\Simulasyon_game\\YouTube_Export");
	IFileManager::Get().MakeDirectory(*OutDir, true);

	const FString RawVideoPath = FPaths::Combine(OutDir, TEXT("raw_full_walkthrough.mp4"));
	const FString PipeBatPath = FPaths::Combine(OutDir, TEXT("_pipe_encode.cmd"));

	const FString BatContent = FString::Printf(
		TEXT("@echo off\r\nffmpeg -y -hide_banner -loglevel error -f rawvideo -pix_fmt bgra -s %dx%d -r 30 -i - -c:v libx264 -preset veryfast -crf 17 -pix_fmt yuv420p \"%s\"\r\n"),
		CaptureSize.X, CaptureSize.Y, *RawVideoPath);
	FFileHelper::SaveStringToFile(BatContent, *PipeBatPath, FFileHelper::EEncodingOptions::ForceAnsi);

	FFmpegPipe = _popen(TCHAR_TO_ANSI(*PipeBatPath), "wb");
	if (!FFmpegPipe)
	{
		UE_LOG(LogTemp, Error, TEXT("DEMO_CAPTURE: Failed to open FFmpeg pipe!"));
		return;
	}

	TSharedRef<FSceneViewport> SceneVPShared = MakeShareable(RawSceneVP, [](FSceneViewport*) {});

	FrameGrabber = MakeUnique<FFrameGrabber>(SceneVPShared, CaptureSize, PF_B8G8R8A8, 4);
	FrameGrabber->StartCapturingFrames();

	if (GetWorld())
	{
		UAudioMixerBlueprintLibrary::StartRecordingOutput(GetWorld(), 240.0f, nullptr);
	}

	bCaptureStarted = true;
	CaptureStartWallTime = FPlatformTime::Seconds();
	LastCaptureWallTime = CaptureStartWallTime - 0.05;
	UE_LOG(LogTemp, Warning, TEXT("DEMO_CAPTURE: Started native in-engine capture at %dx%d + 48kHz Master Audio!"), CaptureSize.X, CaptureSize.Y);
}

void AFireGameplayDemoDirector::PumpInEngineCapture()
{
	if (!bCaptureStarted)
	{
		StartInEngineCapture();
		if (!bCaptureStarted)
		{
			return;
		}
	}

	if (!FrameGrabber.IsValid() || !FFmpegPipe)
	{
		return;
	}

	// Önceki kareleri FFmpeg borusuna yaz
	TArray<FCapturedFrameData> Frames = FrameGrabber->GetCapturedFrames();
	const int32 ExpectedPixels = CaptureSize.X * CaptureSize.Y;
	for (FCapturedFrameData& Frame : Frames)
	{
		if (Frame.ColorBuffer.Num() == ExpectedPixels)
		{
			fwrite(Frame.ColorBuffer.GetData(), 1, ExpectedPixels * sizeof(FColor), FFmpegPipe);
			CapturedFrameCount++;
		}
	}

	// 30 FPS duvar saati aralığıyla yeni kare iste
	const double Now = FPlatformTime::Seconds();
	if (Now - LastCaptureWallTime >= (1.0 / 30.0))
	{
		LastCaptureWallTime = Now;
		FrameGrabber->CaptureThisFrame(FFramePayloadPtr());
	}
}

void AFireGameplayDemoDirector::StopInEngineCapture()
{
	if (!bCaptureStarted || bCaptureFinalized)
	{
		return;
	}
	bCaptureFinalized = true;

	const double WallDuration = FPlatformTime::Seconds() - CaptureStartWallTime;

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
					CapturedFrameCount++;
				}
			}
		}
		FrameGrabber->StopCapturingFrames();
		FrameGrabber->Shutdown();
		FrameGrabber.Reset();
	}

	if (FFmpegPipe)
	{
		fflush(FFmpegPipe);
		_pclose(FFmpegPipe);
		FFmpegPipe = nullptr;
	}

	const FString OutDir = TEXT("C:\\Users\\mgunh\\Desktop\\Simulasyon_game\\YouTube_Export");
	if (GetWorld())
	{
		UAudioMixerBlueprintLibrary::StopRecordingOutput(GetWorld(), EAudioRecordingExportType::WavFile, TEXT("raw_audio"), OutDir, nullptr);
	}

	// Bölümleri ve meta veriyi JSON olarak kaydet
	FString Json = FString::Printf(
		TEXT("{\n  \"wall_duration\": %.3f,\n  \"frames\": %d,\n  \"width\": %d,\n  \"height\": %d,\n  \"chapters\": [\n"),
		WallDuration, CapturedFrameCount, CaptureSize.X, CaptureSize.Y);
	for (int32 i = 0; i < RecordedChapters.Num(); ++i)
	{
		FString SafeLbl = RecordedChapters[i].Value.Replace(TEXT("\""), TEXT("'"));
		Json += FString::Printf(TEXT("    {\"time\": %.2f, \"label\": \"%s\"}%s\n"),
			RecordedChapters[i].Key, *SafeLbl, (i + 1 < RecordedChapters.Num()) ? TEXT(",") : TEXT(""));
	}
	Json += TEXT("  ]\n}\n");

	FFileHelper::SaveStringToFile(Json, *FPaths::Combine(OutDir, TEXT("capture_meta.json")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	UE_LOG(LogTemp, Warning, TEXT("DEMO_CAPTURE: Finalized %d frames in %.2fs!"), CapturedFrameCount, WallDuration);
}

void AFireGameplayDemoDirector::CacheWorldActors()
{
	UWorld* World = GetWorld();
	if (!World) return;

	if (!Firefighter)
	{
		Firefighter = Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
		if (!Firefighter)
		{
			for (TActorIterator<AFirefighterCharacter> It(World); It; ++It)
			{
				Firefighter = *It;
				break;
			}
		}
	}

	if (!FireTruck)
	{
		for (TActorIterator<AFireTruckVehicle> It(World); It; ++It)
		{
			FireTruck = *It;
			break;
		}
	}

	if (!StationPole)
	{
		for (TActorIterator<AFireStationPole> It(World); It; ++It)
		{
			StationPole = *It;
			break;
		}
	}

	if (!MissionManager)
	{
		for (TActorIterator<AFireMissionManager> It(World); It; ++It)
		{
			MissionManager = *It;
			break;
		}
	}

	if (!ElectricPanel)
	{
		for (TActorIterator<AElectricPanelActor> It(World); It; ++It)
		{
			ElectricPanel = *It;
			break;
		}
	}

	if (!GasValve)
	{
		for (TActorIterator<AGasValveActor> It(World); It; ++It)
		{
			GasValve = *It;
			break;
		}
	}

	if (!MedKit)
	{
		for (TActorIterator<AEmergencyMedKitActor> It(World); It; ++It)
		{
			MedKit = *It;
			break;
		}
	}

	if (!EvacZone)
	{
		for (TActorIterator<AEvacuationZone> It(World); It; ++It)
		{
			EvacZone = *It;
			break;
		}
	}

	if (!LivingRoomVictim)
	{
		LivingRoomVictim = FindVictimByRegion(false);
	}
	if (!BedroomVictim)
	{
		BedroomVictim = FindVictimByRegion(true);
	}
	if (!GearLocker)
	{
		for (TActorIterator<AFireGearLockerActor> It(World); It; ++It)
		{
			GearLocker = *It;
			break;
		}
	}
	if (!FrontBreachDoor)
	{
		for (TActorIterator<ABreachDoorActor> It(World); It; ++It)
		{
			FrontBreachDoor = *It;
			break;
		}
	}
}

void AFireGameplayDemoDirector::SetPhase(EDemoPhase NewPhase, const FString& LogLabel)
{
	CurrentPhase = NewPhase;
	PhaseTimer = 0.0f;
	StuckTimer = 0.0f;
	if (Firefighter)
	{
		LastProgressPos = Firefighter->GetActorLocation();
	}
	const float WallElapsed = bCaptureStarted ? (float)(FPlatformTime::Seconds() - CaptureStartWallTime) : TotalDemoTime;
	RecordedChapters.Add(TPair<float, FString>(WallElapsed, LogLabel));
	UE_LOG(LogTemp, Warning, TEXT("DEMO_PHASE [%.1fs]: %s"), WallElapsed, *LogLabel);
}

void AFireGameplayDemoDirector::SetPath(const TArray<FVector>& Points)
{
	CurrentPath = Points;
	PathIndex = 0;
	StuckTimer = 0.0f;
	if (Firefighter)
	{
		LastProgressPos = Firefighter->GetActorLocation();
	}
}

FVector AFireGameplayDemoDirector::GetEvacLocation() const
{
	if (EvacZone)
	{
		return EvacZone->GetActorLocation();
	}
	return FVector(-1000.0f, -350.0f, 0.0f);
}

AFireActor* AFireGameplayDemoDirector::FindFireByKeyword(const FString& Keyword) const
{
	UWorld* World = GetWorld();
	if (!World) return nullptr;

	for (TActorIterator<AFireActor> It(World); It; ++It)
	{
		AFireActor* Fire = *It;
		if (!Fire || Fire->IsExtinguished()) continue;
#if WITH_EDITOR
		const FString Lbl = Fire->GetActorLabel();
#else
		const FString Lbl = Fire->GetName();
#endif
		if (Lbl.Contains(Keyword, ESearchCase::IgnoreCase) || Fire->GetName().Contains(Keyword, ESearchCase::IgnoreCase))
		{
			return Fire;
		}
	}
	return nullptr;
}

AFireActor* AFireGameplayDemoDirector::FindAnyActiveFire() const
{
	UWorld* World = GetWorld();
	if (!World) return nullptr;

	AFireActor* Nearest = nullptr;
	float BestDist = FLT_MAX;
	const FVector RefLoc = Firefighter ? Firefighter->GetActorLocation() : FVector::ZeroVector;

	for (TActorIterator<AFireActor> It(World); It; ++It)
	{
		AFireActor* Fire = *It;
		if (!Fire || Fire->IsExtinguished()) continue;
		const float Dist = FVector::Dist2D(RefLoc, Fire->GetActorLocation());
		if (Dist < BestDist)
		{
			BestDist = Dist;
			Nearest = Fire;
		}
	}
	return Nearest;
}

ACivilianVictim* AFireGameplayDemoDirector::FindVictimByRegion(bool bBedroom) const
{
	UWorld* World = GetWorld();
	if (!World) return nullptr;

	for (TActorIterator<ACivilianVictim> It(World); It; ++It)
	{
		ACivilianVictim* V = *It;
		if (!V) continue;
		const bool bIsInBedroom = (V->GetActorLocation().X > 400.0f);
		if (bIsInBedroom == bBedroom)
		{
			return V;
		}
	}
	return nullptr;
}

void AFireGameplayDemoDirector::SmoothLookAt(const FVector& TargetLocation, float DeltaTime, float InterpSpeed, float PitchOffset)
{
	if (!Firefighter) return;
	APlayerController* PC = Cast<APlayerController>(Firefighter->GetController());
	if (!PC) return;

	const FVector EyeLoc = Firefighter->GetActorLocation() + FVector(0.0f, 0.0f, 55.0f);
	const FVector Dir = (TargetLocation - EyeLoc);
	if (Dir.SizeSquared2D() < 1.0f) return;

	FRotator DesiredRot = Dir.Rotation();
	DesiredRot.Pitch = FMath::Clamp(DesiredRot.Pitch + PitchOffset, -28.0f, 15.0f);
	DesiredRot.Roll = 0.0f;

	const FRotator CurrentRot = PC->GetControlRotation();
	const FRotator NewRot = FMath::RInterpTo(CurrentRot, DesiredRot, DeltaTime, InterpSpeed);
	PC->SetControlRotation(NewRot);
}

bool AFireGameplayDemoDirector::MoveTowardsPoint(const FVector& Target, float DeltaTime, float AcceptanceRadius, float CameraPitch)
{
	if (!Firefighter) return false;

	const FVector CurLoc = Firefighter->GetActorLocation();
	const FVector ToTarget(Target.X - CurLoc.X, Target.Y - CurLoc.Y, 0.0f);
	const float Dist2D = ToTarget.Size();

	if (Dist2D <= AcceptanceRadius)
	{
		StuckTimer = 0.0f;
		return true;
	}

	const FVector MoveDir = ToTarget.GetSafeNormal();
	Firefighter->AddMovementInput(MoveDir, 1.0f);

	// Kamerayı hareket yönüne pürüzsüzce çevir
	const FVector LookTarget = CurLoc + MoveDir * 400.0f + FVector(0.0f, 0.0f, 55.0f);
	SmoothLookAt(LookTarget, DeltaTime, 3.8f, CameraPitch);

	// Anti-stuck: Eğer 2.5 sn boyunca 25 cm'den az ilerlediyse hedefe doğru hafifçe kurtar
	if (FVector::Dist2D(CurLoc, LastProgressPos) > 25.0f)
	{
		LastProgressPos = CurLoc;
		StuckTimer = 0.0f;
	}
	else
	{
		StuckTimer += DeltaTime;
		if (StuckTimer > 2.4f)
		{
			const FVector NudgeLoc = CurLoc + MoveDir * FMath::Min(90.0f, Dist2D);
			Firefighter->SetActorLocation(FVector(NudgeLoc.X, NudgeLoc.Y, CurLoc.Z), false, nullptr, ETeleportType::TeleportPhysics);
			LastProgressPos = Firefighter->GetActorLocation();
			StuckTimer = 0.0f;
		}
	}

	return false;
}

bool AFireGameplayDemoDirector::FollowCurrentPath(float DeltaTime, float AcceptanceRadius, float CameraPitch)
{
	if (PathIndex >= CurrentPath.Num())
	{
		return true;
	}

	const bool bIsLast = (PathIndex == CurrentPath.Num() - 1);
	const float Radius = bIsLast ? AcceptanceRadius : FMath::Max(AcceptanceRadius, 95.0f);

	if (MoveTowardsPoint(CurrentPath[PathIndex], DeltaTime, Radius, CameraPitch))
	{
		PathIndex++;
		if (PathIndex >= CurrentPath.Num())
		{
			return true;
		}
	}
	return false;
}

bool AFireGameplayDemoDirector::HandleExtinguishTarget(AFireActor* Fire, float DeltaTime, float DesiredDist)
{
	if (!Fire || Fire->IsExtinguished())
	{
		if (Firefighter && Firefighter->bIsSprayingExtinguisher)
		{
			Firefighter->StopExtinguishAction();
		}
		return true;
	}

	if (!Firefighter) return false;

	const FVector FireLoc = Fire->GetActorLocation();
	const FVector CurLoc = Firefighter->GetActorLocation();
	const float Dist2D = FVector::Dist2D(CurLoc, FireLoc);

	if (Dist2D > DesiredDist + 90.0f)
	{
		if (Firefighter->bIsSprayingExtinguisher)
		{
			Firefighter->StopExtinguishAction();
		}
		MoveTowardsPoint(FireLoc, DeltaTime, DesiredDist, -8.0f);
		return false;
	}

	// Karakteri ve kamerayı tam aleve çevir
	const FVector DirToFire = (FireLoc - CurLoc).GetSafeNormal2D();
	const FRotator DesiredActorRot = DirToFire.Rotation();
	const FRotator NewActorRot = FMath::RInterpTo(Firefighter->GetActorRotation(), DesiredActorRot, DeltaTime, 7.0f);
	Firefighter->SetActorRotation(NewActorRot);
	SmoothLookAt(FireLoc + FVector(0.0f, 0.0f, 25.0f), DeltaTime, 5.5f, -4.0f);

	// Tüp / su basıncı azalırsa yenile
	if (Firefighter->EquippedExtinguisher && Firefighter->EquippedExtinguisher->CurrentCapacity < 35.0f)
	{
		Firefighter->EquippedExtinguisher->Refill(Firefighter->EquippedExtinguisher->MaxCapacity);
	}

	if (!Firefighter->bIsSprayingExtinguisher)
	{
		Firefighter->StartExtinguishAction();
	}

	return false;
}

void AFireGameplayDemoDirector::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Pause sırasında bile (VictoryHold) zaman ilerlesin ve kare yakalama sürsün
	PumpInEngineCapture();
	const float SafeDelta = (DeltaTime > 0.0001f) ? FMath::Min(DeltaTime, 0.1f) : (1.0f / 60.0f);
	TotalDemoTime += SafeDelta;
	PhaseTimer += SafeDelta;

	CacheWorldActors();

	if (CurrentPhase == EDemoPhase::Finished)
	{
		return;
	}

	// Zafer gerçekleştiyse doğrudan VictoryHold'a geç
	if (MissionManager && MissionManager->MissionStatus == EMissionStatus::Victory && CurrentPhase != EDemoPhase::VictoryHold)
	{
		SetPhase(EDemoPhase::VictoryHold, TEXT("MISSION VICTORY - Showing Final Score"));
	}

	if (CurrentPhase == EDemoPhase::VictoryHold)
	{
		if (PhaseTimer >= 6.0f)
		{
			SetPhase(EDemoPhase::Finished, TEXT("DEMO COMPLETE - Requesting Clean Exit"));
			StopInEngineCapture();
			FPlatformMisc::RequestExit(false);
		}
		return;
	}

	// Demo boyunca güvenlik: Sağlık/oksijen kritik eşiğe düşmesin (tam görev gösterimi için)
	if (Firefighter)
	{
		if (Firefighter->Health < 55.0f) Firefighter->Health = 55.0f;
		if (Firefighter->OxygenPercent < 35.0f) Firefighter->OxygenPercent = 35.0f;
	}

	// Maksimum güvenlik süresi: 210 sn'yi aşarsa temiz çıkış
	if (TotalDemoTime > 210.0f)
	{
		SetPhase(EDemoPhase::Finished, TEXT("SAFETY TIMEOUT - Exiting"));
		StopInEngineCapture();
		FPlatformMisc::RequestExit(false);
		return;
	}

	switch (CurrentPhase)
	{
	case EDemoPhase::WaitForAlarm:
	{
		// İtfaiye merkezi yatakhanesinde 3.5 sn bekle (ihbar alarmı + öncelik sırası görünsün)
		if (Firefighter)
		{
			SmoothLookAt(FVector(-4550.0f, 0.0f, 440.0f), SafeDelta, 1.5f, -5.0f);
		}
		if (PhaseTimer >= 3.5f && Firefighter)
		{
			Firefighter->WakeUpFromBed();
			bStartedDressing = false;
			SetPhase(EDemoPhase::EquipGearAtLocker, TEXT("STEP 1: Equipping Fire Suit, SCBA & Helmet at Locker"));
		}
		break;
	}

	case EDemoPhase::EquipGearAtLocker:
	{
		if (!GearLocker || GearLocker->bGearTaken)
		{
			SetPath({
				FVector(-4830.0f, 0.0f, 435.0f),
				FVector(-4580.0f, 0.0f, 435.0f)
			});
			SetPhase(EDemoPhase::RunToPole, TEXT("STEP 2: Gear Ready - Running to Fire Station Pole"));
			break;
		}

		const FVector LockerLoc = GearLocker->GetActorLocation();
		const FVector ApproachPt = LockerLoc - GearLocker->GetActorForwardVector() * 135.0f;
		if (!bStartedDressing)
		{
			if (MoveTowardsPoint(FVector(ApproachPt.X, ApproachPt.Y, Firefighter ? Firefighter->GetActorLocation().Z : 435.0f), SafeDelta, 130.0f, -6.0f) || PhaseTimer > 5.0f)
			{
				bStartedDressing = true;
				if (Firefighter)
				{
					GearLocker->StartEquippingGear(Firefighter);
				}
			}
		}
		else
		{
			SmoothLookAt(LockerLoc + FVector(0.0f, 0.0f, 90.0f), SafeDelta, 5.0f, -4.0f);
			if (GearLocker->bGearTaken || PhaseTimer > 11.0f)
			{
				SetPath({
					FVector(-4830.0f, 0.0f, 435.0f),
					FVector(-4580.0f, 0.0f, 435.0f)
				});
				SetPhase(EDemoPhase::RunToPole, TEXT("STEP 2: Gear Ready - Running to Fire Station Pole"));
			}
		}
		break;
	}

	case EDemoPhase::RunToPole:
	{
		if (FollowCurrentPath(SafeDelta, 90.0f, -6.0f) || PhaseTimer > 8.0f)
		{
			if (StationPole && Firefighter)
			{
				StationPole->StartSlide(Firefighter);
			}
			SetPhase(EDemoPhase::SlidingDownPole, TEXT("Sliding Down Fire Station Pole"));
		}
		break;
	}

	case EDemoPhase::SlidingDownPole:
	{
		if (Firefighter && Firefighter->GetActorLocation().Z < 140.0f && (!StationPole || !StationPole->bIsSliding))
		{
			const FVector TruckLoc = FireTruck ? FireTruck->GetActorLocation() : FVector(-4350.0f, 0.0f, 100.0f);
			SetPath({ FVector(TruckLoc.X - 180.0f, TruckLoc.Y - 140.0f, 50.0f) });
			SetPhase(EDemoPhase::RunToTruck, TEXT("Running to Fire Truck in Garage"));
		}
		else if (PhaseTimer > 4.5f && Firefighter)
		{
			Firefighter->SetActorLocation(FVector(-4550.0f, 0.0f, 96.0f), false, nullptr, ETeleportType::TeleportPhysics);
			SetPhase(EDemoPhase::RunToTruck, TEXT("Running to Fire Truck in Garage"));
		}
		break;
	}

	case EDemoPhase::RunToTruck:
	{
		if (FollowCurrentPath(SafeDelta, 280.0f, -5.0f) || PhaseTimer > 5.0f)
		{
			if (FireTruck && Firefighter)
			{
				FireTruck->EnterVehicle(Firefighter);
				FireTruck->bAutoPilotDriving = true;
				FireTruck->AutoThrottle = 0.72f;
				FireTruck->AutoSteering = 0.0f;
			}
			SetPhase(EDemoPhase::DriveTruckToApartment, TEXT("Driving Fire Truck with Sirens to Burning Apartment"));
		}
		break;
	}

	case EDemoPhase::DriveTruckToApartment:
	{
		if (!FireTruck)
		{
			SetPhase(EDemoPhase::ApproachFrontDoor, TEXT("Approaching Burning Apartment"));
			break;
		}

		const FVector TruckLoc = FireTruck->GetActorLocation();
		// Y = 0 yol merkezine nazikçe direksiyon düzeltmesi
		const FVector TargetRoadPt(FMath::Min(TruckLoc.X + 450.0f, -1250.0f), 0.0f, TruckLoc.Z);
		const FVector DesiredDir = (TargetRoadPt - TruckLoc).GetSafeNormal2D();
		const float DesiredYaw = DesiredDir.Rotation().Yaw;
		const float YawErr = FMath::FindDeltaAngleDegrees(FireTruck->GetActorRotation().Yaw, DesiredYaw);

		FireTruck->AutoSteering = FMath::Clamp(YawErr / 22.0f, -0.55f, 0.55f);
		// Gerçekçi ~25 km/h sürüş hızı (7-8 saniyelik etkileyici sirenli sürüş sekansı)
		FireTruck->AutoThrottle = (FireTruck->CurrentSpeed < 460.0f) ? 0.55f : 0.0f;
		if (TruckLoc.X >= -1600.0f && FireTruck->CurrentSpeed > 220.0f)
		{
			FireTruck->AutoThrottle = -0.35f;
		}

		// Yolun ortasında 3 sn Kaput Kamerası (Hood Cam) göster!
		if (!bDidHoodCamToggle && TruckLoc.X > -3350.0f)
		{
			bDidHoodCamToggle = true;
			FireTruck->ToggleCameraView();
		}
		if (bDidHoodCamToggle && !bDidHoodCamRestore && TruckLoc.X > -2150.0f)
		{
			bDidHoodCamRestore = true;
			FireTruck->ToggleCameraView();
		}

		if (TruckLoc.X >= -1350.0f || PhaseTimer > 15.0f)
		{
			FireTruck->AutoThrottle = 0.0f;
			FireTruck->AutoSteering = 0.0f;
			SetPhase(EDemoPhase::BrakeAndExitTruck, TEXT("Parking Fire Truck Outside Apartment"));
		}
		break;
	}

	case EDemoPhase::BrakeAndExitTruck:
	{
		if (FireTruck)
		{
			FireTruck->AutoThrottle = 0.0f;
			FireTruck->AutoSteering = 0.0f;
		}
		if (PhaseTimer >= 1.1f)
		{
			if (FireTruck)
			{
				FireTruck->bAutoPilotDriving = false;
				FireTruck->ExitVehicle();
				if (Firefighter)
				{
					Firefighter->EquipFireHoseFromTruck(FireTruck);
					Firefighter->bHoseValveOpen = true;
					Firefighter->bHoseDroppedOnGround = false;
					if (Firefighter->EquippedExtinguisher)
					{
						Firefighter->EquippedExtinguisher->SetActorHiddenInGame(true);
					}
				}
			}
			SetPath({
				FVector(-820.0f, 0.0f, 50.0f),
				FVector(-660.0f, 0.0f, 50.0f)
			});
			DoorAxeHitsDone = 0;
			SetPhase(EDemoPhase::ApproachFrontDoor, TEXT("STEP 4: High-Pressure Hose Connected - Approaching Apartment"));
		}
		break;
	}

	case EDemoPhase::ApproachFrontDoor:
	{
		if (FollowCurrentPath(SafeDelta, 90.0f, -5.0f) || PhaseTimer > 10.0f)
		{
			if (FrontBreachDoor && !FrontBreachDoor->bIsBreached)
			{
				SetPhase(EDemoPhase::BreachFrontDoor, TEXT("STEP 5: Door Heat Check & Breaching Locked Door"));
			}
			else
			{
				SetPath({ FVector(-520.0f, 75.0f, 50.0f) });
				SetPhase(EDemoPhase::CutElectricPanel, TEXT("STEP 6: Cutting Main Electric Breaker Panel"));
			}
		}
		break;
	}

	case EDemoPhase::BreachFrontDoor:
	{
		if (!FrontBreachDoor || FrontBreachDoor->bIsBreached || PhaseTimer > 5.0f)
		{
			SetPath({ FVector(-520.0f, 75.0f, 50.0f) });
			SetPhase(EDemoPhase::CutElectricPanel, TEXT("STEP 6: Cutting Main Electric Breaker Panel"));
			break;
		}
		const FVector DoorLoc = FrontBreachDoor->GetDoorCenterWorldLocation();
		SmoothLookAt(DoorLoc, SafeDelta, 6.0f, -4.0f);
		if (PhaseTimer >= 0.6f && !FrontBreachDoor->bHeatCheckPerformed)
		{
			FrontBreachDoor->MarkHeatChecked();
		}
		if (PhaseTimer >= 1.3f + DoorAxeHitsDone * 0.75f && DoorAxeHitsDone < 3)
		{
			DoorAxeHitsDone++;
			FrontBreachDoor->ApplyAxeHit(DoorLoc);
		}
		break;
	}

	case EDemoPhase::CutElectricPanel:
	{
		if (ElectricPanel && !ElectricPanel->bIsPowerCut)
		{
			SmoothLookAt(ElectricPanel->GetActorLocation(), SafeDelta, 6.0f, 0.0f);
			if (PhaseTimer >= 0.6f && Firefighter)
			{
				ElectricPanel->Interact(Firefighter);
			}
		}
		else if (PhaseTimer >= 1.3f)
		{
			ActiveFireTarget = FindFireByKeyword(TEXT("Hallway"));
			if (!ActiveFireTarget) ActiveFireTarget = FindFireByKeyword(TEXT("Bookcase"));
			SetPath({ FVector(-400.0f, -160.0f, 50.0f) });
			SetPhase(EDemoPhase::ExtinguishHallwayFire, TEXT("Extinguishing Hallway Fire"));
		}
		break;
	}

	case EDemoPhase::ExtinguishHallwayFire:
	{
		if (PathIndex < CurrentPath.Num())
		{
			FollowCurrentPath(SafeDelta, 90.0f, -6.0f);
		}
		else if (HandleExtinguishTarget(ActiveFireTarget, SafeDelta, 280.0f) || PhaseTimer > 14.0f)
		{
			if (Firefighter) Firefighter->StopExtinguishAction();
			bDidThermalToggleOn = false;
			bDidRadioReport = false;
			SetPhase(EDemoPhase::ThermalShowcase, TEXT("Thermal Camera Scan & Radio Report"));
		}
		break;
	}

	case EDemoPhase::ThermalShowcase:
	{
		if (Firefighter)
		{
			if (!bDidThermalToggleOn)
			{
				bDidThermalToggleOn = true;
				Firefighter->ToggleThermalCamera();
			}
			if (!bDidRadioReport && PhaseTimer >= 0.8f)
			{
				bDidRadioReport = true;
				Firefighter->TriggerRadioReport();
			}
			// Oturma odasındaki yangın ve kazazedeye doğru pürüzsüz pan
			const FVector ScanTarget = (PhaseTimer < 1.8f) ? FVector(-150.0f, -740.0f, 50.0f) : FVector(-150.0f, -540.0f, 35.0f);
			SmoothLookAt(ScanTarget, SafeDelta, 2.5f, -6.0f);
		}

		if (PhaseTimer >= 3.5f)
		{
			if (Firefighter && Firefighter->bIsThermalVisionActive)
			{
				Firefighter->ToggleThermalCamera();
			}
			ActiveFireTarget = FindFireByKeyword(TEXT("LivingRoom"));
			if (!ActiveFireTarget) ActiveFireTarget = FindFireByKeyword(TEXT("TV"));
			SetPath({ FVector(-200.0f, -420.0f, 50.0f) });
			SetPhase(EDemoPhase::ExtinguishLivingRoomFire, TEXT("Extinguishing Living Room Fire"));
		}
		break;
	}

	case EDemoPhase::ExtinguishLivingRoomFire:
	{
		if (PathIndex < CurrentPath.Num())
		{
			FollowCurrentPath(SafeDelta, 90.0f, -6.0f);
		}
		else if (HandleExtinguishTarget(ActiveFireTarget, SafeDelta, 300.0f) || PhaseTimer > 15.0f)
		{
			if (Firefighter) Firefighter->StopExtinguishAction();
			SetPhase(EDemoPhase::PickUpLivingRoomVictim, TEXT("Rescuing Living Room Civilian"));
		}
		break;
	}

	case EDemoPhase::PickUpLivingRoomVictim:
	{
		if (!LivingRoomVictim || LivingRoomVictim->bIsRescued)
		{
			SetPath({
				FVector(-460.0f, 0.0f, 50.0f),
				FVector(220.0f, 0.0f, 50.0f),
				FVector(220.0f, 440.0f, 50.0f),
				FVector(-260.0f, 560.0f, 50.0f),
				FVector(-410.0f, 670.0f, 50.0f)
			});
			SetPhase(EDemoPhase::MoveToKitchen, TEXT("Moving to Kitchen for Gas Valve & Stove Fire"));
			break;
		}

		const FVector VicLoc = LivingRoomVictim->GetActorLocation();
		if (MoveTowardsPoint(VicLoc, SafeDelta, 125.0f, -12.0f) || PhaseTimer > 10.0f)
		{
			if (Firefighter && !Firefighter->AssistedVictim)
			{
				LivingRoomVictim->StartAssisting(Firefighter);
				Firefighter->AssistedVictim = LivingRoomVictim;
			}
			const FVector EvacLoc = GetEvacLocation();
			SetPath({
				FVector(-260.0f, -120.0f, 50.0f),
				FVector(-510.0f, 0.0f, 50.0f),
				FVector(-740.0f, 0.0f, 50.0f),
				EvacLoc
			});
			SetPhase(EDemoPhase::EvacuateLivingRoomVictim, TEXT("Evacuating Civilian 1 to Ambulance"));
		}
		break;
	}

	case EDemoPhase::EvacuateLivingRoomVictim:
	{
		const bool bArrived = FollowCurrentPath(SafeDelta, 55.0f, -5.0f);
		if ((LivingRoomVictim && LivingRoomVictim->bIsRescued) || (bArrived && PhaseTimer > 5.0f) || PhaseTimer > 18.0f)
		{
			if (LivingRoomVictim && !LivingRoomVictim->bIsRescued)
			{
				LivingRoomVictim->CompleteRescue(GetEvacLocation());
			}
			SetPath({
				FVector(-740.0f, 0.0f, 50.0f),
				FVector(-480.0f, 0.0f, 50.0f),
				FVector(220.0f, 0.0f, 50.0f),
				FVector(220.0f, 440.0f, 50.0f),
				FVector(-240.0f, 560.0f, 50.0f),
				FVector(-410.0f, 670.0f, 50.0f)
			});
			SetPhase(EDemoPhase::MoveToKitchen, TEXT("Entering Kitchen for Gas Valve & Stove Fire"));
		}
		break;
	}

	case EDemoPhase::MoveToKitchen:
	{
		if (FollowCurrentPath(SafeDelta, 95.0f, -6.0f) || PhaseTimer > 18.0f)
		{
			SetPhase(EDemoPhase::CutGasValve, TEXT("Shutting Off Main Natural Gas Valve"));
		}
		break;
	}

	case EDemoPhase::CutGasValve:
	{
		if (GasValve && !GasValve->bIsGasCut)
		{
			SmoothLookAt(GasValve->GetActorLocation(), SafeDelta, 6.0f, -2.0f);
			if (PhaseTimer >= 0.6f && Firefighter)
			{
				GasValve->Interact(Firefighter);
			}
		}
		else if (PhaseTimer >= 1.3f)
		{
			ActiveFireTarget = FindFireByKeyword(TEXT("Kitchen"));
			if (!ActiveFireTarget) ActiveFireTarget = FindFireByKeyword(TEXT("Stove"));
			SetPath({ FVector(-220.0f, 520.0f, 50.0f) });
			SetPhase(EDemoPhase::ExtinguishKitchenFire, TEXT("Extinguishing Kitchen Stove Fire"));
		}
		break;
	}

	case EDemoPhase::ExtinguishKitchenFire:
	{
		if (PathIndex < CurrentPath.Num())
		{
			FollowCurrentPath(SafeDelta, 90.0f, -6.0f);
		}
		else if (HandleExtinguishTarget(ActiveFireTarget, SafeDelta, 300.0f) || PhaseTimer > 15.0f)
		{
			if (Firefighter) Firefighter->StopExtinguishAction();
			SetPath({
				FVector(220.0f, 420.0f, 50.0f),
				FVector(220.0f, 0.0f, 50.0f),
				FVector(460.0f, 0.0f, 50.0f),
				FVector(550.0f, 115.0f, 50.0f),
				FVector(820.0f, 450.0f, 50.0f)
			});
			SetPhase(EDemoPhase::MoveToBedroom, TEXT("Advancing to Bedroom Fire & Trapped Civilian"));
		}
		break;
	}

	case EDemoPhase::MoveToBedroom:
	{
		if (FollowCurrentPath(SafeDelta, 95.0f, -6.0f) || PhaseTimer > 18.0f)
		{
			ActiveFireTarget = FindFireByKeyword(TEXT("Bedroom"));
			if (!ActiveFireTarget) ActiveFireTarget = FindFireByKeyword(TEXT("Nightstand"));
			SetPhase(EDemoPhase::ExtinguishBedroomFire, TEXT("Extinguishing Bedroom Fire"));
		}
		break;
	}

	case EDemoPhase::ExtinguishBedroomFire:
	{
		if (HandleExtinguishTarget(ActiveFireTarget, SafeDelta, 310.0f) || PhaseTimer > 15.0f)
		{
			if (Firefighter) Firefighter->StopExtinguishAction();
			ActiveFireTarget = FindAnyActiveFire();
			if (ActiveFireTarget)
			{
				SetPhase(EDemoPhase::ExtinguishAnyRemainingFires, TEXT("Extinguishing Remaining Secondary Fire"));
			}
			else
			{
				SetPhase(EDemoPhase::PickUpBedroomVictim, TEXT("Rescuing Bedroom Civilian"));
			}
		}
		break;
	}

	case EDemoPhase::ExtinguishAnyRemainingFires:
	{
		if (!ActiveFireTarget || ActiveFireTarget->IsExtinguished())
		{
			ActiveFireTarget = FindAnyActiveFire();
		}

		if (!ActiveFireTarget || PhaseTimer > 20.0f)
		{
			if (Firefighter) Firefighter->StopExtinguishAction();
			SetPhase(EDemoPhase::PickUpBedroomVictim, TEXT("Rescuing Bedroom Civilian"));
		}
		else
		{
			HandleExtinguishTarget(ActiveFireTarget, SafeDelta, 300.0f);
		}
		break;
	}

	case EDemoPhase::PickUpBedroomVictim:
	{
		if (!BedroomVictim || BedroomVictim->bIsRescued)
		{
			SetPath({
				FVector(550.0f, 115.0f, 50.0f),
				FVector(460.0f, 0.0f, 50.0f),
				FVector(220.0f, 0.0f, 50.0f),
				FVector(-280.0f, -220.0f, 50.0f)
			});
			SetPhase(EDemoPhase::MoveToMedKit, TEXT("Retrieving Emergency MedKit"));
			break;
		}

		const FVector VicLoc = BedroomVictim->GetActorLocation();
		if (MoveTowardsPoint(VicLoc, SafeDelta, 145.0f, -10.0f) || PhaseTimer > 12.0f)
		{
			if (Firefighter && !Firefighter->AssistedVictim)
			{
				BedroomVictim->StartAssisting(Firefighter);
				Firefighter->AssistedVictim = BedroomVictim;
			}
			const FVector EvacLoc = GetEvacLocation();
			SetPath({
				FVector(760.0f, 320.0f, 50.0f),
				FVector(550.0f, 115.0f, 50.0f),
				FVector(460.0f, 0.0f, 50.0f),
				FVector(220.0f, 0.0f, 50.0f),
				FVector(-480.0f, 0.0f, 50.0f),
				FVector(-740.0f, 0.0f, 50.0f),
				EvacLoc
			});
			SetPhase(EDemoPhase::EvacuateBedroomVictim, TEXT("Evacuating Civilian 2 to Ambulance"));
		}
		break;
	}

	case EDemoPhase::EvacuateBedroomVictim:
	{
		const bool bArrived = FollowCurrentPath(SafeDelta, 55.0f, -5.0f);
		if ((BedroomVictim && BedroomVictim->bIsRescued) || (bArrived && PhaseTimer > 6.0f) || PhaseTimer > 24.0f)
		{
			if (BedroomVictim && !BedroomVictim->bIsRescued)
			{
				BedroomVictim->CompleteRescue(GetEvacLocation());
			}
			// İlk yardım çantası kaldırıldı: varsa kalan son yangını söndür, yoksa zafer ekranına geç!
			AFireActor* Straggler = FindAnyActiveFire();
			if (Straggler)
			{
				ActiveFireTarget = Straggler;
				SetPhase(EDemoPhase::ExtinguishAnyRemainingFires, TEXT("Extinguishing Final Remaining Fire"));
			}
			else
			{
				if (MissionManager) MissionManager->CheckMissionSuccess();
				SetPhase(EDemoPhase::VictoryHold, TEXT("MISSION COMPLETE - Victory Screen"));
			}
		}
		break;
	}

	case EDemoPhase::MoveToMedKit:
	{
		if (MedKit && MedKit->KitState == EMedKitState::Delivered)
		{
			SetPhase(EDemoPhase::VictoryHold, TEXT("All Objectives Complete"));
			break;
		}

		if (FollowCurrentPath(SafeDelta, 120.0f, -10.0f) || PhaseTimer > 15.0f)
		{
			if (MedKit && Firefighter && MedKit->KitState == EMedKitState::OnGround)
			{
				MedKit->Interact(Firefighter);
			}
			const FVector EvacLoc = GetEvacLocation();
			SetPath({
				FVector(-480.0f, 0.0f, 50.0f),
				FVector(-740.0f, 0.0f, 50.0f),
				EvacLoc
			});
			SetPhase(EDemoPhase::DeliverMedKit, TEXT("Delivering First Aid Kit to Ambulance"));
		}
		break;
	}

	case EDemoPhase::DeliverMedKit:
	{
		const bool bArrived = FollowCurrentPath(SafeDelta, 55.0f, -5.0f);
		if ((MedKit && MedKit->KitState == EMedKitState::Delivered) || bArrived || PhaseTimer > 16.0f)
		{
			if (MedKit && MedKit->KitState != EMedKitState::Delivered)
			{
				MedKit->CompleteDelivery(GetEvacLocation());
			}
			// Son kalan bir yangın varsa söndür, yoksa zafer ekranına geç
			AFireActor* Straggler = FindAnyActiveFire();
			if (Straggler)
			{
				ActiveFireTarget = Straggler;
				SetPhase(EDemoPhase::ExtinguishAnyRemainingFires, TEXT("Extinguishing Final Remaining Fire"));
			}
			else
			{
				SetPhase(EDemoPhase::VictoryHold, TEXT("Mission Complete - Holding Victory Screen"));
			}
		}
		break;
	}

	default:
		break;
	}
}
