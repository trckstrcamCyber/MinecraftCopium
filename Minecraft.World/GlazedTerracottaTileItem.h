#pragma once

#include "TileItem.h"

// neoLegacy - item form of one of the four Glazed Terracotta ids (aux 0..3 = colour within the id)
class GlazedTerracottaTileItem : public TileItem
{
public:
	GlazedTerracottaTileItem(int id);

	virtual Icon *getIcon(int auxValue) override;
	virtual int getLevelDataForAuxValue(int auxValue) override;
	virtual unsigned int getDescriptionId(shared_ptr<ItemInstance> instance) override;
	virtual unsigned int getDescriptionId(int iData = -1) override;
};
