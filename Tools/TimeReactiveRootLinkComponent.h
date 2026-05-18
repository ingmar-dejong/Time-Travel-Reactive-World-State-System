// Copyright Unchained.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Time/TimeReactiveTypes.h"
#include "TimeReactiveRootLinkComponent.generated.h"

class ATimeReactiveActor;
class UPrimitiveComponent;
class UTimeReactiveComponent;
class UTimeReactiveStateDefinition;

/**
 * Links a child actor to a root ATimeReactiveActor.
 *
 * Child actors can either push causal flag events into the root component, or
 * refresh their own presentation from the root's resolved state.
 */
UCLASS(ClassGroup=(Time), BlueprintType, Blueprintable, meta=(BlueprintSpawnableComponent))
class UNCHAINED_API UTimeReactiveRootLinkComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTimeReactiveRootLinkComponent();

	UFUNCTION(BlueprintCallable, Category = "Time Reactive|Root Link")
	ATimeReactiveActor* GetRootTimeReactiveActor() const { return RootTimeReactiveActor; }

	UFUNCTION(BlueprintCallable, Category = "Time Reactive|Root Link")
	UTimeReactiveComponent* GetRootTimeReactiveComponent() const;

	UFUNCTION(BlueprintCallable, Category = "Time Reactive|Root Link")
	void SetRootTimeReactiveActor(ATimeReactiveActor* NewRootTimeReactiveActor);

	UFUNCTION(BlueprintCallable, Category = "Time Reactive|Root Link")
	bool SetRootPersistentTag(FGameplayTag FlagTag, bool bEnabled, bool bSaveActor = true);

	UFUNCTION(BlueprintCallable, Category = "Time Reactive|Root Link")
	bool SetRootPersistentTagForTime(
		FGameplayTag FlagTag,
		bool bEnabled,
		ETimeReactivePeriod EventTimePeriod,
		bool bSaveActor = true);

	UFUNCTION(BlueprintCallable, Category = "Time Reactive|Root Link")
	bool SetRootPersistentFlag(FName FlagName, bool bEnabled, bool bSaveActor = true);

	UFUNCTION(BlueprintCallable, Category = "Time Reactive|Root Link")
	bool SetRootPersistentFlagForTime(
		FName FlagName,
		bool bEnabled,
		ETimeReactivePeriod EventTimePeriod,
		bool bSaveActor = true);

	UFUNCTION(BlueprintCallable, Category = "Time Reactive|Root Link")
	void RefreshFromRootTimeState();

	UFUNCTION(BlueprintPure, Category = "Time Reactive|Root Link")
	FGameplayTagContainer GetDeclaredRootFlags() const { return DeclaredRootFlags; }

	UFUNCTION(BlueprintPure, Category = "Time Reactive|Root Link")
	bool IsEventSourceLink() const { return !DeclaredRootFlags.IsEmpty(); }

	UFUNCTION(BlueprintPure, Category = "Time Reactive|Root Link")
	bool IsFollowerLink() const;

	UFUNCTION(BlueprintPure, Category = "Time Reactive|Root Link|Presentation")
	bool UsesPeriodVisibility() const { return bApplyVisibilityFromRootTimePeriod; }

	UFUNCTION(BlueprintPure, Category = "Time Reactive|Root Link|Presentation")
	bool IsVisibleInPresent() const { return bVisibleInPresent; }

	UFUNCTION(BlueprintPure, Category = "Time Reactive|Root Link|Presentation")
	bool IsVisibleInFuture() const { return bVisibleInFuture; }

protected:
	void ApplyLinkedActorVisibilityForRootTimePeriod();
	void CacheLinkedActorPhysicsSimulationState();
	void SetLinkedActorPhysicsSimulationEnabled(bool bEnabled);

	UFUNCTION(BlueprintImplementableEvent, Category = "Time Reactive|Root Link")
	void OnRootTimeStateApplied(
		FName RootResolvedState,
		UTimeReactiveStateDefinition* RootStateDefinition,
		bool bRootEntityExists);

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Time Reactive|Root Link")
	TObjectPtr<ATimeReactiveActor> RootTimeReactiveActor;

	// Editor/debug metadata: which root flags this child is expected to write.
	// This does not change runtime behaviour; it exists to keep causality setups readable.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time Reactive|Root Link", meta = (Categories = "TimeReactive"))
	FGameplayTagContainer DeclaredRootFlags;

	// Simple default follower behaviour for children that only need to be
	// visible in one or both periods.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time Reactive|Root Link|Presentation")
	bool bApplyVisibilityFromRootTimePeriod = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time Reactive|Root Link|Presentation", meta = (EditCondition = "bApplyVisibilityFromRootTimePeriod"))
	bool bVisibleInPresent = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time Reactive|Root Link|Presentation", meta = (EditCondition = "bApplyVisibilityFromRootTimePeriod"))
	bool bVisibleInFuture = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time Reactive|Root Link|Presentation", meta = (EditCondition = "bApplyVisibilityFromRootTimePeriod"))
	bool bSyncCollisionToVisibility = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time Reactive|Root Link|Presentation", meta = (EditCondition = "bApplyVisibilityFromRootTimePeriod"))
	bool bSyncPhysicsToVisibility = true;

	TMap<TWeakObjectPtr<UPrimitiveComponent>, bool> CachedSimulatePhysicsByComponent;
};
