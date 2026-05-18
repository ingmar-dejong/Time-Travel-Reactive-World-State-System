// Copyright Unchained.

#include "Time/TimeReactiveRootLinkComponent.h"

#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Time/TimeReactiveActor.h"
#include "Time/TimeReactiveComponent.h"
#include "Time/TimeReactiveRootFollower.h"

UTimeReactiveRootLinkComponent::UTimeReactiveRootLinkComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

UTimeReactiveComponent* UTimeReactiveRootLinkComponent::GetRootTimeReactiveComponent() const
{
	return IsValid(RootTimeReactiveActor)
		? RootTimeReactiveActor->GetTimeReactiveComponent()
		: nullptr;
}

void UTimeReactiveRootLinkComponent::SetRootTimeReactiveActor(ATimeReactiveActor* NewRootTimeReactiveActor)
{
	RootTimeReactiveActor = NewRootTimeReactiveActor;
}

bool UTimeReactiveRootLinkComponent::SetRootPersistentTag(
	const FGameplayTag FlagTag,
	const bool bEnabled,
	const bool bSaveActor)
{
	return SetRootPersistentTagForTime(
		FlagTag,
		bEnabled,
		IsValid(GetRootTimeReactiveComponent())
			? GetRootTimeReactiveComponent()->GetCurrentTimePeriod()
			: ETimeReactivePeriod::Present,
		bSaveActor);
}

bool UTimeReactiveRootLinkComponent::SetRootPersistentTagForTime(
	const FGameplayTag FlagTag,
	const bool bEnabled,
	const ETimeReactivePeriod EventTimePeriod,
	const bool bSaveActor)
{
	UTimeReactiveComponent* RootTimeReactiveComponent = GetRootTimeReactiveComponent();
	if (!IsValid(RootTimeReactiveComponent) || !FlagTag.IsValid())
	{
		return false;
	}

	RootTimeReactiveComponent->SetPersistentTagForTime(
		FlagTag,
		bEnabled,
		EventTimePeriod,
		bSaveActor);
	return true;
}

bool UTimeReactiveRootLinkComponent::SetRootPersistentFlag(
	const FName FlagName,
	const bool bEnabled,
	const bool bSaveActor)
{
	UTimeReactiveComponent* RootTimeReactiveComponent = GetRootTimeReactiveComponent();
	if (!IsValid(RootTimeReactiveComponent) || FlagName.IsNone())
	{
		return false;
	}

	RootTimeReactiveComponent->SetPersistentFlag(
		FlagName,
		bEnabled,
		bSaveActor);
	return true;
}

bool UTimeReactiveRootLinkComponent::SetRootPersistentFlagForTime(
	const FName FlagName,
	const bool bEnabled,
	const ETimeReactivePeriod EventTimePeriod,
	const bool bSaveActor)
{
	UTimeReactiveComponent* RootTimeReactiveComponent = GetRootTimeReactiveComponent();
	if (!IsValid(RootTimeReactiveComponent) || FlagName.IsNone())
	{
		return false;
	}

	RootTimeReactiveComponent->SetPersistentFlagForTime(
		FlagName,
		bEnabled,
		EventTimePeriod,
		bSaveActor);
	return true;
}

void UTimeReactiveRootLinkComponent::RefreshFromRootTimeState()
{
	ApplyLinkedActorVisibilityForRootTimePeriod();

	UTimeReactiveComponent* RootTimeReactiveComponent = GetRootTimeReactiveComponent();
	if (!IsValid(RootTimeReactiveComponent))
	{
		OnRootTimeStateApplied(NAME_None, nullptr, false);

		if (AActor* Owner = GetOwner();
			IsValid(Owner) && Owner->Implements<UTimeReactiveRootFollower>())
		{
			ITimeReactiveRootFollower::Execute_OnLinkedRootTimeStateApplied(
				Owner,
				NAME_None,
				nullptr,
				false);
		}

		return;
	}

	OnRootTimeStateApplied(
		RootTimeReactiveComponent->GetCurrentResolvedState(),
		RootTimeReactiveComponent->GetCurrentResolvedStateDefinition(),
		RootTimeReactiveComponent->DoesEntityExist());

	if (AActor* Owner = GetOwner();
		IsValid(Owner) && Owner->Implements<UTimeReactiveRootFollower>())
	{
		ITimeReactiveRootFollower::Execute_OnLinkedRootTimeStateApplied(
			Owner,
			RootTimeReactiveComponent->GetCurrentResolvedState(),
			RootTimeReactiveComponent->GetCurrentResolvedStateDefinition(),
		RootTimeReactiveComponent->DoesEntityExist());
	}
}

