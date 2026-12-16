#include "stdafx.h"
#include "RaidGoals.h"
#include "Random.h"
#include "PathNavigation.h"
#include "AttributeInstance.h"
#include "ItemInstance.h"
#include "AABB.h"
#include "net.minecraft.world.level.h"
#include "net.minecraft.world.level.tile.h"
#include "net.minecraft.world.item.h"
#include "net.minecraft.world.damagesource.h"
#include "net.minecraft.world.entity.ai.attributes.h"
#include "net.minecraft.world.entity.ai.goal.h"
#include "net.minecraft.world.entity.ai.goal.target.h"
#include "net.minecraft.world.entity.ai.navigation.h"
#include "net.minecraft.world.entity.monster.h"
#include "net.minecraft.world.entity.npc.h"
#include "net.minecraft.world.entity.animal.h"
#include "net.minecraft.world.entity.player.h"
#include "net.minecraft.world.entity.h"
#include "SoundTypes.h"
#include "IllagerSpellGoals.h"
#include "Sorcerer.h"

namespace
{
	// Conjure flames (mod ConjureFlamesGoal + SetMagicFireUtil): needs a target.
	// If the block below the target is air, short grass, a fern or tall grass the
	// util does nothing; otherwise every such block in the centre plus its six
	// face neighbours becomes Magic Fire (unsupported ones die at once through
	// MagicFireTile::onPlace, the legacy updateShape). Then 3 magic damage.
	// The mod has NO mob-griefing check here, so neither does this (the old
	// vanilla-fire substitute had one; flagged in the staging notes).
	class ConjureFlamesGoal : public SpellcasterUseSpellGoal
	{
		Sorcerer *sorcerer;

		static bool isAirOrGrass(Level *level, int x, int y, int z)
		{
			int t = level->getTile(x, y, z);
			if (t == 0 || t == Tile::tallgrass_Id) return true;	// short grass and ferns share tallgrass_Id
			if (t != Tile::double_plant_Id) return false;
			// Tall grass only, not lilac, large fern, rose bush or peony: the
			// variant lives on the lower half.
			int data = level->getData(x, y, z);
			if ((data & TallGrass2::UPPER_BIT) != 0)
			{
				if (level->getTile(x, y - 1, z) != Tile::double_plant_Id) return false;
				data = level->getData(x, y - 1, z);
			}
			return (data & ~TallGrass2::UPPER_BIT) == TallGrass2::TALL_GRASS;
		}

		static void tryMagicFire(Level *level, int x, int y, int z)
		{
			if (isAirOrGrass(level, x, y, z)) level->setTileAndUpdate(x, y, z, Tile::magic_fire_Id);
		}

	public:
		ConjureFlamesGoal(Sorcerer *sorcerer) : SpellcasterUseSpellGoal(sorcerer) { this->sorcerer = sorcerer; }

	protected:
		virtual void performSpellCasting()
		{
			shared_ptr<LivingEntity> target = sorcerer->getTarget();
			if (target == nullptr) return;

			Level *level = sorcerer->level;
			int x = Mth::floor(target->x), y = Mth::floor(target->y), z = Mth::floor(target->z);
			if (!isAirOrGrass(level, x, y - 1, z))
			{
				tryMagicFire(level, x, y, z);
				tryMagicFire(level, x + 1, y, z);
				tryMagicFire(level, x - 1, y, z);
				tryMagicFire(level, x, y, z + 1);
				tryMagicFire(level, x, y, z - 1);
				tryMagicFire(level, x, y + 1, z);
				tryMagicFire(level, x, y - 1, z);
			}
			shared_ptr<Entity> self = sorcerer->shared_from_this();
			DamageSource *ds = DamageSource::indirectMagic(self, self);
			target->hurt(ds, 3.0f);
			delete ds;

			// The mod throws 30 magic_flame particles at the target; there is no
			// such particle type here, so witchMagic stands in. Level::addParticle
			// only reaches level listeners, so whether clients see these from the
			// server is unverified (staging notes).
			Random *random = sorcerer->getRandom();
			for (int i = 0; i < 30; i++)
			{
				level->addParticle(eParticleType_witchMagic,
					target->x + (random->nextDouble() - 0.5) * 0.6,
					target->y + 1.0 + (random->nextDouble() - 0.5),
					target->z + (random->nextDouble() - 0.5) * 0.6,
					0, 0.08, 0);
			}
		}
		virtual int getCastWarmupTime() { return 60; }
		virtual int getCastingTime() { return 60; }
		virtual int getCastingInterval() { return 140; }
		virtual int getSpellPrepareSound() { return eSoundType_MOB_SORCERER_CAST; }
		virtual SpellcasterIllager::Spell getSpell() { return SpellcasterIllager::SPELL_WOLOLO; }
	};

