#pragma once

#include "Audio/RootAudioSubsystem.h"
#include "Building/RootFurniture.h"
#include "CoreMinimal.h"
#include "Interaction/RootInteractable.h"
#include "RootJukebox.generated.h"

// 농장에 놓는 주크박스. 들어 본 곡을 골라 농장 음악 대신 틂
UCLASS()
class ROOT_API ARootJukebox : public ARootFurniture, public IRootInteractable
{
	GENERATED_BODY()

public:
	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

	// 고른 곡의 번호를 저장함
	virtual int32 GetSavedStage() const override { return Music == ERootMusic::None ? INDEX_NONE : static_cast<int32>(Music); }
	virtual void RestoreSavedStage(int32 SavedStage) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	// None이면 끔. 다른 주크박스에서 틀던 곡은 멈춤
	void SelectMusic(ERootMusic NewMusic);

	ERootMusic Music = ERootMusic::None;
};
