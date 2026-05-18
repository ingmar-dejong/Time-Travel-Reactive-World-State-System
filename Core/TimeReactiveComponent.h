// Copyright Unchained.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "OwnSystemSavableComponent.h"
#include "Time/TimeReactiveRuleSet.h"
#include "Time/TimeReactiveTypes.h"
#include "TimeReactiveComponent.generated.h"

/**
 * Stores persistent timeline state for a time-reactive actor.
 *
 * OwnSystem serializes SaveGame properties on this component because the owner
 * actor implements IOwnSystemSavableActor.
 */
UCLASS(ClassGroup=(Time), BlueprintType, Blueprintable, meta=(BlueprintSpawnableComponent))
class UNCHAINED_API UTimeReactiveComponent : public UActorComponent, public IOwnSystemSavableComponent
{
	GENERATED_BODY()

public:
	UTimeReactiveComponent();

	UFUNCTION(BlueprintCallable, Category = "Time Reactive")
	FName GetCurrentResolvedState() const { return CurrentResolvedState; }

	UFUNCTION(BlueprintCallable, Category = "Time Reactive")
	UTimeReactiveStateDefinition* GetCurrentResolvedStateDefinition() const { return CurrentResolvedStateDefinition; }

	UFUNCTION(BlueprintCallable, Category = "Time Reactive")
	void SetCurrentResolvedState(FName NewState, bool bSaveActor = true);

	UFUNCTION(BlueprintCallable, Category = "Time Reactive")
	bool DoesEntityExist() const { return bEntityExists; }

	UFUNCTION(BlueprintCallable, Category = "Time Reactive")
	void SetEntityExists(bool bInEntityExists, bool bSaveActor = true);

	UFUNCTION(BlueprintCallable, Category = "Time Reactive")
	bool IsChopped() const;

	UFUNCTION(BlueprintCallable, Category = "Time Reactive")
	void SetChopped(bool bInChopped, bool bSaveActor = true);

	UFUNCTION(BlueprintCallable, Category = "Time Reactive")
	bool HasPersistentFlag(FName FlagName) const;

	UFUNCTION(BlueprintCallable, Category = "Time Reactive")
	bool HasPersistentTag(FGameplayTag FlagTag) const;

	UFUNCTION(BlueprintCallable, Category = "Time Reactive")
	void SetPersistentFlag(FName FlagName, bool bEnabled, bool bSaveActor = true);

	UFUNCTION(BlueprintCallable, Category = "Time Reactive")
	void SetPersistentTag(FGameplayTag FlagTag, bool bEnabled, bool bSaveActor = true);

	UFUNCTION(BlueprintCallable, Category = "Time Reactive")
	void SetPersistentFlagForTime(
		FName FlagName,
		bool bEnabled,
		ETimeReactivePeriod EventTimePeriod,
		bool bSaveActor = true);

	UFUNCTION(BlueprintCallable, Category = "Time Reactive")
	void SetPersistentTagForTime(
		FGameplayTag FlagTag,
		bool bEnabled,
		ETimeReactivePeriod EventTimePeriod,
		bool bSaveActor = true);

	UFUNCTION(BlueprintCallable, Category = "Time Reactive")
	ETimeReactivePeriod GetCurrentTimePeriod() const { return CurrentTimePeriod; }

	UFUNCTION(BlueprintCallable, Category = "Time Reactive")
	void ResolveForTime(ETimeReactivePeriod NewTimePeriod, bool bSaveActor = false);

	UFUNCTION(BlueprintCallable, Category = "Time Reactive")
	void ResolveForCurrentTime(bool bSaveActor = false);

	UFUNCTION(BlueprintCallable, Category = "Time Reactive")
	void SetRuleSet(UTimeReactiveRuleSet* NewRuleSet, bool bSaveActor = true);

	UFUNCTION(BlueprintPure, Category = "Time Reactive")
	UTimeReactiveRuleSet* GetRuleSet() const { return RuleSet; }

	UFUNCTION(BlueprintCallable, Category = "Time Reactive")
	void ApplyTimeState();

#if WITH_EDITOR
	void PreviewResolveForTime(
		ETimeReactivePeriod PreviewTimePeriod,
		const FGameplayTagContainer& AdditionalPreviewFlags);

	void PreviewApplyResolvedState(
		ETimeReactivePeriod PreviewTimePeriod,
		UTimeReactiveStateDefinition* PreviewStateDefinition);
#endif

	virtual void PrepareForSave_Implementation() override;
	virtual void Load_Implementation() override;

protected:
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintNativeEvent, Category = "Time Reactive")
	void OnTimeStateApplied();
	virtual void OnTimeStateApplied_Implementation();

	void EvaluateResolvedStateForTime(ETimeReactivePeriod TargetTime, FName& OutResolvedState, bool& OutEntityExists) const;
	void EvaluateResolvedStateForTime(
		ETimeReactivePeriod TargetTime,
		const FGameplayTagContainer* AdditionalActiveFlags,
		FName& OutResolvedState,
		bool& OutEntityExists,
		UTimeReactiveStateDefinition*& OutStateDefinition) const;
	void EvaluateResolvedStateForTime(
		ETimeReactivePeriod TargetTime,
		FName& OutResolvedState,
		bool& OutEntityExists,
		UTimeReactiveStateDefinition*& OutStateDefinition) const;
	void CollectActiveFlagsForTime(ETimeReactivePeriod TargetTime, FGameplayTagContainer& OutActiveFlags) const;
	void AppendPersistentFlagEvent(FGameplayTag FlagTag, bool bEnabled, ETimeReactivePeriod EventTimePeriod);
	void MigrateLegacyPersistentFlagsToEvents();
	static bool IsEventRelevantForTargetTime(ETimeReactivePeriod EventTimePeriod, ETimeReactivePeriod TargetTime);
	static FGameplayTag MakePeriodScopedFlagTag(ETimeReactivePeriod EventTimePeriod, FGameplayTag FlagTag);
	static FGameplayTag ResolveFlagTagFromName(FName FlagName);
	static FGameplayTag GetChoppedFlagTag();
	void MarkOwnerSaveDirty() const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time Reactive")
	ETimeReactivePeriod CurrentTimePeriod = ETimeReactivePeriod::Present;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Time Reactive")
	FName CurrentResolvedState = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Time Reactive")
	TObjectPtr<UTimeReactiveStateDefinition> CurrentResolvedStateDefinition;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Time Reactive")
	bool bEntityExists = true;

	// Runtime cache of the flags that are active for CurrentTimePeriod after
	// replaying SavedFlagEvents. SavedFlagEvents is the source of truth.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Time Reactive")
	FGameplayTagContainer PersistentFlags;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Time Reactive")
	TArray<FTimeReactiveFlagEvent> SavedFlagEvents;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time Reactive")
	TObjectPtr<UTimeReactiveRuleSet> RuleSet;
};
