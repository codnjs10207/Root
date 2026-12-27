#include "Festival/RootRaceTrack.h"

#include "Achievement/RootAchievements.h"
#include "Audio/RootAudioSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Festival/RootWindUpWidget.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerController.h"
#include "UI/RootMenuWidget.h"

#define LOCTEXT_NAMESPACE "RootRaceTrack"

namespace
{
	// 창이 닫힌 뒤 출발하기까지
	constexpr float RootRaceReadyTime = 2.5f;

	// 마지막 선수가 들어온 뒤 결과를 알리기까지
	constexpr float RootRaceResultDelay = 1.5f;

	// 선수마다 날에 따라 달라지는 빠르기의 폭
	constexpr float RootRaceFormSpread = 0.06f;

	// 출발선에 코가 닿도록 뒤로 물러선 만큼과, 결승선을 지나 멈추기까지. 한 바퀴를 1로 봄
	constexpr float RootRaceStartGap = 0.012f;
	constexpr float RootRaceStopGap = 0.05f;

	constexpr float RootRaceKeySpin = 260.0f;
}

ARootRaceTrack::ARootRaceTrack()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bRepeatable = true;
}

void ARootRaceTrack::BeginPlay()
{
	Super::BeginPlay();

	// 광장 맵은 떠났다가 돌아와도 같은 액터가 남아 BeginPlay를 다시 부름
	if (!Bodies.IsEmpty())
	{
		return;
	}

	const auto AddMesh = [this](UStaticMesh* Mesh, USceneComponent* Parent)
	{
		UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this);
		Component->SetStaticMesh(Mesh);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetupAttachment(Parent);
		Component->RegisterComponent();
		return Component;
	};
	for (int32 Index = 0; Index < Racers.Num(); ++Index)
	{
		UStaticMeshComponent* Body = AddMesh(Racers[Index].Mesh, GetRootComponent());
		// 상호작용 상자의 크기와 방향을 따르지 않음
		Body->SetUsingAbsoluteLocation(true);
		Body->SetUsingAbsoluteRotation(true);
		Body->SetUsingAbsoluteScale(true);
		UStaticMeshComponent* Key = AddMesh(KeyMesh, Body);
		Key->SetRelativeLocation(Racers[Index].KeyOffset);
		Bodies.Add(Body);
		Keys.Add(Key);
		PlaceRacer(Index, 0.0f, 0.0f);
	}
}

bool ARootRaceTrack::CanInteract(const APawn* Interactor) const
{
	return !bRacing && Super::CanInteract(Interactor);
}

void ARootRaceTrack::BuildMenu(URootMenuWidget& Menu, ARootCharacter& Visitor)
{
	if (IsDoneToday(Visitor))
	{
		Menu.AddText(LOCTEXT("JustForFun", "오늘의 상금은 이미 받았습니다. 구경 삼아 다시 달려 볼 수 있습니다."));
	}
	for (int32 Index = 0; Index < Racers.Num(); ++Index)
	{
		AddChoice(Menu, Visitor, Racers[Index].Name, LOCTEXT("Cheer", "태엽 감아 주기"), !bRacing,
			[this, Index](ARootCharacter& Chooser)
			{
				CloseMenuThen(Chooser, [this, Index](ARootCharacter& Winder) { WindUp(Winder, Index); });
			}, Racers[Index].Description);
	}
}

void ARootRaceTrack::WindUp(ARootCharacter& Visitor, int32 Index)
{
	ARootPlayerController* PlayerController = Cast<ARootPlayerController>(Visitor.GetController());
	if (!PlayerController || bRacing)
	{
		return;
	}

	URootWindUpWidget* Widget = CreateWidget<URootWindUpWidget>(PlayerController, URootWindUpWidget::StaticClass());
	Widget->Setup(Racers[Index].Name, [WeakThis = TWeakObjectPtr<ARootRaceTrack>(this),
		WeakVisitor = TWeakObjectPtr<ARootCharacter>(&Visitor), Index](float Quality)
		{
			if (WeakThis.IsValid() && WeakVisitor.IsValid())
			{
				WeakThis->CloseMenuThen(*WeakVisitor, [WeakThis, Index, Quality](ARootCharacter& Winder)
					{
						if (WeakThis.IsValid())
						{
							WeakThis->StartRace(Winder, Index, Quality);
						}
					});
			}
		});
	PlayerController->OpenModal(Widget);
}

void ARootRaceTrack::StartRace(ARootCharacter& Visitor, int32 Index, float WindQuality)
{
	if (bRacing)
	{
		return;
	}

	FinishTimes.Reset();
	for (int32 Other = 0; Other < Racers.Num(); ++Other)
	{
		// 다른 선수들의 태엽은 주민이 감아 줌
		const float Quality = Other == Index ? WindQuality : FMath::FRandRange(0.2f, 0.8f);
		const float Speed = 1.0f + FMath::FRandRange(-RootRaceFormSpread, RootRaceFormSpread) + WindBonus * Quality;
		FinishTimes.Add(LapTime / Speed);
	}
	Player = &Visitor;
	Chosen = Index;
	RaceTime = -RootRaceReadyTime;
	bRacing = true;
	SetActorTickEnabled(true);
	ARootPlayerController::ShowMessageTo(&Visitor, LOCTEXT("Ready", "선수들이 출발선에 섰습니다. 준비..."));
}

