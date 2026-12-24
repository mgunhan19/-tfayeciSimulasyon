// Copyright Epic Games, Inc. All Rights Reserved.

#include "KavisliYolActor.h"
#include "Components/PointLightComponent.h"
#include "Components/SplineComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Asfalt parçalarının boyu (cm): viraj ne kadar keskinse o kadar kısa olmalı */
	constexpr float AsfaltAdimi = 400.0f;
	constexpr float AsfaltKalinligi = 14.0f;
	/** Yolun üst yüzeyi mevcut caddeyle aynı yüksekliktedir */
	constexpr float YolUstZ = 1.0f;
	constexpr float ZeminUstZ = -12.0f;
}

AKavisliYolActor::AKavisliYolActor()
{
	PrimaryActorTick.bCanEverTick = false;

	Kok = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));
	RootComponent = Kok;

	Yol = CreateDefaultSubobject<USplineComponent>(TEXT("Yol"));
	Yol->SetupAttachment(Kok);

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Asfalt(TEXT("/Game/Factory_Pack_V1/Materials/Instance/MI_Asphalt_2_Inst.MI_Asphalt_2_Inst"));
	if (Asfalt.Succeeded()) AsfaltMalzeme = Asfalt.Object;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Cim(TEXT("/Game/Factory_Pack_V1/Materials/Instance/MI_Grass_1_Inst.MI_Grass_1_Inst"));
	if (Cim.Succeeded()) ZeminMalzeme = Cim.Object;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Cizgi(TEXT("/Game/FireSimulation/Environment/FBX/paintWhite.paintWhite"));
	if (Cizgi.Succeeded()) CizgiMalzeme = Cizgi.Object;
}

void AKavisliYolActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	YoluUret();
}

void AKavisliYolActor::PostRegisterAllComponents()
{
	Super::PostRegisterAllComponents();

	// Harita editörde açılınca yol hemen görünsün; oyunda BeginPlay üretir
	const UWorld* World = GetWorld();
	if (World && World->WorldType == EWorldType::Editor && Parcalar.Num() == 0 && !IsTemplate())
	{
		YoluUret();
	}
}

void AKavisliYolActor::BeginPlay()
{
	Super::BeginPlay();
	if (Parcalar.Num() == 0)
	{
		YoluUret();
	}
}

UStaticMeshComponent* AKavisliYolActor::ParcaEkle(UStaticMesh* Model, UMaterialInterface* Malzeme, const FTransform& Yer, bool bCarpisma)
{
	if (!Model)
	{
		return nullptr;
	}
	UStaticMeshComponent* Parca = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient | RF_DuplicateTransient | RF_TextExportTransient);
	Parca->SetMobility(EComponentMobility::Movable);
	Parca->SetStaticMesh(Model);
	if (Malzeme)
	{
		Parca->SetMaterial(0, Malzeme);
	}
	Parca->SetupAttachment(Kok);
	Parca->SetCollisionProfileName(bCarpisma ? TEXT("BlockAll") : TEXT("NoCollision"));
	Parca->SetWorldTransform(Yer);
	Parca->RegisterComponent();
	Parcalar.Add(Parca);
	return Parca;
}

bool AKavisliYolActor::YerBosMu(const FVector& Nokta, float YolaUzaklik) const
{
	// İstasyonun ve caddenin çevresi boş kalır
	const FVector Bas = Noktalar[0];
	const FVector Son = Noktalar.Last();
	if (Nokta.X < Bas.X + 300.0f && FMath::Abs(Nokta.Y - Bas.Y) < 1500.0f)
	{
		return false;
	}
	if (Nokta.X > Son.X - 600.0f)
	{
		return false;
	}
	const FVector EnYakin = Yol->FindLocationClosestToWorldLocation(Nokta, ESplineCoordinateSpace::World);
	return FVector::Dist2D(EnYakin, Nokta) >= YolaUzaklik;
}

