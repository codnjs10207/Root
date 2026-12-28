#include "UI/RootPhotoModeWidget.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/RootGameState.h"
#include "Core/RootKeys.h"
#include "Dungeon/RootTitan.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "InputCoreTypes.h"
#include "Leisure/RootSitComponent.h"
#include "Map/RootMapArea.h"
#include "Photo/RootPhotoPoser.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerController.h"
#include "Player/RootViewComponent.h"
#include "UI/RootButton.h"
#include "UI/RootPhotoSkyWidget.h"
#include "UI/RootPoseWheelWidget.h"
#include "UI/RootUIMotion.h"
#include "UI/RootUIStyle.h"
#include "Weather/RootWeatherSky.h"

#define LOCTEXT_NAMESPACE "RootPhotoModeWidget"

namespace
{
	constexpr float RootPhotoPanelWidth = 1660.0f;
	constexpr float RootPhotoPanelBottom = 34.0f;
	constexpr float RootPhotoPanelGap = 12.0f;

	// 포즈 창이 열려 있어도 아래의 단추를 누를 수 있게 단추 판을 위에 둠
	constexpr int32 RootPoseWheelLayer = 1;
	constexpr int32 RootPhotoPanelLayer = 2;

	// 처음 자리가 주인공과 이보다 가까우면 앞쪽에서 시작
	constexpr double RootPhotoMinStartDistance = 100.0;

	// 주인공이 화면의 이보다 오른쪽에 있으면 포즈 창을 왼쪽에 엶
	constexpr double RootPhotoHeroRightSide = 0.55;
	constexpr double RootGuideMarkGap = 60.0;
	constexpr double RootGuideMarkLength = 70.0;
	constexpr double RootGuideMarkWidth = 3.0;

	// 1초에 움직이는 거리. 높이 올라갈수록 화면에서 느리게 보이므로 그만큼 빨라짐
	constexpr double RootPhotoMoveSpeed = 500.0;
	constexpr double RootPhotoDashScale = 4.0;
	constexpr double RootPhotoSpeedHeight = 1200.0;
	constexpr double RootPhotoCameraRadius = 14.0;
	constexpr double RootPhotoWallGap = 0.5;
	constexpr int32 RootPhotoMaxSlides = 4;

	// 넓게 보는 바깥은 구역의 가장자리에서 이만큼 더 나갈 수 있음
	constexpr double RootPhotoOutdoorMargin = 3000.0;
	constexpr double RootPhotoIndoorReach = 900.0;
	constexpr double RootPhotoFarDistance = 1500.0;

	constexpr float RootPhotoTurnSpeed = 0.12f;
	constexpr float RootPhotoMaxPitch = 85.0f;

	// 농장을 축으로 돌 때, 끈 거리에 곱하는 각도와 가장 낮게 내려다보는 각도
	constexpr double RootPhotoOrbitSpeed = 0.22;
	constexpr double RootPhotoOrbitMinPitch = -89.9;
	constexpr double RootPhotoOrbitMaxPitch = -8.0;
	constexpr float RootPhotoWheelScale = 0.9f;
	constexpr float RootPhotoMinFieldOfView = 12.0f;
	constexpr float RootPhotoMaxFieldOfView = 105.0f;
	constexpr float RootPhotoZoomSpeed = 9.0f;

	constexpr float RootPhotoTopFieldOfView = 50.0f;
	constexpr float RootPhotoSlantedPitch = -34.0f;
	constexpr double RootPhotoTopMargin = 1.04;

	// 멀리서 좁게 당겨 보아 농장이 화면을 가득 채움. 거리는 화면이 16:9일 때의 값
	constexpr float RootPhotoFarFieldOfView = 15.4f;
	constexpr double RootPhotoFarAspect = 16.0 / 9.0;
	constexpr double RootPhotoFarReach = 24000.0;
	const FRotator RootPhotoFarRotation(-36.0, -170.0, 0.0);
	constexpr float RootPhotoGlideTime = 0.9f;

	// 화면이 잠깐 멈춰도 카메라가 멀리 튀지 않게 하는 한도
	constexpr float RootPhotoMaxStep = 0.05f;

	// 시점이 캐릭터로 돌아가는 동안 카메라를 남겨 두는 시간
	constexpr float RootPhotoCameraLifeSpan = 2.0f;

	struct FRootPhotoTone
	{
		FText Name;
		void (*Apply)(FPostProcessSettings& Settings);
	};

	void SetWarmth(FPostProcessSettings& Settings, float Temperature)
	{
		Settings.bOverride_WhiteTemp = true;
		Settings.WhiteTemp = Temperature;
	}

	void SetSaturation(FPostProcessSettings& Settings, double Saturation)
	{
		Settings.bOverride_ColorSaturation = true;
		Settings.ColorSaturation = FVector4(1.0, 1.0, 1.0, Saturation);
	}

