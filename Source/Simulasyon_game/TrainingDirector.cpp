// Copyright Epic Games, Inc. All Rights Reserved.

#include "TrainingDirector.h"
#include "FireMissionManager.h"
#include "FirefighterCharacter.h"
#include "FireActor.h"
#include "FireExtinguisher.h"
#include "FireTruckVehicle.h"
#include "CivilianVictim.h"
#include "FireStationPole.h"
#include "FireGearLockerActor.h"
#include "ElectricPanelActor.h"
#include "BreachDoorActor.h"
#include "EvacuationZone.h"
#include "Scenarios/TelescopicLadderActor.h"
#include "VictimAnimInstance.h"
#include "FireAudioHelper.h"
#include "Animation/AnimSequence.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundBase.h"

namespace
{
	template <typename T>
	T* FindFirst(UWorld* World)
	{
		for (TActorIterator<T> It(World); It; ++It)
		{
			return *It;
		}
		return nullptr;
	}

	/** Eğitim binasının kuzey duvarında merdivenin kurulacağı yer */
	const FVector LadderFootLocation(-18050.0f, -4420.0f, 0.0f);
	/** Merdivenin yaslanacağı duvar kenarı */
	const FVector LadderContact(-18050.0f, -4551.0f, 352.0f);
}

// ----------------- EĞİTMEN -----------------

ATrainingInstructor::ATrainingInstructor()
{
	PrimaryActorTick.bCanEverTick = true;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));
	Body = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Govde"));
	Body->SetupAttachment(RootComponent);
	Body->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ATrainingInstructor::BeginPlay()
{
	Super::BeginPlay();
	DressUp();
	SetMotion(EMotion::Idle);
}

UVictimAnimInstance* ATrainingInstructor::GetAnim() const
{
	return Body ? Cast<UVictimAnimInstance>(Body->GetAnimInstance()) : nullptr;
}

void ATrainingInstructor::DressUp()
{
	USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/FireSimulation/Karakter/SK_Itfaiyeci.SK_Itfaiyeci"));
	if (!Mesh)
	{
		return;
	}
	Body->SetSkeletalMeshAsset(Mesh);
	Body->SetAnimInstanceClass(UVictimAnimInstance::StaticClass());

	auto SetSlot = [this](FName Slot, const TCHAR* Path)
	{
		const int32 Index = Body->GetMaterialIndex(Slot);
		if (UMaterialInterface* Mat = Index != INDEX_NONE ? LoadObject<UMaterialInterface>(nullptr, Path) : nullptr)
		{
			Body->SetMaterial(Index, Mat);
		}
	};
	SetSlot(TEXT("Jacket1"), TEXT("/Game/FireSimulation/Karakter/MI_Mudahale_Ceket.MI_Mudahale_Ceket"));
	SetSlot(TEXT("Jeans1"), TEXT("/Game/FireSimulation/Karakter/MI_Mudahale_Pantolon.MI_Mudahale_Pantolon"));

	// Eğitmen solunum tüpü taşımaz; kask saçı kapatır
	for (const FName Slot : { FName(TEXT("Backpack1")), FName(TEXT("Hair")) })
	{
		const int32 Index = Body->GetMaterialIndex(Slot);
		for (int32 Lod = 0; Index != INDEX_NONE && Lod < Body->GetNumLODs(); ++Lod)
		{
			Body->ShowMaterialSection(Index, Index, false, Lod);
		}
	}

	UStaticMesh* HelmetMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Fab/Firefighter_Helmet/base.base"));
	const FReferenceSkeleton& RefSkeleton = Mesh->GetRefSkeleton();
	if (HelmetMesh && RefSkeleton.FindBoneIndex(TEXT("head")) != INDEX_NONE)
	{
		FTransform Head = FTransform::Identity;
		for (int32 Index = RefSkeleton.FindBoneIndex(TEXT("head")); Index != INDEX_NONE; Index = RefSkeleton.GetParentIndex(Index))
		{
			Head = Head * RefSkeleton.GetRefBonePose()[Index];
		}
		UStaticMeshComponent* Helmet = NewObject<UStaticMeshComponent>(this, TEXT("Kask"));
		Helmet->SetupAttachment(Body, TEXT("head"));
		Helmet->SetStaticMesh(HelmetMesh);
		Helmet->SetRelativeTransform(FTransform(FQuat::Identity, FVector(0.0f, 1.5f, 167.5f), FVector(0.2f)).GetRelativeTransform(Head));
		Helmet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FireSimulation/Models/Kask/M_ItfaiyeKaski.M_ItfaiyeKaski")))
		{
			Helmet->SetMaterial(0, Mat);
		}
		Helmet->RegisterComponent();
	}
}

