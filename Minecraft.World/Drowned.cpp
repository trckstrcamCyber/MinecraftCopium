#include "stdafx.h"
#include "AABB.h"
#include "Random.h"
#include "PathNavigation.h"
#include "LookControl.h"
#include "MoveControl.h"
#include "Material.h"
#include "net.minecraft.world.entity.ai.control.h"
#include "net.minecraft.world.entity.ai.navigation.h"
#include "net.minecraft.world.item.h"
#include "net.minecraft.world.level.h"
#include "net.minecraft.world.level.material.h"
#include "Mth.h"
#include "Arrow.h"
#include "ItemInstance.h"
#include "SoundTypes.h"
#include "net.minecraft.world.entity.ai.sensing.h"
#include "Drowned.h"

Drowned::Drowned(Level *level) : Zombie(level)
{
	// Zombie's constructor already gave it the zombie goals/targets. Drowned just need to be willing
	// to path through water and add swimming in aiStep().
	waterSearchCooldown = 0;
	tridentThrowCooldown = 0;
	tridentThrown = false;
}

void Drowned::populateDefaultEquipmentSlots()
{
	Zombie::populateDefaultEquipmentSlots();

	// neoLegacy - Drowned tridents (Dec 4, Java-faithful ~6.25%): a Drowned
	// that spawns holding the normal trident throws it at its target at
	// range (see aiStep). The trident is consumed on the throw and can be
	// picked up by the player.
	if (random->nextFloat() < 0.0625f)
	{
		setEquippedSlot(SLOT_WEAPON, std::make_shared<ItemInstance>(Item::normal_trident));
	}
}

// Looks for open water within ~14 blocks (random sampling, a handful of tries).
bool Drowned::findNearbyWater(double *wx, double *wy, double *wz)
{
	for (int i = 0; i < 24; i++)
	{
		int xt = Mth::floor(x) + random->nextInt(29) - 14;
		int yt = Mth::floor(y) + random->nextInt(7) - 3;
		int zt = Mth::floor(z) + random->nextInt(29) - 14;
		if (level->getMaterial(xt, yt, zt) == Material::water)
		{
			*wx = xt + 0.5; *wy = yt; *wz = zt + 0.5;
			return true;
		}
	}
	return false;
}

void Drowned::aiStep()
{
	if (!level->isClientSide)
	{
		shared_ptr<LivingEntity> target = getTarget();

		if (isInWater() && target != nullptr)
		{
			// Swim at the target in 3D: face it, then accelerate along the straight line to it.
			double dx = target->x - x;
			double dy = (target->y + target->bbHeight * 0.5) - (y + bbHeight * 0.5);
			double dz = target->z - z;
			double len = sqrt(dx * dx + dy * dy + dz * dz);
			if (len > 0.8)
			{
				getLookControl()->setLookAt(target, 30, 30);
				getMoveControl()->setWantedPosition(target->x, target->y, target->z, 1.0);
				xd += dx / len * 0.025;
				yd += dy / len * 0.025;
				zd += dz / len * 0.025;
			}
		}
		else if (!isInWater() && target == nullptr && level->isDay() && --waterSearchCooldown <= 0)
		{
			// Daytime on land: go back to the water (a zombie-style sunburn is what's chasing it).
			waterSearchCooldown = 40;
			double wx, wy, wz;
			if (findNearbyWater(&wx, &wy, &wz))
			{
				getNavigation()->moveTo(wx, wy, wz, 1.0);
			}
		}

		// neoLegacy - Drowned trident throw (Dec 4): a Drowned holding the
		// normal trident throws it at its target when the target is at range
		// (4-15 blocks) with line of sight, in water or on land. The throw
		// mirrors TridentItem::use (an Arrow carrying the trident stack) and
		// the Skeleton's aimed shot. The trident is consumed (the hand is
		// cleared) and the thrown trident can NOT be picked up (PICKUP_DISALLOWED)
		// so Drowned don't become a free-trident farm.
		if (tridentThrowCooldown > 0) tridentThrowCooldown--;
		// neoLegacy - Drowned throw once (Dec 4): the hand-clear alone
		// did not stop repeat throws (the Drowned kept throwing after
		// the first), so gate on a flag as well. One trident per Drowned,
		// like Java; it melees after the throw.
		if (target != nullptr && tridentThrowCooldown <= 0 && !tridentThrown)
		{
			shared_ptr<ItemInstance> held = getCarriedItem();
			if (held != nullptr && held->id == Item::normal_trident_Id)
			{
				double distSqr = distanceToSqr(target);
				if (distSqr > 16.0 && distSqr < 225.0 && getSensing()->canSee(target))
				{
					shared_ptr<Arrow> projectile = std::make_shared<Arrow>(level, dynamic_pointer_cast<LivingEntity>(shared_from_this()), target, 1.6f, 14 - (level->difficulty * 4));
					projectile->setTridentItem(Item::normal_trident_Id, 0);
					projectile->setThrownItem(std::make_shared<ItemInstance>(Item::normal_trident));
					projectile->setBaseDamage(7.0f / 3.0f);
					projectile->setKnockback(1);
					projectile->pickup = Arrow::PICKUP_DISALLOWED;
					level->playSound(x, y, z, eSoundType_ITEM_TRIDENT_THROW, 1.0f, 1.0f);
					level->addEntity(projectile);
					setEquippedSlot(SLOT_WEAPON, nullptr);
					tridentThrown = true;
					tridentThrowCooldown = 40;
				}
			}
		}
	}
	Zombie::aiStep();
}

