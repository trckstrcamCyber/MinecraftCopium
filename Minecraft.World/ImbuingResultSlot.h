#pragma once

#include "Slot.h"

class ImbuingMenu;

// The Imbuing Table's output slot: nothing can be put in it; taking the imbued item uses up
// one of the item, the book and the Hallowed Gem it was made from.
// UNCOMPILED (2026-12-15 staging).
class ImbuingResultSlot : public Slot
{
private:
	ImbuingMenu *m_menu;

public:
	ImbuingResultSlot(ImbuingMenu *menu, shared_ptr<Container> container, int slot, int x, int y);

	bool mayPlace(shared_ptr<ItemInstance> item);
	bool mayPickup(shared_ptr<Player> player);
	void onTake(shared_ptr<Player> player, shared_ptr<ItemInstance> carried);
	virtual bool mayCombine(shared_ptr<ItemInstance> item);
};

// An input slot that asks its container what it accepts (slot 1 only enchanted books,
// slot 2 only Hallowed Gems, slot 0 the rest). Stores its CONTAINER slot number:
// Slot::index is the menu-wide index assigned by addSlot() and must not be used here.
class ImbuingInputSlot : public Slot
{
private:
	int m_containerSlot;

public:
	ImbuingInputSlot(shared_ptr<Container> container, int slot, int x, int y);

	bool mayPlace(shared_ptr<ItemInstance> item);
	virtual bool mayCombine(shared_ptr<ItemInstance> item);
};
