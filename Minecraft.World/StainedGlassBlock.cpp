#include "stdafx.h"
#include "net.minecraft.world.item.h"
#include "net.minecraft.world.h"
#include "StainedGlassBlock.h"
#include "IconRegister.h"

Icon *StainedGlassBlock::ICONS[StainedGlassBlock::ICONS_LENGTH];
Icon *StainedGlassBlock::CTM_ICONS[StainedGlassBlock::ICONS_LENGTH][16];

StainedGlassBlock::StainedGlassBlock(int id, Material *material) : HalfTransparentTile(id, L"glass", material, false)
{
}

Icon *StainedGlassBlock::getTexture(int face, int data)
{
	return ICONS[data % ICONS_LENGTH];
}

int StainedGlassBlock::getSpawnResourcesAuxValue(int data)
{
	return data;
}

int StainedGlassBlock::getItemAuxValueForBlockData(int data)
{
	return (~data & 0xf);
}


int StainedGlassBlock::getRenderLayer()
{
	return 3;
}

void StainedGlassBlock::registerIcons(IconRegister *iconRegister)
{
	for (int i = 0; i < ICONS_LENGTH; i++)
	{
		ICONS[i] = iconRegister->registerIcon(getIconName() + L"_" + DyePowderItem::COLOR_TEXTURES[getItemAuxValueForBlockData(i)]);
	}
	// neoLegacy - Connected stained glass (Dec 4): register the 16 CTM tiles
	// per colour (terrain rows 43-58, col = edge mask).
	for (int i = 0; i < ICONS_LENGTH; i++)
	{
		for (int m = 0; m < 16; m++)
		{
			wstring name = L"glass_ctm_" + DyePowderItem::COLOR_TEXTURES[i] + L"_" + to_wstring(m);
			CTM_ICONS[i][m] = iconRegister->registerIcon(name);
		}
	}
}

Icon *StainedGlassBlock::getTexture(LevelSource *level, int x, int y, int z, int face)
{
	// neoLegacy - Connected stained glass (Dec 4): same edge-mask CTM as clear
	// glass, but a neighbour only connects when it is stained glass of the
	// SAME colour (same data). Bit set = connected (no border on that edge):
	// top=8, bottom=4, left=2, right=1. Texture directions follow the Java UV
	// convention (u left-to-right, v top-to-bottom as seen from outside).
	int data = level->getData(x, y, z);
	int dxT, dyT, dzT, dxB, dyB, dzB, dxL, dyL, dzL, dxR, dyR, dzR;
	switch (face)
	{
	case 0:
	case 1:
		dxT = 0; dyT = 0; dzT = -1; dxB = 0; dyB = 0; dzB = 1;
		dxL = -1; dyL = 0; dzL = 0; dxR = 1; dyR = 0; dzR = 0;
		break;
	case 2:
		dxT = 0; dyT = 1; dzT = 0; dxB = 0; dyB = -1; dzB = 0;
		dxL = 1; dyL = 0; dzL = 0; dxR = -1; dyR = 0; dzR = 0;
		break;
	case 3:
		dxT = 0; dyT = 1; dzT = 0; dxB = 0; dyB = -1; dzB = 0;
		dxL = -1; dyL = 0; dzL = 0; dxR = 1; dyR = 0; dzR = 0;
		break;
	case 4:
		dxT = 0; dyT = 1; dzT = 0; dxB = 0; dyB = -1; dzB = 0;
		dxL = 0; dyL = 0; dzL = -1; dxR = 0; dyR = 0; dzR = 1;
		break;
	case 5:
	default:
		dxT = 0; dyT = 1; dzT = 0; dxB = 0; dyB = -1; dzB = 0;
		dxL = 0; dyL = 0; dzL = 1; dxR = 0; dyR = 0; dzR = -1;
		break;
	}
	auto connects = [&](int nx, int ny, int nz) {
		return level->getTile(nx, ny, nz) == Tile::stained_glass_Id
			&& level->getData(nx, ny, nz) == data;
	};
	int mask = 0;
	if (connects(x + dxT, y + dyT, z + dzT)) mask |= 8;
	if (connects(x + dxB, y + dyB, z + dzB)) mask |= 4;
	if (connects(x + dxL, y + dyL, z + dzL)) mask |= 2;
	if (connects(x + dxR, y + dyR, z + dzR)) mask |= 1;
	int colorIdx = getItemAuxValueForBlockData(data);
	Icon *ctm = CTM_ICONS[colorIdx][mask];
	return ctm ? ctm : getTexture(face, data);
}

int StainedGlassBlock::getResourceCount(Random *random) 
{
	return 0;
}

bool StainedGlassBlock::isSilkTouchable()
{
	return true;
}

bool StainedGlassBlock::isCubeShaped()
{
	return false;
}
