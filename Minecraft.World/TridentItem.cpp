#include "stdafx.h"
#include "net.minecraft.world.item.h"
#include "net.minecraft.world.item.enchantment.h"
#include "net.minecraft.world.entity.h"
#include "net.minecraft.world.entity.item.h"
#include "net.minecraft.world.entity.projectile.h"
#include "net.minecraft.world.entity.player.h"
#include "net.minecraft.world.level.h"
#include "net.minecraft.world.phys.h"
#include "TridentItem.h"
#include "SoundTypes.h"

TridentItem::TridentItem(int id, const Tier *tier, float thrownDamage)
	: WeaponItem(id - 256, tier), tridentItemId(id), thrownDamage(thrownDamage)
{
	maxStackSize = 1;
}

UseAnim TridentItem::getUseAnimation(shared_ptr<ItemInstance> itemInstance)
{
	// neoLegacy - was UseAnim_bow (the bow pose); the dedicated trident animation raises the arm like Java does.
	return UseAnim_trident;
}

bool TridentItem::isValidRepairItem(shared_ptr<ItemInstance> source, shared_ptr<ItemInstance> repairItem)
{
	if (repairItem != nullptr && repairItem->id == Item::prismarine_shard_Id) return true;
	return WeaponItem::isValidRepairItem(source, repairItem);
}

// ---- enchantments ----------------------------------------------------------------------------------------------------------

bool TridentItem::isTrident(shared_ptr<ItemInstance> item)
{
	return item != nullptr && item->getItem() != nullptr && dynamic_cast<TridentItem *>(item->getItem()) != nullptr;
}

bool TridentItem::isEnchantmentAllowed(Enchantment *e)
{
	if (e == nullptr) return false;
	return e == Enchantment::loyalty || e == Enchantment::channeling || e == Enchantment::riptide || e == Enchantment::impaling
		|| e == Enchantment::digDurability || e == Enchantment::mending || e == Enchantment::vanishingCurse;
}

int TridentItem::getLoyaltyLevel(shared_ptr<ItemInstance> item)
{
	return item == nullptr ? 0 : EnchantmentHelper::getEnchantmentLevel(Enchantment::loyalty->id, item);
}

int TridentItem::getRiptideLevel(shared_ptr<ItemInstance> item)
{
	return item == nullptr ? 0 : EnchantmentHelper::getEnchantmentLevel(Enchantment::riptide->id, item);
}

// ---- using it --------------------------------------------------------------------------------------------------------------

shared_ptr<ItemInstance> TridentItem::use(shared_ptr<ItemInstance> instance, Level *level, shared_ptr<Player> player)
{
	// Java: a trident one point from breaking cannot be thrown, and a riptide trident only works wet.
	if (instance->getDamageValue() + 1 >= instance->getMaxDamage()) return instance;
	if (getRiptideLevel(instance) > 0 && !player->isInWaterOrRain()) return instance;
	return WeaponItem::use(instance, level, player);
}

