#include "Quest/RootGuideComponent.h"

#include "Building/RootCabin.h"
#include "Building/RootCabinInterior.h"
#include "Building/RootDoor.h"
#include "Combat/RootEnemy.h"
#include "Core/RootGameState.h"
#include "Core/RootKeys.h"
#include "DayCycle/RootBed.h"
#include "DayCycle/RootSleepComponent.h"
#include "Dungeon/RootDungeonInterior.h"
#include "Dungeon/RootHeartRoom.h"
#include "Dungeon/RootMineral.h"
#include "Dungeon/RootPortal.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Farming/RootFarmTile.h"
#include "GameFramework/Pawn.h"
#include "Inventory/RootItemData.h"
#include "Inventory/RootSupplyCrate.h"
#include "Map/RootMapMarkerComponent.h"
#include "Player/RootPlayerController.h"
#include "Quest/RootQuestComponent.h"
#include "Resident/RootResident.h"
#include "TimerManager.h"
#include "Travel/RootSkyDock.h"

#define LOCTEXT_NAMESPACE "RootGuide"

namespace
{
	constexpr float RootGuideInterval = 0.25f;
	constexpr double RootGuideWalkDistance = 400.0;

	const TArray<FRootGuideStep>& GetSteps()
	{
		static const TArray<FRootGuideStep> Steps =
		{
			// 첫 단계는 걸은 거리로 확인
			{ ERootGuideChapter::Farm, ERootQuestGoal::OpenCrate, INVTEXT("{Forward} {Left} {Back} {Right}"), LOCTEXT("Move", "걸어서 농장 둘러보기") },
			{ ERootGuideChapter::Farm, ERootQuestGoal::OpenCrate, INVTEXT("{Interact}"), LOCTEXT("Crate", "보급 상자 열기"),
				LOCTEXT("CratePlace", "보급 상자") },
			{ ERootGuideChapter::Farm, ERootQuestGoal::Plant, INVTEXT("{Interact}"), LOCTEXT("Plant", "빈 땅에 씨앗 심기"),
				LOCTEXT("PlantPlace", "빈 땅") },
			{ ERootGuideChapter::Farm, ERootQuestGoal::Water, INVTEXT("{Interact}"), LOCTEXT("Water", "심은 씨앗에 윤활유 주기"),
				LOCTEXT("WaterPlace", "심은 씨앗") },
			{ ERootGuideChapter::Farm, ERootQuestGoal::Sleep, INVTEXT("{Interact}"), LOCTEXT("Sleep", "충전 침대에서 아침까지 자기"),
				LOCTEXT("SleepPlace", "집") },

			{ ERootGuideChapter::Plaza, ERootQuestGoal::Sail, INVTEXT("{Interact}"), LOCTEXT("Sail", "선착장에서 마중선을 타고 광장에 가기"),
				LOCTEXT("SailPlace", "선착장") },
			{ ERootGuideChapter::Plaza, ERootQuestGoal::Talk, INVTEXT("{Interact}"), LOCTEXT("Talk", "광장 주민에게 인사하기"),
				LOCTEXT("TalkPlace", "주민") },
			{ ERootGuideChapter::Plaza, ERootQuestGoal::EnterBuilding, INVTEXT("{Interact}"), LOCTEXT("EnterBuilding", "광장의 건물에 들어가 보기"),
				LOCTEXT("EnterBuildingPlace", "건물의 문") },
			{ ERootGuideChapter::Plaza, ERootQuestGoal::Sail, INVTEXT("{Interact}"), LOCTEXT("SailHome", "다 둘러봤으면 배를 타고 농장으로 돌아가기"),
				LOCTEXT("SailHomePlace", "선착장"), true },

			{ ERootGuideChapter::Dungeon, ERootQuestGoal::UsePortal, INVTEXT("{Interact}"), LOCTEXT("EnterDungeon", "출입구를 지나 거신의 몸속으로 내려가기"),
				LOCTEXT("EnterDungeonPlace", "출입구") },
			{ ERootGuideChapter::Dungeon, ERootQuestGoal::Mine, INVTEXT("{Attack}"), LOCTEXT("Mine", "광석을 때려서 캐기"),
				LOCTEXT("MinePlace", "광석") },
			{ ERootGuideChapter::Dungeon, ERootQuestGoal::DefeatEnemy, INVTEXT("{Attack}, {Guard}"), LOCTEXT("Defeat", "공격하고 막으며 기생충 쓰러뜨리기"),
				LOCTEXT("DefeatPlace", "기생충") },
			{ ERootGuideChapter::Dungeon, ERootQuestGoal::UsePortal, INVTEXT("{Interact}"), LOCTEXT("LeaveDungeon", "출입구로 농장에 돌아가기"),
				LOCTEXT("LeaveDungeonPlace", "출입구"), true }
		};
		return Steps;
	}

