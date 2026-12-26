#include "Building/RootJukebox.h"

#include "Core/RootGameState.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Player/RootPlayerController.h"
#include "Quest/RootQuestComponent.h"
#include "UI/RootMenuWidget.h"

#define LOCTEXT_NAMESPACE "RootJukebox"

void ARootJukebox::RestoreSavedStage(int32 SavedStage)
{
	if (SavedStage >= 0 && SavedStage < static_cast<int32>(ERootMusic::Count))
	{
		SelectMusic(static_cast<ERootMusic>(SavedStage));
	}
}

void ARootJukebox::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Music != ERootMusic::None)
	{
		SelectMusic(ERootMusic::None);
	}

	Super::EndPlay(EndPlayReason);
}

void ARootJukebox::SelectMusic(ERootMusic NewMusic)
{
	for (ARootJukebox* Jukebox : TActorRange<ARootJukebox>(GetWorld()))
	{
		Jukebox->Music = ERootMusic::None;
	}
	Music = NewMusic;
	if (URootAudioSubsystem* Audio = GetWorld()->GetSubsystem<URootAudioSubsystem>())
	{
		Audio->SetJukeboxMusic(NewMusic);
	}
}

void ARootJukebox::Interact(APawn* Interactor)
{
	ARootPlayerController* PlayerController = Interactor ? Cast<ARootPlayerController>(Interactor->GetController()) : nullptr;
	if (!PlayerController)
	{
		return;
	}

	PlayerController->OpenMenu(LOCTEXT("Title", "주크박스"), [WeakThis = TWeakObjectPtr<ARootJukebox>(this)](URootMenuWidget& Menu)
	{
		ARootJukebox* Jukebox = WeakThis.Get();
		const ARootGameState* RootGameState = Jukebox ? Jukebox->GetWorld()->GetGameState<ARootGameState>() : nullptr;
		if (!RootGameState)
		{
			return;
		}

		// ERootMusic과 같은 순서
		const FText Titles[] =
		{
			LOCTEXT("MusicTitle", "Root의 노래"), LOCTEXT("MusicFarm", "거신 위의 아침"), LOCTEXT("MusicDungeon", "멈춘 회로"),
			LOCTEXT("MusicPlaza", "관제소 광장"), LOCTEXT("MusicPlazaNight", "광장의 밤"),
			LOCTEXT("MusicFestivalLantern", "하늘 등불"), LOCTEXT("MusicFestivalRace", "태엽 경주"),
			LOCTEXT("MusicFestivalHarvest", "수확 대회"), LOCTEXT("MusicFestivalBall", "별맞이 무도회")
		};
		static_assert(UE_ARRAY_COUNT(Titles) == static_cast<int32>(ERootMusic::Count));

		Menu.AddText(LOCTEXT("Hint", "들어 본 곡만 고를 수 있습니다. 농장과 집에서 이 곡이 흐릅니다."));
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Titles); ++Index)
		{
			const ERootMusic Track = static_cast<ERootMusic>(Index);
			// 시작 화면의 곡은 누구나 들었음
			const bool bHeard = Track == ERootMusic::Title || RootGameState->GetQuests()->HasRecord(ERootQuestGoal::HearMusic, URootAudioSubsystem::GetMusicName(Track));
			Menu.AddEntry(bHeard ? Titles[Index] : LOCTEXT("Unknown", "???"),
				Jukebox->Music == Track ? LOCTEXT("Playing", "재생 중") : FText::GetEmpty(), bHeard && Jukebox->Music != Track,
				[WeakThis, Track]()
				{
					if (WeakThis.IsValid())
					{
						WeakThis->SelectMusic(Track);
					}
				});
		}
		Menu.AddEntry(LOCTEXT("TurnOff", "끄기"), FText::GetEmpty(), Jukebox->Music != ERootMusic::None, [WeakThis]()
		{
			if (WeakThis.IsValid())
			{
				WeakThis->SelectMusic(ERootMusic::None);
			}
		});
	});
}

FText ARootJukebox::GetInteractionText(const APawn* Interactor) const
{
	return LOCTEXT("Pick", "노래 고르기");
}

#undef LOCTEXT_NAMESPACE
