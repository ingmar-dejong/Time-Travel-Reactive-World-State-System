// Copyright Unchained.

#include "Time/TimeReactiveActor.h"

#include "Components/SceneComponent.h"
#include "Components/ChildActorComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Interaction/InteractableComponent.h"
#include "SaveSystemStatics.h"
#include "Time/TimeReactiveComponent.h"
#include "Time/TimeReactiveRuleSet.h"
#include "Time/TimeReactiveRootLinkComponent.h"
#include "Time/TimeReactiveRootFollower.h"
#include "Time/TimeReactiveStateDefinition.h"
#include "Time/TimeTravelSubsystem.h"

ATimeReactiveActor::ATimeReactiveActor()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	TimeReactiveComponent = CreateDefaultSubobject<UTimeReactiveComponent>(TEXT("TimeReactiveComponent"));

	EnsurePersistentIds();
}

void ATimeReactiveActor::BeginPlay()
{
	Super::BeginPlay();

	if (!USaveSystemStatics::LoadSingleActor(this))
	{
		if (UWorld* World = GetWorld())
		{
			if (UTimeTravelSubsystem* TimeTravelSubsystem = World->GetSubsystem<UTimeTravelSubsystem>())
			{
				TimeTravelSubsystem->SyncCurrentTimeFromSaveObject();
				TimeReactiveComponent->ResolveForTime(TimeTravelSubsystem->GetCurrentTimePeriod(), false);
				return;
			}
		}

		ResolveForCurrentTime(false);
	}
}

#if WITH_EDITOR
void ATimeReactiveActor::PostDuplicate(const EDuplicateMode::Type DuplicateMode)
{
	Super::PostDuplicate(DuplicateMode);

	if (DuplicateMode == EDuplicateMode::Normal)
	{
		ActorSaveGUID.Invalidate();
		EntityId.Invalidate();
		EnsurePersistentIds();
	}
}

void ATimeReactiveActor::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

#if WITH_EDITORONLY_DATA
	const FName PropertyName = PropertyChangedEvent.GetPropertyName();
	if (PropertyName == GET_MEMBER_NAME_CHECKED(ATimeReactiveActor, EditorPreviewMode) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(ATimeReactiveActor, EditorPreviewFlags) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(ATimeReactiveActor, EditorPreviewStateDefinition))
	{
		ApplyEditorPreview();
	}
#endif
}
#endif

void ATimeReactiveActor::PrepareForSave_Implementation()
{
}

void ATimeReactiveActor::Load_Implementation()
{
	if (UWorld* World = GetWorld())
	{
		if (UTimeTravelSubsystem* TimeTravelSubsystem = World->GetSubsystem<UTimeTravelSubsystem>())
		{
			TimeTravelSubsystem->SyncCurrentTimeFromSaveObject();
			TimeReactiveComponent->ResolveForTime(TimeTravelSubsystem->GetCurrentTimePeriod(), false);
			return;
		}
	}

	ResolveForCurrentTime(false);
}

bool ATimeReactiveActor::ShouldRespawn_Implementation() const
{
	return bShouldRespawnWhenMissing;
}

void ATimeReactiveActor::SetActorGUID_Implementation(const FGuid& SavedGUID)
{
	ActorSaveGUID = SavedGUID;

	if (!EntityId.IsValid())
	{
		EntityId = SavedGUID;
	}
}

FGuid ATimeReactiveActor::GetActorGUID_Implementation() const
{
	return ActorSaveGUID;
}

void ATimeReactiveActor::SetEntityId(const FGuid& NewEntityId, const bool bSaveActor)
{
	if (!NewEntityId.IsValid() || EntityId == NewEntityId)
	{
		return;
	}

	EntityId = NewEntityId;

	if (bSaveActor)
	{
		USaveSystemStatics::SaveSingleActor(this);
	}
}

