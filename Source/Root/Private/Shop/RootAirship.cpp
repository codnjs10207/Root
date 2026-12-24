#include "Shop/RootAirship.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	struct FRootPropeller
	{
		const TCHAR* Name;
		bool bLarge;
		FVector Location;
		float Yaw;
		float Scale;
	};

	// SM_Airship에서 프로펠러 축이 있는 자리
	const FRootPropeller RootPropellers[] = {
		{TEXT("SternPropeller"), true, FVector(-399.0f, 0.0f, 150.0f), 180.0f, 1.0f},
		{TEXT("EnginePropeller"), true, FVector(-126.0f, 0.0f, 33.0f), 180.0f, 0.38f},
		{TEXT("RightPropeller"), false, FVector(-14.0f, 160.0f, 482.0f), 90.0f, 1.0f},
		{TEXT("LeftPropeller"), false, FVector(-14.0f, -160.0f, 482.0f), -90.0f, 1.0f},
	};
}

ARootAirship::ARootAirship()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> HullMesh(TEXT("/Game/Root/Art/Props/SM_Airship.SM_Airship"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> LargeMesh(TEXT("/Game/Root/Art/Props/SM_AirshipPropA.SM_AirshipPropA"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SideMesh(TEXT("/Game/Root/Art/Props/SM_AirshipPropB.SM_AirshipPropB"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(TEXT("/Game/Root/Art/Props/M_Airship.M_Airship"));

	Hull = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Hull"));
	Hull->SetupAttachment(SceneRoot);
	Hull->SetStaticMesh(HullMesh.Object);
	Hull->SetMaterial(0, MaterialFinder.Object);

	// 머리 위에 떠 있으므로 길과 카메라를 막지 않음
	Hull->SetCollisionProfileName(TEXT("NoCollision"));
	Hull->SetCanEverAffectNavigation(false);

	for (const FRootPropeller& Info : RootPropellers)
	{
		UStaticMeshComponent* Propeller = CreateDefaultSubobject<UStaticMeshComponent>(Info.Name);
		Propeller->SetupAttachment(Hull);
		Propeller->SetStaticMesh(Info.bLarge ? LargeMesh.Object : SideMesh.Object);
		Propeller->SetMaterial(0, MaterialFinder.Object);
		Propeller->SetRelativeLocationAndRotation(Info.Location, FRotator(0.0f, Info.Yaw, 0.0f));
		Propeller->SetRelativeScale3D(FVector(Info.Scale));
		Propeller->SetCollisionProfileName(TEXT("NoCollision"));
		Propeller->SetCanEverAffectNavigation(false);
		Propellers.Add(Propeller);
	}
}

void ARootAirship::SetPresent(bool bPresent)
{
	SetActorHiddenInGame(!bPresent);
	SetActorTickEnabled(bPresent);
}

void ARootAirship::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	SwayTime = FMath::Fmod(SwayTime + DeltaTime, BobPeriod);
	const float Phase = SwayTime / BobPeriod * UE_TWO_PI;
	Hull->SetRelativeLocationAndRotation(
		FVector(0.0f, 0.0f, FMath::Sin(Phase) * BobHeight),
		FRotator(FMath::Cos(Phase) * 0.8f, 0.0f, FMath::Sin(Phase) * 1.4f));

	PropellerAngle = FMath::Fmod(PropellerAngle + PropellerSpeed * DeltaTime, 360.0f);
	for (int32 Index = 0; Index < Propellers.Num(); ++Index)
	{
		Propellers[Index]->SetRelativeRotation(FRotator(0.0f, RootPropellers[Index].Yaw, PropellerAngle));
	}
}
