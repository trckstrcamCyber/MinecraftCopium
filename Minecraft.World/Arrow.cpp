#include "stdafx.h"
#include <algorithm>
#include "net.minecraft.world.level.h"
#include "net.minecraft.world.level.tile.h"
#include "net.minecraft.world.entity.h"
#include "net.minecraft.world.entity.player.h"
#include "net.minecraft.world.phys.h"
#include "net.minecraft.world.item.h"
#include "net.minecraft.world.damagesource.h"
#include "net.minecraft.world.item.enchantment.h"
#include "net.minecraft.network.packet.h"
#include "../Minecraft.Client/ServerPlayer.h"
#include "../Minecraft.Client/PlayerConnection.h"
#include "com.mojang.nbt.h"
#include "Arrow.h"
#include "net.minecraft.world.effect.h"
#include "net.minecraft.world.item.alchemy.h"
#include "MobEffectInstance.h"
#include "ExplosiveEnchantment.h"
#include "TridentEnchantments.h"
#include "LightningBolt.h"

// 4J : WESTY : Added for other award, kill creeper with arrow.
#include "net.minecraft.world.entity.monster.h"
#include "net.minecraft.stats.h"
#include "SoundTypes.h"



// base damage, multiplied with velocity
const double Arrow::ARROW_BASE_DAMAGE = 2.0f;

// 4J - added common ctor code.
void Arrow::_init()
{
	// 4J Stu - This function call had to be moved here from the Entity ctor to ensure that
	// the derived version of the function is called
	this->defineSynchedData();

	xTile = -1;
	yTile = -1;
	zTile = -1;
	lastTile = 0;
	lastData = 0;
	inGround = false;
	pickup = PICKUP_DISALLOWED;
	shakeTime = 0;
	flightTime = 0;

	owner = nullptr;
	life = 0;

	baseDamage = ARROW_BASE_DAMAGE;
	inGroundTime = 0;
	customEffectId = -1;
	customEffectDuration = 0;
	customEffectAmplifier = 0;
	knockback = 0;
	explosiveLevel = 0; // neoLegacy Added
	pierceLevel = 0;
	torchArrow = false;
	lootingLevel = -1;
	tridentDealtDamage = false;
	tridentReturnTicks = 0;
	tridentSlot = -1;
	thrownItem = nullptr;
}


Arrow::Arrow(Level *level) : Entity( level )
{
	_init();
	
	viewScale = 10;
	setSize(0.5f, 0.5f);
}

Arrow::Arrow(Level *level, shared_ptr<LivingEntity> mob, shared_ptr<LivingEntity> target, float power, float uncertainty) : Entity( level )
{
	_init();
	
	viewScale = 10;
	owner = mob;
	if ( mob->instanceof(eTYPE_PLAYER) ) pickup = PICKUP_ALLOWED;

	y = mob->y + mob->getHeadHeight() - 0.1f;

	double xd = target->x - mob->x;
	double yd = (target->y + target->getHeadHeight() - 0.7f) - y;
	double zd = target->z - mob->z;
	double sd = sqrt(xd * xd + zd * zd);
	if (sd < 0.0000001) return;

	float yRot = static_cast<float>(atan2(zd, xd) * 180 / PI) - 90;
	float xRot = static_cast<float>(-(atan2(yd, sd) * 180 / PI));

	double xdn = xd / sd;
	double zdn = zd / sd;
	moveTo(mob->x + xdn, y, mob->z + zdn, yRot, xRot);
	heightOffset = 0;

	float yo = static_cast<float>(sd) * 0.2f;
	shoot(xd, yd + yo, zd, power, uncertainty);
}

Arrow::Arrow(Level *level, double x, double y, double z) : Entity( level )
{
	_init();
	
	viewScale = 10;
	setSize(0.5f, 0.5f);

	setPos(x, y, z);
	heightOffset = 0;
}
 
Arrow::Arrow(Level *level, shared_ptr<LivingEntity> mob, float power) : Entity( level )
{
	_init();

	viewScale = 10;
	owner = mob;
	if ( mob->instanceof(eTYPE_PLAYER) ) pickup = PICKUP_ALLOWED;

	setSize(0.5f, 0.5f);

	moveTo(mob->x, mob->y + mob->getHeadHeight(), mob->z, mob->yRot, mob->xRot);

	x -= Mth::cos(yRot / 180 * PI) * 0.16f;
	y -= 0.1f;
	z -= Mth::sin(yRot / 180 * PI) * 0.16f;
	setPos(x, y, z);
	heightOffset = 0;

	xd = -Mth::sin(yRot / 180 * PI) * Mth::cos(xRot / 180 * PI);
	zd = Mth::cos(yRot / 180 * PI) * Mth::cos(xRot / 180 * PI);
	yd = -Mth::sin(xRot / 180 * PI);

	shoot(xd, yd, zd, power * 1.5f, 1);
}


