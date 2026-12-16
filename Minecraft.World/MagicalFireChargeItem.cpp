#include "stdafx.h"
#include "net.minecraft.world.level.h"
#include "net.minecraft.world.entity.player.h"
#include "net.minecraft.world.item.h"
#include "net.minecraft.world.h"
#include "SoundTypes.h"
#include "MagicalFireChargeItem.h"
#include "MagicFireTile.h"
#include "Tile.h"

// UNCOMPILED (2026-12-15).

MagicalFireChargeItem::MagicalFireChargeItem(int id) : Item(id)
{
}

bool MagicalFireChargeItem::useOn(shared_ptr<ItemInstance> instance, shared_ptr<Player> player, Level *level, int x, int y, int z, int face, float clickX, float clickY, float clickZ, bool bTestUseOnOnly)
{
	if (level->isClientSide)
	{
		return true;
	}

	if (face == 0) y--;
	if (face == 1) y++;
	if (face == 2) z--;
	if (face == 3) z++;
	if (face == 4) x--;
	if (face == 5) x++;

	if (!player->mayUseItemAt(x, y, z, face, instance))
	{
		return false;
	}

	// The mod needs canSurvive (sturdy top face below) plus the vanilla
	// canBePlacedAt check; the legacy equivalent of the second is an empty or
	// replaceable target (Tile::mayPlace's own occupant rule).
	int targetType = level->getTile(x, y, z);
	Tile *target = (targetType >= 0 && targetType < Tile::TILE_NUM_COUNT) ? Tile::tiles[targetType] : nullptr;
	bool canBePlacedAt = (targetType == 0) || (target != nullptr && target->material->isReplaceable());
	if (!canBePlacedAt || !Tile::magicFire->canSurvive(level, x, y, z))
	{
		return false;
	}

	// 4J-PB - Adding a test only version to allow tooltips to be displayed
	if (bTestUseOnOnly)
	{
		return true;
	}

	// The mod plays the vanilla fire-charge sound; this is the tree's own.
	level->playSound(x + 0.5, y + 0.5, z + 0.5, eSoundType_FIRE_NEWIGNITE, 1, (random->nextFloat() - random->nextFloat()) * 0.2f + 1.0f);
	level->setTileAndUpdate(x, y, z, Tile::magic_fire_Id);

	if (!player->abilities.instabuild)
	{
		instance->count--;
	}
	return true;
}
