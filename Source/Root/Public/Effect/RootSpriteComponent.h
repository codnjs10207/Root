#pragma once

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "RootSpriteComponent.generated.h"

class UMaterialInterface;

enum class ERootSprite : uint8
{
	// 8x8장짜리 움직이는 연기, 먼지, 불
	Smoke,
	Dust,
	Fire,

	// 빛나는 그림. 섬광, 부드러운 빛, 퍼지는 고리
	Flash,
	Glow,
	Shock,

	// 달궈졌다 식는 쇳조각의 가느다란 빛
	Spark,

	// 뒤의 화면을 일그러뜨리는 압력
	Warp,

	// 낮과 밤, 던전에서 같은 밝기로 보이는 빛
	SteadyFlash,
	SteadyGlow,
	SteadyShock,
	Count
};

// 한 번에 터져 나오는 그림 한 겹. 길이는 cm, 시간은 초
struct FRootSpriteLayer
{
	ERootSprite Sprite = ERootSprite::Glow;
	int32 Count = 1;

	// 나오는 자리와 방향. 액터를 기준으로 하고, Cone은 방향에서 벗어나는 가장 큰 각도
	FVector Origin = FVector::ZeroVector;
	FVector Direction = FVector::UpVector;
	float Cone = 0.0f;

	// Origin에서 떨어져 시작하는 가장 먼 거리
	float Scatter = 0.0f;

	// true면 Direction 대신 바닥을 따라 사방으로 고르게 퍼짐
	bool bOutward = false;

	FVector2f Speed = FVector2f::ZeroVector;
	FVector2f Life = FVector2f(0.5f);

	// 그림의 폭. 살아 있는 동안 Grow의 X배에서 Y배로 바뀜
	FVector2f Size = FVector2f(10.0f);
	FVector2f Grow = FVector2f(1.0f);

	// 공기의 저항(1초에 줄어드는 비율)과 무게. 무게가 음수면 떠오름
	float Drag = 0.0f;
	float Gravity = 0.0f;

	// 0보다 크면 속도에 이 시간을 곱한 길이로 늘어남
	float StretchTime = 0.0f;

	// 떠다니며 좌우로 흔들리는 거리
	float Drift = 0.0f;

	FLinearColor Color = FLinearColor::White;

	// 연기는 불투명도, 빛은 밝기. 살아 있는 동안 (1 - 나이)의 FadePower 제곱으로 옅어짐
	float Strength = 1.0f;
	float FadePower = 1.0f;

	// 달궈진 정도(0에서 1). 식으면서 하양, 주황, 빨강으로 바뀜
	float Heat = 0.0f;
	float Cooling = 1.0f;

	float Delay = 0.0f;

	// 0보다 크면 한꺼번에 터지지 않고 이 시간에 걸쳐 하나씩 나옴
	float EmitTime = 0.0f;
	bool bBounce = false;
	bool bTwinkle = false;

	// 카메라를 보지 않고 바닥에 눕힘
	bool bFlat = false;
};

// 카메라를 보는 그림을 한꺼번에 뿜는 컴포넌트. 다 사라지면 스스로 멈춤
UCLASS()
class ROOT_API URootSpriteComponent : public UInstancedStaticMeshComponent
{
	GENERATED_BODY()

public:
	URootSpriteComponent();

	// 등록한 뒤 한 번 부름. FloorHeight는 튀는 조각이 닿는 바닥의 높이
	void Burst(const FRootSpriteLayer& NewLayer, float FloorHeight);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	struct FSprite
	{
		FVector Location = FVector::ZeroVector;
		FVector Velocity = FVector::ZeroVector;
		float Life = 0.0f;
		float Size = 0.0f;
		float Roll = 0.0f;
		float Spin = 0.0f;
		float Seed = 0.0f;
		float Delay = 0.0f;
	};

	FSprite MakeSprite(int32 Index) const;
	void Move(FSprite& Sprite, float DeltaTime) const;
	FTransform FaceCamera(const FSprite& Sprite, float Age, const FVector& Eye) const;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInterface>> SpriteMaterials;

	FRootSpriteLayer Layer;
	TArray<FSprite> Sprites;
	TArray<FTransform> Transforms;
	float Floor = 0.0f;
	float ElapsedTime = 0.0f;
};