void ATimeReactiveActor::ApplyTimePresentation()
{
	if (TimeReactiveComponent)
	{
		TimeReactiveComponent->ApplyTimeState();

		const bool bShouldExist = TimeReactiveComponent->DoesEntityExist();
		SetActorHiddenInGame(!bShouldExist);
		SetActorEnableCollision(bShouldExist);

#if WITH_EDITOR
		if (UWorld* World = GetWorld(); World && !World->IsGameWorld())
		{
			SetIsTemporarilyHiddenInEditor(!bShouldExist);

			TInlineComponentArray<USceneComponent*> SceneComponents(this);
			for (USceneComponent* SceneComponent : SceneComponents)
			{
				if (!IsValid(SceneComponent))
				{
					continue;
				}

				SceneComponent->SetVisibility(bShouldExist, true);
				SceneComponent->SetHiddenInGame(!bShouldExist, true);

				if (UPrimitiveComponent* PrimitiveComponent = Cast<UPrimitiveComponent>(SceneComponent))
				{
					PrimitiveComponent->SetCollisionEnabled(
						bShouldExist
							? ECollisionEnabled::QueryAndPhysics
							: ECollisionEnabled::NoCollision);
				}
			}
		}
#endif

		ApplyStateDefinitionPresentation();
		ApplyStateDefinitionInteraction();
	}

	OnTimePresentationApplied();
	RefreshLinkedTimeReactiveChildren();
}

void ATimeReactiveActor::ResolveForPresent(const bool bSaveActor)
{
	if (TimeReactiveComponent)
	{
		TimeReactiveComponent->ResolveForTime(ETimeReactivePeriod::Present, bSaveActor);
	}
}

void ATimeReactiveActor::ResolveForFuture(const bool bSaveActor)
{
	if (TimeReactiveComponent)
	{
		TimeReactiveComponent->ResolveForTime(ETimeReactivePeriod::Future, bSaveActor);
	}
}

void ATimeReactiveActor::ResolveForCurrentTime(const bool bSaveActor)
{
	if (TimeReactiveComponent)
	{
		TimeReactiveComponent->ResolveForCurrentTime(bSaveActor);
	}
}

void ATimeReactiveActor::RefreshLinkedTimeReactiveChildren()
{
	for (AActor* LinkedChild : LinkedTimeReactiveChildren)
	{
		if (!IsValid(LinkedChild))
		{
			continue;
		}

		TInlineComponentArray<UTimeReactiveRootLinkComponent*> RootLinkComponents(LinkedChild);
		for (UTimeReactiveRootLinkComponent* RootLinkComponent : RootLinkComponents)
		{
			if (IsValid(RootLinkComponent))
			{
				RootLinkComponent->RefreshFromRootTimeState();
			}
		}
	}
}

