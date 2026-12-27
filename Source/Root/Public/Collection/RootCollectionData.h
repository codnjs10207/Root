#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "RootCollectionData.generated.h"

class UTexture2D;

// 도감의 칸 하나. 가구의 메시까지 한꺼번에 불러오지 않도록 이름으로만 가리킴
USTRUCT(BlueprintType)
struct FRootCollectionEntry
{
	GENERATED_BODY()

	// 아이템, 가구, 펫 속성의 데이터 에셋. 저장 파일에는 이 에셋의 이름이 적힘
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Collection")
	TSoftObjectPtr<UPrimaryDataAsset> Subject;

	// 배경이 투명한 그림. 모으기 전에는 이 그림의 검은 실루엣을 보여 줌
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Collection")
	TSoftObjectPtr<UTexture2D> Icon;

	// Icon에서 투명한 여백을 뺀 자리(0~1). UpdateIconRegions가 채움
	UPROPERTY(VisibleAnywhere, Category = "Collection")
	FBox2f IconRegion{ FVector2f::ZeroVector, FVector2f::UnitVector };

	FName GetId() const { return FName(*Subject.GetAssetName()); }
};

USTRUCT(BlueprintType)
struct FRootCollectionSection
{
	GENERATED_BODY()

	// 비워 두면 소제목 없이 칸만 보임
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Collection")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Collection")
	TArray<FRootCollectionEntry> Entries;
};

USTRUCT(BlueprintType)
struct FRootCollectionPage
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Collection")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Collection")
	TArray<FRootCollectionSection> Sections;
};

// 도감에 나오는 모든 것
UCLASS(BlueprintType)
class ROOT_API URootCollectionData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Collection")
	TArray<FRootCollectionPage> Pages;

	// 그림을 바꾼 뒤 에디터에서 다시 불러야 함. 게임에서는 아무 일도 하지 않음
	UFUNCTION(BlueprintCallable, Category = "Collection", meta = (DevelopmentOnly))
	void UpdateIconRegions();
};
