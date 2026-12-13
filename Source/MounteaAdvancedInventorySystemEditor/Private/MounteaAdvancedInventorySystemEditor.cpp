// Copyright (C) 2025 Dominik (Pavlicek) Morse. All rights reserved.
//
// Developed for the Mountea Framework as a free tool. This solution is provided
// for use and sharing without charge. Redistribution is allowed under the following conditions:
//
// - You may use this solution in commercial products, provided the product is not 
//   this solution itself (or unless significant modifications have been made to the solution).
// - You may not resell or redistribute the original, unmodified solution.
//
// For more information, visit: https://mountea.tools

#include "MounteaAdvancedInventorySystemEditor.h"

#include "AssetToolsModule.h"
#include "Brushes/SlateImageBrush.h"
#include "ContentBrowserModule.h"
#include "Helpers/MounteaJsonDefinitionDependencyScanner.h"
#include "FileHelpers.h"
#include "HAL/IConsoleManager.h"
#include "IContentBrowserSingleton.h"
#include "Modules/ModuleManager.h"

#include "AssetActions/MounteaAdvancedEquipmentComponent_AssetAction.h"
#include "AssetActions/MounteaAdvancedEquipmentSettingsConfig_AssetAction.h"
#include "AssetActions/MounteaAdvancedEquipmentUIConfig_AssetAction.h"
#include "AssetActions/MounteaAdvancedInventoryCallbackInventoryItemAction_AssetAction.h"
#include "AssetActions/MounteaAdvancedInventoryComponent_AssetAction.h"
#include "AssetActions/MounteaAdvancedInventoryGlobalConfig_AssetAction.h"
#include "AssetActions/MounteaAdvancedInventoryInteractiveWidgetConfig_AssetAction.h"
#include "AssetActions/MounteaInventoryDropConfig_AssetAction.h"
#include "AssetActions/MounteaLootingWidgetConfig_AssetAction.h"
#include "AssetActions/MounteaAdvancedInventoryInteractiveWidgetEnvConfig_AssetAction.h"
#include "AssetActions/MounteaAdvancedInventoryItemTemplate_AssetAction.h"
#include "AssetActions/MounteaAdvancedInventoryCraftingUIConfig_AssetAction.h"
#include "AssetActions/MounteaAdvancedInventoryScriptableAction_AssetAction.h"
#include "AssetActions/MounteaAdvancedInventorySelectableInventoryItemAction_AssetAction.h"
#include "AssetActions/MounteaAdvancedInventorySettingsConfig_AssetAction.h"
#include "AssetActions/MounteaAdvancedInventoryThemeConfig_AssetAction.h"
#include "AssetActions/MounteaAdvancedInventoryUIComponent_AssetAction.h"
#include "AssetActions/MounteaAdvancedInventoryUIConfig_AssetAction.h"

#include "Commands/FMAISCommands.h"

#include "Customizations/MounteaJsonObjectDefinitionCustomization.h"
#include "DetailsCustomizations/MounteaSourceFilePathDetailsCustomization.h"
#include "DetailsCustomizations/MounteaMustImplementDeepCustomization.h"
#include "DetailsCustomizations/MounteaDisplayAsJsonCustomization.h"
#include "Helpers/MounteaEditorNotificationHelpers.h"
#include "Definitions/MounteaAdvancedInventoryLoadoutConfig.h"
#include "Definitions/MounteaInventoryItemTemplate.h"
#include "Definitions/MounteaRecipeTemplate.h"
#include "Interfaces/IMainFrameModule.h"
#include "Interfaces/IPluginManager.h"
#include "PropertyEditorModule.h"
#include "DetailsCustomizations/MounteaThemePickerCustomization.h"
#include "DetailsCustomizations/MounteaThemeCategoryIconsCustomization.h"
#include "Settings/MounteaAdvancedInventoryThemeConfig.h"

#include "Editor/SMounteaInventoryTemplateEditor.h"
#include "Editor/SMounteaCraftingRecipesEditor.h"
#include "Editor/SMounteaLoadoutsEditor.h"
#include "Popups/MAISSetupDefaultsPopup.h"
#include "Setup/MounteaInventorySetupUtilities.h"

#include "Styling/MounteaAdvancedInventoryEditorStyle.h"
#include "Styling/SlateStyle.h"
#include "Styling/SlateStyleRegistry.h"

#include "Framework/Docking/TabManager.h"
#include "Framework/Notifications/NotificationManager.h"

#include "Statics/MounteaAdvancedInventorySystemEditorStatics.h"
#include "Visualiser/MounteaEquipmentComponentVisualizer.h"

#include "Widgets/Notifications/SNotificationList.h"
#include "Components/MounteaAttachmentContainerComponent.h"
#include "Editor/UnrealEdEngine.h"
#include "UnrealEdGlobals.h"
#include "AssetActions/MounteaAdvancedInventoryCraftingConfig_AssetAction.h"
#include "AssetActions/MounteaAdvancedInventoryGlobalUIConfig_AssetAction.h"
#include "AssetActions/MounteaAdvancedInventoryLoadoutComponent_AssetAction.h"
#include "AssetActions/MounteaAdvancedInventoryLoadoutConfigs_AssetAction.h"
#include "AssetActions/MounteaAdvancedInventoryLoadoutItem_AssetAction.h"
#include "AssetActions/MounteaAdvancedInventoryModalsDataTable_AssetAction.h"
#include "AssetActions/MounteaAdvancedInventoryRecipeTemplate_AssetAction.h"
#include "AssetActions/MounteaAdvancedInventoryRecipeIngredient_AssetAction.h"
#include "Settings/MounteaAdvancedInventorySettings.h"
#include "Logs/MounteaAdvancedInventoryLog.h"
#include "WebBrowserModule.h"

#define LOCTEXT_NAMESPACE "FMounteaAdvancedInventorySystemEditor"

static const FName MenuName("LevelEditor.LevelEditorToolBar.PlayToolBar");
const FName FMounteaAdvancedInventorySystemEditor::InventoryTemplateEditorTabId = TEXT("MounteaInventoryTemplateEditor");
const FName FMounteaAdvancedInventorySystemEditor::CraftingRecipesEditorTabId = TEXT("MounteaCraftingRecipesEditor");
const FName FMounteaAdvancedInventorySystemEditor::LoadoutsEditorTabId = TEXT("MounteaLoadoutsEditor");
TSharedPtr<SMounteaInventoryTemplateEditor> CurrentEditor;

