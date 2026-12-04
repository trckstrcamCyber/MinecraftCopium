#include "stdafx.h"
#include "net.minecraft.world.level.h"
#include "net.minecraft.world.level.dimension.h"
#include "net.minecraft.world.item.enchantment.h"
#include "net.minecraft.world.food.h"
#include "net.minecraft.stats.h"
#include "SuperGelTile.h"
#include "Entity.h"
#include "SoundTypes.h"

const float SuperGelTile::MAX_BOUNCE_HEIGHT = 4.0f;
const float SuperGelTile::BOUNCE_ENERGY = 0.22f;

SuperGelTile::SuperGelTile(int id) : SlimeTile(id)
{
	// SlimeTile makes the block slippery (0.8); a jumping castle is a normal block to walk on (0.6, the Tile default).
	friction = 0.6f;
}

// Register the block's own icon (getIconName() = "super_gel_block", set in Tile.cpp). Tile::registerIcons does exactly that;
// HalfTransparentTile::registerIcons - the one SlimeTile inherits - would register "slime" instead.
void SuperGelTile::registerIcons(IconRegister *iconRegister)
{
	Tile::registerIcons(iconRegister);
}

// Opaque cube instead of the translucent slime shape: the Super Gel texture is a solid texture, and the jumping castle is a solid block.
// (To get the see-through slime look back, delete these three overrides.)
int SuperGelTile::getRenderLayer()
{
	return 0;
}

int SuperGelTile::getRenderShape()
{
	return Tile::SHAPE_BLOCK;
}

bool SuperGelTile::shouldRenderFace(LevelSource *level, int x, int y, int z, int face)
{
	// HalfTransparentTile's rule: no face between two Super Gel blocks, otherwise the usual neighbour test.
	return HalfTransparentTile::shouldRenderFace(level, x, y, z, face);
}

// Jumping Castle: BlockCastle.onFallenUpon. Called (from LivingEntity::checkFallDamage) when a living entity
// lands on the block with a fall distance above zero.
void SuperGelTile::fallOn(Level *level, int x, int y, int z, shared_ptr<Entity> entity, float fallDistance)
{
	if (entity == nullptr) return;

	// The castle only reacts to living entities: anything else just lands (Tile::fallOn does nothing).
	if (!entity->instanceof(eTYPE_LIVINGENTITY))
	{
		Tile::fallOn(level, x, y, z, entity, fallDistance);
		return;
	}

	float height = fallDistance;
	if (height > 0.0f && !entity->isSneaking())
	{
		if (height > MAX_BOUNCE_HEIGHT) height = MAX_BOUNCE_HEIGHT;

		// motionY = 0, then add the launch speed, exactly as the mod does.
		entity->yd = 0.0;
		entity->yd += sqrt(static_cast<double>(BOUNCE_ENERGY) * (height + 1.0f));

		// Entity::playSound goes through Level::playEntitySound, so the bouncing player does not hear it twice.
		entity->playSound(eSoundType_BLOCK_SUPER_GEL_BOUNCE, 0.75f, 0.8f);

		// Particles only exist on the client (the server-side Level ignores addParticle); a gel-blue puff, like the mod's SPELL_MOB.
		if (level->isClientSide)
		{
			for (int i = 0; i < 5; i++)
			{
				level->addParticle(eParticleType_mobSpell, entity->x, entity->y, entity->z, 0.35, 0.8, 1.0);
			}
		}
	}

	// Always clear the fall: this is what makes the landing harmless, even while sneaking.
	entity->fallDistance = 0.0f;
}

// Jumping Castle: BlockCastle.onLanded is empty, so the vanilla "yd = 0 on landing" does not wipe out the bounce.
// An empty override would let yd pile up while you stand on the block, so only an upward yd (the bounce that
// fallOn gave this very tick) is kept; every other landing is the normal one.
void SuperGelTile::updateEntityAfterFallOn(Level *level, shared_ptr<Entity> entity)
{
	if (entity != nullptr && entity->instanceof(eTYPE_LIVINGENTITY) && entity->yd > 0.0)
	{
		return;
	}
	Tile::updateEntityAfterFallOn(level, entity);
}

// A slime block slows you down when you walk on it; a jumping castle does not.
void SuperGelTile::stepOn(Level *level, int x, int y, int z, shared_ptr<Entity> entity)
{
	Tile::stepOn(level, x, y, z, entity);
}
