#include "Effect/RootSpriteComponent.h"

#include "Camera/PlayerCameraManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// 기본 판의 한 변(cm)
	constexpr float RootSpritePlaneSize = 100.0f;

	// 재질의 PerInstanceCustomData. 장 번호, 진하기, 달궈진 정도
	constexpr int32 RootSpriteDataCount = 3;
	constexpr float RootFlipbookFrames = 64.0f;

	// 그림의 처음과 끝은 거의 비어 있으므로 가운데만 씀
	constexpr float RootFlipbookStart = 0.10f;
	constexpr float RootFlipbookEnd = 0.98f;

	// 멀리 있는 불티가 화면에서 한 점보다 가늘어져 깜빡이지 않게 하는 폭. 거리에 곱함
	constexpr double RootMinSparkWidth = 0.0011;

	constexpr float RootBounceSpeed = 0.4f;
	constexpr float RootBounceSlide = 0.6f;

	const FTransform RootHiddenSprite(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);

	const TCHAR* const RootSpriteMaterialNames[] =
	{
		TEXT("MI_Fx_Smoke"), TEXT("MI_Fx_Dust"), TEXT("MI_Fx_Fire"), TEXT("MI_Fx_Flash"), TEXT("MI_Fx_Glow"), TEXT("MI_Fx_Shock"),
		TEXT("M_Fx_Streak"), TEXT("M_Fx_Warp"), TEXT("MI_Fx_SteadyFlash"), TEXT("MI_Fx_SteadyGlow"), TEXT("MI_Fx_SteadyShock")
	};
	static_assert(UE_ARRAY_COUNT(RootSpriteMaterialNames) == static_cast<int32>(ERootSprite::Count));

	float RandomIn(const FVector2f& Range)
	{
		return FMath::FRandRange(Range.X, Range.Y);
	}
}

URootSpriteComponent::URootSpriteComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneFinder(TEXT("/Engine/BasicShapes/Plane.Plane"));
	SetStaticMesh(PlaneFinder.Object);

	// 때릴 때마다 여러 개를 만들므로 재질은 기본 객체에서 한 번만 찾음
	if (HasAnyFlags(RF_ClassDefaultObject))
	{
		for (const TCHAR* Name : RootSpriteMaterialNames)
		{
			const FString Path = FString::Printf(TEXT("/Game/Root/Art/Effect/%s.%s"), Name, Name);
			SpriteMaterials.Add(ConstructorHelpers::FObjectFinderOptional<UMaterialInterface>(*Path).Get());
		}
	}

	NumCustomDataFloats = RootSpriteDataCount;
	SetCollisionProfileName(TEXT("NoCollision"));
	SetCastShadow(false);
	SetCanEverAffectNavigation(false);
}

void URootSpriteComponent::Burst(const FRootSpriteLayer& NewLayer, float FloorHeight)
{
	Layer = NewLayer;
	Floor = FloorHeight;
	ElapsedTime = 0.0f;

	UMaterialInterface* SpriteMaterial = GetDefault<URootSpriteComponent>()->SpriteMaterials[static_cast<int32>(Layer.Sprite)];
	if (UMaterialInstanceDynamic* Material = CreateDynamicMaterialInstance(0, SpriteMaterial))
	{
		Material->SetVectorParameterValue(TEXT("Color"), Layer.Color);
	}

	// 연기 위에 불, 그 위에 빛이 오게 함
	SetTranslucentSortPriority(static_cast<int32>(Layer.Sprite));

	Sprites.Reset(Layer.Count);
	for (int32 Index = 0; Index < Layer.Count; ++Index)
	{
		Sprites.Add(MakeSprite(Index));
	}
	Transforms.Init(RootHiddenSprite, Layer.Count);
	ClearInstances();
	AddInstances(Transforms, false);
	SetComponentTickEnabled(true);
}

URootSpriteComponent::FSprite URootSpriteComponent::MakeSprite(int32 Index) const
{
	const FTransform& Origin = GetComponentTransform();
	FVector Direction;
	if (Layer.bOutward)
	{
		const float Angle = UE_TWO_PI * (Index + FMath::FRand() * 0.8f) / FMath::Max(Layer.Count, 1);
		Direction = FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0);
	}
	else
	{
		Direction = Origin.TransformVectorNoScale(Layer.Direction.GetSafeNormal());
		if (Layer.Cone > 0.0f)
		{
			Direction = FMath::VRandCone(Direction, FMath::DegreesToRadians(Layer.Cone));
		}
	}

	FSprite Sprite;
	Sprite.Location = Origin.TransformPositionNoScale(Layer.Origin) + FMath::VRand() * (Layer.Scatter * FMath::FRand());
	Sprite.Velocity = Direction * RandomIn(Layer.Speed);
	Sprite.Life = RandomIn(Layer.Life);
	Sprite.Size = RandomIn(Layer.Size);
	Sprite.Roll = FMath::FRand() * UE_TWO_PI;
	Sprite.Spin = FMath::FRandRange(-0.6f, 0.6f);
	Sprite.Seed = FMath::FRand();
	Sprite.Delay = Layer.EmitTime * Index / FMath::Max(Layer.Count, 1);
	return Sprite;
}

