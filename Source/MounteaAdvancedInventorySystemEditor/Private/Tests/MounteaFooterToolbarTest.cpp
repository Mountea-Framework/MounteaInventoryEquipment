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

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "MounteaFooterToolbarTestProbe.h"
#include "Helpers/MounteaJsonObject.h"
#include "Statics/MounteaInventoryBaseUIStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaFooterPayloadDispatchTest,
	"Mountea.Inventory.UI.Footer.PayloadDispatch",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMounteaFooterPayloadDispatchTest::RunTest(const FString& Parameters)
{
	auto* probe = NewObject<UMounteaFooterToolbarTestProbe>();
	probe->Snapshot = NewObject<UMounteaJsonObject>();
	TestEqual(TEXT("Getter forwards the handler snapshot unchanged"), UMounteaInventoryBaseUIStatics::GetFooterActions(probe), probe->Snapshot);
	TestEqual(TEXT("Getter reaches native interface implementation"), probe->GetCalls, 1);

	auto expectForwarded = [this, probe](const TCHAR* Operation, const UMounteaJsonObject* Payload, auto Dispatch)
	{
		const int32 before = probe->MutationCalls;
		Dispatch(probe, Payload);
		TestEqual(FString::Printf(TEXT("%s dispatches exactly once"), Operation), probe->MutationCalls, before + 1);
		TestEqual(FString::Printf(TEXT("%s selects the correct handler"), Operation), probe->LastOperation, FName(Operation));
		TestTrue(FString::Printf(TEXT("%s preserves payload identity"), Operation), probe->LastPayload == Payload);
	};
	// An empty object and a null pointer must both reach the widget unchanged.
	for (const UMounteaJsonObject* payload : { probe->Snapshot, static_cast<UMounteaJsonObject*>(nullptr) })
	{
		expectForwarded(TEXT("Set"), payload, &UMounteaInventoryBaseUIStatics::SetFooterActions);
		expectForwarded(TEXT("Add"), payload, &UMounteaInventoryBaseUIStatics::AddFooterAction);
		expectForwarded(TEXT("Remove"), payload, &UMounteaInventoryBaseUIStatics::RemoveFooterAction);
		expectForwarded(TEXT("Reset"), payload, &UMounteaInventoryBaseUIStatics::ResetFooterActions);
	}

	return true;
}

#endif
