#pragma once

// 4J-PB - if you change this, you need to update SoundEngine::wchSoundNames[]
enum eSOUND_TYPE
{
	eSoundType_MOB_CHICKEN_AMBIENT,
	eSoundType_MOB_CHICKEN_HURT,
	eSoundType_MOB_CHICKENPLOP,
	eSoundType_MOB_COW_AMBIENT,
	eSoundType_MOB_COW_HURT,
	eSoundType_MOB_PIG_AMBIENT,
	eSoundType_MOB_PIG_DEATH,
	eSoundType_MOB_SHEEP_AMBIENT,
	eSoundType_MOB_WOLF_GROWL,
	eSoundType_MOB_WOLF_WHINE,
	eSoundType_MOB_WOLF_PANTING,
	eSoundType_MOB_WOLF_BARK,
	eSoundType_MOB_WOLF_HURT,
	eSoundType_MOB_WOLF_DEATH,
	eSoundType_MOB_WOLF_SHAKE,
	eSoundType_MOB_BLAZE_BREATHE,
	eSoundType_MOB_BLAZE_HURT,
	eSoundType_MOB_BLAZE_DEATH,
	eSoundType_MOB_GHAST_MOAN,
	eSoundType_MOB_GHAST_SCREAM,
	eSoundType_MOB_GHAST_DEATH,
	eSoundType_MOB_GHAST_FIREBALL,
	eSoundType_MOB_GHAST_CHARGE,
	eSoundType_MOB_ENDERMEN_IDLE,
	eSoundType_MOB_ENDERMEN_HIT,
	eSoundType_MOB_ENDERMEN_DEATH,
	eSoundType_MOB_ENDERMEN_PORTAL,
	eSoundType_MOB_ZOMBIEPIG_AMBIENT,
	eSoundType_MOB_ZOMBIEPIG_HURT,
	eSoundType_MOB_ZOMBIEPIG_DEATH,
	eSoundType_MOB_ZOMBIEPIG_ZPIGANGRY,
	eSoundType_MOB_SILVERFISH_AMBIENT,
	eSoundType_MOB_SILVERFISH_HURT,
	eSoundType_MOB_SILVERFISH_DEATH,
	eSoundType_MOB_SILVERFISH_STEP,
	eSoundType_MOB_SKELETON_AMBIENT,
	eSoundType_MOB_SKELETON_HURT,
	eSoundType_MOB_SPIDER_AMBIENT,
	eSoundType_MOB_SPIDER_DEATH,
	eSoundType_MOB_SLIME,
	eSoundType_MOB_SLIME_ATTACK,
	eSoundType_MOB_CREEPER_HURT,
	eSoundType_MOB_CREEPER_DEATH,
	eSoundType_MOB_ZOMBIE_AMBIENT,
	eSoundType_MOB_ZOMBIE_HURT,
	eSoundType_MOB_ZOMBIE_DEATH,
	eSoundType_MOB_ZOMBIE_WOOD,
	eSoundType_MOB_ZOMBIE_WOOD_BREAK,
	eSoundType_MOB_ZOMBIE_METAL,
	eSoundType_MOB_MAGMACUBE_BIG,
	eSoundType_MOB_MAGMACUBE_SMALL,
	eSoundType_MOB_CAT_PURR,
	eSoundType_MOB_CAT_PURREOW,
	eSoundType_MOB_CAT_MEOW,
	eSoundType_MOB_CAT_HIT,
	//	eSoundType_MOB_IRONGOLEM_THROW,
	//	eSoundType_MOB_IRONGOLEM_HIT,
	//	eSoundType_MOB_IRONGOLEM_DEATH,
	//	eSoundType_MOB_IRONGOLEM_WALK,
	eSoundType_RANDOM_BOW,
	eSoundType_RANDOM_BOW_HIT,
	eSoundType_RANDOM_EXPLODE,
	eSoundType_RANDOM_FIZZ,
	eSoundType_RANDOM_POP,
	eSoundType_RANDOM_FUSE,
	eSoundType_RANDOM_DRINK,
	eSoundType_RANDOM_EAT,
	eSoundType_RANDOM_BURP,
	eSoundType_RANDOM_SPLASH,
	eSoundType_RANDOM_CLICK,
	eSoundType_RANDOM_GLASS,
	eSoundType_RANDOM_ORB,
	eSoundType_RANDOM_BREAK,
	eSoundType_RANDOM_CHEST_OPEN,
	eSoundType_RANDOM_CHEST_CLOSE,
	eSoundType_RANDOM_DOOR_OPEN,
	eSoundType_RANDOM_DOOR_CLOSE,
	eSoundType_AMBIENT_WEATHER_RAIN,
	eSoundType_AMBIENT_WEATHER_THUNDER,
	eSoundType_AMBIENT_CAVE_CAVE,
#ifdef _XBOX
	eSoundType_AMBIENT_CAVE_CAVE2, //- fixed version of eSoundType_CAVE_CAVE, without the two 192k sounds
#endif
	eSoundType_PORTAL_PORTAL,
	// 4J-PB - adding some that were still text in the code
	eSoundType_PORTAL_TRIGGER,
	eSoundType_PORTAL_TRAVEL,

