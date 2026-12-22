#include "Core/RootGameState.h"

void ARootGameState::AdvanceDay()
{
	++CurrentDay;
	OnDayChanged.Broadcast(CurrentDay);
}
