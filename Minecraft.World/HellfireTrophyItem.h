#pragma once

#include "Item.h"

// neoLegacy - HellFire trophy (placeable, 2026-11-30). The trophy item
// (636) as a placeable block. SkullItem pattern, FLOOR ONLY: useOn only
// places on the TOP face (Facing::UP); side and bottom clicks do nothing.
// The placed tile is 2359 and the rotation comes from the player's yaw.
class HellfireTrophyItem : public Item
{
public:
	HellfireTrophyItem(int id);

	bool useOn(shared_ptr<ItemInstance> instance, shared_ptr<Player> player, Level *level, int x, int y, int z, int face, float clickX, float clickY, float clickZ, bool bTestUseOnOnly=false);
	bool mayPlace(Level *level, int x, int y, int z, int face, shared_ptr<Player> player, shared_ptr<ItemInstance> item);
};
