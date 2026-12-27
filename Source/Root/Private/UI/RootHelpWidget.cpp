#include "UI/RootHelpWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WrapBox.h"
#include "Core/RootKeys.h"
#include "UI/RootButton.h"
#include "UI/RootUIMotion.h"
#include "UI/RootUIStyle.h"

#define LOCTEXT_NAMESPACE "RootHelpWidget"

namespace
{
	struct FRootHelpEntry
	{
		FText Title;
		FText Text;
	};

	struct FRootHelpTopic
	{
		FText Name;
		TArray<FRootHelpEntry> Entries;
	};

	// 기능이 바뀌면 여기의 글도 함께 고칠 것. 키 이름은 FRootKeys::Describe가 지금의 키로 바꿈
	const TArray<FRootHelpTopic>& GetTopics()
	{
		static const TArray<FRootHelpTopic> Topics =
		{
			{ LOCTEXT("Start", "시작하기"),
				{
					{ LOCTEXT("GoalTitle", "무엇을 하나요"), LOCTEXT("Goal",
						"잠든 채 걷는 거신의 머리 위에서 농사를 지으며, 거신 안의 동력선을 하나씩 복구합니다. 모두 복구하면 거신이 눈을 뜹니다.") },
					{ LOCTEXT("GuideTitle", "첫걸음 안내"), LOCTEXT("Guide",
						"처음 며칠은 화면 위쪽의 안내가 농사, 광장, 던전을 차례로 알려 줍니다. 화살표는 가야 할 곳의 방향입니다. ESC 메뉴에서 끌 수 있습니다.") },
					{ LOCTEXT("MoveTitle", "움직이기"), LOCTEXT("Move",
						"{Forward} {Left} {Back} {Right} 키로 걷고, {Jump} 키로 뛰고, {Dash} 키로 대시합니다. {Interact} 키로 앞에 있는 것을 쓰거나 말을 겁니다. {Controls} 키를 누르면 조작 목록이 화면에 나옵니다. 키는 설정의 조작 탭에서 바꿀 수 있습니다.") },
					{ LOCTEXT("ViewTitle", "시점"), LOCTEXT("View",
						"{View} 키를 누르면 주인공의 눈으로 보는 1인칭과 뒤에서 보는 3인칭을 바꿉니다. 1인칭에서는 화면 가운데의 점이 가리키는 것을 공격하고 씁니다.") },
					{ LOCTEXT("JournalTitle", "퀘스트"), LOCTEXT("Journal",
						"{Journal} 키를 누르면 지금 할 일이 보입니다. 새 퀘스트가 생기면 화면 오른쪽 위의 퀘스트 그림에 노란 느낌표가 붙습니다.") },
					{ LOCTEXT("MapTitle", "지도"), LOCTEXT("Map",
						"{Map} 키는 큰 지도, {Minimap} 키는 왼쪽 아래의 미니맵입니다. 큰 지도는 마우스 휠로 확대하고 끌어서 옮기며, 오른쪽에서 보고 싶은 표시만 고를 수 있습니다. 표시에 커서를 대면 설명이 나옵니다.") },
					{ LOCTEXT("SaveTitle", "저장"), LOCTEXT("Save",
						"잠을 자거나 자정이 지나면 자동으로 저장됩니다.") }
				} },
			{ LOCTEXT("Day", "하루와 날씨"),
				{
					{ LOCTEXT("ClockTitle", "시간"), LOCTEXT("Clock",
						"게임의 1분은 현실의 1초입니다. 저녁 7시부터 새벽 5시까지가 밤이고, 왼쪽 위의 시계에서 볼 수 있습니다.") },
					{ LOCTEXT("SleepTitle", "잠"), LOCTEXT("Sleep",
						"침대에서 자면 바로 아침이 됩니다. 자지 않아도 괜찮으며, 자정이 되면 저절로 다음 날로 넘어갑니다.") },
					{ LOCTEXT("NightTitle", "밤"), LOCTEXT("Night",
						"밤에는 던전에 적이 더 많이 나오는 대신 열쇠와 알을 얻을 확률이 조금 오릅니다. 농장은 밤에도 안전합니다.") },
					{ LOCTEXT("StormTitle", "장마와 뇌우"), LOCTEXT("Storm",
						"작물에 윤활유를 주지 않아도 됩니다. 톱니바퀴 작물은 녹슬 수 있으니 방수 코팅제를 바르거나 온실에 심으세요. 피뢰침에서 고압 배터리를 얻습니다.") },
					{ LOCTEXT("ColdTitle", "자기장 한파"), LOCTEXT("Cold",
						"바닥이 미끄럽고 작물이 자라지 않으며 펫이 느려집니다. 난방기나 화염 펫 곁은 따뜻합니다. 희귀한 얼음 결정이 맺힙니다.") },
					{ LOCTEXT("SolarTitle", "태양풍"), LOCTEXT("Solar",
						"태양광 패널의 전력이 두 배가 됩니다. 톱니바퀴 작물에는 냉각수를 뿌려야 자랍니다.") }
				} },
			{ LOCTEXT("Farm", "농사"),
				{
					{ LOCTEXT("PlantTitle", "심고 거두기"), LOCTEXT("Plant",
						"빈 땅을 보고 {Interact} 키를 누르면 씨앗을 심습니다. 씨앗은 {QuickSwitch} 키로 바꿉니다. 날마다 윤활유를 주고, 다 자라면 {Interact} 키로 거둡니다.") },
					{ LOCTEXT("RareTitle", "희귀 변이"), LOCTEXT("Rare",
						"가끔 색이 다른 변이 작물이 자랍니다. 농사 스킬을 올리면 더 자주 나옵니다.") },
					{ LOCTEXT("GreenhouseTitle", "온실"), LOCTEXT("Greenhouse",
						"걸어서 드나드는 온실입니다. 안에 심은 작물은 나쁜 날씨의 영향을 받지 않습니다. 재료를 모아 세 단계까지 넓힐 수 있고, 심어 둔 작물은 그대로 남습니다.") },
					{ LOCTEXT("AutoTitle", "자동화 시설"), LOCTEXT("Auto",
						"살수기는 윤활유를, 수확기는 수확을, 컨베이어는 나르는 일을 맡습니다. 전력은 태양광 패널이나 농장에 머무는 전기 펫이 공급합니다.") }
				} },
			{ LOCTEXT("Home", "집과 꾸미기"),
				{
					{ LOCTEXT("CabinTitle", "집"), LOCTEXT("Cabin",
						"오두막 문에서 {Interact} 키를 누르면 안으로 들어갑니다. 가구를 놓고 쉬거나 통신기와 거울을 쓸 수 있습니다.") },
					{ LOCTEXT("CommunicatorTitle", "통신기"), LOCTEXT("Communicator",
						"집 구석의 고철 통신기에서 내일 날씨, 받은 의뢰, 퀘스트, 집 증축, 지역 정착을 봅니다. Tab을 누르면 다음 화면으로 넘어갑니다.") },
					{ LOCTEXT("SettleTitle", "지역 정착"), LOCTEXT("Settle",
						"모든 동력을 복구하면 거신이 머물 지역을 통신기에서 고를 수 있습니다. 머무는 동안에는 주로 그 지역의 날씨가 나타납니다.") },
					{ LOCTEXT("MailTitle", "우체통"), LOCTEXT("Mail",
						"집 문 옆에 있습니다. 편지가 오면 기계 새가 우체통 위에 앉고 느낌표가 뜹니다. {Interact} 키로 열어 읽으면 느낌표가 사라집니다. 선물이 든 편지는 오른쪽 아래의 버튼으로 받습니다.") },
					{ LOCTEXT("MirrorTitle", "거울"), LOCTEXT("Mirror",
						"집 안의 거울 앞에서 화살표를 눌러 모자, 몸 색상, 눈빛 색상, 악세서리를 바꿉니다. 색 칸을 누르면 색상환에서 원하는 색을 직접 고릅니다. 캐릭터를 끌면 돌려 볼 수 있고, 언제든지 돈 없이 바꿀 수 있습니다.") },
					{ LOCTEXT("FurnitureTitle", "가구와 장식"), LOCTEXT("Furniture",
						"상점의 가구 탭에서 사면 건축 메뉴({Build})의 내 가구에 들어옵니다. 고른 뒤 놓기는 {Attack}, 돌리기는 {QuickSwitch}입니다. 작은 소품은 탁자 위에도 올릴 수 있습니다.") },
					{ LOCTEXT("WallTitle", "벽 장식과 벽지"), LOCTEXT("Wall",
						"그림과 창문은 집 안의 벽을 바라보고 겁니다. 벽지와 바닥은 집 안에서 내 가구의 이름을 누르면 바로 발라지고, 전에 바른 것은 내 가구로 돌아옵니다.") },
					{ LOCTEXT("ReactTitle", "달라지는 가구"), LOCTEXT("React",
						"밤에만 켜지는 등, 추운 날 김이 서리는 창문, 앉으면 연주되는 의자가 있습니다. 광장 주민과 친해지면 상점에 없는 가구도 받습니다.") },
					{ LOCTEXT("RelocateTitle", "재배치와 철거"), LOCTEXT("Relocate",
						"건축 메뉴({Build})의 재배치로 놓인 것을 옮기고, 철거로 재료를 모두 돌려받습니다. 집 안의 침대와 거울도 옮길 수 있고, 통신기만 늘 제자리에 있습니다.") }
				} },
			{ LOCTEXT("Trade", "상점과 의뢰"),
				{
					{ LOCTEXT("ShopTitle", "비행선 상인"), LOCTEXT("Shop",
						"비행선이 며칠에 한 번 찾아와 씨앗과 소모품을 팝니다. 가끔 보물 상자도 나옵니다.") },
					{ LOCTEXT("SellTitle", "팔기"), LOCTEXT("Sell",
						"판매 탭에서 가방의 물건을 두 번 누르면 판매 리스트에 올라갑니다. 리스트가 다 되면 일괄 판매를 누르세요.") },
					{ LOCTEXT("CommissionTitle", "의뢰"), LOCTEXT("Commission",
						"통신기로 가끔 의뢰가 들어옵니다. 부탁받은 물건을 통신기에서 보내면 보상을 받습니다. 받은 의뢰는 퀘스트 일지({Journal})의 의뢰 탭에서도 보입니다.") },
					{ LOCTEXT("ResidentTitle", "광장 주민"), LOCTEXT("Resident",
						"광장의 주민에게 {Interact} 키로 말을 걸거나 선물을 줍니다. 대화와 선물은 하루 한 번 하트를 채우고, 하트가 차면 그 주민의 이야기가 열립니다. 싫어하는 선물을 주면 하트가 조금 줄어듭니다. {Bonds} 키를 누르면 호감도 창에서 하트와 선물 반응을 봅니다.") }
				} },
			{ LOCTEXT("Bag", "가방과 무기"),
				{
					{ LOCTEXT("BagTitle", "가방"), LOCTEXT("BagText",
						"{Bag} 키로 엽니다. 물건을 가방 밖에 끌어다 놓으면 바닥에 떨어지고, 쓰레기통에 놓으면 바로 사라집니다. 쓰레기통에 버린 물건은 되찾을 수 없습니다.") },
					{ LOCTEXT("QuickTitle", "무기 퀵슬롯"), LOCTEXT("Quick",
						"무기를 아래의 퀵슬롯에 끌어다 놓으면 {Slot1}, {Slot2}, {Slot3}, {Slot4} 키로 바꿉니다. 들고 있는 무기의 키를 다시 누르면 무기를 넣습니다. 무기에 커서를 대면 성능이 보입니다.") },
					{ LOCTEXT("FindWeaponTitle", "새 무기 찾기"), LOCTEXT("FindWeapon",
						"보물 상자에서 나오고, 적도 아주 드물게 떨어뜨립니다. 금색 상자와 보스에게서 잘 나옵니다. 무기마다 치명타, 밀치기, 서리, 연쇄 번개 같은 특기가 다릅니다.") },
					{ LOCTEXT("SmelterTitle", "제련기"), LOCTEXT("Smelter",
						"무기를 강화합니다. 단계가 높을수록 실패할 확률이 커지고, 실패하면 재료가 모두 사라집니다. 무기의 단계는 내려가지 않습니다.") },
					{ LOCTEXT("WorkbenchTitle", "작업대"), LOCTEXT("Workbench",
						"농사 도구를 강화하고 소모품을 만듭니다.") },
					{ LOCTEXT("SkillTitle", "스킬"), LOCTEXT("Skill",
						"레벨이 오르면 스킬 포인트를 얻습니다. {Skill} 키를 눌러 농사, 전투, 탐험 스킬을 올리세요. 코인을 내면 찍은 포인트를 모두 돌려받고 다시 고를 수 있습니다.") }
				} },
			{ LOCTEXT("Dungeon", "던전과 전투"),
				{
					{ LOCTEXT("FightTitle", "싸우기"), LOCTEXT("Fight",
						"공격은 {Attack}, 방패는 {Guard}입니다. 대시하는 동안에는 피해를 받지 않습니다.") },
					{ LOCTEXT("BatteryTitle", "배터리"), LOCTEXT("Battery",
						"공격, 대시, 방패에 배터리를 씁니다. 가만히 두면 저절로 충전되고, 다 닳아도 걷기와 농사는 할 수 있습니다.") },
					{ LOCTEXT("PowerTitle", "동력선"), LOCTEXT("Power",
						"회로를 돌려 문을 열고, 끊어진 동력선을 재료로 복구합니다.") },
					{ LOCTEXT("LayoutTitle", "날마다 다른 던전"), LOCTEXT("Layout",
						"광석과 적, 보물 상자의 자리는 날마다 바뀌고 광석과 적의 수도 달라집니다. 포털 둘레에는 아무것도 나타나지 않습니다.") },
					{ LOCTEXT("OreTitle", "광석"), LOCTEXT("Ore",
						"고철, 석탄, 석영을 캡니다. 너무 단단한 광석은 레이저 펫이 필요합니다.") },
					{ LOCTEXT("ChestTitle", "낡은 보물 상자"), LOCTEXT("Chest",
						"첫 동력을 복구한 뒤부터 던전에 가끔 나타납니다. 캐서 가방에 넣은 뒤 농장이나 집에서 열쇠로 엽니다. 열쇠는 적이 떨어뜨립니다. 여는 순간 동색, 은색, 금색 가운데 하나로 정해지고, 다 연 상자는 보관함으로 쓸 수 있습니다. 상자 창의 \"같은 물건 넣기\"는 상자에 이미 있는 물건을 가방에서 한 번에 옮기고, \"정리\"는 같은 물건끼리 모읍니다.") },
					{ LOCTEXT("DefeatTitle", "쓰러지면"), LOCTEXT("Defeat",
						"가진 코인을 조금 잃고 다시 일어납니다. 물건은 잃지 않습니다.") }
				} },
			{ LOCTEXT("Sky", "하늘선과 광장"),
				{
					{ LOCTEXT("SkyshipTitle", "나만의 하늘선"), LOCTEXT("Skyship",
						"거신 안의 동력을 하나 복구하면 농장 끝의 선착장에서 재료를 모아 하늘선을 만들 수 있습니다. 세 단계까지 키울 수 있고, 2단계부터는 날마다 첫 항해에서 구름에 떠다니는 화물을 건집니다.") },
					{ LOCTEXT("VoyageTitle", "항해"), LOCTEXT("Voyage",
						"선착장에서 {Interact} 키를 누르면 항해 지도가 열립니다. 출발을 누르면 중앙 관제소 광장으로 바로 이동합니다. 하늘선을 만들기 전에는 둘째 날 관제소가 보낸 마중선으로 한 번 둘러볼 수 있습니다. 이동하는 동안 게임 속의 시간은 흐르지 않습니다.") },
					{ LOCTEXT("PlazaTitle", "중앙 관제소 광장"), LOCTEXT("PlazaText",
						"가구점, 씨앗 가게, 대장간, 펫 가게가 모인 하늘섬입니다. 게시판에는 날마다 새 의뢰가 붙고, 받은 의뢰의 물건을 그 자리에서 보낼 수도 있습니다. 28일마다 축제가 열리고, 축제 날에는 준비하느라 아침 9시까지 들어갈 수 없습니다.") },
					{ LOCTEXT("RelicTitle", "유물과 박물관"), LOCTEXT("Relic",
						"광석을 캐면 가끔 유물이 함께 나옵니다. 광장의 박물관 전시대에 올리면 코인을 받고 유물의 이야기를 볼 수 있습니다. 모두 열두 가지이고, 아직 찾지 못한 유물이 먼저 나옵니다. 남는 유물은 팔아도 됩니다. 전시할 때마다 집에 놓을 모형을 받고, 여섯 가지, 아홉 가지, 열두 가지를 채우면 특별한 선물이 있습니다.") },
					{ LOCTEXT("MemoryTitle", "거신의 기억"), LOCTEXT("Memory",
						"동력선을 모두 고치면 거신이 깨어나고, 농장 끝에 있는 거신의 귀로 이야기할 수 있습니다. 푸르게 빛나는 기억 조각을 찾아 귀에 가져가면 잊었던 이야기를 들려주고 선물을 줍니다. 조각은 하루에 하나씩 떨어지고, 하루가 지나도 못 찾으면 지도에 나옵니다.") }
				} },
			{ LOCTEXT("Pet", "펫"),
				{
					{ LOCTEXT("FollowTitle", "데리고 다니기"), LOCTEXT("Follow",
						"세 마리까지 함께 다닙니다. {CallPet} 키를 누르면 곁으로 부르고, 펫에게 {Interact} 키를 누르면 머물게 하거나 먹이를 줄 수 있습니다.") },
					{ LOCTEXT("CompanionTitle", "함께 싸우기"), LOCTEXT("Companion",
						"따라다니는 펫은 모두 가까운 적을 공격합니다. 여러 마리면 한 마리의 공격력이 낮아져, 두 마리는 85%씩, 세 마리는 70%씩입니다.") },
					{ LOCTEXT("EvolveTitle", "속성"), LOCTEXT("Evolve",
						"같은 속성의 광물을 세 번 먹이면 진화합니다. 화염 펫은 고철을 녹이고(돌보기에서 끌 수 있음) 곁을 데우며, 전기 펫은 전력을 공급하고, 레이저 펫은 단단한 광석을 캡니다.") },
					{ LOCTEXT("EggTitle", "알과 부화기"), LOCTEXT("Egg",
						"던전의 적이 드물게 알을 떨어뜨립니다. 속성 알은 더 희귀합니다. 부화기에 넣고 며칠 기다리면 펫이 태어납니다.") }
				} }
		};
		return Topics;
	}
}

void URootHelpWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	FRootKeys::OnChanged().AddUObject(this, &URootHelpWidget::HandleKeysChanged);

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	WidgetTree->RootWidget = Column;

	UWrapBox* TopicRow = WidgetTree->ConstructWidget<UWrapBox>();
	TopicRow->SetInnerSlotPadding(FVector2D(10.0, 10.0));
	Column->AddChildToVerticalBox(TopicRow)->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 0.0f));
	for (int32 Index = 0; Index < GetTopics().Num(); ++Index)
	{
		URootButton* Button = URootButton::Create(*WidgetTree, GetTopics()[Index].Name, 17, [this, Index]() { ShowTopic(Index); });
		TopicRow->AddChildToWrapBox(Button);
		TopicButtons.Add(Button);
	}

	Page = WidgetTree->ConstructWidget<UVerticalBox>();
	Column->AddChildToVerticalBox(Page);
	ShowTopic(0);
}

void URootHelpWidget::HandleKeysChanged()
{
	ShowTopic(ShownTopic);
}

void URootHelpWidget::ShowTopic(int32 TopicIndex)
{
	ShownTopic = TopicIndex;
	for (int32 Index = 0; Index < TopicButtons.Num(); ++Index)
	{
		TopicButtons[Index]->SetSelected(Index == TopicIndex);
	}

	Page->ClearChildren();
	URootUIMotion::Play(*Page, ERootMotion::Fade);
	for (const FRootHelpEntry& Entry : GetTopics()[TopicIndex].Entries)
	{
		UTextBlock* EntryTitle = URootUIStyle::CreateText(*WidgetTree, Entry.Title, 19);
		URootUIStyle::ApplyTitle(*EntryTitle);
		Page->AddChildToVerticalBox(EntryTitle)->SetPadding(FMargin(0.0f, 22.0f, 0.0f, 4.0f));

		UTextBlock* EntryText = URootUIStyle::CreateText(*WidgetTree, FRootKeys::Describe(Entry.Text), 17);
		EntryText->SetAutoWrapText(true);
		Page->AddChildToVerticalBox(EntryText);
	}
}

#undef LOCTEXT_NAMESPACE
