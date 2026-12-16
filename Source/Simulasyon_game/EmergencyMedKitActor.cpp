// Copyright Epic Games, Inc. All Rights Reserved.

#include "EmergencyMedKitActor.h"
#include "FirefighterCharacter.h"
#include "FireMissionManager.h"
#include "FireAudioHelper.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "DrawDebugHelpers.h"

AEmergencyMedKitActor::AEmergencyMedKitActor()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	KitBody = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("KitBody"));
	KitBody->SetupAttachment(RootComponent);
	KitBody->SetRelativeScale3D(FVector(0.35f, 0.55f, 0.26f));
	KitBody->SetCollisionProfileName(TEXT("BlockAll"));

	BeaconLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BeaconLight"));
	BeaconLight->SetupAttachment(RootComponent);
	BeaconLight->SetRelativeLocation(FVector(0.0f, 0.0f, 20.0f));
	BeaconLight->SetLightColor(FLinearColor(0.2f, 0.85f, 1.0f));
	BeaconLight->Intensity = 180.0f;
	BeaconLight->AttenuationRadius = 250.0f;
	BeaconLight->SetCastShadows(false);

	InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));
	InteractionSphere->SetupAttachment(RootComponent);
	InteractionSphere->SetSphereRadius(180.0f);
	InteractionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractionSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
}

void AEmergencyMedKitActor::BeginPlay()
{
	Super::BeginPlay();

	UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* RedMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FireSimulation/Environment/FBX/carpet.carpet"));

	if (CubeMesh && KitBody && !KitBody->GetStaticMesh())
	{
		KitBody->SetStaticMesh(CubeMesh);
		if (RedMat) KitBody->SetMaterial(0, RedMat);
	}
}

void AEmergencyMedKitActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	BeaconPulse += DeltaTime * 3.5f;

	if (BeaconLight && KitState != EMedKitState::Delivered)
	{
		BeaconLight->SetIntensity(120.0f + 60.0f * FMath::Sin(BeaconPulse));
	}

	if (GetWorld())
	{
		APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
		const float DistToPlayer = PlayerPawn ? FVector::Dist(PlayerPawn->GetActorLocation(), GetActorLocation()) : 100000.0f;

		if (DistToPlayer < 250.0f)
		{
			const FVector TextLoc = GetActorLocation() + FVector(0.0f, 0.0f, 30.0f);

			if (KitState == EMedKitState::OnGround)
			{
				DrawDebugString(GetWorld(), TextLoc,
					TEXT("📦 İlk Yardım Çantası [E: Al]"),
					nullptr, FColor(0, 220, 255), 0.05f, false, 0.75f);
			}
			else if (KitState == EMedKitState::Carried)
			{
				DrawDebugString(GetWorld(), TextLoc,
					TEXT("🏃 Ambulansa Taşı [E: Bırak]"),
					nullptr, FColor(255, 220, 0), 0.05f, false, 0.75f);
			}
			else if (KitState == EMedKitState::Delivered)
			{
				DrawDebugString(GetWorld(), TextLoc,
					TEXT("✅ Ambulansa Teslim Edildi"),
					nullptr, FColor(50, 255, 120), 0.05f, false, 0.75f);
			}
		}
	}
}

void AEmergencyMedKitActor::Interact(AFirefighterCharacter* Firefighter)
{
	if (!Firefighter) return;

	if (KitState == EMedKitState::OnGround)
	{
		Pickup(Firefighter);
	}
	else if (KitState == EMedKitState::Carried && CarryingFirefighter == Firefighter)
	{
		Drop();
	}
}

void AEmergencyMedKitActor::Pickup(AFirefighterCharacter* Firefighter)
{
	if (!Firefighter || KitState == EMedKitState::Delivered) return;

	CarryingFirefighter = Firefighter;
	Firefighter->CarriedMedKit = this;
	KitState = EMedKitState::Carried;

	SetActorEnableCollision(false);
	if (KitBody)
	{
		KitBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	if (USkeletalMeshComponent* MeshComp = Firefighter->GetMesh())
	{
		FName SocketToUse = MeshComp->DoesSocketExist(TEXT("hand_l")) ? FName(TEXT("hand_l")) : FName(TEXT("pelvis"));
		AttachToComponent(MeshComp, FAttachmentTransformRules::SnapToTargetNotIncludingScale, SocketToUse);
		SetActorRelativeLocation(FVector(10.0f, 0.0f, 0.0f));
	}
	else
	{
		AttachToActor(Firefighter, FAttachmentTransformRules::KeepRelativeTransform);
		SetActorRelativeLocation(FVector(30.0f, -25.0f, 0.0f));
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(33, 4.0f, FColor::Cyan,
			TEXT("📦 [İLK YARDIM ÇANTASI ALINDI] Dışarıdaki ambulansın yanındaki yeşil alana teslim edin!"));
	}
}

void AEmergencyMedKitActor::Drop()
{
	if (KitState != EMedKitState::Carried) return;

	if (CarryingFirefighter)
	{
		CarryingFirefighter->CarriedMedKit = nullptr;
	}

	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	KitState = EMedKitState::OnGround;
	CarryingFirefighter = nullptr;

	SetActorEnableCollision(true);
	if (KitBody)
	{
		KitBody->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		KitBody->SetCollisionProfileName(TEXT("BlockAll"));
	}

	// Yere yerleştir
	FVector DropLoc = GetActorLocation();
	DropLoc.Z = 15.0f;
	SetActorLocation(DropLoc);

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(34, 3.0f, FColor::Yellow,
			TEXT("📦 İlk yardım çantası yere bırakıldı. Tekrar [E] ile alabilirsiniz."));
	}
}

void AEmergencyMedKitActor::CompleteDelivery(const FVector& DeliveryLocation)
{
	if (KitState == EMedKitState::Delivered) return;

	if (CarryingFirefighter)
	{
		CarryingFirefighter->CarriedMedKit = nullptr;
	}

	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	KitState = EMedKitState::Delivered;
	CarryingFirefighter = nullptr;

	SetActorEnableCollision(true);
	if (KitBody)
	{
		KitBody->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}

	SetActorLocation(DeliveryLocation);
	SetActorRotation(FRotator::ZeroRotator);

	if (BeaconLight)
	{
		BeaconLight->SetLightColor(FLinearColor(0.1f, 1.0f, 0.3f));
		BeaconLight->Intensity = 100.0f;
	}

	if (GetWorld())
	{
		UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetFireExtinguishedSound(), GetActorLocation(), 1.1f);
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(35, 6.0f, FColor::Emerald,
			TEXT("✅ [İLK YARDIM ÇANTASI AMBULANSA TESLİM EDİLDİ] Sağlık ekibine gerekli acil tıbbi malzeme başarıyla ulaştırıldı!"));
	}

	OnMedKitDelivered.Broadcast(this);

	for (TActorIterator<AFireMissionManager> It(GetWorld()); It; ++It)
	{
		It->HandleMedKitDelivered();
		break;
	}
}
