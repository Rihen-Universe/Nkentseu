// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    NKRenderer/Mesh/NkPrimitiveData.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// Les constructeurs des primitives (voir NkPrimitiveData.h). Les corps viennent MOT POUR MOT de NkMeshSystem.cpp
// (BuildSphereData, BuildIcosphereData, les blocs PLANE et QUAD de BuildPrimitives, CreateCylinderMesh,
// CreateConeMesh, CreateTorusMesh, CreateCapsuleMesh et NkPushCapDisc), avec les memes fonctions de calcul
// (sinf, cosf, sqrtf, atan2f, asinf de <cmath>) et la meme constante NK_PI : c'est ce qui garde les maillages
// identiques au bit. Passer a NkSin/NkCos serait un autre changement, avec son propre banc.
// Contre-epreuve du banc d'empreintes : NK_PRIMITIVE_MUTATION=sphere-pole (le sinus des poles n'est plus force a 0).
// -----------------------------------------------------------------------------
#include "NkPrimitiveData.h"
#include "NkCubeAtlas.h" // le cube : NkBuildCubeData
#include "NKPlatform/NkEnv.h"
#include <cmath>

#ifndef NK_PI
#define NK_PI 3.14159265358979323846f
#endif

namespace nkentseu {
	namespace renderer {

		namespace {
			// La meme que celle de NkMeshSystem.cpp (blanc opaque : 0xFFFFFFFF).
			inline uint32 PackColor(uint8 r, uint8 g, uint8 b, uint8 a = 255) {
				return ((uint32)a << 24) | ((uint32)b << 16) | ((uint32)g << 8) | r;
			}

			bool MutationPrimitive(const char *name) {
				const char *m = env::GetEnvVar("NK_PRIMITIVE_MUTATION");
				if (m == nullptr || name == nullptr)
					return false;
				while (*m != 0 && *m == *name) {
					++m;
					++name;
				}
				return *m == 0 && *name == 0;
			}

			// Les chapeaux sont emis dans les deux sens : visibles quelle que soit la politique de culling.
			void NkPushCapDisc(NkVector<NkVertex3D> &v, NkVector<uint32> &idx, float32 y, float32 radius, float32 ny,
							   uint32 segs, uint32 white) {
				const uint32 base = (uint32)v.Size();
				NkVertex3D ctr;
				ctr.pos = {0.f, y, 0.f};
				ctr.normal = {0.f, ny, 0.f};
				ctr.tangent = {1.f, 0.f, 0.f};
				ctr.uv = {0.5f, 0.5f};
				ctr.color = white;
				v.PushBack(ctr);
				for (uint32 s2 = 0; s2 <= segs; s2++) {
					float32 a = 2.f * NK_PI * s2 / segs;
					NkVertex3D b;
					b.pos = {cosf(a) * radius, y, sinf(a) * radius};
					b.normal = {0.f, ny, 0.f};
					b.tangent = {-sinf(a), 0.f, cosf(a)};
					b.uv = {0.5f + cosf(a) * 0.5f, 0.5f + sinf(a) * 0.5f};
					b.color = white;
					v.PushBack(b);
				}
				for (uint32 s2 = 0; s2 < segs; s2++) {
					idx.PushBack(base);
					idx.PushBack(base + 1 + s2);
					idx.PushBack(base + 2 + s2);
					idx.PushBack(base);
					idx.PushBack(base + 2 + s2);
					idx.PushBack(base + 1 + s2);
				}
			}
		} // namespace

