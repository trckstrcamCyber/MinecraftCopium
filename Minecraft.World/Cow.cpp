#include "stdafx.h"
#include "com.mojang.nbt.h"
#include "net.minecraft.world.entity.ai.attributes.h"
#include "net.minecraft.world.entity.ai.navigation.h"
#include "net.minecraft.world.entity.ai.goal.h"
#include "NearestAttackableTargetGoal.h"
#include "net.minecraft.world.level.tile.h"
#include "net.minecraft.world.phys.h"
#include "net.minecraft.world.level.h"
#include "net.minecraft.world.item.h"
#include "net.minecraft.world.entity.h"
#include "net.minecraft.world.entity.player.h"
#include "net.minecraft.world.entity.monster.h"
#include "net.minecraft.world.damagesource.h"
#include "net.minecraft.stats.h"
#include "Cow.h"
#include "../Minecraft.Client/Textures.h"
#include "MobCategory.h"



Cow::Cow(Level *level) : Animal( level )
{
	angryAiInstalled = false;
	// 1-in-150 cows are secretly angry from birth; only those turn hostile
	// when hit (see hurt()). Rolled here so spawned/bred/summoned cows all
	// get it; readAdditionalSaveData overwrites it with the saved value on load.
	secretlyAngry = (random->nextInt(150) == 0);
	// 4J Stu - This function call had to be moved here from the Entity ctor to ensure that
	// the derived version of the function is called
	this->defineSynchedData();
	registerAttributes();
	setHealth(getMaxHealth());

	this->setSize(0.9f, 1.3f);

	getNavigation()->setAvoidWater(true);
	goalSelector.addGoal(0, new FloatGoal(this));
	goalSelector.addGoal(1, new PanicGoal(this, 2.0f));
	goalSelector.addGoal(2, new BreedGoal(this, 1.0f));
	goalSelector.addGoal(3, new TemptGoal(this, 1.25f, Item::wheat_Id, false));
	goalSelector.addGoal(4, new FollowParentGoal(this, 1.25f));
	goalSelector.addGoal(5, new RandomStrollGoal(this, 1.0f));
	goalSelector.addGoal(6, new LookAtPlayerGoal(this, typeid(Player), 6));
	goalSelector.addGoal(7, new RandomLookAroundGoal(this));
}

// Spawn-egg factory for the Angry Cow (EntityIO id 139): a cow that is
// secretly angry from birth, so it turns hostile the first time it is hit.
// (createAngry is a Cow member, so it can set the protected flag.)
Entity *Cow::createAngry(Level *level)
{
	Cow *cow = new Cow(level);
	cow->secretlyAngry = true;
	return cow;
}

void Cow::defineSynchedData()
{
	Animal::defineSynchedData();
	entityData->define(DATA_ANGRY, false);
}

bool Cow::isAngry()
{
	return (entityData->getByte(DATA_ANGRY) & 1) != 0;
}

void Cow::becomeAngry(shared_ptr<LivingEntity> attacker)
{
	if (isAngry()) return;
	entityData->set(DATA_ANGRY, true);
	if (!angryAiInstalled)
	{
		goalSelector.addGoal(0, new MeleeAttackGoal(this, 1.25f, true));
		targetSelector.addGoal(1, new NearestAttackableTargetGoal(this, typeid(Player), 0, true));
		angryAiInstalled = true;
	}
	getAttribute(SharedMonsterAttributes::MAX_HEALTH)->setBaseValue(24.0f);
	getAttribute(SharedMonsterAttributes::MOVEMENT_SPEED)->setBaseValue(0.34f);
	getAttributes()->registerAttribute(SharedMonsterAttributes::ATTACK_DAMAGE)->setBaseValue(6.0f);
	setHealth(min(getHealth() + 6.0f, getMaxHealth()));
	if (attacker != nullptr) setTarget(attacker);
}

// neoLegacy - Angry Cow fix (Dec 4): the base LivingEntity::doHurtTarget
// deals NO damage (it only sets the last-hurt mob and returns false); only
// Monster overrides it. A cow is an Animal, so the angry cow walked up to
// its target and never hurt it. This mirrors Monster::doHurtTarget (damage
// from the ATTACK_DAMAGE attribute, set to 6.0 in becomeAngry) without the
// enchantment bonuses, which a cow never has. The DamageSource is deleted
// after the hit (see the Sorcerer leak-fix note in Monster.cpp).
bool Cow::doHurtTarget(shared_ptr<Entity> target)
{
	float dmg = 6.0f;
	auto *attackDmg = getAttribute(SharedMonsterAttributes::ATTACK_DAMAGE);
	if (attackDmg != nullptr) dmg = static_cast<float>(attackDmg->getValue());

	DamageSource *ds = DamageSource::mobAttack(dynamic_pointer_cast<LivingEntity>(shared_from_this()));
	bool wasHurt = target->hurt(ds, dmg);
	delete ds;
	return wasHurt;
}

