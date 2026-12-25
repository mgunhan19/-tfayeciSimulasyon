// Copyright Epic Games, Inc. All Rights Reserved.

#include "TelescopicLadderActor.h"
#include "FirefighterCharacter.h"
#include "FireMissionManager.h"
#include "TrainingDirector.h"
#include "FireTruckVehicle.h"
#include "RescueCatActor.h"
#include "FireAudioHelper.h"
#include "FireHintSubsystem.h"
#include "VictimAnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace LadderRules
{
	constexpr float SectionLength = 400.0f;
	constexpr float LeanDegrees = 70.0f;
	constexpr float Rung = FCarryPoseInputs::RungStep;
	constexpr float ReachToFoot = 330.0f;
	constexpr float RaiseSeconds = 1.1f;
	constexpr float ExtendSeconds = 1.0f;
	constexpr float MountSeconds = 0.6f;
	constexpr float DismountSeconds = 0.55f;
	constexpr float ClimbSpeed = 78.0f;
	const FName PoseReason(TEXT("Merdiven"));
}

ATelescopicLadderActor::ATelescopicLadderActor()
{
	PrimaryActorTick.bCanEverTick = true;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	LadderPivot = CreateDefaultSubobject<USceneComponent>(TEXT("LadderPivot"));
	LadderPivot->SetupAttachment(RootComponent);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> BaseFinder(TEXT("/Game/FireSimulation/Models/Merdiven/SM_Merdiven_Alt.SM_Merdiven_Alt"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> FlyFinder(TEXT("/Game/FireSimulation/Models/Merdiven/SM_Merdiven_Ust.SM_Merdiven_Ust"));

	BaseSection = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AltKademe"));
	BaseSection->SetupAttachment(LadderPivot);
	BaseSection->SetStaticMesh(BaseFinder.Object);
	BaseSection->SetCollisionProfileName(TEXT("NoCollision"));

	FlySection = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("UstKademe"));
	FlySection->SetupAttachment(LadderPivot);
	FlySection->SetStaticMesh(FlyFinder.Object);
	FlySection->SetCollisionProfileName(TEXT("NoCollision"));
	FlySection->SetRelativeLocation(FVector(0.0f, 0.0f, FCarryPoseInputs::FlyOffset));
}

void ATelescopicLadderActor::BeginPlay()
{
	Super::BeginPlay();

	// Kurulacak yeri gösteren yarı saydam önizleme
	UMaterialInterface* GhostParent = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FireSimulation/Models/Merdiven/M_MerdivenOnizleme.M_MerdivenOnizleme"));
	GhostMaterial = GhostParent ? UMaterialInstanceDynamic::Create(GhostParent, this) : nullptr;
	auto MakeGhost = [this](const TCHAR* Name, UStaticMesh* Mesh)
	{
		UStaticMeshComponent* Ghost = NewObject<UStaticMeshComponent>(this, Name);
		Ghost->SetupAttachment(RootComponent);
		Ghost->SetUsingAbsoluteLocation(true);
		Ghost->SetUsingAbsoluteRotation(true);
		Ghost->SetStaticMesh(Mesh);
		Ghost->SetCollisionProfileName(TEXT("NoCollision"));
		Ghost->SetCastShadow(false);
		for (int32 i = 0; GhostMaterial && i < Ghost->GetNumMaterials(); ++i)
		{
			Ghost->SetMaterial(i, GhostMaterial);
		}
		Ghost->SetVisibility(false);
		Ghost->RegisterComponent();
		return Ghost;
	};
	GhostBase = MakeGhost(TEXT("OnizlemeAlt"), BaseSection->GetStaticMesh());
	GhostFly = MakeGhost(TEXT("OnizlemeUst"), FlySection->GetStaticMesh());
}

void ATelescopicLadderActor::SetPose(const FVector& Base, const FRotator& Rotation, float Extension)
{
	ExtensionCm = Extension;
	SetActorLocationAndRotation(Base, FRotator(0.0f, Rotation.Yaw, 0.0f));
	LadderPivot->SetWorldRotation(Rotation);
	FlySection->SetRelativeLocation(FVector(Extension, 0.0f, FCarryPoseInputs::FlyOffset));
}

bool ATelescopicLadderActor::PlanPlacement(const AFirefighterCharacter* Player)
{
	const float FeetZ = Player->GetActorLocation().Z - Player->GetSimpleCollisionHalfHeight();
	FVector Contact = TargetBranchLocation;
	FVector Dir = LeanDirection;

	for (TActorIterator<ARescueCatActor> CatIt(GetWorld()); CatIt; ++CatIt)
	{
		if (CatIt->CatState == ECatRescueState::ScaredOnBranch || CatIt->CatState == ECatRescueState::CalmedReady)
		{
			// Dala dik yönden yaslanır: haritada yön verilmişse o yönden, yoksa oyuncunun bulunduğu taraftan
			const FVector Cat = CatIt->GetActorLocation();
			const FVector Right = FRotator(0.0f, CatIt->GetActorRotation().Yaw, 0.0f).RotateVector(FVector::RightVector);
			const float Side = FVector::DotProduct(Dir.IsNearlyZero() ? Player->GetActorLocation() - Cat : -Dir, Right) >= 0.0f ? 1.0f : -1.0f;
			Dir = -Right * Side;
			Contact = Cat + Right * (Side * 21.0f) - FVector(0.0f, 0.0f, 6.0f);
		}
		break;
	}
	Dir = Dir.GetSafeNormal2D();
	if (Dir.IsNearlyZero())
	{
		Dir = (Contact - Player->GetActorLocation()).GetSafeNormal2D();
	}

	const float Rad = FMath::DegreesToRadians(LadderRules::LeanDegrees);
	const float Run = 1.0f / FMath::Tan(Rad);
	float GroundZ = FeetZ;
	FVector Foot = Contact - Dir * ((Contact.Z - GroundZ) * Run);
	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	Params.AddIgnoredActor(Player);
	Params.bTraceComplex = true; // Ağacın kaba çarpışma gövdesi zemin sanılmasın
	if (GetWorld()->LineTraceSingleByChannel(Hit, FVector(Foot.X, Foot.Y, FeetZ + 40.0f), FVector(Foot.X, Foot.Y, FeetZ - 150.0f), ECC_WorldStatic, Params)
		&& !Hit.bStartPenetrating && Hit.ImpactNormal.Z > 0.7f)
	{
		GroundZ = Hit.ImpactPoint.Z;
		Foot = Contact - Dir * ((Contact.Z - GroundZ) * Run);
	}
	Foot.Z = GroundZ + 1.0f;

	const float Height = Contact.Z - GroundZ;
	const float ToContact = Height / FMath::Sin(Rad);
	PlannedFoot = Foot;
	PlannedYaw = Dir.Rotation().Yaw;
	PlannedExtension = FMath::Clamp(FMath::CeilToFloat((ToContact + 35.0f - LadderRules::SectionLength) / LadderRules::Rung) * LadderRules::Rung, 0.0f, 330.0f);
	PlannedClimb = FMath::Max(60.0f, FMath::FloorToFloat((ToContact - 110.0f) / LadderRules::Rung) * LadderRules::Rung);
	bPlacementStable = Height > 150.0f && Height < 640.0f && FVector::Dist2D(Player->GetActorLocation(), Foot) < LadderRules::ReachToFoot;
	return FVector::Dist2D(Player->GetActorLocation(), Foot) < 1200.0f;
}

void ATelescopicLadderActor::ShowGhost(bool bShow)
{
	if (!GhostBase || !GhostFly)
	{
		return;
	}
	GhostBase->SetVisibility(bShow);
	GhostFly->SetVisibility(bShow);
	if (bShow)
	{
		const FRotator Rotation(LadderRules::LeanDegrees, PlannedYaw, 0.0f);
		const FTransform Frame(Rotation, PlannedFoot);
		GhostBase->SetWorldLocationAndRotation(PlannedFoot, Rotation);
		GhostFly->SetWorldLocationAndRotation(Frame.TransformPosition(FVector(PlannedExtension, 0.0f, FCarryPoseInputs::FlyOffset)), Rotation);
		if (GhostMaterial)
		{
			GhostMaterial->SetVectorParameterValue(TEXT("Renk"), bPlacementStable ? FLinearColor(0.08f, 0.9f, 0.25f) : FLinearColor(1.0f, 0.55f, 0.06f));
		}
	}
}

void ATelescopicLadderActor::TakeLadder(AFirefighterCharacter* Player)
{
	ActivePlayer = Player;
	LadderState = ELadderState::CarriedByPlayer;
	RaiseTime = -1.0f;
	if (Player->ActiveTool == EFirefighterTool::FireAxe)
	{
		Player->SelectTool(EFirefighterTool::Extinguisher);
	}
	Player->SetPoseOverride(LadderRules::PoseReason, true);
	UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetStructureCreakSound(), GetActorLocation(), 0.6f * UFireAudioHelper::GetEffectiveVolume());
}

