#include "Festival/RootFestivalStage.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Core/RootLanguage.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "Festival/RootFestival.h"
#include "Internationalization/TextLocalizationManager.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FString RootFestivalDayTag(TEXT("FestivalDay_"));
	const FString RootFestivalNoticeTag(TEXT("FestivalNotice_"));

	// Prefix 뒤에 축제의 이름이 붙은 태그를 찾음
	ERootFestival FindFestivalTag(const AActor& Actor, const FString& Prefix)
	{
		for (const FName& Tag : Actor.Tags)
		{
			FString Name = Tag.ToString();
			if (Name.RemoveFromStart(Prefix))
			{
				const int64 Value = StaticEnum<ERootFestival>()->GetValueByNameString(Name);
				return Value == INDEX_NONE ? ERootFestival::None : static_cast<ERootFestival>(Value);
			}
		}
		return ERootFestival::None;
	}
}

ARootFestivalStage::ARootFestivalStage()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot")));

	for (const TCHAR* Name : {TEXT("Lantern"), TEXT("Race"), TEXT("Harvest"), TEXT("Ball")})
	{
		const FString Path = FString::Printf(TEXT("/Game/Root/Art/Festival/M_Poster_%s.M_Poster_%s"), Name, Name);
		const FString EnglishPath = FString::Printf(TEXT("/Game/Root/Art/Festival/M_Poster_%s_EN.M_Poster_%s_EN"), Name, Name);
		Posters.Add(ConstructorHelpers::FObjectFinderOptional<UMaterialInterface>(*Path).Get());
		EnglishPosters.Add(ConstructorHelpers::FObjectFinderOptional<UMaterialInterface>(*EnglishPath).Get());
	}
}

void ARootFestivalStage::BeginPlay()
{
	Super::BeginPlay();

	// 광장 맵은 떠났다가 돌아와도 같은 액터가 남아 BeginPlay를 다시 부름
	Props.Reset();
	for (AActor* Actor : GetLevel()->Actors)
	{
		if (!Actor)
		{
			continue;
		}
		for (const bool bNotice : {false, true})
		{
			const ERootFestival Festival = FindFestivalTag(*Actor, bNotice ? RootFestivalNoticeTag : RootFestivalDayTag);
			if (Festival != ERootFestival::None)
			{
				Props.Add({Actor, Festival, bNotice});
			}
		}
	}

	RefreshPosters();
	LanguageHandle = FTextLocalizationManager::Get().OnTextRevisionChangedEvent.AddUObject(this, &ARootFestivalStage::RefreshPosters);

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnDayChanged.AddDynamic(this, &ARootFestivalStage::HandleDayChanged);
		Refresh(RootGameState->GetCurrentDay());
	}
}

void ARootFestivalStage::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	FTextLocalizationManager::Get().OnTextRevisionChangedEvent.Remove(LanguageHandle);

	// 광장 맵이 내려간 뒤 지워지기 전까지 신호를 받지 않게 함
	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnDayChanged.RemoveDynamic(this, &ARootFestivalStage::HandleDayChanged);
	}
	Super::EndPlay(EndPlayReason);
}

void ARootFestivalStage::HandleDayChanged(int32 NewDay)
{
	Refresh(NewDay);
}

void ARootFestivalStage::Refresh(int32 Day)
{
	const ERootFestival Current = RootFestival::GetOn(Day);
	const ERootFestival Upcoming = RootFestival::GetUpcoming(Day);
	for (const FProp& Prop : Props)
	{
		if (AActor* Actor = Prop.Actor.Get())
		{
			const bool bShown = Prop.Festival == (Prop.bNotice ? Upcoming : Current);
			Actor->SetActorHiddenInGame(!bShown);
			Actor->SetActorEnableCollision(bShown);
		}
	}
}

void ARootFestivalStage::RefreshPosters()
{
	const TArray<TObjectPtr<UMaterialInterface>>& Current = FRootLanguage::IsEnglish() ? EnglishPosters : Posters;
	for (const FProp& Prop : Props)
	{
		const AActor* Actor = Prop.bNotice ? Prop.Actor.Get() : nullptr;
		UStaticMeshComponent* Mesh = Actor ? Actor->FindComponentByClass<UStaticMeshComponent>() : nullptr;
		if (!Mesh)
		{
			continue;
		}

		// 알림판의 받침에는 포스터의 재질이 없으므로 그대로 둠
		UMaterialInterface* Material = Mesh->GetMaterial(0);
		const int32 Index = FMath::Max(Posters.IndexOfByKey(Material), EnglishPosters.IndexOfByKey(Material));
		if (Current.IsValidIndex(Index) && Current[Index])
		{
			Mesh->SetMaterial(0, Current[Index]);
		}
	}
}