void Arrow::defineSynchedData()
{
	entityData->define(ID_FLAGS, static_cast<byte>(0));
	entityData->define(ID_ARROW_TYPE, static_cast<byte>(TYPE_NORMAL));
	entityData->define(ID_POTION, 0);
	entityData->define(ID_TRIDENT_ITEM, 0);
	entityData->define(ID_TRIDENT_DAMAGE, 0);
	entityData->define(ID_TRIDENT_LOYALTY, static_cast<byte>(0));
	entityData->define(ID_TRIDENT_RETURNING, static_cast<byte>(0));
}


void Arrow::shoot(double xd, double yd, double zd, float pow, float uncertainty)
{
	float dist = static_cast<float>(sqrt(xd * xd + yd * yd + zd * zd));

	xd /= dist;
	yd /= dist;
	zd /= dist;

	xd += (random->nextGaussian() * (random->nextBoolean() ? -1 : 1)) * 0.0075f * uncertainty;
	yd += (random->nextGaussian() * (random->nextBoolean() ? -1 : 1)) * 0.0075f * uncertainty;
	zd += (random->nextGaussian() * (random->nextBoolean() ? -1 : 1)) * 0.0075f * uncertainty;

	xd *= pow;
	yd *= pow;
	zd *= pow;

	this->xd = xd;
	this->yd = yd;
	this->zd = zd;

	double sd = sqrt(xd * xd + zd * zd);

	yRotO = yRot = static_cast<float>(atan2(xd, zd) * 180 / PI);
	xRotO = xRot = static_cast<float>(atan2(yd, sd) * 180 / PI);
	life = 0;
}

void Arrow::lerpTo(double x, double y, double z, float yRot, float xRot, int steps)
{
	setPos(x, y, z);
	setRot(yRot, xRot);
}

void Arrow::lerpMotion(double xd, double yd, double zd)
{
	this->xd = xd;
	this->yd = yd;
	this->zd = zd;
	if (xRotO == 0 && yRotO == 0)
	{
		double sd = sqrt(xd * xd + zd * zd);
		yRotO = yRot = static_cast<float>(atan2(xd, zd) * 180 / PI);
		xRotO = xRot = static_cast<float>(atan2(yd, sd) * 180 / PI);
		xRotO = xRot;
		yRotO = yRot;
		app.DebugPrintf("%f %f : 0x%x\n",xRot,yRot,&yRot);
		moveTo(x, y, z, yRot, xRot);
		life = 0;
	}
}

