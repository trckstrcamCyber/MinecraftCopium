#include "stdafx.h"
#include "net.minecraft.world.item.h"
#include "ImbuingMenu.h"
#include "ImbuingContainer.h"

// UNCOMPILED (2026-12-15 staging).

ImbuingContainer::ImbuingContainer(ImbuingMenu *menu, int name, bool customName, int size) : SimpleContainer(name, L"", customName, size)
{
	m_menu = menu;
}

void ImbuingContainer::setChanged()
{
	SimpleContainer::setChanged();
	m_menu->slotsChanged(shared_from_this());
}

// slot 1 takes only enchanted books, slot 2 only Hallowed Gems, slot 0 anything else.
// (Slot numbers here are CONTAINER slots; ImbuingInputSlot stores its own and passes that,
// never the menu-wide Slot::index.)
bool ImbuingContainer::canPlaceItem(int slot, shared_ptr<ItemInstance> item)
{
	if (item == nullptr) return true;
	if (slot == ImbuingMenu::BOOK_SLOT) return item->id == Item::enchanted_book_Id;
	if (slot == ImbuingMenu::GEM_SLOT) return item->id == Item::hallowed_gem_Id;
	if (slot == ImbuingMenu::ITEM_SLOT) return item->id != Item::enchanted_book_Id && item->id != Item::hallowed_gem_Id;
	return false;
}
