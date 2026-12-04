#pragma once

#include "HalfTransparentTile.h"

class StainedGlassBlock : public HalfTransparentTile
{
	friend class ChunkRebuildData;
private:
	static const int ICONS_LENGTH = 16;
	static Icon *ICONS[ICONS_LENGTH];
	// neoLegacy - Connected stained glass (Dec 4): CTM tiles, [colour][edge mask].
	static Icon *CTM_ICONS[ICONS_LENGTH][16];

public:
	StainedGlassBlock(int id, Material *material);

	Icon *getTexture(int face, int data);
	Icon *getTexture(LevelSource *level, int x, int y, int z, int face);
	int getSpawnResourcesAuxValue(int data);
	static int getItemAuxValueForBlockData(int data);
	int getRenderLayer();
	void registerIcons(IconRegister *iconRegister);
	int getResourceCount(Random *random);

protected:
	bool isSilkTouchable();

public:
	bool isCubeShaped();
};