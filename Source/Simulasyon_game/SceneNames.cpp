#include "SceneNames.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"

#if WITH_EDITOR
static TAutoConsoleVariable<int32> CVarPaketGibi(
	TEXT("itf.PaketGibi"), 0,
	TEXT("1: sahne adlari editor isminden degil, paketteki gibi yalnizca Ad: etiketinden okunur."));
#endif

FString SceneNames::Get(const AActor* Actor)
{
	if (!Actor)
	{
		return FString();
	}

#if WITH_EDITOR
	if (CVarPaketGibi.GetValueOnGameThread() == 0)
	{
		return Actor->GetActorLabel();
	}
#endif

	for (const FName& Tag : Actor->Tags)
	{
		FString Name = Tag.ToString();
		if (Name.RemoveFromStart(TEXT("Ad:")))
		{
			return Name;
		}
	}
	return Actor->GetName();
}
