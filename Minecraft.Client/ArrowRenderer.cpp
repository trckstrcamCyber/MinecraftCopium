#include "stdafx.h"
#include "ArrowRenderer.h"
#include "../Minecraft.World/net.minecraft.world.entity.projectile.h"
#include "../Minecraft.World/Mth.h"
#include "../Minecraft.World/net.minecraft.world.item.h"

// neoLegacy - thrown tridents (Arrow-backed) are drawn with the Java TridentModel: five boxes on a 32x32 texture sheet
// (pole, base and three spikes - see ThrownTridentRenderer / TridentModel in the Java reference). It used to draw four
// GL_LINES, which is why a thrown trident could not be seen. One entity texture per tier, picked by the trident's item id.
static ResourceLocation TRIDENT_LOCATION_NORMAL = ResourceLocation(TN_MOB_TRIDENT);
static ResourceLocation TRIDENT_LOCATION_IRON = ResourceLocation(TN_MOB_TRIDENT_IRON);
static ResourceLocation TRIDENT_LOCATION_COPPER = ResourceLocation(TN_MOB_TRIDENT_COPPER);
static ResourceLocation TRIDENT_LOCATION_ROSE_GOLD = ResourceLocation(TN_MOB_TRIDENT_ROSE_GOLD);
static ResourceLocation TRIDENT_LOCATION_DIAMOND = ResourceLocation(TN_MOB_TRIDENT_DIAMOND);
static ResourceLocation TRIDENT_LOCATION_NETHERITE = ResourceLocation(TN_MOB_TRIDENT_NETHERITE);

struct TridentCorner { float x, y, z; };

// One textured quad. Same convention as Java's ModelPart.Polygon: the corners a, b, c, d take the texels (u2,v1), (u1,v1), (u1,v2), (u2,v2).
// Culling is switched off by the caller, so the winding does not matter; the normal only feeds the lighting.
static void tridentPoly(Tesselator *t, float nx, float ny, float nz,
	const TridentCorner &a, const TridentCorner &b, const TridentCorner &c, const TridentCorner &d,
	float u1, float v1, float u2, float v2)
{
	const float inv = 1.0f / 32.0f;	// the trident sheet is 32x32
	t->begin();
	t->normal(nx, ny, nz);
	t->vertexUV(a.x, a.y, a.z, u2 * inv, v1 * inv);
	t->vertexUV(b.x, b.y, b.z, u1 * inv, v1 * inv);
	t->vertexUV(c.x, c.y, c.z, u1 * inv, v2 * inv);
	t->vertexUV(d.x, d.y, d.z, u2 * inv, v2 * inv);
	t->end();
}

// A model box: origin (x0,y0,z0), size (w,h,d), texture offset (tu,tv) - the standard Minecraft box layout, as in Java's ModelPart.Cube.
static void tridentBox(Tesselator *t, float x0, float y0, float z0, float w, float h, float d, float tu, float tv)
{
	const float x1 = x0 + w, y1 = y0 + h, z1 = z0 + d;
	const TridentCorner v0 = { x0, y0, z0 }, v1 = { x1, y0, z0 }, v2 = { x1, y1, z0 }, v3 = { x0, y1, z0 };
	const TridentCorner v4 = { x0, y0, z1 }, v5 = { x1, y0, z1 }, v6 = { x1, y1, z1 }, v7 = { x0, y1, z1 };

	const float f4 = tu, f5 = tu + d, f6 = tu + d + w, f7 = tu + d + w + w, f8 = tu + d + w + d, f9 = tu + d + w + d + w;
	const float f10 = tv, f11 = tv + d, f12 = tv + d + h;

	tridentPoly(t,  1, 0, 0, v5, v1, v2, v6, f6, f11, f8, f12);	// east  (+x)
	tridentPoly(t, -1, 0, 0, v0, v4, v7, v3, f4, f11, f5, f12);	// west  (-x)
	tridentPoly(t, 0, -1, 0, v5, v4, v0, v1, f5, f10, f6, f11);	// minimum y
	tridentPoly(t, 0,  1, 0, v2, v3, v7, v6, f6, f10, f7, f11);	// maximum y
	tridentPoly(t, 0, 0, -1, v1, v0, v3, v2, f5, f11, f6, f12);	// north (-z)
	tridentPoly(t, 0, 0,  1, v4, v5, v6, v7, f8, f11, f9, f12);	// south (+z)
}