	void SetContrast(FPostProcessSettings& Settings, double Contrast)
	{
		Settings.bOverride_ColorContrast = true;
		Settings.ColorContrast = FVector4(1.0, 1.0, 1.0, Contrast);
	}

	const TArray<FRootPhotoTone>& GetTones()
	{
		static const TArray<FRootPhotoTone> Tones =
		{
			{ LOCTEXT("TonePlain", "원래"), [](FPostProcessSettings&) {} },
			{ LOCTEXT("ToneWarm", "따뜻하게"), [](FPostProcessSettings& Settings) { SetWarmth(Settings, 7700.0f); } },
			{ LOCTEXT("ToneCool", "차갑게"), [](FPostProcessSettings& Settings) { SetWarmth(Settings, 5500.0f); } },
			{ LOCTEXT("ToneGray", "흑백"), [](FPostProcessSettings& Settings)
				{
					SetSaturation(Settings, 0.0);
					SetContrast(Settings, 1.12);
				} },
			{ LOCTEXT("ToneOld", "오래된 사진"), [](FPostProcessSettings& Settings)
				{
					SetWarmth(Settings, 8600.0f);
					SetSaturation(Settings, 0.45);
					SetContrast(Settings, 0.94);
					Settings.bOverride_VignetteIntensity = true;
					Settings.VignetteIntensity = 0.9f;
				} }
		};
		return Tones;
	}

	FText DescribeTone(int32 ToneIndex)
	{
		return FText::Format(LOCTEXT("Tone", "색감: {0}"), GetTones()[ToneIndex].Name);
	}
}

bool URootPhotoModeWidget::Start(bool bOutdoors)
{
	APlayerController* PlayerController = GetOwningPlayer();
	const APawn* Hero = GetOwningPlayerPawn();
	if (!PlayerController || !PlayerController->PlayerCameraManager || !Hero)
	{
		return false;
	}

	const FMinimalViewInfo& View = PlayerController->PlayerCameraManager->GetCameraCacheView();
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.ObjectFlags |= RF_Transient;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	// 1인칭에서 열면 머리 속이 아니라 주인공이 보이는 뒤쪽에서 시작
	const ARootCharacter* RootHero = Cast<ARootCharacter>(Hero);
	FRotator StartRotation = View.Rotation;
	FVector StartLocation = RootHero && RootHero->IsFirstPerson() ? RootHero->GetView()->FindOutsideLocation(StartRotation) : View.Location;
	if (RootHero && FVector::Dist(StartLocation, Hero->GetActorLocation()) < RootPhotoMinStartDistance)
	{
		// 벽을 등져 뒤에 설 자리가 없으면 몸속이 보이므로 앞에서 마주 봄
		StartRotation.Yaw += 180.0;
		StartLocation = RootHero->GetView()->FindOutsideLocation(StartRotation);
	}
	Camera = GetWorld()->SpawnActor<ACameraActor>(StartLocation, StartRotation, SpawnParameters);
	if (!Camera)
	{
		return false;
	}

	UCameraComponent* Lens = Camera->GetCameraComponent();
	Lens->SetConstraintAspectRatio(false);
	PlainSettings = View.PostProcessSettings;
	Lens->PostProcessSettings = PlainSettings;
	Lens->PostProcessBlendWeight = View.PostProcessBlendWeight;
	StartView = { StartLocation, StartRotation, View.FOV };
	CurrentView = StartView;
	TargetFieldOfView = StartView.FieldOfView;

	const FVector HeroLocation = Hero->GetActorLocation();
	const ARootMapArea* Area = ARootMapArea::FindAt(GetWorld(), HeroLocation);
	bOutdoorStage = bOutdoors && Area;
	if (bOutdoorStage)
	{
		const FVector Center(Area->GetActorLocation().X, Area->GetActorLocation().Y, HeroLocation.Z);
		const FVector HalfSize(Area->GetSize().X * 0.5, Area->GetSize().Y * 0.5, 0.0);
		Stage = FBox(Center - HalfSize, Center + HalfSize);
		if (TActorIterator<ARootTitan> Titan(GetWorld()); Titan && Area->ContainsLocation(Titan->GetActorLocation()))
		{
			TitanLocation = Titan->GetActorLocation();
		}

		// 가장 먼 시점으로 어느 쪽에서 보든 이어서 움직일 수 있게 함
		double Reach = 0.0;
		for (int32 Index = 1; Index < CountViews(); ++Index)
		{
			Reach = FMath::Max(Reach, FVector::Dist(MakeView(static_cast<EView>(Index)).Location, GetOrbitCenter()));
		}
		Limits = FBox::BuildAABB(GetOrbitCenter(), FVector(Reach + RootPhotoOutdoorMargin));
		Limits.Min.Z = HeroLocation.Z - RootPhotoIndoorReach;

		// 멈춘 동안에도 비와 눈이 카메라를 따라 내리게 함
		const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
		if (TActorIterator<ARootWeatherSky> SkyIterator(GetWorld()); SkyIterator && RootGameState)
		{
			Sky = *SkyIterator;
			Sky->ShowPhotoSky(FMath::FloorToInt32(RootGameState->GetMinuteOfDay()), RootGameState->GetCurrentWeather());
		}
	}
	else
	{
		Limits = FBox::BuildAABB(HeroLocation, FVector(RootPhotoIndoorReach));
	}
	Limits += StartView.Location;

	ApplyCamera();
	PlayerController->SetViewTarget(Camera);
	return true;
}

