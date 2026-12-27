#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "RootUserSettings.generated.h"

// 설정 창에서 바꾸는 값. 저장 파일과 따로 GameUserSettings.ini에 남음
// 창 모드와 화면 품질은 부모 클래스의 값을 그대로 씀
UCLASS()
class ROOT_API URootUserSettings : public UGameUserSettings
{
	GENERATED_BODY()

public:
	static URootUserSettings& Get();

	virtual void SetToDefaults() override;
	virtual void ApplyNonResolutionSettings() override;

	// 설정 창의 탭마다 따로 기본값으로 되돌림. 해상도와 창 모드는 그대로 둠
	void ResetSound();
	void ResetPicture();
	void ResetControls();
	void ResetDisplay();

	// 0(낮음)에서 3(최고). 항목마다 단계가 다르면 INDEX_NONE
	int32 GetQualityPreset() const;
	void SetQualityPreset(int32 Level);

	// 화면보다 작게 그린 뒤 키우는 비율(%). 0이면 모니터에 맞춰 엔진이 정함
	float GetRenderScale() const { return ScalabilityQuality.ResolutionQuality; }
	void SetRenderScale(float Percentage) { ScalabilityQuality.ResolutionQuality = Percentage; }

	// 모니터의 해상도. 전체 화면으로 작게 바꾼 동안에도 모니터 본래의 크기
	FIntPoint GetMonitorResolution() const;

	// 고를 수 있는 해상도. 작은 것부터. 테두리 없는 창은 늘 모니터의 해상도
	static TArray<FIntPoint> GetResolutions(EWindowMode::Type WindowMode);

	// 화면만 바꾸고 저장하지 않음. KeepVideoMode를 불러야 다음에 켤 때도 남음
	void ApplyVideoMode(const FIntPoint& Resolution, EWindowMode::Type WindowMode);
	void KeepVideoMode();

	float GetEffectVolume() const { return MasterVolume * EffectVolume; }
	float GetAmbientVolume() const { return MasterVolume * AmbientVolume; }
	float GetInterfaceVolume() const { return MasterVolume * InterfaceVolume; }

	// 배경음은 효과음보다 뒤에 깔리도록 전체적으로 낮춤
	float GetMusicVolume() const { return MasterVolume * MusicVolume * 0.6f; }

	// 아래 음량은 모두 0에서 1
	UPROPERTY(Config)
	float MasterVolume = 0.8f;

	UPROPERTY(Config)
	float MusicVolume = 0.6f;

	UPROPERTY(Config)
	float EffectVolume = 0.9f;

	UPROPERTY(Config)
	float AmbientVolume = 0.8f;

	UPROPERTY(Config)
	float InterfaceVolume = 0.7f;

	UPROPERTY(Config)
	bool bMuteInBackground = true;

	// 대사가 찍힐 때 주민의 말소리를 냄
	UPROPERTY(Config)
	bool bDialogueVoice = true;

	// 1이 기본 속도
	UPROPERTY(Config)
	float MouseSensitivity = 1.0f;

	UPROPERTY(Config)
	bool bInvertLook = false;

	UPROPERTY(Config)
	bool bCameraShake = true;

	UPROPERTY(Config)
	bool bShowMinimap = true;

	// 주인공의 눈으로 봄. URootViewComponent가 읽음
	UPROPERTY(Config)
	bool bFirstPerson = false;

	// 바꾼 키만 담음. 동작의 이름과 키의 이름이며 FRootKeys로 읽고 씀
	UPROPERTY(Config)
	TMap<FName, FName> ChangedKeys;

	// 저장하고, 에디터가 아니면 화면 품질까지 적용. 해상도와 창 모드는 ApplyVideoMode로 바꿈
	void Commit();

private:
	void ApplyBackgroundVolume() const;
};
