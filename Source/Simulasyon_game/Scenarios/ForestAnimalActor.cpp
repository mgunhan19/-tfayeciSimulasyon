// Copyright Epic Games, Inc. All Rights Reserved.

#include "ForestAnimalActor.h"
#include "FireHintSubsystem.h"
#include "WildfireWindController.h"
#include "FireActor.h"
#include "FireMissionManager.h"
#include "FireAudioHelper.h"
#include "EvacuationZone.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "Components/PointLightComponent.h"
#include "Components/AudioComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "DrawDebugHelpers.h"

AForestAnimalActor::AForestAnimalActor()
{
	PrimaryActorTick.bCanEverTick = true;

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	RootComponent = CollisionSphere;
	CollisionSphere->SetSphereRadius(55.0f);
	CollisionSphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	RealMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("RealMesh"));
	RealMesh->SetupAttachment(RootComponent);
	RealMesh->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f)); // Paketteki hayvanlar +Y yönüne bakar
	RealMesh->SetCollisionProfileName(TEXT("NoCollision"));
	RealMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	RealMesh->bReceivesDecals = false;

	BodyPivot = CreateDefaultSubobject<USceneComponent>(TEXT("BodyPivot"));
	BodyPivot->SetupAttachment(RootComponent);

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(BodyPivot);
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	BellyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BellyMesh"));
	BellyMesh->SetupAttachment(BodyPivot);
	BellyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	NeckPivot = CreateDefaultSubobject<USceneComponent>(TEXT("NeckPivot"));
	NeckPivot->SetupAttachment(BodyPivot);

	NeckMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("NeckMesh"));
	NeckMesh->SetupAttachment(NeckPivot);
	NeckMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
	HeadMesh->SetupAttachment(NeckPivot);
	HeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	SnoutMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SnoutMesh"));
	SnoutMesh->SetupAttachment(NeckPivot);
	SnoutMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	NoseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("NoseMesh"));
	NoseMesh->SetupAttachment(NeckPivot);
	NoseMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	EyeLeftMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EyeLeftMesh"));
	EyeLeftMesh->SetupAttachment(NeckPivot);
	EyeLeftMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	EyeRightMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EyeRightMesh"));
	EyeRightMesh->SetupAttachment(NeckPivot);
	EyeRightMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	EarLeftMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EarLeftMesh"));
	EarLeftMesh->SetupAttachment(NeckPivot);
	EarLeftMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	EarRightMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EarRightMesh"));
	EarRightMesh->SetupAttachment(NeckPivot);
	EarRightMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	AntlerBranchLeft = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AntlerBranchLeft"));
	AntlerBranchLeft->SetupAttachment(NeckPivot);
	AntlerBranchLeft->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	AntlerBranchRight = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AntlerBranchRight"));
	AntlerBranchRight->SetupAttachment(NeckPivot);
	AntlerBranchRight->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	auto MakeLegChain = [&](const TCHAR* HipName, const TCHAR* KneeName, const TCHAR* UpperName, const TCHAR* LowerName,
		USceneComponent*& OutHip, USceneComponent*& OutKnee, UStaticMeshComponent*& OutUpper, UStaticMeshComponent*& OutLower)
	{
		OutHip = CreateDefaultSubobject<USceneComponent>(HipName);
		OutHip->SetupAttachment(BodyPivot);

		OutUpper = CreateDefaultSubobject<UStaticMeshComponent>(UpperName);
		OutUpper->SetupAttachment(OutHip);
		OutUpper->SetCollisionEnabled(ECollisionEnabled::NoCollision);

		OutKnee = CreateDefaultSubobject<USceneComponent>(KneeName);
		OutKnee->SetupAttachment(OutHip);

		OutLower = CreateDefaultSubobject<UStaticMeshComponent>(LowerName);
		OutLower->SetupAttachment(OutKnee);
		OutLower->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	};

	MakeLegChain(TEXT("HipFL"), TEXT("KneeFL"), TEXT("LegFL"), TEXT("LowerLegFL"), HipFL, KneeFL, LegFL, LowerLegFL);
	MakeLegChain(TEXT("HipFR"), TEXT("KneeFR"), TEXT("LegFR"), TEXT("LowerLegFR"), HipFR, KneeFR, LegFR, LowerLegFR);
	MakeLegChain(TEXT("HipBL"), TEXT("KneeBL"), TEXT("LegBL"), TEXT("LowerLegBL"), HipBL, KneeBL, LegBL, LowerLegBL);
	MakeLegChain(TEXT("HipBR"), TEXT("KneeBR"), TEXT("LegBR"), TEXT("LowerLegBR"), HipBR, KneeBR, LegBR, LowerLegBR);

	TailPivot = CreateDefaultSubobject<USceneComponent>(TEXT("TailPivot"));
	TailPivot->SetupAttachment(BodyPivot);

	TailMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TailMesh"));
	TailMesh->SetupAttachment(TailPivot);
	TailMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	TailTipMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TailTipMesh"));
	TailTipMesh->SetupAttachment(TailPivot);
	TailTipMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	BurnFlameNiagara = CreateDefaultSubobject<UNiagaraComponent>(TEXT("BurnFlameNiagara"));
	BurnFlameNiagara->SetupAttachment(BodyPivot);
	BurnFlameNiagara->SetRelativeLocation(FVector(0.0f, 0.0f, 18.0f));
	BurnFlameNiagara->SetRelativeScale3D(FVector(0.4f));
	BurnFlameNiagara->bAutoActivate = false;

	BurnSparksNiagara = CreateDefaultSubobject<UNiagaraComponent>(TEXT("BurnSparksNiagara"));
	BurnSparksNiagara->SetupAttachment(BodyPivot);
	BurnSparksNiagara->SetRelativeLocation(FVector(0.0f, 0.0f, 24.0f));
	BurnSparksNiagara->bAutoActivate = false;

	BurnFlameCoreMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BurnFlameCoreMesh"));
	BurnFlameCoreMesh->SetupAttachment(BodyPivot);
	BurnFlameCoreMesh->SetRelativeLocation(FVector(-6.0f, 0.0f, 34.0f));
	BurnFlameCoreMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BurnFlameCoreMesh->SetVisibility(false);

	BurnLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BurnLight"));
	BurnLight->SetupAttachment(BodyPivot);
	BurnLight->SetLightColor(FLinearColor(1.0f, 0.42f, 0.08f));
	BurnLight->IntensityUnits = ELightUnits::Candelas;
	BurnLight->Intensity = 0.0f;
	BurnLight->AttenuationRadius = 520.0f;
	BurnLight->SetCastShadows(false);

	AnimalAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("AnimalAudio"));
	AnimalAudio->SetupAttachment(RootComponent);
	AnimalAudio->bAutoActivate = false;
}

void AForestAnimalActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	BuildVisualAppearance();
}