		void NkBuildSphereData(uint32 stacks, uint32 slices, NkVector<NkVertex3D> &v, NkVector<uint32> &idx) {
			const bool mutation = MutationPrimitive("sphere-pole");
			uint32 white = PackColor(255, 255, 255);
			for (uint32 i = 0; i <= stacks; i++) {
				const bool pole = (i == 0 || i == stacks);
				float32 phi = NK_PI * i / stacks;
				// sinf(NK_PI) vaut 1.2e-16, pas 0 : au pole sud les sommets se retrouvent
				// disperses sur ~6e-17 unite au lieu d'etre exactement confondus. C'est
				// invisible a l'oeil mais cela met en echec toute soudure/comparaison
				// exacte de positions (edition, deduplication). On force la valeur exacte.
				// Contre-epreuve « sphere-pole » : le sinus des poles n'est plus force a 0 (au pole sud, sinf(NK_PI)
				// vaut -8,7e-8 : les sommets s'ecartent, l'empreinte change). Le cosinus forcé, lui, ne suffirait pas :
				// cosf(NK_PI) arrondi vaut deja exactement -1.
				float32 sp = (pole && !mutation) ? 0.f : sinf(phi);
				float32 cp = (i == 0) ? 1.f : ((i == stacks) ? -1.f : cosf(phi));
				for (uint32 j = 0; j <= slices; j++) {
					float32 theta = 2 * NK_PI * j / slices;
					float32 x = sp * cosf(theta);
					float32 y = cp;
					float32 z = sp * sinf(theta);
					NkVertex3D vt;
					vt.pos = {x * 0.5f, y * 0.5f, z * 0.5f};
					vt.normal = pole ? NkVec3f{0.f, cp, 0.f} : NkVec3f{x, y, z};
					vt.tangent = {-sinf(theta), 0, cosf(theta)};
					// COUTURE : la colonne j=0 (u=0) et la colonne j=slices (u=1) occupent la
					// MEME position -> le dedoublement est VOULU et obligatoire. Une sphere
					// fermee ne peut pas porter un depliage UV continu (il faut couper quelque
					// part) ; sans cette colonne dupliquee, u sauterait de 1 a 0 a l'interieur
					// d'un triangle et les derivees d'UV feraient choisir le mip le plus grossier
					// sur toute une bande -> trait flou visible. Les modeleurs courants font exactement pareil.
					//
					// AUX POLES : u decale d'un demi-pas. Les deux sommets de base du triangle
					// polaire portent u=j/slices et u=(j+1)/slices ; centrer le sommet du pole
					// entre les deux evite l'etirement en eventail de la texture au sommet.
					vt.uv = {pole ? ((float32)j + 0.5f) / slices : (float32)j / slices, 1.f - (float32)i / stacks};
					vt.color = white;
					v.PushBack(vt);
				}
			}
			// Les rangees polaires sont degenerees : leurs slices+1 sommets sont confondus.
			// Emettre le quad complet y produit un triangle d'aire nulle (64 sur 2048 en
			// 32x32, soit 3,1 % de la charge de sommets pour zero pixel). On emet un
			// EVENTAIL au pole, comme le font les modeleurs courants.
			const uint32 S1 = slices + 1;
			for (uint32 i = 0; i < stacks; i++)
				for (uint32 j = 0; j < slices; j++) {
					const uint32 b = i * S1 + j;
					if (i == 0) {
						// Eventail nord : (pole_j, base_j, base_j+1). Le sommet polaire
						// choisi est b (u = (j+0.5)/slices), centre entre les deux bases.
						idx.PushBack(b);
						idx.PushBack(b + S1);
						idx.PushBack(b + S1 + 1);
					} else if (i + 1 == stacks) {
						// Eventail sud : (haut_j, pole_j, haut_j+1).
						idx.PushBack(b);
						idx.PushBack(b + S1);
						idx.PushBack(b + 1);
					} else {
						idx.PushBack(b);
						idx.PushBack(b + S1);
						idx.PushBack(b + 1);
						idx.PushBack(b + 1);
						idx.PushBack(b + S1);
						idx.PushBack(b + S1 + 1);
					}
				}
		}

