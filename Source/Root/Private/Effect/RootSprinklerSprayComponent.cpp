#include "Effect/RootSprinklerSprayComponent.h"

#include "Camera/PlayerCameraManager.h"
#include "Core/RootGameState.h"
#include "Effect/RootSpriteComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FTransform RootHiddenDrop(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);

	// SM_OilDrop과 엔진 평면의 한 변(cm)
	constexpr double RootDropMeshSize = 100.0;

	constexpr int32 RootMaxDrops = 1400;
	constexpr int32 RootMaxRipples = 90;
	constexpr double RootSprinklerGravity = 980.0;

	// SM_SprinklerRotor의 분사구 자리: 높이 142cm의 축에서 양옆으로 두 개씩, 위아래 30도로 뻗음
	constexpr int32 RootNozzleCount = 4;
	constexpr double RootNozzleHeight = 142.0;
	constexpr double RootNozzleLength = 12.0;
	constexpr float RootNozzlePitch = 30.0f;
	constexpr double RootOilTankHeight = 175.0;

	// 돌기 시작한 뒤의 시각(초). 압력이 차면 뿜기 시작함
	constexpr float RootSpinUpTime = 0.55f;
	constexpr float RootSpinDownTime = 0.85f;
	constexpr float RootSprayStartTime = 0.27f;
	constexpr float RootPressureRiseTime = 0.28f;
	constexpr float RootPressureFallTime = 0.30f;
	constexpr float RootMaxSpinSpeed = 1.25f * UE_TWO_PI;

	// 첫 방울이 땅에 닿는 시간과, 한 칸 멀어질 때마다 늦어지는 시간
	constexpr float RootFirstLandingTime = 0.42f;
	constexpr float RootLandingDelayPerTile = 0.20f;
	constexpr float RootSprayTileSize = 100.0f;

	// 분사구 하나에서 나오는 줄기들. 각도와 빠르기가 조금씩 달라 얇은 막처럼 퍼짐
	struct FRootStream
	{
		float PitchOffset;
		float SpeedScale;
		float Rate;
	};
	constexpr FRootStream RootStreams[] = { {0.0f, 1.0f, 190.0f}, {7.0f, 0.93f, 120.0f}, {-7.0f, 0.90f, 120.0f}, {2.0f, 0.70f, 70.0f} };
	constexpr int32 RootStreamCount = UE_ARRAY_COUNT(RootStreams);

	// 이보다 어린 방울은 줄기로 이어져 보이게 길게 늘임
	constexpr float RootStreamAge = 0.16f;
	constexpr float RootStreamStretchTime = 1.0f / 75.0f;

	// 둥근 알갱이가 아니라 가늘고 긴 물줄기로 보이게 함
	constexpr double RootDropWidthScale = 0.5;
	constexpr float RootDropStretchScale = 2.4f;

	constexpr float RootSprinklerSplashChance = 0.22f;
	constexpr float RootRippleChance = 0.24f;
	constexpr float RootRippleLife = 0.30f;
	constexpr double RootRippleHeight = 1.5;

	// 재질 M_Fx의 PerInstanceCustomData. 장 번호, 진하기, 달궈진 정도
	constexpr int32 RootRippleDataCount = 3;

	// 다 뿜은 뒤 분사구 끝에 맺혔다 떨어지는 방울
	constexpr float RootDripTimes[] = {0.16f, 0.27f, 0.42f, 0.50f, 0.71f};

	constexpr double RootFullDetailDistance = 2000.0;
	constexpr float RootFarDensity = 0.35f;

	const FLinearColor RootHazeColor(1.0f, 0.70f, 0.40f);

	// 밤에는 노출이 높아 같은 빛도 하얗게 뜨므로 안개를 옅게 함
	constexpr float RootNightHazeScale = 0.25f;

	float SmoothRatio(float Value)
	{
		const float Ratio = FMath::Clamp(Value, 0.0f, 1.0f);
		return Ratio * Ratio * (3.0f - 2.0f * Ratio);
	}
}

