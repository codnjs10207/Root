#include "Dungeon/RootTitleSecrets.h"

#include "Animation/AnimSequenceBase.h"
#include "Audio/RootAudioSubsystem.h"
#include "Building/RootCabin.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Effect/RootEmitterComponent.h"
#include "Engine/Engine.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootShootingStarComponent.h"

namespace
{
	// 한꺼번에 떠 있을 수 있는 등의 수. 모자라면 나온 만큼만 떠오름
	constexpr int32 RootTitleLanternCount = 120;
	constexpr int32 RootTitleLanternFirst = 10;
	constexpr int32 RootTitleLanternMore = 6;
	constexpr int32 RootTitleLanternMost = 40;
	constexpr float RootTitleLanternRest = 3.0f;
	constexpr float RootTitleLanternTime = 11.0f;

	// 한 번 부른 등이 모두 나올 때까지 걸리는 시간
	constexpr float RootTitleLanternSpread = 1.7f;

	// 등 메시에서 종이의 재질 칸. 타이틀은 노출이 밝아 원래 빛으로는 허옇게 떠서 색을 다시 정함
	constexpr int32 RootLanternPaperSlot = 4;
	struct FRootLanternPaper
	{
		FLinearColor Color;
		FLinearColor Glow;
	};
	const FRootLanternPaper RootYellowPaper = { FLinearColor(0.50f, 0.22f, 0.04f), FLinearColor(0.65f, 0.27f, 0.03f) };
	const FRootLanternPaper RootRedPaper = { FLinearColor(0.35f, 0.05f, 0.02f), FLinearColor(0.45f, 0.06f, 0.015f) };

	bool IsRedLantern(int32 Index)
	{
		return Index % 3 == 2;
	}

	// 펫이 나오는 구름의 자리(앞, 오른쪽, 위)와, 화면에서 이 각도(도) 안을 누르면 맞힌 것으로 봄
	const FVector RootPetLocation(3000.0, -517.6, -347.4);
	constexpr double RootPetTouchAngle = 2.0;
	constexpr double RootPetScale = 1.2;
	constexpr double RootPetRise = 48.0;
	// 구름이 먼저 피어난 뒤 펫이 나옴
	constexpr float RootPetPopDelay = 0.18f;
	constexpr float RootPetPopTime = 0.45f;
	constexpr float RootPetLeaveTime = 2.9f;
	constexpr float RootPetTime = 3.7f;

	// 구름 덩이의 자리(오른쪽, 위)와 지름(cm). 펫의 다리 앞에 놓임
	const FVector RootPetClouds[] = {
		FVector(-36.0, -6.0, 36.0), FVector(-22.0, 2.0, 42.0), FVector(-5.0, -3.0, 48.0), FVector(12.0, 2.0, 44.0),
		FVector(27.0, 4.0, 44.0), FVector(42.0, -6.0, 32.0), FVector(-17.0, -16.0, 45.0), FVector(16.0, -16.0, 46.0),
	};

	constexpr float RootCabinLightTime = 4.6f;
	constexpr float RootCabinSmokeTime = 3.4f;

	// 오두막에서 카메라 쪽 벽 앞과 굴뚝 끝
	constexpr double RootCabinLightHeight = 230.0;
	constexpr double RootCabinLightReach = 420.0;
	const FVector RootCabinChimney(-60.0, -152.0, 645.0);

	// 쏟아지는 별똥별. 거신보다 멀고 구름보다 가까운 곳을 모두 같은 쪽으로 지나감
	constexpr double RootStarDistance = 60000.0;
	constexpr double RootStarSlope = 9.5;
	struct FRootTitleStar
	{
		// 누른 뒤 나올 때까지의 시간
		float Delay;

