#include "stdafx.h"
#include "net.minecraft.world.level.levelgen.structure.h"
#include "net.minecraft.world.level.biome.h"
#include "net.minecraft.world.level.tile.h"

namespace
{
bool isMesaBiome(Biome* biome)
{
	return biome == Biome::mesa || biome == Biome::mesaPlateauF || biome == Biome::mesaPlateau
		|| biome == Biome::mesaBryce || biome == Biome::mesaPlateauFM || biome == Biome::mesaPlateauM;
}

int getBetterMineshaftTheme(Biome* biome)
{
	if (biome == Biome::desert || biome == Biome::desertHills || biome == Biome::desertM)
		return BetterMineshaftPiece::THEME_DESERT;
	if (biome == Biome::savanna || biome == Biome::savannaPlateau || biome == Biome::savannaM || biome == Biome::savannaPlateauM)
		return BetterMineshaftPiece::THEME_ACACIA;
	if (biome == Biome::iceFlats || biome == Biome::iceMountains || biome == Biome::iceSpikes || biome == Biome::frozenOcean || biome == Biome::frozenRiver)
		return BetterMineshaftPiece::THEME_ICE;
	if (biome == Biome::coldTaiga || biome == Biome::coldTaigaHills || biome == Biome::coldTaigaM)
		return BetterMineshaftPiece::THEME_SPRUCE_SNOWY;
	if (biome == Biome::taiga || biome == Biome::taigaHills || biome == Biome::taigaM || biome == Biome::megaTaiga || biome == Biome::megaTaigaHills || biome == Biome::redwoodTaiga || biome == Biome::redwoodTaigaHills)
		return BetterMineshaftPiece::THEME_SPRUCE;
	if (biome == Biome::jungle || biome == Biome::jungleHills || biome == Biome::jungleEdge || biome == Biome::jungleM || biome == Biome::jungleEdgeM || biome == Biome::bambooJungle || biome == Biome::bambooJungleHills)
		return BetterMineshaftPiece::THEME_JUNGLE;
	if (biome == Biome::mushroomIsland || biome == Biome::mushroomIslandShore)
		return BetterMineshaftPiece::THEME_MUSHROOM;
	if (biome == Biome::swampland || biome == Biome::swamplandM || biome == Biome::roofedForest || biome == Biome::roofedForestM)
		return BetterMineshaftPiece::THEME_OVERGROWN;
	if (biome == Biome::extremeHills || biome == Biome::extremeHills_plus || biome == Biome::extremeHillsM || biome == Biome::extremeHills_plusM || biome == Biome::smallerExtremeHills || biome == Biome::stoneBeach)
		return BetterMineshaftPiece::THEME_DRIPSTONE;
	if (biome == Biome::mesaBryce)
		return BetterMineshaftPiece::THEME_RED_DESERT;
	if (isMesaBiome(biome))
		return BetterMineshaftPiece::THEME_MESA;
	if (biome == Biome::flowerForest || biome == Biome::birchForest || biome == Biome::birchForestHills || biome == Biome::birchForestM || biome == Biome::birchForestHillsM)
		return BetterMineshaftPiece::THEME_LUSH;
	return BetterMineshaftPiece::THEME_OAK;
}

bool isMesaTerrainBlock(int block)
{
	return block == Tile::stone_Id || block == Tile::dirt_Id || block == Tile::sand_Id
		|| block == Tile::gravel_Id || block == Tile::sandstone_Id || block == Tile::clay_Id
		|| block == Tile::stained_hardened_clay_Id || block == Tile::hardened_clay_Id
		|| block == Tile::red_sandstone_Id;
}

bool hasMesaTerrainAboveOrBelow(Level* level, BoundingBox* pieceBox, BoundingBox* chunkBB)
{
	const int x0 = max(pieceBox->x0, chunkBB->x0);
	const int x1 = min(pieceBox->x1, chunkBB->x1);
	const int z0 = max(pieceBox->z0, chunkBB->z0);
	const int z1 = min(pieceBox->z1, chunkBB->z1);
	if (x0 > x1 || z0 > z1)
	{
		return false;
	}

	const int aboveY = pieceBox->y1 + 1;
	const int belowY = pieceBox->y0 - 1;
	for (int x = x0; x <= x1; ++x)
	{
		for (int z = z0; z <= z1; ++z)
		{
			const bool terrainAbove = aboveY < Level::maxBuildHeight
				&& isMesaTerrainBlock(level->getTile(x, aboveY, z));
			const bool terrainBelow = belowY >= Level::minBuildHeight
				&& isMesaTerrainBlock(level->getTile(x, belowY, z));
			if (!terrainAbove && !terrainBelow)
			{
				return false;
			}
		}
	}
	return true;
}
}