	eSoundType_FIRE_IGNITE,
	eSoundType_FIRE_FIRE,
	eSoundType_DAMAGE_HURT,
	eSoundType_DAMAGE_FALL_SMALL,
	eSoundType_DAMAGE_FALL_BIG,
	eSoundType_NOTE_HARP,
	eSoundType_NOTE_BD,
	eSoundType_NOTE_SNARE,
	eSoundType_NOTE_HAT,
	eSoundType_NOTE_BASSATTACK,
	eSoundType_TILE_PISTON_IN,
	eSoundType_TILE_PISTON_OUT,
	eSoundType_LIQUID_WATER,
	eSoundType_LIQUID_LAVA_POP,
	eSoundType_LIQUID_LAVA,
	eSoundType_STEP_STONE,
	eSoundType_STEP_WOOD,
	eSoundType_STEP_GRAVEL,
	eSoundType_STEP_GRASS,
	eSoundType_STEP_METAL,
	eSoundType_STEP_CLOTH,
	eSoundType_STEP_SAND,
	// soundbank 2
	eSoundType_MOB_ENDERDRAGON_END,
	eSoundType_MOB_ENDERDRAGON_GROWL,
	eSoundType_MOB_ENDERDRAGON_HIT,
	eSoundType_MOB_ENDERDRAGON_MOVE,
	eSoundType_MOB_IRONGOLEM_THROW,
	eSoundType_MOB_IRONGOLEM_HIT,
	eSoundType_MOB_IRONGOLEM_DEATH,
	eSoundType_MOB_IRONGOLEM_WALK,

	// TU14
	eSoundType_DAMAGE_THORNS,
	eSoundType_RANDOM_ANVIL_BREAK,
	eSoundType_RANDOM_ANVIL_LAND,
	eSoundType_RANDOM_ANVIL_USE,
	eSoundType_MOB_VILLAGER_HAGGLE,
	eSoundType_MOB_VILLAGER_IDLE,
	eSoundType_MOB_VILLAGER_HIT,
	eSoundType_MOB_VILLAGER_DEATH,
	eSoundType_MOB_VILLAGER_YES,
	eSoundType_MOB_VILLAGER_NO,
	eSoundType_MOB_ZOMBIE_INFECT,
	eSoundType_MOB_ZOMBIE_UNFECT,
	eSoundType_MOB_ZOMBIE_REMEDY,
	eSoundType_STEP_SNOW,
	eSoundType_STEP_LADDER,
	eSoundType_DIG_CLOTH,
	eSoundType_DIG_GRASS,
	eSoundType_DIG_GRAVEL,
	eSoundType_DIG_SAND,
	eSoundType_DIG_SNOW,
	eSoundType_DIG_STONE,
	eSoundType_DIG_WOOD,

	// 1.6.4
	eSoundType_FIREWORKS_LAUNCH,
	eSoundType_FIREWORKS_BLAST,
	eSoundType_FIREWORKS_BLAST_FAR,
	eSoundType_FIREWORKS_LARGE_BLAST,
	eSoundType_FIREWORKS_LARGE_BLAST_FAR,
	eSoundType_FIREWORKS_TWINKLE,
	eSoundType_FIREWORKS_TWINKLE_FAR,

	eSoundType_MOB_BAT_IDLE,
	eSoundType_MOB_BAT_HURT,
	eSoundType_MOB_BAT_DEATH,
	eSoundType_MOB_BAT_TAKEOFF,


	eSoundType_MOB_WITHER_SPAWN,
	eSoundType_MOB_WITHER_IDLE,	//"mob.wither.idle";
	eSoundType_MOB_WITHER_HURT, //"mob.wither.hurt";
	eSoundType_MOB_WITHER_DEATH,//"mob.wither.death";
	eSoundType_MOB_WITHER_SHOOT,//"mob.wither.shoot";