		// 카메라에서 오른쪽과 위로 떨어진 거리
		double Side;
		double Height;
		double Travel;
		double Length;
		double Width;
		float Time;
		float Brightness;
	};
	const FRootTitleStar RootTitleStars[] = {
		{0.00f, 14278.8, 11073.3, 18650.0, 11073.0, 962.0, 1.20f, 1.00f},
		{0.28f, 19232.6, 9849.4, 9616.0, 5537.0, 495.0, 0.90f, 0.70f},
		{0.45f, 8450.7, 11306.5, 12530.0, 6994.0, 612.0, 1.00f, 0.80f},
		{0.72f, 17775.6, 11306.5, 21564.0, 13696.0, 1282.0, 1.35f, 1.20f},
		{0.88f, 4662.5, 11364.7, 11073.0, 5245.0, 466.0, 0.85f, 0.65f},
		{1.10f, 11656.1, 11189.9, 14570.0, 7868.0, 641.0, 1.05f, 0.80f},
		{1.28f, 19524.0, 8334.1, 8159.0, 4954.0, 437.0, 0.85f, 0.60f},
		{1.50f, 7285.1, 11248.2, 12822.0, 6702.0, 554.0, 0.95f, 0.75f},
		{1.70f, 16318.6, 11481.3, 20398.0, 11948.0, 1078.0, 1.25f, 1.10f},
		{1.92f, 19524.0, 10257.4, 9908.0, 5537.0, 466.0, 0.90f, 0.65f},
		{2.12f, 6410.9, 11015.1, 13113.0, 6411.0, 554.0, 0.95f, 0.75f},
		{2.45f, 13113.2, 11364.7, 17484.0, 9616.0, 816.0, 1.15f, 0.95f},
	};
	constexpr float RootStarShowerTime = 4.8f;

	// 이보다 밝은 별은 지나간 자리에 별가루를 남김
	constexpr float RootStarDustBrightness = 0.95f;
	constexpr int32 RootStarDustPerStar = 9;

	// 처음 눌렀을 때 셰이더를 준비하느라 멈칫하지 않도록, 타이틀이 뜰 때 보이지 않을 만큼 작게 미리 그려 둠
	constexpr int32 RootTitleWarmFrames = 60;
	constexpr double RootTitleWarmScale = 0.001;
	const FVector RootTitleWarmLocation(3000.0, 0.0, 0.0);

	double SmoothRise(float Elapsed, float Duration)
	{
		return FMath::SmoothStep(0.0, 1.0, static_cast<double>(Elapsed / Duration));
	}
}

ARootTitleSecrets::ARootTitleSecrets()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot")));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> YellowLantern(TEXT("/Game/Root/Art/Festival/SM_F_SkyLanternA.SM_F_SkyLanternA"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> RedLantern(TEXT("/Game/Root/Art/Festival/SM_F_SkyLanternB.SM_F_SkyLanternB"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> CloudMaterial(TEXT("/Game/Root/Art/Effect/M_Fx_Dust.M_Fx_Dust"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> DustMaterial(TEXT("/Game/Root/Art/Effect/M_Fx_StarDust.M_Fx_StarDust"));
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> PetMesh(TEXT("/Game/Root/Art/Pets/Pet/SKM_Pet.SKM_Pet"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> IdleAnimation(TEXT("/Game/Root/Art/Pets/Pet/A_Pet_Idle.A_Pet_Idle"));
	PetAnimation = IdleAnimation.Object;

	const auto AddPart = [this](const FName Name, UStaticMesh* Mesh)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(GetRootComponent());
		Part->SetStaticMesh(Mesh);
		Part->SetCollisionProfileName(TEXT("NoCollision"));
		Part->SetCanEverAffectNavigation(false);
		Part->SetCastShadow(false);
		Part->SetVisibility(false);
		return Part;
	};

	LanternPaths.SetNum(RootTitleLanternCount);
	for (int32 Index = 0; Index < RootTitleLanternCount; ++Index)
	{
		Lanterns.Add(AddPart(*FString::Printf(TEXT("Lantern%d"), Index), IsRedLantern(Index) ? RedLantern.Object : YellowLantern.Object));
	}
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(RootPetClouds); ++Index)
	{
		UStaticMeshComponent* Cloud = AddPart(*FString::Printf(TEXT("Cloud%d"), Index), SphereMesh.Object);
		Cloud->SetMaterial(0, CloudMaterial.Object);
		Clouds.Add(Cloud);
	}
	Stars = CreateDefaultSubobject<URootShootingStarComponent>(TEXT("Stars"));
	Stars->SetupAttachment(GetRootComponent());
	Stars->SetVisibility(false);
	StarDust = CreateDefaultSubobject<URootShootingStarComponent>(TEXT("StarDust"));
	StarDust->SetupAttachment(GetRootComponent());
	StarDust->SetMaterial(0, DustMaterial.Object);
	StarDust->SetVisibility(false);

	Pet = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Pet"));
	Pet->SetupAttachment(GetRootComponent());
	Pet->SetSkeletalMeshAsset(PetMesh.Object);
	Pet->SetCollisionProfileName(TEXT("NoCollision"));
	Pet->SetCastShadow(false);
	Pet->SetVisibility(false);

	PetLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("PetLight"));
	PetLight->SetupAttachment(GetRootComponent());
	PetLight->SetRelativeLocation(RootPetLocation + FVector(-170.0, 40.0, 50.0));
	PetLight->SetLightColor(FLinearColor(0.80f, 0.90f, 1.0f));
	PetLight->SetIntensity(14000.0f);
	PetLight->SetAttenuationRadius(400.0f);
	PetLight->SetCastShadows(false);
	PetLight->SetVisibility(false);

	// 오두막에 붙는 것은 카메라를 따라 움직이지 않음
	CabinLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("CabinLight"));
	CabinLight->SetupAttachment(GetRootComponent());
	CabinLight->SetUsingAbsoluteLocation(true);
	CabinLight->SetLightColor(FLinearColor(1.0f, 0.42f, 0.10f));
	CabinLight->SetIntensity(0.0f);
	CabinLight->SetAttenuationRadius(900.0f);
	CabinLight->SetCastShadows(false);
	CabinLight->SetVisibility(false);

	CabinSmoke = CreateDefaultSubobject<URootEmitterComponent>(TEXT("CabinSmoke"));
	CabinSmoke->SetupAttachment(GetRootComponent());
	CabinSmoke->SetUsingAbsoluteLocation(true);
	CabinSmoke->SetUsingAbsoluteRotation(true);
	CabinSmoke->SetRelativeRotation(FRotator(90.0, 0.0, 0.0));
	CabinSmoke->SetStaticMesh(SphereMesh.Object);
	FRootEmitterSettings& Smoke = CabinSmoke->Settings;
	Smoke.Count = 7;
	Smoke.MinSpeed = 120.0f;
	Smoke.MaxSpeed = 140.0f;
	Smoke.PitchSpread = 14.0f;
	Smoke.YawSpread = 14.0f;
	Smoke.Gravity = -6.0f;
	Smoke.Life = 2.6f;
	Smoke.StartScale = FVector(0.9);
	Smoke.EndScale = FVector(2.4);
	Smoke.Material = CloudMaterial.Object;
	Smoke.Color = FLinearColor(0.85f, 0.87f, 0.90f);
	Smoke.Opacity = 1.0f;
}

