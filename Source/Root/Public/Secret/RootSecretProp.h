#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootSecretProp.generated.h"

class UStaticMeshComponent;

// 숨은 이야기를 본 뒤부터 보이는 물건 (예: 벨의 찻집에 놓인 찻값)
UCLASS()
class ROOT_API ARootSecretProp : public AActor
{
	GENERATED_BODY()

public:
	ARootSecretProp();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Secret")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, Category = "Secret")
	FName RequiredSecret;

private:
	void UpdatePresence();

	FTimerHandle PresenceTimerHandle;
};
