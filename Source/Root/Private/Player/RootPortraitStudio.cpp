#include "Player/RootPortraitStudio.h"

#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/Character.h"
#include "Player/RootAppearanceComponent.h"
#include "Player/RootPlayerBody.h"
#include "TextureResource.h"

namespace
{
	// 두 배로 찍어 줄이면 가장자리가 부드러워짐
	constexpr int32 RootPortraitSize = 228;
	constexpr int32 RootPortraitShotSize = RootPortraitSize * 2;
	constexpr float RootPortraitFieldOfView = 24.0f;

	// 발에서 목까지의 높이를 1로 본 얼굴 가운데의 높이와 사진에 담는 폭. 모자까지 들어오는 크기
	constexpr double RootFaceHeight = 0.2;
	constexpr double RootFaceFrame = 0.7;

	// 왼쪽으로 살짝 비켜서 봄
	constexpr double RootPortraitYaw = -14.0;

	// 1미터 앞에 있을 때의 밝기(칸델라). 실제 거리에 맞춰 늘림
	constexpr float RootKeyBrightness = 11.0f;
	constexpr float RootFillBrightness = 5.0f;
}

ARootPortraitStudio::ARootPortraitStudio()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	Camera = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("Camera"));
	Camera->SetupAttachment(GetRootComponent());
	Camera->bCaptureEveryFrame = false;
	Camera->bCaptureOnMovement = false;
	Camera->CaptureSource = SCS_FinalColorLDR;
	Camera->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	Camera->FOVAngle = RootPortraitFieldOfView;

	// 농장의 시각과 날씨에 상관없이 늘 같은 밝기로 찍음. 해와 농장의 등은 라이팅 채널로 뺌
	Camera->ShowFlags.SetSkyLighting(false);
	Camera->ShowFlags.SetAtmosphere(false);
	Camera->ShowFlags.SetFog(false);
	Camera->ShowFlags.SetVolumetricFog(false);
	Camera->ShowFlags.SetCloud(false);
	Camera->ShowFlags.SetMotionBlur(false);
	Camera->ShowFlags.SetBloom(false);
	Camera->PostProcessSettings.bOverride_AutoExposureMethod = true;
	Camera->PostProcessSettings.AutoExposureMethod = AEM_Manual;
	Camera->PostProcessSettings.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	Camera->PostProcessSettings.AutoExposureApplyPhysicalCameraExposure = false;
	Camera->PostProcessSettings.bOverride_AutoExposureBias = true;
	Camera->PostProcessSettings.AutoExposureBias = 0.0f;

	KeyLight = CreateLight(TEXT("KeyLight"));
	KeyLight->SetLightColor(FLinearColor(1.0f, 0.93f, 0.82f));
	FillLight = CreateLight(TEXT("FillLight"));
	FillLight->SetLightColor(FLinearColor(0.72f, 0.86f, 1.0f));
}

UPointLightComponent* ARootPortraitStudio::CreateLight(FName Name)
{
	UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(Name);
	Light->SetupAttachment(GetRootComponent());
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetCastShadows(false);
	Light->SetLightingChannels(false, true, false);
	return Light;
}

void ARootPortraitStudio::Prepare(const ACharacter& Character)
{
	RootPlayerBody::FindVisible(Character)->bForceMipStreaming = true;
}

void ARootPortraitStudio::Aim(const ACharacter& Character)
{
	const FVector Neck = RootPlayerBody::FindVisible(Character)->GetBoneLocation(TEXT("head"));
	const double FeetZ = Character.GetActorLocation().Z - Character.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const double NeckHeight = FMath::Max(Neck.Z - FeetZ, 1.0);
	const FVector Face = Neck + FVector::UpVector * NeckHeight * RootFaceHeight;
	const double Distance = NeckHeight * RootFaceFrame * 0.5 / FMath::Tan(FMath::DegreesToRadians(RootPortraitFieldOfView * 0.5));

	const double FacingYaw = Character.GetActorRotation().Yaw;
	const auto PlaceAround = [&Face, FacingYaw, Distance](double Yaw, double Pitch)
	{
		return Face + FRotator(Pitch, FacingYaw + Yaw, 0.0).Vector() * Distance;
	};
	const FVector CameraLocation = PlaceAround(RootPortraitYaw, 4.0);
	Camera->SetWorldLocationAndRotation(CameraLocation, (Face - CameraLocation).Rotation());

	// 밝기는 거리의 제곱에 반비례하므로 몸의 크기가 바뀌어도 같은 밝기가 되게 함
	const float DistanceScale = static_cast<float>(FMath::Square(Distance / 100.0));
	KeyLight->SetWorldLocation(PlaceAround(RootPortraitYaw - 35.0, 35.0));
	KeyLight->SetIntensity(RootKeyBrightness * DistanceScale);
	FillLight->SetWorldLocation(PlaceAround(RootPortraitYaw + 50.0, 5.0));
	FillLight->SetIntensity(RootFillBrightness * DistanceScale);
	for (UPointLightComponent* Light : { KeyLight.Get(), FillLight.Get() })
	{
		Light->SetAttenuationRadius(static_cast<float>(Distance * 3.0));
		Light->SetSourceRadius(static_cast<float>(Distance * 0.25));
	}
}

