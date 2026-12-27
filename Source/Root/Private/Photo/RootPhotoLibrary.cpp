#include "Photo/RootPhotoLibrary.h"

#include "Async/Async.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "UnrealClient.h"

#define LOCTEXT_NAMESPACE "RootPhotoLibrary"

DEFINE_LOG_CATEGORY_STATIC(LogRootPhoto, Log, All);

namespace
{
	constexpr int32 RootThumbnailWidth = 480;
	constexpr int32 RootFramePhotoWidth = 1024;
	constexpr int32 RootFullPhotoWidth = 2560;
	constexpr int32 RootThumbnailQuality = 88;

	// 창이 가려져 화면이 그려지지 않으면 찍히지 않으므로, 이만큼 지나면 새로 부탁할 수 있게 함
	constexpr double RootCaptureTimeout = 2.0;

	const TCHAR* RootPhotoPrefix = TEXT("Root_");
	const FDateTime RootPhotoEpoch(2020, 1, 1);

	FString GetPhotoFolder()
	{
		return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Photos"));
	}

	FDateTime GetPhotoTime(int32 PhotoId)
	{
		return RootPhotoEpoch + FTimespan::FromSeconds(PhotoId);
	}

	FString GetPhotoName(int32 PhotoId)
	{
		return RootPhotoPrefix + GetPhotoTime(PhotoId).ToString(TEXT("%Y-%m-%d_%H-%M-%S"));
	}

	FString GetPhotoPath(int32 PhotoId)
	{
		return GetPhotoFolder() / GetPhotoName(PhotoId) + TEXT(".png");
	}

	FString GetThumbnailPath(int32 PhotoId)
	{
		return GetPhotoFolder() / TEXT("Thumbs") / GetPhotoName(PhotoId) + TEXT(".jpg");
	}

	// GetPhotoName으로 만든 이름이 아니면 INDEX_NONE
	int32 ParsePhotoName(const FString& Name)
	{
		FString Digits = Name;
		if (!Digits.RemoveFromStart(RootPhotoPrefix))
		{
			return INDEX_NONE;
		}

		TArray<FString> Parts;
		Digits.Replace(TEXT("_"), TEXT("-")).ParseIntoArray(Parts, TEXT("-"));
		if (Parts.Num() != 6)
		{
			return INDEX_NONE;
		}

		int32 Values[6];
		for (int32 Index = 0; Index < 6; ++Index)
		{
			Values[Index] = FCString::Atoi(*Parts[Index]);
		}
		if (!FDateTime::Validate(Values[0], Values[1], Values[2], Values[3], Values[4], Values[5], 0))
		{
			return INDEX_NONE;
		}

		const FDateTime Time(Values[0], Values[1], Values[2], Values[3], Values[4], Values[5]);
		const int32 PhotoId = static_cast<int32>((Time - RootPhotoEpoch).GetTotalSeconds());
		return PhotoId > 0 && GetPhotoName(PhotoId) == Name ? PhotoId : INDEX_NONE;
	}

	// 비율을 지키며 너비가 MaxWidth를 넘지 않게 줄임
	void ShrinkImage(const FImage& Source, int32 MaxWidth, FImage& OutImage)
	{
		const int32 Width = FMath::Min(Source.SizeX, MaxWidth);
		const int32 Height = FMath::Max(1, FMath::RoundToInt32(static_cast<double>(Source.SizeY) * Width / Source.SizeX));
		FImageCore::ResizeImageAllocDest(Source, OutImage, Width, Height, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
	}

	// Levels의 첫 그림이 가장 크고, 다음부터 절반씩 작음
	UTexture2D* CreatePhotoTexture(const TArray<FImage>& Levels)
	{
		UTexture2D* Texture = UTexture2D::CreateTransient(Levels[0].SizeX, Levels[0].SizeY, PF_B8G8R8A8);
		if (!Texture)
		{
			return nullptr;
		}

		Texture->SRGB = true;
		Texture->NeverStream = true;
		Texture->Filter = Levels.Num() > 1 ? TF_Trilinear : TF_Bilinear;
		Texture->AddressX = TA_Clamp;
		Texture->AddressY = TA_Clamp;
		TIndirectArray<FTexture2DMipMap>& Mips = Texture->GetPlatformData()->Mips;
		for (int32 Index = 0; Index < Levels.Num(); ++Index)
		{
			const FImage& Level = Levels[Index];
			if (Index > 0)
			{
				Mips.Add(new FTexture2DMipMap(Level.SizeX, Level.SizeY, 1));
			}
			FByteBulkData& Bulk = Mips[Index].BulkData;
			Bulk.Lock(LOCK_READ_WRITE);
			FMemory::Memcpy(Bulk.Realloc(Level.RawData.Num()), Level.RawData.GetData(), Level.RawData.Num());
			Bulk.Unlock();
		}
		Texture->UpdateResource();
		return Texture;
	}
}

URootPhotoLibrary& URootPhotoLibrary::Get(const UObject& WorldContext)
{
	return *WorldContext.GetWorld()->GetGameInstance()->GetSubsystem<URootPhotoLibrary>();
}

void URootPhotoLibrary::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// 그림 파일은 다른 스레드에서 읽고 쓰지만 모듈은 게임 스레드에서만 불러올 수 있음
	FModuleManager::Get().LoadModule(TEXT("ImageWrapper"));
	RefreshPhotos();
}

