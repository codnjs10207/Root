#include "Achievement/RootAchievements.h"

#include "Audio/RootAudioSubsystem.h"
#include "Building/RootBuildableData.h"
#include "Building/RootCabinInterior.h"
#include "Collection/RootCollectionComponent.h"
#include "Combat/RootArmoryComponent.h"
#include "Combat/RootBoilerBoss.h"
#include "Core/RootGameMode.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Dungeon/RootPowerLine.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/PlatformTime.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Kismet/GameplayStatics.h"
#include "Leisure/RootLeisureComponent.h"
#include "Mail/RootMailComponent.h"
#include "Memory/RootMemoryComponent.h"
#include "Memory/RootTitanData.h"
#include "Pet/RootPet.h"
#include "Player/RootPlayerController.h"
#include "Quest/RootQuestComponent.h"
#include "Resident/RootAffinityComponent.h"
#include "Skill/RootSkillComponent.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootAchievements"

DEFINE_LOG_CATEGORY_STATIC(LogRootAchievements, Log, All);

namespace
{
	// 세이브의 이름은 모두 Root_로 시작하므로 세이브 목록에 섞이지 않음
	const TCHAR* const RootAchievementSlot = TEXT("RootAchievements");
	constexpr int32 RootAchievementUserIndex = 0;

	// 행동을 센 횟수를 모아서 저장하는 간격(초)
	constexpr double RootDeedStoreInterval = 60.0;

	const FName RootScrapItemName(TEXT("DA_Item_Scrap"));

	using FAchievementSource = FRootAchievementSource;
	using FAchievementProgress = FRootAchievementProgress;
	using FAchievementMeasure = TFunction<FAchievementProgress(const FAchievementSource&)>;

	FAchievementProgress MakeAchievementFlag(bool bDone)
	{
		return { bDone ? 1 : 0, 1 };
	}

	FAchievementMeasure CountGoal(ERootQuestGoal Goal, int32 Needed)
	{
		return [Goal, Needed](const FAchievementSource& Source) { return FAchievementProgress{ Source.GameState.GetQuests()->GetCount(Goal), Needed }; };
	}

	FAchievementMeasure CountDeed(FName Deed, int32 Needed)
	{
		return [Deed, Needed](const FAchievementSource& Source)
		{
			return FAchievementProgress{ URootAchievements::Get(Source.World).GetDeedCount(Deed), Needed };
		};
	}

	FAchievementMeasure CountDeedKinds(FName Deed, int32 Needed)
	{
		return [Deed, Needed](const FAchievementSource& Source)
		{
			const FRootDeedRecord* Record = URootAchievements::Get(Source.World).FindDeed(Deed);
			return FAchievementProgress{ Record ? Record->Kinds.Num() : 0, Needed };
		};
	}

	// 하루 동안 가장 많이 한 횟수
	FAchievementMeasure CountInOneDay(FName Deed, int32 Needed)
	{
		return [Deed, Needed](const FAchievementSource& Source)
		{
			const FRootDeedRecord* Record = URootAchievements::Get(Source.World).FindDeed(Deed);
			return FAchievementProgress{ Record ? Record->BestDayCount : 0, Needed };
		};
	}

	FAchievementMeasure CountGoalKinds(ERootQuestGoal Goal, int32 Needed)
	{
		return [Goal, Needed](const FAchievementSource& Source) { return FAchievementProgress{ Source.GameState.GetQuests()->CountKinds(Goal), Needed }; };
	}

	FAchievementMeasure MeetSecret(FName Secret)
	{
		return [Secret](const FAchievementSource& Source)
		{
			return MakeAchievementFlag(Source.GameState.GetQuests()->HasRecord(ERootQuestGoal::SeeSecret, Secret));
		};
	}

	// 에셋 이름이 Prefix로 시작하는 서로 다른 대상의 수
	int32 CountRecordTargets(const FAchievementSource& Source, ERootQuestGoal Goal, const TCHAR* Prefix)
	{
		int32 Count = 0;
		for (const FRootQuestRecord& Record : Source.GameState.GetQuests()->GetState().Records)
		{
			Count += Record.Goal == Goal && Record.Target && Record.Target->GetName().StartsWith(Prefix) ? 1 : 0;
		}
		return Count;
	}

	int32 SumBonds(const FAchievementSource& Source, int32 FRootBond::* Member)
	{
		int32 Total = 0;
		for (const FRootBond& Bond : Source.GameState.GetAffinity()->GetState().Bonds)
		{
			Total += Bond.*Member;
		}
		return Total;
	}

	FAchievementProgress MeasurePets(const FAchievementSource& Source)
	{
		FAchievementProgress Progress{ 0, 5 };
		for (TActorIterator<ARootPet> Pet(&Source.World); Pet; ++Pet)
		{
			++Progress.Count;
		}
		return Progress;
	}

	FAchievementProgress MeasureFurniture(const FAchievementSource& Source)
	{
		FAchievementProgress Progress{ 0, 50 };
		for (const FRootQuestRecord& Record : Source.GameState.GetQuests()->GetState().Records)
		{
			const URootBuildableData* Data = Cast<URootBuildableData>(Record.Target.Get());
			Progress.Count += Record.Goal == ERootQuestGoal::Build && Data && Data->IsFurniture() ? 1 : 0;
		}
		return Progress;
	}

	FAchievementProgress MeasureSurfaces(const FAchievementSource& Source)
	{
		const ARootCabinInterior* Interior = ARootCabinInterior::Find(&Source.World);
		return MakeAchievementFlag(Interior && Interior->GetSurface(ERootRoomSurface::Wallpaper)
			&& Interior->GetSurface(ERootRoomSurface::Flooring));
	}

	FAchievementProgress MeasureLetters(const FAchievementSource& Source)
	{
		FAchievementProgress Progress{ 0, 10 };
		for (const FRootLetter& Letter : Source.GameState.GetMail()->GetLetters())
		{
			Progress.Count += Letter.bRead ? 1 : 0;
		}
		return Progress;
	}

	FAchievementProgress MeasureResidentsMet(const FAchievementSource& Source)
	{
		const URootAffinityComponent& Affinity = *Source.GameState.GetAffinity();
		FAchievementProgress Progress{ 0, Affinity.GetResidents().Num() };
		for (const URootResidentData* Resident : Affinity.GetResidents())
		{
			Progress.Count += Affinity.FindBond(Resident) ? 1 : 0;
		}
		return Progress;
	}