void ATelescopicLadderActor::UpdateCarry()
{
	// Merdiven sağ omuzda yan durur: üst ray omuza oturur, kol basamakların arasından geçer
	const FRotator Yaw(0.0f, ActivePlayer->GetActorRotation().Yaw, 0.0f);
	const FVector Middle = ActivePlayer->GetActorLocation() + Yaw.RotateVector(FVector(8.0f, 27.0f, 28.0f));
	const FRotator Rotation(4.0f, Yaw.Yaw, 90.0f);
	SetPose(Middle - Rotation.Vector() * (LadderRules::SectionLength * 0.5f), Rotation, 0.0f);
	if (UVictimAnimInstance* Anim = ActivePlayer->GetPoseAnim())
	{
		Anim->Carry.Shoulder = FMath::FInterpTo(Anim->Carry.Shoulder, 1.0f, GetWorld()->GetDeltaSeconds(), 8.0f);
	}
}

void ATelescopicLadderActor::UpdateRaise(float DeltaTime)
{
	const float Before = RaiseTime;
	RaiseTime += FMath::Min(DeltaTime, 0.05f);
	const float Raise = FMath::InterpEaseInOut(0.0f, 1.0f, FMath::Clamp(RaiseTime / LadderRules::RaiseSeconds, 0.0f, 1.0f), 2.0f);
	const float Extend = FMath::SmoothStep(0.0f, 1.0f, (RaiseTime - LadderRules::RaiseSeconds) / LadderRules::ExtendSeconds);
	// Önce biraz dik kaldırılır, uzadıktan sonra dala veya duvara bırakılır
	const float Settle = FMath::SmoothStep(0.0f, 1.0f, (RaiseTime - LadderRules::RaiseSeconds - LadderRules::ExtendSeconds) / 0.4f);
	SetPose(PlannedFoot, FRotator(FMath::Lerp(4.0f, 77.0f, Raise) - 7.0f * Settle, PlannedYaw, 0.0f), PlannedExtension * Extend);

	const float Total = LadderRules::RaiseSeconds + LadderRules::ExtendSeconds + 0.4f;
	if ((Before < LadderRules::RaiseSeconds && RaiseTime >= LadderRules::RaiseSeconds) || (Before < Total && RaiseTime >= Total))
	{
		UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetStructureCreakSound(), PlannedFoot, 0.7f * UFireAudioHelper::GetEffectiveVolume());
	}
	if (RaiseTime >= Total)
	{
		RaiseTime = -1.0f;
		ClimbMax = PlannedClimb;
	}
}

