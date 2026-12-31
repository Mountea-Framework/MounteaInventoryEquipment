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

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Definitions/MounteaInventoryBaseUIDataTypes.h"
#include "Interfaces/UserInterface/MounteaAdvancedInventorySharedHUDInterface.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MounteaInventoryBaseUIStatics.generated.h"

class UMounteaAdvancedInventoryThemeConfig;
class UMounteaAdvancedInventoryScreenUIConfig;
class UTexture2D;
class AActor;
class APlayerController;
class UCanvasPanel;
class UMounteaAdvancedInventoryGlobalUIConfig;
class UMounteaAdvancedInventorySharedHUDSubsystem;
class UUserWidget;
class UWidget;
class UWidgetSwitcher;
class UNamedSlot;
class UUIComponent;
class UMounteaInventoryWidgetTagsComponent;
class UMounteaJsonObject;

struct FInventoryNotificationData;

/**
 * 
 */
UCLASS()
class MOUNTEAADVANCEDINVENTORYSYSTEM_API UMounteaInventoryBaseUIStatics : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	/**
	 * Gets the widget to which an initialized Designer UI component is attached.
	 * @param Component Component whose widget to retrieve.
	 * @return The owner widget, or nullptr if the component has no live owner.
	 */
	UFUNCTION(BlueprintPure, Category="Mountea|Inventory & Equipment|UI|Components",
		meta=(MounteaGetter),
		DisplayName="Get UI Component Owner Widget")
	static UWidget* GetUIComponentOwnerWidget(UUIComponent* Component);

	/**
	 * Collects components of the requested class or its subclasses from a widget and its descendants.
	 * @param RootWidget Widget at which to start the search, including nested widget trees and slot content.
	 * @param ComponentClass Component class to find.
	 * @param bResult True if at least one matching component was found, false otherwise.
	 * @param WidgetClassFilter Optional owner class to match. Descendants of other widget types are still searched.
	 * @return Matching runtime component instances, or an empty array if none match.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Components",
		meta=(MounteaGetter),
		meta=(DefaultToSelf="RootWidget"),
		meta=(DeterminesOutputType="ComponentClass"),
		DisplayName="Get All Widget Components By Class")
	static TArray<UUIComponent*> GetAllWidgetComponentsByClass(UWidget* RootWidget, TSubclassOf<UUIComponent> ComponentClass, bool& bResult, TSubclassOf<UWidget> WidgetClassFilter = nullptr);

	/**
	 * Finds each widget in the subtree that owns at least one matching UI component.
	 * @param RootWidget First widget to inspect, followed by its descendants.
	 * @param ComponentClass Component class to find, including subclasses.
	 * @param WidgetClassFilter Optional class to restrict the returned widgets.
	 * @return Each matching widget once, or an empty array if none match.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Components",
		meta=(MounteaGetter),
		meta=(DefaultToSelf="RootWidget"),
		meta=(DeterminesOutputType = "WidgetClassFilter"),
		DisplayName="Get All Widgets With Component")
	static TArray<UWidget*> GetAllWidgetsWithComponent(UWidget* RootWidget, TSubclassOf<UUIComponent> ComponentClass, TSubclassOf<UWidget> WidgetClassFilter = nullptr);

	/**
	 * Finds the first widget whose Mountea widget tags component contains the exact gameplay tag.
	 * @param RootWidget First widget to inspect, followed by its descendants in depth-first order.
	 * @param Tag Gameplay tag to match exactly.
	 * @param MatchingComponent Tags component that matched, or nullptr when the search fails.
	 * @param bResult True if a matching widget was found, false otherwise.
	 * @param WidgetClassFilter Optional class to restrict the matching widget.
	 * @return The matching widget, or nullptr if no widget has the tag.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Components",
		meta=(MounteaGetter),
		meta=(DefaultToSelf="RootWidget"),
		meta=(DeterminesOutputType = "WidgetClassFilter"),
		DisplayName="Find First Widget With Tag")
	static UWidget* FindFirstWidgetWithTag(UWidget* RootWidget, UPARAM(meta=(Categories="Mountea_Inventory.UI.ActionGroups,Mountea_Inventory.WidgetState,State")) FGameplayTag Tag, UMounteaInventoryWidgetTagsComponent*& MatchingComponent, bool& bResult, TSubclassOf<UWidget> WidgetClassFilter = nullptr);

	/**
	 * Resolves a category texture from the selected screen theme, inheriting the parent texture for unset children.
	 * @param CategoryId Parent category identifier from the inventory settings.
	 * @param SubCategoryId Optional child identifier; empty resolves the parent texture.
	 * @param OptionalUIConfig Screen configuration whose theme override takes precedence over the global theme.
	 * @return Soft texture reference, or an empty reference when the theme or category has no texture.
	 */
	UFUNCTION(BlueprintPure, Category="Mountea|Inventory & Equipment|UI|Theme",
		meta=(MounteaGetter),
		DisplayName="Get Category Icon")
	static TSoftObjectPtr<UTexture2D> GetCategoryIcon(const FString& CategoryId, const FString& SubCategoryId = TEXT(""), UMounteaAdvancedInventoryScreenUIConfig* OptionalUIConfig = nullptr);

	/**
	 * Applies prefix styles once per resolved theme and initializes each nested widget with the same theme.
	 * A valid theme is retained while the tree is pending. Reusing the same theme preserves current visual state;
	 * explicitly supplying a different theme restyles the instance. Designer preview calls may refresh the same theme.
	 * @param OwnerWidget Widget owning the instantiated tree to style.
	 * @param Theme Resolved owning screen theme to retain and pass to children.
	 * @return True when the instance has completed theme initialization; false when prerequisites are unavailable.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Theme",
		meta=(MounteaSetter),
		meta=(DefaultToSelf="OwnerWidget"),
		DisplayName="Apply Widget Theme By Prefix")
	static bool ApplyWidgetThemeByPrefix(UUserWidget* OwnerWidget, UMounteaAdvancedInventoryThemeConfig* Theme);

	/**
	 * Finds the retained theme of this widget or its owning widget hierarchy.
	 * @param OwnerWidget Widget whose screen theme is needed for dynamically created content.
	 * @return Retained screen theme, or nullptr when the hierarchy has not been initialized.
	 */
	UFUNCTION(BlueprintPure, Category="Mountea|Inventory & Equipment|UI|Theme",
		meta=(MounteaGetter),
		DisplayName="Get Widget Theme")
	static UMounteaAdvancedInventoryThemeConfig* GetWidgetTheme(UUserWidget* OwnerWidget);

	/**
	 * Reads the tags attached directly to a widget, excluding all nested widgets.
	 * @param Target Widget or named slot to inspect.
	 * @return Combined component tags, or an empty container for a missing or untagged widget.
	 */
	UFUNCTION(BlueprintPure, Category="Mountea|Inventory & Equipment|UI|Components",
		meta=(MounteaGetter),
		DisplayName="Get Widget Component Tags")
	static FGameplayTagContainer GetWidgetComponentTags(UWidget* Target);

	/**
	 * Finds the unique direct slot for a screen, including screens opened independently.
	 * @param Switcher Switcher containing tagged Named Slots in Designer order.
	 * @param ScreenState Exact configured screen state to find.
	 * @return The matching slot, or null for a missing or ambiguous screen.
	 */
	UFUNCTION(BlueprintPure, Category="Mountea|Inventory & Equipment|UI|Wrapper",
		meta=(MounteaGetter),
		DisplayName="Find Screen Slot")
	static UNamedSlot* FindScreenSlot(UWidgetSwitcher* Switcher, UPARAM(meta=(Categories="Mountea_Inventory.WidgetState,State")) FGameplayTag ScreenState);

	/**
	 * Searches once around the switcher for a different tab, skipping invalid and standalone-only slots.
	 * @param Switcher Switcher whose active child is the starting position.
	 * @param Step Positive for next, negative for previous. Zero leaves the current screen unchanged.
	 * @return The destination state, or an empty tag if there is no eligible destination.
	 */
	UFUNCTION(BlueprintPure, Category="Mountea|Inventory & Equipment|UI|Wrapper",
		meta=(MounteaGetter),
		DisplayName="Get Adjacent Screen State")
	static FGameplayTag GetAdjacentScreenState(UWidgetSwitcher* Switcher, int32 Step);

	/**
	 * Builds the JSON context for a screen opening request.
	 * @param Target Object that owns the payload.
	 * @param bStandalone Whether the screen should open outside normal tab navigation.
	 * @return The presentation payload, or null if its definition is unavailable.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Wrapper",
		meta=(MounteaGetter),
		meta=(DefaultToSelf="Target"),
		DisplayName="Create Screen Presentation")
	static UMounteaJsonObject* CreateScreenPresentation(UObject* Target, bool bStandalone);

	/**
	 * Reads the standalone flag from a screen command's optional JSON context.
	 * @param Payload Optional context received by the Wrapper.
	 * @return True only when the payload explicitly requests standalone presentation.
	 */
	UFUNCTION(BlueprintPure, Category="Mountea|Inventory & Equipment|UI|Wrapper",
		meta=(MounteaValidate),
		DisplayName="Is Standalone Presentation")
	static bool IsStandalonePresentation(UObject* Payload);

	/**
	 * Reads the configured states that require UI input.
	 * @return Exact interactive state tags, or an empty container without a global UI config.
	 */
	UFUNCTION(BlueprintPure, Category="Mountea|Inventory & Equipment|UI|Manager",
		meta=(MounteaGetter),
		DisplayName="Get Interactive Widget States")
	static FGameplayTagContainer GetInteractiveWidgetStates();

	/**
	 * Reads the configured root screen states independently of the current HUD.
	 * @return Screen tags, or an empty container without a global UI config.
	 */
	UFUNCTION(BlueprintPure, Category="Mountea|Inventory & Equipment|UI|Manager",
		meta=(MounteaGetter),
		DisplayName="Get Screen Widget States")
	static FGameplayTagContainer GetScreenWidgetStates();

	/**
	 * Reads the configured screens that always open outside normal tab navigation.
	 * @return Standalone-only screen tags, or an empty container without a global UI config.
	 */
	UFUNCTION(BlueprintPure, Category="Mountea|Inventory & Equipment|UI|Manager",
		meta=(MounteaGetter),
		DisplayName="Get Standalone Widget States")
	static FGameplayTagContainer GetStandaloneWidgetStates();

	/**
	 * Tests a supplied set of states against the global UI input configuration.
	 * @param States Current or proposed widget states.
	 * @return True when at least one exact state requires UI input.
	 */
	UFUNCTION(BlueprintPure, Category="Mountea|Inventory & Equipment|UI|Wrapper",
		meta=(MounteaValidate),
		DisplayName="Do Widget States Require UI Input")
	static bool DoWidgetStatesRequireUIInput(const FGameplayTagContainer& States);

	/**
	 * Checks whether a player has a root screen open, ignoring modal-only states.
	 * @param Target Shared HUD for the local player.
	 * @return True if the HUD contains an exact configured screen state.
	 */
	UFUNCTION(BlueprintPure, Category="Mountea|Inventory & Equipment|UI|Wrapper",
		meta=(MounteaValidate),
		DisplayName="Has Open Screen")
	static bool HasOpenScreen(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target);

	/**
	 * Tests whether a screen is restricted to standalone use regardless of how it was opened.
	 * @param ScreenState Exact root screen tag to test.
	 * @return True only for configured screens that always open independently.
	 */
	UFUNCTION(BlueprintPure, Category="Mountea|Inventory & Equipment|UI|Wrapper",
		meta=(MounteaValidate),
		DisplayName="Is Standalone Only Screen")
	static bool IsStandaloneOnlyScreen(UPARAM(meta=(Categories="Mountea_Inventory.WidgetState,State")) FGameplayTag ScreenState);

	/** Invalidates the per-config prefix index after editor changes. */
	static void InvalidateWidgetThemePrefixCache(const UMounteaAdvancedInventoryGlobalUIConfig* Config);

	static bool IsValidBaseUIHandler(const UObject* Target);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|UI|Manager",
		meta=(MounteaGetter),
		meta=(DefaultToSelf="Context"),
		meta=(CompactNodeTitle="Inventory & Equipment Shared HUD Subsystem"),
		DisplayName="Get Inventory & Equipment Shared HUD Subsystem")
	static UMounteaAdvancedInventorySharedHUDSubsystem* GetSharedHUDSubsystem(UObject* Context);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|UI|Settings",
		meta=(MounteaGetter),
		DisplayName="Get Global UI Config")
	static UMounteaAdvancedInventoryGlobalUIConfig* GetGlobalUIConfig();

	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Manager",
		meta=(MounteaSetter),
		meta=(ExpandBoolAsExecs="ReturnValue"),
		meta=(Keywords="container,viewport,make,add"),
		DisplayName="Create Wrapper Widget")
	static bool CreateWrapperWidget(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|UI|Manager",
		meta=(MounteaGetter),
		meta=(Keywords="container,viewport"),
		DisplayName="Get Wrapper Widget")
	static UUserWidget* GetWrapperWidget(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target);

	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Manager",
		meta=(MounteaSetter),
		meta=(Keywords="container,viewport,destroy"),
		DisplayName="Remove Wrapper Widget")
	static void RemoveWrapperWidget(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target);

	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Manager|Commands",
		meta=(MounteaSetter),
		meta=(MounteaCommand),
		DisplayName="Inventory UI Manager - Execute Widget Command")
	static void ExecuteWidgetCommandFromManager(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target,
		const FString& Command, UObject* OptionalPayload);

	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Notifications",
		meta=(MounteaGetter),
		DisplayName="Get Notification Container")
	static UWidget* GetNotificationContainer(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target);

	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Notifications",
		meta=(MounteaSetter),
		meta=(DefaultToSelf="Target"),
		DisplayName="Set Notification Container")
	static void SetNotificationContainer(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target, UWidget* NewNotificationContainer);

	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Notifications",
		meta=(MounteaSetter),
		meta=(DefaultToSelf="Target"),
		DisplayName="Create Inventory Notification")
	static void CreateInventoryNotification(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target, const FInventoryNotificationData& NotificationData);

	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Notifications",
		meta=(MounteaSetter),
		meta=(DefaultToSelf="Target"),
		DisplayName="Remove Inventory Notifications")
	static void RemoveInventoryNotifications(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target);

	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Wrapper",
		meta=(MounteaGetter),
		meta=(DefaultToSelf="Target"),
		DisplayName="Get Widget States")
	static FGameplayTagContainer GetManagerWidgetStates(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target);

	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Wrapper",
		meta=(MounteaSetter),
		meta=(DefaultToSelf="Target"),
		DisplayName="Set Widget States")
	static void SetManagerWidgetStates(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target,
		UPARAM(meta=(Categories="Mountea_Inventory.WidgetState,State")) const FGameplayTagContainer& NewStates);

	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Wrapper",
		meta=(MounteaSetter),
		meta=(DefaultToSelf="Target"),
		meta=(AutoCreateRefTerm="Tag"),
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Add Widget State Tag")
	static bool AddWidgetStateTag(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target,
		UPARAM(meta=(Categories="Mountea_Inventory.WidgetState,State")) const FGameplayTag& Tag);

	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Wrapper",
		meta=(MounteaSetter),
		meta=(DefaultToSelf="Target"),
		meta=(AutoCreateRefTerm="Tag"),
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Remove Widget State Tag")
	static bool RemoveWidgetStateTag(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target,
		UPARAM(meta=(Categories="Mountea_Inventory.WidgetState,State")) const FGameplayTag& Tag);

	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Wrapper",
		meta=(MounteaValidate),
		meta=(DefaultToSelf="Target"),
		meta=(AutoCreateRefTerm="Tag"),
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Has Widget State Tag")
	static bool HasWidgetStateTag(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target,
		UPARAM(meta=(Categories="Mountea_Inventory.WidgetState,State")) const FGameplayTag& Tag, bool bExactMatch = true);
	
	/**
	 * Checks whether the target's active widget states contain any or all of the supplied tags.
	 *
	 * @param Target Shared HUD manager whose widget states are checked.
	 * @param Tags Widget state tags to look for. If empty, matching all returns true and matching any returns false.
	 * @param bExactMatch If true, only exact tags match; otherwise an active child tag also matches its parent.
	 * @param bMatchAll If true, every tag must be present; otherwise a single match is enough.
	 * @return True if the target is valid and its widget states satisfy the match; otherwise false.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Wrapper",
		meta=(MounteaValidate),
		meta=(DefaultToSelf="Target"),
		meta=(AutoCreateRefTerm="Tags"),
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Has Widget State Tags")
	static bool HasWidgetStateTags(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target,
		UPARAM(meta=(Categories="Mountea_Inventory.WidgetState,State")) const FGameplayTagContainer& Tags,
		bool bExactMatch = true, bool bMatchAll = false);

	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Wrapper",
		meta=(MounteaSetter),
		meta=(DefaultToSelf="Target"),
		DisplayName="Clear Widget State Tags")
	static void ClearWidgetStateTags(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target);

	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Wrapper",
		meta=(MounteaSetter),
		meta=(DefaultToSelf="Target"),
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Append Widget State Tags")
	static bool AppendWidgetStateTags(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target,
		UPARAM(meta=(Categories="Mountea_Inventory.WidgetState,State")) const FGameplayTagContainer& TagsToAppend);

	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Wrapper",
		meta=(MounteaValidate),
		meta=(DefaultToSelf="Target"),
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Has Any Widget States")
	static bool HasAnyWidgetStates(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target);

	/**
	 * Checks whether the local player's HUD tracks any state listed in Interactive Widget States.
	 *
	 * @param Target Shared HUD for the local player.
	 * @return True if at least one configured state is active. False if the target is invalid.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Wrapper",
		meta=(MounteaValidate),
		meta=(DefaultToSelf="Target"),
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Has Any Active Widget States")
	static bool HasAnyActiveWidgetStates(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target);

	/**
	 * Subscribes once to changes in whether the local player's HUD has any interactive widget states.
	 * Returns the current state separately so binding never triggers a change event.
	 *
	 * @param Target Shared HUD for the local player.
	 * @param Binding Event to call when the first interactive state opens or the last one closes.
	 * @param bIsActive True if any configured interactive state is present at bind time. False on failure.
	 * @return True if the binding was added or already registered.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Wrapper|Bindings",
		meta=(MounteaBinding),
		meta=(MounteaSetter),
		meta=(DefaultToSelf="Target"),
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Bind On Active Widget State Changed")
	static bool BindToOnActiveWidgetStateChanged(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target,
		const FMounteaActiveWidgetStateChangedBinding& Binding, bool& bIsActive);

	/**
	 * Stops sending changes in the shared HUD's interactive state to a single listener.
	 *
	 * @param Target Shared HUD for the local player.
	 * @param Binding Event previously registered with this HUD.
	 * @return True if the target and binding are valid and the event is no longer registered.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Wrapper|Bindings",
		meta=(MounteaBinding),
		meta=(MounteaSetter),
		meta=(DefaultToSelf="Target"),
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Unbind From Active Widget State Changed")
	static bool UnbindFromOnActiveWidgetStateChanged(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target,
		const FMounteaActiveWidgetStateChangedBinding& Binding);

	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Manager",
		meta=(MounteaSetter),
		meta=(DefaultToSelf="Target"),
		meta=(Keywords="container,viewport,start"),
		DisplayName="Initialize Wrapper Widget")
	static void InitializeWrapperWidget(UObject* Target, const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Parent);

	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Manager",
		meta=(MounteaSetter),
		meta=(DefaultToSelf="Target"),
		meta=(Keywords="container,viewport,destroy"),
		DisplayName="Remove Wrapper Widget")
	static void RemoveBaseWrapperWidget(UObject* Target);

	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Manager",
		meta=(MounteaSetter),
		meta=(DefaultToSelf="Target"),
		meta=(Keywords="new,create"),
		DisplayName="Add Modal Window")
	static bool AddModalWindow(UObject* Target, UUserWidget* ModalWindow);

	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Manager",
		meta=(MounteaSetter),
		meta=(DefaultToSelf="Target"),
		meta=(ExpandBoolAsExecs="ReturnValue"),
		meta=(Keywords="clear,reset"),
		DisplayName="Cleanup Modal Window")
	static bool CleanupModalWindow(UObject* Target);

	/**
	 * Retrieves the Header widget from the wrapper HUD interface.
	 *
	 * @param Target Object implementing the shared HUD interface that provides the wrapper Header widget.
	 * @return Header widget instance, or nullptr when the target is invalid.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Manager",
		meta=(MounteaGetter),
		DisplayName="Get Wrapper Header Widget")
	static UWidget* GetWrapperHeaderWidget(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target);

	/**
	 * Assigns the Header widget used by the shared HUD wrapper.
	 *
	 * @param Target HUD interface implementation that receives the Header widget assignment.
	 * @param WrapperHeaderWidget Widget to use as the wrapper Header, or null to clear the current Header.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Manager",
		meta=(MounteaSetter),
		DisplayName="Set Wrapper Header Widget")
	static void SetWrapperHeaderWidget(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target, UWidget* WrapperHeaderWidget);

	/**
	 * Retrieves the footer widget from the wrapper HUD interface.
	 *
	 * @param Target Object implementing the shared HUD interface that provides the wrapper footer widget.
	 * @return Footer widget instance, or nullptr when the target is invalid.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Manager",
		meta=(MounteaGetter),
		DisplayName="Get Wrapper Footer Widget")
	static UWidget* GetWrapperFooterWidget(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target);

	/**
	 * Assigns the footer widget used by the shared HUD wrapper.
	 *
	 * @param Target HUD interface implementation that receives the footer widget assignment.
	 * @param WrapperFooterWidget Widget to use as the wrapper footer, or null to clear the current footer.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Manager",
		meta=(MounteaSetter),
		DisplayName="Set Wrapper Footer Widget")
	static void SetWrapperFooterWidget(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target, UWidget* WrapperFooterWidget);

	/**
	 * Retrieves a FooterActionsSnapshot from an object implementing the footer toolbar widget interface.
	 * Each entry in "groups" contains "groupId" and "entries", an array of ItemSelected_ItemAction payloads.
	 *
	 * @param Target Object queried for footer actions.
	 * @return JSON snapshot preserving the displayed order and each configured action's context provider and captured subject, or nullptr when the target is invalid.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Footer",
		meta=(MounteaGetter),
		meta=(DefaultToSelf="Target"),
		DisplayName="Get Footer Actions")
	static UMounteaJsonObject* GetFooterActions(UObject* Target);

	/**
	 * Forwards the ItemSelected_ItemActions payload to the footer widget to replace one group.
	 * Other groups remain unchanged. An empty "actions" array clears the identified group.
	 *
	 * @param Target Object that receives the footer actions; ignored when invalid.
	 * @param Payload JSON containing "groupId", "actions" and optional "itemActionWidgetClass". Supply "actionContext" and the captured "subject" for activation.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Footer",
		meta=(MounteaSetter),
		meta=(DefaultToSelf="Target"),
		DisplayName="Set Footer Actions")
	static void SetFooterActions(UObject* Target, const UMounteaJsonObject* Payload);

	/**
	 * Forwards the ItemSelected_ItemAction payload to the footer widget to add an action.
	 *
	 * @param Target Object that receives or owns the footer action registration.
	 * @param Payload JSON containing "groupId" and "action" with optional "order" and "itemActionWidgetClass". Supply "actionContext" and the captured "subject" for activation.
	 * Omitted "order" or INDEX_NONE appends the action to the group.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Footer",
		meta=(MounteaSetter),
		meta=(DefaultToSelf="Target"),
		DisplayName="Add Footer Action")
	static void AddFooterAction(UObject* Target, const UMounteaJsonObject* Payload);

	/**
	 * Forwards the FooterActionRemove payload to the footer widget to remove an action from its group.
	 *
	 * @param Target Object expected to implement the footer toolbar widget interface.
	 * @param Payload JSON containing "groupId" and "action" identifying the entry to remove.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Footer",
		meta=(MounteaSetter),
		meta=(DefaultToSelf="Target"),
		DisplayName="Remove Footer Action")
	static void RemoveFooterAction(UObject* Target, const UMounteaJsonObject* Payload);

	/**
	 * Passes the reset request to the footer widget. Supply a group payload to clear one group or null to clear all groups.
	 *
	 * @param Target Object implementing the footer toolbar widget interface; ignored when invalid.
	 * @param Payload FooterActionsReset JSON containing "groupId", or nullptr to clear every group.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Footer",
		meta=(MounteaSetter),
		meta=(DefaultToSelf="Target"),
		DisplayName="Reset Footer Actions")
	static void ResetFooterActions(UObject* Target, const UMounteaJsonObject* Payload = nullptr);

	/**
	 * Calculates the position and rotation of each child widget so they fan out evenly along a semi-elliptical
	 * arc spanning the full parent Canvas: the arc's two ends sit exactly on ParentCanvas's own bottom-left and
	 * bottom-right corners, and it bulges up to the full Canvas height at its horizontal center. There is no
	 * separate tuning config — the curve is entirely determined by ParentCanvas's own current size. Result keys
	 * mirror CurrentChildren's keys.
	 *
	 * Positions are absolute, Canvas-local coordinates (from ParentCanvas's own top-left origin) representing
	 * where each widget's CENTER should sit on the curve. Apply Position via `Canvas Panel Slot -> Set Position`
	 * and RotationAngle via `Set Render Transform Angle` on each child — but first set that child's Canvas
	 * Panel Slot Alignment AND Render Transform Pivot to (0.5, 0.5). Without that, Set Position places the
	 * widget's top-left corner (not its center) on the curve, and rotating swings it around a different
	 * point than where it was placed, throwing both off the curve. ApplyArcWidgetLayout does this for you.
	 * Do not feed Position into a Render Transform Translation — that stacks on top of whatever position
	 * the slot already has.
	 *
	 * Children are placed at the interior boundaries of (CurrentChildren.Num() + 1) equal HORIZONTAL gaps
	 * across the Canvas width (not equal steps in angle — cos()/sin() aren't linear, so equal-angle steps
	 * would bunch children toward the apex on a wide/short canvas instead of spreading them evenly), so the
	 * margin before the first child, the margin after the last child, and the gaps between children are all
	 * equal horizontal distances, even at low counts. A single child naturally lands dead-center at the arc's
	 * apex, upright. The whole current CurrentChildren count always stretches to fill the full Canvas width;
	 * it does not reserve fixed-width slots for some larger capacity.
	 *
	 * @param ParentCanvas Canvas Panel the children are laid out in; also the source of the arc's own geometry.
	 * @param CurrentChildren Currently present children, keyed by their slot index.
	 * @param SizeOverride Optional explicit Canvas size to use instead of reading ParentCanvas's live geometry.
	 * Use this when ParentCanvas's arranged size can't be trusted (e.g. it's inside an auto-sized ancestor
	 * and its own reported size is driven by its still-unpositioned children). Leave as (0,0) to auto-read.
	 * @return Map of slot index to the resulting widget + transform, mirroring CurrentChildren's keys.
	 *
	 * @note ParentCanvas's cached geometry must be valid (call after first frame/tick) unless SizeOverride is used.
	 * @see ApplyArcWidgetLayout
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Mountea|Inventory & Equipment|UI|Layout",
		meta=(MounteaGetter),
		DisplayName="Calculate Arc Widget Layout")
	static TMap<int32, FMounteaTransformedWidgetPositionData> CalculateArcWidgetLayout(
		UCanvasPanel* ParentCanvas,
		const TMap<int32, UUserWidget*>& CurrentChildren,
		FVector2D SizeOverride = FVector2D::ZeroVector);

	/**
	 * Same layout calculation as CalculateArcWidgetLayout, but applies the result directly to each
	 * child instead of returning it: forces that child's Canvas Panel Slot Alignment and Render
	 * Transform Pivot to (0.5, 0.5) — so Position/RotationAngle consistently mean "this widget's
	 * center" — then sets its Canvas Panel Slot position and its Render Transform Angle. Each child
	 * must already be parented to ParentCanvas (its Slot must be a Canvas Panel Slot) — children
	 * without one are skipped.
	 *
	 * @param ParentCanvas Canvas Panel the children are laid out in; also the source of the arc's own geometry.
	 * @param CurrentChildren Currently present children, keyed by their slot index.
	 * @param SizeOverride Optional explicit Canvas size to use instead of reading ParentCanvas's live geometry.
	 * Use this when ParentCanvas's arranged size can't be trusted (e.g. it's inside an auto-sized ancestor
	 * and its own reported size is driven by its still-unpositioned children). Leave as (0,0) to auto-read.
	 * @param bSizeToContent When true (default), also sets each child's Canvas Panel Slot "Size To Content"
	 * (AutoSize) to true, so the slot always matches that widget's own desired size. A Canvas Panel Slot does
	 * not size itself to its content unless told to — without this, a slot left at its default/unset size can
	 * end up effectively zero-sized and invisible even though it's correctly positioned. Set false if you're
	 * managing each child's slot size yourself elsewhere.
	 * @return True if the layout was applied to at least one child, false otherwise.
	 *
	 * @note ParentCanvas's cached geometry must be valid (call after first frame/tick) unless SizeOverride is used.
	 * @see CalculateArcWidgetLayout
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Layout",
		meta=(MounteaSetter),
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Apply Arc Widget Layout")
	static bool ApplyArcWidgetLayout(
		UCanvasPanel* ParentCanvas,
		const TMap<int32, UUserWidget*>& CurrentChildren,
		FVector2D SizeOverride = FVector2D::ZeroVector,
		bool bSizeToContent = true);

	/**
	 * Computes upright positions on a single circular ring, using 45-degree spacing for small
	 * groups and equal angles around the full circle for groups of eight or more.
	 *
	 * @param ParentCanvas Canvas containing the ingredient widgets as direct children.
	 * @param CurrentChildren Widgets in ascending key order. Invalid children are skipped and duplicate widgets use their lowest key.
	 * @param Radius Positive distance from the Canvas center to each widget center, in Canvas units.
	 * @param ArcDirection Direction of the arc midpoint. A single widget lies in this direction.
	 * @return Center-anchor offsets and zero rotations by original key, or an empty map for invalid input.
	 */
	UFUNCTION(BlueprintPure, Category="Mountea|Inventory & Equipment|UI|Layout",
		meta=(MounteaGetter),
		DisplayName="Calculate Radial Widget Layout")
	static TMap<int32, FMounteaTransformedWidgetPositionData> CalculateRadialWidgetLayout(
		UCanvasPanel* ParentCanvas, const TMap<int32, UUserWidget*>& CurrentChildren,
		float Radius, EMounteaRadialArcDirection ArcDirection = EMounteaRadialArcDirection::Below);

	/**
	 * Arranges direct children around the Canvas center with centered alignment and upright rotation.
	 *
	 * @param ParentCanvas Canvas whose center anchors the ring.
	 * @param CurrentChildren Widgets keyed by layout order, filtered as in Calculate Radial Widget Layout.
	 * @param Radius Positive ring radius in Canvas units.
	 * @param ArcDirection Direction from the center toward the midpoint of the arc.
	 * @param bSizeToContent Enables auto-sizing when true. Otherwise preserves slot sizing. Manually stretched
	 * slots need arranged Canvas geometry to preserve their extent and are skipped until it is available.
	 * @return True if at least one child was positioned.
	 */
	UFUNCTION(BlueprintCallable, Category="Mountea|Inventory & Equipment|UI|Layout",
		meta=(MounteaSetter),
		meta=(ExpandBoolAsExecs="ReturnValue"),
		DisplayName="Apply Radial Widget Layout")
	static bool ApplyRadialWidgetLayout(
		UCanvasPanel* ParentCanvas, const TMap<int32, UUserWidget*>& CurrentChildren,
		float Radius, EMounteaRadialArcDirection ArcDirection = EMounteaRadialArcDirection::Below,
		bool bSizeToContent = true);

private:

	static TArray<FGameplayTag> ResolveScreenSlots(UWidgetSwitcher* Switcher);

	static void VisitWidgetComponents(UWidget* RootWidget, TSubclassOf<UUIComponent> ComponentClass, TSubclassOf<UWidget> WidgetClassFilter,
		TFunctionRef<bool(UWidget*, UUIComponent*)> ShouldStop);

	static APlayerController* FindPlayerController(AActor* Actor, int SearchDepth);

	static TMap<int32, FMounteaTransformedWidgetPositionData> CalculateArcWidgetLayoutInternal(
		const FVector2D& CanvasSize,
		const TMap<int32, UUserWidget*>& CurrentChildren);
};
