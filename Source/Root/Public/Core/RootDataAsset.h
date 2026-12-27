#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "RootDataAsset.generated.h"

// 화면에 나오는 글이 든 데이터 에셋의 공통 부모. 적어 둔 한국어가 게임의 언어를 따라 바뀌게 함
UCLASS(Abstract)
class ROOT_API URootDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual void PostLoad() override;
};
