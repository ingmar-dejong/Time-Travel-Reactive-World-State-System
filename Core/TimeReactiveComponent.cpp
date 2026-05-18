// Copyright Unchained.

#include "Time/TimeReactiveComponent.h"

#include "GameFramework/Actor.h"
#include "SaveSystemStatics.h"
#include "Subsystems/OwnSystemSaveSubsystem.h"
#include "Time/TimeReactiveActor.h"
#include "Time/TimeTravelSubsystem.h"

UTimeReactiveComponent::UTimeReactiveComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UTimeReactiveComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UTimeReactiveComponent::SetCurrentResolvedState(const FName NewState, const bool bSaveActor)
{
	if (CurrentResolvedState == NewState)
	{
		return;
	}

	CurrentResolvedState = NewState;
	CurrentResolvedStateDefinition = nullptr;
	ApplyTimeState();

	if (bSaveActor)
	{
		MarkOwnerSaveDirty();
	}
}

void UTimeReactiveComponent::SetEntityExists(const bool bInEntityExists, const bool bSaveActor)
{
	if (bEntityExists == bInEntityExists)
	{
		return;
	}

	bEntityExists = bInEntityExists;
	ApplyTimeState();

	if (bSaveActor)
	{
		MarkOwnerSaveDirty();
	}
}

void UTimeReactiveComponent::SetChopped(const bool bInChopped, const bool bSaveActor)
{
	if (IsChopped() == bInChopped)
	{
		return;
	}

	SetPersistentTag(GetChoppedFlagTag(), bInChopped, bSaveActor);
}

bool UTimeReactiveComponent::IsChopped() const
{
	return HasPersistentTag(GetChoppedFlagTag());
}

bool UTimeReactiveComponent::HasPersistentFlag(const FName FlagName) const
{
	return HasPersistentTag(ResolveFlagTagFromName(FlagName));
}

bool UTimeReactiveComponent::HasPersistentTag(const FGameplayTag FlagTag) const
{
	return FlagTag.IsValid() && PersistentFlags.HasTagExact(FlagTag);
}

void UTimeReactiveComponent::SetPersistentFlag(const FName FlagName, const bool bEnabled, const bool bSaveActor)
{
	SetPersistentTagForTime(ResolveFlagTagFromName(FlagName), bEnabled, CurrentTimePeriod, bSaveActor);
}

void UTimeReactiveComponent::SetPersistentTag(
	const FGameplayTag FlagTag,
	const bool bEnabled,
	const bool bSaveActor)
{
	SetPersistentTagForTime(FlagTag, bEnabled, CurrentTimePeriod, bSaveActor);
}

void UTimeReactiveComponent::SetPersistentFlagForTime(
	const FName FlagName,
	const bool bEnabled,
	const ETimeReactivePeriod EventTimePeriod,
	const bool bSaveActor)
{
	SetPersistentTagForTime(ResolveFlagTagFromName(FlagName), bEnabled, EventTimePeriod, bSaveActor);
}

void UTimeReactiveComponent::SetPersistentTagForTime(
	const FGameplayTag FlagTag,
	const bool bEnabled,
	const ETimeReactivePeriod EventTimePeriod,
	const bool bSaveActor)
{
	if (!FlagTag.IsValid())
	{
		return;
	}

	MigrateLegacyPersistentFlagsToEvents();

	FGameplayTagContainer EventTimeFlags;
	CollectActiveFlagsForTime(EventTimePeriod, EventTimeFlags);

	const bool bCurrentFlagState = EventTimeFlags.HasTagExact(FlagTag);
	if (bCurrentFlagState == bEnabled)
	{
		return;
	}

	AppendPersistentFlagEvent(FlagTag, bEnabled, EventTimePeriod);
	ResolveForCurrentTime(bSaveActor);
}

