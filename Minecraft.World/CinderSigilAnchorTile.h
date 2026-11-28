#pragma once
#include "Tile.h"

// A Hellfire Anchor starts dormant (data 0). Right-clicking it with a
// Cinder Sigil consumes one sigil and activates the anchor (data 1).
class CinderSigilAnchorTile : public Tile
{
public:
    CinderSigilAnchorTile(int id, Material *material);
    virtual bool use(Level *level, int x, int y, int z, shared_ptr<Player> player,
        int clickedFace, float clickX, float clickY, float clickZ, bool soundOnly = false);
};