	FAchievementProgress MeasureBestFriend(const FAchievementSource& Source)
	{
		const URootAffinityComponent& Affinity = *Source.GameState.GetAffinity();
		return MakeAchievementFlag(Affinity.GetResidents().ContainsByPredicate([&Affinity](const URootResidentData* Resident)
		{
			return Resident && Affinity.GetHearts(Resident) >= Resident->GetMaxHearts();
		}));
	}

	FAchievementProgress MeasureFestivals(const FAchievementSource& Source)
	{
		// 축제가 열린 광장에 가면 그 축제의 음악을 들은 것으로 기록됨
		const ERootMusic Festivals[] =
		{
			ERootMusic::FestivalLantern, ERootMusic::FestivalRace, ERootMusic::FestivalHarvest, ERootMusic::FestivalBall
		};
		FAchievementProgress Progress{ 0, UE_ARRAY_COUNT(Festivals) };
		for (const ERootMusic Festival : Festivals)
		{
			const FName MusicName = URootAudioSubsystem::GetMusicName(Festival);
			Progress.Count += Source.GameState.GetQuests()->HasRecord(ERootQuestGoal::HearMusic, MusicName) ? 1 : 0;
		}
		return Progress;
	}

	FAchievementProgress MeasureSecrets(const FAchievementSource& Source)
	{
		const FName Secrets[] =
		{
			RootSecret::StarMerchant, RootSecret::StarFlower, RootSecret::Aurora, RootSecret::ClockworkCat, RootSecret::KeeperShadow
		};
		FAchievementProgress Progress{ 0, UE_ARRAY_COUNT(Secrets) };
		for (const FName Secret : Secrets)
		{
			Progress.Count += Source.GameState.GetQuests()->HasRecord(ERootQuestGoal::SeeSecret, Secret) ? 1 : 0;
		}
		return Progress;
	}

	FAchievementProgress MeasureHouse(const FAchievementSource& Source)
	{
		const ARootCabinInterior* Interior = ARootCabinInterior::Find(&Source.World);
		return MakeAchievementFlag(Interior && Interior->GetStage() > 0 && !Interior->GetNextStage());
	}

	FAchievementProgress MeasureWeapon(const FAchievementSource& Source)
	{
		const URootArmoryComponent& Armory = *Source.Player.GetArmory();
		for (const TPair<TObjectPtr<URootItemData>, int32>& Tier : Armory.GetState().Tiers)
		{
			if (Tier.Key && Tier.Value > 0 && !Armory.GetNextTier(Tier.Key))
			{
				return MakeAchievementFlag(true);
			}
		}
		return MakeAchievementFlag(false);
	}

	FAchievementProgress MeasureRelics(const FAchievementSource& Source)
	{
		const ARootGameMode* GameMode = Source.World.GetAuthGameMode<ARootGameMode>();
		return { Source.GameState.GetExhibits().Num(), GameMode ? GameMode->GetRelics().Num() : 0 };
	}

	FAchievementProgress MeasureFirstPower(const FAchievementSource& Source)
	{
		// 회로 퍼즐도 동력으로 기록되므로 동력선만 확인
		for (const ARootPowerLine* PowerLine : TActorRange<ARootPowerLine>(&Source.World))
		{
			if (Source.GameState.IsPowerRestored(PowerLine->GetPowerId()))
			{
				return MakeAchievementFlag(true);
			}
		}
		return MakeAchievementFlag(false);
	}

	FAchievementProgress MeasureMemories(const FAchievementSource& Source)
	{
		const URootMemoryComponent& Memories = *Source.GameState.GetMemories();
		return { Memories.GetToldCount(), Memories.GetTitan() ? Memories.GetTitan()->Stories.Num() : 0 };
	}

	FAchievementProgress MeasureLuckyCoins(const FAchievementSource& Source)
	{
		return MakeAchievementFlag(Source.Player.GetCoins() == 777);
	}

	FAchievementProgress MeasureScrap(const FAchievementSource& Source)
	{
		FAchievementProgress Progress{ 0, 300 };
		for (const FRootItemStack& Stack : Source.Player.GetInventory()->GetSlots())
		{
			Progress.Count += Stack.Item && Stack.Item->GetFName() == RootScrapItemName ? Stack.Count : 0;
		}
		return Progress;
	}

	FAchievementProgress MeasureScrapGift(const FAchievementSource& Source)
	{
		return MakeAchievementFlag(Source.GameState.GetAffinity()->GetState().Bonds.ContainsByPredicate([](const FRootBond& Bond)
		{
			return Bond.GivenItems.ContainsByPredicate([](const URootItemData* Item) { return Item && Item->GetFName() == RootScrapItemName; });
		}));
	}

	FAchievementProgress MeasureAwake(const FAchievementSource& Source)
	{
		return MakeAchievementFlag(FMath::FloorToInt32(Source.GameState.GetMinuteOfDay()) == 3 * 60 + 33);
	}