void ATimeReactiveActor::PrintCausalityOverview() const
{
	UE_LOG(LogTemp, Display, TEXT("[TimeReactive] Root: %s"), *GetName());

	if (TimeReactiveComponent && TimeReactiveComponent->GetCurrentResolvedStateDefinition())
	{
		UE_LOG(
			LogTemp,
			Display,
			TEXT("[TimeReactive] Current State: %s (%s), Exists=%s"),
			*TimeReactiveComponent->GetCurrentResolvedState().ToString(),
			*GetNameSafe(TimeReactiveComponent->GetCurrentResolvedStateDefinition()),
			TimeReactiveComponent->DoesEntityExist() ? TEXT("true") : TEXT("false"));
	}

	const UTimeReactiveRuleSet* RuleSet = TimeReactiveComponent ? TimeReactiveComponent->GetRuleSet() : nullptr;
	UE_LOG(LogTemp, Display, TEXT("[TimeReactive] RuleSet: %s"), *GetNameSafe(RuleSet));

	if (RuleSet)
	{
		const TArray<FTimeReactiveFlagRule> SortedRules =
			UTimeReactiveRuleSet::GetRulesSortedByPriority(RuleSet->Rules);
		for (const FTimeReactiveFlagRule& Rule : SortedRules)
		{
			UE_LOG(
				LogTemp,
				Display,
				TEXT("[TimeReactive] Rule Priority=%d -> %s | %s"),
				Rule.Priority,
				*GetNameSafe(Rule.StateDefinition),
				*UTimeReactiveRuleSet::DescribeRuleConditions(Rule));
		}
	}

	UE_LOG(LogTemp, Display, TEXT("[TimeReactive] Linked Followers: %d"), LinkedTimeReactiveChildren.Num());
	for (const AActor* LinkedChild : LinkedTimeReactiveChildren)
	{
		if (!IsValid(LinkedChild))
		{
			continue;
		}

		UE_LOG(LogTemp, Display, TEXT("[TimeReactive]   Follower: %s"), *LinkedChild->GetName());
	}

	if (!GetWorld())
	{
		return;
	}

	UE_LOG(LogTemp, Display, TEXT("[TimeReactive] Incoming Event Sources:"));

	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* CandidateActor = *It;
		if (!IsValid(CandidateActor))
		{
			continue;
		}

		TInlineComponentArray<UTimeReactiveRootLinkComponent*> RootLinkComponents(CandidateActor);
		for (const UTimeReactiveRootLinkComponent* RootLinkComponent : RootLinkComponents)
		{
			if (!IsValid(RootLinkComponent) || RootLinkComponent->GetRootTimeReactiveActor() != this)
			{
				continue;
			}

			TArray<FGameplayTag> DeclaredFlags;
			RootLinkComponent->GetDeclaredRootFlags().GetGameplayTagArray(DeclaredFlags);
			DeclaredFlags.Sort(
				[](const FGameplayTag& LeftFlag, const FGameplayTag& RightFlag)
				{
					return LeftFlag.ToString() < RightFlag.ToString();
				});

			TArray<FString> DeclaredFlagStrings;
			for (const FGameplayTag& DeclaredFlag : DeclaredFlags)
			{
				DeclaredFlagStrings.Add(DeclaredFlag.ToString());
			}

			const bool bIsFollower = LinkedTimeReactiveChildren.Contains(CandidateActor)
				|| CandidateActor->Implements<UTimeReactiveRootFollower>();

			UE_LOG(
				LogTemp,
				Display,
				TEXT("[TimeReactive]   %s | Flags=[%s] | Follower=%s"),
				*CandidateActor->GetName(),
				*FString::Join(DeclaredFlagStrings, TEXT(", ")),
				bIsFollower ? TEXT("true") : TEXT("false"));
		}
	}
}

void ATimeReactiveActor::OnTimePresentationApplied_Implementation()
{
}

void ATimeReactiveActor::ApplyStateDefinitionPresentation()
{
	if (!TimeReactiveComponent)
	{
		return;
	}

	const UTimeReactiveStateDefinition* StateDefinition =
		TimeReactiveComponent->GetCurrentResolvedStateDefinition();
	if (!StateDefinition)
	{
		return;
	}

	if (bApplyStateStaticMesh && StateDefinition->StaticMesh)
	{
		UStaticMeshComponent* TargetStaticMeshComponent = nullptr;

		TInlineComponentArray<UStaticMeshComponent*> StaticMeshComponents(this);
		for (UStaticMeshComponent* StaticMeshComponent : StaticMeshComponents)
		{
			if (!IsValid(StaticMeshComponent))
			{
				continue;
			}

			if (StateStaticMeshComponentName.IsNone() ||
				StaticMeshComponent->GetFName() == StateStaticMeshComponentName)
			{
				TargetStaticMeshComponent = StaticMeshComponent;
				break;
			}
		}

		if (TargetStaticMeshComponent)
		{
			TargetStaticMeshComponent->SetStaticMesh(StateDefinition->StaticMesh);
		}
	}

	for (const FTimeReactivePresentationOverride& PresentationOverride : StateDefinition->PresentationOverrides)
	{
		ApplyPresentationOverride(PresentationOverride);
	}
}