void AForestAnimalActor::BeginPlay()
{
	Super::BeginPlay();

	// Kamera canlılara çarpıp sıçramasın
	GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		TInlineComponentArray<UPrimitiveComponent*> Parts(this);
		for (UPrimitiveComponent* Part : Parts)
		{
			Part->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		}
	}));

	Health = MaxHealth;
	BaseGroundZ = GetActorLocation().Z;
	AnimTime = FMath::FRandRange(0.0f, 10.0f);
	AIState = EForestAnimalAIState::Wandering; // Başlangıçta hemen canlı yürüyüş/hareket halinde olsun!
	StateTimer = FMath::FRandRange(4.0f, 8.0f);
	MoveDirection = FVector(FMath::FRandRange(-1.0f, 1.0f), FMath::FRandRange(-1.0f, 1.0f), 0.0f).GetSafeNormal();

	// Sahnede AEvacuationZone varsa güvenli bölgeyi otomatik ona bağla
	if (GetWorld())
	{
		for (TActorIterator<AEvacuationZone> It(GetWorld()); It; ++It)
		{
			SafeZoneLocation = It->GetActorLocation();
			break;
		}

		// MissionManager'a kaydet
		for (TActorIterator<AFireMissionManager> It(GetWorld()); It; ++It)
		{
			It->TotalForestAnimals++;
			bRegisteredWithManager = true;
			break;
		}
	}

	BuildVisualAppearance();

	if (BurnFlameNiagara)
	{
		if (UNiagaraSystem* FlameSys = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/M5VFXVOL2/Niagara/Reference/Fireloop/2_Nbonefire3_pt.2_Nbonefire3_pt")))
		{
			BurnFlameNiagara->SetAsset(FlameSys);
		}
		BurnFlameNiagara->Deactivate();
	}
	if (BurnSparksNiagara)
	{
		if (UNiagaraSystem* SparkSys = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FireSimulation/VFX/DumanYanik/NS_Kivilcim.NS_Kivilcim")))
		{
			BurnSparksNiagara->SetAsset(SparkSys);
		}
		BurnSparksNiagara->Deactivate();
	}
	if (BurnFlameCoreMesh)
	{
		// Alev görüntüsünü yalnızca parçacıklar verir; koni model kullanılmaz
		BurnFlameCoreMesh->SetStaticMesh(nullptr);
		if (UMaterialInterface* FireMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FireSimulation/VFX/M_PhotorealFire.M_PhotorealFire")))
		{
			BurnFlameCoreMesh->SetMaterial(0, FireMat);
		}
		else if (UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
		{
			if (UMaterialInstanceDynamic* GlowMat = UMaterialInstanceDynamic::Create(BaseMat, this))
			{
				GlowMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.0f, 0.35f, 0.03f));
				BurnFlameCoreMesh->SetMaterial(0, GlowMat);
			}
		}
		BurnFlameCoreMesh->SetVisibility(false);
	}
}

void AForestAnimalActor::SetSpecies(EForestAnimalSpecies NewSpecies)
{
	Species = NewSpecies;
	BuildVisualAppearance();
}

bool AForestAnimalActor::TryBuildRealAppearance()
{
	if (!RealMesh) return false;

	const FString Root = TEXT("/Game/AnimalVarietyPack/");
	auto LoadAnim = [&Root](const FString& Folder, const FString& Name) -> UAnimSequence*
	{
		return LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("%s%s/Animations/%s.%s"), *Root, *Folder, *Name, *Name));
	};

	FString Folder = TEXT("DeerStagAndDoe");
	FString MeshName = TEXT("SK_DeerStag");
	FString Prefix = TEXT("ANIM_DeerStag_");
	FString GrazeName = TEXT("IdleGraze");
	FString RunName = TEXT("Run");
	FString DeathName = TEXT("Death");
	float Scale = 1.0f;

	switch (Species)
	{
	case EForestAnimalSpecies::Deer:
		// Haritadaki geyiklerin biri boynuzlu erkek, diğeri dişi olsun
		if (GetFName().GetNumber() % 2 == 1)
		{
			MeshName = TEXT("SK_DeerDoe");
			Prefix = TEXT("ANIM_DeerDoe_");
		}
		WalkSpeed = 130.0f;
		FleeSpeed = 460.0f;
		RealWalkAnimSpeed = 130.0f;
		RealRunAnimSpeed = 620.0f;
		BaseBodyZ = 96.0f;
		break;

	case EForestAnimalSpecies::Rabbit:
		// Gerçekçi tavşan modeli yok: bu türün yerini yavru geyik alır
		MeshName = TEXT("SK_DeerDoe");
		Prefix = TEXT("ANIM_DeerDoe_");
		Scale = 0.56f;
		WalkSpeed = 95.0f;
		FleeSpeed = 380.0f;
		RealWalkAnimSpeed = 74.0f;
		RealRunAnimSpeed = 350.0f;
		BaseBodyZ = 54.0f;
		break;

	case EForestAnimalSpecies::Fox:
		Folder = TEXT("Fox");
		MeshName = TEXT("SK_Fox");
		Prefix = TEXT("ANIM_Fox_");
		GrazeName = TEXT("IdleBreathe");
		WalkSpeed = 95.0f;
		FleeSpeed = 420.0f;
		RealWalkAnimSpeed = 85.0f;
		RealRunAnimSpeed = 420.0f;
		BaseBodyZ = 34.0f;
		break;

	case EForestAnimalSpecies::Bird:
		Folder = TEXT("Crow");
		MeshName = TEXT("SK_Crow");
		Prefix = TEXT("ANIM_Crow_");
		GrazeName = TEXT("EatSomething");
		RunName = TEXT("Fly");
		DeathName = TEXT("DeathGrounded");
		WalkSpeed = 260.0f;
		FleeSpeed = 520.0f;
		RealWalkAnimSpeed = 260.0f;
		RealRunAnimSpeed = 400.0f;
		BaseBodyZ = BirdFlightHeight;
		break;
	}

	USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("%s%s/Meshes/%s.%s"), *Root, *Folder, *MeshName, *MeshName));
	if (!Mesh) return false;

	RealMesh->SetSkeletalMeshAsset(Mesh);
	RealMesh->SetRelativeScale3D(FVector(Scale));
	RealMesh->SetVisibility(true);

	RunAnim = LoadAnim(Folder, Prefix + RunName);
	WalkAnim = (Species == EForestAnimalSpecies::Bird) ? RunAnim : LoadAnim(Folder, Prefix + TEXT("Walk"));
	GrazeAnim = LoadAnim(Folder, Prefix + GrazeName);
	LookAnim = LoadAnim(Folder, Prefix + TEXT("IdleLookAround"));
	DeathAnim = LoadAnim(Folder, Prefix + DeathName);
	CurrentAnim = nullptr;

	// Yedek (basit şekilli) parçaları tamamen boşalt
	TInlineComponentArray<UStaticMeshComponent*> Parts(this);
	for (UStaticMeshComponent* Part : Parts)
	{
		if (Part && Part != BurnFlameCoreMesh)
		{
			Part->SetStaticMesh(nullptr);
			Part->SetVisibility(false);
		}
	}

	BodyPivot->SetRelativeLocation(FVector(0.0f, 0.0f, BaseBodyZ));
	BodyPivot->SetRelativeRotation(FRotator::ZeroRotator);
	if (Species == EForestAnimalSpecies::Bird)
	{
		RealMesh->SetRelativeLocation(FVector(0.0f, 0.0f, BirdHeight));
	}
	PlayRealAnim(GrazeAnim, true, 1.0f);
	return true;
}

void AForestAnimalActor::PlayRealAnim(UAnimSequence* Anim, bool bLoop, float Rate)
{
	if (!RealMesh || !Anim) return;
	if (CurrentAnim != Anim)
	{
		CurrentAnim = Anim;
		RealMesh->PlayAnimation(Anim, bLoop);
		if (bLoop)
		{
			// Sürüdeki hayvanlar aynı anda aynı hareketi yapmasın
			RealMesh->SetPosition(FMath::FRandRange(0.0f, Anim->GetPlayLength()), false);
		}
	}
	RealMesh->SetPlayRate(Rate);
}

void AForestAnimalActor::UpdateRealAnimation(float DeltaTime)
{
	AnimTime += DeltaTime * 2.4f; // Alev titremesi de bu sayacı kullanır

	const bool bBird = (Species == EForestAnimalSpecies::Bird);
	const bool bDead = (AIState == EForestAnimalAIState::Dead);
	const bool bMoving = !bDead && AIState != EForestAnimalAIState::Rescued && AIState != EForestAnimalAIState::Grazing
		&& AIState != EForestAnimalAIState::Trapped && CurrentMoveSpeed > 15.0f;

	if (bBird)
	{
		// Hareket ederken havada uçar, durunca yere konar
		BirdHeight = FMath::FInterpTo(BirdHeight, bMoving ? BirdFlightHeight : 0.0f, DeltaTime, bMoving ? 1.6f : 2.4f);
		const float Bob = (BirdHeight > 40.0f) ? FMath::Sin(AnimTime) * 6.0f : 0.0f;
		RealMesh->SetRelativeLocation(FVector(0.0f, 0.0f, BirdHeight + Bob));
		BodyPivot->SetRelativeLocation(FVector(0.0f, 0.0f, BirdHeight + 12.0f));
	}

	if (bDead)
	{
		PlayRealAnim(DeathAnim, false, 1.0f);
		return;
	}
	if (bBird && (bMoving || BirdHeight > 14.0f))
	{
		PlayRealAnim(RunAnim, true, FMath::Clamp(CurrentMoveSpeed / RealRunAnimSpeed, 0.9f, 1.5f));
		return;
	}
	if (bMoving)
	{
		// Yürüyüş ile koşu arasında sürekli gidip gelmemesi için iki ayrı eşik
		const float RunThreshold = (CurrentAnim == RunAnim) ? WalkSpeed * 1.3f : WalkSpeed * 1.7f;
		if (CurrentMoveSpeed > RunThreshold)
		{
			PlayRealAnim(RunAnim, true, FMath::Clamp(CurrentMoveSpeed / RealRunAnimSpeed, 0.6f, 1.6f));
		}
		else
		{
			PlayRealAnim(WalkAnim, true, FMath::Clamp(CurrentMoveSpeed / RealWalkAnimSpeed, 0.5f, 1.8f));
		}
		return;
	}
	PlayRealAnim((AIState == EForestAnimalAIState::Grazing) ? GrazeAnim : LookAnim, true, (AIState == EForestAnimalAIState::Trapped) ? 1.5f : 1.0f);
}

