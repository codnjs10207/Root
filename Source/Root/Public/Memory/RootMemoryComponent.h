#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "Resident/RootAffinityComponent.h"
#include "RootMemoryComponent.generated.h"

class ARootMemoryFragment;
class URootTitanData;
enum class ERootMemoryPlace : uint8;
struct FRootItemStack;
struct FRootMemory;

DECLARE_MULTICAST_DELEGATE(FOnRootMemoriesChanged);

USTRUCT()
struct FRootMemoryState
{
	GENERATED_BODY()

	// 들려준 기억의 수(SeenStories, Hearts)와 고른 대답
	UPROPERTY()
	FRootBond Bond;

	// 깨어난 거신과 첫 이야기를 나눴는지
	UPROPERTY()
	bool bGreeted = false;

	// 조각을 주웠지만 아직 거신에게 가져가지 않았는지
	UPROPERTY()
	bool bHoldingFragment = false;

	// 이날부터 다음 조각이 나타남
	UPROPERTY()
	int32 NextFragmentDay = 0;

	// 지금 떨어져 있는 조각이 나타난 날과 자리. 조각이 없으면 0
	UPROPERTY()
	int32 FragmentDay = 0;

	UPROPERTY()
	FVector FragmentLocation = FVector::ZeroVector;

	UPROPERTY()
	int32 LastSneezeDay = 0;
};

// 엔딩 뒤 깨어난 거신의 조각난 기억을 하나씩 되찾는 이야기. GameState에 붙음
// 조각은 한 번에 하나만 나타나고, 거신에게 가져가 이야기를 끝까지 들으면 다음 날 새 조각이 나타남
UCLASS(ClassGroup = (Root))
class ROOT_API URootMemoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootMemoryComponent();

	void Setup(URootTitanData* NewTitan);

	// 저장을 불러온 뒤 호출. 떨어져 있던 조각을 다시 놓음
	void Start();

	URootTitanData* GetTitan() const { return Titan; }

	// 동력선을 모두 고쳐 거신이 깨어났는지. 그 전에는 아무 일도 일어나지 않음
	bool IsAwake() const;
	bool HasGreeted() const { return State.bGreeted; }

	// 들려준 이야기와 고른 대답. 기억 영사기에서 사용
	const FRootBond& GetBond() const { return State.Bond; }
	int32 GetToldCount() const { return State.Bond.SeenStories; }

	// 지금 할 일. 없으면 빈 글
	FText GetTaskText() const;

	// 거신이 지금 할 말. 끝까지 들으면 FinishTalk를 불러야 이야기가 이어짐
	TArray<FRootTalkLine> StartTalk();

	// Choices는 이야기에서 고른 대답의 번호. 받은 선물을 알리는 글을 반환
	FText FinishTalk(const APawn& Visitor, const TArray<int32>& Choices);

	void TakeFragment();

	const FRootMemoryState& GetState() const { return State; }
	void RestoreState(const FRootMemoryState& SavedState);

	FOnRootMemoriesChanged OnMemoriesChanged;

private:
	int32 GetToday() const;

	// 다음에 들려줄 기억. 모두 들려줬으면 nullptr
	const FRootMemory* GetNextMemory() const;
	bool HasStoryToTell() const { return State.bHoldingFragment && GetNextMemory(); }
	bool IsAboutToSneeze() const;

	void PlaceFragment();
	void SpawnFragment();
	bool FindSpot(ERootMemoryPlace Place, FVector& OutLocation) const;
	bool FindFarmSpot(FVector& OutLocation) const;
	bool FindHeartSpot(FVector& OutLocation) const;
	bool IsSpotFree(const FVector& Floor) const;
	static void GiveItem(const APawn& Visitor, FRootItemStack Stack);

	UFUNCTION()
	void HandleDayChanged(int32 NewDay);

	UFUNCTION()
	void HandlePowerRestored(FName PowerId);

	UPROPERTY(Transient)
	TObjectPtr<URootTitanData> Titan;

	UPROPERTY(Transient)
	TObjectPtr<ARootMemoryFragment> Fragment;

	UPROPERTY(Transient)
	FRootMemoryState State;
};