UTexture2D* ARootPortraitStudio::Take(ACharacter& Character, const FRootAppearance& Appearance)
{
	URootAppearanceComponent* Look = Character.FindComponentByClass<URootAppearanceComponent>();
	if (!Look)
	{
		return nullptr;
	}

	Look->Apply(Appearance);
	Aim(Character);

	// 들고 있는 무기는 빼고 몸과 장식만 담음
	TArray<UPrimitiveComponent*> Subjects = { RootPlayerBody::FindVisible(Character) };
	for (const UStaticMeshComponent* Decor : { Look->GetHeadDecor(), Look->GetBackDecor() })
	{
		if (Decor)
		{
			Subjects.Add(const_cast<UStaticMeshComponent*>(Decor));
		}
	}

	Camera->ClearShowOnlyComponents();
	TArray<FLightingChannels> OldChannels;
	for (UPrimitiveComponent* Subject : Subjects)
	{
		Camera->ShowOnlyComponent(Subject);
		OldChannels.Add(Subject->LightingChannels);
		Subject->SetLightingChannels(false, true, false);
	}

	UTextureRenderTarget2D* Target = NewObject<UTextureRenderTarget2D>(this, NAME_None, RF_Transient);
	Target->RenderTargetFormat = RTF_RGBA8_SRGB;
	Target->ClearColor = FLinearColor::Black;
	Target->InitAutoFormat(RootPortraitShotSize, RootPortraitShotSize);
	Target->UpdateResourceImmediate(true);
	Camera->TextureTarget = Target;
	Camera->CaptureScene();
	Camera->TextureTarget = nullptr;
	for (int32 Index = 0; Index < Subjects.Num(); ++Index)
	{
		const FLightingChannels& Old = OldChannels[Index];
		Subjects[Index]->SetLightingChannels(Old.bChannel0, Old.bChannel1, Old.bChannel2);
	}

	TArray<FColor> Shot;
	if (!Target->GameThread_GetRenderTargetResource()->ReadPixels(Shot) || Shot.Num() != FMath::Square(RootPortraitShotSize))
	{
		return nullptr;
	}

	// 네 픽셀씩 평균 내어 줄임. 찍은 그림의 알파는 믿을 수 없으므로 불투명하게 채움
	TArray<FColor> Pixels;
	Pixels.SetNumUninitialized(FMath::Square(RootPortraitSize));
	for (int32 Y = 0; Y < RootPortraitSize; ++Y)
	{
		for (int32 X = 0; X < RootPortraitSize; ++X)
		{
			const int32 Corner = (Y * RootPortraitShotSize + X) * 2;
			const FColor& A = Shot[Corner];
			const FColor& B = Shot[Corner + 1];
			const FColor& C = Shot[Corner + RootPortraitShotSize];
			const FColor& D = Shot[Corner + RootPortraitShotSize + 1];
			Pixels[Y * RootPortraitSize + X] = FColor(
				static_cast<uint8>((A.R + B.R + C.R + D.R) / 4),
				static_cast<uint8>((A.G + B.G + C.G + D.G) / 4),
				static_cast<uint8>((A.B + B.B + C.B + D.B) / 4),
				255);
		}
	}

	UTexture2D* Portrait = UTexture2D::CreateTransient(RootPortraitSize, RootPortraitSize, PF_B8G8R8A8);
	FTexture2DMipMap& Mip = Portrait->GetPlatformData()->Mips[0];
	FMemory::Memcpy(Mip.BulkData.Lock(LOCK_READ_WRITE), Pixels.GetData(), Pixels.Num() * sizeof(FColor));
	Mip.BulkData.Unlock();
	Portrait->SRGB = true;
	Portrait->UpdateResource();
	return Portrait;
}
