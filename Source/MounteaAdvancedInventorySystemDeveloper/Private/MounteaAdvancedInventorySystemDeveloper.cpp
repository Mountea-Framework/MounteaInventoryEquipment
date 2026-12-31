#include "MounteaAdvancedInventorySystemDeveloper.h"

#if WITH_EDITOR
#include "Factories/MounteaAdvancedInventoryPinFactory.h"
#include "EdGraphUtilities.h"
#endif

#include "Styling/MounteaAdvancedInventoryDeveloperStyle.h"
#include "Logs/MounteaAdvancedInventoryDeveloperLog.h"

#define LOCTEXT_NAMESPACE "FMounteaAdvancedInventorySystemDeveloper"

void FMounteaAdvancedInventorySystemDeveloper::StartupModule()
{
	DEVLOG_WARNING(TEXT("[MAI-EDT-003] [StartupModule] MounteaAdvancedInventorySystemDeveloper module has been loaded"));

	// Register Style
	{
		FMounteaAdvancedInventoryDeveloperStyle::Initialize();
	}
	
#if WITH_EDITOR
	// Register Pin Factory
	{
		PinFactory = MakeShared<FMounteaInventoryPinFactory>();
		FEdGraphUtilities::RegisterVisualPinFactory(PinFactory);
	}
#endif
	
}

void FMounteaAdvancedInventorySystemDeveloper::ShutdownModule()
{
	// Style Shutdown
	{
		FMounteaAdvancedInventoryDeveloperStyle::Shutdown();
	}
	
#if WITH_EDITOR
	// Unregister Pin Factory
	{
		FEdGraphUtilities::UnregisterVisualPinFactory(PinFactory);
		PinFactory.Reset();
	}
#endif
	
	DEVLOG_WARNING(TEXT("[MAI-EDT-004] [ShutdownModule] MounteaAdvancedInventorySystemDeveloper module has been unloaded"));
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FMounteaAdvancedInventorySystemDeveloper, MounteaAdvancedInventorySystemDeveloper)