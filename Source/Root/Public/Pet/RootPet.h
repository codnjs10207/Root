#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Interaction/RootInteractable.h"
#include "TimerManager.h"
#include "RootPet.generated.h"

class ARootEnemy;
class UMaterialInterface;
class UPointLightComponent;
class URootEmitterComponent;
class URootItemData;
class URootMapMarkerComponent;
class URootMenuWidget;
class URootPetElementData;
class URootWeatherData;
class UStaticMeshComponent;
class UTexture2D;

// 펫 하나의 저장용 상태
USTRUCT()
struct FRootPetState
{
	GENERATED_BODY()

	// 이름을 저장하지 않던 때의 저장에서는 비어 있음
	UPROPERTY()
	FText PetName;

	UPROPERTY()
	TObjectPtr<URootPetElementData> Element;

	UPROPERTY()
	TObjectPtr<URootPetElementData> FeedingElement;

	UPROPERTY()
	int32 FeedCount = 0;

	UPROPERTY()
	bool bFollowing = false;

	// 끄고 켜기가 없던 때의 저장에서는 켜져 있음
	UPROPERTY()
	bool bSmelting = true;

	UPROPERTY()
	bool bDyed = false;

	UPROPERTY()
	FLinearColor DyeColor = FLinearColor::White;

	UPROPERTY()
	FTransform Transform;

	// 물건을 물어다 준 마지막 날
	UPROPERTY()
	int32 LastGiftDay = 0;
};

// 메카 펫. 광물을 먹이면 속성이 바뀌고, 속성에 따라 농장과 던전에서 일함
UCLASS()
class ROOT_API ARootPet : public ACharacter, public IRootInteractable
{
	GENERATED_BODY()

public:
	// 함께 데리고 다닐 수 있는 펫의 수
	static constexpr int32 MaxFollowing = 3;

	ARootPet();

	// 게임 모드에 지정된 펫을 새로 만듦. 알에서 깨어날 때와 저장을 불러올 때 씀
	// 따라다니는 펫이 광석에서 더 찾아낸 광물의 수. 광석을 캘 때마다 확률로 정함
	static int32 RollExtraOre(const UWorld* World);

	static ARootPet* SpawnHatched(UWorld* World, URootPetElementData* HatchElement, const FTransform& Transform);

	static TArray<ARootPet*> GetFollowing(const UWorld* World);

	// 함께 다니는 펫의 수에 따른 한 마리의 공격력 비율. 혼자면 1
	static float GetCompanionDamageScale(int32 FollowingCount);

	const FText& GetPetName() const { return PetName; }

	// 비어 있거나 그대로인 이름이면 바꾸지 않음
	void GiveName(const FString& NewName);

	// 갓 태어났을 때 호출. 다른 창이 닫혀 있으면 곧 이름 짓는 창을 띄움
	void AskNameSoon();

	// 액자에 넣는 얼굴 그림
	UTexture2D* GetIcon() const;

	// 속성이 없으면 nullptr
	URootPetElementData* GetElement() const { return Element; }
	bool IsFollowing() const { return bFollowing; }

	virtual void Tick(float DeltaSeconds) override;
	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

	FRootPetState GetState() const;
	void RestoreState(const FRootPetState& State);

	// 이미 MaxFollowing만큼 데리고 다니면 false
	bool TryFollow();

	// 곁으로 불러 따라오게 함
	void CallTo(const APawn* Caller);

	// 따라오지 않고 지금 자리에 머물게 함
	void Stay() { SetFollowing(false); }

	// 자동화 시설에 공급하는 전력. 따라다니는 동안에는 0
	float GetPowerOutput() const;

	// 곁에 있는 펫을 따뜻하게 하는지 확인
	bool IsWarming(const AActor& Target) const;

