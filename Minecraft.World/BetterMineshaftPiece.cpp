#include "stdafx.h"
#include "net.minecraft.world.level.levelgen.structure.h"
#include "net.minecraft.world.level.h"
#include "net.minecraft.world.level.tile.h"
#include "net.minecraft.world.level.biome.h"
#include "net.minecraft.world.level.tile.entity.h"
#include "MobSpawnerTileEntity.h"
#include "MineShaftPieces.h"
#include "BetterMineshaftPiece.h"
#include "Direction.h"

namespace
{
const int MAX_BETTER_MINESHAFT_PIECES = 112;
const int BIG_WIDTH = 9;
const int BIG_HEIGHT = 8;
const int BIG_DEPTH = 24;
const int SMALL_WIDTH = 5;
const int SMALL_HEIGHT = 5;
const int SMALL_DEPTH = 8;

struct MineshaftPalette
{
    int mainBlock;
    int mainData;
    int supportBlock;
    int supportData;
    int floorBlock;
    int floorData;
    int accentBlock;
    int vineChance;
};

MineshaftPalette getPalette(int theme)
{
    MineshaftPalette p = { Tile::planks_Id, 0, Tile::fence_Id, 0, Tile::planks_Id, 0, Tile::cobblestone_Id, 10 };
    switch (theme)
    {
    case BetterMineshaftPiece::THEME_ACACIA:
        p.mainData = 4; p.supportBlock = Tile::acacia_fence_Id; p.vineChance = 8; break;
    case BetterMineshaftPiece::THEME_DESERT:
        p.mainBlock = Tile::sandstone_Id; p.floorBlock = Tile::sandstone_Id;
        p.supportBlock = Tile::cobblestone_wall_Id; p.accentBlock = Tile::sandstone_Id;
        p.vineChance = 0; break;
    case BetterMineshaftPiece::THEME_DRIPSTONE:
        p.supportBlock = Tile::fence_Id; p.accentBlock = Tile::mossy_cobblestone_Id;
        p.vineChance = 8; break;
    case BetterMineshaftPiece::THEME_ICE:
        p.mainBlock = Tile::packed_ice_Id; p.floorBlock = Tile::packed_ice_Id;
        p.accentBlock = Tile::snow_Id; p.vineChance = 0; break;
    case BetterMineshaftPiece::THEME_JUNGLE:
        p.mainData = 3; p.supportBlock = Tile::jungle_fence_Id; p.vineChance = 45; break;
    case BetterMineshaftPiece::THEME_LUSH:
        p.accentBlock = Tile::mossy_cobblestone_Id; p.vineChance = 35; break;
    case BetterMineshaftPiece::THEME_MESA:
        p.mainData = 5; p.supportBlock = Tile::dark_oak_fence_Id; p.vineChance = 5; break;
    case BetterMineshaftPiece::THEME_MUSHROOM:
        p.mainBlock = Tile::red_mushroom_block_Id; p.supportBlock = Tile::fence_Id;
        p.floorBlock = Tile::brown_mushroom_block_Id; p.accentBlock = Tile::brown_mushroom_block_Id;
        p.vineChance = 5; break;
    case BetterMineshaftPiece::THEME_OVERGROWN:
        p.mainData = 1; p.supportBlock = Tile::spruce_fence_Id;
        p.accentBlock = Tile::mossy_cobblestone_Id; p.vineChance = 50; break;
    case BetterMineshaftPiece::THEME_RED_DESERT:
        p.mainBlock = Tile::red_sandstone_Id; p.floorBlock = Tile::red_sandstone_Id;
        p.supportBlock = Tile::cobblestone_wall_Id; p.accentBlock = Tile::red_sandstone_Id;
        p.vineChance = 0; break;
    case BetterMineshaftPiece::THEME_SPRUCE:
        p.mainData = 1; p.supportBlock = Tile::spruce_fence_Id; p.vineChance = 5; break;
    case BetterMineshaftPiece::THEME_SPRUCE_SNOWY:
        p.mainData = 1; p.supportBlock = Tile::spruce_fence_Id;
        p.accentBlock = Tile::snow_Id; p.vineChance = 0; break;
    default:
        break;
    }
    return p;
}

bool overlapsExistingPiece(list<StructurePiece*>* pieces, BoundingBox* candidate)
{
    for (auto piece : *pieces)
    {
        BetterMineshaftPiece* better = dynamic_cast<BetterMineshaftPiece*>(piece);
        if (better != nullptr && better->getKind() == BetterMineshaftPiece::KIND_ENTRY)
            continue;
        if (piece != nullptr && piece->getBoundingBox() != nullptr && piece->getBoundingBox()->intersects(candidate))
            return true;
    }
    return false;
}

int clampY(int y)
{
    if (y < Level::minBuildHeight + 1) return Level::minBuildHeight + 1;
    if (y >= Level::maxBuildHeight) return Level::maxBuildHeight - 1;
    return y;
}

void placeAt(StructurePiece* piece, Level* level, BoundingBox* chunkBB,
             int block, int data, int x, int y, int z)
{
    if (y <= Level::minBuildHeight || y >= Level::maxBuildHeight)
        return;
    piece->placeBlock(level, block, data, x, y, z, chunkBB);
}

int stableSeed(BoundingBox* box, int kind, int theme)
{
    int64_t seed = static_cast<int64_t>(box->x0) * 341873128712LL;
    seed ^= static_cast<int64_t>(box->z0) * 132897987541LL;
    seed ^= static_cast<int64_t>(box->y0) * 42317861LL;
    seed ^= static_cast<int64_t>(kind * 977 + theme * 131);
    return static_cast<int>(seed ^ (seed >> 32));
}

int directionForPerpendicular(int direction, bool positive)
{
    if (direction == Direction::NORTH || direction == Direction::SOUTH)
        return positive ? Direction::EAST : Direction::WEST;
    return positive ? Direction::SOUTH : Direction::NORTH;
}

int railDataForOrientation(int direction)
{
    return (direction == Direction::EAST || direction == Direction::WEST)
        ? BaseRailTile::DIR_FLAT_X : BaseRailTile::DIR_FLAT_Z;
}
}