void URootPhotoModeWidget::Finish()
{
	SetHeroHidden(false);
	if (Poser)
	{
		Poser->ShowPose(INDEX_NONE);
	}
	if (Sky.IsValid())
	{
		bSkyChanged |= Sky->IsPhotoLit();
		Sky->HidePhotoSky();
	}
	if (Camera)
	{
		Camera->SetLifeSpan(RootPhotoCameraLifeSpan);
	}
}

bool URootPhotoModeWidget::IsFarAway() const
{
	return FVector::DistSquared(CurrentView.Location, StartView.Location) > FMath::Square(RootPhotoFarDistance);
}

void URootPhotoModeWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;

	// 캔버스는 마우스를 받지 않으므로, 화면 어디든 끌 수 있게 투명한 판을 깔아 둠
	UImage* DragArea = WidgetTree->ConstructWidget<UImage>();
	DragArea->SetColorAndOpacity(FLinearColor::Transparent);
	DragArea->SetVisibility(ESlateVisibility::Visible);
	UCanvasPanelSlot* DragSlot = Canvas->AddChildToCanvas(DragArea);
	DragSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	DragSlot->SetOffsets(FMargin(0.0f));

	CreateGuideMarks(*Canvas);
}

void URootPhotoModeWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// 단추는 어디서 찍는지 정해진 뒤에 만듦
	if (!Panel)
	{
		UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
		Column->AddChildToVerticalBox(CreateButtonRow());
		Column->AddChildToVerticalBox(CreateKeyRow())->SetPadding(FMargin(4.0f, 12.0f, 4.0f, 0.0f));
		USizeBox* ColumnBox = WidgetTree->ConstructWidget<USizeBox>();
		ColumnBox->SetMinDesiredWidth(RootPhotoPanelWidth);
		ColumnBox->SetContent(Column);

		Panel = WidgetTree->ConstructWidget<UBorder>();
		Panel->SetContent(ColumnBox);
		URootUIStyle::ApplyPlate(*Panel);
		UCanvasPanelSlot* PanelSlot = CastChecked<UCanvasPanel>(WidgetTree->RootWidget)->AddChildToCanvas(Panel);
		PanelSlot->SetAnchors(FAnchors(0.5f, 1.0f));
		PanelSlot->SetAlignment(FVector2D(0.5, 1.0));
		PanelSlot->SetPosition(FVector2D(0.0, -RootPhotoPanelBottom));
		PanelSlot->SetAutoSize(true);
		PanelSlot->SetZOrder(RootPhotoPanelLayer);
		SelectView(EView::Start);
	}
	SetKeyboardFocus();
}

void URootPhotoModeWidget::CreateGuideMarks(UCanvasPanel& Canvas)
{
	GuideMarks = WidgetTree->ConstructWidget<UCanvasPanel>();
	GuideMarks->SetVisibility(ESlateVisibility::HitTestInvisible);
	UCanvasPanelSlot* MarksSlot = Canvas.AddChildToCanvas(GuideMarks);
	MarksSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	MarksSlot->SetOffsets(FMargin(0.0f));

	// 네 모서리마다 가로선과 세로선 하나씩
	const FVector2D LineSizes[] =
	{
		FVector2D(RootGuideMarkLength, RootGuideMarkWidth), FVector2D(RootGuideMarkWidth, RootGuideMarkLength)
	};
	for (int32 Corner = 0; Corner < 4; ++Corner)
	{
		const FVector2D Side(Corner % 2, Corner / 2);
		for (const FVector2D& LineSize : LineSizes)
		{
			UImage* Line = WidgetTree->ConstructWidget<UImage>();
			Line->SetColorAndOpacity(FLinearColor(1.0f, 1.0f, 1.0f, 0.6f));
			UCanvasPanelSlot* LineSlot = GuideMarks->AddChildToCanvas(Line);
			LineSlot->SetAnchors(FAnchors(static_cast<float>(Side.X), static_cast<float>(Side.Y)));
			LineSlot->SetAlignment(Side);
			LineSlot->SetPosition((FVector2D::UnitVector - Side * 2.0) * RootGuideMarkGap);
			LineSlot->SetSize(LineSize);
		}
	}
}

