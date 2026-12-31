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

#include "MounteaPickupTestProbe.h"
#include "Net/UnrealNetwork.h"

AMounteaPickupCollectorTestProbe::AMounteaPickupCollectorTestProbe()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Inventory = CreateDefaultSubobject<UMounteaPickupInventoryTestProbe>(TEXT("Inventory"));
}

void AMounteaPickupCollectorTestProbe::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AMounteaPickupCollectorTestProbe, FixtureIndex);
}

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Definitions/MounteaInventoryBaseEnums.h"
#include "Definitions/MounteaInventoryItemTemplate.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "Logs/MounteaAdvancedInventoryEditorLog.h"
#include "EngineUtils.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Settings/MounteaAdvancedInventorySettings.h"
#include "Settings/MounteaAdvancedInventorySettingsConfig.h"
#include "Settings/TemplatesConfig/MounteaInventoryDropConfig.h"
#include "UObject/StrongObjectPtr.h"

namespace MounteaPickupNetworkTest
{
	/** Runs against real PIE net drivers; no role spoofing or manual OnRep invocation. */
	class FRunPickupNetwork : public IAutomationLatentCommand
	{
	public:
		explicit FRunPickupNetwork(FAutomationTestBase* InTest)
			: Test(InTest)
		{
		}

		virtual ~FRunPickupNetwork() override
		{
			RestoreFixtures();
		}

