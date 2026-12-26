#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "RootMailComponent.generated.h"

class ARootGameState;
class ARootPlayerState;
class URootLetterData;

DECLARE_MULTICAST_DELEGATE(FOnRootMailChanged);

// 받은 편지 한 통. 그대로 저장됨
USTRUCT()
struct FRootLetter
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<URootLetterData> Data;

	UPROPERTY()
	int32 ArrivedDay = 0;

	UPROPERTY()
	bool bRead = false;

	UPROPERTY()
	bool bGiftTaken = false;
};

USTRUCT()
struct FRootMailState
{
	GENERATED_BODY()

	// 먼저 온 순서
	UPROPERTY()
	TArray<FRootLetter> Letters;

	// 편지를 가져온 새가 우체통 위에서 기다리는지 여부
	UPROPERTY()
	bool bBirdWaiting = false;
};

// 우체통으로 오는 편지. GameState에 붙음
UCLASS(ClassGroup = (Root))
class ROOT_API URootMailComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootMailComponent();

	void SetLetters(const TArray<TObjectPtr<URootLetterData>>& NewLetters) { AllLetters = NewLetters; }

	// 날이 바뀔 때와 게임을 시작할 때 GameMode가 호출. 조건이 맞는 새 편지를 배달함
	void Deliver();

	const TArray<FRootLetter>& GetLetters() const { return State.Letters; }
	bool HasUnread() const;
	bool IsBirdWaiting() const { return State.bBirdWaiting; }
	void DismissBird();

	void MarkRead(int32 Index);

	// 가방이 가득 차 받지 못한 물건이 있으면 아무것도 주지 않고 false 반환
	bool TakeGift(int32 Index, ARootPlayerState& Player);

	const FRootMailState& GetState() const { return State; }
	void RestoreState(const FRootMailState& SavedState);

	FOnRootMailChanged OnMailChanged;

private:
	static int32 GetProgress(const URootLetterData& Letter, const ARootGameState& GameState);

	// 친한 주민으로 세는 하트의 수
	static constexpr int32 FriendHearts = 4;

	// 하루에 오는 편지의 수. 조건이 한꺼번에 맞으면 나머지는 다음 날에 옴
	static constexpr int32 MaxDailyLetters = 2;

	UPROPERTY(Transient)
	TArray<TObjectPtr<URootLetterData>> AllLetters;

	UPROPERTY(Transient)
	FRootMailState State;
};