UWidget* URootPhotoModeWidget::CreateButtonRow()
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	const auto AddButton = [this, Row](const FText& Text, TFunction<void()> Action) -> URootButton*
	{
		URootButton* Button = URootButton::Create(*WidgetTree, Text, 18, MoveTemp(Action));
		UHorizontalBoxSlot* ButtonSlot = Row->AddChildToHorizontalBox(Button);
		ButtonSlot->SetPadding(FMargin(0.0f, 0.0f, 10.0f, 0.0f));
		ButtonSlot->SetVerticalAlignment(VAlign_Center);
		return Button;
	};

	const FText ViewNames[] =
	{
		LOCTEXT("ViewStart", "지금 시점"), LOCTEXT("ViewSlanted", "비스듬히 위에서"), LOCTEXT("ViewTop", "바로 위에서"),
		LOCTEXT("ViewFar", "저 멀리서")
	};
	static_assert(UE_ARRAY_COUNT(ViewNames) == static_cast<int32>(EView::Count));
	for (int32 Index = 0; Index < CountViews(); ++Index)
	{
		ViewButtons.Add(AddButton(ViewNames[Index], [this, Index]() { MoveToView(static_cast<EView>(Index)); }));
	}

	Row->AddChildToHorizontalBox(WidgetTree->ConstructWidget<USpacer>())->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	if (CanPose())
	{
		PoseButton = AddButton(LOCTEXT("Pose", "포즈 (Y)"), [this]() { TogglePoseWheel(); });
	}
	if (Sky.IsValid())
	{
		SkyButton = AddButton(LOCTEXT("Sky", "날씨, 시간 (T)"), [this]() { ToggleSkyPanel(); });
	}
	ToneButton = AddButton(DescribeTone(ToneIndex), [this]() { ShowNextTone(); });
	HeroButton = AddButton(LOCTEXT("HideHero", "주인공 숨기기"), [this]() { ToggleHero(); });
	AddButton(LOCTEXT("Shoot", "찍기 (Space)"), [this]() { Shoot(); });
	return Row;
}

UWidget* URootPhotoModeWidget::CreateKeyRow()
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	AddKeyHint(*Row, FRootKeys::Describe(INVTEXT("{Forward} {Left} {Back} {Right}")), LOCTEXT("MoveHint", "움직이기"));
	AddKeyHint(*Row, INVTEXT("Q E"), LOCTEXT("HeightHint", "내리기, 올리기"));
	TurnHint = AddKeyHint(*Row, LOCTEXT("MouseKey", "마우스"), LOCTEXT("TurnHint", "끌어서 둘러보기"));
	AddKeyHint(*Row, LOCTEXT("WheelKey", "휠"), LOCTEXT("ZoomHint", "당겨 보기"));
	AddKeyHint(*Row, INVTEXT("H"), LOCTEXT("PanelHint", "이 판 숨기기"));
	AddKeyHint(*Row, INVTEXT("ESC"), LOCTEXT("LeaveHint", "나가기"));
	return Row;
}

UTextBlock* URootPhotoModeWidget::AddKeyHint(UHorizontalBox& Row, const FText& Keys, const FText& Action)
{
	// 첫 안내는 왼쪽 끝, 마지막 안내는 오른쪽 끝에 닿도록 사이를 고르게 벌림
	if (Row.GetChildrenCount() > 0)
	{
		Row.AddChildToHorizontalBox(WidgetTree->ConstructWidget<USpacer>())->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	UBorder* KeyPlate = WidgetTree->ConstructWidget<UBorder>();
	KeyPlate->SetContent(URootUIStyle::CreateText(*WidgetTree, Keys, 14));
	URootUIStyle::ApplyKeyPlate(*KeyPlate);
	UHorizontalBoxSlot* KeySlot = Row.AddChildToHorizontalBox(KeyPlate);
	KeySlot->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));
	KeySlot->SetVerticalAlignment(VAlign_Center);
	UTextBlock* ActionText = URootUIStyle::CreateText(*WidgetTree, Action, 15);
	Row.AddChildToHorizontalBox(ActionText)->SetVerticalAlignment(VAlign_Center);
	return ActionText;
}

int32 URootPhotoModeWidget::CountViews() const
{
	if (!bOutdoorStage)
	{
		return 1;
	}
	return static_cast<int32>(TitanLocation ? EView::Count : EView::Far);
}

URootPhotoModeWidget::FView URootPhotoModeWidget::MakeFarView(double Aspect) const
{
	// 화면이 더 넓으면 위아래가 잘리므로 그만큼 물러남
	const double Distance = RootPhotoFarReach * FMath::Max(1.0, Aspect / RootPhotoFarAspect);
	FView View;
	View.FieldOfView = RootPhotoFarFieldOfView;
	View.Rotation = RootPhotoFarRotation;
	View.Location = TitanLocation.Get(Stage.GetCenter()) - View.Rotation.Vector() * Distance;
	return View;
}