URootSprinklerSprayComponent::URootSprinklerSprayComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> DropFinder(TEXT("/Game/Root/Art/Effect/SM_OilDrop.SM_OilDrop"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneFinder(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> OilFinder(TEXT("/Game/Root/Art/Effect/M_SprayDrop.M_SprayDrop"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> RippleFinder(TEXT("/Game/Root/Art/Effect/MI_Fx_Shock.MI_Fx_Shock"));
	SetStaticMesh(DropFinder.Object);
	PlaneMesh = PlaneFinder.Object;
	OilMaterial = OilFinder.Object;
	RippleMaterial = RippleFinder.Object;

	SetCollisionProfileName(TEXT("NoCollision"));
	SetCastShadow(false);
	SetCanEverAffectNavigation(false);
}

void URootSprinklerSprayComponent::BeginPlay()
{
	Super::BeginPlay();

	SetMaterial(0, OilMaterial);
	DropTransforms.Init(RootHiddenDrop, RootMaxDrops);
	AddInstances(DropTransforms, false);

	RippleMesh = NewObject<UInstancedStaticMeshComponent>(GetOwner());
	RippleMesh->SetStaticMesh(PlaneMesh);
	RippleMesh->NumCustomDataFloats = RootRippleDataCount;
	RippleMesh->SetCollisionProfileName(TEXT("NoCollision"));
	RippleMesh->SetCastShadow(false);
	RippleMesh->SetCanEverAffectNavigation(false);
	RippleMesh->SetupAttachment(this);
	RippleMesh->RegisterComponent();
	if (UMaterialInstanceDynamic* Material = RippleMesh->CreateDynamicMaterialInstance(0, RippleMaterial))
	{
		Material->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.0f, 0.60f, 0.22f));
	}
	RippleTransforms.Init(RootHiddenDrop, RootMaxRipples);
	RippleMesh->AddInstances(RippleTransforms, false);
}

float URootSprinklerSprayComponent::GetArrivalTime(float Distance)
{
	return RootSprayStartTime + RootFirstLandingTime + RootLandingDelayPerTile * Distance / RootSprayTileSize;
}

void URootSprinklerSprayComponent::Start(float SprayDuration)
{
	// 아직 떨어지는 중인 방울의 시각도 새 시계에 맞춤
	for (FDrop& Drop : Drops)
	{
		Drop.BirthTime -= ElapsedTime;
	}
	for (FRipple& Ripple : Ripples)
	{
		Ripple.BirthTime -= ElapsedTime;
	}

	ElapsedTime = 0.0f;
	StopTime = RootSprayStartTime + SprayDuration;
	DripCount = 0;
	PendingDrops.Init(0.0f, RootNozzleCount * RootStreamCount);
	bRunning = true;

	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const bool bNear = Player && Player->PlayerCameraManager
		&& FVector::DistSquared(Player->PlayerCameraManager->GetCameraLocation(), GetComponentLocation()) < FMath::Square(RootFullDetailDistance);
	Density = bNear ? 1.0f : RootFarDensity;
	if (bNear)
	{
		PlayHaze(SprayDuration);
	}
	SetComponentTickEnabled(true);
}

void URootSprinklerSprayComponent::PlayHaze(float SprayDuration)
{
	FRootSpriteLayer Mist;
	Mist.Sprite = ERootSprite::Glow;
	Mist.Count = 46;
	Mist.EmitTime = SprayDuration;
	Mist.Delay = RootSprayStartTime;
	Mist.Origin = FVector(0.0, 0.0, RootNozzleHeight);
	Mist.Cone = 100.0f;
	Mist.Scatter = 25.0f;
	Mist.Speed = FVector2f(60.0f, 130.0f);
	Mist.Life = FVector2f(0.7f, 1.1f);
	Mist.Size = FVector2f(75.0f, 115.0f);
	Mist.Grow = FVector2f(0.25f, 1.0f);
	Mist.Drag = 2.2f;
	Mist.Color = RootHazeColor;
	Mist.Strength = 0.07f;
	Mist.FadePower = 1.3f;

	FRootSpriteLayer GroundMist = Mist;
	GroundMist.Count = 40;
	GroundMist.Delay = RootSprayStartTime + RootFirstLandingTime;
	GroundMist.Origin = FVector(0.0, 0.0, 12.0);
	GroundMist.Cone = 0.0f;
	GroundMist.bOutward = true;
	GroundMist.Speed = FVector2f(80.0f, 420.0f);
	GroundMist.Life = FVector2f(0.8f, 1.3f);
	GroundMist.Size = FVector2f(60.0f, 95.0f);
	GroundMist.Strength = 0.05f;

	FRootSpriteLayer Tank;
	Tank.Sprite = ERootSprite::Glow;
	Tank.Life = FVector2f(RootSprayStartTime + SprayDuration + RootSpinDownTime);
	Tank.Origin = FVector(0.0, 0.0, RootOilTankHeight);
	Tank.Size = FVector2f(48.0f);
	Tank.Color = FLinearColor(1.0f, 0.46f, 0.08f);
	Tank.Strength = 0.5f;
	Tank.FadePower = 0.6f;

	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const float HazeScale = RootGameState && RootGameState->IsNight() ? RootNightHazeScale : 1.0f;
	FRootSpriteLayer Layers[] = { Mist, GroundMist, Tank };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Layers); ++Index)
	{
		if (!Hazes.IsValidIndex(Index))
		{
			URootSpriteComponent* Haze = NewObject<URootSpriteComponent>(GetOwner());
			Haze->SetupAttachment(this);
			Haze->RegisterComponent();
			Hazes.Add(Haze);
		}
		Layers[Index].Strength *= HazeScale;
		Hazes[Index]->SetVisibility(true);
		Hazes[Index]->Burst(Layers[Index], static_cast<float>(GetComponentLocation().Z));
	}
}

