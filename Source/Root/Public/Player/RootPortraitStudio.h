#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootPortraitStudio.generated.h"

class ACharacter;
class UPointLightComponent;
class USceneCaptureComponent2D;
class UTexture2D;
struct FRootAppearance;

// 세이브 목록에 쓸 주인공의 얼굴 사진을 찍음. 쓸 때만 잠깐 만들고 지움
UCLASS(NotPlaceable, Transient)
class ROOT_API ARootPortraitStudio : public AActor
{
	GENERATED_BODY()

public:
	ARootPortraitStudio();

	// 먼 곳을 비추는 타이틀에서도 얼굴의 텍스처가 선명하게 준비되게 함
	static void Prepare(const ACharacter& Character);

	// Character에 Appearance를 잠깐 입혀 찍음. 원래 모습으로 되돌리는 것은 부른 쪽에서 함
	UTexture2D* Take(ACharacter& Character, const FRootAppearance& Appearance);

private:
	UPointLightComponent* CreateLight(FName Name);
	void Aim(const ACharacter& Character);

	UPROPERTY()
	TObjectPtr<USceneCaptureComponent2D> Camera;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> KeyLight;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> FillLight;
};
