#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/RootInteractable.h"
#include "Inventory/RootInventoryComponent.h"
#include "RootMerchant.generated.h"

class ARootAirship;
class ARootPlayerState;
class APlayerController;
class UAnimSequenceBase;
class UCameraComponent;
class UPointLightComponent;
class URootBuildableData;
class URootItemData;
class URootMapMarkerComponent;
class URootWeatherData;
class USkeletalMeshComponent;
class UStaticMeshComponent;

// 상인이 말에 맞춰 하는 동작
UENUM(BlueprintType)
enum class ERootMerchantGesture : uint8
{
	Greet UMETA(DisplayName = "손 흔들기"),
	Show UMETA(DisplayName = "물건 보여 주기"),
	Give UMETA(DisplayName = "건네기"),
	Think UMETA(DisplayName = "생각하기"),
	Refuse UMETA(DisplayName = "고개 젓기"),
	Laugh UMETA(DisplayName = "웃기"),
	Nod UMETA(DisplayName = "끄덕이기")
};

// 가끔만 가져오는 상품
USTRUCT(BlueprintType)
struct FRootRareGoods
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Shop")
	TObjectPtr<URootItemData> Item;

	// 찾아올 때마다 가져올 확률. 0.2면 평균 다섯 번에 한 번
	UPROPERTY(EditAnywhere, Category = "Shop", meta = (ClampMin = "0", ClampMax = "1"))
	float VisitChance = 0.2f;
};

// 정해진 날마다 찾아오는 떠돌이 비행선 상인. bResident를 켜면 늘 가게를 지키는 상인
UCLASS()
class ROOT_API ARootMerchant : public AActor, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootMerchant();

	virtual bool CanInteract(const APawn* Interactor) const override;
	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

	const FText& GetShopName() const { return ShopName; }
	const FText& GetKeeperName() const { return KeeperName; }

	// 비워 두면 비행선 상인의 인사를 사용
	const FText& GetGreeting() const { return Greeting; }
	const TArray<TObjectPtr<URootItemData>>& GetStock() const { return Stock; }
	// 떠돌이 상인은 하늘선이 생겨 광장의 가구점에 갈 수 있게 되기 전까지만 가구를 가져옴
	TArray<TObjectPtr<URootBuildableData>> GetFurniture() const;

	// 상점 창이 열려 있는 동안 상인을 화면 왼쪽에 비춤
	void StartTalk(APlayerController* Customer);
	void EndTalk(APlayerController* Customer);

	// 한 번 재생하고 기본 자세로 돌아감. 동작이 지정되지 않았으면 기본 자세를 유지함
	void PlayGesture(ERootMerchantGesture Gesture);

	// 오늘 가져온 희귀한 상품. 없거나 이미 샀으면 nullptr
	URootItemData* GetRareItem() const;

	static bool CanBuy(const ARootPlayerState& Buyer, const URootItemData& Item);

	// 한 개씩 거래. 코인이나 빈칸이 모자라면 아무것도 바꾸지 않고 false 반환
	bool Buy(ARootPlayerState* Buyer, URootItemData* Item) const;
	bool BuyFurniture(ARootPlayerState* Buyer, URootBuildableData* Item) const;
	void Sell(ARootPlayerState* Seller, const TArray<FRootItemStack>& Items) const;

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

	// 가게마다 다르게 보이도록 머리에 씌우는 모자. 기본 자세의 머리에 맞춰 놓음. 비워 두면 쓰지 않음
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shop")
	TObjectPtr<UStaticMeshComponent> Hat;

	UPROPERTY(EditAnywhere, Category = "Shop|Animation")
	TObjectPtr<UAnimSequenceBase> IdleAnimation;

	// 말에 맞춰 한 번 재생하는 동작. 처음과 끝이 IdleAnimation의 첫 자세와 같아야 이어지는 곳이 튀지 않음
	UPROPERTY(EditAnywhere, Category = "Shop|Animation")
	TMap<ERootMerchantGesture, TObjectPtr<UAnimSequenceBase>> GestureAnimations;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Map")
	TObjectPtr<URootMapMarkerComponent> MapMarker;

	// 상점 창을 여는 동안 쓰는 카메라. 상인이 화면의 왼쪽 가운데에 오는 자리에 둠
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shop")
	TObjectPtr<UCameraComponent> ShopCamera;

	// 밤에도 상인의 얼굴이 보이게 창이 열린 동안에만 켬
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shop")
	TObjectPtr<UPointLightComponent> ShopLight;

	UPROPERTY(EditAnywhere, Category = "Shop")
	FText ShopName;

	UPROPERTY(EditAnywhere, Category = "Shop")
	FText KeeperName;

	UPROPERTY(EditAnywhere, Category = "Shop", meta = (MultiLine = "true"))
	FText Greeting;

	// 비행선 없이 날마다 자리를 지킴 (예: 광장의 가게)
	UPROPERTY(EditAnywhere, Category = "Shop")
	bool bResident = false;

	// 파는 물건. 가격은 아이템 데이터의 BuyPrice 사용
	UPROPERTY(EditAnywhere, Category = "Shop")
	TArray<TObjectPtr<URootItemData>> Stock;

	// 드물게 하나만 가져오는 물건
	UPROPERTY(EditAnywhere, Category = "Shop")
	TArray<FRootRareGoods> RareStock;

	// 가구 탭에서 파는 가구와 장식. 비어 있으면 탭이 나오지 않음
	UPROPERTY(EditAnywhere, Category = "Shop")
	TArray<TObjectPtr<URootBuildableData>> Furniture;

	// 드물게 가구 탭에 함께 나오는 가구 (예: 주크박스)
	UPROPERTY(EditAnywhere, Category = "Shop")
	TObjectPtr<URootBuildableData> RareFurniture;

	UPROPERTY(EditAnywhere, Category = "Shop", meta = (ClampMin = "0", ClampMax = "1"))
	float RareFurnitureChance = 0.2f;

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
	// 광장의 가게에서 산 것을 퀘스트에 알림
	void ReportPurchase() const;

	bool IsVisitDay(int32 Day) const;
	bool HasRareFurniture() const;
	void WearHat();
	void SpawnAirship();
	void UpdatePresence();
	void PlayIdle();

	UFUNCTION()
	void HandleWeatherChanged(URootWeatherData* NewWeather);

	UPROPERTY(Transient)
	TObjectPtr<ARootAirship> Airship;

	FTimerHandle GestureTimerHandle;
	bool bPresent = false;
};