float URootSprinklerSprayComponent::GetPressure(float Time) const
{
	const float Rise = FMath::Clamp((Time - RootSprayStartTime) / RootPressureRiseTime, 0.0f, 1.0f);
	const float Fall = FMath::Clamp((StopTime - Time) / RootPressureFallTime, 0.0f, 1.0f);
	return FMath::Pow(Rise, 0.6f) * FMath::Sqrt(Fall);
}

float URootSprinklerSprayComponent::GetSpinSpeed(float Time) const
{
	const float Slowdown = 1.0f - FMath::Clamp((Time - StopTime) / RootSpinDownTime, 0.0f, 1.0f);
	return RootMaxSpinSpeed * SmoothRatio(Time / RootSpinUpTime) * FMath::Pow(Slowdown, 1.5f);
}

FTransform URootSprinklerSprayComponent::GetNozzle(int32 NozzleIndex, float PitchOffset, float Spin) const
{
	const float Yaw = FMath::RadiansToDegrees(Spin) + (NozzleIndex < 2 ? 90.0f : -90.0f);
	const FVector Tip = FRotator(NozzleIndex % 2 == 0 ? -RootNozzlePitch : RootNozzlePitch, Yaw, 0.0f).Vector() * RootNozzleLength;
	const FRotator Direction((NozzleIndex % 2 == 0 ? -RootNozzlePitch : RootNozzlePitch) + PitchOffset, Yaw, 0.0f);
	return FTransform(Direction, Tip + FVector(0.0, 0.0, RootNozzleHeight)) * GetComponentTransform();
}

void URootSprinklerSprayComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	ElapsedTime += DeltaTime;
	if (bRunning)
	{
		SpinAngle = FMath::Fmod(SpinAngle + GetSpinSpeed(ElapsedTime) * DeltaTime, UE_TWO_PI);
		if (Rotor)
		{
			Rotor->SetRelativeRotation(FRotator(0.0f, FMath::RadiansToDegrees(SpinAngle), 0.0f));
		}
		EmitStreams(DeltaTime);
		EmitDrips();
		bRunning = ElapsedTime < StopTime + RootSpinDownTime;
	}

	UpdateDrops();
	UpdateRipples();
	if (!bRunning && Drops.IsEmpty() && Ripples.IsEmpty())
	{
		SetComponentTickEnabled(false);
	}
}