void Arrow::tick() 
{
	Entity::tick();

	if (level->isClientSide)
	{
		int arrowType = getArrowType();
		if (arrowType == TYPE_SPECTRAL && !inGround)
		{
			level->addParticle(eParticleType_instantSpell, x, y, z, 0, 0, 0);
		}
		else if (arrowType == TYPE_TIPPED)
		{
			int col = PotionBrewing::getColorValue(getPotionValue(), false);
			int count = inGround ? ((inGroundTime++ % 5) == 0 ? 1 : 0) : 2;
			for (int i = 0; i < count; i++)
			{
				level->addParticle(eParticleType_mobSpell, x + (random->nextDouble() - 0.5) * bbWidth, y + random->nextDouble() * bbHeight, z + (random->nextDouble() - 0.5) * bbWidth,
					((col >> 16) & 0xff) / 255.0, ((col >> 8) & 0xff) / 255.0, (col & 0xff) / 255.0);
			}
		}
	}


	if (xRotO == 0 && yRotO == 0) 
	{
		double sd = sqrt(xd * xd + zd * zd);
		yRotO = yRot = static_cast<float>(atan2(xd, zd) * 180 / PI);
		xRotO = xRot = static_cast<float>(atan2(yd, sd) * 180 / PI);
	}

	// neoLegacy - Loyalty (Java ThrownTrident.tick, plus Better Tridents' void return and Bedrock's lava return): once a loyal trident
	// has hit something, sat in a block for 5 ticks, fallen out of the world or dropped into lava, it flies back to its owner.
	if (isTrident() && getTridentLoyalty() > 0)
	{
		if (!level->isClientSide && !isTridentReturning())
		{
			if (tridentDealtDamage || (inGround && life > 4) || y < 0.0 || isInLava())
			{
				startTridentReturn();
			}
		}
		if (isTridentReturning())
		{
			tickTridentReturn();
			return;
		}
	}


	{
		int t = level->getTile(xTile, yTile, zTile);
		if (t > 0)
		{
			Tile::tiles[t]->updateShape(level, xTile, yTile, zTile);
			AABB *aabb = Tile::tiles[t]->getAABB(level, xTile, yTile, zTile);
			if (aabb != nullptr && aabb->contains(Vec3::newTemp(x, y, z)))
			{
				inGround = true;
			}
		}

	}

	if (shakeTime > 0) shakeTime--;

	if (inGround)
	{
		int tile = level->getTile(xTile, yTile, zTile);
		int data = level->getData(xTile, yTile, zTile);
		if (tile != lastTile || data != lastData)
		{
			inGround = false;

			xd *= random->nextFloat() * 0.2f;
			yd *= random->nextFloat() * 0.2f;
			zd *= random->nextFloat() * 0.2f;
			life = 0;
			flightTime = 0;
			return;
		} 

		else 
		{
			life++;
			// neoLegacy - like Java, a trident the player can pick up never despawns
			if (life == 20 * 60 && !(isTrident() && pickup == PICKUP_ALLOWED)) remove();
			return;
		}
	} 
	
	else 
	{
		flightTime++;
	}

	Vec3 *from = Vec3::newTemp(x, y, z);
	Vec3 *to = Vec3::newTemp(x + xd, y + yd, z + zd);
	HitResult *res = level->clip(from, to, false, true);

	from = Vec3::newTemp(x, y, z);
	to = Vec3::newTemp(x + xd, y + yd, z + zd);
	if (res != nullptr)
	{
		to = Vec3::newTemp(res->pos->x, res->pos->y, res->pos->z);
	}
	shared_ptr<Entity> hitEntity = nullptr;
	vector<shared_ptr<Entity> > *objects = level->getEntities(shared_from_this(), this->bb->expand(xd, yd, zd)->grow(1, 1, 1));
	double nearest = 0;
	for ( auto& e : *objects )
	{
		if (!e->isPickable() || (e == owner && flightTime < 5)) continue;
		// neoLegacy - a trident that already hit something flies on without hitting anything else (Java dealtDamage)
		if (tridentDealtDamage) continue;
		// neoLegacy - a piercing arrow never hits the same mob twice
		if (!piercedEntities.empty() && std::find(piercedEntities.begin(), piercedEntities.end(), e->entityId) != piercedEntities.end()) continue;

		float rr = 0.3f;
		AABB *bb = e->bb->grow(rr, rr, rr);
		HitResult *p = bb->clip(from, to);
		if (p != nullptr)
		{
			double dd = from->distanceTo(p->pos);
			if (dd < nearest || nearest == 0)
			{
				hitEntity = e;
				nearest = dd;
			}
			delete p;
		}
	}

	if (hitEntity != nullptr)
	{
		delete res;
		res = new HitResult(hitEntity);
	}

	if ( (res != nullptr) && (res->entity != nullptr) && res->entity->instanceof(eTYPE_PLAYER))
	{
		shared_ptr<Player> player = dynamic_pointer_cast<Player>(res->entity);
		// 4J: Check for owner being null
		if ( player->abilities.invulnerable || ((owner != nullptr) && (owner->instanceof(eTYPE_PLAYER) && !dynamic_pointer_cast<Player>(owner)->canHarmPlayer(player))))
		{
			res = nullptr;
		}
	}

	if (res != nullptr)
	{
		if (res->entity != nullptr)
		{
			float pow = Mth::sqrt(xd * xd + yd * yd + zd * zd);
			int dmg = (int) Mth::ceil(static_cast<float>(pow * baseDamage));

			if(isCritArrow()) dmg += random->nextInt(dmg / 2 + 2);

			// neoLegacy - Impaling on a thrown trident: +2.5 per level against a mob in water or rain (Bedrock)
			if (isTrident() && thrownItem != nullptr)
			{
				const int impaling = EnchantmentHelper::getEnchantmentLevel(Enchantment::impaling->id, thrownItem);
				if (impaling > 0) dmg += static_cast<int>(Mth::ceil(ImpalingEnchantment::getBonus(impaling, res->entity)));
			}

			DamageSource *damageSource = nullptr;
			if (owner == nullptr)
			{
				damageSource = DamageSource::arrow(dynamic_pointer_cast<Arrow>(shared_from_this()), shared_from_this());
			}
			else
			{
				damageSource = DamageSource::arrow(dynamic_pointer_cast<Arrow>(shared_from_this()), owner);
			}

			if(!res->entity->isInvulnerable())
			{
				// neoLegacy - a shot torch ignites every mob it hits (the Enderman exception only applies to Flame)
				if ((isOnFire() && res->entity->GetType() != eTYPE_ENDERMAN) || torchArrow)
				{
					res->entity->setOnFire(5);
				}
			}

			if(res->entity->hurt(damageSource, dmg))
			{
				// Firx for #67839 - Customer Encountered: Bows enchanted with "Flame" still set things on fire if pvp/attack animals is turned off
				// 4J Stu - We should not set the entity on fire unless we can cause some damage (this doesn't necessarily mean that the arrow hit lowered their health)
				// set targets on fire first because we want cooked
				// pork/chicken/steak

				if (res->entity->instanceof(eTYPE_LIVINGENTITY))
				{
					shared_ptr<LivingEntity> mob = dynamic_pointer_cast<LivingEntity>(res->entity);

					if (!level->isClientSide)
					{
						if (!isTrident()) mob->setArrowCount(mob->getArrowCount() + 1);
						applyArrowEffects(mob);
					}
					if (knockback > 0)
					{
						float pushLen = sqrt(xd * xd + zd * zd);
						if (pushLen > 0)
						{
							res->entity->push(xd * knockback * .6f / pushLen, 0.1, zd * knockback * .6f / pushLen);
						}
					}

					if (owner != nullptr)
					{
						ThornsEnchantment::doThornsAfterAttack(owner, mob, random);
					}

					if (owner != nullptr && res->entity != owner && owner->GetType() == eTYPE_SERVERPLAYER)
					{
						dynamic_pointer_cast<ServerPlayer>(owner)->connection->send(std::make_shared<GameEventPacket>(GameEventPacket::SUCCESSFUL_BOW_HIT, 0));
					}
				}

				// 4J : WESTY : For award, need to track if creeper was killed by arrow from the player.
				if (owner != nullptr && owner->instanceof(eTYPE_PLAYER)				// arrow owner is a player
					&&	!res->entity->isAlive()						// target is now dead
					&&	(res->entity->GetType() == eTYPE_CREEPER))	// target is a creeper

				{
					dynamic_pointer_cast<Player>(owner)->awardStat(
						GenericStats::arrowKillCreeper(),
						GenericStats::param_arrowKillCreeper()
						);
				}

				if (isTrident())
					playSound(eSoundType_ITEM_TRIDENT_PIERCE, 1.0f, 1.2f / (random->nextFloat() * 0.2f + 0.9f));
				else
					playSound( eSoundType_RANDOM_BOW_HIT, 1.0f, 1.2f / (random->nextFloat() * 0.2f + 0.9f));
				if (res->entity->GetType() != eTYPE_ENDERDRAGON)
				{
					if (isTrident())
					{
						// neoLegacy - Java trident (ThrownTrident.onHitEntity): it damages the first thing it hits, then
						// bounces off with its velocity scaled by (-0.01, -0.1, -0.01), cannot hit anything else, and falls
						// to the ground where the player can pick it up.
						tridentDealtDamage = true;
						xd *= -0.01;
						yd *= -0.1;
						zd *= -0.01;

						if (!level->isClientSide && thrownItem != nullptr)
						{
							// neoLegacy - Channeling: in a thunderstorm, a hit on a mob that is under open sky calls down lightning (Java onHitEntity)
							if (EnchantmentHelper::getEnchantmentLevel(Enchantment::channeling->id, thrownItem) > 0 && level->isThundering())
							{
								const int bx = Mth::floor(res->entity->x);
								const int by = Mth::floor(res->entity->y);
								const int bz = Mth::floor(res->entity->z);
								if (level->canSeeSky(bx, by, bz))
								{
									level->addGlobalEntity(std::make_shared<LightningBolt>(level, res->entity->x, res->entity->y, res->entity->z));
									playSound(eSoundType_ITEM_TRIDENT_THUNDER, 5.0f, 1.0f);
								}
							}

							// neoLegacy - Loyalty: a kill sends its drops and XP to the thrower
							if (getTridentLoyalty() > 0 && owner != nullptr && owner->instanceof(eTYPE_LIVINGENTITY)
								&& res->entity->instanceof(eTYPE_LIVINGENTITY) && !res->entity->isAlive())
							{
								TridentItem::captureLoyalDrops(dynamic_pointer_cast<LivingEntity>(owner), dynamic_pointer_cast<LivingEntity>(res->entity));
							}
						}
					}
					else
					{
						// neoLegacy - Piercing: the arrow flies on through pierceLevel extra mobs before it stops
						piercedEntities.push_back(res->entity->entityId);
						if (pierceLevel <= 0 || static_cast<int>(piercedEntities.size()) > pierceLevel) remove();
					}
				}

				// neoLegacy Added - Explosive
				if (getExplosiveLevel() > 0)
				{
					ExplosiveEnchantment::triggerExplosion(level, owner, x, y, z, getExplosiveLevel());
				}
			}			
			else
			{
				xd *= -0.1f;
				yd *= -0.1f;
				zd *= -0.1f;
				yRot += 180;
				yRotO += 180;
				flightTime = 0;
			}
			
			delete damageSource;
		}
		else
		{
			// neoLegacy - Torched: the torch is planted where it hit (or dropped), and the arrow is gone
			if (torchArrow)
			{
				if (!level->isClientSide) landTorch(res->x, res->y, res->z, res->f);
				remove();
				delete res;
				return;
			}

			xTile = res->x;
			yTile = res->y;
			zTile = res->z;
			lastTile = level->getTile(xTile, yTile, zTile);
			lastData = level->getData(xTile, yTile, zTile);
			xd = static_cast<float>(res->pos->x - x);
			yd = static_cast<float>(res->pos->y - y);
			zd = static_cast<float>(res->pos->z - z);
			float dd = static_cast<float>(sqrt(xd * xd + yd * yd + zd * zd));
			// 4J added check - zero dd here was creating NaNs
			if( dd > 0.0001f )
			{
				x -= (xd / dd) * 0.05f;
				y -= (yd / dd) * 0.05f;
				z -= (zd / dd) * 0.05f;
			}

			if (isTrident())
				playSound(eSoundType_ITEM_TRIDENT_GROUND_IMPACT, 1.0f, 1.2f / (random->nextFloat() * 0.2f + 0.9f));
			else
				playSound(eSoundType_RANDOM_BOW_HIT, 1.0f, 1.2f / (random->nextFloat() * 0.2f + 0.9f));
			inGround = true;
			shakeTime = 7;
			setCritArrow(false);

			// neoLegacy Added - Explosive
			if (getExplosiveLevel() > 0)
			{
				ExplosiveEnchantment::triggerExplosion(level, owner, res->pos->x, res->pos->y, res->pos->z, getExplosiveLevel());
			}

			if (lastTile != 0)
			{
				Tile::tiles[lastTile]->entityInside(level, xTile, yTile, zTile, shared_from_this() );
			}
		}
	}
	delete res;

	if(isCritArrow())
	{
		for (int i = 0; i < 4; i++)
		{
			level->addParticle(eParticleType_crit, x + xd * i / 4.0f, y + yd * i / 4.0f, z + zd * i / 4.0f, -xd, -yd + 0.2, -zd);
		}
	}

	x += xd;
	y += yd;
	z += zd;

	double sd = sqrt(xd * xd + zd * zd);
	yRot = static_cast<float>(atan2(xd, zd) * 180 / PI);
	xRot = static_cast<float>(atan2(yd, sd) * 180 / PI);

	while (xRot - xRotO < -180)
		xRotO -= 360;
	while (xRot - xRotO >= 180)
		xRotO += 360;

	while (yRot - yRotO < -180)
		yRotO -= 360;
	while (yRot - yRotO >= 180)
		yRotO += 360;

	xRot = xRotO + (xRot - xRotO) * 0.2f;
	yRot = yRotO + (yRot - yRotO) * 0.2f;


	float inertia = 0.99f;
	float gravity = 0.05f;

	if (isInWater())
	{
		for (int i = 0; i < 4; i++)
		{
			float s = 1 / 4.0f;
			level->addParticle(eParticleType_bubble, x - xd * s, y - yd * s, z - zd * s, xd, yd, zd);
		}
		inertia = 0.80f;
	}

	xd *= inertia;
	yd *= inertia;
	zd *= inertia;
	yd -= gravity;

	setPos(x, y, z);

	checkInsideTiles();
}

