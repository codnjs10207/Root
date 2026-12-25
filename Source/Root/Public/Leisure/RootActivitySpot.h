#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/RootInteractable.h"
#include "Inventory/RootInventoryComponent.h"
#include "RootActivitySpot.generated.h"

class ARootCharacter;
class UBoxComponent;
class URootLeisureComponent;
class URootResidentData;
class USoundBase;

// 주민의 건물 안에서 하루 한 번 하는 일 하나 (예: 큰 시계의 태엽 감기)
// 고르는 창이 필요한 일은 이 클래스를 상속해 Perform을 바꿈
UCLASS()
class ROOT_API ARootActivitySpot : public AActor, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootActivitySpot();

	virtual bool CanInteract(const APawn* Interactor) const override;
	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

	// 오늘 아직 할 수 있는지. 자리에 앉은 채로 할 일이 남았는지 볼 때도 사용
	bool IsAvailable(const APawn& Visitor) const;
	bool IsDoneToday(const APawn& Visitor) const;

protected:
	virtual void BeginPlay() override;

	// 조건을 모두 채웠을 때 할 일. 끝나면 Finish를 부름
	virtual void Perform(ARootCharacter& Visitor);

	// 오늘 한 것으로 적고 보상을 줌. 이미 했으면 글만 보여 줌
	void Finish(ARootCharacter& Visitor, const FText& Text, int32 ExtraCoins = 0);

	static URootLeisureComponent* GetLeisure(const APawn& Visitor);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Activity")
	TObjectPtr<UBoxComponent> Trigger;

	// 하루 한 번을 셀 때 쓰는 이름. 다른 일과 겹치면 안 됨
	UPROPERTY(EditAnywhere, Category = "Activity")
	FName ActivityId;

	UPROPERTY(EditAnywhere, Category = "Activity")
	FText PromptText;

	// 오늘 이미 했을 때의 안내. 비워 두면 고를 수 없음
	UPROPERTY(EditAnywhere, Category = "Activity")
	FText DoneText;

	// 비워 두면 창 대신 화면에 짧게 알림
	UPROPERTY(EditAnywhere, Category = "Activity")
	FText ResultTitle;

	UPROPERTY(EditAnywhere, Category = "Activity", meta = (MultiLine = "true"))
	FText ResultText;

	// 하루에 여러 번 할 수 있음. 보상은 처음 한 번만 받음
	UPROPERTY(EditAnywhere, Category = "Activity")
	bool bRepeatable = false;

	// 이 일이 연결된 자리에 앉아야 할 수 있음
	UPROPERTY(EditAnywhere, Category = "Condition")
	bool bSeatOnly = false;

	UPROPERTY(EditAnywhere, Category = "Condition")
	bool bNightOnly = false;

	// 오늘 먼저 해야 하는 일
	UPROPERTY(EditAnywhere, Category = "Condition")
	TArray<TObjectPtr<ARootActivitySpot>> RequiredSpots;

	// 밤이 아니거나 먼저 할 일이 남았을 때의 안내
	UPROPERTY(EditAnywhere, Category = "Condition")
	FText NotReadyText;

	UPROPERTY(EditAnywhere, Category = "Reward", meta = (ClampMin = "0"))
	int32 RewardCoins = 0;

	UPROPERTY(EditAnywhere, Category = "Reward")
	TArray<FRootItemStack> RewardItems;

	// 내구도와 배터리를 가득 채움
	UPROPERTY(EditAnywhere, Category = "Reward")
	bool bRestoreBody = false;

	// 이 건물의 주인. 만난 적이 있으면 조금 더 친해짐
	UPROPERTY(EditAnywhere, Category = "Reward")
	TObjectPtr<URootResidentData> Host;

	UPROPERTY(EditAnywhere, Category = "Reward", meta = (ClampMin = "0"))
	int32 HostPoints = 3;

	UPROPERTY(EditAnywhere, Category = "Effect")
	TObjectPtr<USoundBase> Sound;

	// 체크하면 Sound가 나는 동안 배경 음악을 줄임
	UPROPERTY(EditAnywhere, Category = "Effect")
	bool bPerformance = false;

	// 오늘 이 일을 한 뒤부터 다음 날까지만 보이는 것 (예: 등대의 불빛)
	UPROPERTY(EditAnywhere, Category = "Effect")
	TArray<TObjectPtr<AActor>> ShownWhenDone;

private:
	bool IsReady(const APawn& Visitor) const;
	void GiveRewards(ARootCharacter& Visitor, int32 ExtraCoins) const;
	void UpdateShown() const;

	UFUNCTION()
	void HandleDayChanged(int32 NewDay);
};