void URootSprinklerSprayComponent::EmitStreams(float DeltaTime)
{
	if (GetPressure(ElapsedTime) <= 0.0f)
	{
		return;
	}

	const float SpinSpeed = GetSpinSpeed(ElapsedTime);
	for (int32 Index = 0; Index < PendingDrops.Num(); ++Index)
	{
		const int32 NozzleIndex = Index % RootNozzleCount;
		const FRootStream& Stream = RootStreams[Index / RootNozzleCount];
		PendingDrops[Index] += DeltaTime * Stream.Rate * Density;
		while (PendingDrops[Index] >= 1.0f)
		{
			PendingDrops[Index] -= 1.0f;

			// 한 프레임에 여럿이 나와도 뭉치지 않게 그 사이의 시각과 각도에서 나온 것으로 함
			const float Ago = FMath::Min(PendingDrops[Index] / (Stream.Rate * Density), DeltaTime);
			const float BirthTime = ElapsedTime - Ago;
			const float Pressure = GetPressure(BirthTime);
			if (Pressure <= 0.0f)
			{
				continue;
			}

			// 물살이 느리게 세졌다 약해져 가까운 칸과 먼 칸에 고루 닿음. 위로 뻗은 분사구가 멀리 보냄
			const bool bUpper = NozzleIndex % 2 != 0;
			const float Swell = 0.5f + 0.5f * FMath::Sin(BirthTime * UE_TWO_PI * 0.83f + NozzleIndex * 1.9f);
			const float Speed = (bUpper ? 285.0f + 75.0f * Swell : 160.0f + 220.0f * Swell) * Stream.SpeedScale * Pressure * FMath::FRandRange(0.96f, 1.04f);

			const FTransform Nozzle = GetNozzle(NozzleIndex, Stream.PitchOffset, SpinAngle - SpinSpeed * Ago);
			const FVector Arm = Nozzle.GetLocation() - GetComponentLocation();
			const FVector Swing = FVector(-Arm.Y, Arm.X, 0.0) * SpinSpeed;
			AddDrop(Nozzle.GetLocation(), Nozzle.GetUnitAxis(EAxis::X) * Speed + Swing + FMath::VRand() * 6.0, BirthTime,
				FMath::FRandRange(0.45f, 1.1f) * (0.55f + 0.45f * Pressure), false);
		}
	}
}

void URootSprinklerSprayComponent::EmitDrips()
{
	while (DripCount < UE_ARRAY_COUNT(RootDripTimes) && ElapsedTime >= StopTime + RootDripTimes[DripCount])
	{
		// 아래를 보는 분사구 둘에서 번갈아 떨어짐
		const FTransform Nozzle = GetNozzle(DripCount % 2 * 2, 0.0f, SpinAngle);
		AddDrop(Nozzle.GetLocation() - FVector(0.0, 0.0, 2.0), FVector::ZeroVector, ElapsedTime, 1.4f, false);
		++DripCount;
	}
}

void URootSprinklerSprayComponent::AddDrop(const FVector& Start, const FVector& Velocity, float BirthTime, float Width, bool bSplash)
{
	if (Drops.Num() >= RootMaxDrops)
	{
		return;
	}

	const double Height = FMath::Max(Start.Z - GetComponentLocation().Z, 0.0);
	FDrop& Drop = Drops.AddDefaulted_GetRef();
	Drop.Start = Start;
	Drop.Velocity = Velocity;
	Drop.BirthTime = BirthTime;
	Drop.FallTime = static_cast<float>((Velocity.Z + FMath::Sqrt(FMath::Square(Velocity.Z) + 2.0 * RootSprinklerGravity * Height)) / RootSprinklerGravity);
	Drop.Width = Width;
	Drop.bSplash = bSplash;
}

void URootSprinklerSprayComponent::Land(const FDrop& Drop)
{
	const FVector Location(FVector2D(Drop.Start + Drop.Velocity * Drop.FallTime), GetComponentLocation().Z);
	const float LandTime = Drop.BirthTime + Drop.FallTime;
	if (FMath::FRand() < RootRippleChance && Ripples.Num() < RootMaxRipples)
	{
		FRipple& Ripple = Ripples.AddDefaulted_GetRef();
		Ripple.Location = Location + FVector(0.0, 0.0, RootRippleHeight);
		Ripple.BirthTime = LandTime;
	}
	if (FMath::FRand() < RootSprinklerSplashChance)
	{
		for (int32 Count = 0; Count < 2; ++Count)
		{
			const FVector Out = FRotator(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f).Vector() * FMath::FRandRange(15.0f, 55.0f);
			AddDrop(Location, Out + FVector(0.0, 0.0, FMath::FRandRange(60.0f, 150.0f)), LandTime, FMath::FRandRange(0.36f, 0.72f), true);
		}
	}
}