void ATrainingInstructor::SetMotion(EMotion NewMotion)
{
	UVictimAnimInstance* Anim = GetAnim();
	if (!Anim || Motion == NewMotion)
	{
		return;
	}
	const TCHAR* Path = TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle");
	if (NewMotion == EMotion::Walk)
	{
		Path = TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Fwd");
	}
	else if (NewMotion == EMotion::Run)
	{
		Path = TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jog/MF_Unarmed_Jog_Fwd.MF_Unarmed_Jog_Fwd");
	}
	Anim->PlayPose(LoadObject<UAnimSequence>(nullptr, Path), 0.0f, true, 1.0f, Motion == EMotion::None ? 0.0f : 0.25f);
	Motion = NewMotion;
}

bool ATrainingInstructor::SnapToGround(FVector& InOut) const
{
	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	if (const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		Params.AddIgnoredActor(Player);
	}
	if (GetWorld()->LineTraceSingleByChannel(Hit, InOut + FVector(0.0f, 0.0f, 110.0f), InOut - FVector(0.0f, 0.0f, 160.0f), ECC_WorldStatic, Params))
	{
		InOut.Z = Hit.ImpactPoint.Z;
		return true;
	}
	return false;
}

void ATrainingInstructor::SetPost(const FVector& Ground, const FVector& PointTarget, bool bHasPointTarget)
{
	FVector NewPost = Ground;
	SnapToGround(NewPost);
	if (bHasPost && FVector::DistSquared2D(NewPost, Post) < 100.0f && FMath::Abs(NewPost.Z - Post.Z) < 50.0f)
	{
		PointAt = PointTarget;
		bHasPoint = bHasPointTarget;
		return;
	}
	Post = NewPost;
	PointAt = PointTarget;
	bHasPoint = bHasPointTarget;
	ArrivedTime = 0.0f;

	// Kat değişince veya çok uzakta kalınca yürümez, orada bekler
	const FVector Here = GetActorLocation();
	if (!bHasPost || FMath::Abs(Here.Z - Post.Z) > 80.0f || FVector::Dist2D(Here, Post) > 3500.0f)
	{
		SetActorLocation(Post);
	}
	bHasPost = true;
}

