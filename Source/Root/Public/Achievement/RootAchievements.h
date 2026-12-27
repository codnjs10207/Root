#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "RootAchievements.generated.h"

class ARootGameState;
class ARootPlayerController;
class ARootPlayerState;
class UTexture2D;

enum class ERootAchievementGroup : uint8
{
	Farm,
	Explore,
	Plaza,
	Titan,
	Record,
	Malfunction,
	Count
};

// 퀘스트의 기록만으로는 알 수 없는 행동의 이름. 저장 파일에 적히므로 바꾸지 말 것
namespace RootDeed
{
	inline const FName Defeated(TEXT("Defeated"));
	inline const FName DefeatedBroke(TEXT("DefeatedBroke"));
	inline const FName SpentAll(TEXT("SpentAll"));
	inline const FName Jump(TEXT("Jump"));
	inline const FName DayNap(TEXT("DayNap"));
	inline const FName LongSit(TEXT("LongSit"));
	inline const FName NightPiano(TEXT("NightPiano"));
	inline const FName DrawJoker(TEXT("DrawJoker"));
	inline const FName LaserHit(TEXT("LaserHit"));
	inline const FName LavaDip(TEXT("LavaDip"));
	inline const FName FailedDash(TEXT("FailedDash"));
	inline const FName BadGift(TEXT("BadGift"));
	inline const FName ThrowAway(TEXT("ThrowAway"));
	inline const FName Demolish(TEXT("Demolish"));
	inline const FName LastPlace(TEXT("LastPlace"));
	inline const FName DyePet(TEXT("DyePet"));
	inline const FName CallPets(TEXT("CallPets"));
	inline const FName RustyHarvest(TEXT("RustyHarvest"));
	inline const FName EatTreat(TEXT("EatTreat"));
	inline const FName LookInMirror(TEXT("LookInMirror"));
	inline const FName ReadAchievements(TEXT("ReadAchievements"));

	// 종류는 그날의 날씨. 맑은 날은 Clear
	inline const FName Harvest(TEXT("Harvest"));
	inline const FName MutantHarvest(TEXT("MutantHarvest"));
	inline const FName SeeWeather(TEXT("SeeWeather"));
	inline const FName Hatch(TEXT("Hatch"));
	inline const FName Mine(TEXT("Mine"));
	inline const FName OpenChest(TEXT("OpenChest"));
	inline const FName WeaponDefeat(TEXT("WeaponDefeat"));
	inline const FName TakeHit(TEXT("TakeHit"));
	inline const FName Dash(TEXT("Dash"));
	inline const FName FlawlessBoss(TEXT("FlawlessBoss"));
	inline const FName DashlessBoss(TEXT("DashlessBoss"));
	inline const FName Commission(TEXT("Commission"));
	inline const FName RaceWin(TEXT("RaceWin"));
	inline const FName ContestWin(TEXT("ContestWin"));
	inline const FName Dance(TEXT("Dance"));
	inline const FName Wish(TEXT("Wish"));
	inline const FName PlayPiano(TEXT("PlayPiano"));
	inline const FName FindSignal(TEXT("FindSignal"));
	inline const FName EarnCoins(TEXT("EarnCoins"));
}

struct FRootAchievementProgress
{
	int32 Count = 0;

	// 0이면 지금은 잴 수 없음
	int32 Goal = 1;

	bool IsComplete() const { return Goal > 0 && Count >= Goal; }
};

// 진행도를 잴 때 보는 것
struct FRootAchievementSource
{
	const UWorld& World;
	const ARootGameState& GameState;
	const ARootPlayerState& Player;
};

struct FRootAchievement
{
	// 저장 파일에 적히는 이름. Steam 도전과제의 API 이름으로도 쓸 수 있으므로 바꾸지 말 것
	FName Id;
	ERootAchievementGroup Group = ERootAchievementGroup::Farm;
	FText Title;
	FText Description;

	// Content/Root/Art/Icons의 T_Icon_ 뒤에 붙는 이름
	const TCHAR* IconName = nullptr;
	TFunction<FRootAchievementProgress(const FRootAchievementSource&)> Measure;
};

// RootDeed의 행동 하나를 한 기록
USTRUCT()
struct FRootDeedRecord
{
	GENERATED_BODY()

	UPROPERTY()
	int32 Count = 0;

	// 서로 다른 대상의 이름 (예: 겪은 날씨)
	UPROPERTY()
	TArray<FName> Kinds;

	// 마지막으로 한 날과 그날의 횟수
	UPROPERTY()
	int32 Day = 0;

	UPROPERTY()
	int32 DayCount = 0;

	UPROPERTY()
	int32 BestDayCount = 0;
};

// 이룬 도전과제. 세이브와 따로 저장됨
UCLASS()
class ROOT_API URootAchievementSave : public USaveGame
{
	GENERATED_BODY()

public:
	// 이룬 때는 세계 표준시
	UPROPERTY()
	TMap<FName, FDateTime> Unlocked;

	UPROPERTY()
	TMap<FName, FRootDeedRecord> Deeds;
};

// 모든 세이브가 함께 쓰는 도전과제. 진행도는 지금 하는 세이브에서 재고, 한 번 이룬 것은 세이브를 지워도 남음
UCLASS()
class ROOT_API URootAchievements : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	URootAchievements();

	static URootAchievements& Get(const UObject& WorldContext);

	// 목록에 보이는 순서
	static const TArray<FRootAchievement>& GetAll();
	static FText GetGroupName(ERootAchievementGroup Group);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// 행동을 했다고 알림. Deed는 RootDeed의 이름. Kind는 종류를 세는 행동에만 씀
	static void Report(const UObject& WorldContext, FName Deed, int32 Count = 1, FName Kind = NAME_None);

	// 한 적이 없으면 nullptr
	const FRootDeedRecord* FindDeed(FName Deed) const { return Save ? Save->Deeds.Find(Deed) : nullptr; }
	int32 GetDeedCount(FName Deed) const;
	bool HasDeedKind(FName Deed, FName Kind) const;

	bool IsUnlocked(FName Id) const { return Save && Save->Unlocked.Contains(Id); }
	// 이룬 수와 전체 수
	FRootAchievementProgress CountUnlocked() const;
	FRootAchievementProgress CountUnlocked(ERootAchievementGroup Group) const;
	UTexture2D* GetIcon(const FRootAchievement& Achievement) const { return Icons.FindRef(Achievement.Id); }

	// 조건을 채운 것을 기록하고, 이번에 새로 이룬 것을 반환
	TArray<const FRootAchievement*> Update(const ARootPlayerController& Player);

	// 테스트용. 이룬 것과 행동을 센 횟수를 모두 지움
	void Reset();

private:
	FRootAchievementProgress Measure(const FRootAchievement& Achievement, const ARootPlayerController& Player) const;
	void Store();

	UPROPERTY()
	TMap<FName, TObjectPtr<UTexture2D>> Icons;

	UPROPERTY(Transient)
	TObjectPtr<URootAchievementSave> Save;

	// 행동은 자주 늘어나므로 모아 두었다가 저장
	bool bDeedsChanged = false;
	double LastStoreTime = 0.0;
};
