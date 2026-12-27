#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Festival/RootFestival.h"
#include "Inventory/RootInventoryComponent.h"
#include "Quest/RootQuestData.h"
#include "RootResidentData.generated.h"

class UAnimSequenceBase;
class URootBuildableData;
class URootWeatherData;
class USkeletalMesh;
class USoundBase;
class UTexture2D;

// 얼굴 그림 한 장(가로 4칸, 세로 2칸)에 놓인 순서
UENUM(BlueprintType)
enum class ERootFace : uint8
{
	Normal UMETA(DisplayName = "보통"),
	Smile UMETA(DisplayName = "웃음"),
	Surprise UMETA(DisplayName = "놀람"),
	Sad UMETA(DisplayName = "슬픔"),
	Sulky UMETA(DisplayName = "삐짐"),
	Shy UMETA(DisplayName = "부끄러움"),
	Think UMETA(DisplayName = "생각"),
	Sleepy UMETA(DisplayName = "졸림")
};

// 선물을 받은 주민의 마음
UENUM(BlueprintType)
enum class ERootGiftTaste : uint8
{
	Love UMETA(DisplayName = "아주 좋아함"),
	Like UMETA(DisplayName = "좋아함"),
	Normal UMETA(DisplayName = "보통"),
	Dislike UMETA(DisplayName = "싫어함")
};

UENUM(BlueprintType)
enum class ERootTalkTime : uint8
{
	Any UMETA(DisplayName = "언제나"),
	Morning UMETA(DisplayName = "아침 (5시~11시)"),
	Afternoon UMETA(DisplayName = "낮 (11시~17시)"),
	Evening UMETA(DisplayName = "저녁 (17시~21시)"),
	Night UMETA(DisplayName = "밤 (21시~5시)")
};

// 이야기 도중에 플레이어가 고르는 대답 하나
USTRUCT(BlueprintType)
struct FRootTalkChoice
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Talk")
	FText Text;

	// 고르면 오르는 호감도. 음수면 내려감
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Talk")
	int32 Points = 0;

	// 고른 뒤 주민이 하는 말. 비워 두면 바로 다음 말로 넘어감
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Talk", meta = (MultiLine = "true"))
	FText Reply;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Talk")
	ERootFace ReplyFace = ERootFace::Normal;
};

// 말풍선 하나에 담기는 말
USTRUCT(BlueprintType)
struct FRootTalkLine
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Talk", meta = (MultiLine = "true"))
	FText Text;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Talk")
	ERootFace Face = ERootFace::Normal;

	// 체크하면 얼굴과 이름 없이 상황을 설명하는 글로 보여 줌
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Talk")
	bool bNarration = false;

	// 이 말에 플레이어가 고르는 대답. 비워 두면 그냥 넘어감. 주민의 대답 뒤에는 같은 이야기로 이어짐
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Talk")
	TArray<FRootTalkChoice> Choices;

	// 부탁을 들어줄지 묻는 말. 첫째 대답이 수락, 둘째가 거절
	bool bFavorOffer = false;

	// 광장 퀘스트를 받을지 묻는 말. 대답의 순서는 부탁과 같음
	bool bErrandOffer = false;
};

// 하루 한 번 나누는 일상 대화. 조건이 맞는 것 중에서 최근에 하지 않은 말을 고름
USTRUCT(BlueprintType)
struct FRootSmallTalk
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Talk")
	TArray<FRootTalkLine> Lines;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Talk", meta = (ClampMin = "0"))
	int32 MinHearts = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Talk")
	ERootTalkTime Time = ERootTalkTime::Any;

	// 비워 두면 날씨를 가리지 않음
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Talk")
	TObjectPtr<URootWeatherData> Weather;

	// 체크하면 연인이 된 뒤에만 나옴
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Talk")
	bool bPartnerOnly = false;

	// 이 축제가 다가오거나 열린 날에만 나옴
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Talk")
	ERootFestival Festival = ERootFestival::None;

	// 체크하면 축제 전날까지, 아니면 축제 당일에 나옴
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Talk", meta = (EditCondition = "Festival != ERootFestival::None"))
	bool bBeforeFestival = false;

	// 이 숨은 이야기를 본 뒤에만 나옴. 비워 두면 가리지 않음
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Talk")
	FName RequiredSecret;
};

// 하트가 차면 열리는 이야기 한 편
USTRUCT(BlueprintType)
struct FRootStory
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Story")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Story", meta = (ClampMin = "0"))
	int32 RequiredHearts = 1;

	// 되살린 동력선이 이보다 적으면 하트가 차도 열리지 않음
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Story", meta = (ClampMin = "0"))
	int32 RequiredPower = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Story")
	TArray<FRootTalkLine> Lines;
};

// 들어줘야 다음 하트로 넘어가는 부탁
USTRUCT(BlueprintType)
struct FRootFavor
{
	GENERATED_BODY()

	// 이 하트에서 멈춤
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Favor", meta = (ClampMin = "1"))
	int32 AtHearts = 4;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Favor")
	TArray<FRootItemStack> Items;