void ATrainingInstructor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UVictimAnimInstance* Anim = GetAnim();
	if (!bHasPost || !Anim)
	{
		return;
	}

	const FVector Here = GetActorLocation();
	const float Remaining = FVector::Dist2D(Here, Post);
	float WantYaw = GetActorRotation().Yaw;
	float WantPoint = 0.0f;

	if (Remaining > 12.0f)
	{
		const bool bRun = Remaining > 700.0f || (Motion == EMotion::Run && Remaining > 260.0f);
		SetMotion(bRun ? EMotion::Run : EMotion::Walk);
		const float Speed = bRun ? 420.0f : 165.0f;

		// Önü kapalıysa (araç, duvar) en az sapan boş yönü seç
		const FVector Straight = (Post - Here).GetSafeNormal2D();
		FVector Dir = Straight;
		FCollisionQueryParams Params;
		Params.AddIgnoredActor(this);
		const FCollisionShape Shape = FCollisionShape::MakeSphere(32.0f);
		const float Probe = FMath::Min(150.0f, Remaining);
		for (const float Angle : { 0.0f, 35.0f, -35.0f, 70.0f, -70.0f, 105.0f, -105.0f })
		{
			const FVector Try = Straight.RotateAngleAxis(Angle, FVector::UpVector);
			const FVector From = Here + FVector(0.0f, 0.0f, 95.0f);
			FHitResult Hit;
			if (!GetWorld()->SweepSingleByChannel(Hit, From, From + Try * Probe, FQuat::Identity, ECC_WorldStatic, Shape, Params))
			{
				Dir = Try;
				break;
			}
		}

		FVector Next = Here + Dir * FMath::Min(Speed * DeltaTime, Remaining);
		SnapToGround(Next);
		SetActorLocation(Next);
		WantYaw = Dir.Rotation().Yaw;
		ArrivedTime = 0.0f;
	}
	else
	{
		SetMotion(EMotion::Idle);
		ArrivedTime += DeltaTime;

		// Önce hedefi gösterir, sonra oyuncuya döner; birkaç saniyede bir yeniden gösterir
		const float Cycle = FMath::Fmod(ArrivedTime, 11.0f);
		if (bHasPoint && Cycle < 4.0f)
		{
			WantYaw = (PointAt - Here).Rotation().Yaw;
			WantPoint = FMath::Clamp(FMath::Min(Cycle - 0.4f, 4.0f - Cycle) * 2.5f, 0.0f, 1.0f);
		}
		else if (const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0))
		{
			WantYaw = (Player->GetActorLocation() - Here).Rotation().Yaw;
		}
	}

	SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0.0f, WantYaw, 0.0f), DeltaTime, 6.0f));
	Anim->PointAlpha = FMath::FInterpTo(Anim->PointAlpha, WantPoint, DeltaTime, 7.0f);
	Anim->PointLocal = Body->GetComponentTransform().InverseTransformPosition(PointAt);
}

// ----------------- EĞİTİM YÖNETİCİSİ -----------------

ATrainingDirector::ATrainingDirector()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ATrainingDirector::BeginPlay()
{
	Super::BeginPlay();
}

void ATrainingDirector::Initialize(AFireMissionManager* InManager)
{
	Manager = InManager;
	UWorld* World = GetWorld();
	if (!Manager || !World)
	{
		return;
	}

	for (TActorIterator<AFireActor> It(World); It; ++It)
	{
		if (It->ActorHasTag(TEXT("AtesA")))
		{
			FireA = *It;
		}
		else if (It->ActorHasTag(TEXT("AtesB")))
		{
			FireB = *It;
		}
	}
	Truck = FindFirst<AFireTruckVehicle>(World);
	Victim = FindFirst<ACivilianVictim>(World);
	Ladder = FindFirst<ATelescopicLadderActor>(World);
	if (Ladder)
	{
		Ladder->TargetBranchLocation = LadderContact;
		Ladder->LeanDirection = FVector(0.0f, -1.0f, 0.0f);
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Instructor = World->SpawnActor<ATrainingInstructor>(ATrainingInstructor::StaticClass(), GetInstructorPost(), FRotator::ZeroRotator, Params);
	EnterStep(ETrainingStep::WakeUp);
}

AFirefighterCharacter* ATrainingDirector::GetFirefighter() const
{
	return Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));
}

void ATrainingDirector::EnterStep(ETrainingStep NewStep)
{
	Step = NewStep;
	StepTime = 0.0f;
	if (!Manager)
	{
		return;
	}
	if (Step == ETrainingStep::FireFoam)
	{
		Manager->ActiveFireClass = EFireClass::ClassB_Liquid;
	}
	else if (Step == ETrainingStep::TakeHose)
	{
		Manager->ActiveFireClass = EFireClass::ClassA_Solid;
	}
}

