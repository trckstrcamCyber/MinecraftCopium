#include "stdafx.h"
#include "com.mojang.nbt.h"
#include "net.minecraft.world.level.tile.h"
#include "net.minecraft.world.item.h"
#include "HtmlString.h"
#include "ShulkerBoxTileItem.h"

namespace
{
	// Java colour order
	const unsigned int SHULKER_DESCS[16] =
	{
		IDS_TILE_SHULKER_BOX_WHITE, IDS_TILE_SHULKER_BOX_ORANGE, IDS_TILE_SHULKER_BOX_MAGENTA,
		IDS_TILE_SHULKER_BOX_LIGHT_BLUE, IDS_TILE_SHULKER_BOX_YELLOW, IDS_TILE_SHULKER_BOX_LIME,
		IDS_TILE_SHULKER_BOX_PINK, IDS_TILE_SHULKER_BOX_GRAY, IDS_TILE_SHULKER_BOX_SILVER,
		IDS_TILE_SHULKER_BOX_CYAN, IDS_TILE_SHULKER_BOX_PURPLE, IDS_TILE_SHULKER_BOX_BLUE,
		IDS_TILE_SHULKER_BOX_BROWN, IDS_TILE_SHULKER_BOX_GREEN, IDS_TILE_SHULKER_BOX_RED,
		IDS_TILE_SHULKER_BOX_BLACK
	};
}

ShulkerBoxTileItem::ShulkerBoxTileItem(int id) : TileItem(id)
{
	setMaxDamage(0);
	setStackedByData(true);
	setMaxStackSize(1);
}

Icon *ShulkerBoxTileItem::getIcon(int auxValue)
{
	return Tile::tiles[getTileId()]->getTexture(2, auxValue & 15);
}

int ShulkerBoxTileItem::getLevelDataForAuxValue(int auxValue)
{
	return auxValue & 15;
}

unsigned int ShulkerBoxTileItem::getDescriptionId(shared_ptr<ItemInstance> instance)
{
	return SHULKER_DESCS[instance->getAuxValue() & 15];
}

unsigned int ShulkerBoxTileItem::getDescriptionId(int iData)
{
	return SHULKER_DESCS[(iData < 0 ? 10 : iData) & 15];
}

// Java style preview: the first five stacks inside the box
void ShulkerBoxTileItem::appendHoverText(shared_ptr<ItemInstance> itemInstance, shared_ptr<Player> player, vector<HtmlString> *lines, bool advanced)
{
	CompoundTag *tag = itemInstance->getTag();
	if (tag == nullptr || !tag->contains(L"BlockEntityTag")) return;
	CompoundTag *contents = tag->getCompound(L"BlockEntityTag");
	if (!contents->contains(L"Items")) return;

	ListTag<CompoundTag> *list = (ListTag<CompoundTag> *) contents->getList(L"Items");
	int shown = 0;
	for (int i = 0; i < list->size() && shown < 5; i++)
	{
		shared_ptr<ItemInstance> stack = ItemInstance::fromTag(list->get(i));
		if (stack == nullptr) continue;
		lines->push_back(HtmlString(stack->getHoverName() + L" x" + std::to_wstring(stack->count)));
		shown++;
	}
	if (list->size() > shown)
		lines->push_back(HtmlString(L"+" + std::to_wstring(list->size() - shown)));
}
