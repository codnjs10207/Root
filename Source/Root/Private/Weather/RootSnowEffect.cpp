#include "Weather/RootSnowEffect.h"

#include "CollisionQueryParams.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "Farming/RootFarmTile.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherParticleComponent.h"
#include "Weather/RootWeatherSurface.h"

namespace
{
	// 얼음 메시의 반지름
	constexpr float RootIceMeshRadius = 45.0f;

	// 이보다 높이가 다르면 물건 위나 턱으로 봄
	constexpr float RootIceFloorTolerance = 1.0f;
}

ARootSnowEffect::ARootSnowEffect()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> FlakeMesh(TEXT("/Game/Root/Art/Weather/SM_Weather_Flake.SM_Weather_Flake"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SparkMesh(TEXT("/Game/Root/Art/Weather/SM_Weather_Ember.SM_Weather_Ember"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> IceMesh(TEXT("/Game/Root/Art/Weather/SM_Weather_Ice.SM_Weather_Ice"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> SurfaceFinder(TEXT("/Game/Root/Art/Weather/M_WeatherSurface.M_WeatherSurface"));
	static ConstructorHelpers::FObjectFinder<UTexture> TextureFinder(TEXT("/Game/Root/Art/Weather/T_Weather_Ice.T_Weather_Ice"));
	SurfaceMaterial = SurfaceFinder.Object;
	IceTexture = TextureFinder.Object;

	Particles->SetStaticMesh(FlakeMesh.Object);
	FRootWeatherParticleSettings& Flake = Particles->Settings;
	Flake.Count = 650;
	Flake.Velocity = FVector(90.0f, 40.0f, -110.0f);
	Flake.Scale = FVector(0.11f);
	Flake.ScaleVariation = 0.45f;
	Flake.SwayDistance = 35.0f;
	Flake.SpinSpeed = 70.0f;
	Flake.Color = FLinearColor(0.16f, 0.62f, 1.0f);
	Flake.Glow = 1.8f;
	Flake.Extent = FVector(1100.0f, 1100.0f, 550.0f);
	Flake.ThinDistance = 320.0f;
	Flake.HideDistance = 110.0f;
	Flake.Opacity = 0.95f;

	// 눈꽃 사이에서 반짝이는 전자기 알갱이
	DetailParticles->SetStaticMesh(SparkMesh.Object);
	FRootWeatherParticleSettings& Spark = DetailParticles->Settings;
	Spark.Count = 300;
	Spark.Velocity = FVector(150.0f, 70.0f, -60.0f);
	Spark.Scale = FVector(0.02f);
	Spark.SwayDistance = 50.0f;
	Spark.SpinSpeed = 240.0f;
	Spark.Color = FLinearColor(0.45f, 0.88f, 1.0f);
	Spark.Glow = 2.5f;

	// 액터는 카메라를 따라다니므로 얼음판은 월드에 고정
	IcePatches = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("IcePatches"));
	IcePatches->SetupAttachment(SceneRoot);
	IcePatches->SetUsingAbsoluteLocation(true);
	IcePatches->SetUsingAbsoluteRotation(true);
	IcePatches->SetUsingAbsoluteScale(true);
	IcePatches->SetStaticMesh(IceMesh.Object);
	IcePatches->SetCollisionProfileName(TEXT("NoCollision"));
	IcePatches->SetCastShadow(false);
	IcePatches->SetCanEverAffectNavigation(false);
}

void ARootSnowEffect::BeginPlay()
{
	Super::BeginPlay();

	FRootWeatherSurfaceSettings IceSettings;
	IceSettings.BaseTexture = IceTexture;
	IceSettings.Roughness = 0.14f;
	RootWeatherSurface::ApplyMaterial(IcePatches, SurfaceMaterial, IceSettings);

	// 게임 시작과 동시에 불리면 농사 타일이 아직 없을 수 있어 한 프레임 뒤에 깖
	GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(
		this, [this, Center = GetActorLocation()]() { PlaceIce(Center); }));
}

void ARootSnowEffect::PlaceIce(const FVector& Center)
{
	FVector CenterFloor;
	if (!FindFloor(Center, CenterFloor))
	{
		return;
	}

	// 물건에 가려 자리를 못 찾는 경우가 있어 넉넉히 시도
	const int32 MaxAttempts = IceCount * 8;
	for (int32 Attempt = 0; Attempt < MaxAttempts && IcePatches->GetInstanceCount() < IceCount; ++Attempt)
	{
		const FVector2D Offset = FMath::RandPointInCircle(IceAreaRadius);
		const float Radius = FMath::FRandRange(MinIceRadius, FMath::Max(MinIceRadius, MaxIceRadius));
		const FVector Location = CenterFloor + FVector(Offset, 0.0f);
		if (!IsOpenFloor(Location, Radius))
		{
			continue;
		}

		// 얼음판끼리 겹쳐도 깜빡이지 않도록 높이를 조금씩 다르게 둠
		const FVector Lift(0.0f, 0.0f, 0.02f * IcePatches->GetInstanceCount());
		const float Scale = Radius / RootIceMeshRadius;
		const FRotator Rotation(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f);
		IcePatches->AddInstance(FTransform(Rotation, Location + Lift, FVector(Scale, Scale, 1.0f)), true);
	}
}

bool ARootSnowEffect::IsOpenFloor(const FVector& Location, float Radius) const
{
	constexpr int32 EdgePointCount = 6;

	FVector Floor;
	if (!FindFloor(Location, Floor) || FMath::Abs(Floor.Z - Location.Z) > RootIceFloorTolerance)
	{
		return false;
	}

	for (int32 Index = 0; Index < EdgePointCount; ++Index)
	{
		const FVector Edge = Location + FRotator(0.0f, 360.0f * Index / EdgePointCount, 0.0f).Vector() * Radius;
		if (!FindFloor(Edge, Floor) || FMath::Abs(Floor.Z - Location.Z) > RootIceFloorTolerance)
		{
			return false;
		}
	}
	return true;
}

bool ARootSnowEffect::FindFloor(const FVector& Location, FVector& OutFloor) const
{
	constexpr float TraceUp = 300.0f;
	constexpr float TraceDown = 1000.0f;

	FHitResult Hit;
	const FCollisionQueryParams QueryParams(
		SCENE_QUERY_STAT(RootIceFloor), false, UGameplayStatics::GetPlayerPawn(this, 0));
	const bool bHit = GetWorld()->LineTraceSingleByChannel(
		Hit, Location + FVector(0.0f, 0.0f, TraceUp), Location - FVector(0.0f, 0.0f, TraceDown), ECC_Visibility, QueryParams);
	if (!bHit || Cast<ARootFarmTile>(Hit.GetActor()))
	{
		return false;
	}

	OutFloor = Hit.ImpactPoint;
	return true;
}
