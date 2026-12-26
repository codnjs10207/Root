#include "Building/RootProjector.h"

#include "Blueprint/UserWidget.h"
#include "GameFramework/Pawn.h"
#include "Player/RootPlayerController.h"
#include "UI/RootProjectorWidget.h"

void ARootProjector::Interact(APawn* Interactor)
{
	if (ARootPlayerController* PlayerController =
		Interactor ? Cast<ARootPlayerController>(Interactor->GetController()) : nullptr)
	{
		PlayerController->OpenModal(CreateWidget<URootProjectorWidget>(PlayerController, URootProjectorWidget::StaticClass()),
			PlayerController->GetInteractAction());
	}
}

FText ARootProjector::GetInteractionText(const APawn* Interactor) const
{
	return NSLOCTEXT("RootProjector", "Watch", "추억 다시 보기");
}
