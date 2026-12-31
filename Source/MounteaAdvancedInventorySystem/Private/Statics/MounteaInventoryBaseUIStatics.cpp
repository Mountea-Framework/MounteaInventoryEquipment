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


#include "Statics/MounteaInventoryBaseUIStatics.h"

#include "Definitions/MounteaInventoryJsonKeys.h"
#include "Statics/MounteaAdvancedInventoryJsonStatics.h"
#include "Helpers/MounteaJsonObject.h"
#include "Statics/MounteaInventoryUIStatics.h"

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "Components/Image.h"
#include "Components/NamedSlotInterface.h"
#include "Components/NamedSlot.h"
#include "Components/WidgetSwitcher.h"
#include "Logs/MounteaAdvancedInventoryLog.h"
#include "Components/PanelWidget.h"
#include "Components/ProgressBar.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Settings/MounteaAdvancedInventoryThemeConfig.h"
#include "Widgets/MounteaInventoryWidgetThemeExtension.h"
#include "Widgets/MounteaInventoryWidgetTagsComponent.h"
#include "Interfaces/Widgets/Modal/MounteaAdvancedInventoryModalWidgetInterface.h"
#include "Extensions/UIComponentUserWidgetExtension.h"

#include "Components/ActorComponent.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Widget.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/UserInterface/MounteaAdvancedInventorySharedHUDInterface.h"
#include "Interfaces/Widgets/MounteaInventorySystemWrapperWidgetInterface.h"
#include "Interfaces/Widgets/Toolbar/MounteaAdvancedInventoryFooterToolbarWidgetInterface.h"
#include "Settings/MounteaAdvancedInventoryGlobalUIConfig.h"
#include "Settings/MounteaAdvancedInventorySettings.h"
#include "Subsystems/MounteaAdvancedInventorySharedHUDSubsystem.h"


void UMounteaInventoryBaseUIStatics::VisitWidgetComponents(UWidget* RootWidget, TSubclassOf<UUIComponent> ComponentClass, TSubclassOf<UWidget> WidgetClassFilter,
	TFunctionRef<bool(UWidget*, UUIComponent*)> ShouldStop)
{
	if (!IsValid(RootWidget) || !ComponentClass)
		return;

	TArray<UWidget*> pending = {RootWidget};
	TSet<UWidget*> visited;

	while (!pending.IsEmpty())
	{
		UWidget* widget = pending.Pop(EAllowShrinking::No);

		if (!IsValid(widget) || visited.Contains(widget))
			continue;

		visited.Add(widget);
		const UUserWidget* owner = widget->GetTypedOuter<UUserWidget>();

		if (owner && (!WidgetClassFilter || widget->IsA(WidgetClassFilter)))
		{
			if (const auto* extension = owner->GetExtension<UUIComponentUserWidgetExtension>())
			{
				for (UUIComponent* component : extension->GetComponentsFor(widget))
				{
					if (IsValid(component) && component->IsA(ComponentClass) && ShouldStop(widget, component))
						return;
				}
			}
		}

		if (auto* slotHost = Cast<INamedSlotInterface>(widget))
		{
			TArray<FName> slotNames;
			slotHost->GetSlotNames(slotNames);

			for (int32 index = slotNames.Num() - 1; index >= 0; --index)
			{
				pending.Add(slotHost->GetContentForSlot(slotNames[index]));
			}
		}

		if (const auto* panel = Cast<UPanelWidget>(widget))
		{
			for (int32 index = panel->GetChildrenCount() - 1; index >= 0; --index)
			{
				pending.Add(panel->GetChildAt(index));
			}
		}

		if (const auto* userWidget = Cast<UUserWidget>(widget))
			pending.Add(userWidget->GetRootWidget());
	}
}

UWidget* UMounteaInventoryBaseUIStatics::GetUIComponentOwnerWidget(UUIComponent* Component)
{
	return IsValid(Component) ? Component->GetOwner().Get() : nullptr;
}

TArray<UUIComponent*> UMounteaInventoryBaseUIStatics::GetAllWidgetComponentsByClass(UWidget* RootWidget, const TSubclassOf<UUIComponent> ComponentClass, bool& bResult, const TSubclassOf<UWidget> WidgetClassFilter)
{
	TArray<UUIComponent*> components;
	VisitWidgetComponents(RootWidget, ComponentClass, WidgetClassFilter, [&components](UWidget*, UUIComponent* Component)
	{
		components.Add(Component);
		return false;
	});

	bResult = components.Num() > 0;
	return components;
}

TArray<UWidget*> UMounteaInventoryBaseUIStatics::GetAllWidgetsWithComponent(UWidget* RootWidget, const TSubclassOf<UUIComponent> ComponentClass, const TSubclassOf<UWidget> WidgetClassFilter)
{
	TArray<UWidget*> widgets;
	VisitWidgetComponents(RootWidget, ComponentClass, WidgetClassFilter, [&widgets](UWidget* Widget, UUIComponent*)
	{
		if (widgets.IsEmpty() || widgets.Last() != Widget)
			widgets.Add(Widget);

		return false;
	});

	return widgets;
}

UWidget* UMounteaInventoryBaseUIStatics::FindFirstWidgetWithTag(UWidget* RootWidget, FGameplayTag Tag, UMounteaInventoryWidgetTagsComponent*& MatchingComponent, bool& bResult, const TSubclassOf<UWidget> WidgetClassFilter)
{
	bResult = false;
	MatchingComponent = nullptr;

	if (!Tag.IsValid())
		return nullptr;

	VisitWidgetComponents(RootWidget, UMounteaInventoryWidgetTagsComponent::StaticClass(), WidgetClassFilter, [&MatchingComponent, Tag](UWidget*, UUIComponent* Component)
	{
		auto* tagsComponent = CastChecked<UMounteaInventoryWidgetTagsComponent>(Component);

		if (!tagsComponent->GameplayTags.HasTagExact(Tag))
			return false;

		MatchingComponent = tagsComponent;
		return true;
	});

	const auto returnValue = GetUIComponentOwnerWidget(MatchingComponent);
	bResult = IsValid(returnValue);
	return returnValue;
}

