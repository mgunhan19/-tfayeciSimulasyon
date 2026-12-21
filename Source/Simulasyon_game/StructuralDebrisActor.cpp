// Copyright Epic Games, Inc. All Rights Reserved.

#include "StructuralDebrisActor.h"
#include "FirefighterCharacter.h"
#include "FireAudioHelper.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

AStructuralDebrisActor::AStructuralDebrisActor()
{
	PrimaryActorTick.bCanEverTick = true;

	CollisionBox = CreateDefaultSubobject<UBoxComponent>(TEXT("CollisionBox"));
	RootComponent = CollisionBox;
	CollisionBox->SetBoxExtent(FVector(105.0f, 38.0f, 24.0f));
	CollisionBox->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	CollisionBox->SetCollisionEnabled(ECollisionEnabled::NoCollision); // Uyarı ve düşüş anında takılmasın; yere inince yolu tıkar

	BeamMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BeamMesh"));
	BeamMesh->SetupAttachment(RootComponent);
	BeamMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BeamMesh->SetRelativeScale3D(FVector(2.15f, 0.34f, 0.28f));

	RubbleMeshA = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RubbleMeshA"));
	RubbleMeshA->SetupAttachment(RootComponent);
	RubbleMeshA->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RubbleMeshA->SetRelativeLocation(FVector(55.0f, 28.0f, -6.0f));
	RubbleMeshA->SetRelativeRotation(FRotator(12.0f, 34.0f, -8.0f));
	RubbleMeshA->SetRelativeScale3D(FVector(0.55f, 0.45f, 0.32f));

	RubbleMeshB = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RubbleMeshB"));
	RubbleMeshB->SetupAttachment(RootComponent);
	RubbleMeshB->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RubbleMeshB->SetRelativeLocation(FVector(-62.0f, -24.0f, -8.0f));
	RubbleMeshB->SetRelativeRotation(FRotator(-10.0f, -48.0f, 14.0f));
	RubbleMeshB->SetRelativeScale3D(FVector(0.48f, 0.38f, 0.26f));

	DustEmberNiagara = CreateDefaultSubobject<UNiagaraComponent>(TEXT("DustEmberNiagara"));
	DustEmberNiagara->SetupAttachment(RootComponent);
	DustEmberNiagara->bAutoActivate = true;
}

void AStructuralDebrisActor::BeginPlay()
{
	Super::BeginPlay();

	WarningRemaining = WarningDurationSeconds;
	LandedRotation = FRotator(FMath::FRandRange(-4.0f, 4.0f), FMath::FRandRange(0.0f, 360.0f), FMath::FRandRange(-6.0f, 6.0f));

	// NOT: 59m genişliğindeki coast_rocks_01_1k sahil kayası dev siyah engel oluşturduğu için tamamen kaldırıldı
	UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* BasicMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	UMaterialInstanceDynamic* WoodMat = nullptr;
	if (BasicMat)
	{
		WoodMat = UMaterialInstanceDynamic::Create(BasicMat, this);
		if (WoodMat)
		{
			WoodMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.28f, 0.18f, 0.10f, 1.0f));
		}
	}

	if (BeamMesh && CubeMesh)
	{
		BeamMesh->SetStaticMesh(CubeMesh);
		if (WoodMat) BeamMesh->SetMaterial(0, WoodMat);
		BeamMesh->SetVisibility(false);
	}
	if (RubbleMeshA)
	{
		RubbleMeshA->SetStaticMesh(nullptr);
		RubbleMeshA->SetVisibility(false);
		RubbleMeshA->SetHiddenInGame(true);
	}
	if (RubbleMeshB)
	{
		RubbleMeshB->SetStaticMesh(nullptr);
		RubbleMeshB->SetVisibility(false);
		RubbleMeshB->SetHiddenInGame(true);
	}

	if (DustEmberNiagara)
	{
		DustEmberNiagara->DeactivateImmediate();
		DustEmberNiagara->SetAsset(nullptr);
		DustEmberNiagara->SetVisibility(false);
		DustEmberNiagara->SetHiddenInGame(true);
	}

	DetectFloorHeight();

	// Tavandan çatırdama uyarısı sesi
	if (GetWorld())
	{
		UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetStructureCreakSound(), GetActorLocation(), 1.25f * UFireAudioHelper::GetEffectiveVolume(), 0.92f);
	}
}