		void NkBuildIcosphereData(uint32 subs, NkVector<NkVertex3D> &v, NkVector<uint32> &idx) {
			// Icosahedron base
			float32 phi = (1.f + sqrtf(5.f)) * 0.5f;
			float32 d = 1.f / sqrtf(1.f + phi * phi);
			float32 p = phi * d;
			NkVec3f base[12] = {{-d, p, 0},	 {d, p, 0},	 {-d, -p, 0}, {d, -p, 0}, {0, -d, p},  {0, d, p},
								{0, -d, -p}, {0, d, -p}, {p, 0, -d},  {p, 0, d},  {-p, 0, -d}, {-p, 0, d}};
			uint32 baseFaces[20][3] = {{0, 11, 5}, {0, 5, 1},  {0, 1, 7},	{0, 7, 10}, {0, 10, 11},
									   {1, 5, 9},  {5, 11, 4}, {11, 10, 2}, {10, 7, 6}, {7, 1, 8},
									   {3, 9, 4},  {3, 4, 2},  {3, 2, 6},	{3, 6, 8},	{3, 8, 9},
									   {4, 9, 5},  {2, 4, 11}, {6, 2, 10},	{8, 6, 7},	{9, 8, 1}};
			uint32 white = PackColor(255, 255, 255);
			for (auto &p3 : base) {
				float32 l = sqrtf(p3.x * p3.x + p3.y * p3.y + p3.z * p3.z);
				NkVertex3D vt;
				vt.pos = {p3.x / l * 0.5f, p3.y / l * 0.5f, p3.z / l * 0.5f};
				vt.normal = {p3.x / l, p3.y / l, p3.z / l};
				// TANGENTE : elle manquait -- le TBN du shader se construisait
				// sur un vecteur nul et l'eclairage partait en vrille. Direction
				// de la longitude, comme la sphere UV ; aux poles (x=z=0), +X.
				{
					const float32 tl = sqrtf(p3.x * p3.x + p3.z * p3.z);
					if (tl > 1e-6f)
						vt.tangent = {-p3.z / tl, 0.f, p3.x / tl};
					else
						vt.tangent = {1.f, 0.f, 0.f};
				}
				vt.uv = {(atan2f(p3.z, p3.x) / (2 * NK_PI) + 0.5f), (asinf(p3.y / l) / NK_PI + 0.5f)};
				vt.color = white;
				v.PushBack(vt);
			}
			// ENROULEMENT INVERSE au moment de l'emission : la table des faces
			// est la table classique de l'icosaedre, anti-horaire vue de
			// l'exterieur (convention OpenGL) -- or NOS faces avant sont
			// HORAIRES (sphere UV, cylindre, cone : tous horaires). Emise telle
			// quelle, l'icosphere montrait son envers : eclairage inverse.
			for (auto &f : baseFaces) {
				idx.PushBack(f[0]);
				idx.PushBack(f[2]);
				idx.PushBack(f[1]);
			}
			// TODO: subdivisions
			(void)subs;
		}

		void NkBuildPlaneData(NkVector<NkVertex3D> &v, NkVector<uint32> &idx) {
			NkVertex3D verts[4];
			verts[0] = {{-0.5f, 0, 0.5f}, {0, 1, 0}, {1, 0, 0}, {0, 1}, {0, 1}, PackColor(255, 255, 255)};
			verts[1] = {{0.5f, 0, 0.5f}, {0, 1, 0}, {1, 0, 0}, {1, 1}, {1, 1}, PackColor(255, 255, 255)};
			verts[2] = {{0.5f, 0, -0.5f}, {0, 1, 0}, {1, 0, 0}, {1, 0}, {1, 0}, PackColor(255, 255, 255)};
			verts[3] = {{-0.5f, 0, -0.5f}, {0, 1, 0}, {1, 0, 0}, {0, 0}, {0, 0}, PackColor(255, 255, 255)};
			const uint32 i6[6] = {0, 2, 1, 0, 3, 2};
			for (uint32 k = 0; k < 4; ++k)
				v.PushBack(verts[k]);
			for (uint32 k = 0; k < 6; ++k)
				idx.PushBack(i6[k]);
		}

		void NkBuildQuadData(NkVector<NkVertex3D> &v, NkVector<uint32> &idx) {
			NkVertex3D verts[4];
			verts[0] = {{-1, -1, 0}, {0, 0, 1}, {1, 0, 0}, {0, 0}, {0, 0}, PackColor(255, 255, 255)};
			verts[1] = {{1, -1, 0}, {0, 0, 1}, {1, 0, 0}, {1, 0}, {1, 0}, PackColor(255, 255, 255)};
			verts[2] = {{1, 1, 0}, {0, 0, 1}, {1, 0, 0}, {1, 1}, {1, 1}, PackColor(255, 255, 255)};
			verts[3] = {{-1, 1, 0}, {0, 0, 1}, {1, 0, 0}, {0, 1}, {0, 1}, PackColor(255, 255, 255)};
			const uint32 i6[6] = {0, 1, 2, 0, 2, 3};
			for (uint32 k = 0; k < 4; ++k)
				v.PushBack(verts[k]);
			for (uint32 k = 0; k < 6; ++k)
				idx.PushBack(i6[k]);
		}

