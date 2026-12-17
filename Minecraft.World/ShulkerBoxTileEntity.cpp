#include "stdafx.h"
#include "com.mojang.nbt.h"
#include "net.minecraft.world.level.h"
#include "net.minecraft.world.level.tile.h"
#include "net.minecraft.world.entity.player.h"
#include "net.minecraft.world.item.h"
#include "ContainerOpenPacket.h"
#include "SoundTypes.h"
#include "ShulkerBoxTileEntity.h"

ShulkerBoxTileEntity::ShulkerBoxTileEntity() : TileEntity()
{
	items = ItemInstanceArray(SLOT_COUNT);
	name = L"";
	skipDrop = false;
}

ShulkerBoxTileEntity::~ShulkerBoxTileEntity()
{
	delete[] items.data;
}

bool ShulkerBoxTileEntity::isEmpty()
{
	for (unsigned int i = 0; i < SLOT_COUNT; i++)
		if (items[i] != nullptr && items[i]->count > 0) return false;
	return true;
}

int ShulkerBoxTileEntity::getContainerType()
{
	return ContainerOpenPacket::SHULKER_BOX;
}

unsigned int ShulkerBoxTileEntity::getContainerSize()
{
	return SLOT_COUNT;
}

shared_ptr<ItemInstance> ShulkerBoxTileEntity::getItem(unsigned int slot)
{
	if (slot >= SLOT_COUNT) return nullptr;
	return items[slot];
}

shared_ptr<ItemInstance> ShulkerBoxTileEntity::removeItem(unsigned int slot, int count)
{
	if (slot >= SLOT_COUNT || items[slot] == nullptr) return nullptr;

	shared_ptr<ItemInstance> result;
	if (items[slot]->count <= count)
	{
		result = items[slot];
		items[slot] = nullptr;
	}
	else
	{
		result = items[slot]->remove(count);
		if (items[slot]->count == 0) items[slot] = nullptr;
	}
	setChanged();
	if (result->count <= 0) return nullptr;
	return result;
}

shared_ptr<ItemInstance> ShulkerBoxTileEntity::removeItemNoUpdate(int slot)
{
	if (slot < 0 || slot >= static_cast<int>(SLOT_COUNT)) return nullptr;
	shared_ptr<ItemInstance> item = items[slot];
	items[slot] = nullptr;
	return item;
}

void ShulkerBoxTileEntity::setItem(unsigned int slot, shared_ptr<ItemInstance> item)
{
	if (slot >= SLOT_COUNT) return;
	items[slot] = item;
	if (item != nullptr && item->count > getMaxStackSize()) item->count = getMaxStackSize();
	setChanged();
}

wstring ShulkerBoxTileEntity::getName()
{
	return name.empty() ? wstring(app.GetString(IDS_CONTAINER_SHULKER_BOX)) : name;
}

wstring ShulkerBoxTileEntity::getCustomName()
{
	return getName();
}

bool ShulkerBoxTileEntity::hasCustomName()
{
	// always send a title, otherwise the client would label the screen "Chest"
	return true;
}

void ShulkerBoxTileEntity::saveItems(CompoundTag *base)
{
	ListTag<CompoundTag> *listTag = new ListTag<CompoundTag>;
	for (unsigned int i = 0; i < SLOT_COUNT; i++)
	{
		if (items[i] != nullptr)
		{
			CompoundTag *tag = new CompoundTag();
			tag->putByte(L"Slot", static_cast<byte>(i));
			items[i]->save(tag);
			listTag->add(tag);
		}
	}
	base->put(L"Items", listTag);
}

void ShulkerBoxTileEntity::loadItems(CompoundTag *base)
{
	for (unsigned int i = 0; i < SLOT_COUNT; i++) items[i] = nullptr;
	if (!base->contains(L"Items")) return;

	ListTag<CompoundTag> *list = (ListTag<CompoundTag> *) base->getList(L"Items");
	for (int i = 0; i < list->size(); i++)
	{
		CompoundTag *tag = list->get(i);
		unsigned int slot = tag->getByte(L"Slot") & 0xff;
		if (slot < SLOT_COUNT) items[slot] = ItemInstance::fromTag(tag);
	}
}

void ShulkerBoxTileEntity::load(CompoundTag *base)
{
	TileEntity::load(base);
	loadItems(base);
	if (base->contains(L"CustomName")) name = base->getString(L"CustomName");
}

void ShulkerBoxTileEntity::save(CompoundTag *base)
{
	TileEntity::save(base);
	saveItems(base);
	if (!name.empty()) base->putString(L"CustomName", name);
}

int ShulkerBoxTileEntity::getMaxStackSize() const
{
	return Container::LARGE_MAX_STACK_SIZE;
}

bool ShulkerBoxTileEntity::stillValid(shared_ptr<Player> player)
{
	if (level == nullptr) return true; // client side copy behind the open screen
	if (level->getTileEntity(x, y, z) != shared_from_this()) return false;
	return player->distanceToSqr(x + 0.5, y + 0.5, z + 0.5) <= 8 * 8;
}

void ShulkerBoxTileEntity::setChanged()
{
	TileEntity::setChanged();
}

void ShulkerBoxTileEntity::startOpen()
{
	if (level == nullptr || level->isClientSide) return;
	level->playSound(x + 0.5, y + 0.5, z + 0.5, eSoundType_BLOCK_SHULKER_BOX_OPEN, 0.5f, level->random->nextFloat() * 0.1f + 0.9f);
}

void ShulkerBoxTileEntity::stopOpen()
{
	if (level == nullptr || level->isClientSide) return;
	level->playSound(x + 0.5, y + 0.5, z + 0.5, eSoundType_BLOCK_SHULKER_BOX_CLOSE, 0.5f, level->random->nextFloat() * 0.1f + 0.9f);
}

bool ShulkerBoxTileEntity::canPlaceItem(int slot, shared_ptr<ItemInstance> item)
{
	// no boxes inside boxes
	return item == nullptr || item->id != Tile::shulker_box_Id;
}

shared_ptr<TileEntity> ShulkerBoxTileEntity::clone()
{
	shared_ptr<ShulkerBoxTileEntity> result = std::make_shared<ShulkerBoxTileEntity>();
	TileEntity::clone(result);
	result->name = name;
	for (unsigned int i = 0; i < SLOT_COUNT; i++)
		if (items[i] != nullptr) result->items[i] = ItemInstance::clone(items[i]);
	return result;
}
