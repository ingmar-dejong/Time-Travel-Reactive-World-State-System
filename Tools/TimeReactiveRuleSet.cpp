// Copyright Unchained.

#include "Time/TimeReactiveRuleSet.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

UTimeReactiveRuleSet::UTimeReactiveRuleSet()
{
	FTimeReactiveFlagRule PresentIntactRule;
	PresentIntactRule.Priority = 0;
	PresentIntactRule.TimePeriod = ETimeReactivePeriod::Present;
	PresentIntactRule.BlockedFlags.AddTag(FGameplayTag::RequestGameplayTag(FName(TEXT("TimeReactive.Chopped")), false));
	Rules.Add(PresentIntactRule);

	FTimeReactiveFlagRule PresentChoppedRule;
	PresentChoppedRule.Priority = 100;
	PresentChoppedRule.TimePeriod = ETimeReactivePeriod::Present;
	PresentChoppedRule.RequiredFlags.AddTag(FGameplayTag::RequestGameplayTag(FName(TEXT("TimeReactive.Chopped")), false));
	Rules.Add(PresentChoppedRule);

	FTimeReactiveFlagRule FutureIntactRule;
	FutureIntactRule.Priority = 0;
	FutureIntactRule.TimePeriod = ETimeReactivePeriod::Future;
	FutureIntactRule.BlockedFlags.AddTag(FGameplayTag::RequestGameplayTag(FName(TEXT("TimeReactive.Chopped")), false));
	Rules.Add(FutureIntactRule);

	FTimeReactiveFlagRule FutureChoppedRule;
	FutureChoppedRule.Priority = 100;
	FutureChoppedRule.TimePeriod = ETimeReactivePeriod::Future;
	FutureChoppedRule.RequiredFlags.AddTag(FGameplayTag::RequestGameplayTag(FName(TEXT("TimeReactive.Chopped")), false));
	Rules.Add(FutureChoppedRule);
}

#if WITH_EDITOR
EDataValidationResult UTimeReactiveRuleSet::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);

	if (Rules.Num() == 0)
	{
		Context.AddError(FText::FromString(TEXT("RuleSet has no Rules.")));
		Result = EDataValidationResult::Invalid;
		return Result;
	}

	for (int32 RuleIndex = 0; RuleIndex < Rules.Num(); ++RuleIndex)
	{
		const FTimeReactiveFlagRule& Rule = Rules[RuleIndex];

		if (!Rule.StateDefinition)
		{
			Context.AddError(FText::FromString(FString::Printf(
				TEXT("Rule %d has no StateDefinition."),
				RuleIndex)));
			Result = EDataValidationResult::Invalid;
		}

		for (const FGameplayTag& RequiredFlag : Rule.RequiredFlags)
		{
			if (!RequiredFlag.IsValid())
			{
				Context.AddError(FText::FromString(FString::Printf(
					TEXT("Rule %d contains an invalid RequiredFlags GameplayTag: %s."),
					RuleIndex,
					*DescribeRuleConditions(Rule))));
				Result = EDataValidationResult::Invalid;
				break;
			}
		}

		for (const FGameplayTag& BlockedFlag : Rule.BlockedFlags)
		{
			if (!BlockedFlag.IsValid())
			{
				Context.AddError(FText::FromString(FString::Printf(
					TEXT("Rule %d contains an invalid BlockedFlags GameplayTag: %s."),
					RuleIndex,
					*DescribeRuleConditions(Rule))));
				Result = EDataValidationResult::Invalid;
				break;
			}
		}

		if (HasContradictingFlags(Rule))
		{
			Context.AddError(FText::FromString(FString::Printf(
				TEXT("Rule %d has the same flag in RequiredFlags and BlockedFlags: %s."),
				RuleIndex,
				*DescribeRuleConditions(Rule))));
			Result = EDataValidationResult::Invalid;
		}

		for (int32 OtherRuleIndex = RuleIndex + 1; OtherRuleIndex < Rules.Num(); ++OtherRuleIndex)
		{
			const FTimeReactiveFlagRule& OtherRule = Rules[OtherRuleIndex];
			if (HasDuplicateConditions(Rule, OtherRule))
			{
				Context.AddWarning(FText::FromString(FString::Printf(
					TEXT("Rule %d and Rule %d have identical conditions. Highest Priority wins, but this is usually accidental: %s."),
					RuleIndex,
					OtherRuleIndex,
					*DescribeRuleConditions(Rule))));
				Result = Result == EDataValidationResult::Invalid
					? EDataValidationResult::Invalid
					: EDataValidationResult::Valid;
			}
		}
	}

	return Result;
}
#endif