		void NkBuildCylinderData(uint32 segs, NkVector<NkVertex3D> &v, NkVector<uint32> &idx) {
			if (segs < 3)
				segs = 3;
			if (segs > 256)
				segs = 256;
			const uint32 white = PackColor(255, 255, 255);
			for (uint32 s2 = 0; s2 <= segs; s2++) {
				float32 a = 2.f * NK_PI * s2 / segs;
				float32 c = cosf(a), sn = sinf(a);
				NkVertex3D top, bot;
				top.pos = {c * 0.5f, 0.5f, sn * 0.5f};
				top.normal = {c, 0, sn};
				top.tangent = {-sn, 0, c};
				top.uv = {(float32)s2 / segs, 0};
				top.color = white;
				bot = top;
				bot.pos = {c * 0.5f, -0.5f, sn * 0.5f};
				bot.uv = {(float32)s2 / segs, 1};
				v.PushBack(top);
				v.PushBack(bot);
			}
			for (uint32 s2 = 0; s2 < segs; s2++) {
				uint32 b = s2 * 2;
				idx.PushBack(b);
				idx.PushBack(b + 1);
				idx.PushBack(b + 2);
				idx.PushBack(b + 1);
				idx.PushBack(b + 3);
				idx.PushBack(b + 2);
			}
			// FERME : les deux chapeaux (c'etait un tube ouvert, Rihen).
			NkPushCapDisc(v, idx, 0.5f, 0.5f, 1.f, segs, white);
			NkPushCapDisc(v, idx, -0.5f, 0.5f, -1.f, segs, white);
		}

		void NkBuildConeData(uint32 segs, NkVector<NkVertex3D> &v, NkVector<uint32> &idx) {
			if (segs < 3)
				segs = 3;
			if (segs > 256)
				segs = 256;
			const uint32 white = PackColor(255, 255, 255);
			NkVertex3D tip;
			tip.pos = {0, 0.5f, 0};
			tip.normal = {0, 1, 0};
			tip.tangent = {1, 0, 0};
			tip.uv = {0.5f, 0.f};
			tip.color = white;
			v.PushBack(tip);
			for (uint32 s2 = 0; s2 <= segs; s2++) {
				float32 a = 2 * NK_PI * s2 / segs;
				NkVertex3D b;
				b.pos = {cosf(a) * 0.5f, -0.5f, sinf(a) * 0.5f};
				b.normal = {cosf(a), 0.5f, sinf(a)};
				b.tangent = {-sinf(a), 0.f, cosf(a)};
				b.uv = {(float32)s2 / segs, 1.f};
				b.color = white;
				v.PushBack(b);
			}
			for (uint32 s2 = 0; s2 < segs; s2++) {
				idx.PushBack(0);
				idx.PushBack(s2 + 1);
				idx.PushBack(s2 + 2);
			}
			// FERME : la base (elle manquait).
			NkPushCapDisc(v, idx, -0.5f, 0.5f, -1.f, segs, white);
		}

		void NkBuildTorusData(uint32 majorSegs, uint32 minorSegs, float32 minorRadius, NkVector<NkVertex3D> &v,
							  NkVector<uint32> &idx, float32 *minorRadiusOut) {
			if (majorSegs < 3)
				majorSegs = 3;
			if (majorSegs > 256)
				majorSegs = 256;
			if (minorSegs < 3)
				minorSegs = 3;
			if (minorSegs > 128)
				minorSegs = 128;
			float32 rMin = minorRadius; // rayon INTERNE demande (Rihen)
			if (rMin < 0.02f)
				rMin = 0.02f;
			if (rMin > 0.45f)
				rMin = 0.45f;
			if (minorRadiusOut != nullptr)
				*minorRadiusOut = rMin;
			const float32 rMajor = 0.5f - rMin;
			const uint32 white = PackColor(255, 255, 255);
			for (uint32 j = 0; j <= minorSegs; j++) {
				const float32 ph = 2.f * NK_PI * j / minorSegs;
				const float32 cp = cosf(ph), sp = sinf(ph);
				for (uint32 i = 0; i <= majorSegs; i++) {
					const float32 th = 2.f * NK_PI * i / majorSegs;
					const float32 ct = cosf(th), st2 = sinf(th);
					NkVertex3D p2;
					p2.pos = {(rMajor + rMin * cp) * ct, rMin * sp, (rMajor + rMin * cp) * st2};
					p2.normal = {cp * ct, sp, cp * st2};
					p2.tangent = {-st2, 0.f, ct};
					p2.uv = {(float32)i / majorSegs, (float32)j / minorSegs};
					p2.color = white;
					v.PushBack(p2);
				}
			}
			// ENROULEMENT HORAIRE vu de l'exterieur (nos faces avant, comme la
			// sphere UV) : l'ancien ordre (a, b, a+1) etait anti-horaire -- le
			// tore montrait son envers et l'eclairage semblait inverse alors
			// que les normales, elles, etaient justes.
			for (uint32 j = 0; j < minorSegs; j++)
				for (uint32 i = 0; i < majorSegs; i++) {
					const uint32 a = j * (majorSegs + 1) + i;
					const uint32 b = a + majorSegs + 1;
					idx.PushBack(a);
					idx.PushBack(a + 1);
					idx.PushBack(b);
					idx.PushBack(a + 1);
					idx.PushBack(b + 1);
					idx.PushBack(b);
				}
		}