void URootSpriteComponent::Move(FSprite& Sprite, float DeltaTime) const
{
	Sprite.Velocity *= FMath::Exp(-Layer.Drag * DeltaTime);
	Sprite.Velocity.Z -= Layer.Gravity * DeltaTime;
	Sprite.Location += Sprite.Velocity * DeltaTime;
	if (Layer.bBounce && Sprite.Location.Z < Floor && Sprite.Velocity.Z < 0.0)
	{
		Sprite.Location.Z = Floor;
		Sprite.Velocity *= FVector(RootBounceSlide, RootBounceSlide, -RootBounceSpeed);
	}
}

FTransform URootSpriteComponent::FaceCamera(const FSprite& Sprite, float Age, const FVector& Eye) const
{
	FVector Location = Sprite.Location;
	if (Layer.Drift > 0.0f)
	{
		const float Phase = Sprite.Seed * UE_TWO_PI;
		Location += FVector(FMath::Sin(Age * 6.0f + Phase), FMath::Cos(Age * 5.0f + Phase * 2.0f), 0.0) * (Layer.Drift * Age);
	}

	const float Width = Sprite.Size * FMath::Lerp(Layer.Grow.X, Layer.Grow.Y, FMath::Sqrt(Age));
	if (Layer.bFlat)
	{
		return FTransform(FRotator(0.0f, FMath::RadiansToDegrees(Sprite.Roll), 0.0f), Location, FVector(Width / RootSpritePlaneSize));
	}

	const FVector ToEye = Eye - Location;
	const double Distance = ToEye.Size();
	const FVector Facing = Distance > UE_KINDA_SMALL_NUMBER ? FVector(ToEye / Distance) : FVector::UpVector;
	if (Layer.StretchTime > 0.0f)
	{
		// 머리(+X)는 지금 자리에 있고 꼬리가 지나온 쪽으로 늘어짐
		const double SparkWidth = FMath::Max<double>(Width, Distance * RootMinSparkWidth);
		const FVector Along = Sprite.Velocity.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
		const double Length = Sprite.Velocity.Size() * Layer.StretchTime + SparkWidth;
		return FTransform(FRotationMatrix::MakeFromXZ(Along, Facing).ToQuat(), Location - Along * (Length * 0.5),
			FVector(Length, SparkWidth, RootSpritePlaneSize) / RootSpritePlaneSize);
	}

	const FQuat Turn(Facing, Sprite.Roll + Sprite.Spin * Age);
	return FTransform(Turn * FRotationMatrix::MakeFromZX(Facing, FVector::UpVector).ToQuat(), Location, FVector(Width / RootSpritePlaneSize));
}

void URootSpriteComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (!Player || !Player->PlayerCameraManager)
	{
		return;
	}
	const FVector Eye = Player->PlayerCameraManager->GetCameraLocation();

	ElapsedTime += DeltaTime;
	const float Time = ElapsedTime - Layer.Delay;
	bool bAnyAlive = Time < 0.0f;
	for (int32 Index = 0; Index < Sprites.Num() && Time >= 0.0f; ++Index)
	{
		FSprite& Sprite = Sprites[Index];
		const float SpriteTime = Time - Sprite.Delay;
		if (SpriteTime < 0.0f)
		{
			bAnyAlive = true;
			continue;
		}

		const float Age = SpriteTime / Sprite.Life;
		if (Age >= 1.0f)
		{
			Transforms[Index] = RootHiddenSprite;
			continue;
		}
		bAnyAlive = true;

		Move(Sprite, FMath::Min(DeltaTime, SpriteTime));
		Transforms[Index] = FaceCamera(Sprite, Age, Eye);

		const float Left = 1.0f - Age;
		const float Twinkle = Layer.bTwinkle ? 0.55f + 0.45f * FMath::Sin(Time * 50.0f * (1.0f + Sprite.Seed) + Sprite.Seed * UE_TWO_PI) : 1.0f;
		const float Data[RootSpriteDataCount] =
		{
			FMath::Lerp(RootFlipbookStart, RootFlipbookEnd, Age) * (RootFlipbookFrames - 1.0f),
			Layer.Strength * FMath::Pow(Left, Layer.FadePower) * FMath::Min(Age / 0.05f + 0.4f, 1.0f) * Twinkle,
			Layer.Heat * FMath::Pow(Left, Layer.Cooling) * (0.62f + 0.38f * Sprite.Seed)
		};
		SetCustomData(Index, MakeArrayView(Data), false);
	}

	if (!Transforms.IsEmpty())
	{
		BatchUpdateInstancesTransforms(0, Transforms, true, true, true);
	}
	if (!bAnyAlive)
	{
		SetComponentTickEnabled(false);
		SetVisibility(false);
	}
}
