#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "RootScreenTransition.generated.h"

class IInputProcessor;
class SImage;

// 화면이 통째로 바뀔 때 창과 HUD까지 모두 덮는 검은 막
// 맵을 다시 열어도 남아 있으므로 타이틀과 게임 사이도 끊기지 않게 이어 줌
UCLASS()
class ROOT_API URootScreenTransition : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static constexpr float DefaultBrightenTime = 0.5f;

	// 화면이 다 어두워지면 Change를 부르고 BrightenTime 동안 다시 밝아짐
	// 이미 어두우면 바로 부르고, 어두워지는 중이면 먼저 부탁한 것 다음에 부름
	static void Play(const UObject& WorldContext, TFunction<void()> Change, float BrightenTime = DefaultBrightenTime);

	// 어두워지는 과정 없이 지금부터 어두운 채로 시작해서 밝아짐
	static void StartDark(const UObject& WorldContext, float BrightenTime = DefaultBrightenTime);

	// Change 안에서 맵을 다시 열거나 게임을 끝낼 때 호출. 새 맵이 열릴 때까지 밝아지지 않음
	static void WaitForLevel(const UObject& WorldContext);

	// 어두워지는 중이거나 어두운 동안 true. 이때는 키와 마우스를 받지 않음
	static bool IsBusy(const UObject& WorldContext);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	enum class EPhase : uint8
	{
		Clear,
		Darkening,
		Dark,
		Brightening
	};

	static URootScreenTransition* Find(const UObject& WorldContext);

	bool Advance(float DeltaTime);
	void RunChanges();
	void SetPhase(EPhase NewPhase);
	void HandleLevelOpened(UWorld* World);

	// 막의 진하기를 화면에 반영
	void ApplyDarkness();
	void ShowCurtain();
	void HideCurtain();

	TSharedPtr<SImage> Curtain;
	TSharedPtr<IInputProcessor> InputBlocker;
	FTSTicker::FDelegateHandle TickerHandle;
	FDelegateHandle LevelOpenedHandle;

	// 다 어두워지면 차례대로 부를 것
	TArray<TFunction<void()>> Changes;

	EPhase Phase = EPhase::Clear;

	// 0이면 막이 없고 1이면 완전히 어두움
	float Darkness = 0.0f;
	float BrightenDuration = DefaultBrightenTime;

	// 완전히 어두워진 뒤의 시간과 프레임 수
	float DarkTime = 0.0f;
	int32 DarkFrames = 0;
	bool bWaitingForLevel = false;
};
