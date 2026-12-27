#include "Secret/RootKeeperShadow.h"

#include "Blueprint/UserWidget.h"
#include "Building/RootBuildableData.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameMode.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Engine/World.h"
#include "Map/RootMapMarkerComponent.h"
#include "Player/RootPlayerController.h"
#include "Quest/RootQuestComponent.h"
#include "Resident/RootAffinityComponent.h"
#include "Resident/RootResidentData.h"
#include "TimerManager.h"
#include "UI/RootDialogueWidget.h"

#define LOCTEXT_NAMESPACE "RootKeeperShadow"

namespace
{
	constexpr float RootShadowCheckInterval = 1.0f;

	// 숨 쉬듯 떠오르는 높이(cm)와 빠르기
	constexpr double RootShadowFloatHeight = 3.0;
	constexpr double RootShadowFloatSpeed = 1.2;
}

ARootKeeperShadow::ARootKeeperShadow()
{
	// 걷지 않고 한자리에 서 있음
	AutoPossessAI = EAutoPossessAI::Disabled;

	Shade = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shade"));
	Shade->SetupAttachment(GetCapsuleComponent());
	Shade->SetRelativeLocation(FVector(0.0, 0.0, -GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
	Shade->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Shade->SetCastShadow(false);

	Lantern = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lantern"));
	Lantern->SetupAttachment(Shade);
	Lantern->SetRelativeLocation(FVector(38.0, 26.0, 78.0));
	Lantern->SetLightColor(FLinearColor(1.0f, 0.72f, 0.36f));
	Lantern->SetIntensity(900.0f);
	Lantern->SetAttenuationRadius(650.0f);
	Lantern->SetCastShadows(false);
}

void ARootKeeperShadow::BeginPlay()
{
	Super::BeginPlay();

	// 지도에 나오면 어디에 있는지 먼저 알게 되므로 표시를 없앰. 광장에 다시 올 때마다 불리므로 이미 없앴는지 확인
	if (MapMarker)
	{
		MapMarker->DestroyComponent();
		MapMarker = nullptr;
	}
	UpdatePresence();
	GetWorldTimerManager().SetTimer(PresenceTimerHandle, this, &ARootKeeperShadow::UpdatePresence, RootShadowCheckInterval, true);
}

void ARootKeeperShadow::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 광장 맵이 내려가도 타이머는 남아 월드 없이 불리므로 멈춤
	GetWorldTimerManager().ClearTimer(PresenceTimerHandle);
	Super::EndPlay(EndPlayReason);
}

void ARootKeeperShadow::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	FVector Location = Shade->GetRelativeLocation();
	Location.Z = RootShadowFloatHeight * (1.0 + FMath::Sin(GetWorld()->GetTimeSeconds() * RootShadowFloatSpeed))
		- GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
	Shade->SetRelativeLocation(Location);
}

bool ARootKeeperShadow::ShouldAppear() const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const ARootGameMode* RootGameMode = GetWorld()->GetAuthGameMode<ARootGameMode>();
	return RootGameState && RootGameMode && Data && !Data->Stories.IsEmpty()
		&& RootGameState->IsNight() && RootGameMode->GetKeeperWeather()
		&& RootGameState->GetCurrentWeather() == RootGameMode->GetKeeperWeather()
		&& RootGameState->GetAffinity()->IsKeeperStoryReady()
		&& !RootGameState->GetQuests()->HasRecord(ERootQuestGoal::SeeSecret, RootSecret::KeeperShadow);
}

void ARootKeeperShadow::UpdatePresence()
{
	// 이야기를 나누는 도중에 자정이 지나도 사라지지 않음
	if (IsTalking())
	{
		return;
	}

	const bool bPresent = ShouldAppear();
	SetActorHiddenInGame(!bPresent);
	SetActorEnableCollision(bPresent);
}

void ARootKeeperShadow::Interact(APawn* Interactor)
{
	ARootPlayerController* PlayerController = Interactor ? Cast<ARootPlayerController>(Interactor->GetController()) : nullptr;
	if (!PlayerController || PlayerController->IsModalOpen() || !ShouldAppear())
	{
		return;
	}

	URootDialogueWidget* Dialogue = CreateWidget<URootDialogueWidget>(PlayerController, URootDialogueWidget::StaticClass());
	Dialogue->SetResident(this);
	Dialogue->SetScene(Data->Stories[0].Lines,
		[WeakThis = TWeakObjectPtr<ARootKeeperShadow>(this), WeakVisitor = TWeakObjectPtr<APawn>(Interactor)]()
		{
			if (WeakThis.IsValid() && WeakVisitor.IsValid())
			{
				if (ARootPlayerController* Listener = Cast<ARootPlayerController>(WeakVisitor->GetController()))
				{
					Listener->CloseModal();
				}
				WeakThis->Leave(WeakVisitor.Get());
			}
		});
	PlayerController->OpenModal(Dialogue, PlayerController->GetInteractAction());
}

void ARootKeeperShadow::Leave(APawn* Visitor)
{
	if (!URootQuestComponent::FindSecret(this, RootSecret::KeeperShadow))
	{
		return;
	}

	ARootPlayerState* RootPlayerState = Visitor->GetPlayerState<ARootPlayerState>();
	if (RootPlayerState && Reward)
	{
		RootPlayerState->AddFurniture(Reward, 1);
		ARootPlayerController::ShowMessageTo(Visitor,
			FText::Format(LOCTEXT("Reward", "{0}을 받았습니다. 건축 메뉴의 내 가구에 있습니다"), Reward->DisplayName));
	}

	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	if (ARootGameMode* RootGameMode = GetWorld()->GetAuthGameMode<ARootGameMode>())
	{
		RootGameMode->ClearWeather();
	}
}

FText ARootKeeperShadow::GetInteractionText(const APawn* Interactor) const
{
	return LOCTEXT("Approach", "그림자에게 다가가기");
}

#undef LOCTEXT_NAMESPACE