bool UTimeReactiveRuleSet::TryResolveState(
	const ETimeReactivePeriod TargetTime,
	const FGameplayTagContainer& ActiveFlags,
	FName& OutResolvedState,
	bool& OutEntityExists,
	UTimeReactiveStateDefinition*& OutStateDefinition) const
{
	const TArray<FTimeReactiveFlagRule> SortedRules = GetRulesSortedByPriority(Rules);
	for (const FTimeReactiveFlagRule& Rule : SortedRules)
	{
		if (DoesRuleMatch(Rule, TargetTime, ActiveFlags))
		{
			OutStateDefinition = Rule.StateDefinition;
			OutResolvedState = Rule.StateDefinition ? Rule.StateDefinition->GetStateId() : NAME_None;
			OutEntityExists = Rule.StateDefinition ? Rule.StateDefinition->bEntityExists : true;
			return true;
		}
	}

	return false;
}

bool UTimeReactiveRuleSet::DoesRuleMatch(
	const FTimeReactiveFlagRule& Rule,
	const ETimeReactivePeriod TargetTime,
	const FGameplayTagContainer& ActiveFlags)
{
	if (Rule.TimePeriod != TargetTime)
	{
		return false;
	}

	for (const FGameplayTag& RequiredFlag : Rule.RequiredFlags)
	{
		if (!RequiredFlag.IsValid() || !ActiveFlags.HasTagExact(RequiredFlag))
		{
			return false;
		}
	}

	for (const FGameplayTag& BlockedFlag : Rule.BlockedFlags)
	{
		if (BlockedFlag.IsValid() && ActiveFlags.HasTagExact(BlockedFlag))
		{
			return false;
		}
	}

	return true;
}

FString UTimeReactiveRuleSet::DescribeRuleConditions(const FTimeReactiveFlagRule& Rule)
{
	if (!Rule.DesignerLabel.IsEmpty())
	{
		return Rule.DesignerLabel.ToString();
	}

	TArray<FGameplayTag> RequiredFlags;
	TArray<FGameplayTag> BlockedFlags;
	Rule.RequiredFlags.GetGameplayTagArray(RequiredFlags);
	Rule.BlockedFlags.GetGameplayTagArray(BlockedFlags);

	RequiredFlags.Sort(
		[](const FGameplayTag& LeftFlag, const FGameplayTag& RightFlag)
		{
			return LeftFlag.ToString() < RightFlag.ToString();
		});
	BlockedFlags.Sort(
		[](const FGameplayTag& LeftFlag, const FGameplayTag& RightFlag)
		{
			return LeftFlag.ToString() < RightFlag.ToString();
		});

	TArray<FString> RequiredFlagStrings;
	for (const FGameplayTag& RequiredFlag : RequiredFlags)
	{
		RequiredFlagStrings.Add(RequiredFlag.ToString());
	}

	TArray<FString> BlockedFlagStrings;
	for (const FGameplayTag& BlockedFlag : BlockedFlags)
	{
		BlockedFlagStrings.Add(BlockedFlag.ToString());
	}

	const TCHAR* PeriodName = Rule.TimePeriod == ETimeReactivePeriod::Future
		? TEXT("Future")
		: TEXT("Present");

	return FString::Printf(
		TEXT("TimePeriod=%s, Required=[%s], Blocked=[%s]"),
		PeriodName,
		*FString::Join(RequiredFlagStrings, TEXT(", ")),
		*FString::Join(BlockedFlagStrings, TEXT(", ")));
}

bool UTimeReactiveRuleSet::HasDuplicateConditions(
	const FTimeReactiveFlagRule& LeftRule,
	const FTimeReactiveFlagRule& RightRule)
{
	return LeftRule.TimePeriod == RightRule.TimePeriod
		&& LeftRule.RequiredFlags.HasAllExact(RightRule.RequiredFlags)
		&& RightRule.RequiredFlags.HasAllExact(LeftRule.RequiredFlags)
		&& LeftRule.BlockedFlags.HasAllExact(RightRule.BlockedFlags)
		&& RightRule.BlockedFlags.HasAllExact(LeftRule.BlockedFlags);
}

bool UTimeReactiveRuleSet::HasContradictingFlags(const FTimeReactiveFlagRule& Rule)
{
	for (const FGameplayTag& RequiredFlag : Rule.RequiredFlags)
	{
		if (RequiredFlag.IsValid() && Rule.BlockedFlags.HasTagExact(RequiredFlag))
		{
			return true;
		}
	}

	return false;
}

TArray<FTimeReactiveFlagRule> UTimeReactiveRuleSet::GetRulesSortedByPriority(
	const TArray<FTimeReactiveFlagRule>& SourceRules)
{
	TArray<FTimeReactiveFlagRule> SortedRules = SourceRules;

	SortedRules.StableSort(
		[](const FTimeReactiveFlagRule& LeftRule, const FTimeReactiveFlagRule& RightRule)
		{
			return LeftRule.Priority > RightRule.Priority;
		});

	return SortedRules;
}
