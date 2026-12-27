#include "Leisure/RootPiano.h"

#include "Achievement/RootAchievements.h"
#include "Core/RootGameState.h"
#include "Engine/World.h"
#include "Leisure/RootSitComponent.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerController.h"
#include "Sound/SoundBase.h"
#include "UI/RootMenuWidget.h"

#define LOCTEXT_NAMESPACE "RootPiano"

void ARootPiano::Perform(ARootCharacter& Visitor)
{
	ARootPlayerController* PlayerController = Cast<ARootPlayerController>(Visitor.GetController());
	if (!PlayerController)
	{
		return;
	}

	PlayerController->OpenMenu(PromptText, [WeakThis = TWeakObjectPtr<ARootPiano>(this),
		WeakVisitor = TWeakObjectPtr<ARootCharacter>(&Visitor)](URootMenuWidget& Menu)
		{
			if (!WeakThis.IsValid())
			{
				return;
			}

			Menu.AddText(LOCTEXT("Guide", "곡을 고르면 연주를 시작합니다. 움직이면 일어납니다."));
			for (int32 Index = 0; Index < WeakThis->Songs.Num(); ++Index)
			{
				Menu.AddEntry(WeakThis->Songs[Index].Name, LOCTEXT("Play", "연주하기"), WeakThis->Songs[Index].Sound != nullptr,
					[WeakThis, WeakVisitor, Index]()
					{
						if (WeakThis.IsValid() && WeakVisitor.IsValid())
						{
							WeakThis->Play(*WeakVisitor, WeakThis->Songs[Index]);
						}
					});
			}
		});
}

void ARootPiano::Play(ARootCharacter& Visitor, const FRootPianoSong& Song)
{
	if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(Visitor.GetController()))
	{
		PlayerController->CloseModal();
	}

	URootAchievements::Report(*this, RootDeed::PlayPiano);
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	if (RootGameState && RootGameState->IsNight())
	{
		URootAchievements::Report(*this, RootDeed::NightPiano);
	}

	Sound = Song.Sound;
	Finish(Visitor, FText::Format(LOCTEXT("Playing", "{0} 연주"), Song.Name));
	URootSitComponent* Sitting = Visitor.GetSitting();
	Sitting->PlaySeated(Sitting->GetPianoAnimation(), Song.Sound->GetDuration());
}

#undef LOCTEXT_NAMESPACE
