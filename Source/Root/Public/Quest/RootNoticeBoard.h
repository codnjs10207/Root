#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/RootInteractable.h"
#include "RootNoticeBoard.generated.h"

class ARootPlayerState;
class UBoxComponent;
class URootMapMarkerComponent;
class URootMenuWidget;

// 광장의 의뢰 게시판. 날마다 새 의뢰가 붙고, 받은 의뢰의 물건도 여기서 바로 보낼 수 있음
// 판의 모양은 광장 메시에 들어 있어 이 액터는 상호작용만 맡음
UCLASS()
class ROOT_API ARootNoticeBoard : public AActor, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootNoticeBoard();

	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quest")
	TObjectPtr<UBoxComponent> Trigger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Map")
	TObjectPtr<URootMapMarkerComponent> MapMarker;

private:
	void BuildMenu(URootMenuWidget& Menu, TWeakObjectPtr<ARootPlayerState> Reader) const;
};