void AForestAnimalActor::BuildVisualAppearance()
{
	bUsingRealMesh = TryBuildRealAppearance();
	if (bUsingRealMesh) return;
	if (RealMesh) RealMesh->SetVisibility(false);

	UStaticMesh* SphereMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UStaticMesh* CylMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UStaticMesh* ConeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone"));
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!SphereMesh || !CylMesh) return;
	UStaticMesh* ShapeCone = ConeMesh ? ConeMesh : CylMesh;

	auto MakeColorMat = [&](const FLinearColor& Col) -> UMaterialInstanceDynamic*
	{
		if (!BaseMat) return nullptr;
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(BaseMat, this);
		if (M)
		{
			M->SetVectorParameterValue(TEXT("Color"), Col);
			M->SetVectorParameterValue(TEXT("BaseColor"), Col);
		}
		return M;
	};

	// Varsayılan Geyik değerleri
	FLinearColor CoatColor(0.58f, 0.34f, 0.15f);
	FLinearColor BellyColor(0.84f, 0.75f, 0.62f);
	FLinearColor AccentColor(0.22f, 0.13f, 0.07f);
	FLinearColor WhiteColor(0.95f, 0.94f, 0.90f);
	FLinearColor DarkColor(0.04f, 0.04f, 0.05f);

	FVector BodyScale(1.36f, 0.54f, 0.56f);
	FVector BellyRel(4.0f, 0.0f, -12.0f);
	FVector BellyScale(1.12f, 0.44f, 0.36f);
	FVector NeckScale(0.22f, 0.20f, 0.58f);
	FVector NeckMeshRel(0.0f, 0.0f, 28.0f);
	FVector HeadRel(14.0f, 0.0f, 58.0f);
	FVector HeadScale(0.36f, 0.24f, 0.25f);
	FVector SnoutRel(32.0f, 0.0f, 54.0f);
	FVector SnoutScale(0.24f, 0.14f, 0.14f);
	FRotator SnoutRot(0.0f, 0.0f, 0.0f);
	FVector NoseRel(43.0f, 0.0f, 55.0f);
	FVector NoseScale(0.08f, 0.08f, 0.07f);
	FVector EyeBaseRel(24.0f, 10.5f, 62.0f);
	FVector EyeScale(0.055f, 0.055f, 0.055f);

	FVector TailPivotLoc(-64.0f, 0.0f, 14.0f);
	FVector TailMeshRel(-10.0f, 0.0f, -2.0f);
	FVector TailScale(0.24f, 0.14f, 0.14f);
	FVector TailTipRel(-16.0f, 0.0f, -5.0f);
	FVector TailTipScale(0.18f, 0.12f, 0.10f);
	bool bShowTailTip = true;
	FLinearColor TailTipColor = WhiteColor;

	float UpperRadius = 0.125f;
	float LowerRadius = 0.085f;
	UpperLegLength = 48.0f;
	LowerLegLength = 46.0f;
	HipFrontX = 44.0f;
	HipBackX = -44.0f;
	HipOffsetY = 20.0f;
	HipOffsetZ = -14.0f;
	BaseNeckLoc = FVector(52.0f, 0.0f, 16.0f);
	BaseNeckRot = FRotator(-24.0f, 0.0f, 0.0f);
	BaseBodyZ = 104.0f;

	switch (Species)
	{
	case EForestAnimalSpecies::Deer:
		CoatColor = FLinearColor(0.58f, 0.34f, 0.15f);
		BellyColor = FLinearColor(0.86f, 0.76f, 0.62f);
		AccentColor = FLinearColor(0.20f, 0.12f, 0.07f);
		WalkSpeed = 175.0f;
		FleeSpeed = 440.0f;
		break;

	case EForestAnimalSpecies::Fox:
		// KIZIL TİLKİ: Parlak kızıl-turuncu gövde, beyaz göğüs, sivri uzun burun, büyük dik kulaklar, beyaz uçlu gür kuyruk, siyah patiler!
		CoatColor = FLinearColor(0.88f, 0.32f, 0.06f);
		BellyColor = FLinearColor(0.95f, 0.93f, 0.88f);
		AccentColor = FLinearColor(0.08f, 0.07f, 0.07f); // Siyah bacak/pati çorapları
		BodyScale = FVector(1.06f, 0.42f, 0.40f);
		BellyRel = FVector(12.0f, 0.0f, -8.0f);
		BellyScale = FVector(0.84f, 0.34f, 0.28f);
		NeckScale = FVector(0.18f, 0.18f, 0.28f);
		NeckMeshRel = FVector(0.0f, 0.0f, 12.0f);
		HeadRel = FVector(12.0f, 0.0f, 24.0f);
		HeadScale = FVector(0.32f, 0.26f, 0.23f);
		SnoutRel = FVector(30.0f, 0.0f, 20.0f);
		SnoutScale = FVector(0.20f, 0.14f, 0.26f);
		SnoutRot = FRotator(-88.0f, 0.0f, 0.0f); // Sivri üçgen tilki burnu!
		NoseRel = FVector(43.0f, 0.0f, 20.0f);
		NoseScale = FVector(0.07f, 0.07f, 0.07f);
		EyeBaseRel = FVector(21.0f, 10.5f, 28.0f);
		EyeScale = FVector(0.055f, 0.055f, 0.055f);
		TailPivotLoc = FVector(-48.0f, 0.0f, 6.0f);
		TailMeshRel = FVector(-30.0f, 0.0f, -2.0f);
		TailScale = FVector(0.66f, 0.22f, 0.22f);
		TailTipRel = FVector(-58.0f, 0.0f, -2.0f);
		TailTipScale = FVector(0.28f, 0.17f, 0.17f);
		TailTipColor = WhiteColor;
		UpperLegLength = 29.0f;
		LowerLegLength = 27.0f;
		UpperRadius = 0.095f;
		LowerRadius = 0.07f;
		HipFrontX = 34.0f;
		HipBackX = -34.0f;
		HipOffsetY = 15.0f;
		HipOffsetZ = -10.0f;
		BaseNeckLoc = FVector(42.0f, 0.0f, 10.0f);
		BaseNeckRot = FRotator(-14.0f, 0.0f, 0.0f);
		BaseBodyZ = 64.0f;
		WalkSpeed = 195.0f;
		FleeSpeed = 465.0f;
		break;

	case EForestAnimalSpecies::Rabbit:
		// TAVŞAN: Yumuşak krem-kahve gövde, upuzun dik tavşan kulakları, beyaz pamuk kuyruk, güçlü uzun arka zıplama bacakları!
		CoatColor = FLinearColor(0.74f, 0.66f, 0.56f);
		BellyColor = FLinearColor(0.94f, 0.92f, 0.88f);
		AccentColor = FLinearColor(0.86f, 0.80f, 0.72f);
		BodyScale = FVector(0.68f, 0.44f, 0.42f);
		BellyRel = FVector(4.0f, 0.0f, -9.0f);
		BellyScale = FVector(0.54f, 0.36f, 0.28f);
		NeckScale = FVector(0.14f, 0.14f, 0.12f);
		NeckMeshRel = FVector(0.0f, 0.0f, 5.0f);
		HeadRel = FVector(10.0f, 0.0f, 16.0f);
		HeadScale = FVector(0.32f, 0.26f, 0.26f);
		SnoutRel = FVector(24.0f, 0.0f, 14.0f);
		SnoutScale = FVector(0.14f, 0.14f, 0.12f);
		SnoutRot = FRotator::ZeroRotator;
		NoseRel = FVector(31.0f, 0.0f, 15.0f);
		NoseScale = FVector(0.06f, 0.06f, 0.055f);
		EyeBaseRel = FVector(18.0f, 11.0f, 20.0f);
		EyeScale = FVector(0.055f, 0.055f, 0.055f);
		TailPivotLoc = FVector(-30.0f, 0.0f, 6.0f);
		TailMeshRel = FVector(-10.0f, 0.0f, 2.0f);
		TailScale = FVector(0.22f, 0.22f, 0.22f); // Pamuk kuyruk!
		bShowTailTip = false;
		UpperLegLength = 20.0f;
		LowerLegLength = 20.0f;
		UpperRadius = 0.095f;
		LowerRadius = 0.08f;
		HipFrontX = 20.0f;
		HipBackX = -20.0f;
		HipOffsetY = 15.0f;
		HipOffsetZ = -8.0f;
		BaseNeckLoc = FVector(26.0f, 0.0f, 10.0f);
		BaseNeckRot = FRotator(-10.0f, 0.0f, 0.0f);
		BaseBodyZ = 46.0f;
		WalkSpeed = 160.0f;
		FleeSpeed = 395.0f;
		break;

	case EForestAnimalSpecies::Bird:
		// ORMAN KUŞU: Lacivert-mavi tüylü gövde, açık renk göğüs, belirgin sarı gaga, yelpaze kuyruk, geniş 2 eklemli çırpan kanatlar!
		CoatColor = FLinearColor(0.16f, 0.42f, 0.78f);
		BellyColor = FLinearColor(0.88f, 0.92f, 0.96f);
		AccentColor = FLinearColor(0.10f, 0.20f, 0.42f);
		BodyScale = FVector(0.64f, 0.30f, 0.26f);
		BellyRel = FVector(4.0f, 0.0f, -6.0f);
		BellyScale = FVector(0.50f, 0.24f, 0.18f);
		NeckScale = FVector(0.10f, 0.10f, 0.10f);
		NeckMeshRel = FVector(0.0f, 0.0f, 2.0f);
		HeadRel = FVector(16.0f, 0.0f, 10.0f);
		HeadScale = FVector(0.26f, 0.21f, 0.21f);
		SnoutRel = FVector(34.0f, 0.0f, 8.0f);
		SnoutScale = FVector(0.11f, 0.09f, 0.26f);
		SnoutRot = FRotator(-90.0f, 0.0f, 0.0f); // Belirgin sarı kuş gagası!
		NoseRel = FVector(34.0f, 0.0f, 8.0f);
		NoseScale = FVector(0.01f, 0.01f, 0.01f);
		EyeBaseRel = FVector(22.0f, 9.0f, 13.0f);
		EyeScale = FVector(0.045f, 0.045f, 0.045f);
		TailPivotLoc = FVector(-28.0f, 0.0f, 2.0f);
		TailMeshRel = FVector(-20.0f, 0.0f, 0.0f);
		TailScale = FVector(0.42f, 0.34f, 0.04f); // Yelpaze kuyruk!
		bShowTailTip = false;
		UpperLegLength = 56.0f;
		LowerLegLength = 34.0f;
		HipFrontX = 4.0f;
		HipBackX = 0.0f;
		HipOffsetY = 14.0f;
		HipOffsetZ = 4.0f;
		BaseNeckLoc = FVector(24.0f, 0.0f, 6.0f);
		BaseNeckRot = FRotator::ZeroRotator;
		BaseBodyZ = 185.0f;
		WalkSpeed = 240.0f;
		FleeSpeed = 520.0f;
		break;
	}

	UMaterialInstanceDynamic* Mat = MakeColorMat(CoatColor);
	UMaterialInstanceDynamic* BellyMat = MakeColorMat(BellyColor);
	UMaterialInstanceDynamic* AccentMat = MakeColorMat(AccentColor);
	UMaterialInstanceDynamic* WhiteMat = MakeColorMat(WhiteColor);
	UMaterialInstanceDynamic* DarkMat = MakeColorMat(DarkColor);
	UMaterialInstanceDynamic* BeakMat = MakeColorMat(FLinearColor(0.96f, 0.68f, 0.10f));
	UMaterialInstanceDynamic* PinkNoseMat = MakeColorMat(FLinearColor(0.90f, 0.55f, 0.58f));

	// Ana gövde pivotu (ölçeksiz!)
	BodyPivot->SetRelativeLocation(FVector(0.0f, 0.0f, BaseBodyZ));
	BodyPivot->SetRelativeRotation(FRotator::ZeroRotator);
	BodyPivot->SetRelativeScale3D(FVector::OneVector);

	BodyMesh->SetStaticMesh(SphereMesh);
	BodyMesh->SetRelativeLocation(FVector::ZeroVector);
	BodyMesh->SetRelativeRotation(FRotator::ZeroRotator);
	BodyMesh->SetRelativeScale3D(BodyScale);
	if (Mat) BodyMesh->SetMaterial(0, Mat);

	if (BellyMesh)
	{
		BellyMesh->SetStaticMesh(SphereMesh);
		BellyMesh->SetRelativeLocation(BellyRel);
		BellyMesh->SetRelativeScale3D(BellyScale);
		if (BellyMat) BellyMesh->SetMaterial(0, BellyMat);
	}

	// Boyun + Baş + Burun/Gaga + Gözler
	NeckPivot->SetRelativeLocation(BaseNeckLoc);
	NeckPivot->SetRelativeRotation(BaseNeckRot);
	NeckPivot->SetRelativeScale3D(FVector::OneVector);

	NeckMesh->SetStaticMesh(CylMesh);
	NeckMesh->SetRelativeLocation(NeckMeshRel);
	NeckMesh->SetRelativeScale3D(NeckScale);
	NeckMesh->SetVisibility(Species != EForestAnimalSpecies::Bird);
	if (Mat) NeckMesh->SetMaterial(0, Mat);

	HeadMesh->SetStaticMesh(SphereMesh);
	HeadMesh->SetRelativeLocation(HeadRel);
	HeadMesh->SetRelativeScale3D(HeadScale);
	if (Mat) HeadMesh->SetMaterial(0, Mat);

	if (SnoutMesh)
	{
		SnoutMesh->SetStaticMesh((Species == EForestAnimalSpecies::Fox || Species == EForestAnimalSpecies::Bird) ? ShapeCone : SphereMesh);
		SnoutMesh->SetRelativeLocation(SnoutRel);
		SnoutMesh->SetRelativeRotation(SnoutRot);
		SnoutMesh->SetRelativeScale3D(SnoutScale);
		if (Species == EForestAnimalSpecies::Bird && BeakMat) SnoutMesh->SetMaterial(0, BeakMat);
		else if (Species == EForestAnimalSpecies::Rabbit && BellyMat) SnoutMesh->SetMaterial(0, BellyMat);
		else if (Mat) SnoutMesh->SetMaterial(0, Mat);
	}

	if (NoseMesh)
	{
		NoseMesh->SetStaticMesh(SphereMesh);
		NoseMesh->SetRelativeLocation(NoseRel);
		NoseMesh->SetRelativeScale3D(NoseScale);
		NoseMesh->SetVisibility(Species != EForestAnimalSpecies::Bird);
		if (Species == EForestAnimalSpecies::Rabbit && PinkNoseMat) NoseMesh->SetMaterial(0, PinkNoseMat);
		else if (DarkMat) NoseMesh->SetMaterial(0, DarkMat);
	}

	if (EyeLeftMesh && EyeRightMesh)
	{
		EyeLeftMesh->SetStaticMesh(SphereMesh);
		EyeLeftMesh->SetRelativeLocation(FVector(EyeBaseRel.X, -EyeBaseRel.Y, EyeBaseRel.Z));
		EyeLeftMesh->SetRelativeScale3D(EyeScale);
		if (DarkMat) EyeLeftMesh->SetMaterial(0, DarkMat);

		EyeRightMesh->SetStaticMesh(SphereMesh);
		EyeRightMesh->SetRelativeLocation(FVector(EyeBaseRel.X, EyeBaseRel.Y, EyeBaseRel.Z));
		EyeRightMesh->SetRelativeScale3D(EyeScale);
		if (DarkMat) EyeRightMesh->SetMaterial(0, DarkMat);
	}

	// Türlere özgü Kulaklar & Dallı Geyik Boynuzları (hepsi ölçeksiz NeckPivot uzayında — net ve gerçekçi!)
	if (Species == EForestAnimalSpecies::Deer)
	{
		// Ana boynuz gövdeleri (V şeklinde yukarı-dışa) + yan dallar!
		EarLeftMesh->SetStaticMesh(CylMesh);
		EarLeftMesh->SetRelativeLocation(HeadRel + FVector(-4.0f, -13.0f, 24.0f));
		EarLeftMesh->SetRelativeRotation(FRotator(-14.0f, 0.0f, -26.0f));
		EarLeftMesh->SetRelativeScale3D(FVector(0.045f, 0.045f, 0.42f));
		EarLeftMesh->SetVisibility(true);
		if (AccentMat) EarLeftMesh->SetMaterial(0, AccentMat);

		EarRightMesh->SetStaticMesh(CylMesh);
		EarRightMesh->SetRelativeLocation(HeadRel + FVector(-4.0f, 13.0f, 24.0f));
		EarRightMesh->SetRelativeRotation(FRotator(-14.0f, 0.0f, 26.0f));
		EarRightMesh->SetRelativeScale3D(FVector(0.045f, 0.045f, 0.42f));
		EarRightMesh->SetVisibility(true);
		if (AccentMat) EarRightMesh->SetMaterial(0, AccentMat);

		if (AntlerBranchLeft && AntlerBranchRight)
		{
			AntlerBranchLeft->SetStaticMesh(CylMesh);
			AntlerBranchLeft->SetRelativeLocation(HeadRel + FVector(3.0f, -21.0f, 35.0f));
			AntlerBranchLeft->SetRelativeRotation(FRotator(24.0f, 0.0f, -42.0f));
			AntlerBranchLeft->SetRelativeScale3D(FVector(0.032f, 0.032f, 0.24f));
			AntlerBranchLeft->SetVisibility(true);
			if (AccentMat) AntlerBranchLeft->SetMaterial(0, AccentMat);

			AntlerBranchRight->SetStaticMesh(CylMesh);
			AntlerBranchRight->SetRelativeLocation(HeadRel + FVector(3.0f, 21.0f, 35.0f));
			AntlerBranchRight->SetRelativeRotation(FRotator(24.0f, 0.0f, 42.0f));
			AntlerBranchRight->SetRelativeScale3D(FVector(0.032f, 0.032f, 0.24f));
			AntlerBranchRight->SetVisibility(true);
			if (AccentMat) AntlerBranchRight->SetMaterial(0, AccentMat);
		}
	}
	else if (Species == EForestAnimalSpecies::Fox)
	{
		// Sivri büyük tilki kulakları + koyu kulak uçları
		EarLeftMesh->SetStaticMesh(ShapeCone);
		EarLeftMesh->SetRelativeLocation(HeadRel + FVector(-4.0f, -10.0f, 16.0f));
		EarLeftMesh->SetRelativeRotation(FRotator(6.0f, 0.0f, -16.0f));
		EarLeftMesh->SetRelativeScale3D(FVector(0.11f, 0.09f, 0.22f));
		EarLeftMesh->SetVisibility(true);
		if (Mat) EarLeftMesh->SetMaterial(0, Mat);

		EarRightMesh->SetStaticMesh(ShapeCone);
		EarRightMesh->SetRelativeLocation(HeadRel + FVector(-4.0f, 10.0f, 16.0f));
		EarRightMesh->SetRelativeRotation(FRotator(6.0f, 0.0f, 16.0f));
		EarRightMesh->SetRelativeScale3D(FVector(0.11f, 0.09f, 0.22f));
		EarRightMesh->SetVisibility(true);
		if (Mat) EarRightMesh->SetMaterial(0, Mat);

		if (AntlerBranchLeft && AntlerBranchRight)
		{
			AntlerBranchLeft->SetStaticMesh(ShapeCone);
			AntlerBranchLeft->SetRelativeLocation(HeadRel + FVector(-4.0f, -12.0f, 22.0f));
			AntlerBranchLeft->SetRelativeRotation(FRotator(6.0f, 0.0f, -16.0f));
			AntlerBranchLeft->SetRelativeScale3D(FVector(0.06f, 0.05f, 0.11f));
			AntlerBranchLeft->SetVisibility(true);
			if (DarkMat) AntlerBranchLeft->SetMaterial(0, DarkMat);

			AntlerBranchRight->SetStaticMesh(ShapeCone);
			AntlerBranchRight->SetRelativeLocation(HeadRel + FVector(-4.0f, 12.0f, 22.0f));
			AntlerBranchRight->SetRelativeRotation(FRotator(6.0f, 0.0f, 16.0f));
			AntlerBranchRight->SetRelativeScale3D(FVector(0.06f, 0.05f, 0.11f));
			AntlerBranchRight->SetVisibility(true);
			if (DarkMat) AntlerBranchRight->SetMaterial(0, DarkMat);
		}
	}
	else if (Species == EForestAnimalSpecies::Rabbit)
	{
		// Upuzun dik tavşan kulakları!
		EarLeftMesh->SetStaticMesh(SphereMesh);
		EarLeftMesh->SetRelativeLocation(HeadRel + FVector(-5.0f, -8.0f, 24.0f));
		EarLeftMesh->SetRelativeRotation(FRotator(-16.0f, 0.0f, -12.0f));
		EarLeftMesh->SetRelativeScale3D(FVector(0.08f, 0.06f, 0.38f));
		EarLeftMesh->SetVisibility(true);
		if (Mat) EarLeftMesh->SetMaterial(0, Mat);

		EarRightMesh->SetStaticMesh(SphereMesh);
		EarRightMesh->SetRelativeLocation(HeadRel + FVector(-5.0f, 8.0f, 24.0f));
		EarRightMesh->SetRelativeRotation(FRotator(-16.0f, 0.0f, 12.0f));
		EarRightMesh->SetRelativeScale3D(FVector(0.08f, 0.06f, 0.38f));
		EarRightMesh->SetVisibility(true);
		if (Mat) EarRightMesh->SetMaterial(0, Mat);

		if (AntlerBranchLeft) AntlerBranchLeft->SetVisibility(false);
		if (AntlerBranchRight) AntlerBranchRight->SetVisibility(false);
	}
	else
	{
		// Kuşta kulak/boynuz gizli (gaga SnoutMesh olarak çizildi!)
		EarLeftMesh->SetVisibility(false);
		EarRightMesh->SetVisibility(false);
		if (AntlerBranchLeft) AntlerBranchLeft->SetVisibility(false);
		if (AntlerBranchRight) AntlerBranchRight->SetVisibility(false);
	}

	// Kuyruk + Kuyruk Ucu (Tilkinin beyaz uçlu gür kuyruğu, Tavşanın beyaz pamuk kuyruğu!)
	TailPivot->SetRelativeLocation(TailPivotLoc);
	TailPivot->SetRelativeRotation(FRotator::ZeroRotator);
	TailMesh->SetStaticMesh(SphereMesh);
	TailMesh->SetRelativeLocation(TailMeshRel);
	TailMesh->SetRelativeScale3D(TailScale);
	if (Species == EForestAnimalSpecies::Rabbit && WhiteMat) TailMesh->SetMaterial(0, WhiteMat);
	else if (Species == EForestAnimalSpecies::Bird && AccentMat) TailMesh->SetMaterial(0, AccentMat);
	else if (Mat) TailMesh->SetMaterial(0, Mat);

	if (TailTipMesh)
	{
		TailTipMesh->SetVisibility(bShowTailTip);
		if (bShowTailTip)
		{
			TailTipMesh->SetStaticMesh(SphereMesh);
			TailTipMesh->SetRelativeLocation(TailTipRel);
			TailTipMesh->SetRelativeScale3D(TailTipScale);
			if (WhiteMat) TailTipMesh->SetMaterial(0, WhiteMat);
		}
	}

	if (Species == EForestAnimalSpecies::Bird)
	{
		// Kuş kanatları: omuz ekleminden yana uzanan geniş 2 parçalı tüylü kanatlar
		auto SetupWing = [&](USceneComponent* Hip, USceneComponent* Knee, UStaticMeshComponent* Upper, UStaticMeshComponent* Lower, float SideSign)
		{
			Hip->SetRelativeLocation(FVector(HipFrontX, SideSign * HipOffsetY, HipOffsetZ));
			Hip->SetRelativeRotation(FRotator::ZeroRotator);
			Upper->SetStaticMesh(SphereMesh);
			Upper->SetVisibility(true);
			Upper->SetRelativeLocation(FVector(0.0f, SideSign * 28.0f, 0.0f));
			Upper->SetRelativeScale3D(FVector(0.32f, 0.60f, 0.05f));
			if (Mat) Upper->SetMaterial(0, Mat);

			Knee->SetRelativeLocation(FVector(0.0f, SideSign * 52.0f, 0.0f));
			Knee->SetRelativeRotation(FRotator::ZeroRotator);
			Lower->SetStaticMesh(SphereMesh);
			Lower->SetVisibility(true);
			Lower->SetRelativeLocation(FVector(-5.0f, SideSign * 20.0f, 0.0f));
			Lower->SetRelativeScale3D(FVector(0.24f, 0.44f, 0.04f));
			if (AccentMat) Lower->SetMaterial(0, AccentMat);
		};

		SetupWing(HipFL, KneeFL, LegFL, LowerLegFL, -1.0f);
		SetupWing(HipFR, KneeFR, LegFR, LowerLegFR,  1.0f);

		LegBL->SetVisibility(false);
		LowerLegBL->SetVisibility(false);
		LegBR->SetVisibility(false);
		LowerLegBR->SetVisibility(false);
	}
	else
	{
		// 4 ayaklı hayvanlar: kalçadan aşağı tam yere uzanan 2 eklemli (üst bacak + diz + alt bacak/toynak) yapı!
		auto SetupLeg = [&](USceneComponent* Hip, USceneComponent* Knee, UStaticMeshComponent* Upper, UStaticMeshComponent* Lower, float X, float Y, float ExtraBackScale)
		{
			const float ULen = UpperLegLength * ExtraBackScale;
			const float LLen = LowerLegLength * ExtraBackScale;
			Hip->SetRelativeLocation(FVector(X, Y, HipOffsetZ));
			Hip->SetRelativeRotation(FRotator::ZeroRotator);

			Upper->SetStaticMesh(CylMesh);
			Upper->SetVisibility(true);
			Upper->SetRelativeLocation(FVector(0.0f, 0.0f, -ULen * 0.5f));
			Upper->SetRelativeScale3D(FVector(UpperRadius * ExtraBackScale, UpperRadius * ExtraBackScale, ULen / 100.0f));
			if (Mat) Upper->SetMaterial(0, Mat);

			Knee->SetRelativeLocation(FVector(0.0f, 0.0f, -ULen));
			Knee->SetRelativeRotation(FRotator::ZeroRotator);

			Lower->SetStaticMesh(CylMesh);
			Lower->SetVisibility(true);
			Lower->SetRelativeLocation(FVector(0.0f, 0.0f, -LLen * 0.5f));
			Lower->SetRelativeScale3D(FVector(LowerRadius, LowerRadius, LLen / 100.0f));
			if (AccentMat) Lower->SetMaterial(0, AccentMat);
		};

		const float RabbitHindBoost = (Species == EForestAnimalSpecies::Rabbit) ? 1.25f : 1.0f;
		SetupLeg(HipFL, KneeFL, LegFL, LowerLegFL, HipFrontX, -HipOffsetY, 1.0f);
		SetupLeg(HipFR, KneeFR, LegFR, LowerLegFR, HipFrontX,  HipOffsetY, 1.0f);
		SetupLeg(HipBL, KneeBL, LegBL, LowerLegBL, HipBackX,  -HipOffsetY, RabbitHindBoost);
		SetupLeg(HipBR, KneeBR, LegBR, LowerLegBR, HipBackX,   HipOffsetY, RabbitHindBoost);
	}
}

void AForestAnimalActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (AIState == EForestAnimalAIState::Dead || AIState == EForestAnimalAIState::Rescued)
	{
		UpdateProceduralAnimation(DeltaTime);
		return;
	}

	if (PanicSoundCooldown > 0.0f) PanicSoundCooldown -= DeltaTime;

	UpdateAI(DeltaTime);
	UpdateMovementAndObstacles(DeltaTime);
	UpdateHealthAndBurning(DeltaTime);
	UpdateProceduralAnimation(DeltaTime);

}

void AForestAnimalActor::UpdateAI(float DeltaTime)
{
	UWorld* World = GetWorld();
	if (!World) return;

	// Oyuncu henüz orman bölgesine ulaşmadan hayvanlar haritadan kaçıp kaybolmasın veya ölmesin!
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(World, 0);
	const bool bPlayerNearForest = PlayerPawn && (FVector::Dist2D(PlayerPawn->GetActorLocation(), GetActorLocation()) < 3200.0f);

	// 1. Güvenli bölgeye ulaştı mı? YALNIZCA oyuncu [H] ile yönlendirdiyse kurtarılır (kendi başına toplanıp donmaz!)
	if (GuidedTimer > 0.0f && FVector::Dist2D(GetActorLocation(), SafeZoneLocation) <= SafeZoneRadius)
	{
		HandleRescued();
		return;
	}

	// 2. Oyuncu yönlendirmesi aktifse güvenli bölgeye doğru ilerle
	if (GuidedTimer > 0.0f)
	{
		GuidedTimer -= DeltaTime;
		AIState = EForestAnimalAIState::GuidedToSafety;
		MoveDirection = (GuidedTarget - GetActorLocation()).GetSafeNormal2D();
		return;
	}

	// 3. En yakın aktif yangını algıla — hayvanlar ormanda panik içinde koşturur (yeşil bölgede toplanıp donmaz!)
	AFireActor* NearestFire = nullptr;
	float NearestFireDist = FLT_MAX;
	for (TActorIterator<AFireActor> It(World); It; ++It)
	{
		if (*It && !It->IsExtinguished())
		{
			const float D = FVector::Dist2D(GetActorLocation(), It->GetActorLocation());
			if (D < NearestFireDist)
			{
				NearestFireDist = D;
				NearestFire = *It;
			}
		}
	}

	if (bIsOnFire || (NearestFire && NearestFireDist <= FireDetectionRadius))
	{
		// Panik içinde ormanda zikzak çizerek koştur (yangın yayma & canlı kaçış!)
		StateTimer -= DeltaTime;
		if (StateTimer <= 0.0f || MoveDirection.IsNearlyZero())
		{
			StateTimer = bIsOnFire ? FMath::FRandRange(1.8f, 3.2f) : FMath::FRandRange(2.5f, 4.5f);
			// Orman açıklığı içinde yeni rastgele panik hedefi seç (yeşil güvenli alandan uzak dur)
			const FVector RandomSpot(FMath::FRandRange(-850.0f, 950.0f), FMath::FRandRange(-720.0f, 720.0f), 0.0f);
			FVector RunDir = (RandomSpot - GetActorLocation()).GetSafeNormal2D();
			if (NearestFire && !bIsOnFire && NearestFireDist < 420.0f)
			{
				const FVector AwayFromFire = (GetActorLocation() - NearestFire->GetActorLocation()).GetSafeNormal2D();
				RunDir = (AwayFromFire * 0.65f + RunDir * 0.35f).GetSafeNormal2D();
			}
			MoveDirection = RunDir.IsNearlyZero() ? FVector::ForwardVector : RunDir;
		}

		// Güvenli bölgeye yanlışlıkla çok yaklaştıysa geri ormana yönel (yalnızca oyuncu [H] ile yönlendirince girsin!)
		if (FVector::Dist2D(GetActorLocation(), SafeZoneLocation) < SafeZoneRadius + 180.0f)
		{
			MoveDirection = (GetActorLocation() - SafeZoneLocation).GetSafeNormal2D();
		}

		AIState = bIsOnFire ? EForestAnimalAIState::Panicking : EForestAnimalAIState::Fleeing;

		if (bPlayerNearForest && PanicSoundCooldown <= 0.0f)
		{
			PanicSoundCooldown = FMath::FRandRange(9.0f, 20.0f);
			if (USoundWave* PanicSnd = UFireAudioHelper::GetAnimalCallSound(static_cast<int32>(Species)))
			{
				UGameplayStatics::PlaySoundAtLocation(this, PanicSnd, GetActorLocation(), 0.6f * UFireAudioHelper::GetEffectiveVolume(), FMath::FRandRange(0.94f, 1.08f) * (Species == EForestAnimalSpecies::Rabbit ? 1.35f : 1.0f));
			}
		}
		return;
	}

	// 4. Normal sakin davranış: Dolaşma <-> Kısa otlama döngüsü (ağırlıklı hareketli)
	StateTimer -= DeltaTime;
	if (StateTimer <= 0.0f)
	{
		if (AIState == EForestAnimalAIState::Grazing)
		{
			AIState = EForestAnimalAIState::Wandering;
			MoveDirection = FVector(FMath::FRandRange(-1.0f, 1.0f), FMath::FRandRange(-1.0f, 1.0f), 0.0f).GetSafeNormal2D();
			StateTimer = FMath::FRandRange(5.0f, 9.0f);
		}
		else
		{
			AIState = EForestAnimalAIState::Grazing;
			StateTimer = FMath::FRandRange(2.0f, 3.8f);
		}
	}
}

