// Copyright Epic Games, Inc. All Rights Reserved.

#include "NavigationArrow.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"
#include "Kismet/GameplayStatics.h"

ANavigationArrow::ANavigationArrow()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	ArrowMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ArrowMesh"));
	ArrowMesh->SetupAttachment(RootComponent);
	ArrowMesh->SetRelativeScale3D(FVector(0.8f, 0.8f, 0.8f));
	ArrowMesh->SetCollisionProfileName(TEXT("NoCollision"));

	GlowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("GlowLight"));
	GlowLight->SetupAttachment(RootComponent);
	GlowLight->SetRelativeLocation(FVector(0.0f, 0.0f, 40.0f));
	GlowLight->SetLightColor(FLinearColor(0.05f, 0.85f, 1.0f));
	GlowLight->Intensity = 1200.0f;
	GlowLight->AttenuationRadius = 800.0f;
	GlowLight->SetCastShadows(false);
}

void ANavigationArrow::BeginPlay()
{
	Super::BeginPlay();

	// Yol boyunca yön oku gösterilmez
	SetActorHiddenInGame(true);
	SetActorTickEnabled(false);
	InitialLocation = GetActorLocation();
}

void ANavigationArrow::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	FloatTimer += DeltaTime * 3.0f;

	// Yavaşça yukarı aşağı süzülme efekti (daha yüksek ve net görüş hizasında)
	FVector NewLoc = InitialLocation;
	NewLoc.Z += 85.0f + FMath::Sin(FloatTimer) * 25.0f;
	SetActorLocation(NewLoc);

	if (GetWorld())
	{
		// Parlayan 3D Navigasyon Oku
		const FVector Start = GetActorLocation() - (GetActorForwardVector() * 50.0f);
		const FVector End = GetActorLocation() + (GetActorForwardVector() * 150.0f);

		DrawDebugDirectionalArrow(GetWorld(), Start, End, 50.0f, FColor(0, 225, 255), false, 0.05f, 0, 4.5f);

		APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
		const float DistToPlayer = PlayerPawn ? FVector::Dist(PlayerPawn->GetActorLocation(), GetActorLocation()) : 100000.0f;
		if (DistToPlayer < 350.0f)
		{
		}
	}
}