bool ATelescopicLadderActor::IsClimberAtTop(const AFirefighterCharacter* Player) const
{
	return IsClimber(Player) && ClimbPhase == EClimbPhase::Climb && ClimbS >= ClimbMax - 12.0f;
}

void ATelescopicLadderActor::PlaceClimber(float S, FVector& OutLocation, FRotator& OutRotation) const
{
	const FVector Forward = FRotator(0.0f, GetActorRotation().Yaw, 0.0f).Vector();
	const FVector Feet = LadderPivot->GetComponentLocation() + LadderPivot->GetForwardVector() * S - Forward * 5.0f;
	OutLocation = Feet - FVector(0.0f, 0.0f, ActivePlayer->GetMesh()->GetRelativeLocation().Z);
	OutRotation = FRotator(0.0f, GetActorRotation().Yaw, 0.0f);
}

void ATelescopicLadderActor::FeedClimbPose(float Alpha)
{
	UVictimAnimInstance* Anim = ActivePlayer->GetPoseAnim();
	if (!Anim)
	{
		return;
	}
	const FTransform Body = ActivePlayer->GetMesh()->GetComponentTransform();
	FCarryPoseInputs& Pose = Anim->Carry;
	Pose.LadderAlpha = Alpha;
	Pose.LadderBase = Body.InverseTransformPosition(LadderPivot->GetComponentLocation());
	Pose.LadderDir = Body.InverseTransformVectorNoScale(LadderPivot->GetForwardVector());
	Pose.LadderNormal = Body.InverseTransformVectorNoScale(LadderPivot->GetUpVector());
	Pose.LadderS = ClimbS;
	Pose.FlyStart = ExtensionCm;
	Pose.TopRung = ExtensionCm + LadderRules::SectionLength - 10.0f;
}

