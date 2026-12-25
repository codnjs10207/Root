#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/RootInteractable.h"
#include "RootRelicStand.generated.h"

class ARootPlayerController;
class UPointLightComponent;
class URootItemData;
class UStaticMeshComponent;

// 박물관의 전시대 하나. 정해진 유물을 가져오면 유리 안에 전시하고, 전시한 뒤에는 이야기를 보여 줌
UCLASS()
class ROOT_API ARootRelicStand : public AActor, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootRelicStand();

	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 게임 모드의 Relics에서 이 전시대가 맡는 유물의 순서
	UPROPERTY(EditAnywhere, Category = "Museum", meta = (ClampMin = "0"))
	int32 RelicIndex = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Museum")
	TObjectPtr<UStaticMeshComponent> Stand;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Museum")
	TObjectPtr<UStaticMeshComponent> Glass;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Museum")
	TObjectPtr<UStaticMeshComponent> Exhibit;

	// 전시한 유물을 비추는 등
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Museum")
	TObjectPtr<UPointLightComponent> Lamp;

private:
	URootItemData* GetRelic() const;
	bool IsExhibited() const;
	void UpdateExhibit();

	// 유물을 맡기고 코인과 모형을 받음
	void AddExhibit(ARootPlayerController& Visitor, URootItemData& Relic);

	// 전시한 수가 정해진 만큼 되면 받는 보상. 없으면 빈 문장
	FText GrantMilestone(ARootPlayerController& Visitor, int32 ExhibitCount);
};
