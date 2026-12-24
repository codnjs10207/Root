#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootHudWidget.generated.h"

class ARootGameState;
class ARootPlayerState;
class UProgressBar;
class URootWeatherData;
class UTextBlock;

// 플레이 중 항상 보이는 화면. 날짜, 날씨, 내구도, 배터리, 코인, 씨앗, 상호작용 안내, 알림을 표시
UCLASS(Abstract)
class ROOT_API URootHudWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 화면에 잠깐 나타났다 사라지는 알림
	void ShowMessage(const FText& Message);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidget))
	TObjectPtr<UTextBlock> DayText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidget))
	TObjectPtr<UTextBlock> WeatherText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidget))
	TObjectPtr<UTextBlock> SeedText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidget))
	TObjectPtr<UTextBlock> PromptText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidget))
	TObjectPtr<UTextBlock> MessageText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidget))
	TObjectPtr<UTextBlock> CoinText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidget))
	TObjectPtr<UProgressBar> BatteryBar;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidget))
	TObjectPtr<UProgressBar> HealthBar;

	// 진행 중인 퀘스트. 위젯이 없으면 표시하지 않음
	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> QuestText;

	UPROPERTY(EditDefaultsOnly, Category = "HUD", meta = (ClampMin = "0.5", Units = "s"))
	float MessageDuration = 3.0f;

private:
	ARootGameState* GetRootGameState() const;
	ARootPlayerState* GetRootPlayerState() const;

	// 글자가 하늘이나 바닥에 묻히지 않게 뒤에 판을 댐
	void ApplyStyle();

	void UpdateBars();
	void UpdatePrompt();
	void UpdateMessage(float DeltaTime);
	void UpdateQuest();

	UFUNCTION()
	void HandleWeatherChanged(URootWeatherData* NewWeather);

	UFUNCTION()
	void HandleInventoryChanged();

	UFUNCTION()
	void HandleCoinsChanged(int32 NewCoins);

	float MessageTimeLeft = 0.0f;
};
