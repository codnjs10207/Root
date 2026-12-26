#pragma once

#include "CoreMinimal.h"
#include "Festival/RootFestivalSpot.h"
#include "RootRaceTrack.generated.h"

class UStaticMesh;
class UStaticMeshComponent;

// 달리는 버릇. 모두 걸리는 시간의 평균은 같음
UENUM(BlueprintType)
enum class ERootRaceStyle : uint8
{
	Steady UMETA(DisplayName = "한결같이"),
	Bursts UMETA(DisplayName = "들쭉날쭉"),
	Early UMETA(DisplayName = "처음에 빠름"),
	Late UMETA(DisplayName = "끝에 빠름")
};

USTRUCT(BlueprintType)
struct FRootRacer
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Race")
	FText Name;

	UPROPERTY(EditAnywhere, Category = "Race")
	FText Description;

	// 앞이 +X인 메시
	UPROPERTY(EditAnywhere, Category = "Race")
	TObjectPtr<UStaticMesh> Mesh;

	// 등에 꽂힌 태엽 열쇠의 자리
	UPROPERTY(EditAnywhere, Category = "Race")
	FVector KeyOffset = FVector::ZeroVector;

	// 트랙 가운데에서 달리는 줄까지의 거리
	UPROPERTY(EditAnywhere, Category = "Race", meta = (Units = "cm"))
	float LaneRadius = 850.0f;

	UPROPERTY(EditAnywhere, Category = "Race")
	ERootRaceStyle Style = ERootRaceStyle::Steady;
};

// 태엽 경주. 출발선 옆에 놓고, 선수들은 분수 둘레를 한 바퀴 돎
UCLASS()
class ROOT_API ARootRaceTrack : public ARootFestivalSpot
{
	GENERATED_BODY()

public:
	ARootRaceTrack();

	virtual bool CanInteract(const APawn* Interactor) const override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void BuildMenu(URootMenuWidget& Menu, ARootCharacter& Visitor) override;

	UPROPERTY(EditAnywhere, Category = "Race")
	TArray<FRootRacer> Racers;

	UPROPERTY(EditAnywhere, Category = "Race")
	TObjectPtr<UStaticMesh> KeyMesh;

	// 이 액터에서 트랙의 가운데까지. 액터의 방향과 관계없이 맵의 X, Y, Z 방향으로 잼
	UPROPERTY(EditAnywhere, Category = "Race")
	FVector TrackOffset = FVector::ZeroVector;

	// 트랙의 가운데에서 본 출발선의 방향. 여기서부터 각도가 줄어드는 쪽으로 돎
	UPROPERTY(EditAnywhere, Category = "Race", meta = (Units = "deg"))
	float StartAngle = 0.0f;

	// 한 바퀴를 도는 데 걸리는 평균 시간
	UPROPERTY(EditAnywhere, Category = "Race", meta = (ClampMin = "5", Units = "s"))
	float LapTime = 24.0f;

	// 태엽을 완벽하게 감으면 빨라지는 만큼
	UPROPERTY(EditAnywhere, Category = "Race", meta = (ClampMin = "0", ClampMax = "0.5"))
	float WindBonus = 0.09f;

	// 1등부터 받는 코인
	UPROPERTY(EditAnywhere, Category = "Race")
	TArray<int32> RankCoins = {300, 150, 80, 40};

private:
	void WindUp(ARootCharacter& Visitor, int32 Index);
	void StartRace(ARootCharacter& Visitor, int32 Index, float WindQuality);
	void FinishRace();

	// Progress는 0이면 출발선, 1이면 한 바퀴를 돈 결승선
	void PlaceRacer(int32 Index, float Progress, float Hop);
	float GetProgress(int32 Index, float Time) const;
	TArray<int32> GetRanking() const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Bodies;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Keys;

	// 이번 경주에서 선수마다 결승선에 들어오는 시각
	TArray<float> FinishTimes;
	TWeakObjectPtr<ARootCharacter> Player;
	int32 Chosen = INDEX_NONE;
	float RaceTime = 0.0f;
	bool bRacing = false;
};
