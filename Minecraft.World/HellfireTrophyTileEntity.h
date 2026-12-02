#pragma once

#include "TileEntity.h"

// neoLegacy - HellFire trophy (placeable, 2026-11-30). The placed trophy's
// tile entity. SkullTileEntity pattern, floor-only: it stores only the
// rotation (0-15, from the placing player's yaw), which the placed
// renderer (HellfireTrophyTileRenderer) reads every frame. No type, no
// owner, no tick — the trophy is a single fixed form.
class HellfireTrophyTileEntity : public TileEntity
{
public:
	eINSTANCEOF GetType() { return eTYPE_HELLFIRETROPHYTILEENTITY; }
	static TileEntity *create() { return new HellfireTrophyTileEntity(); }

private:
	int rotation;

public:
	HellfireTrophyTileEntity();

	void save(CompoundTag *tag);
	void load(CompoundTag *tag);
	shared_ptr<Packet> getUpdatePacket();
	int getRotation();
	void setRotation(int rot);

	// 4J Added
	virtual shared_ptr<TileEntity> clone();
};