bool ATrainingDirector::IsStepDone() const
{
	const AFirefighterCharacter* Player = GetFirefighter();
	const float PlayerZ = Player ? Player->GetActorLocation().Z : 0.0f;
	switch (Step)
	{
	case ETrainingStep::WakeUp:        return Player && !Player->bIsSleepingInBed && !Player->IsActionLocked();
	case ETrainingStep::Move:          return WalkedCm > 160.0f && LookedDeg > 60.0f;
	case ETrainingStep::Dress:         return !Player || Player->bHasEquippedTurnoutGear;
	case ETrainingStep::Pole:          return !Player || PlayerZ < 140.0f;
	case ETrainingStep::EnterTruck:    return Truck && Truck->bIsDriven;
	case ETrainingStep::Drive:         return Truck && FVector::Dist2D(Truck->GetActorLocation(), GetParkLocation()) < 1500.0f && (Player || Truck->GetSpeedKmH() < 6.0f);
	case ETrainingStep::ExitTruck:     return Player != nullptr;
	case ETrainingStep::TakeHose:      return Player && Player->bHasTruckHose;
	case ETrainingStep::FireWater:     return !FireA || FireA->IsExtinguished();
	case ETrainingStep::FireFoam:      return !FireB || FireB->IsExtinguished();
	case ETrainingStep::DropHose:      return Player && !Player->bHasTruckHose;
	case ETrainingStep::Panel:         return !Manager->ElectricPanelActor || Manager->bElectricCut;
	case ETrainingStep::Thermal:       return ThermalTime > 1.2f;
	case ETrainingStep::Door:          return !Manager->EntryBreachDoor || Manager->EntryBreachDoor->bIsBreached;
	case ETrainingStep::TakeVictim:    return !Victim || Victim->bIsRescued || (Player && Player->AssistedVictim);
	case ETrainingStep::DeliverVictim: return !Victim || Victim->bIsRescued;
	case ETrainingStep::TakeLadder:    return !Ladder || Ladder->LadderState != ELadderState::MountedOnTruck;
	case ETrainingStep::PlaceLadder:   return !Ladder || Ladder->LadderState == ELadderState::PlacedReady || Ladder->LadderState == ELadderState::Climbing;
	case ETrainingStep::ClimbLadder:   return !Ladder || (Ladder->LadderState == ELadderState::Climbing && Ladder->ClimbAlpha > 0.75f);
	default:                           return false;
	}
}

void ATrainingDirector::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!Manager || bCompleted || Manager->MissionStatus != EMissionStatus::InProgress)
	{
		return;
	}
	StepTime += DeltaTime;

	AFirefighterCharacter* Player = GetFirefighter();
	if (Player)
	{
		// Eğitimde oyuncu ölmez: hatayı görür ama baştan başlamaz
		Player->Health = FMath::Max(Player->Health, 55.0f);
		Player->OxygenPercent = FMath::Max(Player->OxygenPercent, 55.0f);

		const FRotator View = Player->GetControlRotation();
		if (Step == ETrainingStep::Move && StepTime > 0.2f)
		{
			WalkedCm += FMath::Min(60.0f, static_cast<float>(FVector::Dist2D(Player->GetActorLocation(), LastPlayerLocation)));
			LookedDeg += FMath::Abs(FRotator::NormalizeAxis(View.Yaw - LastView.Yaw)) + FMath::Abs(FRotator::NormalizeAxis(View.Pitch - LastView.Pitch));
		}
		LastPlayerLocation = Player->GetActorLocation();
		LastView = View;
		ThermalTime = (Step == ETrainingStep::Thermal && Player->bIsThermalVisionActive) ? ThermalTime + DeltaTime : 0.0f;
	}

	if (Step == ETrainingStep::Finished)
	{
		FinishDelay += DeltaTime;
		if (FinishDelay > 2.5f)
		{
			bCompleted = true;
			Manager->CompleteTraining();
		}
		return;
	}

	if (StepTime > 0.35f && IsStepDone())
	{
		if (USoundBase* Click = LoadObject<USoundBase>(nullptr, TEXT("/Game/FireSimulation/UI/Menu/Sesler/S_Menu_Tikla.S_Menu_Tikla")))
		{
			UGameplayStatics::PlaySound2D(this, Click, 0.8f * UFireAudioHelper::GetEffectiveVolume());
		}
		EnterStep(static_cast<ETrainingStep>(static_cast<uint8>(Step) + 1));
	}

	if (Instructor)
	{
		FVector Target;
		FString Label;
		FLinearColor Color;
		const bool bHasTarget = GetTarget(Target, Label, Color);
		Instructor->SetPost(GetInstructorPost(), Target, bHasTarget);
	}
}

