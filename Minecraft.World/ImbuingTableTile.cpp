#include "stdafx.h"
#include "net.minecraft.world.entity.player.h"
#include "net.minecraft.world.level.h"
#include "net.minecraft.world.h"
#include "net.minecraft.h"
#include "ImbuingTableTile.h"

// UNCOMPILED (2026-12-15).


ImbuingTableTile::ImbuingTableTile(int id) : Tile(id, Material::stone)
{
	iconTop = nullptr;
	iconBottom = nullptr;
	iconFront = nullptr;
}

Icon *ImbuingTableTile::getTexture(int face, int data)
{
	if (face == Facing::UP) return iconTop;
	if (face == Facing::DOWN) return iconBottom;
	if (face == Facing::NORTH || face == Facing::WEST) return iconFront;
	return icon;
}

// Illager Invasion textures (terrain.png row 59, cols 0-3)
void ImbuingTableTile::registerIcons(IconRegister *iconRegister)
{
	icon = iconRegister->registerIcon(L"imbuing_table_side");
	iconTop = iconRegister->registerIcon(L"imbuing_table_top");
	iconBottom = iconRegister->registerIcon(L"imbuing_table_bottom");
	iconFront = iconRegister->registerIcon(L"imbuing_table_front");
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