		virtual bool Update() override
		{
			if (Stage == 0)
			{
				if (!GEditor || GEditor->PlayWorld)
				{
					Test->AddError(TEXT("Multiplayer pickup automation requires an editor with no active PIE session."));
					return true;
				}

				PlaySettings.Reset(DuplicateObject<ULevelEditorPlaySettings>(GetDefault<ULevelEditorPlaySettings>(), GetTransientPackage()));
				PlaySettings->SetPlayNetMode(EPlayNetMode::PIE_Client);
				PlaySettings->SetRunUnderOneProcess(true);
				PlaySettings->SetPlayNumberOfClients(2);
				PlaySettings->bAutoCompileBlueprintsOnLaunch = false;
				FRequestPlaySessionParams request;
				request.EditorPlaySettings = PlaySettings.Get();
				request.GlobalMapOverride = TEXT("/Engine/Maps/Entry");
				request.GameModeOverride = AGameModeBase::StaticClass();
				request.bAllowOnlineSubsystem = false;
				GEditor->RequestPlaySession(request);
				Advance(1);
				return false;
			}

			if (Stage == 8)
			{
				if (GetClientWorlds().IsEmpty() && !GEditor->PlayWorld)
					return true;
				if (FPlatformTime::Seconds() - StageStarted > 15.0)
				{
					Test->AddError(TEXT("Timed out ending pickup test PIE session."));
					return true;
				}
				return false;
			}

			if (FPlatformTime::Seconds() - StageStarted > 40.0)
			{
				Test->AddError(FString::Printf(TEXT("Timed out waiting for real pickup networking at stage %d."), Stage));
				Finish();
				return false;
			}

			if (Stage == 1)
			{
				UWorld* server = GetServerWorld();
				const auto clients = GetClientWorlds();
				if (!server || clients.Num() != 2 || !server->HasBegunPlay())
					return false;
				TArray<APlayerController*> remotePlayers;
				for (FConstPlayerControllerIterator it = server->GetPlayerControllerIterator(); it; ++it)
				{
					if (APlayerController* controller = it->Get(); controller && controller->GetNetConnection())
						remotePlayers.Add(controller);
				}
				if (remotePlayers.Num() != 2)
					return false;

				// Use a saved asset so the template reference crosses the real package map.
				auto* itemTemplate = LoadObject<UMounteaInventoryItemTemplate>(nullptr,
					TEXT("/MounteaAdvancedInventorySystem/Data/Items/WildHoneycomb.WildHoneycomb"));
				if (!Test->TestNotNull(TEXT("Load network-addressable item template"), itemTemplate) ||
					!Test->TestTrue(TEXT("Network fixture supports five stackable units"), itemTemplate->MaxQuantity >= 5 &&
						(itemTemplate->ItemFlags & static_cast<uint8>(EInventoryItemFlags::EIIF_Stackable)) != 0))
				{
					Finish();
					return false;
				}
				// The saved template remains network-addressable. Only its spawn class is
				// overridden in memory; no test asset is written or saved.
				FixtureTemplate.Reset(itemTemplate);
				PreviousSpawnActor = itemTemplate->SpawnActor;
				itemTemplate->SpawnActor = AMounteaPickupTestProbe::StaticClass();
				auto* settings = GetMutableDefault<UMounteaAdvancedInventorySettings>();
				PreviousConfig = settings->AdvancedInventorySettingsConfig;
				auto* config = NewObject<UMounteaAdvancedInventorySettingsConfig>();
				FixtureConfig.Reset(config);
				auto* dropConfig = NewObject<UMounteaInventoryDropConfig>(config);
				dropConfig->SpawnCollisionHandling = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				config->TemplatesConfig.Add(TEXT("ItemDropConfig"), dropConfig);
				settings->AdvancedInventorySettingsConfig = config;
				const FMounteaInventoryItem item(itemTemplate, 5);
				OriginalGuid = item.GetGuid();
				Subject = server->SpawnActor<AMounteaPickupTestProbe>();
				DepletionRecorder.Reset(Subject.Get());
				Subject->bExposeToObservers = false;
				Subject->GetOnPickupDepletedEventHandle().AddDynamic(Subject.Get(), &AMounteaPickupTestProbe::RecordDepleted);
				if (!Test->TestTrue(TEXT("Server initializes authoritative pickup inventory"), UMounteaInventoryPickupStatics::InitializePickup(Subject.Get(), item)))
				{
					Finish();
					return false;
				}
				for (int32 index = 0; index < 2; ++index)
				{
					auto* collector = server->SpawnActor<AMounteaPickupCollectorTestProbe>();
					collector->SetOwner(remotePlayers[index]);
					collector->FixtureIndex = index;
					Collectors.Add(collector);
				}
				PrivateCollector = server->SpawnActor<AMounteaPickupCollectorTestProbe>();
				PrivateCollector->FixtureIndex = 2;
				PrivateCollector->SetOwner(remotePlayers[1]);
				const FMounteaInventoryItem privateItem(itemTemplate, 1);
				PrivateGuid = privateItem.GetGuid();
				if (!Test->TestTrue(TEXT("Seed another player's private inventory"), UMounteaInventoryStatics::AddItem(PrivateCollector->Inventory, privateItem)))
				{
					Finish();
					return false;
				}

				// Ordinary loot containers stay relevant after their last stack is taken.
				for (const auto access : {EInventoryFlags::EIF_Public, EInventoryFlags::EIF_Lootable})
				{
					auto* source = server->SpawnActor<AMounteaPickupCollectorTestProbe>();
					source->FixtureIndex = FirstSharedIndex + SharedSources.Num();
					source->Inventory->SetInventoryAccess(access);
					const FMounteaInventoryItem stack(itemTemplate, 5);
					if (!Test->TestTrue(TEXT("Seed shared inventory"), UMounteaInventoryStatics::AddItem(source->Inventory, stack)))
					{
						Finish();
						return false;
					}
					SharedSources.Add({source, stack.GetGuid()});
				}
				Advance(2);
				return false;
			}

			const auto clients = GetClientWorlds();
			if (clients.Num() != 2)
				return false;

			if (Stage == 2)
			{
				if (FPlatformTime::Seconds() - StageStarted < 0.5)
					return false;
				for (UWorld* client : clients)
					Test->TestNull(TEXT("Pickup is absent before first relevancy"), FindSubject(client));
				Subject->bExposeToObservers = true;
				Subject->ForceNetUpdate();
				Advance(3);
				return false;
			}

			if (Stage == 3)
			{
				if (!AllObserversHaveQuantity(clients, 5) || !AllSharedInventoriesMatch(clients, 5) ||
					!FindOwnedCollector(clients[0]) || !FindOwnedCollector(clients[1]))
					return false;
				for (const auto& [source, guid] : SharedSources)
				{
					for (UWorld* client : clients)
					{
						FindCollector(client, source->FixtureIndex)->Inventory->ObserveRemovals();
					}

					Test->TestTrue(TEXT("Reduce shared stack after initial replication"),
						UMounteaInventoryStatics::DecreaseItemQuantity(source->Inventory, guid, 2));
				}

				Test->TestTrue(TEXT("Dedicated server and both clients have real net drivers"),
					GetServerWorld()->GetNetDriver() && clients[0]->GetNetDriver() && clients[1]->GetNetDriver());
				for (UWorld* client : clients)
				{
					auto* observer = FindSubject(client);
					Test->TestFalse(TEXT("Observer has no authority over pickup"), observer->HasAuthority());
					Test->TestEqual(TEXT("First relevancy includes original stack identity"), observer->PickupInventory->GetStack().GetGuid(), OriginalGuid);
					Test->TestEqual(TEXT("Observer sees exactly one ordinary inventory entry"), UMounteaInventoryStatics::GetAllItems(observer->PickupInventory).Num(), 1);
					Test->TestTrue(TEXT("Observer resolves replicated inventory ownership"), observer->PickupInventory->GetStack().GetOwningInventory().GetObject() == observer->PickupInventory);
					Test->TestFalse(TEXT("Observer cannot mutate world quantity locally"), UMounteaInventoryPickupStatics::UpdatePickupQuantity(observer, 1));
					Test->TestTrue(TEXT("Actor lookup resolves the replicated pickup inventory"), UMounteaInventoryStatics::GetInventoryInterface(observer).GetObject() == observer->PickupInventory);
				}
				// Keep the later rejected transfer and successful drop on one owning
				// component's reliable RPC stream so completion proves server progress.
				const int32 requestingIndex = FindOwnedCollector(clients[0])->FixtureIndex;
				PrivateCollector->SetOwner(Collectors[1 - requestingIndex]->GetOwner());
				Test->TestEqual(TEXT("Client transfer returns no synchronous authoritative receipt"),
					UMounteaInventoryStatics::TransferItem(UMounteaInventoryStatics::GetInventoryInterface(FindSubject(clients[0])),
						FindOwnedCollector(clients[0])->Inventory, OriginalGuid, 2), 0);
				Advance(4);
				return false;
			}

			if (Stage == 4)
			{
				if (!AllObserversHaveQuantity(clients, 3) || !AllSharedInventoriesMatch(clients, 3) ||
					ServerTotalQuantity() != 2 || OwnerTotalQuantity(clients) != 2)
					return false;
				for (const auto& fixture : SharedSources)
				{
					UMounteaInventoryStatics::ClearInventory(fixture.Source->Inventory);
				}

				Test->TestEqual(TEXT("Partial receipt leaves server quantity three"), Subject->PickupInventory->GetStack().GetQuantity(), 3);
				Test->TestEqual(TEXT("Partial receipt does not deplete"), Subject->DepletedCalls, 0);
				for (UWorld* client : clients)
					Test->TestEqual(TEXT("Observer delta retains original GUID"), FindSubject(client)->PickupInventory->GetStack().GetGuid(), OriginalGuid);
				// Both owned clients submit before the server processes another frame.
				for (UWorld* client : clients)
				{
					Test->TestEqual(TEXT("Competing client submission has no synchronous receipt"),
						UMounteaInventoryStatics::TransferItem(FindSubject(client)->PickupInventory,
							FindOwnedCollector(client)->Inventory, OriginalGuid, 3), 0);
				}
				Advance(5);
				return false;
			}

			if (Stage == 5)
			{
				if (Subject.IsValid() || ServerTotalQuantity() != 5 || !AllSharedInventoriesMatch(clients, 0))
					return false;
				for (const auto& [source, guid] : SharedSources)
				{
					for (UWorld* client : clients)
					{
						const auto* replica = FindCollector(client, source->FixtureIndex);
						Test->TestEqual(TEXT("Non-owner receives the removed stack GUID"), replica->Inventory->LastObservedRemoval, guid);
					}

					Test->TestTrue(TEXT("Restock the empty shared inventory"),
						UMounteaInventoryStatics::AddItemFromTemplate(source->Inventory, FixtureTemplate.Get(), 1));
				}

				Test->TestEqual(TEXT("Competing production requests accept the remaining three units once"), ServerTotalQuantity() - 2, 3);
				Test->TestEqual(TEXT("Server conserves all five original units"), ServerTotalQuantity(), 5);
				Test->TestFalse(TEXT("Winning request destroys depleted authoritative actor"), Subject.IsValid());
				Test->TestEqual(TEXT("Competing client requests deplete exactly once"), DepletionRecorder->DepletedCalls, 1);
				Test->TestEqual(TEXT("Network exhaustion reports the removed stack"), DepletionRecorder->LastRemovedGuid, OriginalGuid);
				Test->TestTrue(TEXT("Network depletion broadcasts before destruction"), DepletionRecorder->bAliveDuringDepletion);
				Test->TestTrue(TEXT("Network depletion broadcasts an empty inventory"), DepletionRecorder->bEmptyDuringDepletion);
				Test->TestEqual(TEXT("Network depletion retains original GUID"), DepletionRecorder->LastDepletedItem.GetGuid(), OriginalGuid);
				Advance(6);
				return false;
			}

			if (Stage == 6)
			{
				if (!FindCollector(clients[0], 2) || !FindCollector(clients[1], 2) || !AllSharedInventoriesMatch(clients, 1))
					return false;
				int32 ownerTotal = 0;
				for (UWorld* client : clients)
				{
					if (FindSubject(client))
						return false;
					auto* collector = FindOwnedCollector(client);
					if (!collector)
						return false;
					for (const auto& item : UMounteaInventoryStatics::GetAllItems(collector->Inventory))
						ownerTotal += item.GetQuantity();
				}
				if (ownerTotal != 5)
					return false;
				Test->TestTrue(TEXT("Both observer replicas are removed after depletion"), !FindSubject(clients[0]) && !FindSubject(clients[1]));
				Test->TestEqual(TEXT("Recipient owner replicas conserve all five units"), ownerTotal, 5);
				// Choose the client that does not own the seeded private inventory.
				for (UWorld* client : clients)
				{
					auto* privateSource = FindCollector(client, 2);
					if (!privateSource)
						return false;
					if (client != clients[0])
						continue;
					Test->TestEqual(TEXT("Client cannot submit transfer from another player's private inventory"),
						UMounteaInventoryStatics::TransferItem(privateSource->Inventory, FindOwnedCollector(client)->Inventory, PrivateGuid, 1), 0);
					Test->TestFalse(TEXT("Client cannot submit drop from another player's private inventory"),
						UMounteaInventoryStatics::DropItem(privateSource->Inventory, PrivateGuid, 1));
				}
				Advance(7);
			}

			if (Stage == 7)
			{
				if (FPlatformTime::Seconds() - StageStarted < 1.0)
					return false;
				for (UWorld* client : clients)
				{
					const auto* owned = FindOwnedCollector(client);
					const auto* other = owned ? FindCollector(client, 1 - owned->FixtureIndex) : nullptr;
					Test->TestTrue(TEXT("Other player's post-initial receipts remain private"),
						other && UMounteaInventoryStatics::GetAllItems(other->Inventory).IsEmpty());
				}
				Test->TestEqual(TEXT("Rejected private requests leave authority stack intact"),
					UMounteaInventoryStatics::FindItem(PrivateCollector->Inventory, FInventoryItemSearchParams(PrivateGuid)).GetQuantity(), 1);
				Test->TestEqual(TEXT("Rejected private transfer creates no recipient credit"), ServerTotalQuantity(), 5);
				auto* ownedSource = FindOwnedCollector(clients[0]);
				const auto ownedItems = UMounteaInventoryStatics::GetAllItems(ownedSource->Inventory);
				if (!Test->TestTrue(TEXT("First collector owns a received stack to drop"), !ownedItems.IsEmpty()))
				{
					Finish();
					return false;
				}
				DroppedSourceGuid = ownedItems[0].GetGuid();
				ClientDropCallsBefore = ownedSource->Inventory->DropCalls;
				AuthorityDropsBefore = 0;
				for (const auto& collector : Collectors)
					AuthorityDropsBefore += collector->Inventory->DropCalls;
				Test->TestTrue(TEXT("Owned client drop reports request submission"),
					UMounteaInventoryStatics::DropItem(ownedSource->Inventory, DroppedSourceGuid, 1));
				Test->TestEqual(TEXT("Owned client drop dispatches its source override once before routing to authority"), ownedSource->Inventory->DropCalls, ClientDropCallsBefore + 1);
				Test->TestEqual(TEXT("Client drop does not debit its replica synchronously"), OwnerTotalQuantity(clients), 5);
				Test->TestNull(TEXT("Client drop does not spawn a local pickup"), FindSubject(clients[0]));
				Advance(9);
			}

			if (Stage == 9)
			{
				auto* dropped = FindSubject(GetServerWorld());
				if (!dropped || !AllObserversHaveQuantity(clients, 1) || ServerTotalQuantity() != 4 || OwnerTotalQuantity(clients) != 4)
					return false;
				Test->TestTrue(TEXT("Client request spawns its pickup on authority"), dropped->HasAuthority());
				int32 serverDropCalls = 0;
				for (const auto& collector : Collectors)
					serverDropCalls += collector->Inventory->DropCalls;
				Test->TestEqual(TEXT("Owned drop dispatches authority source override once"), serverDropCalls, AuthorityDropsBefore + 1);
				Test->TestEqual(TEXT("Owned client source drop override executes once across authority processing"), FindOwnedCollector(clients[0])->Inventory->DropCalls, ClientDropCallsBefore + 1);
				Test->TestEqual(TEXT("Server spawned drop contains the requested unit"), dropped->PickupInventory->GetStack().GetQuantity(), 1);
				Test->TestTrue(TEXT("Server spawned drop retains network-loadable template"), dropped->PickupInventory->GetStack().GetTemplate() == FixtureTemplate.Get());
				Test->TestTrue(TEXT("Partial owned drop assigns a new world stack identity"), dropped->PickupInventory->GetStack().GetGuid() != DroppedSourceGuid);
				Test->TestEqual(TEXT("Server drop and recipient inventories conserve all five collected units"), ServerTotalQuantity() + dropped->PickupInventory->GetStack().GetQuantity(), 5);
				auto* ownedSource = FindOwnedCollector(clients[0]);
				const auto remainingItems = UMounteaInventoryStatics::GetAllItems(ownedSource->Inventory);
				if (!Test->TestTrue(TEXT("Owned source retains a unit for client transfer"), !remainingItems.IsEmpty()))
				{
					Finish();
					return false;
				}
				AuthorityTransfersBefore = 0;
				for (const auto& collector : Collectors)
					AuthorityTransfersBefore += collector->Inventory->TransferCalls;
				ClientTransfersBefore = ownedSource->Inventory->TransferCalls;
				Test->TestEqual(TEXT("Owned source transfer submits without a synchronous receipt"),
					UMounteaInventoryStatics::TransferItem(ownedSource->Inventory,
						UMounteaInventoryStatics::GetInventoryInterface(FindSubject(clients[0])), remainingItems[0].GetGuid(), 1), 0);
				Test->TestEqual(TEXT("Owned client transfer dispatches its source override once before routing to authority"), ownedSource->Inventory->TransferCalls, ClientTransfersBefore + 1);
				Test->TestEqual(TEXT("Owned transfer leaves client source unchanged until replication"), OwnerTotalQuantity(clients), 4);
				Advance(10);
			}

			if (Stage == 10)
			{
				if (!AllObserversHaveQuantity(clients, 2) || ServerTotalQuantity() != 3 || OwnerTotalQuantity(clients) != 3)
					return false;
				int32 authorityTransfers = 0;
				for (const auto& collector : Collectors)
					authorityTransfers += collector->Inventory->TransferCalls;
				Test->TestEqual(TEXT("Owned transfer executes source override once on authority"), authorityTransfers, AuthorityTransfersBefore + 1);
				Test->TestEqual(TEXT("Owned client source transfer override executes once across authority processing"), FindOwnedCollector(clients[0])->Inventory->TransferCalls, ClientTransfersBefore + 1);
				Test->TestEqual(TEXT("Owned source transfer conserves authority quantity"), ServerTotalQuantity() + FindSubject(GetServerWorld())->PickupInventory->GetStack().GetQuantity(), 5);
				Test->TestEqual(TEXT("Private source remains unchanged after later reliable requests complete"),
					UMounteaInventoryStatics::FindItem(PrivateCollector->Inventory, FInventoryItemSearchParams(PrivateGuid)).GetQuantity(), 1);
				Finish();
			}
			return false;
		}

