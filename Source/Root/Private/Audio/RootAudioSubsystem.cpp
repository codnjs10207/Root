#include "Audio/RootAudioSubsystem.h"

#include "Components/AudioComponent.h"
#include "Core/RootUserSettings.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float RootMusicFadeTime = 2.0f;

	// 화면이 어두워지는 사이에 다 줄어들 만큼 짧음
	constexpr float RootMusicStopTime = 0.3f;

	// 글을 읽는 데 거슬리지 않게 낮춘 말소리의 크기
	constexpr float RootVoiceVolume = 0.6f;

	// 연주를 듣는 동안의 배경 음악 크기
	constexpr float RootMusicDuckLevel = 0.04f;
	constexpr float RootPerformanceFadeTime = 0.6f;

	const TCHAR* RootSoundNames[] =
	{
		TEXT("Footstep"), TEXT("Swing"), TEXT("Hit"), TEXT("Dash"), TEXT("Plant"), TEXT("Water"), TEXT("Harvest"), TEXT("Coin"),
		TEXT("Button"), TEXT("Window"), TEXT("Door"), TEXT("Craft"), TEXT("Pet"), TEXT("Thunder"), TEXT("TitanStep"),
		TEXT("BirdSong"), TEXT("BirdFly"), TEXT("Sip"), TEXT("Bite"), TEXT("Paper"), TEXT("Radio"),
		TEXT("TitanVoice"), TEXT("MemoryChime"), TEXT("Pickup"), TEXT("Land"), TEXT("Portal"),
		TEXT("WindowClose"), TEXT("Hover"), TEXT("CoinRoll"), TEXT("QuestDone"), TEXT("LevelUp"), TEXT("Notice"),
		TEXT("SlotSelect"), TEXT("Heart"), TEXT("FootstepWood"), TEXT("Shutter")
	};
	static_assert(UE_ARRAY_COUNT(RootSoundNames) == static_cast<int32>(ERootSound::Count));

	const TCHAR* RootMusicNames[] = { TEXT("Title"), TEXT("Farm"), TEXT("Dungeon"), TEXT("Plaza"), TEXT("PlazaNight"),
		TEXT("FestivalLantern"), TEXT("FestivalRace"), TEXT("FestivalHarvest"), TEXT("FestivalBall") };
	static_assert(UE_ARRAY_COUNT(RootMusicNames) == static_cast<int32>(ERootMusic::Count));

	USoundWave* FindSoundAsset(const TCHAR* Folder, const TCHAR* Prefix, const TCHAR* Name)
	{
		const FString Path = FString::Printf(TEXT("/Game/Root/Audio/%s/%s%s.%s%s"), Folder, Prefix, Name, Prefix, Name);
		return ConstructorHelpers::FObjectFinderOptional<USoundWave>(*Path).Get();
	}

	// 설정 창에서 정한 소리의 갈래별 크기
	float GetVolume(ERootSound Sound)
	{
		const URootUserSettings& Settings = URootUserSettings::Get();
		switch (Sound)
		{
		case ERootSound::Button:
		case ERootSound::Window:
		case ERootSound::WindowClose:
		case ERootSound::Hover:
		case ERootSound::Notice:
		case ERootSound::SlotSelect:
			return Settings.GetInterfaceVolume();
		case ERootSound::Thunder:
		case ERootSound::TitanStep:
		case ERootSound::BirdSong:
			return Settings.GetAmbientVolume();
		default:
			return Settings.GetEffectVolume();
		}
	}

	float PickPitch(float PitchSpread)
	{
		return 1.0f + FMath::FRandRange(-PitchSpread, PitchSpread);
	}
}

URootAudioSubsystem::URootAudioSubsystem()
{
	for (const TCHAR* Name : RootSoundNames)
	{
		Sounds.Add(FindSoundAsset(TEXT("SFX"), TEXT("SW_"), Name));
	}
	for (const TCHAR* Name : RootMusicNames)
	{
		Tracks.Add(FindSoundAsset(TEXT("BGM"), TEXT("BGM_"), Name));
	}

	Attenuation = CreateDefaultSubobject<USoundAttenuation>(TEXT("Attenuation"));
	Attenuation->Attenuation.AttenuationShapeExtents = FVector(400.0);
	Attenuation->Attenuation.FalloffDistance = 2200.0f;
}

bool URootAudioSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

const URootAudioSubsystem* URootAudioSubsystem::Find(const UObject* Source)
{
	const UWorld* World = Source ? Source->GetWorld() : nullptr;
	return World ? World->GetSubsystem<URootAudioSubsystem>() : nullptr;
}

void URootAudioSubsystem::Play(const UObject* Source, ERootSound Sound, float Volume, float PitchSpread, float Pitch)
{
	const URootAudioSubsystem* Audio = Find(Source);
	USoundWave* Wave = Audio ? Audio->Sounds[static_cast<int32>(Sound)].Get() : nullptr;
	if (Wave)
	{
		UGameplayStatics::PlaySound2D(Source, Wave, Volume * GetVolume(Sound), Pitch * PickPitch(PitchSpread));
	}
}

