#include "stdafx.h"
#include <string>
#include "GlassTile.h"
#include "Facing.h"
#include "IconRegister.h"

GlassTile::GlassTile(int id, Material *material, bool allowSame) : HalfTransparentTile(id, L"glass", material, allowSame)
{
	for (int i = 0; i < 16; i++) ctmIcons[i] = nullptr;
}

void GlassTile::registerIcons(IconRegister *iconRegister)
{
	HalfTransparentTile::registerIcons(iconRegister);
	for (int i = 0; i < 16; i++)
	{
		ctmIcons[i] = iconRegister->registerIcon(std::wstring(L"glass_ctm_") + std::to_wstring(i));
	}
}

Icon *GlassTile::getTexture(LevelSource *level, int x, int y, int z, int face)
{
	// neoLegacy - Connected glass (Dec 4): pick a CTM tile for this face
	// from the neighbours in the face's plane, so touching glass blocks
	// share edges and read as one continuous sheet. The mask bits are
	// top=8, bottom=4, left=2, right=1 (1 = connected / no border); the
	// terrain holds one tile per mask at row 42, col = mask. Per-face
	// neighbour offsets follow the renderer's UV orientation (Java
	// convention: u left-to-right, v top-to-bottom as seen from outside
	// the face).
	static const int edgeOff[6][4][3] = {
		{ {0,0,-1}, {0,0,1}, {-1,0,0}, {1,0,0} },  // DOWN
		{ {0,0,-1}, {0,0,1}, {-1,0,0}, {1,0,0} },  // UP
		{ {0,1,0}, {0,-1,0}, {1,0,0}, {-1,0,0} },  // NORTH
		{ {0,1,0}, {0,-1,0}, {-1,0,0}, {1,0,0} },  // SOUTH
		{ {0,1,0}, {0,-1,0}, {0,0,-1}, {0,0,1} },  // WEST
		{ {0,1,0}, {0,-1,0}, {0,0,1}, {0,0,-1} },  // EAST
	};
	static const int edgeBit[4] = { 8, 4, 2, 1 };  // top, bottom, left, right
	if (face < 0 || face > 5) return Tile::getTexture(level, x, y, z, face);
	int mask = 0;
	for (int e = 0; e < 4; e++)
	{
		int nx = x + edgeOff[face][e][0];
		int ny = y + edgeOff[face][e][1];
		int nz = z + edgeOff[face][e][2];
		if (level->getTile(nx, ny, nz) == Tile::glass_Id) mask |= edgeBit[e];
	}
	Icon *ctm = ctmIcons[mask];
	if (ctm != nullptr) return ctm;
	return Tile::getTexture(level, x, y, z, face);
}

int GlassTile::getResourceCount(Random *random)
{
	return 0;
}

int GlassTile::getRenderLayer()
{
	return 0;
}

bool GlassTile::isSolidRender()
{
	return false;
}

bool GlassTile::isCubeShaped()
{
	return false;
}

bool GlassTile::isSilkTouchable()
{
	return true;
}