BetterMineshaftPiece::BetterMineshaftPiece()
     : StructurePiece(0), kind(KIND_ENTRY), theme(THEME_OAK), centerX(0), centerZ(0), roomY(24), entryDirection(Direction::NORTH)
{
    for (int i = 0; i < 3; ++i) { branchAlong[i] = -1; branchSide[i] = -1; }
}

BetterMineshaftPiece::BetterMineshaftPiece(Kind kind, int genDepth, int theme,
                                           int footX, int footY, int footZ, int direction,
                                           int width, int height, int depth)
    : StructurePiece(genDepth), kind(kind), theme(theme), centerX(0), centerZ(0), roomY(footY), entryDirection(direction)
{
    for (int i = 0; i < 3; ++i) { branchAlong[i] = -1; branchSide[i] = -1; }
    orientation = direction;
    boundingBox = BoundingBox::orientBox(footX, footY, footZ, 0, 0, 0,
                                          width, height, depth, direction);
}

BetterMineshaftPiece::BetterMineshaftPiece(Kind kind, int genDepth, int theme, BoundingBox* box,
                                           int centerX, int centerZ, int roomY, int direction)
    : StructurePiece(genDepth), kind(kind), theme(theme), centerX(centerX), centerZ(centerZ), roomY(roomY), entryDirection(direction)
{
    for (int i = 0; i < 3; ++i) { branchAlong[i] = -1; branchSide[i] = -1; }
    orientation = kind == KIND_ENTRY ? Direction::UNDEFINED : direction;
    boundingBox = box;
}

void BetterMineshaftPiece::addAdditonalSaveData(CompoundTag* tag)
{
    tag->putInt(L"BMKind", static_cast<int>(kind));
    tag->putInt(L"BMTheme", theme);
    tag->putInt(L"BMCenterX", centerX);
    tag->putInt(L"BMCenterZ", centerZ);
    tag->putInt(L"BMRoomY", roomY);
    tag->putInt(L"BMEntryDirection", entryDirection);
    for (int i = 0; i < 3; ++i)
    {
        const wstring alongKey = L"BMBranchAlong" + std::to_wstring(i);
        const wstring sideKey = L"BMBranchSide" + std::to_wstring(i);
        tag->putInt(alongKey, branchAlong[i]);
        tag->putInt(sideKey, branchSide[i]);
    }
}

void BetterMineshaftPiece::readAdditonalSaveData(CompoundTag* tag)
{
    kind = static_cast<Kind>(tag->getInt(L"BMKind"));
    if (kind < KIND_ENTRY || kind > KIND_ZOMBIE_ROOM) kind = KIND_ENTRY;
    theme = tag->getInt(L"BMTheme");
    if (theme < THEME_OAK || theme > THEME_SPRUCE_SNOWY) theme = THEME_OAK;
    centerX = tag->getInt(L"BMCenterX");
    centerZ = tag->getInt(L"BMCenterZ");
    roomY = tag->getInt(L"BMRoomY");
    entryDirection = tag->contains(L"BMEntryDirection") ? tag->getInt(L"BMEntryDirection") : Direction::NORTH;
    if (entryDirection < Direction::SOUTH || entryDirection > Direction::EAST) entryDirection = Direction::NORTH;
    for (int i = 0; i < 3; ++i)
    {
        const wstring alongKey = L"BMBranchAlong" + std::to_wstring(i);
        const wstring sideKey = L"BMBranchSide" + std::to_wstring(i);
        branchAlong[i] = tag->contains(alongKey) ? tag->getInt(alongKey) : -1;
        branchSide[i] = tag->contains(sideKey) ? tag->getInt(sideKey) : -1;
    }
}

