#include "stdafx.h"
#include "net.minecraft.world.inventory.h"
#include "net.minecraft.world.entity.player.h"
#include "net.minecraft.world.level.h"
#include "net.minecraft.world.level.tile.h"
#include "net.minecraft.world.item.h"
#include "EnchantmentHelper.h"
#include "ImbuingMenu.h"
#include "ImbuingContainer.h"
#include "ImbuingResultSlot.h"
#include "ImbuingRecipe.h"

// UNCOMPILED (2026-12-15). IDS_TILE_IMBUING_TABLE is in stringsGeneric.xml;
// strings.h is build-generated from the loc XML.

ImbuingMenu::ImbuingMenu(shared_ptr<Inventory> inventory, Level *level, int xt, int yt, int zt)
{
	resultSlots = std::make_shared<ResultContainer>();
	imbueSlots = std::make_shared<ImbuingContainer>(this, IDS_TILE_IMBUING_TABLE, false, 3);

	resultEnchantId = -1;
	resultLevel = 0;
	m_consuming = false;

	this->level = level;
	x = xt;
	y = yt;
	z = zt;

	// Slot x/y are legacy hints only (the SWF scene lays the slots out); kept in the
	// grindstone's row so any code that does read them sees a sane layout.
	// The result slot's CONTAINER slot is 0: ResultContainer holds one stack.
	// (GrindstoneMenu passes its menu RESULT_SLOT there and relies on ResultContainer
	// ignoring the index; 0 is correct either way.)
	addSlot(new ImbuingInputSlot(imbueSlots, ITEM_SLOT, 17, 47));
	addSlot(new ImbuingInputSlot(imbueSlots, BOOK_SLOT, 56, 47));
	addSlot(new ImbuingInputSlot(imbueSlots, GEM_SLOT, 95, 47));
	addSlot(new ImbuingResultSlot(this, resultSlots, 0, 144, 47));

	for (int y = 0; y < 3; y++)
	{
		for (int x = 0; x < 9; x++)
		{
			addSlot(new Slot(inventory, x + y * 9 + 9, 8 + x * 18, 84 + y * 18));
		}
	}
	for (int x = 0; x < 9; x++)
	{
		addSlot(new Slot(inventory, x, 8 + x * 18, 142));
	}
}

void ImbuingMenu::slotsChanged(shared_ptr<Container> container)
{
	AbstractContainerMenu::slotsChanged();

	if (container == imbueSlots && !m_consuming) createResult();
}

void ImbuingMenu::createResult()
{
	int enchantId = -1;
	int newLevel = 0;
	shared_ptr<ItemInstance> result = ImbuingRecipe::imbue(imbueSlots->getItem(ITEM_SLOT), imbueSlots->getItem(BOOK_SLOT), imbueSlots->getItem(GEM_SLOT), &enchantId, &newLevel);
	if (result == nullptr)
	{
		enchantId = -1;
		newLevel = 0;
	}
	resultEnchantId = enchantId;
	resultLevel = newLevel;
	resultSlots->setItem(0, result);
	broadcastChanges();
	if (!level->isClientSide)
	{
		sendData(DATA_RESULT_ENCHANT, resultEnchantId);
		sendData(DATA_RESULT_LEVEL, resultLevel);
	}
}

void ImbuingMenu::addSlotListener(ContainerListener *listener)
{
	AbstractContainerMenu::addSlotListener(listener);
	listener->setContainerData(this, DATA_RESULT_ENCHANT, resultEnchantId);
	listener->setContainerData(this, DATA_RESULT_LEVEL, resultLevel);
}

void ImbuingMenu::setData(int id, int value)
{
	if (id == DATA_RESULT_ENCHANT) resultEnchantId = value;
	else if (id == DATA_RESULT_LEVEL) resultLevel = value;
}

bool ImbuingMenu::resultStillValid()
{
	shared_ptr<ItemInstance> shown = resultSlots->getItem(0);
	if (shown == nullptr) return false;
	shared_ptr<ItemInstance> expected = ImbuingRecipe::imbue(imbueSlots->getItem(ITEM_SLOT), imbueSlots->getItem(BOOK_SLOT), imbueSlots->getItem(GEM_SLOT));
	if (expected == nullptr) return false;
	if (shown->id != expected->id || shown->count != expected->count || shown->getAuxValue() != expected->getAuxValue()) return false;

	// Compare enchantments as maps, not ItemInstance::matches(): the "ench" list
	// order comes from unordered_map iteration in setEnchantments(), and a result
	// that arrived over the network must not be rejected for tag ordering alone.
	unordered_map<int, int> *shownEnchants = EnchantmentHelper::getEnchantments(shown);
	unordered_map<int, int> *expectedEnchants = EnchantmentHelper::getEnchantments(expected);
	bool same = shownEnchants != nullptr && expectedEnchants != nullptr && *shownEnchants == *expectedEnchants;
	delete shownEnchants;
	delete expectedEnchants;
	return same;
}

