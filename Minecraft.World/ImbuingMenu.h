#pragma once

#include "AbstractContainerMenu.h"

class Level;
class Inventory;
class Player;
class ImbuingContainer;
class ImbuingResultSlot;

// neoLegacy - the Imbuing Table's menu (Illager Invasion): three input slots (0 the enchanted item,
// 1 an enchanted book, 2 a Hallowed Gem), one result, then the player's inventory and hotbar.
// The rule itself is ImbuingRecipe::imbue. Mirrors GrindstoneMenu.
// UNCOMPILED (2026-12-15 staging).
class ImbuingMenu : public AbstractContainerMenu
{
	friend class ImbuingResultSlot;

public:
	static const int ITEM_SLOT = 0;
	static const int BOOK_SLOT = 1;
	static const int GEM_SLOT = 2;
	static const int RESULT_SLOT = 3;
	static const int INV_SLOT_START = RESULT_SLOT + 1;
	static const int INV_SLOT_END = INV_SLOT_START + 9 * 3;
	static const int USE_ROW_SLOT_START = INV_SLOT_END;
	static const int USE_ROW_SLOT_END = USE_ROW_SLOT_START + 9;

	// Container-data ids for the screen label (mirror AnvilMenu::DATA_TOTAL_COST).
	// Menu-local ids, not a global registry: 0/1 are this menu's own.
	static const int DATA_RESULT_ENCHANT = 0;
	static const int DATA_RESULT_LEVEL = 1;

	shared_ptr<Container> resultSlots;
	shared_ptr<ImbuingContainer> imbueSlots;

	// what the current result raised, for the screen's label (-1 = no result).
	// Synced to the client with sendData/setData, so the label does not depend on
	// the client recomputing the recipe.
	int resultEnchantId;
	int resultLevel;

private:
	Level *level;
	int x, y, z;

	// True only while consumeInputs() writes the three input slots, so the
	// intermediate half-consumed states never publish a result.
	bool m_consuming;

public:
	using AbstractContainerMenu::slotsChanged;

	ImbuingMenu(shared_ptr<Inventory> inventory, Level *level, int xt, int yt, int zt);

	void slotsChanged(shared_ptr<Container> container);
	void createResult();
	void addSlotListener(ContainerListener *listener);
	void setData(int id, int value);
	void removed(shared_ptr<Player> player);
	bool stillValid(shared_ptr<Player> player);
	shared_ptr<ItemInstance> quickMoveStack(shared_ptr<Player> player, int slotIndex);
	bool canTakeItemForPickAll(shared_ptr<ItemInstance> carried, Slot *target);

	// Re-runs the recipe on the CURRENT inputs and checks the stack in the result
	// slot is exactly what they make. This is the pickup gate (see ImbuingResultSlot).
	bool resultStillValid();

	// Uses up one of each input, then refreshes the result once. Callers must have
	// validated first; returns false (consuming nothing) if the inputs no longer imbue.
	bool consumeInputs();
};