bool BetterMineshaftPiece::addComponent(list<StructurePiece*>* pieces, Kind kind, int genDepth, int theme,
                                        int footX, int footY, int footZ, int direction,
                                        int width, int height, int depth, Random* random)
{
    if (pieces == nullptr || random == nullptr || pieces->size() >= MAX_BETTER_MINESHAFT_PIECES)
        return false;

    BoundingBox* candidate = BoundingBox::orientBox(footX, footY, footZ, 0, 0, 0,
                                                      width, height, depth, direction);
    if (candidate == nullptr || candidate->y0 < 2 || candidate->y1 >= Level::maxBuildHeight - 1
        || overlapsExistingPiece(pieces, candidate))
    {
        delete candidate;
        return false;
    }

    BetterMineshaftPiece* piece = new BetterMineshaftPiece(kind, genDepth, theme,
                                                            candidate, 0, 0, footY, direction);
    pieces->push_back(piece);
    piece->addChildren(nullptr, pieces, random);
    return true;
}

void BetterMineshaftPiece::addMainTunnel(list<StructurePiece*>* pieces, Random* random)
{
    if (pieces == nullptr || random == nullptr || kind != KIND_ENTRY)
        return;

    const int direction = entryDirection;
    int footX = centerX - 4;
    int footZ = centerZ - 4;
    if (direction == Direction::SOUTH) footZ = centerZ + 4;
    else if (direction == Direction::WEST) { footX = centerX - 4; footZ = centerZ - 4; }
    else if (direction == Direction::EAST) { footX = centerX + 4; footZ = centerZ - 4; }

    addComponent(pieces, KIND_BIG_TUNNEL, 1, theme, footX, roomY, footZ,
                 direction, BIG_WIDTH, BIG_HEIGHT, BIG_DEPTH, random);
}

bool BetterMineshaftPiece::addSideBranch(list<StructurePiece*>* pieces, Random* random,
                                          int along, bool positiveSide)
{
    if (pieces == nullptr || random == nullptr || kind != KIND_BIG_TUNNEL)
        return false;

    const int dir = orientation;
    const int sideDirection = directionForPerpendicular(dir, positiveSide);
    const int width = (random->nextInt(4) == 0) ? 9 : SMALL_WIDTH;
    const int widthOffset = (width - 1) / 2;
    int footX = 0;
    int footZ = 0;
    if (dir == Direction::NORTH)
    {
        footX = positiveSide ? boundingBox->x1 + 1 : boundingBox->x0 - 1;
        footZ = boundingBox->z1 - along - widthOffset;
    }
    else if (dir == Direction::SOUTH)
    {
        footX = positiveSide ? boundingBox->x1 + 1 : boundingBox->x0 - 1;
        footZ = boundingBox->z0 + along - widthOffset;
    }
    else if (dir == Direction::WEST)
    {
        const int worldX = boundingBox->x1 - along;
        footX = worldX - widthOffset;
        footZ = positiveSide ? boundingBox->z1 + 1 : boundingBox->z0 - 1;
    }
    else
    {
        const int worldX = boundingBox->x0 + along;
        footX = worldX - widthOffset;
        footZ = positiveSide ? boundingBox->z1 + 1 : boundingBox->z0 - 1;
    }

    const int height = (width == 9) ? 6 : SMALL_HEIGHT;
    const int depth = (width == 9) ? 9 : SMALL_DEPTH;
    const Kind nextKind = (width == 9) ? KIND_SIDE_ROOM : KIND_SMALL_TUNNEL;
    const bool added = addComponent(pieces, nextKind, 2, theme, footX, boundingBox->y0, footZ,
                                    sideDirection, width, height, depth, random);
    if (added)
    {
        for (int i = 0; i < 3; ++i)
        {
            if (branchAlong[i] < 0)
            {
                branchAlong[i] = along;
                branchSide[i] = positiveSide ? 1 : 0;
                break;
            }
        }
    }
    return added;
}

