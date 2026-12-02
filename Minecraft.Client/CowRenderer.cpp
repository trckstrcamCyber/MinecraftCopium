#include "stdafx.h"
#include "CowRenderer.h"
#include "../Minecraft.World/Cow.h"

ResourceLocation CowRenderer::COW_LOCATION = ResourceLocation(TN_MOB_COW);

CowRenderer::CowRenderer(Model *model, float shadow) : MobRenderer(model, shadow)
{
}

void CowRenderer::render(shared_ptr<Entity> _mob, double x, double y, double z, float rot, float a)
{
	MobRenderer::render(_mob, x, y, z, rot, a);
}

void CowRenderer::renderModel(shared_ptr<LivingEntity> mob, float wp, float ws, float bob, float headRotMinusBodyRot, float headRotx, float scale)
{
	shared_ptr<Cow> cow = dynamic_pointer_cast<Cow>(mob);
	if (cow != nullptr && cow->isAngry())
	{
		glPushAttrib(GL_CURRENT_BIT);
		glColor4f(1.0f, 0.58f, 0.58f, 1.0f);
		LivingEntityRenderer::renderModel(mob, wp, ws, bob, headRotMinusBodyRot, headRotx, scale);
		glPopAttrib();
		return;
	}
	LivingEntityRenderer::renderModel(mob, wp, ws, bob, headRotMinusBodyRot, headRotx, scale);
}

ResourceLocation *CowRenderer::getTextureLocation(shared_ptr<Entity> mob)
{
    return &COW_LOCATION;
}