namespace MounteaWidgetTheme
{
	using FClassRules = TMap<TWeakObjectPtr<UClass>, TMap<FName, FMounteaWidgetThemeStyleAssignment>>;
	static TMap<TWeakObjectPtr<const UMounteaAdvancedInventoryGlobalUIConfig>, FClassRules> PrefixCache;

	bool ResolveTextForeground(const UMounteaAdvancedInventoryThemeConfig* Theme, const FMounteaThemeTextStyle* Type,
		const FName OverridePaint, FLinearColor& OutColour)
	{
		if (!OverridePaint.IsNone())
			return Theme->ResolvePaint(OverridePaint, OutColour);

		if (!Type)
			return false;

		if (!Type->Foreground.IsNone())
			return Theme->ResolvePaint(Type->Foreground, OutColour);

		if (Theme->DefaultInk.IsNone())
			return false;

		const FLinearColor* ink = Theme->Palette.Find(Theme->DefaultInk);

		if (!ink)
			return false;

		OutColour = FLinearColor(ink->R, ink->G, ink->B, 1.f);
		return true;
	}

	bool Supports(const UClass* WidgetClass, const EMounteaWidgetThemeStyleType StyleType)
	{
		switch (StyleType)
		{
			case EMounteaWidgetThemeStyleType::Text:
				return WidgetClass->IsChildOf(UTextBlock::StaticClass());
			case EMounteaWidgetThemeStyleType::Brush:
				return WidgetClass->IsChildOf(UBorder::StaticClass()) || WidgetClass->IsChildOf(UImage::StaticClass());
			case EMounteaWidgetThemeStyleType::ImageTint:
				return WidgetClass->IsChildOf(UImage::StaticClass());
			case EMounteaWidgetThemeStyleType::Control:
				return WidgetClass->IsChildOf(UButton::StaticClass()) || WidgetClass->IsChildOf(USlider::StaticClass()) ||
					WidgetClass->IsChildOf(UProgressBar::StaticClass()) || WidgetClass->IsChildOf(UEditableTextBox::StaticClass());
			case EMounteaWidgetThemeStyleType::GroupOpacity:
				return WidgetClass->IsChildOf(UWidget::StaticClass());
			default:
				return false;
		}
	}

	const FClassRules& GetRules(const UMounteaAdvancedInventoryGlobalUIConfig* Config)
	{
		if (const FClassRules* cached = PrefixCache.Find(Config))
			return *cached;

		for (auto iterator = PrefixCache.CreateIterator(); iterator; ++iterator)
		{
			if (!iterator.Key().IsValid())
				iterator.RemoveCurrent();
		}

		FClassRules& index = PrefixCache.Add(Config);

		for (const FMounteaWidgetPrefixGroup& group : Config->WidgetPrefixGroups)
		{
			if (!group.WidgetClass)
				continue;

			auto& classRules = index.FindOrAdd(group.WidgetClass.Get());

			for (const FMounteaWidgetPrefixRule& rule : group.Rules)
			{
				if (!Supports(group.WidgetClass.Get(), rule.Style.StyleType))
					continue;

				for (const FName alias : rule.Prefixes)
				{
					const FString prefix = alias.ToString();
					int32 underscore;

					if (!prefix.FindChar(TEXT('_'), underscore) || underscore != prefix.Len() - 1)
						continue;

					if (!classRules.Contains(alias))
						classRules.Add(alias, rule.Style);
				}
			}
		}

		return index;
	}

	void PatchButtonState(const UMounteaAdvancedInventoryThemeConfig* Theme, const FMounteaThemeControlStyle& Control,
		const EMounteaThemeControlState State, FSlateBrush& Brush, FSlateColor& Foreground)
	{
		const FMounteaThemeControlStateStyle* normal = Control.States.Find(EMounteaThemeControlState::Normal);
		const FMounteaThemeControlStateStyle* state = Control.States.Find(State);

		if (normal)
		{
			Theme->PatchBrush(normal->Background, Brush);
			FLinearColor colour;

			if (Theme->ResolvePaint(normal->Foreground, colour))
				Foreground = FSlateColor(colour);
		}

		if (state && state != normal)
		{
			Theme->PatchBrush(state->Background, Brush);
			FLinearColor colour;

			if (Theme->ResolvePaint(state->Foreground, colour))
				Foreground = FSlateColor(colour);
		}
	}

