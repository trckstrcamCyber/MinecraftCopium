#pragma once

// neoLegacy - Magical Fire Charge (Illager Invasion). UNCOMPILED (2026-12-15).
//
// Use-on only, exactly as in the mod: no hand throw, no projectile, no
// dispenser behaviour, and no survival source at all (Creative-only). A plain
// Item rather than FireChargeItem, whose aux-value dragon-fireball icon and
// vanilla-fire placement are both wrong here.

#include "Item.h"

class ItemInstance;
class Player;
class Level;

class MagicalFireChargeItem : public Item
{
public:
	MagicalFireChargeItem(int id);

	virtual bool useOn(shared_ptr<ItemInstance> itemInstance, shared_ptr<Player> player, Level *level, int x, int y, int z, int face, float clickX, float clickY, float clickZ, bool bTestUseOnOnly);
};
