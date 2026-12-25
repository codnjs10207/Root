#include "Quest/RootNoticeBoard.h"

#include "Components/BoxComponent.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Map/RootMapMarkerComponent.h"
#include "Player/RootPlayerController.h"
#include "Quest/RootCommissionComponent.h"
#include "UI/RootMenuWidget.h"

#define LOCTEXT_NAMESPACE "RootNoticeBoard"

ARootNoticeBoard::ARootNoticeBoard()
{
	PrimaryActorTick.bCanEverTick = false;

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	SetRootComponent(Trigger);
	Trigger->SetBoxExtent(FVector(60.0f, 170.0f, 130.0f));
	Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	Trigger->SetCollisionResponseToChannel(ECC_Visibility, ECR_Overlap);

	MapMarker = CreateDefaultSubobject<URootMapMarkerComponent>(TEXT("MapMarker"));
	MapMarker->SetMarker(LOCTEXT("MapLabel", "의뢰 게시판"), FLinearColor(1.0f, 0.8f, 0.3f));
}

FText ARootNoticeBoard::GetInteractionText(const APawn* Interactor) const
{
	return LOCTEXT("Read", "의뢰 게시판 보기");
}

void ARootNoticeBoard::Interact(APawn* Interactor)
{
	ARootPlayerController* PlayerController = Interactor ? Cast<ARootPlayerController>(Interactor->GetController()) : nullptr;
	if (PlayerController)
	{
		PlayerController->OpenMenu(LOCTEXT("Title", "의뢰 게시판"),
			[WeakThis = TWeakObjectPtr<ARootNoticeBoard>(this),
				Reader = TWeakObjectPtr<ARootPlayerState>(Interactor->GetPlayerState<ARootPlayerState>())](URootMenuWidget& Menu)
			{
				if (WeakThis.IsValid() && Reader.IsValid())
				{
					WeakThis->BuildMenu(Menu, Reader);
				}
			});
	}
}

void ARootNoticeBoard::BuildMenu(URootMenuWidget& Menu, TWeakObjectPtr<ARootPlayerState> Reader) const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	if (!RootGameState)
	{
		return;
	}

	URootCommissionComponent* Commissions = RootGameState->GetCommissions();
	const TWeakObjectPtr<URootCommissionComponent> WeakCommissions = Commissions;
	const TArray<FRootCommission>& Offers = Commissions->GetBoardOffers(RootGameState->GetCurrentDay());
	Menu.AddHeader(LOCTEXT("OffersHeader", "오늘 붙은 의뢰"));
	if (Offers.IsEmpty())
	{
		Menu.AddText(LOCTEXT("NoOffers", "오늘의 의뢰를 모두 받았습니다. 내일 새 의뢰가 붙습니다."));
	}
	else if (!Commissions->CanAcceptOffer())
	{
		Menu.AddText(LOCTEXT("TooMany", "받은 의뢰가 너무 많습니다. 먼저 받은 것을 끝내고 오세요."));
	}
	for (int32 Index = 0; Index < Offers.Num(); ++Index)
	{
		const FRootCommission& Offer = Offers[Index];
		Menu.AddEntry(FText::Format(LOCTEXT("Offer", "{0} {1}개"), Offer.Item->DisplayName, Offer.Count),
			FText::Format(LOCTEXT("OfferDetail", "보상 {0} 코인, 눌러서 받기"), FText::AsNumber(Offer.RewardCoins)),
			Commissions->CanAcceptOffer(), [WeakCommissions, Index]()
			{
				if (WeakCommissions.IsValid())
				{
					WeakCommissions->AcceptOffer(Index);
				}
			}, FText::GetEmpty(), Offer.Item->Icon);
	}

	const TArray<FRootCommission>& Accepted = Commissions->GetCommissions();
	if (Accepted.IsEmpty())
	{
		return;
	}

	Menu.AddHeader(LOCTEXT("AcceptedHeader", "받은 의뢰"));
	for (int32 Index = 0; Index < Accepted.Num(); ++Index)
	{
		const FRootCommission& Commission = Accepted[Index];
		Menu.AddEntry(FText::Format(LOCTEXT("Deliver", "{0} {1}개 보내기"), Commission.Item->DisplayName, Commission.Count),
			FText::Format(LOCTEXT("DeliverDetail", "가진 것 {0}개, 보상 {1} 코인"),
				Reader->GetInventory()->GetItemCount(Commission.Item), FText::AsNumber(Commission.RewardCoins)),
			URootCommissionComponent::CanDeliver(*Reader, Commission), [WeakCommissions, Reader, Index]()
			{
				if (WeakCommissions.IsValid() && Reader.IsValid())
				{
					WeakCommissions->Deliver(*Reader, Index);
				}
			}, FText::GetEmpty(), Commission.Item->Icon);
	}
}

#undef LOCTEXT_NAMESPACE
