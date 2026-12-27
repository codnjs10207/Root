#include "Photo/RootPhotoFrame.h"

#include "Building/RootBuildableData.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Photo/RootPhotoLibrary.h"
#include "Player/RootPlayerController.h"
#include "UI/RootAlbumWidget.h"

#define LOCTEXT_NAMESPACE "RootPhotoFrame"

namespace
{
	constexpr int32 RootPictureSlot = 1;
	const FName RootPhotoParameter(TEXT("Photo"));

	// 보여 줄 부분. 앞의 둘이 크기, 뒤의 둘이 시작하는 자리
	const FName RootCropParameter(TEXT("Crop"));
}

void ARootPhotoFrame::BeginPlay()
{
	Super::BeginPlay();

	if (Mesh->GetNumMaterials() > RootPictureSlot)
	{
		PictureMaterial = Mesh->CreateDynamicMaterialInstance(RootPictureSlot);
	}
	DeletedHandle = URootPhotoLibrary::Get(*this).OnDeleted.AddUObject(this, &ARootPhotoFrame::HandlePhotoDeleted);
}

void ARootPhotoFrame::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 게임이 꺼질 때는 사진 목록이 먼저 사라졌을 수 있음
	const UGameInstance* GameInstance = GetGameInstance();
	if (URootPhotoLibrary* Library = GameInstance ? GameInstance->GetSubsystem<URootPhotoLibrary>() : nullptr)
	{
		Library->OnDeleted.Remove(DeletedHandle);
	}

	Super::EndPlay(EndPlayReason);
}

void ARootPhotoFrame::Interact(APawn* Interactor)
{
	ARootPlayerController* PlayerController = Interactor ? Cast<ARootPlayerController>(Interactor->GetController()) : nullptr;
	if (!PlayerController || PlayerController->IsModalOpen())
	{
		return;
	}

	URootAlbumWidget* Album = CreateWidget<URootAlbumWidget>(PlayerController, URootAlbumWidget::StaticClass());
	Album->SetPicker(PhotoId, [WeakThis = TWeakObjectPtr<ARootPhotoFrame>(this)](int32 PickedPhotoId)
	{
		if (WeakThis.IsValid())
		{
			WeakThis->SetPhoto(PickedPhotoId);
		}
	});
	PlayerController->OpenModal(Album, PlayerController->GetInteractAction());
}

FText ARootPhotoFrame::GetInteractionText(const APawn* Interactor) const
{
	return PhotoId == INDEX_NONE ? LOCTEXT("Hang", "사진 걸기") : LOCTEXT("Change", "사진 바꾸기");
}

void ARootPhotoFrame::SetPhoto(int32 NewPhotoId)
{
	PhotoId = NewPhotoId;
	if (PhotoId == INDEX_NONE)
	{
		ShowPicture(nullptr);
		return;
	}

	// 파일이 없어도 번호는 남겨 둠. 다른 컴퓨터에서 이어 하다 돌아오면 다시 보임
	URootPhotoLibrary::Get(*this).Load(PhotoId, ERootPhotoSize::Frame,
		[WeakThis = TWeakObjectPtr<ARootPhotoFrame>(this), NewPhotoId](UTexture2D* Picture)
		{
			// 읽는 동안 다른 사진으로 바꿨을 수 있음
			if (WeakThis.IsValid() && WeakThis->PhotoId == NewPhotoId)
			{
				WeakThis->ShowPicture(Picture);
			}
		});
}

void ARootPhotoFrame::ShowPicture(UTexture2D* Picture)
{
	if (!PictureMaterial)
	{
		return;
	}

	if (!Picture)
	{
		// 머티리얼에 정해 둔 빈 종이로 돌아감
		PictureMaterial->ClearParameterValues();
		return;
	}

	const URootBuildableData* Frame = GetData();
	const FVector2D Size = Frame ? Frame->PictureSize : FVector2D::ZeroVector;
	const FBox2f Crop = URootPhotoLibrary::GetCrop(*Picture, Size.X > 0.0 && Size.Y > 0.0 ? Size.X / Size.Y : 16.0 / 9.0);
	const FVector2f Shown = Crop.GetSize();
	PictureMaterial->SetTextureParameterValue(RootPhotoParameter, Picture);
	PictureMaterial->SetVectorParameterValue(RootCropParameter, FLinearColor(Shown.X, Shown.Y, Crop.Min.X, Crop.Min.Y));
}

void ARootPhotoFrame::HandlePhotoDeleted(int32 DeletedPhotoId)
{
	if (PhotoId == DeletedPhotoId)
	{
		SetPhoto(INDEX_NONE);
	}
}

#undef LOCTEXT_NAMESPACE
