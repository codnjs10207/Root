#pragma once

#include "CoreMinimal.h"
#include "Festival/RootFestivalSpot.h"
#include "RootDanceFloor.generated.h"

class ARootResident;
class UAnimSequenceBase;

// 함께 춤추는 주민 두 명
USTRUCT(BlueprintType)
struct FRootDanceCouple
{
	GENERATED_BODY()

	UPROPERTY(EditInstanceOnly, Category = "Dance")
	TObjectPtr<ARootResident> First;

	UPROPERTY(EditInstanceOnly, Category = "Dance")
	TObjectPtr<ARootResident> Second;

	// 무도회장 가운데에서 두 사람이 도는 자리까지
	UPROPERTY(EditInstanceOnly, Category = "Dance")
	FVector2D Offset = FVector2D::ZeroVector;
};

// 별맞이 무도회의 바닥. 밤에 친한 주민과 춤을 추고, 짝이 있는 주민들도 돌며 춤춤
UCLASS()
class ROOT_API ARootDanceFloor : public ARootFestivalSpot
{
	GENERATED_BODY()

public:
	ARootDanceFloor();

	virtual bool CanInteract(const APawn* Interactor) const override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void BuildMenu(URootMenuWidget& Menu, ARootCharacter& Visitor) override;

	UPROPERTY(EditInstanceOnly, Category = "Dance")
	TArray<FRootDanceCouple> Couples;

	// 이 액터에서 무도회장 윗면의 가운데까지. 액터의 방향과 관계없이 맵의 X, Y, Z 방향으로 잼
	UPROPERTY(EditAnywhere, Category = "Dance")
	FVector FloorOffset = FVector::ZeroVector;

	// 플레이어가 춤추는 자리. 무도회장 가운데에서 잼
	UPROPERTY(EditAnywhere, Category = "Dance")
	FVector2D PlayerOffset = FVector2D::ZeroVector;

	// 두 손을 맞잡았을 때 두 사람 사이의 거리
	UPROPERTY(EditAnywhere, Category = "Dance", meta = (Units = "cm"))
	float CoupleDistance = 75.0f;

	UPROPERTY(EditAnywhere, Category = "Dance", meta = (ClampMin = "5", Units = "s"))
	float DanceTime = 20.0f;

	// 춤을 추려면 필요한 하트
	UPROPERTY(EditAnywhere, Category = "Dance", meta = (ClampMin = "0"))
	int32 RequiredHearts = 2;

	UPROPERTY(EditAnywhere, Category = "Dance", meta = (ClampMin = "0"))
	int32 BondPoints = 40;

	UPROPERTY(EditAnywhere, Category = "Dance")
	TObjectPtr<UAnimSequenceBase> PlayerAnimation;

private:
	FVector GetCenter(const FVector2D& Offset) const;

	// 두 사람을 Center를 사이에 두고 마주 세움. Speed가 0이면 바로 옮기고, 아니면 그 빠르기로 걸어 들어감
	void PlaceCouple(ACharacter& First, ACharacter& Second, const FVector& Center, float DeltaSeconds, float Speed) const;
	void UpdateCouples(float DeltaSeconds);

	void Invite(ARootCharacter& Visitor, ARootResident& Resident);

	// 화면이 어두운 동안 두 사람이 무도회장에서 마주 섬
	void MeetPartner(ARootCharacter& Visitor, ARootResident& Resident);
	void BeginDance(ARootCharacter& Visitor, ARootResident& Resident);
	void EndDance();
	void HoldPlayer(ARootCharacter& Visitor, bool bHold) const;

	TWeakObjectPtr<ARootCharacter> Player;
	TWeakObjectPtr<ARootResident> Partner;
	FTransform StandTransform;

	// 플레이어의 춤이 끝날 때까지 남은 시간
	float TimeLeft = 0.0f;

	// 돌고 있는 각도
	double Turn = 0.0;
};