void Arrow::addAdditonalSaveData(CompoundTag *tag)
{
	tag->putShort(L"xTile", static_cast<short>(xTile));
	tag->putShort(L"yTile", static_cast<short>(yTile));
	tag->putShort(L"zTile", static_cast<short>(zTile));
	tag->putByte(L"inTile", static_cast<byte>(lastTile));
	tag->putByte(L"inData", static_cast<byte>(lastData));
	tag->putByte(L"shake", static_cast<byte>(shakeTime));
	tag->putByte(L"inGround", static_cast<byte>(inGround ? 1 : 0));
	tag->putByte(L"pickup", static_cast<byte>(pickup));
	tag->putDouble(L"damage", baseDamage);
	tag->putByte(L"ArrowType", static_cast<byte>(getArrowType()));
	tag->putInt(L"Potion", getPotionValue());
	if (isTrident())
	{
		tag->putInt(L"TridentItem", getTridentItemId());
		tag->putInt(L"TridentDamage", getTridentDamage());
		tag->putInt(L"TridentSlot", tridentSlot);
		if (thrownItem != nullptr) tag->putCompound(L"ThrownItem", thrownItem->save(new CompoundTag()));
	}
	if (customEffectId >= 0)
	{
		tag->putInt(L"CustomEffect", customEffectId);
		tag->putInt(L"CustomEffectDuration", customEffectDuration);
		tag->putInt(L"CustomEffectAmplifier", customEffectAmplifier);
	}
	tag->putByte(L"pierce", static_cast<byte>(pierceLevel));
	tag->putByte(L"torch", static_cast<byte>(torchArrow ? 1 : 0));
	tag->putByte(L"looting", static_cast<byte>(lootingLevel + 1));	// stored +1 so that "not set" (-1) is 0 and no sign handling is needed
}

