#include "stdafx.h"
#include "net.minecraft.world.h"
#include "net.minecraft.world.level.h"
#include "net.minecraft.world.entity.h"
#include "net.minecraft.world.item.h"
#include "DyePowderItem.h"
#include "GlazedTerracottaTile.h"

GlazedTerracottaTile::GlazedTerracottaTile(int id) : Tile(id, Material::stone)
{
	firstColor = (id - Tile::glazed_terracotta_Id) * PER_ID;
	for (int i = 0; i < PER_ID; ++i) icons[i] = nullptr;
}

Icon *GlazedTerracottaTile::getTexture(int face, int data)
{
	(void)face;
	return icons[data & 3];
}

int GlazedTerracottaTile::getSpawnResourcesAuxValue(int data)
{
	return data & 3; // drop the facing bits
}

int GlazedTerracottaTile::cloneTileData(Level *level, int x, int y, int z)
{
	return level->getData(x, y, z) & 3;
}

shared_ptr<ItemInstance> GlazedTerracottaTile::getSilkTouchItemInstance(int data)
{
	return std::make_shared<ItemInstance>(id, 1, data & 3);
}

void GlazedTerracottaTile::setPlacedBy(Level *level, int x, int y, int z, shared_ptr<LivingEntity> by, shared_ptr<ItemInstance> itemInstance)
{
	if (by == nullptr) return;
	// yaw quadrant: 0 south, 1 west, 2 north, 3 east. The top of the pattern points away from the placer.
	int dir = Mth::floor(by->yRot * 4.0f / 360.0f + 0.5f) & 3;
	int compass = (dir + 2) & 3;
	int data = (level->getData(x, y, z) & 3) | (compass << 2);
	level->setData(x, y, z, data, Tile::UPDATE_CLIENTS);
}

void GlazedTerracottaTile::registerIcons(IconRegister *iconRegister)
{
	// COLOR_TEXTURES is in dye order (0 black .. 15 white), the reverse of Java order
	for (int i = 0; i < PER_ID; ++i)
		icons[i] = iconRegister->registerIcon(L"glazed_terracotta_" + DyePowderItem::COLOR_TEXTURES[15 - (firstColor + i)]);
}
