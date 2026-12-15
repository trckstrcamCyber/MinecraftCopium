#pragma once
#include "IUIScene_AbstractContainerMenu.h"
#include "../../../Minecraft.World/net.minecraft.world.inventory.ContainerListener.h"

// The 0-indexed inventory column that lines up with each top-row slot.
// Navigation hints only (the SWF lays the slots out; C++ reads real positions
// via getXPos/getWidth): three inputs left, result right. Sanity-check against
// the final SWF layout in-game. UNCOMPILED (2026-12-15).
#define IMBUING_SCENE_ITEM_SLOT_UP_OFFSET 2
#define IMBUING_SCENE_ITEM_SLOT_DOWN_OFFSET 2
#define IMBUING_SCENE_BOOK_SLOT_UP_OFFSET 3
#define IMBUING_SCENE_BOOK_SLOT_DOWN_OFFSET 3
#define IMBUING_SCENE_GEM_SLOT_UP_OFFSET 4
#define IMBUING_SCENE_GEM_SLOT_DOWN_OFFSET 4
#define IMBUING_SCENE_RESULT_SLOT_UP_OFFSET 6
#define IMBUING_SCENE_RESULT_SLOT_DOWN_OFFSET 6

class Inventory;
class ImbuingMenu;

class IUIScene_ImbuingMenu : public virtual IUIScene_AbstractContainerMenu, public net_minecraft_world_inventory::ContainerListener
{
protected:
	shared_ptr<Inventory> m_inventory;
	ImbuingMenu *m_imbuingMenu;

protected:
	IUIScene_ImbuingMenu();

	virtual ESceneSection GetSectionAndSlotInDirection( ESceneSection eSection, ETapState eTapDirection, int *piTargetX, int *piTargetY );
	int getSectionStartOffset(ESceneSection eSection);
	bool IsSectionSlotList( ESceneSection eSection );

	void handleTick() {}

	// ContainerListener: label data arrives on the menu itself via
	// ClientConnection::handleContainerSetData -> ImbuingMenu::setData, and the
	// scene polls it in updateCostLabel(). Empty here, as in Grindstone.
	void refreshContainer(AbstractContainerMenu *container, vector<shared_ptr<ItemInstance> > *items) {}
	void slotChanged(AbstractContainerMenu *container, int slotIndex, shared_ptr<ItemInstance> item) {}
	void setContainerData(AbstractContainerMenu *container, int id, int value) {}
};
