#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "RootCollectionComponent.generated.h"

class URootCollectionData;
class UPrimaryDataAsset;
struct FRootCollectionPage;

// 도감의 기록. 그대로 저장됨
USTRUCT()
struct FRootCollectionState
{
	GENERATED_BODY()

	// 한 번이라도 가져 본 것의 에셋 이름. 도감에 없는 것도 들어 있을 수 있음
	UPROPERTY()
	TSet<FName> Found;

	// 도감에서 실루엣이 밝혀지는 것까지 본 것
	UPROPERTY()
	TSet<FName> Revealed;
};

struct FRootCollectionProgress
{
	int32 Count = 0;
	int32 Total = 0;

	bool IsComplete() const { return Total > 0 && Count >= Total; }
};

// 무엇을 모아 보았는지 세이브마다 기록. PlayerState에 붙음
UCLASS(ClassGroup = (Root))
class ROOT_API URootCollectionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootCollectionComponent();

	void Add(const UPrimaryDataAsset* Subject);

	// 가방을 거치지 않고 얻은 것까지 찾아 적음. 도감이 없던 때의 저장도 이것으로 채워짐
	void AddEverythingOwned();

	bool HasFound(FName Id) const { return State.Found.Contains(Id); }
	bool IsRevealed(FName Id) const { return State.Revealed.Contains(Id); }
	void MarkRevealed(FName Id) { State.Revealed.Add(Id); }

	// 도감에 넣은 데이터. 에셋이 없으면 nullptr
	const URootCollectionData* GetData() const { return Data; }
	FRootCollectionProgress Count() const;
	FRootCollectionProgress Count(const FRootCollectionPage& Page) const;

	const FRootCollectionState& GetState() const { return State; }
	void RestoreState(const FRootCollectionState& SavedState) { State = SavedState; }

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleInventoryChanged();

	UPROPERTY()
	TObjectPtr<URootCollectionData> Data;

	UPROPERTY(Transient)
	FRootCollectionState State;
};
