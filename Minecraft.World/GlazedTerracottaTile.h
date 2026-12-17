#pragma once

#include "Tile.h"

// neoLegacy - Glazed Terracotta: 16 colours spread over four tile ids (201..204), four per id.
// data bits 0-1 = colour within the id, bits 2-3 = compass direction the top of the pattern
// points (0 north, 1 east, 2 south, 3 west).
// Colour numbers are Java order (0 white .. 15 black), the same as stained hardened clay data,
// so smelting maps one to one.
class GlazedTerracottaTile : public Tile
{
private:
	static const int PER_ID = 4;
	int firstColor;
	Icon *icons[PER_ID];

public:
	GlazedTerracottaTile(int id);

	static int getColor(int tileId, int data) { return (tileId - Tile::glazed_terracotta_Id) * PER_ID + (data & 3); }

	virtual Icon *getTexture(int face, int data) override;
	virtual int getSpawnResourcesAuxValue(int data) override;
	virtual int cloneTileData(Level *level, int x, int y, int z) override;
	virtual void setPlacedBy(Level *level, int x, int y, int z, shared_ptr<LivingEntity> by, shared_ptr<ItemInstance> itemInstance) override;
	virtual void registerIcons(IconRegister *iconRegister) override;

protected:
	virtual shared_ptr<ItemInstance> getSilkTouchItemInstance(int data) override;
};
