#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Player/RootAppearanceComponent.h"
#include "RootMirrorWidget.generated.h"

class ARootMirror;
class ARootPlayerState;
class UBorder;
class UHorizontalBox;
class UImage;
class UTextBlock;
class UTexture2D;
class URootColorWheelWidget;
class UVerticalBox;

// 거울 앞에서 모자, 몸 색상, 눈빛 색상, 악세서리를 화살표로 바꾸는 창
// 바꿀 때마다 왼쪽의 캐릭터가 포즈를 잡고, 캐릭터 쪽을 끌면 돌아봄
UCLASS()
class ROOT_API URootMirrorWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 화면에 추가하기 전에 호출
	void SetMirror(ARootMirror* NewMirror) { Mirror = NewMirror; }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	struct FOption
	{
		FText Name;
		UTexture2D* Icon = nullptr;
		FLinearColor Color = FLinearColor::White;

		// 박물관에 전시해야 하는 유물의 수
		int32 RequiredExhibits = 0;
	};

	// 화살표로 넘기는 한 줄. Value는 FRootAppearance에서 이 줄이 쓰는 값
	struct FRow
	{
		int32 FRootAppearance::* Value;
		TArray<FOption> Options;

		// 색을 직접 고를 수 있는 줄이면 그 색이 저장되는 곳, 아니면 nullptr
		FColor FRootAppearance::* CustomColor = nullptr;

		UTextBlock* NameText = nullptr;
		UImage* Picture = nullptr;

		// 바꾼 뒤에 캐릭터가 서는 방향
		float ViewYaw = 0.0f;

		// 지금 창에 보이는 순서. 아직 열리지 않은 것을 보는 동안은 캐릭터의 모습과 다름
		int32 ShownIndex = 0;
	};

	void CreateWindow(const URootAppearanceComponent& Appearance);
	UWidget* CreateTitleRow();
	void AddRow(UVerticalBox& Column, const FText& Title, int32 FRootAppearance::* Value, TArray<FOption> Options, float ViewYaw,
		FColor FRootAppearance::* CustomColor = nullptr);
	void AddArrow(UHorizontalBox& Line, const FText& Arrow, int32 RowIndex, int32 Step);

	static TArray<FOption> MakeOptions(const TArray<FRootColorOption>& Colors, const FLinearColor& Tint);
	static TArray<FOption> MakeOptions(const TArray<FRootDecorOption>& Decors);

	void ShowNext(int32 RowIndex, int32 Step);
	void ShowOption(const FRow& Row) const;

	// 색 칸을 누르면 거울 창 대신 색상환을 띄움. 확인을 누르면 거울 창으로 돌아옴
	void OpenColorWheel(int32 RowIndex);
	void CloseColorWheel();
	void SetCustomColor(int32 RowIndex, const FColor& Color);
	void PlayPose() const;
	bool IsUnlocked(const FOption& Option) const;
	void Reset();
	void SetYaw(float NewYaw);

	ARootPlayerState* GetRootPlayerState() const;

	TWeakObjectPtr<ARootMirror> Mirror;
	TArray<FRow> Rows;

	UPROPERTY(Transient)
	TObjectPtr<URootColorWheelWidget> ColorWheel;

	// 화살표가 있는 거울 창
	UPROPERTY(Transient)
	TObjectPtr<UBorder> Window;
	float Yaw = 0.0f;
	float TargetYaw = 0.0f;
	bool bDragging = false;
};