	private:
		void Advance(int32 NextStage)
		{
			Stage = NextStage;
			StageStarted = FPlatformTime::Seconds();
			EDITORLOG_INFO(TEXT("[MAI-EDT-005] [Pickup Verification] Pickup multiplayer verification reached stage %d."), Stage);
		}

		void RestoreFixtures()
		{
			if (FixtureTemplate.Get())
			{
				FixtureTemplate->SpawnActor = PreviousSpawnActor;
				GetMutableDefault<UMounteaAdvancedInventorySettings>()->AdvancedInventorySettingsConfig = PreviousConfig;
				FixtureTemplate.Reset();
				FixtureConfig.Reset();
			}
		}

		void Finish()
		{
			RestoreFixtures();
			DepletionRecorder.Reset();
			GEditor->RequestEndPlayMap();
			Advance(8);
		}

		UWorld* GetServerWorld() const
		{
			for (const FWorldContext& context : GEngine->GetWorldContexts())
			{
				UWorld* world = context.World();
				if (context.WorldType == EWorldType::PIE && world && world->GetNetMode() == NM_DedicatedServer)
					return world;
			}
			return nullptr;
		}

		TArray<UWorld*> GetClientWorlds() const
		{
			TArray<UWorld*> result;
			for (const FWorldContext& context : GEngine->GetWorldContexts())
			{
				UWorld* world = context.World();
				if (context.WorldType == EWorldType::PIE && world && world->GetNetMode() == NM_Client)
					result.Add(world);
			}
			return result;
		}

