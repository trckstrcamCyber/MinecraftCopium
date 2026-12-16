#pragma once

// neoLegacy - Magic Fire (Illager Invasion). UNCOMPILED (2026-12-15 staging).
//
// Deliberately NOT a FireTile: the mod block does not spread, burn blocks up,
// age, or light portals. It needs a sturdy top face below, hurts anything
// standing in it except illagers for 3 (no lasting burn), drops nothing, and
// removes itself at one scheduled tick 300-399 ticks after placement when
// doFireTick is on (with it off it reschedules and persists).

#include "Tile.h"

class Random;
class ChunkRebuildData;

class MagicFireTile : public Tile
{
	friend class Tile;
	friend class ChunkRebuildData;
private:
	Icon *icons[2];

protected:
	MagicFireTile(int id);

public:
	using Tile::getTexture;
	using Tile::mayPlace;
	using Tile::mayPick;

	virtual AABB *getAABB(Level *level, int x, int y, int z);
	virtual bool blocksLight();
	virtual bool isSolidRender(bool isServerLevel = false);
	virtual bool isCubeShaped();
	virtual int getRenderShape();
	virtual int getResourceCount(Random *random);
	virtual bool mayPick();
	virtual bool canSurvive(Level *level, int x, int y, int z);
	virtual bool mayPlace(Level *level, int x, int y, int z);
	virtual void onPlace(Level *level, int x, int y, int z);
	virtual void neighborChanged(Level *level, int x, int y, int z, int type);
	virtual void tick(Level *level, int x, int y, int z, Random *random);
	virtual bool canInstantlyTick();
	virtual void entityInside(Level *level, int x, int y, int z, shared_ptr<Entity> entity);
	virtual void animateTick(Level *level, int x, int y, int z, Random *random);

	void registerIcons(IconRegister *iconRegister);
	Icon *getTextureLayer(int layer);
	Icon *getTexture(int face, int data);
};