	TArray<FRootAchievement> MakeAchievements()
	{
		using EGroup = ERootAchievementGroup;
		using EGoal = ERootQuestGoal;

		return {
			{ TEXT("FIRST_HARVEST"), EGroup::Farm, LOCTEXT("FirstHarvest", "첫 수확"),
				LOCTEXT("FirstHarvestDetail", "작물을 처음 거두기"), TEXT("Crop_Gear"), CountGoal(EGoal::Harvest, 1) },
			{ TEXT("HARVEST_300"), EGroup::Farm, LOCTEXT("Harvest300", "풍년"),
				LOCTEXT("Harvest300Detail", "작물 300개 거두기"), TEXT("Festival_GiantPumpkin"), CountGoal(EGoal::Harvest, 300) },
			{ TEXT("CROP_KINDS_6"), EGroup::Record, LOCTEXT("CropKinds", "골고루 심는 농부"),
				LOCTEXT("CropKindsDetail", "서로 다른 작물 6종 거두기"), TEXT("Crop_Tomato"),
				[](const FAchievementSource& Source) { return FAchievementProgress{ Source.GameState.GetQuests()->CountKinds(EGoal::Harvest), 6 }; } },
			{ TEXT("BUILD_20"), EGroup::Farm, LOCTEXT("Build20", "농장 설계자"),
				LOCTEXT("Build20Detail", "시설과 가구 20개 놓기"), TEXT("Garden_Windmill"), CountGoal(EGoal::Build, 20) },
			{ TEXT("HOUSE_FULL"), EGroup::Farm, LOCTEXT("House", "넓어진 보금자리"),
				LOCTEXT("HouseDetail", "오두막을 끝까지 넓히기"), TEXT("CabinUpgrade"), MeasureHouse },
			{ TEXT("COINS_10000"), EGroup::Record, LOCTEXT("Coins", "톱니 부자"),
				LOCTEXT("CoinsDetail", "10,000코인 모으기"), TEXT("Coin"),
				[](const FAchievementSource& Source) { return FAchievementProgress{ Source.Player.GetCoins(), 10000 }; } },
			{ TEXT("PET_EVOLVE"), EGroup::Farm, LOCTEXT("PetEvolve", "무럭무럭"),
				LOCTEXT("PetEvolveDetail", "펫을 처음 진화시키기"), TEXT("Egg_Electric"), CountGoal(EGoal::EvolvePet, 1) },
			{ TEXT("PET_TEAM"), EGroup::Farm, LOCTEXT("PetTeam", "넷이서 나란히"),
				LOCTEXT("PetTeamDetail", "펫 세 마리와 함께 다니기"), TEXT("Egg_Gold"),
				[](const FAchievementSource& Source) { return FAchievementProgress{ ARootPet::GetFollowing(&Source.World).Num(), ARootPet::MaxFollowing }; } },
			{ TEXT("WATER_300"), EGroup::Farm, LOCTEXT("Water300", "기름칠의 달인"),
				LOCTEXT("Water300Detail", "작물에 윤활유를 300번 주기"), TEXT("Item_Coolant"),
				CountGoal(EGoal::Water, 300) },
			{ TEXT("MUTANT"), EGroup::Farm, LOCTEXT("Mutant", "이게 왜 여기서 나와"),
				LOCTEXT("MutantDetail", "희귀 변이 작물 거두기"), TEXT("Garden_Sunflower"),
				CountDeed(RootDeed::MutantHarvest, 1) },
			{ TEXT("HARVEST_DAY_50"), EGroup::Farm, LOCTEXT("HarvestDay50", "허리 펼 틈이 없다"),
				LOCTEXT("HarvestDay50Detail", "하루에 작물 50개 거두기"), TEXT("Garden_Barrow"),
				CountInOneDay(RootDeed::Harvest, 50) },
			{ TEXT("WEATHER_ALL"), EGroup::Farm, LOCTEXT("WeatherAll", "산전수전 날씨전"),
				LOCTEXT("WeatherAllDetail", "일곱 가지 날씨를 모두 겪기"), TEXT("Garden_Weathervane"),
				CountDeedKinds(RootDeed::SeeWeather, 7) },
			{ TEXT("HARVEST_WEATHERS"), EGroup::Farm, LOCTEXT("HarvestWeathers", "날씨 탓은 안 해요"),
				LOCTEXT("HarvestWeathersDetail", "서로 다른 다섯 날씨에 수확하기"), TEXT("Garden_Parasol"),
				CountDeedKinds(RootDeed::Harvest, 5) },
			{ TEXT("GALE_HARVEST"), EGroup::Farm, LOCTEXT("GaleHarvest", "바람과 함께 거두다"),
				LOCTEXT("GaleHarvestDetail", "강풍 부는 날에 수확하기"), TEXT("Build_WindTurbine"),
				[](const FAchievementSource& Source) { return MakeAchievementFlag(URootAchievements::Get(Source.World).HasDeedKind(RootDeed::Harvest, TEXT("DA_Weather_Gale"))); } },
			{ TEXT("METEOR_SHARD"), EGroup::Farm, LOCTEXT("MeteorShard", "별을 줍다"),
				LOCTEXT("MeteorShardDetail", "농장에 떨어진 운석 캐기"), TEXT("Item_MeteorShard"),
				[](const FAchievementSource& Source) { return MakeAchievementFlag(CountRecordTargets(Source, EGoal::Mine, TEXT("DA_Item_MeteorShard")) > 0); } },
			{ TEXT("HATCH_1"), EGroup::Farm, LOCTEXT("Hatch1", "삐약 대신 삐빅"),
				LOCTEXT("Hatch1Detail", "알에서 펫 깨우기"), TEXT("Egg_Can"),
				CountDeed(RootDeed::Hatch, 1) },
			{ TEXT("PET_ELEMENTS_3"), EGroup::Farm, LOCTEXT("PetElements3", "속성 연구가"),
				LOCTEXT("PetElements3Detail", "서로 다른 세 속성으로 진화시키기"), TEXT("Egg_Fire"),
				CountGoalKinds(EGoal::EvolvePet, 3) },
			{ TEXT("PETS_5"), EGroup::Farm, LOCTEXT("Pets5", "대가족"),
				LOCTEXT("Pets5Detail", "펫 다섯 마리와 함께 살기"), TEXT("Garden_Kennel"),
				MeasurePets },
			{ TEXT("FURNITURE_50"), EGroup::Farm, LOCTEXT("Furniture50", "집 꾸미기 중독"),
				LOCTEXT("Furniture50Detail", "서로 다른 가구 50종 놓기"), TEXT("Home_Sofa"),
				MeasureFurniture },
			{ TEXT("SURFACES"), EGroup::Farm, LOCTEXT("Surfaces", "새집 냄새"),
				LOCTEXT("SurfacesDetail", "벽지와 바닥을 모두 새로 바르기"), TEXT("Home_PaperFlower"),
				MeasureSurfaces },
			{ TEXT("TREES_10"), EGroup::Farm, LOCTEXT("Trees10", "숲을 이루다"),
				LOCTEXT("Trees10Detail", "서로 다른 나무 10종 심기"), TEXT("Tree_GearOak"),
				[](const FAchievementSource& Source) { return FAchievementProgress{ CountRecordTargets(Source, EGoal::Build, TEXT("DA_Tree_")), 10 }; } },

			{ TEXT("MINE_200"), EGroup::Explore, LOCTEXT("Mine200", "광맥을 찾아서"),
				LOCTEXT("Mine200Detail", "광석 200개 캐기"), TEXT("Item_Quartz"), CountGoal(EGoal::Mine, 200) },
			{ TEXT("DEFEAT_50"), EGroup::Explore, LOCTEXT("Defeat50", "기생충 청소"),
				LOCTEXT("Defeat50Detail", "기생충 50마리 쓰러뜨리기"), TEXT("Item_PlasmaCutter"), CountGoal(EGoal::DefeatEnemy, 50) },
			{ TEXT("BOSS_BOILER"), EGroup::Explore, LOCTEXT("Boss", "식은 보일러"),
				LOCTEXT("BossDetail", "폭주한 보일러 쓰러뜨리기"), TEXT("Home_Stove"),
				[](const FAchievementSource& Source)
				{
					return MakeAchievementFlag(Source.GameState.GetQuests()->HasRecord(EGoal::DefeatEnemy, ARootBoilerBoss::RecordName));
				} },
			{ TEXT("WEAPON_MAX"), EGroup::Explore, LOCTEXT("Weapon", "마지막 담금질"),
				LOCTEXT("WeaponDetail", "무기 하나를 끝까지 강화하기"), TEXT("Item_Ingot"), MeasureWeapon },
			{ TEXT("LEVEL_10"), EGroup::Record, LOCTEXT("Level10", "노련한 관리인"),
				LOCTEXT("Level10Detail", "레벨 10 되기"), TEXT("HeadGoggles"),
				[](const FAchievementSource& Source) { return FAchievementProgress{ Source.Player.GetSkills()->GetState().Level, 10 }; } },
			{ TEXT("RELIC_ALL"), EGroup::Record, LOCTEXT("Relics", "박물관의 자랑"),
				LOCTEXT("RelicsDetail", "유물을 모두 전시하기"), TEXT("Relic_Armillary"), MeasureRelics },
			{ TEXT("MINE_1000"), EGroup::Explore, LOCTEXT("Mine1000", "거신의 치석 제거"),
				LOCTEXT("Mine1000Detail", "광석 1,000개 캐기"), TEXT("Item_Coal"),
				CountGoal(EGoal::Mine, 1000) },
			{ TEXT("MINE_DAY_50"), EGroup::Explore, LOCTEXT("MineDay50", "오늘은 광부"),
				LOCTEXT("MineDay50Detail", "하루에 광석 50개 캐기"), TEXT("Garden_Minecart"),
				CountInOneDay(RootDeed::Mine, 50) },
			{ TEXT("PORTAL_30"), EGroup::Explore, LOCTEXT("Portal30", "출퇴근"),
				LOCTEXT("Portal30Detail", "포털을 30번 지나기"), TEXT("Home_Clock"),
				CountGoal(EGoal::UsePortal, 30) },
			{ TEXT("CHEST_10"), EGroup::Explore, LOCTEXT("Chest10", "보물 냄새"),
				LOCTEXT("Chest10Detail", "보물 상자 10개 열기"), TEXT("Item_TreasureChest"),
				CountDeed(RootDeed::OpenChest, 10) },
			{ TEXT("DEFEAT_300"), EGroup::Explore, LOCTEXT("Defeat300", "완벽한 방역"),
				LOCTEXT("Defeat300Detail", "기생충 300마리 쓰러뜨리기"), TEXT("Item_GearAxe"),
				CountGoal(EGoal::DefeatEnemy, 300) },
			{ TEXT("WEAPON_KINDS_5"), EGroup::Explore, LOCTEXT("WeaponKinds5", "골라 쓰는 재미"),
				LOCTEXT("WeaponKinds5Detail", "서로 다른 무기 다섯 가지로 적 쓰러뜨리기"), TEXT("Item_VoltSpear"),
				CountDeedKinds(RootDeed::WeaponDefeat, 5) },
			{ TEXT("BOSS_NO_HIT"), EGroup::Explore, LOCTEXT("BossNoHit", "흠집 하나 없이"),
				LOCTEXT("BossNoHitDetail", "한 대도 맞지 않고 폭주한 보일러 쓰러뜨리기"), TEXT("Diamond"),
				CountDeed(RootDeed::FlawlessBoss, 1) },
			{ TEXT("BOSS_NO_DASH"), EGroup::Explore, LOCTEXT("BossNoDash", "뛰지 않는 관리인"),
				LOCTEXT("BossNoDashDetail", "대시하지 않고 폭주한 보일러 쓰러뜨리기"), TEXT("F_KeeperBoots"),
				CountDeed(RootDeed::DashlessBoss, 1) },

			{ TEXT("FIRST_SAIL"), EGroup::Plaza, LOCTEXT("Sail", "하늘을 건너"),
				LOCTEXT("SailDetail", "배를 타고 처음 광장에 가기"), TEXT("Garden_Balloon"), CountGoal(EGoal::Sail, 1) },
			{ TEXT("MEET_ALL"), EGroup::Plaza, LOCTEXT("MeetAll", "모두 반가워요"),
				LOCTEXT("MeetAllDetail", "광장 주민 모두와 인사하기"), TEXT("HeadTopHat"), MeasureResidentsMet },
			{ TEXT("BEST_FRIEND"), EGroup::Plaza, LOCTEXT("BestFriend", "단짝"),
				LOCTEXT("BestFriendDetail", "한 주민의 하트를 모두 채우기"), TEXT("Heart"), MeasureBestFriend },
			{ TEXT("PARTNER"), EGroup::Plaza, LOCTEXT("Partner", "태엽 반지"),
				LOCTEXT("PartnerDetail", "주민과 연인 되기"), TEXT("Ring"),
				[](const FAchievementSource& Source) { return MakeAchievementFlag(Source.GameState.GetAffinity()->GetPartner() != nullptr); } },
			{ TEXT("COMMISSION_10"), EGroup::Plaza, LOCTEXT("Commission10", "믿음직한 일꾼"),
				LOCTEXT("Commission10Detail", "의뢰 10건 보내기"), TEXT("Commission"), CountGoal(EGoal::DeliverCommission, 10) },
			{ TEXT("FESTIVAL_ALL"), EGroup::Plaza, LOCTEXT("Festivals", "축제 단골"),
				LOCTEXT("FestivalsDetail", "네 가지 축제에 모두 가 보기"), TEXT("Festival_SkyLantern"), MeasureFestivals },
			{ TEXT("BUILDINGS_5"), EGroup::Plaza, LOCTEXT("Buildings5", "실례합니다"),
				LOCTEXT("Buildings5Detail", "광장의 건물 다섯 곳에 들어가 보기"), TEXT("Garden_SignPost"),
				CountGoalKinds(EGoal::EnterBuilding, 5) },
			{ TEXT("SHOP_30"), EGroup::Plaza, LOCTEXT("Shop30", "늘 사던 걸로"),
				LOCTEXT("Shop30Detail", "광장의 가게에서 30번 사기"), TEXT("Garden_Crates"),
				CountGoal(EGoal::BuyAtShop, 30) },
			{ TEXT("COMMISSION_DAY_3"), EGroup::Plaza, LOCTEXT("CommissionDay3", "총알 배송"),
				LOCTEXT("CommissionDay3Detail", "하루에 의뢰 3건 보내기"), TEXT("Garden_Birdhouse"),
				CountInOneDay(RootDeed::Commission, 3) },
			{ TEXT("FRIENDS_5"), EGroup::Plaza, LOCTEXT("Friends5", "마당발"),
				LOCTEXT("Friends5Detail", "하트가 네 칸 이상인 주민 다섯 명 만들기"), TEXT("Bouquet"),
				[](const FAchievementSource& Source) { return FAchievementProgress{ Source.GameState.GetAffinity()->CountFriends(4), 5 }; } },
			{ TEXT("STORIES_10"), EGroup::Plaza, LOCTEXT("Stories10", "이야기 들어주는 사람"),
				LOCTEXT("Stories10Detail", "주민들의 이야기 10편 보기"), TEXT("Home_Armchair"),
				[](const FAchievementSource& Source) { return FAchievementProgress{ SumBonds(Source, &FRootBond::SeenStories), 10 }; } },
			{ TEXT("FAVORS_10"), EGroup::Plaza, LOCTEXT("Favors10", "거절을 못 해서"),
				LOCTEXT("Favors10Detail", "주민들의 부탁 10번 들어주기"), TEXT("Home_ToolBox"),
				[](const FAchievementSource& Source) { return FAchievementProgress{ SumBonds(Source, &FRootBond::FinishedFavors), 10 }; } },
			{ TEXT("RACE_WIN"), EGroup::Plaza, LOCTEXT("RaceWin", "태엽 좀 감아 봤군요"),
				LOCTEXT("RaceWinDetail", "태엽 경주에서 내가 감은 선수가 1등 하기"), TEXT("Garden_Carousel"),
				CountDeed(RootDeed::RaceWin, 1) },
			{ TEXT("CONTEST_WIN"), EGroup::Plaza, LOCTEXT("ContestWin", "올해의 농부"),
				LOCTEXT("ContestWinDetail", "수확 대회에서 1등 하기"), TEXT("Garden_Pumpkins"),
				CountDeed(RootDeed::ContestWin, 1) },
			{ TEXT("DANCE"), EGroup::Plaza, LOCTEXT("Dance", "발은 안 밟았어요"),
				LOCTEXT("DanceDetail", "무도회에서 주민과 춤추기"), TEXT("Festival_MusicBox"),
				CountDeed(RootDeed::Dance, 1) },
			{ TEXT("WISH"), EGroup::Plaza, LOCTEXT("Wish", "비밀 소원"),
				LOCTEXT("WishDetail", "등불 축제에서 소원 등 날리기"), TEXT("Festival_LotusLamp"),
				CountDeed(RootDeed::Wish, 1) },
			{ TEXT("PIANO"), EGroup::Plaza, LOCTEXT("Piano", "첫 연주회"),
				LOCTEXT("PianoDetail", "피아노 연주하기"), TEXT("Home_MusicChair"),
				CountDeed(RootDeed::PlayPiano, 1) },
			{ TEXT("TEA"), EGroup::Plaza, LOCTEXT("Tea", "차 한잔의 여유"),
				LOCTEXT("TeaDetail", "찻집의 차 마시기"), TEXT("Home_TeaSet"),
				[](const FAchievementSource& Source) { return MakeAchievementFlag(Source.Player.GetLeisure()->GetState().TeaDay > 0); } },
			{ TEXT("RADIO"), EGroup::Plaza, LOCTEXT("Radio", "들리나요?"),
				LOCTEXT("RadioDetail", "라디오에서 또렷한 신호 찾기"), TEXT("Home_Radio"),
				CountDeed(RootDeed::FindSignal, 1) },
			{ TEXT("LEISURE_8"), EGroup::Plaza, LOCTEXT("Leisure8", "오늘은 쉬는 날"),
				LOCTEXT("Leisure8Detail", "서로 다른 놀거리 여덟 가지 해 보기"), TEXT("Garden_Hammock"),
				[](const FAchievementSource& Source) { return FAchievementProgress{ Source.Player.GetLeisure()->GetState().DoneDays.Num(), 8 }; } },

			{ TEXT("FIRST_POWER"), EGroup::Titan, LOCTEXT("FirstPower", "다시 켜진 불"),
				LOCTEXT("FirstPowerDetail", "동력선을 처음 고치기"), TEXT("Item_HighVoltage"), MeasureFirstPower },
			{ TEXT("TITAN_AWAKE"), EGroup::Titan, LOCTEXT("TitanAwake", "눈을 뜬 거신"),
				LOCTEXT("TitanAwakeDetail", "동력선을 모두 고쳐 거신 깨우기"), TEXT("Garden_TitanStatue"),
				[](const FAchievementSource& Source) { return MakeAchievementFlag(Source.GameState.GetMemories()->IsAwake()); } },
			{ TEXT("MEMORY_ALL"), EGroup::Titan, LOCTEXT("Memories", "되찾은 기억"),
				LOCTEXT("MemoriesDetail", "거신의 기억을 모두 되찾기"), TEXT("F_MemoryLamp"), MeasureMemories },
			{ TEXT("SECRET_ALL"), EGroup::Titan, LOCTEXT("Secrets", "비밀을 아는 사람"),
				LOCTEXT("SecretsDetail", "숨은 이야기를 모두 보기"), TEXT("Relic_Eye"), MeasureSecrets },
			{ TEXT("MEMORY_1"), EGroup::Titan, LOCTEXT("Memory1", "첫 번째 기억"),
				LOCTEXT("Memory1Detail", "거신의 기억을 처음 되찾기"), TEXT("F_TitanDoll"),
				[](const FAchievementSource& Source) { return FAchievementProgress{ Source.GameState.GetMemories()->GetToldCount(), 1 }; } },
			{ TEXT("SECRET_AURORA"), EGroup::Titan, LOCTEXT("SecretAurora", "하늘의 커튼"),
				LOCTEXT("SecretAuroraDetail", "오로라 보기"), TEXT("Home_Telescope"),
				MeetSecret(RootSecret::Aurora) },
			{ TEXT("SECRET_MERCHANT"), EGroup::Titan, LOCTEXT("SecretMerchant", "별에서 온 상인"),
				LOCTEXT("SecretMerchantDetail", "별 상인 만나기"), TEXT("Crop_Starflower"),
				MeetSecret(RootSecret::StarMerchant) },
			{ TEXT("SECRET_SHADOW"), EGroup::Titan, LOCTEXT("SecretShadow", "먼저 다녀간 사람"),
				LOCTEXT("SecretShadowDetail", "안개 속에서 첫 관리인의 그림자 만나기"), TEXT("KeeperLantern"),
				MeetSecret(RootSecret::KeeperShadow) },
			{ TEXT("SECRET_CAT"), EGroup::Titan, LOCTEXT("SecretCat", "태엽으로 가는 고양이"),
				LOCTEXT("SecretCatDetail", "태엽 고양이 만나기"), TEXT("Egg_ClockworkCat"),
				MeetSecret(RootSecret::ClockworkCat) },

			{ TEXT("MINERAL_KINDS_5"), EGroup::Record, LOCTEXT("MineralKinds5", "돌 구경"),
				LOCTEXT("MineralKinds5Detail", "서로 다른 광석 5종 캐기"), TEXT("Garden_Crystals"),
				CountGoalKinds(EGoal::Mine, 5) },
			{ TEXT("SELL_KINDS_20"), EGroup::Record, LOCTEXT("SellKinds20", "뭐든 팝니다"),
				LOCTEXT("SellKinds20Detail", "서로 다른 물건 20종 팔기"), TEXT("Garden_Cart"),
				CountGoalKinds(EGoal::Sell, 20) },
			{ TEXT("COLLECTION_ALL"), EGroup::Record, LOCTEXT("CollectionAll", "살아 있는 백과사전"),
				LOCTEXT("CollectionAllDetail", "도감을 모두 채우기"), TEXT("Home_Bookshelf"),
				[](const FAchievementSource& Source)
				{
					const FRootCollectionProgress Progress = Source.Player.GetCollection()->Count();
					return FAchievementProgress{ Progress.Count, Progress.Total };
				} },
			{ TEXT("SELL_500"), EGroup::Record, LOCTEXT("Sell500", "큰손"),
				LOCTEXT("Sell500Detail", "물건 500개 팔기"), TEXT("Home_Drawer"),
				CountGoal(EGoal::Sell, 500) },
			{ TEXT("EARN_DAY_5000"), EGroup::Record, LOCTEXT("EarnDay5000", "대박 난 날"),
				LOCTEXT("EarnDay5000Detail", "하루에 5,000코인 벌기"), TEXT("HeadCrown"),
				CountInOneDay(RootDeed::EarnCoins, 5000) },
			{ TEXT("RARE_BUY"), EGroup::Record, LOCTEXT("RareBuy", "안목 있는 손님"),
				LOCTEXT("RareBuyDetail", "비행선 상점에서 희귀한 상품 사기"), TEXT("Item_Key"),
				[](const FAchievementSource& Source) { return MakeAchievementFlag(Source.GameState.GetRareBoughtDay() > 0); } },
			{ TEXT("LETTERS_10"), EGroup::Record, LOCTEXT("Letters10", "답장은 못 해도"),
				LOCTEXT("Letters10Detail", "편지 10통 읽기"), TEXT("Garden_Mailbox"),
				MeasureLetters },
			{ TEXT("DAY_30"), EGroup::Record, LOCTEXT("Day30", "한 달 살기"),
				LOCTEXT("Day30Detail", "30일째 맞이하기"), TEXT("Home_Lantern"),
				[](const FAchievementSource& Source) { return FAchievementProgress{ Source.GameState.GetCurrentDay(), 30 }; } },
			{ TEXT("DAY_100"), EGroup::Record, LOCTEXT("Day100", "백일 잔치"),
				LOCTEXT("Day100Detail", "100일째 맞이하기"), TEXT("HeadFlowers"),
				[](const FAchievementSource& Source) { return FAchievementProgress{ Source.GameState.GetCurrentDay(), 100 }; } },
			{ TEXT("DAY_365"), EGroup::Record, LOCTEXT("Day365", "거신과 한 바퀴"),
				LOCTEXT("Day365Detail", "365일째 맞이하기"), TEXT("Home_Globe"),
				[](const FAchievementSource& Source) { return FAchievementProgress{ Source.GameState.GetCurrentDay(), 365 }; } },
			{ TEXT("SLEEP_50"), EGroup::Record, LOCTEXT("Sleep50", "잠이 보약"),
				LOCTEXT("Sleep50Detail", "50번 잠들기"), TEXT("Home_Bed"),
				CountGoal(EGoal::Sleep, 50) },

			{ TEXT("REBOOT_1"), EGroup::Malfunction, LOCTEXT("Reboot1", "껐다 켜면 됩니다"),
				LOCTEXT("Reboot1Detail", "처음으로 쓰러져 재부팅하기"), TEXT("Item_RepairKit"), CountDeed(RootDeed::Defeated, 1) },
			{ TEXT("REBOOT_10"), EGroup::Malfunction, LOCTEXT("Reboot10", "재부팅 전문가"),
				LOCTEXT("Reboot10Detail", "열 번 쓰러지기"), TEXT("Item_BatteryPack"), CountDeed(RootDeed::Defeated, 10) },
			{ TEXT("REBOOT_BROKE"), EGroup::Malfunction, LOCTEXT("RebootBroke", "털어도 먼지뿐"),
				LOCTEXT("RebootBrokeDetail", "한 푼도 없을 때 쓰러지기"), TEXT("Garden_Scarecrow"), CountDeed(RootDeed::DefeatedBroke, 1) },
			{ TEXT("COINS_0"), EGroup::Malfunction, LOCTEXT("Coins0", "텅 빈 주머니"),
				LOCTEXT("Coins0Detail", "가진 코인을 딱 0까지 다 쓰기"), TEXT("Item_BagUpgrade"), CountDeed(RootDeed::SpentAll, 1) },
			{ TEXT("COINS_777"), EGroup::Malfunction, LOCTEXT("Coins777", "럭키 세븐"),
				LOCTEXT("Coins777Detail", "딱 777코인 가지고 있기"), TEXT("Home_Arcade"), MeasureLuckyCoins },
			{ TEXT("SCRAP_300"), EGroup::Malfunction, LOCTEXT("Scrap300", "버리긴 아까워서"),
				LOCTEXT("Scrap300Detail", "가방에 고철 300개 모아 두기"), TEXT("Garden_ScrapSnow"), MeasureScrap },
			{ TEXT("THROW_100"), EGroup::Malfunction, LOCTEXT("Throw100", "미니멀리스트"),
				LOCTEXT("Throw100Detail", "휴지통에 물건 100개 버리기"), TEXT("Trash"), CountDeed(RootDeed::ThrowAway, 100) },
			{ TEXT("DEMOLISH_30"), EGroup::Malfunction, LOCTEXT("Demolish30", "이 산이 아닌가 봐"),
				LOCTEXT("Demolish30Detail", "지은 것을 30번 철거하기"), TEXT("Item_SteamHammer"), CountDeed(RootDeed::Demolish, 30) },
			{ TEXT("RUSTY_HARVEST"), EGroup::Malfunction, LOCTEXT("RustyHarvest", "녹 맛 채소"),
				LOCTEXT("RustyHarvestDetail", "녹슨 작물 거두기"), TEXT("Item_Coating"), CountDeed(RootDeed::RustyHarvest, 1) },
			{ TEXT("DYE_PET_10"), EGroup::Malfunction, LOCTEXT("DyePet10", "변덕쟁이 미용사"),
				LOCTEXT("DyePet10Detail", "펫을 열 번 칠하기"), TEXT("Item_DyePink"), CountDeed(RootDeed::DyePet, 10) },
			{ TEXT("CALL_PETS_50"), EGroup::Malfunction, LOCTEXT("CallPets50", "그냥 불러 봤어"),
				LOCTEXT("CallPets50Detail", "펫을 50번 부르기"), TEXT("Garden_Phone"), CountDeed(RootDeed::CallPets, 50) },
			{ TEXT("JUMP_500"), EGroup::Malfunction, LOCTEXT("Jump500", "땅이 뜨거워요"),
				LOCTEXT("Jump500Detail", "500번 뛰기"), TEXT("Flora_SpringTulip"), CountDeed(RootDeed::Jump, 500) },
			{ TEXT("FAILED_DASH_20"), EGroup::Malfunction, LOCTEXT("FailedDash20", "마음만은 대시"),
				LOCTEXT("FailedDash20Detail", "배터리가 모자란데 대시하려고 20번 하기"), TEXT("Festival_ToyTurtle"), CountDeed(RootDeed::FailedDash, 20) },
			{ TEXT("LASER_20"), EGroup::Malfunction, LOCTEXT("Laser20", "레이저 미용실"),
				LOCTEXT("Laser20Detail", "레이저 함정에 20번 맞기"), TEXT("Egg_Laser"), CountDeed(RootDeed::LaserHit, 20) },
			{ TEXT("LAVA_DIP"), EGroup::Malfunction, LOCTEXT("LavaDip", "온천인 줄 알았어요"),
				LOCTEXT("LavaDipDetail", "용암에 빠지기"), TEXT("Home_Bathtub"), CountDeed(RootDeed::LavaDip, 1) },
			{ TEXT("DAY_NAP_5"), EGroup::Malfunction, LOCTEXT("DayNap5", "해는 중천인데"),
				LOCTEXT("DayNap5Detail", "대낮에 다섯 번 잠들기"), TEXT("Garden_Sunbed"), CountDeed(RootDeed::DayNap, 5) },
			{ TEXT("AWAKE_333"), EGroup::Malfunction, LOCTEXT("Awake333", "새벽 3시 33분"),
				LOCTEXT("Awake333Detail", "새벽 3시 33분에 깨어 있기"), TEXT("Home_CuckooClock"), MeasureAwake },
			{ TEXT("LONG_SIT"), EGroup::Malfunction, LOCTEXT("LongSit", "의자와 한 몸"),
				LOCTEXT("LongSitDetail", "5분 동안 앉아 있다가 일어나기"), TEXT("Home_RockingChair"), CountDeed(RootDeed::LongSit, 1) },
			{ TEXT("NIGHT_PIANO"), EGroup::Malfunction, LOCTEXT("NightPiano", "층간 소음"),
				LOCTEXT("NightPianoDetail", "해가 진 뒤에 피아노 치기"), TEXT("Home_Pianola"), CountDeed(RootDeed::NightPiano, 1) },
			{ TEXT("JOKER_5"), EGroup::Malfunction, LOCTEXT("Joker5", "꽝 수집가"),
				LOCTEXT("Joker5Detail", "카드 뽑기에서 꽝을 다섯 번 뽑기"), TEXT("Home_ChessTable"), CountDeed(RootDeed::DrawJoker, 5) },
			{ TEXT("LAST_PLACE"), EGroup::Malfunction, LOCTEXT("LastPlace", "꼴찌도 완주"),
				LOCTEXT("LastPlaceDetail", "태엽 경주에서 내가 감은 선수가 꼴찌 하기"), TEXT("Home_RockingHorse"), CountDeed(RootDeed::LastPlace, 1) },
			{ TEXT("BAD_GIFT_10"), EGroup::Malfunction, LOCTEXT("BadGift10", "성의는 성의"),
				LOCTEXT("BadGift10Detail", "싫어하는 선물을 열 번 주기"), TEXT("Festival_ToyDuck"), CountDeed(RootDeed::BadGift, 10) },
			{ TEXT("SCRAP_GIFT"), EGroup::Malfunction, LOCTEXT("ScrapGift", "고철도 마음이니까"),
				LOCTEXT("ScrapGiftDetail", "주민에게 고철 선물하기"), TEXT("Item_Scrap"), MeasureScrapGift },
			{ TEXT("TREAT_30"), EGroup::Malfunction, LOCTEXT("Treat30", "먹으러 왔습니다"),
				LOCTEXT("Treat30Detail", "가게의 간식을 30번 먹고 마시기"), TEXT("Home_CakeStand"), CountDeed(RootDeed::EatTreat, 30) },
			{ TEXT("MIRROR_30"), EGroup::Malfunction, LOCTEXT("Mirror30", "거울아 거울아"),
				LOCTEXT("Mirror30Detail", "거울을 30번 보기"), TEXT("Home_WallMirror"), CountDeed(RootDeed::LookInMirror, 30) },
			{ TEXT("READ_30"), EGroup::Malfunction, LOCTEXT("Read30", "도전과제 도전과제"),
				LOCTEXT("Read30Detail", "도전과제 탭을 30번 열어 보기"), TEXT("Festival_Trophy"), CountDeed(RootDeed::ReadAchievements, 30) }
		};
	}
}

