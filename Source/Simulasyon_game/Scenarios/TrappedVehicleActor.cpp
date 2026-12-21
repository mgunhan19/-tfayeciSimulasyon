// Copyright Epic Games, Inc. All Rights Reserved.

#include "TrappedVehicleActor.h"
#include "FirefighterCharacter.h"
#include "FireMissionManager.h"
#include "FireAudioHelper.h"
#include "Components/StaticMeshComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Engine/StaticMesh.h"
#include "Engine/Engine.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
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

	// 3D Sarı Teker Takozları (Aşama 1 tamamlanınca teker altlarına yerleşir)
	WheelChockFrontMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WheelChockFrontMesh"));
	WheelChockFrontMesh->SetupAttachment(CarBodyMesh);
	WheelChockFrontMesh->SetRelativeLocation(FVector(125.0f, -88.0f, 10.0f));
	WheelChockFrontMesh->SetRelativeScale3D(FVector(0.28f, 0.24f, 0.16f));
	WheelChockFrontMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WheelChockFrontMesh->SetVisibility(false);

	WheelChockRearMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WheelChockRearMesh"));
	WheelChockRearMesh->SetupAttachment(CarBodyMesh);
	WheelChockRearMesh->SetRelativeLocation(FVector(-125.0f, -88.0f, 10.0f));
	WheelChockRearMesh->SetRelativeScale3D(FVector(0.28f, 0.24f, 0.16f));
	WheelChockRearMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WheelChockRearMesh->SetVisibility(false);

	// Hidrolik kesici metal kıvılcımları
	CuttingSparksNiagara = CreateDefaultSubobject<UNiagaraComponent>(TEXT("CuttingSparksNiagara"));
	CuttingSparksNiagara->SetupAttachment(JammedDoorMesh);
	CuttingSparksNiagara->SetRelativeLocation(FVector(0.0f, -8.0f, 25.0f));
	CuttingSparksNiagara->SetRelativeScale3D(FVector(0.75f));
	CuttingSparksNiagara->bAutoActivate = false;
}

void ATrappedVehicleActor::BeginPlay()
{
	Super::BeginPlay();

	UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	UMaterialInstanceDynamic* YellowMat = BaseMat ? UMaterialInstanceDynamic::Create(BaseMat, this) : nullptr;
	if (YellowMat)
	{
		YellowMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.98f, 0.78f, 0.05f, 1.0f));
	}

	if (WheelChockFrontMesh && CubeMesh)
	{
		WheelChockFrontMesh->SetStaticMesh(CubeMesh);
		if (YellowMat) WheelChockFrontMesh->SetMaterial(0, YellowMat);
	}
	if (WheelChockRearMesh && CubeMesh)
	{
		WheelChockRearMesh->SetStaticMesh(CubeMesh);
		if (YellowMat) WheelChockRearMesh->SetMaterial(0, YellowMat);
	}
	if (CuttingSparksNiagara)
	{
		if (UNiagaraSystem* SparkSys = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FireSimulation/VFX/NS_Fire_Sparks.NS_Fire_Sparks")))
		{
			CuttingSparksNiagara->SetAsset(SparkSys);
		}
	}
}

void ATrappedVehicleActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bDoorCutOpen || CurrentStep == EExtricationStep::Completed)
	{
		if (CuttingSparksNiagara && CuttingSparksNiagara->IsActive())
		{
			CuttingSparksNiagara->Deactivate();
		}
		return;
	}

	if (SparkSoundCooldown > 0.0f)
	{
		SparkSoundCooldown = FMath::Max(0.0f, SparkSoundCooldown - DeltaTime);
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	AFirefighterCharacter* Player = Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));
	if (!PC || !Player) return;

	const float Dist = FVector::Dist2D(Player->GetActorLocation(), GetActorLocation());
	if (Dist >= 340.0f)
	{
		if (CuttingSparksNiagara && CuttingSparksNiagara->IsActive())
		{
			CuttingSparksNiagara->Deactivate();
		}
		return;
	}

	const bool bHoldingE = PC->IsInputKeyDown(EKeys::E);
	float StepDuration = 1.2f;
	FString PromptTitle;
	FString ActionTitle;

	switch (CurrentStep)
	{
	case EExtricationStep::StabilizeChocks:
		StepDuration = 1.1f;
		PromptTitle = TEXT("🟨 [ADIM 1/4: ARAÇ SABİTLEME] Teker takozlarını koymak için [E] basılı tutun");
		ActionTitle = TEXT("🟨 [ADIM 1/4] Teker takozları yerleştiriliyor...");
		break;
	case EExtricationStep::DisconnectBattery:
		StepDuration = 1.3f;
		PromptTitle = TEXT("🔋 [ADIM 2/4: AKÜ KESME] Airbag/kıvılcım riski için akü kutup başını kes [E] basılı tut");
		ActionTitle = TEXT("🔋 [ADIM 2/4] 12V akü kutup başı kesiliyor...");
		break;
	case EExtricationStep::BreakGlass:
		StepDuration = 0.9f;
		PromptTitle = TEXT("🪟 [ADIM 3/4: CAM YÖNETİMİ] Yan camı kontrollü kırmak için [E] basılı tutun");
		ActionTitle = TEXT("🪟 [ADIM 3/4] Yan cam güvenle kırılıyor...");
		break;
	case EExtricationStep::HydraulicCutDoor:
	default:
		StepDuration = FMath::Max(1.0f, CutDurationSeconds);
		PromptTitle = TEXT("🔧 [ADIM 4/4: HİDROLİK KESİCİ] Sıkışan kapıyı kesmek için [E] basılı tutun");
		ActionTitle = TEXT("🔧 [ADIM 4/4: HİDROLİK KESİCİ] Menteşe & B-direği kesiliyor...");
		break;
	}

	if (bHoldingE)
	{
		StepProgress = FMath::Clamp(StepProgress + (DeltaTime / StepDuration), 0.0f, 1.0f);

		// Genel ilerleme (0..1)
		const float StepBase = static_cast<float>(static_cast<uint8>(CurrentStep)) * 0.25f;
		CutProgress = FMath::Clamp(StepBase + StepProgress * 0.25f, 0.0f, 1.0f);

		// 4. adımda (Hidrolik Kesici) gerçek kıvılcım VFX ve metal gıcırtı sesi!
		if (CurrentStep == EExtricationStep::HydraulicCutDoor)
		{
			if (CuttingSparksNiagara && !CuttingSparksNiagara->IsActive())
			{
				CuttingSparksNiagara->Activate(true);
			}
			if (SparkSoundCooldown <= 0.0f)
			{
				SparkSoundCooldown = 0.55f;
				UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetStructureCreakSound(), GetActorLocation(), 0.72f * UFireAudioHelper::GetEffectiveVolume(), 1.45f);
			}
		}

		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(65, 0.15f, FColor::Orange,
				FString::Printf(TEXT("%s %%%.0f"), *ActionTitle, StepProgress * 100.0f));
		}

		if (StepProgress >= 1.0f)
		{
			StepProgress = 0.0f;
			if (CurrentStep == EExtricationStep::StabilizeChocks)
			{
				if (WheelChockFrontMesh) WheelChockFrontMesh->SetVisibility(true);
				if (WheelChockRearMesh) WheelChockRearMesh->SetVisibility(true);
				UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetDoorBreachSound(), GetActorLocation(), 0.55f * UFireAudioHelper::GetEffectiveVolume(), 1.3f);
				CurrentStep = EExtricationStep::DisconnectBattery;
				if (GEngine) GEngine->AddOnScreenDebugMessage(65, 3.0f, FColor::Cyan, TEXT("✅ [1/4 TAMAM] Araç teker takozlarıyla sabitlendi! Şimdi aküyü kesin."));
			}
			else if (CurrentStep == EExtricationStep::DisconnectBattery)
			{
				UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetElectricArcSound(), GetActorLocation(), 0.55f * UFireAudioHelper::GetEffectiveVolume(), 1.25f);
				CurrentStep = EExtricationStep::BreakGlass;
				if (GEngine) GEngine->AddOnScreenDebugMessage(65, 3.0f, FColor::Cyan, TEXT("✅ [2/4 TAMAM] Akü enerjisi kesildi (Airbag güvenli)! Şimdi yan camı kırın."));
			}
			else if (CurrentStep == EExtricationStep::BreakGlass)
			{
				UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetGlassBreakSound(), GetActorLocation(), 1.0f * UFireAudioHelper::GetEffectiveVolume());
				CurrentStep = EExtricationStep::HydraulicCutDoor;
				if (GEngine) GEngine->AddOnScreenDebugMessage(65, 3.0f, FColor::Cyan, TEXT("✅ [3/4 TAMAM] Cam kontrollü kırıldı! Şimdi hidrolik kesiciyle kapıyı kesin."));
			}
			else if (CurrentStep == EExtricationStep::HydraulicCutDoor)
			{
				bDoorCutOpen = true;
				CutProgress = 1.0f;
				CurrentStep = EExtricationStep::Completed;
				if (CuttingSparksNiagara) CuttingSparksNiagara->Deactivate();
				if (JammedDoorMesh)
				{
					JammedDoorMesh->SetRelativeLocation(FVector(10.0f, -155.0f, 8.0f));
					JammedDoorMesh->SetRelativeRotation(FRotator(85.0f, 24.0f, 0.0f));
				}
				UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetDoorBreachSound(), GetActorLocation(), 1.05f * UFireAudioHelper::GetEffectiveVolume());
				if (GEngine)
				{
					GEngine->AddOnScreenDebugMessage(65, 5.0f, FColor::Emerald, TEXT("✅ [4/4 KAPI SÖKÜLDÜ!] Protokol tamamlandı — yaralı sürücüyü [E] ile ambulansa taşıyın!"));
				}
				for (TActorIterator<AFireMissionManager> It(GetWorld()); It; ++It)
				{
					It->TotalScore += 150;
					It->NotifyVehicleDoorCut();
					break;
				}
			}
		}
	}
	else
	{
		if (CuttingSparksNiagara && CuttingSparksNiagara->IsActive())
		{
			CuttingSparksNiagara->Deactivate();
		}
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(65, 0.15f, FColor::Yellow, PromptTitle);
		}
	}
}
