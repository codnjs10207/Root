#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Player/RootPlayerBody.h"
#include "RootIntroScene.generated.h"

class ACharacter;
class ARootAirship;
class ARootCloudSea;
class ARootIntroStage;
class ARootPlayerController;
class ARootTitan;
class ARootWeatherSky;
class UAnimSequenceBase;
class UAudioComponent;
class UCameraComponent;
class UDirectionalLightComponent;
class UMaterialInstanceDynamic;
class URootIntroWidget;
class URootWeatherParticleComponent;
class USkeletalMeshComponent;
class USoundWave;
class UStaticMeshComponent;
struct FRootSceneSky;

// 새로 시작할 때 나오는 장면. 거신들이 걷던 때부터 주인공이 농장에 내려서기까지를 열세 컷으로 보여 줌
// 앞의 컷은 농장에서 멀리 떨어진 구름 위에 세트를 세워 찍고, 뱃전에서 뛰어내리는 컷부터는 진짜 농장에서 찍음
UCLASS(NotPlaceable, Transient)
class ROOT_API ARootIntroScene : public AActor
{
	GENERATED_BODY()

public:
	ARootIntroScene();

	virtual void Tick(float DeltaSeconds) override;

	// 지금 서 있는 자리를 착륙할 자리로 삼아 장면을 시작
	void Start(ARootPlayerController& Viewer);

private:
	// RootIntroScene.cpp의 RootCuts와 같은 순서
	enum class ECut : uint8
	{
		Walk,
		Face,
		Vein,
		Bite,
		Darken,
		LastEyes,
		Years,
		Wake,
		Arrive,
		Edge,
		Fall,
		Land,
		Title,
		Count
	};

	void BeginCut(ECut NewCut);
	void UpdateCut(float DeltaSeconds);
	void UpdateFade();
	void UpdateCaption();

	void UpdateWalk();
	void UpdateFace();
	void UpdateDarken();
	void UpdateLastEyes();
	void UpdateYears();
	void UpdateWake();
	void UpdateArrive();
	void UpdateEdge();
	void UpdateFall(float DeltaSeconds);
	void UpdateLand();
	void UpdateTitle();

	// 거신 Index를 세트 위의 Start에서 Yaw 쪽으로 걸어가게 함. Phase는 먼저 걷기 시작한 시간(초)
	// bInPlace면 자리는 그대로 두고 몸만 흔들림
	void WalkTitan(int32 Index, const FVector& Start, double Yaw, double Phase, double Stride = 1.0, bool bInPlace = false);
	void ShowTitans(int32 Count);

	// ToSun은 해가 있는 쪽. 세트에서는 왼쪽이 +Y
	void ShowSky(const FVector& ToSun, FRootSceneSky SceneSky);

	// 세트의 자리(m)를 월드의 자리(cm)로 바꿈. 자리는 앞이 +X, 왼쪽이 +Y, 위가 +Z
	FVector ToWorld(const FVector& Meters) const;

	// Location과 Target은 월드의 자리(cm), Lens는 가로 36mm 필름의 초점 거리(mm)
	void PlaceCamera(const FVector& Location, const FVector& Target, float Lens);

	// 초점이 맞는 거리(cm)와 조리개. 거리가 0이면 모두 또렷함
	void SetFocus(float Distance, float Aperture);

	void PlaceHero(const FVector& Feet, double Yaw, double Pitch = 0.0);

	// 눈에 보이는 몸에만 자세를 입힘. nullptr이면 원래 움직임으로 돌아감
	void PoseHero(UAnimSequenceBase* Animation);
	void SetHeroEyes(float Glow);

	// 따라다니는 펫이 카메라 앞을 막지 않게 함
	void ShowPets(bool bShow);

	// 착지하는 컷에서 화면 왼쪽을 가리는 충전 침대와 그 밑의 널판을 숨김
	void ShowBeds(bool bShow);

	void PlaceAirship(const FVector& Location, const FRotator& Rotation);

	// 카메라와 캐릭터 사이가 막히지 않는 방향을 고름
	double FindClearYaw() const;

	// 화면이 어두워진 뒤에 장면을 끝냄. 남은 컷이 있으면 건너뜀
	void Leave();
	void Finish();

	UPROPERTY()
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY()
	TObjectPtr<UDirectionalLightComponent> FillLight;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Board;

	// 떨어지는 동안 위로 스쳐 가는 바람
	UPROPERTY()
	TObjectPtr<URootWeatherParticleComponent> Wind;

	UPROPERTY()
	TObjectPtr<USoundWave> Music;

	UPROPERTY()
	TObjectPtr<USoundWave> Sound;

	UPROPERTY()
	TObjectPtr<UAnimSequenceBase> WakeAnimation;

	UPROPERTY()
	TObjectPtr<UAnimSequenceBase> JumpAnimation;

	UPROPERTY()
	TObjectPtr<UAnimSequenceBase> FallAnimation;

	UPROPERTY()
	TObjectPtr<UAnimSequenceBase> LandAnimation;

	UPROPERTY()
	TObjectPtr<UAnimSequenceBase> StandAnimation;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ARootTitan>> Titans;

	UPROPERTY(Transient)
	TObjectPtr<ARootCloudSea> Clouds;

	UPROPERTY(Transient)
	TObjectPtr<ARootIntroStage> Stage;

	UPROPERTY(Transient)
	TObjectPtr<ARootWeatherSky> Sky;

	UPROPERTY(Transient)
	TObjectPtr<ARootAirship> Airship;

	UPROPERTY(Transient)
	TObjectPtr<ARootPlayerController> PlayerController;

	UPROPERTY(Transient)
	TObjectPtr<ACharacter> Character;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> Body;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> ShownAnimation;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BodyMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> MusicPlayer;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> SoundPlayer;

	UPROPERTY(Transient)
	TObjectPtr<URootIntroWidget> Widget;

	RootPlayerBody::FHiddenItems HeldItems;
	FTransform LandingTransform;
	double LandedYaw = 0.0;

	// 장면이 끝난 뒤 되돌려 놓을 눈빛
	FLinearColor HeroEyeColor = FLinearColor::White;
	float HeroEyeTint = 0.0f;

	// 구름 위의 세트가 옮겨 간 거리. 세월이 흐르는 컷에서 구름이 빠르게 지나가게 함
	FVector StageDrift = FVector::ZeroVector;

	ECut Cut = ECut::Walk;
	float CutTime = 0.0f;

	// 준비가 끝나기를 기다린 프레임 수. 다 기다리면 장면과 음악이 함께 시작됨
	int32 WarmFrames = 0;
	bool bPlaying = false;
	bool bLeaving = false;
};
