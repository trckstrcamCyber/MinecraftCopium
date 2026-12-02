#include "stdafx.h"
#include "CowRenderer.h"
#include "../Minecraft.World/Cow.h"

ResourceLocation CowRenderer::COW_LOCATION = ResourceLocation(TN_MOB_COW);

CowRenderer::CowRenderer(Model *model, float shadow) : MobRenderer(model, shadow)
{
}

void CowRenderer::render(shared_ptr<Entity> _mob, double x, double y, double z, float rot, float a)
{
	shared_ptr<Cow> cow = dynamic_pointer_cast<Cow>(_mob);
	if (cow != nullptr && cow->isAngry())
	{
		glPushAttrib(GL_CURRENT_BIT);
		glColor4f(1.0f, 0.58f, 0.58f, 1.0f);
		MobRenderer::render(_mob, x, y, z, rot, a);
		glPopAttrib();
		return;
	}
	MobRenderer::render(_mob, x, y, z, rot, a);
}

ResourceLocation *CowRenderer::getTextureLocation(shared_ptr<Entity> mob)
{
    return &COW_LOCATION;
}