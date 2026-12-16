#include "stdafx.h"
#include "net.minecraft.world.level.h"
#include "net.minecraft.world.entity.h"
#include "net.minecraft.world.damagesource.h"
#include "net.minecraft.world.h"
#include "IconRegister.h"
#include "Illager.h"
#include "SoundTypes.h"
#include "MagicFireTile.h"

// UNCOMPILED (2026-12-15).

MagicFireTile::MagicFireTile(int id) : Tile(id, Material::fire, false)
{
	icons[0] = nullptr;
	icons[1] = nullptr;
	// Not setTicking(true): the mod lifetime is one scheduled tick, and this
	// tree conflates random ticks with Tile::tick, so a random tick could
	// remove the fire early. Scheduled ticks do not need the flag (the
	// dispenser schedules without it).
}

AABB *MagicFireTile::getAABB(Level *level, int x, int y, int z)
{
	return nullptr;
}

bool MagicFireTile::blocksLight()
{
	return false;
}

bool MagicFireTile::isSolidRender(bool isServerLevel)
{
	return false;
}

bool MagicFireTile::isCubeShaped()
{
	return false;
}

int MagicFireTile::getRenderShape()
{
	return Tile::SHAPE_MAGIC_FIRE;
}

int MagicFireTile::getResourceCount(Random *random)
{
	return 0;	// the mod loot table drops nothing
}

bool MagicFireTile::mayPick()
{
	return false;
}

// The mod rule, exactly: a sturdy UP face below, nothing else (no side or
// ceiling attachment, no flammable-neighbour rule).
bool MagicFireTile::canSurvive(Level *level, int x, int y, int z)
{
	return level->isTopSolidBlocking(x, y - 1, z);
}

// Support only, like FireTile::mayPlace: callers that care about the occupant
// (the charge, the Sorcerer) check it themselves. The client lighting guard
// in LevelChunk calls this after the tile is already set, so an occupant
// check here would clear every magic fire.
bool MagicFireTile::mayPlace(Level *level, int x, int y, int z)
{
	return canSurvive(level, x, y, z);
}

void MagicFireTile::onPlace(Level *level, int x, int y, int z)
{
	if (!canSurvive(level, x, y, z))
	{
		level->removeTile(x, y, z);
		return;
	}
	level->addToTickNextTick(x, y, z, id, 300 + level->random->nextInt(100));
}

void MagicFireTile::neighborChanged(Level *level, int x, int y, int z, int type)
{
	if (!canSurvive(level, x, y, z))
	{
		level->removeTile(x, y, z);
	}
}

// No spread and no burn-up, ever: with doFireTick on the fire simply ends at
// its scheduled tick; with it off it reschedules and persists (mod behaviour).
void MagicFireTile::tick(Level *level, int x, int y, int z, Random *random)
{
	if (level->getTile(x, y, z) != id) return;
	if (!canSurvive(level, x, y, z))
	{
		level->removeTile(x, y, z);
		return;
	}
	if (level->getGameRules()->getBoolean(GameRules::RULE_DOFIRETICK))
	{
		level->removeTile(x, y, z);
	}
	else
	{
		level->addToTickNextTick(x, y, z, id, 300 + random->nextInt(100));
	}
}

bool MagicFireTile::canInstantlyTick()
{
	return false;
}

// 3 in-fire damage to everything except illagers, and no lasting burn: this
// tile is not in Level::containsFireTile, so nothing ignites the entity.
// Entity::burn is protected, so this inlines its exact body through the
// public isFireImmune()/hurt() pair: fire-immune entities take nothing,
// everyone else takes DamageSource::inFire. hurt() is virtual, so subclass
// damage handling still runs.
// The Illager base class is the legacy stand-in for the mod's illager-friends
// tag: the Surrendered (a Vex), the Ravager and the Witch are not Illagers,
// so they burn, as in the mod.
void MagicFireTile::entityInside(Level *level, int x, int y, int z, shared_ptr<Entity> entity)
{
	if (level->isClientSide || entity == nullptr) return;
	if (dynamic_cast<Illager *>(entity.get()) != nullptr) return;
	if (!entity->isFireImmune()) entity->hurt(DamageSource::inFire, 3);
}

void MagicFireTile::animateTick(Level *level, int x, int y, int z, Random *random)
{
	if (random->nextInt(24) == 0)
	{
		level->playLocalSound(x + 0.5f, y + 0.5f, z + 0.5f, eSoundType_FIRE_FIRE, 1 + random->nextFloat(), random->nextFloat() * 0.7f + 0.3f, false);
	}
	for (int i = 0; i < 3; i++)
	{
		float xx = x + random->nextFloat();
		float yy = y + random->nextFloat() * 0.5f + 0.5f;
		float zz = z + random->nextFloat();
		level->addParticle(eParticleType_largesmoke, xx, yy, zz, 0, 0, 0);
	}
}

void MagicFireTile::registerIcons(IconRegister *iconRegister)
{
	icons[0] = iconRegister->registerIcon(L"magic_fire_0");
	icons[1] = iconRegister->registerIcon(L"magic_fire_1");
}

Icon *MagicFireTile::getTextureLayer(int layer)
{
	return icons[(layer == 1) ? 1 : 0];
}

Icon *MagicFireTile::getTexture(int face, int data)
{
	return icons[0];
}
