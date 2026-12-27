#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "Subsystems/WorldSubsystem.h"
#include "RootAudioSubsystem.generated.h"

class UAudioComponent;
class USoundAttenuation;
class USoundBase;
class USoundWave;

// 순서는 RootAudioSubsystem.cpp의 파일 이름 목록과 같아야 함
enum class ERootSound : uint8
{
	Footstep,
	Swing,
	Hit,
	Dash,
	Plant,
	Water,
	Harvest,
	Coin,
	Button,
	Window,
	Door,
	Craft,
	Pet,
	Thunder,
	TitanStep,
	BirdSong,
	BirdFly,
	Sip,
	Bite,
	Paper,
	Radio,
	TitanVoice,
	MemoryChime,
	Pickup,
	Land,
	Portal,
	WindowClose,
	Hover,
	CoinRoll,
	QuestDone,
	LevelUp,
	Notice,
	SlotSelect,
	Heart,
	FootstepWood,
	Shutter,
	Count
};

enum class ERootMusic : uint8
{
	Title,
	Farm,
	Dungeon,
	Plaza,
	PlazaNight,
	FestivalLantern,
	FestivalRace,
	FestivalHarvest,
	FestivalBall,
	Count,
	None
};

// 효과음과 배경음을 설정 창의 소리 크기에 맞춰 재생. 소리 파일이 없으면 조용히 넘어감
UCLASS()
class ROOT_API URootAudioSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	URootAudioSubsystem();

	// 화면 전체에서 들리는 소리. PitchSpread는 재생할 때마다 달라지는 음높이의 폭
	static void Play(const UObject* Source, ERootSound Sound, float Volume = 1.0f, float PitchSpread = 0.0f, float Pitch = 1.0f);

	// 대화 창에서 글자가 찍힐 때 나는 주민의 말소리. 설정에서 껐으면 nullptr
	static UAudioComponent* PlayVoice(const UObject* Source, USoundBase* Voice, float Pitch);

	// Location에서 멀어지면 작아지는 소리
	static void PlayAt(const UObject* Source, ERootSound Sound, const FVector& Location, float Volume = 1.0f, float PitchSpread = 0.0f);

	// 목록에 없는 효과음을 Location에서 재생
	void PlaySoundAt(USoundBase* Sound, const FVector& Location, USoundAttenuation* Reach = nullptr) const;

	// 연주가 끝나거나 StopPerformance를 부를 때까지 배경 음악을 줄이고 Location에서 Sound를 들려줌
	void PlayPerformance(USoundBase* Sound, const FVector& Location);
	void StopPerformance();

	// 지금 곡을 줄이면서 새 곡으로 넘어감. 같은 곡이면 그대로 둠
	void SetMusic(ERootMusic NewMusic);

	// 맵을 다시 열거나 게임을 끝내기 전에 음악을 짧게 줄여 끊기지 않게 함
	void StopMusic();

	// 주크박스에서 고른 곡. 농장 음악이 나올 곳에서 대신 나옴. None이면 다시 농장 음악
	void SetJukeboxMusic(ERootMusic NewMusic);

	// 들어 본 곡을 기록할 때 쓰는 이름
	static FName GetMusicName(ERootMusic Music);

	// 설정 창에서 소리 크기를 바꾸면 호출
	void RefreshVolume();

	UFUNCTION()
	void PlayButtonSound();

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	static const URootAudioSubsystem* Find(const UObject* Source);
	float GetMusicVolume() const;

	UPROPERTY()
	TArray<TObjectPtr<USoundWave>> Sounds;

	UPROPERTY()
	TArray<TObjectPtr<USoundWave>> Tracks;

	UPROPERTY()
	TObjectPtr<USoundAttenuation> Attenuation;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> MusicPlayer;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> PerformancePlayer;

	FTimerHandle PerformanceTimer;

	ERootMusic CurrentMusic = ERootMusic::None;
	ERootMusic JukeboxMusic = ERootMusic::None;
};
