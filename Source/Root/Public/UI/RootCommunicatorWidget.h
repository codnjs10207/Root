#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootCommunicatorWidget.generated.h"

class ARootGameState;
class ARootPlayerState;
class UBorder;
class UPanelWidget;
class URootButton;
class URootForecastMapWidget;
class URootWeatherData;
class UTexture2D;
class UVerticalBox;

// 통신기의 초록 화면. 내일 날씨, 받은 의뢰, 퀘스트, 사진 앨범, 집 증축, 지역 정착을 아이콘이나 Tab 키로 고름
UCLASS()
class ROOT_API URootCommunicatorWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	URootCommunicatorWidget(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	// 버튼에 초점이 있어도 Tab 키를 먼저 받음
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	enum class ETab : uint8
	{
		Forecast,
		Commission,
		Quest,
		Album,
		Cabin,
		Settlement,
		Count
	};

	ARootGameState* GetRootGameState() const;
	ARootPlayerState* GetUser() const;

	void ShowTab(ETab NewTab);

	// 다음 화면으로 넘어감. 거꾸로 가려면 Step이 -1
	void StepTab(int32 Step);
	void ShowForecast();
	void ShowCommissions();
	void ShowQuests();
	void ShowAlbum();
	void ShowCabin();
	void ShowSettlement();

	UWidget* CreateRegionRow(URootWeatherData* Region);

	// 모든 동력을 해결하기 전에는 정착 아이콘의 왼쪽 위에 자물쇠를 겹침
	UWidget* CreateTabIcon(ETab Tab);

	UWidget* CreateForecastTable(const ARootGameState& RootGameState);
	UWidget* CreateQuestTile(int32 QuestIndex);
	void AddTitle(const FText& Text, const FText& Note);
	void AddNote(const FText& Text);

	// 화면 색에 맞춘 얇은 테두리의 판
	UBorder* CreateScreenPanel(UWidget& Content, const FMargin& PanelPadding, bool bBright = false);

	UPROPERTY()
	TArray<TObjectPtr<UTexture2D>> TabTextures;

	UPROPERTY()
	TObjectPtr<UTexture2D> LockTexture;

	UPROPERTY(Transient)
	TArray<TObjectPtr<URootButton>> TabButtons;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> Page;

	ETab CurrentTab = ETab::Forecast;
};
