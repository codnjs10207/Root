#include "Map/RootMapArea.h"

#include "Async/ParallelFor.h"
#include "Components/BoxComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Inventory/RootItemPickup.h"
#include "TextureResource.h"
#include "Weather/RootWeatherEffect.h"

#define LOCTEXT_NAMESPACE "RootMapArea"

namespace
{
	// 그림의 긴 쪽 픽셀 수
	constexpr int32 RootPictureSize = 2048;
	constexpr int32 RootSmallPictureScale = 4;

	constexpr double RootOpenSkyHeight = 4000.0;
	constexpr double RootCeilingGap = 25.0;
	constexpr double RootMinCeilingHeight = 150.0;

	// 이보다 작은 곳은 방 하나로 봄. 천장의 높이가 자리마다 달라서 카메라를 늘 같은 높이에 둠
	constexpr double RootRoomMapSize = 3000.0;

	// 바닥에서 이보다 깊은 곳은 구름 바다로 보고 비워 둠
	constexpr float RootPictureVoidDepth = 900.0f;

	// 왼쪽 위에서 비추는 빛. 밤에도 지도가 잘 보이도록 게임의 해와 따로 계산함
	constexpr float RootPictureLightSlope = 0.9f;
	constexpr int32 RootPictureShadowSteps = 24;
	constexpr int32 RootPictureShadowStride = 2;
	constexpr float RootPictureShadow = 0.55f;
	constexpr float RootPictureBrightness = 1.25f;

	// 높이가 이보다 크게 바뀌는 곳은 가장자리를 어둡게 해서 모양을 또렷하게 함
	constexpr float RootPictureEdgeHeight = 25.0f;

	struct FRootPictureSource
	{
		FIntPoint Size;
		TArray<FLinearColor> Colors;

		// R이 카메라에서부터의 깊이
		TArray<FLinearColor> Depths;
		float CameraHeight;

		bool IsVoid(int32 X, int32 Y) const
		{
			const float Depth = Depths[Y * Size.X + X].R;
			return Depth <= 0.0f || Depth > CameraHeight + RootPictureVoidDepth;
		}

		float GetHeight(int32 X, int32 Y) const
		{
			return -Depths[FMath::Clamp(Y, 0, Size.Y - 1) * Size.X + FMath::Clamp(X, 0, Size.X - 1)].R;
		}
	};

	FColor ShadePixel(const FRootPictureSource& Source, int32 X, int32 Y, float UnitsPerPixel)
	{
		if (Source.IsVoid(X, Y))
		{
			return FColor(0, 0, 0, 0);
		}

		const float Height = Source.GetHeight(X, Y);
		const float SlopeX = (Source.GetHeight(X + 1, Y) - Source.GetHeight(X - 1, Y)) / (2.0f * UnitsPerPixel);
		const float SlopeY = (Source.GetHeight(X, Y + 1) - Source.GetHeight(X, Y - 1)) / (2.0f * UnitsPerPixel);
		const FVector3f Normal = FVector3f(-SlopeX, -SlopeY, 1.0f).GetSafeNormal();
		const FVector3f Light = FVector3f(-1.0f, -1.0f, 1.6f).GetSafeNormal();
		float Shade = 0.45f + 0.7f * FMath::Max(0.0f, FVector3f::DotProduct(Normal, Light));

		for (int32 Step = 1; Step <= RootPictureShadowSteps; ++Step)
		{
			const int32 Offset = Step * RootPictureShadowStride;
			const float RayHeight = Height + Offset * UnitsPerPixel * RootPictureLightSlope;
			if (Source.GetHeight(X - Offset, Y - Offset) > RayHeight + 2.0f)
			{
				Shade *= RootPictureShadow;
				break;
			}
		}

		const float Drop = FMath::Max(FMath::Abs(SlopeX), FMath::Abs(SlopeY)) * 2.0f * UnitsPerPixel;
		if (Drop > RootPictureEdgeHeight)
		{
			Shade *= 0.6f;
		}

		FLinearColor Color = Source.Colors[Y * Source.Size.X + X] * (Shade * RootPictureBrightness);
		Color.A = 1.0f;
		return Color.ToFColorSRGB();
	}

