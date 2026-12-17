#include "stdafx.h"
#include "net.minecraft.world.entity.h"
#include "TridentEnchantments.h"
#include "EnchantmentCategory.h"

const float ImpalingEnchantment::BONUS_PER_LEVEL = 2.5f;

// ---- Loyalty (Java: cost 5 + 7 * level, max 50; weight 5) -------------------------------------------------------------------
LoyaltyEnchantment::LoyaltyEnchantment(int id, int frequency) : Enchantment(id, frequency, EnchantmentCategory::trident)
{
	setDescriptionId(IDS_ENCHANTMENT_LOYALTY);
}

int LoyaltyEnchantment::getMinCost(int level)
{
	return 5 + level * 7;
}

int LoyaltyEnchantment::getMaxCost(int level)
{
	return 50;
}

int LoyaltyEnchantment::getMaxLevel()
{
	return 3;
}

bool LoyaltyEnchantment::isCompatibleWith(Enchantment *other) const
{
	if (other == this) return false;
	return other != Enchantment::riptide;
}

// ---- Channeling (Java: cost 25-50; weight 1) --------------------------------------------------------------------------------
ChannelingEnchantment::ChannelingEnchantment(int id, int frequency) : Enchantment(id, frequency, EnchantmentCategory::trident)
{
	setDescriptionId(IDS_ENCHANTMENT_CHANNELING);
}

int ChannelingEnchantment::getMinCost(int level)
{
	return 25;
}

int ChannelingEnchantment::getMaxCost(int level)
{
	return 50;
}

int ChannelingEnchantment::getMaxLevel()
{
	return 1;
}

bool ChannelingEnchantment::isCompatibleWith(Enchantment *other) const
{
	if (other == this) return false;
	return other != Enchantment::riptide;
}

// ---- Riptide (Java: cost 10 + 7 * level, max 50; weight 2) ------------------------------------------------------------------
RiptideEnchantment::RiptideEnchantment(int id, int frequency) : Enchantment(id, frequency, EnchantmentCategory::trident)
{
	setDescriptionId(IDS_ENCHANTMENT_RIPTIDE);
}

int RiptideEnchantment::getMinCost(int level)
{
	return 10 + level * 7;
}

int RiptideEnchantment::getMaxCost(int level)
{
	return 50;
}

int RiptideEnchantment::getMaxLevel()
{
	return 3;
}

bool RiptideEnchantment::isCompatibleWith(Enchantment *other) const
{
	if (other == this) return false;
	return other != Enchantment::loyalty && other != Enchantment::channeling;
}

// ---- Impaling (Java: cost 1 + 8 * (level - 1), range 20; weight 2) ----------------------------------------------------------
ImpalingEnchantment::ImpalingEnchantment(int id, int frequency) : Enchantment(id, frequency, EnchantmentCategory::trident)
{
	setDescriptionId(IDS_ENCHANTMENT_IMPALING);
}

int ImpalingEnchantment::getMinCost(int level)
{
	return 1 + (level - 1) * 8;
}

int ImpalingEnchantment::getMaxCost(int level)
{
	return getMinCost(level) + 20;
}

int ImpalingEnchantment::getMaxLevel()
{
	return 5;
}

float ImpalingEnchantment::getDamageBonus(int level, shared_ptr<LivingEntity> target)
{
	return getBonus(level, target);
}

float ImpalingEnchantment::getBonus(int level, shared_ptr<Entity> target)
{
	if (level <= 0 || target == nullptr) return 0.0f;
	// Bedrock: any mob in water or rain, not only aquatic ones (Better Tridents does the same on Java).
	if (!target->isInWaterOrRain()) return 0.0f;
	return BONUS_PER_LEVEL * level;
}
