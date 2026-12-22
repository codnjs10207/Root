#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/RootInteractable.h"
#include "RootMerchant.generated.h"

class ARootPlayerState;
class URootItemData;
class URootMapMarkerComponent;
class URootMenuWidget;
class URootWeatherData;
class UStaticMeshComponent;

// 정해진 날마다 찾아오는 떠돌이 비행선 상인
UCLASS()
class ROOT_API ARootMerchant : public AActor, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootMerchant();

	virtual bool CanInteract(const APawn* Interactor) const override;
	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shop")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shop")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Map")
	TObjectPtr<URootMapMarkerComponent> MapMarker;

	// 파는 물건. 가격은 아이템 데이터의 BuyPrice 사용
	UPROPERTY(EditAnywhere, Category = "Shop")
	TArray<TObjectPtr<URootItemData>> Stock;

	UPROPERTY(EditAnywhere, Category = "Shop", meta = (ClampMin = "1"))
	int32 FirstVisitDay = 2;

	// 첫 방문 뒤 다시 찾아오기까지의 날 수. 1이면 매일
	UPROPERTY(EditAnywhere, Category = "Shop", meta = (ClampMin = "1"))
	int32 VisitInterval = 3;

private:
	static bool CanBuy(const ARootPlayerState& Buyer, const URootItemData& Item);
	void BuildMenu(URootMenuWidget& Menu, ARootPlayerState* Customer) const;

	// 한 개씩 거래. 코인이나 빈칸이 모자라면 아무것도 바꾸지 않음
	void Buy(ARootPlayerState* Buyer, URootItemData* Item) const;
	void Sell(ARootPlayerState* Seller, URootItemData* Item) const;

	bool IsVisitDay(int32 Day) const;
	void UpdatePresence();

	UFUNCTION()
	void HandleWeatherChanged(URootWeatherData* NewWeather);

	bool bPresent = false;
};
