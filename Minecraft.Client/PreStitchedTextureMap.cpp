#include "stdafx.h"
#include "../Minecraft.World/net.minecraft.world.h"
#include "../Minecraft.World/net.minecraft.world.level.tile.h"
#include "../Minecraft.World/net.minecraft.world.item.h"
#include "../Minecraft.World/ByteBuffer.h"
#include "Minecraft.h"
#include "LevelRenderer.h"
#include "EntityRenderDispatcher.h"
#include "Stitcher.h"
#include "StitchSlot.h"
#include "StitchedTexture.h"
#include "Texture.h"
#include "TextureHolder.h"
#include "TextureManager.h"
#include "TexturePack.h"
#include "TexturePackRepository.h"
#include "PreStitchedTextureMap.h"
#include "SimpleIcon.h"
#include "CompassTexture.h"
#include "ClockTexture.h"

const wstring PreStitchedTextureMap::NAME_MISSING_TEXTURE = L"missingno";

PreStitchedTextureMap::PreStitchedTextureMap(int type, const wstring &name, const wstring &path, BufferedImage *missingTexture, bool mipmap) : iconType(type), name(name), path(path), extension(L".png")
{
	this->missingTexture = missingTexture;

	// 4J Initialisers
	missingPosition = nullptr;
	stitchResult = nullptr;

	m_mipMap = mipmap;
	missingPosition = static_cast<StitchedTexture *>(new SimpleIcon(NAME_MISSING_TEXTURE, NAME_MISSING_TEXTURE, 0, 0, 1, 1));
}

void PreStitchedTextureMap::stitch()
{
	// Animated StitchedTextures store a vector of textures for each frame of the animation. Free any pre-existing ones here.
	for(StitchedTexture *animatedStitchedTexture : animatedTextures)
	{
		animatedStitchedTexture->freeFrameTextures();
	}

	loadUVs();

	if (iconType == Icon::TYPE_TERRAIN)
	{
		//for (Tile tile : Tile.tiles)
		for(unsigned int i = 0; i < Tile::TILE_NUM_COUNT; ++i)
		{
			if (Tile::tiles[i] != nullptr)
			{
				Tile::tiles[i]->registerIcons(this);
			}
		}

		Minecraft::GetInstance()->levelRenderer->registerTextures(this);
		EntityRenderDispatcher::instance->registerTerrainTextures(this);
	}

	//for (Item item : Item.items)
	for(unsigned int i = 0; i < Item::ITEM_NUM_COUNT; ++i)
	{
		Item *item = Item::items[i];
		if (item != nullptr && item->getIconType() == iconType)
		{
			item->registerIcons(this);
		}
	}

	// Collection bucket for multiple frames per texture
	unordered_map<TextureHolder *, vector<Texture *> * > textures; // = new HashMap<TextureHolder, List<Texture>>();

	Stitcher *stitcher = TextureManager::getInstance()->createStitcher(name);

	animatedTextures.clear();

	// Create the final image
	wstring filename = name + extension;

	TexturePack *texturePack = Minecraft::GetInstance()->skins->getSelected();
	//try {
	int mode = Texture::TM_DYNAMIC;
	int clamp = Texture::WM_WRAP; // 4J Stu - Don't clamp as it causes issues with how we signal non-mipmmapped textures to the pixel shader //Texture::WM_CLAMP;
	int minFilter = Texture::TFLT_NEAREST;
	int magFilter = Texture::TFLT_NEAREST;

	MemSect(32);
	wstring drive = L"";

	// 4J-PB - need to check for BD patched files
#ifdef __PS3__
	const char *pchName=wstringtofilename(filename);
	if(app.GetBootedFromDiscPatch() && app.IsFileInPatchList(pchName))
	{
		if(texturePack->hasFile(L"res/" + filename,false))
		{
			drive = texturePack->getPath(true,pchName);
		}
		else
		{
			drive = Minecraft::GetInstance()->skins->getDefault()->getPath(true,pchName);
			texturePack = Minecraft::GetInstance()->skins->getDefault();
		}
	}
	else
#endif
	if(texturePack->hasFile(L"res/" + filename,false))
	{
		drive = texturePack->getPath(true);
	}
	else
	{
		drive = Minecraft::GetInstance()->skins->getDefault()->getPath(true);
		texturePack = Minecraft::GetInstance()->skins->getDefault();
	}

	//BufferedImage *image = new BufferedImage(texturePack->getResource(L"/" + filename),false,true,drive); //ImageIO::read(texturePack->getResource(L"/" + filename));
	BufferedImage *image = texturePack->getImageResource(filename, false, true, drive);
	MemSect(0);

	// neoLegacy - the item icon table above assumes 32 rows. A texture pack that still ships a square
	// 256x256 items.png would be sampled at half scale, so pad it with transparent rows first.
	if (iconType == Icon::TYPE_ITEM && image->getHeight() == image->getWidth())
	{
		BufferedImage *padded = new BufferedImage(image->getWidth(), image->getHeight() * 2, BufferedImage::TYPE_INT_ARGB);
		const size_t texels = static_cast<size_t>(image->getWidth()) * image->getHeight();
		memset(padded->getData(), 0, texels * 2 * sizeof(int));
		memcpy(padded->getData(), image->getData(), texels * sizeof(int));
		delete image;
		image = padded;
	}

	// neoLegacy - Copper Age (Phase 3): the terrain atlas is now 16 columns
	// x 64 rows (256x1024), extended the same way items.png was. A texture
	// pack that still ships the old 256x512 terrain.png would be sampled at
	// half scale, so pad it with transparent rows first. (The old pack is
	// 512 tall = width * 2; the new atlas is 1024 tall = width * 4.)
	if (iconType == Icon::TYPE_TERRAIN && image->getHeight() == image->getWidth() * 2)
	{
		BufferedImage *padded = new BufferedImage(image->getWidth(), image->getHeight() * 2, BufferedImage::TYPE_INT_ARGB);
		const size_t texels = static_cast<size_t>(image->getWidth()) * image->getHeight();
		memset(padded->getData(), 0, texels * 2 * sizeof(int));
		memcpy(padded->getData(), image->getData(), texels * sizeof(int));
		delete image;
		image = padded;
	}

	int height = image->getHeight();
	int width = image->getWidth();

	if(stitchResult != nullptr)
	{
		TextureManager::getInstance()->unregisterTexture(name, stitchResult);
		delete stitchResult;
	}
	stitchResult = TextureManager::getInstance()->createTexture(name, Texture::TM_DYNAMIC, width, height, Texture::TFMT_RGBA, m_mipMap);
	stitchResult->transferFromImage(image);
	delete image;
	TextureManager::getInstance()->registerName(name, stitchResult);
	//stitchResult = stitcher->constructTexture(m_mipMap);

	for(auto & it : texturesByName)
	{
		auto *preStitched = static_cast<StitchedTexture *>(it.second);

		int x = preStitched->getU0() * stitchResult->getWidth();
		int y = preStitched->getV0() * stitchResult->getHeight();
		int width = (preStitched->getU1() * stitchResult->getWidth()) - x;
		int height = (preStitched->getV1() * stitchResult->getHeight()) - y;

		preStitched->init(stitchResult, nullptr, x, y, width, height, false);
	}

	MemSect(52);
	for(auto& it : texturesByName)
	{
		auto *preStitched = static_cast<StitchedTexture *>(it.second);

		makeTextureAnimated(texturePack, preStitched);
	}
	MemSect(0);
	//missingPosition = (StitchedTexture *)texturesByName.find(NAME_MISSING_TEXTURE)->second;

	stitchResult->writeAsPNG(L"debug.stitched_" + name + L".png");
	stitchResult->updateOnGPU();


#ifdef __PSVITA__
	// AP - alpha cut out is expensive on vita so we mark which icons actually require it
	DWORD *data = (DWORD*) this->getStitchedTexture()->getData()->getBuffer();
	int Width = this->getStitchedTexture()->getWidth();
	int Height = this->getStitchedTexture()->getHeight();
	for( auto it = texturesByName.begin(); it != texturesByName.end(); ++it)
	{
		StitchedTexture *preStitched = (StitchedTexture *)it->second;

		bool Found = false;
		int u0 = preStitched->getU0() * Width;
		int u1 = preStitched->getU1() * Width;
		int v0 = preStitched->getV0() * Height;
		int v1 = preStitched->getV1() * Height;

		// check all the texels for this icon. If ANY are transparent we mark it as 'cut out'
		for( int v = v0;v < v1; v+= 1 )
		{
			for( int u = u0;u < u1; u+= 1 )
			{
				// is this texel alpha value < 0.1
				if( (data[v * Width + u] & 0xff000000) < 0x20000000 )
				{
					// this texel is transparent. Mark the icon as such and bail
					preStitched->setFlags(Icon::IS_ALPHA_CUT_OUT);
					Found = true;
					break;
				}
			}

			if( Found )
			{
				// move onto the next icon
				break;
			}
		}
	}
#endif
}

void PreStitchedTextureMap::makeTextureAnimated(TexturePack *texturePack, StitchedTexture *tex)
{
    

	if(!tex->hasOwnData())
	{
		animatedTextures.push_back(tex);
		return;
	}

	wstring textureFileName = tex->m_fileName;

	wstring animString = texturePack->getAnimationString(textureFileName, path, true);

	if(!animString.empty())
	{
        
		wstring filename = path + textureFileName + extension;

		// TODO: [EB] Put the frames into a proper object, not this inside out hack
		vector<Texture *> *frames = TextureManager::getInstance()->createTextures(filename, m_mipMap, true);
		if (frames == nullptr || frames->empty())
		{
			return; // Couldn't load a texture, skip it
		}

        

		Texture *first = frames->at(0);

#ifndef _CONTENT_PACKAGE
		if(first->getWidth() != tex->getWidth() || first->getHeight() != tex->getHeight())
		{
			app.DebugPrintf("%ls - first w - %d, h - %d, tex w - %d, h - %d\n",textureFileName.c_str(),first->getWidth(),tex->getWidth(),first->getHeight(),tex->getHeight());
		}
#endif

		tex->init(stitchResult, frames, tex->getX(), tex->getY(), first->getWidth(), first->getHeight(), false);

		if (frames->size() > 1)
		{
			animatedTextures.push_back(tex);

			tex->loadAnimationFrames(animString);
		}
	}
}

StitchedTexture *PreStitchedTextureMap::getTexture(const wstring &name)
{
#ifndef _CONTENT_PACKAGE
    app.DebugPrintf("Not implemented: getTexture('%ls')\n", name.c_str());
	DEBUG_BREAK();
#endif
	return nullptr;
#if 0
	StitchedTexture *result = texturesByName.find(name)->second;
	if (result == nullptr) result = missingPosition;
	return result;
#endif
}

void PreStitchedTextureMap::cycleAnimationFrames()
{
	for(StitchedTexture* texture : animatedTextures)
	{
		if (texture != nullptr && texture->getFrames() > 0)
		{
			texture->cycleFrames();
		}
	}
}

Texture *PreStitchedTextureMap::getStitchedTexture()
{
	return stitchResult;
}

// 4J Stu - register is a reserved keyword in C++
Icon *PreStitchedTextureMap::registerIcon(const wstring &name)
{
	Icon *result = nullptr;
	if (name.empty())
	{
		app.DebugPrintf("Don't register nullptr\n");
#ifndef _CONTENT_PACKAGE
		DEBUG_BREAK();
#endif
		result = missingPosition;
		//new RuntimeException("Don't register null!").printStackTrace();
	}

    auto it = texturesByName.find(name);
    if(it != texturesByName.end()) result = it->second;

	if (result == nullptr)
	{
#ifndef _CONTENT_PACKAGE
		app.DebugPrintf("Could not find uv data for icon %ls\n", name.c_str() );
		DEBUG_BREAK();
#endif
		result = missingPosition;
	}

	return result;
}

int PreStitchedTextureMap::getIconType()
{
	return iconType;
}

Icon *PreStitchedTextureMap::getMissingIcon()
{
	return missingPosition;
}

#define ADD_ICON(row, column, name) (texturesByName[name] =	new SimpleIcon(name,name,horizRatio*column,vertRatio*row,horizRatio*(column+1),vertRatio*(row+1)));
#define ADD_ICON_WITH_NAME(row, column, name, filename) (texturesByName[name] =	new SimpleIcon(name,filename,horizRatio*column,vertRatio*row,horizRatio*(column+1),vertRatio*(row+1)));
#define ADD_ICON_SIZE(row, column, name, height, width) (texturesByName[name] =	new SimpleIcon(name,name,horizRatio*column,vertRatio*row,horizRatio*(column+width),vertRatio*(row+height)));

