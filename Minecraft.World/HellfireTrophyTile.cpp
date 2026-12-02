#include "stdafx.h"
#include "net.minecraft.world.h"
#include "net.minecraft.world.entity.item.h"
#include "net.minecraft.world.item.h"
#include "net.minecraft.world.level.h"
#include "net.minecraft.world.level.tile.entity.h"
#include "net.minecraft.h"
#include "HellfireTrophyTile.h"
#include "HellfireTrophyTileEntity.h"

// neoLegacy - HellFire trophy (placeable, 2026-11-30). SkullTile pattern,
// FLOOR ONLY: the placed trophy is ~1 block tall and ~1 block wide (the
// 0.5-scale mini Soulfire boss), so the collision box is the full block.
HellfireTrophyTile::HellfireTrophyTile(int id) : BaseEntityTile(id, Material::decoration, isSolidRender() )
{
	setShape(0, 0, 0, 1, 1, 1);
}

int HellfireTrophyTile::getRenderShape()
{
	return SHAPE_INVISIBLE;
}

bool HellfireTrophyTile::isSolidRender(bool isServerLevel)
{
	return false;
}

bool HellfireTrophyTile::isCubeShaped()
{
	return false;
}

void HellfireTrophyTile::updateShape(LevelSource *level, int x, int y, int z, int forceData , shared_ptr<TileEntity> forceEntity)
{
	// Floor only: the trophy always sits on top of a block, full-block box.
	setShape(0, 0, 0, 1, 1, 1);
}

AABB *HellfireTrophyTile::getAABB(Level *level, int x, int y, int z)
{
	updateShape(level, x, y, z);
	return BaseEntityTile::getAABB(level, x, y, z);
}

shared_ptr<TileEntity> HellfireTrophyTile::newTileEntity(Level *level)
{
	return std::make_shared<HellfireTrophyTileEntity>();
}

int HellfireTrophyTile::cloneTileId(Level *level, int x, int y, int z)
{
	return Item::hellfire_trophy_Id;
}

int HellfireTrophyTile::cloneTileData(Level *level, int x, int y, int z)
{
	// The trophy has no aux variants; pick-block gives a plain item 636.
	return 0;
}

int HellfireTrophyTile::getSpawnResourcesAuxValue(int data)
{
	return data;
}

void HellfireTrophyTile::spawnResources(Level *level, int x, int y, int z, int data, float odds, int playerBonusLevel)
{
	// do nothing, resource is popped by onRemove
	// ... because the tile entity is removed prior to spawnResources
}

void HellfireTrophyTile::playerWillDestroy(Level *level, int x, int y, int z, int data, shared_ptr<Player> player)
{
	if (player->abilities.instabuild)
	{
		// prevent resource drop
		data |= NO_DROP_BIT;
		level->setData(x, y, z, data, Tile::UPDATE_NONE);
	}
	BaseEntityTile::playerWillDestroy(level, x, y, z, data, player);
}

void HellfireTrophyTile::onRemove(Level *level, int x, int y, int z, int id, int data)
{
	if (level->isClientSide) return;
	if ((data & NO_DROP_BIT) == 0)
	{
		shared_ptr<ItemInstance> item = std::make_shared<ItemInstance>(Item::hellfire_trophy_Id, 1, 0);
		popResource(level, x, y, z, item);
	}
	BaseEntityTile::onRemove(level, x, y, z, id, data);
}

int HellfireTrophyTile::getResource(int data, Random *random, int playerBonusLevel)
{
	return Item::hellfire_trophy_Id;
}

void HellfireTrophyTile::registerIcons(IconRegister *iconRegister)
{
	// None
}

Icon *HellfireTrophyTile::getTexture(int face, int data)
{
	// Invisible tile: never drawn as a block (the model comes from the
	// tile-entity renderer). Same fallback as the skull tile.
	return Tile::soulsand->getTexture(face);
}

wstring HellfireTrophyTile::getTileItemIconName()
{
	return getIconName();
}