void ATelescopicLadderActor::StartClimbing(AFirefighterCharacter* Player)
{
	ActivePlayer = Player;
	LadderState = ELadderState::Climbing;
	ClimbPhase = EClimbPhase::Mount;
	PhaseTime = 0.0f;
	ClimbS = 0.0f;
	ClimbAlpha = 0.0f;
	LastStep = 0;
	bDescend = false;
	PhaseStart = Player->GetActorLocation();
	PhaseStartRotation = Player->GetActorRotation();
	Player->bOnLadder = true;

	// Kamera açık taraftan bakar: kedi varsa ağacın gövdesinden uzak yandan
	ViewSide = 1.0f;
	for (TActorIterator<ARescueCatActor> CatIt(GetWorld()); CatIt; ++CatIt)
	{
		const FVector Right = FRotator(0.0f, GetActorRotation().Yaw, 0.0f).RotateVector(FVector::RightVector);
		ViewSide = FVector::DotProduct(CatIt->GetActorForwardVector(), Right) > 0.0f ? -1.0f : 1.0f;
		break;
	}
	if (USpringArmComponent* Boom = Player->GetCameraBoom())
	{
		Boom->bDoCollisionTest = false; // Dallar kamerayı gövdenin içine itmesin
	}
	if (Player->ActiveTool == EFirefighterTool::FireAxe)
	{
		Player->SelectTool(EFirefighterTool::Extinguisher);
	}
	Player->SetPoseOverride(LadderRules::PoseReason, true);
	if (UCharacterMovementComponent* Move = Player->GetCharacterMovement())
	{
		Move->DisableMovement();
		Move->Velocity = FVector::ZeroVector;
	}
	Player->SetActorEnableCollision(false);
}

