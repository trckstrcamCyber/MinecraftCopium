#pragma once
#include "../Minecraft.World/ArrayWithLength.h"

class DynamicTexture;
class BufferedImage;
class HttpTexture;
class MemTexture;
class TexturePackRepository;
class HttpTextureProcessor;
class MemTextureProcessor;
class Options;
using namespace std;
class IntBuffer;
class PreStitchedTextureMap;
class ResourceLocation;


typedef enum _TEXTURE_NAME
{
	TN__BLUR__MISC_PUMPKINBLUR,
	TN__BLUR__MISC_SPYSCOPE,	// neoLegacy - spyglass scope overlay
//	TN__BLUR__MISC_VIGNETTE,		// Not currently used
	TN__CLAMP__MISC_SHADOW,
//	TN_ACHIEVEMENT_BG,				// Not currently used
	TN_ART_KZ,
	TN_ENVIRONMENT_CLOUDS,
	TN_ENVIRONMENT_RAIN,
	TN_ENVIRONMENT_SNOW,
	TN_GUI_GUI,
	TN_GUI_ICONS,
	TN_ITEM_ARROWS,
	TN_ITEM_BOAT,
	TN_ITEM_CART,
	TN_ITEM_SIGN,
	TN_MISC_MAPBG,
	TN_MISC_MAPICONS,
	TN_MISC_WATER,
	TN_MISC_FOOTSTEP,
	TN_MOB_SADDLE,
	TN_MOB_SHEEP_FUR,
	TN_MOB_SPIDER_EYES,
	TN_PARTICLES,
	TN_MOB_CHICKEN,
	TN_MOB_COW,
	TN_MOB_PIG,
	TN_MOB_SHEEP,
	TN_MOB_SQUID,
	TN_MOB_WOLF,
	TN_MOB_WOLF_TAME,
	TN_MOB_WOLF_ANGRY,
	TN_MOB_CREEPER,
	TN_MOB_GHAST,
	TN_MOB_GHAST_FIRE,
	TN_MOB_ZOMBIE,
	TN_MOB_PIGZOMBIE,
	TN_MOB_SKELETON,
	TN_MOB_SLIME,
	TN_MOB_SPIDER,
	TN_MOB_CHAR,
	TN_MOB_CHAR1,
	TN_MOB_CHAR2,
	TN_MOB_CHAR3,
	TN_MOB_CHAR4,
	TN_MOB_CHAR5,
	TN_MOB_CHAR6,
	TN_MOB_CHAR7,
	TN_MOB_ALEX,
	TN_MOB_ALEX1,
	TN_MOB_ALEX2,
	TN_MOB_ALEX3,
	TN_MOB_ALEX4,
	TN_MOB_ALEX5,
	TN_MOB_ALEX6,
	TN_MOB_ALEX7,
	TN_MOB_DEVALEX,
	TN_MOB_DEVSTEVE,
	TN_TERRAIN_MOON,
	TN_TERRAIN_SUN,
	TN_POWERED_CREEPER,

	// 1.8.2
	TN_MOB_CAVE_SPIDER,
	TN_MOB_ENDERMAN,
	TN_MOB_SILVERFISH,
	TN_MOB_ENDERMAN_EYES, 
	TN_MISC_EXPLOSION,
	TN_ITEM_EXPERIENCE_ORB,
	TN_TILE_CHEST,
	TN_TILE_LARGE_CHEST,

	// 1.3.2
	TN_TILE_ENDER_CHEST,

	// 1.0.1
	TN_MOB_RED_COW,
	TN_MOB_SNOWMAN,
	TN_MOB_ENDERDRAGON,
	TN_MOB_BLAZE,
	TN_MOB_LAVA,
	TN_MOB_VILLAGER_VILLAGER,
	TN_MOB_VILLAGER_FARMER,
	TN_MOB_VILLAGER_LIBRARIAN,
	TN_MOB_VILLAGER_PRIEST,
	TN_MOB_VILLAGER_SMITH,
	TN_MOB_VILLAGER_BUTCHER,
	TN_MOB_ENDERDRAGON_ENDERCRYSTAL,
	TN_MOB_ENDERDRAGON_SHUFFLE,
	TN_MOB_ENDERDRAGON_BEAM,
	TN_MOB_ENDERDRAGON_ENDEREYES,
	TN__BLUR__MISC_GLINT,
	TN_ITEM_BOOK,
	TN_MISC_TUNNEL,
	TN_MISC_PARTICLEFIELD,
	TN_TERRAIN_MOON_PHASES,

	// 1.2.3
	TN_MOB_OCELOT,
	TN_MOB_CAT_BLACK,
	TN_MOB_CAT_RED,
	TN_MOB_CAT_SIAMESE,
	TN_MOB_VILLAGER_GOLEM,
	TN_MOB_WITHER_SKELETON,

	// TU14
	TN_MOB_WOLF_COLLAR,
	TN_MOB_ZOMBIE_VILLAGER,

	// 1.6.4
	TN_ITEM_LEASHKNOT,

	TN_MISC_BEACON_BEAM,

	TN_MOB_BAT,

	TN_MOB_DONKEY,
	TN_MOB_HORSE_BLACK,
	TN_MOB_HORSE_BROWN,
	TN_MOB_HORSE_CHESTNUT,
	TN_MOB_HORSE_CREAMY,
	TN_MOB_HORSE_DARKBROWN,
	TN_MOB_HORSE_GRAY,
	TN_MOB_HORSE_MARKINGS_BLACKDOTS,
	TN_MOB_HORSE_MARKINGS_WHITE,
	TN_MOB_HORSE_MARKINGS_WHITEDOTS,
	TN_MOB_HORSE_MARKINGS_WHITEFIELD,
	TN_MOB_HORSE_SKELETON,
	TN_MOB_HORSE_WHITE,
	TN_MOB_HORSE_ZOMBIE,
	TN_MOB_MULE,
	TN_MOB_HORSE_ARMOR_DIAMOND,
	TN_MOB_HORSE_ARMOR_GOLD,
	TN_MOB_HORSE_ARMOR_IRON,

	TN_MOB_WITCH,

	TN_MOB_WITHER,
	TN_MOB_WITHER_ARMOR,
	TN_MOB_WITHER_INVULNERABLE,

	//TU31
	TN_MOB_RABBIT_BROWN,
	TN_MOB_RABBIT_WHITE,
	TN_MOB_RABBIT_BLACK,
	TN_MOB_RABBIT_GOLD,
	TN_MOB_RABBIT_SALT,
	TN_MOB_RABBIT_WHITE_SPLOTCHED,
	TN_MOB_RABBIT_TOAST,
	TN_MOB_RABBIT_CAERBANNOG,
	

	TN_TILE_TRAP_CHEST,
	TN_TILE_LARGE_TRAP_CHEST,

	TN_MOB_ARMORSTAND,
	//TN_TILE_XMAS_CHEST,	
	//TN_TILE_LARGE_XMAS_CHEST,



		TN_MOB_ENDERMITE,
		TN_MOB_GUARDIAN,
		TN_MOB_GUARDIAN_ELDER,
		TN_MOB_GUARDIAN_BEAM,
		TN_MOB_POLARBEAR,
		TN_MOB_GOAT,
		TN_MOB_CAMEL,
		TN_MOB_CAMEL_SADDLE,
		TN_MOB_JELLY_SLIME,	// neoLegacy
		TN_PARTICLE_MACE_EFFECTS,	// neoLegacy
		TN_ITEM_MACE,	// neoLegacy - held 3D mace model skin
		TN_MOB_DROWNED,
		TN_MOB_DROWNED_OUTER,
		TN_MOB_HUSK,
		TN_MOB_FROSTBITE,	// neoLegacy
		TN_MISC_FREEZE_OVERLAY,	// neoLegacy - frosted screen edges while Freezing
		TN_MOB_VINDICATOR,	// neoLegacy
		TN_MOB_EVOKER,
		TN_MOB_EVOKER_FANGS,
		TN_MOB_VEX,
		TN_MOB_VEX_CHARGING,
		TN_MOB_ICEOLOGER,
		TN_MOB_ICE_CUBE,
		TN_MOB_ILLUSIONER,	// neoLegacy
		TN_MOB_PILLAGER,	// neoLegacy
		TN_MOB_RAVAGER,	// neoLegacy
		TN_MOB_PROVOKER,	// neoLegacy
		TN_MOB_SORCERER,	// neoLegacy
		TN_MOB_ALCHEMIST,	// neoLegacy
		TN_MOB_ARCHIVIST,	// neoLegacy
		TN_MOB_NECROMANCER,	// neoLegacy
		TN_MOB_BASHER,	// neoLegacy
		TN_MOB_MARAUDER,	// neoLegacy
		TN_MOB_INQUISITOR,	// neoLegacy
		TN_MOB_FIRECALLER,	// neoLegacy
		TN_MOB_SURRENDERED,	// neoLegacy
		TN_MOB_SURRENDERED_CHARGE,	// neoLegacy
		TN_MOB_INVOKER,	// neoLegacy
		TN_MOB_COPPER_GOLEM,	// neoLegacy - Copper Age (Phase 5)
		TN_MOB_COPPER_GOLEM_EXPOSED,
		TN_MOB_COPPER_GOLEM_WEATHERED,
		TN_MOB_COPPER_GOLEM_OXIDIZED,
		TN_MOB_COPPER_GOLEM_EYES,
		TN_MOB_COPPER_GOLEM_EXPOSED_EYES,
		TN_MOB_COPPER_GOLEM_WEATHERED_EYES,
		TN_MOB_COPPER_GOLEM_OXIDIZED_EYES,		TN_MOB_WANDERING_TRADER,
		TN_ITEM_CART_DIAMOND,
		TN_ITEM_BOAT_SPRUCE,
		TN_ITEM_BOAT_BIRCH,
		TN_ITEM_BOAT_JUNGLE,
		TN_ITEM_BOAT_ACACIA,
		TN_ITEM_BOAT_DARK_OAK,
		TN_ITEM_BOAT_BAMBOO,
		TN_ITEM_MAC10_GUN,
		TN_ITEM_MAC10_BULLET,
		TN_ITEM_MAC10_FLASH,
		TN_ITEM_M16_GUN,
		TN_ITEM_M16_FLASH,
		TN_ITEM_FLINTLOCK_COPPER,
		TN_ITEM_FLINTLOCK_IRON,
		TN_ITEM_FLINTLOCK_GOLD,
		TN_ITEM_SIGN_SPRUCE,
		TN_ITEM_SIGN_BIRCH,
		TN_ITEM_SIGN_JUNGLE,
		TN_ITEM_SIGN_ACACIA,
		TN_ITEM_SIGN_DARK_OAK,
		TN_ITEM_SIGN_BAMBOO,
		TN_ITEM_BED_WHITE,
		TN_ITEM_BED_ORANGE,
		TN_ITEM_BED_MAGENTA,
		TN_ITEM_BED_LIGHT_BLUE,
		TN_ITEM_BED_YELLOW,
		TN_ITEM_BED_LIME,
		TN_ITEM_BED_PINK,
		TN_ITEM_BED_GRAY,
		TN_ITEM_BED_LIGHT_GRAY,
		TN_ITEM_BED_CYAN,
		TN_ITEM_BED_PURPLE,
		TN_ITEM_BED_BLUE,
		TN_ITEM_BED_BROWN,
		TN_ITEM_BED_GREEN,
		TN_ITEM_BED_RED,
		TN_ITEM_BED_BLACK,
		TN_ITEM_BED_STRAW,
		TN_MOB_BANNER_BANNER_BASE,
	TN_ITEM_SPECTRAL_ARROW,
	TN_ITEM_TIPPED_ARROW,
	TN_MOB_STRAY,
	TN_MOB_STRAY_OVERLAY,
	TN_MOB_SHULKER,
	TN_MOB_SHULKER_SPARK,
	TN_MOB_ZOMBIE_VILLAGER_FARMER,
	TN_MOB_ZOMBIE_VILLAGER_LIBRARIAN,
	TN_MOB_ZOMBIE_VILLAGER_PRIEST,
	TN_MOB_ZOMBIE_VILLAGER_SMITH,
	TN_MOB_ZOMBIE_VILLAGER_BUTCHER,
		TN_MOB_BANNER_SQUARE_BOTTOM_LEFT,
		TN_MOB_BANNER_SQUARE_BOTTOM_RIGHT,
		TN_MOB_BANNER_SQUARE_TOP_LEFT,
		TN_MOB_BANNER_SQUARE_TOP_RIGHT,
		TN_MOB_BANNER_STRIPE_BOTTOM,
		TN_MOB_BANNER_STRIPE_TOP,
		TN_MOB_BANNER_STRIPE_LEFT,
		TN_MOB_BANNER_STRIPE_RIGHT,
		TN_MOB_BANNER_STRIPE_CENTER,
		TN_MOB_BANNER_STRIPE_MIDDLE,
		TN_MOB_BANNER_STRIPE_DOWNRIGHT,
		TN_MOB_BANNER_STRIPE_DOWNLEFT,
		TN_MOB_BANNER_SMALL_STRIPES,
		TN_MOB_BANNER_CROSS,
		TN_MOB_BANNER_STRAIGHT_CROSS,
		TN_MOB_BANNER_TRIANGLE_BOTTOM,
		TN_MOB_BANNER_TRIANGLE_TOP,
		TN_MOB_BANNER_TRIANGLES_BOTTOM,
		TN_MOB_BANNER_TRIANGLES_TOP,
		TN_MOB_BANNER_DIAGONAL_LEFT,
		TN_MOB_BANNER_DIAGONAL_RIGHT,
		TN_MOB_BANNER_DIAGONAL_UP_LEFT,
		TN_MOB_BANNER_DIAGONAL_UP_RIGHT,
		TN_MOB_BANNER_CIRCLE,
		TN_MOB_BANNER_RHOMBUS,
		TN_MOB_BANNER_HALF_VERTICAL,
		TN_MOB_BANNER_HALF_HORIZONTAL,
		TN_MOB_BANNER_HALF_VERTICAL_RIGHT,
		TN_MOB_BANNER_HALF_HORIZONTAL_BOTTOM,
		TN_MOB_BANNER_BORDER,
		TN_MOB_BANNER_CURLY_BORDER,
		TN_MOB_BANNER_CREEPER,
		TN_MOB_BANNER_GRADIENT,
		TN_MOB_BANNER_GRADIENT_UP,
		TN_MOB_BANNER_BRICKS,
		TN_MOB_BANNER_SKULL,
		TN_MOB_BANNER_FLOWER,
		TN_MOB_BANNER_MOJANG,

#ifdef _LARGE_WORLDS
	TN_MISC_ADDITIONALMAPICONS,
#endif

	TN_DEFAULT_FONT,
	TN_ALT_FONT,

/*	TN_SP1,
	TN_SP2,
	TN_SP3,
	TN_SPF,
	TN_THST,
	TN_THIR,
	TN_THGO,
	TN_THDI,
	TN_GPAN,
	TN_GPCO,
	TN_GPEN,
	TN_GPFO,
	TN_GPTO,
	TN_GPBA,
	TN_GPFA,
	TN_GPME,
	TN_GPMF,
	TN_GPMM,
	TN_GPSE,
	TN_AH_0006,
	TN_AH_0003,
	TN_AH_0007,
	TN_AH_0005,
	TN_AH_0004,
	TN_AH_0001,
	TN_AH_0002,
	TN_AT_0001,
	TN_AT_0002,
	TN_AT_0003,
	TN_AT_0004,
	TN_AT_0005,
	TN_AT_0006,
	TN_AT_0007,
	TN_AT_0008,
	TN_AT_0009,
	TN_AT_0010,
	TN_AT_0011,
	TN_AT_0012,
	TN_AP_0001,
	TN_AP_0002,
	TN_AP_0003,
	TN_AP_0004,
	TN_AP_0005,
	TN_AP_0006,
	TN_AP_0007,
	TN_AP_0009,
	TN_AP_0010,
	TN_AP_0011,
	TN_AP_0012,
	TN_AP_0013,
	TN_AP_0014,
	TN_AP_0015,
	TN_AP_0016,
	TN_AP_0017,
	TN_AP_0018,
	TN_AA_0001,
	TN_AT_0013,
	TN_AT_0014,
	TN_AT_0015,
	TN_AT_0016,
	TN_AT_0017,
	TN_AT_0018,
	TN_AP_0019,
	TN_AP_0020,
	TN_AP_0021,
	TN_AP_0022,
	TN_AP_0023,
	TN_AH_0008,
	TN_AH_0009,*/

	TN_GUI_ITEMS,
	TN_TERRAIN,

	// neoLegacy - Copper Age (Phase 3). Copper chest entity textures
	// (64x64, one per oxidation state; waxed reuses the unwaxed texture).
	// neoLegacy - Copper Age (Phase 4). The double-chest sheets (128x64,
	// combined from the jar1201 left/right textures by
	// copper-phase4-work/build_large_chest2.py).
	TN_TILE_COPPER_CHEST,
	TN_TILE_COPPER_CHEST_EXPOSED,
	TN_TILE_COPPER_CHEST_WEATHERED,
	TN_TILE_COPPER_CHEST_OXIDIZED,
	TN_TILE_COPPER_CHEST_LARGE,
	TN_TILE_COPPER_CHEST_LARGE_EXPOSED,
	TN_TILE_COPPER_CHEST_LARGE_WEATHERED,
	TN_TILE_COPPER_CHEST_LARGE_OXIDIZED,

	// neoLegacy - Copper Age (Round 5): copper horse armor texture (item 484).
	// Appended at the end (Phase 3 precedent) so no existing TN_ value shifts;
	// the preLoaded[] string below must stay in this same order.
	TN_MOB_HORSE_ARMOR_COPPER,
	TN_MOB_HELLFIRE_WILDFIRE,
	TN_MOB_HELLFIRE_SOULFIRE,
	TN_MOB_COW_ANGRY,	// neoLegacy - Angry cow (secretly-angry cows render cow_angry.png)

	// neoLegacy - thrown trident entity textures (32x32, Java trident layout), one per tier. ArrowRenderer picks by the
	// trident's item id. Files: res/1_2_2/mob/trident/<name>.png. Appended at the end so no existing TN_ value shifts.
	TN_MOB_TRIDENT,			// normal (base) trident
	TN_MOB_TRIDENT_IRON,
	TN_MOB_TRIDENT_COPPER,
	TN_MOB_TRIDENT_ROSE_GOLD,
	TN_MOB_TRIDENT_DIAMOND,
	TN_MOB_TRIDENT_NETHERITE,
	TN_MOB_TRIDENT_RIPTIDE,		// neoLegacy - the 64x64 riptide spin effect sheet (res/1_2_2/mob/trident/trident_riptide.png)

	TN_COUNT,
	
} 
TEXTURE_NAME;

