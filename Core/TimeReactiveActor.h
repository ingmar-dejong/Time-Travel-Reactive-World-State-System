// Copyright Unchained.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "OwnSystemSavableActor.h"
#include "Time/TimeReactiveComponent.h"
#include "TimeReactiveActor.generated.h"

/**
 * Base actor for world objects that need persistent timeline state.
 *
 * OwnSystem Save System uses the stable GUID on this actor to serialize
 * SaveGame properties on both the actor and its time-reactive component.
 */
UCLASS(Blueprintable)
class UNCHAINED_API ATimeReactiveActor : public AActor, public IOwnSystemSavableActor
{
	GENERATED_BODY()

public:
	ATimeReactiveActor();

	virtual void BeginPlay() override;

#if WITH_EDITOR
	virtual void PostDuplicate(EDuplicateMode::Type DuplicateMode) override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	virtual void PrepareForSave_Implementation() override;
	virtual void Load_Implementation() override;
	virtual bool ShouldRespawn_Implementation() const override;
	virtual void SetActorGUID_Implementation(const FGuid& SavedGUID) override;
	virtual FGuid GetActorGUID_Implementation() const override;

	UFUNCTION(BlueprintCallable, Category = "Time Reactive")
	UTimeReactiveComponent* GetTimeReactiveComponent() const { return TimeReactiveComponent; }

	UFUNCTION(BlueprintCallable, Category = "Time Reactive")
	FGuid GetEntityId() const { return EntityId; }

	UFUNCTION(BlueprintCallable, Category = "Time Reactive")
	void SetEntityId(const FGuid& NewEntityId, bool bSaveActor = true);

	UFUNCTION(BlueprintCallable, Category = "Time Reactive")
	void ApplyTimePresentation();

	UFUNCTION(BlueprintCallable, Category = "Time Reactive")
	void ResolveForPresent(bool bSaveActor = false);

	UFUNCTION(BlueprintCallable, Category = "Time Reactive")
	void ResolveForFuture(bool bSaveActor = false);

	UFUNCTION(BlueprintCallable, Category = "Time Reactive")
	void ResolveForCurrentTime(bool bSaveActor = false);

	UFUNCTION(BlueprintCallable, Category = "Time Reactive")
	void RefreshLinkedTimeReactiveChildren();

	const TArray<TObjectPtr<AActor>>& GetLinkedTimeReactiveChildren() const
	{
		return LinkedTimeReactiveChildren;
	}

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Time Reactive|Debug")
	void PrintCausalityOverview() const;

#if WITH_EDITOR
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Time Reactive|Editor Preview")
	void ApplyEditorPreview();

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Time Reactive|Editor Preview")
	void ApplyEditorPreviewToAllTimeReactiveActors();

	void PreviewEditorStateDefinition(
		UTimeReactiveStateDefinition* PreviewStateDefinition,
		ETimeReactiveEditorPreviewMode PreviewMode);
	void ClearEditorStateDefinitionPreview();
	void PreviewEditorScenario(
		ETimeReactiveEditorPreviewMode PreviewMode,
		const FGameplayTagContainer& PreviewFlags);
#endif

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<class USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UTimeReactiveComponent> TimeReactiveComponent;

	// Stable identity used by OwnSystem Save System.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame, Category = "Time Reactive")
	FGuid ActorSaveGUID;

	// Logical identity for the time entity. Defaults to the actor save GUID.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame, Category = "Time Reactive")
	FGuid EntityId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame, Category = "Time Reactive")
	FName RuleSetId = NAME_None;

	// Runtime-spawned actors can opt into OwnSystem respawn behaviour.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame, Category = "Time Reactive")
	bool bShouldRespawnWhenMissing = false;

	UFUNCTION(BlueprintNativeEvent, Category = "Time Reactive")
	void OnTimePresentationApplied();
	virtual void OnTimePresentationApplied_Implementation();

	void ApplyStateDefinitionPresentation();
	void ApplyStateDefinitionInteraction();

	void ApplyPresentationOverride(const struct FTimeReactivePresentationOverride& PresentationOverride);
	bool DoesComponentMatchPresentationOverride(const UActorComponent* Component, const struct FTimeReactivePresentationOverride& PresentationOverride) const;

	void EnsurePersistentIds();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time Reactive|Presentation")
	bool bApplyStateStaticMesh = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time Reactive|Presentation")
	FName StateStaticMeshComponentName = NAME_None;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Time Reactive|Root Links")
	TArray<TObjectPtr<AActor>> LinkedTimeReactiveChildren;

#if WITH_EDITORONLY_DATA
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Time Reactive|Editor Preview")
	ETimeReactiveEditorPreviewMode EditorPreviewMode = ETimeReactiveEditorPreviewMode::All;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Time Reactive|Editor Preview", meta = (Categories = "TimeReactive"))
	FGameplayTagContainer EditorPreviewFlags;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Time Reactive|Editor Preview")
	TObjectPtr<class UTimeReactiveStateDefinition> EditorPreviewStateDefinition;
#endif

#if WITH_EDITOR
	void ApplyAllEditorPreview();
	void ApplyPeriodEditorPreview(ETimeReactivePeriod PreviewPeriod);
#endif
};