void AForestAnimalActor::UpdateMovementAndObstacles(float DeltaTime)
{
	if (AIState == EForestAnimalAIState::Grazing)
	{
		CurrentMoveSpeed = FMath::FInterpTo(CurrentMoveSpeed, 0.0f, DeltaTime, 8.0f);
		return;
	}

	UWorld* World = GetWorld();
	if (!World) return;

	const float TargetSpeed = (AIState == EForestAnimalAIState::Wandering) ? WalkSpeed : (bIsOnFire ? (FleeSpeed * 1.15f) : FleeSpeed);
	FVector DesiredDir = MoveDirection.GetSafeNormal2D();
	if (DesiredDir.IsNearlyZero()) DesiredDir = GetActorForwardVector().GetSafeNormal2D();

	// Hayvanların üst üste yığılmasını önleyen yumuşak ayrışma (separation) kuvveti
	FVector SepForce = FVector::ZeroVector;
	for (TActorIterator<AForestAnimalActor> OtherIt(World); OtherIt; ++OtherIt)
	{
		if (*OtherIt == this || OtherIt->AIState == EForestAnimalAIState::Dead) continue;
		const FVector Diff = GetActorLocation() - OtherIt->GetActorLocation();
		const float Dist2D = Diff.Size2D();
		if (Dist2D > 1.0f && Dist2D < 210.0f)
		{
			SepForce += Diff.GetSafeNormal2D() * ((210.0f - Dist2D) / 210.0f);
		}
	}
	if (!SepForce.IsNearlyZero())
	{
		DesiredDir = (DesiredDir + SepForce * 0.85f).GetSafeNormal2D();
	}

	// Ön engel / duvar / ağaç kontrolü (Kuşlar uçtuğu için engelleri aşar)
	if (Species != EForestAnimalSpecies::Bird)
	{
		FHitResult Hit;
		FCollisionQueryParams QParams;
		QParams.AddIgnoredActor(this);
		const FVector Start = GetActorLocation() + FVector(0.0f, 0.0f, 45.0f);
		const FVector End = Start + DesiredDir * 140.0f;

		if (World->LineTraceSingleByChannel(Hit, Start, End, ECC_WorldStatic, QParams))
		{
			// Sağ veya sol alternatif çıkış dene
			const FVector RightDir = DesiredDir.RotateAngleAxis(75.0f, FVector::UpVector);
			const FVector LeftDir = DesiredDir.RotateAngleAxis(-75.0f, FVector::UpVector);
			FHitResult HitR, HitL;
			const bool bRightBlocked = World->LineTraceSingleByChannel(HitR, Start, Start + RightDir * 140.0f, ECC_WorldStatic, QParams);
			const bool bLeftBlocked = World->LineTraceSingleByChannel(HitL, Start, Start + LeftDir * 140.0f, ECC_WorldStatic, QParams);

			if (!bRightBlocked)
			{
				DesiredDir = RightDir;
			}
			else if (!bLeftBlocked)
			{
				DesiredDir = LeftDir;
			}
			else
			{
				// Her yön engelli -> Tuzağa düşme durumu!
				AIState = EForestAnimalAIState::Trapped;
				CurrentMoveSpeed = FMath::FInterpTo(CurrentMoveSpeed, 0.0f, DeltaTime, 8.0f);
				return;
			}
		}
	}

	CurrentMoveSpeed = FMath::FInterpTo(CurrentMoveSpeed, TargetSpeed, DeltaTime, 6.0f);
	MoveDirection = DesiredDir;
	FVector NewLoc = GetActorLocation() + DesiredDir * (CurrentMoveSpeed * DeltaTime);

	// Hayvanlar orman vadisi sınırları içinde kalsın (harita dışına kaçıp kaybolmaz!)
	if (AIState != EForestAnimalAIState::GuidedToSafety)
	{
		constexpr float MinX = -1450.0f;
		constexpr float MaxX = 1150.0f;
		constexpr float MinY = -880.0f;
		constexpr float MaxY = 880.0f;
		bool bHitBorder = false;
		if (NewLoc.X < MinX) { NewLoc.X = MinX; DesiredDir.X = FMath::Abs(DesiredDir.X) + 0.35f; bHitBorder = true; }
		if (NewLoc.X > MaxX) { NewLoc.X = MaxX; DesiredDir.X = -FMath::Abs(DesiredDir.X) - 0.35f; bHitBorder = true; }
		if (NewLoc.Y < MinY) { NewLoc.Y = MinY; DesiredDir.Y = FMath::Abs(DesiredDir.Y) + 0.35f; bHitBorder = true; }
		if (NewLoc.Y > MaxY) { NewLoc.Y = MaxY; DesiredDir.Y = -FMath::Abs(DesiredDir.Y) - 0.35f; bHitBorder = true; }
		if (bHitBorder)
		{
			DesiredDir = DesiredDir.GetSafeNormal2D();
			MoveDirection = DesiredDir;
		}
	}

	// Zemin yüksekliğini arazi/yamaç eğimine göre yakala (havada yüzmeyi veya gömülmeyi önler)
	if (Species != EForestAnimalSpecies::Bird)
	{
		FHitResult GroundHit;
		FCollisionQueryParams GParams;
		GParams.AddIgnoredActor(this);
		if (World->LineTraceSingleByChannel(GroundHit, NewLoc + FVector(0.0f, 0.0f, 220.0f), NewLoc - FVector(0.0f, 0.0f, 350.0f), ECC_WorldStatic, GParams))
		{
			// Ağaç dalı ve gövdesi zemin değildir: etiketli zeminde 60 cm, diğer yüzeylerde 15 cm'den fazla yukarı çıkma
			const AActor* GroundActor = GroundHit.GetActor();
			const float MaxStepUp = (GroundActor && GroundActor->ActorHasTag(FName(TEXT("YanginZemini")))) ? 60.0f : 15.0f;
			if (GroundHit.ImpactPoint.Z - BaseGroundZ <= MaxStepUp)
			{
				BaseGroundZ = FMath::FInterpTo(BaseGroundZ, GroundHit.ImpactPoint.Z, DeltaTime, 12.0f);
			}
		}
	}

	NewLoc.Z = BaseGroundZ;
	SetActorLocation(NewLoc);

	const FRotator TargetRot = DesiredDir.Rotation();
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), TargetRot, DeltaTime, 7.0f));
}

