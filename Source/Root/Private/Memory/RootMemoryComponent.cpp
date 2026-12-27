#include "Memory/RootMemoryComponent.h"

#include "Building/RootBuildableData.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/PrimitiveComponent.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Dungeon/RootDungeonInterior.h"
#include "Dungeon/RootDungeonSpawnComponent.h"
#include "Dungeon/RootHeartRoom.h"
#include "Dungeon/RootPowerLine.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerStart.h"
#include "Interaction/RootInteractable.h"
#include "Inventory/RootItemPickup.h"
#include "Memory/RootMemoryFragment.h"
#include "Memory/RootTitanData.h"

#define LOCTEXT_NAMESPACE "RootMemory"

namespace
{
	constexpr int32 RootMemorySpotAttempts = 80;

	// 조각 둘레에 비워 두는 넓이. 바닥은 빼고 검사하도록 조금 띄움
	const FVector RootMemoryClearance(75.0, 75.0, 45.0);
	constexpr double RootMemoryFloorGap = 15.0;

	// 농장의 시작 지점에서 떨어진 거리의 범위
	constexpr float RootMemoryMinDistance = 700.0f;
	constexpr float RootMemoryMaxDistance = 2100.0f;

	// 지붕이나 바위 위가 아니라 땅에만 놓이게 하는 높이 차이
	constexpr double RootMemoryMaxStep = 40.0;

	FText GetMemoryPlaceName(ERootMemoryPlace Place)
	{
		switch (Place)
		{
		case ERootMemoryPlace::Dungeon:
			return LOCTEXT("Dungeon", "던전");
		case ERootMemoryPlace::Heart:
			return LOCTEXT("Heart", "심장 엔진의 방");
		default:
			return LOCTEXT("Farm", "농장");
		}
	}
}

URootMemoryComponent::URootMemoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void URootMemoryComponent::Setup(URootTitanData* NewTitan)
{
	Titan = NewTitan;
	State.Bond.Resident = Titan;
}

void URootMemoryComponent::Start()
{
	if (!Titan)
	{
		return;
	}

	ARootGameState* RootGameState = GetOwner<ARootGameState>();
	RootGameState->OnDayChanged.AddUniqueDynamic(this, &URootMemoryComponent::HandleDayChanged);
	RootGameState->OnPowerRestored.AddUniqueDynamic(this, &URootMemoryComponent::HandlePowerRestored);

	if (State.FragmentDay > 0)
	{
		SpawnFragment();
	}
	else
	{
		PlaceFragment();
	}
	OnMemoriesChanged.Broadcast();
}

void URootMemoryComponent::RestoreState(const FRootMemoryState& SavedState)
{
	State = SavedState;
	State.Bond.Resident = Titan;
}

int32 URootMemoryComponent::GetToday() const
{
	return GetOwner<ARootGameState>()->GetCurrentDay();
}

bool URootMemoryComponent::IsAwake() const
{
	return Titan && ARootPowerLine::AreAllRestored(GetWorld());
}

const FRootMemory* URootMemoryComponent::GetNextMemory() const
{
	const int32 Index = State.Bond.SeenStories;
	return Titan && Titan->Stories.IsValidIndex(Index) && Titan->Memories.IsValidIndex(Index) ? &Titan->Memories[Index] : nullptr;
}

bool URootMemoryComponent::IsAboutToSneeze() const
{
	return !Titan->SneezeGift.IsEmpty() && State.Bond.SeenStories > 0 && GetToday() - State.LastSneezeDay >= Titan->SneezeDays;
}

FText URootMemoryComponent::GetTaskText() const
{
	if (!IsAwake())
	{
		return FText::GetEmpty();
	}
	if (!State.bGreeted)
	{
		return LOCTEXT("GreetTask", "깨어난 거신\n농장 끝에 있는 거신의 귀에 말을 거세요");
	}
	if (HasStoryToTell())
	{
		return LOCTEXT("ReturnTask", "거신의 기억\n거신의 귀에 기억 조각을 가져가세요");
	}
	if (const FRootMemory* Memory = GetNextMemory(); Memory && State.FragmentDay > 0)
	{
		return FText::Format(LOCTEXT("FindTask", "거신의 기억\n{0}에서 푸른 기억 조각을 찾으세요"), GetMemoryPlaceName(Memory->Place));
	}
	return FText::GetEmpty();
}