	void Apply(UWidget* Widget, const UMounteaAdvancedInventoryThemeConfig* Theme, const FMounteaWidgetThemeStyleAssignment& Assignment)
	{
		FLinearColor colour;

		if (Assignment.StyleType == EMounteaWidgetThemeStyleType::GroupOpacity)
		{
			if (const float* opacity = Theme->GroupOpacity.Find(Assignment.GroupOpacityRole))
				Widget->SetRenderOpacity(FMath::Clamp(*opacity, 0.f, 1.f));
		}
		else if (Assignment.StyleType == EMounteaWidgetThemeStyleType::Text)
		{
			UTextBlock* text = Cast<UTextBlock>(Widget);
			const FMounteaThemeTextStyle* type = Theme->Typography.Find(Assignment.TypeRole);

			if (!text || !type)
				return;

			text->SetFont(type->Font);

			if (ResolveTextForeground(Theme, type, Assignment.ForegroundPaint, colour))
				text->SetColorAndOpacity(FSlateColor(colour));

			if (Theme->ResolvePaint(type->ShadowColour, colour))
			{
				text->SetShadowColorAndOpacity(colour);
				text->SetShadowOffset(type->ShadowOffset);
			}
		}
		else if (Assignment.StyleType == EMounteaWidgetThemeStyleType::ImageTint)
		{
			UImage* image = Cast<UImage>(Widget);

			if (image && Theme->ResolvePaint(Assignment.TintPaint, colour))
				image->SetColorAndOpacity(colour);
		}
		else if (Assignment.StyleType == EMounteaWidgetThemeStyleType::Brush)
		{
			if (UBorder* border = Cast<UBorder>(Widget))
			{
				FSlateBrush brush = border->Background;
				Theme->PatchBrush(Assignment.BrushRole, brush);
				border->SetBrush(brush);

				if (Theme->ResolvePaint(Assignment.TintPaint, colour))
					border->SetBrushColor(colour);
			}
			else if (UImage* image = Cast<UImage>(Widget))
			{
				FSlateBrush brush = image->GetBrush();
				Theme->PatchBrush(Assignment.BrushRole, brush);
				image->SetBrush(brush);

				if (Theme->ResolvePaint(Assignment.TintPaint, colour))
					image->SetColorAndOpacity(colour);
			}
		}
		else if (Assignment.StyleType == EMounteaWidgetThemeStyleType::Control)
		{
			const FMounteaThemeControlStyle* control = Theme->Controls.Find(Assignment.ControlRole);

			if (!control)
				return;

			if (UButton* button = Cast<UButton>(Widget))
			{
				FButtonStyle style = button->GetStyle();
				PatchButtonState(Theme, *control, EMounteaThemeControlState::Normal, style.Normal, style.NormalForeground);
				PatchButtonState(Theme, *control, EMounteaThemeControlState::Hovered, style.Hovered, style.HoveredForeground);
				PatchButtonState(Theme, *control, EMounteaThemeControlState::Pressed, style.Pressed, style.PressedForeground);
				PatchButtonState(Theme, *control, EMounteaThemeControlState::Disabled, style.Disabled, style.DisabledForeground);
				button->SetStyle(style);
			}
			else if (USlider* slider = Cast<USlider>(Widget))
			{
				FSliderStyle style = slider->GetWidgetStyle();
				Theme->PatchBrush(control->Slider.NormalBar, style.NormalBarImage);
				Theme->PatchBrush(control->Slider.HoveredBar, style.HoveredBarImage);
				Theme->PatchBrush(control->Slider.DisabledBar, style.DisabledBarImage);
				Theme->PatchBrush(control->Slider.NormalThumb, style.NormalThumbImage);
				Theme->PatchBrush(control->Slider.HoveredThumb, style.HoveredThumbImage);
				Theme->PatchBrush(control->Slider.DisabledThumb, style.DisabledThumbImage);
				slider->SetWidgetStyle(style);
			}
			else if (UProgressBar* progress = Cast<UProgressBar>(Widget))
			{
				FProgressBarStyle style = progress->GetWidgetStyle();
				Theme->PatchBrush(control->Progress.Background, style.BackgroundImage);
				Theme->PatchBrush(control->Progress.Fill, style.FillImage);
				Theme->PatchBrush(control->Progress.Marquee, style.MarqueeImage);
				progress->SetWidgetStyle(style);

				if (Theme->ResolvePaint(Assignment.TintPaint, colour))
					progress->SetFillColorAndOpacity(colour);
			}
			else if (UEditableTextBox* input = Cast<UEditableTextBox>(Widget))
			{
				FEditableTextBoxStyle style = input->WidgetStyle;
				const auto& parts = control->EditableText;
				const FMounteaThemeTextStyle* type = Theme->Typography.Find(parts.TypeRole);

				if (type)
					style.SetFont(type->Font);

				if (ResolveTextForeground(Theme, type, parts.ForegroundPaint, colour))
					style.ForegroundColor = FSlateColor(colour);

				Theme->PatchBrush(parts.Background, style.BackgroundImageNormal);
				Theme->PatchBrush(parts.HoveredBackground, style.BackgroundImageHovered);
				Theme->PatchBrush(parts.FocusedBackground, style.BackgroundImageFocused);
				Theme->PatchBrush(parts.ReadOnlyBackground, style.BackgroundImageReadOnly);
				input->WidgetStyle = style;
				input->SynchronizeProperties();
			}
		}
	}
}

void UMounteaInventoryBaseUIStatics::InvalidateWidgetThemePrefixCache(const UMounteaAdvancedInventoryGlobalUIConfig* Config)
{
	MounteaWidgetTheme::PrefixCache.Remove(Config);
}

UMounteaAdvancedInventoryThemeConfig* UMounteaInventoryBaseUIStatics::GetWidgetTheme(UUserWidget* OwnerWidget)
{
	UObject* current = OwnerWidget;

	while (current)
	{
		if (const UUserWidget* widget = Cast<UUserWidget>(current))
		{
			if (const auto* context = widget->GetExtension<UMounteaInventoryWidgetThemeExtension>())
				return context->Theme;
		}

		if (const UWidget* widget = Cast<UWidget>(current))
		{
			if (UPanelWidget* parent = widget->GetParent())
			{
				current = parent;
				continue;
			}
		}

		current = current->GetOuter();
	}

	return nullptr;
}

FGameplayTagContainer UMounteaInventoryBaseUIStatics::GetWidgetComponentTags(UWidget* Target)
{
	FGameplayTagContainer tags;
	const UUserWidget* owner = IsValid(Target) ? Target->GetTypedOuter<UUserWidget>() : nullptr;
	const auto* extension = owner ? owner->GetExtension<UUIComponentUserWidgetExtension>() : nullptr;

	if (!extension)
		return tags;

	for (UUIComponent* component : extension->GetComponentsFor(Target))
	{
		const auto* tagComponent = Cast<UMounteaInventoryWidgetTagsComponent>(component);

		if (IsValid(tagComponent))
			tags.AppendTags(tagComponent->GameplayTags);
	}

	return tags;
}