	eSoundType_MOB_COW_STEP,
	eSoundType_MOB_CHICKEN_STEP,
	eSoundType_MOB_PIG_STEP,
	eSoundType_MOB_ENDERMAN_STARE,
	eSoundType_MOB_ENDERMAN_SCREAM,
	eSoundType_MOB_SHEEP_SHEAR,
	eSoundType_MOB_SHEEP_STEP,
	eSoundType_MOB_SKELETON_DEATH,
	eSoundType_MOB_SKELETON_STEP,
	eSoundType_MOB_SPIDER_STEP,
	eSoundType_MOB_WOLF_STEP,
	eSoundType_MOB_ZOMBIE_STEP,
	eSoundType_LIQUID_SWIM,
	eSoundType_MOB_HORSE_LAND,
	eSoundType_MOB_HORSE_ARMOR,
	eSoundType_MOB_HORSE_LEATHER,
	eSoundType_MOB_HORSE_ZOMBIE_DEATH,
	eSoundType_MOB_HORSE_SKELETON_DEATH,
	eSoundType_MOB_HORSE_DONKEY_DEATH,
	eSoundType_MOB_HORSE_DEATH,
	eSoundType_MOB_HORSE_ZOMBIE_HIT,
	eSoundType_MOB_HORSE_SKELETON_HIT,
	eSoundType_MOB_HORSE_DONKEY_HIT,
	eSoundType_MOB_HORSE_HIT,
	eSoundType_MOB_HORSE_ZOMBIE_IDLE,
	eSoundType_MOB_HORSE_SKELETON_IDLE,
	eSoundType_MOB_HORSE_DONKEY_IDLE,
	eSoundType_MOB_HORSE_IDLE,
	eSoundType_MOB_HORSE_DONKEY_ANGRY,
	eSoundType_MOB_HORSE_ANGRY,
	eSoundType_MOB_HORSE_GALLOP,
	eSoundType_MOB_HORSE_BREATHE,
	eSoundType_MOB_HORSE_WOOD,
	eSoundType_MOB_HORSE_SOFT,
	eSoundType_MOB_HORSE_JUMP,
	eSoundType_MOB_WITCH_IDLE,
	eSoundType_MOB_WITCH_HURT,
	eSoundType_MOB_WITCH_DEATH,
	eSoundType_MOB_SLIME_BIG,
	eSoundType_MOB_SLIME_SMALL,
	eSoundType_EATING,
	eSoundType_RANDOM_LEVELUP,

	eSoundType_FIRE_NEWIGNITE,

	eSoundType_MOB_RABBIT_IDLE,
	eSoundType_MOB_RABBIT_HURT,
	eSoundType_MOB_RABBIT_DEATH,
	eSoundType_MOB_RABBIT_HOP,

	eSoundType_ITEM_ARMOR_equipLeather1,
	eSoundType_ITEM_ARMOR_equipLeather2,
	eSoundType_ITEM_ARMOR_equipLeather3,
	eSoundType_ITEM_ARMOR_equipLeather4,
	eSoundType_ITEM_ARMOR_equipLeather5,
	eSoundType_ITEM_ARMOR_equipLeather6,

	eSoundType_ITEM_ARMOR_equipChain1,
	eSoundType_ITEM_ARMOR_equipChain2,
	eSoundType_ITEM_ARMOR_equipChain3,
	eSoundType_ITEM_ARMOR_equipChain4,
	eSoundType_ITEM_ARMOR_equipChain5,
	eSoundType_ITEM_ARMOR_equipChain6,

	eSoundType_ITEM_ARMOR_equipIron1,
	eSoundType_ITEM_ARMOR_equipIron2,
	eSoundType_ITEM_ARMOR_equipIron3,
	eSoundType_ITEM_ARMOR_equipIron4,
	eSoundType_ITEM_ARMOR_equipIron5,
	eSoundType_ITEM_ARMOR_equipIron6,

	eSoundType_ITEM_ARMOR_equipGold1,
	eSoundType_ITEM_ARMOR_equipGold2,
	eSoundType_ITEM_ARMOR_equipGold3,
	eSoundType_ITEM_ARMOR_equipGold4,
	eSoundType_ITEM_ARMOR_equipGold5,
	eSoundType_ITEM_ARMOR_equipGold6,

	eSoundType_ITEM_ARMOR_equipDiamond1,
	eSoundType_ITEM_ARMOR_equipDiamond2,
	eSoundType_ITEM_ARMOR_equipDiamond3,
	eSoundType_ITEM_ARMOR_equipDiamond4,
	eSoundType_ITEM_ARMOR_equipDiamond5,
	eSoundType_ITEM_ARMOR_equipDiamond6,

	eSoundType_ITEM_ARMOR_equipGeneric1,
	eSoundType_ITEM_ARMOR_equipGeneric2,
	eSoundType_ITEM_ARMOR_equipGeneric3,
	eSoundType_ITEM_ARMOR_equipGeneric4,
	eSoundType_ITEM_ARMOR_equipGeneric5,
	eSoundType_ITEM_ARMOR_equipGeneric6,

	eSoundType_ITEM_ARMOR_equipCopper1,
	eSoundType_ITEM_ARMOR_equipCopper2,
	eSoundType_ITEM_ARMOR_equipCopper3,
	eSoundType_ITEM_ARMOR_equipCopper4,
	eSoundType_ITEM_ARMOR_equipCopper5,
	eSoundType_ITEM_ARMOR_equipCopper6,

