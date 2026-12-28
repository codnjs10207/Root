#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootWeatherSky.generated.h"

class AExponentialHeightFog;
class ALight;
class ASkyLight;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPostProcessComponent;
class URootWeatherData;

// 인트로의 컷마다 정해 주는 하늘
struct FRootSceneSky
{
	// 별을 놓을 가운데
	FVector Center = FVector::ZeroVector;

	// 해나 달이 있는 쪽
	FVector ToSun = FVector::UpVector;
	FLinearColor SunColor = FLinearColor::White;
	float SunIntensity = 0.0f;

	// 하늘의 꼭대기와 지평선, 해 둘레, 해, 지평선 아래의 색
	FLinearColor Zenith = FLinearColor::Black;
	FLinearColor Horizon = FLinearColor::Black;
	FLinearColor Halo = FLinearColor::Black;
	FLinearColor Disc = FLinearColor::Black;
	FLinearColor Ground = FLinearColor::Black;

	// 작을수록 지평선의 색이 낮게 깔림
	float HorizonPower = 0.5f;

	// 하늘이 물체를 비추는 정도
	float SkyLight = 0.8f;

	// 구름이 햇빛을 받은 쪽과 그늘진 쪽의 색
	FLinearColor CloudLight = FLinearColor::Black;
	FLinearColor CloudShade = FLinearColor::Black;

	// 물체가 하늘빛에 묻히기 시작하는 거리와, 그 뒤로 3분의 2가 묻히는 거리(m)
	float HazeStart = 0.0f;
	float HazeDistance = 9000.0f;

	// 별이 보이는 정도
	float Stars = 0.0f;
};

// 맵에 하나 놓으면 시각과 날씨에 맞춰 해와 달, 별, 안개, 화면 색을 바꿈
UCLASS()
class ROOT_API ARootWeatherSky : public AActor
{
	GENERATED_BODY()

public:
	ARootWeatherSky();

	// 던전에 들어가면 하늘의 안개를 걷고, 등불에 빛나는 던전 안개로 바꿈. FloorHeight는 던전 바닥의 높이
	void EnterDungeon(float FloorHeight);
	void LeaveDungeon();

	// 집 안에 있는 동안에는 밤에도 화면을 어둡게 하지 않음
	void SetIndoors(bool bNewIndoors);

	// 사진 모드에서 고른 시각과 날씨의 하늘을 보여 줌. 게임의 시각과 날씨는 바뀌지 않음
	void ShowPhotoSky(int32 Minute, URootWeatherData* Weather);
	void HidePhotoSky();

	// 게임의 시각, 날씨와 관계없이 장면이 정한 하늘을 보여 줌. 장면이 매 프레임 바꿔도 됨
	void ShowSceneSky(const FRootSceneSky& NewSky);
	void HideSceneSky();

	// 흐린 날씨의 밤이라 사진 모드에서만 달빛을 밝혀 두었는지
	bool IsPhotoLit() const;

	// 멀리서 찍을 때 농장이 안개에 묻히지 않도록, 찍는 거리(cm)만큼 안개를 옅게 함
	void SetPhotoDistance(double Distance);

	// 멀리서 볼 때 비와 눈이 Center 둘레의 넓은 곳에 내리게 함. Center가 없으면 카메라 둘레에만 내림
	void SetPhotoArea(const TOptional<FVector>& Center);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weather")
	TObjectPtr<UPostProcessComponent> PostProcess;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sky")
	TObjectPtr<UInstancedStaticMeshComponent> Stars;

	// 한낮에 해가 떠 있는 높이(도)
	UPROPERTY(EditAnywhere, Category = "Sky", meta = (ClampMin = "10", ClampMax = "90"))
	float NoonSunHeight = 58.0f;

	// 한밤에 달이 떠 있는 높이(도)
	UPROPERTY(EditAnywhere, Category = "Sky", meta = (ClampMin = "10", ClampMax = "90"))
	float MidnightMoonHeight = 48.0f;

	// 뜰 때부터 질 때까지 해와 달이 옆으로 도는 각도
	UPROPERTY(EditAnywhere, Category = "Sky", meta = (ClampMin = "0", ClampMax = "180"))
	float SkyTurnAngle = 150.0f;

	// 해가 뜨고 질 때의 빛깔. 대기가 더하는 붉은색에 조금 보태는 정도
	UPROPERTY(EditAnywhere, Category = "Sky")
	FLinearColor HorizonSunColor = FLinearColor(1.0f, 0.72f, 0.48f);