	// Filter에 맞는 것 가운데 Pawn에게 가장 가까운 액터
	template <typename ActorType>
	const ActorType* FindNearest(const APawn& Pawn, TFunctionRef<bool(const ActorType&)> Filter)
	{
		const ActorType* Nearest = nullptr;
		double NearestDistance = TNumericLimits<double>::Max();
		for (const ActorType* Candidate : TActorRange<ActorType>(Pawn.GetWorld()))
		{
			const double Distance = FVector::DistSquared(Pawn.GetActorLocation(), Candidate->GetActorLocation());
			if (Distance < NearestDistance && !Candidate->IsHidden() && Filter(*Candidate))
			{
				Nearest = Candidate;
				NearestDistance = Distance;
			}
		}
		return Nearest;
	}
}

URootGuideComponent::URootGuideComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

FText URootGuideComponent::GetChapterName(ERootGuideChapter Chapter)
{
	switch (Chapter)
	{
	case ERootGuideChapter::Farm:
		return LOCTEXT("FarmChapter", "첫날, 농사 배우기");
	case ERootGuideChapter::Plaza:
		return LOCTEXT("PlazaChapter", "광장 나들이");
	default:
		return LOCTEXT("DungeonChapter", "거신의 몸속으로");
	}
}

void URootGuideComponent::Begin(ARootPlayerController& NewPlayer)
{
	Player = &NewPlayer;
	if (!IsFinished())
	{
		GetWorld()->GetTimerManager().SetTimer(UpdateTimer, this, &URootGuideComponent::Update, RootGuideInterval, true);
	}
}

void URootGuideComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorld()->GetTimerManager().ClearTimer(UpdateTimer);

	Super::EndPlay(EndPlayReason);
}

void URootGuideComponent::Skip()
{
	bAnnouncing = false;
	RestoreStepIndex(INDEX_NONE);
	GetWorld()->GetTimerManager().ClearTimer(UpdateTimer);
}

void URootGuideComponent::RestoreStepIndex(int32 SavedIndex)
{
	StepIndex = SavedIndex == INDEX_NONE ? GetSteps().Num() : FMath::Clamp(SavedIndex, 0, GetSteps().Num());
	Target = nullptr;
	OnGuideChanged.Broadcast();
}

const ARootGameState& URootGuideComponent::GetGameState() const
{
	return *CastChecked<ARootGameState>(GetOwner());
}

const APawn* URootGuideComponent::GetPawn() const
{
	return Player.IsValid() ? Player->GetPawn() : nullptr;
}

bool URootGuideComponent::IsFinished() const
{
	return !GetSteps().IsValidIndex(StepIndex);
}

bool URootGuideComponent::IsInChapter(ERootGuideChapter Chapter) const
{
	return !IsFinished() && GetSteps()[StepIndex].Chapter == Chapter;
}

bool URootGuideComponent::IsFerryWaiting() const
{
	return IsInChapter(ERootGuideChapter::Plaza) && !GetSteps()[StepIndex].bReturn;
}

const FRootGuideStep* URootGuideComponent::GetShownStep() const
{
	if (IsFinished())
	{
		return nullptr;
	}

	const FRootGuideStep& Step = GetSteps()[StepIndex];
	const APawn* Pawn = GetPawn();
	const bool bAway = Pawn && ((Step.Chapter == ERootGuideChapter::Plaza && !IsAtPlaza(*Pawn))
		|| (Step.Chapter == ERootGuideChapter::Dungeon && !IsInDungeon(*Pawn)));
	if (!bAway)
	{
		return &Step;
	}

	// 각 장의 첫 단계가 그곳으로 가는 일
	return GetSteps().FindByPredicate([&Step](const FRootGuideStep& Candidate) { return Candidate.Chapter == Step.Chapter; });
}