void PreStitchedTextureMap::loadUVs()
{
	if(!texturesByName.empty())
	{
		// 4J Stu - We only need to populate this once at the moment as we have hardcoded positions for each texture
		// If we ever load that dynamically, be aware that the Icon objects could currently be being used by the
		// GameRenderer::runUpdate thread
		return;
	}

	for(auto& it : texturesByName)
	{
		delete it.second;
	}
	texturesByName.clear();

	if(iconType != Icon::TYPE_TERRAIN)
	{
		float horizRatio = 1.0f/16.0f;
		// neoLegacy - the item atlas is now 16 columns x 32 rows (256x512), the same shape as terrain.png.
		// Rows 0-15 are unchanged; rows 16-31 are new space. stitch() pads old 256x256 atlases (texture
		// packs) with transparent rows so they still line up.
		float vertRatio = 1.0f/32.0f;

		ADD_ICON(0,		0,	L"helmetCloth")
		ADD_ICON(0,		1,	L"helmetChain")
		ADD_ICON(0,		2,	L"helmetIron")
		ADD_ICON(0,		3,	L"helmetDiamond")
		ADD_ICON(0,		4,	L"helmetGold")
		ADD_ICON(0,		5,	L"flint_and_steel")
		ADD_ICON(0,		6,	L"flint")
		ADD_ICON(0,		7,	L"coal")
		ADD_ICON(0,		8,	L"string")
		ADD_ICON(0,		9,	L"seeds")
		ADD_ICON(0,		10,	L"apple")
		ADD_ICON(0,		11,	L"appleGold")
		ADD_ICON(0,		12,	L"egg")
		ADD_ICON(0,		13,	L"sugar")
		ADD_ICON(0,		14,	L"snowball")
		ADD_ICON(0,		15,	L"slot_empty_helmet")

		ADD_ICON(1,		0,	L"chestplateCloth")
		ADD_ICON(1,		1,	L"chestplateChain")
		ADD_ICON(1,		2,	L"chestplateIron")
		ADD_ICON(1,		3,	L"chestplateDiamond")
		ADD_ICON(1,		4,	L"chestplateGold")
		ADD_ICON(1,		5,	L"bow")
		ADD_ICON(1,		6,	L"brick")
		ADD_ICON(1,		7,	L"ingotIron")
		ADD_ICON(1,		8,	L"feather")
		ADD_ICON(1,		9,	L"wheat")
		ADD_ICON(1,		10,	L"painting")
		ADD_ICON(1,		11,	L"reeds")
		ADD_ICON(1,		12,	L"bone")
		ADD_ICON(1,		13,	L"cake")
		ADD_ICON(1,		14,	L"slimeball")
		ADD_ICON(1,		15,	L"slot_empty_chestplate")

		ADD_ICON(2,		0,	L"leggingsCloth")
		ADD_ICON(2,		1,	L"leggingsChain")
		ADD_ICON(2,		2,	L"leggingsIron")
		ADD_ICON(2,		3,	L"leggingsDiamond")
		ADD_ICON(2,		4,	L"leggingsGold")
		ADD_ICON(2,		5,	L"arrow")
		ADD_ICON(2,		6,	L"quiver")
		ADD_ICON(2,		7,	L"ingotGold")
		ADD_ICON(2,		8,	L"sulphur")
		ADD_ICON(2,		9,	L"bread")
		ADD_ICON(2,		10,	L"sign")
		ADD_ICON(2,		11,	L"doorWood")
		ADD_ICON(2,		12,	L"doorIron")
		ADD_ICON(2,		13,	L"bed")
		ADD_ICON(2,		14,	L"fireball")
		ADD_ICON(2,		15,	L"slot_empty_leggings")

		ADD_ICON(3,		0,	L"bootsCloth")
		ADD_ICON(3,		1,	L"bootsChain")
		ADD_ICON(3,		2,	L"bootsIron")
		ADD_ICON(3,		3,	L"bootsDiamond")
		ADD_ICON(3,		4,	L"bootsGold")
		ADD_ICON(3,		5,	L"stick")
		ADD_ICON(3,		6,	L"compass")
		ADD_ICON(3,		7,	L"diamond")
		ADD_ICON(3,		8,	L"redstone")
		ADD_ICON(3,		9,	L"clay")
		ADD_ICON(3,		10,	L"paper")
		ADD_ICON(3,		11,	L"book")
		ADD_ICON(3,		12,	L"map")
		ADD_ICON(3,		13,	L"seeds_pumpkin")
		ADD_ICON(3,		14,	L"seeds_melon")
		ADD_ICON(3,		15,	L"slot_empty_boots")

		ADD_ICON(4,		0,	L"swordWood")
		ADD_ICON(4,		1,	L"swordStone")
		ADD_ICON(4,		2,	L"swordIron")
		ADD_ICON(4,		3,	L"swordDiamond")
		ADD_ICON(4,		4,	L"swordGold")
		// neoLegacy - Zoro swords live in the new rows (16+) of the extended item atlas
		ADD_ICON(16,	0,	L"swordWadoIchimonji")
		ADD_ICON(16,	1,	L"swordSandaiKitetsu")
		ADD_ICON(16,	2,	L"swordEmma")
		ADD_ICON(16,	3,	L"swordWadoShusui")
		ADD_ICON(16,	4,	L"cursedHilt")
		// neoLegacy - wooden sign item icons
		ADD_ICON(16,	5,	L"signSpruce")
		ADD_ICON(16,	6,	L"signBirch")
		ADD_ICON(16,	7,	L"signJungle")
		ADD_ICON(16,	8,	L"signAcacia")
		ADD_ICON(16,	9,	L"signDark")
		// neoLegacy - JDemon / CMonster swords: a section of their own, row 17 of the item atlas (rows 17-27 were empty and unregistered).
		// They used to share row 16 cols 10-11 with the bamboo and bamboo door icons, which belong to those two items.
		ADD_ICON(17,	0,	L"swordJDemon")
		ADD_ICON(17,	1,	L"swordCMonster")
		ADD_ICON(17,	2,	L"ominous_bottle")	// neoLegacy - Ominous Bottle
		ADD_ICON(17,	3,	L"platinum_chunk")	// neoLegacy - Illager Invasion items
		ADD_ICON(17,	4,	L"platinum_sheet")
		ADD_ICON(17,	5,	L"platinum_infused_hatchet")
		ADD_ICON(17,	6,	L"unusual_dust")
		ADD_ICON(17,	7,	L"illusionary_dust")
		ADD_ICON(17,	8,	L"lost_candle")
		ADD_ICON(17,	9,	L"primal_essence")
		ADD_ICON(17,	10,	L"hallowed_gem")	// neoLegacy - Illager Invasion recipe items
		ADD_ICON(17,	11,	L"horn_of_sight")
		ADD_ICON(17,	12,	L"amethyst_shard")
		ADD_ICON(17,	13,	L"goat_horn")
		ADD_ICON(17,	14,	L"magical_fire_charge")	// neoLegacy - original purple icon
		// neoLegacy - Copper Age (Phase 1): copper ingot / nugget / raw copper, row 18 of the extended item atlas.
		ADD_ICON(18,	0,	L"copper_ingot")
		ADD_ICON(18,	1,	L"copper_nugget")
		ADD_ICON(18,	2,	L"raw_copper")
		// neoLegacy - Copper Age (Phase 2): copper tools/armor/horse armor + rose gold material/tools/armor, rows 18-19 of the extended item atlas.
		ADD_ICON(18,	3,	L"copper_sword")
		ADD_ICON(18,	4,	L"copper_pickaxe")
		ADD_ICON(18,	5,	L"copper_axe")
		ADD_ICON(18,	6,	L"copper_shovel")
		ADD_ICON(18,	7,	L"copper_hoe")
		ADD_ICON(18,	8,	L"copper_helmet")
		ADD_ICON(18,	9,	L"copper_chestplate")
		ADD_ICON(18,	10,	L"copper_leggings")
		ADD_ICON(18,	11,	L"copper_boots")
		ADD_ICON(18,	12,	L"copper_horse_armor")
		ADD_ICON(18,	13,	L"raw_rose_gold")
		ADD_ICON(18,	14,	L"rose_gold_ingot")
		ADD_ICON(18,	15,	L"rose_gold_nugget")
		ADD_ICON(19,	0,	L"rose_gold_sword")
		ADD_ICON(19,	1,	L"rose_gold_pickaxe")
		ADD_ICON(19,	2,	L"rose_gold_axe")
		ADD_ICON(19,	3,	L"rose_gold_shovel")
		ADD_ICON(19,	4,	L"rose_gold_hoe")
		ADD_ICON(19,	5,	L"rose_gold_helmet")
		ADD_ICON(19,	6,	L"rose_gold_chestplate")
		ADD_ICON(19,	7,	L"rose_gold_leggings")
		ADD_ICON(19,	8,	L"rose_gold_boots")
		// neoLegacy - Copper Age (Phase 3). Door item icons (the door tiles
		// are placed via these DoorItem items). Row 19 continues the Phase 2
		// rose-gold block (r19c0-c8); c9-c10 are the next free cells.
		ADD_ICON(19,	9,	L"doorCopper")
		ADD_ICON(19,	10,	L"doorRoseGold")
		// neoLegacy - Copper Age (Phase 4): honeycomb, row 19 col 11 of the
		// extended item atlas (next free cell after the two door icons).
		ADD_ICON(19,	11,	L"honeycomb")
		// neoLegacy - Copper Age (Phase 6): rose-gold food icons. Row 19
		// cols 12-15 (next free after honeycomb at c11) + row 20 cols 0-4.
		// (Row 20 cols 0-4 are free in the ITEMS map; the row-20 entries
		// elsewhere in this file belong to the terrain map.)
		ADD_ICON(19,	12,	L"rose_gilded_beetroot")
		ADD_ICON(19,	13,	L"rose_gilded_mushroom")
		ADD_ICON(19,	14,	L"rose_gilded_cookie")
		ADD_ICON(19,	15,	L"rose_full_jelly")
		ADD_ICON(20,	0,	L"rose_half_jelly")
		ADD_ICON(20,	1,	L"rose_mushroom_omelette")
		ADD_ICON(20,	2,	L"rose_mushroom_partial")
		ADD_ICON(20,	3,	L"rose_mushroom_crumbs")
		ADD_ICON(20,	4,	L"rosey_beetroot_stew")
		// neoLegacy - Iron additions (2026-11-22): iron nugget, items row
		// 20 col 5 -- the next free cell after the Phase 6 rose foods
		// (row 20 cols 0-4). (Row-20 entries elsewhere in this file belong
		// to the terrain map.)
		ADD_ICON(20,	5,	L"iron_nugget")
		// neoLegacy - TU46 End (2026-11-23, UNCOMPILED): End item icons,
		// items row 20 cols 6-13 -- the next free cells after the iron
		// nugget (row 20 col 5). Sprites are spliced from upstream
		// TitleUpdate/res/items.png (see BINARY_LIST.md); the
		// 1_2_2/gui/items.png copy is missing 5 of the 8 sprites.
		ADD_ICON(20,	6,	L"chorus_fruit")
		ADD_ICON(20,	7,	L"chorus_fruit_popped")
		ADD_ICON(20,	8,	L"end_crystal")
		ADD_ICON(20,	9,	L"spectral_arrow")
		ADD_ICON(20,	10,	L"tipped_arrow_base")
		ADD_ICON(20,	11,	L"dragon_breath")
		ADD_ICON(20,	12,	L"tipped_arrow_head")
		ADD_ICON(20,	13,	L"potion_bottle_lingering")
		ADD_ICON(21, 0, L"jdemon_fragment")
		// Pyreheart Sanctum progression. The Cinder Sigil sprite belongs in item-atlas row 21, column 1.
		ADD_ICON(21, 1, L"cinder_sigil")
		ADD_ICON(21, 2, L"hellfire_trophy")
		ADD_ICON(4,		5,	L"fishing_rod_uncast")
		ADD_ICON(4,		6,	L"clock")
		ADD_ICON(4,		7,	L"bowl")
		ADD_ICON(4,		8,	L"mushroom_stew")
		ADD_ICON(4,		9,	L"glowstone_dust")
		ADD_ICON(4,		10,	L"bucket")
		ADD_ICON(4,		11,	L"bucketWater")
		ADD_ICON(4,		12,	L"bucketLava")
		ADD_ICON(4,		13,	L"milk")
		ADD_ICON(4,		14,	L"dyePowder_black")
		ADD_ICON(4,		15,	L"dyePowder_gray")

		ADD_ICON(5,		0,	L"shovelWood")
		ADD_ICON(5,		1,	L"shovelStone")
		ADD_ICON(5,		2,	L"shovelIron")
		ADD_ICON(5,		3,	L"shovelDiamond")
		ADD_ICON(5,		4,	L"shovelGold")
		ADD_ICON(5,		5,	L"fishing_rod_cast")
		ADD_ICON(5,		6,	L"diode")
		ADD_ICON(5,		7,	L"porkchopRaw")
		ADD_ICON(5,		8,	L"porkchopCooked")
		ADD_ICON(5,		9,	L"fishRaw")
		ADD_ICON(5,		10,	L"fishCooked")
		ADD_ICON(5,		11,	L"rottenFlesh")
		ADD_ICON(5,		12,	L"cookie")
		ADD_ICON(5,		13,	L"shears")
		ADD_ICON(5,		14,	L"dyePowder_red")
		ADD_ICON(5,		15,	L"dyePowder_pink")

		ADD_ICON(6,		0,	L"pickaxeWood")
		ADD_ICON(6,		1,	L"pickaxeStone")
		ADD_ICON(6,		2,	L"pickaxeIron")
		ADD_ICON(6,		3,	L"pickaxeDiamond")
		ADD_ICON(6,		4,	L"pickaxeGold")
		ADD_ICON(6,		5,	L"bow_pull_0")
		ADD_ICON(6,		6,	L"carrot_on_a_stick")
		ADD_ICON(6,		7,	L"leather")
		ADD_ICON(6,		8,	L"saddle")
		ADD_ICON(6,		9,	L"beefRaw")
		ADD_ICON(6,		10,	L"beefCooked")
		ADD_ICON(6,		11,	L"ender_pearl")
		ADD_ICON(6,		12,	L"blaze_rod")
		ADD_ICON(6,		13,	L"melon")
		ADD_ICON(6,		14,	L"dyePowder_green")
		ADD_ICON(6,		15,	L"dyePowder_lime")

		ADD_ICON(7,		0,	L"hatchetWood")
		ADD_ICON(7,		1,	L"hatchetStone")
		ADD_ICON(7,		2,	L"hatchetIron")
		ADD_ICON(7,		3,	L"hatchetDiamond")
		ADD_ICON(7,		4,	L"hatchetGold")
		ADD_ICON(7,		5,	L"bow_pull_1")
		ADD_ICON(7,		6,	L"baked_potato")
		ADD_ICON(7,		7,	L"potato")
		ADD_ICON(7,		8,	L"carrots")
		ADD_ICON(7,		9,	L"chickenRaw")
		ADD_ICON(7,		10,	L"chickenCooked")
		ADD_ICON(7,		11,	L"ghast_tear")
		ADD_ICON(7,		12,	L"gold_nugget")
		ADD_ICON(7,		13,	L"netherStalkSeeds")
		ADD_ICON(7,		14,	L"dyePowder_brown")
		ADD_ICON(7,		15,	L"dyePowder_yellow")

		ADD_ICON(8,		0,	L"hoeWood")
		ADD_ICON(8,		1,	L"hoeStone")
		ADD_ICON(8,		2,	L"hoeIron")
		ADD_ICON(8,		3,	L"hoeDiamond")
		ADD_ICON(8,		4,	L"hoeGold")
		ADD_ICON(8,		5,	L"bow_pull_2")
		ADD_ICON(8,		6,	L"poisonous_potato")
		ADD_ICON(8,		7,	L"minecart")
		ADD_ICON(8,		8,	L"boat")
		// neoLegacy - wooden boat variants (art was already in the atlas, it just was never registered)
		ADD_ICON(13,	8,	L"boatAcacia")
		ADD_ICON(13,	9,	L"boatBirch")
		ADD_ICON(13,	10,	L"boatDark")
		ADD_ICON(13,	11,	L"boatJungle")
		ADD_ICON(13,	12,	L"boatSpruce")
		ADD_ICON(8,		9,	L"speckled_melon")
		ADD_ICON(8,		10,	L"fermented_spider_eye")
		ADD_ICON(8,		11,	L"spider_eye")
		ADD_ICON(8,		12,	L"potion")
		ADD_ICON(8,		12,	L"glassBottle") // Same as potion
		ADD_ICON(8,		13,	L"potion_contents")
		ADD_ICON(8,		14,	L"dyePowder_blue")
		ADD_ICON(8,		15,	L"dyePowder_light_blue")

		ADD_ICON(9,		0,	L"helmetCloth_overlay")
		//ADD_ICON(9,		1,	L"unused")
		ADD_ICON(9,		2,	L"iron_horse_armor")
		ADD_ICON(9,		3,	L"diamond_horse_armor")
		ADD_ICON(9,		4,	L"golden_horse_armor")
		ADD_ICON(9,		5,	L"comparator")
		ADD_ICON(9,		6,	L"golden_carrot")
		ADD_ICON(9,		7,	L"chest_minecart")
		ADD_ICON(9,		8,	L"pumpkin_pie")
		ADD_ICON(9,		9,	L"monsterPlacer")
		ADD_ICON(9,		10,	L"potion_splash")
		ADD_ICON(9,		11,	L"eye_of_ender")
		ADD_ICON(9,		12,	L"cauldron")
		ADD_ICON(9,		13,	L"blaze_powder")
		ADD_ICON(9,		14,	L"dyePowder_purple")
		ADD_ICON(9,		15,	L"dyePowder_magenta")

		ADD_ICON(10,	0,	L"chestplateCloth_overlay")
		//ADD_ICON(10,	1,	L"unused")
		//ADD_ICON(10,	2,	L"unused")
		ADD_ICON(10,	3,	L"name_tag")
		ADD_ICON(10,	4,	L"lead")
		ADD_ICON(10,	5,	L"netherbrick")
		ADD_ICON(10,	6,	L"clownfish")
		ADD_ICON(10,	7,	L"furnace_minecart")
		ADD_ICON(10,	8,	L"charcoal")
		ADD_ICON(10,	9,	L"monsterPlacer_overlay")
		ADD_ICON(10,	10,	L"ruby")
		ADD_ICON(10,	11,	L"experience_bottle")
		ADD_ICON(10,	12,	L"brewing_stand")
		ADD_ICON(10,	13,	L"magma_cream")
		ADD_ICON(10,	14,	L"dyePowder_cyan")
		ADD_ICON(10,	15,	L"dyePowder_orange")

		ADD_ICON(11,	0,	L"leggingsCloth_overlay")
		ADD_ICON(11,	4,  L"muttonRaw")
		ADD_ICON(11,	5,  L"rabbitRaw")
		ADD_ICON(11,	6,	L"pufferfish")
		ADD_ICON(11,	7,	L"hopper_minecart")
		ADD_ICON(11,	8,	L"hopper")
		ADD_ICON(11,	9,	L"nether_star")
		ADD_ICON(11,	10,	L"emerald")
		ADD_ICON(11,	11,	L"writable_book")
		ADD_ICON(11,	12,	L"written_book")
		ADD_ICON(11,	13,	L"flower_pot")
		ADD_ICON(11,	14,	L"dyePowder_silver")
		ADD_ICON(11,	15,	L"dyePowder_white")

		ADD_ICON(12,	0,	L"bootsCloth_overlay")
		//ADD_ICON(12,	1,	L"unused")
		//ADD_ICON(12,	2,	L"unused")
		//ADD_ICON(12,	3,	L"unused")
		ADD_ICON(12,	4,	L"muttonCooked")
		ADD_ICON(12,	5,	L"rabbitCooked")
		ADD_ICON(12,	6,	L"salmonRaw")
		ADD_ICON(12,	7,	L"tnt_minecart")
		ADD_ICON(12,	8,	L"armorStand")
		ADD_ICON(12,	9,	L"fireworks")
		ADD_ICON(12,	10,	L"fireworks_charge")
		ADD_ICON(12,	11,	L"fireworks_charge_overlay")
		ADD_ICON(12,	12,	L"netherquartz")
		ADD_ICON(12,	13,	L"map_empty")
		ADD_ICON(12,	14,	L"frame")
		ADD_ICON(12,	15,	L"enchanted_book")

		ADD_ICON(13, 0, L"doorAcacia")
		ADD_ICON(13, 1, L"doorBirch")
		ADD_ICON(13, 2, L"doorDark")
		ADD_ICON(13, 3, L"doorJungle")
		ADD_ICON(13, 4, L"doorSpruce")
		ADD_ICON(13, 5, L"rabbit_stew")
		ADD_ICON(13, 6, L"salmonCooked")
		ADD_ICON(12, 1, L"beetroot")
		ADD_ICON(12, 2, L"beetroot_seeds")
		ADD_ICON(12, 3, L"beetroot_soup")
		

		ADD_ICON(14,	0,	L"skull_skeleton")
		ADD_ICON(14,	1,	L"skull_wither")
		ADD_ICON(14,	2,	L"skull_zombie")
		ADD_ICON(14,	3,	L"skull_char")
		ADD_ICON(14,	4,	L"skull_creeper")
		ADD_ICON(14,	5,	L"rabbitsFoot")
		ADD_ICON(14,	6,	L"rabbitHide")
		ADD_ICON(13,    14, L"prismarineCrystal");
		ADD_ICON(13,	 13, L"prismarineShard");
		ADD_ICON(0, 15, L"elytra");
		ADD_ICON(1, 15, L"broken_elytra");

		ADD_ICON_WITH_NAME(14,	7,	L"compassP0", L"compass") // 4J Added
		ADD_ICON_WITH_NAME(14,	8,	L"compassP1", L"compass") // 4J Added
		ADD_ICON_WITH_NAME(14,	9,	L"compassP2", L"compass") // 4J Added
		ADD_ICON_WITH_NAME(14,	10,	L"compassP3", L"compass") // 4J Added
		ADD_ICON_WITH_NAME(14,	11,	L"clockP0", L"clock") // 4J Added
		ADD_ICON_WITH_NAME(14,	12,	L"clockP1", L"clock") // 4J Added
		ADD_ICON_WITH_NAME(14,	13,	L"clockP2", L"clock") // 4J Added
		ADD_ICON_WITH_NAME(14,	14,	L"clockP3", L"clock") // 4J Added
		ADD_ICON(14,	15,	L"dragonFireball")

		ADD_ICON(15,		0,	L"record_13")
		ADD_ICON(15,		1,	L"record_cat")
		ADD_ICON(15,		2,	L"record_blocks")
		ADD_ICON(15,		3,	L"record_chirp")
		ADD_ICON(15,		4,	L"record_far")
		ADD_ICON(15,		5,	L"record_mall")
		ADD_ICON(15,		6,	L"record_mellohi")
		ADD_ICON(15,		7,	L"record_stal")
		ADD_ICON(15,		8,	L"record_strad")
		ADD_ICON(15,		9,	L"record_ward")
		ADD_ICON(15,		10,	L"record_11")
		ADD_ICON(15,		11,	L"record_where are we now")

		// Arcade cabinet inventory icons live in the item atlas as well as terrain.png.
		ADD_ICON(30,	5,	L"game_front_off")
		ADD_ICON(30,	6,	L"gameMS_front_on")
		ADD_ICON(30,	7,	L"gameFC_front_on")
		ADD_ICON(30,	8,	L"gameCM_front_on")

		// neoLegacy - Bamboo items
		ADD_ICON(16, 10, L"bamboo");
		ADD_ICON(16, 11, L"bamboo_door");
		ADD_ICON(16, 12, L"bamboo_sign");
		ADD_ICON(16, 13, L"bamboo_raft");

		// neoLegacy - MAC-10 and its 9mm ammunition. These are ITEMS, so they belong in the item atlas (items.png row 31).
		// They used to be registered in the terrain branch below, so the item map could not find them -> startup crash.
		ADD_ICON(31, 3, L"mac10");
		ADD_ICON(31, 4, L"9mm_bullet");
		// neoLegacy - M16, 5.56 rounds, Flintlock Pistol variants (items.png row 31, cols 5-9)
		ADD_ICON(31, 5, L"m16");
		ADD_ICON(31, 6, L"flintlock_copper");
		ADD_ICON(31, 7, L"flintlock_iron");
		ADD_ICON(31, 8, L"flintlock_gold");
		ADD_ICON(31, 9, L"556_bullet");
		// neoLegacy - Enchantment Encyclopedia (items.png row 31, col 10)
		ADD_ICON(31, 10, L"enchantment_encyclopedia");
		// neoLegacy - Mace and Jelly Ball (items.png row 31, cols 11-12)
		ADD_ICON(31, 11, L"mace");
		ADD_ICON(31, 12, L"jelly_ball");
		ADD_ICON(31, 13, L"ice_ball");
		ADD_ICON(31, 14, L"ice_wand");
		ADD_ICON(31, 15, L"crossbow_standby");
		ADD_ICON(31, 0, L"spyglass");
		// neoLegacy - Tiered tridents (items.png row 31, cols 1-2 were free).
		ADD_ICON(31, 1, L"rose_gold_trident");
		ADD_ICON(31, 2, L"trident");
		ADD_ICON(16, 14, L"shulker_shell");	// neoLegacy
		ADD_ICON(24, 5, L"iron_trident");
		ADD_ICON(24, 6, L"copper_trident");
		ADD_ICON(24, 7, L"diamond_trident");
		ADD_ICON(24, 8, L"netherite_trident");
		// neoLegacy - Netherite tier (2026-11-26): items.png row 27, cols 0-12 (row 27 was entirely free).
		ADD_ICON(27, 0, L"netherite_scrap");
		ADD_ICON(27, 1, L"netherite_ingot");
		ADD_ICON(27, 2, L"netherite_sword");
		ADD_ICON(27, 3, L"netherite_pickaxe");
		ADD_ICON(27, 4, L"netherite_axe");
		ADD_ICON(27, 5, L"netherite_shovel");
		ADD_ICON(27, 6, L"netherite_hoe");
		ADD_ICON(27, 7, L"netherite_helmet");
		ADD_ICON(27, 8, L"netherite_chestplate");
		ADD_ICON(27, 9, L"netherite_leggings");
		ADD_ICON(27, 10, L"netherite_boots");
		ADD_ICON(27, 11, L"netherite_nugget");
		ADD_ICON(27, 12, L"netherite_stick");
		ADD_ICON(30, 9, L"crossbow_arrow");
		ADD_ICON(30, 10, L"crossbow_pulling_0");
		ADD_ICON(30, 11, L"crossbow_pulling_1");
		ADD_ICON(30, 12, L"crossbow_pulling_2");
		ADD_ICON(30, 13, L"crossbow_firework");	// reserved for firework-loaded crossbows
		// neoLegacy - Fancy Beds item icons (one item id, aux = variant): items.png row 28 cols 0-15 (colors), row 29 col 0 (straw)
		ADD_ICON(28, 0, L"bed_white");
		ADD_ICON(28, 1, L"bed_orange");
		ADD_ICON(28, 2, L"bed_magenta");
		ADD_ICON(28, 3, L"bed_light_blue");
		ADD_ICON(28, 4, L"bed_yellow");
		ADD_ICON(28, 5, L"bed_lime");
		ADD_ICON(28, 6, L"bed_pink");
		ADD_ICON(28, 7, L"bed_gray");
		ADD_ICON(28, 8, L"bed_light_gray");
		ADD_ICON(28, 9, L"bed_cyan");
		ADD_ICON(28, 10, L"bed_purple");
		ADD_ICON(28, 11, L"bed_blue");
		ADD_ICON(28, 12, L"bed_brown");
		ADD_ICON(28, 13, L"bed_green");
		ADD_ICON(28, 14, L"bed_red");
		ADD_ICON(28, 15, L"bed_black");
		ADD_ICON(29, 0, L"bed_straw");

		// Special cases
		ClockTexture *dataClock = new ClockTexture();
		Icon *oldClock = texturesByName[L"clock"];
		dataClock->initUVs(oldClock->getU0(), oldClock->getV0(), oldClock->getU1(), oldClock->getV1() );
		delete oldClock;
		texturesByName[L"clock"] = dataClock;

		ClockTexture *clock = new ClockTexture(0, dataClock);
		oldClock = texturesByName[L"clockP0"];
		clock->initUVs(oldClock->getU0(), oldClock->getV0(), oldClock->getU1(), oldClock->getV1() );
		delete oldClock;
		texturesByName[L"clockP0"] = clock;

		clock = new ClockTexture(1, dataClock);
		oldClock = texturesByName[L"clockP1"];
		clock->initUVs(oldClock->getU0(), oldClock->getV0(), oldClock->getU1(), oldClock->getV1() );
		delete oldClock;
		texturesByName[L"clockP1"] = clock;

		clock = new ClockTexture(2, dataClock);
		oldClock = texturesByName[L"clockP2"];
		clock->initUVs(oldClock->getU0(), oldClock->getV0(), oldClock->getU1(), oldClock->getV1() );
		delete oldClock;
		texturesByName[L"clockP2"] = clock;

		clock = new ClockTexture(3, dataClock);
		oldClock = texturesByName[L"clockP3"];
		clock->initUVs(oldClock->getU0(), oldClock->getV0(), oldClock->getU1(), oldClock->getV1() );
		delete oldClock;
		texturesByName[L"clockP3"] = clock;

		CompassTexture *dataCompass = new CompassTexture();
		Icon *oldCompass = texturesByName[L"compass"];
		dataCompass->initUVs(oldCompass->getU0(), oldCompass->getV0(), oldCompass->getU1(), oldCompass->getV1() );
		delete oldCompass;
		texturesByName[L"compass"] = dataCompass;

		CompassTexture *compass = new CompassTexture(0, dataCompass);
		oldCompass = texturesByName[L"compassP0"];
		compass->initUVs(oldCompass->getU0(), oldCompass->getV0(), oldCompass->getU1(), oldCompass->getV1() );
		delete oldCompass;
		texturesByName[L"compassP0"] = compass;

		compass = new CompassTexture(1, dataCompass);
		oldCompass = texturesByName[L"compassP1"];
		compass->initUVs(oldCompass->getU0(), oldCompass->getV0(), oldCompass->getU1(), oldCompass->getV1() );
		delete oldCompass;
		texturesByName[L"compassP1"] = compass;

		compass = new CompassTexture(2, dataCompass);
		oldCompass = texturesByName[L"compassP2"];
		compass->initUVs(oldCompass->getU0(), oldCompass->getV0(), oldCompass->getU1(), oldCompass->getV1() );
		delete oldCompass;
		texturesByName[L"compassP2"] = compass;

		compass = new CompassTexture(3, dataCompass);
		oldCompass = texturesByName[L"compassP3"];
		compass->initUVs(oldCompass->getU0(), oldCompass->getV0(), oldCompass->getU1(), oldCompass->getV1() );
		delete oldCompass;
		texturesByName[L"compassP3"] = compass;
	}
	else
	{
		float horizRatio = 1.0f/16.0f;
		// neoLegacy - Copper Age (Phase 3): the terrain atlas is now 16
		// columns x 64 rows (256x1024). Rows 0-31 are unchanged; rows 32-63
		// are new space. stitch() pads old 256x512 terrain.png packs with
		// transparent rows so they still line up.
		float vertRatio = 1.0f/64.0f;

		ADD_ICON(0,		0,	L"grass_top")
		texturesByName[L"grass_top"]->setFlags(Icon::IS_GRASS_TOP);			// 4J added for faster determination of texture type in tesselation
		ADD_ICON(0,		1,	L"stone")
		ADD_ICON(0,		2,	L"dirt")
		ADD_ICON(0,		3,	L"grass_side")
		texturesByName[L"grass_side"]->setFlags(Icon::IS_GRASS_SIDE);		// 4J added for faster determination of texture type in tesselation
		ADD_ICON(0,		4,	L"planks_oak")
		ADD_ICON(0,		5,	L"stoneslab_side")
		ADD_ICON(0,		6,	L"stoneslab_top")
		ADD_ICON(0,		7,	L"brick")
		ADD_ICON(0,		8,	L"tnt_side")
		ADD_ICON(0,		9,	L"tnt_top")
		ADD_ICON(0,		10,	L"tnt_bottom")
		ADD_ICON(0,		11,	L"web")
		ADD_ICON(0,		12,	L"flower_rose")
		ADD_ICON(0,		13,	L"flower_dandelion")
		ADD_ICON(0,		14,	L"portal")
		ADD_ICON(0,		15,	L"sapling")

		ADD_ICON(1,		0,	L"cobblestone");
		ADD_ICON(1,		1,	L"bedrock");
		ADD_ICON(1,		2,	L"sand");
		ADD_ICON(1,		3,	L"gravel");
		ADD_ICON(1,		4,	L"log_oak");
		ADD_ICON(1,		5,	L"log_oak_top");
		ADD_ICON(1,		6,	L"iron_block");
		ADD_ICON(1,		7,	L"gold_block");
		ADD_ICON(1,		8,	L"diamond_block");
		ADD_ICON(1,		9,	L"emerald_block");
		ADD_ICON(1,		10,	L"redstone_block");
		ADD_ICON(1,		11,	L"dropper_front_horizontal");
		ADD_ICON(1,		12,	L"mushroom_red");
		ADD_ICON(1,		13,	L"mushroom_brown");
		ADD_ICON(1,		14,	L"sapling_jungle");
		ADD_ICON(1,		15,	L"fire_0");

		ADD_ICON(2,		0,	L"gold_ore");
		ADD_ICON(2,		1,	L"iron_ore");
		ADD_ICON(2,		2,	L"coal_ore");
		ADD_ICON(2,		3,	L"bookshelf");
		ADD_ICON(2,		4,	L"cobblestone_mossy");
		ADD_ICON(2,		5,	L"obsidian");
		ADD_ICON(2,		6,	L"grass_side_overlay");
		ADD_ICON(2,		7,	L"tallgrass");
		ADD_ICON(2,		8,	L"dispenser_front_vertical");
		ADD_ICON(2,		9,	L"beacon");
		ADD_ICON(2,		10,	L"dropper_front_vertical");
		ADD_ICON(2,		11,	L"workbench_top");
		ADD_ICON(2,		12,	L"furnace_front");
		ADD_ICON(2,		13,	L"furnace_side");
		ADD_ICON(2,		14,	L"dispenser_front");
		ADD_ICON(2,		15,	L"fire_1");

		ADD_ICON(3,		0,	L"sponge");
		ADD_ICON(3,		1,	L"glass");
		ADD_ICON(3,		2,	L"diamond_ore");
		ADD_ICON(3,		3,	L"redstone_ore");
		ADD_ICON(3,		4,	L"leaves");
		ADD_ICON(3,		5,	L"leaves_opaque");
		ADD_ICON(3,		6,	L"stonebrick");
		ADD_ICON(3,		7,	L"deadbush");
		ADD_ICON(3,		8,	L"fern");
		ADD_ICON(3,		9,	L"daylight_detector_top");
		ADD_ICON(3,		10,	L"daylight_detector_side");
		ADD_ICON(3,		11,	L"workbench_side");
		ADD_ICON(3,		12,	L"workbench_front");
		ADD_ICON(3,		13,	L"furnace_front_lit");
		ADD_ICON(3,		14,	L"furnace_top");
		ADD_ICON(3,		15,	L"sapling_spruce");

		ADD_ICON(4,		0,	L"wool_colored_white");
		ADD_ICON(4,		1,	L"mob_spawner");
		ADD_ICON(4,		2,	L"snow");
		ADD_ICON(4,		3,	L"ice");// no image add them
		ADD_ICON(4,		4,	L"snow_side");
		ADD_ICON(4,		5,	L"cactus_top");
		ADD_ICON(4,		6,	L"cactus_side");
		ADD_ICON(4,		7,	L"cactus_bottom");
		ADD_ICON(4,		8,	L"clay");
		ADD_ICON(4,		9,	L"reeds");
		ADD_ICON(4,		10,	L"jukebox_side");
		ADD_ICON(4,		11,	L"jukebox_top");
		ADD_ICON(4,		12,	L"waterlily");
		ADD_ICON(4,		13,	L"mycel_side");
		ADD_ICON(4,		14,	L"mycel_top");
		ADD_ICON(4,		15,	L"sapling_birch");

		ADD_ICON(5,		0,	L"torch_on");
		ADD_ICON(5,		1,	L"wooden_door_upper");
		ADD_ICON(5,		2,	L"iron_door_upper");
		ADD_ICON(5,		3,	L"ladder");
		ADD_ICON(5,		4,	L"trapdoor");
		ADD_ICON(5,		5,	L"iron_bars");
		ADD_ICON(5,		6,	L"farmland_wet");
		ADD_ICON(5,		7,	L"farmland_dry");
		ADD_ICON(5,		8,	L"crops_0");
		ADD_ICON(5,		9,	L"crops_1");
		ADD_ICON(5,		10,	L"crops_2");
		ADD_ICON(5,		11,	L"crops_3");
		ADD_ICON(5,		12,	L"crops_4");
		ADD_ICON(5,		13,	L"crops_5");
		ADD_ICON(5,		14,	L"crops_6");
		ADD_ICON(5,		15,	L"crops_7");

		ADD_ICON(6,		0,	L"lever");
		ADD_ICON(6,		1,	L"wooden_door_lower");
		ADD_ICON(6,		2,	L"iron_door_lower");
		ADD_ICON(6,		3,	L"redstone_torch_on");
		ADD_ICON(6,		4,	L"stonebrick_mossy");
		ADD_ICON(6,		5,	L"stonebrick_cracked");
		ADD_ICON(6,		6,	L"pumpkin_top");
		ADD_ICON(6,		7,	L"netherrack");
		ADD_ICON(6,		8,	L"soul_sand");
		ADD_ICON(6,		9,	L"glowstone");
		ADD_ICON(6,		10,	L"piston_top_sticky");
		ADD_ICON(6,		11,	L"piston_top");
		ADD_ICON(6,		12,	L"piston_side");
		ADD_ICON(6,		13,	L"piston_bottom");
		ADD_ICON(6,		14,	L"piston_inner_top");
		ADD_ICON(6,		15,	L"stem_straight");

		ADD_ICON(7,		0,	L"rail_normal_turned");
		ADD_ICON(7,		1,	L"wool_colored_black");
		ADD_ICON(7,		2,	L"wool_colored_gray");
		ADD_ICON(7,		3,	L"redstone_torch_off");
		ADD_ICON(7,		4,	L"log_spruce");
		ADD_ICON(7,		5,	L"log_birch");
		ADD_ICON(7,		6,	L"pumpkin_side");
		ADD_ICON(7,		7,	L"pumpkin_face_off");
		ADD_ICON(7,		8,	L"pumpkin_face_on");
		ADD_ICON(7,		9,	L"cake_top");
		ADD_ICON(7,		10,	L"cake_side");
		ADD_ICON(7,		11,	L"cake_inner");
		ADD_ICON(7,		12,	L"cake_bottom");
		ADD_ICON(7,		13,	L"mushroom_block_skin_red");
		ADD_ICON(7,		14,	L"mushroom_block_skin_brown");
		ADD_ICON(7,		15,	L"stem_bent");

		ADD_ICON(8,		0,	L"rail_normal");
		ADD_ICON(8,		1,	L"wool_colored_red");
		ADD_ICON(8,		2,	L"wool_colored_pink");
		ADD_ICON(8,		3,	L"repeater_off");
		ADD_ICON(8,		4,	L"leaves_spruce");
		ADD_ICON(8,		5,	L"leaves_spruce_opaque");
		ADD_ICON(8,		6,	L"bed_feet_top");
		ADD_ICON(8,		7,	L"bed_head_top");
		ADD_ICON(8,		8,	L"melon_side");
		ADD_ICON(8,		9,	L"melon_top");
		ADD_ICON(8,		10,	L"cauldron_top");
		ADD_ICON(8,		11,	L"cauldron_inner");
		ADD_ICON(8,		12,	L"sponge_wet");
		ADD_ICON(8,		13,	L"mushroom_block_skin_stem");
		ADD_ICON(8,		14,	L"mushroom_block_inside");
		ADD_ICON(8,		15,	L"vine");

		ADD_ICON(9,		0,	L"lapis_block");
		ADD_ICON(9,		1,	L"wool_colored_green");
		ADD_ICON(9,		2,	L"wool_colored_lime");
		ADD_ICON(9,		3,	L"repeater_on");
		ADD_ICON(9,		4,	L"glass_pane_top");
		ADD_ICON(9,		5,	L"bed_feet_end");
		ADD_ICON(9,		6,	L"bed_feet_side");
		ADD_ICON(9,		7,	L"bed_head_side");
		ADD_ICON(9,		8,	L"bed_head_end");
		ADD_ICON(9,		9,	L"log_jungle");
		ADD_ICON(9,		10,	L"cauldron_side");
		ADD_ICON(9,		11,	L"cauldron_bottom");
		ADD_ICON(9,		12,	L"brewing_stand_base");
		ADD_ICON(9,		13,	L"brewing_stand");
		ADD_ICON(9,		14,	L"endframe_top");
		ADD_ICON(9,		15,	L"endframe_side");

		ADD_ICON(10,	0,	L"lapis_ore");
		ADD_ICON(10,	1,	L"wool_colored_brown");
		ADD_ICON(10,	2,	L"wool_colored_yellow");
		ADD_ICON(10,	3,	L"rail_golden");
		ADD_ICON(10,	4,	L"redstone_dust_cross");
		ADD_ICON(10,	5,	L"redstone_dust_line");
		ADD_ICON(10,	6,	L"enchantment_top");
		ADD_ICON(10,	7,	L"dragon_egg");
		ADD_ICON(10,	8,	L"cocoa_2");
		ADD_ICON(10,	9,	L"cocoa_1");
		ADD_ICON(10,	10,	L"cocoa_0");
		ADD_ICON(10,	11,	L"emerald_ore");
		ADD_ICON(10,	12,	L"trip_wire_source");
		ADD_ICON(10,	13,	L"trip_wire");
		ADD_ICON(10,	14,	L"endframe_eye");
		ADD_ICON(10,	15,	L"end_stone");

		ADD_ICON(11,	0,	L"sandstone_top");
		ADD_ICON(11,	1,	L"wool_colored_blue");
		ADD_ICON(11,	2,	L"wool_colored_light_blue");
		ADD_ICON(11,	3,	L"rail_golden_powered");
		ADD_ICON(11,	4,	L"redstone_dust_cross_overlay");
		ADD_ICON(11,	5,	L"redstone_dust_line_overlay");
		ADD_ICON(11,	6,	L"enchantment_side");
		ADD_ICON(11,	7,	L"enchantment_bottom");
		ADD_ICON(11,	8,	L"command_block");
		ADD_ICON(11,	9,	L"itemframe_back");
		ADD_ICON(11,	10,	L"flower_pot");
		ADD_ICON(11,	11,	L"comparator_off");
		ADD_ICON(11,	12,	L"comparator_on");
		ADD_ICON(11,	13,	L"rail_activator");
		ADD_ICON(11,	14,	L"rail_activator_powered");
		ADD_ICON(11,	15,	L"quartz_ore");

		ADD_ICON(12,	0,	L"sandstone_side");
		ADD_ICON(12,	1,	L"wool_colored_purple");
		ADD_ICON(12,	2,	L"wool_colored_magenta");
		ADD_ICON(12,	3,	L"detectorRail");
		ADD_ICON(12,	4,	L"leaves_jungle");
		ADD_ICON(12,	5,	L"leaves_jungle_opaque");
		ADD_ICON(12,	6,	L"planks_spruce");
		ADD_ICON(12,	7,	L"planks_jungle");
		ADD_ICON(12,	8,	L"carrots_stage_0");
		ADD_ICON(12,	9,	L"carrots_stage_1");
		ADD_ICON(12,	10,	L"carrots_stage_2");
		ADD_ICON(12,	11,	L"carrots_stage_3");
		ADD_ICON(12,	12,	L"slime");
		ADD_ICON(12,	13,	L"water");
		ADD_ICON_SIZE(12,14,L"water_flow",2,2);

		ADD_ICON(13,	0,	L"sandstone_bottom");
		ADD_ICON(13,	1,	L"wool_colored_cyan");
		ADD_ICON(13,	2,	L"wool_colored_orange");
		ADD_ICON(13,	3,	L"redstoneLight");
		ADD_ICON(13,	4,	L"redstoneLight_lit");
		ADD_ICON(13,	5,	L"stonebrick_carved");
		ADD_ICON(13,	6,	L"planks_birch");
		ADD_ICON(13,	7,	L"anvil_base");
		ADD_ICON(13,	8,	L"anvil_top_damaged_1");
		ADD_ICON(13,	9,	L"quartz_block_chiseled_top");
		ADD_ICON(13,	10,	L"quartz_block_lines_top");
		ADD_ICON(13,	11,	L"quartz_block_top");
		ADD_ICON(13,	12,	L"hopper_outside");
		ADD_ICON(13,	13,	L"detectorRail_on");

		ADD_ICON(14,	0,	L"nether_brick");
		ADD_ICON(14,	1,	L"wool_colored_silver");
		ADD_ICON(14,	2,	L"nether_wart_stage_0");
		ADD_ICON(14,	3,	L"nether_wart_stage_1");
		ADD_ICON(14,	4,	L"nether_wart_stage_2");
		ADD_ICON(14,	5,	L"sandstone_carved");
		ADD_ICON(14,	6,	L"sandstone_smooth");
		ADD_ICON(14,	7,	L"anvil_top");
		ADD_ICON(14,	8,	L"anvil_top_damaged_2");
		ADD_ICON(14,	9,	L"quartz_block_chiseled");
		ADD_ICON(14,	10,	L"quartz_block_lines");
		ADD_ICON(14,	11,	L"quartz_block_side");
		ADD_ICON(14,	12,	L"hopper_inside");
		ADD_ICON(14,	13,	L"lava");
		ADD_ICON_SIZE(14,14,L"lava_flow",2,2);

		ADD_ICON(15,	0,	L"destroy_0");
		ADD_ICON(15,	1,	L"destroy_1");
		ADD_ICON(15,	2,	L"destroy_2");
		ADD_ICON(15,	3,	L"destroy_3");
		ADD_ICON(15,	4,	L"destroy_4");
		ADD_ICON(15,	5,	L"destroy_5");
		ADD_ICON(15,	6,	L"destroy_6");
		ADD_ICON(15,	7,	L"destroy_7");
		ADD_ICON(15,	8,	L"destroy_8");
		ADD_ICON(15,	9,	L"destroy_9");
		ADD_ICON(15,	10,	L"hay_block_side");
		ADD_ICON(15,	11,	L"quartz_block_bottom");
		ADD_ICON(15,	12,	L"hopper_top");
		ADD_ICON(15,	13,	L"hay_block_top");

		ADD_ICON(16,	0,	L"coal_block");
		ADD_ICON(16,	1,	L"hardened_clay");
		ADD_ICON(16,	2,	L"noteblock");

		ADD_ICON(16, 3, L"stone_andesite");
		ADD_ICON(16, 4, L"stone_andesite_smooth");
		ADD_ICON(16, 5, L"stone_diorite");
		ADD_ICON(16, 6, L"stone_diorite_smooth");
		ADD_ICON(16, 7, L"stone_granite");
		ADD_ICON(16, 8, L"stone_granite_smooth");

		ADD_ICON(16,	9,	L"potatoes_stage_0");
		ADD_ICON(16,	10,	L"potatoes_stage_1");
		ADD_ICON(16,	11,	L"potatoes_stage_2");
		ADD_ICON(16,	12,	L"potatoes_stage_3");
		ADD_ICON(16,	13,	L"log_spruce_top");
		ADD_ICON(16,	14,	L"log_jungle_top");
		ADD_ICON(16,	15,	L"log_birch_top");

		ADD_ICON(17,	0,	L"hardened_clay_stained_black");
		ADD_ICON(17,	1,	L"hardened_clay_stained_blue");
		ADD_ICON(17,	2,	L"hardened_clay_stained_brown");
		ADD_ICON(17,	3,	L"hardened_clay_stained_cyan");
		ADD_ICON(17,	4,	L"hardened_clay_stained_gray");
		ADD_ICON(17,	5,	L"hardened_clay_stained_green");
		ADD_ICON(17,	6,	L"hardened_clay_stained_light_blue");
		ADD_ICON(17,	7,	L"hardened_clay_stained_lime");
		ADD_ICON(17,	8,	L"hardened_clay_stained_magenta");
		ADD_ICON(17,	9,	L"hardened_clay_stained_orange");
		ADD_ICON(17,	10,	L"hardened_clay_stained_pink");
		ADD_ICON(17,	11,	L"hardened_clay_stained_purple");
		ADD_ICON(17,	12,	L"hardened_clay_stained_red");
		ADD_ICON(17,	13,	L"hardened_clay_stained_silver");
		ADD_ICON(17,	14,	L"hardened_clay_stained_white");
		ADD_ICON(17,	15,	L"hardened_clay_stained_yellow");

		ADD_ICON(18,	0,	L"glass_black");
		ADD_ICON(18,	1,	L"glass_blue");
		ADD_ICON(18,	2,	L"glass_brown");
		ADD_ICON(18,	3,	L"glass_cyan");
		ADD_ICON(18,	4,	L"glass_gray");
		ADD_ICON(18,	5,	L"glass_green");
		ADD_ICON(18,	6,	L"glass_light_blue");
		ADD_ICON(18,	7,	L"glass_lime");
		ADD_ICON(18,	8,	L"glass_magenta");
		ADD_ICON(18,	9,	L"glass_orange");
		ADD_ICON(18,	10,	L"glass_pink");
		ADD_ICON(18,	11,	L"glass_purple");
		ADD_ICON(18,	12,	L"glass_red");
		ADD_ICON(18,	13,	L"glass_silver");
		ADD_ICON(18,	14,	L"glass_white");
		ADD_ICON(18,	15,	L"glass_yellow");

		ADD_ICON(19,	0,	L"glass_pane_top_black");
		ADD_ICON(19,	1,	L"glass_pane_top_blue");
		ADD_ICON(19,	2,	L"glass_pane_top_brown");
		ADD_ICON(19,	3,	L"glass_pane_top_cyan");
		ADD_ICON(19,	4,	L"glass_pane_top_gray");
		ADD_ICON(19,	5,	L"glass_pane_top_green");
		ADD_ICON(19,	6,	L"glass_pane_top_light_blue");
		ADD_ICON(19,	7,	L"glass_pane_top_lime");
		ADD_ICON(19,	8,	L"glass_pane_top_magenta");
		ADD_ICON(19,	9,	L"glass_pane_top_orange");
		ADD_ICON(19,	10,	L"glass_pane_top_pink");
		ADD_ICON(19,	11,	L"glass_pane_top_purple");
		ADD_ICON(19,	12,	L"glass_pane_top_red");
		ADD_ICON(19,	13,	L"glass_pane_top_silver");
		ADD_ICON(19,	14,	L"glass_pane_top_white");
		ADD_ICON(19,	15,	L"glass_pane_top_yellow");

		
		ADD_ICON(20, 5, L"flower_tulip_orange");

		ADD_ICON(20, 8, L"log_acacia");
		ADD_ICON(20, 9, L"log_acacia_top");
		ADD_ICON(20, 10, L"planks_acacia");
		ADD_ICON(20, 11, L"leaves_acacia");
		ADD_ICON(20, 12, L"leaves_acacia_opaque");
		ADD_ICON(20, 14, L"red_sand");
		ADD_ICON(20, 15, L"red_sandstone_top");

		ADD_ICON(21, 5, L"flower_tulip_pink");
		

		ADD_ICON(21, 8, L"log_dark");
		ADD_ICON(21, 9, L"log_dark_top");
		ADD_ICON(21, 10, L"planks_dark");
		ADD_ICON(21, 11, L"leaves_dark_oak");
		ADD_ICON(21, 12, L"leaves_dark_oak_opaque");

		ADD_ICON(21, 14, L"red_sandstone_bottom");
		ADD_ICON(21, 15, L"red_sandstone_normal");

		ADD_ICON(22, 0, L"flower_allium");
		ADD_ICON(22, 1, L"flower_blue_orchid");
		ADD_ICON(22, 2, L"flower_houstonia");
		ADD_ICON(22, 3, L"flower_oxeye_daisy");
		ADD_ICON(22, 4, L"flower_tulip_red");
		ADD_ICON(22, 5, L"flower_tulip_white");
		ADD_ICON(22, 6, L"sapling_acacia");
		ADD_ICON(22, 7, L"sapling_dark_oak");

		ADD_ICON(22, 8, L"coarse_dirt");
		ADD_ICON(22, 9, L"dirt_podzol_side");
		ADD_ICON(22, 10, L"dirt_podzol_top");

		ADD_ICON(22, 14, L"red_sandstone_carved");
		ADD_ICON(22, 15, L"red_sandstone_smooth");
		

		ADD_ICON(23, 0, L"acacia_door_upper");
		ADD_ICON(23, 1, L"birch_door_upper");
		ADD_ICON(23, 2, L"dark_oak_door_upper");
		ADD_ICON(23, 3, L"jungle_door_upper");
		ADD_ICON(23, 4, L"spruce_door_upper");
		ADD_ICON(23, 13, L"sea_lantern");
		ADD_ICON(22, 13, L"prismarine");
		ADD_ICON(21, 13, L"prismarine_dark");
		ADD_ICON(20, 13, L"prismarine_bricks");

		ADD_ICON(23, 11, L"barrier");
		ADD_ICON(23, 12, L"packed_ice");
		ADD_ICON(23, 14, L"inverted_daylight_detector");
		ADD_ICON(23, 15, L"iron_trapdoor");
		// neoLegacy - trapdoors for the other wood types (free cells in the last terrain rows)
		ADD_ICON(30, 0, L"spruce_trapdoor");
		ADD_ICON(30, 1, L"birch_trapdoor");
		ADD_ICON(30, 2, L"jungle_trapdoor");
		ADD_ICON(30, 3, L"acacia_trapdoor");
		ADD_ICON(30, 4, L"dark_oak_trapdoor");
        // neoLegacy Arcade Machines: row 30 columns 5-8 are free in the 32-row atlas.
        ADD_ICON(30, 5, L"game_front_off");
        ADD_ICON(30, 6, L"gameMS_front_on");
        ADD_ICON(30, 7, L"gameFC_front_on");
        ADD_ICON(30, 8, L"gameCM_front_on");

		ADD_ICON(24, 0, L"acacia_door_lower");
		ADD_ICON(24, 1, L"birch_door_lower");
		ADD_ICON(24, 2, L"dark_oak_door_lower");
		ADD_ICON(24, 3, L"jungle_door_lower");
		ADD_ICON(24, 4, L"spruce_door_lower");

		ADD_ICON(24, 12, L"frosted_ice_0");
		ADD_ICON(24, 13, L"frosted_ice_1");
		ADD_ICON(24, 14, L"frosted_ice_2");
		ADD_ICON(24, 15, L"frosted_ice_3");

		ADD_ICON(23, 9,  L"grass_path_side");
		ADD_ICON(23, 10,  L"grass_path_top");
		ADD_ICON(24, 9,  L"magma");
		ADD_ICON(24, 10, L"nether_wart_block");

		ADD_ICON(23, 8,  L"end_bricks");
		ADD_ICON(26, 1,  L"bone_block_top");
		ADD_ICON(26, 0,  L"bone_block_side");

		ADD_ICON(25, 0,  L"beetroots_stage_0");
		ADD_ICON(25, 1,  L"beetroots_stage_1");
		ADD_ICON(25, 2,  L"beetroots_stage_2");
		ADD_ICON(25, 3,  L"beetroots_stage_3");
		// neoLegacy - Copper Age (Phase 1)
		ADD_ICON(25, 4,  L"copper_ore");
		ADD_ICON(25, 5,  L"raw_copper_block");
		ADD_ICON(24, 11, L"red_nether_brick");

		ADD_ICON(21, 1, L"tallgrass2_tall_grass_lower");
		ADD_ICON(20, 1, L"tallgrass2_tall_grass_upper");
		ADD_ICON(21, 0, L"tallgrass2_large_fern_lower");
		ADD_ICON(20, 0, L"tallgrass2_large_fern_upper");
		ADD_ICON(21, 2, L"tallgrass2_peony_lower");
		ADD_ICON(20, 2, L"tallgrass2_peony_upper");
		ADD_ICON(21, 3, L"tallgrass2_rose_bush_lower");
		ADD_ICON(20, 3, L"tallgrass2_rose_bush_upper");
		ADD_ICON(21, 4, L"tallgrass2_lilac_lower");
		ADD_ICON(20, 4, L"tallgrass2_lilac_upper");
		ADD_ICON(21, 6, L"tallgrass2_sunflower_lower");
		ADD_ICON(20, 6, L"tallgrass2_sunflower_upper");
		ADD_ICON(21, 7, L"tallgrass2_sunflower_head_front"); // dont ask me why these are flipped
		ADD_ICON(20, 7, L"tallgrass2_sunflower_head_back"); // probably something to do with my slop code - Fireblade
	    ADD_ICON(26, 4, L"calcite");
	    ADD_ICON(26, 5, L"blackstone");
	    ADD_ICON(26, 6, L"gilded_blackstone");
	    ADD_ICON(26, 7, L"polished_blackstone");
	    ADD_ICON(26, 8, L"polished_blackstone_bricks");
	    ADD_ICON(26, 9, L"chiseled_polished_blackstone");
	    ADD_ICON(26, 10, L"cracked_polished_blackstone_bricks");

	    ADD_ICON(27, 0,  L"lucky_block");
	    ADD_ICON(27, 1,  L"grindstone_pivot");
	    ADD_ICON(27, 2,  L"grindstone_side");
	    ADD_ICON(27, 3,  L"grindstone_round");
	    ADD_ICON(59, 0,  L"imbuing_table_top");
	    ADD_ICON(59, 1,  L"imbuing_table_front");
	    ADD_ICON(59, 2,  L"imbuing_table_side");
	    ADD_ICON(59, 3,  L"imbuing_table_bottom");
    ADD_ICON(59, 4,  L"magic_fire_0");	// neoLegacy - Magic Fire (animated strip in textures/blocks)
    ADD_ICON(59, 5,  L"magic_fire_1");
	    ADD_ICON(21, 8, L"dark_oak_log");
	    ADD_ICON(27, 4,  L"observer_top");
	    ADD_ICON(27, 5,  L"observer_side");
	    ADD_ICON(27, 6,  L"observer_front");
	    ADD_ICON(27, 7,  L"observer_back");
	    ADD_ICON(27, 8,  L"observer_back_on");
	    ADD_ICON(27, 9,  L"drill_face");
	    ADD_ICON(27, 10, L"crusher_top");
	    ADD_ICON(27, 11, L"crusher_bottom");

	    ADD_ICON(28, 0,  L"concrete_white");
	    ADD_ICON(28, 1,  L"concrete_yellow");
	    ADD_ICON(28, 2,  L"concrete_red");
	    ADD_ICON(28, 3,  L"concrete_purple");
	    ADD_ICON(28, 4,  L"concrete_pink");
	    ADD_ICON(28, 5,  L"concrete_orange");
	    ADD_ICON(28, 6,  L"concrete_magenta");
	    ADD_ICON(28, 7,  L"concrete_lime");
	    ADD_ICON(28, 8,  L"concrete_green");
	    ADD_ICON(28, 9,  L"concrete_gray");
	    ADD_ICON(28, 10,  L"concrete_cyan");
	    ADD_ICON(28, 11,  L"concrete_brown");
	    ADD_ICON(28, 12,  L"concrete_blue");
	    ADD_ICON(28, 13,  L"concrete_black");
	    ADD_ICON(28, 14,  L"concrete_light_blue");
	    ADD_ICON(28, 15,  L"concrete_silver");

	    ADD_ICON(29, 0,  L"concrete_powder_white");
	    ADD_ICON(29, 1,  L"concrete_powder_yellow");
	    ADD_ICON(29, 2,  L"concrete_powder_red");
	    ADD_ICON(29, 3,  L"concrete_powder_purple");
	    ADD_ICON(29, 4,  L"concrete_powder_pink");
	    ADD_ICON(29, 5,  L"concrete_powder_orange");
	    ADD_ICON(29, 6,  L"concrete_powder_magenta");
	    ADD_ICON(29, 7,  L"concrete_powder_lime");
	    ADD_ICON(29, 8,  L"concrete_powder_green");
	    ADD_ICON(29, 9,  L"concrete_powder_gray");
	    ADD_ICON(29, 10,  L"concrete_powder_cyan");
	    ADD_ICON(29, 11,  L"concrete_powder_brown");
	    ADD_ICON(29, 12,  L"concrete_powder_blue");
	    ADD_ICON(29, 13,  L"concrete_powder_black");
	    ADD_ICON(29, 14,  L"concrete_powder_light_blue");
	    ADD_ICON(29, 15,  L"concrete_powder_silver");

		// neoLegacy - Bamboo (textures from Bamboo.zip; the stripped_* ones were generated from the block/planks art)
		ADD_ICON(27, 12, L"bamboo_block");
		ADD_ICON(27, 13, L"bamboo_block_top");
		ADD_ICON(27, 14, L"stripped_bamboo_block");
		ADD_ICON(27, 15, L"stripped_bamboo_block_top");
		ADD_ICON(30, 9,  L"planks_bamboo");
		ADD_ICON(30, 10, L"planks_mosaic");
		ADD_ICON(30, 11, L"bamboo_stalk");
		ADD_ICON(30, 12, L"bamboo_small_leaves");
		ADD_ICON(30, 13, L"bamboo_large_leaves");
		ADD_ICON(30, 14, L"bamboo_singleleaf");
		ADD_ICON(30, 15, L"bamboo_stage0");
		ADD_ICON(31, 0,  L"bamboo_trapdoor");
		ADD_ICON(31, 1,  L"bamboo_door_upper");
		ADD_ICON(31, 2,  L"bamboo_door_lower");
		// neoLegacy - stripped logs (terrain.png row 31, cols 3-14). Side texture first, then the end-grain "_top" texture.
		ADD_ICON(31, 3,  L"stripped_oak_log");
		ADD_ICON(31, 4,  L"stripped_oak_log_top");
		ADD_ICON(31, 5,  L"stripped_spruce_log");
		ADD_ICON(31, 6,  L"stripped_spruce_log_top");
		ADD_ICON(31, 7,  L"stripped_birch_log");
		ADD_ICON(31, 8,  L"stripped_birch_log_top");
		ADD_ICON(31, 9,  L"stripped_jungle_log");
		ADD_ICON(31, 10, L"stripped_jungle_log_top");
		ADD_ICON(31, 11, L"stripped_acacia_log");
		ADD_ICON(31, 12, L"stripped_acacia_log_top");
		ADD_ICON(31, 13, L"stripped_dark_oak_log");
		ADD_ICON(31, 14, L"stripped_dark_oak_log_top");
		// neoLegacy - Jelly Block (terrain.png row 31, col 15)
		ADD_ICON(31, 15, L"jelly_block");

		// neoLegacy - rows 60-62: glazed terracotta, then shulker box tops and sides (Java colour order)
		ADD_ICON(60, 0, L"glazed_terracotta_white");
		ADD_ICON(60, 1, L"glazed_terracotta_orange");
		ADD_ICON(60, 2, L"glazed_terracotta_magenta");
		ADD_ICON(60, 3, L"glazed_terracotta_light_blue");
		ADD_ICON(60, 4, L"glazed_terracotta_yellow");
		ADD_ICON(60, 5, L"glazed_terracotta_lime");
		ADD_ICON(60, 6, L"glazed_terracotta_pink");
		ADD_ICON(60, 7, L"glazed_terracotta_gray");
		ADD_ICON(60, 8, L"glazed_terracotta_silver");
		ADD_ICON(60, 9, L"glazed_terracotta_cyan");
		ADD_ICON(60, 10, L"glazed_terracotta_purple");
		ADD_ICON(60, 11, L"glazed_terracotta_blue");
		ADD_ICON(60, 12, L"glazed_terracotta_brown");
		ADD_ICON(60, 13, L"glazed_terracotta_green");
		ADD_ICON(60, 14, L"glazed_terracotta_red");
		ADD_ICON(60, 15, L"glazed_terracotta_black");
		ADD_ICON(61, 0, L"shulker_top_white");
		ADD_ICON(61, 1, L"shulker_top_orange");
		ADD_ICON(61, 2, L"shulker_top_magenta");
		ADD_ICON(61, 3, L"shulker_top_light_blue");
		ADD_ICON(61, 4, L"shulker_top_yellow");
		ADD_ICON(61, 5, L"shulker_top_lime");
		ADD_ICON(61, 6, L"shulker_top_pink");
		ADD_ICON(61, 7, L"shulker_top_gray");
		ADD_ICON(61, 8, L"shulker_top_silver");
		ADD_ICON(61, 9, L"shulker_top_cyan");
		ADD_ICON(61, 10, L"shulker_top_purple");
		ADD_ICON(61, 11, L"shulker_top_blue");
		ADD_ICON(61, 12, L"shulker_top_brown");
		ADD_ICON(61, 13, L"shulker_top_green");
		ADD_ICON(61, 14, L"shulker_top_red");
		ADD_ICON(61, 15, L"shulker_top_black");
		ADD_ICON(62, 0, L"shulker_side_white");
		ADD_ICON(62, 1, L"shulker_side_orange");
		ADD_ICON(62, 2, L"shulker_side_magenta");
		ADD_ICON(62, 3, L"shulker_side_light_blue");
		ADD_ICON(62, 4, L"shulker_side_yellow");
		ADD_ICON(62, 5, L"shulker_side_lime");
		ADD_ICON(62, 6, L"shulker_side_pink");
		ADD_ICON(62, 7, L"shulker_side_gray");
		ADD_ICON(62, 8, L"shulker_side_silver");
		ADD_ICON(62, 9, L"shulker_side_cyan");
		ADD_ICON(62, 10, L"shulker_side_purple");
		ADD_ICON(62, 11, L"shulker_side_blue");
		ADD_ICON(62, 12, L"shulker_side_brown");
		ADD_ICON(62, 13, L"shulker_side_green");
		ADD_ICON(62, 14, L"shulker_side_red");
		ADD_ICON(62, 15, L"shulker_side_black");

		// =================================================================
		// neoLegacy - Copper Age (Phase 3). Copper + rose-gold block icons.
		// These live in the EXTENDED rows 32-36 of terrain.png (16x64 =
		// 1024 cells; see the vertRatio 1/64 change above and the stitch()
		// padding for old 256x512 packs). Rows 0-31 are unchanged.
		// Waxed states reuse the unwaxed texture, so only the 4 unwaxed
		// oxidation states are registered per block. 67 cells total.
		// Row 32: copper block family (block, cut, chiseled, grate).
		ADD_ICON(32, 0,  L"copper_block")
		ADD_ICON(32, 1,  L"exposed_copper_block")
		ADD_ICON(32, 2,  L"weathered_copper_block")
		ADD_ICON(32, 3,  L"oxidized_copper_block")
		ADD_ICON(32, 4,  L"cut_copper")
		ADD_ICON(32, 5,  L"exposed_cut_copper")
		ADD_ICON(32, 6,  L"weathered_cut_copper")
		ADD_ICON(32, 7,  L"oxidized_cut_copper")
		ADD_ICON(32, 8,  L"chiseled_copper")
		ADD_ICON(32, 9,  L"exposed_chiseled_copper")
		ADD_ICON(32, 10, L"weathered_chiseled_copper")
		ADD_ICON(32, 11, L"oxidized_chiseled_copper")
		ADD_ICON(32, 12, L"copper_grate")
		ADD_ICON(32, 13, L"exposed_copper_grate")
		ADD_ICON(32, 14, L"weathered_copper_grate")
		ADD_ICON(32, 15, L"oxidized_copper_grate")
		// Row 33: copper bulb (off + lit per state) and copper door (top/bottom).
		ADD_ICON(33, 0,  L"copper_bulb")
		ADD_ICON(33, 1,  L"copper_bulb_lit")
		ADD_ICON(33, 2,  L"exposed_copper_bulb")
		ADD_ICON(33, 3,  L"exposed_copper_bulb_lit")
		ADD_ICON(33, 4,  L"weathered_copper_bulb")
		ADD_ICON(33, 5,  L"weathered_copper_bulb_lit")
		ADD_ICON(33, 6,  L"oxidized_copper_bulb")
		ADD_ICON(33, 7,  L"oxidized_copper_bulb_lit")
		ADD_ICON(33, 8,  L"copper_door_upper")
		ADD_ICON(33, 9,  L"copper_door_lower")
		ADD_ICON(33, 10, L"exposed_copper_door_upper")
		ADD_ICON(33, 11, L"exposed_copper_door_lower")
		ADD_ICON(33, 12, L"weathered_copper_door_upper")
		ADD_ICON(33, 13, L"weathered_copper_door_lower")
		ADD_ICON(33, 14, L"oxidized_copper_door_upper")
		ADD_ICON(33, 15, L"oxidized_copper_door_lower")
		// Row 34: copper trapdoor, chain, bars, lantern (per state).
		ADD_ICON(34, 0,  L"copper_trapdoor")
		ADD_ICON(34, 1,  L"exposed_copper_trapdoor")
		ADD_ICON(34, 2,  L"weathered_copper_trapdoor")
		ADD_ICON(34, 3,  L"oxidized_copper_trapdoor")
		ADD_ICON(34, 4,  L"copper_chain")
		ADD_ICON(34, 5,  L"exposed_copper_chain")
		ADD_ICON(34, 6,  L"weathered_copper_chain")
		ADD_ICON(34, 7,  L"oxidized_copper_chain")
		ADD_ICON(34, 8,  L"copper_bars")
		ADD_ICON(34, 9,  L"exposed_copper_bars")
		ADD_ICON(34, 10, L"weathered_copper_bars")
		ADD_ICON(34, 11, L"oxidized_copper_bars")
		ADD_ICON(34, 12, L"copper_lantern")
		ADD_ICON(34, 13, L"exposed_copper_lantern")
		ADD_ICON(34, 14, L"weathered_copper_lantern")
		ADD_ICON(34, 15, L"oxidized_copper_lantern")
		// Row 35: copper torch, lightning rod (per state), shelves (per wood),
		// rose-gold block, raw rose-gold block, rose-gold door (top/bottom).
		ADD_ICON(35, 0,  L"copper_torch")
		ADD_ICON(35, 1,  L"lightning_rod")
		ADD_ICON(35, 2,  L"exposed_lightning_rod")
		ADD_ICON(35, 3,  L"weathered_lightning_rod")
		ADD_ICON(35, 4,  L"oxidized_lightning_rod")
		ADD_ICON(35, 5,  L"oak_shelf")
		ADD_ICON(35, 6,  L"spruce_shelf")
		ADD_ICON(35, 7,  L"birch_shelf")
		ADD_ICON(35, 8,  L"jungle_shelf")
		ADD_ICON(35, 9,  L"acacia_shelf")
		ADD_ICON(35, 10, L"dark_oak_shelf")
		ADD_ICON(35, 11, L"bamboo_shelf")
		ADD_ICON(35, 12, L"rose_gold_block")
		ADD_ICON(35, 13, L"raw_rose_gold_block")
		ADD_ICON(35, 14, L"rose_gold_door_upper")
		ADD_ICON(35, 15, L"rose_gold_door_lower")
		// Row 36: rose-gold trapdoor, copper chest (inventory icon), golem statue.
		ADD_ICON(36, 0,  L"rose_gold_trapdoor")
		ADD_ICON(36, 1,  L"copper_chest")
		ADD_ICON(36, 2,  L"copper_golem_statue")
		// NOTE (Nov 20 crash fix #6): the statue's 3 oxidized variants
		// were never added to the atlas table, but
		// CopperGolemStatueBlock::registerIcons loops all 4 oxidation
		// prefixes — registerIcon DEBUG_BREAKs (int3, 0x80000003) on the
		// first missing name (exposed_copper_golem_statue), right after
		// Rose in the stitch Tile loop (tile 2320). Row 36 cols 3-5.
		ADD_ICON(36, 3,  L"exposed_copper_golem_statue")
		ADD_ICON(36, 4,  L"weathered_copper_golem_statue")
		ADD_ICON(36, 5,  L"oxidized_copper_golem_statue")
		// Row 36 (cols 6-12): shelf back panels (per wood) -- the top-right
		// quadrant of each wood's Java shelf texture. The multi-cuboid shelf
		// model (SHAPE_SHELF) samples the back panel and the board tops /
		// undersides from these; the front cells (row 35, cols 5-11) are the
		// top-left quadrant.
		ADD_ICON(36, 6,  L"oak_shelf_back")
		ADD_ICON(36, 7,  L"spruce_shelf_back")
		ADD_ICON(36, 8,  L"birch_shelf_back")
		ADD_ICON(36, 9,  L"jungle_shelf_back")
		ADD_ICON(36, 10, L"acacia_shelf_back")
		ADD_ICON(36, 11, L"dark_oak_shelf_back")
		ADD_ICON(36, 12, L"bamboo_shelf_back")
		// neoLegacy - Bone Torch + Super Gel Block textures (2026-12-02).
		// Bone torch art from the mob_additions jar (block texture);
		// Super Gel art from "Super Gel Block.png" in the Additions folder.
		ADD_ICON(36, 13, L"bone_torch")
		ADD_ICON(36, 14, L"super_gel_block")
		// Row 37 (cols 0-6): powered shelf fronts (per wood) — Java 1.21.9
		// powered mode (Phase 7). Same 16x16 layout as the front icons
		// (row 35, cols 5-11); the divider bars are recolored redstone-red.
		// ShelfTile::getFrontIcon selects these when data bit 3 is set.
		// Art is in terrain.png row 37, cols 0-6 (both copies).
		ADD_ICON(37, 0,  L"oak_shelf_powered")
		ADD_ICON(37, 1,  L"spruce_shelf_powered")
		ADD_ICON(37, 2,  L"birch_shelf_powered")
		ADD_ICON(37, 3,  L"jungle_shelf_powered")
		ADD_ICON(37, 4,  L"acacia_shelf_powered")
		ADD_ICON(37, 5,  L"dark_oak_shelf_powered")
		ADD_ICON(37, 6,  L"bamboo_shelf_powered")
		// neoLegacy - Iron additions (2026-11-22): iron chain + iron
		// lantern, terrain row 38 (row 37 cols 0-6 are the staged powered
		// shelf fronts from staging-shelf-java, still unpushed; rows 37-38
		// were verified empty at head). The iron chain cell carries the
		// Java art shifted +5 px in x, exactly like the copper chain cells
		// (row 34, cols 4-7) -- see FIX-NOTES.md. The iron lantern cell is
		// Java lantern frame 0, unshifted, like the copper lantern cells.
		ADD_ICON(38, 0,  L"iron_chain")
		ADD_ICON(38, 1,  L"iron_lantern")
		// neoLegacy - TU46 End (2026-11-23, UNCOMPILED): End tile icons,
		// terrain row 38 cols 2-8 -- the next free cells after the iron
		// chain + lantern (row 38 cols 0-1). Row 37 cols 0-6 are the
		// powered shelf fronts (NOT free -- the "row 37 free" note in
		// FIX-NOTES §6.6 is stale); row 37 cols 7-15, row 38 cols 2-15
		// and rows 39-40 were verified free in BOTH terrain atlases at
		// head e3e11b78 (see WS-NOTES.md). Sprites are spliced from
		// upstream TitleUpdate/res/terrain.png (see BINARY_LIST.md).
		ADD_ICON(38, 2,  L"purpur_block")
		ADD_ICON(38, 3,  L"purpur_pillar")
		ADD_ICON(38, 4,  L"purpur_pillar_top")
		ADD_ICON(38, 5,  L"end_rod")
		ADD_ICON(38, 6,  L"chorus_flower")
		ADD_ICON(38, 7,  L"chorus_flower_dead")
		ADD_ICON(38, 8,  L"chorus_flower_plant")
		// neoLegacy - Amethyst Geodes (2026-11-26): terrain atlas row 39.
		ADD_ICON(39, 0,  L"smooth_basalt")
		ADD_ICON(39, 1,  L"basalt_side")
		ADD_ICON(39, 2,  L"basalt_top")
		ADD_ICON(39, 3,  L"budding_amethyst")
		ADD_ICON(39, 4,  L"amethyst_block")
		ADD_ICON(39, 5,  L"small_amethyst_bud")
		ADD_ICON(39, 6,  L"medium_amethyst_bud")
		ADD_ICON(39, 7,  L"large_amethyst_bud")
		ADD_ICON(39, 8,  L"amethyst_cluster")
		ADD_ICON(39, 9,  L"amethyst_bricks")
		ADD_ICON(39, 10, L"amethyst_crystal_block")
		ADD_ICON(39, 11, L"amethyst_crystal_lamp")

		// neoLegacy - Netherite tier (2026-11-26): terrain row 40 (was entirely free).
		ADD_ICON(40, 0, L"ancient_debris_side")
		ADD_ICON(40, 1, L"ancient_debris_top")
		// HellFire's temple materials; six More Nether Bricks variants plus Soul Lantern and phase anchors.
		ADD_ICON(41, 0, L"crimson_nether_bricks")
		ADD_ICON(41, 1, L"cracked_crimson_nether_bricks")
		ADD_ICON(41, 2, L"chiseled_crimson_nether_bricks")
		ADD_ICON(41, 3, L"warped_nether_bricks")
		ADD_ICON(41, 4, L"cracked_warped_nether_bricks")
		ADD_ICON(41, 5, L"chiseled_warped_nether_bricks")
		ADD_ICON(41, 6, L"soul_fire_lantern")
		ADD_ICON(41, 7, L"hellfire_anchor")
		ADD_ICON(41, 8, L"pyreheart_altar")
		ADD_ICON(41, 9, L"soul_anchor")

		// neoLegacy - Connected glass CTM tiles (Dec 4): the 16 edge-mask
		// tiles from the Clean Connected Glass pack (OptiFine method=ctm
		// reduced to one tile per way neighbours can connect). Row 42,
		// col = mask (top=8, bottom=4, left=2, right=1). GlassTile picks
		// one per face from the neighbours so touching glass reads as one sheet.
		ADD_ICON(42,		0,	L"glass_ctm_0");
		ADD_ICON(42,		1,	L"glass_ctm_1");
		ADD_ICON(42,		2,	L"glass_ctm_2");
		ADD_ICON(42,		3,	L"glass_ctm_3");
		ADD_ICON(42,		4,	L"glass_ctm_4");
		ADD_ICON(42,		5,	L"glass_ctm_5");
		ADD_ICON(42,		6,	L"glass_ctm_6");
		ADD_ICON(42,		7,	L"glass_ctm_7");
		ADD_ICON(42,		8,	L"glass_ctm_8");
		ADD_ICON(42,		9,	L"glass_ctm_9");
		ADD_ICON(42,		10,	L"glass_ctm_10");
		ADD_ICON(42,		11,	L"glass_ctm_11");
		ADD_ICON(42,		12,	L"glass_ctm_12");
		ADD_ICON(42,		13,	L"glass_ctm_13");
		ADD_ICON(42,		14,	L"glass_ctm_14");
		ADD_ICON(42,		15,	L"glass_ctm_15");
		ADD_ICON(43,		0,	L"glass_ctm_black_0");
		ADD_ICON(43,		1,	L"glass_ctm_black_1");
		ADD_ICON(43,		2,	L"glass_ctm_black_2");
		ADD_ICON(43,		3,	L"glass_ctm_black_3");
		ADD_ICON(43,		4,	L"glass_ctm_black_4");
		ADD_ICON(43,		5,	L"glass_ctm_black_5");
		ADD_ICON(43,		6,	L"glass_ctm_black_6");
		ADD_ICON(43,		7,	L"glass_ctm_black_7");
		ADD_ICON(43,		8,	L"glass_ctm_black_8");
		ADD_ICON(43,		9,	L"glass_ctm_black_9");
		ADD_ICON(43,		10,	L"glass_ctm_black_10");
		ADD_ICON(43,		11,	L"glass_ctm_black_11");
		ADD_ICON(43,		12,	L"glass_ctm_black_12");
		ADD_ICON(43,		13,	L"glass_ctm_black_13");
		ADD_ICON(43,		14,	L"glass_ctm_black_14");
		ADD_ICON(43,		15,	L"glass_ctm_black_15");
		// neoLegacy - Connected stained glass, black (COLOR_TEXTURES[0]): terrain row 43, col = edge mask.
		ADD_ICON(44,		0,	L"glass_ctm_red_0");
		ADD_ICON(44,		1,	L"glass_ctm_red_1");
		ADD_ICON(44,		2,	L"glass_ctm_red_2");
		ADD_ICON(44,		3,	L"glass_ctm_red_3");
		ADD_ICON(44,		4,	L"glass_ctm_red_4");
		ADD_ICON(44,		5,	L"glass_ctm_red_5");
		ADD_ICON(44,		6,	L"glass_ctm_red_6");
		ADD_ICON(44,		7,	L"glass_ctm_red_7");
		ADD_ICON(44,		8,	L"glass_ctm_red_8");
		ADD_ICON(44,		9,	L"glass_ctm_red_9");
		ADD_ICON(44,		10,	L"glass_ctm_red_10");
		ADD_ICON(44,		11,	L"glass_ctm_red_11");
		ADD_ICON(44,		12,	L"glass_ctm_red_12");
		ADD_ICON(44,		13,	L"glass_ctm_red_13");
		ADD_ICON(44,		14,	L"glass_ctm_red_14");
		ADD_ICON(44,		15,	L"glass_ctm_red_15");
		// neoLegacy - Connected stained glass, red (COLOR_TEXTURES[1]): terrain row 44, col = edge mask.
		ADD_ICON(45,		0,	L"glass_ctm_green_0");
		ADD_ICON(45,		1,	L"glass_ctm_green_1");
		ADD_ICON(45,		2,	L"glass_ctm_green_2");
		ADD_ICON(45,		3,	L"glass_ctm_green_3");
		ADD_ICON(45,		4,	L"glass_ctm_green_4");
		ADD_ICON(45,		5,	L"glass_ctm_green_5");
		ADD_ICON(45,		6,	L"glass_ctm_green_6");
		ADD_ICON(45,		7,	L"glass_ctm_green_7");
		ADD_ICON(45,		8,	L"glass_ctm_green_8");
		ADD_ICON(45,		9,	L"glass_ctm_green_9");
		ADD_ICON(45,		10,	L"glass_ctm_green_10");
		ADD_ICON(45,		11,	L"glass_ctm_green_11");
		ADD_ICON(45,		12,	L"glass_ctm_green_12");
		ADD_ICON(45,		13,	L"glass_ctm_green_13");
		ADD_ICON(45,		14,	L"glass_ctm_green_14");
		ADD_ICON(45,		15,	L"glass_ctm_green_15");
		// neoLegacy - Connected stained glass, green (COLOR_TEXTURES[2]): terrain row 45, col = edge mask.
		ADD_ICON(46,		0,	L"glass_ctm_brown_0");
		ADD_ICON(46,		1,	L"glass_ctm_brown_1");
		ADD_ICON(46,		2,	L"glass_ctm_brown_2");
		ADD_ICON(46,		3,	L"glass_ctm_brown_3");
		ADD_ICON(46,		4,	L"glass_ctm_brown_4");
		ADD_ICON(46,		5,	L"glass_ctm_brown_5");
		ADD_ICON(46,		6,	L"glass_ctm_brown_6");
		ADD_ICON(46,		7,	L"glass_ctm_brown_7");
		ADD_ICON(46,		8,	L"glass_ctm_brown_8");
		ADD_ICON(46,		9,	L"glass_ctm_brown_9");
		ADD_ICON(46,		10,	L"glass_ctm_brown_10");
		ADD_ICON(46,		11,	L"glass_ctm_brown_11");
		ADD_ICON(46,		12,	L"glass_ctm_brown_12");
		ADD_ICON(46,		13,	L"glass_ctm_brown_13");
		ADD_ICON(46,		14,	L"glass_ctm_brown_14");
		ADD_ICON(46,		15,	L"glass_ctm_brown_15");
		// neoLegacy - Connected stained glass, brown (COLOR_TEXTURES[3]): terrain row 46, col = edge mask.
		ADD_ICON(47,		0,	L"glass_ctm_blue_0");
		ADD_ICON(47,		1,	L"glass_ctm_blue_1");
		ADD_ICON(47,		2,	L"glass_ctm_blue_2");
		ADD_ICON(47,		3,	L"glass_ctm_blue_3");
		ADD_ICON(47,		4,	L"glass_ctm_blue_4");
		ADD_ICON(47,		5,	L"glass_ctm_blue_5");
		ADD_ICON(47,		6,	L"glass_ctm_blue_6");
		ADD_ICON(47,		7,	L"glass_ctm_blue_7");
		ADD_ICON(47,		8,	L"glass_ctm_blue_8");
		ADD_ICON(47,		9,	L"glass_ctm_blue_9");
		ADD_ICON(47,		10,	L"glass_ctm_blue_10");
		ADD_ICON(47,		11,	L"glass_ctm_blue_11");
		ADD_ICON(47,		12,	L"glass_ctm_blue_12");
		ADD_ICON(47,		13,	L"glass_ctm_blue_13");
		ADD_ICON(47,		14,	L"glass_ctm_blue_14");
		ADD_ICON(47,		15,	L"glass_ctm_blue_15");
		// neoLegacy - Connected stained glass, blue (COLOR_TEXTURES[4]): terrain row 47, col = edge mask.
		ADD_ICON(48,		0,	L"glass_ctm_purple_0");
		ADD_ICON(48,		1,	L"glass_ctm_purple_1");
		ADD_ICON(48,		2,	L"glass_ctm_purple_2");
		ADD_ICON(48,		3,	L"glass_ctm_purple_3");
		ADD_ICON(48,		4,	L"glass_ctm_purple_4");
		ADD_ICON(48,		5,	L"glass_ctm_purple_5");
		ADD_ICON(48,		6,	L"glass_ctm_purple_6");
		ADD_ICON(48,		7,	L"glass_ctm_purple_7");
		ADD_ICON(48,		8,	L"glass_ctm_purple_8");
		ADD_ICON(48,		9,	L"glass_ctm_purple_9");
		ADD_ICON(48,		10,	L"glass_ctm_purple_10");
		ADD_ICON(48,		11,	L"glass_ctm_purple_11");
		ADD_ICON(48,		12,	L"glass_ctm_purple_12");
		ADD_ICON(48,		13,	L"glass_ctm_purple_13");
		ADD_ICON(48,		14,	L"glass_ctm_purple_14");
		ADD_ICON(48,		15,	L"glass_ctm_purple_15");
		// neoLegacy - Connected stained glass, purple (COLOR_TEXTURES[5]): terrain row 48, col = edge mask.
		ADD_ICON(49,		0,	L"glass_ctm_cyan_0");
		ADD_ICON(49,		1,	L"glass_ctm_cyan_1");
		ADD_ICON(49,		2,	L"glass_ctm_cyan_2");
		ADD_ICON(49,		3,	L"glass_ctm_cyan_3");
		ADD_ICON(49,		4,	L"glass_ctm_cyan_4");
		ADD_ICON(49,		5,	L"glass_ctm_cyan_5");
		ADD_ICON(49,		6,	L"glass_ctm_cyan_6");
		ADD_ICON(49,		7,	L"glass_ctm_cyan_7");
		ADD_ICON(49,		8,	L"glass_ctm_cyan_8");
		ADD_ICON(49,		9,	L"glass_ctm_cyan_9");
		ADD_ICON(49,		10,	L"glass_ctm_cyan_10");
		ADD_ICON(49,		11,	L"glass_ctm_cyan_11");
		ADD_ICON(49,		12,	L"glass_ctm_cyan_12");
		ADD_ICON(49,		13,	L"glass_ctm_cyan_13");
		ADD_ICON(49,		14,	L"glass_ctm_cyan_14");
		ADD_ICON(49,		15,	L"glass_ctm_cyan_15");
		// neoLegacy - Connected stained glass, cyan (COLOR_TEXTURES[6]): terrain row 49, col = edge mask.
		ADD_ICON(50,		0,	L"glass_ctm_silver_0");
		ADD_ICON(50,		1,	L"glass_ctm_silver_1");
		ADD_ICON(50,		2,	L"glass_ctm_silver_2");
		ADD_ICON(50,		3,	L"glass_ctm_silver_3");
		ADD_ICON(50,		4,	L"glass_ctm_silver_4");
		ADD_ICON(50,		5,	L"glass_ctm_silver_5");
		ADD_ICON(50,		6,	L"glass_ctm_silver_6");
		ADD_ICON(50,		7,	L"glass_ctm_silver_7");
		ADD_ICON(50,		8,	L"glass_ctm_silver_8");
		ADD_ICON(50,		9,	L"glass_ctm_silver_9");
		ADD_ICON(50,		10,	L"glass_ctm_silver_10");
		ADD_ICON(50,		11,	L"glass_ctm_silver_11");
		ADD_ICON(50,		12,	L"glass_ctm_silver_12");
		ADD_ICON(50,		13,	L"glass_ctm_silver_13");
		ADD_ICON(50,		14,	L"glass_ctm_silver_14");
		ADD_ICON(50,		15,	L"glass_ctm_silver_15");
		// neoLegacy - Connected stained glass, silver (COLOR_TEXTURES[7]): terrain row 50, col = edge mask.
		ADD_ICON(51,		0,	L"glass_ctm_gray_0");
		ADD_ICON(51,		1,	L"glass_ctm_gray_1");
		ADD_ICON(51,		2,	L"glass_ctm_gray_2");
		ADD_ICON(51,		3,	L"glass_ctm_gray_3");
		ADD_ICON(51,		4,	L"glass_ctm_gray_4");
		ADD_ICON(51,		5,	L"glass_ctm_gray_5");
		ADD_ICON(51,		6,	L"glass_ctm_gray_6");
		ADD_ICON(51,		7,	L"glass_ctm_gray_7");
		ADD_ICON(51,		8,	L"glass_ctm_gray_8");
		ADD_ICON(51,		9,	L"glass_ctm_gray_9");
		ADD_ICON(51,		10,	L"glass_ctm_gray_10");
		ADD_ICON(51,		11,	L"glass_ctm_gray_11");
		ADD_ICON(51,		12,	L"glass_ctm_gray_12");
		ADD_ICON(51,		13,	L"glass_ctm_gray_13");
		ADD_ICON(51,		14,	L"glass_ctm_gray_14");
		ADD_ICON(51,		15,	L"glass_ctm_gray_15");
		// neoLegacy - Connected stained glass, gray (COLOR_TEXTURES[8]): terrain row 51, col = edge mask.
		ADD_ICON(52,		0,	L"glass_ctm_pink_0");
		ADD_ICON(52,		1,	L"glass_ctm_pink_1");
		ADD_ICON(52,		2,	L"glass_ctm_pink_2");
		ADD_ICON(52,		3,	L"glass_ctm_pink_3");
		ADD_ICON(52,		4,	L"glass_ctm_pink_4");
		ADD_ICON(52,		5,	L"glass_ctm_pink_5");
		ADD_ICON(52,		6,	L"glass_ctm_pink_6");
		ADD_ICON(52,		7,	L"glass_ctm_pink_7");
		ADD_ICON(52,		8,	L"glass_ctm_pink_8");
		ADD_ICON(52,		9,	L"glass_ctm_pink_9");
		ADD_ICON(52,		10,	L"glass_ctm_pink_10");
		ADD_ICON(52,		11,	L"glass_ctm_pink_11");
		ADD_ICON(52,		12,	L"glass_ctm_pink_12");
		ADD_ICON(52,		13,	L"glass_ctm_pink_13");
		ADD_ICON(52,		14,	L"glass_ctm_pink_14");
		ADD_ICON(52,		15,	L"glass_ctm_pink_15");
		// neoLegacy - Connected stained glass, pink (COLOR_TEXTURES[9]): terrain row 52, col = edge mask.
		ADD_ICON(53,		0,	L"glass_ctm_lime_0");
		ADD_ICON(53,		1,	L"glass_ctm_lime_1");
		ADD_ICON(53,		2,	L"glass_ctm_lime_2");
		ADD_ICON(53,		3,	L"glass_ctm_lime_3");
		ADD_ICON(53,		4,	L"glass_ctm_lime_4");
		ADD_ICON(53,		5,	L"glass_ctm_lime_5");
		ADD_ICON(53,		6,	L"glass_ctm_lime_6");
		ADD_ICON(53,		7,	L"glass_ctm_lime_7");
		ADD_ICON(53,		8,	L"glass_ctm_lime_8");
		ADD_ICON(53,		9,	L"glass_ctm_lime_9");
		ADD_ICON(53,		10,	L"glass_ctm_lime_10");
		ADD_ICON(53,		11,	L"glass_ctm_lime_11");
		ADD_ICON(53,		12,	L"glass_ctm_lime_12");
		ADD_ICON(53,		13,	L"glass_ctm_lime_13");
		ADD_ICON(53,		14,	L"glass_ctm_lime_14");
		ADD_ICON(53,		15,	L"glass_ctm_lime_15");
		// neoLegacy - Connected stained glass, lime (COLOR_TEXTURES[10]): terrain row 53, col = edge mask.
		ADD_ICON(54,		0,	L"glass_ctm_yellow_0");
		ADD_ICON(54,		1,	L"glass_ctm_yellow_1");
		ADD_ICON(54,		2,	L"glass_ctm_yellow_2");
		ADD_ICON(54,		3,	L"glass_ctm_yellow_3");
		ADD_ICON(54,		4,	L"glass_ctm_yellow_4");
		ADD_ICON(54,		5,	L"glass_ctm_yellow_5");
		ADD_ICON(54,		6,	L"glass_ctm_yellow_6");
		ADD_ICON(54,		7,	L"glass_ctm_yellow_7");
		ADD_ICON(54,		8,	L"glass_ctm_yellow_8");
		ADD_ICON(54,		9,	L"glass_ctm_yellow_9");
		ADD_ICON(54,		10,	L"glass_ctm_yellow_10");
		ADD_ICON(54,		11,	L"glass_ctm_yellow_11");
		ADD_ICON(54,		12,	L"glass_ctm_yellow_12");
		ADD_ICON(54,		13,	L"glass_ctm_yellow_13");
		ADD_ICON(54,		14,	L"glass_ctm_yellow_14");
		ADD_ICON(54,		15,	L"glass_ctm_yellow_15");
		// neoLegacy - Connected stained glass, yellow (COLOR_TEXTURES[11]): terrain row 54, col = edge mask.
		ADD_ICON(55,		0,	L"glass_ctm_light_blue_0");
		ADD_ICON(55,		1,	L"glass_ctm_light_blue_1");
		ADD_ICON(55,		2,	L"glass_ctm_light_blue_2");
		ADD_ICON(55,		3,	L"glass_ctm_light_blue_3");
		ADD_ICON(55,		4,	L"glass_ctm_light_blue_4");
		ADD_ICON(55,		5,	L"glass_ctm_light_blue_5");
		ADD_ICON(55,		6,	L"glass_ctm_light_blue_6");
		ADD_ICON(55,		7,	L"glass_ctm_light_blue_7");
		ADD_ICON(55,		8,	L"glass_ctm_light_blue_8");
		ADD_ICON(55,		9,	L"glass_ctm_light_blue_9");
		ADD_ICON(55,		10,	L"glass_ctm_light_blue_10");
		ADD_ICON(55,		11,	L"glass_ctm_light_blue_11");
		ADD_ICON(55,		12,	L"glass_ctm_light_blue_12");
		ADD_ICON(55,		13,	L"glass_ctm_light_blue_13");
		ADD_ICON(55,		14,	L"glass_ctm_light_blue_14");
		ADD_ICON(55,		15,	L"glass_ctm_light_blue_15");
		// neoLegacy - Connected stained glass, light_blue (COLOR_TEXTURES[12]): terrain row 55, col = edge mask.
		ADD_ICON(56,		0,	L"glass_ctm_magenta_0");
		ADD_ICON(56,		1,	L"glass_ctm_magenta_1");
		ADD_ICON(56,		2,	L"glass_ctm_magenta_2");
		ADD_ICON(56,		3,	L"glass_ctm_magenta_3");
		ADD_ICON(56,		4,	L"glass_ctm_magenta_4");
		ADD_ICON(56,		5,	L"glass_ctm_magenta_5");
		ADD_ICON(56,		6,	L"glass_ctm_magenta_6");
		ADD_ICON(56,		7,	L"glass_ctm_magenta_7");
		ADD_ICON(56,		8,	L"glass_ctm_magenta_8");
		ADD_ICON(56,		9,	L"glass_ctm_magenta_9");
		ADD_ICON(56,		10,	L"glass_ctm_magenta_10");
		ADD_ICON(56,		11,	L"glass_ctm_magenta_11");
		ADD_ICON(56,		12,	L"glass_ctm_magenta_12");
		ADD_ICON(56,		13,	L"glass_ctm_magenta_13");
		ADD_ICON(56,		14,	L"glass_ctm_magenta_14");
		ADD_ICON(56,		15,	L"glass_ctm_magenta_15");
		// neoLegacy - Connected stained glass, magenta (COLOR_TEXTURES[13]): terrain row 56, col = edge mask.
		ADD_ICON(57,		0,	L"glass_ctm_orange_0");
		ADD_ICON(57,		1,	L"glass_ctm_orange_1");
		ADD_ICON(57,		2,	L"glass_ctm_orange_2");
		ADD_ICON(57,		3,	L"glass_ctm_orange_3");
		ADD_ICON(57,		4,	L"glass_ctm_orange_4");
		ADD_ICON(57,		5,	L"glass_ctm_orange_5");
		ADD_ICON(57,		6,	L"glass_ctm_orange_6");
		ADD_ICON(57,		7,	L"glass_ctm_orange_7");
		ADD_ICON(57,		8,	L"glass_ctm_orange_8");
		ADD_ICON(57,		9,	L"glass_ctm_orange_9");
		ADD_ICON(57,		10,	L"glass_ctm_orange_10");
		ADD_ICON(57,		11,	L"glass_ctm_orange_11");
		ADD_ICON(57,		12,	L"glass_ctm_orange_12");
		ADD_ICON(57,		13,	L"glass_ctm_orange_13");
		ADD_ICON(57,		14,	L"glass_ctm_orange_14");
		ADD_ICON(57,		15,	L"glass_ctm_orange_15");
		// neoLegacy - Connected stained glass, orange (COLOR_TEXTURES[14]): terrain row 57, col = edge mask.
		ADD_ICON(58,		0,	L"glass_ctm_white_0");
		ADD_ICON(58,		1,	L"glass_ctm_white_1");
		ADD_ICON(58,		2,	L"glass_ctm_white_2");
		ADD_ICON(58,		3,	L"glass_ctm_white_3");
		ADD_ICON(58,		4,	L"glass_ctm_white_4");
		ADD_ICON(58,		5,	L"glass_ctm_white_5");
		ADD_ICON(58,		6,	L"glass_ctm_white_6");
		ADD_ICON(58,		7,	L"glass_ctm_white_7");
		ADD_ICON(58,		8,	L"glass_ctm_white_8");
		ADD_ICON(58,		9,	L"glass_ctm_white_9");
		ADD_ICON(58,		10,	L"glass_ctm_white_10");
		ADD_ICON(58,		11,	L"glass_ctm_white_11");
		ADD_ICON(58,		12,	L"glass_ctm_white_12");
		ADD_ICON(58,		13,	L"glass_ctm_white_13");
		ADD_ICON(58,		14,	L"glass_ctm_white_14");
		ADD_ICON(58,		15,	L"glass_ctm_white_15");
		// neoLegacy - Connected stained glass, white (COLOR_TEXTURES[15]): terrain row 58, col = edge mask.

	}
}