URootPhotoModeWidget::FView URootPhotoModeWidget::MakeView(EView Kind) const
{
	if (Kind == EView::Start)
	{
		return StartView;
	}

	// 구역 전체가 화면에 들어오는 거리. 창의 모양에 따라 가로나 세로 중 모자란 쪽에 맞춤
	const FVector2D ViewportSize = UWidgetLayoutLibrary::GetViewportSize(const_cast<URootPhotoModeWidget*>(this));
	const double Aspect = ViewportSize.X > 0.0 && ViewportSize.Y > 0.0 ? ViewportSize.X / ViewportSize.Y : 16.0 / 9.0;
	if (Kind == EView::Far)
	{
		return MakeFarView(Aspect);
	}

	const double WidthSlope = FMath::Tan(FMath::DegreesToRadians(RootPhotoTopFieldOfView * 0.5));
	const FVector HalfSize = Stage.GetExtent();

	FView View;
	View.FieldOfView = RootPhotoTopFieldOfView;
	if (Kind == EView::Top)
	{
		// 지도처럼 월드의 +X가 화면의 위쪽
		const double Height = FMath::Max(HalfSize.Y / WidthSlope, HalfSize.X * Aspect / WidthSlope) * RootPhotoTopMargin;
		View.Rotation = FRotator(-90.0, 0.0, 0.0);
		View.Location = Stage.GetCenter() + FVector(0.0, 0.0, Height);
	}
	else
	{
		// 보고 있던 방향 그대로 뒤로 물러나 올라감
		const double Distance = FMath::Max(HalfSize.X, HalfSize.Y) / WidthSlope * RootPhotoTopMargin;
		View.Rotation = FRotator(RootPhotoSlantedPitch, StartView.Rotation.Yaw, 0.0);
		View.Location = Stage.GetCenter() - View.Rotation.Vector() * Distance;
	}
	return View;
}

void URootPhotoModeWidget::MoveToView(EView Kind)
{
	GlideStart = CurrentView;
	GlideTarget = MakeView(Kind);
	GlideTime = 0.0f;
	SelectView(Kind);
}

void URootPhotoModeWidget::SelectView(EView Kind)
{
	for (int32 Index = 0; Index < ViewButtons.Num(); ++Index)
	{
		ViewButtons[Index]->SetSelected(Index == static_cast<int32>(Kind));
	}
	CurrentKind = Kind;
	if (Sky.IsValid())
	{
		Sky->SetPhotoArea(IsOrbiting() ? TOptional<FVector>(GetOrbitCenter()) : TOptional<FVector>());
	}
	TurnHint->SetText(IsOrbiting() ? LOCTEXT("OrbitHint", "끌어서 농장 돌리기") : LOCTEXT("TurnHint", "끌어서 둘러보기"));
}

FVector URootPhotoModeWidget::GetOrbitCenter() const
{
	return TitanLocation.Get(Stage.GetCenter());
}

void URootPhotoModeWidget::Orbit(double Yaw, double Pitch)
{
	// 카메라의 자리와 방향을 함께 돌려 농장이 화면의 같은 자리에 머물게 함
	const FVector Center = GetOrbitCenter();
	const FRotator OldRotation(FRotator::NormalizeAxis(CurrentView.Rotation.Pitch), CurrentView.Rotation.Yaw, 0.0);
	const double NewPitch = FMath::Clamp(OldRotation.Pitch + Pitch, RootPhotoOrbitMinPitch, RootPhotoOrbitMaxPitch);
	const FRotator NewRotation(NewPitch, OldRotation.Yaw + Yaw, 0.0);
	const FVector Offset = OldRotation.UnrotateVector(CurrentView.Location - Center);
	CurrentView.Location = Center + NewRotation.RotateVector(Offset);
	CurrentView.Rotation = NewRotation;
}

void URootPhotoModeWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	APlayerController* PlayerController = GetOwningPlayer();
	if (!Camera || !PlayerController)
	{
		return;
	}

	// 다른 창을 보다 돌아오면 초점이 게임 화면에 가 있음
	if (!HasKeyboardFocus() && !HasFocusedDescendants())
	{
		SetKeyboardFocus();
	}

	const float Step = FMath::Min(InDeltaTime, RootPhotoMaxStep);
	const auto GetAxis = [this](const FKey& Plus, const FKey& Minus)
	{
		return (HeldKeys.Contains(Plus) ? 1.0 : 0.0) - (HeldKeys.Contains(Minus) ? 1.0 : 0.0);
	};
	const FRotator Facing(0.0, CurrentView.Rotation.Yaw, 0.0);
	FVector Direction = Facing.Vector() * GetAxis(FRootKeys::Get(ERootKey::Forward), FRootKeys::Get(ERootKey::Back))
		+ FRotationMatrix(Facing).GetUnitAxis(EAxis::Y) * GetAxis(FRootKeys::Get(ERootKey::Right), FRootKeys::Get(ERootKey::Left));
	Direction = Direction.GetSafeNormal() + FVector::UpVector * GetAxis(EKeys::E, EKeys::Q);
	if (!Direction.IsNearlyZero())
	{
		// 손으로 움직이기 시작하면 옮겨 가던 것을 그만둠
		GlideTime = -1.0f;
		const double Height = CurrentView.Location.Z - StartView.Location.Z;
		const double Speed = RootPhotoMoveSpeed * FMath::Max(1.0, Height / RootPhotoSpeedHeight)
			* (HeldKeys.Contains(EKeys::LeftShift) ? RootPhotoDashScale : 1.0);
		MoveCamera(Direction * Speed * Step);
	}

	if (GlideTime >= 0.0f)
	{
		GlideTime += Step;
		const float Progress = FMath::SmoothStep(0.0f, 1.0f, FMath::Min(GlideTime / RootPhotoGlideTime, 1.0f));
		const FRotator Turn = (GlideTarget.Rotation - GlideStart.Rotation).GetNormalized();
		CurrentView.Location = FMath::Lerp(GlideStart.Location, GlideTarget.Location, static_cast<double>(Progress));
		CurrentView.Rotation = GlideStart.Rotation + Turn * Progress;
		CurrentView.FieldOfView = FMath::Lerp(GlideStart.FieldOfView, GlideTarget.FieldOfView, Progress);
		TargetFieldOfView = CurrentView.FieldOfView;
		if (GlideTime >= RootPhotoGlideTime)
		{
			GlideTime = -1.0f;
		}
	}
	else
	{
		CurrentView.FieldOfView = FMath::FInterpTo(CurrentView.FieldOfView, TargetFieldOfView, Step, RootPhotoZoomSpeed);
	}
	ApplyCamera();

	// 게임이 멈춘 동안에는 엔진이 카메라를 새로 계산하지 않음
	if (PlayerController->IsPaused())
	{
		PlayerController->UpdateCameraManager(Step);
	}
}

void URootPhotoModeWidget::MoveCamera(const FVector& Offset)
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(RootPhotoCamera), false, GetOwningPlayerPawn());
	const FCollisionShape Shape = FCollisionShape::MakeSphere(RootPhotoCameraRadius);
	FVector Remaining = Offset;

	// 막히면 벽을 따라 미끄러지고, 구석에서는 멈춤
	for (int32 Count = 0; Count < RootPhotoMaxSlides && !Remaining.IsNearlyZero(); ++Count)
	{
		const FVector Start = CurrentView.Location;
		const FVector End = Limits.GetClosestPointTo(Start + Remaining);
		FHitResult Hit;
		const bool bBlocked = GetWorld()->SweepSingleByChannel(Hit, Start, End, FQuat::Identity, ECC_Camera, Shape, Params);
		if (bBlocked && Hit.bStartPenetrating && Hit.PenetrationDepth <= RootPhotoCameraRadius)
		{
			// 게임의 카메라는 이 구보다 벽에 더 가까이 붙으므로, 닿은 채로 시작하면 벽을 뚫지 않게 먼저 떼어 놓음
			CurrentView.Location += Hit.Normal * (Hit.PenetrationDepth + RootPhotoWallGap);
			continue;
		}
		if (!bBlocked || Hit.bStartPenetrating)
		{
			// 처음부터 무언가에 깊이 끼어 있었으면 빠져나올 수 있게 함
			CurrentView.Location = End;
			return;
		}
		CurrentView.Location = Hit.Location + Hit.ImpactNormal * RootPhotoWallGap;
		Remaining = FVector::VectorPlaneProject((End - Start) * (1.0 - Hit.Time), Hit.ImpactNormal);
	}
}

void URootPhotoModeWidget::ApplyCamera()
{
	Camera->SetActorLocationAndRotation(CurrentView.Location, CurrentView.Rotation);
	Camera->GetCameraComponent()->SetFieldOfView(CurrentView.FieldOfView);
	if (Sky.IsValid())
	{
		// 주인공 곁에서 찍을 때는 안개를 그대로 둠
		Sky->SetPhotoDistance(FVector::Dist(CurrentView.Location, StartView.Location));
	}
}