	UTexture2D* CreatePicture(const FIntPoint& Size, const TArray<FColor>& Pixels)
	{
		UTexture2D* Texture = UTexture2D::CreateTransient(Size.X, Size.Y, PF_B8G8R8A8);
		if (Texture)
		{
			Texture->SRGB = true;
			Texture->AddressX = TA_Clamp;
			Texture->AddressY = TA_Clamp;
			FByteBulkData& Bulk = Texture->GetPlatformData()->Mips[0].BulkData;
			FMemory::Memcpy(Bulk.Lock(LOCK_READ_WRITE), Pixels.GetData(), Pixels.NumBytes());
			Bulk.Unlock();
			Texture->UpdateResource();
		}
		return Texture;
	}

	TArray<FColor> ShrinkPicture(const FIntPoint& Size, const TArray<FColor>& Pixels, const FIntPoint& SmallSize)
	{
		TArray<FColor> SmallPixels;
		SmallPixels.SetNumUninitialized(SmallSize.X * SmallSize.Y);
		for (int32 Y = 0; Y < SmallSize.Y; ++Y)
		{
			for (int32 X = 0; X < SmallSize.X; ++X)
			{
				FIntVector4 Sum(0, 0, 0, 0);
				for (int32 Index = 0; Index < RootSmallPictureScale * RootSmallPictureScale; ++Index)
				{
					const int32 SourceX = X * RootSmallPictureScale + Index % RootSmallPictureScale;
					const int32 SourceY = Y * RootSmallPictureScale + Index / RootSmallPictureScale;
					const FColor& Pixel = Pixels[SourceY * Size.X + SourceX];
					Sum += FIntVector4(Pixel.R, Pixel.G, Pixel.B, Pixel.A);
				}
				constexpr int32 SampleCount = RootSmallPictureScale * RootSmallPictureScale;
				SmallPixels[Y * SmallSize.X + X] = FColor(
					static_cast<uint8>(Sum.X / SampleCount), static_cast<uint8>(Sum.Y / SampleCount),
					static_cast<uint8>(Sum.Z / SampleCount), static_cast<uint8>(Sum.W / SampleCount));
			}
		}
		return SmallPixels;
	}
}

ARootMapArea::ARootMapArea()
{
	PrimaryActorTick.bCanEverTick = false;
	AreaName = LOCTEXT("DefaultName", "거신의 머리");

	Bounds = CreateDefaultSubobject<UBoxComponent>(TEXT("Bounds"));
	SetRootComponent(Bounds);
	Bounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// 위에서 똑바로 내려다보면 그림의 위쪽이 월드의 +X
	Camera = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("Camera"));
	Camera->SetupAttachment(Bounds);
	Camera->SetUsingAbsoluteRotation(true);
	Camera->SetRelativeRotation(FRotator(-90.0, 0.0, 0.0));
	Camera->ProjectionType = ECameraProjectionMode::Orthographic;
	Camera->bAutoCalculateOrthoPlanes = false;
	Camera->bCaptureEveryFrame = false;
	Camera->bCaptureOnMovement = false;
	Camera->ShowFlags.SetFog(false);
	Camera->ShowFlags.SetAtmosphere(false);
	Camera->ShowFlags.SetParticles(false);
	Camera->ShowFlags.SetMotionBlur(false);
}

void ARootMapArea::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	Bounds->SetBoxExtent(FVector(Size.X * 0.5, Size.Y * 0.5, 100.0));
}

ARootMapArea* ARootMapArea::FindAt(const UWorld* World, const FVector& Location)
{
	for (ARootMapArea* Candidate : TActorRange<ARootMapArea>(World))
	{
		if (Candidate->ContainsLocation(Location))
		{
			return Candidate;
		}
	}

	return nullptr;
}

bool ARootMapArea::ContainsLocation(const FVector& Location) const
{
	const FVector2D MapPosition = GetMapPosition(Location);
	return MapPosition.X >= 0.0 && MapPosition.X <= 1.0 && MapPosition.Y >= 0.0 && MapPosition.Y <= 1.0;
}

FVector2D ARootMapArea::GetMapPosition(const FVector& Location) const
{
	const FVector Offset = Location - GetActorLocation();
	return FVector2D(0.5 + Offset.Y / Size.Y, 0.5 - Offset.X / Size.X);
}