void ATimeReactiveActor::ApplyStateDefinitionInteraction()
{
	const bool bShouldExist = TimeReactiveComponent && TimeReactiveComponent->DoesEntityExist();
	const UTimeReactiveStateDefinition* StateDefinition =
		TimeReactiveComponent ? TimeReactiveComponent->GetCurrentResolvedStateDefinition() : nullptr;
	const bool bShouldEnableInteraction =
		bShouldExist && (!StateDefinition || StateDefinition->bInteractionEnabled);

	TInlineComponentArray<UOwnSystemInteractableComponent*> InteractableComponents(this);
	for (UOwnSystemInteractableComponent* InteractableComponent : InteractableComponents)
	{
		if (!IsValid(InteractableComponent))
		{
			continue;
		}

		if (bShouldEnableInteraction)
		{
			InteractableComponent->Activate(true);
		}
		else
		{
			InteractableComponent->Deactivate();
		}
	}
}

void ATimeReactiveActor::ApplyPresentationOverride(const FTimeReactivePresentationOverride& PresentationOverride)
{
	TInlineComponentArray<UActorComponent*> Components(this);
	for (UActorComponent* Component : Components)
	{
		if (!IsValid(Component) || !DoesComponentMatchPresentationOverride(Component, PresentationOverride))
		{
			continue;
		}

		if (PresentationOverride.bApplyVisibility)
		{
			if (USceneComponent* SceneComponent = Cast<USceneComponent>(Component))
			{
				SceneComponent->SetVisibility(PresentationOverride.bVisible, true);
				SceneComponent->SetHiddenInGame(!PresentationOverride.bVisible, true);
			}

			if (UChildActorComponent* ChildActorComponent = Cast<UChildActorComponent>(Component))
			{
				if (AActor* ChildActor = ChildActorComponent->GetChildActor())
				{
					ChildActor->SetActorHiddenInGame(!PresentationOverride.bVisible);
				}
			}
		}

		if (PresentationOverride.bApplyCollision)
		{
			if (UPrimitiveComponent* PrimitiveComponent = Cast<UPrimitiveComponent>(Component))
			{
				PrimitiveComponent->SetCollisionEnabled(
					PresentationOverride.bCollisionEnabled
						? ECollisionEnabled::QueryAndPhysics
						: ECollisionEnabled::NoCollision);
			}

			if (UChildActorComponent* ChildActorComponent = Cast<UChildActorComponent>(Component))
			{
				if (AActor* ChildActor = ChildActorComponent->GetChildActor())
				{
					ChildActor->SetActorEnableCollision(PresentationOverride.bCollisionEnabled);
				}
			}
		}

		if (PresentationOverride.bApplyStaticMesh && PresentationOverride.StaticMesh)
		{
			if (UStaticMeshComponent* StaticMeshComponent = Cast<UStaticMeshComponent>(Component))
			{
				StaticMeshComponent->SetStaticMesh(PresentationOverride.StaticMesh);
			}
		}

		if (PresentationOverride.bApplyInteractionEnabled)
		{
			if (UOwnSystemInteractableComponent* InteractableComponent = Cast<UOwnSystemInteractableComponent>(Component))
			{
				if (PresentationOverride.bInteractionEnabled)
				{
					InteractableComponent->Activate(true);
				}
				else
				{
					InteractableComponent->Deactivate();
				}
			}
		}
	}
}

bool ATimeReactiveActor::DoesComponentMatchPresentationOverride(
	const UActorComponent* Component,
	const FTimeReactivePresentationOverride& PresentationOverride) const
{
	if (!IsValid(Component))
	{
		return false;
	}

	if (!PresentationOverride.TargetComponentName.IsNone() &&
		Component->GetFName() == PresentationOverride.TargetComponentName)
	{
		return true;
	}

	if (!PresentationOverride.TargetComponentTag.IsNone() &&
		Component->ComponentHasTag(PresentationOverride.TargetComponentTag))
	{
		return true;
	}

	return false;
}

void ATimeReactiveActor::EnsurePersistentIds()
{
	USaveSystemStatics::CreateSaveGuid(ActorSaveGUID);

	if (!EntityId.IsValid())
	{
		EntityId = ActorSaveGUID;
	}
}