FVector ATrainingDirector::GetInstructorPost() const
{
	FVector PoleBase(-31660.0f, -6260.0f, 0.0f);
	float UpperZ = 440.0f;
	if (const AFireStationPole* Pole = FindFirst<AFireStationPole>(GetWorld()))
	{
		PoleBase = Pole->GetActorLocation();
		UpperZ = PoleBase.Z + Pole->TopZ;
	}
	const FVector TruckLoc = Truck ? FVector(Truck->GetActorLocation().X, Truck->GetActorLocation().Y, 10.0f) : GetParkLocation();
	const FVector TruckRight = Truck ? Truck->GetActorRightVector().GetSafeNormal2D() : FVector::RightVector;
	const FVector TruckForward = Truck ? Truck->GetActorForwardVector().GetSafeNormal2D() : FVector::ForwardVector;

	switch (Step)
	{
	case ETrainingStep::WakeUp:
	case ETrainingStep::Move:
	case ETrainingStep::Dress:         return FVector(PoleBase.X - 120.0f, PoleBase.Y - 190.0f, UpperZ);
	case ETrainingStep::Pole:          return FVector(PoleBase.X - 190.0f, PoleBase.Y - 60.0f, UpperZ);
	case ETrainingStep::EnterTruck:    return FVector(PoleBase.X + 330.0f, PoleBase.Y - 90.0f, 10.0f);
	case ETrainingStep::Drive:
	case ETrainingStep::ExitTruck:     return GetParkLocation() + FVector(780.0f, -330.0f, 10.0f);
	case ETrainingStep::TakeHose:      return TruckLoc - TruckRight * 330.0f + TruckForward * 180.0f;
	case ETrainingStep::FireWater:     return FVector(-19980.0f, -5480.0f, 10.0f);
	case ETrainingStep::FireFoam:      return FVector(-19980.0f, -4330.0f, 10.0f);
	case ETrainingStep::DropHose:      return FVector(-19650.0f, -4700.0f, 10.0f);
	case ETrainingStep::Panel:         return FVector(-19060.0f, -6330.0f, 10.0f);
	case ETrainingStep::Thermal:
	case ETrainingStep::Door:
	case ETrainingStep::TakeVictim:    return FVector(-18540.0f, -5140.0f, 10.0f);
	case ETrainingStep::DeliverVictim: return FVector(-19650.0f, -3450.0f, 10.0f);
	case ETrainingStep::TakeLadder:    return TruckLoc + TruckForward * 560.0f + TruckRight * 130.0f;
	default:                           return FVector(-18330.0f, -4260.0f, 10.0f);
	}
}

FString ATrainingDirector::GetInstruction() const
{
	const AFirefighterCharacter* Player = GetFirefighter();
	const EExtinguisherAgentType* Agent = (Player && Player->EquippedExtinguisher) ? &Player->EquippedExtinguisher->AgentType : nullptr;
	switch (Step)
	{
	case ETrainingStep::WakeUp:        return TEXT("[T] ile yataktan kalk");
	case ETrainingStep::Move:          return TEXT("[W] [A] [S] [D] ile yürü, fareyle çevrene bak");
	case ETrainingStep::Dress:         return TEXT("Oku izle, dolabın önünde [E] ile giyin");
	case ETrainingStep::Pole:          return TEXT("Direğin yanına git, [F] ile aşağı kay");
	case ETrainingStep::EnterTruck:    return TEXT("İtfaiye aracının yanında [V] ile bin");
	case ETrainingStep::Drive:         return TEXT("[W] gaz, [S] fren, [A] [D] direksiyon: yolu izle, ışığın yanında dur");
	case ETrainingStep::ExitTruck:     return TEXT("[V] ile araçtan in");
	case ETrainingStep::TakeHose:      return TEXT("Aracın yanında [R] ile hortumu çek");
	case ETrainingStep::FireWater:
		if (Agent && *Agent != EExtinguisherAgentType::Water)
		{
			return TEXT("Önce [Q] ile SU seç");
		}
		return TEXT("Yanan odunlara yaklaş, [SOL TIK] basılı tut ve söndür");
	case ETrainingStep::FireFoam:
		if (Agent && *Agent != EExtinguisherAgentType::Foam)
		{
			return TEXT("Önce [Q] ile KÖPÜK seç");
		}
		return TEXT("Yakıt yangınına yaklaş, [SOL TIK] basılı tut ve söndür");
	case ETrainingStep::DropHose:      return TEXT("[R] ile hortumu yere bırak");
	case ETrainingStep::Panel:         return TEXT("Elektrik panosuna git, [E] ile şalteri indir");
	case ETrainingStep::Thermal:       return TEXT("Eğitim binasına bak, [3] ile termal kamerayı aç");
	case ETrainingStep::Door:          return TEXT("Kapıda [E] basılı tut ya da [2] ile baltayı al ve vur");
	case ETrainingStep::TakeVictim:    return TEXT("İçeri gir, kazazedenin yanında [E] ile koluna gir");
	case ETrainingStep::DeliverVictim: return TEXT("Kazazedeyi ambulansın yanındaki yeşil alana götür");
	case ETrainingStep::TakeLadder:    return TEXT("İtfaiye aracının yanında [K] ile merdiveni al");
	case ETrainingStep::PlaceLadder:
		return (Ladder && Ladder->bPlacementStable) ? TEXT("Yer uygun: [K] ile merdiveni kur") : TEXT("Işıklı yere git ve [K] ile merdiveni kur");
	case ETrainingStep::ClimbLadder:
		return (Ladder && Ladder->LadderState == ELadderState::Climbing) ? TEXT("[W] ile yukarı tırman") : TEXT("Merdivenin dibinde [F] ile çıkmaya başla");
	default:                           return TEXT("Eğitim bitti. Artık göreve hazırsın");
	}
}