bool Cow::hurt(DamageSource *source, float dmg)
{
	bool damaged = Animal::hurt(source, dmg);
	if (damaged && !level->isClientSide && !isAngry() && secretlyAngry)
	{
		shared_ptr<LivingEntity> attacker = source == nullptr
			? nullptr : dynamic_pointer_cast<LivingEntity>(source->getEntity());
		becomeAngry(attacker);
	}
	return damaged;
}

void Cow::addAdditonalSaveData(CompoundTag *tag)
{
	Animal::addAdditonalSaveData(tag);
	tag->putBoolean(L"AngryCow", isAngry());
	tag->putBoolean(L"SecretlyAngryCow", secretlyAngry);
}

void Cow::readAdditionalSaveData(CompoundTag *tag)
{
	Animal::readAdditionalSaveData(tag);
	if (tag->contains(L"AngryCow") && tag->getBoolean(L"AngryCow"))
		becomeAngry();
	if (tag->contains(L"SecretlyAngryCow"))
		secretlyAngry = tag->getBoolean(L"SecretlyAngryCow");
}

bool Cow::useNewAi()
{
	return true;
}

void Cow::registerAttributes()
{
	Animal::registerAttributes();

	getAttribute(SharedMonsterAttributes::MAX_HEALTH)->setBaseValue(10);
	getAttribute(SharedMonsterAttributes::MOVEMENT_SPEED)->setBaseValue(0.2f);
}

int Cow::getAmbientSound() 
{
	return eSoundType_MOB_COW_AMBIENT;
}

int Cow::getHurtSound() 
{
	return eSoundType_MOB_COW_HURT;
}

int Cow::getDeathSound() 
{
	return eSoundType_MOB_COW_HURT;
}

void Cow::playStepSound(int xt, int yt, int zt, int t)
{
	playSound(eSoundType_MOB_COW_STEP, 0.15f, 1);
}

float Cow::getSoundVolume() 
{
	return 1.f;
}

int Cow::getDeathLoot() 
{
	return Item::leather->id;
}

/*
void Cow::dropDeathLoot(bool wasKilledByPlayer, int playerBonusLevel)
{
	// drop some leather
	int count = random->nextInt(3) + random->nextInt(1 + playerBonusLevel);
	for (int i = 0; i < count; i++)
	{
		spawnAtLocation(Item::leather_Id, 1);
	}
	// and some meat
	count = random->nextInt(3) + 1 + random->nextInt(1 + playerBonusLevel);
	for (int i = 0; i < count; i++)
	{
		if (isOnFire())
		{
			spawnAtLocation(Item::cooked_beef_Id, 1);
		}
		else
		{
			spawnAtLocation(Item::beef_Id, 1);
		}
	}
}
*/

bool Cow::mobInteract(shared_ptr<Player> player) 
{
	shared_ptr<ItemInstance> item = player->inventory->getSelected();
	if (item != nullptr && item->id == Item::bucket->id && !player->abilities.instabuild) 
	{
		player->awardStat(GenericStats::cowsMilked(),GenericStats::param_cowsMilked());

		if (item->count-- == 0) 
		{
			player->inventory->setItem(player->inventory->selected, std::make_shared<ItemInstance>(Item::milk_bucket));
		} 
		else if (!player->inventory->add(std::make_shared<ItemInstance>(Item::milk_bucket))) 
		{
			player->drop(std::make_shared<ItemInstance>(Item::milk_bucket));
		}
		
		return true;
	}
	return Animal::mobInteract(player);
}

shared_ptr<AgableMob> Cow::getBreedOffspring(shared_ptr<AgableMob> target)
{
	// 4J - added limit to number of animals that can be bred
	if( level->canCreateMore( GetType(), Level::eSpawnType_Breed) )
	{
		return std::make_shared<Cow>(level);
	}
	else
	{
		return nullptr;
	}
}