double ARootMapArea::FindCameraHeight(const FVector& Viewer) const
{
	const FVector Start = ContainsLocation(Viewer) ? Viewer : GetActorLocation() + FVector(0.0, 0.0, 100.0);
	if (Size.GetMax() < RootRoomMapSize)
	{
		return Start.Z + RootMinCeilingHeight;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(RootMapCeiling), false);
	for (const APawn* Pawn : TActorRange<APawn>(GetWorld()))
	{
		Params.AddIgnoredActor(Pawn);
	}

	FHitResult Hit;
	const FVector End = Start + FVector(0.0, 0.0, RootOpenSkyHeight);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		return FMath::Max(Hit.ImpactPoint.Z - RootCeilingGap, Start.Z + RootMinCeilingHeight);
	}
	return End.Z;
}

void ARootMapArea::CapturePicture(const FVector& Viewer, float MaxAge)
{
	const double Now = GetWorld()->GetRealTimeSeconds();
	if (MapTexture || GetNetMode() == NM_DedicatedServer || (Picture && Now - PictureTime < MaxAge))
	{
		return;
	}

	FRootPictureSource Source;
	const double LongSide = FMath::Max(Size.X, Size.Y);
	const auto ToPixels = [LongSide](double Length)
	{
		return FMath::Max(RootSmallPictureScale,
			FMath::RoundToInt32(RootPictureSize * Length / LongSide) / RootSmallPictureScale * RootSmallPictureScale);
	};
	Source.Size = FIntPoint(ToPixels(Size.Y), ToPixels(Size.X));

	UTextureRenderTarget2D* Target = NewObject<UTextureRenderTarget2D>(this, NAME_None, RF_Transient);
	Target->RenderTargetFormat = RTF_RGBA32f;
	Target->ClearColor = FLinearColor::Transparent;
	Target->InitAutoFormat(Source.Size.X, Source.Size.Y);
	Target->UpdateResourceImmediate(true);

	const double CameraZ = FindCameraHeight(Viewer);
	const FVector Center = GetActorLocation();
	Source.CameraHeight = static_cast<float>(CameraZ - Center.Z);
	Camera->SetWorldLocation(FVector(Center.X, Center.Y, CameraZ));
	Camera->OrthoWidth = static_cast<float>(Size.Y);
	Camera->TextureTarget = Target;

	// 움직이는 것과 떨어진 물건, 날리는 눈과 비는 그림 대신 표시로 보여 줌
	Camera->HiddenActors.Reset();
	for (AActor* Actor : TActorRange<AActor>(GetWorld()))
	{
		if (Actor->IsA<APawn>() || Actor->IsA<ARootItemPickup>() || Actor->IsA<ARootWeatherEffect>())
		{
			Camera->HiddenActors.Add(Actor);
		}
	}

	const FReadSurfaceDataFlags ReadFlags(RCM_MinMax);
	FTextureRenderTargetResource* Resource = Target->GameThread_GetRenderTargetResource();
	Camera->CaptureSource = SCS_BaseColor;
	Camera->CaptureScene();
	const bool bColorsRead = Resource->ReadLinearColorPixels(Source.Colors, ReadFlags);
	Camera->CaptureSource = SCS_SceneDepth;
	Camera->CaptureScene();
	const bool bDepthsRead = Resource->ReadLinearColorPixels(Source.Depths, ReadFlags);

	Camera->TextureTarget = nullptr;
	Camera->HiddenActors.Reset();
	const int32 PixelCount = Source.Size.X * Source.Size.Y;
	if (!bColorsRead || !bDepthsRead || Source.Colors.Num() != PixelCount || Source.Depths.Num() != PixelCount)
	{
		return;
	}

	TArray<FColor> Pixels;
	Pixels.SetNumUninitialized(PixelCount);
	const float UnitsPerPixel = static_cast<float>(Size.Y / Source.Size.X);
	ParallelFor(Source.Size.Y, [&Source, &Pixels, UnitsPerPixel](int32 Y)
	{
		for (int32 X = 0; X < Source.Size.X; ++X)
		{
			Pixels[Y * Source.Size.X + X] = ShadePixel(Source, X, Y, UnitsPerPixel);
		}
	});

	const FIntPoint SmallSize = Source.Size / RootSmallPictureScale;
	Picture = CreatePicture(Source.Size, Pixels);
	SmallPicture = CreatePicture(SmallSize, ShrinkPicture(Source.Size, Pixels, SmallSize));
	PictureTime = Now;
}

#undef LOCTEXT_NAMESPACE