URootAchievements::URootAchievements()
{
	for (const FRootAchievement& Achievement : GetAll())
	{
		const FString Path = FString::Printf(TEXT("/Game/Root/Art/Icons/T_Icon_%s.T_Icon_%s"), Achievement.IconName, Achievement.IconName);
		Icons.Add(Achievement.Id, ConstructorHelpers::FObjectFinderOptional<UTexture2D>(*Path).Get());
	}
}

URootAchievements& URootAchievements::Get(const UObject& WorldContext)
{
	const UWorld* World = GEngine->GetWorldFromContextObjectChecked(&WorldContext);
	return *World->GetGameInstance()->GetSubsystem<URootAchievements>();
}

const TArray<FRootAchievement>& URootAchievements::GetAll()
{
	static const TArray<FRootAchievement> Achievements = MakeAchievements();
	return Achievements;
}

FText URootAchievements::GetGroupName(ERootAchievementGroup Group)
{
	switch (Group)
	{
	case ERootAchievementGroup::Farm:
		return LOCTEXT("FarmGroup", "농장");
	case ERootAchievementGroup::Explore:
		return LOCTEXT("ExploreGroup", "탐험");
	case ERootAchievementGroup::Plaza:
		return LOCTEXT("PlazaGroup", "광장");
	case ERootAchievementGroup::Titan:
		return LOCTEXT("TitanGroup", "거신");
	case ERootAchievementGroup::Record:
		return LOCTEXT("RecordGroup", "기록");
	case ERootAchievementGroup::Malfunction:
		return LOCTEXT("MalfunctionGroup", "오작동 보고서");
	default:
		return FText::GetEmpty();
	}
}

