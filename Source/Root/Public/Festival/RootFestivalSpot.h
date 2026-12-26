#pragma once

#include "CoreMinimal.h"
#include "Leisure/RootActivitySpot.h"
#include "RootFestivalSpot.generated.h"

class URootMenuWidget;
class UTexture2D;

// 축제에서 하는 일. 목록 창에서 고르는 것으로 시작함
UCLASS(Abstract)
class ROOT_API ARootFestivalSpot : public ARootActivitySpot
{
	GENERATED_BODY()

protected:
	virtual void Perform(ARootCharacter& Visitor) override;

	// 목록 창의 제목과 맨 위의 글. 다 끝난 뒤의 글은 ResultTitle과 ResultText
	UPROPERTY(EditAnywhere, Category = "Festival")
	FText MenuTitle;

	UPROPERTY(EditAnywhere, Category = "Festival", meta = (MultiLine = "true"))
	FText IntroText;

	// 창을 열 때와 항목을 누를 때마다 부름
	virtual void BuildMenu(URootMenuWidget& Menu, ARootCharacter& Visitor) {}

	// 창이 열린 사이에 이 액터나 방문객이 사라졌으면 OnChosen을 부르지 않음
	void AddChoice(URootMenuWidget& Menu, ARootCharacter& Visitor, const FText& Name, const FText& Detail, bool bAvailable,
		TFunction<void(ARootCharacter&)> OnChosen, const FText& Description = FText::GetEmpty(), UTexture2D* Icon = nullptr);

	// 창의 버튼을 누르는 도중에 다른 창을 열지 않도록 다음 프레임에 열려 있던 창을 닫고 Action을 부름
	void CloseMenuThen(ARootCharacter& Visitor, TFunction<void(ARootCharacter&)> Action);
};
