#include "Secret/RootStarMerchant.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Crafting/RootRecipeData.h"
#include "Crafting/RootWorkbench.h"
#include "Engine/World.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerController.h"
#include "Quest/RootQuestComponent.h"
#include "TimerManager.h"
#include "UI/RootMenuWidget.h"

#define LOCTEXT_NAMESPACE "RootStarMerchant"

namespace
{
	constexpr float RootStarMerchantCheckInterval = 1.0f;
}

ARootStarMerchant::ARootStarMerchant()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	StarLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("StarLight"));
	StarLight->SetupAttachment(Mesh);
	StarLight->SetRelativeLocation(FVector(90.0, 0.0, 130.0));
	StarLight->SetLightColor(FLinearColor(0.55f, 0.7f, 1.0f));
	StarLight->SetIntensity(3000.0f);
	StarLight->SetAttenuationRadius(500.0f);
	StarLight->SetCastShadows(false);
}

void ARootStarMerchant::BeginPlay()
{
	Super::BeginPlay();

	UpdatePresence();
	GetWorldTimerManager().SetTimer(PresenceTimerHandle, this, &ARootStarMerchant::UpdatePresence, RootStarMerchantCheckInterval, true);
}

void ARootStarMerchant::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 광장 맵이 내려가도 타이머는 남아 월드 없이 불리므로 멈춤
	GetWorldTimerManager().ClearTimer(PresenceTimerHandle);
	Super::EndPlay(EndPlayReason);
}

void ARootStarMerchant::UpdatePresence()
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const bool bPresent = RootGameState && VisitWeather && RootGameState->IsNight()
		&& RootGameState->GetCurrentWeather() == VisitWeather;
	SetActorHiddenInGame(!bPresent);
	SetActorEnableCollision(bPresent);
}

bool ARootStarMerchant::CanInteract(const APawn* Interactor) const
{
	return !IsHidden();
}

void ARootStarMerchant::Interact(APawn* Interactor)
{
	ARootCharacter* Customer = Cast<ARootCharacter>(Interactor);
	ARootPlayerController* PlayerController = Customer ? Cast<ARootPlayerController>(Customer->GetController()) : nullptr;
	if (!PlayerController || PlayerController->IsModalOpen())
	{
		return;
	}

	const FText Words = URootQuestComponent::FindSecret(this, RootSecret::StarMerchant) ? FirstGreeting : Greeting;
	PlayerController->OpenMenu(LOCTEXT("Title", "별 조각 상인"),
		[WeakThis = TWeakObjectPtr<ARootStarMerchant>(this), WeakCustomer = TWeakObjectPtr<ARootCharacter>(Customer), Words](URootMenuWidget& Menu)
		{
			if (!WeakThis.IsValid() || !WeakCustomer.IsValid())
			{
				return;
			}
			Menu.AddText(Words);
			Menu.AddHeader(LOCTEXT("Trades", "운석 조각과 바꾸기"));
			for (const URootRecipeData* Trade : WeakThis->Trades)
			{
				if (Trade)
				{
					ARootWorkbench::AddRecipe(Menu, *Trade, *WeakCustomer);
				}
			}
		});
}

FText ARootStarMerchant::GetInteractionText(const APawn* Interactor) const
{
	return LOCTEXT("Meet", "별을 줍는 사람에게 말 걸기");
}

#undef LOCTEXT_NAMESPACE
