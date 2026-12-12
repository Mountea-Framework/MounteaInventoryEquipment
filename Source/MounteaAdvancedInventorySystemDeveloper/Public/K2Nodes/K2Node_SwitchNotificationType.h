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
#include "K2Node_Switch.h"
#include "K2Node_SwitchNotificationType.generated.h"

/** Routes execution by a notification key from Global UI Config or an enabled custom case. */
UCLASS()
class MOUNTEAADVANCEDINVENTORYSYSTEMDEVELOPER_API UK2Node_SwitchNotificationType : public UK2Node_Switch
{
	GENERATED_UCLASS_BODY()

public:

	/**
	 * List of available Notification Types.
	 * All from Global UI Config are added automatically. You can add more manually.
	 * Enable entries to expose their execution pins. Enabled cases remain available if their config key is removed.
	 */
	UPROPERTY(EditAnywhere, Category="PinOptions",
		meta=(DisplayName="Notification Types"),
		meta=(ForceInlineRow),
		meta=(NoResetToDefault))
	TMap<FName, bool> PinNames;

	UPROPERTY(EditAnywhere, Category="PinOptions")
	uint32 bIsCaseSensitive : 1;

	UPROPERTY()
	TSet<FName> ConfigBackedPinNames;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent) override;
	virtual FText GetToolTipHeading() const override;
	virtual FText GetTooltipText() const override;
	virtual FText GetNodeTitle(ENodeTitleType::Type TitleType) const override;
	virtual bool ShouldShowNodeProperties() const override;
	virtual void GetMenuActions(FBlueprintActionDatabaseRegistrar& ActionRegistrar) const override;
	virtual FLinearColor GetNodeTitleColor() const override;
	virtual FName GetCornerIcon() const override;
	virtual TSharedPtr<SGraphNode> CreateVisualWidget() override;
	virtual FSlateIcon GetIconAndTint(FLinearColor& OutColor) const override;
	virtual bool SupportsAddPinButton() const override;
	virtual bool CanEverRemoveExecutionPin() const override;
#endif

	bool ShouldUseNotificationTypeSelector(UEdGraphPin* Pin) const;

	virtual void AddPinToSwitchNode() override;
	virtual FName GetUniquePinName() override;
	virtual FEdGraphPinType GetPinType() const override;
	virtual FName GetPinNameGivenIndex(int32 Index) const override;

protected:
	virtual void CreateSelectionPin() override;
	virtual void CreateCasePins() override;
	virtual void RemovePin(UEdGraphPin* TargetPin) override;

	void SetupCaseSensitivityFunction();
	void RefreshPinNamesFromSettings();
	static void GetNotificationTypesFromSettings(TArray<FName>& OutNotificationTypes);
	static bool IsPredefinedPin(const FName& PinName);
	static bool IsUsableCaseName(const FName& PinName);
};
