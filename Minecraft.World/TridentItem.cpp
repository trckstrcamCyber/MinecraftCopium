#include "stdafx.h"
#include "net.minecraft.world.item.h"
#include "net.minecraft.world.entity.projectile.h"
#include "net.minecraft.world.entity.player.h"
#include "net.minecraft.world.level.h"
#include "TridentItem.h"
#include "SoundTypes.h"

TridentItem::TridentItem(int id, const Tier *tier, float thrownDamage)
	: WeaponItem(id - 256, tier), tridentItemId(id), thrownDamage(thrownDamage)
{
	maxStackSize = 1;
}

UseAnim TridentItem::getUseAnimation(shared_ptr<ItemInstance> itemInstance)
{
	// neoLegacy - was UseAnim_bow (the bow pose); the dedicated trident animation raises the arm like Java does.
	return UseAnim_trident;
}

bool TridentItem::isValidRepairItem(shared_ptr<ItemInstance> source, shared_ptr<ItemInstance> repairItem)
{
	if (repairItem != nullptr && repairItem->id == Item::prismarine_shard_Id) return true;
	return WeaponItem::isValidRepairItem(source, repairItem);
}

void TridentItem::releaseUsing(shared_ptr<ItemInstance> itemInstance, Level *level, shared_ptr<Player> player, int durationLeft)
{
	if (itemInstance == nullptr || level == nullptr || player == nullptr) return;

	const int drawTicks = getUseDuration(itemInstance) - durationLeft;
	if (drawTicks < MIN_DRAW_TICKS) return;
	if (itemInstance->getDamageValue() + 1 >= itemInstance->getMaxDamage()) return;

	float power = drawTicks / 20.0f;
	power = ((power * power) + power * 2.0f) / 3.0f;
	if (power < 0.1f) return;
	if (power > 1.0f) power = 1.0f;

	// neoLegacy - throw fix (2026-12-02): match BowItem. The old code returned
	// early on level->isClientSide, which made the throw silently do nothing.
	// Only the entity spawn (and the hand-slot clear) are server-side now;
	// the sound and the durability hit happen on both sides, like the bow.
	itemInstance->hurtAndBreak(1, player);
	shared_ptr<Arrow> projectile = std::make_shared<Arrow>(level, player, power * 2.0f);
	projectile->setTridentItem(tridentItemId, itemInstance->getDamageValue());
	// neoLegacy - Better Tridents: remember the stack (enchantments, name) and the slot it leaves, so the trident
	// comes back as it was and returns to the same slot when it is picked up again.
	projectile->setThrownItem(itemInstance->copy());
	projectile->setTridentSlot(player->inventory->selected);
	// Arrow's damage is speed * baseDamage; at full charge its speed is 3.0.
	projectile->setBaseDamage(thrownDamage / 3.0f);
	projectile->setKnockback(1);
	projectile->pickup = player->abilities.instabuild
		? Arrow::PICKUP_CREATIVE_ONLY : Arrow::PICKUP_ALLOWED;

	level->playSound(player->x, player->y, player->z, eSoundType_ITEM_TRIDENT_THROW, 1.0f, 1.0f);
	if (!level->isClientSide)
	{
		level->addEntity(projectile);
		if (!player->abilities.instabuild)
			player->inventory->setItem(player->inventory->selected, nullptr);
	}
}
