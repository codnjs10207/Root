#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Interaction/RootInteractable.h"
#include "TimerManager.h"
#include "RootPet.generated.h"

class UPointLightComponent;
class URootItemData;
class URootMenuWidget;
class URootPetElementData;
class URootWeatherData;
class UStaticMeshComponent;

// 펫 하나의 저장용 상태
USTRUCT()
struct FRootPetState
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<URootPetElementData> Element;

	UPROPERTY()
	TObjectPtr<URootPetElementData> FeedingElement;

	UPROPERTY()
	int32 FeedCount = 0;

	UPROPERTY()
	bool bFollowing = false;

	UPROPERTY()
	FTransform Transform;
};

// 메카 펫. 광물을 먹이면 속성이 바뀌고, 속성에 따라 농장과 던전에서 일함
UCLASS()
class ROOT_API ARootPet : public ACharacter, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootPet();

	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

	FRootPetState GetState() const;
	void RestoreState(const FRootPetState& State);

	// 곁으로 불러 따라오게 함
	void CallTo(const APawn* Caller);

	// 자동화 시설에 공급하는 전력. 따라다니는 동안에는 0
	float GetPowerOutput() const;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pet")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pet")
	TObjectPtr<UStaticMeshComponent> LaserBeam;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pet")
	TObjectPtr<UPointLightComponent> Lamp;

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

private:
	void BuildMenu(URootMenuWidget& Menu, const APawn* Interactor);
	URootPetElementData* FindElementForFood(const URootItemData* Food) const;
	void Feed(URootItemData* Food, const APawn* Feeder);

	// 속성이나 날씨가 바뀔 때 색, 조명, 속도, 작업 간격을 다시 맞춤
	void ApplyElement();
	float GetBoost() const;

	void UpdateFollow();
	void Work();
	void Smelt() const;
	void FireLaser();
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
	bool bFollowing = false;

	FTimerHandle FollowTimerHandle;
	FTimerHandle WorkTimerHandle;
	FTimerHandle LaserTimerHandle;
};