void AStructuralDebrisActor::DetectFloorHeight()
{
	TargetFloorZ = GetActorLocation().Z - 240.0f;
	if (!GetWorld())
	{
		return;
	}

	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	if (GetWorld()->LineTraceSingleByChannel(Hit, GetActorLocation(), GetActorLocation() - FVector(0.0f, 0.0f, 700.0f), ECC_WorldStatic, Params))
	{
		TargetFloorZ = Hit.ImpactPoint.Z + 22.0f;
	}
}

void AStructuralDebrisActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bHasLanded)
	{
		return;
	}

	if (!bIsFalling)
	{
		WarningRemaining -= DeltaTime;
		if (WarningRemaining <= 0.0f)
		{
			bIsFalling = true;
			if (BeamMesh) BeamMesh->SetVisibility(true);
			if (RubbleMeshA) RubbleMeshA->SetVisibility(true);
			if (RubbleMeshB) RubbleMeshB->SetVisibility(true);
		}
		return;
	}

	// Yerçekimi ile hızlı çöküş
	FallSpeedZ += 1180.0f * DeltaTime;
	FVector Loc = GetActorLocation();
	Loc.Z -= FallSpeedZ * DeltaTime;
	AddActorLocalRotation(FRotator(38.0f * DeltaTime, 12.0f * DeltaTime, 22.0f * DeltaTime));

	if (Loc.Z <= TargetFloorZ)
	{
		Loc.Z = TargetFloorZ;
		SetActorLocationAndRotation(Loc, LandedRotation);
		OnImpactFloor();
	}
	else
	{
		SetActorLocation(Loc);
	}
}

void AStructuralDebrisActor::OnImpactFloor()
{
	bHasLanded = true;
	bIsFalling = false;

	if (CollisionBox)
	{
		CollisionBox->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		CollisionBox->SetCollisionResponseToAllChannels(ECR_Block);
		CollisionBox->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	}

	if (GetWorld())
	{
		UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetDoorBreachSound(), GetActorLocation(), 1.45f * UFireAudioHelper::GetEffectiveVolume(), 0.65f);

		// Çökme anında hemen altındaysa oyuncuya darbe uygula
		if (AFirefighterCharacter* FF = Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0)))
		{
			if (FVector::Dist2D(FF->GetActorLocation(), GetActorLocation()) < 135.0f)
			{
				FF->Health = FMath::Max(10.0f, FF->Health - 22.0f);
				const FVector PushOut = (FF->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
				FF->LaunchCharacter((PushOut.IsNearlyZero() ? FVector(1.0f, 0.0f, 0.0f) : PushOut) * 420.0f + FVector(0.0f, 0.0f, 120.0f), true, false);
			}
		}
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(66, 4.5f, FColor::Orange,
			TEXT("💥 [TAVAN KİRİŞİ ÇÖKTÜ!] Yolu açmak için [2] İtfaiye Baltası ile parçalayın!"));
	}
}

bool AStructuralDebrisActor::ApplyAxeHit(const FVector& HitLocation)
{
	CurrentHits++;
	if (GetWorld())
	{
		UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetDoorBreachSound(), HitLocation, 1.15f * UFireAudioHelper::GetEffectiveVolume(), 1.1f);
	}

	if (CurrentHits >= HitsToClear)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(63, 3.5f, FColor::Emerald,
				TEXT("🪓 [ENKAZ TEMİZLENDİ!] Çöken tavan kirişi parçalandı, geçiş açıldı!"));
		}
		Destroy();
		return true;
	}

	// İlk darbede kiriş hafifçe kırılıp küçülür
	if (BeamMesh)
	{
		BeamMesh->SetRelativeScale3D(FVector(1.55f, 0.28f, 0.24f));
	}
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(63, 2.5f, FColor::Yellow,
			FString::Printf(TEXT("🪓 [ENKAZ PARÇALANIYOR] %d / %d darbe — tekrar vurun!"), CurrentHits, HitsToClear));
	}
	return false;
}
