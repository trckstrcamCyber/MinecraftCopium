#include "stdafx.h"
#include "net.minecraft.world.item.h"
#include "net.minecraft.world.item.enchantment.h"
#include "ItemInstance.h"
#include "EnchantmentHelper.h"
#include "ImbuingRecipe.h"

// UNCOMPILED (2026-12-15 staging).

// Null-safe id test: the enchantment statics are only set by Enchantment::staticCtor(),
// so a call before that must answer "not imbuable" instead of dereferencing nullptr.
static bool isEnchantment(Enchantment *enchantment, int id)
{
	return enchantment != nullptr && enchantment->id == id;
}

// The mod's imbuing_levels data map, for the enchantments this build has (Sweeping Edge does not
// exist here). The trident four are capped at their vanilla maxima (Loyalty III, Channeling I,
// Riptide III, Impaling V) pending Cameron's decision on mod-faithful caps. Anything not listed -- curses, Mending, Silk Touch, Infinity,
// the neoLegacy customs -- returns 0 and cannot be imbued.
int ImbuingRecipe::getImbuingMax(int id)
{
	if (isEnchantment(Enchantment::allDamageProtection, id)) return 10;
	if (isEnchantment(Enchantment::fireProtection, id)) return 8;
	if (isEnchantment(Enchantment::fallProtection, id)) return 8;
	if (isEnchantment(Enchantment::explosionProtection, id)) return 8;
	if (isEnchantment(Enchantment::projectileProtection, id)) return 8;
	if (isEnchantment(Enchantment::thorns, id)) return 5;
	if (isEnchantment(Enchantment::damageBonus, id)) return 10;
	if (isEnchantment(Enchantment::damageBonusUndead, id)) return 10;
	if (isEnchantment(Enchantment::damageBonusArthropods, id)) return 10;
	if (isEnchantment(Enchantment::knockback, id)) return 5;
	if (isEnchantment(Enchantment::fireAspect, id)) return 5;
	if (isEnchantment(Enchantment::lootBonus, id)) return 10;
	if (isEnchantment(Enchantment::diggingBonus, id)) return 10;
	if (isEnchantment(Enchantment::digDurability, id)) return 10;
	if (isEnchantment(Enchantment::resourceBonus, id)) return 10;
	if (isEnchantment(Enchantment::arrowBonus, id)) return 10;
	if (isEnchantment(Enchantment::arrowKnockback, id)) return 3;
	if (isEnchantment(Enchantment::piercing, id)) return 10;
	if (isEnchantment(Enchantment::lure, id)) return 10;
	if (isEnchantment(Enchantment::luckOfTheSea, id)) return 10;
	if (isEnchantment(Enchantment::density, id)) return 5;
	if (isEnchantment(Enchantment::breach, id)) return 5;
	if (isEnchantment(Enchantment::windBurst, id)) return 5;
	if (isEnchantment(Enchantment::loyalty, id)) return 3;
	if (isEnchantment(Enchantment::channeling, id)) return 1;
	if (isEnchantment(Enchantment::riptide, id)) return 3;
	if (isEnchantment(Enchantment::impaling, id)) return 5;
	return 0;
}

// One enchanted item (not a book, not a gem), one book with exactly one enchantment, one Hallowed Gem.
// The enchantment can be imbued, the book is below its imbuing maximum, and the item already has the
// same enchantment at the same level as the book.
//
// Deliberately NO Enchantment::canEnchant() / isCompatibleWith() re-check: imbuing raises an
// enchantment the item already carries and adds none, so compatibility cannot change, and re-checking
// would only block legitimate anvil-applied combinations the enchanting table would not offer.
shared_ptr<ItemInstance> ImbuingRecipe::imbue(shared_ptr<ItemInstance> item, shared_ptr<ItemInstance> book, shared_ptr<ItemInstance> gem, int *outEnchantId, int *outNewLevel)
{
	if (item == nullptr || book == nullptr || gem == nullptr) return nullptr;
	if (item->count <= 0 || book->count <= 0 || gem->count <= 0) return nullptr;
	if (book->id != Item::enchanted_book_Id || gem->id != Item::hallowed_gem_Id) return nullptr;
	if (item->id == Item::enchanted_book_Id || item->id == Item::hallowed_gem_Id) return nullptr;

	unordered_map<int, int> *bookEnchants = EnchantmentHelper::getEnchantments(book);
	unordered_map<int, int> *itemEnchants = EnchantmentHelper::getEnchantments(item);
	shared_ptr<ItemInstance> result = nullptr;
	if (bookEnchants != nullptr && itemEnchants != nullptr && bookEnchants->size() == 1)
	{
		int id = bookEnchants->begin()->first;
		int bookLevel = bookEnchants->begin()->second;
		int max = getImbuingMax(id);
		auto it = itemEnchants->find(id);
		// bookLevel >= 1 also rejects corrupt zero/negative levels; bookLevel < max is the cap
		// (a book already at the cap, or past it, makes no result).
		if (max > 0 && bookLevel >= 1 && bookLevel < max && it != itemEnchants->end() && it->second == bookLevel)
		{
			result = item->copy();
			result->count = 1;
			(*itemEnchants)[id] = bookLevel + 1;
			EnchantmentHelper::setEnchantments(itemEnchants, result);
			if (outEnchantId != nullptr) *outEnchantId = id;
			if (outNewLevel != nullptr) *outNewLevel = bookLevel + 1;
		}
	}
	delete bookEnchants;
	delete itemEnchants;
	return result;
}
