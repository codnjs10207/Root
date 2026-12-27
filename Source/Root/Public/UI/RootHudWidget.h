#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootHudWidget.generated.h"

class ARootGameState;
class ARootPlayerState;
enum class ERootBanner : uint8;
class UImage;
class UProgressBar;
class URootAchievementWidget;
class URootBannerWidget;
class URootPlaceWidget;
class URootQuestTrackerWidget;
class URootStatusWidget;
class URootWeatherData;
class UTextBlock;
class UVerticalBox;
struct FRootAchievement;

// 플레이 중 항상 보이는 화면. 상태 판과 퀘스트, 코인, 씨앗, 상호작용 안내, 알림을 표시
UCLASS(Abstract)
class ROOT_API URootHudWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 화면에 잠깐 나타났다 사라지는 알림
	void ShowMessage(const FText& Message);

	// 새로 들어선 장소의 이름을 화면 위쪽에 서서히 보여 줌
	void ShowPlace(const FText& PlaceName);

	// 화면이 비면 나타나는 큰 알림
	void ShowBanner(ERootBanner Kind, const FText& Title, const FText& Detail);

	// 화면 왼쪽 아래의 작은 판에 이룬 도전과제를 차례로 알림
	void ShowAchievements(const TArray<const FRootAchievement*>& Achievements);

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

	// 퀘스트 표시를 놓을 자리. 위젯이 없으면 표시하지 않음
	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> QuestText;

	UPROPERTY(EditDefaultsOnly, Category = "HUD", meta = (ClampMin = "0.5", Units = "s"))
	float MessageDuration = 3.0f;

private:
	ARootGameState* GetRootGameState() const;
	ARootPlayerState* GetRootPlayerState() const;

	// 글자가 하늘이나 바닥에 묻히지 않게 뒤에 판을 댐
	void ApplyStyle();

	// 왼쪽 위의 시계와 날짜, 날씨, 막대, 함께 다니는 펫
	void CreateStatusPanel();

	// 오른쪽 위 코인 아래의 퀘스트와 호감도 표시
	void CreateQuestTracker();

	void UpdatePrompt();
	void UpdateMessage(float DeltaTime);
	void UpdateQuest();

	// 화면에 적힌 키 이름을 설정에서 정한 키로 바꿈
	void UpdateKeys();

	// 화면 위쪽 가운데에 보스의 이름과 내구도를 만듦. 싸우는 동안에만 보임
	void CreateBossPanel();
	void UpdateBoss();

	// 1인칭에서 겨누는 곳을 알려 주는 화면 가운데의 작은 점
	void CreateAimDot();
	void UpdateAimDot();

	void CreatePlacePanel();
	void CreateBannerPanel();
	void UpdateBanner();
	void CreateAchievementPanel();

	// 창이 열려 있거나 자는 중이 아니어서 새 알림을 띄워도 되는지
	bool CanShowNotice() const;

	// 코인 판의 왼쪽에 벌거나 쓴 만큼을 잠깐 띄우는 글
	void CreateCoinDelta();
	void UpdateCoins(float DeltaTime);
	void SetShownCoins(int32 NewShownCoins);
	void HandleCoinsMoved(int32 Amount);

	UFUNCTION()
	void HandleWeatherChanged(URootWeatherData* NewWeather);

	UFUNCTION()
	void HandleInventoryChanged();

	UFUNCTION()
	void HandleCoinsChanged(int32 NewCoins);

	UPROPERTY(Transient)
	TObjectPtr<URootStatusWidget> StatusWidget;

	UPROPERTY(Transient)
	TObjectPtr<UImage> AimDot;

	UPROPERTY(Transient)
	TObjectPtr<URootQuestTrackerWidget> QuestTracker;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> BossPanel;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> BossText;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> BossBar;

	UPROPERTY(Transient)
	TObjectPtr<URootPlaceWidget> PlaceWidget;

	UPROPERTY(Transient)
	TObjectPtr<URootBannerWidget> BannerWidget;

	UPROPERTY(Transient)
	TObjectPtr<URootAchievementWidget> AchievementWidget;

	// CoinText를 감싼 판. 코인 그림까지 함께 움직임
	UPROPERTY(Transient)
	TObjectPtr<UWidget> CoinPlate;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CoinDeltaText;

	int32 ShownCoins = 0;
	int32 TargetCoins = 0;
	int32 CoinRollStart = 0;
	float CoinRollTimeLeft = 0.0f;
	int32 CoinDelta = 0;

	// 음수면 띄우지 않는 중
	float CoinDeltaTime = -1.0f;

	float MessageAge = 0.0f;
	float MessageTimeLeft = 0.0f;
};
