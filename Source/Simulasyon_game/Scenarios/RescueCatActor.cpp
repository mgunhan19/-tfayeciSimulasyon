// Copyright Epic Games, Inc. All Rights Reserved.

#include "RescueCatActor.h"
#include "FirefighterCharacter.h"
#include "FireMissionManager.h"
#include "FireAudioHelper.h"
#include "FireHintSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "EngineUtils.h"

ARescueCatActor::ARescueCatActor()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeFinder(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> OrangeMat(TEXT("/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow"));

	// 1. Öncelik: İndirilen CC0 3D Kedi Modeli (BeginPlay'de yüklenir; bulunursa yedeği gizler)
	BodyPivot = CreateDefaultSubobject<USceneComponent>(TEXT("BodyPivot"));
	BodyPivot->SetupAttachment(RootComponent);

	RealCatMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("RealCatMesh"));
	RealCatMesh->SetupAttachment(BodyPivot);
	RealCatMesh->SetCollisionProfileName(TEXT("NoCollision"));
	RealCatMesh->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f)); // Model +Y yönüne bakar
	RealCatMesh->SetRelativeScale3D(FVector(0.085f)); // Model 8 m olarak gelmiş: gerçek kedi boyu ~70 cm
	RealCatMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	RealCatMesh->SetBoundsScale(3.0f);

	CatModelMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CatModelMesh"));
	CatModelMesh->SetupAttachment(BodyPivot);
	CatModelMesh->SetCollisionProfileName(TEXT("NoCollision"));
	CatModelMesh->SetBoundsScale(4.0f);

	// 2. Yedek: Eklemli bacaklı, kulaklı, kuyruklu turuncu kedi silüeti
	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(BodyPivot);
	if (SphereFinder.Succeeded()) BodyMesh->SetStaticMesh(SphereFinder.Object);
	if (OrangeMat.Succeeded()) BodyMesh->SetMaterial(0, OrangeMat.Object);
	BodyMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 18.0f));
	BodyMesh->SetRelativeScale3D(FVector(0.56f, 0.30f, 0.28f));
	BodyMesh->SetCollisionProfileName(TEXT("NoCollision"));

	HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
	HeadMesh->SetupAttachment(BodyPivot);
	if (SphereFinder.Succeeded()) HeadMesh->SetStaticMesh(SphereFinder.Object);
	if (OrangeMat.Succeeded()) HeadMesh->SetMaterial(0, OrangeMat.Object);
	HeadMesh->SetRelativeLocation(FVector(28.0f, 0.0f, 28.0f));
	HeadMesh->SetRelativeScale3D(FVector(0.28f, 0.24f, 0.24f));
	HeadMesh->SetCollisionProfileName(TEXT("NoCollision"));

	EarLeftMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EarLeftMesh"));
	EarLeftMesh->SetupAttachment(HeadMesh);
	if (ConeFinder.Succeeded()) EarLeftMesh->SetStaticMesh(ConeFinder.Object);
	if (OrangeMat.Succeeded()) EarLeftMesh->SetMaterial(0, OrangeMat.Object);
	EarLeftMesh->SetRelativeLocation(FVector(4.0f, -26.0f, 44.0f));
	EarLeftMesh->SetRelativeScale3D(FVector(0.26f, 0.22f, 0.42f));
	EarLeftMesh->SetCollisionProfileName(TEXT("NoCollision"));

	EarRightMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EarRightMesh"));
	EarRightMesh->SetupAttachment(HeadMesh);
	if (ConeFinder.Succeeded()) EarRightMesh->SetStaticMesh(ConeFinder.Object);
	if (OrangeMat.Succeeded()) EarRightMesh->SetMaterial(0, OrangeMat.Object);
	EarRightMesh->SetRelativeLocation(FVector(4.0f, 26.0f, 44.0f));
	EarRightMesh->SetRelativeScale3D(FVector(0.26f, 0.22f, 0.42f));
	EarRightMesh->SetCollisionProfileName(TEXT("NoCollision"));

	TailMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TailMesh"));
	TailMesh->SetupAttachment(BodyPivot);
	if (CylFinder.Succeeded()) TailMesh->SetStaticMesh(CylFinder.Object);
	if (OrangeMat.Succeeded()) TailMesh->SetMaterial(0, OrangeMat.Object);
	TailMesh->SetRelativeLocation(FVector(-28.0f, 0.0f, 26.0f));
	TailMesh->SetRelativeRotation(FRotator(-42.0f, 0.0f, 0.0f));
	TailMesh->SetRelativeScale3D(FVector(0.06f, 0.06f, 0.34f));
	TailMesh->SetCollisionProfileName(TEXT("NoCollision"));

	auto MakeCatLeg = [&](const TCHAR* PivotName, const TCHAR* MeshName, const FVector& PivotLoc, TObjectPtr<USceneComponent>& OutPivot, TObjectPtr<UStaticMeshComponent>& OutMesh)
	{
		OutPivot = CreateDefaultSubobject<USceneComponent>(PivotName);
		OutPivot->SetupAttachment(BodyPivot);
		OutPivot->SetRelativeLocation(PivotLoc);

		OutMesh = CreateDefaultSubobject<UStaticMeshComponent>(MeshName);
		OutMesh->SetupAttachment(OutPivot);
		if (CylFinder.Succeeded()) OutMesh->SetStaticMesh(CylFinder.Object);
		if (OrangeMat.Succeeded()) OutMesh->SetMaterial(0, OrangeMat.Object);
		OutMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -9.0f));
		OutMesh->SetRelativeScale3D(FVector(0.06f, 0.06f, 0.18f));
		OutMesh->SetCollisionProfileName(TEXT("NoCollision"));
	};

	MakeCatLeg(TEXT("LegPivotFL"), TEXT("LegMeshFL"), FVector(16.0f, -9.0f, 14.0f), LegPivotFL, LegMeshFL);
	MakeCatLeg(TEXT("LegPivotFR"), TEXT("LegMeshFR"), FVector(16.0f,  9.0f, 14.0f), LegPivotFR, LegMeshFR);
	MakeCatLeg(TEXT("LegPivotBL"), TEXT("LegMeshBL"), FVector(-16.0f, -9.0f, 14.0f), LegPivotBL, LegMeshBL);
	MakeCatLeg(TEXT("LegPivotBR"), TEXT("LegMeshBR"), FVector(-16.0f,  9.0f, 14.0f), LegPivotBR, LegMeshBR);
}

void ARescueCatActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyRealCat();
}

bool ARescueCatActor::ApplyRealCat()
{
	USkeletalMesh* RealCat = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Fab/Cat_long_haired/LH_Cat_animated1.LH_Cat_animated1"));
	if (!RealCat || !RealCatMesh) return false;

	RealCatMesh->SetSkeletalMeshAsset(RealCat);
	CatWalkAnim = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Fab/Cat_long_haired/LH_Cat_animatedWalk.LH_Cat_animatedWalk"));
	if (CatWalkAnim)
	{
		RealCatMesh->PlayAnimation(CatWalkAnim, true);
		RealCatMesh->SetPlayRate(0.0f); // Dalda dururken yürümez
	}

	// Eski parçaların hepsi gizlenir (HeadMesh kulakları da kapsar)
	for (USceneComponent* Part : { static_cast<USceneComponent*>(BodyMesh.Get()), static_cast<USceneComponent*>(HeadMesh.Get()),
		static_cast<USceneComponent*>(TailMesh.Get()), static_cast<USceneComponent*>(CatModelMesh.Get()),
		LegPivotFL.Get(), LegPivotFR.Get(), LegPivotBL.Get(), LegPivotBR.Get() })
	{
		if (Part) Part->SetVisibility(false, true);
	}
	bUsingRealCat = true;
	bUsingStatueMesh = true; // Yordamsal bacak/kuyruk salınımını kapatır
	return true;
}

