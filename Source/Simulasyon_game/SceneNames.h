#pragma once

#include "CoreMinimal.h"

class AActor;

/**
 * Sahnedeki nesneleri adından tanıma.
 * Editördeki isim (label) paketlenmiş oyunda bulunmaz. Bu yüzden adı kodda aranan nesnelere
 * haritada "Ad:<isim>" etiketi yazılır; paketlenmiş oyun adı bu etiketten okur.
 * Editörde "itf.PaketGibi 1" yazılıp harita yeniden açılırsa oyun paketteki gibi yalnızca etiketleri kullanır.
 */
namespace SceneNames
{
	SIMULASYON_GAME_API FString Get(const AActor* Actor);
}