void URootAchievements::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (UGameplayStatics::DoesSaveGameExist(RootAchievementSlot, RootAchievementUserIndex))
	{
		Save = Cast<URootAchievementSave>(UGameplayStatics::LoadGameFromSlot(RootAchievementSlot, RootAchievementUserIndex));
		if (!Save)
		{
			UE_LOG(LogRootAchievements, Error, TEXT("Cannot read %s. Achievements start over."), RootAchievementSlot);
		}
	}
	if (!Save)
	{
		Save = NewObject<URootAchievementSave>(this);
	}
}

void URootAchievements::Deinitialize()
{
	if (bDeedsChanged)
	{
		Store();
	}
	Super::Deinitialize();
}

void URootAchievements::Report(const UObject& WorldContext, FName Deed, int32 Count, FName Kind)
{
	URootAchievements& Achievements = Get(WorldContext);
	FRootDeedRecord& Record = Achievements.Save->Deeds.FindOrAdd(Deed);
	Record.Count += Count;
	if (!Kind.IsNone())
	{
		Record.Kinds.AddUnique(Kind);
	}

	const ARootGameState* RootGameState = WorldContext.GetWorld()->GetGameState<ARootGameState>();
	const int32 Today = RootGameState ? RootGameState->GetCurrentDay() : 0;
	Record.DayCount = Record.Day == Today ? Record.DayCount + Count : Count;
	Record.Day = Today;
	Record.BestDayCount = FMath::Max(Record.BestDayCount, Record.DayCount);
	Achievements.bDeedsChanged = true;
}