void URootPhotoModeWidget::ToggleSkyPanel()
{
	if (!Sky.IsValid())
	{
		return;
	}

	if (!SkyPanel)
	{
		SkyPanel = CreateWidget<URootPhotoSkyWidget>(this, URootPhotoSkyWidget::StaticClass());
		SkyPanel->OnChanged = [this](int32 Minute, URootWeatherData* Weather)
		{
			const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
			bSkyChanged = Weather != RootGameState->GetCurrentWeather() || Minute != FMath::FloorToInt32(RootGameState->GetMinuteOfDay());
			Sky->ShowPhotoSky(Minute, Weather);
		};
		UCanvasPanelSlot* SkySlot = CastChecked<UCanvasPanel>(WidgetTree->RootWidget)->AddChildToCanvas(SkyPanel);
		SkySlot->SetAnchors(FAnchors(0.5f, 1.0f));
		SkySlot->SetAlignment(FVector2D(0.5, 1.0));
		SkySlot->SetPosition(FVector2D(0.0, -RootPhotoPanelBottom - Panel->GetDesiredSize().Y - RootPhotoPanelGap));
		SkySlot->SetAutoSize(true);
		SkySlot->SetZOrder(RootPhotoPanelLayer);
		SkyPanel->SetVisibility(ESlateVisibility::Collapsed);
	}

	// 포즈 창과 자리가 겹침
	bSkyPanelOpen = !bSkyPanelOpen;
	if (bSkyPanelOpen && bPoseWheelOpen)
	{
		ClosePoseWheel(PoseIndex);
	}
	SkyButton->SetSelected(bSkyPanelOpen);
	URootUIMotion::Show(*SkyPanel, bSkyPanelOpen, ESlateVisibility::Visible);
}

void URootPhotoModeWidget::ShowNextTone()
{
	UCameraComponent* Lens = Camera->GetCameraComponent();
	ToneIndex = (ToneIndex + 1) % GetTones().Num();
	Lens->PostProcessSettings = PlainSettings;
	GetTones()[ToneIndex].Apply(Lens->PostProcessSettings);
	Lens->PostProcessBlendWeight = 1.0f;
	ToneButton->SetText(DescribeTone(ToneIndex));
}

bool URootPhotoModeWidget::IsHeroOnRight() const
{
	const APlayerController* PlayerController = GetOwningPlayer();
	const APawn* Hero = GetOwningPlayerPawn();
	FVector2D HeroPosition;
	int32 ScreenWidth = 0;
	int32 ScreenHeight = 0;
	PlayerController->GetViewportSize(ScreenWidth, ScreenHeight);

	// 거의 가운데에 있으면 늘 같은 쪽에 열리게 함
	return Hero && PlayerController->ProjectWorldLocationToScreen(Hero->GetActorLocation(), HeroPosition)
		&& HeroPosition.X > ScreenWidth * RootPhotoHeroRightSide;
}

bool URootPhotoModeWidget::CanPose() const
{
	const ARootCharacter* Hero = Cast<ARootCharacter>(GetOwningPlayerPawn());
	return Hero && !Hero->GetSitting()->IsSitting();
}

void URootPhotoModeWidget::TogglePoseWheel()
{
	if (bPoseWheelOpen)
	{
		ClosePoseWheel(PoseIndex);
		return;
	}

	const ARootCharacter* Hero = Cast<ARootCharacter>(GetOwningPlayerPawn());
	if (!Hero || !CanPose())
	{
		return;
	}

	if (!PoseWheel)
	{
		Poser = NewObject<URootPhotoPoser>(this);
		Poser->SetHero(*Hero);
		PoseWheel = CreateWidget<URootPoseWheelWidget>(this, URootPoseWheelWidget::StaticClass());
		PoseWheel->OnPointed = [this](int32 Pose) { Poser->ShowPose(Pose); };
		PoseWheel->OnChosen = [this](int32 Pose) { ClosePoseWheel(Pose); };
		PoseWheel->OnCancelled = [this]() { ClosePoseWheel(PoseIndex); };
		UCanvasPanelSlot* WheelSlot = CastChecked<UCanvasPanel>(WidgetTree->RootWidget)->AddChildToCanvas(PoseWheel);
		WheelSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		WheelSlot->SetOffsets(FMargin(0.0f));
		WheelSlot->SetZOrder(RootPoseWheelLayer);
		PoseWheel->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (bSkyPanelOpen)
	{
		ToggleSkyPanel();
	}

	// 포즈를 고르려면 주인공이 보여야 함
	if (!HiddenActors.IsEmpty())
	{
		ToggleHero();
	}
	bPoseWheelOpen = true;
	PoseWheel->Open(PoseIndex, IsHeroOnRight());
	PoseButton->SetSelected(true);
	URootUIMotion::Show(*PoseWheel, true, ESlateVisibility::SelfHitTestInvisible);
}

void URootPhotoModeWidget::ClosePoseWheel(int32 NewPose)
{
	PoseIndex = NewPose;
	bPoseWheelOpen = false;
	Poser->ShowPose(PoseIndex);
	PoseButton->SetSelected(false);
	URootUIMotion::Show(*PoseWheel, false);
}

void URootPhotoModeWidget::ToggleHero()
{
	const bool bHide = HiddenActors.IsEmpty();
	SetHeroHidden(bHide);
	HeroButton->SetText(bHide ? LOCTEXT("ShowHero", "주인공 보이기") : LOCTEXT("HideHero", "주인공 숨기기"));
}

void URootPhotoModeWidget::SetHeroHidden(bool bHidden)
{
	if (!bHidden)
	{
		for (const TWeakObjectPtr<AActor>& Actor : HiddenActors)
		{
			if (Actor.IsValid())
			{
				Actor->SetActorHiddenInGame(false);
			}
		}
		HiddenActors.Reset();
		return;
	}

	APawn* Hero = GetOwningPlayerPawn();
	if (!Hero)
	{
		return;
	}

	// 손에 든 무기처럼 따로 붙은 것도 함께 숨기되, 원래 숨어 있던 것은 건드리지 않음
	TArray<AActor*> Actors;
	Hero->GetAttachedActors(Actors, true, true);
	Actors.Add(Hero);
	for (AActor* Actor : Actors)
	{
		if (!Actor->IsHidden())
		{
			Actor->SetActorHiddenInGame(true);
			HiddenActors.Add(Actor);
		}
	}
}

void URootPhotoModeWidget::TogglePanel()
{
	bPanelShown = !bPanelShown;
	if (!bPanelShown && bSkyPanelOpen)
	{
		ToggleSkyPanel();
	}
	URootUIMotion::Show(*Panel, bPanelShown, ESlateVisibility::Visible);
	URootUIMotion::Show(*GuideMarks, bPanelShown);
}

void URootPhotoModeWidget::Shoot()
{
	if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetOwningPlayer()))
	{
		PlayerController->TakePhoto(false);
	}
}

