#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootIntroStage.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UPointLightComponent;
class USkeletalMeshComponent;
class USpotLightComponent;
class UStaticMeshComponent;
class URootEmitterComponent;

// 인트로의 실내 세트. 거신의 몸속 통로와 비행선 짐칸을 나란히 세움
// 자리는 모두 세트의 원점이 기준이고, 앞이 +X, 오른쪽이 +Y
UCLASS(NotPlaceable, Transient)
class ROOT_API ARootIntroStage : public AActor
{
	GENERATED_BODY()

public:
	ARootIntroStage();

	// 짐칸의 바닥 가운데. 통로에서 충분히 떨어져 있어 서로 보이지 않음
	static const FVector HoldLocation;

	// 거미가 갉는 동력선의 자리
	static const FVector BiteLocation;

	void ShowVein(bool bShow);
	void ShowHold(bool bShow);

	// 빛이 동력선을 따라 앞으로 달려감
	void UpdateVein(float Time);

	// 거미가 갉다가 불꽃이 튀고, 깜빡이다가 붉게 바뀜
	void UpdateBite(float Time, float DeltaSeconds);

	// 짐칸에서 깨어나는 주인공의 얼굴에 비치는 눈빛
	void SetWakeLight(float Glow);

private:

	UInstancedStaticMeshComponent* AddPieces(const TCHAR* Name, const TCHAR* Path, USceneComponent& Parent);
	UStaticMeshComponent* AddPart(const TCHAR* Name, const TCHAR* Path, USceneComponent& Parent, const FVector& Location,
		double Yaw = 0.0, double Scale = 1.0);
	UPointLightComponent* AddLight(const FString& Name, USceneComponent& Parent, const FVector& Location, const FLinearColor& Color,
		float Candelas, float Radius, bool bShadows = false);

	void BuildVein();
	void BuildBite();
	void BuildHold();

	UPROPERTY()
	TObjectPtr<USceneComponent> VeinRoot;

	UPROPERTY()
	TObjectPtr<USceneComponent> BiteRoot;

	UPROPERTY()
	TObjectPtr<USceneComponent> HoldRoot;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Tubes;

	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> TubeLights;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> PowerBox;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Cable;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> BrokenCable;

	UPROPERTY()
	TObjectPtr<USkeletalMeshComponent> Spider;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> CableLight;

	UPROPERTY()
	TObjectPtr<URootEmitterComponent> Sparks;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> SparkLight;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> WakeLight;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> GlowMaterial;

	// 불꽃을 다시 튀길 때까지 남은 시간
	float SparkDelay = 0.0f;
};