	eSoundType_DAMAGE_CRITICAL,
	eSoundType_ITEM_ELYTRA_FLYING,

	
	eSoundType_MOB_GUARDIAN_ATTACK_LOOP,
	eSoundType_MOB_GUARDIAN_DEATH,
	eSoundType_MOB_GUARDIAN_HIT,
	eSoundType_MOB_GUARDIAN_FLOP,
	eSoundType_MOB_GUARDIAN_LAND_DEATH,
	eSoundType_MOB_GUARDIAN_LAND_HIT,
	eSoundType_MOB_GUARDIAN_LAND_IDLE,
	eSoundType_MOB_ELDER_GUARDIAN_CURSE,
	eSoundType_MOB_ELDER_GUARDIAN_DEATH,
	eSoundType_MOB_ELDER_GUARDIAN_HIT,
	eSoundType_MOB_ELDER_GUARDIAN_IDLE,

	eSoundType_MOB_POLARBEAR_BABY_AMBIENT,
	eSoundType_MOB_POLARBEAR_AMBIENT,
	eSoundType_MOB_POLARBEAR_HURT,
	eSoundType_MOB_POLARBEAR_DEATH,
	eSoundType_MOB_POLARBEAR_STEP,
	eSoundType_MOB_POLARBEAR_WARNING,

	// neoLegacy - goat (files: Windows64Media/Sound/Minecraft/mob/goat/*)
	eSoundType_MOB_GOAT_AMBIENT,
	eSoundType_MOB_GOAT_HURT,
	eSoundType_MOB_GOAT_DEATH,
	eSoundType_MOB_GOAT_JUMP,
	eSoundType_MOB_GOAT_RAM_IMPACT,

	// neoLegacy - camel (files: Windows64Media/Sound/Minecraft/mob/camel/*)
	eSoundType_MOB_CAMEL_DASH,
	eSoundType_MOB_CAMEL_DASH_READY,
	eSoundType_MOB_CAMEL_AMBIENT,
	eSoundType_MOB_CAMEL_HURT,
	eSoundType_MOB_CAMEL_DEATH,
	eSoundType_MOB_CAMEL_STEP,
	eSoundType_MOB_CAMEL_STEP_SAND,
	eSoundType_MOB_CAMEL_SIT,
	eSoundType_MOB_CAMEL_STAND,
	eSoundType_MOB_CAMEL_EAT,

	// neoLegacy - drowned / husk (files under Windows64Media/Sound/Minecraft/mob/drowned and /husk)
	eSoundType_MOB_DROWNED_IDLE,
	eSoundType_MOB_DROWNED_HURT,
	eSoundType_MOB_DROWNED_DEATH,
	eSoundType_MOB_DROWNED_STEP,
	eSoundType_MOB_DROWNED_CONVERT,
	eSoundType_MOB_DROWNED_WATER_IDLE,
	eSoundType_MOB_DROWNED_WATER_HURT,
	eSoundType_MOB_DROWNED_WATER_DEATH,
	eSoundType_MOB_HUSK_IDLE,
	eSoundType_MOB_HUSK_HURT,
	eSoundType_MOB_HUSK_DEATH,
	eSoundType_MOB_HUSK_STEP,
	eSoundType_MOB_HUSK_CONVERT,

	// neoLegacy - frostbite (files under Windows64Media/Sound/Minecraft/mob/frostbite) and the Freezing sting (random/freezing.ogg)
	eSoundType_MOB_FROSTBITE_IDLE,
	eSoundType_MOB_FROSTBITE_HURT,
	eSoundType_MOB_FROSTBITE_DEATH,
	eSoundType_MOB_FROSTBITE_STEP,
	eSoundType_MOB_FROSTBITE_CONVERT,
	eSoundType_RANDOM_FREEZING,

	// neoLegacy - illagers (files under Windows64Media/Sound/Minecraft/mob/vindicator, mob/evoker, mob/iceologer)
	eSoundType_MOB_VINDICATOR_IDLE,
	eSoundType_MOB_VINDICATOR_HURT,
	eSoundType_MOB_VINDICATOR_DEATH,
	eSoundType_MOB_VINDICATOR_CELEBRATE,
	eSoundType_MOB_EVOKER_IDLE,
	eSoundType_MOB_EVOKER_HURT,
	eSoundType_MOB_EVOKER_DEATH,
	eSoundType_MOB_EVOKER_CAST,
	eSoundType_MOB_EVOKER_PREPARE_ATTACK,
	eSoundType_MOB_EVOKER_PREPARE_SUMMON,
	eSoundType_MOB_EVOKER_PREPARE_WOLOLO,
	eSoundType_MOB_EVOKER_FANGS,
	eSoundType_MOB_EVOKER_CELEBRATE,
	eSoundType_MOB_ICEOLOGER_IDLE,
	eSoundType_MOB_ICEOLOGER_HURT,
	eSoundType_MOB_ICEOLOGER_DEATH,
	eSoundType_MOB_ICEOLOGER_CAST,
	eSoundType_MOB_ICEOLOGER_PREPARE,
	eSoundType_MOB_ICEOLOGER_CUBE_AMBIENT,
	eSoundType_MOB_ICEOLOGER_CUBE_HIT,

