#pragma once

#include "CoreMinimal.h"
#include "Building/RootFieldMachine.h"
#include "RootSprinkler.generated.h"

// 주변의 마른 작물에 윤활유를 뿌리는 시설
UCLASS()
class ROOT_API ARootSprinkler : public ARootFieldMachine
{
	GENERATED_BODY()

public:
	ARootSprinkler();

protected:
	virtual void WorkOnTile(ARootFarmTile& Tile) override;
};
