#include "Combat/RootChainBolt.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float RootChainBoltTime = 0.28f;
	constexpr float RootChainBoltGlow = 6.0f;
	constexpr float RootChainLightIntensity = 90.0f;

	// 하늘의 번개를 짧게 줄여 쓰므로, 너무 가늘어지지 않게 옆으로 더 키움
	constexpr float RootChainBoltWidth = 1.8f;
}

ARootChainBolt::ARootChainBolt()
{
	PrimaryActorTick.bCanEverTick = true;
	InitialLifeSpan = RootChainBoltTime;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> MeshFinder(TEXT("/Game/Root/Art/Weather/SM_Weather_Bolt.SM_Weather_Bolt"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(
		TEXT("/Game/Root/Art/Weather/M_WeatherParticle.M_WeatherParticle"));
	BoltMaterial = MaterialFinder.Object;

	Bolt = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Bolt"));
	SetRootComponent(Bolt);
	Bolt->SetStaticMesh(MeshFinder.Object);
	Bolt->SetCollisionProfileName(TEXT("NoCollision"));
	Bolt->SetCanEverAffectNavigation(false);
	Bolt->SetCastShadow(false);

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Bolt);
	Light->SetUsingAbsoluteScale(true);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(RootChainLightIntensity);
	Light->SetAttenuationRadius(500.0f);
	Light->SetCastShadows(false);
}

void ARootChainBolt::Spawn(const UObject* Source, const FVector& From, const FVector& To, const FLinearColor& Color)
{
	UWorld* World = Source ? Source->GetWorld() : nullptr;
	FActorSpawnParameters Parameters;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ARootChainBolt* ChainBolt = World ? World->SpawnActor<ARootChainBolt>(From, FRotator::ZeroRotator, Parameters) : nullptr)
	{
		ChainBolt->Stretch(From, To, Color);
	}
}

void ARootChainBolt::Stretch(const FVector& From, const FVector& To, const FLinearColor& Color)
{
	// 번개 메시는 원점에서 +Z로 뻗어 있음
	const UStaticMesh* Mesh = Bolt->GetStaticMesh();
	const float Height = Mesh ? Mesh->GetBoundingBox().Max.Z : 0.0f;
	if (Height <= 0.0f || From.Equals(To))
	{
		Destroy();
		return;
	}

	const float Scale = FVector::Dist(From, To) / Height;
	SetActorTransform(FTransform(FRotationMatrix::MakeFromZ(To - From).ToQuat(), From,
		FVector(Scale * RootChainBoltWidth, Scale * RootChainBoltWidth, Scale)));
	Light->SetWorldLocation(To);
	Light->SetLightColor(Color);

	Material = Bolt->CreateDynamicMaterialInstance(0, BoltMaterial);
	if (Material)
	{
		Material->SetVectorParameterValue(TEXT("Color"), Color);
		Material->SetScalarParameterValue(TEXT("Glow"), RootChainBoltGlow);
		Material->SetScalarParameterValue(TEXT("Opacity"), 1.0f);
	}
}

void ARootChainBolt::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float Brightness = FMath::Clamp(GetLifeSpan() / RootChainBoltTime, 0.0f, 1.0f);
	Light->SetIntensity(RootChainLightIntensity * Brightness);
	if (Material)
	{
		Material->SetScalarParameterValue(TEXT("Opacity"), Brightness);
	}
}
