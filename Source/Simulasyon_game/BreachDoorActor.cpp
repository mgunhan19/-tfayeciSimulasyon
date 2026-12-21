// Copyright Epic Games, Inc. All Rights Reserved.

#include "BreachDoorActor.h"
#include "FirefighterCharacter.h"
#include "FireMissionManager.h"
#include "FireActor.h"
#include "FireAudioHelper.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "EngineUtils.h"
#include "Engine/Engine.h"

ABreachDoorActor::ABreachDoorActor()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	DoorHingePivot = CreateDefaultSubobject<USceneComponent>(TEXT("DoorHingePivot"));
	DoorHingePivot->SetupAttachment(RootComponent);

	DoorLeafMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorLeafMesh"));
	DoorLeafMesh->SetupAttachment(DoorHingePivot);
	DoorLeafMesh->SetCollisionProfileName(TEXT("BlockAll"));

	// Kapalıyken apartmana kesinlikle girilmesini engelleyen geniş çarpışma kutusu
	// Varsayılan yerel eksende kapı kanadı X+ yönünde (~122 cm) uzanır (door.door pivotu menteşededir)
	BlockingCollider = CreateDefaultSubobject<UBoxComponent>(TEXT("BlockingCollider"));
	BlockingCollider->SetupAttachment(DoorHingePivot);
	BlockingCollider->SetRelativeLocation(FVector(62.0f, 0.0f, 120.0f));
	BlockingCollider->SetBoxExtent(FVector(68.0f, 18.0f, 125.0f));
	BlockingCollider->SetCollisionProfileName(TEXT("BlockAll"));

	DoorAlertLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("DoorAlertLight"));
	DoorAlertLight->SetupAttachment(DoorHingePivot);
	DoorAlertLight->SetRelativeLocation(FVector(62.0f, -38.0f, 130.0f));
	DoorAlertLight->SetLightColor(FLinearColor(1.0f, 0.55f, 0.12f));
	DoorAlertLight->IntensityUnits = ELightUnits::Candelas;
	DoorAlertLight->Intensity = 48.0f;
	DoorAlertLight->AttenuationRadius = 360.0f;
	DoorAlertLight->SetCastShadows(false);

	BreachSparksNiagara = CreateDefaultSubobject<UNiagaraComponent>(TEXT("BreachSparksNiagara"));
	BreachSparksNiagara->SetupAttachment(DoorHingePivot);
	BreachSparksNiagara->SetRelativeLocation(FVector(105.0f, -15.0f, 105.0f));
	BreachSparksNiagara->SetRelativeScale3D(FVector(0.65f));
	BreachSparksNiagara->bAutoActivate = false;
}

