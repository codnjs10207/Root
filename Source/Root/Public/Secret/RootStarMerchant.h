#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/RootInteractable.h"
#include "RootStarMerchant.generated.h"

class UPointLightComponent;
class URootRecipeData;
class URootWeatherData;
class UStaticMeshComponent;

// 유성우가 내리는 밤에만 광장에 들러 운석 조각을 다른 물건과 바꿔 주는 상인
UCLASS()
class ROOT_API ARootStarMerchant : public AActor, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootStarMerchant();

	virtual bool CanInteract(const APawn* Interactor) const override;
	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Secret")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Secret")
	TObjectPtr<UPointLightComponent> StarLight;

	// 이 날씨의 밤에만 나타남
	UPROPERTY(EditAnywhere, Category = "Secret")
	TObjectPtr<URootWeatherData> VisitWeather;

	// 운석 조각을 재료로 하는 교환 목록
	UPROPERTY(EditAnywhere, Category = "Secret")
	TArray<TObjectPtr<URootRecipeData>> Trades;

	// 창의 위쪽에 나오는 말. 처음 만났을 때와 그 뒤
	UPROPERTY(EditAnywhere, Category = "Secret", meta = (MultiLine = "true"))
	FText FirstGreeting;

	UPROPERTY(EditAnywhere, Category = "Secret", meta = (MultiLine = "true"))
	FText Greeting;

private:
	void UpdatePresence();

	FTimerHandle PresenceTimerHandle;
};
