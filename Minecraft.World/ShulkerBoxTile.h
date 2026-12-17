#pragma once

#include "BaseEntityTile.h"

// neoLegacy - Shulker Box. data = colour (Java order, 0 white .. 15 black). Keeps its contents
// when broken. Right click with a dye to recolour a placed box.
class ShulkerBoxTile : public BaseEntityTile
{
private:
	Icon *topIcons[16];
	Icon *sideIcons[16];

public:
	ShulkerBoxTile(int id);

	virtual shared_ptr<TileEntity> newTileEntity(Level *level) override;
	virtual Icon *getTexture(int face, int data) override;
	virtual void registerIcons(IconRegister *iconRegister) override;
	virtual bool use(Level *level, int x, int y, int z, shared_ptr<Player> player, int clickedFace, float clickX, float clickY, float clickZ, bool soundOnly = false) override;
	virtual void setPlacedBy(Level *level, int x, int y, int z, shared_ptr<LivingEntity> by, shared_ptr<ItemInstance> itemInstance) override;
	virtual void playerWillDestroy(Level *level, int x, int y, int z, int data, shared_ptr<Player> player) override;
	virtual void onRemove(Level *level, int x, int y, int z, int id, int data) override;
	virtual int getResourceCount(Random *random) override;
	virtual bool hasAnalogOutputSignal() override;
	virtual int getAnalogOutputSignal(Level *level, int x, int y, int z, int dir) override;
};
