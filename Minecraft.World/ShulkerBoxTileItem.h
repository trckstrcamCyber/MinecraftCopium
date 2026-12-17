#pragma once

#include "TileItem.h"

// neoLegacy - item form of the Shulker Box. aux = colour; contents live in the item's NBT.
class ShulkerBoxTileItem : public TileItem
{
public:
	ShulkerBoxTileItem(int id);

	virtual Icon *getIcon(int auxValue) override;
	virtual int getLevelDataForAuxValue(int auxValue) override;
	virtual unsigned int getDescriptionId(shared_ptr<ItemInstance> instance) override;
	virtual unsigned int getDescriptionId(int iData = -1) override;
	virtual void appendHoverText(shared_ptr<ItemInstance> itemInstance, shared_ptr<Player> player, vector<HtmlString> *lines, bool advanced) override;
};
