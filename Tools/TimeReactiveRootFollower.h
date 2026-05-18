// Copyright Unchained.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "TimeReactiveRootFollower.generated.h"

class UTimeReactiveStateDefinition;

UINTERFACE(BlueprintType)
class UTimeReactiveRootFollower : public UInterface
{
	GENERATED_BODY()
};

/**
 * Implement this on child actors that need to refresh themselves from a linked
 * root ATimeReactiveActor state.
 */
class UNCHAINED_API ITimeReactiveRootFollower
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable, Category = "Time Reactive|Root Link")
	void OnLinkedRootTimeStateApplied(
		FName RootResolvedState,
		UTimeReactiveStateDefinition* RootStateDefinition,
		bool bRootEntityExists);
};
