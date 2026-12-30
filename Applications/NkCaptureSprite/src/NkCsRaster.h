/**
 * @file NkCsRaster.h
 * @brief NkCsRaster.h -- le tramage logiciel de NkCaptureSprite (08/12/2026).
 * @details Un personnage 3D (sommets deja habilles par la peau et les formes) devient DEUX cartes de
 *          meme taille et de meme couverture : la couleur SANS aucun eclairage et les normales
 *          (R droite, G HAUT, B vers l'oeil : la convention de NkUnkenyNormales2D, octet = (n+1) x 127,5).
 *          Camera orthographique, pas de lissage des bords (alpha 0 ou 255), aucune lumiere : la meme
 *          image, au bit, a chaque lancement. Les cases ne debordent jamais : bord de 2 px transparent.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/NkTypes.h"
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace capturesprite {

		// Contre-epreuves du banc (NK_CS_MUTATION) : jamais actives en production.
		enum NkCsMutation : int32 {
			NK_CS_MUT_AUCUNE = 0,
			NK_CS_MUT_G_INVERSE, // G lu vers le BAS : la sphere doit rougir
			NK_CS_MUT_LUMIERE,	 // une lumiere laissee allumee dans la couleur : elle doit rougir
			NK_CS_MUT_SANS_BORD	 // le bord de 2 px n'est plus respecte : les cases debordent
		};

		struct NkCsVert {
				float32 p[3]; // position monde (m), Y en haut, la face regarde +Z
				float32 n[3]; // normale monde
				float32 uv[2];
		};

		struct NkCsMat {
				int32 image = -1;					   // index dans les textures, -1 : aucune
				float32 fac[4] = {1.f, 1.f, 1.f, 1.f}; // facteur de couleur (sRGB, 0..1)
				float32 coupe = 0.f;				   // > 0 : alpha de la texture sous ce seuil = trou
		};

		struct NkCsTex {
				const uint8 *px = nullptr;
				int32 w = 0, h = 0, canaux = 4;
		};

		struct NkCsScene {
				NkVector<NkCsVert> v;
				NkVector<uint32> idx;	 // 3 par triangle
				NkVector<uint32> triMat; // 1 par triangle : index de matiere
				NkVector<NkCsMat> mats;
				NkVector<NkCsTex> tex;
		};

		struct NkCsCamera {
				float32 yaw = 0.f;					  // degres autour de Y : 0 = de face
				float32 pitch = 0.f;				  // degres, positif = vue d'au-dessus
				float32 ppm = 240.f;				  // pixels par metre
				int32 w = 384, h = 512;				  // la case
				int32 bord = 2;						  // bord transparent
				float32 lumiere[3] = {0.f, 0.f, 1.f}; // lue seulement par la mutation NK_CS_MUT_LUMIERE
				int32 mutation = NK_CS_MUT_AUCUNE;
		};

		// Le pixel (0,0) du pivot : centre en X, `piedsDepuisBas` px au-dessus du bas.
		inline void CsPivot(const NkCsCamera &c, float32 &px, float32 &py) {
			px = 0.5f * (float32)c.w;
			py = (float32)c.h - 4.f;
		}

		// Monde -> vue (x droite, y haut, z vers l'oeil), puis pixel.
		inline void CsVue(const NkCsCamera &c, const float32 p[3], float32 o[3]) {
			const float32 d = 0.017453292519943295f;
			const float32 ca = math::NkCos(c.yaw * d), sa = math::NkSin(c.yaw * d);
			const float32 cp = math::NkCos(c.pitch * d), sp = math::NkSin(c.pitch * d);
			const float32 x = p[0] * ca + p[2] * sa;
			const float32 z = -p[0] * sa + p[2] * ca;
			o[0] = x;
			o[1] = p[1] * cp - z * sp;
			o[2] = p[1] * sp + z * cp;
		}

		inline float32 CsSrgb(float32 v) {
			v = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
			return v;
		}

		inline uint8 CsOctet(float32 n) {
			float32 q = (n + 1.f) * 127.5f + 0.5f;
			q = q < 0.f ? 0.f : (q > 255.f ? 255.f : q);
			return (uint8)q;
		}

		// Couleur de la matiere au point (u,v) : texture (plus proche voisin, repetee) x facteur.
		// Rend faux si le point est un trou (feuille decoupee : cils, sourcils).
		inline bool CsEchantillon(const NkCsScene &s, const NkCsMat &m, float32 u, float32 v, float32 rgb[3]) {
			rgb[0] = m.fac[0];
			rgb[1] = m.fac[1];
			rgb[2] = m.fac[2];
			if (m.image < 0 || m.image >= (int32)s.tex.Size() || s.tex[m.image].px == nullptr)
				return true;
			const NkCsTex &t = s.tex[m.image];
			float32 fu = u - math::NkFloor(u), fv = v - math::NkFloor(v);
			int32 x = (int32)(fu * (float32)t.w), y = (int32)(fv * (float32)t.h);
			x = x >= t.w ? t.w - 1 : (x < 0 ? 0 : x);
			y = y >= t.h ? t.h - 1 : (y < 0 ? 0 : y);
			const uint8 *q = t.px + ((uint32)y * (uint32)t.w + (uint32)x) * (uint32)t.canaux;
			if (t.canaux >= 4 && m.coupe > 0.f && (float32)q[3] / 255.f < m.coupe)
				return false;
			const int32 nc = t.canaux >= 3 ? 3 : 1;
			for (int32 c = 0; c < 3; ++c)
				rgb[c] = ((float32)q[nc == 3 ? c : 0] / 255.f) * m.fac[c];
			return true;
		}

		// Trace UNE case. `couleur` et `normale` : w*h*4 octets chacune, ecrasees. Meme couverture.
		inline void CsRendreCase(const NkCsScene &s, const NkCsCamera &cam, uint8 *couleur, uint8 *normale) {
			const int32 W = cam.w, H = cam.h;
			const uint32 nPx = (uint32)W * (uint32)H;
			NkVector<float32> prof;
			prof.Resize(nPx);
			for (uint32 i = 0; i < nPx; ++i) {
				prof[i] = -1.0e30f;
				for (int32 c = 0; c < 4; ++c) {
					couleur[i * 4u + (uint32)c] = 0;
					normale[i * 4u + (uint32)c] = 0;
				}
			}
			float32 cx, cy;
			CsPivot(cam, cx, cy);
			const int32 b = cam.mutation == NK_CS_MUT_SANS_BORD ? 0 : cam.bord;
			const uint32 nT = (uint32)s.idx.Size() / 3u;
			// vue de chaque sommet, une fois
			NkVector<float32> sv;
			sv.Resize(s.v.Size() * 6u);
			for (uint32 i = 0; i < (uint32)s.v.Size(); ++i) {
				float32 o[3], n[3];
				CsVue(cam, s.v[i].p, o);
				CsVue(cam, s.v[i].n, n);
				sv[i * 6u + 0] = cx + o[0] * cam.ppm;
				sv[i * 6u + 1] = cy - o[1] * cam.ppm;
				sv[i * 6u + 2] = o[2];
				sv[i * 6u + 3] = n[0];
				sv[i * 6u + 4] = n[1];
				sv[i * 6u + 5] = n[2];
			}
			for (uint32 t = 0; t < nT; ++t) {
				const uint32 i0 = s.idx[t * 3u], i1 = s.idx[t * 3u + 1u], i2 = s.idx[t * 3u + 2u];
				const float32 *a = &sv[i0 * 6u], *bq = &sv[i1 * 6u], *c = &sv[i2 * 6u];
				const float32 aire = (bq[0] - a[0]) * (c[1] - a[1]) - (bq[1] - a[1]) * (c[0] - a[0]);
				if (aire > -1.0e-9f && aire < 1.0e-9f)
					continue;
				float32 mnx = a[0] < bq[0] ? a[0] : bq[0];
				mnx = mnx < c[0] ? mnx : c[0];
				float32 mxx = a[0] > bq[0] ? a[0] : bq[0];
				mxx = mxx > c[0] ? mxx : c[0];
				float32 mny = a[1] < bq[1] ? a[1] : bq[1];
				mny = mny < c[1] ? mny : c[1];
				float32 mxy = a[1] > bq[1] ? a[1] : bq[1];
				mxy = mxy > c[1] ? mxy : c[1];
				int32 x0 = (int32)math::NkFloor(mnx - 0.5f), x1 = (int32)math::NkFloor(mxx + 0.5f) + 1;
				int32 y0 = (int32)math::NkFloor(mny - 0.5f), y1 = (int32)math::NkFloor(mxy + 0.5f) + 1;
				if (x0 < b)
					x0 = b;
				if (y0 < b)
					y0 = b;
				if (x1 > W - b)
					x1 = W - b;
				if (y1 > H - b)
					y1 = H - b;
				const NkCsMat &mt = s.mats[s.triMat[t]];
				for (int32 y = y0; y < y1; ++y)
					for (int32 x = x0; x < x1; ++x) {
						const float32 px = (float32)x + 0.5f, py = (float32)y + 0.5f;
						const float32 w0 = ((bq[0] - px) * (c[1] - py) - (bq[1] - py) * (c[0] - px)) / aire;
						const float32 w1 = ((c[0] - px) * (a[1] - py) - (c[1] - py) * (a[0] - px)) / aire;
						const float32 w2 = 1.f - w0 - w1;
						if (w0 < 0.f || w1 < 0.f || w2 < 0.f)
							continue;
						const float32 z = w0 * a[2] + w1 * bq[2] + w2 * c[2];
						const uint32 k = (uint32)y * (uint32)W + (uint32)x;
						if (z <= prof[k])
							continue;
						const float32 u = w0 * s.v[i0].uv[0] + w1 * s.v[i1].uv[0] + w2 * s.v[i2].uv[0];
						const float32 vv = w0 * s.v[i0].uv[1] + w1 * s.v[i1].uv[1] + w2 * s.v[i2].uv[1];
						float32 rgb[3];
						if (!CsEchantillon(s, mt, u, vv, rgb))
							continue;
						float32 nx = w0 * a[3] + w1 * bq[3] + w2 * c[3];
						float32 ny = w0 * a[4] + w1 * bq[4] + w2 * c[4];
						float32 nz = w0 * a[5] + w1 * bq[5] + w2 * c[5];
						float32 l = math::NkSqrt(nx * nx + ny * ny + nz * nz);
						if (l < 1.0e-12f) {
							nx = 0.f;
							ny = 0.f;
							nz = 1.f;
						} else {
							nx /= l;
							ny /= l;
							nz /= l;
						}
						if (nz < 0.f) { // face vue de dos (double face) : la normale regarde l'oeil
							nx = -nx;
							ny = -ny;
							nz = -nz;
						}
						prof[k] = z;
						if (cam.mutation == NK_CS_MUT_LUMIERE) {
							float32 d = nx * cam.lumiere[0] + ny * cam.lumiere[1] + nz * cam.lumiere[2];
							d = d < 0.f ? 0.f : d;
							for (int32 q = 0; q < 3; ++q)
								rgb[q] *= 0.2f + 0.8f * d;
						}
						for (int32 q = 0; q < 3; ++q)
							couleur[k * 4u + (uint32)q] = (uint8)(CsSrgb(rgb[q]) * 255.f + 0.5f);
						couleur[k * 4u + 3u] = 255;
						normale[k * 4u + 0u] = CsOctet(nx);
						normale[k * 4u + 1u] = CsOctet(cam.mutation == NK_CS_MUT_G_INVERSE ? -ny : ny);
						normale[k * 4u + 2u] = CsOctet(nz);
						normale[k * 4u + 3u] = 255;
					}
			}
		}

	} // namespace capturesprite
} // namespace nkentseu
