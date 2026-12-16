#include "stdafx.h"
#include "net.minecraft.h"
#include "net.minecraft.world.entity.monster.h"
#include "net.minecraft.world.level.biome.h"
#include "net.minecraft.world.level.dimension.h"
#include "net.minecraft.world.level.h"
#include "net.minecraft.world.level.material.h"
#include "net.minecraft.world.level.tile.h"
#include "net.minecraft.world.level.tile.entity.h"
#include "net.minecraft.world.level.levelgen.structure.h"
#include "BedTileEntity.h"
#include "FirecallerHutFeature.h"

vector<Biome *> FirecallerHutFeature::allowedBiomes;

// Distinct from the illager kinds (14357617-19 / 10387401-03) and the outpost, so no grid or draw is shared.
static const int SALT = 14357620;
static const int CHANCE_SALT = 10387404;
static const int LAYOUT_SALT = 10387405;
static const int FOUNDATION_DEPTH = 10;		// as the other illager structures
static const int BED_VARIANT_BROWN = 12;	// BedTileEntity colour order

void FirecallerHutFeature::staticCtor()
{
	// Mesa (legacy badlands) 37, 38, 39, 166 and 167. mesaBryce (165) is deliberately excluded: its spires are the
	// worst terrain for a rigid compound settled at one height.
	allowedBiomes.push_back(Biome::mesa);
	allowedBiomes.push_back(Biome::mesaPlateauF);
	allowedBiomes.push_back(Biome::mesaPlateau);
	allowedBiomes.push_back(Biome::mesaPlateauFM);
	allowedBiomes.push_back(Biome::mesaPlateauM);
}

void FirecallerHutFeature::loadStatic()
{
	StructureFeatureIO::setPieceId(eStructurePiece_FirecallerHutPiece, HutPiece::Create, L"FHP");
}

FirecallerHutFeature::FirecallerHutFeature()
{
	villageFeature = nullptr;
}

wstring FirecallerHutFeature::getFeatureName()
{
	return L"FirecallerHut";	// LargeFeature::FIRECALLER_HUT, for /locate firecaller
}

// One candidate chunk per SPACING x SPACING cell (the scheme temples, outposts and the illager structures use), one in
// ONE_IN of those are used, only where the chunk centre is mesa, and not close to a village. The footprint can still
// spill out of the mesa, as with every centre-sampled structure here.
bool FirecallerHutFeature::isFeatureChunk(int x, int z, bool bIsSuperflat)
{
	int cx = x;
	int cz = z;
	if (cx < 0) cx -= SPACING - 1;
	if (cz < 0) cz -= SPACING - 1;

	int xCenter = cx / SPACING;
	int zCenter = cz / SPACING;
	Random *r = level->getRandomFor(xCenter, zCenter, SALT);
	xCenter *= SPACING;
	zCenter *= SPACING;
	xCenter += r->nextInt(SPACING - MIN_SEPARATION);
	zCenter += r->nextInt(SPACING - MIN_SEPARATION);

	if (x != xCenter || z != zCenter) return false;

	Random *chance = level->getRandomFor(x, z, CHANCE_SALT);
	if (chance->nextInt(ONE_IN) != 0) return false;

	Biome *biome = level->getBiomeSource()->getBiome(x * 16 + 8, z * 16 + 8);
	bool biomeOk = false;
	for (const auto &a : allowedBiomes)
	{
		if (biome == a) { biomeOk = true; break; }
	}
	if (!biomeOk) return false;

	if (villageFeature != nullptr)
	{
		for (int dx = -VILLAGE_CLEARANCE_CHUNKS; dx <= VILLAGE_CLEARANCE_CHUNKS; dx++)
			for (int dz = -VILLAGE_CLEARANCE_CHUNKS; dz <= VILLAGE_CLEARANCE_CHUNKS; dz++)
				if (villageFeature->isVillageChunk(x + dx, z + dz)) return false;
	}
	return true;
}

StructureStart *FirecallerHutFeature::createStructureStart(int x, int z)
{
	// Seed-pure layout: every draw comes from getRandomFor(chunk, LAYOUT_SALT) and is consumed immediately (it
	// reseeds the level's shared random, so the pointer must never be held across another call). Never the feature
	// random -- /locate creates starts without the per-chunk reseed apply() does, so that would cache a different
	// layout -- and never the post-process random, which is session-dependent.
	Random *layout = level->getRandomFor(x, z, LAYOUT_SALT);
	int globalRotation = layout->nextInt(4);
	int features[4];
	for (int socket = 0; socket < 4; socket++) features[socket] = layout->nextInt(5);

	return new HutStart(x, z, globalRotation, features);
}

// ---------------------------------------------------------------------------------------------------------------------------------
// Start
// ---------------------------------------------------------------------------------------------------------------------------------
FirecallerHutFeature::HutStart::HutStart()
{
	// for reflection
}

