#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Subsystems/WorldSubsystem.h"
#include "RootUIMotion.generated.h"

class UBorder;
class UButton;
class UCanvasPanel;
class UWidget;

enum class ERootMotion : uint8
{
	// 조금 작은 데서 살짝 넘치게 커지며 나타남
	Open,

	// 조금 작아지며 사라짐
	Close,

	// 아래에서 올라오며 나타남
	Rise,

	// 제자리에서 톡 커졌다 돌아옴
	Pop
};

// 닫힌 창의 겉모습만 잠깐 남겨 두고 사라지게 함. 창의 기능은 이미 끝난 뒤라 누를 수 없음
UCLASS()
class ROOT_API URootLeavingWindowWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 창을 화면에 보이던 자리 그대로 옮겨 받음. 보인 적이 없는 창은 받지 않음
	void Take(UBorder& Window);

protected:
	virtual void NativeOnInitialized() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> Canvas;
};

// 창, 버튼, 판의 짧은 움직임을 한곳에서 재생. 움직임이 끝나면 원래 크기와 자리로 돌려놓음
UCLASS()
class ROOT_API URootUIMotion : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	// Amount는 Pop에서 커지는 비율, Rise에서 올라오는 거리. 0이면 기본값
	static void Play(UWidget& Widget, ERootMotion Motion, float Amount = 0.0f);

	// Widget 안의 톱니 틀 창을 모두 나타나게 함
	static void OpenWindows(const UUserWidget& Widget);

	// 화면에서 치우기 바로 전에 호출. 창의 겉모습만 남아 ZOrder의 높이에서 사라짐
	static void CloseWindows(const UUserWidget& Widget, int32 ZOrder);

	// 마우스를 올리면 커지고 누르면 작아지게 함
	static void AddButton(UButton& Button);

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FMotion
	{
		TWeakObjectPtr<UWidget> Widget;
		ERootMotion Type = ERootMotion::Open;
		float Amount = 0.0f;
		float Time = 0.0f;
	};

	struct FButtonState
	{
		TWeakObjectPtr<UButton> Button;
		float Age = 0.0f;
		float Hover = 0.0f;
		float Press = 0.0f;
		bool bHovered = false;
	};

	static URootUIMotion* Find(const UWidget& Widget);
	static float GetDuration(ERootMotion Type);
	static void Apply(UWidget& Widget, const FMotion& Motion);
	void UpdateButton(FButtonState& State, float DeltaTime) const;

	TArray<FMotion> Motions;
	TArray<FButtonState> Buttons;
};
