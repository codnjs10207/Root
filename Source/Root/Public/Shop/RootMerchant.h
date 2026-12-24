#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/RootInteractable.h"
#include "RootMerchant.generated.h"

class ARootAirship;
class ARootPlayerState;
class UAnimSequenceBase;
class URootItemData;
class URootMapMarkerComponent;
class URootMenuWidget;
class URootWeatherData;
class USkeletalMeshComponent;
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
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shop")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shop")
	TObjectPtr<UStaticMeshComponent> Mesh;

	// 눈에 보이는 상인. 메시를 지정하면 Mesh는 숨고 충돌만 맡음
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shop")
	TObjectPtr<USkeletalMeshComponent> Body;

	UPROPERTY(EditAnywhere, Category = "Shop|Animation")
	TObjectPtr<UAnimSequenceBase> IdleAnimation;

	// 말을 걸었을 때 한 번 재생
	UPROPERTY(EditAnywhere, Category = "Shop|Animation")
	TObjectPtr<UAnimSequenceBase> GreetAnimation;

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

	// 상인의 자리에서 비행선까지의 거리. 상인이 보는 방향과 관계없이 맵의 X, Y, Z 방향으로 잼
	UPROPERTY(EditAnywhere, Category = "Shop|Airship", meta = (Units = "cm"))
	FVector AirshipOffset = FVector(0.0f, 700.0f, 170.0f);

	// 비행선의 앞머리가 향하는 방향
	UPROPERTY(EditAnywhere, Category = "Shop|Airship", meta = (Units = "deg"))
	float AirshipYaw = 0.0f;

private:
	static bool CanBuy(const ARootPlayerState& Buyer, const URootItemData& Item);
	void BuildMenu(URootMenuWidget& Menu, ARootPlayerState* Customer) const;

	// 한 개씩 거래. 코인이나 빈칸이 모자라면 아무것도 바꾸지 않음
	void Buy(ARootPlayerState* Buyer, URootItemData* Item) const;
	void Sell(ARootPlayerState* Seller, URootItemData* Item) const;

	bool IsVisitDay(int32 Day) const;
	void SpawnAirship();
	void UpdatePresence();
	void PlayIdle();
	void PlayGreeting();

	UFUNCTION()
	void HandleWeatherChanged(URootWeatherData* NewWeather);

	UPROPERTY(Transient)
	TObjectPtr<ARootAirship> Airship;

	FTimerHandle GreetTimerHandle;
	bool bPresent = false;
};
