#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/RootInteractable.h"
#include "Quest/RootQuestData.h"
#include "RootErrandSpot.generated.h"

class AStaticMeshActor;
class UBoxComponent;
class UPointLightComponent;
class URootErrandData;
class URootErrandComponent;
class URootMapMarkerComponent;
class USoundBase;
class UStaticMeshComponent;

// 광장 퀘스트를 하는 동안에만 나타나는 자리 (예: 꺼진 가로등, 떨어진 시계 부품, 분수 앞의 연주회)
UCLASS()
class ROOT_API ARootErrandSpot : public AActor, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootErrandSpot();

	virtual bool CanInteract(const APawn* Interactor) const override;
	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override { return PromptText; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Errand")
	TObjectPtr<UBoxComponent> Trigger;

	// 비워 두면 보이는 것 없이 상호작용만 됨
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Errand")
	TObjectPtr<UStaticMeshComponent> Mesh;

	// 떨어진 물건이 눈에 띄게 하는 빛. 메시가 없으면 켜지 않음
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Errand")
	TObjectPtr<UPointLightComponent> Glow;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Map")
	TObjectPtr<URootMapMarkerComponent> MapMarker;

	UPROPERTY(EditAnywhere, Category = "Errand")
	TObjectPtr<URootErrandData> Errand;

	UPROPERTY(EditAnywhere, Category = "Errand")
	ERootQuestGoal Goal = ERootQuestGoal::FindPart;

	// 같은 일을 하는 자리끼리 달라야 하는 이름
	UPROPERTY(EditAnywhere, Category = "Errand")
	FName SpotId;

	UPROPERTY(EditAnywhere, Category = "Errand")
	FText PromptText;

	UPROPERTY(EditAnywhere, Category = "Errand")
	FText DoneText;

	// 이 시각 사이에만 할 수 있음. 끝이 시작보다 이르면 자정을 넘김. 같으면 언제나
	UPROPERTY(EditAnywhere, Category = "Errand", meta = (ClampMin = "0", ClampMax = "24"))
	float OpenHour = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Errand", meta = (ClampMin = "0", ClampMax = "24"))
	float CloseHour = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Errand")
	FText ClosedText;

	// 이 일을 마칠 때까지 꺼져 있는 불빛
	UPROPERTY(EditAnywhere, Category = "Errand")
	TArray<TObjectPtr<AActor>> DarkUntilDone;

	// 이 일을 마칠 때까지 유리가 빛나지 않는 가로등
	UPROPERTY(EditAnywhere, Category = "Errand")
	TObjectPtr<AStaticMeshActor> DarkLamp;

	UPROPERTY(EditAnywhere, Category = "Effect")
	TObjectPtr<USoundBase> Sound;

	// 체크하면 Sound가 나는 동안 배경 음악을 줄임
	UPROPERTY(EditAnywhere, Category = "Effect")
	bool bPerformance = false;

private:
	URootErrandComponent* GetErrands() const;
	bool IsWaiting() const;
	bool IsOpen() const;
	void UpdateShown();
};
