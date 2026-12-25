#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "RootSaveSubsystem.generated.h"

class ARootPlayerState;

// 맵마다 저장 파일 하나를 두고 진행 상황을 저장하고 불러옴
UCLASS()
class ROOT_API URootSaveSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	// 맵의 모든 액터가 BeginPlay를 마친 뒤 호출해야 함
	// 불러올 저장이 없으면 false 반환
	bool LoadProgress();
	void SaveProgress();
	void DeleteProgress();
	bool HasProgress() const;

	// 무기가 아이템이 되기 전에 저장한 강화 단계. 그런 저장이 아니면 0
	int32 GetLegacyWeaponTier() const { return LegacyWeaponTier; }

	// 주운 아이템이나 연 상자가 다시 나타나지 않도록 남은 개수를 기록
	void RecordRemaining(const AActor* Source, int32 RemainingCount);

	// 맵에 처음부터 놓여 있던 액터를 옮긴 자리를 기록. 지은 건물과 떨어진 아이템은 따로 저장하므로 무시
	void RecordMoved(const AActor& Target);

private:
	void RestoreMovedActors();
	FString GetSlotName() const;
	ARootPlayerState* GetLocalPlayerState() const;

	UPROPERTY(Transient)
	TMap<FName, int32> RemainingCounts;

	UPROPERTY(Transient)
	TMap<FName, FTransform> MovedActors;

	int32 LegacyWeaponTier = 0;
};
