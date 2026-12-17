#pragma once

#include "Enchantment.h"

class Entity;
class LivingEntity;

// ---------------------------------------------------------------------------------------------------------------------------
// neoLegacy - the four trident enchantments (Java 1.21 numbers, Bedrock-style Impaling). All of them only fit a trident
// (EnchantmentCategory::trident). A trident also takes Unbreaking, Mending and Curse of Vanishing - see
// TridentItem::isEnchantmentAllowed for the full list.
//
//   Loyalty   (I-III) a thrown trident flies back to you, faster per level; also from the void and from lava, and the drops and
//                     XP of what it kills come with it             - read by Arrow::tick / TridentItem::captureLoyalDrops
//   Channeling (I)    in a thunderstorm a thrown trident that hits a mob under open sky calls down lightning - read by Arrow::tick
//   Riptide   (I-III) instead of throwing, launches you forward while you are in water or rain - read by TridentItem::releaseUsing
//   Impaling  (I-V)   +2.5 damage per level against any mob that is in water or rain (Bedrock behaviour; Java only counts
//                     aquatic mobs)                                 - read by getDamageBonus (melee) and Arrow::tick (thrown)
//
// Riptide cannot be combined with Loyalty or Channeling (the same exclusion Java uses).
// ---------------------------------------------------------------------------------------------------------------------------

class LoyaltyEnchantment : public Enchantment
{
public:
	LoyaltyEnchantment(int id, int frequency);
	virtual int getMinCost(int level);
	virtual int getMaxCost(int level);
	virtual int getMaxLevel();
	virtual bool isCompatibleWith(Enchantment *other) const;
};

class ChannelingEnchantment : public Enchantment
{
public:
	ChannelingEnchantment(int id, int frequency);
	virtual int getMinCost(int level);
	virtual int getMaxCost(int level);
	virtual int getMaxLevel();
	virtual bool isCompatibleWith(Enchantment *other) const;
};

class RiptideEnchantment : public Enchantment
{
public:
	RiptideEnchantment(int id, int frequency);
	virtual int getMinCost(int level);
	virtual int getMaxCost(int level);
	virtual int getMaxLevel();
	virtual bool isCompatibleWith(Enchantment *other) const;
};

class ImpalingEnchantment : public Enchantment
{
public:
	// Extra damage per level against a target that is in water or rain.
	static const float BONUS_PER_LEVEL;

	ImpalingEnchantment(int id, int frequency);
	virtual int getMinCost(int level);
	virtual int getMaxCost(int level);
	virtual int getMaxLevel();

	// Melee: EnchantmentHelper::getDamageBonus sums this over the carried item.
	virtual float getDamageBonus(int level, shared_ptr<LivingEntity> target);

	// Used by both the melee path above and the thrown trident (Arrow::tick).
	static float getBonus(int level, shared_ptr<Entity> target);
};