void FMounteaAdvancedInventorySystemEditor::StartupModule()
{
	FModuleManager::Get().LoadModuleChecked(TEXT("UMGEditor"));

	if (IConsoleVariable* exposeUIComponents = IConsoleManager::Get().FindConsoleVariable(TEXT("Widget.ExposeUIComponents")))
		exposeUIComponents->Set(true, ECVF_SetByPluginLowPriority);

	// Load WebBrowser module - SWebBrowserView only creates a browser if the module is already loaded
	// (normally done by the WebBrowserWidget plugin, which we do not want to require)
	{
		if (!IWebBrowserModule::Get().IsWebModuleAvailable())
			UE_LOG(LogMounteaAdvancedInventorySystem, Warning, TEXT("[MounteaAdvancedInventorySystemEditor] Web browser module is not available, HTML pages will not render."));
	}

	// Register Style
	{
		FMounteaAdvancedInventoryEditorStyle::Initialize();
	}

	// JSON definition dependency scan
	{
		FMounteaJsonDefinitionDependencyScanner::Bind();
	}
	
	// Register new Category
	{
		FAssetToolsModule::GetModule().Get().RegisterAdvancedAssetCategory(FName("MounteaAdvancedInventorySystem"), FText::FromString(TEXT("📦 Mountea Inventory & Equipment")));
	}

	// Class icons and Content Browser thumbnails
	{
		const TSharedPtr<IPlugin> plugin = IPluginManager::Get().FindPlugin(TEXT("MounteaAdvancedInventorySystem"));

		if (plugin.IsValid())
		{
			this->AdvancedInventorySet = MakeShared<FSlateStyleSet>(TEXT("MounteaAdvancedInventorySet"));
			this->AdvancedInventorySet->SetContentRoot(plugin->GetBaseDir() / TEXT("Resources/ClassIcons"));

			const auto registerTypeIcon = [this](const TCHAR* TypeName, const TCHAR* ArtworkName)
			{
				const FString brushPath = this->AdvancedInventorySet->RootToContentDir(ArtworkName, TEXT(".svg"));
				const FString iconKey = FString::Printf(TEXT("ClassIcon.%s"), TypeName);
				const FString thumbnailKey = FString::Printf(TEXT("ClassThumbnail.%s"), TypeName);

				this->AdvancedInventorySet->Set(*iconKey, new FSlateVectorImageBrush(brushPath, FVector2D(16.f, 16.f)));
				this->AdvancedInventorySet->Set(*thumbnailKey, new FSlateVectorImageBrush(brushPath, FVector2D(128.f, 128.f)));
			};

			const TCHAR* const classNames[] =
			{
				TEXT("MounteaAdvancedAttachmentSlot"),
				TEXT("MounteaAdvancedCraftingConfig"),
				TEXT("MounteaAdvancedCraftingUIConfig"),
				TEXT("MounteaAdvancedEquipmentSettingsConfig"),
				TEXT("MounteaAdvancedEquipmentUIConfig"),
				TEXT("MounteaAdvancedInventoryGlobalConfig"),
				TEXT("MounteaAdvancedInventoryGlobalUIConfig"),
				TEXT("MounteaAdvancedInventoryInteractiveWidgetConfig"),
				TEXT("MounteaAdvancedInventoryLoadoutComponent"),
				TEXT("MounteaAdvancedInventoryLoadoutConfig"),
				TEXT("MounteaAdvancedInventoryLoadoutItem"),
				TEXT("MounteaAdvancedInventoryModalsDataTable"),
				TEXT("MounteaAdvancedInventoryPreviewEnvironmentSettings"),
				TEXT("MounteaAdvancedInventorySettingsConfig"),
				TEXT("MounteaAdvancedInventoryThemeConfig"),
				TEXT("MounteaAdvancedInventoryUIConfig"),
				TEXT("MounteaAttachableComponent"),
				TEXT("MounteaAttachmentContainerComponent"),
				TEXT("MounteaCallbackInventoryItemAction"),
				TEXT("MounteaCraftingParticipantComponent"),
				TEXT("MounteaCraftingParticipantUIComponent"),
				TEXT("MounteaCraftingStationComponent"),
				TEXT("MounteaEquipmentComponent"),
				TEXT("MounteaInventoryComponent"),
				TEXT("MounteaInventoryDropConfig"),
				TEXT("MounteaInventoryItemTemplate"),
				TEXT("MounteaInventoryItemTemplate_Recipe"),
				TEXT("MounteaInventoryPickupComponent"),
				TEXT("MounteaInventoryScriptableAction"),
				TEXT("MounteaInventoryUIComponent"),
				TEXT("MounteaJsonObject"),
				TEXT("MounteaLootingWidgetConfig"),
				TEXT("MounteaRecipeIngredient"),
				TEXT("MounteaRecipeTemplate"),
				TEXT("MounteaSelectableInventoryItemAction")
			};

			for (const TCHAR* className : classNames)
			{
				registerTypeIcon(className, className);
			}

			registerTypeIcon(TEXT("InventoryCategory"), TEXT("InventoryCategoryIcon"));
			registerTypeIcon(TEXT("InventoryCategoryData"), TEXT("InventoryCategoryIcon"));
			registerTypeIcon(TEXT("InventoryRarity"), TEXT("InventoryRarityIcon"));
			registerTypeIcon(TEXT("InventoryItemData"), TEXT("ItemDataIcon"));
			registerTypeIcon(TEXT("MounteaJsonObjectDefinition"), TEXT("PayloadConfigIcon"));
			registerTypeIcon(TEXT("MounteaThemeCategoryIcons"), TEXT("ThemeConfigIcon"));

			FSlateStyleRegistry::RegisterSlateStyle(*this->AdvancedInventorySet);
		}
	}

	// Asset Actions
	{
		AssetActions.Add(MakeShared<FMounteaAdvancedInventorySettingsConfig_AssetAction>());
		AssetActions.Add(MakeShared<FMounteaAdvancedInventoryThemeConfig_AssetAction>());
		AssetActions.Add(MakeShared<FMounteaAdvancedInventoryInteractiveWidgetConfig_AssetAction>());
		this->AssetActions.Add(MakeShared<FMounteaInventoryDropConfig_AssetAction>());
		AssetActions.Add(MakeShared<FMounteaLootingWidgetConfig_AssetAction>());
		AssetActions.Add(MakeShared<FMounteaAdvancedEquipmentSettingsConfig_AssetAction>());
		this->AssetActions.Add(MakeShared<FMounteaAdvancedEquipmentUIConfig_AssetAction>());
		AssetActions.Add(MakeShared<FMounteaAdvancedInventoryItemTemplate_AssetAction>());
		AssetActions.Add(MakeShared<FMounteaAdvancedInventoryComponent_AssetAction>());
		AssetActions.Add(MakeShared<FMounteaAdvancedInventoryUIComponent_AssetAction>());
		AssetActions.Add(MakeShared<FMounteaAdvancedEquipmentComponent_AssetAction>());
		AssetActions.Add(MakeShared<FMounteaAdvancedInventoryUIConfig_AssetAction>());
		AssetActions.Add(MakeShared<FMounteaAdvancedInventorySelectableInventoryItemAction_AssetAction>());
		AssetActions.Add(MakeShared<FMounteaAdvancedInventoryScriptableAction_AssetAction>());
		AssetActions.Add(MakeShared<FMounteaAdvancedInventoryCallbackInventoryItemAction_AssetAction>());
		AssetActions.Add(MakeShared<FMounteaAdvancedInventoryInteractiveWidgetEnvironmentConfig_AssetAction>());
		AssetActions.Add(MakeShared<FMounteaAdvancedInventoryLoadoutConfigs_AssetAction>());
		AssetActions.Add(MakeShared<FMounteaAdvancedInventoryLoadoutItem_AssetAction>());
		AssetActions.Add(MakeShared<FMounteaAdvancedInventoryLoadoutComponent_AssetAction>());
		AssetActions.Add(MakeShared<FMounteaAdvancedInventoryModalsDataTable_AssetAction>());
		
		AssetActions.Add(MakeShared<FMounteaAdvancedInventoryRecipeTemplate_AssetAction>());
		AssetActions.Add(MakeShared<FMounteaAdvancedInventoryRecipeIngredient_AssetAction>());
		AssetActions.Add(MakeShared<FMounteaAdvancedInventoryCraftingConfig_AssetAction>());
		AssetActions.Add(MakeShared<FMounteaAdvancedInventoryCraftingUIConfig_AssetAction>());
		AssetActions.Add(MakeShared<FMounteaAdvancedInventoryGlobalConfig_AssetAction>());
		AssetActions.Add(MakeShared<FMounteaAdvancedInventoryGlobalUIConfig_AssetAction>());
		
		for (const auto& Itr : AssetActions)
		{
			FAssetToolsModule::GetModule().Get().RegisterAssetTypeActions(Itr.ToSharedRef());
		}
	}

	// Detail Customizations
	{
		FPropertyEditorModule& PropertyModule = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
		this->ThemePickerIdentifier = MakeShared<FMounteaThemePickerIdentifier>();
		PropertyModule.RegisterCustomPropertyTypeLayout(FNameProperty::StaticClass()->GetFName(),
			FOnGetPropertyTypeCustomizationInstance::CreateStatic(&FMounteaThemePickerCustomization::MakeInstance),
			this->ThemePickerIdentifier);

		this->MustImplementDeepIdentifier = MakeShared<FMounteaMustImplementDeepIdentifier>();
		// PropertyEditor resolves hard class references by their UObject class and soft references by field type.
		for (const FName typeName : { UClass::StaticClass()->GetFName(), FSoftClassProperty::StaticClass()->GetFName() })
		{
			PropertyModule.RegisterCustomPropertyTypeLayout(typeName,
				FOnGetPropertyTypeCustomizationInstance::CreateStatic(&FMounteaMustImplementDeepCustomization::MakeInstance),
				this->MustImplementDeepIdentifier);
		}

		this->DisplayAsJsonIdentifier = MakeShared<FMounteaDisplayAsJsonIdentifier>();
		for (const FName typeName : { FStrProperty::StaticClass()->GetFName(), FTextProperty::StaticClass()->GetFName() })
		{
			PropertyModule.RegisterCustomPropertyTypeLayout(typeName,
				FOnGetPropertyTypeCustomizationInstance::CreateStatic(&FMounteaDisplayAsJsonCustomization::MakeInstance),
				this->DisplayAsJsonIdentifier);
		}

		RegisteredCustomPropertyTypeLayouts =
		{
			TEXT("MounteaJsonObjectDefinition")
		};

		PropertyModule.RegisterCustomPropertyTypeLayout(
			RegisteredCustomPropertyTypeLayouts[0],
			FOnGetPropertyTypeCustomizationInstance::CreateStatic(&FMounteaJsonObjectDefinitionCustomization::MakeInstance)
		);

		RegisteredCustomClassLayouts =
		{
			UMounteaInventoryItemTemplate::StaticClass()->GetFName(),
			UMounteaRecipeTemplate::StaticClass()->GetFName(),
			UMounteaAdvancedInventoryLoadoutConfig::StaticClass()->GetFName(),
		};
		for (const FName& className : RegisteredCustomClassLayouts)
		{
			PropertyModule.RegisterCustomClassLayout(
				className,
				FOnGetDetailCustomizationInstance::CreateStatic(&FMounteaSourceFilePathDetailsCustomization::MakeInstance)
			);
		}

		this->RegisteredCustomClassLayouts.Add(UMounteaAdvancedInventoryThemeConfig::StaticClass()->GetFName());
		PropertyModule.RegisterCustomClassLayout(UMounteaAdvancedInventoryThemeConfig::StaticClass()->GetFName(),
			FOnGetDetailCustomizationInstance::CreateStatic(&FMounteaThemeCategoryIconsCustomization::MakeInstance));

		PropertyModule.NotifyCustomizationModuleChanged();
	}

	// Register Menu Buttons
	{
		FMAISCommands::Register();

		PluginCommands = MakeShareable(new FUICommandList);
		PluginCommands->MapAction(
			FMAISCommands::Get().MAI_SetupDefaultsAction,
			FExecuteAction::CreateRaw(this, &FMounteaAdvancedInventorySystemEditor::SetupDefaultsButtonClicked)
		);

		this->PluginCommands->MapAction(
			FMAISCommands::Get().MAI_MounteaSupportAction,
			FExecuteAction::CreateLambda([]()
			{
				FPlatformProcess::LaunchURL(TEXT("https://discord.gg/waYT2cn37z"), nullptr, nullptr);
			})
		);
		
		IMainFrameModule& mainFrame = FModuleManager::Get().LoadModuleChecked<IMainFrameModule>("MainFrame");
		mainFrame.GetMainFrameCommandBindings()->Append(PluginCommands.ToSharedRef());

		UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FMounteaAdvancedInventorySystemEditor::RegisterMenus));
	}

	// Register in Window tab
	{
		UToolMenu* editorMenu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Help");
		{
			FToolMenuSection& editorMenuSection = editorMenu->FindOrAddSection("MounteaFramework");
			editorMenuSection.Label = FText::FromString(TEXT("Mountea Framework"));
						
			FToolMenuEntry menuEntry = editorMenuSection.AddMenuEntryWithCommandList
			(
				FMAISCommands::Get().MAI_MounteaSupportAction,
				PluginCommands,
				NSLOCTEXT("MounteaSupport", "TabTitle", "Mountea Support"),
				NSLOCTEXT("MounteaSupport", "TooltipText", "🆘 Open Mountea Framework Support channel"),
				FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.Help")
			);
		}
	}

	/*
	FPropertyEditorModule& PropertyModule = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
	{
		TArray<FOnGetDetailCustomizationInstance> CustomClassLayouts =
		{
			FOnGetDetailCustomizationInstance::CreateStatic(&FMounteaAttachmentContainerDetailsCustomization::MakeInstance),
		};
		RegisteredCustomClassLayouts =
		{
			UMounteaAttachmentContainerComponent::StaticClass()->GetFName(),
		};
		for (int32 i = 0; i < RegisteredCustomClassLayouts.Num(); i++)
		{
			PropertyModule.RegisterCustomClassLayout(RegisteredCustomClassLayouts[i], CustomClassLayouts[i]);
		}
	}
	*/
	// Register Tab Spawners
	{
		RegisterTabSpawners();
	}

	// Register Equipment Component Visualiser
	{
		if (GUnrealEd)
		{
			TSharedPtr<FComponentVisualizer> compVisualizer = MakeShareable(new FMounteaEquipmentComponentVisualizer);
			GUnrealEd->RegisterComponentVisualizer(UMounteaAttachmentContainerComponent::StaticClass()->GetFName(), compVisualizer);
			compVisualizer->OnRegister();
		}
	}
}

