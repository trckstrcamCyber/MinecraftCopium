#pragma once
using namespace std;

#include "WeaponItem.h"

class Enchantment;
class LivingEntity;

class TridentItem : public WeaponItem
{
private:
	static const int MIN_DRAW_TICKS = 10;
	const int tridentItemId;
	const float thrownDamage;

public:
	TridentItem(int id, const Tier *tier, float thrownDamage);

	// neoLegacy - Riptide: a riptide trident cannot be used (charged) unless you are in water or rain.
	virtual shared_ptr<ItemInstance> use(shared_ptr<ItemInstance> instance, Level *level, shared_ptr<Player> player);
	virtual void releaseUsing(shared_ptr<ItemInstance> itemInstance, Level *level, shared_ptr<Player> player, int durationLeft);
	virtual UseAnim getUseAnimation(shared_ptr<ItemInstance> itemInstance);

	// neoLegacy - Better Tridents: prismarine shards repair a trident in the anvil, on top of the tier's own repair item.
	virtual bool isValidRepairItem(shared_ptr<ItemInstance> source, shared_ptr<ItemInstance> repairItem);

	// neoLegacy - Loyalty (melee): a kill with a held loyalty trident sends the drops and XP to the player.
	virtual bool hurtEnemy(shared_ptr<ItemInstance> itemInstance, shared_ptr<LivingEntity> mob, shared_ptr<LivingEntity> attacker);

	// ---- trident enchantments (see TridentEnchantments.h) ---------------------------------------------------------------
	static bool isTrident(shared_ptr<ItemInstance> item);
	// Java's list: Loyalty, Channeling, Riptide, Impaling, Unbreaking, Mending, Curse of Vanishing.
	// Enchantment::canEnchant and the enchanting-table roll both check this.
	static bool isEnchantmentAllowed(Enchantment *e);
	static int getLoyaltyLevel(shared_ptr<ItemInstance> item);
	static int getRiptideLevel(shared_ptr<ItemInstance> item);

	// Loyalty: the victim's drops come to the killer. Items it has just dropped are moved to the killer's feet (picked up
	// at once), and the XP it will drop when its death animation ends is paid out at the killer's feet too (LivingEntity::loyalKillerId).
	static void captureLoyalDrops(shared_ptr<LivingEntity> killer, shared_ptr<LivingEntity> victim);
};
