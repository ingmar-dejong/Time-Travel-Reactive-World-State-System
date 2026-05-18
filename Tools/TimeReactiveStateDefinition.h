// Copyright Unchained.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "TimeReactiveStateDefinition.generated.h"

USTRUCT(BlueprintType)
struct UNCHAINED_API FTimeReactivePresentationOverride
{
	GENERATED_BODY()

	// Match one exact component by name.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time Reactive|Presentation")
	FName TargetComponentName = NAME_None;

	// Or match one or more components by ComponentTags.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time Reactive|Presentation")
	FName TargetComponentTag = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time Reactive|Presentation")
	bool bApplyVisibility = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time Reactive|Presentation", meta = (EditCondition = "bApplyVisibility"))
	bool bVisible = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time Reactive|Presentation")
	bool bApplyCollision = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time Reactive|Presentation", meta = (EditCondition = "bApplyCollision"))
	bool bCollisionEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time Reactive|Presentation")
	bool bApplyStaticMesh = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time Reactive|Presentation", meta = (EditCondition = "bApplyStaticMesh"))
	TObjectPtr<class UStaticMesh> StaticMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time Reactive|Presentation")
	bool bApplyInteractionEnabled = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time Reactive|Presentation", meta = (EditCondition = "bApplyInteractionEnabled"))
	bool bInteractionEnabled = true;
};

/**
 * Reusable state definition for a resolved time-reactive state.
 */
UCLASS(BlueprintType)
class UNCHAINED_API UTimeReactiveStateDefinition : public UDataAsset
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Time Reactive")
	FName GetStateId() const;

	UFUNCTION(BlueprintPure, Category = "Time Reactive")
	FText GetDesignerDisplayName() const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time Reactive")
	FName StateId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time Reactive")
	FText DesignerDisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time Reactive")
	FText DesignerDescription;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time Reactive")
	bool bEntityExists = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time Reactive|Presentation")
	TObjectPtr<class UStaticMesh> StaticMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time Reactive|Presentation")
	TObjectPtr<class UTexture2D> PreviewImage;

	// Toggles OwnSystem Pro interactables on this actor through
	// UOwnSystemInteractableComponent Activate/Deactivate.
	// This only controls whether interaction is available in this state;
	// state-specific slot/behavior swaps still need actor-specific logic.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time Reactive|Presentation")
	bool bInteractionEnabled = true;

	// Optional per-component overrides for multi-part actors.
	// Use TargetComponentTag to control a whole group such as PresentFarm or FutureFarm.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time Reactive|Presentation")
	TArray<FTimeReactivePresentationOverride> PresentationOverrides;
};