void URootGuideComponent::GetStepNumber(const FRootGuideStep& Step, int32& OutNumber, int32& OutCount) const
{
	OutNumber = 0;
	OutCount = 0;
	for (const FRootGuideStep& Candidate : GetSteps())
	{
		if (Candidate.Chapter == Step.Chapter)
		{
			++OutCount;
			if (&Candidate == &Step)
			{
				OutNumber = OutCount;
			}
		}
	}
}

FText URootGuideComponent::GetTargetName() const
{
	const AActor* Place = Target.Get();
	const FRootGuideStep* Step = GetShownStep();
	if (!Place || !Step)
	{
		return FText::GetEmpty();
	}

	const ARootMineral* Mineral = Cast<ARootMineral>(Place);
	if (Mineral && Mineral->GetMainDrop())
	{
		return Mineral->GetMainDrop()->DisplayName;
	}
	const URootMapMarkerComponent* Marker = Place->FindComponentByClass<URootMapMarkerComponent>();
	return Marker && !Marker->GetLabel().IsEmpty() ? Marker->GetLabel() : Step->PlaceName;
}

bool URootGuideComponent::IsAtPlaza(const AActor& Actor) const
{
	// 광장 맵은 광장에 있는 동안에만 불러와 있음
	const ARootSkyDock* PlazaDock = ARootSkyDock::Find(GetWorld(), ERootSkyPlace::Plaza);
	const ARootSkyDock* FarmDock = ARootSkyDock::Find(GetWorld(), ERootSkyPlace::Farm);
	return PlazaDock && FarmDock && Actor.GetSquaredDistanceTo(PlazaDock) < Actor.GetSquaredDistanceTo(FarmDock);
}

bool URootGuideComponent::IsInDungeon(const AActor& Actor) const
{
	const TActorIterator<ARootDungeonInterior> Dungeon(GetWorld());
	const TActorIterator<ARootHeartRoom> HeartRoom(GetWorld());
	return (Dungeon && Dungeon->Contains(Actor)) || (HeartRoom && HeartRoom->Contains(Actor));
}

void URootGuideComponent::Update()
{
	const APawn* Pawn = GetPawn();
	if (!Pawn || Player->IsWatchingScene())
	{
		return;
	}
	if (!StartLocation)
	{
		StartLocation = Pawn->GetActorLocation();
	}

	const int32 OldIndex = StepIndex;
	while (!IsFinished() && IsStepDone(StepIndex))
	{
		++StepIndex;
	}

	Target = FindTarget();
	if (StepIndex != OldIndex)
	{
		bAnnouncing |= IsFinished() || GetSteps()[StepIndex].Chapter != GetSteps()[OldIndex].Chapter;
		OnGuideChanged.Broadcast();
	}
	if (bAnnouncing && !Player->IsModalOpen() && !Player->GetSleepComponent()->IsSleeping())
	{
		bAnnouncing = false;
		Announce();
	}
	if (IsFinished() && !bAnnouncing)
	{
		GetWorld()->GetTimerManager().ClearTimer(UpdateTimer);
	}
}

bool URootGuideComponent::IsStepDone(int32 Index) const
{
	const FRootGuideStep& Step = GetSteps()[Index];
	const APawn* Pawn = GetPawn();
	if (Step.bReturn)
	{
		return Pawn && !(Step.Chapter == ERootGuideChapter::Plaza ? IsAtPlaza(*Pawn) : IsInDungeon(*Pawn));
	}
	if (GetGameState().GetQuests()->HasRecord(Step.Goal))
	{
		return true;
	}
	if (Index == 0)
	{
		return Pawn && StartLocation && FVector::Dist2D(Pawn->GetActorLocation(), *StartLocation) > RootGuideWalkDistance;
	}

	switch (Step.Goal)
	{
	case ERootQuestGoal::Water:
		// 비가 오면 윤활유를 줄 수 없으므로 기다리지 않음
		return Pawn && !FindNearest<ARootFarmTile>(*Pawn, [](const ARootFarmTile& Tile) { return Tile.NeedsWater(); });
	case ERootQuestGoal::Sleep:
		// 자지 않고 자정을 넘겨도 다음 날이 됨
		return GetGameState().GetCurrentDay() > 1;
	default:
		return false;
	}
}