void FMounteaAdvancedInventorySystemEditor::ShutdownModule()
{
	// Thumbnails and Icons
	{
		if (AdvancedInventorySet.IsValid())
			FSlateStyleRegistry::UnRegisterSlateStyle(AdvancedInventorySet->GetStyleSetName());
	}

	// Asset Types Cleanup
	{
		if (FModuleManager::Get().IsModuleLoaded("AssetTools"))
		{
			for (const auto& Itr : AssetActions)
			{
				FAssetToolsModule::GetModule().Get().UnregisterAssetTypeActions(Itr.ToSharedRef());
			}
		}
	}

	// Detail Customizations Cleanup
	{
		if (FModuleManager::Get().IsModuleLoaded("PropertyEditor"))
		{
			FPropertyEditorModule& PropertyModule = FModuleManager::GetModuleChecked<FPropertyEditorModule>("PropertyEditor");
			PropertyModule.UnregisterCustomPropertyTypeLayout(FNameProperty::StaticClass()->GetFName(), this->ThemePickerIdentifier);
			this->ThemePickerIdentifier.Reset();

			for (const FName typeName : { UClass::StaticClass()->GetFName(), FSoftClassProperty::StaticClass()->GetFName() })
			{
				PropertyModule.UnregisterCustomPropertyTypeLayout(typeName, this->MustImplementDeepIdentifier);
			}

			this->MustImplementDeepIdentifier.Reset();

			for (const FName typeName : { FStrProperty::StaticClass()->GetFName(), FTextProperty::StaticClass()->GetFName() })
			{
				PropertyModule.UnregisterCustomPropertyTypeLayout(typeName, this->DisplayAsJsonIdentifier);
			}

			this->DisplayAsJsonIdentifier.Reset();

			for (const FName& layoutName : RegisteredCustomPropertyTypeLayouts)
				PropertyModule.UnregisterCustomPropertyTypeLayout(layoutName);

			for (const FName& className : RegisteredCustomClassLayouts)
				PropertyModule.UnregisterCustomClassLayout(className);

			PropertyModule.NotifyCustomizationModuleChanged();
		}
	}

	// Style Shutdown
	{
		FMounteaAdvancedInventoryEditorStyle::Shutdown();
	}

	// JSON definition dependency scan
	{
		FMounteaJsonDefinitionDependencyScanner::Unbind();
	}

	// Help Button Cleanup
	{
		UToolMenus::UnRegisterStartupCallback(this);

		UToolMenus::UnregisterOwner(this);

		FMAISCommands::Unregister();
	}

	// Tab Spawners Cleanup
	{
		UnregisterTabSpawners();
	}

	// Equipment Component Visualiser Cleanup
	{
		if (GUnrealEd)
			GUnrealEd->UnregisterComponentVisualizer(UMounteaAttachmentContainerComponent::StaticClass()->GetFName());
	}
}

