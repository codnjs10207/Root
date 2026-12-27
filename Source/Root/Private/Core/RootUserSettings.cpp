#include "Core/RootUserSettings.h"

#include "CoreGlobals.h"
#include "Misc/App.h"

URootUserSettings& URootUserSettings::Get()
{
	// 에디터를 켠 채로 DefaultEngine.ini를 바꾸면 아직 엔진의 기본 클래스일 수 있음
	URootUserSettings* Settings = Cast<URootUserSettings>(UGameUserSettings::GetGameUserSettings());
	return Settings ? *Settings : *GetMutableDefault<URootUserSettings>();
}

void URootUserSettings::SetToDefaults()
{
	Super::SetToDefaults();
	ResetGameSettings();
}

void URootUserSettings::ApplyNonResolutionSettings()
{
	Super::ApplyNonResolutionSettings();
	ApplyBackgroundVolume();
}

void URootUserSettings::ApplyBackgroundVolume() const
{
	FApp::SetUnfocusedVolumeMultiplier(bMuteInBackground ? 0.0f : 1.0f);
}

void URootUserSettings::ResetGameSettings()
{
	MasterVolume = 0.8f;
	MusicVolume = 0.6f;
	EffectVolume = 0.9f;
	AmbientVolume = 0.8f;
	InterfaceVolume = 0.7f;
	bMuteInBackground = true;
	bDialogueVoice = true;
	MouseSensitivity = 1.0f;
	bInvertLook = false;
	bCameraShake = true;
	bShowMinimap = true;
}

void URootUserSettings::Commit()
{
	// 에디터 안의 Play에서 적용하면 에디터 자체의 화면 품질이 바뀜
	if (GIsEditor)
	{
		SaveSettings();
		ApplyBackgroundVolume();
	}
	else
	{
		ApplySettings(false);
	}
}
