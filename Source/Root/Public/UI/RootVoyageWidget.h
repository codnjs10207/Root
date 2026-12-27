#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootVoyageWidget.generated.h"

class ARootSkyDock;
class UImage;
class UTexture2D;
class UVerticalBox;

// 하늘선에서 여는 항해 지도. 왼쪽은 구름 바다의 해도, 오른쪽은 목적지의 모습과 출발 버튼
UCLASS()
class ROOT_API URootVoyageWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	URootVoyageWidget(const FObjectInitializer& ObjectInitializer);

	// 화면에 추가하기 전에 호출
	void SetDock(ARootSkyDock* NewDock);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;

private:
	void FillSide();
	void AddFestivalBanner();
	void AddFact(const FText& Name, const FText& Value);

	UPROPERTY()
	TObjectPtr<UTexture2D> FarmChart;

	UPROPERTY()
	TObjectPtr<UTexture2D> PlazaChart;

	// 글이 새겨진 지도라 영어로 플레이할 때 쓰는 그림이 따로 있음
	UPROPERTY()
	TObjectPtr<UTexture2D> EnglishFarmChart;

	UPROPERTY()
	TObjectPtr<UTexture2D> EnglishPlazaChart;

	UPROPERTY()
	TObjectPtr<UTexture2D> FarmPicture;

	UPROPERTY()
	TObjectPtr<UTexture2D> PlazaPicture;

	// 축제의 배너. ERootFestival의 순서로 등불 축제부터 놓임
	UPROPERTY()
	TArray<TObjectPtr<UTexture2D>> FestivalBanners;

	UPROPERTY(Transient)
	TObjectPtr<UImage> Chart;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> Side;

	UPROPERTY(Transient)
	TWeakObjectPtr<ARootSkyDock> Dock;
};
