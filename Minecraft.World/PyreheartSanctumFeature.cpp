#include "stdafx.h"
#include "PyreheartSanctumFeature.h"
#include "ChunkPos.h"
#include "BoundingBox.h"
#include "Direction.h"
#include "net.minecraft.world.level.h"
#include "net.minecraft.world.level.tile.h"
#include "net.minecraft.world.level.tile.entity.h"
#include "net.minecraft.world.item.h"
#include "MobSpawnerTileEntity.h"
#include "ChestTileEntity.h"
#include "ItemInstance.h"

PyreheartSanctumFeature::PyreheartSanctumFeature() : StructureFeature(), isSpotSelected(false), sanctumChunk(nullptr) {}
PyreheartSanctumFeature::~PyreheartSanctumFeature() { delete sanctumChunk; }
wstring PyreheartSanctumFeature::getFeatureName() { return L"PyreheartSanctum"; }

bool PyreheartSanctumFeature::isFeatureChunk(int x, int z, bool bIsSuperflat)
{
    if (!isSpotSelected)
    {
        random->setSeed(level->getSeed() ^ 0x48454C4C46495245LL);
        // Keep the 35x35 structure inside even the smallest Legacy Nether border.
        // The existing fortress uses the positive quadrant, so reserve the opposite quadrant.
        sanctumChunk = new ChunkPos(-6 + random->nextInt(3), -6 + random->nextInt(3));
        isSpotSelected = true;
    }
    return sanctumChunk != nullptr && x == sanctumChunk->x && z == sanctumChunk->z;
}

StructureStart *PyreheartSanctumFeature::createStructureStart(int x, int z)
{
    return new SanctumStart(level, random, x, z);
}
PyreheartSanctumFeature::SanctumStart::SanctumStart() : StructureStart() {}
PyreheartSanctumFeature::SanctumStart::SanctumStart(Level *level, Random *random, int chunkX, int chunkZ) : StructureStart(chunkX, chunkZ)
{
    pieces.push_back(new SanctumPiece(chunkX, chunkZ));
    calculateBoundingBox();
}
PyreheartSanctumFeature::SanctumPiece::SanctumPiece() : StructurePiece(0) {}
PyreheartSanctumFeature::SanctumPiece::SanctumPiece(int chunkX, int chunkZ) : StructurePiece(0)
{
    int centerX = (chunkX << 4) + 8, centerZ = (chunkZ << 4) + 8;
    boundingBox = new BoundingBox(centerX - 17, 53, centerZ - 17, centerX + 17, 70, centerZ + 17);
    orientation = Direction::UNDEFINED;
}