void ABreachDoorActor::BeginPlay()
{
	Super::BeginPlay();

	if (!bUsingCustomLeafMesh && DoorLeafMesh && !DoorLeafMesh->GetStaticMesh())
	{
		UStaticMesh* DoorAsset = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/FireSimulation/Environment/FBX/door.door"));
		if (DoorAsset)
		{
			DoorLeafMesh->SetStaticMesh(DoorAsset);
			DoorLeafMesh->SetRelativeScale3D(FVector(0.25f, 0.25f, 0.25f));
		}
		else if (UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
		{
			DoorLeafMesh->SetStaticMesh(CubeMesh);
			DoorLeafMesh->SetRelativeLocation(FVector(62.0f, 0.0f, 115.0f));
			DoorLeafMesh->SetRelativeScale3D(FVector(1.24f, 0.12f, 2.30f));
			if (UMaterialInterface* WoodMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FireSimulation/Environment/FBX/wood.wood")))
			{
				DoorLeafMesh->SetMaterial(0, WoodMat);
			}
		}
	}

	if (BreachSparksNiagara)
	{
		if (UNiagaraSystem* SparkSys = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FireSimulation/VFX/NS_Fire_Sparks.NS_Fire_Sparks")))
		{
			BreachSparksNiagara->SetAsset(SparkSys);
		}
	}
}

void ABreachDoorActor::ConfigureFromExistingDoor(UStaticMesh* ExistingMesh, const FVector& LeafScale, bool bUseFallbackBox)
{
	bUsingCustomLeafMesh = true;
	if (ExistingMesh && !bUseFallbackBox && DoorLeafMesh)
	{
		DoorLeafMesh->SetStaticMesh(ExistingMesh);
		DoorLeafMesh->SetRelativeLocation(FVector::ZeroVector);
		DoorLeafMesh->SetRelativeRotation(FRotator::ZeroRotator);
		DoorLeafMesh->SetRelativeScale3D(LeafScale);

		// Kapı mesh'inin gerçek yerel bounding box'ına göre BlockingCollider'ı tam oturt
		const FBoxSphereBounds LocalBounds = ExistingMesh->GetBounds();
		const FVector ScaledOrigin = LocalBounds.Origin * LeafScale;
		const FVector ScaledExtent = LocalBounds.BoxExtent * LeafScale;
		if (BlockingCollider && ScaledExtent.GetMax() > 25.0f)
		{
			BlockingCollider->SetRelativeLocation(ScaledOrigin);
			BlockingCollider->SetBoxExtent(FVector(
				FMath::Max(ScaledExtent.X, 16.0f),
				FMath::Max(ScaledExtent.Y, 16.0f),
				FMath::Max(ScaledExtent.Z, 115.0f)));
		}
		if (DoorAlertLight && ScaledExtent.GetMax() > 25.0f)
		{
			DoorAlertLight->SetRelativeLocation(ScaledOrigin + FVector(0.0f, -35.0f, 15.0f));
		}
		if (BreachSparksNiagara && ScaledExtent.GetMax() > 25.0f)
		{
			BreachSparksNiagara->SetRelativeLocation(ScaledOrigin + FVector(0.0f, -15.0f, -10.0f));
		}
	}
	else if (DoorLeafMesh)
	{
		if (UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
		{
			DoorLeafMesh->SetStaticMesh(CubeMesh);
			DoorLeafMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 120.0f));
			DoorLeafMesh->SetRelativeScale3D(FVector(0.14f, 1.32f, 2.40f));
			if (UMaterialInterface* WoodMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FireSimulation/Environment/FBX/wood.wood")))
			{
				DoorLeafMesh->SetMaterial(0, WoodMat);
			}
		}
		if (BlockingCollider)
		{
			BlockingCollider->SetRelativeLocation(FVector(0.0f, 0.0f, 120.0f));
			BlockingCollider->SetBoxExtent(FVector(18.0f, 70.0f, 125.0f));
		}
		if (DoorAlertLight)
		{
			DoorAlertLight->SetRelativeLocation(FVector(-38.0f, 0.0f, 130.0f));
		}
		if (BreachSparksNiagara)
		{
			BreachSparksNiagara->SetRelativeLocation(FVector(-15.0f, 20.0f, 105.0f));
		}
	}
}

FVector ABreachDoorActor::GetDoorCenterWorldLocation() const
{
	if (BlockingCollider)
	{
		return BlockingCollider->GetComponentLocation();
	}
	return GetActorLocation() + FVector(0.0f, 0.0f, 120.0f);
}

void ABreachDoorActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Kapı kırıldıysa menteşeyi yumuşakça açık pozisyona döndür ve ışığı söndür
	if (bIsBreached)
	{
		bIsPlayerNearby = false;
		bIsPlayerForcing = false;

		if (DoorHingePivot)
		{
			CurrentSwingYaw = FMath::FInterpTo(CurrentSwingYaw, OpenSwingYawOffset, DeltaTime, 4.8f);
			DoorHingePivot->SetRelativeRotation(FRotator(0.0f, CurrentSwingYaw, 0.0f));
		}
		if (DoorAlertLight && DoorAlertLight->Intensity > 0.5f)
		{
			DoorAlertLight->SetIntensity(FMath::FInterpTo(DoorAlertLight->Intensity, 0.0f, DeltaTime, 5.0f));
		}
		if (BreachSparksNiagara && BreachSparksNiagara->IsActive())
		{
			BreachSparksNiagara->Deactivate();
		}
		return;
	}

	// Kilitli kapıda hafif nabızlı amber uyarı ışığı
	if (DoorAlertLight)
	{
		const float Pulse = 36.0f + 22.0f * FMath::Sin(World->GetTimeSeconds() * 5.0f);
		DoorAlertLight->SetIntensity(Pulse);
	}

	// Sarsıntı animasyonu (zorlama veya ilk deneme titreşimi)
	if (ShakeTimer > 0.0f)
	{
		ShakeTimer = FMath::Max(0.0f, ShakeTimer - DeltaTime);
		if (DoorHingePivot)
		{
			const float Jitter = FMath::Sin(World->GetTimeSeconds() * 55.0f) * (2.8f * (ShakeTimer / 0.35f));
			DoorHingePivot->SetRelativeRotation(FRotator(0.0f, Jitter, 0.0f));
		}
	}
	else if (DoorHingePivot && !bIsPlayerForcing)
	{
		DoorHingePivot->SetRelativeRotation(FRotator::ZeroRotator);
	}

	// Oyuncu yakınlığı ve [E] basılı tutma kontrolü
	APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);
	AFirefighterCharacter* Player = Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
	if (!PC || !Player || Player->bIsSleepingInBed)
	{
		bIsPlayerNearby = false;
		bIsPlayerForcing = false;
		return;
	}

	const float Dist = FVector::Dist2D(Player->GetActorLocation(), GetDoorCenterWorldLocation());
	bIsPlayerNearby = (Dist <= InteractionRadiusCm);

	if (!bIsPlayerNearby)
	{
		bIsPlayerForcing = false;
		if (BreachSparksNiagara && BreachSparksNiagara->IsActive())
		{
			BreachSparksNiagara->Deactivate();
		}
		return;
	}

	// Oyuncu [E] tuşuna basılı tutuyorsa kapıyı zorla açma ilerlemesini artır
	const bool bHoldingE = PC->IsInputKeyDown(EKeys::E);
	if (bHoldingE)
	{
		if (!bTriedOpeningOnce)
		{
			TryOpenOrRattle(Player);
		}

		bIsPlayerForcing = true;
		const float Rate = 100.0f / FMath::Max(1.0f, ForceOpenDurationSeconds);
		BreachProgressPercent = FMath::Clamp(BreachProgressPercent + Rate * DeltaTime, 0.0f, 100.0f);

		// Zorlarken kapı esner/titrer
		if (DoorHingePivot)
		{
			const float FlexYaw = (BreachProgressPercent * 0.06f) + FMath::Sin(World->GetTimeSeconds() * 38.0f) * 1.9f;
			DoorHingePivot->SetRelativeRotation(FRotator(0.0f, FlexYaw, 0.0f));
		}

		// Kademeli darbe / gıcırtı sesleri (%25, %55, %85)
		StrainSoundTimer -= DeltaTime;
		const int32 TargetStage = (BreachProgressPercent >= 80.0f) ? 3 : ((BreachProgressPercent >= 48.0f) ? 2 : 1);
		if (TargetStage > StrainStageTriggered || StrainSoundTimer <= 0.0f)
		{
			StrainStageTriggered = FMath::Max(StrainStageTriggered, TargetStage);
			StrainSoundTimer = 0.72f;
			TriggerStrainImpact(GetDoorCenterWorldLocation(), 0.92f + TargetStage * 0.08f);
		}

		if (BreachProgressPercent >= 100.0f)
		{
			CompleteBreach(false);
		}
	}
	else
	{
		bIsPlayerForcing = false;
		if (BreachSparksNiagara && BreachSparksNiagara->IsActive())
		{
			BreachSparksNiagara->Deactivate();
		}
	}
}

void ABreachDoorActor::TryOpenOrRattle(AFirefighterCharacter* Firefighter)
{
	if (bIsBreached)
	{
		return;
	}

	const bool bFirstAttempt = !bTriedOpeningOnce;
	bTriedOpeningOnce = true;
	ShakeTimer = 0.35f;

	UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetStructureCreakSound(),
		GetDoorCenterWorldLocation(), 1.15f * UFireAudioHelper::GetEffectiveVolume(), 1.28f);

	if (GetWorld())
	{
		for (TActorIterator<AFireMissionManager> It(GetWorld()); It; ++It)
		{
			if (bFirstAttempt)
			{
				It->ShowHUDWarning(
					TEXT("🚪 KAPI KİLİTLİ / SIKIŞMIŞ! Isıdan genleşmiş — [E] BASILI TUTARAK zorlayın veya [2] İtfaiye Baltası ile kırın!"),
					4.8f, FLinearColor(1.0f, 0.58f, 0.12f, 1.0f));
				It->ActiveCommanderRadioText = TEXT("📻 KOMUTAN: Kapı sıkışmış! Önce [T] ile ısı kontrolü yap, ardından [E] basılı tutarak veya [2] Balta ile kapıyı kır!");
				It->CommanderRadioTimer = 6.5f;
			}
			break;
		}
	}
}