#if WITH_EDITOR
void ATimeReactiveActor::ApplyEditorPreview()
{
#if WITH_EDITORONLY_DATA
	switch (EditorPreviewMode)
	{
	case ETimeReactiveEditorPreviewMode::Present:
		ApplyPeriodEditorPreview(ETimeReactivePeriod::Present);
		break;

	case ETimeReactiveEditorPreviewMode::Future:
		ApplyPeriodEditorPreview(ETimeReactivePeriod::Future);
		break;

	case ETimeReactiveEditorPreviewMode::All:
	default:
		ApplyAllEditorPreview();
		break;
	}
#endif
}

void ATimeReactiveActor::PreviewEditorStateDefinition(
	UTimeReactiveStateDefinition* PreviewStateDefinition,
	const ETimeReactiveEditorPreviewMode PreviewMode)
{
	EditorPreviewStateDefinition = PreviewStateDefinition;
	EditorPreviewMode = PreviewMode;
	ApplyEditorPreview();
}

void ATimeReactiveActor::ClearEditorStateDefinitionPreview()
{
	EditorPreviewStateDefinition = nullptr;
	ApplyEditorPreview();
}

void ATimeReactiveActor::PreviewEditorScenario(
	const ETimeReactiveEditorPreviewMode PreviewMode,
	const FGameplayTagContainer& PreviewFlags)
{
	EditorPreviewStateDefinition = nullptr;
	EditorPreviewMode = PreviewMode;
	EditorPreviewFlags = PreviewFlags;
	ApplyEditorPreview();
}

void ATimeReactiveActor::ApplyEditorPreviewToAllTimeReactiveActors()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

#if WITH_EDITORONLY_DATA
	for (TActorIterator<ATimeReactiveActor> It(World); It; ++It)
	{
		ATimeReactiveActor* TimeReactiveActor = *It;
		if (!IsValid(TimeReactiveActor))
		{
			continue;
		}

		TimeReactiveActor->EditorPreviewMode = EditorPreviewMode;
		TimeReactiveActor->EditorPreviewFlags = EditorPreviewFlags;
		TimeReactiveActor->EditorPreviewStateDefinition = EditorPreviewStateDefinition;
		TimeReactiveActor->ApplyEditorPreview();
	}

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		if (!IsValid(Actor))
		{
			continue;
		}

		TInlineComponentArray<UTimeReactiveRootLinkComponent*> RootLinkComponents(Actor);
		for (UTimeReactiveRootLinkComponent* RootLinkComponent : RootLinkComponents)
		{
			if (IsValid(RootLinkComponent))
			{
				RootLinkComponent->RefreshFromRootTimeState();
			}
		}
	}
#endif
}

void ATimeReactiveActor::ApplyAllEditorPreview()
{
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);

	TInlineComponentArray<USceneComponent*> SceneComponents(this);
	for (USceneComponent* SceneComponent : SceneComponents)
	{
		if (!IsValid(SceneComponent))
		{
			continue;
		}

		SceneComponent->SetVisibility(true, true);
		SceneComponent->SetHiddenInGame(false, true);

		if (UPrimitiveComponent* PrimitiveComponent = Cast<UPrimitiveComponent>(SceneComponent))
		{
			PrimitiveComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		}

		if (UChildActorComponent* ChildActorComponent = Cast<UChildActorComponent>(SceneComponent))
		{
			if (AActor* ChildActor = ChildActorComponent->GetChildActor())
			{
				ChildActor->SetActorHiddenInGame(false);
				ChildActor->SetActorEnableCollision(true);
			}
		}
	}
}

void ATimeReactiveActor::ApplyPeriodEditorPreview(const ETimeReactivePeriod PreviewPeriod)
{
	if (!TimeReactiveComponent)
	{
		return;
	}

	if (EditorPreviewStateDefinition)
	{
		TimeReactiveComponent->PreviewApplyResolvedState(
			PreviewPeriod,
			EditorPreviewStateDefinition);
		return;
	}

	TimeReactiveComponent->PreviewResolveForTime(PreviewPeriod, EditorPreviewFlags);
}
#endif