FString ATrainingDirector::GetExplanation() const
{
	switch (Step)
	{
	case ETrainingStep::WakeUp:        return TEXT("Hoş geldin. Ben eğitmeninim. Her görev böyle, nöbet odasında başlar.");
	case ETrainingStep::Move:          return TEXT("Yerdeki oklar ve ışık sütunu hep sıradaki işi gösterir.");
	case ETrainingStep::Dress:         return TEXT("Kıyafet, tüp, maske ve kask olmadan direğe ve araca izin verilmez.");
	case ETrainingStep::Pole:          return TEXT("Direk merdivenden hızlıdır. Kayarken [S] hızlandırır, [W] yavaşlatır.");
	case ETrainingStep::EnterTruck:    return TEXT("Hortum, köpük ve merdiven bu araçta.");
	case ETrainingStep::Drive:         return TEXT("[H] sireni açar ve kapatır, [C] kamerayı değiştirir.");
	case ETrainingStep::ExitTruck:     return TEXT("Aracı olay yerine yakın bırak: hortum en çok 80 metre uzar.");
	case ETrainingStep::TakeHose:      return TEXT("Aynı tuş hortumu yere bırakır; yanına gelince yeniden alırsın.");
	case ETrainingStep::FireWater:     return TEXT("Odun, kumaş ve çalı suyla söner. Suyu alevin üstüne değil, dibine tut.");
	case ETrainingStep::FireFoam:      return TEXT("Yanan yakıta su sıkma, alevi yayar. Yangının türü maddeyi belirler.");
	case ETrainingStep::DropHose:      return TEXT("Ellerin boşalınca kapı, kazazede ve merdivenle uğraşman kolaylaşır.");
	case ETrainingStep::Panel:         return TEXT("Elektrik kesilmeden binaya su sıkılmaz, içeri girilmez.");
	case ETrainingStep::Thermal:       return TEXT("Termal kamera dumanın arkasındaki insanı ve sıcak noktaları gösterir. [3] ile kapatırsın.");
	case ETrainingStep::Door:          return TEXT("Önce [T] ile kapının ısısını ölç. Kapı çok sıcaksa arkasında alev vardır.");
	case ETrainingStep::TakeVictim:    return TEXT("Kazazede taşırken yavaş yürürsün. Tekrar [E] onu yere bırakır.");
	case ETrainingStep::DeliverVictim: return TEXT("Kazazede sedyeye uzanınca kurtarılmış sayılır.");
	case ETrainingStep::TakeLadder:    return TEXT("Yüksekteki işler için merdiveni sen taşır, sen kurarsın.");
	case ETrainingStep::PlaceLadder:   return TEXT("Merdivenin duracağı yer renkli görünür: sarıysa yaklaş, yeşilse kur.");
	case ETrainingStep::ClimbLadder:   return TEXT("[S] aşağı indirir, [F] yere kadar iner. Bir elin hep merdivende kalır.");
	default:                           return TEXT("Senaryolar açılıyor.");
	}
}