void BetterMineshaftPiece::addChildren(StructurePiece* startPiece, list<StructurePiece*>* pieces, Random* random)
{
    if (pieces == nullptr || random == nullptr || pieces->size() >= MAX_BETTER_MINESHAFT_PIECES)
        return;

    if (kind == KIND_ENTRY)
    {
        addMainTunnel(pieces, random);
        return;
    }

    if (kind == KIND_BIG_TUNNEL)
    {
        const int dir = orientation;
        if (genDepth < 3 && random->nextInt(100) >= 10)
        {
            int x = boundingBox->x0;
            int z = boundingBox->z0;
            if (dir == Direction::NORTH) z = boundingBox->z0 - 1;
            else if (dir == Direction::SOUTH) z = boundingBox->z1 + 1;
            else if (dir == Direction::WEST) x = boundingBox->x0 - 1;
            else x = boundingBox->x1 + 1;

            int fx = x;
            int fz = z;
            if (dir == Direction::WEST || dir == Direction::EAST) fz = boundingBox->z0;
            addComponent(pieces, KIND_BIG_TUNNEL, genDepth + 1, theme, fx, boundingBox->y0, fz,
                         dir, BIG_WIDTH, BIG_HEIGHT, BIG_DEPTH, random);
        }

        if (pieces->size() < MAX_BETTER_MINESHAFT_PIECES)
        {
            addSideBranch(pieces, random, 5 + random->nextInt(2), false);
            if (random->nextInt(100) < 68)
                addSideBranch(pieces, random, 13 + random->nextInt(3), true);
            if (genDepth == 1 && random->nextInt(100) < 32)
                addSideBranch(pieces, random, 19, false);
        }
        return;
    }

    if (kind == KIND_SMALL_TUNNEL || kind == KIND_STAIRS)
    {
        const int branchBaseY = boundingBox->y0 + (kind == KIND_STAIRS ? 1 : 0);
        const int continuationY = boundingBox->y0 + (kind == KIND_STAIRS ? 2 : 0);
        if (genDepth >= 9)
        {
            const Kind endKind = (random->nextInt(100) < 2) ? KIND_ZOMBIE_ROOM : KIND_ORE_DEPOSIT;
            int roomFootX = boundingBox->x0;
            int roomFootZ = boundingBox->z0;
            if (orientation == Direction::NORTH)
            {
                roomFootX = (boundingBox->x0 + boundingBox->x1) / 2 - 3;
                roomFootZ = boundingBox->z0 - 1;
            }
            else if (orientation == Direction::SOUTH)
            {
                roomFootX = (boundingBox->x0 + boundingBox->x1) / 2 - 3;
                roomFootZ = boundingBox->z1 + 1;
            }
            else if (orientation == Direction::WEST)
            {
                roomFootX = boundingBox->x0 - 1;
                roomFootZ = (boundingBox->z0 + boundingBox->z1) / 2 - 3;
            }
            else
            {
                roomFootX = boundingBox->x1 + 1;
                roomFootZ = (boundingBox->z0 + boundingBox->z1) / 2 - 3;
            }
            addComponent(pieces, endKind, genDepth + 1, theme, roomFootX, continuationY,
                         roomFootZ, orientation, 7, 5, 7, random);
            return;
        }

        const int roll = random->nextInt(100);
        if (roll >= 90 && genDepth > 2)
        {
            addComponent(pieces, KIND_CROSSING, genDepth + 1, theme,
                         orientation == Direction::NORTH || orientation == Direction::SOUTH ? boundingBox->x0 - 2 :
                         orientation == Direction::WEST ? boundingBox->x0 - 1 : boundingBox->x1 + 1,
                         boundingBox->y0, orientation == Direction::NORTH ? boundingBox->z0 - 1 :
                         orientation == Direction::SOUTH ? boundingBox->z1 + 1 : boundingBox->z0 - 2,
                         orientation, 9, 7, 9, random);
        }
        else if (roll >= 80)
        {
            int fx = boundingBox->x0;
            int fz = boundingBox->z0;
            if (orientation == Direction::NORTH) fz = boundingBox->z0 - 1;
            else if (orientation == Direction::SOUTH) fz = boundingBox->z1 + 1;
            else if (orientation == Direction::WEST) fx = boundingBox->x0 - 1;
            else fx = boundingBox->x1 + 1;
            addComponent(pieces, KIND_STAIRS, genDepth + 1, theme, fx, continuationY, fz,
                         orientation, SMALL_WIDTH, 8, SMALL_DEPTH, random);
        }
        else
        {
            int fx = boundingBox->x0;
            int fz = boundingBox->z0;
            if (orientation == Direction::NORTH) fz = boundingBox->z0 - 1;
            else if (orientation == Direction::SOUTH) fz = boundingBox->z1 + 1;
            else if (orientation == Direction::WEST) fx = boundingBox->x0 - 1;
            else fx = boundingBox->x1 + 1;
            addComponent(pieces, KIND_SMALL_TUNNEL, genDepth + 1, theme, fx, continuationY, fz,
                         orientation, SMALL_WIDTH, SMALL_HEIGHT, SMALL_DEPTH, random);
        }

        // Occasional side room branching. The branch is offset far enough from
        // the entrance that it does not cut through the previous component.
        if (genDepth >= 3 && random->nextInt(100) < 18 && pieces->size() < MAX_BETTER_MINESHAFT_PIECES)
        {
            const int sideDir = directionForPerpendicular(orientation, random->nextBoolean());
            int fx = 0, fz = 0;
            if (orientation == Direction::NORTH || orientation == Direction::SOUTH)
            {
                const int sideX = random->nextBoolean() ? boundingBox->x1 + 1 : boundingBox->x0 - 1;
                const int centerZ = (boundingBox->z0 + boundingBox->z1) / 2;
                fx = sideX;
                fz = centerZ - 4;
            }
            else
            {
                const int sideZ = random->nextBoolean() ? boundingBox->z1 + 1 : boundingBox->z0 - 1;
                const int centerX = (boundingBox->x0 + boundingBox->x1) / 2;
                fx = centerX - 4;
                fz = sideZ;
            }
            if (addComponent(pieces, KIND_SIDE_ROOM, genDepth + 1, theme, fx, branchBaseY,
                             fz, sideDir, 9, 6, 9, random))
            {
                branchAlong[0] = 4;
                branchSide[0] = sideDir == directionForPerpendicular(orientation, true) ? 1 : 0;
            }
        }
        return;
    }

    if (kind == KIND_CROSSING)
    {
        // A crossing is a hub: continue forward and add two perpendicular
        // branches. The 5-wide continuation stays centered in the 9-wide hub.
        const int dir = orientation;
        int fx = boundingBox->x0 + 2;
        int fz = boundingBox->z0 + 2;
        if (dir == Direction::NORTH) fz = boundingBox->z0 - 1;
        else if (dir == Direction::SOUTH) fz = boundingBox->z1 + 1;
        else if (dir == Direction::WEST) fx = boundingBox->x0 - 1;
        else fx = boundingBox->x1 + 1;
        addComponent(pieces, KIND_SMALL_TUNNEL, genDepth + 1, theme, fx, boundingBox->y0,
                     fz, dir, SMALL_WIDTH, SMALL_HEIGHT, SMALL_DEPTH, random);

        const int side1 = directionForPerpendicular(dir, false);
        const int side2 = directionForPerpendicular(dir, true);
        if (dir == Direction::NORTH || dir == Direction::SOUTH)
        {
            const int midZ = (boundingBox->z0 + boundingBox->z1) / 2;
            addComponent(pieces, KIND_SMALL_TUNNEL, genDepth + 1, theme, boundingBox->x0 - 1,
                         boundingBox->y0, midZ - 2, side1, SMALL_WIDTH, SMALL_HEIGHT, SMALL_DEPTH, random);
            addComponent(pieces, KIND_SMALL_TUNNEL, genDepth + 1, theme, boundingBox->x1 + 1,
                         boundingBox->y0, midZ - 2, side2, SMALL_WIDTH, SMALL_HEIGHT, SMALL_DEPTH, random);
        }
        else
        {
            const int midX = (boundingBox->x0 + boundingBox->x1) / 2;
            addComponent(pieces, KIND_SMALL_TUNNEL, genDepth + 1, theme, midX - 2,
                         boundingBox->y0, boundingBox->z0 - 1, side1, SMALL_WIDTH, SMALL_HEIGHT, SMALL_DEPTH, random);
            addComponent(pieces, KIND_SMALL_TUNNEL, genDepth + 1, theme, midX - 2,
                         boundingBox->y0, boundingBox->z1 + 1, side2, SMALL_WIDTH, SMALL_HEIGHT, SMALL_DEPTH, random);
        }
    }
}