void ARescueCatActor::BeginPlay()
{
	Super::BeginPlay();

	CatMeowSound = LoadObject<USoundWave>(nullptr, TEXT("/Game/FireSimulation/Audio/Cat_Meow.Cat_Meow"));
	if (ApplyRealCat())
	{
		return;
	}

	// İndirilmiş gerçek 3D CC0 kedi modelini yüklemeyi dene (Poly Haven Interchange yolu)
	UStaticMesh* ImportedCat = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/FireSimulation/ImportedAssets/concrete_cat_statue/concrete_cat_statue_1k/StaticMeshes/concrete_cat_statue_1k.concrete_cat_statue_1k"));
	if (!ImportedCat)
	{
		ImportedCat = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/FireSimulation/ImportedAssets/concrete_cat_statue/concrete_cat_statue.concrete_cat_statue"));
	}

	if (ImportedCat && CatModelMesh)
	{
		CatModelMesh->SetStaticMesh(ImportedCat);
		CatModelMesh->SetRelativeScale3D(FVector(1.85f, 1.85f, 1.85f));
		if (UMaterialInterface* FurMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow")))
		{
			CatModelMesh->SetMaterial(0, FurMat);
		}
		// Yedek parçaları gizle, gerçek 3D kedi görünsün!
		bUsingStatueMesh = true;
		BodyMesh->SetVisibility(false, true);
		HeadMesh->SetVisibility(false, true);
		TailMesh->SetVisibility(false, true);
		if (LegPivotFL) LegPivotFL->SetVisibility(false, true);
		if (LegPivotFR) LegPivotFR->SetVisibility(false, true);
		if (LegPivotBL) LegPivotBL->SetVisibility(false, true);
		if (LegPivotBR) LegPivotBR->SetVisibility(false, true);
	}

	CatMeowSound = LoadObject<USoundWave>(nullptr, TEXT("/Game/FireSimulation/Audio/Cat_Meow.Cat_Meow"));
}

void ARescueCatActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bBaseSaved)
	{
		BranchBaseLoc = GetActorLocation();
		bBaseSaved = true;
	}

	if (CatState == ECatRescueState::DeliveredToOwner)
	{
		// Teslim edildikten sonra sahibinin etrafında neşeli yürüyüş / koşuşturma animasyonu!
		DeliveryOrbitAngle += DeltaTime * 1.15f;
		const float OrbitRadius = 85.0f;
		const FVector TargetPos = OwnerDeliveryLocation + FVector(FMath::Cos(DeliveryOrbitAngle) * OrbitRadius, FMath::Sin(DeliveryOrbitAngle) * OrbitRadius, 6.0f);
		const FVector MoveDir = (TargetPos - GetActorLocation()).GetSafeNormal2D();
		SetActorLocation(FMath::VInterpTo(GetActorLocation(), TargetPos, DeltaTime, 4.5f));
		if (!MoveDir.IsNearlyZero())
		{
			SetActorRotation(FMath::RInterpTo(GetActorRotation(), MoveDir.Rotation(), DeltaTime, 8.0f));
		}
		UpdateCatAnimation(DeltaTime, 120.0f);
		return;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	AFirefighterCharacter* Player = Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));
	if (!PC || !Player) return;

	if (CatState == ECatRescueState::ScaredOnBranch || CatState == ECatRescueState::CalmedReady)
	{
		ShiverPhase += DeltaTime * 14.0f;
		if (CatState == ECatRescueState::ScaredOnBranch)
		{
			SetActorLocation(BranchBaseLoc + FVector(FMath::Sin(ShiverPhase) * 2.2f, 0.0f, 0.0f));
			MeowTimer -= DeltaTime;
			if (MeowTimer <= 0.0f)
			{
				MeowTimer = FMath::FRandRange(3.2f, 5.5f);
				USoundWave* Snd = CatMeowSound ? CatMeowSound.Get() : UFireAudioHelper::GetCatMeowSound();
				const float Pitch = FMath::FRandRange(0.95f, 1.12f);
				UGameplayStatics::PlaySoundAtLocation(this, Snd, GetActorLocation(), 0.75f * UFireAudioHelper::GetEffectiveVolume(), Pitch);
			}
		}

		const float Dist = FVector::Dist(Player->GetActorLocation(), GetActorLocation());
		if (Dist < 320.0f)
		{
			if (GEngine)
			{
				UFireHintSubsystem::Show(this, 162, 0.15f, FColor::Yellow, TEXT("🐱 [KORKMUŞ KEDİ] [E] Sakinleştir ve Kucağına Al!"));
			}
			if (PC->WasInputKeyJustPressed(EKeys::E))
			{
				CatState = ECatRescueState::CarriedByFirefighter;
				Carrier = Player;
			}
		}
	}
	else if (CatState == ECatRescueState::CarriedByFirefighter && Carrier)
	{
		const FVector HoldLoc = Carrier->GetActorLocation() + Carrier->GetActorForwardVector() * 52.0f + FVector(0.0f, 0.0f, 20.0f);
		SetActorLocationAndRotation(HoldLoc, Carrier->GetActorRotation());

		const float DistOwner = FVector::Dist2D(Carrier->GetActorLocation(), OwnerDeliveryLocation);
		if (DistOwner < 260.0f)
		{
			CatState = ECatRescueState::DeliveredToOwner;
			SetActorLocation(OwnerDeliveryLocation + FVector(0.0f, 0.0f, 30.0f));
			for (TActorIterator<AFireMissionManager> It(GetWorld()); It; ++It)
			{
				It->NotifyCatRescued();
				break;
			}
		}
	}

	UpdateCatAnimation(DeltaTime, 0.0f);
}

