#include "stdafx.h"
#include "net.minecraft.world.level.tile.h"
#include "ItemInstance.h"
#include "GlazedTerracottaTile.h"
#include "GlazedTerracottaTileItem.h"

namespace
{
	// Java colour order, matching GlazedTerracottaTile::getColor
	const unsigned int GLAZED_DESCS[16] =
	{
		IDS_TILE_GLAZED_TERRACOTTA_WHITE, IDS_TILE_GLAZED_TERRACOTTA_ORANGE, IDS_TILE_GLAZED_TERRACOTTA_MAGENTA,
		IDS_TILE_GLAZED_TERRACOTTA_LIGHT_BLUE, IDS_TILE_GLAZED_TERRACOTTA_YELLOW, IDS_TILE_GLAZED_TERRACOTTA_LIME,
		IDS_TILE_GLAZED_TERRACOTTA_PINK, IDS_TILE_GLAZED_TERRACOTTA_GRAY, IDS_TILE_GLAZED_TERRACOTTA_SILVER,
		IDS_TILE_GLAZED_TERRACOTTA_CYAN, IDS_TILE_GLAZED_TERRACOTTA_PURPLE, IDS_TILE_GLAZED_TERRACOTTA_BLUE,
		IDS_TILE_GLAZED_TERRACOTTA_BROWN, IDS_TILE_GLAZED_TERRACOTTA_GREEN, IDS_TILE_GLAZED_TERRACOTTA_RED,
		IDS_TILE_GLAZED_TERRACOTTA_BLACK
	};
}

GlazedTerracottaTileItem::GlazedTerracottaTileItem(int id) : TileItem(id)
{
	setMaxDamage(0);
	setStackedByData(true);
}

Icon *GlazedTerracottaTileItem::getIcon(int auxValue)
{
	return Tile::tiles[getTileId()]->getTexture(2, auxValue & 3);
}

int GlazedTerracottaTileItem::getLevelDataForAuxValue(int auxValue)
{
	return auxValue & 3;
}

unsigned int GlazedTerracottaTileItem::getDescriptionId(shared_ptr<ItemInstance> instance)
{
	return GLAZED_DESCS[GlazedTerracottaTile::getColor(getTileId(), instance->getAuxValue())];
}

unsigned int GlazedTerracottaTileItem::getDescriptionId(int iData)
{
	return GLAZED_DESCS[GlazedTerracottaTile::getColor(getTileId(), iData < 0 ? 0 : iData)];
}