void ABreachDoorActor::ApplyAxeHit(const FVector& ImpactPoint)
{
	if (bIsBreached)
	{
		return;
	}

	bTriedOpeningOnce = true;
	ShakeTimer = 0.35f;
	BreachProgressPercent = FMath::Clamp(BreachProgressPercent + 35.0f, 0.0f, 100.0f);
	TriggerStrainImpact(ImpactPoint, 1.05f);

	if (BreachProgressPercent >= 100.0f)
	{
		CompleteBreach(true);
	}
	else if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(63, 2.5f, FColor::Orange,
			FString::Printf(TEXT("🪓 KAPI BALTAYLA ZORLANIYOR... %%%.0f (Bir darbe daha!)"), BreachProgressPercent));
	}
}

void ABreachDoorActor::MarkHeatChecked()
{
	if (bHeatCheckPerformed || bIsBreached)
	{
		return;
	}

	bHeatCheckPerformed = true;
	if (GetWorld())
	{
		for (TActorIterator<AFireMissionManager> It(GetWorld()); It; ++It)
		{
			It->TotalScore += 75;
			It->ActiveCommanderRadioText = TEXT("✅ KOMUTAN: Harika prosedür! Kapı ısı testi tamam (+75 Puan). Şimdi [E] basılı tutarak veya [2] Balta ile kapıyı aç!");
			It->CommanderRadioTimer = 5.0f;
			break;
		}
	}
}