void BetterMineshaftPiece::buildEntry(Level* level, Random* random, BoundingBox* chunkBB)
{
    if (!chunkBB->isInside(centerX, roomY, centerZ))
        return;

    const MineshaftPalette p = getPalette(theme);
    const int floorY = clampY(roomY);

    // Main 9x9 underground hub.
    for (int x = centerX - 4; x <= centerX + 4; ++x)
    {
        for (int z = centerZ - 4; z <= centerZ + 4; ++z)
        {
            placeAt(this, level, chunkBB, p.floorBlock, p.floorData, x, floorY, z);
            for (int y = floorY + 1; y <= floorY + 5; ++y)
            {
                const bool edge = x == centerX - 4 || x == centerX + 4 || z == centerZ - 4 || z == centerZ + 4;
                if (edge)
                    placeAt(this, level, chunkBB, p.mainBlock, p.mainData, x, y, z);
                else
                    placeAt(this, level, chunkBB, Tile::air_Id, 0, x, y, z);
            }
            placeAt(this, level, chunkBB, p.mainBlock, p.mainData, x, floorY + 6, z);
        }
    }

    // Open the entrance into the main trunk tunnel.
    const int dir = entryDirection;
    if (dir == Direction::NORTH || dir == Direction::SOUTH)
    {
        const int wallZ = dir == Direction::NORTH ? centerZ - 4 : centerZ + 4;
        for (int x = centerX - 4; x <= centerX + 4; ++x)
            for (int y = floorY + 1; y <= floorY + 5; ++y)
                placeAt(this, level, chunkBB, Tile::air_Id, 0, x, y, wallZ);
    }
    else
    {
        const int wallX = dir == Direction::WEST ? centerX - 4 : centerX + 4;
        for (int z = centerZ - 4; z <= centerZ + 4; ++z)
            for (int y = floorY + 1; y <= floorY + 5; ++y)
                placeAt(this, level, chunkBB, Tile::air_Id, 0, wallX, y, z);
    }

    // Surface access shaft. Ocean starts are kept underground rather than
    // carving a shaft through open water.
    int surfaceY = level->getHeightmap(centerX, centerZ);
    if (surfaceY > level->getSeaLevel() && surfaceY < Level::maxBuildHeight - 5
        && !level->getMaterial(centerX, surfaceY - 1, centerZ)->isLiquid())
    {
        const int shaftStart = floorY + 5;
        for (int y = shaftStart; y <= surfaceY + 1; ++y)
        {
            for (int dx = -2; dx <= 2; ++dx)
            {
                for (int dz = -2; dz <= 2; ++dz)
                {
                    const bool edge = abs(dx) == 2 || abs(dz) == 2;
                    placeAt(this, level, chunkBB, edge ? p.mainBlock : Tile::air_Id,
                            edge ? p.mainData : 0, centerX + dx, y, centerZ + dz);
                }
            }
            // Ladder down one wall of the shaft.
            placeAt(this, level, chunkBB, Tile::ladder_Id, 2, centerX, y, centerZ + 1);
        }
        for (int x = centerX - 3; x <= centerX + 3; ++x)
        {
            placeAt(this, level, chunkBB, p.supportBlock, p.supportData, x, surfaceY + 1, centerZ - 3);
            placeAt(this, level, chunkBB, p.supportBlock, p.supportData, x, surfaceY + 1, centerZ + 3);
        }
        for (int z = centerZ - 3; z <= centerZ + 3; ++z)
        {
            placeAt(this, level, chunkBB, p.supportBlock, p.supportData, centerX - 3, surfaceY + 1, z);
            placeAt(this, level, chunkBB, p.supportBlock, p.supportData, centerX + 3, surfaceY + 1, z);
        }
        placeAt(this, level, chunkBB, Tile::torch_Id, 5, centerX + 1, surfaceY + 1, centerZ + 1);
    }

    // A few supplies and supports make the hub read as a real mineshaft room.
    for (int x = centerX - 3; x <= centerX + 3; x += 6)
    {
        for (int z = centerZ - 3; z <= centerZ + 3; z += 6)
        {
            placeAt(this, level, chunkBB, p.supportBlock, p.supportData, x, floorY + 1, z);
            placeAt(this, level, chunkBB, p.supportBlock, p.supportData, x, floorY + 5, z);
        }
    }
}

