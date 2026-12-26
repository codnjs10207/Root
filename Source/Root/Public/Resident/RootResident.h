#pragma once

#include "CoreMinimal.h"
#include "Festival/RootFestival.h"
#include "GameFramework/Character.h"
#include "Interaction/RootInteractable.h"
#include "RootResident.generated.h"

class UAnimSequenceBase;
class URootMapMarkerComponent;
class URootResidentAnimInstance;
class URootResidentData;

// 주민이 하루 중 머무는 곳
USTRUCT(BlueprintType)
struct FRootResidentStop
{
	GENERATED_BODY()

	// 이 시각부터 다음 자리의 시각까지 머묾
	UPROPERTY(EditAnywhere, Category = "Resident", meta = (ClampMin = "0", ClampMax = "24"))
	float StartHour = 6.0f;

	UPROPERTY(EditAnywhere, Category = "Resident", meta = (MakeEditWidget = "true"))
	FVector Location = FVector::ZeroVector;

	// 이 거리 안을 자유롭게 돌아다님
	UPROPERTY(EditAnywhere, Category = "Resident", meta = (ClampMin = "0", Units = "cm"))
	float Radius = 600.0f;

	// 걸어서 갈 수 없는 건물 안. 플레이어가 보지 않을 때 옮겨 감
	UPROPERTY(EditAnywhere, Category = "Resident")
	bool bIndoors = false;
};

// 광장을 돌아다니는 주민. 맵에 놓고 Data를 지정
UCLASS()
class ROOT_API ARootResident : public ACharacter, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootResident();

	virtual bool CanInteract(const APawn* Interactor) const override;
	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	URootResidentData* GetData() const { return Data; }

	// 대화하는 동안 걸음을 멈추고 상대를 봄
	void StartTalk(const APawn& Visitor);
	void EndTalk();
	bool IsTalking() const { return TalkingTo.IsValid(); }

	// 무도회에서 춤출 수 있는지. 말을 나누는 동안에는 추지 않음
	bool CanDance() const;

	// 춤추는 동안에는 스스로 걷지 않음. 자리는 ARootDanceFloor가 옮김
	void SetDancing(bool bNewDancing);

	// 한 번 재생하고 기본 자세로 돌아감
	void PlayGesture(UAnimSequenceBase* Animation);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, Category = "Resident")
	TObjectPtr<URootResidentData> Data;

	// 시각이 빠른 순서로 놓음. 비워 두면 놓인 자리 주변을 돌아다님
	UPROPERTY(EditAnywhere, Category = "Resident")
	TArray<FRootResidentStop> Stops;

	// 축제 날에 머무는 자리. StartHour부터 하루가 끝날 때까지 있음
	UPROPERTY(EditAnywhere, Category = "Resident")
	TMap<ERootFestival, FRootResidentStop> FestivalStops;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Map")
	TObjectPtr<URootMapMarkerComponent> MapMarker;

private:
	void ApplyBody();
	const FRootResidentStop& GetCurrentStop() const;

	// 오늘의 축제에 머무는 자리. 축제가 없거나 아직 갈 때가 아니면 nullptr
	const FRootResidentStop* GetFestivalStop() const;

	// 쉴 만큼 쉬었으면 머무는 곳 안의 다른 자리로 걸어감
	void Think();
	void UpdateAnimation();

	// 걸어서 갈 수 없는 자리로 바뀌었으면 옮기고 true 반환
	bool MoveToFarStop(const FRootResidentStop& Stop);

	// 플레이어가 멀리 있을 때만 그 자리로 옮기고 true 반환
	bool AppearAt(const FRootResidentStop& Stop);

	// 처음 놓인 자리. Stops의 위치는 여기서부터 잼
	FTransform HomeTransform;
	bool bHomeKnown = false;
	FRootResidentStop HomeStop;

	// 지금 건물 안에 있는지
	bool bIsIndoors = false;
	bool bDancing = false;

	// 머무는 곳에 닿지 못한 채 걸은 횟수
	int32 FailedWalks = 0;

	TWeakObjectPtr<const APawn> TalkingTo;
	FTimerHandle ThinkTimerHandle;
	double RestUntil = 0.0;
	double GestureUntil = 0.0;
};
