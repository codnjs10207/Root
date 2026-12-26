#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/RootInteractable.h"
#include "RootPlayerStatue.generated.h"

class APlayerController;
class UMaterialInterface;
class UPoseableMeshComponent;
class USpotLightComponent;
class UStaticMeshComponent;

// 박물관의 유물을 모두 전시하면 광장에 세워지는 주인공의 동상. 그때까지는 보이지 않음
UCLASS()
class ROOT_API ARootPlayerStatue : public AActor, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootPlayerStatue();

	virtual bool CanInteract(const APawn* Interactor) const override { return IsMuseumComplete(); }
	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Museum")
	TObjectPtr<UStaticMeshComponent> Plinth;

	// 주인공의 몸을 그대로 옮겨 온 부분
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Museum")
	TObjectPtr<UPoseableMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Museum")
	TObjectPtr<UStaticMeshComponent> HeadDecor;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Museum")
	TObjectPtr<UStaticMeshComponent> BackDecor;

	// 밤에 받침대 앞의 양쪽에서 동상을 올려 비추는 빛
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Museum")
	TArray<TObjectPtr<USpotLightComponent>> NightLights;

	UPROPERTY(EditAnywhere, Category = "Museum")
	TObjectPtr<UMaterialInterface> StatueMaterial;

	// 주인공의 키에 곱하는 크기
	UPROPERTY(EditAnywhere, Category = "Museum", meta = (ClampMin = "0.5"))
	float BodyScale = 1.8f;

private:
	bool IsMuseumComplete() const;
	void UpdateStatue();

	UFUNCTION()
	void HandleNightChanged(bool bNewNight);
	void CopyDecor(UStaticMeshComponent& Decor, const UStaticMeshComponent* Source);

	TWeakObjectPtr<APlayerController> Model;
};