int32 URootAchievements::GetDeedCount(FName Deed) const
{
	const FRootDeedRecord* Record = FindDeed(Deed);
	return Record ? Record->Count : 0;
}

bool URootAchievements::HasDeedKind(FName Deed, FName Kind) const
{
	const FRootDeedRecord* Record = FindDeed(Deed);
	return Record && Record->Kinds.Contains(Kind);
}

FRootAchievementProgress URootAchievements::CountUnlocked() const
{
	FRootAchievementProgress Total{ 0, 0 };
	for (int32 GroupIndex = 0; GroupIndex < static_cast<int32>(ERootAchievementGroup::Count); ++GroupIndex)
	{
		const FRootAchievementProgress Progress = CountUnlocked(static_cast<ERootAchievementGroup>(GroupIndex));
		Total.Count += Progress.Count;
		Total.Goal += Progress.Goal;
	}
	return Total;
}

FRootAchievementProgress URootAchievements::CountUnlocked(ERootAchievementGroup Group) const
{
	// 나중에 목록에서 뺀 도전과제가 파일에 남아 있어도 세지 않음
	FRootAchievementProgress Progress{ 0, 0 };
	for (const FRootAchievement& Achievement : GetAll())
	{
		if (Achievement.Group == Group)
		{
			++Progress.Goal;
			Progress.Count += IsUnlocked(Achievement.Id) ? 1 : 0;
		}
	}
	return Progress;
}