TArray<FRootTalkLine> URootMemoryComponent::StartTalk()
{
	if (!State.bGreeted)
	{
		return Titan->FirstMeeting;
	}
	if (HasStoryToTell())
	{
		return Titan->Stories[State.Bond.SeenStories].Lines;
	}

	TArray<FRootTalkLine> Lines = GetOwner<ARootGameState>()->GetAffinity()->PickSmallTalk(State.Bond);
	if (const FRootMemory* Memory = GetNextMemory(); Memory && State.FragmentDay > 0)
	{
		FRootTalkLine& HintLine = Lines.AddDefaulted_GetRef();
		HintLine.Text = Memory->Hint;
		HintLine.Face = ERootFace::Think;
	}
	if (IsAboutToSneeze())
	{
		Lines.Append(Titan->SneezeLines);
	}
	if (Lines.IsEmpty())
	{
		FRootTalkLine& Line = Lines.AddDefaulted_GetRef();
		Line.Text = LOCTEXT("Breath", "나팔 안쪽에서 느린 숨소리가 들립니다.");
		Line.bNarration = true;
	}
	return Lines;
}

FText URootMemoryComponent::FinishTalk(const APawn& Visitor, const TArray<int32>& Choices)
{
	FText Notice;
	if (!State.bGreeted)
	{
		State.bGreeted = true;
		State.NextFragmentDay = GetToday();
		PlaceFragment();
		if (State.FragmentDay > 0)
		{
			Notice = FText::Format(LOCTEXT("FirstFragment", "거신의 기억 조각이 {0}에 떨어졌습니다"), GetMemoryPlaceName(GetNextMemory()->Place));
		}
	}
	else if (HasStoryToTell())
	{
		const FRootMemory& Memory = *GetNextMemory();
		TArray<FText> Gifts;
		if (!Memory.GiftItems.IsEmpty())
		{
			Gifts.Add(URootInventoryComponent::DescribeItems(Memory.GiftItems));
			for (const FRootItemStack& Stack : Memory.GiftItems)
			{
				GiveItem(Visitor, Stack);
			}
		}
		ARootPlayerState* Player = Visitor.GetPlayerState<ARootPlayerState>();
		if (Player && Memory.GiftFurniture)
		{
			Player->AddFurniture(Memory.GiftFurniture, 1);
			Gifts.Add(FText::Format(LOCTEXT("Furniture", "{0}(건축 메뉴의 내 가구)"), Memory.GiftFurniture->DisplayName));
		}
		if (Player && Memory.GiftCoins > 0)
		{
			Player->AddCoins(Memory.GiftCoins);
			Gifts.Add(FText::Format(LOCTEXT("Coins", "{0} 코인"), FText::AsNumber(Memory.GiftCoins)));
		}

		State.Bond.Choices.Append(Choices);
		++State.Bond.SeenStories;
		State.Bond.Hearts = State.Bond.SeenStories;
		State.bHoldingFragment = false;
		State.NextFragmentDay = GetToday() + 1;
		// 이야기를 들은 날에는 재채기까지 하지 않음
		State.LastSneezeDay = GetToday();
		Notice = FText::Format(LOCTEXT("Told", "거신이 기억을 되찾았습니다 ({0}/{1})\n받은 선물: {2}"),
			FText::AsNumber(State.Bond.SeenStories), FText::AsNumber(Titan->Stories.Num()), FText::Join(INVTEXT(", "), Gifts));
	}
	else if (IsAboutToSneeze())
	{
		State.LastSneezeDay = GetToday();
		GiveItem(Visitor, Titan->SneezeGift);
		Notice = FText::Format(LOCTEXT("Sneeze", "재채기에 섞여 나온 선물: {0}"), URootInventoryComponent::DescribeItems({ Titan->SneezeGift }));
	}
	OnMemoriesChanged.Broadcast();
	return Notice;
}

void URootMemoryComponent::GiveItem(const APawn& Visitor, FRootItemStack Stack)
{
	// 가방에 못 넣은 선물은 발밑에 떨어뜨림
	if (const ARootPlayerState* Player = Visitor.GetPlayerState<ARootPlayerState>())
	{
		Stack.Count -= Player->GetInventory()->AddItem(Stack.Item, Stack.Count);
	}
	if (!Stack.IsEmpty())
	{
		ARootItemPickup::SpawnDrop(&Visitor, Stack);
	}
}

void URootMemoryComponent::TakeFragment()
{
	State.bHoldingFragment = true;
	State.FragmentDay = 0;
	if (Fragment)
	{
		Fragment->Destroy();
		Fragment = nullptr;
	}
	OnMemoriesChanged.Broadcast();
}

void URootMemoryComponent::HandleDayChanged(int32 NewDay)
{
	if (State.FragmentDay == 0)
	{
		PlaceFragment();
	}
	else if (Fragment)
	{
		Fragment->SetOnMap(NewDay > State.FragmentDay);
	}
	OnMemoriesChanged.Broadcast();
}

