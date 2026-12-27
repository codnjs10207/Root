#include "Core/RootTranslationSubsystem.h"

#include "Components/ActorComponent.h"
#include "Core/RootLanguage.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Streaming/LevelStreamingDelegates.h"

namespace
{
	// 엔진의 클래스에는 이 게임의 글이 없으므로 훑지 않음
	bool IsRootClass(const UObject& Object)
	{
		const UClass* NativeClass = Object.GetClass();
		while (NativeClass && !NativeClass->HasAnyClassFlags(CLASS_Native))
		{
			NativeClass = NativeClass->GetSuperClass();
		}
		return NativeClass && NativeClass->GetOutermost() == URootTranslationSubsystem::StaticClass()->GetOutermost();
	}
}

bool URootTranslationSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void URootTranslationSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	for (const ULevel* Level : InWorld.GetLevels())
	{
		if (Level)
		{
			TranslateLevel(*Level);
		}
	}

	// BeginPlay에서 글을 옮겨 적는 액터가 있어 그 전에 한 번, 블루프린트에서 붙인 컴포넌트까지 생긴 뒤에 한 번 더 바꿈
	const FOnActorSpawned::FDelegate Translate = FOnActorSpawned::FDelegate::CreateStatic(&URootTranslationSubsystem::TranslateActor);
	PreSpawnHandle = InWorld.AddOnActorPreSpawnInitialization(Translate);
	SpawnedHandle = InWorld.AddOnActorSpawnedHandler(Translate);
	LevelHandle = FLevelStreamingDelegates::OnLevelBeginMakingVisible.AddUObject(this, &URootTranslationSubsystem::HandleLevelAdded);
}

void URootTranslationSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->RemoveOnActorPreSpawnInitialization(PreSpawnHandle);
		World->RemoveOnActorSpawnedHandler(SpawnedHandle);
	}
	FLevelStreamingDelegates::OnLevelBeginMakingVisible.Remove(LevelHandle);
	Super::Deinitialize();
}

void URootTranslationSubsystem::HandleLevelAdded(UWorld* World, const ULevelStreaming* StreamingLevel, ULevel* Level)
{
	if (Level && World == GetWorld())
	{
		TranslateLevel(*Level);
	}
}

void URootTranslationSubsystem::TranslateLevel(const ULevel& Level)
{
	for (AActor* Actor : Level.Actors)
	{
		if (Actor)
		{
			TranslateActor(Actor);
		}
	}
}

void URootTranslationSubsystem::TranslateActor(AActor* Actor)
{
	if (IsRootClass(*Actor))
	{
		FRootLanguage::MakeTranslatable(*Actor);
	}
	for (UActorComponent* Component : Actor->GetComponents())
	{
		if (Component && IsRootClass(*Component))
		{
			FRootLanguage::MakeTranslatable(*Component);
		}
	}
}