class Textures
{
public:
	static bool MIPMAP;
	static C4JRender::eTextureFormat TEXTURE_FORMAT;

private:
	static const wchar_t *preLoaded[TN_COUNT];
	static int preLoadedIdx[TN_COUNT];

	unordered_map<wstring, int> idMap;
    unordered_map<wstring, intArray> pixelsMap;
    unordered_map<int, BufferedImage *> loadedImages;
    //IntBuffer *pixels;	// 4J - removed so we don't have a permanent buffer kicking round using up 1MB

	unordered_map<wstring, HttpTexture *> httpTextures;
	// 4J-PB - Added for GTS textures
	unordered_map<wstring,MemTexture *> memTextures;
    Options *options;

private:
    TexturePackRepository *skins;
    BufferedImage *missingNo;
	PreStitchedTextureMap *terrain;
	PreStitchedTextureMap *items;

	int lastBoundId;
public:
	Textures(TexturePackRepository *skins, Options *options);

private:
	void loadIndexedTextures(); // 4J Added

public:
	intArray loadTexturePixels(TEXTURE_NAME texId, const wstring& resourceName);
private:
	intArray loadTexturePixels(BufferedImage *img);
    intArray loadTexturePixels(BufferedImage *img, intArray pixels);
	void setTextureFormat(const wstring& resourceName);	// 4J added

public:
	void bindTexture(const wstring &resourceName);
	void bindTexture(ResourceLocation *resource); // 4J Added
	void bindTextureLayers(ResourceLocation *resource);	// 4J added

