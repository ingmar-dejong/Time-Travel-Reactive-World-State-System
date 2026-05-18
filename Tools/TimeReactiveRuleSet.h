// Copyright Unchained.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Time/TimeReactiveStateDefinition.h"
#include "Time/TimeReactiveTypes.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#include "TimeReactiveRuleSet.generated.h"

USTRUCT(BlueprintType)
struct FTimeReactiveFlagRule
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time Reactive")
	FText DesignerLabel;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time Reactive")
	int32 Priority = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time Reactive")
	ETimeReactivePeriod TimePeriod = ETimeReactivePeriod::Present;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time Reactive", meta = (Categories = "TimeReactive"))
	FGameplayTagContainer RequiredFlags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time Reactive", meta = (Categories = "TimeReactive"))
	FGameplayTagContainer BlockedFlags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time Reactive")
	TObjectPtr<UTimeReactiveStateDefinition> StateDefinition;
};

/**
 * Data-driven resolve rules for the first time-reactive slice.
 */
UCLASS(BlueprintType)
class UNCHAINED_API UTimeReactiveRuleSet : public UDataAsset
{
	GENERATED_BODY()

public:
	UTimeReactiveRuleSet();

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

	bool TryResolveState(
		ETimeReactivePeriod TargetTime,
		const FGameplayTagContainer& ActiveFlags,
		FName& OutResolvedState,
		bool& OutEntityExists,
		UTimeReactiveStateDefinition*& OutStateDefinition) const;

	static bool DoesRuleMatch(
		const FTimeReactiveFlagRule& Rule,
		ETimeReactivePeriod TargetTime,
		const FGameplayTagContainer& ActiveFlags);

	static FString DescribeRuleConditions(const FTimeReactiveFlagRule& Rule);

	static bool HasDuplicateConditions(
		const FTimeReactiveFlagRule& LeftRule,
		const FTimeReactiveFlagRule& RightRule);

	static bool HasContradictingFlags(const FTimeReactiveFlagRule& Rule);

	static TArray<FTimeReactiveFlagRule> GetRulesSortedByPriority(
		const TArray<FTimeReactiveFlagRule>& SourceRules);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time Reactive")
	TArray<FTimeReactiveFlagRule> Rules;
};
