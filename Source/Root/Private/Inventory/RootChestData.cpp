#include "Inventory/RootChestData.h"

int32 URootChestData::PickGrade() const
{
	float TotalWeight = 0.0f;
	for (const FRootChestGrade& Grade : Grades)
	{
		TotalWeight += Grade.Weight;
	}

	float Roll = FMath::FRand() * TotalWeight;
	for (int32 Index = 0; Index < Grades.Num(); ++Index)
	{
		Roll -= Grades[Index].Weight;
		if (Roll <= 0.0f)
		{
			return Index;
		}
	}
	return Grades.Num() - 1;
}
