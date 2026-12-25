#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootLandingScene.generated.h"

class ACharacter;
class ARootAirship;
class ARootPlayerController;
class UCameraComponent;
class URootCaptionWidget;
class URootWeatherParticleComponent;
class UStaticMeshComponent;

// 프롤로그 뒤에 나오는 장면. 비행선에서 뛰어내려 농장에 착륙하기까지를 네 컷으로 보여 줌
UCLASS(NotPlaceable, Transient)
class ROOT_API ARootLandingScene : public AActor
{
	GENERATED_BODY()

public:
	ARootLandingScene();

	virtual void Tick(float DeltaSeconds) override;

	// 지금 서 있는 자리를 착륙할 자리로 삼아 장면을 시작
	void Start(ARootPlayerController& Viewer);

private:
	enum class EShot : uint8
	{
		// 비행선이 구름 바다를 건너옴
		Voyage,

		// 널빤지 끝에서 거신을 내려다봄
		Edge,

		// 뛰어내림
		Fall,

		// 착륙. 비행선은 떠남
		Landed
	};

	void BeginShot(EShot NewShot);
	void NextShot();
	void PlaceCamera(const FVector& Location, const FVector& Target, float FieldOfView);

	// 카메라와 캐릭터 사이가 막히지 않는 방향을 고름
	float FindClearYaw(const FVector& Focus) const;

	// 남은 컷을 건너뛰고 착륙한 자리에서 시작
	void Skip();
	void Finish();

	UPROPERTY()
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Board;

	// 떨어지는 동안 위로 스쳐 가는 바람
	UPROPERTY()
	TObjectPtr<URootWeatherParticleComponent> Wind;

	UPROPERTY(Transient)
	TObjectPtr<ARootAirship> Airship;

	UPROPERTY(Transient)
	TObjectPtr<ARootPlayerController> PlayerController;

	UPROPERTY(Transient)
	TObjectPtr<ACharacter> Character;

	UPROPERTY(Transient)
	TObjectPtr<URootCaptionWidget> CaptionWidget;

	FTransform LandingTransform;
	float LandedYaw = 0.0f;
	EShot Shot = EShot::Voyage;
	float ShotTime = 0.0f;
};