	// neoLegacy - illusioner (files under Windows64Media/Sound/Minecraft/mob/illusioner)
	eSoundType_MOB_ILLUSIONER_IDLE,
	eSoundType_MOB_ILLUSIONER_HURT,
	eSoundType_MOB_ILLUSIONER_DEATH,
	eSoundType_MOB_ILLUSIONER_MIRROR_MOVE,
	eSoundType_MOB_ILLUSIONER_PREPARE_MIRROR,
	eSoundType_MOB_ILLUSIONER_PREPARE_BLIND,

	// neoLegacy - vex (mob/vex) and crossbow (item/crossbow)
	eSoundType_MOB_VEX_IDLE,
	eSoundType_MOB_VEX_HURT,
	eSoundType_MOB_VEX_DEATH,
	eSoundType_MOB_VEX_CHARGE,
	eSoundType_ITEM_CROSSBOW_LOADING_START,
	eSoundType_ITEM_CROSSBOW_LOADING_MIDDLE,
	eSoundType_ITEM_CROSSBOW_LOADING_END,
	eSoundType_ITEM_CROSSBOW_SHOOT,

	// neoLegacy - pillager (mob/pillager)
	eSoundType_MOB_PILLAGER_IDLE,
	eSoundType_MOB_PILLAGER_HURT,
	eSoundType_MOB_PILLAGER_DEATH,
	eSoundType_MOB_PILLAGER_CELEBRATE,

	// neoLegacy - ravager (mob/ravager). Roar, stun and celebrate are in place for when shields and raids arrive.
	eSoundType_MOB_RAVAGER_IDLE,
	eSoundType_MOB_RAVAGER_HURT,
	eSoundType_MOB_RAVAGER_DEATH,
	eSoundType_MOB_RAVAGER_STEP,
	eSoundType_MOB_RAVAGER_BITE,
	eSoundType_MOB_RAVAGER_ROAR,
	eSoundType_MOB_RAVAGER_STUN,
	eSoundType_MOB_RAVAGER_CELEBRATE,

	// neoLegacy - provoker (files under Windows64Media/Sound/Minecraft/mob/provoker)
	eSoundType_MOB_PROVOKER_IDLE,
	eSoundType_MOB_PROVOKER_HURT,
	eSoundType_MOB_PROVOKER_DEATH,
	eSoundType_MOB_PROVOKER_CELEBRATE,

	// neoLegacy - sorcerer (files under Windows64Media/Sound/Minecraft/mob/sorcerer)
	eSoundType_MOB_SORCERER_IDLE,
	eSoundType_MOB_SORCERER_HURT,
	eSoundType_MOB_SORCERER_DEATH,
	eSoundType_MOB_SORCERER_CELEBRATE,
	eSoundType_MOB_SORCERER_CAST,			// the spell's wind-up
	eSoundType_MOB_SORCERER_COMPLETECAST,	// the spell going off

	// neoLegacy - archivist and necromancer (files under Windows64Media/Sound/Minecraft/mob/archivist and /necromancer)
	eSoundType_MOB_ARCHIVIST_IDLE,
	eSoundType_MOB_ARCHIVIST_HURT,
	eSoundType_MOB_ARCHIVIST_DEATH,
	eSoundType_MOB_NECROMANCER_SUMMON,

	// neoLegacy - basher (files under Windows64Media/Sound/Minecraft/mob/basher)
	eSoundType_MOB_BASHER_IDLE,
	eSoundType_MOB_BASHER_HURT,
	eSoundType_MOB_BASHER_DEATH,
	eSoundType_MOB_BASHER_CELEBRATE,

	// neoLegacy - firecaller, inquisitor, surrendered, invoker (files under Windows64Media/Sound/Minecraft/mob/<name>)
	eSoundType_MOB_FIRECALLER_IDLE,
	eSoundType_MOB_FIRECALLER_HURT,
	eSoundType_MOB_FIRECALLER_DEATH,
	eSoundType_MOB_FIRECALLER_CAST,
	eSoundType_MOB_INQUISITOR_IDLE,
	eSoundType_MOB_INQUISITOR_HURT,
	eSoundType_MOB_INQUISITOR_DEATH,
	eSoundType_MOB_SURRENDERED_IDLE,
	eSoundType_MOB_SURRENDERED_HURT,
	eSoundType_MOB_SURRENDERED_DEATH,
	eSoundType_MOB_INVOKER_IDLE,
	eSoundType_MOB_INVOKER_HURT,
	eSoundType_MOB_INVOKER_DEATH,
	eSoundType_MOB_INVOKER_CAST,
	eSoundType_MOB_INVOKER_BIG_CAST,
	eSoundType_MOB_INVOKER_TELEPORT_CAST,
	eSoundType_MOB_INVOKER_SUMMON_CAST,
	eSoundType_MOB_INVOKER_FANGS_CAST,
	eSoundType_MOB_INVOKER_SHIELD_CREATE,
	eSoundType_MOB_INVOKER_SHIELD_BREAK,