void ABreachDoorActor::TriggerStrainImpact(const FVector& ImpactPos, float Pitch)
{
	UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetDoorBreachSound(),
		ImpactPos, 0.92f * UFireAudioHelper::GetEffectiveVolume(), Pitch);

	if (BreachSparksNiagara)
	{
		BreachSparksNiagara->Activate(true);
	}
}

void ABreachDoorActor::CompleteBreach(bool bByAxe)
{
	if (bIsBreached)
	{
		return;
	}

	bIsBreached = true;
	bIsPlayerForcing = false;
	BreachProgressPercent = 100.0f;

	// Çarpışmayı hemen kaldır ki oyuncu / kazazede / hortum kapıdan rahatça geçebilsin
	if (BlockingCollider)
	{
		BlockingCollider->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	if (DoorLeafMesh)
	{
		DoorLeafMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	const FVector DoorPos = GetDoorCenterWorldLocation();
	UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetDoorBreachSound(),
		DoorPos, 1.35f * UFireAudioHelper::GetEffectiveVolume(), 0.95f);

	if (BreachSparksNiagara)
	{
		BreachSparksNiagara->Activate(true);
	}

	// Kapı arkasında soğutulmamış ve oksijeni kritik düşük Backdraft ateşi varsa uyar/tetikle
	if (GetWorld())
	{
		for (TActorIterator<AFireActor> FireIt(GetWorld()); FireIt; ++FireIt)
		{
			if (FireIt->HasBackdraftRisk() && FVector::Dist(FireIt->GetActorLocation(), DoorPos) < 620.0f)
			{
				FireIt->TriggerBackdraft();
				break;
			}
		}

		for (TActorIterator<AFireMissionManager> MgrIt(GetWorld()); MgrIt; ++MgrIt)
		{
			MgrIt->HandleEntryDoorBreached();
			break;
		}
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(63, 4.5f, FColor::Emerald,
			bByAxe
				? TEXT("🪓 [KAPI KIRILDI!] Daire giriş kapısı baltayla açıldı! Şimdi sıradaki önceliğe geçin: ANA ELEKTRİK ŞALTERİNİ KAPATIN!")
				: TEXT("🚪 [KAPI ZORLANARAK AÇILDI!] İçeri giriş sağlandı! Şimdi sıradaki öncelik: Giriş holündeki ANA ELEKTRİK ŞALTERİNİ [E] ile kapatın!"));
	}

	OnDoorBreached.Broadcast(this);
}
