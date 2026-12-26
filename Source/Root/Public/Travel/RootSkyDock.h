#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/RootInteractable.h"
#include "Inventory/RootInventoryComponent.h"
#include "RootSkyDock.generated.h"

class ARootPlayerState;
class UMaterialInterface;
class UBoxComponent;
class URootMapMarkerComponent;
class URootMenuWidget;
class UStaticMesh;
class UStaticMeshComponent;

// 하늘선으로 오갈 수 있는 곳
UENUM(BlueprintType)
enum class ERootSkyPlace : uint8
{
	Farm UMETA(DisplayName = "거신의 머리 농장"),
	Plaza UMETA(DisplayName = "중앙 관제소 광장")
};

// 하늘선의 크기 하나
USTRUCT(BlueprintType)
struct FRootSkyshipStage
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Skyship")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Skyship")
	TObjectPtr<UStaticMesh> Mesh;

	// 이 단계로 만드는 데 드는 재료와 코인
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skyship")
	TArray<FRootItemStack> Cost;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skyship", meta = (ClampMin = "0"))
	int32 Coins = 0;

	// 그날 처음 하늘길을 건널 때 구름에서 건져 올리는 화물의 묶음 수
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skyship", meta = (ClampMin = "0"))
	int32 CargoCount = 0;
};

// 나만의 하늘선이 묶여 있는 선착장. 농장에서는 하늘선을 만들고, 만든 뒤에는 항해 지도를 엶
// +X가 섬 안쪽이고, 도착한 사람은 그 앞에 섬
UCLASS()
class ROOT_API ARootSkyDock : public AActor, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootSkyDock();

	virtual void Tick(float DeltaSeconds) override;
	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

	// 아직 불러오지 않은 맵에 있으면 nullptr
	static ARootSkyDock* Find(const UWorld* World, ERootSkyPlace Place);

	ERootSkyPlace GetPlace() const { return Place; }

	// 도착한 사람과 따라다니는 펫을 선착장 앞에 세움
	void Receive(APawn& Visitor) const;

	// 다음에 만들 단계. 모두 만들었으면 nullptr
	const FRootSkyshipStage* GetNextStage() const;

	// 박물관의 유물이 충분히 모이면 하늘선을 황금색으로 칠할 수 있음
	bool CanPaintGold() const;

	// 하늘선이 없는 사람을 태워 주는 관제소의 배가 와 있는지. 광장에서는 늘 돌아갈 수 있음
	bool HasFerry() const;
	static FText GetFerryName();

	// 만든 하늘선이 없으면 빈 이름
	FText GetShipName() const;
	void OpenBuildMenu(APawn* Interactor);

	// 단계에 맞춰 그날의 첫 항해에서 화물을 건짐. 얻은 것이 없으면 빈 문장
	FText CollectCargo(ARootPlayerState& Traveler) const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditAnywhere, Category = "Dock")
	ERootSkyPlace Place = ERootSkyPlace::Farm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dock")
	TObjectPtr<UStaticMeshComponent> Pier;

	// 부두 끝에 떠 있는 하늘선
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dock")
	TObjectPtr<UStaticMeshComponent> Ship;

	// 계단과 부두의 어디에 서 있어도 반응하도록 넓게 잡은 자리
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dock")
	TObjectPtr<UBoxComponent> Trigger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Map")
	TObjectPtr<URootMapMarkerComponent> MapMarker;

	UPROPERTY(EditAnywhere, Category = "Dock")
	TArray<FRootSkyshipStage> Stages;

	// 황금색으로 칠했을 때 메시의 재질 칸 이름마다 바꿔 끼우는 재질. 없는 칸은 그대로 둠
	UPROPERTY(EditAnywhere, Category = "Dock")
	TMap<FName, TObjectPtr<UMaterialInterface>> GoldMaterials;

	// 구름에서 건져 올릴 수 있는 화물
	UPROPERTY(EditAnywhere, Category = "Dock")
	TArray<FRootItemStack> Cargo;

private:
	void BuildMenu(URootMenuWidget& Menu, APawn& Interactor);
	bool CanBuild(const ARootPlayerState& Builder) const;
	void Build(APawn& Interactor);
	void UpdateShip();

	FVector ShipLocation = FVector::ZeroVector;
	float SwayTime = 0.0f;
};