float ARootRaceTrack::GetProgress(int32 Index, float Time) const
{
	const float Finish = FinishTimes[Index];
	if (Time >= Finish)
	{
		// 결승선을 지나 미끄러지듯 멈춤
		return 1.0f + RootRaceStopGap * (1.0f - FMath::Exp((Finish - Time) / (RootRaceStopGap * Finish)));
	}

	const float Ratio = FMath::Max(Time / Finish, 0.0f);
	switch (Racers[Index].Style)
	{
	case ERootRaceStyle::Bursts:
		return Ratio + 0.026f * FMath::Sin(Ratio * UE_TWO_PI * 4.0f);
	case ERootRaceStyle::Early:
		return 1.0f - FMath::Pow(1.0f - Ratio, 1.22f);
	case ERootRaceStyle::Late:
		return FMath::Pow(Ratio, 1.22f);
	default:
		return Ratio;
	}
}

void ARootRaceTrack::PlaceRacer(int32 Index, float Progress, float Hop)
{
	const double Angle = StartAngle - (Progress - RootRaceStartGap) * 360.0;
	const FVector Direction = FRotator(0.0, Angle, 0.0).Vector();
	const FVector Center = GetActorLocation() + TrackOffset;
	// 뛰어오를 때 고개도 살짝 듦
	Bodies[Index]->SetWorldLocationAndRotation(Center + Direction * Racers[Index].LaneRadius + FVector(0.0, 0.0, Hop),
		FRotator(Hop * 0.8, Angle - 90.0, 0.0));
}

TArray<int32> ARootRaceTrack::GetRanking() const
{
	TArray<int32> Ranking;
	for (int32 Index = 0; Index < FinishTimes.Num(); ++Index)
	{
		Ranking.Add(Index);
	}
	Ranking.Sort([this](int32 A, int32 B) { return FinishTimes[A] < FinishTimes[B]; });
	return Ranking;
}

void ARootRaceTrack::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float PreviousTime = RaceTime;
	RaceTime += DeltaSeconds;
	if (PreviousTime < 0.0f && RaceTime >= 0.0f)
	{
		URootAudioSubsystem::Play(this, ERootSound::Window, 0.9f);
		ARootPlayerController::ShowMessageTo(Player.Get(), LOCTEXT("Go", "출발!"));
	}

	float LastFinish = 0.0f;
	for (int32 Index = 0; Index < Bodies.Num(); ++Index)
	{
		const bool bRunning = RaceTime > 0.0f && RaceTime < FinishTimes[Index];
		const float Hop = bRunning ? 5.0f * FMath::Abs(FMath::Sin(RaceTime * 9.0f + Index * 1.3f)) : 0.0f;
		PlaceRacer(Index, RaceTime > 0.0f ? GetProgress(Index, RaceTime) : 0.0f, Hop);
		if (bRunning)
		{
			Keys[Index]->AddRelativeRotation(FRotator(0.0, RootRaceKeySpin * DeltaSeconds, 0.0));
		}
		LastFinish = FMath::Max(LastFinish, FinishTimes[Index]);
	}

	// 구경하는 사이에 다른 창을 열었으면 닫을 때까지 기다림
	const ARootPlayerController* PlayerController = Player.IsValid() ? Cast<ARootPlayerController>(Player->GetController()) : nullptr;
	if (RaceTime > LastFinish + RootRaceResultDelay && !(PlayerController && PlayerController->IsModalOpen()))
	{
		FinishRace();
	}
}

void ARootRaceTrack::FinishRace()
{
	bRacing = false;
	SetActorTickEnabled(false);

	const TArray<int32> Ranking = GetRanking();
	for (int32 Index = 0; Index < Racers.Num(); ++Index)
	{
		PlaceRacer(Index, 0.0f, 0.0f);
	}
	if (!Player.IsValid())
	{
		return;
	}

	TArray<FText> Rows;
	for (int32 Place = 0; Place < Ranking.Num(); ++Place)
	{
		Rows.Add(FText::Format(Ranking[Place] == Chosen ? LOCTEXT("OwnRow", "{0}등  {1}  (내가 감은 선수)") : LOCTEXT("Row", "{0}등  {1}"),
			FText::AsNumber(Place + 1), Racers[Ranking[Place]].Name));
	}
	const int32 Place = Ranking.Find(Chosen);
	if (Place == 0)
	{
		URootAchievements::Report(*this, RootDeed::RaceWin);
	}
	else if (Place == Ranking.Num() - 1)
	{
		URootAchievements::Report(*this, RootDeed::LastPlace);
	}
	const int32 Coins = !IsDoneToday(*Player) && RankCoins.IsValidIndex(Place) ? RankCoins[Place] : 0;
	if (Coins > 0)
	{
		Rows.Add(FText::Format(LOCTEXT("Prize", "\n상금으로 {0} 코인을 받았습니다."), FText::AsNumber(Coins)));
	}
	Finish(*Player, FText::Join(FText::FromString(TEXT("\n")), Rows), Coins);
}

#undef LOCTEXT_NAMESPACE
