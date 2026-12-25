#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RootAppearanceComponent.generated.h"

class USkeletalMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UTexture2D;

// 플레이어가 고른 모습. 값은 URootAppearanceComponent의 목록에서의 순서이며 0은 처음 모습
USTRUCT()
struct FRootAppearance
{
	GENERATED_BODY()

	UPROPERTY()
	int32 BodyColor = 0;

	UPROPERTY()
	int32 EyeColor = 0;

	UPROPERTY()
	int32 HeadDecor = 0;

	UPROPERTY()
	int32 BackDecor = 0;

	// 색상환에서 직접 고른, 화면에 보일 색. 알파가 0이면 쓰지 않고 위의 순서를 따름
	UPROPERTY()
	FColor CustomBodyColor = FColor(0, 0, 0, 0);

	UPROPERTY()
	FColor CustomEyeColor = FColor(0, 0, 0, 0);
};

USTRUCT()
struct FRootColorOption
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, Category = "Appearance")
	FText Name;

	UPROPERTY(EditDefaultsOnly, Category = "Appearance")
	FLinearColor Color = FLinearColor::White;

	// 0이면 칠, 1이면 금속처럼 보임
	UPROPERTY(EditDefaultsOnly, Category = "Appearance", meta = (ClampMin = "0", ClampMax = "1"))
	float Metallic = 0.0f;

	// 박물관에 이만큼 전시해야 고를 수 있음
	UPROPERTY(EditDefaultsOnly, Category = "Appearance", meta = (ClampMin = "0"))
	int32 RequiredExhibits = 0;
};

// Mesh가 비어 있으면 아무것도 달지 않음
USTRUCT()
struct FRootDecorOption
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, Category = "Appearance")
	FText Name;

	UPROPERTY(EditDefaultsOnly, Category = "Appearance")
	TObjectPtr<UStaticMesh> Mesh;

	UPROPERTY(EditDefaultsOnly, Category = "Appearance")
	TObjectPtr<UTexture2D> Icon;

	// 박물관에 이만큼 전시해야 고를 수 있음
	UPROPERTY(EditDefaultsOnly, Category = "Appearance", meta = (ClampMin = "0"))
	int32 RequiredExhibits = 0;
};

// 주인공의 몸 색, 눈빛 색, 머리 장식, 등 장식을 고른 대로 보여 줌
// 저장 파일에 순서로 남으므로 새 항목은 목록의 끝에 더할 것
UCLASS(ClassGroup = (Root))
class ROOT_API URootAppearanceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootAppearanceComponent();

	void Apply(const FRootAppearance& Appearance);

	// 크림색 몸판의 색. 몸 색은 여기에 곱해져 보임
	static FLinearColor GetBodyPlateColor() { return FLinearColor(0.72f, 0.60f, 0.46f); }

	// 지금 달고 있는 장식. 달지 않았으면 nullptr
	const UStaticMeshComponent* GetHeadDecor() const { return HeadDecor; }
	const UStaticMeshComponent* GetBackDecor() const { return BackDecor; }

	const TArray<FRootColorOption>& GetBodyColors() const { return BodyColors; }
	const TArray<FRootColorOption>& GetEyeColors() const { return EyeColors; }
	const TArray<FRootDecorOption>& GetHeadDecors() const { return HeadDecors; }
	const TArray<FRootDecorOption>& GetBackDecors() const { return BackDecors; }

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Appearance")
	TArray<FRootColorOption> BodyColors;

	UPROPERTY(EditDefaultsOnly, Category = "Appearance")
	TArray<FRootColorOption> EyeColors;

	UPROPERTY(EditDefaultsOnly, Category = "Appearance")
	TArray<FRootDecorOption> HeadDecors;

	UPROPERTY(EditDefaultsOnly, Category = "Appearance")
	TArray<FRootDecorOption> BackDecors;

private:
	// 처음 부를 때 몸의 뼈에 붙인 컴포넌트를 만듦
	void ShowDecor(TObjectPtr<UStaticMeshComponent>& Component, FName Bone, const TArray<FRootDecorOption>& Options, int32 Index);

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> HeadDecor;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> BackDecor;
};