	// neoLegacy - mace smash (files: Windows64Media/Sound/Minecraft/item/mace/*)
	eSoundType_ITEM_MACE_SMASH_AIR,			// target was in the air: smash_air1-3
	eSoundType_ITEM_MACE_SMASH_GROUND,		// target on the ground: smash_ground1-4
	eSoundType_ITEM_MACE_SMASH_GROUND_HEAVY,	// ...after a fall of more than 5 blocks: smash_ground_heavy

	// tu43
	// witch sounds
	eSoundType_ENTITY_WITCH_AMBIENT,
	eSoundType_ENTITY_WITCH_HURT,
	eSoundType_ENTITY_WITCH_DEATH,
	eSoundType_ENTITY_WITCH_THROW,

	// squid sounds
	eSoundType_ENTITY_SQUID_AMBIENT,
	eSoundType_ENTITY_SQUID_HURT,
	eSoundType_ENTITY_SQUID_DEATH,

	// snowman sounds
	eSoundType_ENTITY_SNOWMAN_HURT,
	eSoundType_ENTITY_SNOWMAN_DEATH,

	// armor stand sounds
	eSoundType_ENTITY_ARMORSTAND_BREAK,
	eSoundType_ENTITY_ARMORSTAND_HIT,

	// cow sounds
	eSoundType_ENTITY_COW_MILK,

	// horse sounds
	eSoundType_ENTITY_HORSE_EAT,

	// item frame sounds
	eSoundType_ENTITY_ITEMFRAME_ADD_ITEM,
	eSoundType_ENTITY_ITEMFRAME_BREAK,
	eSoundType_ENTITY_ITEMFRAME_PLACE,
	eSoundType_ENTITY_ITEMFRAME_REMOVE_ITEM,
	eSoundType_ENTITY_ITEMFRAME_ROTATE_ITEM,

	// leash sounds
	eSoundType_ENTITY_LEASHKNOT_BREAK,
	eSoundType_ENTITY_LEASHKNOT_PLACE,

	// painting sounds
	eSoundType_ENTITY_PAINTING_PLACE,
	eSoundType_ENTITY_PAINTING_BREAK,

	eSoundType_ENTITY_SHULKER_AMBIENT,
	eSoundType_ENTITY_SHULKER_CLOSE,
	eSoundType_ENTITY_SHULKER_DEATH,
	eSoundType_ENTITY_SHULKER_HURT,
	eSoundType_ENTITY_SHULKER_HURT_CLOSED,
	eSoundType_ENTITY_SHULKER_OPEN,
	eSoundType_ENTITY_SHULKER_SHOOT,
	eSoundType_ENTITY_SHULKER_BULLET_HIT,

	eSoundType_ENTITY_STRAY_IDLE,
	eSoundType_ENTITY_STRAY_HURT,
	eSoundType_ENTITY_STRAY_DEATH,
	eSoundType_ENTITY_STRAY_STEP,
	eSoundType_ENTITY_HUSK_IDLE,
	eSoundType_ENTITY_HUSK_HURT,
	eSoundType_ENTITY_HUSK_DEATH,
	eSoundType_ENTITY_HUSK_STEP,
	eSoundType_BLOCK_CHORUS_FLOWER_GROW,
	eSoundType_BLOCK_CHORUS_FLOWER_DEATH,
	eSoundType_ITEM_BOTTLE_FILL,
	eSoundType_ITEM_BOTTLE_FILL_DRAGONBREATH,
	eSoundType_BLOCK_WOODEN_DOOR_OPEN,
	eSoundType_BLOCK_WOODEN_DOOR_CLOSE,
	eSoundType_BLOCK_IRON_DOOR_OPEN,
	eSoundType_BLOCK_IRON_DOOR_CLOSE,
	eSoundType_BLOCK_WOODEN_TRAPDOOR_OPEN,
	eSoundType_BLOCK_WOODEN_TRAPDOOR_CLOSE,
	eSoundType_BLOCK_IRON_TRAPDOOR_OPEN,
	eSoundType_BLOCK_IRON_TRAPDOOR_CLOSE,
	eSoundType_BLOCK_FENCE_GATE_OPEN,
	eSoundType_BLOCK_FENCE_GATE_CLOSE,
	eSoundType_BLOCK_ENCHANTMENT_TABLE_ENCHANT,
	eSoundType_BLOCK_WATERLILY_PLACE,
	eSoundType_ITEM_BUCKET_EMPTY,
	eSoundType_ITEM_BUCKET_EMPTY_LAVA,
	eSoundType_ITEM_BUCKET_FILL,
	eSoundType_ITEM_BUCKET_FILL_LAVA,
	eSoundType_ITEM_HOE_TILL,

