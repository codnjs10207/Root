#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Inventory/RootInventoryComponent.h"
#include "RootMineral.generated.h"

class URootHealthComponent;
class URootItemData;
class URootMineralBreakData;
class URootWeatherData;
class UStaticMeshComponent;

// 때려서 캐는 광석. 부서지면 아이템을 떨어뜨리고 다음 날 아침에 다시 생김
UCLASS()
class ROOT_API ARootMineral : public AActor
{
	GENERATED_BODY()

public:
	ARootMineral();

	// 게임 중에 광석 하나를 새로 놓음. Stack의 아이템에 맞는 모습이 됨
	static ARootMineral* SpawnAt(UWorld* World, const FRootItemStack& Stack, const FTransform& Transform);

	// 다 캐서 아이템을 떨어뜨린 뒤 호출
	FSimpleMulticastDelegate OnMined;

	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	bool IsMined() const { return bMined || !bPresent; }
	bool NeedsLaser() const { return bRequiresLaser; }

	// 던전이 그날 놓을 광석을 고름. false면 다음에 다시 고를 때까지 보이지 않음
	void SetPresent(bool bNewPresent);
	bool CanAppearIn(const URootWeatherData* Weather) const { return !RequiredWeather || RequiredWeather == Weather; }

	// 아이템 하나만 나오는 희귀한 광맥으로 바꿈. 채광 보너스를 받지 않음
	void MakeRare(URootItemData& Item);

	// 캐면 나오는 첫 번째 아이템. 정해지지 않았으면 nullptr
	const URootItemData* GetMainDrop() const { return Drops.IsEmpty() ? nullptr : Drops[0].Item.Get(); }

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mineral")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mineral")
	TObjectPtr<URootHealthComponent> Health;

	UPROPERTY(EditAnywhere, Category = "Mineral")
	TArray<FRootItemStack> Drops;

	// 체크하면 레이저 펫만 캘 수 있음
	UPROPERTY(EditAnywhere, Category = "Mineral")
	bool bRequiresLaser = false;

	// 플레이어가 광석을 캤을 때 얻는 경험치
	UPROPERTY(EditAnywhere, Category = "Mineral", meta = (ClampMin = "0"))
	int32 Experience = 8;

	// 이 날씨인 날에만 나타남 (예: 한파의 얼음 결정). 비워 두면 항상 있음
	UPROPERTY(EditAnywhere, Category = "Mineral")
	TObjectPtr<URootWeatherData> RequiredWeather;

private:
	// 떨어뜨리는 첫 번째 아이템과 남은 내구도에 맞는 모습으로 표시
	void ApplyMesh();

	// 정해지지 않았으면 nullptr
	const URootMineralBreakData* GetBreakData() const;

	// 지금 내구도에서 보일 금 간 모습의 번호. 멀쩡하면 INDEX_NONE
	int32 GetCrackStage() const;

	// Causer의 반대쪽으로 흔들리고, Causer 쪽으로 조각이 튐
	void ShowHit(const AActor* Causer);
	void StopShake();

	void HandleDepleted(AController* Miner);
	void SetMined(bool bNewMined);

	UFUNCTION()
	void HandleWeatherChanged(URootWeatherData* NewWeather);

	bool bMined = false;
	bool bPresent = true;
	bool bRare = false;

	// 다 캔 자리에 부스러기가 남아 있음
	bool bShowRubble = false;

	int32 CrackStage = INDEX_NONE;

	// 마지막으로 맞은 쪽. 부서질 때 조각이 튀는 방향에 사용
	FVector HitDirection = FVector::ForwardVector;
	FQuat RestRotation = FQuat::Identity;

	// 0보다 작으면 흔들리지 않는 중
	float ShakeTime = -1.0f;
};