		AMounteaPickupTestProbe* FindSubject(UWorld* World) const
		{
			// The isolated Entry map contains only this fixture. Dynamically replicated
			// actor names need not match across the server and client worlds.
			for (TActorIterator<AMounteaPickupTestProbe> it(World); it; ++it)
			{
				return *it;
			}
			return nullptr;
		}

		AMounteaPickupCollectorTestProbe* FindOwnedCollector(UWorld* World) const
		{
			APlayerController* controller = World->GetFirstPlayerController();
			if (!controller)
				return nullptr;
			for (TActorIterator<AMounteaPickupCollectorTestProbe> it(World); it; ++it)
			{
				if (it->GetOwner() == controller && it->FixtureIndex >= 0 && it->FixtureIndex < 2)
					return *it;
			}
			return nullptr;
		}

		AMounteaPickupCollectorTestProbe* FindCollector(UWorld* World, int32 Index) const
		{
			for (TActorIterator<AMounteaPickupCollectorTestProbe> it(World); it; ++it)
			{
				if (it->FixtureIndex == Index)
					return *it;
			}
			return nullptr;
		}

		int32 OwnerTotalQuantity(const TArray<UWorld*>& Clients) const
		{
			int32 total = 0;
			for (UWorld* client : Clients)
			{
				auto* collector = FindOwnedCollector(client);
				if (!collector)
					continue;
				for (const auto& item : UMounteaInventoryStatics::GetAllItems(collector->Inventory))
					total += item.GetQuantity();
			}
			return total;
		}

