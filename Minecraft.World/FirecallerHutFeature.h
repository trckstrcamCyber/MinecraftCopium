#pragma once

#include "StructureFeature.h"
#include "StructureStart.h"
#include "StructurePiece.h"
#include "Biome.h"
#include "FirecallerHutData.h"

class VillageFeature;

// neoLegacy - the Firecaller Hut, a standalone clean-room port of the Illager Invasion structure (baked pieces and a
// fixed socket table from tools/convert_firecaller_hut.py; no generic jigsaw assembler). A red sandstone hut in the
// mesa with four independently drawn features (crops, hay, obelisk, stable or well at each socket) and one persistent
// Firecaller. There are no chests or loot, no ongoing spawns (the enumeration's spawn_overrides is empty), and the
// stable is empty because this build has no llama -- no camel or other mob is silently substituted.
//
// This is deliberately NOT a fourth IllagerStructureFeature kind: that feature, its generated data, salts and biomes
// stay byte-identical, its vindicator/provoker ongoing enemies never spawn here, and /locate firecaller is separate
// from /locate illager. The base plate is a coordinate frame only and is never placed or cleared; explicit template
// air is placed, absent/structure-void cells keep the terrain.
class FirecallerHutFeature : public StructureFeature
{
public:
	static void staticCtor();
	static void loadStatic();			// piece ids
	static vector<Biome *> allowedBiomes;

	// Tuning (chunks), Cameron-changeable. House-friendly like the outpost: the mod's 42/28 spacing, filtered to a
	// mesa chunk centre, would make hits near-invisible in classic-size worlds.
	static const int SPACING = 24;				// chunks between candidate spots
	static const int MIN_SEPARATION = 8;
	static const int ONE_IN = 2;				// one candidate in N is used
	static const int VILLAGE_CLEARANCE_CHUNKS = 5;		// as the other illager structures

private:
	VillageFeature *villageFeature;

public:
	FirecallerHutFeature();
	void setVillageFeature(VillageFeature *village) { villageFeature = village; }
	wstring getFeatureName();

protected:
	virtual bool isFeatureChunk(int x, int z, bool bIsSuperflat = false);
	StructureStart *createStructureStart(int x, int z);

public:
	class HutStart : public StructureStart
	{
	public:
		static StructureStart *Create() { return new HutStart(); }
		virtual EStructureStart GetType() { return eStructureStart_FirecallerHut; }

		HutStart();
		HutStart(int chunkX, int chunkZ, int globalRotation, const int *features);
	};

	// The whole rigid compound is one piece, so the features can never step relative to the hut. Orientation is
	// undefined and blocks are placed by world position; offsets are relative to the unplaced base plate origin.
	class HutPiece : public StructurePiece
	{
	public:
		static StructurePiece *Create() { return new HutPiece(); }
		virtual EStructurePiece GetType() { return eStructurePiece_FirecallerHutPiece; }

	private:
		bool valid;
		int globalRotation;
		int placements[5][5];	// hut, then the four sockets: piece, rotation, dx, dy, dz
		int originX, originZ;	// base plate origin in the world
		int assemblyMaxY;
		int heightPosition;	// settled base plate Y, -1 until the first chunk is generated

	public:
		HutPiece();
		HutPiece(int chunkX, int chunkZ, int globalRotation, const int *features);

	protected:
		virtual void addAdditonalSaveData(CompoundTag *tag);
		virtual void readAdditonalSaveData(CompoundTag *tag);
		virtual bool postProcess(Level *level, Random *random, BoundingBox *chunkBB);

	private:
		void growFoundation(Level *level, BoundingBox *chunkBB, int wx, int wy, int wz);
		void spawnFirecaller(Level *level, BoundingBox *chunkBB);
	};
};
