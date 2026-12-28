#pragma once

#include "CoreMinimal.h"
#include "Building/RootFieldMachine.h"
#include "RootHarvester.generated.h"

// 다 자란 작물을 거둬 앞 칸에 내려놓는 시설. 앞에 컨베이어나 보관함을 둠
UCLASS()
class ROOT_API ARootHarvester : public ARootFieldMachine
{
	GENERATED_BODY()

public:
	ARootHarvester();

	virtual bool CanShareTile(const ARootBuilding& Other) const override;

protected:
	virtual void WorkOnTile(ARootFarmTile& Tile) override;
};