	// Teleport (Java: CastTeleportGoal): only when a player or an iron golem is within 8 blocks of it
	class CastTeleportGoal : public SpellcasterUseSpellGoal
	{
		Sorcerer *sorcerer;

		bool threatNearby()
		{
			Level *level = sorcerer->level;
			for (size_t i = 0; i < level->players.size(); i++)
			{
				shared_ptr<Player> p = level->players[i];
				if (p != nullptr && !p->removed && p->isAlive() && sorcerer->distanceToSqr(p) <= 64.0) return true;
			}
			AABB *box = sorcerer->bb->grow(8.0, 8.0, 8.0);
			vector<shared_ptr<Entity> > *golems = level->getEntitiesOfClass(typeid(VillagerGolem), box);
			bool found = golems != nullptr && !golems->empty();
			delete golems;
			return found;
		}

	public:
		CastTeleportGoal(Sorcerer *sorcerer) : SpellcasterUseSpellGoal(sorcerer) { this->sorcerer = sorcerer; }

		virtual bool canUse() { return SpellcasterUseSpellGoal::canUse() && threatNearby(); }

	protected:
		virtual void performSpellCasting() { sorcerer->tryRandomTeleport(); }
		virtual int getCastWarmupTime() { return 30; }
		virtual int getCastingTime() { return 30; }
		virtual int getCastingInterval() { return 220; }
		virtual int getSpellPrepareSound() { return eSoundType_MOB_SORCERER_CAST; }
		virtual SpellcasterIllager::Spell getSpell() { return SpellcasterIllager::SPELL_DISAPPEAR; }
	};
}

Sorcerer::Sorcerer(Level *level) : SpellcasterIllager(level)
{
	this->defineSynchedData();
	registerAttributes();
	setHealth(getMaxHealth());
	xpReward = Enemy::XP_REWARD_LARGE;

	goalSelector.addGoal(0, new FloatGoal(this));
	goalSelector.addGoal(1, new SpellcasterCastingSpellGoal(this));
	goalSelector.addGoal(3, new ConjureFlamesGoal(this));
	goalSelector.addGoal(4, new CastTeleportGoal(this));
	goalSelector.addGoal(5, new AvoidPlayerGoal(this, typeid(Player), 8.0f, 0.6, 1.0));
	goalSelector.addGoal(7, new RaidMoveGoal(this, this, 1.0));
	goalSelector.addGoal(7, new PatrolGoal(this, 0.5));
	goalSelector.addGoal(8, new RandomStrollGoal(this, 0.6));
	goalSelector.addGoal(9, new LookAtPlayerGoal(this, typeid(Player), 3.0f, 1.0f));
	goalSelector.addGoal(10, new LookAtPlayerGoal(this, typeid(Mob), 8.0f));

	targetSelector.addGoal(1, new HurtByTargetGoal(this, true));
	targetSelector.addGoal(2, new NearestAttackableTargetGoal(this, typeid(Player), 0, true));
	targetSelector.addGoal(3, new NearestAttackableTargetGoal(this, typeid(Villager), 0, false));
	targetSelector.addGoal(3, new NearestAttackableTargetGoal(this, typeid(VillagerGolem), 0, false));
}

