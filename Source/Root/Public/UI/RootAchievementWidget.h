#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootAchievementWidget.generated.h"

class UImage;
class UTextBlock;
class UTexture2D;
struct FRootAchievement;

// 도전과제를 이루면 화면 왼쪽 아래에 잠깐 뜨는 작은 판. 여러 개를 이루면 차례로 보여 줌
UCLASS()
class ROOT_API URootAchievementWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 바로 뜨지 않고 줄을 섬. 화면이 비었을 때 ShowNext를 불러야 나타남
	void Enqueue(const TArray<const FRootAchievement*>& Achievements);

	// 떠 있는 것이 없고 기다리는 것이 있는지
	bool IsWaiting() const;
	void ShowNext();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	struct FNotice
	{
		FText Title;
		FText Detail;
		TWeakObjectPtr<UTexture2D> Icon;
	};

	void ApplyTime();

	UPROPERTY(Transient)
	TObjectPtr<UImage> Icon;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DetailText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TitleText;

	TArray<FNotice> Queue;
	float ShownTime = 0.0f;
};