void TridentItem::releaseUsing(shared_ptr<ItemInstance> itemInstance, Level *level, shared_ptr<Player> player, int durationLeft)
{
	if (itemInstance == nullptr || level == nullptr || player == nullptr) return;

	const int drawTicks = getUseDuration(itemInstance) - durationLeft;
	if (drawTicks < MIN_DRAW_TICKS) return;
	if (itemInstance->getDamageValue() + 1 >= itemInstance->getMaxDamage()) return;

	// neoLegacy - Riptide: only works in water or rain
	const int riptide = getRiptideLevel(itemInstance);
	if (riptide > 0 && !player->isInWaterOrRain()) return;

	float power = drawTicks / 20.0f;
	power = ((power * power) + power * 2.0f) / 3.0f;
	if (power < 0.1f) return;
	if (power > 1.0f) power = 1.0f;

	// neoLegacy - throw fix (2026-12-02): match BowItem. The old code returned
	// early on level->isClientSide, which made the throw silently do nothing.
	// Only the entity spawn (and the hand-slot clear) are server-side now;
	// the sound and the durability hit happen on both sides, like the bow.
	itemInstance->hurtAndBreak(1, player);

	if (riptide > 0)
	{
		// neoLegacy - Riptide (Java TridentItem.releaseUsing): no projectile; the player is launched along their look direction
		// (3.0 * (1 + level) / 4 blocks per tick: 1.5, 2.25, 3.0) and spins for 20 ticks, hitting whatever they touch. Runs on both
		// sides, like Java: the local player moves itself, the server copy drives the spin flag and the damage.
		const float yawRad = player->yRot * PI / 180.0f;
		const float pitchRad = player->xRot * PI / 180.0f;
		float lx = -Mth::sin(yawRad) * Mth::cos(pitchRad);
		float ly = -Mth::sin(pitchRad);
		float lz = Mth::cos(yawRad) * Mth::cos(pitchRad);
		const float len = Mth::sqrt(lx * lx + ly * ly + lz * lz);
		const float strength = 3.0f * ((1.0f + riptide) / 4.0f);
		if (len > 0.0001f)
		{
			lx *= strength / len;
			ly *= strength / len;
			lz *= strength / len;
		}
		player->push(lx, ly, lz);
		player->startAutoSpinAttack(20);

		// Java lifts a grounded player a little first so they do not drag along the floor
		if (player->onGround)
		{
			player->move(0.0, 1.2, 0.0);
		}

		level->playSound(player->x, player->y, player->z, eSoundType_ITEM_TRIDENT_RIPTIDE, 1.0f, 1.0f);
		return;
	}

	shared_ptr<Arrow> projectile = std::make_shared<Arrow>(level, player, power * 2.0f);
	projectile->setTridentItem(tridentItemId, itemInstance->getDamageValue());
	// neoLegacy - Better Tridents: remember the stack (enchantments, name) and the slot it leaves, so the trident
	// comes back as it was and returns to the same slot when it is picked up again.
	projectile->setThrownItem(itemInstance->copy());
	projectile->setTridentSlot(player->inventory->selected);
	// neoLegacy - Loyalty: synched to clients so they can fly the return path too
	projectile->setTridentLoyalty(getLoyaltyLevel(itemInstance));
	// Arrow's damage is speed * baseDamage; at full charge its speed is 3.0.
	projectile->setBaseDamage(thrownDamage / 3.0f);
	projectile->setKnockback(1);
	projectile->pickup = player->abilities.instabuild
		? Arrow::PICKUP_CREATIVE_ONLY : Arrow::PICKUP_ALLOWED;

	level->playSound(player->x, player->y, player->z, eSoundType_ITEM_TRIDENT_THROW, 1.0f, 1.0f);
	if (!level->isClientSide)
	{
		level->addEntity(projectile);
		if (!player->abilities.instabuild)
			player->inventory->setItem(player->inventory->selected, nullptr);
	}
}

// ---- Loyalty ---------------------------------------------------------------------------------------------------------------

bool TridentItem::hurtEnemy(shared_ptr<ItemInstance> itemInstance, shared_ptr<LivingEntity> mob, shared_ptr<LivingEntity> attacker)
{
	// Melee kill with a loyalty trident (Better Tridents): the loot comes to you. hurtEnemy runs after the hit has been dealt,
	// so a dead victim has already dropped its items.
	if (mob != nullptr && attacker != nullptr && !mob->isAlive() && getLoyaltyLevel(itemInstance) > 0)
	{
		captureLoyalDrops(attacker, mob);
	}
	return WeaponItem::hurtEnemy(itemInstance, mob, attacker);
}

void TridentItem::captureLoyalDrops(shared_ptr<LivingEntity> killer, shared_ptr<LivingEntity> victim)
{
	if (killer == nullptr || victim == nullptr || victim->level == nullptr || victim->level->isClientSide) return;

	// XP is dropped when the death animation ends (LivingEntity::tickDeath) - tell the mob who to pay.
	victim->loyalKillerId = killer->entityId;

	// Items were dropped the moment it died: move the fresh stacks to the killer's feet so they are picked up at once.
	vector<shared_ptr<Entity> > *entities = victim->level->getEntitiesOfClass(typeid(ItemEntity), victim->bb->grow(2.0, 1.5, 2.0));
	if (entities == nullptr) return;
	for (auto& it : *entities)
	{
		shared_ptr<ItemEntity> drop = dynamic_pointer_cast<ItemEntity>(it);
		if (drop == nullptr || drop->removed || drop->getItem() == nullptr) continue;
		if (drop->age > 2) continue;	// only what this kill just dropped, not stacks that were lying around

		drop->moveTo(killer->x, killer->y + 0.1, killer->z, 0.0f, 0.0f);
		drop->xd = drop->yd = drop->zd = 0.0;
		drop->throwTime = 0;	// no pickup delay
	}
	delete entities;
}