void AForestAnimalActor::UpdateHealthAndBurning(float DeltaTime)
{
	UWorld* World = GetWorld();
	if (!World) return;

	// Oyuncu henüz olay yerine yaklaşmadıysa hayvanlar erkenden yanıp ölmesin!
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(World, 0);
	if (!PlayerPawn || FVector::Dist2D(PlayerPawn->GetActorLocation(), GetActorLocation()) > 3200.0f)
	{
		return;
	}

	// Aktif ateşe çok yaklaştıysa tutuşma kontrolü
	if (!bIsOnFire)
	{
		float NearestFire = MAX_FLT;
		for (TActorIterator<AFireActor> It(World); It; ++It)
		{
			if (!It->IsExtinguished())
			{
				NearestFire = FMath::Min(NearestFire, static_cast<float>(FVector::Dist2D(GetActorLocation(), It->GetActorLocation())));
			}
		}
		if (NearestFire < IgnitionDistanceCm && AFireMissionManager::ReserveAnimalFire(World))
		{
			IgniteAnimal();
		}
		else if (NearestFire < 550.0f)
		{
			// Yakın ısı ve duman sağlığı yavaşça azaltır. Yalnızca en yakın yangın sayılır, zarar üst üste binmez
			Health = FMath::Max(0.0f, Health - SmokeHeatDamagePerSec * DeltaTime);
		}
	}
	else
	{
		// Yanan hayvan sağlık kaybeder, sırtında belirgin alev titrer ve koşarken kuru bitki örtüsünü tutuşturur!
		Health = FMath::Max(0.0f, Health - BurningDamagePerSec * DeltaTime);
		if (BurnLight)
		{
			BurnLight->SetIntensity(36.0f + 16.0f * FMath::Sin(AnimTime * 12.0f));
		}
		if (BurnFlameCoreMesh)
		{
			BurnFlameCoreMesh->SetVisibility(true);
			const float Flicker = 0.34f + 0.14f * FMath::Sin(AnimTime * 16.0f);
			BurnFlameCoreMesh->SetRelativeScale3D(FVector(Flicker, Flicker, Flicker * 1.85f));
			BurnFlameCoreMesh->SetRelativeRotation(FRotator(FMath::Sin(AnimTime * 10.0f) * 14.0f, AnimTime * 120.0f, 0.0f));
		}

		BurnSpreadTimer -= DeltaTime;
		if (BurnSpreadTimer <= 0.0f)
		{
			BurnSpreadTimer = BurningSpreadInterval;
			for (TActorIterator<AWildfireWindController> WindIt(World); WindIt; ++WindIt)
			{
				if (WindIt->GetGroundMoistureAtLocation(GetActorLocation()) < 0.45f)
				{
					if (WindIt->IgniteWildfireSpot(GetActorLocation(), 55.0f))
					{
					}
				}
				break;
			}
		}
	}

	if (Health <= 0.0f)
	{
		HandleDeath();
	}
}