	// 물건을 가져다주는 대신 Goal을 이만큼 하는 부탁. 부탁을 들은 뒤부터 셈
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Favor", meta = (ClampMin = "0"))
	int32 GoalCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Favor", meta = (EditCondition = "GoalCount > 0"))
	ERootQuestGoal Goal = ERootQuestGoal::Mine;

	// 화면에 보여 줄 할 일 (예: 농장과 광장 오가기)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Favor", meta = (EditCondition = "GoalCount > 0"))
	FText GoalText;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Favor")
	TArray<FRootTalkLine> AskLines;

	// 수락하거나 거절했을 때의 말
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Favor")
	FRootTalkLine AcceptLine;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Favor")
	FRootTalkLine DeclineLine;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Favor")
	TArray<FRootTalkLine> ThanksLines;
};

// 광장의 주민 한 명의 고정 정보. BP_RootGameMode의 Residents에 등록
UCLASS(BlueprintType)
class ROOT_API URootResidentData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// 하트 칸의 수. 연인이 될 수 있는 주민은 더 많음
	int32 GetMaxHearts() const { return bRomance ? 8 : 5; }

	ERootGiftTaste GetTaste(const URootItemData* Item) const;

	// 얼굴 그림에서 표정이 있는 칸 (왼쪽 위, 크기). 그림 전체를 1로 봄
	static FBox2f GetFaceUV(ERootFace Face);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Resident")
	FText DisplayName;

	// 하는 일 (예: 관제사)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Resident")
	FText Role;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Resident", meta = (MultiLine = "true"))
	FText Description;

	// 체크하면 연인이 될 수 있음
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Resident")
	bool bRomance = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UTexture2D> FaceSheet;

	// 지정하면 맵에 놓인 주민의 몸이 이것으로 바뀜. 메시는 +Y를 봄
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Look")
	TObjectPtr<USkeletalMesh> BodyMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UAnimSequenceBase> IdleAnimation;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UAnimSequenceBase> WalkAnimation;

	// 말을 걸면 한 번 재생
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UAnimSequenceBase> GreetAnimation;

	// 좋아하는 선물을 받으면 한 번 재생
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UAnimSequenceBase> HappyAnimation;

	// 무도회에서 두 손을 맞잡고 되풀이하는 동작
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UAnimSequenceBase> DanceAnimation;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "10", Units = "cm/s"))
	float WalkSpeed = 90.0f;

	// WalkAnimation이 제 속도로 재생될 때 발이 나아가는 빠르기. 발이 미끄러지지 않게 재생 속도를 맞추는 데 사용
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "10", Units = "cm/s"))
	float WalkAnimationSpeed = 90.0f;

	// 대사가 찍힐 때 나는 말소리. 입 모양이 아, 오, 이인 순서. 비워 두면 소리 없이 찍힘
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Voice")
	TArray<TObjectPtr<USoundBase>> VoiceSounds;

	// 1초에 말하는 글자 수
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Voice", meta = (ClampMin = "5", ClampMax = "60"))
	float TalkSpeed = 22.0f;

	// 말의 높낮이. 0이면 한 음으로 말하고 1이면 노래하듯 오르내림
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Voice", meta = (ClampMin = "0", ClampMax = "1"))
	float VoiceMelody = 0.6f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Gift")
	TArray<TObjectPtr<URootItemData>> LovedItems;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Gift")
	TArray<TObjectPtr<URootItemData>> LikedItems;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Gift")
	TArray<TObjectPtr<URootItemData>> DislikedItems;

	// 선물을 받고 하는 말
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Gift")
	TMap<ERootGiftTaste, FRootTalkLine> GiftLines;

	// 하트가 GiftFurnitureHearts칸 찬 뒤 말을 걸면 한 번 주는 가구
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Gift")
	TObjectPtr<URootBuildableData> GiftFurniture;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Gift", meta = (ClampMin = "1"))
	int32 GiftFurnitureHearts = 5;

	// 가구를 주면서 하는 말
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Gift")
	TArray<FRootTalkLine> GiftFurnitureLines;

	// 처음 만났을 때의 말
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Talk")
	TArray<FRootTalkLine> FirstMeeting;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Talk")
	TArray<FRootSmallTalk> SmallTalks;

	// 무도회에서 춤을 신청받았을 때와 춤이 끝났을 때의 말
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Talk")
	TArray<FRootTalkLine> DanceLines;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Talk")
	TArray<FRootTalkLine> AfterDanceLines;

	// 필요한 하트가 적은 순서
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Story")
	TArray<FRootStory> Stories;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Story")
	TArray<FRootFavor> Favors;

	// 첫 관리인의 일을 아는 주민. 이런 주민의 이야기를 모두 보면 마지막 편이 열림
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Story")
	bool bKnowsKeeper = false;

	// 태엽 반지를 받고 연인이 될 때의 말
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Story", meta = (EditCondition = "bRomance"))
	TArray<FRootTalkLine> ProposalLines;
};
