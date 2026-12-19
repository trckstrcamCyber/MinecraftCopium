#include "stdafx.h"
#include "IllagerRenderer.h"
#include "IllagerModel.h"
#include "ZombieModel.h"
#include "BookModel.h"
#include "BossMobGuiInfo.h"
#include "EntityRenderDispatcher.h"
#include "../Minecraft.World/net.minecraft.world.entity.monster.h"
#include "../Minecraft.World/Illager.h"
#include "../Minecraft.World/Invoker.h"
#include "../Minecraft.World/Mth.h"

ResourceLocation IllagerRenderer::VINDICATOR_LOCATION = ResourceLocation(TN_MOB_VINDICATOR);
ResourceLocation IllagerRenderer::EVOKER_LOCATION = ResourceLocation(TN_MOB_EVOKER);
ResourceLocation IllagerRenderer::PILLAGER_LOCATION = ResourceLocation(TN_MOB_PILLAGER);
ResourceLocation IllagerRenderer::PROVOKER_LOCATION = ResourceLocation(TN_MOB_PROVOKER);
ResourceLocation IllagerRenderer::SORCERER_LOCATION = ResourceLocation(TN_MOB_SORCERER);
ResourceLocation IllagerRenderer::ALCHEMIST_LOCATION = ResourceLocation(TN_MOB_ALCHEMIST);
ResourceLocation IllagerRenderer::ARCHIVIST_LOCATION = ResourceLocation(TN_MOB_ARCHIVIST);
ResourceLocation IllagerRenderer::NECROMANCER_LOCATION = ResourceLocation(TN_MOB_NECROMANCER);
ResourceLocation IllagerRenderer::BASHER_LOCATION = ResourceLocation(TN_MOB_BASHER);
ResourceLocation IllagerRenderer::MARAUDER_LOCATION = ResourceLocation(TN_MOB_MARAUDER);
ResourceLocation IllagerRenderer::INQUISITOR_LOCATION = ResourceLocation(TN_MOB_INQUISITOR);
ResourceLocation IllagerRenderer::FIRECALLER_LOCATION = ResourceLocation(TN_MOB_FIRECALLER);
ResourceLocation IllagerRenderer::INVOKER_LOCATION = ResourceLocation(TN_MOB_INVOKER);
ResourceLocation IllagerRenderer::BOOK_LOCATION = ResourceLocation(TN_ITEM_BOOK);

// illagers are drawn at 15/16 size like in Java Edition
IllagerRenderer::IllagerRenderer(int texW, int texH, int hatKind, int extras) : HumanoidMobRenderer(new IllagerModel(texW, texH, static_cast<IllagerModel::Hat>(hatKind), extras), 0.5f, 0.9375f)
{
	bookModel = new BookModel();
	createArmorParts();
}

IllagerRenderer::~IllagerRenderer()
{
	delete bookModel;
}

void IllagerRenderer::render(shared_ptr<Entity> mob, double x, double y, double z, float rot, float a)
{
	// the Invoker's boss health bar, fed every frame like the Wither's / HellFire's (no world darkening: it is a raid boss)
	if (mob->GetType() == eTYPE_INVOKER)
	{
		shared_ptr<Invoker> invoker = dynamic_pointer_cast<Invoker>(mob);
		if (invoker != nullptr) BossMobGuiInfo::setBossHealth(invoker, false);
	}

	HumanoidMobRenderer::render(mob, x, y, z, rot, a);

	// the Archivist's floating book: world space, after the mob, so it avoids the flipped/scaled model space
	// additionalRendering runs in. Pure client cosmetic from tickCount; no synched state.
	if (mob->GetType() != eTYPE_ARCHIVIST) return;
	shared_ptr<LivingEntity> archivist = dynamic_pointer_cast<LivingEntity>(mob);
	if (archivist == nullptr || !archivist->isAlive() || archivist->isInvisible()) return;
	if (entityRenderDispatcher != nullptr && entityRenderDispatcher->isGuiRender) return;

	float tt = archivist->tickCount + a;
	float yaw = rot * PI / 180.0f;
	// to the Archivist's right and a little in front of it (yaw 0 faces +z, 90 faces -x)
	float rightX = -Mth::cos(yaw), rightZ = -Mth::sin(yaw);
	float fwdX = -Mth::sin(yaw), fwdZ = Mth::cos(yaw);

	glPushMatrix();
	glTranslatef(static_cast<float>(x) + rightX * 0.55f + fwdX * 0.15f,
		static_cast<float>(y) + 1.35f + Mth::sin(tt * 0.1f) * 0.05f,
		static_cast<float>(z) + rightZ * 0.55f + fwdZ * 0.15f);
	glRotatef(-rot + tt * 2.0f, 0, 1, 0);	// faces outward, turning slowly
	glRotatef(80, 0, 0, 1);				// upright and open, as on the enchanting table
	bindTexture(&BOOK_LOCATION);

	// a gentle page-flip cycle, in the enchanting table's form
	float ff1 = tt * 0.02f + 0.25f;
	float ff2 = tt * 0.02f + 0.75f;
	ff1 = (ff1 - Mth::fastFloor(ff1)) * 1.6f - 0.3f;
	ff2 = (ff2 - Mth::fastFloor(ff2)) * 1.6f - 0.3f;
	if (ff1 < 0) ff1 = 0;
	if (ff2 < 0) ff2 = 0;
	if (ff1 > 1) ff1 = 1;
	if (ff2 > 1) ff2 = 1;

	glEnable(GL_CULL_FACE);
	bookModel->render(nullptr, tt, ff1, ff2, 1.0f, 0, 1 / 16.0f, true);
	glPopMatrix();
}

// the weapon is only held out while the arms are not folded in front of the chest
void IllagerRenderer::additionalRendering(shared_ptr<LivingEntity> mob, float a)
{
	shared_ptr<Illager> illager = dynamic_pointer_cast<Illager>(mob);
	if (illager != nullptr && illager->getArmPose() == Illager::CROSSED) return;
	HumanoidMobRenderer::additionalRendering(mob, a);
}

void IllagerRenderer::createArmorParts()
{
	delete armorParts1;
	delete armorParts2;
	armorParts1 = new ZombieModel(1.0f, true);
	armorParts2 = new ZombieModel(0.5f, true);
}

ResourceLocation *IllagerRenderer::getTextureLocation(shared_ptr<Entity> mob)
{
	if (mob->GetType() == eTYPE_EVOKER) return &EVOKER_LOCATION;
	if (mob->GetType() == eTYPE_PILLAGER) return &PILLAGER_LOCATION;
	if (mob->GetType() == eTYPE_PROVOKER) return &PROVOKER_LOCATION;
	if (mob->GetType() == eTYPE_SORCERER) return &SORCERER_LOCATION;
	if (mob->GetType() == eTYPE_ALCHEMIST) return &ALCHEMIST_LOCATION;
	if (mob->GetType() == eTYPE_ARCHIVIST) return &ARCHIVIST_LOCATION;
	if (mob->GetType() == eTYPE_NECROMANCER) return &NECROMANCER_LOCATION;
	if (mob->GetType() == eTYPE_BASHER) return &BASHER_LOCATION;
	if (mob->GetType() == eTYPE_MARAUDER) return &MARAUDER_LOCATION;
	if (mob->GetType() == eTYPE_INQUISITOR) return &INQUISITOR_LOCATION;
	if (mob->GetType() == eTYPE_FIRECALLER) return &FIRECALLER_LOCATION;
	if (mob->GetType() == eTYPE_INVOKER) return &INVOKER_LOCATION;
	return &VINDICATOR_LOCATION;
}