TArray<FGameplayTag> UMounteaInventoryBaseUIStatics::ResolveScreenSlots(UWidgetSwitcher* Switcher)
{
	TArray<FGameplayTag> states;

	if (!IsValid(Switcher))
		return states;

	const auto screens = GetScreenWidgetStates();
	states.SetNum(Switcher->GetNumWidgets());
	TMap<FGameplayTag, int32> firstIndices;

	for (int32 index = 0; index < states.Num(); ++index)
	{
		auto* slot = Cast<UNamedSlot>(Switcher->GetWidgetAtIndex(index));

		if (!IsValid(slot))
			continue;

		const auto matches = GetWidgetComponentTags(slot).FilterExact(screens);

		if (matches.Num() > 1)
		{
			LOG_WARNING(TEXT("[MAI-UIM-042] [ResolveScreenSlots] Screen slot '%s' has multiple screen states."), *slot->GetName())
			continue;
		}

		if (matches.IsEmpty())
			continue;

		const auto state = matches.First();

		if (const int32* previous = firstIndices.Find(state))
		{
			states[*previous] = FGameplayTag();
			LOG_WARNING(TEXT("[MAI-UIM-043] [ResolveScreenSlots] Multiple slots in '%s' declare screen '%s'."), *Switcher->GetName(), *state.ToString())
			continue;
		}

		firstIndices.Add(state, index);
		states[index] = state;
	}

	return states;
}

UNamedSlot* UMounteaInventoryBaseUIStatics::FindScreenSlot(UWidgetSwitcher* Switcher, FGameplayTag ScreenState)
{
	if (!ScreenState.IsValid())
		return nullptr;

	const int32 index = ResolveScreenSlots(Switcher).IndexOfByKey(ScreenState);
	return index == INDEX_NONE ? nullptr : Cast<UNamedSlot>(Switcher->GetWidgetAtIndex(index));
}

FGameplayTag UMounteaInventoryBaseUIStatics::GetAdjacentScreenState(UWidgetSwitcher* Switcher, int32 Step)
{
	if (!IsValid(Switcher) || Step == 0)
		return FGameplayTag();

	const auto states = ResolveScreenSlots(Switcher);
	const int32 active = Switcher->GetActiveWidgetIndex();

	if (!states.IsValidIndex(active) || !states[active].IsValid())
		return FGameplayTag();

	const auto standalone = GetStandaloneWidgetStates();

	if (standalone.HasTagExact(states[active]))
		return FGameplayTag();

	const int32 direction = Step > 0 ? 1 : -1;

	for (int32 offset = 1; offset < states.Num(); ++offset)
	{
		const int32 index = (active + direction * offset + states.Num()) % states.Num();

		if (states[index].IsValid() && !standalone.HasTagExact(states[index]))
			return states[index];
	}

	return FGameplayTag();
}

UMounteaJsonObject* UMounteaInventoryBaseUIStatics::CreateScreenPresentation(UObject* Target, bool bStandalone)
{
	auto* payload = UMounteaAdvancedInventoryJsonStatics::CreateJsonObjectFromDefinitionKey(Target, FMounteaScreenPresentationJson::Definition);
	UMounteaJsonObject* result = nullptr;

	if (!IsValid(payload) || !payload->SetBoolField(FMounteaScreenPresentationJson::Standalone, bStandalone, result))
		return nullptr;

	return result;
}

bool UMounteaInventoryBaseUIStatics::IsStandalonePresentation(UObject* Payload)
{
	const auto* presentation = Cast<UMounteaJsonObject>(Payload);
	bool standalone = false;
	return IsValid(presentation) && presentation->GetBoolField(FMounteaScreenPresentationJson::Standalone, standalone) && standalone;
}

FGameplayTagContainer UMounteaInventoryBaseUIStatics::GetInteractiveWidgetStates()
{
	const auto* config = GetGlobalUIConfig();
	return IsValid(config) ? config->InteractiveWidgetStates : FGameplayTagContainer();
}

FGameplayTagContainer UMounteaInventoryBaseUIStatics::GetScreenWidgetStates()
{
	const auto* config = GetGlobalUIConfig();
	return IsValid(config) ? config->ScreenWidgetStates : FGameplayTagContainer();
}

FGameplayTagContainer UMounteaInventoryBaseUIStatics::GetStandaloneWidgetStates()
{
	const auto* config = GetGlobalUIConfig();
	return IsValid(config) ? config->StandaloneWidgetStates : FGameplayTagContainer();
}

bool UMounteaInventoryBaseUIStatics::DoWidgetStatesRequireUIInput(const FGameplayTagContainer& States)
{
	const auto* config = GetGlobalUIConfig();
	return IsValid(config) && States.HasAnyExact(config->InteractiveWidgetStates);
}

bool UMounteaInventoryBaseUIStatics::HasOpenScreen(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target)
{
	return HasWidgetStateTags(Target, GetScreenWidgetStates(), true, false);
}

bool UMounteaInventoryBaseUIStatics::IsStandaloneOnlyScreen(FGameplayTag ScreenState)
{
	const auto* config = GetGlobalUIConfig();
	return IsValid(config) && config->ScreenWidgetStates.HasTagExact(ScreenState) && config->StandaloneWidgetStates.HasTagExact(ScreenState);
}

bool UMounteaInventoryBaseUIStatics::ApplyWidgetThemeByPrefix(UUserWidget* OwnerWidget, UMounteaAdvancedInventoryThemeConfig* Theme)
{
	if (!IsValid(OwnerWidget) || !IsValid(Theme))
		return false;

	auto* context = OwnerWidget->GetExtension<UMounteaInventoryWidgetThemeExtension>();

	if (context && context->Initialized && context->Theme == Theme && !OwnerWidget->IsDesignTime())
		return true;

	if (!context)
		context = OwnerWidget->AddExtension<UMounteaInventoryWidgetThemeExtension>();

	context->Theme = Theme;
	context->Initialized = false;
	const UMounteaAdvancedInventoryGlobalUIConfig* config = GetGlobalUIConfig();

	if (!config || !OwnerWidget->WidgetTree || !OwnerWidget->WidgetTree->RootWidget)
		return false;
	const auto& index = MounteaWidgetTheme::GetRules(config);
	TArray<UUserWidget*> children;
	OwnerWidget->WidgetTree->ForEachWidget([&](UWidget* widget)
	{
		if (UUserWidget* child = Cast<UUserWidget>(widget))
			children.Add(child);

		const FString name = widget->GetName();
		int32 underscore;

		if (!name.FindChar(TEXT('_'), underscore) || underscore == name.Len() - 1)
			return;

		const FName prefix(*name.Left(underscore + 1));

		for (UClass* widgetClass = widget->GetClass(); widgetClass; widgetClass = widgetClass->GetSuperClass())
		{
			const auto* rules = index.Find(widgetClass);

			if (!rules)
				continue;

			if (const auto* assignment = rules->Find(prefix))
			{
				MounteaWidgetTheme::Apply(widget, Theme, *assignment);
				break;
			}
		}
	});
	context->Initialized = true;

	for (UUserWidget* child : children)
	{
		ApplyWidgetThemeByPrefix(child, Theme);
	}

	return true;
}