FirecallerHutFeature::HutStart::HutStart(int chunkX, int chunkZ, int globalRotation, const int *features) : StructureStart(chunkX, chunkZ)
{
	pieces.push_back(new HutPiece(chunkX, chunkZ, globalRotation, features));

	calculateBoundingBox();

	// the piece is lifted onto the terrain when it is generated, so this box must not clip it vertically
	boundingBox->y0 = 0;
	boundingBox->y1 = Level::maxBuildHeight - 1;
}

// ---------------------------------------------------------------------------------------------------------------------------------
// Piece
// ---------------------------------------------------------------------------------------------------------------------------------
FirecallerHutFeature::HutPiece::HutPiece()
{
	valid = false;
	globalRotation = 0;
	originX = originZ = 0;
	assemblyMaxY = 0;
	heightPosition = -1;
	for (int i = 0; i < 5; i++)
		for (int j = 0; j < 5; j++) placements[i][j] = 0;
	// for reflection
}

FirecallerHutFeature::HutPiece::HutPiece(int chunkX, int chunkZ, int globalRotation, const int *features) : StructurePiece(0)
{
	valid = true;
	this->globalRotation = globalRotation & 3;
	heightPosition = -1;

	for (int j = 0; j < 5; j++) placements[0][j] = FIRECALLER_HUT_PLACEMENT[this->globalRotation][j];
	for (int socket = 0; socket < 4; socket++)
		for (int j = 0; j < 5; j++)
			placements[socket + 1][j] = FIRECALLER_FEATURE_PLACEMENT[this->globalRotation][socket][features[socket] % 5][j];

	// the actual union of the drawn pieces (template boxes, not just non-keep cells), centred on the start chunk
	int minX = 0, minY = 0, minZ = 0, maxX = 0, maxY = 0, maxZ = 0;
	for (int i = 0; i < 5; i++)
	{
		const short *meta = FIRECALLER_PIECE_META[placements[i][0]][placements[i][1]];
		int x0 = placements[i][2], y0 = placements[i][3], z0 = placements[i][4];
		int x1 = x0 + meta[2] - 1, y1 = y0 + meta[3] - 1, z1 = z0 + meta[4] - 1;
		if (i == 0 || x0 < minX) minX = x0;
		if (i == 0 || y0 < minY) minY = y0;
		if (i == 0 || z0 < minZ) minZ = z0;
		if (i == 0 || x1 > maxX) maxX = x1;
		if (i == 0 || y1 > maxY) maxY = y1;
		if (i == 0 || z1 > maxZ) maxZ = z1;
	}
	assemblyMaxY = maxY;
	originX = chunkX * 16 + (16 - (maxX - minX + 1)) / 2 - minX;
	originZ = chunkZ * 16 + (16 - (maxZ - minZ + 1)) / 2 - minZ;

	orientation = Direction::UNDEFINED;
	boundingBox = new BoundingBox(originX + minX, 64 + minY, originZ + minZ, originX + maxX, 64 + maxY, originZ + maxZ);
}

void FirecallerHutFeature::HutPiece::addAdditonalSaveData(CompoundTag *tag)
{
	// structures are rebuilt from the world seed rather than saved here
}

void FirecallerHutFeature::HutPiece::readAdditonalSaveData(CompoundTag *tag)
{
}

// A bounded column of red sandstone under a solid ground cell left hanging over a slope, like the other illager
// structures' foundations. Only under solid local y=0 cells: never under water, air or a keep cell.
void FirecallerHutFeature::HutPiece::growFoundation(Level *level, BoundingBox *chunkBB, int wx, int wy, int wz)
{
	for (int depth = 1; depth <= FOUNDATION_DEPTH; depth++)
	{
		int y = wy - depth;
		if (y <= 1) break;
		if (!chunkBB->isInside(wx, y, wz)) break;

		int below = level->getTile(wx, y, wz);
		if (below != 0)
		{
			Tile *t = Tile::tiles[below];
			if (t == nullptr) break;
			if (!t->material->isLiquid() && !t->material->isReplaceable()) break;
		}
		placeBlock(level, Tile::red_sandstone_Id, 0, wx, y, wz, chunkBB);
	}
}

