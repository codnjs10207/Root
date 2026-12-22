#include "Core/RootGameMode.h"

#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerController.h"

ARootGameMode::ARootGameMode()
{
	DefaultPawnClass = ARootCharacter::StaticClass();
	PlayerControllerClass = ARootPlayerController::StaticClass();
	PlayerStateClass = ARootPlayerState::StaticClass();
	GameStateClass = ARootGameState::StaticClass();
}