void ATelescopicLadderActor::UpdateClimbing(float DeltaTime, float Input)
{
	const float Step = FMath::Min(DeltaTime, 0.05f);
	PhaseTime += Step;
	FVector Location;
	FRotator Rotation;

	if (ClimbPhase == EClimbPhase::Mount)
	{
		const float Alpha = FMath::SmoothStep(0.0f, 1.0f, PhaseTime / LadderRules::MountSeconds);
		PlaceClimber(0.0f, Location, Rotation);
		ActivePlayer->SetActorLocationAndRotation(FMath::Lerp(PhaseStart, Location, Alpha),
			FQuat::Slerp(PhaseStartRotation.Quaternion(), Rotation.Quaternion(), Alpha), false, nullptr, ETeleportType::TeleportPhysics);
		if (AController* Controller = ActivePlayer->GetController())
		{
			// Kamera omuz arkasından merdiveni ve tepeyi görür
			const FRotator View(-4.0f, GetActorRotation().Yaw + ViewSide * 42.0f, 0.0f);
			Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(), View, Step, 7.0f));
		}
		FeedClimbPose(Alpha);
		if (PhaseTime >= LadderRules::MountSeconds)
		{
			ClimbPhase = EClimbPhase::Climb;
		}
		return;
	}

	if (ClimbPhase == EClimbPhase::Climb)
	{
		if (bDescend)
		{
			Input = -1.6f;
		}
		const float Before = ClimbS;
		if (Input != 0.0f)
		{
			ClimbS = FMath::Clamp(ClimbS + Input * LadderRules::ClimbSpeed * Step, 0.0f, ClimbMax);
		}
		else
		{
			// Durunca el ve ayak havada kalmaz: en yakın basamağa basar
			ClimbS = FMath::FInterpConstantTo(ClimbS, FMath::RoundToFloat(ClimbS / LadderRules::Rung) * LadderRules::Rung, Step, 45.0f);
		}
		ClimbAlpha = ClimbS / FMath::Max(1.0f, ClimbMax);

		const int32 NowStep = FMath::FloorToInt32(ClimbS / LadderRules::Rung + 0.5f);
		if (NowStep != LastStep)
		{
			LastStep = NowStep;
			if (USoundBase* Tap = UFireAudioHelper::GetLadderStepSound())
			{
				UGameplayStatics::PlaySoundAtLocation(this, Tap, ActivePlayer->GetActorLocation() - FVector(0.0f, 0.0f, 80.0f),
					0.55f * UFireAudioHelper::GetEffectiveVolume(), FMath::FRandRange(0.93f, 1.08f));
			}
		}

		PlaceClimber(ClimbS, Location, Rotation);
		ActivePlayer->SetActorLocationAndRotation(Location, Rotation, false, nullptr, ETeleportType::TeleportPhysics);
		FeedClimbPose(1.0f);

		if (ClimbS <= 0.0f && Before <= 0.5f && Input < 0.0f)
		{
			ClimbPhase = EClimbPhase::Dismount;
			PhaseTime = 0.0f;
			PhaseStart = Location;
		}
		return;
	}

	// Yere bas, bir adım geri çekil
	const float Alpha = FMath::SmoothStep(0.0f, 1.0f, PhaseTime / LadderRules::DismountSeconds);
	const FVector Back = PhaseStart - GetActorForwardVector() * 62.0f + FVector(0.0f, 0.0f, 1.0f);
	ActivePlayer->SetActorLocation(FMath::Lerp(PhaseStart, Back, Alpha), false, nullptr, ETeleportType::TeleportPhysics);
	FeedClimbPose(1.0f - Alpha);
	if (PhaseTime >= LadderRules::DismountSeconds)
	{
		FinishClimbing();
	}
}

void ATelescopicLadderActor::FinishClimbing()
{
	FeedClimbPose(0.0f);
	ActivePlayer->bOnLadder = false;
	if (USpringArmComponent* Boom = ActivePlayer->GetCameraBoom())
	{
		Boom->bDoCollisionTest = true;
	}
	ActivePlayer->SetActorEnableCollision(true);
	if (UCharacterMovementComponent* Move = ActivePlayer->GetCharacterMovement())
	{
		Move->SetMovementMode(MOVE_Walking);
	}
	ActivePlayer->SetPoseOverride(LadderRules::PoseReason, false);
	LadderState = ELadderState::PlacedReady;
	ClimbAlpha = 0.0f;
	ActivePlayer = nullptr;
}

void ATelescopicLadderActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* World = GetWorld();
	if (!World) return;

	AFireTruckVehicle* Truck = nullptr;
	for (TActorIterator<AFireTruckVehicle> It(World); It; ++It)
	{
		Truck = *It;
		break;
	}

	if (LadderState == ELadderState::MountedOnTruck && Truck)
	{
		// Tavanın ortasında, arkadan öne uzanır
		const FTransform Frame = Truck->GetActorTransform();
		SetPose(Frame.TransformPositionNoScale(FVector(-380.0f, 0.0f, 205.0f)), Truck->GetActorRotation(), 0.0f);
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);
	AFirefighterCharacter* Player = Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
	if (!PC || !Player)
	{
		ShowGhost(false);
		return;
	}

	switch (LadderState)
	{
	case ELadderState::MountedOnTruck:
	{
		if (!Truck || Truck->bIsDriven) return;
		// Merdiven istasyonda indirilmez, yalnızca olay yerinde
		if (!AFireMissionManager::HasPlayerReachedScene(World)) return;
		// Eğitimde merdiven kendi sırası gelince alınır
		for (TActorIterator<ATrainingDirector> It(World); It; ++It)
		{
			if (!It->IsLadderUnlocked()) return;
		}
		if (Player->AssistedVictim || Player->bHasTruckHose || Player->GetPoseAnim() || Player->IsActionLocked()) return;

		// Araç uzundur: mesafe gövdenin kenarına göre ölçülür
		const FVector Local = Truck->GetActorTransform().InverseTransformPositionNoScale(Player->GetActorLocation());
		if (FMath::Abs(Local.X) < 760.0 && FMath::Abs(Local.Y) < 430.0)
		{
			UFireHintSubsystem::Show(this, 161, 0.15f, FColor::Yellow, TEXT("[K] Merdiveni araçtan indir"));
			if (PC->WasInputKeyJustPressed(EKeys::K))
			{
				TakeLadder(Player);
			}
		}
		return;
	}

	case ELadderState::CarriedByPlayer:
	{
		if (!ActivePlayer) return;
		UpdateCarry();
		const bool bNear = PlanPlacement(ActivePlayer);
		ShowGhost(bNear);
		if (bNear)
		{
			UFireHintSubsystem::Show(this, 161, 0.15f, bPlacementStable ? FColor::Emerald : FColor::Yellow,
				bPlacementStable ? TEXT("[K] Merdiveni kur") : TEXT("Merdivenin kurulacağı yere yaklaş"));
		}
		if (bPlacementStable && PC->WasInputKeyJustPressed(EKeys::K))
		{
			ShowGhost(false);
			if (UVictimAnimInstance* Anim = ActivePlayer->GetPoseAnim())
			{
				Anim->Carry.Shoulder = 0.0f;
			}
			ActivePlayer->SetPoseOverride(LadderRules::PoseReason, false);
			ActivePlayer = nullptr;
			LadderState = ELadderState::PlacedReady;
			RaiseTime = 0.0f;
		}
		return;
	}

	case ELadderState::PlacedReady:
	{
		if (RaiseTime >= 0.0f)
		{
			UpdateRaise(DeltaTime);
			return;
		}
		// Eli doluyken (kazazede, hortum, kedi) merdivenle uğraşılmaz
		if (Player->AssistedVictim || Player->bHasTruckHose || Player->GetPoseAnim() || Player->IsActionLocked()) return;
		if (FVector::Dist2D(Player->GetActorLocation(), GetActorLocation()) < 260.0f)
		{
			UFireHintSubsystem::Show(this, 161, 0.15f, FColor::Emerald, TEXT("[F] Merdivene çık   [K] Merdiveni geri al"));
			if (PC->WasInputKeyJustPressed(EKeys::F))
			{
				StartClimbing(Player);
			}
			else if (PC->WasInputKeyJustPressed(EKeys::K))
			{
				TakeLadder(Player);
			}
		}
		return;
	}

	case ELadderState::Climbing:
	{
		if (!ActivePlayer) return;
		float Input = 0.0f;
		if (PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::Up)) Input += 1.0f;
		if (PC->IsInputKeyDown(EKeys::S) || PC->IsInputKeyDown(EKeys::Down)) Input -= 1.0f;

		// Kediyi alırken basamakta durur
		bool bBusy = false;
		for (TActorIterator<ARescueCatActor> CatIt(World); CatIt; ++CatIt)
		{
			bBusy = CatIt->IsBeingPicked();
			break;
		}
		if (bBusy)
		{
			Input = 0.0f;
			bDescend = false;
			// Kamera yana geçer: uzanan kol ve kedi görünür
			const FRotator View(-7.0f, GetActorRotation().Yaw + ViewSide * 84.0f, 0.0f);
			PC->SetControlRotation(FMath::RInterpTo(PC->GetControlRotation(), View, FMath::Min(DeltaTime, 0.05f), 5.0f));
		}
		else if (ClimbPhase == EClimbPhase::Climb)
		{
			if (PC->WasInputKeyJustPressed(EKeys::F))
			{
				bDescend = !bDescend;
			}
			if (Input > 0.0f)
			{
				bDescend = false;
			}
			if (!IsClimberAtTop(ActivePlayer) || Player->GetPoseAnim() == nullptr || Player->GetPoseAnim()->Carry.CradleRight > 0.5f)
			{
				UFireHintSubsystem::Show(this, 161, 0.15f, FColor::Cyan, TEXT("[W] Yukarı   [S] Aşağı   [F] Aşağı kadar in"));
			}
		}
		UpdateClimbing(DeltaTime, Input);
		return;
	}
	}
}
