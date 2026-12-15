#pragma once

// neoLegacy - Imbuing Table (Illager Invasion)
//
// A solid block that opens the Imbuing screen (ImbuingMenu): an enchanted item, an enchanted book and
// a Hallowed Gem make the item's enchantment one level stronger, past its normal maximum (see
// ImbuingRecipe). Like the Complex Table it borrows existing textures -- the enchanting table's top,
// side and bottom, tinted violet by the getColor() overrides -- so no atlas cell is touched.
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

protected:
	ImbuingTableTile(int id);

public:
	using Tile::getTexture;
	using Tile::getColor;
	using Tile::TestUse;

	Icon *getTexture(int face, int data);
	void registerIcons(IconRegister *iconRegister);

	// the violet tint, in the world and (the item forms ask a different overload) in the inventory
	int getColor() const;
	int getColor(LevelSource *level, int x, int y, int z);
	int getColor(LevelSource *level, int x, int y, int z, int data);
	int getColor(int auxData);

	virtual bool TestUse();
	bool use(Level *level, int x, int y, int z, shared_ptr<Player> player, int clickedFace, float clickX, float clickY, float clickZ, bool soundOnly = false);
};
