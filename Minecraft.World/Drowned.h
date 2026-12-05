#pragma once
#include "Zombie.h"

// neoLegacy - Drowned (modern Minecraft's aquatic zombie).
//   * a zombie that swims: in water it chases its target in 3D at full speed,
//   * spawns around rivers and oceans, and plain zombies that stay submerged for 30 seconds turn into
//     drowned (see Zombie::convertToDrowned),
//   * by day, out of water, it heads back to the nearest water; it does NOT burn in sunlight and
//     breathes underwater,
//   * drops rotten flesh, a copper ingot (11%, +2% per Looting level, Java),
//     and, rarely, a gold ingot,
//   * ~6.25% spawn holding the normal trident and throw it at a target at
//     range (Java: unlimited ammo, one throw ~every 1.5s at up to 20 blocks,
//     9 damage on Normal; the thrown trident can NOT be picked up).
//   * drawn with a second "outer layer" skin (DrownedRenderer).
class Drowned : public Zombie
{
public:
	eINSTANCEOF GetType() { return eTYPE_DROWNED; }
	static Entity *create(Level *level) { return new Drowned(level); }

private:
	int waterSearchCooldown;
	int tridentThrowCooldown;

public:
	Drowned(Level *level);

	virtual void aiStep();
	virtual bool canSpawn();

protected:
	virtual void populateDefaultEquipmentSlots();
	virtual int getAmbientSound();
	virtual int getHurtSound();
	virtual int getDeathSound();
	virtual void playStepSound(int xt, int yt, int zt, int t);
	virtual bool isSunSensitive();
	virtual int decreaseAirSupply(int currentSupply);
	virtual void dropDeathLoot(bool wasKilledByPlayer, int playerBonusLevel);
	virtual void dropRareDeathLoot(int rareLootLevel);

private:
	bool findNearbyWater(double *wx, double *wy, double *wz);
};
