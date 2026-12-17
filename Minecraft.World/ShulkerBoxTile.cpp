#include "stdafx.h"
#include "com.mojang.nbt.h"
#include "net.minecraft.world.level.h"
#include "net.minecraft.world.level.tile.h"
#include "net.minecraft.world.entity.h"
#include "net.minecraft.world.entity.player.h"
#include "net.minecraft.world.inventory.h"
#include "net.minecraft.world.item.h"
#include "DyePowderItem.h"
#include "IconRegister.h"
#include "ShulkerBoxTileEntity.h"
#include "ShulkerBoxTile.h"

ShulkerBoxTile::ShulkerBoxTile(int id) : BaseEntityTile(id, Material::stone)
{
	setLightBlock(255); // a full solid cube
	for (int i = 0; i < 16; ++i)
	{
		topIcons[i] = nullptr;
		sideIcons[i] = nullptr;
	}
}

shared_ptr<TileEntity> ShulkerBoxTile::newTileEntity(Level *level)
{
	return std::make_shared<ShulkerBoxTileEntity>();
}

Icon *ShulkerBoxTile::getTexture(int face, int data)
{
	data &= 15;
	return (face == Facing::UP || face == Facing::DOWN) ? topIcons[data] : sideIcons[data];
}

void ShulkerBoxTile::registerIcons(IconRegister *iconRegister)
{
	for (int i = 0; i < 16; ++i)
	{
		const wstring colour = DyePowderItem::COLOR_TEXTURES[15 - i];
		topIcons[i] = iconRegister->registerIcon(L"shulker_top_" + colour);
		sideIcons[i] = iconRegister->registerIcon(L"shulker_side_" + colour);
	}
}

bool ShulkerBoxTile::use(Level *level, int x, int y, int z, shared_ptr<Player> player, int clickedFace, float clickX, float clickY, float clickZ, bool soundOnly)
{
	if (soundOnly) return false;

	// Recolour in place, which cannot lose the contents
	shared_ptr<ItemInstance> held = player->inventory->getSelected();
	if (held != nullptr && held->id == Item::dye_Id)
	{
		int colour = 15 - (held->getAuxValue() & 15);
		if (colour != (level->getData(x, y, z) & 15))
		{
			if (!level->isClientSide)
			{
				level->setData(x, y, z, colour, Tile::UPDATE_CLIENTS);
				if (!player->abilities.instabuild && --held->count <= 0)
					player->inventory->setItem(player->inventory->selected, nullptr);
			}
			return true;
		}
	}

	if (level->isClientSide) return true;
	if (level->isSolidBlockingTile(x, y + 1, z)) return true; // no room for the lid

	shared_ptr<ShulkerBoxTileEntity> box = dynamic_pointer_cast<ShulkerBoxTileEntity>(level->getTileEntity(x, y, z));
	if (box != nullptr) player->openContainer(box);
	return true;
}

void ShulkerBoxTile::setPlacedBy(Level *level, int x, int y, int z, shared_ptr<LivingEntity> by, shared_ptr<ItemInstance> itemInstance)
{
	if (itemInstance == nullptr) return;
	shared_ptr<ShulkerBoxTileEntity> box = dynamic_pointer_cast<ShulkerBoxTileEntity>(level->getTileEntity(x, y, z));
	if (box == nullptr) return;

	CompoundTag *tag = itemInstance->getTag();
	if (tag != nullptr && tag->contains(L"BlockEntityTag")) box->loadItems(tag->getCompound(L"BlockEntityTag"));
	if (itemInstance->hasCustomHoverName()) box->setCustomName(itemInstance->getHoverName());
	box->setChanged();
}

void ShulkerBoxTile::playerWillDestroy(Level *level, int x, int y, int z, int data, shared_ptr<Player> player)
{
	if (!level->isClientSide && player->abilities.instabuild)
	{
		shared_ptr<ShulkerBoxTileEntity> box = dynamic_pointer_cast<ShulkerBoxTileEntity>(level->getTileEntity(x, y, z));
		if (box != nullptr && box->isEmpty()) box->setSkipDrop();
	}
	BaseEntityTile::playerWillDestroy(level, x, y, z, data, player);
}

void ShulkerBoxTile::onRemove(Level *level, int x, int y, int z, int id, int data)
{
	// also called when only the data changes; the box is still there then
	if (level->getTile(x, y, z) == this->id) return;

	shared_ptr<ShulkerBoxTileEntity> box = dynamic_pointer_cast<ShulkerBoxTileEntity>(level->getTileEntity(x, y, z));
	if (box != nullptr && !box->getSkipDrop())
	{
		shared_ptr<ItemInstance> item = std::make_shared<ItemInstance>(Tile::shulker_box_Id, 1, data & 15);
		if (!box->isEmpty())
		{
			CompoundTag *contents = new CompoundTag();
			box->saveItems(contents);
			CompoundTag *tag = new CompoundTag();
			tag->putCompound(L"BlockEntityTag", contents);
			item->setTag(tag);
		}
		if (!box->getRealName().empty()) item->setHoverName(box->getRealName());
		popResource(level, x, y, z, item);
		level->updateNeighbourForOutputSignal(x, y, z, id);
	}
	BaseEntityTile::onRemove(level, x, y, z, id, data);
}

int ShulkerBoxTile::getResourceCount(Random *random)
{
	return 0; // the drop, with its contents, happens in onRemove
}

bool ShulkerBoxTile::hasAnalogOutputSignal()
{
	return true;
}

int ShulkerBoxTile::getAnalogOutputSignal(Level *level, int x, int y, int z, int dir)
{
	shared_ptr<ShulkerBoxTileEntity> box = dynamic_pointer_cast<ShulkerBoxTileEntity>(level->getTileEntity(x, y, z));
	return AbstractContainerMenu::getRedstoneSignalFromContainer(box);
}
