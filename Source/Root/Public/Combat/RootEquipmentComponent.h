#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RootEquipmentComponent.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class USkeletalMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;
class URootWeaponData;
class URootWeaponTrail;
struct FRootAttackMotion;

// 플레이어가 고른 무기(팔에 찬 커터나 손에 쥔 무기)와 전자기 방패의 모습. 공격과 방어에 맞춰 효과를 보여 줌
UCLASS(ClassGroup = (Root))
class ROOT_API URootEquipmentComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootEquipmentComponent();

	// 지금 고른 무기의 모습으로 바꿈. 무기가 없으면 숨김
	void ShowWeapon(const URootWeaponData* NewWeapon);

	void SetEquipmentVisible(bool bVisible);

	// 손에 쥔 무기만 숨기거나 보여 줌. 팔에 찬 것은 그대로 둠
	void SetHeldVisible(bool bVisible);

	// 지금 눈에 보이는 무기. 숨겨 두었거나 무기가 없으면 nullptr
	const URootWeaponData* GetVisibleWeapon() const;
	const UStaticMeshComponent* GetHeldMesh() const { return Held; }

	// 아래팔을 뻗은 방향에서 Angle만큼 앞으로 세워 쥔 무기의 자리. hand_r 뼈를 기준으로 잼
	FTransform GetHoldTransform(float Angle) const;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, Category = "Mesh")
	TObjectPtr<UStaticMesh> CutterMesh;

	UPROPERTY(EditDefaultsOnly, Category = "Mesh")
	TObjectPtr<UStaticMesh> ShieldMesh;

	// 팔에 찬 커터를 휘두를 때의 플라즈마 궤적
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

	// 손목에서 손바닥 가운데까지의 거리. X는 손가락 쪽, Y는 앞쪽, Z는 몸 안쪽
	UPROPERTY(EditDefaultsOnly, Category = "Fit", meta = (Units = "cm"))
	FVector GripOffset = FVector(8.95f, -1.25f, 2.97f);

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

	// 손바닥의 위치와 방향을 구하고 빈 메시를 오른손에 붙임
	void CreateHeldMesh(USkeletalMeshComponent& Body);

	// 아래팔을 뻗은 방향에서 Angle만큼 앞으로 세워 쥠
	void SetHoldAngle(float Angle);

	void UpdateHold(float DeltaTime);
	void UpdateArc(float DeltaTime);

	UStaticMeshComponent* CreateMesh(UStaticMesh* Mesh, USceneComponent* Parent, FName Socket);
	UStaticMeshComponent* CreateEffect(UStaticMesh* Mesh, TObjectPtr<UMaterialInstanceDynamic>& OutMaterial);

	void HandleAttackStarted(const FRootAttackMotion& Motion);

	// 손에 쥐고 휘두르는 무기면 날이 지나가는 자리에 빛을 남김
	void StartTrail(const FRootAttackMotion& Motion);
	void HandleGuardChanged(bool bGuarding);

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Cutter;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Held;

	UPROPERTY(Transient)
	TObjectPtr<const URootWeaponData> Weapon;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Shield;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Arc;

	UPROPERTY(Transient)
	TObjectPtr<URootWeaponTrail> Trail;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Field;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> ArcMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> FieldMaterial;

	// 기본 자세의 손 뼈와, 메시 기준으로 본 손바닥의 위치, 손가락이 뻗은 쪽, 앞쪽
	FTransform HandReference;
	FVector GripLocation = FVector::ZeroVector;
	FVector GripAlong = FVector::ForwardVector;
	FVector GripForward = FVector::UpVector;

	float ArcTimeLeft = 0.0f;
	float SwingTimeLeft = 0.0f;

	// 공격하는 각도로 바뀐 정도. 0이면 평소, 1이면 공격
	float SwingAlpha = 0.0f;
	bool bFieldOpen = false;

	// 막이 펼쳐진 정도. 0이면 접힘, 1이면 다 펼쳐짐
	float FieldAlpha = 0.0f;
};