// The one inhabitant, spawned only in the chunk that holds its spot, and never despawning (the house pattern; the
// enumerated entity is PersistenceRequired too). The baked marker is the derived entity position one block above
// the standing surface, so it is lowered by one here, on the record, to stand on the hut floor instead of dropping.
// Stable llama markers are deliberately not spawned: this build has no llama, and no other mob is substituted.
void FirecallerHutFeature::HutPiece::spawnFirecaller(Level *level, BoundingBox *chunkBB)
{
	const short *meta = FIRECALLER_PIECE_META[placements[0][0]][placements[0][1]];
	const short *mobs = FIRECALLER_PIECE_MOBS[placements[0][0]][placements[0][1]];

	for (int i = 0; i < meta[6]; i++)
	{
		if (mobs[i * 4] != 0) continue;		// 0 = firecaller; anything else is not spawned
		double x = originX + placements[0][2] + mobs[i * 4 + 1] / 10.0;
		double y = heightPosition + placements[0][3] + mobs[i * 4 + 2] / 10.0 - 1.0;
		double z = originZ + placements[0][4] + mobs[i * 4 + 3] / 10.0;
		if (!chunkBB->isInside(Mth::floor(x), Mth::floor(y), Mth::floor(z))) continue;

		shared_ptr<Mob> mob = std::make_shared<Firecaller>(level);
		mob->moveTo(x, y, z, 0, 0);		// enumerated yaw; no session random anywhere in this piece
		mob->finalizeMobSpawn(nullptr);
		mob->setPersistenceRequired();
		level->addEntity(mob);
	}
}

bool FirecallerHutFeature::HutPiece::postProcess(Level *level, Random *random, BoundingBox *chunkBB)
{
	if (!valid) return false;

	// The first time a chunk of the piece is generated, settle on a ground level: the average over the whole
	// compound's columns in that chunk, exactly as the other illager structures do. Accepted risk, not hidden: this
	// is order-dependent, so on a mesa plateau edge the average depends on which chunk generates first, and a later
	// session can settle at a different height than already-placed chunks (a seam). There is no fetched overworld
	// precedent for an order-independent height, and getTopSolidBlock outside this chunk can force generation.
	if (heightPosition < 0)
	{
		int total = 0;
		int count = 0;
		for (int z = boundingBox->z0; z <= boundingBox->z1; z++)
		{
			for (int x = boundingBox->x0; x <= boundingBox->x1; x++)
			{
				if (chunkBB->isInside(x, 64, z))
				{
					int top = level->getTopSolidBlock(x, z);
					int spawnY = level->dimension->getSpawnYPosition();
					total += (top > spawnY) ? top : spawnY;
					count++;
				}
			}
		}
		if (count == 0) return true;	// nothing of the compound in this chunk; do not let the piece be erased
		heightPosition = total / count;
		if (heightPosition < 2) heightPosition = 2;
		if (heightPosition + assemblyMaxY > Level::maxBuildHeight - 1)
			heightPosition = Level::maxBuildHeight - 1 - assemblyMaxY;
		boundingBox->move(0, heightPosition - 64, 0);
	}

	// Explicit air, then solids, then fluid, then fragile, with wall torches last of all: TorchTile::onPlace checks
	// its support during placement, so its wall must already be in. Keep cells are absent from the tables and the
	// base plate is never placed, so no volume is ever cleared -- terrain can stand over crops/obelisk/well, which
	// have no authored air above them. That is the templates' own design.
	for (int pass = 0; pass < 5; pass++)
	{
		for (int i = 0; i < 5; i++)
		{
			const short *meta = FIRECALLER_PIECE_META[placements[i][0]][placements[i][1]];
			const short *cells = FIRECALLER_PIECE_CELLS[placements[i][0]][placements[i][1]];
			for (int c = 0; c < meta[5]; c++)
			{
				int x = cells[c * 6], y = cells[c * 6 + 1], z = cells[c * 6 + 2];
				int tile = cells[c * 6 + 3], data = cells[c * 6 + 4], phase = cells[c * 6 + 5];
				bool torch = (tile == Tile::torch_Id);
				if (pass < 3 && phase != pass) continue;
				if (pass == 3 && (phase != 3 || torch)) continue;
				if (pass == 4 && !torch) continue;

				int wx = originX + placements[i][2] + x;
				int wy = heightPosition + placements[i][3] + y;
				int wz = originZ + placements[i][4] + z;
				if (!chunkBB->isInside(wx, wy, wz)) continue;
				if (wy <= 0 || wy >= Level::maxBuildHeight) continue;

				placeBlock(level, tile, data, wx, wy, wz, chunkBB);
				if (pass == 1 && y == 0) growFoundation(level, chunkBB, wx, wy, wz);
			}
		}
	}

	// Brown bed: the colour lives in the tile entity, on both halves. Each half is set by the chunk that holds it.
	for (int half = 0; half < 2; half++)
	{
		const short *bed = FIRECALLER_BED[placements[0][1]][half];
		int wx = originX + placements[0][2] + bed[0];
		int wy = heightPosition + placements[0][3] + bed[1];
		int wz = originZ + placements[0][4] + bed[2];
		if (chunkBB->isInside(wx, wy, wz) && level->getTile(wx, wy, wz) == Tile::bed_Id)
			BedTileEntity::setVariantAt(level, wx, wy, wz, BED_VARIANT_BROWN);
	}

	spawnFirecaller(level, chunkBB);
	return true;
}