void Sorcerer::registerAttributes()
{
	Monster::registerAttributes();
	getAttribute(SharedMonsterAttributes::MOVEMENT_SPEED)->setBaseValue(0.38f);
	getAttribute(SharedMonsterAttributes::FOLLOW_RANGE)->setBaseValue(18);
	getAttribute(SharedMonsterAttributes::MAX_HEALTH)->setBaseValue(32);
}

// Settles onto the ground the way the EnderMan does (it is the engine's own proven way of finding a legal spot)
bool Sorcerer::tryRandomTeleport()
{
	return randomTeleport(this, eSoundType_MOB_SORCERER_COMPLETECAST);
}

bool Sorcerer::randomTeleport(Mob *mob, int completeSoundId)
{
	Level *level = mob->level;
	Random *random = mob->getRandom();
	double xo = mob->x, yo = mob->y, zo = mob->z;
	for (int attempt = 0; attempt < 16; attempt++)
	{
		double nx = xo + (random->nextDouble() - 0.5) * 24.0;
		double nz = zo + (random->nextDouble() - 0.5) * 24.0;
		double dx = nx - xo, dz = nz - zo;
		if (dx * dx + dz * dz < 25.0) continue;	// at least 5 blocks away, or it was pointless

		int xt = Mth::floor(nx), zt = Mth::floor(nz);
		int yt = Mth::floor(yo) + random->nextInt(9) - 4;
		if (yt < 2 || !level->hasChunkAt(xt, yt, zt)) continue;

		bool landed = false;
		while (!landed && yt > 0)
		{
			int t = level->getTile(xt, yt - 1, zt);
			if (t <= 0 || t >= Tile::TILE_NUM_COUNT || Tile::tiles[t] == nullptr || !(Tile::tiles[t]->material->blocksMotion())) yt--;
			else landed = true;
		}
		if (!landed) continue;

		mob->setPos(nx, yt, nz);
		if (level->getCubes(mob->shared_from_this(), mob->bb)->empty() && !level->containsAnyLiquid(mob->bb))
		{
			level->playSound(xo, yo, zo, completeSoundId, 1.0f, 1.0f);
			mob->playSound(completeSoundId, 1.0f, 1.0f);
			mob->getNavigation()->stop();
			return true;
		}
		mob->setPos(xo, yo, zo);
	}
	return false;
}

// the mod's loot table: 0-2 books and, when a player kills it, 0-1 emeralds, both helped by Looting (its Unusual Dust has no counterpart here)
void Sorcerer::dropDeathLoot(bool wasKilledByPlayer, int playerBonusLevel)
{
	Monster::dropDeathLoot(wasKilledByPlayer, playerBonusLevel);

	int books = random->nextInt(3);
	if (playerBonusLevel > 0) books += random->nextInt(playerBonusLevel + 1);
	for (int i = 0; i < books; i++) spawnAtLocation(Item::book_Id, 1);

	if (wasKilledByPlayer)
	{
		int count = random->nextInt(2);
		if (playerBonusLevel > 0) count += random->nextInt(playerBonusLevel + 1);
		for (int i = 0; i < count; i++) spawnAtLocation(Item::emerald_Id, 1);

		// Unusual Dust (the mod's): 40%, 60% with Looting I and 20% more per further level
		int dustChance = (playerBonusLevel > 0) ? 60 + 20 * (playerBonusLevel - 1) : 40;
		if (random->nextInt(100) < dustChance) spawnAtLocation(Item::unusual_dust_Id, 1);
	}
}

int Sorcerer::getCastingSoundId() { return eSoundType_MOB_SORCERER_COMPLETECAST; }
int Sorcerer::getAmbientSound() { return eSoundType_MOB_SORCERER_IDLE; }
int Sorcerer::getHurtSound() { return eSoundType_MOB_SORCERER_HURT; }
int Sorcerer::getDeathSound() { return eSoundType_MOB_SORCERER_DEATH; }

