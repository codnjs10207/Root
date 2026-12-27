#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootTitleSecrets.generated.h"

class UAnimSequenceBase;
class UPointLightComponent;
class URootEmitterComponent;
class URootShootingStarComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;

// 타이틀 화면의 비행선, 구름, 오두막, 하늘을 누르면 나오는 이스터에그. 거신이 타이틀 동안만 만들고,
// 액터의 위치와 회전은 타이틀 카메라와 같음
UCLASS(NotPlaceable, Transient)
class ROOT_API ARootTitleSecrets : public AActor
{
	GENERATED_BODY()

public:
	ARootTitleSecrets();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	// 비행선에서 하늘 등이 떠오름. 쉬지 않고 이어서 부르면 부를 때마다 더 많이 나옴
	void ReleaseLanterns(const FVector& ShipLocation);

	// 메뉴 오른쪽 아래의 구름을 눌렀으면 그 구름에서 펫이 고개를 내밀었다가 숨음
	void TouchCloud(const FVector& Direction);

	// 오두막에 불이 켜지고 굴뚝에서 연기가 나옴
	void LightCabin();

	// 하늘에서 별똥별이 잠깐 쏟아짐
	void DropStars();

protected:
	UPROPERTY(VisibleAnywhere, Category = "Title")
	TArray<TObjectPtr<UStaticMeshComponent>> Lanterns;

	UPROPERTY(VisibleAnywhere, Category = "Title")
	TObjectPtr<USkeletalMeshComponent> Pet;

	// 펫의 몸을 가리는 구름
	UPROPERTY(VisibleAnywhere, Category = "Title")
	TArray<TObjectPtr<UStaticMeshComponent>> Clouds;

	// 그늘진 펫을 배경의 밝기에 맞춤
	UPROPERTY(VisibleAnywhere, Category = "Title")
	TObjectPtr<UPointLightComponent> PetLight;

	UPROPERTY(VisibleAnywhere, Category = "Title")
	TObjectPtr<UPointLightComponent> CabinLight;

	UPROPERTY(VisibleAnywhere, Category = "Title")
	TObjectPtr<URootEmitterComponent> CabinSmoke;

	UPROPERTY(VisibleAnywhere, Category = "Title")
	TObjectPtr<URootShootingStarComponent> Stars;

	// 별똥별이 지나간 자리에 남는 별가루
	UPROPERTY(VisibleAnywhere, Category = "Title")
	TObjectPtr<URootShootingStarComponent> StarDust;

	// 타이틀 화면은 낮이라 오두막의 밤 불빛보다 훨씬 밝아야 보임
	UPROPERTY(EditDefaultsOnly, Category = "Title", meta = (ClampMin = "0"))
	float CabinLightIntensity = 40000.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Title")
	FLinearColor CloudColor = FLinearColor(0.50f, 0.60f, 0.72f);

	UPROPERTY(EditDefaultsOnly, Category = "Title", meta = (ClampMin = "0", ClampMax = "1"))
	float CloudOpacity = 0.9f;

	UPROPERTY(EditDefaultsOnly, Category = "Title")
	FLinearColor StarColor = FLinearColor(0.30f, 0.65f, 1.0f);

	UPROPERTY(EditDefaultsOnly, Category = "Title", meta = (ClampMin = "0"))
	float StarGlow = 5.0f;

private:
	// 등 하나가 떠오르는 모양
	struct FLantern
	{
		// 떠오르기 시작한 뒤의 시간. 아직 기다리는 중이면 음수
		float Age = 0.0f;

		// 나온 자리. 비행선에서 옆으로 벌어진 거리와, 1초에 옆과 위로 가는 거리
		FVector Start = FVector::ZeroVector;
		double Side = 0.0;
		double Drift = 0.0;
		double Rise = 0.0;
		double Scale = 1.0;
		float Phase = 0.0f;
		bool bFlying = false;
	};

	struct FStarDust
	{
		int32 StarIndex = 0;

		// 별이 이만큼 지나갔을 때 그 자리에서 나옴
		float Progress = 0.0f;
		double Offset = 0.0;
		double Size = 0.0;
		float Life = 1.0f;
		float Phase = 0.0f;
	};

	void UpdateLanterns(float DeltaSeconds);
	void UpdatePet();
	void UpdateCabin();
	void PrepareStarDust();
	void UpdateStars();

	TArray<USceneComponent*> GetWarmParts() const;
	void FinishWarmUp();

	UPROPERTY()
	TObjectPtr<UAnimSequenceBase> PetAnimation;

	// Lanterns와 같은 순서
	TArray<FLantern> LanternPaths;
	TArray<FStarDust> Dusts;

	// 이어서 부른 횟수와, 마지막으로 부른 뒤의 시간(초)
	int32 LanternCombo = 0;
	float LanternRest = 0.0f;

	// 미리 그려 두는 남은 프레임 수
	int32 WarmFrames = 0;

	// 시작한 뒤의 시간(초). 음수면 나와 있지 않음
	float PetElapsed = -1.0f;
	float CabinElapsed = -1.0f;
	float StarElapsed = -1.0f;
};