		bool AllObserversHaveQuantity(const TArray<UWorld*>& Clients, int32 Quantity) const
		{
			for (UWorld* client : Clients)
			{
				auto* actor = FindSubject(client);
				if (!actor || !actor->PickupInventory->GetStack().IsItemValid() || actor->PickupInventory->GetStack().GetQuantity() != Quantity)
					return false;
			}
			return true;
		}

		bool AllSharedInventoriesMatch(const TArray<UWorld*>& Clients, int32 Quantity) const
		{
			for (UWorld* client : Clients)
			{
				for (const auto& fixture : SharedSources)
				{
					const auto* replica = FindCollector(client, fixture.Source->FixtureIndex);
					if (!replica)
						return false;

					const auto stacks = UMounteaInventoryStatics::GetAllItems(replica->Inventory);
					if (stacks.Num() != (Quantity > 0 ? 1 : 0))
						return false;
					if (Quantity > 0 && stacks[0].GetQuantity() != Quantity)
						return false;
				}
			}
			return true;
		}

		int32 ServerTotalQuantity() const
		{
			int32 total = 0;
			for (const auto& collector : Collectors)
			{
				for (const auto& item : UMounteaInventoryStatics::GetAllItems(collector->Inventory))
					total += item.GetQuantity();
			}
			return total;
		}

