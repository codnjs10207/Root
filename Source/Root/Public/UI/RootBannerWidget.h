#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootBannerWidget.generated.h"

class UImage;
class UOverlay;
class UTextBlock;
class UTexture2D;

enum class ERootBanner : uint8
{
	Quest,
	LevelUp
};

// 퀘스트를 끝내거나 레벨이 오르면 화면 위쪽에 펼쳐지는 띠. 여러 개가 겹치면 차례로 보여 줌
UCLASS()
class ROOT_API URootBannerWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	URootBannerWidget(const FObjectInitializer& ObjectInitializer);

	// 바로 뜨지 않고 줄을 섬. 화면이 비었을 때 ShowNext를 불러야 나타남
	void Enqueue(ERootBanner Kind, const FText& Title, const FText& Detail);

	// 떠 있는 것이 없고 기다리는 것이 있는지
	bool IsWaiting() const;
	void ShowNext();

	// 펼쳐진 띠를 창이 가리는 동안 감추고 시간을 멈춤
	void SetPaused(bool bPaused);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	struct FBanner
	{
		ERootBanner Kind = ERootBanner::Quest;
		FText Title;
		FText Detail;
	};

	struct FSpark
	{
		FVector2D Start = FVector2D::ZeroVector;
		float Delay = 0.0f;
		float Size = 1.0f;
	};

	UImage* AddImage(UOverlay& Layers, UTexture2D* Texture, const FVector2D& Size) const;
	UTextBlock* AddText(UOverlay& Layers, int32 FontSize) const;
	void ApplyTime();

	UPROPERTY()
	TObjectPtr<UTexture2D> BandTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> GearTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> SparkTexture;

	UPROPERTY(Transient)
	TObjectPtr<UImage> Band;

	UPROPERTY(Transient)
	TObjectPtr<UImage> LeftGear;

	UPROPERTY(Transient)
	TObjectPtr<UImage> RightGear;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> SparkImages;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> KindText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DetailText;

	TArray<FSpark> Sparks;
	TArray<FBanner> Queue;
	float ShownTime = 0.0f;
};
