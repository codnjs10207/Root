#include "Core/RootUserSettings.h"

#include "Core/RootKeys.h"
#include "CoreGlobals.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/App.h"

namespace
{
	constexpr int32 RootBestQuality = 3;

	// 품질 단계마다의 렌더링 비율. 0이면 엔진이 정함
	constexpr float RootPresetScales[] = { 50.0f, 70.0f, 0.0f, 0.0f };

	const FIntPoint RootSmallestWindow(1280, 720);
}

URootUserSettings& URootUserSettings::Get()
{
	// 에디터를 켠 채로 DefaultEngine.ini를 바꾸면 아직 엔진의 기본 클래스일 수 있음
	URootUserSettings* Settings = Cast<URootUserSettings>(UGameUserSettings::GetGameUserSettings());
	return Settings ? *Settings : *GetMutableDefault<URootUserSettings>();
}

void URootUserSettings::SetToDefaults()
{
	Super::SetToDefaults();
	ResetSound();
	ResetPicture();
	ResetControls();
	ResetDisplay();
}

void URootUserSettings::ApplyNonResolutionSettings()
{
	Super::ApplyNonResolutionSettings();
	if (GetRenderScale() <= 0.0f)
	{
		// 엔진은 0을 받으면 아무것도 하지 않아 전에 정한 비율이 남으므로 직접 지움
		if (IConsoleVariable* ScreenPercentage = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage")))
		{
			ScreenPercentage->Unset(ECVF_SetByScalability);
		}
	}
	ApplyBackgroundVolume();
}

void URootUserSettings::ApplyBackgroundVolume() const
{
	FApp::SetUnfocusedVolumeMultiplier(bMuteInBackground ? 0.0f : 1.0f);
}

void URootUserSettings::ResetSound()
{
	MasterVolume = 0.8f;
	MusicVolume = 0.6f;
	EffectVolume = 0.9f;
	AmbientVolume = 0.8f;
	InterfaceVolume = 0.7f;
	bMuteInBackground = true;
	bDialogueVoice = true;
}

void URootUserSettings::ResetPicture()
{
	SetQualityPreset(RootBestQuality);
	SetFrameRateLimit(0.0f);
	SetVSyncEnabled(false);
	bCameraShake = true;
}

void URootUserSettings::ResetControls()
{
	MouseSensitivity = 1.0f;
	bInvertLook = false;
	ChangedKeys.Empty();
	FRootKeys::OnChanged().Broadcast();
}

void URootUserSettings::ResetDisplay()
{
	bShowMinimap = true;
	bFirstPerson = false;
}

int32 URootUserSettings::GetQualityPreset() const
{
	const int32 Levels[] =
	{
		GetViewDistanceQuality(), GetShadowQuality(), GetGlobalIlluminationQuality(), GetReflectionQuality(), GetAntiAliasingQuality(),
		GetPostProcessingQuality(), GetTextureQuality(), GetVisualEffectQuality(), GetFoliageQuality(), GetShadingQuality()
	};
	for (const int32 Level : Levels)
	{
		if (Level != Levels[0])
		{
			return INDEX_NONE;
		}
	}
	return FMath::Clamp(Levels[0], 0, RootBestQuality);
}

void URootUserSettings::SetQualityPreset(int32 Level)
{
	const int32 Preset = FMath::Clamp(Level, 0, RootBestQuality);
	SetOverallScalabilityLevel(Preset);
	SetRenderScale(RootPresetScales[Preset]);
}

FIntPoint URootUserSettings::GetMonitorResolution() const
{
	// 전체 화면에서는 GetDesktopResolution이 지금 바꾼 해상도를 반환함
	if (GetFullscreenMode() == EWindowMode::Fullscreen && FSlateApplication::IsInitialized())
	{
		FDisplayMetrics Metrics;
		FSlateApplication::Get().GetCachedDisplayMetrics(Metrics);
		for (const FMonitorInfo& Monitor : Metrics.MonitorInfo)
		{
			if (Monitor.bIsPrimary && Monitor.NativeWidth > 0 && Monitor.NativeHeight > 0)
			{
				return FIntPoint(Monitor.NativeWidth, Monitor.NativeHeight);
			}
		}
	}
	return GetDesktopResolution();
}

TArray<FIntPoint> URootUserSettings::GetResolutions(EWindowMode::Type WindowMode)
{
	const FIntPoint Desktop = Get().GetMonitorResolution();
	if (WindowMode == EWindowMode::WindowedFullscreen)
	{
		return { Desktop };
	}

	TArray<FIntPoint> Supported;
	UKismetSystemLibrary::GetSupportedFullscreenResolutions(Supported);
	TArray<FIntPoint> Resolutions;
	for (const FIntPoint& Resolution : Supported)
	{
		// 모니터와 같은 크기의 창은 제목 줄이 화면 밖으로 나감
		if (WindowMode == EWindowMode::Fullscreen || (Resolution.X < Desktop.X && Resolution.Y < Desktop.Y))
		{
			Resolutions.AddUnique(Resolution);
		}
	}
	if (Resolutions.IsEmpty())
	{
		Resolutions.Add(WindowMode == EWindowMode::Fullscreen ? Desktop : RootSmallestWindow);
	}
	Resolutions.Sort([](const FIntPoint& Left, const FIntPoint& Right)
	{
		return Left.X != Right.X ? Left.X < Right.X : Left.Y < Right.Y;
	});
	return Resolutions;
}

void URootUserSettings::ApplyVideoMode(const FIntPoint& Resolution, EWindowMode::Type WindowMode)
{
	SetScreenResolution(Resolution);
	SetFullscreenMode(WindowMode);

	// 에디터 안의 Play에서는 값만 바꿈
	if (!GIsEditor)
	{
		ApplyResolutionSettings(false);
	}
}

void URootUserSettings::KeepVideoMode()
{
	ConfirmVideoMode();
	SaveSettings();
}

void URootUserSettings::Commit()
{
	// 에디터 안의 Play에서 적용하면 에디터 자체의 화면 품질이 바뀜
	if (GIsEditor)
	{
		ApplyBackgroundVolume();
	}
	else
	{
		// 해상도까지 다시 적용하면 끌어서 늘려 둔 창의 크기가 되돌아감
		ApplyNonResolutionSettings();
	}
	SaveSettings();
}
