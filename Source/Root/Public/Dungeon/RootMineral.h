#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Inventory/RootInventoryComponent.h"
#include "RootMineral.generated.h"

class URootHealthComponent;
class URootWeatherData;
class UStaticMeshComponent;

// 때려서 캐는 광석. 부서지면 아이템을 떨어뜨리고 다음 날 아침에 다시 생김
UCLASS()
class ROOT_API ARootMineral : public AActor
{
	GENERATED_BODY()

public:
	ARootMineral();

	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	bool IsMined() const { return bMined || !bPresent; }

	// 던전이 그날 놓을 광석을 고름. false면 다음에 다시 고를 때까지 보이지 않음
	void SetPresent(bool bNewPresent);
	bool CanAppearIn(const URootWeatherData* Weather) const { return !RequiredWeather || RequiredWeather == Weather; }

	// 캐면 나오는 첫 번째 아이템. 정해지지 않았으면 nullptr
	const URootItemData* GetMainDrop() const { return Drops.IsEmpty() ? nullptr : Drops[0].Item.Get(); }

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
	void HandleDepleted(AController* Miner);
	void SetMined(bool bNewMined);

	UFUNCTION()
	void HandleWeatherChanged(URootWeatherData* NewWeather);

	bool bMined = false;
	bool bPresent = true;
};
