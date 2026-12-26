#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/RootInteractable.h"
#include "RootTitanEar.generated.h"

class ARootTitan;
class URootDialogueWidget;
class URootMapMarkerComponent;
class URootMemoryComponent;
class UStaticMeshComponent;

// 농장 끝에 솟은 나팔 모양의 귀. 거신이 깨어난 뒤에 말을 걸면 거신의 얼굴을 보며 이야기함
UCLASS()
class ROOT_API ARootTitanEar : public AActor, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootTitanEar();

	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Memory")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Map")
	TObjectPtr<URootMapMarkerComponent> MapMarker;

private:
	URootMemoryComponent* GetMemories() const;
	static void FinishTalk(APawn& Visitor, const URootDialogueWidget& Dialogue, URootMemoryComponent& Memories);
};