void BetterMineshaftPiece::buildTunnel(Level* level, Random* random, BoundingBox* chunkBB, bool large, bool stairs)
{
    const MineshaftPalette p = getPalette(theme);
    const int width = large ? BIG_WIDTH : SMALL_WIDTH;
    const int height = stairs ? 6 : (large ? BIG_HEIGHT : SMALL_HEIGHT);
    const int depth = large ? BIG_DEPTH : SMALL_DEPTH;
    Random decorRandom(stableSeed(boundingBox, kind, theme));

    for (int z = 0; z < depth; ++z)
    {
        const int floorOffset = stairs ? (z / 3) : 0;
        for (int x = 0; x < width; ++x)
        {
            placeAt(this, level, chunkBB, p.floorBlock, p.floorData, x, floorOffset, z);
            for (int y = floorOffset + 1; y < height - 1 + floorOffset; ++y)
            {
                if (x == 0 || x == width - 1)
                    placeAt(this, level, chunkBB, p.mainBlock, p.mainData, x, y, z);
                else
                    placeAt(this, level, chunkBB, Tile::air_Id, 0, x, y, z);
            }
            placeAt(this, level, chunkBB, p.mainBlock, p.mainData, x, height - 1 + floorOffset, z);
        }

        // Periodic timber/stone supports, matching the broad beam-and-post
        // rhythm used by the mod's large shafts and small branches.
        const int supportSpacing = large ? 6 : 4;
        if (z % supportSpacing == (large ? 2 : 1))
        {
            for (int y = floorOffset + 1; y < height - 1 + floorOffset; ++y)
            {
                placeAt(this, level, chunkBB, p.supportBlock, p.supportData, 1, y, z);
                placeAt(this, level, chunkBB, p.supportBlock, p.supportData, width - 2, y, z);
            }
            for (int x = 1; x <= width - 2; ++x)
                placeAt(this, level, chunkBB, p.mainBlock, p.mainData, x, height - 2 + floorOffset, z);

            if (decorRandom.nextInt(3) == 0)
                placeAt(this, level, chunkBB, Tile::torch_Id, 5, large ? 2 : 1, floorOffset + 1, z);
        }

        // Branch openings are persisted on the parent piece so they remain
        // identical when different chunks of this tunnel are generated.
        for (int branch = 0; branch < 3; ++branch)
        {
            if (branchAlong[branch] < 0 || z < branchAlong[branch] - 2 || z > branchAlong[branch] + 2)
                continue;
            const int sideX = branchSide[branch] == 1 ? width - 1 : 0;
            for (int openingY = floorOffset + 1; openingY <= floorOffset + (large ? 5 : 3); ++openingY)
                placeAt(this, level, chunkBB, Tile::air_Id, 0, sideX, openingY, z);
        }

        // Legacy rails retain direction metadata rather than modern block states.
        if (!stairs && z > 0 && z < depth - 1)
        {
            // This fork does not rotate tile metadata in placeBlock, so align
            // the straight rail with the piece orientation explicitly.
            placeAt(this, level, chunkBB, Tile::rail_Id, railDataForOrientation(orientation),
                    width / 2, floorOffset + 1, z);
        }

        if (p.vineChance > 0 && decorRandom.nextInt(100) < p.vineChance)
        {
            const int side = decorRandom.nextBoolean() ? 1 : width - 2;
            placeAt(this, level, chunkBB, Tile::vine_Id, 1, side, height - 2 + floorOffset, z);
        }
        if (decorRandom.nextInt(100) < 12)
            placeAt(this, level, chunkBB, Tile::web_Id, 0, width / 2, height - 2 + floorOffset, z);
    }
}