void UTimeReactiveComponent::ResolveForTime(const ETimeReactivePeriod NewTimePeriod, const bool bSaveActor)
{
	CurrentTimePeriod = NewTimePeriod;
	CollectActiveFlagsForTime(CurrentTimePeriod, PersistentFlags);

	FName ResolvedState = NAME_None;
	bool bResolvedEntityExists = true;
	UTimeReactiveStateDefinition* ResolvedStateDefinition = nullptr;
	EvaluateResolvedStateForTime(
		CurrentTimePeriod,
		ResolvedState,
		bResolvedEntityExists,
		ResolvedStateDefinition);

	CurrentResolvedState = ResolvedState;
	CurrentResolvedStateDefinition = ResolvedStateDefinition;
	bEntityExists = bResolvedEntityExists;

	if (ATimeReactiveActor* TimeReactiveOwner = Cast<ATimeReactiveActor>(GetOwner()))
	{
		TimeReactiveOwner->ApplyTimePresentation();
	}
	else
	{
		ApplyTimeState();
	}

	if (bSaveActor)
	{
		MarkOwnerSaveDirty();
	}
}

void UTimeReactiveComponent::ResolveForCurrentTime(const bool bSaveActor)
{
	ResolveForTime(CurrentTimePeriod, bSaveActor);
}

void UTimeReactiveComponent::SetRuleSet(UTimeReactiveRuleSet* NewRuleSet, const bool bSaveActor)
{
	if (RuleSet == NewRuleSet)
	{
		return;
	}

	RuleSet = NewRuleSet;
	ResolveForCurrentTime(bSaveActor);
}

void UTimeReactiveComponent::ApplyTimeState()
{
	OnTimeStateApplied();
}

#if WITH_EDITOR
void UTimeReactiveComponent::PreviewResolveForTime(
	const ETimeReactivePeriod PreviewTimePeriod,
	const FGameplayTagContainer& AdditionalPreviewFlags)
{
	CurrentTimePeriod = PreviewTimePeriod;

	FName ResolvedState = NAME_None;
	bool bResolvedEntityExists = true;
	UTimeReactiveStateDefinition* ResolvedStateDefinition = nullptr;
	EvaluateResolvedStateForTime(
		PreviewTimePeriod,
		&AdditionalPreviewFlags,
		ResolvedState,
		bResolvedEntityExists,
		ResolvedStateDefinition);

	CurrentResolvedState = ResolvedState;
	CurrentResolvedStateDefinition = ResolvedStateDefinition;
	bEntityExists = bResolvedEntityExists;

	if (ATimeReactiveActor* TimeReactiveOwner = Cast<ATimeReactiveActor>(GetOwner()))
	{
		TimeReactiveOwner->ApplyTimePresentation();
	}
	else
	{
		ApplyTimeState();
	}
}

void UTimeReactiveComponent::PreviewApplyResolvedState(
	const ETimeReactivePeriod PreviewTimePeriod,
	UTimeReactiveStateDefinition* PreviewStateDefinition)
{
	CurrentTimePeriod = PreviewTimePeriod;
	CurrentResolvedStateDefinition = PreviewStateDefinition;
	CurrentResolvedState = PreviewStateDefinition
		? PreviewStateDefinition->GetStateId()
		: NAME_None;
	bEntityExists = !PreviewStateDefinition || PreviewStateDefinition->bEntityExists;

	if (ATimeReactiveActor* TimeReactiveOwner = Cast<ATimeReactiveActor>(GetOwner()))
	{
		TimeReactiveOwner->ApplyTimePresentation();
	}
	else
	{
		ApplyTimeState();
	}
}
#endif

void UTimeReactiveComponent::PrepareForSave_Implementation()
{
}

void UTimeReactiveComponent::Load_Implementation()
{
	if (UWorld* World = GetWorld())
	{
		if (UTimeTravelSubsystem* TimeTravelSubsystem = World->GetSubsystem<UTimeTravelSubsystem>())
		{
			TimeTravelSubsystem->SyncCurrentTimeFromSaveObject();
			ResolveForTime(TimeTravelSubsystem->GetCurrentTimePeriod(), false);
			return;
		}
	}

	ResolveForCurrentTime(false);
}