		FAutomationTestBase* Test = nullptr;
		TStrongObjectPtr<ULevelEditorPlaySettings> PlaySettings;
		TWeakObjectPtr<AMounteaPickupTestProbe> Subject;
		TStrongObjectPtr<AMounteaPickupTestProbe> DepletionRecorder;
		TArray<TWeakObjectPtr<AMounteaPickupCollectorTestProbe>> Collectors;
		TWeakObjectPtr<AMounteaPickupCollectorTestProbe> PrivateCollector;
		struct FSharedInventory
		{
			TWeakObjectPtr<AMounteaPickupCollectorTestProbe> Source;
			FGuid StackGuid;
		};
		static constexpr int32 FirstSharedIndex = 3;
		TArray<FSharedInventory> SharedSources;
		TStrongObjectPtr<UMounteaInventoryItemTemplate> FixtureTemplate;
		TSoftClassPtr<AActor> PreviousSpawnActor;
		TSoftObjectPtr<UMounteaAdvancedInventorySettingsConfig> PreviousConfig;
		TStrongObjectPtr<UMounteaAdvancedInventorySettingsConfig> FixtureConfig;
		FGuid PrivateGuid;
		FGuid DroppedSourceGuid;
		FGuid OriginalGuid;
		int32 AuthorityTransfersBefore = 0;
		int32 AuthorityDropsBefore = 0;
		int32 ClientTransfersBefore = 0;
		int32 ClientDropCallsBefore = 0;
		int32 Stage = 0;
		double StageStarted = 0.0;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMounteaPickupNetworkTest, "Mountea.InventorySystem.Pickup.MultiplayerReplication",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMounteaPickupNetworkTest::RunTest(const FString& Parameters)
{
	ADD_LATENT_AUTOMATION_COMMAND(MounteaPickupNetworkTest::FRunPickupNetwork(this));
	return true;
}

#endif
