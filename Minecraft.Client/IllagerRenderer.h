#pragma once
#include "HumanoidMobRenderer.h"

class BookModel;

// neoLegacy - draws the illagers that share IllagerModel (Vindicator, Evoker). Each type has its own skin.
class IllagerRenderer : public HumanoidMobRenderer
{
private:
	static ResourceLocation VINDICATOR_LOCATION;
	static ResourceLocation EVOKER_LOCATION;
	static ResourceLocation PILLAGER_LOCATION;
	static ResourceLocation PROVOKER_LOCATION;
	static ResourceLocation SORCERER_LOCATION;
	static ResourceLocation ALCHEMIST_LOCATION;
	static ResourceLocation ARCHIVIST_LOCATION;
	static ResourceLocation NECROMANCER_LOCATION;
	static ResourceLocation BASHER_LOCATION;
	static ResourceLocation MARAUDER_LOCATION;
	static ResourceLocation INQUISITOR_LOCATION;
	static ResourceLocation FIRECALLER_LOCATION;
	static ResourceLocation INVOKER_LOCATION;
	static ResourceLocation BOOK_LOCATION;

	BookModel *bookModel;	// the Archivist's floating book

public:
	// texW / texH: the skin's size; hatKind: an IllagerModel::Hat (0 none, 1 the Sorcerer's wizard hat, 2 the Alchemist's brim)
	// extras: IllagerModel::Extra flags (taller robe, shoulder pads, staff)
	IllagerRenderer(int texW = 64, int texH = 64, int hatKind = 0, int extras = 0);
	virtual ~IllagerRenderer();

	// feeds the Invoker's boss bar, draws the mob, then the Archivist's floating book
	virtual void render(shared_ptr<Entity> mob, double x, double y, double z, float rot, float a);

protected:
	virtual void additionalRendering(shared_ptr<LivingEntity> mob, float a);
	virtual void createArmorParts();
	virtual ResourceLocation *getTextureLocation(shared_ptr<Entity> mob);
};