void UTimeReactiveComponent::OnTimeStateApplied_Implementation()
{
}

void UTimeReactiveComponent::EvaluateResolvedStateForTime(const ETimeReactivePeriod TargetTime, FName& OutResolvedState, bool& OutEntityExists) const
{
	UTimeReactiveStateDefinition* IgnoredStateDefinition = nullptr;
	EvaluateResolvedStateForTime(TargetTime, nullptr, OutResolvedState, OutEntityExists, IgnoredStateDefinition);
}

void UTimeReactiveComponent::EvaluateResolvedStateForTime(
	const ETimeReactivePeriod TargetTime,
	const FGameplayTagContainer* AdditionalActiveFlags,
	FName& OutResolvedState,
	bool& OutEntityExists,
	UTimeReactiveStateDefinition*& OutStateDefinition) const
{
	FGameplayTagContainer ActiveFlags;
	CollectActiveFlagsForTime(TargetTime, ActiveFlags);

	if (AdditionalActiveFlags)
	{
		TArray<FGameplayTag> PreviewFlags;
		AdditionalActiveFlags->GetGameplayTagArray(PreviewFlags);
		for (const FGameplayTag& PreviewFlag : PreviewFlags)
		{
			if (PreviewFlag.IsValid())
			{
				ActiveFlags.AddTag(PreviewFlag);
			}
		}
	}

	if (RuleSet && RuleSet->TryResolveState(TargetTime, ActiveFlags, OutResolvedState, OutEntityExists, OutStateDefinition))
	{
		return;
	}

	OutResolvedState = NAME_None;
	OutEntityExists = true;
	OutStateDefinition = nullptr;
}

void UTimeReactiveComponent::EvaluateResolvedStateForTime(
	const ETimeReactivePeriod TargetTime,
	FName& OutResolvedState,
	bool& OutEntityExists,
	UTimeReactiveStateDefinition*& OutStateDefinition) const
{
	EvaluateResolvedStateForTime(TargetTime, nullptr, OutResolvedState, OutEntityExists, OutStateDefinition);
}

void UTimeReactiveComponent::CollectActiveFlagsForTime(
	const ETimeReactivePeriod TargetTime,
	FGameplayTagContainer& OutActiveFlags) const
{
	const FGameplayTagContainer LegacyFlags = PersistentFlags;

	OutActiveFlags.Reset();

	if (SavedFlagEvents.Num() == 0)
	{
		OutActiveFlags = LegacyFlags;

		TArray<FGameplayTag> LegacyActiveFlags;
		OutActiveFlags.GetGameplayTagArray(LegacyActiveFlags);
		for (const FGameplayTag& LegacyFlag : LegacyActiveFlags)
		{
			OutActiveFlags.AddTag(MakePeriodScopedFlagTag(ETimeReactivePeriod::Present, LegacyFlag));
		}

		return;
	}

	TMap<ETimeReactivePeriod, FGameplayTagContainer> ActiveFlagsByEventTime;

	for (const FTimeReactiveFlagEvent& FlagEvent : SavedFlagEvents)
	{
		if (!FlagEvent.FlagTag.IsValid() || !IsEventRelevantForTargetTime(FlagEvent.TimePeriod, TargetTime))
		{
			continue;
		}

		FGameplayTagContainer& EventTimeFlags = ActiveFlagsByEventTime.FindOrAdd(FlagEvent.TimePeriod);
		if (FlagEvent.bEnabled)
		{
			EventTimeFlags.AddTag(FlagEvent.FlagTag);
		}
		else
		{
			EventTimeFlags.RemoveTag(FlagEvent.FlagTag);
		}
	}

	for (const TPair<ETimeReactivePeriod, FGameplayTagContainer>& EventTimePair : ActiveFlagsByEventTime)
	{
		TArray<FGameplayTag> EventTimeFlags;
		EventTimePair.Value.GetGameplayTagArray(EventTimeFlags);
		for (const FGameplayTag& ActiveFlag : EventTimeFlags)
		{
			OutActiveFlags.AddTag(ActiveFlag);
			OutActiveFlags.AddTag(MakePeriodScopedFlagTag(EventTimePair.Key, ActiveFlag));
		}
	}
}