void ARootTitleSecrets::BeginPlay()
{
	Super::BeginPlay();

	UMaterialInstanceDynamic* Papers[2] = {};
	for (int32 Index = 0; Index < Lanterns.Num(); ++Index)
	{
		const bool bRed = IsRedLantern(Index);
		UMaterialInstanceDynamic*& Paper = Papers[bRed];
		if (!Paper)
		{
			Paper = UMaterialInstanceDynamic::Create(Lanterns[Index]->GetMaterial(RootLanternPaperSlot), this);
			Paper->SetVectorParameterValue(TEXT("Color"), bRed ? RootRedPaper.Color : RootYellowPaper.Color);
			Paper->SetVectorParameterValue(TEXT("Glow"), bRed ? RootRedPaper.Glow : RootYellowPaper.Glow);
		}
		Lanterns[Index]->SetMaterial(RootLanternPaperSlot, Paper);
	}
	for (UStaticMeshComponent* Cloud : Clouds)
	{
		if (UMaterialInstanceDynamic* Material = Cloud->CreateDynamicMaterialInstance(0))
		{
			Material->SetVectorParameterValue(TEXT("Color"), CloudColor);
			Material->SetScalarParameterValue(TEXT("Opacity"), CloudOpacity);
		}
	}
	Stars->SpawnStars(UE_ARRAY_COUNT(RootTitleStars), StarColor, StarGlow);
	PrepareStarDust();
	StarDust->SpawnStars(Dusts.Num(), StarColor, StarGlow);

	WarmFrames = RootTitleWarmFrames;
	for (USceneComponent* Part : GetWarmParts())
	{
		Part->SetRelativeLocation(RootTitleWarmLocation);
		Part->SetRelativeScale3D(FVector(RootTitleWarmScale));
		Part->SetVisibility(true);
	}
	PetLight->SetVisibility(true);
}

TArray<USceneComponent*> ARootTitleSecrets::GetWarmParts() const
{
	// 등은 노란 것과 빨간 것 하나씩
	return {Lanterns[0], Lanterns[2], Clouds[0], Stars, StarDust, Pet};
}