	// 따라다니는 얼음 펭귄이 곁에서 열기를 막아 주는지 확인
	static bool IsCooled(const AActor& Target);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pet")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pet")
	TObjectPtr<UStaticMeshComponent> LaserBeam;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pet")
	TObjectPtr<UPointLightComponent> Lamp;

	// 화로를 품은 펫의 굴뚝에서 나는 연기
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pet")
	TObjectPtr<URootEmitterComponent> Smoke;

	// 밭으로 뿜는 물줄기
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pet")
	TObjectPtr<URootEmitterComponent> Spray;

	// 머리 위에서 찾은 것을 가리키는 나침반 바늘
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pet")
	TObjectPtr<UStaticMeshComponent> Needle;

	UPROPERTY(EditDefaultsOnly, Category = "Pet")
	TObjectPtr<UMaterialInterface> LaserMaterial;

	// 아직 속성이 없는 펫의 얼굴
	UPROPERTY(EditDefaultsOnly, Category = "Pet")
	TObjectPtr<UTexture2D> PlainIcon;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Map")
	TObjectPtr<URootMapMarkerComponent> MapMarker;

	UPROPERTY(EditAnywhere, Category = "Pet")
	FText PetName;

	// 진화할 수 있는 속성 목록
	UPROPERTY(EditDefaultsOnly, Category = "Pet")
	TArray<TObjectPtr<URootPetElementData>> Elements;

	// 진화하기까지 같은 속성의 먹이를 먹여야 하는 횟수
	UPROPERTY(EditDefaultsOnly, Category = "Pet", meta = (ClampMin = "1"))
	int32 FeedCountToEvolve = 3;

	UPROPERTY(EditDefaultsOnly, Category = "Pet")
	FLinearColor NeutralColor = FLinearColor(0.4f, 0.4f, 0.42f);

	UPROPERTY(EditDefaultsOnly, Category = "Pet", meta = (ClampMin = "0", Units = "cm/s"))
	float WalkSpeed = 450.0f;

	// 능력이 미치는 거리
	UPROPERTY(EditDefaultsOnly, Category = "Pet", meta = (ClampMin = "0", Units = "cm"))
	float WorkRadius = 700.0f;

	// 따라다니는 펫이 가까운 적을 공격하는 간격과 피해. 속성과 관계없이 같음
	UPROPERTY(EditDefaultsOnly, Category = "Combat", meta = (ClampMin = "0.2", Units = "s"))
	float AttackInterval = 1.6f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat", meta = (ClampMin = "0"))
	float AttackDamage = 6.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat", meta = (ClampMin = "0", Units = "cm"))
	float AttackRange = 600.0f;

private:
	void BuildMenu(URootMenuWidget& Menu, const APawn* Interactor);
	URootPetElementData* FindElementForFood(const URootItemData* Food) const;
	void AddDyeEntries(URootMenuWidget& Menu, const APawn* Interactor);
	void Dye(const URootItemData* DyeItem, const APawn* Painter);
	void Feed(URootItemData* Food, const APawn* Feeder);

	// 속성이나 날씨가 바뀔 때 색, 조명, 속도, 작업 간격을 다시 맞춤
	void ApplyElement();
	void ApplyElementMesh();

	// 뼈대가 다른 펫의 동작을 직접 고름
	void UpdateAnimation(float DeltaSeconds);
	void PlayWorkAnimation();
	void TurnTo(const FVector& Location);
	float GetBoost() const;

	// 날씨가 좋으면 빨라지고, 추위에 얼면 느려짐
	float GetSpeedScale() const;
	bool IsFreezing() const;
	void UpdateFreezing();

	// 처음으로 여러 마리가 함께 다니게 되면 공격력이 나뉜다는 안내를 띄움
	void SetFollowing(bool bNewFollowing);

	void UpdateFollow();

	// Target의 뒤, 옆, 앞에서 벽에 막히지 않은 자리로 소리 없이 옮김
	void AppearNear(const APawn& Target);
	void Attack();
	bool HasClearShot(const AActor& Target) const;
	ARootEnemy* FindNearestEnemy(float Range) const;
	void StrikeEnemy(ARootEnemy& Enemy, float Damage);
	void Work();
	void Smelt() const;
	void FireLaser();
	void WaterTile();
	void StopSpray();
	void ShieldCrops();
	void BringGift();

	// 가까운 보물 상자나 알을 찾고, 새로 찾았으면 알려 줌
	void FindTreasure();
	void UpdateNeedle(float DeltaSeconds);

	// 뇌우에 과충전된 전기 펫이 가까운 적을 감전시킴
	void ShockEnemy();
	void ShowBeamTo(const FVector& Location);
	void HideLaser();
	APawn* GetPlayerPawn() const;

	UFUNCTION()
	void HandleWeatherChanged(URootWeatherData* NewWeather);

	// 무속성이면 nullptr
	UPROPERTY(Transient)
	TObjectPtr<URootPetElementData> Element;

	// 지금 먹이고 있는 속성과 먹인 횟수
	UPROPERTY(Transient)
	TObjectPtr<URootPetElementData> FeedingElement;

	int32 FeedCount = 0;
	int32 LastGiftDay = 0;
	bool bFollowing = false;

	// 화염 펫이 가방의 고철을 주괴로 녹일지. 돌보기 메뉴에서 바꿈
	bool bSmelting = true;
	bool bFrozen = false;

	bool bDyed = false;
	FLinearColor DyeColor = FLinearColor::White;

	// 나침반이 가리키는 것
	TWeakObjectPtr<AActor> Treasure;

	// WorkAnimation이 끝날 때까지 남은 시간
	float WorkAnimationTime = 0.0f;

	FTimerHandle SprayTimerHandle;
	FTimerHandle FollowTimerHandle;
	FTimerHandle AttackTimerHandle;
	FTimerHandle WorkTimerHandle;
	FTimerHandle LaserTimerHandle;
	FTimerHandle EvolveTimerHandle;
	FTimerHandle NameTimerHandle;
};
