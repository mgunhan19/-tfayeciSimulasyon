// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FrameGrabber.h"
#include "ShowcaseVideoRecorder.generated.h"

class ACameraActor;

/**
 * Sadece -ShowcaseCapture=<KlipAdi> komut satırı parametresi verildiğinde çalışan
 * motor içi 30 FPS FFrameGrabber vitrin videosu kaydedici.
 */
UCLASS()
class SIMULASYON_GAME_API AShowcaseVideoRecorder : public AActor
{
	GENERATED_BODY()

public:
	AShowcaseVideoRecorder();
	virtual ~AShowcaseVideoRecorder();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	virtual void Tick(float DeltaTime) override;

private:
	void StartCapture();
	void PumpCapture();
	void StopCaptureAndExit();
	void RunShowcaseChoreography(float Elapsed);

	FString ClipName;
	FString ShowcaseMode;
	float TargetDuration = 10.0f;
	float WarmupTime = 1.2f;
	float RecorderElapsed = 0.0f;
	bool bCaptureStarted = false;
	bool bFinalized = false;

	bool bStep1Done = false;
	bool bStep2Done = false;
	bool bStep3Done = false;
	bool bStep4Done = false;

	UPROPERTY()
	TObjectPtr<ACameraActor> OrbitCamera = nullptr;

	FIntPoint CaptureSize = FIntPoint(1280, 720);
	TUniquePtr<FFrameGrabber> FrameGrabber;
	FILE* FFmpegPipe = nullptr;
	double LastFrameWallTime = 0.0;
	int32 CapturedFrames = 0;
};
