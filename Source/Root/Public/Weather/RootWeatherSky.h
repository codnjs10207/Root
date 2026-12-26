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
	void UpdateFog(const URootWeatherData* Weather, float Night);

	void CreateStars();

	// 시각과 날씨로 하늘 전체를 다시 계산
	void UpdateSky();
	void UpdateSun(const URootWeatherData* Weather, float Night);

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

	UPROPERTY(Transient)
	TObjectPtr<AActor> EffectActor;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> StarMaterial;

	// 맵에 설정된 맑은 날의 값
	float ClearSunIntensity = 0.0f;
	FLinearColor ClearSunColor = FLinearColor::White;
	FRotator ClearSunRotation = FRotator::ZeroRotator;
	float ClearFogDensity = 0.0f;
	float ClearFogFalloff = 0.0f;
	FLinearColor ClearFogColor = FLinearColor::Black;
	bool bInDungeon = false;
	bool bIndoors = false;

	// 하늘을 마지막으로 계산한 분과 장면. 바뀔 때만 다시 계산
	int32 ShownMinute = INDEX_NONE;
	bool bShownScene = false;
};
