#include "Combat/RootAttackWarning.h"

#include "Combat/RootAttackArea.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// 바닥의 위로는 이만큼만 그려서 주인공의 다리나 벽에는 비치지 않음
	constexpr float RootWarningHeight = 8.0f;

	// 철망 바닥의 밑판까지 닿고, 도랑 아래의 쇳물에는 닿지 않는 깊이
	constexpr float RootWarningDepth = 44.0f;

	// 테두리의 빛이 번질 여유
	constexpr float RootWarningMargin = 30.0f;

	constexpr float RootWarningAppearTime = 0.08f;
	constexpr float RootWarningFadeTime = 0.18f;

	// 재질의 Color와 HotColor를 대신하는 색. 앞은 안쪽, 뒤는 테두리
	const FLinearColor RootRepairColor(0.02f, 0.75f, 0.10f);
	const FLinearColor RootRepairHotColor(0.25f, 1.0f, 0.35f);
}

URootAttackWarning::URootAttackWarning()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(
		TEXT("/Game/Root/Art/Effect/M_AttackWarning.M_AttackWarning"));
	SetDecalMaterial(MaterialFinder.Object);

	// 보스가 움직여도 예고한 자리는 그대로 남음
	SetUsingAbsoluteLocation(true);
	SetUsingAbsoluteRotation(true);
	SetUsingAbsoluteScale(true);
	SetFadeScreenSize(0.0f);
	SetVisibility(false);
}

void URootAttackWarning::Show(const FRootAttackArea& Area, float Duration, float Linger, ERootWarningColor Color)
{
	if (!Material)
	{
		Material = CreateDynamicMaterialInstance();
	}
	if (!Material)
	{
		return;
	}

	ElapsedTime = 0.0f;
	FillTime = FMath::Max(Duration, UE_KINDA_SMALL_NUMBER);
	LingerTime = Linger;

	// 데칼은 X축 쪽으로 비치므로 아래를 보게 눕힘
	const float HalfSize = FMath::Max(Area.Length, Area.HalfWidth) + RootWarningMargin;
	DecalSize = FVector((RootWarningHeight + RootWarningDepth) * 0.5f, HalfSize, HalfSize);
	const FVector Center = Area.Ground + FVector(0.0, 0.0, (RootWarningHeight - RootWarningDepth) * 0.5f);
	SetWorldLocationAndRotation(Center, FRotator(-90.0f, 0.0f, 0.0f));

	// 지난번에 쓴 색을 지워 재질의 기본 색으로 되돌림
	Material->ClearParameterValues();
	if (Color == ERootWarningColor::Repair)
	{
		Material->SetVectorParameterValue(TEXT("Color"), RootRepairColor);
		Material->SetVectorParameterValue(TEXT("HotColor"), RootRepairHotColor);
	}

	Material->SetVectorParameterValue(TEXT("Origin"), FLinearColor(Area.Ground));
	Material->SetVectorParameterValue(TEXT("Direction"), FLinearColor(Area.Direction));
	Material->SetScalarParameterValue(TEXT("Length"), Area.Length);
	Material->SetScalarParameterValue(TEXT("InnerRadius"), Area.InnerRadius);
	Material->SetScalarParameterValue(TEXT("HalfAngle"), FMath::DegreesToRadians(Area.HalfAngle));
	Material->SetScalarParameterValue(TEXT("HalfWidth"), Area.HalfWidth);
	Material->SetScalarParameterValue(TEXT("Fill"), 0.0f);
	Material->SetScalarParameterValue(TEXT("Alpha"), 0.0f);

	SetVisibility(true);
	SetComponentTickEnabled(true);
	MarkRenderStateDirty();
}

void URootAttackWarning::Hide()
{
	LingerTime = FMath::Min(LingerTime, ElapsedTime - FillTime);
}

void URootAttackWarning::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	ElapsedTime += DeltaTime;
	const float FadeStart = FillTime + LingerTime;
	if (!Material || ElapsedTime >= FadeStart + RootWarningFadeTime)
	{
		SetVisibility(false);
		SetComponentTickEnabled(false);
		return;
	}

	const float Appear = FMath::Min(ElapsedTime / RootWarningAppearTime, 1.0f);
	const float Fade = 1.0f - FMath::Max(ElapsedTime - FadeStart, 0.0f) / RootWarningFadeTime;
	Material->SetScalarParameterValue(TEXT("Fill"), FMath::Min(ElapsedTime / FillTime, 1.0f));
	Material->SetScalarParameterValue(TEXT("Alpha"), Appear * Fade);
}
