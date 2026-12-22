// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "FireHintSubsystem.generated.h"

USTRUCT()
struct FFireHintEntry
{
	GENERATED_BODY()

	int32 Key = -1;
	FString Text;
	FLinearColor Color = FLinearColor::White;
	double ExpireTime = 0.0;
	double StartTime = 0.0;
};

UCLASS()
class SIMULASYON_GAME_API UFireHintSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static void Show(const UObject* WorldContext, int32 Key, float Duration, const FColor& Color, const FString& Text);

	void AddHint(int32 Key, float Duration, const FLinearColor& Color, const FString& Text);

	void GetActiveHints(TArray<FFireHintEntry>& Out);

private:
	static constexpr int32 MaxHints = 6;

	TArray<FFireHintEntry> Hints;
};