void UTimeReactiveComponent::AppendPersistentFlagEvent(
	const FGameplayTag FlagTag,
	const bool bEnabled,
	const ETimeReactivePeriod EventTimePeriod)
{
	FTimeReactiveFlagEvent& NewFlagEvent = SavedFlagEvents.AddDefaulted_GetRef();
	NewFlagEvent.TimePeriod = EventTimePeriod;
	NewFlagEvent.FlagTag = FlagTag;
	NewFlagEvent.bEnabled = bEnabled;
}

void UTimeReactiveComponent::MigrateLegacyPersistentFlagsToEvents()
{
	if (SavedFlagEvents.Num() > 0)
	{
		return;
	}

	TArray<FGameplayTag> LegacyFlags;
	PersistentFlags.GetGameplayTagArray(LegacyFlags);

	for (const FGameplayTag& LegacyFlag : LegacyFlags)
	{
		if (LegacyFlag.IsValid())
		{
			AppendPersistentFlagEvent(LegacyFlag, true, ETimeReactivePeriod::Present);
		}
	}
}

bool UTimeReactiveComponent::IsEventRelevantForTargetTime(
	const ETimeReactivePeriod EventTimePeriod,
	const ETimeReactivePeriod TargetTime)
{
	return static_cast<uint8>(EventTimePeriod) <= static_cast<uint8>(TargetTime);
}

FGameplayTag UTimeReactiveComponent::MakePeriodScopedFlagTag(
	const ETimeReactivePeriod EventTimePeriod,
	const FGameplayTag FlagTag)
{
	if (!FlagTag.IsValid())
	{
		return FGameplayTag();
	}

	const TCHAR* PeriodPrefix = EventTimePeriod == ETimeReactivePeriod::Future
		? TEXT("Future")
		: TEXT("Present");

	FString BaseFlagPath = FlagTag.GetTagName().ToString();
	BaseFlagPath.RemoveFromStart(TEXT("TimeReactive."));

	return FGameplayTag::RequestGameplayTag(
		FName(FString::Printf(TEXT("TimeReactive.%s.%s"), PeriodPrefix, *BaseFlagPath)),
		false);
}

FGameplayTag UTimeReactiveComponent::ResolveFlagTagFromName(const FName FlagName)
{
	if (FlagName.IsNone())
	{
		return FGameplayTag();
	}

	const FString FlagString = FlagName.ToString();
	const FName QualifiedFlagName = FlagString.StartsWith(TEXT("TimeReactive."))
		? FlagName
		: FName(FString::Printf(TEXT("TimeReactive.%s"), *FlagString));

	return FGameplayTag::RequestGameplayTag(QualifiedFlagName, false);
}

FGameplayTag UTimeReactiveComponent::GetChoppedFlagTag()
{
	return ResolveFlagTagFromName(FName(TEXT("Chopped")));
}

void UTimeReactiveComponent::MarkOwnerSaveDirty() const
{
	if (AActor* Owner = GetOwner())
	{
		if (UWorld* World = Owner->GetWorld())
		{
			if (UOwnSystemSaveSubsystem* SaveSubsystem = World->GetSubsystem<UOwnSystemSaveSubsystem>())
			{
				const FString SaveName = SaveSubsystem->GetCurrentSaveName().IsEmpty()
					? TEXT("OwnSystemSave")
					: SaveSubsystem->GetCurrentSaveName();
				const int32 SaveSlot = SaveSubsystem->GetCurrentSaveSlot() >= 0
					? SaveSubsystem->GetCurrentSaveSlot()
					: 0;

				// Prototype time-state changes should survive an immediate reload, so commit to disk now.
				SaveSubsystem->Save(SaveName, SaveSlot);
			}
		}
	}
}
