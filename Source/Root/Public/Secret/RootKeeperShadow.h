#pragma once

#include "CoreMinimal.h"
#include "Resident/RootResident.h"
#include "RootKeeperShadow.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;
class URootBuildableData;

// 안개 낀 밤, 광장의 분수 앞에 서 있는 첫 관리인의 그림자. Data의 첫 이야기를 한 번만 들려주고 사라짐
UCLASS()
class ROOT_API ARootKeeperShadow : public ARootResident
{
	GENERATED_BODY()

public:
	ARootKeeperShadow();

	virtual void Tick(float DeltaSeconds) override;
	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Secret")
	TObjectPtr<UStaticMeshComponent> Shade;

	// 손에 든 등불의 빛
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Secret")
	TObjectPtr<UPointLightComponent> Lantern;

	// 이야기가 끝나면 남기고 가는 가구 (첫 관리인의 등불)
	UPROPERTY(EditAnywhere, Category = "Secret")
	TObjectPtr<URootBuildableData> Reward;

private:
	bool ShouldAppear() const;
	void UpdatePresence();
	void Leave(APawn* Visitor);

	FTimerHandle PresenceTimerHandle;
};
