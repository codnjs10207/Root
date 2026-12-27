#include "Collection/RootCollectionData.h"

#include "Engine/Texture2D.h"

#if WITH_EDITOR
namespace
{
	// 거의 안 보이는 흐린 가장자리는 여백으로 침
	constexpr uint8 RootIconMinAlpha = 16;

	FBox2f FindIconRegion(UTexture2D& Icon)
	{
		const FBox2f WholeRegion(FVector2f::ZeroVector, FVector2f::UnitVector);
		TArray64<uint8> Pixels;
		if (Icon.Source.GetFormat() != TSF_BGRA8 || !Icon.Source.GetMipData(Pixels, 0))
		{
			UE_LOG(LogTemp, Warning, TEXT("도감 그림의 여백을 잴 수 없음: %s"), *Icon.GetName());
			return WholeRegion;
		}

		const int32 Width = Icon.Source.GetSizeX();
		const int32 Height = Icon.Source.GetSizeY();
		FIntPoint Min(Width, Height);
		FIntPoint Max(0, 0);
		for (int32 Y = 0; Y < Height; ++Y)
		{
			for (int32 X = 0; X < Width; ++X)
			{
				// BGRA의 마지막 바이트가 투명도
				if (Pixels[(static_cast<int64>(Y) * Width + X) * 4 + 3] > RootIconMinAlpha)
				{
					Min = Min.ComponentMin(FIntPoint(X, Y));
					Max = Max.ComponentMax(FIntPoint(X + 1, Y + 1));
				}
			}
		}
		if (Min.X >= Max.X)
		{
			return WholeRegion;
		}

		// 가장자리가 잘려 보이지 않도록 한 픽셀씩 남김
		Min = (Min - FIntPoint(1, 1)).ComponentMax(FIntPoint::ZeroValue);
		Max = (Max + FIntPoint(1, 1)).ComponentMin(FIntPoint(Width, Height));
		const FVector2f Size(static_cast<float>(Width), static_cast<float>(Height));
		return FBox2f(FVector2f(Min) / Size, FVector2f(Max) / Size);
	}
}
#endif

void URootCollectionData::UpdateIconRegions()
{
#if WITH_EDITOR
	for (FRootCollectionPage& Page : Pages)
	{
		for (FRootCollectionSection& Section : Page.Sections)
		{
			for (FRootCollectionEntry& Entry : Section.Entries)
			{
				if (UTexture2D* Icon = Entry.Icon.LoadSynchronous())
				{
					Entry.IconRegion = FindIconRegion(*Icon);
				}
			}
		}
	}
	MarkPackageDirty();
#endif
}