bool Drowned::canSpawn()
{
	// Zombie rules (dark enough, room to stand) plus: standing near water.
	if (!Zombie::canSpawn()) return false;

	int xt = Mth::floor(x);
	int yt = Mth::floor(bb->y0);
	int zt = Mth::floor(z);
	// neoLegacy - like zombies, no spawning in direct sunlight: refuse a
	// daytime spawn when the spawn position can see the sky. Water does not
	// block sky visibility, so this also rejects open-water daytime spawns.
	if (level->isDay() && level->canSeeSky(xt, yt, zt)) return false;
	for (int dx = -4; dx <= 4; dx++)
		for (int dz = -4; dz <= 4; dz++)
			for (int dy = -2; dy <= 1; dy++)
				if (level->getMaterial(xt + dx, yt + dy, zt + dz) == Material::water) return true;
	return false;
}

int Drowned::getAmbientSound() { return isInWater() ? eSoundType_MOB_DROWNED_WATER_IDLE : eSoundType_MOB_DROWNED_IDLE; }
int Drowned::getHurtSound() { return isInWater() ? eSoundType_MOB_DROWNED_WATER_HURT : eSoundType_MOB_DROWNED_HURT; }
int Drowned::getDeathSound() { return isInWater() ? eSoundType_MOB_DROWNED_WATER_DEATH : eSoundType_MOB_DROWNED_DEATH; }

void Drowned::playStepSound(int xt, int yt, int zt, int t)
{
	playSound(eSoundType_MOB_DROWNED_STEP, 0.15f, 1.0f);
}

bool Drowned::isSunSensitive()
{
	return false;
}

int Drowned::decreaseAirSupply(int currentSupply)
{
	return currentSupply;		// breathes underwater
}

void Drowned::dropDeathLoot(bool wasKilledByPlayer, int playerBonusLevel)
{
	Mob::dropDeathLoot(wasKilledByPlayer, playerBonusLevel);
	// neoLegacy - Copper Age (audit fix). Java: drowned drop a copper
	// ingot 11% of the time (+2% per Looting level, up to 17%) — but
	// only when killed by a player (or a tamed wolf, which this tree
	// does not count — same as the base rare-drop path).
	if (wasKilledByPlayer)
	{
		int chance = 11 + 2 * playerBonusLevel;
		if (chance > 17) chance = 17;
		if (random->nextFloat() * 100.0f < chance)
		{
			spawnAtLocation(Item::copper_ingot_Id, 1);
		}
	}
}

void Drowned::dropRareDeathLoot(int rareLootLevel)
{
	// Rare drop: a gold ingot (instead of the zombie's iron/carrot/potato).
	spawnAtLocation(Item::gold_ingot_Id, 1);
}