void Arrow::readAdditionalSaveData(CompoundTag *tag)
{
	xTile = tag->getShort(L"xTile");
	yTile = tag->getShort(L"yTile");
	zTile = tag->getShort(L"zTile");
	lastTile = tag->getByte(L"inTile") & 0xff;
	lastData = tag->getByte(L"inData") & 0xff;
	shakeTime = tag->getByte(L"shake") & 0xff;
	inGround = tag->getByte(L"inGround") == 1;
	if (tag->contains(L"damage"))
	{
		baseDamage = tag->getDouble(L"damage");
	}
	if (tag->contains(L"ArrowType"))
	{
		setArrowType(tag->getByte(L"ArrowType"), tag->getInt(L"Potion"));
		if (tag->contains(L"CustomEffect")) setCustomEffect(tag->getInt(L"CustomEffect"), tag->getInt(L"CustomEffectDuration"), tag->getInt(L"CustomEffectAmplifier"));
	}
	if (tag->contains(L"TridentItem")) setTridentItem(tag->getInt(L"TridentItem"), tag->getInt(L"TridentDamage"));
	if (tag->contains(L"TridentSlot")) tridentSlot = tag->getInt(L"TridentSlot");
	if (tag->contains(L"ThrownItem")) thrownItem = ItemInstance::fromTag(tag->getCompound(L"ThrownItem"));

	if (tag->contains(L"pierce")) pierceLevel = static_cast<int>(tag->getByte(L"pierce"));
	if (tag->contains(L"torch")) torchArrow = tag->getByte(L"torch") == 1;
	if (tag->contains(L"looting")) lootingLevel = (tag->getByte(L"looting") & 0xff) - 1;

	if (tag->contains(L"pickup"))
	{
		pickup = tag->getByte(L"pickup");
	}
	else if (tag->contains(L"player"))
	{
		pickup = tag->getBoolean(L"player") ? PICKUP_ALLOWED : PICKUP_DISALLOWED;
	}
}