FRootAchievementProgress URootAchievements::Measure(const FRootAchievement& Achievement, const ARootPlayerController& Player) const
{
	const UWorld* World = Player.GetWorld();
	const ARootGameState* RootGameState = World->GetGameState<ARootGameState>();
	const ARootPlayerState* RootPlayerState = Player.GetPlayerState<ARootPlayerState>();
	if (!RootGameState || !RootPlayerState)
	{
		return { 0, 0 };
	}
	return Achievement.Measure({ *World, *RootGameState, *RootPlayerState });
}

TArray<const FRootAchievement*> URootAchievements::Update(const ARootPlayerController& Player)
{
	TArray<const FRootAchievement*> Unlocked;
	for (const FRootAchievement& Achievement : GetAll())
	{
		if (!IsUnlocked(Achievement.Id) && Measure(Achievement, Player).IsComplete())
		{
			Save->Unlocked.Add(Achievement.Id, FDateTime::UtcNow());
			Unlocked.Add(&Achievement);
		}
	}

	if (!Unlocked.IsEmpty() || (bDeedsChanged && FPlatformTime::Seconds() - LastStoreTime > RootDeedStoreInterval))
	{
		Store();
	}
	return Unlocked;
}

void URootAchievements::Reset()
{
	Save->Unlocked.Reset();
	Save->Deeds.Reset();
	Store();
}

void URootAchievements::Store()
{
	bDeedsChanged = false;
	LastStoreTime = FPlatformTime::Seconds();
	if (!UGameplayStatics::SaveGameToSlot(Save, RootAchievementSlot, RootAchievementUserIndex))
	{
		UE_LOG(LogRootAchievements, Error, TEXT("Failed to save %s."), RootAchievementSlot);
	}
}

#undef LOCTEXT_NAMESPACE