bool ImbuingMenu::consumeInputs()
{
	// The result stack is already out of its slot when onTake() runs, so validate
	// the inputs themselves, not the (now empty) result slot.
	if (ImbuingRecipe::imbue(imbueSlots->getItem(ITEM_SLOT), imbueSlots->getItem(BOOK_SLOT), imbueSlots->getItem(GEM_SLOT)) == nullptr) return false;

	m_consuming = true;
	for (int i = ITEM_SLOT; i <= GEM_SLOT; i++)
	{
		shared_ptr<ItemInstance> s = imbueSlots->getItem(i);
		if (s == nullptr) continue;	// unreachable after the check above; never eat a partial set silently in a debug build
		if (s->count <= 1) imbueSlots->setItem(i, nullptr);
		else { s->count--; imbueSlots->setItem(i, s); }
	}
	m_consuming = false;
	createResult();
	return true;
}

// whatever was left in the input slots goes back to the player
void ImbuingMenu::removed(shared_ptr<Player> player)
{
	AbstractContainerMenu::removed(player);
	if (level->isClientSide) return;

	for (unsigned int i = 0; i < imbueSlots->getContainerSize(); i++)
	{
		shared_ptr<ItemInstance> item = imbueSlots->removeItemNoUpdate(static_cast<int>(i));
		if (item != nullptr)
		{
			player->drop(item);
		}
	}
}

bool ImbuingMenu::stillValid(shared_ptr<Player> player)
{
	// ContainerOpenPacket carries NO block coordinates (exact .cpp: id/type/size/
	// customName/entityId/title only), so the client menu is built at the player's
	// position, like Grindstone/Complex/Anvil. Exact Player::tick and
	// ServerPlayer::tick only call stillValid when !isClientSide; return true on
	// the client explicitly so the player-position coordinates can never close it.
	// The server menu has the real table coordinates and does the real check.
	if (level->isClientSide) return true;
	if (level->getTile(x, y, z) != Tile::imbuing_table_Id) return false;
	if (player->distanceToSqr(x + 0.5, y + 0.5, z + 0.5) > 8 * 8) return false;
	return true;
}

// Double-click "pick up all" must never sweep the result into a carried stack:
// the result is taken deliberately, one at a time, or not at all.
bool ImbuingMenu::canTakeItemForPickAll(shared_ptr<ItemInstance> carried, Slot *target)
{
	return target != slots.at(RESULT_SLOT);
}

shared_ptr<ItemInstance> ImbuingMenu::quickMoveStack(shared_ptr<Player> player, int slotIndex)
{
	shared_ptr<ItemInstance> clicked = nullptr;
	Slot *slot = slots.at(slotIndex);
	if (slot != nullptr && slot->hasItem())
	{
		shared_ptr<ItemInstance> stack = slot->getItem();
		clicked = stack->copy();

		if (slotIndex == RESULT_SLOT)
		{
			// AbstractContainerMenu::clicked() already asked mayPickup(), but
			// quickMoveStack is also reachable directly: revalidate here too.
			if (!resultStillValid())
			{
				return nullptr;
			}
			if (!moveItemStackTo(stack, INV_SLOT_START, USE_ROW_SLOT_END, true))
			{
				return nullptr;
			}
			slot->onQuickCraft(stack, clicked);
		}
		else if (slotIndex >= ITEM_SLOT && slotIndex <= GEM_SLOT)
		{
			if (!moveItemStackTo(stack, INV_SLOT_START, USE_ROW_SLOT_END, false))
			{
				return nullptr;
			}
		}
		else if (slotIndex >= INV_SLOT_START && slotIndex < USE_ROW_SLOT_END)
		{
			// each kind of thing goes to its own slot
			int target = ITEM_SLOT;
			if (stack->id == Item::enchanted_book_Id) target = BOOK_SLOT;
			else if (stack->id == Item::hallowed_gem_Id) target = GEM_SLOT;
			if (!moveItemStackTo(stack, target, target + 1, false))
			{
				return nullptr;
			}
		}
		if (stack->count == 0)
		{
			slot->set(nullptr);
		}
		else
		{
			slot->setChanged();
		}
		if (stack->count == clicked->count)
		{
			return nullptr;
		}
		else
		{
			slot->onTake(player, stack);
		}
	}
	return clicked;
}