UAudioComponent* URootAudioSubsystem::PlayVoice(const UObject* Source, USoundBase* Voice, float Pitch)
{
	const URootUserSettings& Settings = URootUserSettings::Get();
	return Voice && Settings.bDialogueVoice
		? UGameplayStatics::SpawnSound2D(Source, Voice, RootVoiceVolume * Settings.GetInterfaceVolume(), Pitch)
		: nullptr;
}

void URootAudioSubsystem::PlayAt(const UObject* Source, ERootSound Sound, const FVector& Location, float Volume, float PitchSpread)
{
	const URootAudioSubsystem* Audio = Find(Source);
	USoundWave* Wave = Audio ? Audio->Sounds[static_cast<int32>(Sound)].Get() : nullptr;
	if (Wave)
	{
		UGameplayStatics::PlaySoundAtLocation(Source, Wave, Location, FRotator::ZeroRotator,
			Volume * GetVolume(Sound), PickPitch(PitchSpread), 0.0f, Audio->Attenuation);
	}
}

void URootAudioSubsystem::PlaySoundAt(USoundBase* Sound, const FVector& Location, USoundAttenuation* Reach) const
{
	if (Sound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, Location, FRotator::ZeroRotator,
			URootUserSettings::Get().GetEffectVolume(), 1.0f, 0.0f, Reach ? Reach : Attenuation.Get());
	}
}

void URootAudioSubsystem::PlayPerformance(USoundBase* Sound, const FVector& Location)
{
	StopPerformance();
	if (!Sound)
	{
		return;
	}

	PerformancePlayer = UGameplayStatics::SpawnSoundAtLocation(this, Sound, Location, FRotator::ZeroRotator,
		URootUserSettings::Get().GetEffectVolume(), 1.0f, 0.0f, Attenuation);
	if (MusicPlayer)
	{
		MusicPlayer->AdjustVolume(RootPerformanceFadeTime, RootMusicDuckLevel);
	}
	GetWorld()->GetTimerManager().SetTimer(PerformanceTimer, this, &URootAudioSubsystem::StopPerformance, Sound->GetDuration(), false);
}

void URootAudioSubsystem::StopPerformance()
{
	if (!GetWorld()->GetTimerManager().IsTimerActive(PerformanceTimer) && !PerformancePlayer)
	{
		return;
	}

	GetWorld()->GetTimerManager().ClearTimer(PerformanceTimer);
	if (PerformancePlayer)
	{
		PerformancePlayer->FadeOut(RootPerformanceFadeTime, 0.0f);
		PerformancePlayer = nullptr;
	}
	if (MusicPlayer)
	{
		MusicPlayer->AdjustVolume(RootMusicFadeTime, 1.0f);
	}
}

FName URootAudioSubsystem::GetMusicName(ERootMusic Music)
{
	return Music < ERootMusic::Count ? FName(RootMusicNames[static_cast<int32>(Music)]) : NAME_None;
}

void URootAudioSubsystem::SetJukeboxMusic(ERootMusic NewMusic)
{
	// 바뀐 곡은 다음에 SetMusic이 불릴 때 나옴
	JukeboxMusic = NewMusic;
}

void URootAudioSubsystem::SetMusic(ERootMusic NewMusic)
{
	if (NewMusic == ERootMusic::Farm && JukeboxMusic != ERootMusic::None)
	{
		NewMusic = JukeboxMusic;
	}
	if (CurrentMusic == NewMusic)
	{
		return;
	}
	CurrentMusic = NewMusic;

	if (MusicPlayer)
	{
		MusicPlayer->bAutoDestroy = true;
		MusicPlayer->FadeOut(RootMusicFadeTime, 0.0f);
		MusicPlayer = nullptr;
	}

	USoundWave* Track = NewMusic == ERootMusic::None ? nullptr : Tracks[static_cast<int32>(NewMusic)].Get();
	if (!Track)
	{
		return;
	}

	MusicPlayer = UGameplayStatics::CreateSound2D(this, Track, 1.0f, 1.0f, 0.0f, nullptr, false, false);
	if (MusicPlayer)
	{
		MusicPlayer->SetVolumeMultiplier(GetMusicVolume());
		MusicPlayer->FadeIn(RootMusicFadeTime);
	}
}

void URootAudioSubsystem::StopMusic()
{
	StopPerformance();
	CurrentMusic = ERootMusic::None;
	if (MusicPlayer)
	{
		MusicPlayer->bAutoDestroy = true;
		MusicPlayer->FadeOut(RootMusicStopTime, 0.0f);
		MusicPlayer = nullptr;
	}
}

void URootAudioSubsystem::RefreshVolume()
{
	if (MusicPlayer)
	{
		MusicPlayer->SetVolumeMultiplier(GetMusicVolume());
	}
}

float URootAudioSubsystem::GetMusicVolume() const
{
	// 0이면 엔진이 재생을 멈춰 다시 키워도 들리지 않으므로 아주 작은 값을 남김
	return FMath::Max(URootUserSettings::Get().GetMusicVolume(), 0.0001f);
}

void URootAudioSubsystem::PlayButtonSound()
{
	Play(this, ERootSound::Button);
}
