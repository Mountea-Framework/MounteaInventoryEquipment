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

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "EdGraph/EdGraph.h"
#include "EdGraphSchema_K2.h"
#include "Engine/Blueprint.h"
#include "GameFramework/Actor.h"
#include "K2Node_FunctionEntry.h"
#include "K2Node_FunctionResult.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/CompilerResultsLog.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"
#include "K2Nodes/K2Node_SwitchNotificationType.h"
#include "Settings/MounteaAdvancedInventoryGlobalUIConfig.h"
#include "Settings/MounteaAdvancedInventorySettings.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaNotificationSwitchTest,
	"Mountea.Inventory.Notifications.SwitchCases",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMounteaNotificationSwitchTest::RunTest(const FString& Parameters)
{
	auto* settings = GetMutableDefault<UMounteaAdvancedInventorySettings>();
	auto* config = NewObject<UMounteaAdvancedInventoryGlobalUIConfig>();
	TGuardValue<TSoftObjectPtr<UMounteaAdvancedInventoryGlobalUIConfig>> configGuard(settings->GlobalUIConfig, config);
	config->NotificationTypes = {TEXT("Custom.Active"), TEXT("Custom.Inactive"), TEXT("Selection"), TEXT("Default"), TEXT("NotEqual_StriStri")};
	config->NotificationConfigs.Add(TEXT("Custom.Configured"), FInventoryNotificationConfig());
	const TArray<FString> notificationTypes = config->GetNotificationTypes();
	TestTrue(TEXT("Built-in crafting success is available to switches"), notificationTypes.Contains(TEXT("Crafting Succeeded")));
	TestTrue(TEXT("Built-in crafting failure is available to switches"), notificationTypes.Contains(TEXT("Crafting Failed")));
	TestTrue(TEXT("Custom notification type is available to switches"), notificationTypes.Contains(TEXT("Custom.Active")));
	TestTrue(TEXT("Notification config type is available to switches"), notificationTypes.Contains(TEXT("Custom.Configured")));
	TArray<FString> sortedTypes = notificationTypes;
	sortedTypes.Sort();
	TestTrue(TEXT("Notification switch options are sorted"), notificationTypes == sortedTypes);

	auto* blueprint = NewObject<UBlueprint>();
	auto* graph = NewObject<UEdGraph>(blueprint);
	graph->Schema = UEdGraphSchema_K2::StaticClass();
	blueprint->UbergraphPages.Add(graph);
	auto* node = NewObject<UK2Node_SwitchNotificationType>(graph);
	graph->AddNode(node);
	node->AllocateDefaultPins();

	for (const FString& type : notificationTypes)
	{
		if (type == TEXT("Selection") || type == TEXT("Default") || type == TEXT("NotEqual_StriStri"))
			continue;

		TestTrue(*FString::Printf(TEXT("Config case %s is offered"), *type), node->PinNames.Contains(FName(*type)));
	}

	TestFalse(TEXT("Reserved selection name is not a case"), node->PinNames.Contains(TEXT("Selection")));
	TestFalse(TEXT("Reserved default name is not a case"), node->PinNames.Contains(TEXT("Default")));
	TestFalse(TEXT("Comparison function name is not a case"), node->PinNames.Contains(TEXT("NotEqual_StriStri")));
	TestTrue(TEXT("No case is enabled by default"), node->GetPinNameGivenIndex(0).IsNone());
	TestTrue(TEXT("Selection uses the notification dropdown"), node->ShouldUseNotificationTypeSelector(node->GetSelectionPin()));
	TestFalse(TEXT("Execution input does not use a notification dropdown"), node->ShouldUseNotificationTypeSelector(node->FindPin(UEdGraphSchema_K2::PN_Execute)));

	node->PinNames[TEXT("Custom.Active")] = true;
	node->ReconstructNode();
	TestEqual(TEXT("Case index zero is valid"), node->GetPinNameGivenIndex(0), FName(TEXT("Custom.Active")));
	TestTrue(TEXT("Negative case index is rejected"), node->GetPinNameGivenIndex(-1).IsNone());
	TestTrue(TEXT("Past-end case index is rejected"), node->GetPinNameGivenIndex(1).IsNone());

	auto* target = NewObject<UK2Node_SwitchNotificationType>(graph);
	graph->AddNode(target);
	target->AllocateDefaultPins();
	auto* activePin = node->FindPin(TEXT("Custom.Active"), EGPD_Output);
	auto* targetPin = target->FindPin(UEdGraphSchema_K2::PN_Execute, EGPD_Input);

	if (!TestNotNull(TEXT("Enabled case has an execution pin"), activePin) || !TestNotNull(TEXT("Target has an execution input"), targetPin))
		return false;

	activePin->MakeLinkTo(targetPin);
	config->NotificationTypes.Remove(TEXT("Custom.Active"));
	config->NotificationTypes.Remove(TEXT("Custom.Inactive"));
	node->ReconstructNode();
	activePin = node->FindPin(TEXT("Custom.Active"), EGPD_Output);

	TestTrue(TEXT("Enabled removed config case remains available"), node->PinNames.FindRef(TEXT("Custom.Active")));
	TestTrue(TEXT("Its execution connection survives refresh"), activePin && activePin->LinkedTo.Contains(targetPin));
	TestFalse(TEXT("Disabled removed config case is cleaned up"), node->PinNames.Contains(TEXT("Custom.Inactive")));

	node->PinNames.Add(TEXT("Custom.Manual"), true);
	node->PinNames.Add(TEXT("Selection"), true);
	node->ReconstructNode();
	TestNotNull(TEXT("Enabled manual case survives config refresh"), node->FindPin(TEXT("Custom.Manual"), EGPD_Output));
	TestNull(TEXT("Manually entered reserved case does not create an output"), node->FindPin(TEXT("Selection"), EGPD_Output));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaNotificationSwitchExecutionTest,
	"Mountea.Inventory.Notifications.SwitchExecution",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMounteaNotificationSwitchExecutionTest::RunTest(const FString& Parameters)
{
	auto* settings = GetMutableDefault<UMounteaAdvancedInventorySettings>();
	auto* config = NewObject<UMounteaAdvancedInventoryGlobalUIConfig>();
	TStrongObjectPtr<UMounteaAdvancedInventoryGlobalUIConfig> configLifetime(config);
	TGuardValue<TSoftObjectPtr<UMounteaAdvancedInventoryGlobalUIConfig>> configGuard(settings->GlobalUIConfig, config);
	config->NotificationTypes.Add(TEXT("Custom.Compiled"));

	const FName blueprintName(*(TEXT("BP_NotificationSwitchTest_") + FGuid::NewGuid().ToString(EGuidFormats::Digits)));
	UBlueprint* blueprint = FKismetEditorUtilities::CreateBlueprint(AActor::StaticClass(), GetTransientPackage(), blueprintName, BPTYPE_Normal);

	if (!TestNotNull(TEXT("Transient switch Blueprint is created"), blueprint))
		return false;

	TStrongObjectPtr<UBlueprint> blueprintLifetime(blueprint);
	const FName functionName(TEXT("MatchesNotificationType"));
	UEdGraph* graph = FBlueprintEditorUtils::CreateNewGraph(blueprint, functionName, UEdGraph::StaticClass(), UEdGraphSchema_K2::StaticClass());
	FBlueprintEditorUtils::AddFunctionGraph<UClass>(blueprint, graph, true, nullptr);
	TArray<UK2Node_FunctionEntry*> entries;
	graph->GetNodesOfClass(entries);

	if (!TestEqual(TEXT("Switch function has one entry"), entries.Num(), 1))
		return false;

	UK2Node_FunctionEntry* entry = entries[0];
	FEdGraphPinType stringType;
	stringType.PinCategory = UEdGraphSchema_K2::PC_String;
	UEdGraphPin* typeInput = entry->CreateUserDefinedPin(TEXT("Type"), stringType, EGPD_Output);

	auto* switchNode = NewObject<UK2Node_SwitchNotificationType>(graph);
	graph->AddNode(switchNode);
	switchNode->CreateNewGuid();
	switchNode->bHasDefaultPin = true;
	switchNode->PinNames.Add(TEXT("Custom.Compiled"), true);
	switchNode->AllocateDefaultPins();

	FEdGraphPinType boolType;
	boolType.PinCategory = UEdGraphSchema_K2::PC_Boolean;
	const auto* schema = GetDefault<UEdGraphSchema_K2>();
	const auto createResult = [&](bool Value)
	{
		auto* result = NewObject<UK2Node_FunctionResult>(graph);
		graph->AddNode(result);
		result->CreateNewGuid();
		result->FunctionReference = entry->FunctionReference;
		result->AllocateDefaultPins();
		UEdGraphPin* returnPin = result->CreateUserDefinedPin(TEXT("ReturnValue"), boolType, EGPD_Input);
		schema->TrySetDefaultValue(*returnPin, Value ? TEXT("true") : TEXT("false"));
		return result;
	};

	UK2Node_FunctionResult* matchedResult = createResult(true);
	UK2Node_FunctionResult* fallbackResult = createResult(false);
	UEdGraphPin* configuredCase = switchNode->FindPin(TEXT("Custom.Compiled"), EGPD_Output);

	if (!TestNotNull(TEXT("Configured case is compiled into an execution output"), configuredCase)
		|| !TestNotNull(TEXT("Fallback execution output is available"), switchNode->GetDefaultPin()))
		return false;

	bool connectionsValid = TestTrue(TEXT("Function entry invokes the switch"), schema->TryCreateConnection(
		entry->FindPin(UEdGraphSchema_K2::PN_Then), switchNode->FindPin(UEdGraphSchema_K2::PN_Execute)));
	connectionsValid &= TestTrue(TEXT("Function argument drives selection"), schema->TryCreateConnection(typeInput, switchNode->GetSelectionPin()));
	connectionsValid &= TestTrue(TEXT("Configured case returns true"), schema->TryCreateConnection(
		configuredCase, matchedResult->FindPin(UEdGraphSchema_K2::PN_Execute)));
	connectionsValid &= TestTrue(TEXT("Unmatched selection returns false"), schema->TryCreateConnection(
		switchNode->GetDefaultPin(), fallbackResult->FindPin(UEdGraphSchema_K2::PN_Execute)));

	if (!connectionsValid)
		return false;

	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(blueprint);
	FCompilerResultsLog compileResults;
	FKismetEditorUtilities::CompileBlueprint(blueprint, EBlueprintCompileOptions::SkipGarbageCollection, &compileResults);

	if (!TestEqual(TEXT("Switch Blueprint compiles without errors"), compileResults.NumErrors, 0)
		|| !TestTrue(TEXT("Switch Blueprint compilation succeeds"), blueprint->Status != BS_Error)
		|| !TestNotNull(TEXT("Switch Blueprint generated class exists"), blueprint->GeneratedClass.Get()))
		return false;

	UObject* instance = blueprint->GeneratedClass->GetDefaultObject();
	UFunction* function = instance->FindFunction(functionName);

	if (!TestNotNull(TEXT("Compiled switch function exists"), function))
		return false;

	const FStrProperty* selectionProperty = FindFProperty<FStrProperty>(function, TEXT("Type"));
	const FBoolProperty* returnProperty = FindFProperty<FBoolProperty>(function, TEXT("ReturnValue"));

	if (!TestNotNull(TEXT("Compiled selection parameter is a string"), selectionProperty)
		|| !TestNotNull(TEXT("Compiled return value is a bool"), returnProperty))
		return false;

	const auto executeSwitch = [&](const FString& Type)
	{
		FStructOnScope arguments(function);
		selectionProperty->SetPropertyValue_InContainer(arguments.GetStructMemory(), Type);
		instance->ProcessEvent(function, arguments.GetStructMemory());
		return returnProperty->GetPropertyValue_InContainer(arguments.GetStructMemory());
	};

	TestTrue(TEXT("Compiled switch executes the configured notification case"), executeSwitch(TEXT("Custom.Compiled")));
	TestTrue(TEXT("Compiled switch respects its default case-insensitive comparison"), executeSwitch(TEXT("custom.compiled")));
	TestFalse(TEXT("Compiled switch executes fallback for an unknown notification"), executeSwitch(TEXT("Custom.Unknown")));
	return true;
}

#endif