void Arrow::playerTouch(shared_ptr<Player> player)
{
	// neoLegacy - a trident flying back to its owner can be picked up on the way (Loyalty)
	if (level->isClientSide || !(inGround || isTridentReturning()) || shakeTime > 0) return;

	bool bRemove = pickup == PICKUP_ALLOWED || (pickup == PICKUP_CREATIVE_ONLY && player->abilities.instabuild);

	if (pickup == PICKUP_ALLOWED)
	{
		shared_ptr<ItemInstance> pickupItem = getPickupItem();
		bool added = false;

		// neoLegacy - Better Tridents: a thrown trident goes back into the slot it was thrown from, when that slot is empty.
		if (isTrident() && tridentSlot >= 0 && static_cast<unsigned int>(tridentSlot) < player->inventory->getContainerSize()
			&& player->inventory->getItem(static_cast<unsigned int>(tridentSlot)) == nullptr)
		{
			player->inventory->setItem(static_cast<unsigned int>(tridentSlot), pickupItem);
			added = true;
		}

		if (!added && !player->inventory->add(pickupItem))
		{
			bRemove = false;
		}
	}

	if (bRemove)
	{
		playSound(eSoundType_RANDOM_POP, 0.2f, ((random->nextFloat() - random->nextFloat()) * 0.7f + 1.0f) * 2.0f);
		player->take(shared_from_this(), 1);
		remove();
	}
}

bool Arrow::makeStepSound()
{
	return false;
}

