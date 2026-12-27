#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootWeatherEffect.generated.h"

class URootWeatherParticleComponent;

// 카메라를 따라다니며 주변에 입자를 뿌리는 날씨 효과의 기반
UCLASS(Abstract)
class ROOT_API ARootWeatherEffect : public AActor
{
	GENERATED_BODY()

public:
	ARootWeatherEffect();

	virtual void Tick(float DeltaTime) override;

	// 사진 모드에서는 게임이 멈춘 동안에도 움직이고, 밤인지는 고른 시각을 따름
	void EnterPhoto(bool bNight);
	void LeavePhoto();

	// 카메라 둘레 대신 Center의 둘레에 Spread배로 넓게 뿌림. Center가 없으면 다시 카메라를 따라다님
	void SetPhotoArea(const TOptional<FVector>& Center, double Spread);

protected:
	virtual void BeginPlay() override;

	// 던전처럼 지붕이 있는 곳에서는 날씨가 보이지 않음
	bool IsUnderRoof() const { return bUnderRoof; }

	bool IsInPhoto() const { return bInPhoto; }
	bool IsNightShown() const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Particle")
	TObjectPtr<USceneComponent> SceneRoot;

	// 눈꽃, 빗줄기처럼 날씨를 대표하는 입자
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Particle")
	TObjectPtr<URootWeatherParticleComponent> Particles;

	// 분위기를 더하는 작은 입자. 쓰지 않으면 Count를 0으로 둠
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Particle")
	TObjectPtr<URootWeatherParticleComponent> DetailParticles;

private:
	bool HasRoofAbove(const FVector& Location) const;

	bool bUnderRoof = false;
	bool bInPhoto = false;
	bool bPhotoNight = false;
	TOptional<FVector> PhotoCenter;
};