void AKavisliYolActor::YoluUret()
{
	if (bUretiliyor || !GetWorld() || IsTemplate())
	{
		return;
	}
	TGuardValue<bool> Koruma(bUretiliyor, true);

	for (USceneComponent* Eski : Parcalar)
	{
		if (Eski)
		{
			Eski->DestroyComponent();
		}
	}
	Parcalar.Reset();

	if (Noktalar.Num() < 2)
	{
		return;
	}

	// 1. Yol eğrisi: iki uçta +X yönüne düzleşir (istasyon kapısı ve cadde +X yönüne bakar)
	Yol->ClearSplinePoints(false);
	for (const FVector& N : Noktalar)
	{
		Yol->AddSplinePoint(N, ESplineCoordinateSpace::World, false);
	}
	Yol->UpdateSpline();
	const int32 SonIdx = Noktalar.Num() - 1;
	const float Teget0 = FVector::Dist(Noktalar[0], Noktalar[1]);
	const float Teget1 = FVector::Dist(Noktalar[SonIdx - 1], Noktalar[SonIdx]);
	Yol->SetTangentAtSplinePoint(0, FVector(Teget0, 0.0f, 0.0f), ESplineCoordinateSpace::World, false);
	Yol->SetTangentAtSplinePoint(SonIdx, FVector(Teget1, 0.0f, 0.0f), ESplineCoordinateSpace::World, true);

	UStaticMesh* Kup = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	const float Uzunluk = Yol->GetSplineLength();
	const auto Konum = [this](float D) { return Yol->GetLocationAtDistanceAlongSpline(D, ESplineCoordinateSpace::World); };
	const auto Yon = [this](float D) { return Yol->GetDirectionAtDistanceAlongSpline(D, ESplineCoordinateSpace::World).GetSafeNormal2D(); };
	const auto Sag = [](const FVector& Ileri) { return FVector(-Ileri.Y, Ileri.X, 0.0f); };

	// 2. Arazi
	ParcaEkle(Kup, ZeminMalzeme, FTransform(FRotator::ZeroRotator,
		FVector(ZeminMerkezi.X, ZeminMerkezi.Y, ZeminUstZ - 10.0f),
		FVector(ZeminBoyutu.X / 100.0f, ZeminBoyutu.Y / 100.0f, 0.2f)), true);

	// 3. Asfalt, orta şerit ve kenar çizgileri
	const int32 Adet = FMath::Max(1, FMath::CeilToInt(Uzunluk / AsfaltAdimi));
	const float Adim = Uzunluk / Adet;
	for (int32 i = 0; i < Adet; ++i)
	{
		const FVector A = Konum(i * Adim);
		const FVector B = Konum((i + 1) * Adim);
		const FVector Ileri = (B - A).GetSafeNormal2D();
		const FVector Orta = (A + B) * 0.5f;
		const FRotator Don = Ileri.Rotation();

		// Virajın dış kenarında boşluk kalmasın: parça, dönüş açısı kadar uzar
		const float Donus = FMath::Acos(FMath::Clamp(FVector::DotProduct(Yon(i * Adim), Yon(FMath::Min(Uzunluk, (i + 1) * Adim))), -1.0f, 1.0f));
		const float Boy = FVector::Dist2D(A, B) + 20.0f + YolGenisligi * FMath::Tan(Donus * 0.5f);
		const float UstZ = YolUstZ - ((i % 2) ? 0.35f : 0.0f); // Üst üste binen uçlar titremesin
		ParcaEkle(Kup, AsfaltMalzeme, FTransform(Don,
			FVector(Orta.X, Orta.Y, UstZ - AsfaltKalinligi * 0.5f),
			FVector(Boy / 100.0f, YolGenisligi / 100.0f, AsfaltKalinligi / 100.0f)), true);

		if (i % 2 == 0)
		{
			ParcaEkle(Kup, CizgiMalzeme, FTransform(Don, FVector(Orta.X, Orta.Y, YolUstZ + 0.4f), FVector(2.2f, 0.14f, 0.01f)), false);
		}
		for (const float Taraf : { -1.0f, 1.0f })
		{
			const FVector KenarA = A + Sag(Yon(i * Adim)) * Taraf * (YolGenisligi * 0.5f - 30.0f);
			const FVector KenarB = B + Sag(Yon(FMath::Min(Uzunluk, (i + 1) * Adim))) * Taraf * (YolGenisligi * 0.5f - 30.0f);
			const FVector KOrta = (KenarA + KenarB) * 0.5f;
			ParcaEkle(Kup, CizgiMalzeme, FTransform((KenarB - KenarA).GetSafeNormal2D().Rotation(),
				FVector(KOrta.X, KOrta.Y, YolUstZ + 0.4f), FVector((FVector::Dist2D(KenarA, KenarB) + 4.0f) / 100.0f, 0.1f, 0.01f)), false);
		}
	}

	// 4. Korkuluk: iki yanda kesintisiz, kestirmeden gidilemez
	if (KorkulukModeli)
	{
		const FBox Kutu = KorkulukModeli->GetBoundingBox();
		const FVector Olcu = Kutu.GetSize();
		const bool bUzunX = Olcu.X >= Olcu.Y;
		const float Boy = FMath::Max(100.0f, bUzunX ? Olcu.X : Olcu.Y);
		const float KenarUzakligi = YolGenisligi * 0.5f + 90.0f;
		for (const float Taraf : { -1.0f, 1.0f })
		{
			for (float D = 500.0f; D + Boy < Uzunluk - 300.0f; D += Boy)
			{
				const FVector A = Konum(D) + Sag(Yon(D)) * Taraf * KenarUzakligi;
				const FVector B = Konum(D + Boy) + Sag(Yon(D + Boy)) * Taraf * KenarUzakligi;
				const FVector Orta = (A + B) * 0.5f;
				const FRotator Don(0.0f, (B - A).GetSafeNormal2D().Rotation().Yaw + (bUzunX ? 0.0f : 90.0f), 0.0f);
				FVector Olcek = FVector::OneVector;
				(bUzunX ? Olcek.X : Olcek.Y) = FVector::Dist2D(A, B) / Boy;
				FVector MerkezKayma = Kutu.GetCenter() * Olcek;
				MerkezKayma.Z = Kutu.Min.Z;
				ParcaEkle(KorkulukModeli, nullptr, FTransform(Don, FVector(Orta.X, Orta.Y, ZeminUstZ) - Don.RotateVector(MerkezKayma), Olcek), true);
			}
		}
	}

	// 5. Sokak lambaları: sırayla bir sağda bir solda, kolu yola bakar
	if (LambaModeli && LambaAraligi > 300.0f)
	{
		int32 Sira = 0;
		for (float D = 900.0f; D < Uzunluk - 400.0f; D += LambaAraligi, ++Sira)
		{
			const float Taraf = (Sira % 2) ? 1.0f : -1.0f;
			const FVector Dis = Sag(Yon(D)) * Taraf;
			const FVector Yer = Konum(D) + Dis * (YolGenisligi * 0.5f + 170.0f);
			ParcaEkle(LambaModeli, nullptr, FTransform(FRotator(0.0f, (-Dis).Rotation().Yaw + LambaYonu, 0.0f), FVector(Yer.X, Yer.Y, ZeminUstZ)), true);

			UPointLightComponent* Isik = NewObject<UPointLightComponent>(this, NAME_None, RF_Transient | RF_DuplicateTransient | RF_TextExportTransient);
			Isik->SetMobility(EComponentMobility::Movable);
			Isik->SetupAttachment(Kok);
			Isik->IntensityUnits = ELightUnits::Candelas;
			Isik->Intensity = 60.0f;
			Isik->AttenuationRadius = 1700.0f;
			Isik->SetLightColor(FLinearColor(1.0f, 0.82f, 0.58f));
			Isik->SetCastShadows(false);
			Isik->SetWorldLocation(Yer - Dis * 130.0f + FVector(0.0f, 0.0f, 560.0f));
			Isik->RegisterComponent();
			Parcalar.Add(Isik);
		}
	}

	// 6. Evler ve ağaçlar
	FRandomStream Rastgele(RastgeleTohum);
	TArray<FVector> BinaYerleri;
	if (BinaModelleri.Num() > 0 && BinaAraligi > 500.0f)
	{
		int32 Sira = 0;
		for (float D = 1800.0f; D < Uzunluk - 1200.0f; D += BinaAraligi)
		{
			for (const float Taraf : { -1.0f, 1.0f })
			{
				UStaticMesh* Model = BinaModelleri[Sira++ % BinaModelleri.Num()];
				if (!Model)
				{
					continue;
				}
				const FVector Dis = Sag(Yon(D)) * Taraf;
				const FBox Kutu = Model->GetBoundingBox();
				const float YariBoy = Kutu.GetSize().Size2D() * 0.5f;
				const FVector Yer = Konum(D) + Dis * (YolGenisligi * 0.5f + 420.0f + YariBoy);
				bool bBos = YerBosMu(Yer, YolGenisligi * 0.5f + 300.0f + YariBoy);
				for (const FVector& Diger : BinaYerleri)
				{
					bBos = bBos && FVector::Dist2D(Diger, Yer) > YariBoy * 2.1f;
				}
				if (!bBos)
				{
					continue;
				}
				const FRotator Don(0.0f, (-Dis).Rotation().Yaw, 0.0f);
				FVector Merkez = Kutu.GetCenter();
				Merkez.Z = Kutu.Min.Z;
				ParcaEkle(Model, nullptr, FTransform(Don, FVector(Yer.X, Yer.Y, ZeminUstZ) - Don.RotateVector(Merkez)), true);
				BinaYerleri.Add(Yer);
			}
		}
	}

	if (AgacModelleri.Num() > 0 && AgacAraligi > 200.0f)
	{
		for (float D = 600.0f; D < Uzunluk - 400.0f; D += AgacAraligi)
		{
			for (const float Taraf : { -1.0f, 1.0f })
			{
				UStaticMesh* Model = AgacModelleri[Rastgele.RandRange(0, AgacModelleri.Num() - 1)];
				const float Uzak = YolGenisligi * 0.5f + Rastgele.FRandRange(380.0f, 2200.0f);
				const FVector Yer = Konum(D) + Sag(Yon(D)) * Taraf * Uzak + Yon(D) * Rastgele.FRandRange(-300.0f, 300.0f);
				const float Boy = Rastgele.FRandRange(0.85f, 1.2f);
				const float Yaw = Rastgele.FRandRange(0.0f, 360.0f);
				bool bBos = Model && YerBosMu(Yer, YolGenisligi * 0.5f + 330.0f);
				for (const FVector& Bina : BinaYerleri)
				{
					bBos = bBos && FVector::Dist2D(Bina, Yer) > 1000.0f;
				}
				if (bBos)
				{
					ParcaEkle(Model, nullptr, FTransform(FRotator(0.0f, Yaw, 0.0f), FVector(Yer.X, Yer.Y, ZeminUstZ - 6.0f), FVector(Boy)), true);
				}
			}
		}
	}
}
