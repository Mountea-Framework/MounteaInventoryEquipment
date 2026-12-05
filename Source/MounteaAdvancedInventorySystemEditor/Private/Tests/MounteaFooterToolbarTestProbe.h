// Copyright (C) 2026 Dominik (Pavlicek) Morse. All rights reserved.
//
// Developed for the Mountea Framework as a free tool. This solution is provided
// for use and sharing without charge. Redistribution is allowed under the following conditions:
//
// - You may use this solution in commercial products, provided the product is not
//   this solution itself (or unless significant modifications have been made to the solution).
// - You may not resell or redistribute the original, unmodified solution.
//
// For more information, visit: https://mountea.tools

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/Widgets/Toolbar/MounteaAdvancedInventoryFooterToolbarWidgetInterface.h"
#include "MounteaFooterToolbarTestProbe.generated.h"

/** Native dispatch probe for footer statics automation; owns no gameplay state. */
UCLASS(Transient, NotBlueprintable)
class UMounteaFooterToolbarTestProbe : public UObject, public IMounteaAdvancedInventoryFooterToolbarWidgetInterface
{
	GENERATED_BODY()

public:
	mutable int32 GetCalls = 0;
	int32 MutationCalls = 0;
	FName LastOperation;
	const UMounteaJsonObject* LastPayload = nullptr;
	UMounteaJsonObject* Snapshot = nullptr;

	virtual UMounteaJsonObject* GetFooterActions_Implementation() const override
	{
		++GetCalls;
		return Snapshot;
	}

	virtual void SetFooterActions_Implementation(const UMounteaJsonObject* Payload) override
	{
		Record(TEXT("Set"), Payload);
	}

	virtual void AddFooterAction_Implementation(const UMounteaJsonObject* Payload) override
	{
		Record(TEXT("Add"), Payload);
	}

	virtual void RemoveFooterAction_Implementation(const UMounteaJsonObject* Payload) override
	{
		Record(TEXT("Remove"), Payload);
	}

	virtual void ResetFooterActions_Implementation(const UMounteaJsonObject* Payload) override
	{
		Record(TEXT("Reset"), Payload);
	}

private:
	void Record(FName Operation, const UMounteaJsonObject* Payload)
	{
		++MutationCalls;
		LastOperation = Operation;
		LastPayload = Payload;
	}
};