	// neoLegacy - Copper Age (Phase 3). Copper bulb toggle + copper chest
	// open/close. The oggs are staged for Deck-fetch (jar1201).
	eSoundType_COPPER_BULB_TOGGLE,
	eSoundType_COPPER_CHEST_OPEN,
	eSoundType_COPPER_CHEST_CLOSE,
	// neoLegacy - Copper Age (Phase 3): copper grate break/step sounds.
	eSoundType_COPPER_GRATE_BREAK,
	eSoundType_COPPER_GRATE_STEP,
	// neoLegacy - Copper Age (Phase 5). Copper golem + statue sounds.
	// UNAFFECTED and EXPOSED share the regular set; WEATHERED and OXIDIZED
	// have their own sets (Java CopperGolemOxidationLevels). The table names
	// are stems, not variant files: SoundEngine::play tries the exact path
	// first (death.ogg, spawn.ogg, ...) then scans numbered variants
	// (hurt1-4, spin1-7, step1-9, become_statue1-4, break1-3, hit1-4,
	// place1-4) and picks one at random.
	eSoundType_MOB_COPPER_GOLEM_SPIN,
	eSoundType_MOB_COPPER_GOLEM_HURT,
	eSoundType_MOB_COPPER_GOLEM_DEATH,
	eSoundType_MOB_COPPER_GOLEM_STEP,
	eSoundType_MOB_COPPER_GOLEM_WEATHERED_SPIN,
	eSoundType_MOB_COPPER_GOLEM_WEATHERED_HURT,
	eSoundType_MOB_COPPER_GOLEM_WEATHERED_DEATH,
	eSoundType_MOB_COPPER_GOLEM_WEATHERED_STEP,
	eSoundType_MOB_COPPER_GOLEM_OXIDIZED_SPIN,
	eSoundType_MOB_COPPER_GOLEM_OXIDIZED_HURT,
	eSoundType_MOB_COPPER_GOLEM_OXIDIZED_DEATH,
	eSoundType_MOB_COPPER_GOLEM_OXIDIZED_STEP,
	eSoundType_MOB_COPPER_GOLEM_SPAWN,
	eSoundType_MOB_COPPER_GOLEM_ITEM_DROP,
	eSoundType_MOB_COPPER_GOLEM_ITEM_NO_DROP,
	eSoundType_MOB_COPPER_GOLEM_NO_ITEM_GET,
	eSoundType_MOB_COPPER_GOLEM_NO_ITEM_NO_GET,
	eSoundType_COPPER_STATUE_BECOME_STATUE,
	eSoundType_COPPER_STATUE_BREAK,
	eSoundType_COPPER_STATUE_HIT,
	eSoundType_COPPER_STATUE_PLACE,
	// neoLegacy - Copper Age (Phase 6). Copper chest open/close per
	// oxidation state (UNAFFECTED/EXPOSED share the regular set, as with
	// the golem sounds) + shelf interaction sounds (jar1201 sounds.json).
	eSoundType_COPPER_CHEST_WEATHERED_OPEN,
	eSoundType_COPPER_CHEST_WEATHERED_CLOSE,
	eSoundType_COPPER_CHEST_OXIDIZED_OPEN,
	eSoundType_COPPER_CHEST_OXIDIZED_CLOSE,
	eSoundType_SHELF_ACTIVATE,
	eSoundType_SHELF_DEACTIVATE,
	eSoundType_SHELF_PLACE_ITEM,
	eSoundType_SHELF_TAKE_ITEM,
	eSoundType_SHELF_SINGLE_SWAP,
	eSoundType_SHELF_MULTI_SWAP,

	eSoundType_ENTITY_BOAT_PADDLE_WATER,
	eSoundType_ENTITY_BOAT_PADDLE_LAND,

	// neoLegacy - goat (files under Windows64Media/Sound/Minecraft/mob/goat and item/goat_horn)
	eSoundType_MOB_GOAT_STEP,			// goat step: step1-6
	eSoundType_MOB_GOAT_EAT,			// goat eating wheat: eat1-3
	eSoundType_MOB_GOAT_PRE_RAM,		// ram wind-up: pre_ram1-4
	eSoundType_MOB_GOAT_HORN_BREAK,		// horn knocked loose on a wall hit: horn_break1-4
	eSoundType_ITEM_GOAT_HORN_CALL,		// blowing the goat horn item: call1-8

	// neoLegacy - trident (files: Windows64Media/Sound/Minecraft/item/trident/*)
	eSoundType_ITEM_TRIDENT_THROW,		// throw1-2
	eSoundType_ITEM_TRIDENT_RIPTIDE,		// riptide1-3
	eSoundType_ITEM_TRIDENT_PIERCE,		// pierce1-3
	eSoundType_ITEM_TRIDENT_RETURN,		// return1-3
	eSoundType_ITEM_TRIDENT_THUNDER,		// thunder1-2
	eSoundType_ITEM_TRIDENT_GROUND_IMPACT,	// ground_impact1-4

