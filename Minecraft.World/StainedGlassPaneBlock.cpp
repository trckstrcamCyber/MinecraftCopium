#include "stdafx.h"
#include <string>
#include "net.minecraft.world.h"
#include "net.minecraft.world.item.h"
#include "StainedGlassPaneBlock.h"
#include "IconRegister.h"

Icon *StainedGlassPaneBlock::ICONS[StainedGlassPaneBlock::ICONS_COUNT];
Icon *StainedGlassPaneBlock::EDGE_ICONS[StainedGlassPaneBlock::ICONS_COUNT];
Icon *StainedGlassPaneBlock::CTM_ICONS[StainedGlassPaneBlock::ICONS_COUNT][16];

StainedGlassPaneBlock::StainedGlassPaneBlock(int id) : ThinFenceTile(id, L"glass", L"glass_pane_top", Material::glass, false)
{
}

Icon *StainedGlassPaneBlock::getIconTexture(int face, int data)
{
	return ICONS[data % ICONS_COUNT];
}

Icon *StainedGlassPaneBlock::getEdgeTexture(int data)
{
	return EDGE_ICONS[~data & 0xF];
}

Icon *StainedGlassPaneBlock::getTexture(int face, int data)
{
	return getIconTexture(face, ~data & 0xf);
}

int StainedGlassPaneBlock::getSpawnResourcesAuxValue(int data)
{
	return data;
}

int StainedGlassPaneBlock::getItemAuxValueForBlockData(int data)
{
	return (data & 0xf);
}


int StainedGlassPaneBlock::getRenderLayer()
{
	return 3;
}

void StainedGlassPaneBlock::registerIcons(IconRegister *iconRegister)
{
	ThinFenceTile::registerIcons(iconRegister);
	for (int i = 0; i < ICONS_COUNT; i++)
	{
		ICONS[i] = iconRegister->registerIcon(getIconName() + L"_" + DyePowderItem::COLOR_TEXTURES[getItemAuxValueForBlockData(i)]);
		EDGE_ICONS[i] = iconRegister->registerIcon(getIconName() + L"_pane_top_" + DyePowderItem::COLOR_TEXTURES[getItemAuxValueForBlockData(i)]);
	}
	// neoLegacy - Connected stained-glass panes (Dec 4): reuse the
	// stained-glass CTM icons (terrain rows 43-58, one tile per colour
	// per edge mask), same names as StainedGlassBlock so pane and block
	// share tiles for a colour.
	for (int i = 0; i < ICONS_COUNT; i++)
	{
		for (int m = 0; m < 16; m++)
		{
			wstring name = L"glass_ctm_" + DyePowderItem::COLOR_TEXTURES[i] + L"_" + std::to_wstring(m);
			CTM_ICONS[i][m] = iconRegister->registerIcon(name);
		}
	}
}

Icon *StainedGlassPaneBlock::getTexture(LevelSource *level, int x, int y, int z, int face)
{
	// neoLegacy - Connected stained-glass panes (Dec 4): same mask as
	// the clear pane (top=8 above, bottom=4 below, left=2 north/west,
	// right=1 south/east), but a neighbour only counts if it is the
	// same-colour stained pane or the same-colour stained glass block.
	int data = level->getData(x, y, z);
	int colorIdx = (~data & 0xf);
	int mask = 0;
	int t, d;
	// above
	t = level->getTile(x, y + 1, z);
	if (t == Tile::stained_glass_pane_Id || t == Tile::stained_glass_Id)
	{
		d = level->getData(x, y + 1, z);
		if ((~d & 0xf) == colorIdx) mask |= 8;
	}
	// below
	t = level->getTile(x, y - 1, z);
	if (t == Tile::stained_glass_pane_Id || t == Tile::stained_glass_Id)
	{
		d = level->getData(x, y - 1, z);
		if ((~d & 0xf) == colorIdx) mask |= 4;
	}
	// north
	t = level->getTile(x, y, z - 1);
	if (t == Tile::stained_glass_pane_Id || t == Tile::stained_glass_Id)
	{
		d = level->getData(x, y, z - 1);
		if ((~d & 0xf) == colorIdx) mask |= 2;
	}
	// west
	t = level->getTile(x - 1, y, z);
	if (t == Tile::stained_glass_pane_Id || t == Tile::stained_glass_Id)
	{
		d = level->getData(x - 1, y, z);
		if ((~d & 0xf) == colorIdx) mask |= 2;
	}
	// south
	t = level->getTile(x, y, z + 1);
	if (t == Tile::stained_glass_pane_Id || t == Tile::stained_glass_Id)
	{
		d = level->getData(x, y, z + 1);
		if ((~d & 0xf) == colorIdx) mask |= 1;
	}
	// east
	t = level->getTile(x + 1, y, z);
	if (t == Tile::stained_glass_pane_Id || t == Tile::stained_glass_Id)
	{
		d = level->getData(x + 1, y, z);
		if ((~d & 0xf) == colorIdx) mask |= 1;
	}
	Icon *ctm = CTM_ICONS[colorIdx][mask];
	if (ctm != nullptr) return ctm;
	return Tile::getTexture(level, x, y, z, face);
}