	UPROPERTY(EditAnywhere, Category = "Sky")
	FLinearColor MoonColor = FLinearColor(0.55f, 0.7f, 1.0f);

	// 맑은 낮의 햇빛을 1로 볼 때 달빛의 세기
	UPROPERTY(EditAnywhere, Category = "Sky", meta = (ClampMin = "0", ClampMax = "1"))
	float MoonBrightness = 0.14f;

	// 자동 노출이 밤을 낮처럼 밝히지 않도록 낮추는 정도
	UPROPERTY(EditAnywhere, Category = "Sky", meta = (ClampMin = "-5", ClampMax = "0"))
	float NightExposure = -0.8f;

	// 던전 바닥에서의 안개 농도. 위로 갈수록 옅어짐
	UPROPERTY(EditAnywhere, Category = "Dungeon", meta = (ClampMin = "0"))
	float DungeonFogDensity = 0.35f;

	// 높이에 따라 옅어지는 빠르기
	UPROPERTY(EditAnywhere, Category = "Dungeon", meta = (ClampMin = "0.001", ClampMax = "10"))
	float DungeonFogFalloff = 2.5f;

private:
	void FindSkyActors();

	// 태양과 하늘빛이 던전의 안개를 밝히지 않게 함
	void SetSkyLitFog(bool bSkyLit);

	// 던전에 있는 동안 바깥의 해와 하늘빛을 끔
	void SetOutdoorLightsVisible(bool bVisible);
	void UpdateFog(const URootWeatherData* Weather, float Night);

	void CreateStars();

	// 시각과 날씨로 하늘 전체를 다시 계산
	void UpdateSky();
	void UpdateSun(const URootWeatherData* Weather, float Night);
	void UpdateTint();

	// 장면의 하늘을 그리는 동안 맵의 하늘 구에 다른 재질을 입히고, 대기와 구름은 숨김
	void SetSceneDome(bool bShow);
	void UpdateSceneDome();

	// 사진 모드에서는 고른 것, 아니면 게임의 지금 값
	int32 GetSkyMinute() const;
	URootWeatherData* GetSkyWeather() const;

	void SetPhotoEffect(URootWeatherData* Weather, bool bNight);

	// 타이틀이나 엔딩처럼 이야기 장면을 보는 동안에는 맵에 놓은 해를 그대로 씀
	bool IsShowingScene() const;

	UFUNCTION()
	void HandleWeatherChanged(URootWeatherData* NewWeather);

	UPROPERTY(Transient)
	TObjectPtr<ALight> Sun;

	UPROPERTY(Transient)
	TObjectPtr<AExponentialHeightFog> Fog;

	UPROPERTY(Transient)
	TObjectPtr<ASkyLight> SkyLight;

	// 맵에 놓은 하늘 구와 원래의 재질
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> SkyDome;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> ClearDomeMaterial;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> SceneDomeBase;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> SceneDomeMaterial;

	UPROPERTY(Transient)
	TObjectPtr<AActor> EffectActor;

	// 게임과 다른 날씨를 고른 동안만 있는 효과. 그동안 EffectActor는 숨겨 둠
	UPROPERTY(Transient)
	TObjectPtr<AActor> PhotoEffectActor;

	UPROPERTY(Transient)
	TObjectPtr<URootWeatherData> PhotoWeather;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> StarMaterial;

	// 맵에 설정된 맑은 날의 값
	float ClearSunIntensity = 0.0f;
	FLinearColor ClearSunColor = FLinearColor::White;
	FRotator ClearSunRotation = FRotator::ZeroRotator;
	float ClearFogDensity = 0.0f;
	float ClearFogFalloff = 0.0f;
	FLinearColor ClearFogColor = FLinearColor::Black;
	TOptional<FRootSceneSky> SceneSky;
	float ClearSkyLightIntensity = 0.0f;
	float ClearFogStart = 0.0f;
	float ClearFogCutoff = 0.0f;
	FLinearColor ClearFogSunColor = FLinearColor::Black;
	float ClearFogSunExponent = 0.0f;

	TOptional<FVector> PhotoCenter;
	int32 PhotoMinute = 0;
	float PhotoFogScale = 1.0f;
	bool bPhotoSky = false;
	bool bInDungeon = false;
	bool bIndoors = false;

	// 하늘을 마지막으로 계산한 분과 장면. 바뀔 때만 다시 계산
	int32 ShownMinute = INDEX_NONE;
	bool bShownScene = false;
};
