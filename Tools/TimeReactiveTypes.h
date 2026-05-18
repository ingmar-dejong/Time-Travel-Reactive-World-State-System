// Copyright Unchained.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "TimeReactiveTypes.generated.h"

UENUM(BlueprintType)
enum class ETimeReactivePeriod : uint8
{
	Present,
	Future
};

UENUM(BlueprintType)
enum class ETimeReactiveEditorPreviewMode : uint8
{
	All,
	Present,
	Future
};

USTRUCT(BlueprintType)
struct FTimeReactiveFlagEvent
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame, Category = "Time Reactive")
	ETimeReactivePeriod TimePeriod = ETimeReactivePeriod::Present;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame, Category = "Time Reactive", meta = (Categories = "TimeReactive"))
	FGameplayTag FlagTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame, Category = "Time Reactive")
	bool bEnabled = true;
};
