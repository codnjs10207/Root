#include "Memory/RootTitanEar.h"

#include "Audio/RootAudioSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Dungeon/RootTitan.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Map/RootMapMarkerComponent.h"
#include "Materials/MaterialInterface.h"
#include "Memory/RootMemoryComponent.h"
#include "Memory/RootTitanData.h"
#include "Player/RootPlayerController.h"
#include "UI/RootDialogueWidget.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootTitanEar"

ARootTitanEar::ARootTitanEar()
{
	PrimaryActorTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> EarMesh(TEXT("/Game/Root/Art/Environment/SM_TitanEar.SM_TitanEar"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> EarMaterial(TEXT("/Game/Root/Art/Environment/M_Memory.M_Memory"));

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetStaticMesh(EarMesh.Object);
	Mesh->SetMaterial(0, EarMaterial.Object);
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));

	MapMarker = CreateDefaultSubobject<URootMapMarkerComponent>(TEXT("MapMarker"));
	MapMarker->SetMarker(LOCTEXT("Marker", "거신의 귀"), FLinearColor(0.25f, 0.75f, 1.0f));
}

URootMemoryComponent* ARootTitanEar::GetMemories() const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	return RootGameState ? RootGameState->GetMemories() : nullptr;
}

void ARootTitanEar::Interact(APawn* Interactor)
{
	ARootPlayerController* PlayerController = Interactor ? Cast<ARootPlayerController>(Interactor->GetController()) : nullptr;
	URootMemoryComponent* Memories = GetMemories();
	const TActorIterator<ARootTitan> Titan(GetWorld());
	if (!PlayerController || !Memories || PlayerController->IsModalOpen())
	{
		return;
	}
	if (!Titan || !Memories->IsAwake())
	{
		ARootPlayerController::ShowMessageTo(Interactor, LOCTEXT("Asleep", "귀를 기울여 보았지만 아무 소리도 들리지 않습니다"));
		return;
	}

	URootDialogueWidget* Dialogue = CreateWidget<URootDialogueWidget>(PlayerController, URootDialogueWidget::StaticClass());
	Dialogue->SetTitan(**Titan, *Memories->GetTitan());
	Dialogue->SetScene(Memories->StartTalk(),
		[WeakVisitor = TWeakObjectPtr<APawn>(Interactor), WeakDialogue = TWeakObjectPtr<URootDialogueWidget>(Dialogue),
			WeakMemories = TWeakObjectPtr<URootMemoryComponent>(Memories)]()
		{
			if (WeakVisitor.IsValid() && WeakDialogue.IsValid() && WeakMemories.IsValid())
			{
				FinishTalk(*WeakVisitor, *WeakDialogue, *WeakMemories);
			}
		});
	URootAudioSubsystem::Play(this, ERootSound::TitanVoice);
	PlayerController->OpenScene(*Dialogue, **Titan);
}

void ARootTitanEar::FinishTalk(APawn& Visitor, const URootDialogueWidget& Dialogue, URootMemoryComponent& Memories)
{
	const TArray<int32> Choices = Dialogue.GetPickedChoices();
	if (ARootPlayerController* Listener = Cast<ARootPlayerController>(Visitor.GetController()))
	{
		Listener->CloseModal();
	}

	const FText Notice = Memories.FinishTalk(Visitor, Choices);
	if (!Notice.IsEmpty())
	{
		ARootPlayerController::ShowMessageTo(&Visitor, Notice);
	}
}

FText ARootTitanEar::GetInteractionText(const APawn* Interactor) const
{
	const URootMemoryComponent* Memories = GetMemories();
	return Memories && Memories->IsAwake()
		? LOCTEXT("Talk", "거신에게 말 걸기")
		: LOCTEXT("Listen", "거신의 귀에 귀 기울이기");
}

#undef LOCTEXT_NAMESPACE