APlayerController* UMounteaInventoryBaseUIStatics::FindPlayerController(AActor* Actor, int SearchDepth)
{
	SearchDepth++;
	if (SearchDepth >= 8)
		return nullptr;

	if (!Actor)
		return nullptr;

	if (APlayerController* playerController = Cast<APlayerController>(Actor))
		return playerController;

	if (APawn* actorPawn = Cast<APawn>(Actor))
		return Cast<APlayerController>(actorPawn->GetController());

	if (AActor* ownerActor = Actor->GetOwner())
		return FindPlayerController(ownerActor, SearchDepth);

	return nullptr;
}

bool UMounteaInventoryBaseUIStatics::IsValidBaseUIHandler(const UObject* Target)
{
	return IsValid(Target) && Target->Implements<UMounteaInventorySystemWrapperWidgetInterface>();
}

UMounteaAdvancedInventorySharedHUDSubsystem* UMounteaInventoryBaseUIStatics::GetSharedHUDSubsystem(UObject* Context)
{
	if (!IsValid(Context))
		return nullptr;

	APlayerController* playerController = Cast<APlayerController>(Context);
	if (!IsValid(playerController))
	{
		if (AActor* actor = Cast<AActor>(Context))
			playerController = FindPlayerController(actor, 3);
		else if (const UActorComponent* actorComp = Cast<UActorComponent>(Context))
		{
			if (AActor* ownerActor = actorComp->GetOwner())
				playerController = FindPlayerController(ownerActor, 3);
		}
		else if (const UUserWidget* userWidget = Cast<UUserWidget>(Context))
			playerController = FindPlayerController(userWidget->GetOwningPlayer(), 2);
	}

	if (!IsValid(playerController))
		return nullptr;

	const ULocalPlayer* localPlayer = playerController->GetLocalPlayer();
	return IsValid(localPlayer) ? localPlayer->GetSubsystem<UMounteaAdvancedInventorySharedHUDSubsystem>() : nullptr;
}

UMounteaAdvancedInventoryGlobalUIConfig* UMounteaInventoryBaseUIStatics::GetGlobalUIConfig()
{
	const UMounteaAdvancedInventorySettings* settings = GetDefault<UMounteaAdvancedInventorySettings>();
	return IsValid(settings) ? settings->GlobalUIConfig.LoadSynchronous() : nullptr;
}

bool UMounteaInventoryBaseUIStatics::CreateWrapperWidget(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target)
{
	return Target.GetObject() ? Target->Execute_CreateWrapperWidget(Target.GetObject()) : false;
}

UUserWidget* UMounteaInventoryBaseUIStatics::GetWrapperWidget(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target)
{
	return Target.GetObject() ? Target->Execute_GetWrapperWidget(Target.GetObject()) : nullptr;
}

void UMounteaInventoryBaseUIStatics::RemoveWrapperWidget(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target)
{
	if (Target.GetObject())
		Target->Execute_RemoveWrapperWidget(Target.GetObject());
}

void UMounteaInventoryBaseUIStatics::ExecuteWidgetCommandFromManager(
	const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target,
	const FString& Command,
	UObject* OptionalPayload)
{
	if (Target.GetObject())
		return IMounteaAdvancedInventorySharedHUDInterface::Execute_ExecuteWidgetCommand(Target.GetObject(), Command, OptionalPayload);
}

UWidget* UMounteaInventoryBaseUIStatics::GetNotificationContainer(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target)
{
	return Target.GetObject() ? Target->Execute_GetNotificationContainer(Target.GetObject()) : nullptr;
}

void UMounteaInventoryBaseUIStatics::SetNotificationContainer(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target,
	UWidget* NewNotificationContainer)
{
	if (Target.GetObject())
		Target->Execute_SetNotificationContainer(Target.GetObject(), NewNotificationContainer);
}

void UMounteaInventoryBaseUIStatics::CreateInventoryNotification(
	const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target,
	const FInventoryNotificationData& NotificationData)
{
	if (Target.GetObject())
		Target->Execute_CreateInventoryNotification(Target.GetObject(), NotificationData);
}

void UMounteaInventoryBaseUIStatics::RemoveInventoryNotifications(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target)
{
	if (Target.GetObject())
		Target->Execute_RemoveInventoryNotifications(Target.GetObject());
}

FGameplayTagContainer UMounteaInventoryBaseUIStatics::GetManagerWidgetStates(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target)
{
	return Target.GetObject() ?
		IMounteaAdvancedInventorySharedHUDInterface::Execute_GetWidgetStates(Target.GetObject()) : FGameplayTagContainer();
}

void UMounteaInventoryBaseUIStatics::SetManagerWidgetStates(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target,
	const FGameplayTagContainer& NewStates)
{
	if (Target.GetObject())
		return IMounteaAdvancedInventorySharedHUDInterface::Execute_SetWidgetStates(Target.GetObject(), NewStates);
}

bool UMounteaInventoryBaseUIStatics::AddWidgetStateTag(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target,
	const FGameplayTag& Tag)
{
	return Target.GetObject() ?
		IMounteaAdvancedInventorySharedHUDInterface::Execute_AddWidgetStateTag(Target.GetObject(), Tag) : false;
}

