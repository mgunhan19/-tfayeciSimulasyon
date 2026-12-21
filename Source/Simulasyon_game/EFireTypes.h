// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "EFireTypes.generated.h"

/**
 * Yangın Sınıfları (Uluslararası Yangın Sınıflandırması - A/B/C-E/Gaz/D/F-K)
 * Not: Mevcut kayıtlı haritalarla tam uyumluluk için ilk 3 enum değeri korunmuştur.
 */
UENUM(BlueprintType)
enum class EFireClass : uint8
{
	ClassA_Solid         UMETA(DisplayName = "Normal (Sınıf A: Katı Madde / Ahşap / Kumaş)"),
	ClassB_Liquid        UMETA(DisplayName = "Sıvı (Sınıf B: Yakıt / Akaryakıt / Yağ)"),
	ClassC_Electrical    UMETA(DisplayName = "Elektrik (Sınıf C/E: Trafo / Pano)"),
	ClassC_Gas           UMETA(DisplayName = "Gaz (Doğalgaz / LPG Kaçağı)"),
	ClassD_MetalChemical UMETA(DisplayName = "Metal / Kimyasal (Sınıf D)"),
	ClassK_KitchenOil    UMETA(DisplayName = "Mutfak Yağı (Sınıf F/K)")
};

/**
 * Yangın Söndürme Ajanı (Tüp / Hortum Nozul Tipi)
 */
UENUM(BlueprintType)
enum class EExtinguisherAgentType : uint8
{
	DryChemicalPowder UMETA(DisplayName = "Kuru Kimyevi Toz (ABC/D)"),
	CO2               UMETA(DisplayName = "Karbondioksit (CO2)"),
	Water             UMETA(DisplayName = "Su (Basınçlı Yangın Suyu)"),
	Foam              UMETA(DisplayName = "Köpük (AFFF / Köpük Tankı)")
};

/**
 * Hortum Lans / Nozul Püskürtme Modu (Düz Tazyik vs Geniş Sis Perdesi)
 */
UENUM(BlueprintType)
enum class ENozzleSprayPattern : uint8
{
	StraightJet UMETA(DisplayName = "Düz Tazyik (Jet — Uzun Menzil)"),
	FogCone     UMETA(DisplayName = "Geniş Sis Perdesi (Fog — Isı Kalkanı & Gaz Soğutma)")
};

/**
 * Söndürme maddesinin yangın sınıfına verdiği tepki türü
 */
UENUM(BlueprintType)
enum class EAgentReactionType : uint8
{
	Effective              UMETA(DisplayName = "Etkili Söndürme"),
	Ineffective            UMETA(DisplayName = "Etkisiz Müdahale"),
	FlareUpSplash          UMETA(DisplayName = "Sıçrama ve Alev Büyümesi (Su + Yağ/Yakıt)"),
	Electrocution          UMETA(DisplayName = "Elektrik Çarpması (Enerji Kesilmeden Su)"),
	GasReignitionExplosion UMETA(DisplayName = "Yeniden Tutuşma / Gaz Patlama Riski")
};

/**
 * Yangın Durum Bilgisi
 */
UENUM(BlueprintType)
enum class EFireState : uint8
{
	Active        UMETA(DisplayName = "Aktif Yanıyor"),
	Extinguishing UMETA(DisplayName = "Söndürülüyor"),
	Smoldering    UMETA(DisplayName = "Köz / Soğutma Gerekli"),
	Extinguished  UMETA(DisplayName = "Tamamen Söndü"),
	Exploded      UMETA(DisplayName = "Tehlikeli Reaksiyon / Patlama")
};

/**
 * Yangın Gelişim Evreleri (Gerçekçi Yangın Dinamiği)
 */
UENUM(BlueprintType)
enum class EFireStage : uint8
{
	Incipient      UMETA(DisplayName = "Başlangıç (Tutuşma)"),
	Growth         UMETA(DisplayName = "Yayılma (Büyüme)"),
	FullyDeveloped UMETA(DisplayName = "Tam Gelişmiş (Flashover)"),
	Decay          UMETA(DisplayName = "Sönme (Yakıt Azalması)")
};

/**
 * Yanıcı Malzeme Tipleri (Isı Tutuşma Eşiği ve Yayılma Hızı İçin)
 */
UENUM(BlueprintType)
enum class EFlammableMaterialType : uint8
{
	NonFlammable    UMETA(DisplayName = "Yanmaz (Beton / Metal / Cam)"),
	Wood            UMETA(DisplayName = "Ahşap (Mobilya / Kapı)"),
	Fabric          UMETA(DisplayName = "Kumaş / Tekstil (Yatak / Halı / Koltuk)"),
	Paper           UMETA(DisplayName = "Kağıt / Kitap"),
	Plastic         UMETA(DisplayName = "Plastik / Elektronik"),
	FlammableLiquid UMETA(DisplayName = "Yanıcı Sıvı / Mutfak Yağı")
};
