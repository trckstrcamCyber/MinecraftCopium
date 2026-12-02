#include "stdafx.h"
#include "com.mojang.nbt.h"
#include "net.minecraft.network.packet.h"
#include "net.minecraft.world.level.h"
#include "TileEntityDataPacket.h"
#include "HellfireTrophyTileEntity.h"

HellfireTrophyTileEntity::HellfireTrophyTileEntity()
{
	rotation = 0;
}

void HellfireTrophyTileEntity::save(CompoundTag *tag)
{
	TileEntity::save(tag);
	tag->putByte(L"Rot", static_cast<BYTE>(rotation & 0xff));
}

void HellfireTrophyTileEntity::load(CompoundTag *tag)
{
	TileEntity::load(tag);
	rotation = tag->getByte(L"Rot");
}

shared_ptr<Packet> HellfireTrophyTileEntity::getUpdatePacket()
{
	CompoundTag *tag = new CompoundTag();
	save(tag);
	return std::make_shared<TileEntityDataPacket>(x, y, z, TileEntityDataPacket::TYPE_HELLFIRE_TROPHY, tag);
}

int HellfireTrophyTileEntity::getRotation()
{
	return rotation;
}

void HellfireTrophyTileEntity::setRotation(int rot)
{
	rotation = rot;
}

// 4J Added
shared_ptr<TileEntity> HellfireTrophyTileEntity::clone()
{
	shared_ptr<HellfireTrophyTileEntity> result = std::make_shared<HellfireTrophyTileEntity>();
	TileEntity::clone(result);

	result->rotation = rotation;
	return result;
}