void URootSprinklerSprayComponent::UpdateDrops()
{
	// Land가 잔방울을 더하므로, 떨어진 것을 먼저 빼 둠
	TArray<FDrop> Landed;
	for (int32 Index = Drops.Num() - 1; Index >= 0; --Index)
	{
		if (ElapsedTime - Drops[Index].BirthTime >= Drops[Index].FallTime)
		{
			if (!Drops[Index].bSplash)
			{
				Landed.Add(Drops[Index]);
			}
			Drops.RemoveAtSwap(Index, EAllowShrinking::No);
		}
	}
	for (const FDrop& Drop : Landed)
	{
		Land(Drop);
	}

	for (int32 Index = 0; Index < DropTransforms.Num(); ++Index)
	{
		if (!Drops.IsValidIndex(Index))
		{
			DropTransforms[Index] = RootHiddenDrop;
			continue;
		}

		const FDrop& Drop = Drops[Index];
		const float Age = FMath::Max(ElapsedTime - Drop.BirthTime, 0.0f);
		const FVector Velocity = Drop.Velocity - FVector(0.0, 0.0, RootSprinklerGravity * Age);
		const FVector Location = Drop.Start + Drop.Velocity * Age - FVector(0.0, 0.0, 0.5 * RootSprinklerGravity * Age * Age);

		// 분사구 가까이는 줄기로 이어지고, 멀어지며 짧은 방울로 갈라짐
		const float Break = FMath::Clamp((Age - 0.10f) / 0.22f, 0.0f, 1.0f);
		const float StretchTime = !Drop.bSplash && Age < RootStreamAge ? RootStreamStretchTime : 0.0085f - 0.0035f * Break;
		const double Width = RootDropWidthScale * Drop.Width * (0.85 + 0.5 * Break);
		const double Length = Width + Velocity.Size() * FMath::Min(RootDropStretchScale * StretchTime, Drop.bSplash ? RootDropStretchScale * StretchTime : Age);
		const FVector Along = Velocity.GetSafeNormal(UE_SMALL_NUMBER, FVector::DownVector);
		DropTransforms[Index] = FTransform(FRotationMatrix::MakeFromX(Along).ToQuat(), Location - Along * (0.5 * (Length - Width)),
			FVector(Length, Width, Width) / RootDropMeshSize);
	}
	BatchUpdateInstancesTransforms(0, DropTransforms, true, true, true);
}

void URootSprinklerSprayComponent::UpdateRipples()
{
	Ripples.RemoveAllSwap([this](const FRipple& Ripple) { return ElapsedTime - Ripple.BirthTime >= RootRippleLife; }, EAllowShrinking::No);
	for (int32 Index = 0; Index < RippleTransforms.Num(); ++Index)
	{
		if (!Ripples.IsValidIndex(Index))
		{
			RippleTransforms[Index] = RootHiddenDrop;
			continue;
		}

		const float Progress = FMath::Clamp((ElapsedTime - Ripples[Index].BirthTime) / RootRippleLife, 0.0f, 1.0f);
		const double Width = 3.0 + 14.0 * FMath::Pow(Progress, 0.6f);
		RippleTransforms[Index] = FTransform(FQuat::Identity, Ripples[Index].Location, FVector(Width / RootDropMeshSize));
		const float Data[RootRippleDataCount] = {0.0f, 0.8f * FMath::Pow(1.0f - Progress, 1.3f), 0.0f};
		RippleMesh->SetCustomData(Index, MakeArrayView(Data), false);
	}
	RippleMesh->BatchUpdateInstancesTransforms(0, RippleTransforms, true, true, true);
}
