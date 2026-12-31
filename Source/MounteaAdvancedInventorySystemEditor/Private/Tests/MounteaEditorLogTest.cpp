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

#include "Logs/MounteaAdvancedInventoryEditorLog.h"
#include "Misc/AutomationTest.h"
#include "Settings/MounteaAdvancedInventorySettingsEditor.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaEditorLogVerbosityTest, "Mountea.InventorySystemEditor.Log.VerbositySetting",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMounteaEditorLogVerbosityTest::RunTest(const FString& Parameters)
{
	TGuardValue<uint8> verbosityGuard(GetMutableDefault<UMounteaAdvancedInventorySettingsEditor>()->LogVerbosity,
		static_cast<uint8>(EMounteaAdvancedInventoryLoggingVerbosity::Error));

	// The disabled warning would fail the test as an unexpected message if it were printed.
	AddExpectedMessage(TEXT("Verbosity test allowed"), ELogVerbosity::Error, EAutomationExpectedMessageFlags::Contains, 0);
	EDITORLOG_ERROR(TEXT("Verbosity test allowed"));

	TArray<FString> captured;
	{
		struct FCapture : FOutputDevice
		{
			TArray<FString>& Lines;

			explicit FCapture(TArray<FString>& InLines) : Lines(InLines)
			{
				GLog->AddOutputDevice(this);
			}

			virtual ~FCapture() override
			{
				GLog->RemoveOutputDevice(this);
			}

			virtual void Serialize(const TCHAR* V, ELogVerbosity::Type Verbosity, const FName& Category) override
			{
				if (Category == LogMounteaAdvancedInventorySystemEditor.GetCategoryName())
					Lines.Add(V);
			}
		} capture(captured);

		EDITORLOG_INFO(TEXT("Verbosity test info off"));
		EDITORLOG_WARNING(TEXT("Verbosity test warning off"));
		GetMutableDefault<UMounteaAdvancedInventorySettingsEditor>()->LogVerbosity =
			static_cast<uint8>(EMounteaAdvancedInventoryLoggingVerbosity::Info);
		EDITORLOG_INFO(TEXT("Verbosity test info on"));
		GLog->Flush();
	}

	TestEqual(TEXT("Only the enabled info message is printed"), captured, TArray<FString>{ TEXT("Verbosity test info on") });
	return true;
}

#endif
