#include "stdafx.h"
#include "net.minecraft.world.level.h"
#include "net.minecraft.world.level.storage.h"
#include "HellDimension.h"
#include "net.minecraft.world.level.levelgen.h"
#include "net.minecraft.world.level.biome.h"
#include "net.minecraft.world.level.tile.h"
#include "ChunkPos.h"
#include "TilePos.h"
#include "Random.h"
#include "Arrays.h"
#include "../Minecraft.Client/Minecraft.h"
#include "../Minecraft.Client/Common/Colours/ColourTable.h"

namespace
{
class HellBiomeSource : public FixedBiomeSource
{
public:
    HellBiomeSource() : FixedBiomeSource(Biome::hell, 2.0f, 0.0f) {}

    static Biome *at(int x, int z)
    {
        // The Pyreheart Sanctum is seeded in chunks -6..-4. A broad, fixed
        // region around it gives that structure a coherent biome and keeps
        // every other Nether coordinate using the original Hell biome.
        // Promote before squaring so distant world coordinates cannot overflow
        // a 32-bit int and wrap back into the encounter biome.
        const int64_t dx = static_cast<int64_t>(x) + 80;
        const int64_t dz = static_cast<int64_t>(z) + 80;
        return (dx * dx + dz * dz <= 192LL * 192LL) ? Biome::charredWastes : Biome::hell;
    }

    virtual Biome *getBiome(ChunkPos *cp)
    {
        return cp == nullptr ? Biome::hell : at(cp->getMiddleBlockX(), cp->getMiddleBlockZ());
    }
    virtual Biome *getBiome(int x, int z) { return at(x, z); }

    virtual void getBiomeBlock(BiomeArray &biomes, int x, int z, int w, int h, bool useCache) const
    {
        if (biomes.data == nullptr || biomes.length < w * h)
        {
            if (biomes.data != nullptr) delete [] biomes.data;
            biomes = BiomeArray(w * h);
        }
        for (int zz = 0; zz < h; ++zz)
            for (int xx = 0; xx < w; ++xx)
                biomes[xx + zz * w] = at(x + xx, z + zz);
    }

    virtual void getRawBiomeBlock(BiomeArray &biomes, int x, int z, int w, int h) const
    {
        getBiomeBlock(biomes, x, z, w, h, false);
    }

    virtual void getBiomeIndexBlock(byteArray &indices, int x, int z, int w, int h, bool useCache) const
    {
        if (indices.data == nullptr || indices.length < w * h)
        {
            if (indices.data != nullptr) delete [] indices.data;
            indices = byteArray(w * h);
        }
        for (int zz = 0; zz < h; ++zz)
            for (int xx = 0; xx < w; ++xx)
                indices[xx + zz * w] = static_cast<byte>(at(x + xx, z + zz)->id);
    }

    virtual TilePos *findBiome(int x, int z, int r, Biome *toFind, Random *random)
    {
        if (random == nullptr || (toFind != Biome::hell && toFind != Biome::charredWastes)) return nullptr;
        for (int attempt = 0; attempt < 256; ++attempt)
        {
            int candidateX = x - r + random->nextInt(r * 2 + 1);
            int candidateZ = z - r + random->nextInt(r * 2 + 1);
            if (at(candidateX, candidateZ) == toFind) return new TilePos(candidateX, 0, candidateZ);
        }
        return nullptr;
    }

    virtual TilePos *findBiome(int x, int z, int r, vector<Biome *> allowed, Random *random)
    {
        if (random == nullptr) return nullptr;
        for (int attempt = 0; attempt < 256; ++attempt)
        {
            int candidateX = x - r + random->nextInt(r * 2 + 1);
            int candidateZ = z - r + random->nextInt(r * 2 + 1);
            if (find(allowed.begin(), allowed.end(), at(candidateX, candidateZ)) != allowed.end())
                return new TilePos(candidateX, 0, candidateZ);
        }
        return nullptr;
    }

    virtual bool containsOnly(int x, int z, int r, Biome *allowed)
    {
        for (int zz = z - r; zz <= z + r; zz += 8)
            for (int xx = x - r; xx <= x + r; xx += 8)
                if (at(xx, zz) != allowed) return false;
        return at(x - r, z - r) == allowed && at(x + r, z - r) == allowed &&
            at(x - r, z + r) == allowed && at(x + r, z + r) == allowed;
    }

    virtual bool containsOnly(int x, int z, int r, vector<Biome *> allowed)
    {
        for (int zz = z - r; zz <= z + r; zz += 8)
            for (int xx = x - r; xx <= x + r; xx += 8)
                if (find(allowed.begin(), allowed.end(), at(xx, zz)) == allowed.end()) return false;
        return find(allowed.begin(), allowed.end(), at(x - r, z - r)) != allowed.end() &&
            find(allowed.begin(), allowed.end(), at(x + r, z - r)) != allowed.end() &&
            find(allowed.begin(), allowed.end(), at(x - r, z + r)) != allowed.end() &&
            find(allowed.begin(), allowed.end(), at(x + r, z + r)) != allowed.end();
    }
};
}

void HellDimension::init()
{
    biomeSource = new HellBiomeSource();
    ultraWarm = true;
    hasCeiling = true;
    id = -1;
}

Vec3 *HellDimension::getFogColor(float td, float a) const
{
	int colour = Minecraft::GetInstance()->getColourTable()->getColor( eMinecraftColour_Nether_Fog_Colour );
	byte redComponent = ((colour>>16)&0xFF);
	byte greenComponent = ((colour>>8)&0xFF);
	byte blueComponent = ((colour)&0xFF);

	float rr = static_cast<float>(redComponent)/256;//0.2f;
	float gg = static_cast<float>(greenComponent)/256;//0.03f;
	float bb = static_cast<float>(blueComponent)/256;//0.03f;
	return Vec3::newTemp(rr, gg, bb);
}

void HellDimension::updateLightRamp()
{
    float ambientLight = 0.10f;
    for (int i = 0; i <= Level::MAX_BRIGHTNESS; i++)
	{
        float v = (1 - i / static_cast<float>(Level::MAX_BRIGHTNESS));
        brightnessRamp[i] = ((1 - v) / (v * 3 + 1)) * (1 - ambientLight) + ambientLight;
    }
}

ChunkSource *HellDimension::createRandomLevelSource() const
{
#ifdef _DEBUG_MENUS_ENABLED
	if(app.DebugSettingsOn() && app.GetGameSettingsDebugMask(ProfileManager.GetPrimaryPad())&(1L<<eDebugSetting_SuperflatNether))
	{
		return new HellFlatLevelSource(level, level->getSeed());
	}
	else
#endif
	if (levelType == LevelType::lvl_flat)
	{
		return new HellFlatLevelSource(level, level->getSeed());
	}
	else
	{
		return new HellRandomLevelSource(level, level->getSeed());
	}
}

bool HellDimension::isNaturalDimension()
{
	return false;
}

bool HellDimension::isValidSpawn(int x, int z) const
{
    return false;
}

float HellDimension::getTimeOfDay(int64_t time, float a) const
{
	return 0.5f;
}

bool HellDimension::mayRespawn() const
{
	return false;
}

bool HellDimension::isFoggyAt(int x, int z)
{
	return true;
}

int HellDimension::getXZSize()
{
	return ceil(static_cast<float>(level->getLevelData()->getXZSize()) / level->getLevelData()->getHellScale());
}
