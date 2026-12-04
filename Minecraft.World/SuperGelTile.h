#pragma once
#include "SlimeTile.h"

class Random;

// neoLegacy - Super Gel Block: a jumping-castle block, modelled on MrCrayfish's Jumping Castle Mod
// (cjcm-1.0.jar, BlockCastle). It keeps the SlimeTile look (render shape, layer, piston reaction) and
// replaces the physics:
//   - landing on it never hurts, even while sneaking;
//   - the bounce speed comes from the height you fell from, not from how fast you hit the block:
//       velocity = sqrt(0.22 * (min(fallDistance, MAX_BOUNCE_HEIGHT) + 1))
//     so every hop lands from a bit higher than the last until the cap is reached;
//   - sneaking lands softly (no bounce) and a walk or a step onto it does not bounce at all;
//   - only living entities are affected (items, arrows, boats just land on it);
//   - the slime slowdown and the slippery friction are gone (it is a plain block to walk on);
//   - a bounce plays block.super_gel.bounce (volume 0.75, pitch 0.8) and puffs a few particles;
//   - it uses its OWN texture (super_gel_block) and is drawn as an opaque cube. Before, SlimeTile's constructor handed
//     HalfTransparentTile the texture name "slime", and HalfTransparentTile::registerIcons registers that name and ignores
//     setIconName, so the block showed the Slime Block texture; the slime render shape also drew it 35% see-through.
class SuperGelTile : public SlimeTile
{
public:
	// fallDistance (in blocks) is capped to this before the bounce speed is worked out - the mod's value.
	static const float MAX_BOUNCE_HEIGHT;
	// the 0.22 in the bounce formula above - the mod's value.
	static const float BOUNCE_ENERGY;

	SuperGelTile(int id);

	// texture + drawing (see the note above)
	virtual void registerIcons(IconRegister *iconRegister);
	virtual int getRenderLayer();
	virtual int getRenderShape();
	virtual bool shouldRenderFace(LevelSource *level, int x, int y, int z, int face);

	virtual void fallOn(Level *level, int x, int y, int z, shared_ptr<Entity> entity, float fallDistance);
	virtual void updateEntityAfterFallOn(Level *level, shared_ptr<Entity> entity);
	virtual void stepOn(Level *level, int x, int y, int z, shared_ptr<Entity> entity);
};