void URootPhotoLibrary::Deinitialize()
{
	StopCapture();

	Super::Deinitialize();
}

void URootPhotoLibrary::RefreshPhotos()
{
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(GetPhotoFolder() / RootPhotoPrefix + TEXT("*.png")), true, false);

	Photos.Reset();
	UnsavedPhotos.GetKeys(Photos);
	for (const FString& File : Files)
	{
		const int32 PhotoId = ParsePhotoName(FPaths::GetBaseFilename(File));
		if (PhotoId != INDEX_NONE)
		{
			Photos.AddUnique(PhotoId);
		}
	}
	Photos.Sort(TGreater<int32>());
}

void URootPhotoLibrary::TakePhoto(bool bWithInterface, TFunction<void(UTexture2D&)> OnTaken)
{
	const double Now = FPlatformTime::Seconds();
	if (CaptureHandle.IsValid() && Now - CaptureTime < RootCaptureTimeout)
	{
		return;
	}

	StopCapture();
	CaptureTime = Now;
	TakenCallback = MoveTemp(OnTaken);
	CaptureHandle = UGameViewportClient::OnScreenshotCaptured().AddUObject(this, &URootPhotoLibrary::HandleCaptured);
	FScreenshotRequest::RequestScreenshot(TEXT("RootPhoto"), bWithInterface, false);
}

void URootPhotoLibrary::StopCapture()
{
	UGameViewportClient::OnScreenshotCaptured().Remove(CaptureHandle);
	CaptureHandle.Reset();
	TakenCallback = nullptr;
}

void URootPhotoLibrary::HandleCaptured(int32 Width, int32 Height, const TArray<FColor>& Colors)
{
	const TFunction<void(UTexture2D&)> OnTaken = MoveTemp(TakenCallback);
	StopCapture();
	if (Width <= 0 || Height <= 0 || Colors.Num() < Width * Height)
	{
		return;
	}

	const TSharedRef<FImage> Image = MakeShared<FImage>();
	Image->Init(Width, Height, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
	const TArrayView64<FColor> Pixels = Image->AsBGRA8();
	for (int32 Index = 0; Index < Width * Height; ++Index)
	{
		// 화면의 투명도는 뜻이 없는 값이라 파일에서는 불투명하게 함
		Pixels[Index] = Colors[Index].WithAlpha(MAX_uint8);
	}
	const TSharedRef<FImage> Thumbnail = MakeShared<FImage>();
	ShrinkImage(*Image, RootThumbnailWidth, *Thumbnail);

	int32 PhotoId = static_cast<int32>((FDateTime::Now() - RootPhotoEpoch).GetTotalSeconds());
	while (Photos.Contains(PhotoId))
	{
		++PhotoId;
	}
	Photos.Add(PhotoId);
	Photos.Sort(TGreater<int32>());
	Save(PhotoId, Image, Thumbnail);

	if (UTexture2D* Preview = CreatePhotoTexture({ *Thumbnail }))
	{
		LoadedTextures.Add({ PhotoId, ERootPhotoSize::Thumbnail }, Preview);
		if (OnTaken)
		{
			OnTaken(*Preview);
		}
	}
}

void URootPhotoLibrary::Save(int32 PhotoId, const TSharedRef<FImage>& Image, const TSharedRef<FImage>& Thumbnail)
{
	UnsavedPhotos.Add(PhotoId, Image);
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(GetThumbnailPath(PhotoId)), true);
	Async(EAsyncExecution::ThreadPool, [WeakThis = TWeakObjectPtr<URootPhotoLibrary>(this), PhotoId, Image, Thumbnail,
		Path = GetPhotoPath(PhotoId), ThumbnailPath = GetThumbnailPath(PhotoId)]()
	{
		const bool bSaved = FImageUtils::SaveImageByExtension(*Path, *Image);
		if (bSaved)
		{
			FImageUtils::SaveImageByExtension(*ThumbnailPath, *Thumbnail, RootThumbnailQuality);
		}
		AsyncTask(ENamedThreads::GameThread, [WeakThis, PhotoId, bSaved]()
		{
			if (URootPhotoLibrary* Library = WeakThis.Get())
			{
				Library->HandleSaved(PhotoId, bSaved);
			}
		});
	});
}

void URootPhotoLibrary::HandleSaved(int32 PhotoId, bool bSaved)
{
	UnsavedPhotos.Remove(PhotoId);
	if (!bSaved)
	{
		UE_LOG(LogRootPhoto, Warning, TEXT("%s 저장 실패"), *GetPhotoPath(PhotoId));
		Photos.Remove(PhotoId);
		OnSaveFailed.Broadcast(PhotoId);
		OnDeleted.Broadcast(PhotoId);
	}
	else if (!Photos.Contains(PhotoId))
	{
		// 쓰는 동안 앨범에서 지웠음
		Delete(PhotoId);
	}
}