void ARootTitleSecrets::FinishWarmUp()
{
	for (USceneComponent* Part : GetWarmParts())
	{
		Part->SetVisibility(false);
	}
	PetLight->SetVisibility(false);
}

void ARootTitleSecrets::ReleaseLanterns(const FVector& ShipLocation)
{
	LanternCombo = LanternRest < RootTitleLanternRest ? LanternCombo + 1 : 0;
	LanternRest = 0.0f;

	const int32 Count = FMath::Min(RootTitleLanternFirst + RootTitleLanternMore * LanternCombo, RootTitleLanternMost);
	const FVector Start = GetActorTransform().InverseTransformPosition(ShipLocation);
	int32 Released = 0;
	for (FLantern& Path : LanternPaths)
	{
		if (Released >= Count)
		{
			break;
		}
		if (Path.bFlying)
		{
			continue;
		}

		Path.bFlying = true;
		Path.Age = -RootTitleLanternSpread * Released / Count - FMath::FRandRange(0.0f, 0.1f);
		Path.Start = Start;
		Path.Side = FMath::FRandRange(-290.0, 290.0);
		Path.Drift = FMath::FRandRange(-130.0, 90.0);
		Path.Rise = FMath::FRandRange(185.0, 340.0);
		Path.Scale = FMath::FRandRange(1.4, 2.3);
		Path.Phase = FMath::FRandRange(0.0f, UE_TWO_PI);
		++Released;
	}
	URootAudioSubsystem::Play(this, ERootSound::Notice, 0.5f);
}

void ARootTitleSecrets::UpdateLanterns(float DeltaSeconds)
{
	LanternRest += DeltaSeconds;
	for (int32 Index = 0; Index < LanternPaths.Num(); ++Index)
	{
		FLantern& Path = LanternPaths[Index];
		if (!Path.bFlying)
		{
			continue;
		}

		Path.Age += DeltaSeconds;
		Path.bFlying = Path.Age < RootTitleLanternTime;
		UStaticMeshComponent* Lantern = Lanterns[Index];
		Lantern->SetVisibility(Path.bFlying && Path.Age > 0.0f);
		if (!Path.bFlying || Path.Age <= 0.0f)
		{
			continue;
		}

		// 비행선의 앞뒤로 번갈아 나와, 옆으로 벌어지며 점점 빨리 떠오름
		const float Age = Path.Age;
		const double Depth = Index % 2 == 0 ? -350.0 : 350.0;
		const double Side = Path.Side * (1.0 - FMath::Exp(-2.2f * Age)) + Path.Drift * Age + 45.0 * FMath::Sin(Age * 1.1f + Path.Phase);
		const double Height = Path.Rise * Age + 15.0 * Age * Age;
		const double Fade = SmoothRise(Age, 0.7f) * SmoothRise(RootTitleLanternTime - Age, 2.0f);
		Lantern->SetRelativeLocation(Path.Start + FVector(Depth, Side, Height));
		Lantern->SetRelativeRotation(FRotator(0.0, Age * 14.0f, 5.0 * FMath::Sin(Age + Path.Phase)));
		Lantern->SetRelativeScale3D(FVector(Path.Scale * FMath::Max(Fade, 0.001)));
	}
}

void ARootTitleSecrets::TouchCloud(const FVector& Direction)
{
	const FVector CloudDirection = GetActorTransform().TransformVectorNoScale(RootPetLocation.GetSafeNormal());
	if (PetElapsed >= 0.0f || FVector::DotProduct(CloudDirection, Direction) < FMath::Cos(FMath::DegreesToRadians(RootPetTouchAngle)))
	{
		return;
	}

	PetElapsed = 0.0f;
	Pet->PlayAnimation(PetAnimation, true);
	URootAudioSubsystem::Play(this, ERootSound::Pet, 0.7f);
}

