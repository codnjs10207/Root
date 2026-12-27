#include "Leisure/RootRadioDesk.h"

#include "Achievement/RootAchievements.h"
#include "Audio/RootAudioSubsystem.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerController.h"
#include "UI/RootMenuWidget.h"

#define LOCTEXT_NAMESPACE "RootRadioDesk"

namespace
{
	constexpr int32 RootFirstFrequency = 88;
	constexpr int32 RootFrequencyStep = 2;

	FText GetChannelName(int32 Channel)
	{
		return FText::Format(LOCTEXT("Frequency", "{0} MHz"), FText::AsNumber(RootFirstFrequency + Channel * RootFrequencyStep));
	}
}

void ARootRadioDesk::Perform(ARootCharacter& Visitor)
{
	ARootPlayerController* PlayerController = Cast<ARootPlayerController>(Visitor.GetController());
	if (!PlayerController)
	{
		return;
	}

	// 도중에 창을 닫았으면 이어서 찾음
	if (Tried.IsEmpty())
	{
		Target = FMath::RandRange(0, ChannelCount - 1);
		LastChannel = INDEX_NONE;
	}

	PlayerController->OpenMenu(ResultTitle, [WeakThis = TWeakObjectPtr<ARootRadioDesk>(this),
		WeakVisitor = TWeakObjectPtr<ARootCharacter>(&Visitor)](URootMenuWidget& Menu)
		{
			if (WeakThis.IsValid() && WeakVisitor.IsValid())
			{
				WeakThis->BuildMenu(Menu, *WeakVisitor);
			}
		});
}

void ARootRadioDesk::BuildMenu(URootMenuWidget& Menu, ARootCharacter& Visitor)
{
	if (LastChannel == INDEX_NONE)
	{
		Menu.AddText(ResultText);
	}
	else
	{
		Menu.AddText(FText::Format(
			LastChannel < Target ? LOCTEXT("Higher", "{0}에서는 잡음뿐입니다. 소리는 더 높은 쪽에서 새어 나옵니다.")
				: LOCTEXT("Lower", "{0}에서는 잡음뿐입니다. 소리는 더 낮은 쪽에서 새어 나옵니다."),
			GetChannelName(LastChannel)));
	}
	Menu.AddHeader(FText::Format(LOCTEXT("TriesLeft", "남은 횟수 {0}"), FText::AsNumber(MaxTries - Tried.Num())));

	for (int32 Channel = 0; Channel < ChannelCount; ++Channel)
	{
		const bool bTried = Tried.Contains(Channel);
		Menu.AddEntry(GetChannelName(Channel), bTried ? LOCTEXT("Noise", "잡음") : LOCTEXT("Listen", "들어 보기"),
			!bTried && IsAvailable(Visitor),
			[WeakThis = TWeakObjectPtr<ARootRadioDesk>(this), WeakVisitor = TWeakObjectPtr<ARootCharacter>(&Visitor), Channel]()
			{
				if (WeakThis.IsValid() && WeakVisitor.IsValid())
				{
					WeakThis->Tune(*WeakVisitor, Channel);
				}
			});
	}
}

void ARootRadioDesk::Tune(ARootCharacter& Visitor, int32 Channel)
{
	if (Channel == Target)
	{
		URootAchievements::Report(*this, RootDeed::FindSignal);
		Tried.Reset();
		const FText Message = Messages.IsEmpty() ? FText::GetEmpty() : Messages[FMath::RandHelper(Messages.Num())];
		Finish(Visitor, FText::Format(LOCTEXT("Found", "{0}에서 또렷한 신호를 잡았습니다.\n\n\"{1}\"\n\n기록을 남기고 {2} 코인을 받았습니다."),
			GetChannelName(Channel), Message, FText::AsNumber(FoundCoins)), FoundCoins);
		return;
	}

	URootAudioSubsystem::Play(this, ERootSound::Radio, 0.7f, 0.15f);
	Tried.Add(Channel);
	LastChannel = Channel;
	if (Tried.Num() >= MaxTries)
	{
		Tried.Reset();
		Finish(Visitor, FText::Format(LOCTEXT("Missed", "신호가 사라졌습니다. {0} 근처였던 것 같습니다.\n내일 다시 귀를 기울여 보세요."),
			GetChannelName(Target)));
	}
}

#undef LOCTEXT_NAMESPACE
