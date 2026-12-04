#pragma once

using namespace std;

#include "Animal.h"

class Player;
class Level;
class DamageSource;
class CompoundTag;

class Cow : public Animal
{
public:
	eINSTANCEOF GetType() { return eTYPE_COW; }
	static Entity *create(Level *level) { return new Cow(level); }
	// Spawn-egg factory for the Angry Cow (EntityIO id 139): a cow that is
	// secretly angry from birth, so it turns hostile the first time it is hit.
	static Entity *createAngry(Level *level);

public:
	Cow(Level *level);
	virtual bool useNewAi();
	virtual bool hurt(DamageSource *source, float dmg);
	bool isAngry();
	void becomeAngry(shared_ptr<LivingEntity> attacker = nullptr);
	virtual bool doHurtTarget(shared_ptr<Entity> target);

protected:
	static const int DATA_ANGRY = 14;
	bool angryAiInstalled;
	// 1-in-150 cows are secretly angry (rolled at spawn); only those turn
	// hostile when hit. Not synced - the hurt check is server-side only.
	bool secretlyAngry;
	virtual void defineSynchedData();
	virtual void registerAttributes();
	virtual int getAmbientSound();
	virtual int getHurtSound();
	virtual int getDeathSound();
	virtual float getSoundVolume();
	virtual int getDeathLoot();
	virtual void playStepSound(int xt, int yt, int zt, int t);
	// virtual void dropDeathLoot(bool wasKilledByPlayer, int playerBonusLevel);

public:
	virtual bool mobInteract(shared_ptr<Player> player);
	virtual shared_ptr<AgableMob> getBreedOffspring(shared_ptr<AgableMob> target);
	virtual void addAdditonalSaveData(CompoundTag *tag);
	virtual void readAdditionalSaveData(CompoundTag *tag);
};
