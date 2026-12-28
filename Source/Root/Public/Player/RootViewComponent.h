#pragma once

#include "Components/ActorComponent.h"
#include "Components/SkinnedMeshComponent.h"
#include "CoreMinimal.h"
#include "RootViewComponent.generated.h"

class ARootCharacter;
class UAnimSequence;
class UCameraComponent;
class UPoseableMeshComponent;
class USkeletalMeshComponent;
class USpringArmComponent;
class UStaticMesh;
class UStaticMeshComponent;
class URootWeaponData;
struct FRootAttackMotion;

// 1인칭 손동작. 순서는 RootViewComponent.cpp의 이름 표와 같아야 함
enum class ERootHandClip : uint8
{
	Hold,
	Gun,
	Rest,
	Slash,
	Smash,
	Thrust,
	Shoot,
	Punch,
	Water,
	Plant,
	Harvest,
	PickUp,
	Treat,
	Drink,
	Guard,
	Arm,
	Count
};

// 몸에 붙은 물건 하나와, 그것을 1인칭 손에 똑같이 들려 준 것
USTRUCT()
struct FRootHandItem
{
	GENERATED_BODY()

	TWeakObjectPtr<UStaticMeshComponent> Source;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Copy;
};

// 1인칭과 3인칭을 오가는 카메라와, 1인칭에서만 보이는 두 손
// 원래의 몸은 1인칭 화면에서만 숨고 그림자는 남음. 사진 모드나 거울처럼 다른 카메라로 보면 원래의 몸이 보임
UCLASS(ClassGroup = (Root))
class ROOT_API URootViewComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootViewComponent();

	// Player의 화면을 Target의 카메라로 옮김. 1인칭이면 머리 속을 지나지 않도록 밝아지며 바로 바뀜
	static void ChangeView(APlayerController& Player, AActor& Target, float Duration);

	// 1인칭이거나 1인칭으로 들어가는 중이면 true
	bool IsFirstPerson() const { return bFirstPerson; }

	// 고른 시점은 설정에 저장되어 모든 세이브가 함께 씀
	void Toggle();

	// 춤처럼 온몸이 보여야 하는 동안 3인칭으로 보여 줌
	void ShowWholeBody(bool bShow);

	// 3인칭 카메라가 도는 중심을 올리거나 내림
	void SetCameraHeight(double Height);

	// 눈의 위치와 보는 방향. 1인칭일 때 겨누는 데 씀
	FVector GetEyeLocation() const;
	FVector GetEyeDirection() const;

	// 눈에서 보는 쪽(X), 오른쪽(Y), 위(Z)로 떨어진 자리
	FVector GetPointFromEye(const FVector& Offset) const;

	// 몸에 붙은 물건을 1인칭 손에 똑같이 들려 준 것. 아직 없으면 nullptr
	const UStaticMeshComponent* FindHandCopy(const UStaticMeshComponent& Source) const;

	// 사진 모드를 1인칭에서 열 때, 주인공이 보이게 뒤로 물러난 자리
	FVector FindOutsideLocation(const FRotator& Rotation) const;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

	// 3인칭과 1인칭 사이를 오가는 시간
	UPROPERTY(EditDefaultsOnly, Category = "View", meta = (ClampMin = "0.01", Units = "s"))
	float BlendTime = 0.28f;

	// 손이 벽을 뚫지 않게 카메라 쪽으로 줄여 그리는 비율. 화면에 보이는 크기는 그대로임
	UPROPERTY(EditDefaultsOnly, Category = "View", meta = (ClampMin = "0.1", ClampMax = "1"))
	float HandDepthScale = 0.45f;

private:
	struct FHandPose
	{
		TArray<FTransform> Bones;
	};

	ARootCharacter& GetCharacter() const;
	void CreateHands();

	void UpdateView(float DeltaTime);
	void SetFirstPerson(bool bNewFirstPerson);

	// 카메라가 머리에 닿을 만큼 가까우면 원래 몸을 숨기고 1인칭 손을 보여 줌
	void ShowHands(bool bShow);
	void HideBody(bool bHide);
	FVector FindEyeOffset() const;

	void UpdateHands(float DeltaTime);
	void UpdateWeapon(float DeltaTime);
	void UpdateSway(float DeltaTime);
	void SyncItems();
	void SyncItem(FRootHandItem& Item, bool bWeapon) const;
	void ReturnEmitters(const FRootHandItem& Item) const;

	// 지금 할 손동작과 그 동작 안의 시각(0에서 1)
	ERootHandClip ChooseClip(float& OutTime) const;
	ERootHandClip ChooseAttackClip() const;
	void SamplePose(ERootHandClip Clip, float Time, FHandPose& OutPose) const;
	void ApplyPose(float DeltaTime);

	void HandleAttackStarted(const FRootAttackMotion& Motion);

	UPROPERTY()
	TArray<TObjectPtr<UAnimSequence>> Clips;

	UPROPERTY(Transient)
	TObjectPtr<USpringArmComponent> SpringArm;

	UPROPERTY(Transient)
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> Body;

	UPROPERTY(Transient)
	TObjectPtr<UPoseableMeshComponent> Hands;

	UPROPERTY(Transient)
	TArray<FRootHandItem> Items;

	// 3인칭 카메라의 원래 값
	float DefaultLength = 0.0f;
	FVector DefaultOffset = FVector::ZeroVector;
	bool bDefaultLag = false;
	EVisibilityBasedAnimTickOption DefaultTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPose;
	double CameraHeight = 0.0;

	bool bFirstPerson = false;
	bool bWholeBody = false;
	bool bHandsShown = false;
	bool bBodyHidden = false;
	bool bStarted = false;

	// 0이면 3인칭, 1이면 1인칭
	float ViewAlpha = 0.0f;
	FVector EyeOffset = FVector::ZeroVector;

	// 손을 움직이는 뼈의 번호와, 스켈레톤에서의 번호
	TArray<int32> HandBones;
	TArray<int32> SkeletonBones;

	FHandPose ShownPose;
	FHandPose PreviousPose;
	ERootHandClip ShownClip = ERootHandClip::Count;
	int32 ShownAttack = 0;
	float ClipBlend = 1.0f;
	float ClipBlendTime = 0.15f;

	// 공격을 시작한 뒤의 시간. 휘두르는 시간을 넘으면 공격하지 않는 것
	float AttackTime = 0.0f;
	float AttackHitDelay = 0.0f;
	float AttackDuration = 0.0f;
	int32 AttackCount = 0;

	// 손에 들려 준 무기. 바꿀 때는 손을 내렸다가 새 무기를 들고 올라옴
	UPROPERTY(Transient)
	TObjectPtr<const URootWeaponData> ShownWeapon;

	// 0이면 손을 들고 있고 1이면 화면 아래로 내림
	float Lowering = 1.0f;

	FVector2D Sway = FVector2D::ZeroVector;
	FRotator LastView = FRotator::ZeroRotator;
	float StepPhase = 0.0f;
	float StepAlpha = 0.0f;
	float FallOffset = 0.0f;
};
