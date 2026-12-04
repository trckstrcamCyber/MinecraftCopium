#pragma once
#include "HalfTransparentTile.h"

class Random;

class GlassTile : public HalfTransparentTile
{
public:
	using HalfTransparentTile::isSolidRender;

	GlassTile(int id, Material *material, bool allowSame);
	virtual int getResourceCount(Random *random);
	virtual int getRenderLayer();
	virtual bool isSolidRender();
	virtual bool isCubeShaped();
	virtual bool isSilkTouchable();
	virtual void registerIcons(IconRegister *iconRegister);
	virtual Icon *getTexture(LevelSource *level, int x, int y, int z, int face);

private:
	// neoLegacy - Connected glass (Dec 4): the 16 edge-mask tiles from the
	// Clean Connected Glass pack (OptiFine CTM reduced to one tile per way
	// neighbours can connect), stitched into terrain.png row 42, col = mask.
	// getTexture() picks one per face from the neighbours, so touching
	// glass blocks share edges and read as one continuous sheet.
	Icon *ctmIcons[16];
};
