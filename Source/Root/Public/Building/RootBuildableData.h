#pragma once

#include "CoreMinimal.h"
#include "Core/RootDataAsset.h"
#include "Inventory/RootInventoryComponent.h"
#include "Templates/SubclassOf.h"
#include "RootBuildableData.generated.h"

class ARootBuilding;
class USoundBase;
class UStaticMesh;
class UTexture2D;

// 놓을 수 있는 곳
UENUM(BlueprintType)
enum class ERootPlacement : uint8
{
	Outdoor,
	Indoor,
	Anywhere,

	// 집 안의 벽에 걺. 메시는 벽에 닿는 면의 가운데가 원점이고 +X가 방 안쪽
	Wall
};

// 집 안 전체에 바르는 것
UENUM(BlueprintType)
enum class ERootRoomSurface : uint8
{
	None,
	Wallpaper,
	Flooring
};

// 시간과 날씨에 따라 가구가 달라지는 방식
UENUM(BlueprintType)
enum class ERootFurnitureReaction : uint8
{
	None,

	// 불빛과 빛나는 곳이 밤에만 켜짐
	NightLight,

	// 유리가 낮과 밤에 따라 달라지고 추운 날에는 김이 서림. 머티리얼에 Day와 Frost 파라미터가 있어야 함
	Window,

	// 밤이면 NightMesh로 바뀜
	Bloom
};

// 건축 메뉴에 나오는 건물이나 상점에서 사는 가구 하나의 고정 정보
UCLASS(BlueprintType)
class ROOT_API URootBuildableData : public URootDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Building")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Building")
	TSubclassOf<ARootBuilding> BuildingClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Building")
	TArray<FRootItemStack> Cost;

	// 가방에 있어야 지을 수 있는 도면. 지어도 사라지지 않음. 비워 두면 처음부터 지을 수 있음
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Building")
	TObjectPtr<URootItemData> RequiredBlueprint;

	// 차지하는 칸 수. X가 건물의 앞뒤 방향
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Building")
	FIntPoint SizeInTiles = FIntPoint(1, 1);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Building")
	ERootPlacement Placement = ERootPlacement::Outdoor;

	// 상점에서 사는 값. 0보다 크면 재료 대신 산 개수만큼 놓을 수 있고, 철거하면 다시 가진 것이 됨
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Furniture", meta = (ClampMin = "0"))
	int32 BuyPrice = 0;

	// 상점에서 팔지 않고 주민에게 받는 가구
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Furniture")
	bool bGift = false;

	// 상점 목록에서 묶어 보여 줄 이름 (예: 찻집풍). 비워 두면 놓는 곳에 따라 묶음
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Furniture")
	FText Category;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Furniture", meta = (MultiLine = "true"))
	FText Description;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Furniture")
	TObjectPtr<UTexture2D> Icon;

	// BuildingClass가 RootFurniture일 때의 모습
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Furniture")
	TObjectPtr<UStaticMesh> Mesh;

	// 글자가 새겨진 가구만 채움. 영어로 플레이할 때 Mesh와 Icon 대신 씀. 크기와 충돌은 Mesh와 같아야 함
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "English")
	TObjectPtr<UStaticMesh> EnglishMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "English")
	TObjectPtr<UTexture2D> EnglishIcon;

	// 액자(RootPhotoFrame)에 거는 사진의 가로세로. 비율이 다른 사진은 가운데만 보임
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Photo Frame", meta = (Units = "cm"))
	FVector2D PictureSize = FVector2D::ZeroVector;

	// 0보다 크면 이 색의 불을 켬 (예: 스탠드, 모닥불)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Furniture", meta = (ClampMin = "0"))
	float LightIntensity = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Furniture", meta = (EditCondition = "LightIntensity > 0"))
	FLinearColor LightColor = FLinearColor(1.0f, 0.62f, 0.25f);

	// 바닥에서 불까지의 높이
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Furniture", meta = (Units = "cm", EditCondition = "LightIntensity > 0"))
	float LightHeight = 100.0f;

	// 양탄자처럼 밟고 지나가는 것
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Furniture")
	bool bWalkable = false;

	// 놓을 때 차지하는 가로세로. 0이면 메시의 크기만큼 차지함. 나무는 가지 밑에 다른 것을 놓을 수 있게 줄기 둘레만 적음
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Furniture", meta = (Units = "cm"))
	FVector2D FootprintSize = FVector2D::ZeroVector;

	// 풍차의 날개처럼 앞을 보고 도는 부분. 비워 두면 움직이지 않음
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Furniture")
	TObjectPtr<UStaticMesh> SpinMesh;

	// 도는 부분의 축이 있는 자리
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Furniture", meta = (Units = "cm"))
	FVector SpinLocation = FVector::ZeroVector;

	// 체크하면 회전목마처럼 세로축을 따라 천천히 돎
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Furniture")
	bool bSpinAroundUp = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reaction")
	ERootFurnitureReaction Reaction = ERootFurnitureReaction::None;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reaction", meta = (EditCondition = "Reaction == ERootFurnitureReaction::Bloom"))
	TObjectPtr<UStaticMesh> NightMesh;

	// 앉는 면의 가운데. 앉으면 가구의 앞을 봄. 높이가 0이면 앉을 수 없음
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Seat", meta = (Units = "cm"))
	FVector SeatLocation = FVector::ZeroVector;

	// 앉으면 들리는 곡
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Seat")
	TObjectPtr<USoundBase> SeatMusic;

	// None이 아니면 놓는 대신 집 안 전체에 바름
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Surface")
	ERootRoomSurface Surface = ERootRoomSurface::None;

	// 가로세로 200cm마다 되풀이되는 무늬
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Surface", meta = (EditCondition = "Surface != ERootRoomSurface::None"))
	TObjectPtr<UTexture2D> SurfaceTexture;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Surface", meta = (ClampMin = "0", ClampMax = "1", EditCondition = "Surface != ERootRoomSurface::None"))
	float SurfaceRoughness = 0.8f;

	// 지금 언어에 맞는 모습과 아이콘
	UStaticMesh* GetMesh() const;
	UTexture2D* GetIcon() const;

	bool IsFurniture() const { return BuyPrice > 0 || bGift; }
	bool HasOwnFootprint() const { return FootprintSize.X > 0.0 && FootprintSize.Y > 0.0; }
	bool IsWallItem() const { return Placement == ERootPlacement::Wall; }
};