float Arrow::getShadowHeightOffs()
{
	return 0;
}

void Arrow::setBaseDamage(double baseDamage)
{
	this->baseDamage = baseDamage;
}

double Arrow::getBaseDamage()
{
	return baseDamage;
}

void Arrow::setKnockback(int knockback)
{
	this->knockback = knockback;
}

bool Arrow::isAttackable()
{
	return false;
}

void Arrow::setCritArrow(bool critArrow)
{
	byte flags = entityData->getByte(ID_FLAGS);
	if (critArrow)
	{
		entityData->set(ID_FLAGS, static_cast<byte>(flags | FLAG_CRIT));
	}
	else
	{
		entityData->set(ID_FLAGS, static_cast<byte>(flags & ~FLAG_CRIT));
	}
}

bool Arrow::isCritArrow()
{
	byte flags = entityData->getByte(ID_FLAGS);
	return (flags & FLAG_CRIT) != 0;
}
void Arrow::setArrowType(int type, int potionValue)
{
	entityData->set(ID_ARROW_TYPE, static_cast<byte>(type));
	entityData->set(ID_POTION, type == TYPE_TIPPED ? potionValue : 0);
}

int Arrow::getArrowType()
{
	return entityData->getByte(ID_ARROW_TYPE);
}

int Arrow::getPotionValue()
{
	return entityData->getInteger(ID_POTION);
}

bool Arrow::isArrowItem(int itemId)
{
	return itemId == Item::arrow_Id || itemId == Item::spectral_arrow_Id || itemId == Item::tipped_arrow_Id;
}

void Arrow::setFromItem(shared_ptr<ItemInstance> item)
{
	if (item == nullptr || item->id == Item::arrow_Id)
	{
		setArrowType(TYPE_NORMAL);
	}
	else if (item->id == Item::spectral_arrow_Id)
	{
		setArrowType(TYPE_SPECTRAL);
	}
	else if (item->id == Item::tipped_arrow_Id)
	{
		setArrowType(TYPE_TIPPED, item->getAuxValue());
	}
}

void Arrow::setTridentItem(int itemId, int damage)
{
	entityData->set(ID_TRIDENT_ITEM, itemId);
	entityData->set(ID_TRIDENT_DAMAGE, damage);
}

bool Arrow::isTrident() { return entityData->getInteger(ID_TRIDENT_ITEM) > 0; }

// ---- Loyalty ---------------------------------------------------------------------------------------------------------------
void Arrow::setTridentLoyalty(int level) { entityData->set(ID_TRIDENT_LOYALTY, static_cast<byte>(level)); }
int Arrow::getTridentLoyalty() { return entityData->getByte(ID_TRIDENT_LOYALTY); }
bool Arrow::isTridentReturning() { return entityData->getByte(ID_TRIDENT_RETURNING) != 0; }
void Arrow::setTridentReturning(bool returning) { entityData->set(ID_TRIDENT_RETURNING, static_cast<byte>(returning ? 1 : 0)); }

void Arrow::startTridentReturn()
{
	setTridentReturning(true);
	inGround = false;
	shakeTime = 0;
	tridentReturnTicks = 0;
}

// Java ThrownTrident.tick, loyalty branch: with no physics (it passes through blocks) the trident drifts toward its owner's eyes,
// speeding up by 0.05 per loyalty level each tick. Both sides run it (the client knows the owner from the add-entity packet).
void Arrow::tickTridentReturn()
{
	shared_ptr<Entity> target = owner;

	// Owner gone, dead, or in another dimension: drop the trident where it is (Java: isAcceptableReturnOwner).
	// (The owner is not saved with the arrow, so a loyal trident that was in flight across a save also lands here.)
	if (target == nullptr || !target->isAlive() || target->level != level)
	{
		if (!level->isClientSide)
		{
			if (pickup == PICKUP_ALLOWED) spawnAtLocation(getPickupItem(), 0.1f);
			remove();
		}
		return;
	}

	const int loyalty = getTridentLoyalty();
	const double ex = target->x - x;
	const double ey = (target->y + target->getHeadHeight()) - y;
	const double ez = target->z - z;
	const double dist = sqrt(ex * ex + ey * ey + ez * ez);

	y += ey * 0.015 * loyalty;
	if (dist > 0.0001)
	{
		const double accel = 0.05 * loyalty;
		xd = xd * 0.95 + ex / dist * accel;
		yd = yd * 0.95 + ey / dist * accel;
		zd = zd * 0.95 + ez / dist * accel;
	}
	x += xd;
	y += yd;
	z += zd;
	setPos(x, y, z);

	// keep pointing the way it flies
	const double sd = sqrt(xd * xd + zd * zd);
	yRotO = yRot;
	xRotO = xRot;
	yRot = static_cast<float>(atan2(xd, zd) * 180 / PI);
	xRot = static_cast<float>(atan2(yd, sd) * 180 / PI);

	if (tridentReturnTicks == 0)
	{
		playSound(eSoundType_ITEM_TRIDENT_RETURN, 10.0f, 1.0f);
	}
	tridentReturnTicks++;
}
int Arrow::getTridentItemId() { return entityData->getInteger(ID_TRIDENT_ITEM); }
int Arrow::getTridentDamage() { return entityData->getInteger(ID_TRIDENT_DAMAGE); }

