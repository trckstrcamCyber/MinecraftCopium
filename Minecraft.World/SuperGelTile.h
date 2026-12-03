#pragma once
#include "SlimeTile.h"

class Random;

// neoLegacy - Super Gel Block (2026-12-02): a SlimeTile that bounces much
// harder than a regular slime block, so the player launches higher than the
// height they fell from. Everything else (no fall damage, the slide in
// stepOn, the render shape) is inherited from SlimeTile unchanged.
class SuperGelTile : public SlimeTile
{
public:
	// Bounce multiplier applied to the impact speed. 1.0f is a plain slime
	// block (bounce back to the height you fell from); 1.5f launches you
	// noticeably higher, which is the "super" feel.
	static const float BOUNCE_FACTOR;

	SuperGelTile(int id);
	virtual void updateEntityAfterFallOn(Level* level, shared_ptr<Entity> entity);
};