	// 4J Made public for use in XUI controls
	void bind(int id);

	ResourceLocation *getTextureLocation(shared_ptr<Entity> entity);
	ResourceLocation *getTextureLocation(int iconType);

public:
	void clearLastBoundId();

private:
	int loadTexture(TEXTURE_NAME texId, const wstring& resourceName);
public:
	int loadTexture(int idx);			// 4J added
	int getTexture(BufferedImage *img, C4JRender::eTextureFormat format = C4JRender::TEXTURE_FORMAT_RxGyBzAw, bool mipmap = true);
    void loadTexture(BufferedImage *img, int id);
	void loadTexture(BufferedImage *img, int id, bool blur, bool clamp);
private:
	intArray anaglyph(intArray rawPixels);
public:
    void replaceTexture(intArray rawPixels, int w, int h, int id);
	void replaceTextureDirect(intArray rawPixels, int w, int h, int id);		// 4J added as optimisation
	void replaceTextureDirect(shortArray rawPixels, int w, int h, int id);		// 4J added as optimisation
	void releaseTexture(int id);
    int loadHttpTexture(const wstring& url, const wstring& backup);
	int loadHttpTexture(const wstring& url, int backup);	// 4J added
	bool hasHttpTexture(const wstring &url);
    HttpTexture *addHttpTexture(const wstring& url, HttpTextureProcessor *processor);
    void removeHttpTexture(const wstring& url);

	// 4J-PB - for the GTS textures
	int				loadMemTexture(const wstring& url, const wstring& backup);
	int				loadMemTexture(const wstring& url, int backup);
	int				getHeight(const wstring& url, int backup);
	int				getHeight(ResourceLocation resource);
	MemTexture *	addMemTexture(const wstring& url, MemTextureProcessor *processor);
	//MemTexture *	getMemTexture(const wstring& url, MemTextureProcessor *processor);
	void			removeMemTexture(const wstring& url);

    void tick(bool updateTextures, bool tickDynamics = true);		// 4J added updateTextures parameter & tickDynamics
public:
	void reloadAll();
	void stitch();
	Icon *getMissingIcon(int type);
	BufferedImage *readImage(TEXTURE_NAME texId, const wstring& name); // Moved this to public for Font.cpp access
	// check list of title update textures to see if we need to use the UPDATE: drive
	static bool IsTUImage(TEXTURE_NAME texId, const wstring& name);
	static bool IsOriginalImage(TEXTURE_NAME texId, const wstring& name);
};
