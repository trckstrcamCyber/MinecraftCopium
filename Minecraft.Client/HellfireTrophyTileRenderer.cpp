#include "stdafx.h"
#include "HellfireTrophyTileRenderer.h"
#include "HellFireModel.h"
#include "Textures.h"
#include "../Minecraft.World/HellfireTrophyTileEntity.h"
#include "../Minecraft.World/net.minecraft.h"
#include "../Minecraft.World/net.minecraft.world.level.tile.h"

HellfireTrophyTileRenderer::HellfireTrophyTileRenderer()
{
}

HellfireTrophyTileRenderer::~HellfireTrophyTileRenderer()
{
}

void HellfireTrophyTileRenderer::render(shared_ptr<TileEntity> _trophy, double x, double y, double z, float a, bool setColor, float alpha, bool useCompiled)
{
	shared_ptr<HellfireTrophyTileEntity> trophy = dynamic_pointer_cast<HellfireTrophyTileEntity>(_trophy);
	if (trophy == nullptr) return;

	// neoLegacy - HellFire trophy (placeable, 2026-11-30). FLOOR ONLY.
	// Same 0.5 scale as the drop/hand branches: the ~2-block Soulfire
	// model renders ~1 block tall with its feet at the block base, centred
	// in the block and rotated by the placement rotation. No -1 axis flip:
	// the hand/drop branches render the model without one, so the placed
	// form matches them. Rotation direction is a tuning knob — check in game
	// that the trophy faces the way the placing player faced.
	float rot = static_cast<float>(trophy->getRotation() * 360 / 16.0f);

	static ResourceLocation soulfireLocation(TN_MOB_HELLFIRE_SOULFIRE);

	glPushMatrix();
	glDisable(GL_CULL_FACE);

	glTranslatef(static_cast<float>(x) + 0.5f, static_cast<float>(y), static_cast<float>(z) + 0.5f);
	glRotatef(rot, 0.0f, 1.0f, 0.0f);

	glEnable(GL_RESCALE_NORMAL);
	glScalef(0.5f, 0.5f, 0.5f);

	glEnable(GL_ALPHA_TEST);

	bindTexture(&soulfireLocation);
	HellFireModel::getTrophyModel()->renderSoulfireTrophy(1.0f / 16.0f, useCompiled);

	glPopMatrix();
}