	// neoLegacy - Super Gel Block (file: Windows64Media/Sound/Minecraft/block/super_gel/bounce.ogg, the jumping castle's bounce.ogg)
	eSoundType_BLOCK_SUPER_GEL_BOUNCE,

	// neoLegacy - Shulker Box open/close. Distinct events so licensed or
	// original box audio can replace the placeholder later; for now the
	// names table aliases the existing in-repo entity shulker sounds.
	eSoundType_BLOCK_SHULKER_BOX_OPEN,
	eSoundType_BLOCK_SHULKER_BOX_CLOSE,

	eSoundType_MAX
};

// 4J-PB - if you change this, you need to update SoundEngine::wchUISoundNames[]
enum ESoundEffect
{
	eSFX_Back,
	eSFX_Craft,
	eSFX_CraftFail,
	eSFX_Focus,
	eSFX_Press,
	eSFX_Scroll,
	eSFX_BookTurn1,
	eSFX_BookTurn2,
	eSFX_BookTurn3,
	eSFX_MAX
};

enum eMATERIALSOUND_TYPE
{
	eMaterialSoundType_STONE,
	eMaterialSoundType_WOOD,	
	eMaterialSoundType_GRAVEL,
	eMaterialSoundType_GRASS,
	eMaterialSoundType_SLIME,
	eMaterialSoundType_METAL,
	eMaterialSoundType_GLASS,
	eMaterialSoundType_CLOTH,
	eMaterialSoundType_SAND,
	eMaterialSoundType_SNOW,
	eMaterialSoundType_LADDER,
	eMaterialSoundType_ANVIL,
	// neoLegacy - Copper Age (Phase 3): the copper grate has its own
	// break/step sounds (block/copper_grate/break1.ogg, step1.ogg).
	eMaterialSoundType_COPPER_GRATE,
	// neoLegacy - Copper Age (Phase 5): the copper golem statue has its own
	// break/step/place sounds (block/copper_statue/*.ogg).
	eMaterialSoundType_COPPER_STATUE,
};

/*
enum eSOUND_TYPE
{
L"mob.chicken",
L"mob.chickenhurt",
L"mob.chickenplop",

L"mob.cow",
L"mob.cowhurt",

L"mob.pig",
L"mob.pigdeath",

L"mob.sheep",

L"mob.wolf.growl",
L"mob.wolf.whine",
L"mob.wolf.panting",
L"mob.wolf.bark",
L"mob.wolf.hurt",
L"mob.wolf.death",
L"mob.wolf.shake",

L"mob.blaze.breathe",
L"mob.blaze.hit",
L"mob.blaze.death",

L"mob.ghast.moan",
L"mob.ghast.scream",
L"mob.ghast.death",
L"mob.ghast.fireball",
	L"mob.ghast.charge",

	L"mob.endermen.idle",
	L"mob.endermen.hit",
	L"mob.endermen.death",
	L"mob.endermen.portal",

	L"mob.zombiepig.zpig",
	L"mob.zombiepig.zpighurt",
	L"mob.zombiepig.zpigdeath",
	L"mob.zombiepig.zpigangry",

	L"mob.silverfish.say",
	L"mob.silverfish.hit",
	L"mob.silverfish.kill",
	L"mob.silverfish.step",

	L"mob.skeleton",
	L"mob.skeleton.hurt",

	L"mob.spider",
	L"mob.spiderdeath",

	L"mob.slime",
	L"mob.slimeattack",

	L"mob.creeper",
	L"mob.creeperdeath",

	L"mob.zombie",
	L"mob.zombiehurt",
	L"mob.zombiedeath",
	L"mob.zombie.wood",
	L"mob.zombie.woodbreak",
	L"mob.zombie.metal",

	L"mob.magmacube.big",
	L"mob.magmacube.small",

	L"random.bow",
	L"random.bowhit",
	L"random.explode",
	L"random.fizz",	
	L"random.pop",
	L"random.fuse",
	L"random.drink",
	L"random.eat",
	L"random.burp",
	L"random.splash",
	L"random.click",
	L"random.glass",
	L"random.orb",
	L"random.break",
	L"random.chestopen",
	L"random.chestclosed",
	L"random.door_open",
	L"random.door_close",

	L"ambient.weather.rain",
	L"ambient.weather.thunder",

	L"ambient.cave.cave",

	L"portal.portal",

	L"fire.ignite",
	L"fire.fire",

	L"damage.hurtflesh",
	L"damage.fallsmall",
	L"damage.fallbig",

	L"note.harp",
	L"note.bd",
	L"note.snare",
	L"note.hat",
	L"note.bassattack",

	L"tile.piston.in",
	L"tile.piston.out",

	L"liquid.water",
	L"liquid.lavapop",
	L"liquid.lava",

	L"step.stone",
	L"step.wood",
	L"step.gravel",
	L"step.grass",
	L"step.metal",
	L"step.cloth",
	L"step.sand",

};*/