void ARootTitleSecrets::UpdatePet()
{
	const bool bVisible = PetElapsed < RootPetTime;
	Pet->SetVisibility(bVisible);
	PetLight->SetVisibility(bVisible);

	// 튀어나왔다가 살짝 출렁이고, 갸웃한 뒤 다시 숨음
	const double Hide = SmoothRise(PetElapsed - RootPetLeaveTime, 0.5f);
	const float PopElapsed = FMath::Max(PetElapsed - RootPetPopDelay, 0.0f);
	const double Wobble = 0.1 * FMath::Sin(PopElapsed * 10.0f) * FMath::Exp(-PopElapsed * 3.2f);
	const double Up = FMath::Max(SmoothRise(PopElapsed, RootPetPopTime) * (1.0 - Hide) + Wobble * (1.0 - Hide), 0.01);
	const double Tilt = 9.0 * FMath::Sin((PetElapsed - 0.9f) * 7.0f)
		* SmoothRise(PetElapsed - 0.8f, 0.2f) * (1.0 - SmoothRise(PetElapsed - 2.3f, 0.3f));

	// 카메라를 보면서 고개만 살짝 옆으로 돌림
	const double FacingYaw = (-RootPetLocation).Rotation().Yaw + 18.0;
	Pet->SetRelativeLocation(RootPetLocation + FVector(40.0, 0.0, RootPetRise * (Up - 1.0) - 6.0));
	Pet->SetRelativeRotation(FRotator(0.0, FacingYaw, Tilt));
	Pet->SetRelativeScale3D(FVector(RootPetScale * FMath::Min(Up * 2.0, 1.0)));

	const double Puff = SmoothRise(PetElapsed, 0.15f) * (1.0 - SmoothRise(PetElapsed - 3.3f, 0.4f));
	for (int32 Index = 0; Index < Clouds.Num(); ++Index)
	{
		const FVector& Shape = RootPetClouds[Index];
		const double Sway = 2.0 * FMath::Sin(PetElapsed * 1.5f + Index);
		Clouds[Index]->SetVisibility(bVisible);
		Clouds[Index]->SetRelativeLocation(RootPetLocation + FVector(-50.0, Shape.X + Sway, Shape.Y));
		Clouds[Index]->SetRelativeScale3D(FVector(FMath::Max(Shape.Z / 100.0 * Puff, 0.001)));
	}
	if (!bVisible)
	{
		Pet->Stop();
		PetElapsed = -1.0f;
	}
}

void ARootTitleSecrets::LightCabin()
{
	const TActorIterator<ARootCabin> Cabin(GetWorld());
	if (!Cabin || CabinElapsed >= 0.0f)
	{
		return;
	}

	CabinElapsed = 0.0f;
	const FVector Center = Cabin->GetActorLocation() + FVector(0.0, 0.0, RootCabinLightHeight);
	CabinLight->SetWorldLocation(Center + (GetActorLocation() - Center).GetSafeNormal2D() * RootCabinLightReach);
	CabinLight->SetVisibility(true);
	CabinSmoke->SetWorldLocation(Cabin->GetActorTransform().TransformPosition(RootCabinChimney));
	CabinSmoke->SetEmitting(true);
	URootAudioSubsystem::Play(this, ERootSound::Door, 0.4f);
}

void ARootTitleSecrets::UpdateCabin()
{
	// 켜질 때 두어 번 깜빡이고 천천히 꺼짐
	const float Flicker = 1.0f - 0.35f * FMath::Exp(-CabinElapsed * 5.0f) * FMath::Abs(FMath::Sin(CabinElapsed * 30.0f));
	const float Brightness = SmoothRise(CabinElapsed, 0.25f) * (1.0 - SmoothRise(CabinElapsed - (RootCabinLightTime - 1.0f), 1.0f));
	CabinLight->SetIntensity(CabinLightIntensity * Brightness * Flicker);
	if (CabinElapsed >= RootCabinSmokeTime)
	{
		CabinSmoke->SetEmitting(false);
	}
	if (CabinElapsed >= RootCabinLightTime)
	{
		CabinLight->SetVisibility(false);
		CabinElapsed = -1.0f;
	}
}

void ARootTitleSecrets::PrepareStarDust()
{
	for (int32 StarIndex = 0; StarIndex < UE_ARRAY_COUNT(RootTitleStars); ++StarIndex)
	{
		if (RootTitleStars[StarIndex].Brightness < RootStarDustBrightness)
		{
			continue;
		}
		for (int32 Count = 0; Count < RootStarDustPerStar; ++Count)
		{
			FStarDust& Dust = Dusts.AddDefaulted_GetRef();
			Dust.StarIndex = StarIndex;
			Dust.Progress = FMath::FRandRange(0.15f, 0.8f);
			Dust.Offset = FMath::FRandRange(-90.0, 90.0);
			Dust.Size = FMath::FRandRange(150.0, 350.0);
			Dust.Life = FMath::FRandRange(0.7f, 1.3f);
			Dust.Phase = FMath::FRandRange(0.0f, UE_TWO_PI);
		}
	}
}