bool UMounteaInventoryBaseUIStatics::RemoveWidgetStateTag(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target,
	const FGameplayTag& Tag)
{
	return Target.GetObject() ?
		IMounteaAdvancedInventorySharedHUDInterface::Execute_RemoveWidgetStateTag(Target.GetObject(), Tag) : false;
}

bool UMounteaInventoryBaseUIStatics::HasWidgetStateTag(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target,
	const FGameplayTag& Tag, const bool bExactMatch)
{
	return Target.GetObject() ?
		IMounteaAdvancedInventorySharedHUDInterface::Execute_HasWidgetStateTag(Target.GetObject(), Tag, bExactMatch) : false;
}

bool UMounteaInventoryBaseUIStatics::HasWidgetStateTags(
	const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target, const FGameplayTagContainer& Tags,
	bool bExactMatch, bool bMatchAll)
{
	if (!Target.GetObject())
		return false;

	const FGameplayTagContainer managerTags = GetManagerWidgetStates(Target);

	if (bMatchAll)
		return bExactMatch ? managerTags.HasAllExact(Tags) : managerTags.HasAll(Tags);

	return bExactMatch ? managerTags.HasAnyExact(Tags) : managerTags.HasAny(Tags);
}

void UMounteaInventoryBaseUIStatics::ClearWidgetStateTags(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target)
{
	if (Target.GetObject())
		return IMounteaAdvancedInventorySharedHUDInterface::Execute_ClearWidgetStateTags(Target.GetObject());
}

bool UMounteaInventoryBaseUIStatics::AppendWidgetStateTags(
	const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target,
	const FGameplayTagContainer& TagsToAppend)
{
	return Target.GetObject() ?
		IMounteaAdvancedInventorySharedHUDInterface::Execute_AppendWidgetStateTags(Target.GetObject(), TagsToAppend) : false;
}

bool UMounteaInventoryBaseUIStatics::HasAnyWidgetStates(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target)
{
	return Target.GetObject() ? !GetManagerWidgetStates(Target).IsEmpty() : false;
}

bool UMounteaInventoryBaseUIStatics::HasAnyActiveWidgetStates(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target)
{
	if (!IsValid(Target.GetObject()) || !Target.GetInterface())
		return false;

	return Target->HasActiveWidgetState();
}

bool UMounteaInventoryBaseUIStatics::BindToOnActiveWidgetStateChanged(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target, const FMounteaActiveWidgetStateChangedBinding& Binding, bool& bIsActive)
{
	bIsActive = false;

	if (!IsValid(Target.GetObject()) || !Target.GetInterface() || !Binding.IsBound())
		return false;

	Target->GetOnActiveWidgetStateChangedHandle().AddUnique(Binding);
	bIsActive = Target->HasActiveWidgetState();
	return true;
}

bool UMounteaInventoryBaseUIStatics::UnbindFromOnActiveWidgetStateChanged(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target,
	const FMounteaActiveWidgetStateChangedBinding& Binding)
{
	if (!IsValid(Target.GetObject()) || !Target.GetInterface() || !Binding.IsBound())
		return false;

	Target->GetOnActiveWidgetStateChangedHandle().Remove(Binding);
	return true;
}

void UMounteaInventoryBaseUIStatics::InitializeWrapperWidget(UObject* Target, const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Parent)
{
	if (IsValidBaseUIHandler(Target))
		IMounteaInventorySystemWrapperWidgetInterface::Execute_InitializeWrapperWidget(Target, Parent);
}

void UMounteaInventoryBaseUIStatics::RemoveBaseWrapperWidget(UObject* Target)
{
	if (IsValidBaseUIHandler(Target))
		IMounteaInventorySystemWrapperWidgetInterface::Execute_RemoveWrapperWidget(Target);
}

bool UMounteaInventoryBaseUIStatics::AddModalWindow(UObject* Target, UUserWidget* ModalWindow)
{
	if (!IsValidBaseUIHandler(Target) || !IsValid(ModalWindow))
		return false;

	const bool added = IMounteaInventorySystemWrapperWidgetInterface::Execute_AddModalWindow(Target, ModalWindow);

	if (added && ModalWindow->Implements<UMounteaAdvancedInventoryModalWidgetInterface>())
		IMounteaAdvancedInventoryModalWidgetInterface::Execute_SetModalOwner(ModalWindow, Target);

	return added;
}

bool UMounteaInventoryBaseUIStatics::CleanupModalWindow(UObject* Target)
{
	return IsValidBaseUIHandler(Target) ? IMounteaInventorySystemWrapperWidgetInterface::Execute_CleanupModalWindow(Target) : false;
}

UWidget* UMounteaInventoryBaseUIStatics::GetWrapperHeaderWidget(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target)
{
	return Target.GetObject() ? IMounteaAdvancedInventorySharedHUDInterface::Execute_GetWrapperHeaderWidget(Target.GetObject()) : nullptr;
}

void UMounteaInventoryBaseUIStatics::SetWrapperHeaderWidget(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target, UWidget* WrapperHeaderWidget)
{
	if (Target.GetObject())
		IMounteaAdvancedInventorySharedHUDInterface::Execute_SetWrapperHeaderWidget(Target.GetObject(), WrapperHeaderWidget);
}

UWidget* UMounteaInventoryBaseUIStatics::GetWrapperFooterWidget(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target)
{
	return Target.GetObject() ? IMounteaAdvancedInventorySharedHUDInterface::Execute_GetWrapperFooterWidget(Target.GetObject()) : nullptr;
}

void UMounteaInventoryBaseUIStatics::SetWrapperFooterWidget(const TScriptInterface<IMounteaAdvancedInventorySharedHUDInterface>& Target, UWidget* WrapperFooterWidget)
{
	if (Target.GetObject())
		IMounteaAdvancedInventorySharedHUDInterface::Execute_SetWrapperFooterWidget(Target.GetObject(), WrapperFooterWidget);
}

