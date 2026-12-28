#pragma once

#include "CoreMinimal.h"
#include "Player/RootAppearanceComponent.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "RootSaveSlots.generated.h"

class URootSaveGame;

// 세이브 목록에 보여 줄 내용
struct FRootSaveSummary
{
	int32 Number = 0;

	// 비어 있으면 처음 이름
	FString FarmName;
	int32 Day = 1;
	int32 Coins = 0;
	double PlaySeconds = 0.0;

	// 세계 표준시. 이 값이 없던 때의 저장이면 0
	FDateTime SavedAt = FDateTime(0);
	FRootAppearance Appearance;
};

// 여러 세이브 중 지금 쓰는 것을 기억함. 맵을 다시 열어도 남음
// 1번 세이브는 세이브가 하나뿐이던 때의 파일 이름을 그대로 씀
UCLASS()
class ROOT_API URootSaveSlots : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	// 농장 이름의 가장 긴 글자 수
	static constexpr int32 MaxNameLength = 16;

	static URootSaveSlots& Get(const UObject& WorldContext);

	// 이 맵의 세이브. 최근에 저장한 것이 먼저. 읽지 못하는 파일은 빠지지만 지우거나 덮어쓰지 않음
	TArray<FRootSaveSummary> GetSaves() const;

	bool IsSelected() const { return Number > 0; }
	int32 GetNumber() const { return Number; }
	const FString& GetFarmName() const { return FarmName; }
	FString GetSlotName() const { return MakeSlotName(Number); }

	// 고른 세이브가 이 맵에 없으면 가장 최근 것을 고르고, 하나도 없으면 새 세이브를 준비함
	void EnsureSelection();
	void Select(const FRootSaveSummary& Save);

	// 빈 번호를 고름. 파일은 처음 저장할 때 생김
	void BeginNew(const FString& NewFarmName, bool bNewSkipIntro = false);

	// 새 농장을 만들 때 인트로를 생략하기로 했는지. 맵을 다시 열어도 남음
	bool ShouldSkipIntro() const { return bSkipIntro; }

	bool RenameFarm(int32 SaveNumber, const FString& NewFarmName);
	bool Delete(int32 SaveNumber);

	// 이름을 짓지 않았으면 처음 이름을 보여 줌
	static FText GetDisplayName(const FString& Name);

private:
	FString MakeSlotName(int32 SaveNumber) const;

	// 저장 파일이 있는 번호. 읽지 못하는 파일도 들어 있음
	TArray<int32> FindNumbers() const;
	URootSaveGame* Load(int32 SaveNumber) const;

	int32 Number = 0;
	FString FarmName;
	bool bSkipIntro = false;
};