void BetterMineshaftPiece::buildCrossing(Level* level, Random* random, BoundingBox* chunkBB)
{
    const MineshaftPalette p = getPalette(theme);
    Random decorRandom(stableSeed(boundingBox, kind, theme));

    // The crossing is a true 9x7x9 junction, not an extended tunnel.
    // Keep a solid floor/roof and carve four centered 5-wide approaches.
    for (int y = 0; y <= 6; ++y)
    {
        for (int x = 0; x <= 8; ++x)
        {
            for (int z = 0; z <= 8; ++z)
            {
                const bool edge = x == 0 || x == 8 || z == 0 || z == 8;
                if (y == 0)
                {
                    placeAt(this, level, chunkBB, p.floorBlock, p.floorData, x, y, z);
                }
                else if (y == 6)
                {
                    placeAt(this, level, chunkBB, p.mainBlock, p.mainData, x, y, z);
                }
                else if (edge)
                {
                    const bool doorway = y <= 4 &&
                        (((x == 0 || x == 8) && z >= 2 && z <= 6) ||
                         ((z == 0 || z == 8) && x >= 2 && x <= 6));
                    placeAt(this, level, chunkBB, doorway ? Tile::air_Id : p.mainBlock,
                            doorway ? 0 : p.mainData, x, y, z);
                }
                else
                {
                    placeAt(this, level, chunkBB, Tile::air_Id, 0, x, y, z);
                }
            }
        }
    }

    // Four supports and a centered rail run make the junction read clearly.
    for (int corner = 0; corner < 2; ++corner)
        for (int side = 0; side < 2; ++side)
        {
            const int x = corner == 0 ? 1 : 7;
            const int z = side == 0 ? 1 : 7;
            placeAt(this, level, chunkBB, p.supportBlock, p.supportData, x, 1, z);
            placeAt(this, level, chunkBB, p.supportBlock, p.supportData, x, 5, z);
        }
    for (int z = 1; z <= 7; ++z)
        placeAt(this, level, chunkBB, Tile::rail_Id, railDataForOrientation(orientation), 4, 1, z);
    if (decorRandom.nextBoolean())
        placeAt(this, level, chunkBB, Tile::torch_Id, 5, 1, 4, 4);
}