UMounteaJsonObject* UMounteaInventoryBaseUIStatics::GetFooterActions(UObject* Target)
{
	if (!IsValid(Target) || !Target->Implements<UMounteaAdvancedInventoryFooterToolbarWidgetInterface>())
		return nullptr;

	return IMounteaAdvancedInventoryFooterToolbarWidgetInterface::Execute_GetFooterActions(Target);
}

void UMounteaInventoryBaseUIStatics::SetFooterActions(UObject* Target, const UMounteaJsonObject* Payload)
{
	if (IsValid(Target) && Target->Implements<UMounteaAdvancedInventoryFooterToolbarWidgetInterface>())
		IMounteaAdvancedInventoryFooterToolbarWidgetInterface::Execute_SetFooterActions(Target, Payload);
}

void UMounteaInventoryBaseUIStatics::AddFooterAction(UObject* Target, const UMounteaJsonObject* Payload)
{
	if (IsValid(Target) && Target->Implements<UMounteaAdvancedInventoryFooterToolbarWidgetInterface>())
		IMounteaAdvancedInventoryFooterToolbarWidgetInterface::Execute_AddFooterAction(Target, Payload);
}

void UMounteaInventoryBaseUIStatics::RemoveFooterAction(UObject* Target, const UMounteaJsonObject* Payload)
{
	if (IsValid(Target) && Target->Implements<UMounteaAdvancedInventoryFooterToolbarWidgetInterface>())
		IMounteaAdvancedInventoryFooterToolbarWidgetInterface::Execute_RemoveFooterAction(Target, Payload);
}

void UMounteaInventoryBaseUIStatics::ResetFooterActions(UObject* Target, const UMounteaJsonObject* Payload)
{
	if (IsValid(Target) && Target->Implements<UMounteaAdvancedInventoryFooterToolbarWidgetInterface>())
		IMounteaAdvancedInventoryFooterToolbarWidgetInterface::Execute_ResetFooterActions(Target, Payload);
}

TMap<int32, FMounteaTransformedWidgetPositionData> UMounteaInventoryBaseUIStatics::CalculateArcWidgetLayout(
	UCanvasPanel* ParentCanvas, const TMap<int32, UUserWidget*>& CurrentChildren, const FVector2D SizeOverride)
{
	if (!IsValid(ParentCanvas))
		return {};

	const FVector2D canvasSize = SizeOverride.IsZero() ? ParentCanvas->GetCachedGeometry().GetLocalSize() : SizeOverride;
	return CalculateArcWidgetLayoutInternal(canvasSize, CurrentChildren);
}

bool UMounteaInventoryBaseUIStatics::ApplyArcWidgetLayout(
	UCanvasPanel* ParentCanvas, const TMap<int32, UUserWidget*>& CurrentChildren, const FVector2D SizeOverride,
	const bool bSizeToContent)
{
	if (!IsValid(ParentCanvas))
		return false;

	const FVector2D canvasSize = SizeOverride.IsZero() ? ParentCanvas->GetCachedGeometry().GetLocalSize() : SizeOverride;
	const TMap<int32, FMounteaTransformedWidgetPositionData> layout =
		CalculateArcWidgetLayoutInternal(canvasSize, CurrentChildren);

	bool bAppliedAny = false;
	for (const TPair<int32, FMounteaTransformedWidgetPositionData>& pair : layout)
	{
		UUserWidget* widget = pair.Value.Widget;
		if (!IsValid(widget))
			continue;

		UCanvasPanelSlot* canvasSlot = Cast<UCanvasPanelSlot>(widget->Slot);
		if (!canvasSlot)
			continue;

		// Position/rotation are computed as the widget's center on the curve. Force both the slot's
		// anchor and the render pivot to center so they agree — otherwise Position lands the widget's
		// top-left corner on the curve instead, and rotating around the (different) visual center
		// swings the widget off the curve it was just placed on.
		canvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		widget->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));

		if (bSizeToContent)
			canvasSlot->SetAutoSize(true);

		canvasSlot->SetPosition(pair.Value.Position);
		widget->SetRenderTransformAngle(pair.Value.RotationAngle);

		bAppliedAny = true;
	}

	return bAppliedAny;
}

TMap<int32, FMounteaTransformedWidgetPositionData> UMounteaInventoryBaseUIStatics::CalculateArcWidgetLayoutInternal(
	const FVector2D& CanvasSize, const TMap<int32, UUserWidget*>& CurrentChildren)
{
	TMap<int32, FMounteaTransformedWidgetPositionData> result;

	if (CurrentChildren.IsEmpty() || CanvasSize.X <= 0.f || CanvasSize.Y <= 0.f)
		return result;

	// Semi-ellipse spanning the whole Canvas: center at bottom-middle, horizontal radius reaching the
	// left/right edges, vertical radius reaching the top edge. Its two ends sit exactly on the Canvas's
	// own bottom-left/bottom-right corners, and its apex sits exactly on the top-center of the Canvas.
	const float radiusX = CanvasSize.X * 0.5f;
	const float radiusY = CanvasSize.Y;
	const FVector2D ellipseCenter(radiusX, CanvasSize.Y);

	TArray<int32> sortedKeys;
	CurrentChildren.GetKeys(sortedKeys);
	sortedKeys.Sort();

	const int32 count = sortedKeys.Num();

	for (int32 rank = 0; rank < count; ++rank)
	{
		UUserWidget* widget = CurrentChildren.FindRef(sortedKeys[rank]);
		if (!IsValid(widget))
			continue;

		// Divide the CANVAS WIDTH (not the arc's angle) into (count + 1) equal linear gaps, and place each
		// child at an interior boundary — so the margin before the first child, the margin after the last
		// child, and the gaps between children are all equal HORIZONTAL distances. A single child lands
		// dead-center. Equal steps in angle would NOT give this: cos()/sin() aren't linear, so equal-angle
		// spacing bunches items toward the apex on a wide/short canvas instead of spreading them evenly.
		const float localX = ((rank + 1) * CanvasSize.X / static_cast<float>(count + 1)) - radiusX;
		const float cosPhi = FMath::Clamp(localX / radiusX, -1.f, 1.f);
		const float phi = FMath::Acos(cosPhi);

		const float localY = -radiusY * FMath::Sin(phi);

		FMounteaTransformedWidgetPositionData data;
		data.Widget = widget;
		data.Position = ellipseCenter + FVector2D(localX, localY);
		// Rotate to match the ellipse's true tangent at this point (the derivative of the position
		// formula above, not the position vector itself) — the two only coincide when radiusX == radiusY,
		// i.e. a circle. Using the position-vector angle here instead visibly misaligns everything
		// between the apex and the two corners on a non-square canvas.
		data.RotationAngle = FMath::RadiansToDegrees(FMath::Atan2(radiusY * FMath::Cos(phi), radiusX * FMath::Sin(phi)));

		result.Add(sortedKeys[rank], data);
	}

	return result;
}