void URootGuideComponent::Announce()
{
	if (IsFinished())
	{
		Player->ShowNotice(LOCTEXT("FinishedTitle", "첫걸음을 모두 마쳤습니다"), FRootKeys::Describe(LOCTEXT("FinishedText",
			"이제 {Journal} 키로 퀘스트를 보며 거신의 동력선을 고쳐 보세요.\n"
			"첫 동력을 되찾으면 나만의 하늘선을 만들어 광장에 언제든지 갈 수 있습니다.")));
	}
	else if (IsInChapter(ERootGuideChapter::Plaza))
	{
		Player->ShowNotice(LOCTEXT("PlazaTitle", "마중선이 왔습니다"), LOCTEXT("PlazaText",
			"중앙 관제소가 새 관리자에게 배를 보냈습니다.\n"
			"농장 끝의 선착장에서 타고 광장을 둘러보세요."));
	}
	else if (IsInChapter(ERootGuideChapter::Dungeon))
	{
		Player->ShowNotice(GetChapterName(ERootGuideChapter::Dungeon), FRootKeys::Describe(LOCTEXT("DungeonText",
			"이제 농장의 출입구로 내려가 볼 차례입니다.\n"
			"공격은 {Attack}, 막기는 {Guard}, 피하기는 {Dash}입니다. 쓰러져도 물건은 잃지 않습니다.")));
	}
}

const AActor* URootGuideComponent::FindTarget() const
{
	const FRootGuideStep* Step = GetShownStep();
	const APawn* Pawn = GetPawn();
	if (!Step || !Pawn || Step == &GetSteps()[0])
	{
		return nullptr;
	}

	switch (Step->Goal)
	{
	case ERootQuestGoal::OpenCrate:
		return FindNearest<ARootSupplyCrate>(*Pawn, [](const ARootSupplyCrate&) { return true; });
	case ERootQuestGoal::Plant:
		return FindNearest<ARootFarmTile>(*Pawn, [](const ARootFarmTile& Tile) { return !Tile.GetState().Crop; });
	case ERootQuestGoal::Water:
		return FindNearest<ARootFarmTile>(*Pawn, [](const ARootFarmTile& Tile) { return Tile.NeedsWater(); });
	case ERootQuestGoal::Sleep:
	{
		// 집 밖에서는 집을, 안에서는 침대를 가리킴
		const ARootCabinInterior* Interior = ARootCabinInterior::Find(GetWorld());
		const bool bAtHome = Interior && Interior->Contains(*Pawn);
		const AActor* Bed = FindNearest<ARootBed>(*Pawn,
			[Interior, bAtHome](const ARootBed& Candidate) { return (Interior && Interior->Contains(Candidate)) == bAtHome; });
		return Bed ? Bed : FindNearest<ARootCabin>(*Pawn, [](const ARootCabin&) { return true; });
	}
	case ERootQuestGoal::Sail:
		return ARootSkyDock::Find(GetWorld(), Step->bReturn ? ERootSkyPlace::Plaza : ERootSkyPlace::Farm);
	case ERootQuestGoal::Talk:
		return FindNearest<ARootResident>(*Pawn, [](const ARootResident& Resident) { return Resident.GetData() != nullptr; });
	case ERootQuestGoal::EnterBuilding:
		return FindNearest<ARootDoor>(*Pawn, [](const ARootDoor& Door) { return !Door.GetBuildingId().IsNone(); });
	case ERootQuestGoal::UsePortal:
		// 던전 끝에는 더 깊은 곳으로 가는 출입구도 있으므로 농장으로 나가는 것만 고름
		return FindNearest<ARootPortal>(*Pawn, [this, Step](const ARootPortal& Portal)
		{
			const AActor* Destination = Portal.GetDestination();
			return Destination && IsInDungeon(*Destination) != Step->bReturn;
		});
	case ERootQuestGoal::Mine:
		return FindNearest<ARootMineral>(*Pawn, [](const ARootMineral& Mineral) { return !Mineral.IsMined() && !Mineral.NeedsLaser(); });
	case ERootQuestGoal::DefeatEnemy:
		return FindNearest<ARootEnemy>(*Pawn, [](const ARootEnemy&) { return true; });
	default:
		return nullptr;
	}
}

#undef LOCTEXT_NAMESPACE