		void NkBuildCapsuleData(uint32 segs, uint32 rings, NkVector<NkVertex3D> &v, NkVector<uint32> &idx) {
			if (segs < 3)
				segs = 3;
			if (segs > 128)
				segs = 128;
			if (rings < 2)
				rings = 2;
			if (rings > 32)
				rings = 32;
			const float32 r = 0.25f, hh = 0.25f;
			const uint32 white = PackColor(255, 255, 255);
			const uint32 rows = rings * 2 + 2;
			for (uint32 k = 0; k < rows; k++) {
				const bool topH = k <= rings;
				const float32 th =
					topH ? (NK_PI * 0.5f) * k / rings : (NK_PI * 0.5f) + (NK_PI * 0.5f) * (k - rings - 1) / rings;
				const float32 y = (topH ? hh : -hh) + r * cosf(th);
				const float32 rad = r * sinf(th);
				for (uint32 s2 = 0; s2 <= segs; s2++) {
					const float32 a = 2.f * NK_PI * s2 / segs;
					NkVertex3D p2;
					p2.pos = {cosf(a) * rad, y, sinf(a) * rad};
					p2.normal = {sinf(th) * cosf(a), cosf(th), sinf(th) * sinf(a)};
					p2.tangent = {-sinf(a), 0.f, cosf(a)};
					p2.uv = {(float32)s2 / segs, (float32)k / (rows - 1)};
					p2.color = white;
					v.PushBack(p2);
				}
			}
			for (uint32 k = 0; k + 1 < rows; k++)
				for (uint32 s2 = 0; s2 < segs; s2++) {
					const uint32 a = k * (segs + 1) + s2;
					const uint32 b = a + segs + 1;
					idx.PushBack(a);
					idx.PushBack(b);
					idx.PushBack(a + 1);
					idx.PushBack(a + 1);
					idx.PushBack(b);
					idx.PushBack(b + 1);
				}
		}

		bool NkBuildPrimitiveData(const char *name, NkVector<NkVertex3D> &v, NkVector<uint32> &idx) {
			auto Is = [&](const char *n) {
				const char *a = name, *b = n;
				if (a == nullptr)
					return false;
				while (*a != 0 && *a == *b) {
					++a;
					++b;
				}
				return *a == 0 && *b == 0;
			};
			if (Is("cube"))
				NkBuildCubeData(v, idx);
			else if (Is("sphere"))
				NkBuildSphereData(NK_PRIMITIVE_SPHERE_STACKS, NK_PRIMITIVE_SPHERE_SLICES, v, idx);
			else if (Is("icosphere"))
				NkBuildIcosphereData(NK_PRIMITIVE_ICOSPHERE_SUBDIVISIONS, v, idx);
			else if (Is("plane"))
				NkBuildPlaneData(v, idx);
			else if (Is("quad"))
				NkBuildQuadData(v, idx);
			else if (Is("cylinder"))
				NkBuildCylinderData(NK_PRIMITIVE_CYLINDER_SEGMENTS, v, idx);
			else if (Is("cone"))
				NkBuildConeData(NK_PRIMITIVE_CONE_SEGMENTS, v, idx);
			else if (Is("capsule"))
				NkBuildCapsuleData(NK_PRIMITIVE_CAPSULE_SEGMENTS, NK_PRIMITIVE_CAPSULE_RINGS, v, idx);
			else
				return false;
			return true;
		}

	} // namespace renderer
} // namespace nkentseu
