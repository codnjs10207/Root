#pragma once

#include "CoreMinimal.h"

class AActor;

// 이미 놓인 건물, 시설, 장식을 옮길 때 쓰는 공통 규칙. 재배치와 저장 불러오기가 함께 사용
namespace RootRelocation
{
	// 농사 타일처럼 묶음의 일부이면 함께 움직일 전체 액터를 반환
	AActor* GetWhole(AActor* Part);

	// 플레이어가 옮길 수 있는지 확인. 지형, 벽, 적, 던전에 놓인 것은 옮길 수 없음
	bool CanRelocate(const AActor& Target);

	// Target과 간격을 유지하며 함께 움직일 액터. 농장의 타일, 상인의 비행선, 출입구 앞의 도착 지점
	TArray<AActor*> GetLinkedActors(const AActor& Target);

	// Target이 NewTransform으로 옮겨 가면 Linked가 놓일 자리
	FTransform GetLinkedTransform(const AActor& Linked, const AActor& Target, const FTransform& NewTransform);

	void MoveTo(AActor& Target, const FTransform& NewTransform);
}
