#include "stdafx.h"
#include "net.minecraft.world.inventory.h"
#include "net.minecraft.world.level.h"
#include "net.minecraft.world.entity.player.h"
#include "net.minecraft.world.item.h"
#include "SoundTypes.h"
#include "ImbuingResultSlot.h"
#include "ImbuingMenu.h"
#include "ImbuingContainer.h"

// UNCOMPILED (2026-12-15 staging).

ImbuingResultSlot::ImbuingResultSlot(ImbuingMenu *menu, shared_ptr<Container> container, int slot, int x, int y) : Slot(container, slot, x, y)
{
	m_menu = menu;
}

bool ImbuingResultSlot::mayPlace(shared_ptr<ItemInstance> item)
{
	return false;
}

// The real gate. AbstractContainerMenu::clicked() asks mayPickup() BEFORE removing
// the stack on the pickup, swap, throw, quick-move and pick-all paths, while onTake()
// runs after the player already has it -- so a stale or forged result must be refused
// here, by re-running the recipe on the current inputs. (Creative clone is the one
// path that does not ask; it is instabuild-only and consumes nothing, as everywhere.)
bool ImbuingResultSlot::mayPickup(shared_ptr<Player> player)
{
	return hasItem() && m_menu->resultStillValid();
}

void ImbuingResultSlot::onTake(shared_ptr<Player> player, shared_ptr<ItemInstance> carried)
{
	// Exactly one of each input, once, and only if they still imbue. consumeInputs()
	// suppresses the half-consumed intermediate results and refreshes once at the end.
	// Do not read `carried`: on the quick-move path it is the emptied result stack.
	if (!m_menu->consumeInputs()) return;

	if (!m_menu->level->isClientSide)
	{
		m_menu->level->playSound(m_menu->x + 0.5, m_menu->y + 0.5, m_menu->z + 0.5, eSoundType_RANDOM_ORB, 1.0f, 1.2f);
	}
}

bool ImbuingResultSlot::mayCombine(shared_ptr<ItemInstance> item)
{
	return false;
}

ImbuingInputSlot::ImbuingInputSlot(shared_ptr<Container> container, int slot, int x, int y) : Slot(container, slot, x, y)
{
	m_containerSlot = slot;
}

bool ImbuingInputSlot::mayPlace(shared_ptr<ItemInstance> item)
{
	return container->canPlaceItem(m_containerSlot, item);
}

// No 4J dye/repair combining inside the table: it would rewrite an input stack
// behind the recipe's back.
bool ImbuingInputSlot::mayCombine(shared_ptr<ItemInstance> item)
{
	return false;
}