bool UTimeReactiveRootLinkComponent::IsFollowerLink() const
{
	const AActor* Owner = GetOwner();
	return bApplyVisibilityFromRootTimePeriod ||
		(IsValid(Owner) && Owner->Implements<UTimeReactiveRootFollower>());
}

void UTimeReactiveRootLinkComponent::ApplyLinkedActorVisibilityForRootTimePeriod()
{
	if (!bApplyVisibilityFromRootTimePeriod)
	{
		return;
	}

	UTimeReactiveComponent* RootTimeReactiveComponent = GetRootTimeReactiveComponent();
	if (!IsValid(RootTimeReactiveComponent))
	{
		return;
	}

	AActor* Owner = GetOwner();
	if (!IsValid(Owner))
	{
		return;
	}

	const bool bShouldBeVisible =
		RootTimeReactiveComponent->GetCurrentTimePeriod() == ETimeReactivePeriod::Future
			? bVisibleInFuture
			: bVisibleInPresent;

	Owner->SetActorHiddenInGame(!bShouldBeVisible);

#if WITH_EDITOR
	if (UWorld* World = Owner->GetWorld(); World && !World->IsGameWorld())
	{
		Owner->SetIsTemporarilyHiddenInEditor(!bShouldBeVisible);

		TInlineComponentArray<USceneComponent*> SceneComponents(Owner);
		for (USceneComponent* SceneComponent : SceneComponents)
		{
			if (!IsValid(SceneComponent))
			{
				continue;
			}

			SceneComponent->SetVisibility(bShouldBeVisible, true);
			SceneComponent->SetHiddenInGame(!bShouldBeVisible, true);
		}
	}
#endif

	if (bSyncCollisionToVisibility)
	{
		Owner->SetActorEnableCollision(bShouldBeVisible);
	}

	if (bSyncPhysicsToVisibility)
	{
		CacheLinkedActorPhysicsSimulationState();
		SetLinkedActorPhysicsSimulationEnabled(bShouldBeVisible);
	}
}

void UTimeReactiveRootLinkComponent::CacheLinkedActorPhysicsSimulationState()
{
	AActor* Owner = GetOwner();
	if (!IsValid(Owner))
	{
		return;
	}

	TInlineComponentArray<UPrimitiveComponent*> PrimitiveComponents(Owner);
	for (UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
	{
		if (!IsValid(PrimitiveComponent) || CachedSimulatePhysicsByComponent.Contains(PrimitiveComponent))
		{
			continue;
		}

		CachedSimulatePhysicsByComponent.Add(
			PrimitiveComponent,
			PrimitiveComponent->IsSimulatingPhysics());
	}
}

void UTimeReactiveRootLinkComponent::SetLinkedActorPhysicsSimulationEnabled(const bool bEnabled)
{
	for (const TPair<TWeakObjectPtr<UPrimitiveComponent>, bool>& SimulatePhysicsPair : CachedSimulatePhysicsByComponent)
	{
		UPrimitiveComponent* PrimitiveComponent = SimulatePhysicsPair.Key.Get();
		if (!IsValid(PrimitiveComponent))
		{
			continue;
		}

		const bool bShouldSimulatePhysics = bEnabled && SimulatePhysicsPair.Value;
		if (PrimitiveComponent->IsSimulatingPhysics() != bShouldSimulatePhysics)
		{
			PrimitiveComponent->SetSimulatePhysics(bShouldSimulatePhysics);
		}
	}
}
