#pragma once

#include "StructurePiece.h"

/**
 * Native Legacy implementation of the YUNG's Better Mineshafts layout.
 * One serialized piece type is used for all component variants; Kind and
 * Theme are stored in the piece NBT so old structure-piece ordinals remain
 * unchanged and existing vanilla mineshafts remain loadable.
 */
class BetterMineshaftPiece : public StructurePiece
{
public:
    enum Kind
    {
        KIND_ENTRY = 0,
        KIND_BIG_TUNNEL,
        KIND_SMALL_TUNNEL,
        KIND_CROSSING,
        KIND_STAIRS,
        KIND_SIDE_ROOM,
        KIND_ORE_DEPOSIT,
        KIND_ZOMBIE_ROOM
    };

    enum Theme
    {
        THEME_OAK = 0,
        THEME_ACACIA,
        THEME_DESERT,
        THEME_DRIPSTONE,
        THEME_ICE,
        THEME_JUNGLE,
        THEME_LUSH,
        THEME_MESA,
        THEME_MUSHROOM,
        THEME_OVERGROWN,
        THEME_RED_DESERT,
        THEME_SPRUCE,
        THEME_SPRUCE_SNOWY
    };

    static StructurePiece* Create() { return new BetterMineshaftPiece(); }
    virtual EStructurePiece GetType() { return eStructurePiece_BetterMineshaftPiece; }

    BetterMineshaftPiece();
    BetterMineshaftPiece(Kind kind, int genDepth, int theme, int footX, int footY, int footZ,
                         int direction, int width, int height, int depth);
    BetterMineshaftPiece(Kind kind, int genDepth, int theme, BoundingBox* box,
                         int centerX, int centerZ, int roomY, int direction);

    virtual void addChildren(StructurePiece* startPiece, list<StructurePiece*>* pieces, Random* random);
    virtual bool postProcess(Level* level, Random* random, BoundingBox* chunkBB);

    Kind getKind() const { return kind; }
    int getTheme() const { return theme; }

protected:
    virtual void addAdditonalSaveData(CompoundTag* tag);
    virtual void readAdditonalSaveData(CompoundTag* tag);

private:
    Kind kind;
    int theme;
    int centerX;
    int centerZ;
    int roomY;
    int entryDirection;
    int branchAlong[3];
    int branchSide[3];

    static bool addComponent(list<StructurePiece*>* pieces, Kind kind, int genDepth, int theme,
                             int footX, int footY, int footZ, int direction,
                             int width, int height, int depth, Random* random);
    void addMainTunnel(list<StructurePiece*>* pieces, Random* random);
    bool addSideBranch(list<StructurePiece*>* pieces, Random* random, int along, bool positiveSide);
    void buildEntry(Level* level, Random* random, BoundingBox* chunkBB);
    void buildTunnel(Level* level, Random* random, BoundingBox* chunkBB, bool large, bool stairs);
    void buildCrossing(Level* level, Random* random, BoundingBox* chunkBB);
    void buildRoom(Level* level, Random* random, BoundingBox* chunkBB, bool oreRoom, bool zombieRoom);
};
