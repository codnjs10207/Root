#include "Core/RootPlayerState.h"

#include "Inventory/RootInventoryComponent.h"

ARootPlayerState::ARootPlayerState()
{
	Inventory = CreateDefaultSubobject<URootInventoryComponent>(TEXT("Inventory"));
}
