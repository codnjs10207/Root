#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Engine/Scene.h"
#include "RootPhotoModeWidget.generated.h"

class ACameraActor;
class UBorder;
class UCanvasPanel;
class UHorizontalBox;
class ARootWeatherSky;
class UTextBlock;
class URootButton;
class URootPhotoSkyWidget;
class URootPhotoPoser;
class URootPoseWheelWidget;

// 게임을 멈춰 두고 카메라만 움직여 사진을 찍는 화면. 멈춘 동안에는 게임 쪽 입력이 오지 않으므로 키도 창이 직접 받음
UCLASS()
class ROOT_API URootPhotoModeWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 지금 화면과 똑같이 보이는 카메라를 만들어 그 눈으로 봄. 화면에 추가하기 전에 호출
	// bOutdoors가 아니면 위에서 보는 시점이 없고 멀리 갈 수 없음
	bool Start(bool bOutdoors);

	// 숨긴 캐릭터와 포즈를 되돌림. 카메라는 시점이 돌아가는 동안 남아 있다가 사라짐
	void Finish();

	// 나갈 때 시점이 미끄러져 돌아가기에는 너무 먼 곳에 있는지
	bool IsFarAway() const;

	// 게임과 다른 날씨나 시각을 골랐는지
	bool IsSkyChanged() const { return bSkyChanged; }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnKeyUp(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual void NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseWheel(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	enum class EView : uint8
	{
		Start,
		Slanted,
		Top,

		// 멀리서 농장 전체를 화면 가득 담음. 농장에서만 고를 수 있음
		Far,
		Count
	};

	struct FView
	{
		FVector Location = FVector::ZeroVector;
		FRotator Rotation = FRotator::ZeroRotator;
		float FieldOfView = 90.0f;
	};

	void CreateGuideMarks(UCanvasPanel& Canvas);
	UWidget* CreateButtonRow();
	UWidget* CreateKeyRow();
	UTextBlock* AddKeyHint(UHorizontalBox& Row, const FText& Keys, const FText& Action);

	int32 CountViews() const;
	FView MakeView(EView Kind) const;
	FView MakeFarView(double Aspect) const;
	void MoveToView(EView Kind);
	void SelectView(EView Kind);

	// 농장을 내려다보는 시점에서는 끌면 농장의 가운데를 축으로 돎
	bool IsOrbiting() const { return CurrentKind != EView::Start; }
	FVector GetOrbitCenter() const;
	void Orbit(double Yaw, double Pitch);

	// 벽에 막히면 벽을 따라 미끄러짐
	void MoveCamera(const FVector& Offset);
	void ApplyCamera();
	void ShowNextTone();
	void ToggleSkyPanel();

	// 앉아 있을 때는 몸의 높이가 달라 포즈가 맞지 않음
	bool CanPose() const;
	bool IsHeroOnRight() const;
	void TogglePoseWheel();
	void ClosePoseWheel(int32 NewPose);
	void ToggleHero();
	void SetHeroHidden(bool bHidden);
	void TogglePanel();
	void Shoot();
	void Leave();

	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> Camera;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Panel;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> GuideMarks;

	UPROPERTY(Transient)
	TArray<TObjectPtr<URootButton>> ViewButtons;

	UPROPERTY(Transient)
	TObjectPtr<URootButton> ToneButton;

	UPROPERTY(Transient)
	TObjectPtr<URootButton> HeroButton;

	UPROPERTY(Transient)
	TObjectPtr<URootButton> PoseButton;

	UPROPERTY(Transient)
	TObjectPtr<URootPoseWheelWidget> PoseWheel;

	UPROPERTY(Transient)
	TObjectPtr<URootPhotoPoser> Poser;

	UPROPERTY(Transient)
	TObjectPtr<URootButton> SkyButton;

	UPROPERTY(Transient)
	TObjectPtr<URootPhotoSkyWidget> SkyPanel;

	// 끌 때 무엇이 도는지 알려 주는 글
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TurnHint;

	TWeakObjectPtr<ARootWeatherSky> Sky;

	// 캐릭터의 카메라가 쓰던 색감. 색감을 바꿀 때마다 여기서 다시 시작
	UPROPERTY(Transient)
	FPostProcessSettings PlainSettings;

	// 숨긴 것만 다시 보이도록 기억
	TArray<TWeakObjectPtr<AActor>> HiddenActors;

	EView CurrentKind = EView::Start;
	FView StartView;
	FView CurrentView;

	// 시점 단추를 누르면 GlideStart에서 GlideTarget으로 옮겨 감
	FView GlideStart;
	FView GlideTarget;
	float GlideTime = -1.0f;

	// 카메라가 다닐 수 있는 곳과, 위에서 볼 때 화면에 담을 곳
	FBox Limits = FBox(ForceInit);
	FBox Stage = FBox(ForceInit);

	TSet<FKey> HeldKeys;
	float TargetFieldOfView = 90.0f;
	int32 ToneIndex = 0;
	int32 PoseIndex = INDEX_NONE;
	bool bOutdoorStage = false;

	// 이 구역을 이고 있는 거신의 자리
	TOptional<FVector> TitanLocation;
	bool bTurning = false;
	bool bPanelShown = true;
	bool bPoseWheelOpen = false;
	bool bSkyPanelOpen = false;
	bool bSkyChanged = false;
};
