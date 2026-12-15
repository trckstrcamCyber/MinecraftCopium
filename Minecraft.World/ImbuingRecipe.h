#pragma once

class ItemInstance;

// neoLegacy - the rule of imbuing (Illager Invasion): an enchanted item, an enchanted book carrying ONE
// enchantment at the SAME level the item has it, and a Hallowed Gem make the item one level stronger,
// past the normal maximum, up to the limits in getImbuingMax. No XP. The Imbuing Table's menu
// (ImbuingMenu) is the only caller; there is no crafting recipe for this.
// UNCOMPILED (2026-12-15 staging).
class ImbuingRecipe
{
public:
	// the highest level an enchantment can be imbued to; 0 if it cannot be imbued
	static int getImbuingMax(int enchantmentId);

	// the imbued item (count 1), or nullptr when these three do not make an imbuing.
	// Pure: never mutates item/book/gem, so the menu can re-run it to revalidate a
	// result at pickup time. outEnchantId / outNewLevel (optional) are only written on success.
	static shared_ptr<ItemInstance> imbue(shared_ptr<ItemInstance> item, shared_ptr<ItemInstance> book, shared_ptr<ItemInstance> gem, int *outEnchantId = nullptr, int *outNewLevel = nullptr);
};
