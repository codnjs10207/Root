#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "Resident/RootResidentData.h"
#include "RootAffinityComponent.generated.h"

class ARootPlayerState;
class URootItemData;
class URootQuestComponent;

DECLARE_MULTICAST_DELEGATE(FOnRootAffinityChanged);

// 주민 한 명과 쌓은 사이. 그대로 저장됨
USTRUCT()
struct FRootBond
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<URootResidentData> Resident;

	// 지금 하트를 채운 정도. 하트가 늘면 다시 0부터 쌓임
	UPROPERTY()
	int32 Points = 0;

	// 한 번 찬 하트는 줄지 않음
	UPROPERTY()
	int32 Hearts = 0;

	// 0이면 한 적이 없음
	UPROPERTY()
	int32 LastTalkDay = 0;

	UPROPERTY()
	int32 LastGiftDay = 0;

	// 준 적이 있는 선물. 호감도 창에서 반응을 다시 볼 수 있음
	UPROPERTY()
	TArray<TObjectPtr<URootItemData>> GivenItems;

	// 최근에 나눈 일상 대화의 번호. 오래된 것부터
	UPROPERTY()
	TArray<int32> RecentTalks;

	// 본 이야기와 들어준 부탁의 수
	UPROPERTY()
	int32 SeenStories = 0;

	UPROPERTY()
	int32 FinishedFavors = 0;

	// 부탁을 수락했는지. 들어주면 다시 false
	UPROPERTY()
	bool bFavorAsked = false;

	// 부탁을 거절한 날. 그날은 다시 부탁하지 않음
	UPROPERTY()
	int32 FavorDeclinedDay = 0;

	// 부탁을 수락했을 때까지 그 행동을 한 횟수
	UPROPERTY()
	int32 FavorStartCount = 0;

	// 이야기에서 고른 대답의 번호. 고른 순서
	UPROPERTY()
	TArray<int32> Choices;

	// 이 주민의 가구를 이미 받았는지
	UPROPERTY()
	bool bFurnitureGiven = false;
};

USTRUCT()
struct FRootAffinityState
{
	GENERATED_BODY()

	// 한 번이라도 말을 건 주민만 들어 있음. 만난 순서
	UPROPERTY()
	TArray<FRootBond> Bonds;

	UPROPERTY()
	TObjectPtr<URootResidentData> Partner;
};

// 광장 주민들과의 호감도. GameState에 붙음
UCLASS(ClassGroup = (Root))
class ROOT_API URootAffinityComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootAffinityComponent();

	// Ring은 하트가 다 찬 주민에게 주면 연인이 되는 물건
	void Setup(const TArray<TObjectPtr<URootResidentData>>& NewResidents, URootItemData* NewRing);

	const TArray<TObjectPtr<URootResidentData>>& GetResidents() const { return Residents; }

	// 아직 만나지 않았으면 nullptr
	const FRootBond* FindBond(const URootResidentData* Resident) const;
	int32 GetHearts(const URootResidentData* Resident) const;

	// 첫 관리인의 일을 아는 주민들의 이야기를 모두 봤는지
	bool IsKeeperStoryReady() const;

	// 하트가 MinHearts 이상인 주민의 수
	int32 CountFriends(int32 MinHearts) const;

	// 다음 하트까지 채운 정도. 0~1
	float GetHeartProgress(const URootResidentData& Resident) const;
	URootResidentData* GetPartner() const { return State.Partner; }

	// 들어줘야 하는 부탁. 없으면 nullptr
	const FRootFavor* GetPendingFavor(const URootResidentData& Resident) const;

	// 들어줘야 하는 부탁의 할 일과 진행도
	FText DescribeFavor(const URootResidentData& Resident) const;

	// 이야기에서 고른 대답을 기억하고 호감도에 더함. 실제로 바뀐 점수를 반환
	int32 AddChoice(URootResidentData& Resident, int32 Choice, int32 Points);

	// 대화와 선물 말고 다른 일로 조금 친해짐. 아직 만나지 않았으면 그대로
	void Befriend(const URootResidentData& Resident, int32 Points);

	// 부탁을 수락하거나 거절하고, 주민이 하는 말을 반환
	TArray<FRootTalkLine> AnswerFavor(URootResidentData& Resident, bool bAccepted);

	// 말을 걸었을 때 나눌 말. 처음 만남, 부탁, 새 이야기, 일상 대화 순서로 고름
	TArray<FRootTalkLine> Talk(URootResidentData& Resident, ARootPlayerState& Player);

	// 오늘 선물을 줄 수 있는지. 하트가 다 차면 태엽 반지는 언제든 줄 수 있음
	bool CanGive(const URootResidentData& Resident) const;

	// 가방에서 한 개를 빼서 주고, 주민이 하는 말을 반환. 줄 수 없으면 아무것도 빼지 않고 그 까닭을 반환
	TArray<FRootTalkLine> Give(URootResidentData& Resident, URootItemData& Item, ARootPlayerState& Player, ERootGiftTaste& OutTaste);

	// 지금 조건에 맞는 일상 대화. 고른 것은 Bond의 최근 대화에 적음
	TArray<FRootTalkLine> PickSmallTalk(FRootBond& Bond) const;

	const FRootAffinityState& GetState() const { return State; }
	void RestoreState(const FRootAffinityState& SavedState);

	FOnRootAffinityChanged OnAffinityChanged;

private:
	int32 GetToday() const;
	bool CanProposeTo(const URootResidentData& Resident) const;
	bool HasGiftedToday(const URootResidentData& Resident) const;
	FRootBond& FindOrAddBond(URootResidentData& Resident);
	const URootQuestComponent& GetQuests() const;

	// 새로 열린 이야기. 없으면 nullptr
	const FRootStory* GetNewStory(const FRootBond& Bond) const;
	bool FinishFavor(const FRootFavor& Favor, const FRootBond& Bond, ARootPlayerState& Player) const;
	FRootTalkLine MakeFavorOffer(const URootResidentData& Resident) const;
	FRootTalkLine MakeFavorTask(const URootResidentData& Resident) const;
	static int32 GetPointsPerHeart(const URootResidentData& Resident);
	void AddPoints(FRootBond& Bond, int32 Points);

	UPROPERTY(Transient)
	TArray<TObjectPtr<URootResidentData>> Residents;

	UPROPERTY(Transient)
	TObjectPtr<URootItemData> Ring;

	UPROPERTY(Transient)
	FRootAffinityState State;
};