shared_ptr<ItemInstance> Arrow::getPickupItem()
{
	if (isTrident())
	{
		// neoLegacy - hand back the thrown stack itself (enchantments, name, damage) when it is known
		if (thrownItem != nullptr) return thrownItem->copy();
		return std::make_shared<ItemInstance>(getTridentItemId(), 1, getTridentDamage());
	}
	switch (getArrowType())
	{
	case TYPE_SPECTRAL:
		return std::make_shared<ItemInstance>(Item::spectral_arrow, 1);
	case TYPE_TIPPED:
		return std::make_shared<ItemInstance>(Item::tipped_arrow_Id, 1, getPotionValue());
	default:
		return std::make_shared<ItemInstance>(Item::arrow, 1);
	}
}

void Arrow::applyArrowEffects(shared_ptr<LivingEntity> mob)
{
	int arrowType = getArrowType();
	if (arrowType == TYPE_SPECTRAL)
	{
		mob->addEffect(new MobEffectInstance(MobEffect::glowing->id, SPECTRAL_GLOW_DURATION, 0));
	}
	else if (arrowType == TYPE_TIPPED)
	{
		if (customEffectId >= 0)
		{
			mob->addEffect(new MobEffectInstance(customEffectId, customEffectDuration, customEffectAmplifier));
			return;
		}
		vector<MobEffectInstance *> *effects = PotionBrewing::getEffects(getPotionValue(), false);
		if (effects == nullptr) return;
		for (auto &effect : *effects)
		{
			MobEffect *mobEffect = MobEffect::effects[effect->getId()];
			if (mobEffect != nullptr)
			{
				if (mobEffect->isInstantenous())
				{
					mobEffect->applyInstantenousEffect(dynamic_pointer_cast<LivingEntity>(owner), mob, effect->getAmplifier(), 1.0);
				}
				else
				{
					mob->addEffect(new MobEffectInstance(effect->getId(), max(effect->getDuration() / 8, 1), effect->getAmplifier()));
				}
			}
			delete effect;
		}
		delete effects;
	}
}

void Arrow::setCustomEffect(int effectId, int duration, int amplifier)
{
	customEffectId = effectId;
	customEffectDuration = duration;
	customEffectAmplifier = amplifier;
}


// neoLegacy Added - Torched. The block that was hit is (hitX, hitY, hitZ) and `face` is the side of it that was struck.
void Arrow::landTorch(int hitX, int hitY, int hitZ, int face)
{
	int x = hitX, y = hitY, z = hitZ;
	if (face == 0) y--;
	if (face == 1) y++;
	if (face == 2) z--;
	if (face == 3) z++;
	if (face == 4) x--;
	if (face == 5) x++;

	bool placed = false;
	// a torch cannot hang from the underside of a block
	if (face != 0 && y > 0 && y < Level::maxBuildHeight - 1 && level->mayPlace(Tile::torch_Id, x, y, z, false, face, nullptr, nullptr))
	{
		int data = Tile::torch->getPlacedOnFaceDataValue(level, x, y, z, face, 0.5f, 0.5f, 0.5f, 0);
		if (level->setTileAndData(x, y, z, Tile::torch_Id, data, Tile::UPDATE_ALL) && level->getTile(x, y, z) == Tile::torch_Id)
		{
			placed = true;
			level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, Tile::torch->soundType->getPlaceSound(), (Tile::torch->soundType->getVolume() + 1) / 2, Tile::torch->soundType->getPitch() * 0.8f);
		}
	}
	if (!placed)
	{
		spawnAtLocation(std::make_shared<ItemInstance>(Tile::torch, 1), 0.1f);
	}
}

// neoLegacy Added
void Arrow::setExplosiveLevel(int level)
{
	explosiveLevel = level;
}

int Arrow::getExplosiveLevel()
{
	return explosiveLevel;
}