MineShaftStart::MineShaftStart()
{
	mesaWood = false;
	betterMineshaft = false;
	betterMineshaftTheme = BetterMineshaftPiece::THEME_OAK;
}

MineShaftStart::MineShaftStart(Level *level, Random *random, int chunkX, int chunkZ) : StructureStart(chunkX, chunkZ)
{
	Biome* biome = level->getBiome((chunkX << 4) + 8, (chunkZ << 4) + 8);
	betterMineshaft = true;
	betterMineshaftTheme = getBetterMineshaftTheme(biome);
	mesaWood = isMesaBiome(biome);

	const int centerX = (chunkX << 4) + 8;
	const int centerZ = (chunkZ << 4) + 8;
	// Keep the starting chamber below the actual surface. This also lets
	// mineshafts descend toward the seabed in shallow coastal/ocean biomes.
	const int surfaceY = level->getHeightmap(centerX, centerZ);
	int solidGroundY = surfaceY - 1;
	while (solidGroundY > 1 && level->getMaterial(centerX, solidGroundY, centerZ)->isLiquid())
		--solidGroundY;
	int maxRoomY = 41;
	if (solidGroundY > 0)
		maxRoomY = min(maxRoomY, solidGroundY - 12);
	maxRoomY = max(8, maxRoomY);
	const int minRoomY = max(8, min(18, maxRoomY - 10));
	const int roomY = minRoomY + random->nextInt(maxRoomY - minRoomY + 1);
	const int direction = Direction::Plane::getRandomFace(random);
	const int entryTopY = min(Level::maxBuildHeight - 1, surfaceY + 1);
	BoundingBox* entryBox = new BoundingBox(centerX - 4, roomY, centerZ - 4,
	                                        centerX + 4, max(roomY + 6, entryTopY), centerZ + 4);
	BetterMineshaftPiece* entry = new BetterMineshaftPiece(BetterMineshaftPiece::KIND_ENTRY, 0,
		betterMineshaftTheme, entryBox, centerX, centerZ, roomY, direction);
	pieces.push_back(entry);
	entry->addChildren(entry, &pieces, random);
	calculateBoundingBox();
}

void MineShaftStart::postProcess(Level *level, Random *random, BoundingBox *chunkBB)
{
	if (betterMineshaft)
	{
		StructureStart::postProcess(level, random, chunkBB);
		return;
	}

	if (!mesaWood)
	{
		StructureStart::postProcess(level, random, chunkBB);
		return;
	}

	auto it = pieces.begin();
	while (it != pieces.end())
	{
		StructurePiece* piece = *it;
		BoundingBox* pieceBox = piece->getBoundingBox();
		if (!pieceBox->intersects(chunkBB))
		{
			++it;
			continue;
		}

		const int centerX = (max(pieceBox->x0, chunkBB->x0) + min(pieceBox->x1, chunkBB->x1)) / 2;
		const int centerZ = (max(pieceBox->z0, chunkBB->z0) + min(pieceBox->z1, chunkBB->z1)) / 2;
		if (!isMesaBiome(level->getBiome(centerX, centerZ))
			|| !hasMesaTerrainAboveOrBelow(level, pieceBox, chunkBB))
		{
			++it;
			continue;
		}

		if (!piece->postProcess(level, random, chunkBB))
		{
			it = pieces.erase(it);
		}
		else
		{
			++it;
		}
	}
}

void MineShaftStart::addAdditonalSaveData(CompoundTag *tag)
{
	tag->putBoolean(L"Mesa", mesaWood);
	tag->putBoolean(L"BetterMineshaft", betterMineshaft);
	tag->putInt(L"BetterMineshaftTheme", betterMineshaftTheme);
}

void MineShaftStart::readAdditonalSaveData(CompoundTag *tag)
{
	betterMineshaft = tag->contains(L"BetterMineshaft") && tag->getBoolean(L"BetterMineshaft");
	betterMineshaftTheme = tag->contains(L"BetterMineshaftTheme") ? tag->getInt(L"BetterMineshaftTheme") : BetterMineshaftPiece::THEME_OAK;
	mesaWood = tag->getBoolean(L"Mesa");
	if (!tag->contains(L"Mesa") && !pieces.empty())
	{
		MineShaftPieces::MineShaftRoom* room = dynamic_cast<MineShaftPieces::MineShaftRoom*>(pieces.front());
		mesaWood = room != nullptr && room->usesMesaWood();
	}
}