void ARescueCatActor::UpdateCatAnimation(float DeltaTime, float MoveSpeed)
{
	const bool bWalking = (MoveSpeed > 10.0f);
	WalkAnimPhase += DeltaTime * (bWalking ? 11.0f : 3.0f);

	if (bUsingRealCat && RealCatMesh)
	{
		RealCatMesh->SetPlayRate(bWalking ? 1.0f : 0.0f);
		return;
	}

	if (BodyPivot)
	{
		if (bWalking)
		{
			const float Bounce = FMath::Abs(FMath::Sin(WalkAnimPhase)) * 5.5f;
			const float Pitch = FMath::Cos(WalkAnimPhase) * 6.5f;
			const float Roll = FMath::Sin(WalkAnimPhase) * 4.5f;
			BodyPivot->SetRelativeLocation(FVector(0.0f, 0.0f, Bounce));
			BodyPivot->SetRelativeRotation(FRotator(Pitch, 0.0f, Roll));
		}
		else
		{
			const float Breath = FMath::Sin(WalkAnimPhase) * 1.0f;
			BodyPivot->SetRelativeLocation(FVector(0.0f, 0.0f, Breath));
			BodyPivot->SetRelativeRotation(FMath::RInterpTo(BodyPivot->GetRelativeRotation(), FRotator::ZeroRotator, DeltaTime, 6.0f));
		}
	}

	if (!bUsingStatueMesh)
	{
		const float Swing = bWalking ? (FMath::Sin(WalkAnimPhase) * 38.0f) : 0.0f;
		if (LegPivotFL) LegPivotFL->SetRelativeRotation(FRotator(Swing, 0.0f, 0.0f));
		if (LegPivotBR) LegPivotBR->SetRelativeRotation(FRotator(Swing, 0.0f, 0.0f));
		if (LegPivotFR) LegPivotFR->SetRelativeRotation(FRotator(-Swing, 0.0f, 0.0f));
		if (LegPivotBL) LegPivotBL->SetRelativeRotation(FRotator(-Swing, 0.0f, 0.0f));

		if (TailMesh)
		{
			TailMesh->SetRelativeRotation(FRotator(-42.0f + FMath::Sin(WalkAnimPhase) * 10.0f, FMath::Sin(WalkAnimPhase * 1.4f) * 24.0f, 0.0f));
		}
		if (HeadMesh)
		{
			HeadMesh->SetRelativeRotation(FRotator(0.0f, FMath::Sin(WalkAnimPhase * 0.5f) * 14.0f, 0.0f));
		}
	}
}