TMap<int32, FMounteaTransformedWidgetPositionData> UMounteaInventoryBaseUIStatics::CalculateRadialWidgetLayout(
	UCanvasPanel* ParentCanvas, const TMap<int32, UUserWidget*>& CurrentChildren, float Radius,
	EMounteaRadialArcDirection ArcDirection)
{
	TMap<int32, FMounteaTransformedWidgetPositionData> result;

	if (!IsValid(ParentCanvas) || !FMath::IsFinite(Radius) || Radius <= 0.f)
		return result;

	double directionAngle;
	switch (ArcDirection)
	{
		case EMounteaRadialArcDirection::Below:
			directionAngle = 90.0;
			break;
		case EMounteaRadialArcDirection::Above:
			directionAngle = 270.0;
			break;
		case EMounteaRadialArcDirection::Left:
			directionAngle = 180.0;
			break;
		case EMounteaRadialArcDirection::Right:
			directionAngle = 0.0;
			break;
		default:
			return result;
	}

	TArray<int32> sortedKeys;
	CurrentChildren.GetKeys(sortedKeys);
	sortedKeys.Sort();

	TSet<UUserWidget*> seen;
	for (int32 key : sortedKeys)
	{
		UUserWidget* widget = CurrentChildren.FindChecked(key);

		if (!IsValid(widget) || widget->GetParent() != ParentCanvas || seen.Contains(widget))
			continue;

		seen.Add(widget);
		result.Add(key).Widget = widget;
	}

	if (result.IsEmpty())
		return result;

	const double step = FMath::Min(45.0, 360.0 / result.Num());
	const double firstAngle = directionAngle - (result.Num() - 1) * step * 0.5;
	int32 rank = 0;
	for (int32 key : sortedKeys)
	{
		FMounteaTransformedWidgetPositionData* data = result.Find(key);

		if (!data)
			continue;

		const double angle = FMath::DegreesToRadians(firstAngle + rank * step);
		data->Position = FVector2D(FMath::Cos(angle), FMath::Sin(angle)) * Radius;
		++rank;
	}

	return result;
}

bool UMounteaInventoryBaseUIStatics::ApplyRadialWidgetLayout(
	UCanvasPanel* ParentCanvas, const TMap<int32, UUserWidget*>& CurrentChildren, float Radius,
	EMounteaRadialArcDirection ArcDirection, bool bSizeToContent)
{
	const auto layout = CalculateRadialWidgetLayout(ParentCanvas, CurrentChildren, Radius, ArcDirection);
	bool appliedAny = false;
	for (const auto& pair : layout)
	{
		UUserWidget* widget = pair.Value.Widget;
		UCanvasPanelSlot* slot = CastChecked<UCanvasPanelSlot>(widget->Slot);
		FAnchorData slotLayout = slot->GetLayout();
		const FAnchors& anchors = slotLayout.Anchors;
		FMargin& offsets = slotLayout.Offsets;

		// On a stretched axis the trailing offset is a margin. Convert it to the
		// arranged length before switching to a fixed anchor.
		if (!bSizeToContent && !slot->GetAutoSize() && (anchors.IsStretchedHorizontal() || anchors.IsStretchedVertical()))
		{
			const FVector2D extent = ParentCanvas->GetCachedGeometry().GetLocalSize();

			if ((anchors.IsStretchedHorizontal() && extent.X <= 0.) || (anchors.IsStretchedVertical() && extent.Y <= 0.))
				continue;

			if (anchors.IsStretchedHorizontal())
				offsets.Right = FMath::Max(0., extent.X * (anchors.Maximum.X - anchors.Minimum.X) - offsets.Left - offsets.Right);

			if (anchors.IsStretchedVertical())
				offsets.Bottom = FMath::Max(0., extent.Y * (anchors.Maximum.Y - anchors.Minimum.Y) - offsets.Top - offsets.Bottom);
		}

		slotLayout.Anchors = FAnchors(0.5f, 0.5f);
		slotLayout.Alignment = FVector2D(0.5, 0.5);
		offsets.Left = pair.Value.Position.X;
		offsets.Top = pair.Value.Position.Y;
		slot->SetLayout(slotLayout);

		if (bSizeToContent)
			slot->SetAutoSize(true);

		widget->SetRenderTransformAngle(pair.Value.RotationAngle);
		appliedAny = true;
	}

	return appliedAny;
}

TSoftObjectPtr<UTexture2D> UMounteaInventoryBaseUIStatics::GetCategoryIcon(const FString& CategoryId,
	const FString& SubCategoryId, UMounteaAdvancedInventoryScreenUIConfig* OptionalUIConfig)
{
	const auto* theme = UMounteaInventoryUIStatics::GetThemeConfig(OptionalUIConfig);

	if (!theme)
		return nullptr;

	const auto* categoryIcons = theme->CategoryIcons.Find(CategoryId);

	if (!categoryIcons)
		return nullptr;

	if (!SubCategoryId.IsEmpty())
	{
		const auto* childIcon = categoryIcons->SubCategories.Find(SubCategoryId);

		if (childIcon && !childIcon->IsNull())
			return *childIcon;
	}

	return categoryIcons->Icon;
}
