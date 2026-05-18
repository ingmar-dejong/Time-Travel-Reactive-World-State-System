// Copyright Unchained.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Time/TimeReactiveComponent.h"
#include "TimeTravelSubsystem.generated.h"

/**
 * Minimal world-level owner for the current time period used by the prototype
 * time-travel slice. It can resolve all time-reactive actors in the world when
 * the active period changes.
 */
UCLASS()
class UNCHAINED_API UTimeTravelSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Time Travel")
	ETimeReactivePeriod GetCurrentTimePeriod() { return CurrentTimePeriod; }

	UFUNCTION(BlueprintCallable, Category = "Time Travel")
	void SetCurrentTimePeriod(ETimeReactivePeriod NewTimePeriod);

	UFUNCTION(BlueprintCallable, Category = "Time Travel")
	void SetPresent();

	UFUNCTION(BlueprintCallable, Category = "Time Travel")
	void SetFuture();

	UFUNCTION(BlueprintCallable, Category = "Time Travel")
	void ResolveAllTimeReactiveActors();

	void SyncCurrentTimeFromSaveObject();

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time Travel")
	ETimeReactivePeriod CurrentTimePeriod = ETimeReactivePeriod::Present;

	bool bTimeInitializedFromSaveObject = false;

	void PersistCurrentTimeToSave();
};
