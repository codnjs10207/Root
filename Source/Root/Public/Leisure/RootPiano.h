#pragma once

#include "CoreMinimal.h"
#include "Leisure/RootActivitySpot.h"
#include "RootPiano.generated.h"

USTRUCT(BlueprintType)
struct FRootPianoSong
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Piano")
	FText Name;

	UPROPERTY(EditAnywhere, Category = "Piano")
	TObjectPtr<USoundBase> Sound;
};

// 음악당의 피아노. 의자에 앉아 곡을 골라 침
UCLASS()
class ROOT_API ARootPiano : public ARootActivitySpot
{
	GENERATED_BODY()

protected:
	virtual void Perform(ARootCharacter& Visitor) override;

	UPROPERTY(EditAnywhere, Category = "Piano")
	TArray<FRootPianoSong> Songs;

private:
	void Play(ARootCharacter& Visitor, const FRootPianoSong& Song);
};
