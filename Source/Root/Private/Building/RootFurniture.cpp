#include "Building/RootFurniture.h"

#include "Building/RootBuildableData.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Internationalization/TextLocalizationManager.h"
#include "Leisure/RootSeat.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Weather/RootWeatherData.h"

namespace
{
	// 도는 부분이 1초에 도는 각도
	constexpr float RootSpinSpeed = 45.0f;
	constexpr float RootCarouselSpeed = 20.0f;

	// 1초에 바뀌는 정도. 불은 금방 켜지고 김은 천천히 서림
	constexpr float RootNightBlendSpeed = 0.6f;
	constexpr float RootFrostBlendSpeed = 0.25f;

	// 꺼진 등에 남는 빛의 비율
	constexpr float RootUnlitGlow = 0.03f;

	// 벽에 건 등의 불이 벽 속에 묻히거나 벽을 하얗게 태우지 않도록 앞으로 내는 거리
	constexpr double RootWallLightDistance = 40.0;

	// 꽃이 피고 오므라들 때 눌리는 정도
	constexpr double RootBloomSquash = 0.3;

	const FName RootGlowParameter(TEXT("Glow"));
	const FName RootDayParameter(TEXT("Day"));
	const FName RootFrostParameter(TEXT("Frost"));
}

ARootFurniture::ARootFurniture()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Mesh);
	Light->SetAttenuationRadius(550.0f);
	Light->SetCastShadows(false);
	Light->SetVisibility(false);

	Spinner = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Spinner"));
	Spinner->SetupAttachment(Mesh);
	Spinner->SetCollisionProfileName(TEXT("NoCollision"));
	Spinner->SetCanEverAffectNavigation(false);
}

void ARootFurniture::BeginPlay()
{
	Super::BeginPlay();

	const URootBuildableData* Furniture = GetData();
	if (!Furniture || !Furniture->Mesh)
	{
		return;
	}

	// 기본 모습의 머티리얼을 비워 메시에 지정된 것을 씀
	Mesh->EmptyOverrideMaterials();
	Mesh->SetStaticMesh(Furniture->GetMesh());
	if (Furniture->bWalkable || Furniture->IsWallItem())
	{
		Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		Mesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	}
	if (Furniture->SpinMesh)
	{
		Spinner->SetStaticMesh(Furniture->SpinMesh);
		Spinner->SetRelativeLocation(Furniture->SpinLocation);
		SetActorTickEnabled(true);
	}

	SetupLight(*Furniture);
	SetupSeat(*Furniture);
	SetupReaction(*Furniture);
	if (Furniture->EnglishMesh)
	{
		LanguageHandle = FTextLocalizationManager::Get().OnTextRevisionChangedEvent.AddUObject(this, &ARootFurniture::HandleLanguageChanged);
	}
}

void ARootFurniture::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	FTextLocalizationManager::Get().OnTextRevisionChangedEvent.Remove(LanguageHandle);
	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnNightChanged.RemoveDynamic(this, &ARootFurniture::HandleNightChanged);
		RootGameState->OnWeatherChanged.RemoveDynamic(this, &ARootFurniture::HandleWeatherChanged);
	}

	if (Seat && EndPlayReason == EEndPlayReason::Destroyed)
	{
		Seat->Destroy();
	}

	Super::EndPlay(EndPlayReason);
}

void ARootFurniture::SetupLight(const URootBuildableData& Furniture)
{
	if (Furniture.LightIntensity <= 0.0f)
	{
		return;
	}

	const double Forward = Furniture.IsWallItem() ? Furniture.Mesh->GetBoundingBox().Max.X + RootWallLightDistance : 0.0;
	Light->SetRelativeLocation(FVector(Forward, 0.0, Furniture.LightHeight));
	Light->SetLightColor(Furniture.LightColor);
	Light->SetIntensity(Furniture.LightIntensity);
	Light->SetVisibility(true);
}

void ARootFurniture::SetupSeat(const URootBuildableData& Furniture)
{
	if (Furniture.SeatLocation.Z <= 0.0)
	{
		return;
	}

	// 앉은 머리가 등받이의 충돌 안에 들어가면 카메라가 얼굴까지 당겨지므로 카메라는 막지 않게 함
	Mesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	// 주인으로 지정해 두면 재배치할 때 함께 옮겨짐
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Seat = GetWorld()->SpawnActor<ARootSeat>(ARootSeat::StaticClass(),
		FTransform(Furniture.SeatLocation) * GetActorTransform(), SpawnParameters);
	if (Seat)
	{
		Seat->SetMusic(Furniture.SeatMusic);
	}
}

