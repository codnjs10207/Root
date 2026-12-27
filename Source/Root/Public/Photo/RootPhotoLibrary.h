#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "RootPhotoLibrary.generated.h"

class UTexture2D;
struct FImage;

enum class ERootPhotoSize : uint8
{
	// 앨범의 작은 칸
	Thumbnail,

	// 집에 거는 액자. 멀리서 자글거리지 않게 작은 그림도 함께 만듦
	Frame,

	// 화면에 크게 보기
	Full
};

DECLARE_MULTICAST_DELEGATE_OneParam(FRootPhotoDelegate, int32);

// 게임에서 찍은 사진. Saved/Photos에 그림 파일로 남고 모든 세이브가 함께 씀
// 사진의 번호는 찍은 때(2020년부터 센 초)라서 파일 이름만으로 알 수 있음
UCLASS()
class ROOT_API URootPhotoLibrary : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static URootPhotoLibrary& Get(const UObject& WorldContext);

	// 다음에 그려지는 화면을 찍음. 찍고 나면 OnTaken에 작은 그림을 넘김
	// 바로 전에 부탁한 것을 아직 찍지 못했으면 아무것도 하지 않음
	void TakePhoto(bool bWithInterface, TFunction<void(UTexture2D&)> OnTaken);

	// 최근에 찍은 것이 먼저
	const TArray<int32>& GetPhotos() const { return Photos; }

	// 게임 밖에서 파일을 지우거나 옮겼을 수 있을 때 폴더를 다시 읽음
	void RefreshPhotos();

	// 파일을 읽는 동안 게임이 멈추지 않도록 나중에 OnLoaded를 부름. 읽지 못했으면 nullptr
	void Load(int32 PhotoId, ERootPhotoSize Size, TFunction<void(UTexture2D*)> OnLoaded);

	void Delete(int32 PhotoId);
	void OpenFolder() const;

	// 찍은 날짜와 시각
	static FText DescribeDate(int32 PhotoId);

	// 가로세로 비율이 Aspect인 칸을 꽉 채우려면 보여 줄 부분. 그림 전체를 1로 본 자리
	static FBox2f GetCrop(const UTexture2D& Photo, double Aspect);

	FRootPhotoDelegate OnDeleted;

	// 디스크가 가득 찼을 때처럼 파일로 남기지 못한 사진
	FRootPhotoDelegate OnSaveFailed;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	void HandleCaptured(int32 Width, int32 Height, const TArray<FColor>& Colors);
	void StopCapture();
	void Save(int32 PhotoId, const TSharedRef<FImage>& Image, const TSharedRef<FImage>& Thumbnail);
	void HandleSaved(int32 PhotoId, bool bSaved);

	TArray<int32> Photos;

	// 아직 파일로 다 쓰지 못한 사진
	TMap<int32, TSharedPtr<FImage>> UnsavedPhotos;

	// 화면에 보이는 동안 같은 그림을 다시 읽지 않게 함
	TMap<TPair<int32, ERootPhotoSize>, TWeakObjectPtr<UTexture2D>> LoadedTextures;

	TFunction<void(UTexture2D&)> TakenCallback;
	FDelegateHandle CaptureHandle;
	double CaptureTime = 0.0;
};