void URootPhotoModeWidget::Leave()
{
	if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetOwningPlayer()))
	{
		PlayerController->CloseModal();
	}
}

FReply URootPhotoModeWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	HeldKeys.Add(Key);
	if (InKeyEvent.IsRepeat())
	{
		return FReply::Handled();
	}

	if (Key == EKeys::Escape && bPoseWheelOpen)
	{
		ClosePoseWheel(PoseIndex);
	}
	else if (Key == EKeys::Escape && bSkyPanelOpen)
	{
		ToggleSkyPanel();
	}
	else if (Key == EKeys::Escape || Key == FRootKeys::Get(ERootKey::Photo))
	{
		Leave();
	}
	else if (Key == EKeys::Y)
	{
		TogglePoseWheel();
	}
	else if (Key == EKeys::T && bPanelShown)
	{
		ToggleSkyPanel();
	}
	else if (Key == EKeys::SpaceBar || Key == EKeys::Enter || Key == FRootKeys::Get(ERootKey::Shot))
	{
		Shoot();
	}
	else if (Key == EKeys::H)
	{
		TogglePanel();
	}
	return FReply::Handled();
}

FReply URootPhotoModeWidget::NativeOnKeyUp(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	HeldKeys.Remove(InKeyEvent.GetKey());
	return Super::NativeOnKeyUp(InGeometry, InKeyEvent);
}

void URootPhotoModeWidget::NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnRemovedFromFocusPath(InFocusEvent);

	// 다른 프로그램으로 넘어가면 손을 뗀 것을 알 수 없음
	HeldKeys.Reset();
}

FReply URootPhotoModeWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// 끄는 동안 커서를 감추고 화면 끝에 닿아도 계속 돌 수 있게 함
	bTurning = true;
	return FReply::Handled().CaptureMouse(TakeWidget()).UseHighPrecisionMouseMovement(TakeWidget())
		.SetUserFocus(TakeWidget(), EFocusCause::Mouse);
}

FReply URootPhotoModeWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!bTurning)
	{
		return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
	}
	bTurning = false;
	return FReply::Handled().ReleaseMouseCapture();
}

FReply URootPhotoModeWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!bTurning || !HasMouseCapture())
	{
		bTurning = false;
		return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
	}

	const FVector2D Moved = InMouseEvent.GetCursorDelta();
	if (IsOrbiting())
	{
		GlideTime = -1.0f;
		Orbit(Moved.X * RootPhotoOrbitSpeed, -Moved.Y * RootPhotoOrbitSpeed);
		return FReply::Handled();
	}

	// 당겨 볼수록 조금씩 돌게 함
	const double Turn = RootPhotoTurnSpeed * CurrentView.FieldOfView / 90.0;
	GlideTime = -1.0f;
	CurrentView.Rotation.Yaw += Moved.X * Turn;
	CurrentView.Rotation.Pitch = FMath::Clamp(FRotator::NormalizeAxis(CurrentView.Rotation.Pitch) - Moved.Y * Turn, -90.0, RootPhotoMaxPitch);
	return FReply::Handled();
}

FReply URootPhotoModeWidget::NativeOnMouseWheel(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	GlideTime = -1.0f;
	TargetFieldOfView = FMath::Clamp(TargetFieldOfView * FMath::Pow(RootPhotoWheelScale, InMouseEvent.GetWheelDelta()),
		RootPhotoMinFieldOfView, RootPhotoMaxFieldOfView);
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