void AForestAnimalActor::UpdateProceduralAnimation(float DeltaTime)
{
	if (!BodyPivot) return;

	if (bUsingRealMesh)
	{
		UpdateRealAnimation(DeltaTime);
		return;
	}

	if (AIState == EForestAnimalAIState::Dead)
	{
		BodyPivot->SetRelativeRotation(FMath::RInterpTo(BodyPivot->GetRelativeRotation(), FRotator(0.0f, 0.0f, 90.0f), DeltaTime, 5.0f));
		BodyPivot->SetRelativeLocation(FMath::VInterpTo(BodyPivot->GetRelativeLocation(), FVector(0.0f, 0.0f, 22.0f), DeltaTime, 5.0f));
		return;
	}

	const bool bRunningState = (AIState == EForestAnimalAIState::Fleeing || AIState == EForestAnimalAIState::Panicking || AIState == EForestAnimalAIState::GuidedToSafety);
	const bool bMovingState = (bRunningState || AIState == EForestAnimalAIState::Wandering) && (CurrentMoveSpeed > 15.0f);

	const float TargetGaitBlend = bMovingState ? 1.0f : 0.0f;
	const float TargetRunBlend = (bMovingState && (bRunningState || CurrentMoveSpeed > WalkSpeed * 1.35f)) ? 1.0f : 0.0f;
	GaitBlendAlpha = FMath::FInterpTo(GaitBlendAlpha, TargetGaitBlend, DeltaTime, 7.5f);
	RunBlendAlpha = FMath::FInterpTo(RunBlendAlpha, TargetRunBlend, DeltaTime, 6.5f);

	AnimTime += DeltaTime * 2.4f;

	// Adım fazı gerçek hareket hızıyla senkronize ilerler (kayma/donma yapmaz!)
	const float StrideFreq = FMath::Lerp(6.2f, 13.8f, RunBlendAlpha);
	const float SpeedRatio = (WalkSpeed > 1.0f) ? FMath::Clamp(CurrentMoveSpeed / WalkSpeed, 0.45f, 3.0f) : 1.0f;
	GaitCyclePhase += DeltaTime * (bMovingState ? (StrideFreq * FMath::Sqrt(SpeedRatio)) : 2.0f);

	// 1. ORMAN KUŞU: 2 eklemli (omuz + kanat ucu) akıcı kanat çırpma ve süzülme
	if (Species == EForestAnimalSpecies::Bird)
	{
		const float FlapFreq = FMath::Lerp(1.05f, 1.85f, RunBlendAlpha);
		const float FlapPhase = GaitCyclePhase * FlapFreq;
		const float ShoulderFlap = FMath::Sin(FlapPhase) * FMath::Lerp(36.0f, 56.0f, RunBlendAlpha);
		const float TipLag = FMath::Sin(FlapPhase - 0.55f) * FMath::Lerp(24.0f, 38.0f, RunBlendAlpha);

		if (HipFL) HipFL->SetRelativeRotation(FRotator(0.0f, 0.0f, ShoulderFlap));
		if (HipFR) HipFR->SetRelativeRotation(FRotator(0.0f, 0.0f, -ShoulderFlap));
		if (KneeFL) KneeFL->SetRelativeRotation(FRotator(0.0f, 0.0f, TipLag));
		if (KneeFR) KneeFR->SetRelativeRotation(FRotator(0.0f, 0.0f, -TipLag));

		const float HoverZ = FMath::Sin(FlapPhase) * FMath::Lerp(14.0f, 22.0f, RunBlendAlpha);
		BodyPivot->SetRelativeLocation(FVector(0.0f, 0.0f, BaseBodyZ + HoverZ));
		BodyPivot->SetRelativeRotation(FRotator(FMath::Lerp(-4.0f, -15.0f, RunBlendAlpha), 0.0f, FMath::Sin(AnimTime * 0.8f) * 12.0f));
		if (TailPivot)
		{
			TailPivot->SetRelativeRotation(FRotator(FMath::Sin(FlapPhase) * 14.0f, 0.0f, 0.0f));
		}
		return;
	}

	// Yardımcı: bir bacağın kalça ve diz eklemini yumuşakça ayarla
	auto SetLegJoints = [&](USceneComponent* Hip, USceneComponent* Knee, float HipPitchDeg, float KneePitchDeg)
	{
		if (Hip)
		{
			Hip->SetRelativeRotation(FMath::RInterpTo(Hip->GetRelativeRotation(), FRotator(HipPitchDeg, 0.0f, 0.0f), DeltaTime, 18.0f));
		}
		if (Knee)
		{
			Knee->SetRelativeRotation(FMath::RInterpTo(Knee->GetRelativeRotation(), FRotator(KneePitchDeg, 0.0f, 0.0f), DeltaTime, 18.0f));
		}
	};

	// 2. OTLAMA / KURTARILMIŞ / SIKIŞMIŞ DURUŞ
	if (GaitBlendAlpha < 0.08f)
	{
		const float BreathZ = FMath::Sin(AnimTime * 1.1f) * 1.4f;
		BodyPivot->SetRelativeLocation(FMath::VInterpTo(BodyPivot->GetRelativeLocation(), FVector(0.0f, 0.0f, BaseBodyZ + BreathZ), DeltaTime, 7.0f));
		BodyPivot->SetRelativeRotation(FMath::RInterpTo(BodyPivot->GetRelativeRotation(), FRotator::ZeroRotator, DeltaTime, 7.0f));

		if (AIState == EForestAnimalAIState::Trapped)
		{
			// Sıkışmış hayvan tedirgin şekilde ön ayağını yere vurur ve etrafına bakar
			const float PawSwing = FMath::Max(0.0f, FMath::Sin(AnimTime * 2.8f)) * 28.0f;
			SetLegJoints(HipFL, KneeFL, PawSwing, -PawSwing * 1.1f);
			SetLegJoints(HipFR, KneeFR, 0.0f, 0.0f);
			SetLegJoints(HipBL, KneeBL, 0.0f, 0.0f);
			SetLegJoints(HipBR, KneeBR, 0.0f, 0.0f);

			if (NeckPivot)
			{
				const FRotator PanicLook = BaseNeckRot + FRotator(14.0f, FMath::Sin(AnimTime * 2.4f) * 34.0f, 0.0f);
				NeckPivot->SetRelativeRotation(FMath::RInterpTo(NeckPivot->GetRelativeRotation(), PanicLook, DeltaTime, 8.0f));
			}
		}
		else
		{
			SetLegJoints(HipFL, KneeFL, 0.0f, 0.0f);
			SetLegJoints(HipFR, KneeFR, 0.0f, 0.0f);
			SetLegJoints(HipBL, KneeBL, 0.0f, 0.0f);
			SetLegJoints(HipBR, KneeBR, 0.0f, 0.0f);

			if (NeckPivot)
			{
				// Otlama: boyun aşağı eğilir ve hafifçe çimen yer
				const float GrazeDip = (AIState == EForestAnimalAIState::Grazing) ? (-44.0f + FMath::Sin(AnimTime * 1.6f) * 6.0f) : (FMath::Sin(AnimTime) * 4.0f);
				const FRotator TargetNeck = BaseNeckRot + FRotator(GrazeDip, FMath::Sin(AnimTime * 0.6f) * 10.0f, 0.0f);
				NeckPivot->SetRelativeRotation(FMath::RInterpTo(NeckPivot->GetRelativeRotation(), TargetNeck, DeltaTime, 5.0f));
			}
		}

		if (TailPivot)
		{
			TailPivot->SetRelativeRotation(FRotator(0.0f, FMath::Sin(AnimTime * 1.8f) * 20.0f, 0.0f));
		}
		return;
	}

	// 3. TAVŞAN: Gerçekçi zıplama (walk hop & fast sprint bound)
	if (Species == EForestAnimalSpecies::Rabbit)
	{
		const float HopSin = FMath::Sin(GaitCyclePhase);
		const float HopAir = FMath::Max(0.0f, HopSin);
		const float HopHeight = HopAir * FMath::Lerp(16.0f, 38.0f, RunBlendAlpha) * GaitBlendAlpha;
		const float HopPitch = FMath::Cos(GaitCyclePhase) * FMath::Lerp(14.0f, 28.0f, RunBlendAlpha) * GaitBlendAlpha;

		BodyPivot->SetRelativeLocation(FVector(0.0f, 0.0f, BaseBodyZ + HopHeight));
		BodyPivot->SetRelativeRotation(FRotator(HopPitch, 0.0f, 0.0f));

		const float FrontHip = FMath::Sin(GaitCyclePhase + 0.35f) * FMath::Lerp(34.0f, 54.0f, RunBlendAlpha);
		const float FrontKnee = -FMath::Max(0.0f, -FMath::Sin(GaitCyclePhase)) * FMath::Lerp(28.0f, 45.0f, RunBlendAlpha);
		const float BackHip = -FMath::Sin(GaitCyclePhase) * FMath::Lerp(42.0f, 68.0f, RunBlendAlpha);
		const float BackKnee = FMath::Max(0.0f, HopSin) * FMath::Lerp(35.0f, 58.0f, RunBlendAlpha);

		SetLegJoints(HipFL, KneeFL, FrontHip, FrontKnee);
		SetLegJoints(HipFR, KneeFR, FrontHip, FrontKnee);
		SetLegJoints(HipBL, KneeBL, BackHip, BackKnee);
		SetLegJoints(HipBR, KneeBR, BackHip, BackKnee);

		if (NeckPivot)
		{
			NeckPivot->SetRelativeRotation(BaseNeckRot + FRotator(-HopPitch * 0.45f, 0.0f, 0.0f));
		}
		if (TailPivot)
		{
			TailPivot->SetRelativeRotation(FRotator(HopAir * 22.0f, 0.0f, 0.0f));
		}
		return;
	}

	// 4. GEYİK & TİLKİ: Belirgin 4 ayaklı YÜRÜYÜŞ (çapraz tırıs) <-> KOŞMA (dörtnala gallop) + Diz Bükülmesi!
	// Yürüyüş fazları: FL=0, BR=0.25, FR=PI, BL=PI+0.25 (çapraz adım)
	// Dörtnala koşu fazları: FL=0, FR=0.35, BL=PI, BR=PI+0.35 (önler birlikte, arkalar birlikte güçlü itiş!)
	const float WalkFL = GaitCyclePhase;
	const float WalkFR = GaitCyclePhase + PI;
	const float WalkBL = GaitCyclePhase + PI + 0.30f;
	const float WalkBR = GaitCyclePhase + 0.30f;

	const float RunFL = GaitCyclePhase;
	const float RunFR = GaitCyclePhase + 0.42f;
	const float RunBL = GaitCyclePhase + PI;
	const float RunBR = GaitCyclePhase + PI + 0.42f;

	const float HipAmp = FMath::Lerp(28.0f, 54.0f, RunBlendAlpha) * GaitBlendAlpha;
	const float KneeAmp = FMath::Lerp(34.0f, 64.0f, RunBlendAlpha) * GaitBlendAlpha;

	auto EvalQuadLeg = [&](float WalkPh, float RunPh, bool bFrontLeg, USceneComponent* Hip, USceneComponent* Knee)
	{
		const float HipWalk = FMath::Sin(WalkPh);
		const float HipRun = FMath::Sin(RunPh);
		const float HipVal = FMath::Lerp(HipWalk, HipRun, RunBlendAlpha);

		// Bacak ileri savrulurken (lift phase) diz bükülür; yere basarken düzleşir
		const float LiftWalk = FMath::Max(0.0f, FMath::Cos(WalkPh));
		const float LiftRun = FMath::Max(0.0f, FMath::Cos(RunPh));
		const float LiftVal = FMath::Lerp(LiftWalk, LiftRun, RunBlendAlpha);

		const float HipDeg = HipVal * HipAmp;
		// Ön bacak diz geriye (-), arka bacak diz ileriye (+) bükülür
		const float KneeDeg = (bFrontLeg ? -1.0f : 0.85f) * LiftVal * KneeAmp;
		SetLegJoints(Hip, Knee, HipDeg, KneeDeg);
	};

	EvalQuadLeg(WalkFL, RunFL, true,  HipFL, KneeFL);
	EvalQuadLeg(WalkFR, RunFR, true,  HipFR, KneeFR);
	EvalQuadLeg(WalkBL, RunBL, false, HipBL, KneeBL);
	EvalQuadLeg(WalkBR, RunBR, false, HipBR, KneeBR);

	// Gövde dikey sekmesi (yürüyüşte hafif ritmik sekme, koşuda güçlü dörtnala yaylanma + omurga eğimi)
	const float WalkBounce = FMath::Abs(FMath::Sin(GaitCyclePhase)) * 5.0f;
	const float RunBounce = FMath::Max(0.0f, FMath::Sin(GaitCyclePhase - 0.3f)) * 18.0f;
	const float BounceZ = FMath::Lerp(WalkBounce, RunBounce, RunBlendAlpha) * GaitBlendAlpha;

	const float BodyPitch = FMath::Lerp(FMath::Sin(GaitCyclePhase * 2.0f) * 3.0f, FMath::Cos(GaitCyclePhase) * 14.0f, RunBlendAlpha) * GaitBlendAlpha;
	const float BodyRoll = FMath::Sin(GaitCyclePhase) * FMath::Lerp(3.2f, 5.5f, RunBlendAlpha) * GaitBlendAlpha;

	BodyPivot->SetRelativeLocation(FVector(0.0f, 0.0f, BaseBodyZ + BounceZ));
	BodyPivot->SetRelativeRotation(FRotator(BodyPitch, 0.0f, BodyRoll));

	// Boyun / Baş dengeleme ve panik hareketi
	if (NeckPivot)
	{
		const float HeadBobPitch = -BodyPitch * 0.55f + FMath::Sin(GaitCyclePhase * 2.0f) * FMath::Lerp(4.0f, 8.0f, RunBlendAlpha);
		const float ForwardLean = FMath::Lerp(0.0f, -12.0f, RunBlendAlpha);
		const float HeadYaw = FMath::Sin(GaitCyclePhase * 0.5f) * FMath::Lerp(6.0f, 14.0f, RunBlendAlpha);
		const FRotator TargetNeck = BaseNeckRot + FRotator(HeadBobPitch + ForwardLean, HeadYaw, 0.0f);
		NeckPivot->SetRelativeRotation(FMath::RInterpTo(NeckPivot->GetRelativeRotation(), TargetNeck, DeltaTime, 12.0f));
	}

	// Kuyruk salınımı
	if (TailPivot)
	{
		const float TailPitch = FMath::Lerp(4.0f, 24.0f, RunBlendAlpha) + FMath::Sin(GaitCyclePhase * 2.0f) * 10.0f;
		const float TailYaw = FMath::Sin(GaitCyclePhase) * FMath::Lerp(16.0f, 28.0f, RunBlendAlpha);
		TailPivot->SetRelativeRotation(FRotator(TailPitch, TailYaw, 0.0f));
	}
}

