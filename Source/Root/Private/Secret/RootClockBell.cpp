#include "Secret/RootClockBell.h"

#include "Audio/RootAudioSubsystem.h"
#include "Components/SceneComponent.h"
#include "Core/RootGameState.h"
#include "Engine/World.h"
#include "Resident/RootAffinityComponent.h"
#include "Resident/RootResidentData.h"
#include "Sound/SoundAttenuation.h"

namespace
{
	constexpr float RootBellCheckInterval = 0.25f;

	// 시간이 한꺼번에 이보다 많이 흐르면(잠, 저장 불러오기) 지나간 종은 울리지 않음
	constexpr float RootBellMaxStep = 5.0f;

	// 제 크기로 들리는 거리와 그 뒤로 사라지는 거리(cm)
	constexpr double RootBellNearDistance = 1500.0;
	constexpr float RootBellFalloffDistance = 9000.0f;
}

ARootClockBell::ARootClockBell()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = RootBellCheckInterval;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot")));

	Reach = CreateDefaultSubobject<USoundAttenuation>(TEXT("Reach"));
	Reach->Attenuation.AttenuationShapeExtents = FVector(RootBellNearDistance);
	Reach->Attenuation.FalloffDistance = RootBellFalloffDistance;
}

void ARootClockBell::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const URootAudioSubsystem* Audio = GetWorld()->GetSubsystem<URootAudioSubsystem>();
	if (!RootGameState || !Audio)
	{
		return;
	}

	const float Minute = RootGameState->GetMinuteOfDay();
	const float Before = LastMinute;
	LastMinute = Minute;
	if (Before < 0.0f || Minute <= Before || Minute - Before > RootBellMaxStep)
	{
		return;
	}

	const float Delay = GetDelay();
	for (const int32 Hour : Hours)
	{
		const float BellMinute = Hour * 60.0f + Delay;
		if (Before < BellMinute && BellMinute <= Minute)
		{
			Audio->PlaySoundAt(IsRepaired() ? ClearSound : DullSound, GetActorLocation(), Reach);
			return;
		}
	}
}

bool ARootClockBell::IsRepaired() const
{
	const FRootBond* Bond = Keeper ? GetWorld()->GetGameState<ARootGameState>()->GetAffinity()->FindBond(Keeper) : nullptr;
	return Bond && !Keeper->Stories.IsEmpty() && Bond->SeenStories >= Keeper->Stories.Num();
}

float ARootClockBell::GetDelay() const
{
	if (!IsRepaired())
	{
		return LateMinutes;
	}

	// 시계를 맞출지 묻는 말이 마지막 이야기의 마지막 선택
	const FRootBond* Bond = GetWorld()->GetGameState<ARootGameState>()->GetAffinity()->FindBond(Keeper);
	return !Bond->Choices.IsEmpty() && Bond->Choices.Last() == OnTimeChoice ? 0.0f : LateMinutes;
}