void ARootFurniture::SetupReaction(const URootBuildableData& Furniture)
{
	ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	if (Furniture.Reaction == ERootFurnitureReaction::None || !RootGameState)
	{
		return;
	}

	if (Furniture.Reaction != ERootFurnitureReaction::Bloom)
	{
		CollectReactiveMaterials(Furniture.Reaction == ERootFurnitureReaction::Window);
	}

	RootGameState->OnNightChanged.AddDynamic(this, &ARootFurniture::HandleNightChanged);
	RootGameState->OnWeatherChanged.AddDynamic(this, &ARootFurniture::HandleWeatherChanged);
	HandleNightChanged(RootGameState->IsNight());
	HandleWeatherChanged(RootGameState->GetCurrentWeather());

	// 처음 놓을 때는 기다리지 않고 지금 시간과 날씨에 맞춤
	NightBlend = TargetNight;
	FrostBlend = TargetFrost;
	ApplyReaction();
}

void ARootFurniture::CollectReactiveMaterials(bool bWindow)
{
	for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
	{
		const UMaterialInterface* Material = Mesh->GetMaterial(Slot);
		float Value = 0.0f;
		const bool bHasValue = Material && Material->GetScalarParameterValue(bWindow ? RootDayParameter : RootGlowParameter, Value);
		if (!bHasValue || (!bWindow && Value <= 0.0f))
		{
			continue;
		}

		if (UMaterialInstanceDynamic* Reactive = Mesh->CreateDynamicMaterialInstance(Slot))
		{
			ReactiveMaterials.Add(Reactive);
			FullGlows.Add(Value);
		}
	}
}

void ARootFurniture::HandleNightChanged(bool bNewNight)
{
	TargetNight = bNewNight ? 1.0f : 0.0f;
	SetActorTickEnabled(true);

	// 사진 모드에서는 게임이 멈춰 있어 천천히 바뀌지 못함
	if (GetWorld()->IsPaused())
	{
		NightBlend = TargetNight;
		ApplyReaction();
	}
}

void ARootFurniture::HandleWeatherChanged(URootWeatherData* NewWeather)
{
	TargetFrost = NewWeather && NewWeather->bFrostsWindows ? 1.0f : 0.0f;
	SetActorTickEnabled(true);
}

void ARootFurniture::HandleLanguageChanged()
{
	Mesh->SetStaticMesh(GetData()->GetMesh());
}

void ARootFurniture::ApplyReaction()
{
	const URootBuildableData* Furniture = GetData();
	switch (Furniture->Reaction)
	{
	case ERootFurnitureReaction::NightLight:
		Light->SetIntensity(Furniture->LightIntensity * NightBlend);
		for (int32 Index = 0; Index < ReactiveMaterials.Num(); ++Index)
		{
			ReactiveMaterials[Index]->SetScalarParameterValue(RootGlowParameter, FullGlows[Index] * FMath::Lerp(RootUnlitGlow, 1.0f, NightBlend));
		}
		break;
	case ERootFurnitureReaction::Window:
		for (UMaterialInstanceDynamic* Material : ReactiveMaterials)
		{
			Material->SetScalarParameterValue(RootDayParameter, 1.0f - NightBlend);
			Material->SetScalarParameterValue(RootFrostParameter, FrostBlend);
		}
		break;
	case ERootFurnitureReaction::Bloom:
	{
		UStaticMesh* Shape = NightBlend >= 0.5f && Furniture->NightMesh ? Furniture->NightMesh : Furniture->Mesh;
		if (Mesh->GetStaticMesh() != Shape)
		{
			Mesh->SetStaticMesh(Shape);
		}

		// 살짝 눌렸다가 펴지면서 모양이 바뀜
		Mesh->SetRelativeScale3D(FVector(1.0, 1.0, 1.0 - RootBloomSquash * FMath::Sin(NightBlend * UE_PI)));
		break;
	}
	default:
		break;
	}
}

void ARootFurniture::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const URootBuildableData* Furniture = GetData();
	if (!Furniture)
	{
		return;
	}

	if (NightBlend != TargetNight || FrostBlend != TargetFrost)
	{
		NightBlend = FMath::FInterpConstantTo(NightBlend, TargetNight, DeltaSeconds, RootNightBlendSpeed);
		FrostBlend = FMath::FInterpConstantTo(FrostBlend, TargetFrost, DeltaSeconds, RootFrostBlendSpeed);
		ApplyReaction();
	}
	else if (!Furniture->SpinMesh)
	{
		SetActorTickEnabled(false);
	}

	if (Furniture->SpinMesh)
	{
		Spinner->AddLocalRotation(Furniture->bSpinAroundUp
			? FRotator(0.0f, RootCarouselSpeed * DeltaSeconds, 0.0f)
			: FRotator(0.0f, 0.0f, RootSpinSpeed * DeltaSeconds));
	}
}
