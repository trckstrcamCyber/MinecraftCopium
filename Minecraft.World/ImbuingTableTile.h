#pragma once

// neoLegacy - Imbuing Table (Illager Invasion)
//
// A solid block that opens the Imbuing screen (ImbuingMenu): an enchanted item, an enchanted book and
// a Hallowed Gem make the item's enchantment one level stronger, past its normal maximum (see
// ImbuingRecipe). Real Illager Invasion full-cube textures: front on north/west,
// side on east/south (upstream asymmetric model), plus dedicated top/bottom.
// Full cube, no tile entity: the menu's inputs are transient and drop on close.
// UNCOMPILED (2026-12-15 staging).

#include "Tile.h"

class Player;
class ChunkRebuildData;

class ImbuingTableTile : public Tile
{
	friend class Tile;
	friend class ChunkRebuildData;
private:
	Icon *iconTop;
	Icon *iconBottom;
	Icon *iconFront;

protected:
	ImbuingTableTile(int id);

public:
	using Tile::getTexture;
	using Tile::getColor;
	using Tile::TestUse;

	Icon *getTexture(int face, int data);
	void registerIcons(IconRegister *iconRegister);

	virtual bool TestUse();
	bool use(Level *level, int x, int y, int z, shared_ptr<Player> player, int clickedFace, float clickX, float clickY, float clickZ, bool soundOnly = false);
};
