// Copyright Epic Games, Inc. All Rights Reserved.

#include "TelescopicLadderActor.h"
#include "FirefighterCharacter.h"
#include "FireTruckVehicle.h"
#include "RescueCatActor.h"
#include "FireAudioHelper.h"
#include "FireHintSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"
#include "DrawDebugHelpers.h"
#include "EngineUtils.h"

ATelescopicLadderActor::ATelescopicLadderActor()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	LadderPivot = CreateDefaultSubobject<USceneComponent>(TEXT("LadderPivot"));
	LadderPivot->SetupAttachment(RootComponent);
	LadderPivot->SetRelativeLocation(FVector(0.0f, 0.0f, 80.0f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ChromeMat(TEXT("/Game/FireSimulation/Models/M_SteelChrome.M_SteelChrome"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> YellowMat(TEXT("/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow"));
	UStaticMesh* CubeMesh = CubeFinder.Succeeded() ? CubeFinder.Object : nullptr;

	BaseRailLeft = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BaseRailLeft"));
	BaseRailLeft->SetupAttachment(LadderPivot);
	if (CubeMesh) BaseRailLeft->SetStaticMesh(CubeMesh);
	if (ChromeMat.Succeeded()) BaseRailLeft->SetMaterial(0, ChromeMat.Object);
	BaseRailLeft->SetCollisionProfileName(TEXT("NoCollision"));

	BaseRailRight = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BaseRailRight"));
	BaseRailRight->SetupAttachment(LadderPivot);
	if (CubeMesh) BaseRailRight->SetStaticMesh(CubeMesh);
	if (ChromeMat.Succeeded()) BaseRailRight->SetMaterial(0, ChromeMat.Object);
	BaseRailRight->SetCollisionProfileName(TEXT("NoCollision"));

	ExtensionSection = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ExtensionSection"));
	ExtensionSection->SetupAttachment(LadderPivot);
	if (CubeMesh) ExtensionSection->SetStaticMesh(CubeMesh);
	if (YellowMat.Succeeded()) ExtensionSection->SetMaterial(0, YellowMat.Object);
	ExtensionSection->SetCollisionProfileName(TEXT("NoCollision"));

	UpdateLadderGeometry();
}

FVector ATelescopicLadderActor::GetLadderTipWorldLocation() const
{
	const float CurrentLen = FMath::Lerp(MinLengthCm, MaxLengthCm, ExtensionAlpha);
	return LadderPivot->GetComponentLocation() + LadderPivot->GetForwardVector() * CurrentLen;
}

void ATelescopicLadderActor::UpdateLadderGeometry()
{
	LadderPivot->SetRelativeRotation(FRotator(LadderPitchDegrees, 0.0f, 0.0f));

	const float BaseLen = MinLengthCm;
	const float ExtLen = FMath::Lerp(MinLengthCm, MaxLengthCm, ExtensionAlpha);

	BaseRailLeft->SetRelativeLocation(FVector(BaseLen * 0.5f, -34.0f, 0.0f));
	BaseRailLeft->SetRelativeScale3D(FVector(BaseLen / 100.0f, 0.09f, 0.16f));

	BaseRailRight->SetRelativeLocation(FVector(BaseLen * 0.5f, 34.0f, 0.0f));
	BaseRailRight->SetRelativeScale3D(FVector(BaseLen / 100.0f, 0.09f, 0.16f));

	ExtensionSection->SetRelativeLocation(FVector(ExtLen * 0.5f, 0.0f, 4.0f));
	ExtensionSection->SetRelativeScale3D(FVector(ExtLen / 100.0f, 0.56f, 0.07f));
}

void ATelescopicLadderActor::StartClimbing(AFirefighterCharacter* Player)
{
	if (!Player || !bPlacementStable) return;
	ActivePlayer = Player;
	LadderState = ELadderState::Climbing;
	ClimbAlpha = 0.08f;
	if (Player->GetCharacterMovement())
	{
		Player->GetCharacterMovement()->DisableMovement();
		Player->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	}
	Player->SetActorEnableCollision(false);
}

void ATelescopicLadderActor::StopClimbing()
{
	if (ActivePlayer)
	{
		ActivePlayer->SetActorEnableCollision(true);
		if (ActivePlayer->GetCharacterMovement())
		{
			ActivePlayer->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		}
		const FVector GroundExit = GetActorLocation() - GetActorForwardVector() * 140.0f + FVector(0.0f, 0.0f, 96.0f);
		ActivePlayer->SetActorLocation(GroundExit, false, nullptr, ETeleportType::TeleportPhysics);
	}
	LadderState = ELadderState::PlacedReady;
	ActivePlayer = nullptr;
}

void ATelescopicLadderActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!GetWorld()) return;

	AFireTruckVehicle* Truck = nullptr;
	for (TActorIterator<AFireTruckVehicle> It(GetWorld()); It; ++It)
	{
		Truck = *It;
		break;
	}

	for (TActorIterator<ARescueCatActor> CatIt(GetWorld()); CatIt; ++CatIt)
	{
		if (CatIt->CatState == ECatRescueState::ScaredOnBranch || CatIt->CatState == ECatRescueState::CalmedReady)
		{
			TargetBranchLocation = CatIt->GetActorLocation();
		}
		break;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	AFirefighterCharacter* Player = Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));
	if (!PC || !Player) return;

	// ---- 1. ARAÇ ÜZERİNDE TAŞIMA RAFI ----
	if (LadderState == ELadderState::MountedOnTruck)
	{
		if (Truck)
		{
			SetActorLocationAndRotation(Truck->GetActorLocation() + FVector(0.0f, 0.0f, 165.0f), Truck->GetActorRotation());
			LadderPitchDegrees = 3.0f;
			ExtensionAlpha = 0.0f;
			UpdateLadderGeometry();
		}

		if (Truck && Truck->bIsDriven) return;

		if (FVector::Dist2D(Player->GetActorLocation(), GetActorLocation()) < 540.0f)
		{
			if (GEngine)
			{
				UFireHintSubsystem::Show(this, 161, 0.15f, FColor::Yellow,
					TEXT("🪜 [ARAÇ MERDİVENİ] Merdiveni araçtan indirip taşımak için [K] tuşuna basın!"));
			}
			if (PC->WasInputKeyJustPressed(EKeys::K))
			{
				ActivePlayer = Player;
				LadderState = ELadderState::CarriedByPlayer;
				UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetStructureCreakSound(), GetActorLocation(), 0.6f);
			}
		}
		return;
	}

	// ---- 2. ELDE TAŞIMA + HAYALET ÖNİZLEME (GHOST PREVIEW) + STABİLİTE KONTROLÜ ----
	if (LadderState == ELadderState::CarriedByPlayer && ActivePlayer)
	{
		// Oyuncu taşırken merdiven elinde hafif eğik durur
		const FVector CarryPos = ActivePlayer->GetActorLocation() + ActivePlayer->GetActorRightVector() * 48.0f + FVector(0.0f, 0.0f, 20.0f);
		SetActorLocationAndRotation(CarryPos, ActivePlayer->GetActorRotation());
		LadderPitchDegrees = 18.0f;
		ExtensionAlpha = 0.0f;
		UpdateLadderGeometry();

		// Hedef yerleştirme noktası (oyuncunun 160 cm önünde yerde)
		const FVector PlaceBase = ActivePlayer->GetActorLocation() + ActivePlayer->GetActorForwardVector() * 160.0f;
		const FVector GroundBase(PlaceBase.X, PlaceBase.Y, 10.0f);
		const FVector ToBranch = TargetBranchLocation - (GroundBase + FVector(0.0f, 0.0f, 80.0f));
		const float DistToBranch2D = FVector::Dist2D(GroundBase, TargetBranchLocation);
		const float NeededLen = ToBranch.Size();
		const float IdealPitch = FMath::Clamp(ToBranch.Rotation().Pitch, 20.0f, 76.0f);

		// Stabilite kriteri: ağaca 180..750 cm mesafede ve güvenli açı (28°..74°)
		bPlacementStable = (DistToBranch2D >= 150.0f && DistToBranch2D <= 780.0f && IdealPitch >= 26.0f && IdealPitch <= 75.0f && NeededLen <= MaxLengthCm);

		// Hayalet Önizleme (Ghost Preview — Yeşil=Stabil, Kırmızı=Uygun Değil)
		const FColor GhostCol = bPlacementStable ? FColor(40, 245, 110) : FColor(255, 65, 55);
		const FVector GhostStart = GroundBase + FVector(0.0f, 0.0f, 60.0f);
		const FVector GhostEnd = bPlacementStable ? TargetBranchLocation : (GhostStart + ActivePlayer->GetActorForwardVector() * 450.0f + FVector(0.0f, 0.0f, 360.0f));
		DrawDebugLine(GetWorld(), GhostStart + FVector(0, -30, 0), GhostEnd + FVector(0, -30, 0), GhostCol, false, 0.05f, 0, 5.0f);
		DrawDebugLine(GetWorld(), GhostStart + FVector(0, 30, 0), GhostEnd + FVector(0, 30, 0), GhostCol, false, 0.05f, 0, 5.0f);
		DrawDebugSphere(GetWorld(), GhostEnd, 28.0f, 8, GhostCol, false, 0.05f, 0, 2.0f);

		if (GEngine)
		{
			const FString Msg = bPlacementStable
				? FString::Printf(TEXT("✅ [MERDİVEN STABİL — Açı: %.0f°] Ağaca yerleştirmek için [K] tuşuna basın!"), IdealPitch)
				: TEXT("❌ [YERLEŞTİRİLEMEZ] Merdiveni yerleştirmek için kedinin olduğu dev ağaca yaklaşın (2–7m)!");
			UFireHintSubsystem::Show(this, 161, 0.15f, bPlacementStable ? FColor::Emerald : FColor::Red, Msg);
		}

		if (PC->WasInputKeyJustPressed(EKeys::K))
		{
			if (bPlacementStable)
			{
				SetActorLocation(GroundBase);
				SetActorRotation(FRotator(0.0f, ToBranch.GetSafeNormal2D().Rotation().Yaw, 0.0f));
				LadderPitchDegrees = IdealPitch;
				ExtensionAlpha = FMath::Clamp((NeededLen - MinLengthCm) / FMath::Max(1.0f, MaxLengthCm - MinLengthCm), 0.25f, 1.0f);
				LadderState = ELadderState::PlacedReady;
				UpdateLadderGeometry();
				UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetStructureCreakSound(), GroundBase, 0.8f);
			}
			else if (GEngine)
			{
				UFireHintSubsystem::Show(this, 163, 2.0f, FColor::Red, TEXT("❌ Merdiven bu konumda stabil değil! Ağaca biraz daha yaklaşın."));
			}
		}
		return;
	}

	// ---- 3. YERLEŞTİRİLMİŞ & TIRMANMAYA HAZIR ----
	if (LadderState == ELadderState::PlacedReady)
	{
		if (FVector::Dist2D(Player->GetActorLocation(), GetActorLocation()) < 340.0f)
		{
			if (GEngine)
			{
				UFireHintSubsystem::Show(this, 161, 0.15f, FColor::Emerald,
					TEXT("🪜 [MERDİVEN SABİT] [F] Tırman  |  [K] Merdiveni Tekrar Eline Al"));
			}
			if (PC->WasInputKeyJustPressed(EKeys::F))
			{
				StartClimbing(Player);
			}
			else if (PC->WasInputKeyJustPressed(EKeys::K))
			{
				ActivePlayer = Player;
				LadderState = ELadderState::CarriedByPlayer;
			}
		}
		return;
	}

	// ---- 4. MERDİVENDE TIRMANMA (W: YUKARI, S: AŞAĞI, F: İN) ----
	if (LadderState == ELadderState::Climbing && ActivePlayer)
	{
		float ClimbInput = 0.0f;
		if (PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::Up)) ClimbInput += 1.0f;
		if (PC->IsInputKeyDown(EKeys::S) || PC->IsInputKeyDown(EKeys::Down)) ClimbInput -= 1.0f;

		ClimbAlpha = FMath::Clamp(ClimbAlpha + ClimbInput * 0.36f * DeltaTime, 0.02f, 0.98f);

		const float CurrentLen = FMath::Lerp(MinLengthCm, MaxLengthCm, ExtensionAlpha);
		const FVector PosOnLadder = LadderPivot->GetComponentLocation()
			+ LadderPivot->GetForwardVector() * (CurrentLen * ClimbAlpha)
			+ LadderPivot->GetUpVector() * 58.0f;

		ActivePlayer->SetActorLocation(PosOnLadder, false, nullptr, ETeleportType::TeleportPhysics);
		ActivePlayer->SetActorRotation(FRotator(0.0f, GetActorRotation().Yaw, 0.0f));

		if (GEngine)
		{
			UFireHintSubsystem::Show(this, 161, 0.15f, FColor::Cyan,
				FString::Printf(TEXT("🪜 [MERDİVENDE] Yükseklik: %%%.0f | [W] Yukarı | [S] Aşağı | [E] Kediyi Al | [F] İniş"), ClimbAlpha * 100.0f));
		}

		if ((ClimbAlpha <= 0.04f && ClimbInput < 0.0f) || PC->WasInputKeyJustPressed(EKeys::F))
		{
			StopClimbing();
		}
	}
}
