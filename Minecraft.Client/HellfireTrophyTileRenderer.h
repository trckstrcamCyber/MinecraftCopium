#pragma once

#include "TileEntityRenderer.h"

// neoLegacy - HellFire trophy (placeable, 2026-11-30). Draws the placed
// trophy: the mini Soulfire boss model (HellFireModel::renderSoulfireTrophy)
// standing on the floor of its block, rotated by the tile entity's
// rotation. FLOOR ONLY — no wall case.
class HellfireTrophyTileRenderer : public TileEntityRenderer
{
public:
	HellfireTrophyTileRenderer();
	~HellfireTrophyTileRenderer();

	void render(shared_ptr<TileEntity> trophy, double x, double y, double z, float a, bool setColor, float alpha, bool useCompiled = true);
};
