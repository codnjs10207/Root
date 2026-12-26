#include "Leisure/RootLetterDesk.h"

#include "Audio/RootAudioSubsystem.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerController.h"
#include "UI/RootMenuWidget.h"

#define LOCTEXT_NAMESPACE "RootLetterDesk"

namespace
{
	enum ERootLetterBox : int32
	{
		TitanBox,
		SkyBox,
		PlazaBox,
		BoxCount
	};

	struct FRootDeskLetter
	{
		FText Address;
		int32 Box;
	};

	const TArray<FRootDeskLetter>& GetLetters()
	{
		static const TArray<FRootDeskLetter> Letters =
		{
			{LOCTEXT("Letter1", "거신의 머리 위 농장, 작물에게 인사하는 관리인님께"), TitanBox},
			{LOCTEXT("Letter2", "왼쪽 어깨 셋째 볼트 옆, 녹 닦는 분께"), TitanBox},
			{LOCTEXT("Letter3", "심장 엔진에서 가장 따뜻한 벽 앞으로"), TitanBox},
			{LOCTEXT("Letter4", "눈꺼풀 안쪽 계단, 두 번 두드려 주세요"), TitanBox},
			{LOCTEXT("Letter5", "보내는 이: 분수. 받는 이: 거신의 발소리"), TitanBox},
			{LOCTEXT("Letter6", "지금 막 구름을 지나는 비행선의 선장님께"), SkyBox},
			{LOCTEXT("Letter7", "북쪽 바람을 타는 상인님께, 닿는 대로 읽어 주세요"), SkyBox},
			{LOCTEXT("Letter8", "하늘길 세 번째 구름 등대, 등지기에게"), SkyBox},
			{LOCTEXT("Letter9", "어제 광장을 떠난 배의 갑판장님께"), SkyBox},
			{LOCTEXT("Letter10", "바람이 멈추는 곳을 찾는 비행사에게"), SkyBox},
			{LOCTEXT("Letter11", "분수 옆 찻집, 창가 자리 손님께"), PlazaBox},
			{LOCTEXT("Letter12", "7분 늦는 시계 아래에서 기다리는 분께"), PlazaBox},
			{LOCTEXT("Letter13", "박물관 관장님께. 어흠 소리가 들리면 그분입니다"), PlazaBox},
			{LOCTEXT("Letter14", "갓 구운 냄새가 나는 집, 주인 앞"), PlazaBox},
			{LOCTEXT("Letter15", "보라색 천막에서 어제 사라진 토끼에게"), PlazaBox}
		};
		return Letters;
	}
}

void ARootLetterDesk::Perform(ARootCharacter& Visitor)
{
	ARootPlayerController* PlayerController = Cast<ARootPlayerController>(Visitor.GetController());
	if (!PlayerController)
	{
		return;
	}

	// 도중에 창을 닫았으면 남은 편지부터 이어서 함
	if (Current == 0)
	{
		Letters.Reset();
		while (Letters.Num() < FMath::Min(LetterCount, GetLetters().Num()))
		{
			Letters.AddUnique(FMath::RandRange(0, GetLetters().Num() - 1));
		}
		Correct = 0;
	}

	PlayerController->OpenMenu(ResultTitle, [WeakThis = TWeakObjectPtr<ARootLetterDesk>(this),
		WeakVisitor = TWeakObjectPtr<ARootCharacter>(&Visitor)](URootMenuWidget& Menu)
		{
			if (WeakThis.IsValid() && WeakVisitor.IsValid())
			{
				WeakThis->BuildMenu(Menu, *WeakVisitor);
			}
		});
}

void ARootLetterDesk::BuildMenu(URootMenuWidget& Menu, ARootCharacter& Visitor)
{
	if (!Letters.IsValidIndex(Current) || !IsAvailable(Visitor))
	{
		return;
	}

	if (Current == 0)
	{
		Menu.AddText(ResultText);
	}
	else
	{
		Menu.AddText(bLastCorrect ? LOCTEXT("Right", "제대로 넣었습니다.") : LOCTEXT("Wrong", "아차, 다른 상자의 편지였습니다."));
	}
	Menu.AddHeader(FText::Format(LOCTEXT("Progress", "편지 {0}/{1}"), FText::AsNumber(Current + 1), FText::AsNumber(Letters.Num())));
	Menu.AddText(FText::Format(LOCTEXT("Address", "\"{0}\""), GetLetters()[Letters[Current]].Address));

	const FText Names[] =
	{
		LOCTEXT("TitanBox", "빨간 상자"), LOCTEXT("SkyBox", "파란 상자"), LOCTEXT("PlazaBox", "노란 상자")
	};
	const FText Places[] = {LOCTEXT("Titan", "거신"), LOCTEXT("Sky", "하늘길"), LOCTEXT("Plaza", "광장")};
	static_assert(UE_ARRAY_COUNT(Names) == BoxCount && UE_ARRAY_COUNT(Places) == BoxCount);
	for (int32 Box = 0; Box < BoxCount; ++Box)
	{
		Menu.AddEntry(Names[Box], Places[Box], true,
			[WeakThis = TWeakObjectPtr<ARootLetterDesk>(this), WeakVisitor = TWeakObjectPtr<ARootCharacter>(&Visitor), Box]()
			{
				if (WeakThis.IsValid() && WeakVisitor.IsValid())
				{
					WeakThis->PutInBox(*WeakVisitor, Box);
				}
			});
	}
}

void ARootLetterDesk::PutInBox(ARootCharacter& Visitor, int32 Box)
{
	if (!Letters.IsValidIndex(Current))
	{
		return;
	}

	URootAudioSubsystem::Play(this, ERootSound::Paper, 0.8f, 0.08f);
	bLastCorrect = GetLetters()[Letters[Current]].Box == Box;
	Correct += bLastCorrect ? 1 : 0;
	if (++Current < Letters.Num())
	{
		return;
	}

	const bool bPerfect = Correct == Letters.Num();
	const int32 Coins = Correct * CoinsPerLetter + (bPerfect ? PerfectCoins : 0);
	Current = 0;
	Finish(Visitor, FText::Format(
		bPerfect ? LOCTEXT("Perfect", "편지 {0}통을 모두 제자리에 넣었습니다!\n{2} 코인을 받았습니다.")
			: LOCTEXT("Done", "편지 {0}통 가운데 {1}통을 제자리에 넣었습니다.\n{2} 코인을 받았습니다."),
		FText::AsNumber(Letters.Num()), FText::AsNumber(Correct), FText::AsNumber(Coins)), Coins);
	Letters.Reset();
}

#undef LOCTEXT_NAMESPACE
