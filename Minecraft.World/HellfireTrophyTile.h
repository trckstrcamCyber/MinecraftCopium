#pragma once

#include "BaseEntityTile.h"

class HellfireTrophyTileEntity;

// neoLegacy - HellFire trophy (placeable, 2026-11-30). The placed trophy
// block. SkullTile pattern, FLOOR ONLY: SHAPE_INVISIBLE (the model is
// drawn by HellfireTrophyTileRenderer from the tile entity), non-solid,
// non-cube. Breaking it drops item 636; pick-block gives item 636.
class HellfireTrophyTile : public BaseEntityTile
{
	friend class Tile;
public:
	static const int NO_DROP_BIT = 0x8;

	HellfireTrophyTile(int id);

public:
	using BaseEntityTile::onRemove;

	int getRenderShape();
	bool isSolidRender(bool isServerLevel = false);
	bool isCubeShaped();
	void updateShape(LevelSource *level, int x, int y, int z, int forceData = -1, shared_ptr<TileEntity> forceEntity = shared_ptr<TileEntity>());
	AABB *getAABB(Level *level, int x, int y, int z);
	shared_ptr<TileEntity> newTileEntity(Level *level);
	int cloneTileId(Level *level, int x, int y, int z);
	int cloneTileData(Level *level, int x, int y, int z);
	int getSpawnResourcesAuxValue(int data);
	void spawnResources(Level *level, int x, int y, int z, int data, float odds, int playerBonusLevel);
	void playerWillDestroy(Level *level, int x, int y, int z, int data, shared_ptr<Player> player);
	void onRemove(Level *level, int x, int y, int z, int id, int data);
	int getResource(int data, Random *random, int playerBonusLevel);

public:
	void registerIcons(IconRegister *iconRegister);
	Icon *getTexture(int face, int data);
	wstring getTileItemIconName();
};
