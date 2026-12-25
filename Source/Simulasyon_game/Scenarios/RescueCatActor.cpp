// Copyright Epic Games, Inc. All Rights Reserved.

#include "RescueCatActor.h"
#include "FirefighterCharacter.h"
#include "FireMissionManager.h"
#include "FireAudioHelper.h"
#include "FireHintSubsystem.h"
#include "TelescopicLadderActor.h"
#include "VictimAnimInstance.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/CharacterMovementComponent.h"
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

		// Kediye yalnızca merdivenin tepesinden uzanılır
		for (TActorIterator<ATelescopicLadderActor> LadderIt(GetWorld()); LadderIt; ++LadderIt)
		{
			if (LadderIt->IsClimberAtTop(Player))
			{
				UFireHintSubsystem::Show(this, 161, 0.15f, FColor::Yellow, TEXT("[E] Kediyi al   [S] Aşağı"));
				if (PC->WasInputKeyJustPressed(EKeys::E))
				{
					CatState = ECatRescueState::CarriedByFirefighter;
					Carrier = Player;
					PickTime = 0.0f;
					DropTime = -1.0f;
					LeftArm = 0.0f;
					SetActorLocation(BranchBaseLoc);
					PickedFrom = BranchBaseLoc;
					PickedRotation = GetActorQuat();
					Player->SetPoseOverride(TEXT("Kedi"), true);
				}
			}
			break;
		}
	}
	else if (CatState == ECatRescueState::CarriedByFirefighter && Carrier)
	{
		UpdateCarried(DeltaTime);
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

void ARescueCatActor::UpdateCarried(float DeltaTime)
{
	UVictimAnimInstance* Anim = Carrier->GetPoseAnim();
	USkeletalMeshComponent* Body = Carrier->GetMesh();
	if (!Anim || !Body)
	{
		return;
	}
	const float Step = FMath::Min(DeltaTime, 0.05f);
	const FTransform Frame = Body->GetComponentTransform();
	FCarryPoseInputs& Pose = Anim->Carry;

	// Göğüste: sağ ön kolun üzerinde yan yatar, başı taşıyanın sol omzuna bakar
	const FVector CradleLocal(-6.0f, 30.0f, 111.0f);
	const FQuat CradleTurn = Frame.GetRotation() * FRotator(8.0f, 12.0f, 0.0f).Quaternion();
	const FVector CradleSpot = Frame.TransformPosition(CradleLocal);

	if (PickTime < PickSeconds)
	{
		// 1. Sağ el kediye uzanır, 2. kediyi kavrayıp göğse çeker
		const float Before = PickTime;
		PickTime += Step;
		const float Reach = FMath::SmoothStep(0.0f, 1.0f, PickTime / ReachSeconds);
		const float Pull = FMath::SmoothStep(0.0f, 1.0f, (PickTime - ReachSeconds - 0.15f) / (PickSeconds - ReachSeconds - 0.15f));
		const FVector Spot = FMath::Lerp(PickedFrom, CradleSpot, Pull) + FVector(0.0f, 0.0f, 11.0f * FMath::Sin(Pull * PI));
		SetActorLocationAndRotation(Spot, FQuat::Slerp(PickedRotation, CradleTurn, Pull));
		Pose.ReachAlpha = Reach * (1.0f - Pull);
		Pose.ReachPoint = Frame.InverseTransformPosition(Spot + FVector(0.0f, 0.0f, 9.0f));
		Pose.CradleRight = Pull;
		if (Before < ReachSeconds && PickTime >= ReachSeconds)
		{
			USoundWave* Snd = CatMeowSound ? CatMeowSound.Get() : UFireAudioHelper::GetCatMeowSound();
			UGameplayStatics::PlaySoundAtLocation(this, Snd, GetActorLocation(), 0.55f * UFireAudioHelper::GetEffectiveVolume(), 1.08f);
		}
		return;
	}

	Pose.ReachAlpha = 0.0f;
	const bool bGrounded = !Carrier->bOnLadder;

	if (DropTime < 0.0f)
	{
		// Yerdeyken sol el de kediyi sarar; merdivende sol el rayı tutar
		LeftArm = FMath::FInterpTo(LeftArm, bGrounded ? 1.0f : 0.0f, Step, 5.0f);
		Pose.CradleRight = 1.0f;
		Pose.CradleLeft = LeftArm;
		SetActorLocationAndRotation(CradleSpot, CradleTurn);

		if (bGrounded && FVector::Dist2D(Carrier->GetActorLocation(), OwnerDeliveryLocation) < 200.0f)
		{
			DropTime = 0.0f;
			if (UCharacterMovementComponent* Move = Carrier->GetCharacterMovement())
			{
				Move->StopMovementImmediately();
				Move->DisableMovement();
			}
			DropSpot = Frame.TransformPosition(FVector(0.0f, 62.0f, 1.0f));
		}
		return;
	}

	// Çömelir, kediyi yere bırakır ve doğrulur
	const float Before = DropTime;
	DropTime += Step;
	const float Down = FMath::SmoothStep(0.0f, 0.85f, DropTime);
	const float Up = FMath::SmoothStep(1.25f, DropSeconds, DropTime);
	const float Release = FMath::SmoothStep(1.0f, 1.5f, DropTime);
	Pose.Crouch = Down * (1.0f - Up);
	Pose.CradleRight = 1.0f - Release;
	Pose.CradleLeft = 1.0f - Release;
	if (DropTime < 1.1f)
	{
		SetActorLocationAndRotation(FMath::Lerp(CradleSpot, DropSpot, Down), FQuat::Slerp(CradleTurn, FRotator(0.0f, CradleTurn.Rotator().Yaw, 0.0f).Quaternion(), Down));
	}
	else if (Before < 1.1f)
	{
		USoundWave* Snd = CatMeowSound ? CatMeowSound.Get() : UFireAudioHelper::GetCatMeowSound();
		UGameplayStatics::PlaySoundAtLocation(this, Snd, GetActorLocation(), 0.6f * UFireAudioHelper::GetEffectiveVolume(), 1.0f);
	}
	if (DropTime >= DropSeconds)
	{
		Pose = FCarryPoseInputs();
		Carrier->SetPoseOverride(TEXT("Kedi"), false);
		if (UCharacterMovementComponent* Move = Carrier->GetCharacterMovement())
		{
			Move->SetMovementMode(MOVE_Walking);
		}
		Carrier = nullptr;
		CatState = ECatRescueState::DeliveredToOwner;
		for (TActorIterator<AFireMissionManager> It(GetWorld()); It; ++It)
		{
			It->NotifyCatRescued();
			break;
		}
	}
}
