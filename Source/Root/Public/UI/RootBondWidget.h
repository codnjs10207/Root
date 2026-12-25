#pragma once

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"
#include "RootBondWidget.generated.h"

class URootAffinityComponent;
class URootResidentData;
class UScrollBox;
class UTexture2D;
struct FRootBond;

// L 키로 여는 호감도 창. 왼쪽에서 주민을 고르면 오른쪽에 하트, 준 선물의 반응, 열린 이야기가 보임
UCLASS()
class ROOT_API URootBondWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	URootBondWidget(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;

private:
	const URootAffinityComponent* GetAffinity() const;
	UWidget* CreateTitleRow();

	// 아직 만나지 않은 주민은 그림자와 물음표로 보임
	UWidget* CreateResidentRow(URootResidentData& Resident);
	UWidget* CreateHearts(const URootResidentData& Resident, float Size);
	void Refresh();
	void RefreshList();
	void ShowResident();
	void AddGifts(const URootResidentData& Resident, const FRootBond& Bond);
	void AddStories(const URootResidentData& Resident, const FRootBond& Bond);
	void AddHeading(const FText& Text);
	void AddLine(const FText& Text, bool bFaint);

	UPROPERTY()
	TObjectPtr<UTexture2D> HeartTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> EmptyHeartTexture;

	UPROPERTY(Transient)
	TObjectPtr<UScrollBox> ResidentList;

	UPROPERTY(Transient)
	TObjectPtr<UScrollBox> Page;

	UPROPERTY(Transient)
	TObjectPtr<URootResidentData> Selected;
};