void FMounteaAdvancedInventorySystemEditor::RegisterTabSpawners()
{
	FGlobalTabmanager::Get()->RegisterTabSpawner(
		InventoryTemplateEditorTabId,
		FOnSpawnTab::CreateRaw(this, &FMounteaAdvancedInventorySystemEditor::SpawnInventoryTemplateEditorTab)
	)
	.SetDisplayName(LOCTEXT("InventoryTemplateEditorTabTitle", "Mountea Inventory Template Editor"))
	.SetTooltipText(LOCTEXT("InventoryTemplateEditorTooltipText", "Open the Mountea Inventory Template Editor"))
	.SetIcon(FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.TemplatesEditor")); 
	FGlobalTabmanager::Get()->RegisterTabSpawner(CraftingRecipesEditorTabId,
		FOnSpawnTab::CreateRaw(this, &FMounteaAdvancedInventorySystemEditor::SpawnCraftingRecipesEditorTab))
		.SetDisplayName(LOCTEXT("CraftingRecipesTitle", "Mountea Crafting Recipes Editor"))
		.SetTooltipText(LOCTEXT("CraftingRecipesTip", "Create and edit crafting recipes"))
		.SetIcon(FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.CraftingRecipesEditor"));
	FGlobalTabmanager::Get()->RegisterTabSpawner(LoadoutsEditorTabId,
		FOnSpawnTab::CreateRaw(this, &FMounteaAdvancedInventorySystemEditor::SpawnLoadoutsEditorTab))
		.SetDisplayName(LOCTEXT("LoadoutsTitle", "Mountea Loadouts Editor"))
		.SetTooltipText(LOCTEXT("LoadoutsTip", "Edit loadouts and their items"))
		.SetIcon(FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.LoadoutsEditor"));

}

void FMounteaAdvancedInventorySystemEditor::UnregisterTabSpawners()
{
	if (FSlateApplication::IsInitialized())
	{
		FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(InventoryTemplateEditorTabId);
		FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(CraftingRecipesEditorTabId);
		FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(LoadoutsEditorTabId);
	}
}

void FMounteaAdvancedInventorySystemEditor::OpenInventoryTemplateEditor()
{
	FGlobalTabmanager::Get()->TryInvokeTab(InventoryTemplateEditorTabId);
}

TSharedRef<SDockTab> FMounteaAdvancedInventorySystemEditor::SpawnInventoryTemplateEditorTab(const FSpawnTabArgs& Args)
{
	TSharedRef<SMounteaInventoryTemplateEditor> newEditor = SNew(SMounteaInventoryTemplateEditor)
		.OnTemplateChanged_Lambda([](UMounteaInventoryItemTemplate* Template)
		{
			// Handle template changes if needed
			if (Template)
			{
				// Mark package as dirty
				Template->MarkPackageDirty();
			}
		});

	CurrentTemplateEditor = newEditor;

	TSharedRef<SDockTab> newTab = SNew(SDockTab)
		.TabRole(ETabRole::NomadTab)
		.Label(LOCTEXT("InventoryTemplateEditorTabTitle", "Inventory Template Editor"))
		.ToolTipText(LOCTEXT("InventoryTemplateEditorTooltipText", "Create and edit Mountea Inventory Item Templates"))
		[
			newEditor
		];
	
	newTab->SetTabIcon(FMounteaAdvancedInventoryEditorStyle::GetBrush("MAISStyleSet.TemplatesEditor"));

	return newTab;
}

void FMounteaAdvancedInventorySystemEditor::OpenCraftingRecipesEditor()
{
	FGlobalTabmanager::Get()->TryInvokeTab(CraftingRecipesEditorTabId);
}

TSharedRef<SDockTab> FMounteaAdvancedInventorySystemEditor::SpawnCraftingRecipesEditorTab(const FSpawnTabArgs& Args)
{
	TSharedRef<SMounteaCraftingRecipesEditor> Editor = SNew(SMounteaCraftingRecipesEditor);
	CurrentRecipesEditor = Editor;
	TWeakPtr<SMounteaCraftingRecipesEditor> WeakEditor = Editor;
	TSharedRef<SDockTab> Tab = SNew(SDockTab).TabRole(ETabRole::NomadTab)
		.Label(LOCTEXT("CraftingRecipesLabel", "Crafting Recipes Editor"))
		.ToolTipText(LOCTEXT("CraftingRecipesTooltip", "Create and edit Mountea crafting recipes"))[Editor];
	Tab->SetTabIcon(FMounteaAdvancedInventoryEditorStyle::GetBrush("MAISStyleSet.CraftingRecipesEditor"));
	Tab->SetCanCloseTab(SDockTab::FCanCloseTab::CreateLambda([WeakEditor]()
	{ auto Pinned = WeakEditor.Pin(); return !Pinned || Pinned->CanCloseEditor(); }));
	return Tab;
}

void FMounteaAdvancedInventorySystemEditor::OpenLoadoutsEditor()
{
	FGlobalTabmanager::Get()->TryInvokeTab(LoadoutsEditorTabId);
}

TSharedRef<SDockTab> FMounteaAdvancedInventorySystemEditor::SpawnLoadoutsEditorTab(const FSpawnTabArgs& Args)
{
	TSharedRef<SMounteaLoadoutsEditor> editor = SNew(SMounteaLoadoutsEditor);
	CurrentLoadoutsEditor = editor;
	TWeakPtr<SMounteaLoadoutsEditor> weakEditor = editor;
	TSharedRef<SDockTab> tab = SNew(SDockTab)
		.TabRole(ETabRole::NomadTab)
		.Label(LOCTEXT("LoadoutsLabel", "Loadouts Editor"))
		.ToolTipText(LOCTEXT("LoadoutsTooltip", "Edit Mountea loadouts and their items"))
		[
			editor
		];
	tab->SetTabIcon(FMounteaAdvancedInventoryEditorStyle::GetBrush("MAISStyleSet.LoadoutsEditor"));
	tab->SetCanCloseTab(SDockTab::FCanCloseTab::CreateLambda([weakEditor]()
	{
		const TSharedPtr<SMounteaLoadoutsEditor> pinned = weakEditor.Pin();
		return !pinned || pinned->CanCloseEditor();
	}));
	return tab;
}

void FMounteaAdvancedInventorySystemEditor::SetupDefaultsButtonClicked()
{
	const FMAISSetupDefaultsReport report = FMounteaInventorySetupUtilities::RunSetupDefaults();
	MAISSetupDefaultsPopup::Open(report);
}

void FMounteaAdvancedInventorySystemEditor::OpenDocumentation()
{
	FPlatformProcess::LaunchURL(TEXT("https://mountea.tools/docs/advancedinventoryequipmentsystem/overview/"), nullptr, nullptr);
}

void FMounteaAdvancedInventorySystemEditor::RegisterMenus()
{
	if (!UToolMenus::Get()->IsMenuRegistered(MounteaAdvancedInventoryToolbar::MounteaSharedMenuName))
		UToolMenus::Get()->RegisterMenu(MounteaAdvancedInventoryToolbar::MounteaSharedMenuName, NAME_None, EMultiBoxType::Menu, false);

	UToolMenu* toolbarMenu = UToolMenus::Get()->ExtendMenu(MenuName);
	FToolMenuSection& sharedSection = toolbarMenu->FindOrAddSection(MounteaAdvancedInventoryToolbar::MounteaSharedSectionName);
	sharedSection.Label = LOCTEXT("MounteaSharedSection_Label", "Mountea Framework");

	if (sharedSection.FindEntry(MounteaAdvancedInventoryToolbar::MounteaSharedButtonName) == nullptr)
	{
		FToolMenuEntry comboButton = FToolMenuEntry::InitComboButton(
			MounteaAdvancedInventoryToolbar::MounteaSharedButtonName,
			FUIAction(),
			FOnGetContent::CreateLambda([SharedMenuName = MounteaAdvancedInventoryToolbar::MounteaSharedMenuName, CmdList = PluginCommands]() -> TSharedRef<SWidget>
			{
				return UToolMenus::Get()->GenerateWidget(SharedMenuName, FToolMenuContext(CmdList));
			}),
			LOCTEXT("MounteaMainMenu_Label", "Mountea Framework"),
			LOCTEXT("MounteaMainMenu_Tooltip", "📂 Open Mountea Framework menu.\n\n❔ Provides access to all Mountea Framework tools, documentation, and support."),
			FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.MounteaLogo"),
			false,
			MounteaAdvancedInventoryToolbar::MounteaSharedButtonName
		);
		comboButton.StyleNameOverride = "CalloutToolbar";
		sharedSection.AddEntry(comboButton);
	}

	FToolMenuOwnerScoped OwnerScoped(this);
	{
		// Register in Help menu
		if (UToolMenu* toolMenu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Help"))
		{
			if (toolMenu->ContainsSection("MounteaFramework") == false)
			{
				FToolMenuSection& mounteaSection = toolMenu->FindOrAddSection("MounteaFramework");
				mounteaSection.InsertPosition.Position = EToolMenuInsertType::First;
				mounteaSection.Label = FText::FromString(TEXT("Mountea Framework"));
				FToolMenuEntry supportEntry = mounteaSection.AddMenuEntryWithCommandList(
					FMAISCommands::Get().MAI_MounteaSupportAction,
					PluginCommands,
					LOCTEXT("MounteaSystemEditor_SupportButton_Label", "Mountea Support"),
					LOCTEXT("MounteaSystemEditor_SupportButton_ToolTip", "🆘 Open Mountea Framework Support channel"),
					FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.Help")
				);
				supportEntry.Name = FName("MounteaFrameworkSupport");
			}
		}

		// Extend shared submenu with a nested Inventory submenu entry
		UToolMenu* sharedMenu = UToolMenus::Get()->ExtendMenu(MounteaAdvancedInventoryToolbar::MounteaSharedMenuName);
		{
			FToolMenuSection& invSection = sharedMenu->FindOrAddSection("MounteaInventory");
			invSection.Label = LOCTEXT("InvSection_Label", "Mountea Advanced Inventory & Equipment");
			invSection.AddEntry(FToolMenuEntry::InitSubMenu(
				"MounteaInventorySubMenu",
				LOCTEXT("InvSubMenu_Label", "Mountea Advanced Inventory"),
				LOCTEXT("InvSubMenu_Tooltip", "📦 Mountea Advanced Inventory & Equipment tools"),
				FNewToolMenuDelegate::CreateLambda([this](UToolMenu* subMenu)
				{
					// TOOLS
					{
						FToolMenuSection& toolsSection = subMenu->FindOrAddSection("MounteaInventory_Tools");
						toolsSection.Label = LOCTEXT("InvTools_Label", "Mountea Inventory Tools");
						toolsSection.AddMenuEntryWithCommandList(
							FMAISCommands::Get().MAI_SetupDefaultsAction,
							PluginCommands,
							LOCTEXT("MounteaSystemEditor_SetupDefaultsButton_Label", "Setup Defaults"),
							LOCTEXT("MounteaSystemEditor_SetupDefaultsButton_ToolTip", "Setup missing Mountea Advanced Inventory defaults and required player components."),
							FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.AutoSetup")
						);
						toolsSection.AddEntry(FToolMenuEntry::InitMenuEntry(
							"MounteaInventory_TemplateEditor",
							LOCTEXT("MounteaSystemEditor_TemplateEditorButton_Label", "Mountea Inventory Template Editor"),
							LOCTEXT("MounteaSystemEditor_TemplateEditorButton_ToolTip", "🎨 Open Mountea Inventory Template Editor\n\n❔ Create and edit Mountea Inventory Item Templates with a comprehensive visual editor. Design items with properties, assets, materials, and custom attributes.\n\n💡 Features include:\n- Visual template creation\n- Asset management\n- Property validation\n- Items import/export"),
							FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.TemplatesEditor"),
							FToolMenuExecuteAction::CreateLambda([this](const FToolMenuContext&) { OpenInventoryTemplateEditor(); })
						));
						toolsSection.AddEntry(FToolMenuEntry::InitMenuEntry(
							"MounteaInventory_CraftingRecipesEditor",
							LOCTEXT("CraftingRecipesMenu", "Mountea Crafting Recipes Editor"),
							LOCTEXT("CraftingRecipesMenuTooltip", "Create, edit, duplicate, import and export crafting recipes."),
							FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.CraftingRecipesEditor"),
							FToolMenuExecuteAction::CreateLambda([this](const FToolMenuContext&) { OpenCraftingRecipesEditor(); })
						));
						toolsSection.AddEntry(FToolMenuEntry::InitMenuEntry(
							"MounteaInventory_LoadoutsEditor",
							LOCTEXT("LoadoutsMenu", "Mountea Loadouts Editor"),
							LOCTEXT("LoadoutsMenuTooltip", "Edit, import and export loadouts and their items."),
							FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.LoadoutsEditor"),
							FToolMenuExecuteAction::CreateLambda([this](const FToolMenuContext&)
							{
								OpenLoadoutsEditor();
							})
						));

					}

					// PLUGIN CONTENT
					{
						FToolMenuSection& contentSection = subMenu->FindOrAddSection("MounteaInventory_Content");
						contentSection.Label = LOCTEXT("InvContent_Label", "Mountea Plugin Content");
						contentSection.AddEntry(FToolMenuEntry::InitMenuEntry(
							"MounteaInventory_ExampleLevel",
							LOCTEXT("MounteaSystemEditor_OpenExampleLevel_Label", "Open Example Level"),
							LOCTEXT("MounteaSystemEditor_OpenExampleLevel_ToolTip", "🌄 Opens an example level demonstrating Mountea Advanced Inventory & Equipment System"),
							FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.Level"),
							FToolMenuExecuteAction::CreateLambda([](const FToolMenuContext&)
							{
								const FString mapPath = TEXT("/MounteaAdvancedInventorySystem/ExampleLevel/M_InventoryWorld");
								if (FPackageName::DoesPackageExist(mapPath))
									FEditorFileUtils::LoadMap(mapPath, false, true);
								else
								{
									FMounteaEditorNotificationHelpers::ShowNotification(
										TEXT("Unable to open example level!"),
										EMounteaEditorNotificationType::Error,
										TEXT("The example level is missing. Please, verify that the Mountea Advanced Inventory & Equipment plugin is installed correctly!"));
								}
							})
						));
						contentSection.AddEntry(FToolMenuEntry::InitMenuEntry(
							"MounteaInventory_PluginFolder",
							LOCTEXT("MounteaSystemEditor_OpenPluginFolder_Label", "Open Plugin Folder"),
							LOCTEXT("MounteaSystemEditor_OpenPluginFolder_ToolTip", "📂 Open the Mountea Advanced Inventory & Equipment plugin's folder"),
							FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.Folder"),
							FToolMenuExecuteAction::CreateLambda([](const FToolMenuContext&)
							{
								const FContentBrowserModule& contentBrowserModule = FModuleManager::LoadModuleChecked<FContentBrowserModule>("ContentBrowser");
								TArray<FString> folderPaths;
								folderPaths.Add(TEXT("/MounteaAdvancedInventorySystem"));
								contentBrowserModule.Get().SetSelectedPaths(folderPaths, true);
							})
						));
					}
					
					// SETTINGS
					{
						FToolMenuSection& settingsSection = subMenu->FindOrAddSection("MounteaInventory_Settings");
						settingsSection.Label = LOCTEXT("InvSettings_Label", "Mountea Advanced Inventory Settings");
						settingsSection.AddEntry(FToolMenuEntry::InitMenuEntry(
							"MounteaInventory_Settings",
							LOCTEXT("MounteaSystemEditor_SettingsButton_Label", "Mountea Advanced Inventory Settings"),
							LOCTEXT("MounteaSystemEditor_SettingsButton_ToolTip", "⚙ Open Mountea Advanced Inventory Settings\n\n❔ Configure core Advanced Inventory system settings including default behaviors, performance options, and Advanced Inventory flow parameters. Customize your Advanced Inventory system's foundation here."),
							FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.Settings"),
							FToolMenuExecuteAction::CreateLambda([this](const FToolMenuContext&)
							{
								UMounteaAdvancedInventorySystemEditorStatics::OpenSettings("Project",  TEXT("Mountea Framework"), TEXT("Mountea Inventory System"));
							})
						));
						settingsSection.AddEntry(FToolMenuEntry::InitMenuEntry(
							"MounteaInventory_EditorSettings",
							LOCTEXT("MounteaSystemEditor_EditorSettingsButton_Label", "Mountea Advanced Inventory Editor Settings"),
							LOCTEXT("MounteaSystemEditor_EditorSettingsButton_ToolTip", "⚙ Open Mountea Advanced Inventory Editor Settings\n\n❔ Customize your Advanced Inventory editor experience with settings for:TBD\n\nAll settings are saved in DefaultMounteaSettings.ini"),
							FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.Settings"),
							FToolMenuExecuteAction::CreateLambda([this](const FToolMenuContext&)
							{
								UMounteaAdvancedInventorySystemEditorStatics::OpenSettings("Project",  TEXT("Mountea Framework"), TEXT("Mountea Inventory System (Editor)"));
							})
						));
					}

					// CONFIG
					{
						FToolMenuSection& configSection = subMenu->FindOrAddSection("MounteaInventory_Config");
						configSection.Label = LOCTEXT("InvConfig_Label", "Mountea Advanced Inventory Configs");
						
						// Global UI Config
						configSection.AddEntry(FToolMenuEntry::InitSubMenu(
							"MounteaInventory_Config_GlobalConfigSubMenu",
							LOCTEXT("MounteaSystemEditor_GlobalConfigSubMenu_Label", "Shared Config"),
							LOCTEXT("MounteaSystemEditor_GlobalConfigSubMenu_ToolTip", "📄 Open Mountea Inventory & Equipment shared configuration menus."),
							FNewToolMenuDelegate::CreateLambda([](UToolMenu* globalConfigSubMenu)
							{
								FToolMenuSection& inventoryConfigSection = globalConfigSubMenu->FindOrAddSection("MounteaInventory_Config_GlobalConfig");
								inventoryConfigSection.Label = LOCTEXT("InvConfigGlobalConfig_Label", "Shared Configs");
								inventoryConfigSection.AddEntry(FToolMenuEntry::InitMenuEntry(
									"MounteaInventory_GlobalConfig",
									LOCTEXT("MounteaSystemEditor_GlobalInventoryConfigButton_Label", "Global Config"),
									LOCTEXT("MounteaSystemEditor_GlobalInventoryConfigButton_ToolTip", "📄 Open Mountea Inventory & Equipment Global Configuration\n\n❔ Define shared data definitions, including named JSON object definitions used for JSON generation and validation."),
									FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.Config"),
									FToolMenuExecuteAction::CreateLambda([](const FToolMenuContext&)
									{
										FText errorMessage;
										const UMounteaAdvancedInventorySettings* settings = GetDefault<UMounteaAdvancedInventorySettings>();
										UMounteaAdvancedInventorySystemEditorStatics::OpenConfig(
											settings ? settings->GlobalConfig.ToSoftObjectPath() : FSoftObjectPath(),
											errorMessage,
											LOCTEXT("MounteaSystemEditor_GlobalInventoryConfigButton_Error", "Unable to locate the Mountea Inventory Global Config asset.\nPlease, open Inventory & Equipment Settings and select proper Config!"));
									})
								));
								inventoryConfigSection.AddEntry(FToolMenuEntry::InitMenuEntry(
									"MounteaInventory_Config",
									LOCTEXT("MounteaSystemEditor_GlobalConfigButton_Label", "Global UI Config"),
									LOCTEXT("MounteaSystemEditor_GlobalConfigButton_ToolTip", "📄 Open Mountea Inventory & Equipment Global UI Configuration\n\n❔ Define shared UI elements, like Theme, Fonts, Modals etc."),
									FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.Config"),
									FToolMenuExecuteAction::CreateLambda([](const FToolMenuContext&)
									{
										FText errorMessage;
										const UMounteaAdvancedInventorySettings* settings = GetDefault<UMounteaAdvancedInventorySettings>();
										UMounteaAdvancedInventorySystemEditorStatics::OpenConfig(
											settings ? settings->GlobalUIConfig.ToSoftObjectPath() : FSoftObjectPath(),
											errorMessage,
											LOCTEXT("MounteaSystemEditor_GlobalConfigButton_Error", "Unable to locate the Mountea Inventory Config asset.\nPlease, open Inventory & Equipment Settings and select proper Config!"));
									})
								));
							}),
							false,
							FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.Config")
						));
						
						// Inventory Config
						configSection.AddEntry(FToolMenuEntry::InitSubMenu(
							"MounteaInventory_Config_InventorySubMenu",
							LOCTEXT("MounteaSystemEditor_InventoryConfigSubMenu_Label", "Inventory"),
							LOCTEXT("MounteaSystemEditor_InventoryConfigSubMenu_ToolTip", "📄 Open Mountea Inventory configuration menus."),
							FNewToolMenuDelegate::CreateLambda([](UToolMenu* inventoryConfigSubMenu)
							{
								FToolMenuSection& inventoryConfigSection = inventoryConfigSubMenu->FindOrAddSection("MounteaInventory_Config_Inventory");
								inventoryConfigSection.Label = LOCTEXT("InvConfigInventory_Label", "Inventory");
								inventoryConfigSection.AddEntry(FToolMenuEntry::InitMenuEntry(
									"MounteaInventory_Config",
									LOCTEXT("MounteaSystemEditor_ConfigButton_Label", "Mountea Advanced Inventory Config"),
									LOCTEXT("MounteaSystemEditor_ConfigButton_ToolTip", "📄 Open Mountea Inventory Configuration\n\n❔ Define inventory types, rarities, categories, limits and notification behaviors used by the core system."),
									FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.Config"),
									FToolMenuExecuteAction::CreateLambda([](const FToolMenuContext&)
									{
										FText errorMessage;
										const UMounteaAdvancedInventorySettings* settings = GetDefault<UMounteaAdvancedInventorySettings>();
										UMounteaAdvancedInventorySystemEditorStatics::OpenConfig(
											settings ? settings->AdvancedInventorySettingsConfig.ToSoftObjectPath() : FSoftObjectPath(),
											errorMessage,
											LOCTEXT("MounteaSystemEditor_ConfigButton_Error", "Unable to locate the Mountea Inventory Config asset.\nPlease, open Inventory & Equipment Settings and select proper Config!"));
									})
								));
								inventoryConfigSection.AddEntry(FToolMenuEntry::InitMenuEntry(
									"MounteaInventory_UIConfig",
									LOCTEXT("MounteaSystemEditor_UIConfigButton_Label", "Mountea Advanced Inventory UI Config"),
									LOCTEXT("MounteaSystemEditor_UIConfigButton_ToolTip", "📄 Open Mountea Inventory UI Configuration\n\n❔ Define inventory UI classes, styles and themes."),
									FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.Config"),
									FToolMenuExecuteAction::CreateLambda([](const FToolMenuContext&)
									{
										FText errorMessage;
										const UMounteaAdvancedInventorySettings* settings = GetDefault<UMounteaAdvancedInventorySettings>();
										UMounteaAdvancedInventorySystemEditorStatics::OpenConfig(
											settings ? settings->AdvancedInventoryUISettingsConfig.ToSoftObjectPath() : FSoftObjectPath(),
											errorMessage,
											LOCTEXT("MounteaSystemEditor_UIConfigButton_Error", "Unable to locate the Mountea Inventory UI Config asset.\nPlease, open Inventory & Equipment Settings and select proper Config!"));
									})
								));
							}),
							false,
							FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.Config")
						));
						
						// Equipment Config
						configSection.AddEntry(FToolMenuEntry::InitSubMenu(
							"MounteaInventory_Config_EquipmentSubMenu",
							LOCTEXT("MounteaSystemEditor_EquipmentConfigSubMenu_Label", "Equipment"),
							LOCTEXT("MounteaSystemEditor_EquipmentConfigSubMenu_ToolTip", "📄 Open Mountea Equipment configuration menus."),
							FNewToolMenuDelegate::CreateLambda([](UToolMenu* equipmentConfigSubMenu)
							{
								FToolMenuSection& equipmentConfigSection = equipmentConfigSubMenu->FindOrAddSection("MounteaInventory_Config_Equipment");
								equipmentConfigSection.Label = LOCTEXT("InvConfigEquipment_Label", "Equipment");
								equipmentConfigSection.AddEntry(FToolMenuEntry::InitMenuEntry(
									"MounteaInventory_EquipmentConfig",
									LOCTEXT("MounteaSystemEditor_EquipmentConfigButton_Label", "Mountea Advanced Equipment Config"),
									LOCTEXT("MounteaSystemEditor_EquipmentConfigButton_ToolTip", "📄 Open Mountea Equipment Configuration\n\n❔ Define Equipment types, slots, rules and other configuration."),
									FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.Config"),
									FToolMenuExecuteAction::CreateLambda([](const FToolMenuContext&)
									{
										FText errorMessage;
										const UMounteaAdvancedInventorySettings* settings = GetDefault<UMounteaAdvancedInventorySettings>();
										UMounteaAdvancedInventorySystemEditorStatics::OpenConfig(
											settings ? settings->AdvancedEquipmentSettingsConfig.ToSoftObjectPath() : FSoftObjectPath(),
											errorMessage,
											LOCTEXT("MounteaSystemEditor_EquipmentConfigButton_Error", "Unable to locate the Mountea Equipment Config asset.\nPlease, open Inventory & Equipment Settings and select proper Config!"));
									})
								));
								equipmentConfigSection.AddEntry(FToolMenuEntry::InitMenuEntry(
									"MounteaInventory_EquipmentUIConfig",
									LOCTEXT("MounteaSystemEditor_EquipmentUIConfigButton_Label", "Mountea Advanced Equipment UI Config"),
									LOCTEXT("MounteaSystemEditor_EquipmentUIConfigButton_ToolTip", "Open Mountea Equipment UI Configuration"),
									FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.Config"),
									FToolMenuExecuteAction::CreateLambda([](const FToolMenuContext&)
									{
										FText errorMessage;
										const UMounteaAdvancedInventorySettings* settings = GetDefault<UMounteaAdvancedInventorySettings>();
										UMounteaAdvancedInventorySystemEditorStatics::OpenConfig(
											settings ? settings->AdvancedEquipmentUISettingsConfig.ToSoftObjectPath() : FSoftObjectPath(),
											errorMessage,
											LOCTEXT("MounteaSystemEditor_EquipmentUIConfigButton_Error", "Unable to locate the Mountea Equipment UI Config asset.\nPlease, open Inventory & Equipment Settings and select proper Config!"));
									})
								));
							}),
							false,
							FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.Config")
						));
						
						// Crafting Config
						configSection.AddEntry(FToolMenuEntry::InitSubMenu(
							"MounteaInventory_Config_CraftingSubMenu",
							LOCTEXT("MounteaSystemEditor_CraftingConfigSubMenu_Label", "Crafting"),
							LOCTEXT("MounteaSystemEditor_CraftingConfigSubMenu_ToolTip", "📄 Open Mountea Crafting configuration menus."),
							FNewToolMenuDelegate::CreateLambda([](UToolMenu* equipmentConfigSubMenu)
							{
								FToolMenuSection& equipmentConfigSection = equipmentConfigSubMenu->FindOrAddSection("MounteaInventory_Config_Crafting");
								equipmentConfigSection.Label = LOCTEXT("InvConfigCrafting_Label", "Crafting");
								equipmentConfigSection.AddEntry(FToolMenuEntry::InitMenuEntry(
									"MounteaInventory_CraftingConfig",
									LOCTEXT("MounteaSystemEditor_CraftingConfigButton_Label", "Mountea Advanced Crafting Config"),
									LOCTEXT("MounteaSystemEditor_CraftingConfigButton_ToolTip", "Open Mountea Crafting Configuration"),
									FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.Config"),
									FToolMenuExecuteAction::CreateLambda([](const FToolMenuContext&)
									{
										FText errorMessage;
										const UMounteaAdvancedInventorySettings* settings = GetDefault<UMounteaAdvancedInventorySettings>();
										UMounteaAdvancedInventorySystemEditorStatics::OpenConfig(
											settings ? settings->AdvancedCraftingSettingsConfig.ToSoftObjectPath() : FSoftObjectPath(),
											errorMessage,
											LOCTEXT("MounteaSystemEditor_CraftingConfigButton_Error", "Unable to locate the Mountea Crafting Config asset.\nPlease, open Inventory & Equipment Settings and select proper Config!"));
									})
								));
								equipmentConfigSection.AddEntry(FToolMenuEntry::InitMenuEntry(
									"MounteaInventory_CraftingUIConfig",
									LOCTEXT("MounteaSystemEditor_CraftingUIConfigButton_Label", "Mountea Advanced Crafting UI Config"),
									LOCTEXT("MounteaSystemEditor_CraftingUIConfigButton_ToolTip", "Open Mountea Crafting UI Configuration"),
									FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.Config"),
									FToolMenuExecuteAction::CreateLambda([](const FToolMenuContext&)
									{
										FText errorMessage;
										const UMounteaAdvancedInventorySettings* settings = GetDefault<UMounteaAdvancedInventorySettings>();
										UMounteaAdvancedInventorySystemEditorStatics::OpenConfig(
											settings ? settings->AdvancedCraftingUISettingsConfig.ToSoftObjectPath() : FSoftObjectPath(),
											errorMessage,
											LOCTEXT("MounteaSystemEditor_CraftingUIConfigButton_Error", "Unable to locate the Mountea Crafting UI Config asset.\nPlease, open Inventory & Equipment Settings and select proper Config!"));
									})
								));
							}),
							false,
							FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.Config")
						));
					}					

					// LINKS
					{
						FToolMenuSection& linksSection = subMenu->FindOrAddSection("MounteaInventory_Links");
						linksSection.Label = LOCTEXT("InvLinks_Label", "Mountea Inventory Links");
						linksSection.AddMenuEntryWithCommandList(
							FMAISCommands::Get().MAI_MounteaSupportAction,
							this->PluginCommands,
							LOCTEXT("MounteaSystemEditor_SupportButton_Label", "Mountea Support"),
							LOCTEXT("InventoryLinks_Support_ToolTip", "🆘 Open Mountea Framework Support Channel\n\n❔ Get direct assistance from our support team and community. Find solutions to common issues, share your experiences, and get help with implementation challenges. Join our active community of developers!"),
							FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.Help"),
							NAME_None,
							FName("MounteaInventory_Support")
						);
						linksSection.AddEntry(FToolMenuEntry::InitMenuEntry(
							"MounteaInventory_Wiki",
							LOCTEXT("MounteaSystemEditor_WikiButton_Label", "Mountea Advanced Inventory Wiki"),
							LOCTEXT("MounteaSystemEditor_WikiButton_ToolTip", "📖 Open Mountea Advanced Inventory Documentation\n\n❔ Access comprehensive guides, tutorials, and API references. Find detailed examples, best practices, and advanced features to master the Mountea Advanced Inventory System. Your one-stop resource for all documentation needs."),
							FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.Wiki"),
							FExecuteAction::CreateStatic(&FMounteaAdvancedInventorySystemEditor::OpenDocumentation)
						));
						linksSection.AddEntry(FToolMenuEntry::InitMenuEntry(
							"MounteaInventory_Youtube",
							LOCTEXT("MounteaSystemEditor_YoutubeButton_Label", "Mountea Advanced Inventory Youtube"),
							LOCTEXT("MounteaSystemEditor_YoutubeButton_ToolTip", "👁️ Watch Mountea Advanced Inventory Youtube Videos\n\n❔ Visual learning resources featuring step-by-step tutorials, implementation guides, and practical examples. Perfect for both beginners and advanced users looking to expand their knowledge through video content."),
							FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.Youtube"),
							FToolMenuExecuteAction::CreateLambda([](const FToolMenuContext&)
							{
								FPlatformProcess::LaunchURL(TEXT("https://www.youtube.com/playlist?list=PLIU53wA8zZmgc1ty7R8WDHkYg037xT503"), nullptr, nullptr);
							})
						));
					}

				}),
				false,
				FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.InventorySystemIcon")
			));
		}

		// Shared Tools section are always last; all plugins contribute; FindEntry guards prevent duplicates
		{
			FToolMenuSection& toolsSection = sharedMenu->FindOrAddSection("MounteaFramework_Tools");
			toolsSection.InsertPosition = FToolMenuInsert(NAME_None, EToolMenuInsertType::Last);
			toolsSection.Label = LOCTEXT("Tools_Label", "Mountea Tools");

			if (toolsSection.FindEntry("MounteaInventory_InventoryManager") == nullptr)
				toolsSection.AddEntry(FToolMenuEntry::InitMenuEntry(
					"MounteaInventory_InventoryManager",
					LOCTEXT("MounteaSystemEditor_InventoryManagerButton_Label", "Mountea Inventory Manager"),
					LOCTEXT("MounteaSystemEditor_InventoryManagerButton_ToolTip", "💼 Open Mountea Inventory Manager Tool\n\n❔ A browser-based Inventory Template Editor for Unreal Engine projects — manage item templates online from any device. Simple, fast, and accessible.\n\n💡 Features include:\n- Create and edit item templates\n- Manage item properties and categories\n- Export templates for use in Unreal Engine projects"),
					FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.InventoryManager"),
					FToolMenuExecuteAction::CreateLambda([](const FToolMenuContext&)
					{
						FPlatformProcess::LaunchURL(TEXT("https://mountea-framework.github.io/InventoryManager/"), nullptr, nullptr);
					})
				));

			if (toolsSection.FindEntry("MounteaFramework_Dialoguer") == nullptr)
				toolsSection.AddEntry(FToolMenuEntry::InitMenuEntry(
					"MounteaFramework_Dialoguer",
					LOCTEXT("MounteaSystemEditor_DialoguerButton_Label", "Mountea Dialoguer"),
					LOCTEXT("MounteaSystemEditor_DialoguerButton_ToolTip", "⛰ Open Mountea Dialoguer Standalone Tool\n\n❔ A powerful standalone dialogue crafting tool designed for narrative designers and writers. Create, edit, and manage complex dialogue trees with an intuitive interface. Seamlessly import your `.mnteadlg` files directly into the Mountea Dialogue System.\n\n💡 Perfect for teams wanting to separate dialogue content creation from engine implementation."),
					FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.Dialoguer"),
					FToolMenuExecuteAction::CreateLambda([](const FToolMenuContext&)
					{
						FPlatformProcess::LaunchURL(TEXT("https://mountea.tools/dialoguer"), nullptr, nullptr);
					})
				));

			if (toolsSection.FindEntry("MounteaFramework_Launcher") == nullptr)
				toolsSection.AddEntry(FToolMenuEntry::InitMenuEntry(
					"MounteaFramework_Launcher",
					LOCTEXT("MounteaSystemEditor_LauncherButton_Label", "Mountea Project Launcher"),
					LOCTEXT("MounteaSystemEditor_LauncherButton_ToolTip", "🚀 Open Mountea Project Launcher\n\n❔ A versatile standalone tool for streamlined project testing and deployment. Launch your projects with customized configurations, test different build settings, and validate implementations in various environments.\n\n💡 Features include:\n- Multiple configuration profiles\n- Quick-launch presets\n- Custom command-line parameters\n- Integrated testing tools"),
					FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.Launcher"),
					FToolMenuExecuteAction::CreateLambda([](const FToolMenuContext&)
					{
						FPlatformProcess::LaunchURL(TEXT("https://github.com/Mountea-Framework/MounteaProjectLauncher"), nullptr, nullptr);
					})
				));

			if (toolsSection.FindEntry("MounteaFramework_Builder") == nullptr)
				toolsSection.AddEntry(FToolMenuEntry::InitMenuEntry(
					"MounteaFramework_Builder",
					LOCTEXT("MounteaSystemEditor_BuilderButton_Label", "Mountea Unreal Builder"),
					LOCTEXT("MounteaSystemEditor_BuilderButton_ToolTip", "🏗 Open Mountea Unreal Builder\n\n❔ A desktop application for automating Unreal Engine plugin and project builds across multiple engine versions and platforms."),
					FSlateIcon(FMounteaAdvancedInventoryEditorStyle::GetAppStyleSetName(), "MAISStyleSet.Builder"),
					FToolMenuExecuteAction::CreateLambda([](const FToolMenuContext&)
					{
						FPlatformProcess::LaunchURL(TEXT("https://github.com/Mountea-Framework/MounteaUnrealBuilder"), nullptr, nullptr);
					})
				));
		}
	}
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FMounteaAdvancedInventorySystemEditor, MounteaAdvancedInventorySystemEditor)
