#pragma once

#include "com.mojang.nbt.h"
#include "TileEntity.h"
#include "Container.h"

class Player;
class CompoundTag;

// neoLegacy - 27 slot storage of a Shulker Box. The contents travel with the box item.
class ShulkerBoxTileEntity : public TileEntity, public Container
{
public:
	eINSTANCEOF GetType() { return eTYPE_SHULKERBOXTILEENTITY; }
	static TileEntity *create() { return new ShulkerBoxTileEntity(); }

	static const unsigned int SLOT_COUNT = 27;

	using TileEntity::setChanged;

private:
	ItemInstanceArray items;
	wstring name;		// only set for a box renamed on an anvil
	bool skipDrop;		// creative players breaking an empty box get nothing

public:
	ShulkerBoxTileEntity();
	virtual ~ShulkerBoxTileEntity();

	bool isEmpty();
	void setSkipDrop() { skipDrop = true; }
	bool getSkipDrop() const { return skipDrop; }
	const wstring &getRealName() const { return name; }
	void setCustomName(const wstring &newName) { name = newName; }

	void saveItems(CompoundTag *base);
	void loadItems(CompoundTag *base);

	virtual int getContainerType() override;
	virtual unsigned int getContainerSize() override;
	virtual shared_ptr<ItemInstance> getItem(unsigned int slot) override;
	virtual shared_ptr<ItemInstance> removeItem(unsigned int slot, int count) override;
	virtual shared_ptr<ItemInstance> removeItemNoUpdate(int slot) override;
	virtual void setItem(unsigned int slot, shared_ptr<ItemInstance> item) override;
	virtual wstring getName() override;
	virtual wstring getCustomName() override;
	virtual bool hasCustomName() override;
	virtual void load(CompoundTag *base) override;
	virtual void save(CompoundTag *base) override;
	virtual int getMaxStackSize() const override;
	virtual bool stillValid(shared_ptr<Player> player) override;
	virtual void setChanged() override;
	virtual void startOpen() override;
	virtual void stopOpen() override;
	virtual bool canPlaceItem(int slot, shared_ptr<ItemInstance> item) override;
	virtual shared_ptr<TileEntity> clone() override;
};
