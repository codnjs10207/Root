#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootTitan.generated.h"

class UCameraComponent;
class UMaterialInterface;
class USpotLightComponent;
class UStaticMeshComponent;
enum class ERootFace : uint8;

// 농장을 머리에 이고 있는 거신. 맵의 원점(농장 바닥의 가운데)에 놓고, 얼굴이 +X를 봄
// 평소에는 눈이 꺼져 있다가 동력선을 모두 복구하면 켜짐
UCLASS()
class ROOT_API ARootTitan : public AActor
{
	GENERATED_BODY()

public:
	ARootTitan();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	// 얼굴을 비추는 엔딩 카메라를 처음 자리에서부터 움직임
	void StartEndingShot();

	// 타이틀 화면에서 거신을 천천히 비춤
	void StartTitleShot();
	void StopTitleShot();

	// 이야기하는 동안 얼굴을 비추고, 표정이 바뀔 때마다 눈을 한 번 깜빡임
	void StartTalk();
	void SetTalkFace(ERootFace NewFace);
	void EndTalk();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Titan")
	TObjectPtr<UStaticMeshComponent> Head;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Titan")
	TObjectPtr<UStaticMeshComponent> Body;

	// 귀 위의 안테나
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Titan")
	TArray<TObjectPtr<UStaticMeshComponent>> Antennas;

	// 빛나는 눈알
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Titan")
	TArray<TObjectPtr<UStaticMeshComponent>> EyeLights;

	// 빛나는 눈 위에 검은색으로 보이는 눈웃음
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Titan")
	TArray<TObjectPtr<UStaticMeshComponent>> EyeSmiles;

	// 해를 등진 얼굴을 앞에서 비스듬히 비추는 따뜻한 빛
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Titan")
	TObjectPtr<USpotLightComponent> FaceLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Titan")
	TObjectPtr<UCameraComponent> EndingCamera;

	// 더 밝으면 하얗게 떠서 하늘색이 보이지 않음
	UPROPERTY(EditAnywhere, Category = "Titan")
	FLinearColor EyeColor = FLinearColor(0.004f, 0.075f, 0.12f);

	// 엔딩 장면이 시작되고 눈이 켜지기까지 걸리는 시간(초). 앞의 1초쯤은 화면이 밝아지는 중
	UPROPERTY(EditAnywhere, Category = "Titan", meta = (ClampMin = "0.0"))
	float WakeDelay = 3.2f;

	UPROPERTY(EditAnywhere, Category = "Titan", meta = (ClampMin = "0.1"))
	float EndingShotTime = 10.0f;

	// 엔딩 카메라가 움직이는 자리. 거신의 위치가 기준
	UPROPERTY(EditAnywhere, Category = "Titan")
	FVector EndingShotStart = FVector(17000.0, -5500.0, -1800.0);

	UPROPERTY(EditAnywhere, Category = "Titan")
	FVector EndingShotEnd = FVector(15600.0, -3200.0, -2300.0);

	// 엔딩 카메라가 바라보는 지점
	UPROPERTY(EditAnywhere, Category = "Titan")
	FVector EndingShotTarget = FVector(0.0, 0.0, -3300.0);

	// 이야기할 때의 카메라. 대화 창이 화면 아래쪽을 가려서 얼굴이 위쪽에 오게 봄
	UPROPERTY(EditAnywhere, Category = "Titan")
	FVector TalkShotLocation = FVector(15200.0, -2300.0, -3000.0);

	UPROPERTY(EditAnywhere, Category = "Titan")
	FVector TalkShotTarget = FVector(0.0, 0.0, -4600.0);

	// 타이틀 카메라의 자리와 바라보는 지점. 메뉴가 왼쪽에 있어 거신이 화면 오른쪽에 오게 함
	UPROPERTY(EditAnywhere, Category = "Titan")
	FVector TitleShotLocation = FVector(21700.0, 10100.0, -900.0);

	UPROPERTY(EditAnywhere, Category = "Titan")
	FVector TitleShotTarget = FVector(-1270.0, 2720.0, -2700.0);

private:
	void MoveTitleCamera();

	// Openness가 0이면 꺼진 눈, 1이면 그 표정대로 뜬 눈. 그 사이에서는 위아래로 눌린 모양으로 켜짐
	void SetEyes(float Openness, ERootFace Face);
	void UpdateTalk();
	void MoveEndingCamera(float Alpha);

	UFUNCTION()
	void HandlePowerRestored(FName PowerId);

	bool bPowered = false;
	bool bTitleShot = false;
	bool bTalking = false;
	float ShotElapsed = 0.0f;

	// 표정이 바뀌거나 눈을 깜빡이기 시작한 뒤의 시간(초)
	float BlinkElapsed = 0.0f;
	ERootFace TalkFace;
	ERootFace LastFace;
};