void BetterMineshaftPiece::buildRoom(Level* level, Random* random, BoundingBox* chunkBB,
                                     bool oreRoom, bool zombieRoom)
{
    const MineshaftPalette p = getPalette(theme);
    const int width = zombieRoom ? 7 : (oreRoom ? 7 : 9);
    const int height = zombieRoom ? 5 : 6;
    const int depth = zombieRoom ? 7 : (oreRoom ? 7 : 9);
    Random decorRandom(stableSeed(boundingBox, kind, theme));

    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            for (int z = 0; z < depth; ++z)
            {
                const bool floor = y == 0;
                const bool roof = y == height - 1;
                const bool wall = x == 0 || x == width - 1 || z == 0 || z == depth - 1;
                if (floor)
                    placeAt(this, level, chunkBB, oreRoom ? Tile::stone_Id : p.floorBlock,
                            oreRoom ? 0 : p.floorData, x, y, z);
                else if (roof || wall)
                    placeAt(this, level, chunkBB, oreRoom || zombieRoom ? Tile::stonebrick_Id : p.mainBlock,
                            oreRoom || zombieRoom ? 0 : p.mainData, x, y, z);
                else
                    placeAt(this, level, chunkBB, Tile::air_Id, 0, x, y, z);
            }
        }
    }

    // A three-block-wide portal keeps side branches open into the room
    // instead of leaving most of the parent tunnel facing a solid wall.
    for (int y = 1; y < 3; ++y)
        for (int x = width / 2 - 1; x <= width / 2 + 1; ++x)
            placeAt(this, level, chunkBB, Tile::air_Id, 0, x, y, 0);

    if (oreRoom)
    {
        const int ores[] = { Tile::coal_ore_Id, Tile::iron_ore_Id, Tile::gold_ore_Id,
                             Tile::redstone_ore_Id, Tile::lapis_ore_Id, Tile::diamond_ore_Id };
        for (int i = 0; i < 18; ++i)
        {
            const int x = decorRandom.nextBoolean() ? 0 : width - 1;
            const int y = 1 + decorRandom.nextInt(height - 2);
            const int z = 1 + decorRandom.nextInt(depth - 2);
            const int ore = ores[decorRandom.nextInt(6)];
            placeAt(this, level, chunkBB, ore, 0, x, y, z);
        }
        if (random != nullptr && MineShaftPieces::getSmallTreasureItems().data != nullptr)
            createChest(level, chunkBB, random, width - 2, 1, depth - 2,
                        MineShaftPieces::getSmallTreasureItems(), 3);
    }
    else if (zombieRoom)
    {
        // Legacy spawner + tile-entity support preserves the special infected
        // worker-room encounter from the modern structure.
        placeAt(this, level, chunkBB, Tile::iron_bars_Id, 0, width - 1, 2, 2);
        placeAt(this, level, chunkBB, Tile::mob_spawner_Id, 0, width / 2, 1, depth / 2);
        const int wx = getWorldX(width / 2, depth / 2);
        const int wy = getWorldY(1);
        const int wz = getWorldZ(width / 2, depth / 2);
        if (chunkBB->isInside(wx, wy, wz))
        {
            shared_ptr<MobSpawnerTileEntity> spawner = dynamic_pointer_cast<MobSpawnerTileEntity>(level->getTileEntity(wx, wy, wz));
            if (spawner != nullptr)
                spawner->getSpawner()->setEntityId(L"ZombieVillager");
        }
        if (random != nullptr && MineShaftPieces::getSmallTreasureItems().data != nullptr)
            createChest(level, chunkBB, random, 1, 1, 1, MineShaftPieces::getSmallTreasureItems(), 2);
        for (int i = 0; i < 10; ++i)
        {
            const int x = 1 + decorRandom.nextInt(width - 2);
            const int z = 1 + decorRandom.nextInt(depth - 2);
            placeAt(this, level, chunkBB, Tile::web_Id, 0, x, 3, z);
        }
        placeAt(this, level, chunkBB, Tile::crafting_table_Id, 0, 2, 1, depth - 2);
        placeAt(this, level, chunkBB, Tile::furnace_Id, 0, width - 2, 1, depth - 2);
    }
    else
    {
        if (random != nullptr && MineShaftPieces::getSmallTreasureItems().data != nullptr)
            createChest(level, chunkBB, random, width - 2, 1, depth - 2,
                        MineShaftPieces::getSmallTreasureItems(), 2);
        placeAt(this, level, chunkBB, p.accentBlock, 0, 1, 1, depth - 2);
    }
}

bool BetterMineshaftPiece::postProcess(Level* level, Random* random, BoundingBox* chunkBB)
{
    if (level == nullptr || chunkBB == nullptr || boundingBox == nullptr)
        return false;

    switch (kind)
    {
    case KIND_ENTRY:
        buildEntry(level, random, chunkBB);
        break;
    case KIND_BIG_TUNNEL:
        buildTunnel(level, random, chunkBB, true, false);
        break;
    case KIND_SMALL_TUNNEL:
        buildTunnel(level, random, chunkBB, false, false);
        break;
    case KIND_STAIRS:
        buildTunnel(level, random, chunkBB, false, true);
        break;
    case KIND_CROSSING:
        buildCrossing(level, random, chunkBB);
        break;
    case KIND_SIDE_ROOM:
        buildRoom(level, random, chunkBB, false, false);
        break;
    case KIND_ORE_DEPOSIT:
        buildRoom(level, random, chunkBB, true, false);
        break;
    case KIND_ZOMBIE_ROOM:
        buildRoom(level, random, chunkBB, false, true);
        break;
    default:
        return false;
    }
    return true;
}