void ARootTitleSecrets::DropStars()
{
	if (StarElapsed < 0.0f)
	{
		StarElapsed = 0.0f;
	}
}

void ARootTitleSecrets::UpdateStars()
{
	const bool bVisible = StarElapsed < RootStarShowerTime;
	for (URootShootingStarComponent* Part : {Stars.Get(), StarDust.Get()})
	{
		// 미리 그려 두느라 줄여 둔 크기를 되돌림
		Part->SetRelativeTransform(FTransform::Identity);
		Part->SetVisibility(bVisible);
	}

	// 액터가 카메라를 따라다니므로 보는 사람은 늘 원점에 있음
	const FVector Direction = FRotator(-RootStarSlope, -90.0, 0.0).Vector();
	FRootShootingStar Paths[UE_ARRAY_COUNT(RootTitleStars)];
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(RootTitleStars); ++Index)
	{
		const FRootTitleStar& Info = RootTitleStars[Index];
		FRootShootingStar& Path = Paths[Index];
		Path.Start = FVector(RootStarDistance, Info.Side, Info.Height);
		Path.Direction = Direction;
		Path.Travel = Info.Travel;
		Path.Length = Info.Length;
		Path.Width = Info.Width;
		Path.Brightness = Info.Brightness;
		Stars->PlaceStar(Index, Path, (StarElapsed - Info.Delay) / Info.Time, FVector::ZeroVector);
	}
	Stars->Commit();

	// 별이 지나간 자리에서 반짝이며 천천히 떨어짐
	for (int32 Index = 0; Index < Dusts.Num(); ++Index)
	{
		const FStarDust& Dust = Dusts[Index];
		const FRootTitleStar& Info = RootTitleStars[Dust.StarIndex];
		const float Age = StarElapsed - Info.Delay - Dust.Progress * Info.Time;
		if (Age <= 0.0f || Age >= Dust.Life)
		{
			StarDust->Hide(Index);
			continue;
		}
		const FVector Fall(0.0, -170.0 * Age, Dust.Offset - 290.0 * Age - 145.0 * Age * Age);
		const float Twinkle = 0.65f + 0.35f * FMath::Sin(Age * 16.0f + Dust.Phase);
		StarDust->PlaceDust(Index, Paths[Dust.StarIndex].GetHead(Dust.Progress) + Fall, Dust.Size,
			0.8f * Twinkle * SmoothRise(Age, 0.08f) * (1.0f - Age / Dust.Life), FVector::ZeroVector);
	}
	StarDust->Commit();

	if (!bVisible)
	{
		StarElapsed = -1.0f;
	}
}

void ARootTitleSecrets::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (WarmFrames > 0)
	{
		// 작게 그리면 가장 단순한 LOD만 쓰이므로 프레임마다 1~4로 바꿔 모두 그림. 0이면 원래대로 저절로 고름
		Pet->SetForcedLOD(--WarmFrames > 0 ? WarmFrames % 4 + 1 : 0);
		if (WarmFrames == 0)
		{
			FinishWarmUp();
		}
	}

	UpdateLanterns(DeltaSeconds);

	const auto Advance = [this, DeltaSeconds](float& Elapsed, void (ARootTitleSecrets::*Update)())
	{
		if (Elapsed >= 0.0f)
		{
			Elapsed += DeltaSeconds;
			(this->*Update)();
		}
	};
	Advance(PetElapsed, &ARootTitleSecrets::UpdatePet);
	Advance(CabinElapsed, &ARootTitleSecrets::UpdateCabin);
	Advance(StarElapsed, &ARootTitleSecrets::UpdateStars);

	// 메모리 정리(약 25ms)가 움직이는 도중에 끼어들지 않게 끝난 뒤로 미룸
	const bool bLanternFlying = LanternPaths.ContainsByPredicate([](const FLantern& Path) { return Path.bFlying; });
	if (bLanternFlying || PetElapsed >= 0.0f || CabinSmoke->IsComponentTickEnabled() || CabinElapsed >= 0.0f || StarElapsed >= 0.0f)
	{
		GEngine->DelayGarbageCollection();
	}
}