bool PyreheartSanctumFeature::SanctumPiece::postProcess(Level *level, Random *random, BoundingBox *chunkBB)
{
    if (level == nullptr || chunkBB == nullptr) return true;
    int x0 = boundingBox->x0, z0 = boundingBox->z0, cx = x0 + 17, cz = z0 + 17, floorY = 55;
    for (int x = x0; x <= x0 + 34; ++x)
        for (int z = z0; z <= z0 + 34; ++z)
        {
            for (int y = floorY + 1; y <= 69; ++y) placeBlock(level, 0, 0, x, y, z, chunkBB);
            int dx = x - cx, dz = z - cz;
            bool ring = abs(dx) == 17 || abs(dz) == 17;
            int floor = Tile::blackstone_block_Id;
            if (ring) floor = Tile::crimson_nether_bricks_Id;
            else if ((x + z) % 11 == 0) floor = Tile::magma_block_Id;
            else if ((x * 3 + z) % 7 == 0) floor = Tile::warped_nether_bricks_Id;
            else if ((x + 2 * z) % 5 == 0) floor = Tile::cracked_crimson_nether_bricks_Id;
            placeBlock(level, floor, 0, x, floorY, z, chunkBB);
            if (ring)
            {
                bool pier = ((abs(dx) == 17) && dz % 4 == 0) || ((abs(dz) == 17) && dx % 4 == 0);
                for (int y = floorY + 1; y <= floorY + (pier ? 10 : 6); ++y)
                    placeBlock(level, pier ? Tile::blackstone_block_Id : Tile::crimson_nether_bricks_Id, 0, x, y, z, chunkBB);
                placeBlock(level, Tile::chiseled_crimson_nether_bricks_Id, 0, x, floorY + 7, z, chunkBB);
            }
        }
    // The inner 23x23 square is edged with warped Nether brick detailing.
    for (int x = cx - 11; x <= cx + 11; ++x)
        for (int z = cz - 11; z <= cz + 11; ++z)
            if (abs(x - cx) == 11 || abs(z - cz) == 11)
                placeBlock(level, Tile::chiseled_warped_nether_bricks_Id, 0, x, floorY + 1, z, chunkBB);
    // Four hidden side chambers sit in the corners of the Sanctum's outer ring.
    // Each room is 7x7, has a three-block-wide, two-block-high inward doorway
    // sealed by six cracked bricks, a Nether guardian spawner, and a chest
    // containing exactly one Cinder Sigil. The rooms fit inside the original
    // 35x35 footprint and do not overlap the cardinal pillars or the south
    // entrance corridor.
    auto buildSigilRoom = [&](int roomX, int roomZ, bool roomIsWest, const wstring &guardian, int chestX, int chestZ)
    {
        for (int dx = -3; dx <= 3; ++dx)
            for (int dz = -3; dz <= 3; ++dz)
            {
                int wx = roomX + dx, wz = roomZ + dz;
                bool boundary = abs(dx) == 3 || abs(dz) == 3;
                bool doorway = roomIsWest ? (dx == 3 && abs(dz) <= 1) : (dx == -3 && abs(dz) <= 1);

                placeBlock(level, Tile::blackstone_block_Id, 0, wx, floorY + 5, wz, chunkBB);
                for (int wy = floorY + 1; wy <= floorY + 4; ++wy)
                {
                    // The doorway is open only where the seal goes (floorY+1..2);
                    // above the seal it is walled with crimson brick so nothing
                    // can slip out over the top.
                    if (boundary && (!doorway || wy > floorY + 2))
                        placeBlock(level, Tile::crimson_nether_bricks_Id, 0, wx, wy, wz, chunkBB);
                    else
                        placeBlock(level, 0, 0, wx, wy, wz, chunkBB);
                }
            }

        // A six-block cracked-brick seal (3 wide x 2 high) fills the whole
        // doorway. Players can mine through it to discover the guardian chamber.
        const int doorX = roomX + (roomIsWest ? 3 : -3);
        for (int dz = -1; dz <= 1; ++dz)
        {
            placeBlock(level, Tile::cracked_warped_nether_bricks_Id, 0, doorX, floorY + 1, roomZ + dz, chunkBB);
            placeBlock(level, Tile::cracked_warped_nether_bricks_Id, 0, doorX, floorY + 2, roomZ + dz, chunkBB);
        }

        const int spawnerY = floorY + 1;
        if (chunkBB->isInside(roomX, spawnerY, roomZ))
        {
            level->setTileAndData(roomX, spawnerY, roomZ, Tile::mob_spawner_Id, 0, Tile::UPDATE_CLIENTS);
            shared_ptr<MobSpawnerTileEntity> spawner = dynamic_pointer_cast<MobSpawnerTileEntity>(level->getTileEntity(roomX, spawnerY, roomZ));
            if (spawner != nullptr) spawner->setEntityId(guardian);
        }
        if (chunkBB->isInside(chestX, spawnerY, chestZ))
        {
            level->setTileAndData(chestX, spawnerY, chestZ, Tile::chest_Id, 0, Tile::UPDATE_CLIENTS);
            shared_ptr<ChestTileEntity> chest = dynamic_pointer_cast<ChestTileEntity>(level->getTileEntity(chestX, spawnerY, chestZ));
            if (chest != nullptr)
                chest->setItem(0, std::make_shared<ItemInstance>(Item::cinder_sigil, 1));
        }
    };
    buildSigilRoom(cx - 14, cz - 14, true,  L"Blaze",     cx - 14, cz - 12); // northwest
    buildSigilRoom(cx + 14, cz - 14, false, L"PigZombie", cx + 14, cz - 16); // northeast
    buildSigilRoom(cx - 14, cz + 14, true,  L"LavaSlime", cx - 14, cz + 16); // southwest
    buildSigilRoom(cx + 14, cz + 14, false, L"Skeleton",  cx + 14, cz + 12); // southeast

    // Four cardinal pillars: red core + iron chain + Soul Lantern. The core is the sigil/anchor.
    const int px[4] = {cx, cx, cx - 11, cx + 11};
    const int pz[4] = {cz - 11, cz + 11, cz, cz};
    for (int i = 0; i < 4; ++i)
    {
        for (int y = floorY + 1; y <= floorY + 8; ++y)
        {
            int block = y % 3 == 0 ? Tile::warped_nether_bricks_Id : Tile::crimson_nether_bricks_Id;
            placeBlock(level, block, 0, px[i], y, pz[i], chunkBB);
            placeBlock(level, Tile::blackstone_block_Id, 0, px[i] + 1, y, pz[i], chunkBB);
            placeBlock(level, Tile::blackstone_block_Id, 0, px[i] - 1, y, pz[i], chunkBB);
            placeBlock(level, Tile::blackstone_block_Id, 0, px[i], y, pz[i] + 1, chunkBB);
            placeBlock(level, Tile::blackstone_block_Id, 0, px[i], y, pz[i] - 1, chunkBB);
        }
        placeBlock(level, Tile::hellfire_anchor_Id, 0, px[i], floorY + 9, pz[i], chunkBB);
        // Lantern hangs below the chain; the cap block gives the chain support.
        placeBlock(level, Tile::soul_lantern_Id, 0, px[i], floorY + 10, pz[i], chunkBB);
        placeBlock(level, Tile::iron_chain_Id, 0, px[i], floorY + 11, pz[i], chunkBB);
        placeBlock(level, Tile::blackstone_block_Id, 0, px[i], floorY + 12, pz[i], chunkBB);
    }
    // Entrance corridor with flanking walls.
    for (int z = cz + 17; z >= cz + 12; --z)
        for (int x = cx - 3; x <= cx + 3; ++x)
        {
            placeBlock(level, Tile::crimson_nether_bricks_Id, 0, x, floorY, z, chunkBB);
            if (x == cx - 3 || x == cx + 3)
                for (int y = floorY + 1; y <= floorY + 5; ++y) placeBlock(level, Tile::blackstone_block_Id, 0, x, y, z, chunkBB);
        }
    // Four Soul Lanterns in the main arena and the central altar plinth.
    for (int sx = -1; sx <= 1; sx += 2)
        for (int sz = -1; sz <= 1; sz += 2)
        {
            int lx = cx + sx * 8, lz = cz + sz * 8;
            placeBlock(level, Tile::soul_lantern_Id, 0, lx, floorY + 2, lz, chunkBB);
            placeBlock(level, Tile::iron_chain_Id, 0, lx, floorY + 3, lz, chunkBB);
            placeBlock(level, Tile::blackstone_block_Id, 0, lx, floorY + 4, lz, chunkBB);
        }
    for (int x = cx - 2; x <= cx + 2; ++x)
        for (int z = cz - 2; z <= cz + 2; ++z) placeBlock(level, Tile::blackstone_block_Id, 0, x, floorY + 1, z, chunkBB);
    placeBlock(level, Tile::pyreheart_altar_Id, 0, cx, floorY + 2, cz, chunkBB);
    placeBlock(level, Tile::chiseled_crimson_nether_bricks_Id, 0, cx - 1, floorY + 1, cz, chunkBB);
    placeBlock(level, Tile::chiseled_crimson_nether_bricks_Id, 0, cx + 1, floorY + 1, cz, chunkBB);
    placeBlock(level, Tile::chiseled_crimson_nether_bricks_Id, 0, cx, floorY + 1, cz - 1, chunkBB);
    placeBlock(level, Tile::chiseled_crimson_nether_bricks_Id, 0, cx, floorY + 1, cz + 1, chunkBB);
    for (int x = cx - 5; x <= cx + 5; ++x)
        for (int z = cz - 5; z <= cz + 5; ++z)
            if (abs(x - cx) == 5 || abs(z - cz) == 5) placeBlock(level, Tile::magma_block_Id, 0, x, floorY + 1, z, chunkBB);
    return true;
}