ResourceLocation ArrowRenderer::ARROW_LOCATION = ResourceLocation(TN_ITEM_ARROWS);
ResourceLocation ArrowRenderer::SPECTRAL_ARROW_LOCATION = ResourceLocation(TN_ITEM_SPECTRAL_ARROW);
ResourceLocation ArrowRenderer::TIPPED_ARROW_LOCATION = ResourceLocation(TN_ITEM_TIPPED_ARROW);

void ArrowRenderer::render(shared_ptr<Entity> _arrow, double x, double y, double z, float rot, float a)
{
	// 4J - original version used generics and thus had an input parameter of type Arrow rather than shared_ptr<Entity>  we have here - 
	// do some casting around instead
	shared_ptr<Arrow> arrow = dynamic_pointer_cast<Arrow>(_arrow);
    bindTexture(_arrow); // 4J - was L"/item/arrows.png"

	// neoLegacy - a thrown trident: the Java TridentModel, rotated like ThrownTridentRenderer does
	// (yaw by yRot - 90 about Y, then by xRot + 90 about Z, so the spikes lead the way).
	if (arrow->isTrident())
	{
		float tYRot = arrow->yRot;
		float tXRot = arrow->xRot;
		const float tYRotO = arrow->yRotO;
		const float tXRotO = arrow->xRotO;
		if ((tYRot - tYRotO) > 180.0f) tYRot -= 360.0f;
		else if ((tYRot - tYRotO) < -180.0f) tYRot += 360.0f;
		if ((tXRot - tXRotO) > 180.0f) tXRot -= 360.0f;
		else if ((tXRot - tXRotO) < -180.0f) tXRot += 360.0f;

		glPushMatrix();
		glTranslatef(static_cast<float>(x), static_cast<float>(y), static_cast<float>(z));
		glRotatef(tYRotO + (tYRot - tYRotO) * a - 90, 0, 1, 0);
		glRotatef(tXRotO + (tXRot - tXRotO) * a + 90, 0, 0, 1);
		glEnable(GL_RESCALE_NORMAL);
		glDisable(GL_CULL_FACE);
		const float ts = 1.0f / 16.0f;	// the model is laid out in pixels
		glScalef(ts, ts, ts);

		Tesselator *tt = Tesselator::getInstance();
		tridentBox(tt, -0.5f, 2.0f, -0.5f, 1.0f, 25.0f, 1.0f, 0.0f, 6.0f);	// pole
		tridentBox(tt, -1.5f, 0.0f, -0.5f, 3.0f, 2.0f, 1.0f, 4.0f, 0.0f);	// base
		tridentBox(tt, -2.5f, -3.0f, -0.5f, 1.0f, 4.0f, 1.0f, 4.0f, 3.0f);	// left spike
		tridentBox(tt, -0.5f, -4.0f, -0.5f, 1.0f, 4.0f, 1.0f, 0.0f, 0.0f);	// middle spike
		tridentBox(tt, 1.5f, -3.0f, -0.5f, 1.0f, 4.0f, 1.0f, 4.0f, 3.0f);	// right spike (mirrored in Java; the boxes are 1 texel wide, so it looks the same)

		glEnable(GL_CULL_FACE);
		glDisable(GL_RESCALE_NORMAL);
		glPopMatrix();
		return;
	}

    glPushMatrix();

	float yRot = arrow->yRot;
	float xRot = arrow->xRot;
	float yRotO = arrow->yRotO;
	float xRotO = arrow->xRotO;
	if( ( yRot - yRotO ) > 180.0f ) yRot -= 360.0f;
	else if( ( yRot - yRotO ) < -180.0f ) yRot += 360.0f;
	if( ( xRot - xRotO ) > 180.0f ) xRot -= 360.0f;
	else if( ( xRot - xRotO ) < -180.0f ) xRot += 360.0f;

    glTranslatef(static_cast<float>(x), static_cast<float>(y), static_cast<float>(z));
    glRotatef(yRotO + (yRot - yRotO) * a - 90, 0, 1, 0);
    glRotatef(xRotO + (xRot - xRotO) * a, 0, 0, 1);

    Tesselator *t = Tesselator::getInstance();
    int type = 0;

    float u0 = 0 / 32.0f;
    float u1 = 16 / 32.0f;
    float v0 = (0 + type * 10) / 32.0f;
    float v1 = (5 + type * 10) / 32.0f;

    float u02 = 0 / 32.0f;
    float u12 = 5 / 32.0f;
    float v02 = (5 + type * 10) / 32.0f;
    float v12 = (10 + type * 10) / 32.0f;
    float ss = 0.9f / 16.0f;
    glEnable(GL_RESCALE_NORMAL);
    float shake = arrow->shakeTime-a;
    if (shake>0)
    {
        float pow = -Mth::sin(shake*3)*shake;
        glRotatef(pow, 0, 0, 1);
    }
    glRotatef(45, 1, 0, 0);
    glScalef(ss, ss, ss);

    glTranslatef(-4, 0, 0);

//    glNormal3f(ss, 0, 0);		// 4J - changed to use tesselator
    t->begin();
	t->normal(1,0,0);
    t->vertexUV(static_cast<float>(-7), static_cast<float>(-2), static_cast<float>(-2), (float)( u02), (float)( v02));
    t->vertexUV(static_cast<float>(-7), static_cast<float>(-2), static_cast<float>(+2), (float)( u12), (float)( v02));
    t->vertexUV(static_cast<float>(-7), static_cast<float>(+2), static_cast<float>(+2), (float)( u12), (float)( v12));
    t->vertexUV(static_cast<float>(-7), static_cast<float>(+2), static_cast<float>(-2), (float)( u02), (float)( v12));
    t->end();

//    glNormal3f(-ss, 0, 0);	// 4J - changed to use tesselator
    t->begin();
	t->normal(-1,0,0);
    t->vertexUV(static_cast<float>(-7), static_cast<float>(+2), static_cast<float>(-2), (float)( u02), (float)( v02));
    t->vertexUV(static_cast<float>(-7), static_cast<float>(+2), static_cast<float>(+2), (float)( u12), (float)( v02));
    t->vertexUV(static_cast<float>(-7), static_cast<float>(-2), static_cast<float>(+2), (float)( u12), (float)( v12));
    t->vertexUV(static_cast<float>(-7), static_cast<float>(-2), static_cast<float>(-2), (float)( u02), (float)( v12));
    t->end();

    for (int i = 0; i < 4; i++)
	{

        glRotatef(90, 1, 0, 0);
//        glNormal3f(0, 0, ss);		// 4J - changed to use tesselator
        t->begin();
		t->normal(0,0,1);
        t->vertexUV(static_cast<float>(-8), static_cast<float>(-2), static_cast<float>(0), (float)( u0), (float)( v0));
        t->vertexUV(static_cast<float>(+8), static_cast<float>(-2), static_cast<float>(0), (float)( u1), (float)( v0));
        t->vertexUV(static_cast<float>(+8), static_cast<float>(+2), static_cast<float>(0), (float)( u1), (float)( v1));
        t->vertexUV(static_cast<float>(-8), static_cast<float>(+2), static_cast<float>(0), (float)( u0), (float)( v1));
        t->end();
    }
    glDisable(GL_RESCALE_NORMAL);
    glPopMatrix();
}

ResourceLocation *ArrowRenderer::getTextureLocation(shared_ptr<Entity> mob)
{
	shared_ptr<Arrow> arrow = dynamic_pointer_cast<Arrow>(mob);
	if (arrow != nullptr)
	{
		// neoLegacy - one entity texture per trident tier
		if (arrow->isTrident())
		{
			switch (arrow->getTridentItemId())
			{
			case Item::trident_Id:			return &TRIDENT_LOCATION_IRON;
			case Item::copper_trident_Id:	return &TRIDENT_LOCATION_COPPER;
			case Item::rose_gold_trident_Id:	return &TRIDENT_LOCATION_ROSE_GOLD;
			case Item::diamond_trident_Id:	return &TRIDENT_LOCATION_DIAMOND;
			case Item::netherite_trident_Id:	return &TRIDENT_LOCATION_NETHERITE;
			default:						return &TRIDENT_LOCATION_NORMAL;
			}
		}
		if (arrow->getArrowType() == Arrow::TYPE_SPECTRAL) return &SPECTRAL_ARROW_LOCATION;
		if (arrow->getArrowType() == Arrow::TYPE_TIPPED) return &TIPPED_ARROW_LOCATION;
	}
    return &ARROW_LOCATION;
}