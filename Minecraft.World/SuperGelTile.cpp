#include "stdafx.h"
#include "net.minecraft.world.level.h"
#include "net.minecraft.world.level.dimension.h"
#include "net.minecraft.world.item.enchantment.h"
#include "net.minecraft.world.food.h"
#include "net.minecraft.stats.h"
#include "SuperGelTile.h"
#include "Entity.h"

const float SuperGelTile::BOUNCE_FACTOR = 1.5f;

SuperGelTile::SuperGelTile(int id) : SlimeTile(id)
{
}

void SuperGelTile::updateEntityAfterFallOn(Level* level, shared_ptr<Entity> entity)
{
    assert(entity != nullptr);

    bool sneaking = entity->isSneaking();

    if (!sneaking) {
        if (!(entity->yd > -0.08 && entity->yd < 0.0))
        {
            if (entity->yd < 0.0)
            {
                // Super Gel: bounce back harder than a slime block, so the
                // player launches higher than the height they fell from.
                entity->yd = -entity->yd * BOUNCE_FACTOR;
            }
        }
        else
        {
            Tile::updateEntityAfterFallOn(level, entity);
        }
    }
    else
    {
        Tile::updateEntityAfterFallOn(level, entity);
    }
}
