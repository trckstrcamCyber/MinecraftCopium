#pragma once

#include "SimpleContainer.h"

class ImbuingMenu;

// Holds the three Imbuing Table input slots: 0 the enchanted item, 1 the enchanted book, 2 the Hallowed Gem.
// Mirrors GrindstoneContainer, but each slot only takes its own kind of thing.
// UNCOMPILED (2026-12-15 staging).
class ImbuingContainer : public SimpleContainer, public enable_shared_from_this<ImbuingContainer>
{
private:
	ImbuingMenu *m_menu;

public:
	ImbuingContainer(ImbuingMenu *menu, int name, bool customName, int size);
	void setChanged();
	bool canPlaceItem(int slot, shared_ptr<ItemInstance> item);
};
