#pragma once
#include "MobRenderer.h"

class CowRenderer : public MobRenderer
{
private:
	static ResourceLocation COW_LOCATION;
	static ResourceLocation ANGRY_COW_LOCATION;

public:
	CowRenderer(Model *model, float shadow);

	virtual void render(shared_ptr<Entity> _mob, double x, double y, double z, float rot, float a);
protected:
	virtual void renderModel(shared_ptr<LivingEntity> mob, float wp, float ws, float bob, float headRotMinusBodyRot, float headRotx, float scale);
	virtual ResourceLocation *getTextureLocation(shared_ptr<Entity> mob);
};