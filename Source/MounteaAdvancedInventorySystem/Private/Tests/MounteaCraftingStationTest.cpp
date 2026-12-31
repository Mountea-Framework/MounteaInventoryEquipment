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

#include "MounteaInventoryTestFixtures.h"
#include "Components/MounteaCraftingParticipantComponent.h"
#include "Components/MounteaCraftingStationComponent.h"
#include "Components/MounteaInventoryComponent.h"
#include "Interfaces/Crafting/MounteaAdvancedCraftingParticipantInterface.h"
#include "Interfaces/Crafting/MounteaAdvancedCraftingStationInterface.h"
#include "Definitions/MounteaRecipeTemplate.h"
#include "Definitions/MounteaCraftingBaseEnums.h"
#include "Settings/MounteaAdvancedCraftingConfig.h"
#include "Settings/MounteaAdvancedInventorySettings.h"
#include "Statics/MounteaCraftingStatics.h"
#include "Misc/ScopeExit.h"

using MounteaInventoryTest::FInventoryWorldFixture;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaCraftingStationOccupancyTest, "Mountea.InventorySystem.CraftingStation.Occupancy",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaCraftingStationOccupancyTest::RunTest(const FString& Parameters)
{
	FInventoryWorldFixture fixture;
	if (!fixture.Setup(*this))
	{
		return false;
	}

	UMounteaCraftingStationComponent* station = fixture.AddComponent<UMounteaCraftingStationComponent>(fixture.SpawnActor());

	// Inventory goes first on each actor: participant BeginPlay looks it up.
	AActor* actorA = fixture.SpawnActor();
	fixture.AddComponent<UMounteaInventoryComponent>(actorA);
	UMounteaCraftingParticipantComponent* participantA = fixture.AddComponent<UMounteaCraftingParticipantComponent>(actorA);
	AActor* actorB = fixture.SpawnActor();
	fixture.AddComponent<UMounteaInventoryComponent>(actorB);
	UMounteaCraftingParticipantComponent* participantB = fixture.AddComponent<UMounteaCraftingParticipantComponent>(actorB);
	fixture.Tick(1);

	if (TestNotNull(TEXT("Station created"), station) && TestNotNull(TEXT("Participant A created"), participantA) && TestNotNull(TEXT("Participant B created"), participantB))
	{
		// Station is driven directly: participant-side StartUsingCraftingStation additionally requires known recipes.
		const TScriptInterface<IMounteaAdvancedCraftingParticipantInterface> asA(participantA);
		const TScriptInterface<IMounteaAdvancedCraftingParticipantInterface> asB(participantB);

		TestTrue(TEXT("Fresh station can be used"), IMounteaAdvancedCraftingStationInterface::Execute_CanBeUsed(station));
		TestTrue(TEXT("First participant starts using"), IMounteaAdvancedCraftingStationInterface::Execute_StartUsing(station, asA));
		TestTrue(TEXT("Station occupied"), IMounteaAdvancedCraftingStationInterface::Execute_IsCraftingPlaceOccupied(station));
		TestFalse(TEXT("Occupied station cannot be used"), IMounteaAdvancedCraftingStationInterface::Execute_CanBeUsed(station));
		TestFalse(TEXT("Second participant rejected"), IMounteaAdvancedCraftingStationInterface::Execute_StartUsing(station, asB));

		TestTrue(TEXT("StopUsing succeeds"), IMounteaAdvancedCraftingStationInterface::Execute_StopUsing(station, asA));
		TestTrue(TEXT("Station can be used again"), IMounteaAdvancedCraftingStationInterface::Execute_CanBeUsed(station));
	}

	// Use a transient registry so the participant path has a real, resolvable known recipe.
	auto* settings = GetMutableDefault<UMounteaAdvancedInventorySettings>();
	const auto originalConfig = settings->AdvancedCraftingSettingsConfig;
	ON_SCOPE_EXIT
	{
		settings->AdvancedCraftingSettingsConfig = originalConfig;
	};
	auto* config = NewObject<UMounteaAdvancedCraftingConfig>();
	auto* recipe = NewObject<UMounteaRecipeTemplate>();
	recipe->RecipeGuid = FGuid::NewGuid();
	config->AllowedRecipes.Add(recipe);
	settings->AdvancedCraftingSettingsConfig = config;
	participantA->KnownRecipes.Add(recipe->RecipeGuid);
	participantB->KnownRecipes.Add(recipe->RecipeGuid);
	auto* otherStation = fixture.AddComponent<UMounteaCraftingStationComponent>(fixture.SpawnActor());
	const TScriptInterface<IMounteaAdvancedCraftingStationInterface> stationInterface(station);
	const TScriptInterface<IMounteaAdvancedCraftingStationInterface> otherStationInterface(otherStation);

	TestTrue(TEXT("Known recipe resolves for participant path"), UMounteaCraftingStatics::DoesHaveAnyRecipes(participantB));
	TestTrue(TEXT("Participant A obtains confirmed station"), UMounteaCraftingStatics::StartUsingCraftingStation(participantA, stationInterface));

	// The callback would release A if B emitted a station-change success on refusal.
	FMounteaCraftingStationChangedBinding refusalWitness;
	refusalWitness.BindUFunction(participantA, TEXT("Server_StopUsingCraftingStation"));
	TestTrue(TEXT("Station change callback binds"), UMounteaCraftingStatics::BindOnCraftingStationChanged(participantB, refusalWitness));
	TestFalse(TEXT("Participant B is refused by occupied station"), UMounteaCraftingStatics::StartUsingCraftingStation(participantB, stationInterface));
	TestNull(TEXT("Refused participant retains no station"), UMounteaCraftingStatics::GetCraftingStation(participantB).GetObject());
	TestEqual(TEXT("Refusal emits no station success callback"), UMounteaCraftingStatics::GetCraftingStation(participantA).GetObject(), static_cast<UObject*>(station));
	TestFalse(TEXT("Conflicting station request is rejected"), UMounteaCraftingStatics::StartUsingCraftingStation(participantA, otherStationInterface));
	TestEqual(TEXT("Conflict preserves original session"), UMounteaCraftingStatics::GetCraftingStation(participantA).GetObject(), static_cast<UObject*>(station));
	TestTrue(TEXT("Conflicting destination remains available"), IMounteaAdvancedCraftingStationInterface::Execute_CanBeUsed(otherStation));

	TestTrue(TEXT("Server station stop clears participant"), IMounteaAdvancedCraftingStationInterface::Execute_StopUsing(station, TScriptInterface<IMounteaAdvancedCraftingParticipantInterface>(participantA)));
	TestNull(TEXT("Server stop cleared confirmed reference"), UMounteaCraftingStatics::GetCraftingStation(participantA).GetObject());
	TestTrue(TEXT("Witness obtains another station"), UMounteaCraftingStatics::StartUsingCraftingStation(participantA, otherStationInterface));
	TestTrue(TEXT("Participant B enters released station"), UMounteaCraftingStatics::StartUsingCraftingStation(participantB, stationInterface));
	TestNull(TEXT("Positive control confirms station change callback executes"), UMounteaCraftingStatics::GetCraftingStation(participantA).GetObject());
	TestTrue(TEXT("Station change callback unbinds"), UMounteaCraftingStatics::UnbindOnCraftingStationChanged(participantB, refusalWitness));

	TestTrue(TEXT("Server inactivates occupied station"), IMounteaAdvancedCraftingStationInterface::Execute_SetCraftingStationState(station, ECraftingStationState::EASS_Inactive));
	TestNull(TEXT("Inactivation clears participant reference"), UMounteaCraftingStatics::GetCraftingStation(participantB).GetObject());
	TestFalse(TEXT("Inactivated station remains unavailable"), IMounteaAdvancedCraftingStationInterface::Execute_CanBeUsed(station));
	TestTrue(TEXT("Station can be reactivated after releasing occupants"), IMounteaAdvancedCraftingStationInterface::Execute_SetCraftingStationState(station, ECraftingStationState::EASS_Empty));
	TestTrue(TEXT("Participant B reenters reactivated station"), UMounteaCraftingStatics::StartUsingCraftingStation(participantB, stationInterface));

	station->DestroyComponent();
	TestNull(TEXT("Station destruction clears participant reference"), UMounteaCraftingStatics::GetCraftingStation(participantB).GetObject());
	TestTrue(TEXT("Participant A can enter another station again"), UMounteaCraftingStatics::StartUsingCraftingStation(participantA, otherStationInterface));
	participantA->DestroyComponent();
	TestTrue(TEXT("Participant destruction releases station occupancy"), IMounteaAdvancedCraftingStationInterface::Execute_CanBeUsed(otherStation));

	fixture.Tick(1);
	fixture.Teardown(*this);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
