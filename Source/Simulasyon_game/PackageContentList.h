#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "PackageContentList.generated.h"

/**
 * Kodda yolu yazılarak yüklenen modeller, sesler ve efektler.
 * Paketleyici koddaki yolları göremez; buradaki liste sayesinde bu dosyalar da .exe paketine girer.
 * Koda yeni bir "/Game/..." yolu eklenince DA_PaketIcerigi listesine de eklenmelidir.
 */
UCLASS(BlueprintType)
class SIMULASYON_GAME_API UPackageContentList : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Paket")
	TArray<TSoftObjectPtr<UObject>> Assets;
};
