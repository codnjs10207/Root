#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RootEquipmentComponent.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class USkeletalMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;

// 플레이어가 팔에 찬 플라즈마 커터와 전자기 방패의 모습. 공격과 방어에 맞춰 효과를 보여 줌
UCLASS(ClassGroup = (Root))
class ROOT_API URootEquipmentComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootEquipmentComponent();

	// 지금 고른 무기의 모습으로 바꿈. 무기가 없으면 숨김
	void ShowWeapon(UStaticMesh* WeaponMesh);

	void SetEquipmentVisible(bool bVisible);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, Category = "Mesh")
	TObjectPtr<UStaticMesh> CutterMesh;

	UPROPERTY(EditDefaultsOnly, Category = "Mesh")
	TObjectPtr<UStaticMesh> ShieldMesh;

	// 커터를 휘두를 때의 플라즈마 궤적
	UPROPERTY(EditDefaultsOnly, Category = "Mesh")
	TObjectPtr<UStaticMesh> ArcMesh;

	// 방어하는 동안 앞에 펼쳐지는 막
	UPROPERTY(EditDefaultsOnly, Category = "Mesh")
	TObjectPtr<UStaticMesh> FieldMesh;

	UPROPERTY(EditDefaultsOnly, Category = "Mesh")
	TObjectPtr<UMaterialInterface> EquipmentMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Mesh")
	TObjectPtr<UMaterialInterface> EffectMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Fit", meta = (ClampMin = "0.1"))
	float CutterScale = 1.0f;

	// 아래팔의 중심선에서 바깥쪽으로 떨어진 거리
	UPROPERTY(EditDefaultsOnly, Category = "Fit", meta = (Units = "cm"))
	float CutterOffset = 0.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Fit", meta = (ClampMin = "0.1"))
	float ShieldScale = 0.85f;

	UPROPERTY(EditDefaultsOnly, Category = "Fit", meta = (Units = "cm"))
	float ShieldOffset = 5.5f;

	UPROPERTY(EditDefaultsOnly, Category = "Effect", meta = (ClampMin = "0.05", Units = "s"))
	float ArcDuration = 0.32f;

	UPROPERTY(EditDefaultsOnly, Category = "Effect")
	FLinearColor EffectColor = FLinearColor(0.08f, 0.45f, 1.0f);

private:
	UStaticMeshComponent* AttachToForearm(USkeletalMeshComponent& Body, UStaticMesh* Mesh, const TCHAR* Side, bool bFaceOutward,
		float AlongArm, float Offset, float Scale);
	UStaticMeshComponent* CreateMesh(UStaticMesh* Mesh, USceneComponent* Parent, FName Socket);
	UStaticMeshComponent* CreateEffect(UStaticMesh* Mesh, TObjectPtr<UMaterialInstanceDynamic>& OutMaterial);

	void HandleAttackStarted();
	void HandleGuardChanged(bool bGuarding);

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Cutter;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Shield;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Arc;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Field;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> ArcMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> FieldMaterial;

	float ArcTimeLeft = 0.0f;
	bool bFieldOpen = false;

	// 막이 펼쳐진 정도. 0이면 접힘, 1이면 다 펼쳐짐
	float FieldAlpha = 0.0f;
};
