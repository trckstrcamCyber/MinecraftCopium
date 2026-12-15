#include "stdafx.h"
#include "net.minecraft.world.entity.player.h"
#include "net.minecraft.world.level.h"
#include "net.minecraft.world.h"
#include "net.minecraft.h"
#include "ImbuingTableTile.h"

// UNCOMPILED (2026-12-15).

static const int TINT = 0xB08CFF;	// one violet for the in-world and the item path

ImbuingTableTile::ImbuingTableTile(int id) : Tile(id, Material::stone)
{
	iconTop = nullptr;
	iconBottom = nullptr;
}

Icon *ImbuingTableTile::getTexture(int face, int data)
{
	if (face == Facing::UP) return iconTop;
	if (face == Facing::DOWN) return iconBottom;
	return icon;
}

// the enchanting table's textures (the same names EnchantmentTableTile registers)
void ImbuingTableTile::registerIcons(IconRegister *iconRegister)
{
	icon = iconRegister->registerIcon(L"enchantment_side");
	iconTop = iconRegister->registerIcon(L"enchantment_top");
	iconBottom = iconRegister->registerIcon(L"enchantment_bottom");
}

// Exact Tile.cpp: every getColor overload returns 0xffffff independently
// (the 4J data overload does NOT delegate), so tint all of them.
int ImbuingTableTile::getColor() const
{
	return TINT;
}

int ImbuingTableTile::getColor(LevelSource *level, int x, int y, int z)
{
	return TINT;
}

int ImbuingTableTile::getColor(LevelSource *level, int x, int y, int z, int data)
{
	return TINT;
}

int ImbuingTableTile::getColor(int auxData)
{
	return TINT;
}

bool ImbuingTableTile::TestUse()
{
	return true;
}

bool ImbuingTableTile::use(Level *level, int x, int y, int z, shared_ptr<Player> player, int clickedFace, float clickX, float clickY, float clickZ, bool soundOnly/*=false*/)
{
	if (soundOnly) return false;
	if (level->isClientSide)
	{
		return true;
	}
	player->startImbuing(x, y, z);
	return true;
}
