// Copyright Epic Games, Inc. All Rights Reserved.

#include "TrappedVehicleActor.h"
#include "FirefighterCharacter.h"
#include "FireMissionManager.h"
#include "FireAudioHelper.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "UObject/ConstructorHelpers.h"
#include "EngineUtils.h"

ATrappedVehicleActor::ATrappedVehicleActor()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> BodyFinder(TEXT("/Game/FireSimulation/Environment/FBX/body.body"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DoorFinder(TEXT("/Game/FireSimulation/Environment/FBX/doorLeft.doorLeft"));

	CarBodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CarBodyMesh"));
	CarBodyMesh->SetupAttachment(RootComponent);
	if (BodyFinder.Succeeded()) CarBodyMesh->SetStaticMesh(BodyFinder.Object);
	CarBodyMesh->SetCollisionProfileName(TEXT("BlockAll"));

	JammedDoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("JammedDoorMesh"));
	JammedDoorMesh->SetupAttachment(CarBodyMesh);
	if (DoorFinder.Succeeded()) JammedDoorMesh->SetStaticMesh(DoorFinder.Object);
	JammedDoorMesh->SetRelativeLocation(FVector(10.0f, -65.0f, 35.0f));
	JammedDoorMesh->SetCollisionProfileName(TEXT("NoCollision"));
}

void ATrappedVehicleActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bDoorCutOpen) return;

	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	AFirefighterCharacter* Player = Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));
	if (!PC || !Player) return;

	const float Dist = FVector::Dist2D(Player->GetActorLocation(), GetActorLocation());
	if (Dist < 320.0f)
	{
		if (PC->IsInputKeyDown(EKeys::E))
		{
			CutProgress = FMath::Clamp(CutProgress + (DeltaTime / FMath::Max(0.5f, CutDurationSeconds)), 0.0f, 1.0f);
			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(65, 0.15f, FColor::Orange,
					FString::Printf(TEXT("🔧 [HİDROLİK KESİCİ] Sıkışan kapı kesiliyor... %%%.0f"), CutProgress * 100.0f));
			}

			if (CutProgress >= 1.0f)
			{
				bDoorCutOpen = true;
				if (JammedDoorMesh)
				{
					JammedDoorMesh->SetRelativeLocation(FVector(10.0f, -145.0f, 8.0f));
					JammedDoorMesh->SetRelativeRotation(FRotator(85.0f, 20.0f, 0.0f));
				}
				UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetDoorBreachSound(), GetActorLocation(), 0.9f * UFireAudioHelper::GetEffectiveVolume());
				if (GEngine)
				{
					GEngine->AddOnScreenDebugMessage(65, 5.0f, FColor::Emerald, TEXT("✅ [KAPI AÇILDI!] Yaralı sürücüyü [E] ile alıp ambulansa taşıyın!"));
				}
				for (TActorIterator<AFireMissionManager> It(GetWorld()); It; ++It)
				{
					It->NotifyVehicleDoorCut();
					break;
				}
			}
		}
		else if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(65, 0.15f, FColor::Yellow, TEXT("🔧 [SIKIŞMIŞ ARAÇ] Hidrolik kesici ile kapıyı açmak için [E] tuşuna basılı tutun"));
		}
	}
}
