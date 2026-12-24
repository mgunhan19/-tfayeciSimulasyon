// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KavisliYolActor.generated.h"

class USplineComponent;
class UStaticMesh;
class UMaterialInterface;

/**
 * İtfaiye merkezinden olay yerinin caddesine giden virajlı yol.
 * Yol noktaları haritada verilir; asfalt, çizgiler, korkuluk, lamba, ağaç ve evler bu noktalardan üretilir.
 */
UCLASS()
class SIMULASYON_GAME_API AKavisliYolActor : public AActor
{
	GENERATED_BODY()

public:
	AKavisliYolActor();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void PostRegisterAllComponents() override;
	virtual void BeginPlay() override;

	/** Yol noktaları (dünya konumu). İlk nokta istasyon çıkışı, son nokta caddenin başı */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Yol")
	TArray<FVector> Noktalar;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Yol")
	float YolGenisligi = 800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Yol")
	TObjectPtr<UMaterialInterface> AsfaltMalzeme;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Yol")
	TObjectPtr<UMaterialInterface> CizgiMalzeme;

	/** Yolun altındaki arazi */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arazi")
	TObjectPtr<UMaterialInterface> ZeminMalzeme;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arazi")
	FVector ZeminMerkezi = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arazi")
	FVector2D ZeminBoyutu = FVector2D(30000.0f, 30000.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cevre")
	TObjectPtr<UStaticMesh> LambaModeli;

	/** Lamba kolu yola bakacak şekilde ek dönüş (derece) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cevre")
	float LambaYonu = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cevre")
	float LambaAraligi = 2400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cevre")
	TObjectPtr<UStaticMesh> KorkulukModeli;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cevre")
	TArray<TObjectPtr<UStaticMesh>> AgacModelleri;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cevre")
	float AgacAraligi = 900.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cevre")
	TArray<TObjectPtr<UStaticMesh>> BinaModelleri;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cevre")
	float BinaAraligi = 2600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cevre")
	int32 RastgeleTohum = 7;

	/** Yolun caddeye bağlandığı nokta */
	FVector GetYolSonu() const { return Noktalar.Num() > 0 ? Noktalar.Last() : GetActorLocation(); }

private:
	UPROPERTY(VisibleAnywhere, Category = "Yol")
	TObjectPtr<USceneComponent> Kok;

	UPROPERTY(VisibleAnywhere, Category = "Yol")
	TObjectPtr<USplineComponent> Yol;

	/** Kodla üretilen parçalar; haritaya kaydedilmez, her açılışta yeniden üretilir */
	UPROPERTY(Transient, DuplicateTransient)
	TArray<TObjectPtr<USceneComponent>> Parcalar;

	bool bUretiliyor = false;

	void YoluUret();
	class UStaticMeshComponent* ParcaEkle(UStaticMesh* Model, UMaterialInterface* Malzeme, const FTransform& Yer, bool bCarpisma);
	/** Nokta yola, istasyona veya caddeye çok mu yakın? */
	bool YerBosMu(const FVector& Nokta, float YolaUzaklik) const;
};
