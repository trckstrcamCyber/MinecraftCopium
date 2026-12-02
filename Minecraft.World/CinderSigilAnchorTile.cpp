#include "stdafx.h"
#include "CinderSigilAnchorTile.h"
#include "Inventory.h"
#include "net.minecraft.world.item.h"
#include "net.minecraft.world.entity.player.h"
#include "net.minecraft.world.level.h"
#include "net.minecraft.world.level.tile.h"

CinderSigilAnchorTile::CinderSigilAnchorTile(int id, Material *material)
    : Tile(id, material)
{
}

bool CinderSigilAnchorTile::use(Level *level, int x, int y, int z, shared_ptr<Player> player,
    int clickedFace, float clickX, float clickY, float clickZ, bool soundOnly)
{
    if (level == nullptr || player == nullptr || soundOnly) return false;
    // A client acknowledges the click; the server performs the inventory and block mutation.
    if (level->isClientSide) return true;
    if (level->getTile(x, y, z) != Tile::hellfire_anchor_Id) return false;
    if (level->getData(x, y, z) != 0) return true; // already activated
    // The sigil must be held, like the altar's Flint and Steel. A sigil sitting
    // elsewhere in the inventory is not consumed, and with no sigil held the
    // click is not swallowed so blocks can still be placed against the anchor.
    shared_ptr<ItemInstance> held = player->getSelectedItem();
    if (held == nullptr || held->id != Item::cinder_sigil_Id) return false;

    if (!player->inventory->removeResource(Item::cinder_sigil_Id)) return true;
    level->setTileAndData(x, y, z, Tile::hellfire_anchor_Id, 1, Tile::UPDATE_ALL);
    return true;
}
