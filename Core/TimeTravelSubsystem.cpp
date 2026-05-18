// Copyright Unchained.

#include "Time/TimeTravelSubsystem.h"

#include "EngineUtils.h"
#include "Subsystems/OwnSystemSaveSubsystem.h"
#include "Time/TimeReactiveActor.h"
#include "Time/TimeReactiveComponent.h"
#include "Time/UnchainedOwnSystemSave.h"

void UTimeTravelSubsystem::SetCurrentTimePeriod(const ETimeReactivePeriod NewTimePeriod)
{
	SyncCurrentTimeFromSaveObject();

	if (CurrentTimePeriod == NewTimePeriod)
	{
		return;
	}

	CurrentTimePeriod = NewTimePeriod;
	bTimeInitializedFromSaveObject = true;
	PersistCurrentTimeToSave();
	ResolveAllTimeReactiveActors();
}

void UTimeTravelSubsystem::SetPresent()
{
	SetCurrentTimePeriod(ETimeReactivePeriod::Present);
}

void UTimeTravelSubsystem::SetFuture()
{
	SetCurrentTimePeriod(ETimeReactivePeriod::Future);
}

void UTimeTravelSubsystem::ResolveAllTimeReactiveActors()
{
	SyncCurrentTimeFromSaveObject();

	if (!GetWorld())
	{
		return;
	}

	for (TActorIterator<ATimeReactiveActor> It(GetWorld()); It; ++It)
	{
		ATimeReactiveActor* TimeReactiveActor = *It;
		if (IsValid(TimeReactiveActor))
		{
			switch (CurrentTimePeriod)
			{
			case ETimeReactivePeriod::Future:
				TimeReactiveActor->ResolveForFuture(false);
				break;

			case ETimeReactivePeriod::Present:
			default:
				TimeReactiveActor->ResolveForPresent(false);
				break;
			}
		}
	}
}

void UTimeTravelSubsystem::SyncCurrentTimeFromSaveObject()
{
	if (bTimeInitializedFromSaveObject || !GetWorld())
	{
		return;
	}

	if (UOwnSystemSaveSubsystem* SaveSubsystem = GetWorld()->GetSubsystem<UOwnSystemSaveSubsystem>())
	{
		if (UUnchainedOwnSystemSave* UnchainedSave = Cast<UUnchainedOwnSystemSave>(SaveSubsystem->GetSaveObject()))
		{
			CurrentTimePeriod = UnchainedSave->SavedTimePeriod;
			bTimeInitializedFromSaveObject = true;
		}
	}
}

void UTimeTravelSubsystem::PersistCurrentTimeToSave()
{
	if (!GetWorld())
	{
		return;
	}

	if (UOwnSystemSaveSubsystem* SaveSubsystem = GetWorld()->GetSubsystem<UOwnSystemSaveSubsystem>())
	{
		if (!SaveSubsystem->GetSaveObject())
		{
			SaveSubsystem->UpdateSaveObject(true);
		}

		if (UUnchainedOwnSystemSave* UnchainedSave = Cast<UUnchainedOwnSystemSave>(SaveSubsystem->GetSaveObject()))
		{
			UnchainedSave->SavedTimePeriod = CurrentTimePeriod;

			const FString SaveName = SaveSubsystem->GetCurrentSaveName().IsEmpty()
				? TEXT("OwnSystemSave")
				: SaveSubsystem->GetCurrentSaveName();
			const int32 SaveSlot = SaveSubsystem->GetCurrentSaveSlot() >= 0
				? SaveSubsystem->GetCurrentSaveSlot()
				: 0;

			SaveSubsystem->Save(SaveName, SaveSlot);
		}
	}
}
