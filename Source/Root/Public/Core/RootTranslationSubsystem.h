#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "RootTranslationSubsystem.generated.h"

class ULevel;
class ULevelStreaming;

// 맵에 놓은 액터와 게임 중에 생기는 액터에 적어 둔 한국어가 게임의 언어를 따라 바뀌게 함
UCLASS()
class ROOT_API URootTranslationSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void HandleLevelAdded(UWorld* World, const ULevelStreaming* StreamingLevel, ULevel* Level);
	static void TranslateActor(AActor* Actor);
	static void TranslateLevel(const ULevel& Level);

	FDelegateHandle PreSpawnHandle;
	FDelegateHandle SpawnedHandle;
	FDelegateHandle LevelHandle;
};