void URootMemoryComponent::HandlePowerRestored(FName PowerId)
{
	OnMemoriesChanged.Broadcast();
}

void URootMemoryComponent::PlaceFragment()
{
	const FRootMemory* Memory = GetNextMemory();
	if (!Memory || !State.bGreeted || State.bHoldingFragment || GetToday() < State.NextFragmentDay)
	{
		return;
	}

	// 빈자리를 찾지 못하면 다음 날 다시 찾음
	if (FindSpot(Memory->Place, State.FragmentLocation))
	{
		State.FragmentDay = GetToday();
		SpawnFragment();
	}
}

void URootMemoryComponent::SpawnFragment()
{
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Fragment = GetWorld()->SpawnActor<ARootMemoryFragment>(State.FragmentLocation, FRotator::ZeroRotator, SpawnParameters);
	if (Fragment)
	{
		Fragment->SetOnMap(GetToday() > State.FragmentDay);
	}
}

bool URootMemoryComponent::FindSpot(ERootMemoryPlace Place, FVector& OutLocation) const
{
	switch (Place)
	{
	case ERootMemoryPlace::Dungeon:
	{
		const TActorIterator<ARootDungeonInterior> Dungeon(GetWorld());
		return Dungeon && Dungeon->GetSpawner()->FindFreeSpot(RootMemoryClearance.X, true, OutLocation);
	}
	case ERootMemoryPlace::Heart:
		return FindHeartSpot(OutLocation);
	default:
		return FindFarmSpot(OutLocation);
	}
}

bool URootMemoryComponent::FindFarmSpot(FVector& OutLocation) const
{
	const TActorIterator<APlayerStart> Start(GetWorld());
	if (!Start)
	{
		return false;
	}

	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootMemoryFarmSpot), false);
	const FVector Center = Start->GetActorLocation();
	FHitResult Ground;
	if (!GetWorld()->LineTraceSingleByObjectType(Ground, Center, Center - FVector(0.0, 0.0, 400.0),
		FCollisionObjectQueryParams(ECC_WorldStatic), QueryParams))
	{
		return false;
	}

	for (int32 Attempt = 0; Attempt < RootMemorySpotAttempts; ++Attempt)
	{
		const FVector Offset = FRotator(0.0, FMath::FRandRange(0.0, 360.0), 0.0).Vector()
			* FMath::FRandRange(RootMemoryMinDistance, RootMemoryMaxDistance);
		const FVector Top = Ground.ImpactPoint + Offset + FVector(0.0, 0.0, 1500.0);

		// 지붕이나 나무에 먼저 닿으면 다른 자리를 찾음. 밭은 낮아서 IsSpotFree에 걸리지 않으므로 여기서 거름
		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByChannel(Hit, Top, Top - FVector(0.0, 0.0, 1700.0), ECC_Visibility, QueryParams)
			&& FMath::Abs(Hit.ImpactPoint.Z - Ground.ImpactPoint.Z) <= RootMemoryMaxStep && Hit.ImpactNormal.Z >= 0.9
			&& !Cast<IRootInteractable>(Hit.GetActor()) && IsSpotFree(Hit.ImpactPoint))
		{
			OutLocation = Hit.ImpactPoint;
			return true;
		}
	}
	return false;
}

bool URootMemoryComponent::FindHeartSpot(FVector& OutLocation) const
{
	const TActorIterator<ARootHeartRoom> Room(GetWorld());
	for (int32 Attempt = 0; Room && Attempt < RootMemorySpotAttempts; ++Attempt)
	{
		OutLocation = Room->PickFloorLocation();
		if (IsSpotFree(OutLocation))
		{
			return true;
		}
	}
	return false;
}

bool URootMemoryComponent::IsSpotFree(const FVector& Floor) const
{
	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(Overlaps, Floor + FVector(0.0, 0.0, RootMemoryClearance.Z + RootMemoryFloorGap),
		FQuat::Identity, FCollisionObjectQueryParams::AllObjects, FCollisionShape::MakeBox(RootMemoryClearance),
		FCollisionQueryParams(SCENE_QUERY_STAT(RootMemorySpot), false));
	return !Overlaps.ContainsByPredicate([](const FOverlapResult& Overlap)
	{
		// 방 전체를 덮는 후처리 상자처럼 막지 않는 영역은 무시하되, 밭이나 포털처럼 E로 쓰는 것은 피함
		const UPrimitiveComponent* Component = Overlap.GetComponent();
		return (Component && Component->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block) || Cast<IRootInteractable>(Overlap.GetActor());
	});
}

#undef LOCTEXT_NAMESPACE
