#include "stdafx.h"
#include "CowRenderer.h"
#include "../Minecraft.World/Cow.h"

ResourceLocation CowRenderer::COW_LOCATION = ResourceLocation(TN_MOB_COW);
ResourceLocation CowRenderer::ANGRY_COW_LOCATION = ResourceLocation(TN_MOB_COW_ANGRY);

CowRenderer::CowRenderer(Model *model, float shadow) : MobRenderer(model, shadow)
{
}

void CowRenderer::render(shared_ptr<Entity> _mob, double x, double y, double z, float rot, float a)
{
	MobRenderer::render(_mob, x, y, z, rot, a);
}

void CowRenderer::renderModel(shared_ptr<LivingEntity> mob, float wp, float ws, float bob, float headRotMinusBodyRot, float headRotx, float scale)
{
	// neoLegacy - Angry cows now render with the angry texture (see
	// getTextureLocation); the old red tint is gone.
	LivingEntityRenderer::renderModel(mob, wp, ws, bob, headRotMinusBodyRot, headRotx, scale);
}

ResourceLocation *CowRenderer::getTextureLocation(shared_ptr<Entity> mob)
{
	shared_ptr<Cow> cow = dynamic_pointer_cast<Cow>(mob);
	if (cow != nullptr && cow->isAngry())
		return &ANGRY_COW_LOCATION;
	return &COW_LOCATION;
}