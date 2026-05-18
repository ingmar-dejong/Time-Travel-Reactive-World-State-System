// Copyright Unchained.

#include "Time/TimeReactiveStateDefinition.h"

FName UTimeReactiveStateDefinition::GetStateId() const
{
	return StateId.IsNone() ? GetFName() : StateId;
}

FText UTimeReactiveStateDefinition::GetDesignerDisplayName() const
{
	if (!DesignerDisplayName.IsEmpty())
	{
		return DesignerDisplayName;
	}

	return FText::FromName(GetStateId());
}
