#pragma once
using namespace std;

#include "WeaponItem.h"

class TridentItem : public WeaponItem
{
private:
	static const int MIN_DRAW_TICKS = 10;
	const int tridentItemId;
	const float thrownDamage;

public:
	TridentItem(int id, const Tier *tier, float thrownDamage);

	virtual void releaseUsing(shared_ptr<ItemInstance> itemInstance, Level *level, shared_ptr<Player> player, int durationLeft);
	virtual UseAnim getUseAnimation(shared_ptr<ItemInstance> itemInstance);

	// neoLegacy - Better Tridents: prismarine shards repair a trident in the anvil, on top of the tier's own repair item.
	virtual bool isValidRepairItem(shared_ptr<ItemInstance> source, shared_ptr<ItemInstance> repairItem);
};
