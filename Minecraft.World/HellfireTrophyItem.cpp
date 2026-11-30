#include "stdafx.h"
#include "net.minecraft.world.level.h"
#include "net.minecraft.world.entity.player.h"
#include "net.minecraft.world.level.tile.h"
#include "net.minecraft.world.level.tile.entity.h"
#include "net.minecraft.h"
#include "net.minecraft.world.h"
#include "HellfireTrophyItem.h"
#include "HellfireTrophyTileEntity.h"
#include "Item.h"
#include "Tile.h"
#include "Mth.h"
#include "Facing.h"
#include "net.minecraft.stats.h"

HellfireTrophyItem::HellfireTrophyItem(int id) : Item(id)
{
	setMaxDamage(0);
}

bool HellfireTrophyItem::useOn(shared_ptr<ItemInstance> instance, shared_ptr<Player> player, Level *level, int x, int y, int z, int face, float clickX, float clickY, float clickZ, bool bTestUseOnOnly)
{
	// neoLegacy - HellFire trophy (placeable, 2026-11-30). FLOOR ONLY:
	// the trophy only places on the top face of a block. Any other face
	// does nothing (the item is not consumed, no block is placed).
	if (face != Facing::UP) return false;
	if (!level->getMaterial(x, y, z)->isSolid()) return false;

	y++;

	if (!player->mayUseItemAt(x, y, z, face, instance)) return false;

	if (!Tile::hellfireTrophy->mayPlace(level, x, y, z)) return false;

	if(!bTestUseOnOnly)
	{
		level->setTileAndData(x, y, z, Tile::hellfire_trophy_Id, Facing::UP, Tile::UPDATE_CLIENTS);

		// Floor placement: rotation from the placing player's yaw, skull style.
		int rot = Mth::floor(((player->yRot) * 16) / 360 + 0.5) & 15;

		shared_ptr<TileEntity> trophyTE = level->getTileEntity(x, y, z);
		shared_ptr<HellfireTrophyTileEntity> trophy = dynamic_pointer_cast<HellfireTrophyTileEntity>(trophyTE);

		if (trophy != nullptr)
		{
			trophy->setRotation(rot);
		}

		instance->count--;
	}
	return true;
}

bool HellfireTrophyItem::mayPlace(Level *level, int x, int y, int z, int face, shared_ptr<Player> player, shared_ptr<ItemInstance> item)
{
	// Floor only: only the top face is a valid placement.
	if (face != Facing::UP) return false;

	y++;

	return level->mayPlace(Tile::hellfire_trophy_Id, x, y, z, false, face, nullptr, item);
}