void URootPhotoLibrary::Load(int32 PhotoId, ERootPhotoSize Size, TFunction<void(UTexture2D*)> OnLoaded)
{
	if (UTexture2D* Texture = LoadedTextures.FindRef({ PhotoId, Size }).Get())
	{
		OnLoaded(Texture);
		return;
	}

	Async(EAsyncExecution::ThreadPool, [WeakThis = TWeakObjectPtr<URootPhotoLibrary>(this), PhotoId, Size,
		Unsaved = UnsavedPhotos.FindRef(PhotoId), OnLoaded = MoveTemp(OnLoaded)]()
	{
		FImage Source;
		const bool bThumbnail = Size == ERootPhotoSize::Thumbnail;
		const bool bRead = Unsaved.IsValid()
			|| (bThumbnail && FPaths::FileExists(GetThumbnailPath(PhotoId)) && FImageUtils::LoadImage(*GetThumbnailPath(PhotoId), Source))
			|| (FPaths::FileExists(GetPhotoPath(PhotoId)) && FImageUtils::LoadImage(*GetPhotoPath(PhotoId), Source));

		const TSharedRef<TArray<FImage>> Levels = MakeShared<TArray<FImage>>();
		const FImage& Image = Unsaved.IsValid() ? *Unsaved : Source;
		if (bRead && Image.SizeX > 0 && Image.SizeY > 0)
		{
			const int32 MaxWidth = bThumbnail ? RootThumbnailWidth : Size == ERootPhotoSize::Frame ? RootFramePhotoWidth : RootFullPhotoWidth;
			ShrinkImage(Image, MaxWidth, Levels->AddDefaulted_GetRef());
			while (Size == ERootPhotoSize::Frame && FMath::Max(Levels->Last().SizeX, Levels->Last().SizeY) > 1)
			{
				const FImage& Larger = Levels->Last();
				FImage Smaller;
				FImageCore::ResizeImageAllocDest(Larger, Smaller, FMath::Max(1, Larger.SizeX / 2), FMath::Max(1, Larger.SizeY / 2),
					ERawImageFormat::BGRA8, EGammaSpace::sRGB);
				Levels->Add(MoveTemp(Smaller));
			}
		}

		AsyncTask(ENamedThreads::GameThread, [WeakThis, PhotoId, Size, Levels, OnLoaded]()
		{
			if (URootPhotoLibrary* Library = WeakThis.Get())
			{
				UTexture2D* Texture = Levels->IsEmpty() ? nullptr : CreatePhotoTexture(*Levels);
				if (Texture)
				{
					Library->LoadedTextures.Add({ PhotoId, Size }, Texture);
				}
				OnLoaded(Texture);
			}
		});
	});
}

void URootPhotoLibrary::Delete(int32 PhotoId)
{
	const bool bListed = Photos.Remove(PhotoId) > 0;

	// 아직 쓰는 중이면 다 쓴 뒤에 HandleSaved가 지움
	if (!UnsavedPhotos.Contains(PhotoId))
	{
		IFileManager::Get().Delete(*GetPhotoPath(PhotoId), false, true, true);
		IFileManager::Get().Delete(*GetThumbnailPath(PhotoId), false, true, true);
	}
	if (bListed)
	{
		OnDeleted.Broadcast(PhotoId);
	}
}

void URootPhotoLibrary::OpenFolder() const
{
	IFileManager::Get().MakeDirectory(*GetPhotoFolder(), true);
	FPlatformProcess::ExploreFolder(*GetPhotoFolder());
}

FText URootPhotoLibrary::DescribeDate(int32 PhotoId)
{
	const FDateTime Time = GetPhotoTime(PhotoId);
	const FText Half = Time.IsAfternoon() ? LOCTEXT("Afternoon", "오후") : LOCTEXT("Morning", "오전");
	const FText Clock = FText::FromString(FString::Printf(TEXT("%d:%02d"), Time.GetHour12(), Time.GetMinute()));
	if (Time.GetYear() == FDateTime::Now().GetYear())
	{
		return FText::Format(LOCTEXT("Date", "{0}월 {1}일 {2} {3}"), Time.GetMonth(), Time.GetDay(), Half, Clock);
	}
	return FText::Format(LOCTEXT("DateWithYear", "{0}년 {1}월 {2}일 {3} {4}"),
		FText::AsNumber(Time.GetYear(), &FNumberFormattingOptions::DefaultNoGrouping()), Time.GetMonth(), Time.GetDay(), Half, Clock);
}

FBox2f URootPhotoLibrary::GetCrop(const UTexture2D& Photo, double Aspect)
{
	const double PhotoAspect = static_cast<double>(Photo.GetSizeX()) / FMath::Max(Photo.GetSizeY(), 1);
	const FVector2f Shown(static_cast<float>(FMath::Min(Aspect / PhotoAspect, 1.0)), static_cast<float>(FMath::Min(PhotoAspect / Aspect, 1.0)));
	const FVector2f Start = (FVector2f::One() - Shown) * 0.5f;
	return FBox2f(Start, Start + Shown);
}

#undef LOCTEXT_NAMESPACE
