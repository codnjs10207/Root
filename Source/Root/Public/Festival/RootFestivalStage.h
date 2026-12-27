#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootFestivalStage.generated.h"

class UMaterialInterface;

enum class ERootFestival : uint8;

// 광장을 축제의 모습으로 바꿈. 같은 맵에서 축제 태그가 붙은 액터를 날짜에 맞춰 보이거나 숨김
// 태그는 FestivalDay_Lantern(당일)이나 FestivalNotice_Lantern(7일 전부터 당일까지)처럼 적음
UCLASS()
class ROOT_API ARootFestivalStage : public AActor
{
	GENERATED_BODY()

public:
	ARootFestivalStage();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	struct FProp
	{
		TWeakObjectPtr<AActor> Actor;
		ERootFestival Festival;
		bool bNotice;
	};

	void Refresh(int32 Day);

	// 글이 새겨진 포스터를 지금 언어의 그림으로 바꿈
	void RefreshPosters();

	UFUNCTION()
	void HandleDayChanged(int32 NewDay);

	TArray<FProp> Props;

	// 순서는 ERootFestival의 Lantern, Race, Harvest, Ball
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInterface>> Posters;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInterface>> EnglishPosters;

	FDelegateHandle LanguageHandle;
};