void AForestAnimalActor::ReceiveHerdingSignal(const FVector& SignalOrigin, const FVector& SafeTargetLoc)
{
	if (AIState == EForestAnimalAIState::Dead || AIState == EForestAnimalAIState::Rescued)
	{
		return;
	}

	GuidedTarget = SafeTargetLoc;
	GuidedTimer = 9.0f;
	AIState = EForestAnimalAIState::GuidedToSafety;
	MoveDirection = (GuidedTarget - GetActorLocation()).GetSafeNormal2D();
}

void AForestAnimalActor::IgniteAnimal()
{
	if (bIsOnFire || AIState == EForestAnimalAIState::Dead || AIState == EForestAnimalAIState::Rescued)
	{
		return;
	}

	bIsOnFire = true;
	BurnIntensity = 100.0f;
	AIState = EForestAnimalAIState::Panicking;

	if (BurnFlameNiagara)
	{
		BurnFlameNiagara->Activate(true);
	}
	if (BurnSparksNiagara)
	{
		BurnSparksNiagara->Activate(true);
	}
	if (BurnFlameCoreMesh)
	{
		BurnFlameCoreMesh->SetVisibility(true);
	}
	if (BurnLight)
	{
		BurnLight->SetIntensity(42.0f);
	}
	if (USoundWave* PanicSnd = UFireAudioHelper::GetAnimalCallSound(static_cast<int32>(Species)))
	{
		UGameplayStatics::PlaySoundAtLocation(this, PanicSnd, GetActorLocation(), 1.0f * UFireAudioHelper::GetEffectiveVolume(), 1.1f);
	}
}

bool AForestAnimalActor::ExtinguishAnimalFire(float Power, float DeltaTime)
{
	if (!bIsOnFire) return false;

	BurnIntensity = FMath::Max(0.0f, BurnIntensity - Power * 1.4f * DeltaTime);
	if (BurnIntensity <= 0.0f)
	{
		bIsOnFire = false;
		if (BurnFlameNiagara) BurnFlameNiagara->Deactivate();
		if (BurnSparksNiagara) BurnSparksNiagara->Deactivate();
		if (BurnFlameCoreMesh) BurnFlameCoreMesh->SetVisibility(false);
		if (BurnLight) BurnLight->SetIntensity(0.0f);

		if (GetWorld())
		{
			UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetFireExtinguishedSound(), GetActorLocation(), 0.85f * UFireAudioHelper::GetEffectiveVolume());
			for (TActorIterator<AFireMissionManager> It(GetWorld()); It; ++It)
			{
				It->TotalScore += 100;
				break;
			}
		}
		return true;
	}
	return false;
}

void AForestAnimalActor::HandleRescued()
{
	if (AIState == EForestAnimalAIState::Rescued) return;
	AIState = EForestAnimalAIState::Rescued;
	bIsOnFire = false;
	if (BurnFlameNiagara) BurnFlameNiagara->Deactivate();
	if (BurnSparksNiagara) BurnSparksNiagara->Deactivate();
	if (BurnFlameCoreMesh) BurnFlameCoreMesh->SetVisibility(false);
	if (BurnLight) BurnLight->SetIntensity(0.0f);

	if (GetWorld())
	{
		for (TActorIterator<AFireMissionManager> It(GetWorld()); It; ++It)
		{
			It->RescuedForestAnimals++;
			It->TotalScore += 150;
			break;
		}
	}
}

void AForestAnimalActor::HandleDeath()
{
	if (AIState == EForestAnimalAIState::Dead) return;
	AIState = EForestAnimalAIState::Dead;
	bIsOnFire = false;
	if (BurnFlameNiagara) BurnFlameNiagara->Deactivate();
	if (BurnSparksNiagara) BurnSparksNiagara->Deactivate();
	if (BurnFlameCoreMesh) BurnFlameCoreMesh->SetVisibility(false);
	if (BurnLight) BurnLight->SetIntensity(0.0f);

	if (GetWorld())
	{
		for (TActorIterator<AFireMissionManager> It(GetWorld()); It; ++It)
		{
			It->LostForestAnimals++;
			It->TotalScore = FMath::Max(0, It->TotalScore - 100);
			break;
		}
	}
}

FString AForestAnimalActor::GetSpeciesDisplayName() const
{
	switch (Species)
	{
	case EForestAnimalSpecies::Deer:   return TEXT("Geyik");
	case EForestAnimalSpecies::Fox:    return TEXT("Tilki");
	case EForestAnimalSpecies::Rabbit: return bUsingRealMesh ? TEXT("Yavru Geyik") : TEXT("Tavşan");
	case EForestAnimalSpecies::Bird:   return TEXT("Orman Kuşu");
	default:                           return TEXT("Hayvan");
	}
}

FString AForestAnimalActor::GetStateDisplayName() const
{
	switch (AIState)
	{
	case EForestAnimalAIState::Grazing:        return TEXT("Otluyor");
	case EForestAnimalAIState::Wandering:      return TEXT("Dolaşıyor");
	case EForestAnimalAIState::Panicking:      return TEXT("PANİK!");
	case EForestAnimalAIState::Fleeing:        return TEXT("Kaçıyor");
	case EForestAnimalAIState::Trapped:        return TEXT("SIKIŞTI!");
	case EForestAnimalAIState::GuidedToSafety: return TEXT("Yönlendiriliyor");
	case EForestAnimalAIState::Rescued:        return TEXT("KURTARILDI");
	case EForestAnimalAIState::Dead:           return TEXT("Kaybedildi");
	default:                                   return TEXT("Aktif");
	}
}
