#include "Quest/RootErrandSpot.h"

#include "Audio/RootAudioSubsystem.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Map/RootMapMarkerComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Player/RootPlayerController.h"
#include "Quest/RootErrandComponent.h"
#include "Quest/RootQuestComponent.h"

ARootErrandSpot::ARootErrandSpot()
{
	PrimaryActorTick.bCanEverTick = false;

	// 상호작용 검사에만 잡히고 아무것도 막지 않음
	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	SetRootComponent(Trigger);
	Trigger->SetBoxExtent(FVector(60.0, 60.0, 90.0));
	Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	Trigger->SetCollisionResponseToChannel(ECC_Visibility, ECR_Overlap);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Trigger);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Mesh);
	Glow->SetRelativeLocation(FVector(0.0, 0.0, 40.0));
	Glow->SetLightColor(FLinearColor(1.0f, 0.75f, 0.35f));
	Glow->SetIntensity(900.0f);
	Glow->SetAttenuationRadius(260.0f);
	Glow->SetCastShadows(false);

	MapMarker = CreateDefaultSubobject<URootMapMarkerComponent>(TEXT("MapMarker"));
}

void ARootErrandSpot::BeginPlay()
{
	Super::BeginPlay();

	Glow->SetVisibility(Mesh->GetStaticMesh() != nullptr);
	if (URootErrandComponent* Errands = GetErrands())
	{
		Errands->OnErrandsChanged.AddUObject(this, &ARootErrandSpot::UpdateShown);
	}
	UpdateShown();
}

void ARootErrandSpot::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (URootErrandComponent* Errands = GetErrands())
	{
		Errands->OnErrandsChanged.RemoveAll(this);
	}
	Super::EndPlay(EndPlayReason);
}

URootErrandComponent* ARootErrandSpot::GetErrands() const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	return RootGameState ? RootGameState->GetErrands() : nullptr;
}

bool ARootErrandSpot::IsWaiting() const
{
	const URootErrandComponent* Errands = GetErrands();
	return Errands && Errands->IsActive(Errand)
		&& !GetWorld()->GetGameState<ARootGameState>()->GetQuests()->HasRecord(Goal, SpotId);
}

bool ARootErrandSpot::IsOpen() const
{
	if (OpenHour == CloseHour)
	{
		return true;
	}

	const float Hour = GetWorld()->GetGameState<ARootGameState>()->GetMinuteOfDay() / 60.0f;
	return OpenHour < CloseHour ? Hour >= OpenHour && Hour < CloseHour : Hour >= OpenHour || Hour < CloseHour;
}

void ARootErrandSpot::UpdateShown()
{
	const bool bWaiting = IsWaiting();
	SetActorHiddenInGame(!bWaiting);
	for (AActor* Light : DarkUntilDone)
	{
		if (Light)
		{
			Light->SetActorHiddenInGame(bWaiting);
		}
	}

	UStaticMeshComponent* Lamp = DarkLamp ? DarkLamp->GetStaticMeshComponent() : nullptr;
	const int32 Glass = Lamp ? Lamp->GetMaterialIndex(TEXT("Pz_lampglow")) : INDEX_NONE;
	if (Glass != INDEX_NONE)
	{
		// 비우면 메시의 원래 재질로 돌아감
		Lamp->SetMaterial(Glass, nullptr);
		if (bWaiting)
		{
			Lamp->CreateDynamicMaterialInstance(Glass)->SetVectorParameterValue(TEXT("Glow"), FLinearColor::Black);
		}
	}
}

bool ARootErrandSpot::CanInteract(const APawn* Interactor) const
{
	return Interactor && IsWaiting();
}

void ARootErrandSpot::Interact(APawn* Interactor)
{
	if (!Interactor || !IsWaiting())
	{
		return;
	}
	if (!IsOpen())
	{
		ARootPlayerController::ShowMessageTo(Interactor, ClosedText);
		return;
	}

	if (URootAudioSubsystem* Audio = GetWorld()->GetSubsystem<URootAudioSubsystem>())
	{
		if (bPerformance)
		{
			Audio->PlayPerformance(Sound, GetActorLocation());
		}
		else
		{
			Audio->PlaySoundAt(Sound, GetActorLocation());
		}
	}
	ARootPlayerController::ShowMessageTo(Interactor, DoneText);

	// 기록이 바뀌면 OnErrandsChanged가 불려 이 자리가 숨음
	URootQuestComponent::Report(this, Goal, nullptr, 1, SpotId);
}