bool ATrainingDirector::GetTarget(FVector& OutLocation, FString& OutLabel, FLinearColor& OutColor) const
{
	const FLinearColor Yellow(1.0f, 0.82f, 0.15f, 1.0f);
	const FLinearColor Red(1.0f, 0.30f, 0.10f, 1.0f);
	const FLinearColor Green(0.18f, 0.96f, 0.45f, 1.0f);
	const FLinearColor Blue(0.18f, 0.80f, 1.0f, 1.0f);
	UWorld* World = GetWorld();

	auto Give = [&](const FVector& Loc, const TCHAR* Label, const FLinearColor& Color)
	{
		OutLocation = Loc;
		OutLabel = Label;
		OutColor = Color;
		return true;
	};

	switch (Step)
	{
	case ETrainingStep::Move:
	case ETrainingStep::Dress:
		if (const AFireGearLockerActor* Locker = FindFirst<AFireGearLockerActor>(World))
		{
			return Give(Locker->GetActorLocation() + FVector(0.0f, 0.0f, 115.0f), TEXT("Kıyafet dolabı"), Yellow);
		}
		return false;
	case ETrainingStep::Pole:
		if (const AFireStationPole* Pole = FindFirst<AFireStationPole>(World))
		{
			return Give(Pole->GetActorLocation() + FVector(0.0f, 0.0f, Pole->TopZ + 45.0f), TEXT("Direk"), Yellow);
		}
		return false;
	case ETrainingStep::EnterTruck:
	case ETrainingStep::TakeHose:
	case ETrainingStep::TakeLadder:
		return Truck && Give(Truck->GetActorLocation() + FVector(0.0f, 0.0f, 210.0f), TEXT("İtfaiye aracı"), Blue);
	case ETrainingStep::Drive:
		return Give(GetParkLocation() + FVector(0.0f, 0.0f, 120.0f), TEXT("Park yeri"), Green);
	case ETrainingStep::FireWater:
		return FireA && Give(FireA->GetActorLocation() + FVector(0.0f, 0.0f, 90.0f), TEXT("Odun yangını"), Red);
	case ETrainingStep::FireFoam:
		return FireB && Give(FireB->GetActorLocation() + FVector(0.0f, 0.0f, 90.0f), TEXT("Yakıt yangını"), Red);
	case ETrainingStep::Panel:
		return Manager->ElectricPanelActor && Give(Manager->ElectricPanelActor->GetActorLocation() + FVector(-40.0f, 0.0f, 45.0f), TEXT("Elektrik panosu"), Yellow);
	case ETrainingStep::Thermal:
	case ETrainingStep::Door:
		return Manager->EntryBreachDoor && Give(Manager->EntryBreachDoor->GetDoorCenterWorldLocation() + FVector(-60.0f, 0.0f, 0.0f), TEXT("Eğitim binası"), Yellow);
	case ETrainingStep::TakeVictim:
		return Victim && Give(Victim->GetActorLocation() + FVector(0.0f, 0.0f, 90.0f), TEXT("Kazazede"), Green);
	case ETrainingStep::DeliverVictim:
		if (const AEvacuationZone* Zone = FindFirst<AEvacuationZone>(World))
		{
			return Give(Zone->GetActorLocation() + FVector(0.0f, 0.0f, 80.0f), TEXT("Ambulans"), Green);
		}
		return false;
	case ETrainingStep::PlaceLadder:
		return Give(LadderFootLocation + FVector(0.0f, 0.0f, 60.0f), TEXT("Merdiven yeri"), Yellow);
	case ETrainingStep::ClimbLadder:
		// Tırmanırken ok görüşü kapatmasın
		return Ladder && Ladder->LadderState != ELadderState::Climbing && Give(Ladder->GetActorLocation() + FVector(0.0f, 0.0f, 90.0f), TEXT("Merdiven"), Yellow);
	default:
		return false;
	}
}
