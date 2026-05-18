// Copyright Unchained.

#pragma once

#include "CharacterCreator/OwnSystemSaveWithCreatorData.h"
#include "Time/TimeReactiveComponent.h"
#include "UnchainedOwnSystemSave.generated.h"

/**
 * Project-specific save object that extends OwnSystem's creator-data save with
 * additional world state required by Unchained systems.
 */
UCLASS()
class UNCHAINED_API UUnchainedOwnSystemSave : public UOwnSystemSaveWithCreatorData
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadWrite, SaveGame, Category = "Time Travel")
	ETimeReactivePeriod SavedTimePeriod = ETimeReactivePeriod::Present;
};
