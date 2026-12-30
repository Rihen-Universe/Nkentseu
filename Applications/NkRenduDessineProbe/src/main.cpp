/**
 * @file main.cpp
 * @brief NkRenduDessineProbe -- le RENDU DESSINE 3D (07/12/2026),
 *        prouve A L'IMAGE, sans fenetre, contre le sprite de la bibliotheque.
 * @details Demande de Rodolf (07/12, « oui ») : ajouter au moteur le rendu dessine pour la
 *          3D (aplats, encre, feuilles decoupees), eprouve sur l'arbre et le pin. Regle du
 *          meme jour : dans une scene, c'est la lumiere de la scene qui eclaire ; rien
 *          n'est cuit d'avance.
 *
 *          Chaine : celle de NkRenduLivresProbe (peripherique SANS SURFACE, NkRenderer
 *          complet, sortie redirigee vers une cible hors ecran, relue par ReadbackPixels).
 *
 *          Variables :
 *            NK_RD_API      = dx11 | dx12 | gl | vk   (defaut dx11)
 *            NK_RD_SORTIE   = <dossier> des images (defaut E:/Rihen_Rendus/rendu_dessine/banc)
 *            NK_RD_MUTATION = sans_palette | sans_encre | decalage | lumiere_figee | sans_decoupe | ombre_pleine
 *                             (07/12) | sans_exacte | lumiere_ignoree |
 *                             albedo_par_instance | sans_plaques ; et NK_RD2_MUTATION (lue par le
 *                             moteur) = courbe_ignoree | contraste_ignore. Criteres D, M, P, L : ETAT_rendu-dessine-2.md.
 *            NK_RD_GLB, NK_RD_SPRITE, NK_RD_METRES, NK_RD_PIVOT_U, NK_RD_PIVOT_V : l'element (defaut : arbre_cartoon)
 *
 *          CRITERES (ecrits AVANT ce code, ETAT_rendu-dessine-1.md, jamais relaches) :
 *            C1 aplats : par materiau, hors encre, teintes significatives (>= 0,5 % de la
 *               region, a 6 niveaux pres) entre 2 et N (ecorce 3, feuillage 4), et les N
 *               premieres couvrent >= 97 % de la region.
 *            C2 encre fermee : pixels couverts a <= 2 px du fond, part de luminance < 0,2 >= 0,98.
 *            C2b traits interieurs : part d'encre des pixels a plus de 6 px du fond dans [0,01 ; 0,10]
 *               (contre-epreuve sans_interieur : Ri = 0).
 *            C3 silhouette : IoU(couvert, sprite alpha > 0,5) >= 0,80 et >= IoU(glb avant) - 0,01.
 *            C4 rien de cuit : soleil tourne (x oppose) -> part des pixels de feuillage hors
 *               encre qui changent de teinte >= 0,20 ; IoU des deux silhouettes >= 0,99.
 *            C5 feuilles decoupees (plaque de test, feuille ovale d'aire 0,5) : couverture
 *               dans [0,4 ; 0,6], encre fermee >= 0,98 sur le bord decoupe, ombre / ombre
 *               sans decoupe dans [0,4 ; 0,7].
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRHI/Core/NkDeviceInitInfo.h"
#include "NKRHI/Core/NkGraphicsApi.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Core/NkRendererConfig.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Materials/NkMaterial.h"
#include "NKRenderer/Materials/NkMaterialSystem.h"
#include "NKRenderer/Mesh/NkGLTFLoader.h"
#include "NKRenderer/Mesh/NkGLTFMaterialBridge.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/PostProcess/NkPostProcessStack.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKImage/Core/NkImage.h"
#include "NKMath/NkFunctions.h"
#include "NKMemory/NKMemory.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace nkentseu;
using namespace nkentseu::renderer;

namespace {

	const uint32 kW = 512, kH = 512;
	// Quelques images avant de relire : la premiere compile les pipelines,
	// remplit l'atlas d'ombres et, la premiere fois, ajoute les passes d'encre
	// (reconstruction du graphe a l'image suivante). La derniere fait foi.
	const uint32 kImages = 6;

	const char *gMutation = "";

	bool Mut(const char *m) {
		return strcmp(gMutation, m) == 0;
	}

	struct Banc {
			NkIDevice *device = nullptr;
			NkRenderer *r = nullptr;
			NkOffscreenTarget *cible = nullptr;
			NkMeshSystem *meshes = nullptr;
			NkRender3D *r3d = nullptr;
			NkMaterialSystem *mats = nullptr;
			NkTextureLibrary *tex = nullptr;
			const char *sortie = "";
			const char *nomApi = "";
			// Lignes relues de haut en bas ? Releve sur l'image des regions
			// (l'ecorce est SOUS le feuillage), jamais suppose.
			bool retourner = false;
	};

	typedef NkVector<uint8> Image;

	const uint8 *Px(const Image &im, int x, int y) {
		return im.Data() + ((uint32)y * kW + (uint32)x) * 4u;
	}

	int Ecart(const uint8 *a, const uint8 *b) {
		int m = 0;
		for (int c = 0; c < 3; ++c) {
			const int d = (int)a[c] - (int)b[c];
			const int ad = d < 0 ? -d : d;
			if (ad > m)
				m = ad;
		}
		return m;
	}

	double Lum01(const uint8 *p) {
		return (0.2126 * p[0] + 0.7152 * p[1] + 0.0722 * p[2]) / 255.0;
	}

	// Le fond est lu au coin (0,0) : jamais suppose.
	bool Couvert(const Image &im, int x, int y) {
		return Ecart(Px(im, x, y), im.Data()) > 3;
	}

	float32 Lin(float32 c) {
		return c <= 0.04045f ? c / 12.92f : math::NkPow((c + 0.055f) / 1.055f, 2.4f);
	}

	int HexChiffre(char c) {
		if (c >= '0' && c <= '9')
			return c - '0';
		if (c >= 'a' && c <= 'f')
			return c - 'a' + 10;
		if (c >= 'A' && c <= 'F')
			return c - 'A' + 10;
		return 0;
	}

	// '#RRGGBB' (sRGB, comme la bibliotheque) -> couleur LINEAIRE.
	NkVec3f Hex(const char *h) {
		if (h[0] == '#')
			++h;
		const float32 r = (float32)(HexChiffre(h[0]) * 16 + HexChiffre(h[1])) / 255.f;
		const float32 g = (float32)(HexChiffre(h[2]) * 16 + HexChiffre(h[3])) / 255.f;
		const float32 b = (float32)(HexChiffre(h[4]) * 16 + HexChiffre(h[5])) / 255.f;
		return {Lin(r), Lin(g), Lin(b)};
	}

	void Retourner(Image &im) {
		for (uint32 y = 0; y < kH / 2; ++y)
			for (uint32 x = 0; x < kW * 4; ++x) {
				uint8 &a = im[y * kW * 4 + x];
				uint8 &b = im[(kH - 1 - y) * kW * 4 + x];
				const uint8 t = a;
				a = b;
				b = t;
			}
	}

	bool Rendre(Banc &b, const NkSceneContext &ctx, const NkVector<NkDrawCall3D> &dcs, Image &out) {
		for (uint32 i = 0; i < kImages; ++i) {
			if (!b.r->BeginFrame())
				continue;
			b.r3d->BeginScene(ctx);
			for (uint32 k = 0; k < dcs.Size(); ++k)
				b.r3d->Submit(dcs[k]);
			b.r->Present();
			b.r->EndFrame();
		}
		out.Resize(kW * kH * 4);
		if (!b.cible->ReadbackPixels(out.Data()))
			return false;
		if (b.retourner)
			Retourner(out);
		return true;
	}

	void Ecrire(const Banc &b, const Image &im, const char *nom) {
		NkImage png;
		if (!png.Create(kW, kH, math::NkColor(0, 0, 0, 255), 4))
			return;
		uint8 *d = png.Pixels();
		for (uint32 i = 0; i < kW * kH * 4; ++i)
			d[i] = (i % 4 == 3) ? 255 : im[i];
		char chemin[1024];
		snprintf(chemin, sizeof(chemin), "%s/%s_%s.png", b.sortie, b.nomApi, nom);
		printf("%s : %s\n", png.Save(chemin) ? "image ecrite" : "[ECHEC] image", chemin);
	}

	// ── Mesures ──────────────────────────────────────────────────────────────
	// C2 : bord_encre de biblio_commun.verifier_sprite, sur un rendu opaque : les
	// pixels couverts a <= 2 px (disque) d'un pixel de fond, part de luminance < 0,2.
	double BordEncre(const Image &im, uint32 &nBord) {
		uint32 sombres = 0;
		nBord = 0;
		for (int y = 0; y < (int)kH; ++y)
			for (int x = 0; x < (int)kW; ++x) {
				if (!Couvert(im, x, y))
					continue;
				bool bord = false;
				for (int dy = -2; dy <= 2 && !bord; ++dy)
					for (int dx = -2; dx <= 2 && !bord; ++dx) {
						if (dx * dx + dy * dy > 4)
							continue;
						const int qx = x + dx, qy = y + dy;
						if (qx < 0 || qy < 0 || qx >= (int)kW || qy >= (int)kH)
							continue;
						if (!Couvert(im, qx, qy))
							bord = true;
					}
				if (!bord)
					continue;
				nBord++;
				if (Lum01(Px(im, x, y)) < 0.2)
					sombres++;
			}
		return nBord ? (double)sombres / nBord : 0.0;
	}

	// C2b : les pixels couverts a plus de 6 px (disque) de tout pixel de fond sont
	// « interieurs » ; part de ceux qui portent de l'encre (D different de D0, le
	// meme rendu sans encre). Le contour (R <= 4 px) n'y entre jamais.
	double PartEncreInterieure(const Image &D, const Image &D0, uint32 &nInterieur) {
		uint32 encre = 0;
		nInterieur = 0;
		for (int y = 0; y < (int)kH; ++y)
			for (int x = 0; x < (int)kW; ++x) {
				if (!Couvert(D, x, y))
					continue;
				bool presDuFond = false;
				for (int dy = -6; dy <= 6 && !presDuFond; ++dy)
					for (int dx = -6; dx <= 6 && !presDuFond; ++dx) {
						if (dx * dx + dy * dy > 36)
							continue;
						const int qx = x + dx, qy = y + dy;
						if (qx < 0 || qy < 0 || qx >= (int)kW || qy >= (int)kH || !Couvert(D, qx, qy))
							presDuFond = true;
					}
				if (presDuFond)
					continue;
				nInterieur++;
				if (Ecart(Px(D, x, y), Px(D0, x, y)) > 0)
					encre++;
			}
		return nInterieur ? (double)encre / nInterieur : 0.0;
	}

	double IoU(const Image &a, const Image &b) {
		uint32 inter = 0, uni = 0;
		for (int y = 0; y < (int)kH; ++y)
			for (int x = 0; x < (int)kW; ++x) {
				const bool ca = Couvert(a, x, y), cb = Couvert(b, x, y);
				inter += (ca && cb) ? 1u : 0u;
				uni += (ca || cb) ? 1u : 0u;
			}
		return uni ? (double)inter / uni : 0.0;
	}

	double IoUSprite(const Image &a, const NkImage &spr) {
		uint32 inter = 0, uni = 0;
		const uint8 *s = spr.Pixels();
		for (int y = 0; y < (int)kH; ++y)
			for (int x = 0; x < (int)kW; ++x) {
				const bool ca = Couvert(a, x, y);
				const bool cs = s[((uint32)y * kW + (uint32)x) * 4u + 3u] > 127;
				inter += (ca && cs) ? 1u : 0u;
				uni += (ca || cs) ? 1u : 0u;
			}
		return uni ? (double)inter / uni : 0.0;
	}

	// C1 : teintes d'une region (regroupees a 6 niveaux pres).
	struct Teintes {
			int n = 0;
			uint8 c[64][3] = {};
			uint32 cnt[64] = {};
			uint32 debord = 0;
			uint32 total = 0;

			void Ajouter(const uint8 *p) {
				total++;
				for (int k = 0; k < n; ++k)
					if (Ecart(c[k], p) <= 6) {
						cnt[k]++;
						return;
					}
				if (n < 64) {
					c[n][0] = p[0];
					c[n][1] = p[1];
					c[n][2] = p[2];
					cnt[n] = 1;
					n++;
				} else
					debord++;
			}

			// Nombre de teintes significatives et part des N plus peuplees.
			void Juger(int N, int &nSig, double &partN) const {
				nSig = 0;
				for (int k = 0; k < n; ++k)
					if (cnt[k] >= (uint32)(0.005 * total + 0.5))
						nSig++;
				uint32 tri[64];
				for (int k = 0; k < n; ++k)
					tri[k] = cnt[k];
				for (int i = 0; i < n; ++i)
					for (int j = i + 1; j < n; ++j)
						if (tri[j] > tri[i]) {
							const uint32 t = tri[i];
							tri[i] = tri[j];
							tri[j] = t;
						}
				uint32 s = 0;
				for (int k = 0; k < N && k < n; ++k)
					s += tri[k];
				partN = total ? (double)s / total : 0.0;
			}
	};

	enum Region { AUCUNE = 0, ECORCE = 1, FEUILLAGE = 2 };

	// Image des regions : ecorce en bleu pur, feuillage en rouge pur.
	Region RegionDe(const Image &rg, int x, int y) {
		if (!Couvert(rg, x, y))
			return AUCUNE;
		const uint8 *p = Px(rg, x, y);
		if ((int)p[2] > (int)p[0] + 40 && (int)p[2] > (int)p[1] + 40)
			return ECORCE;
		if ((int)p[0] > (int)p[1] + 40 && (int)p[0] > (int)p[2] + 40)
			return FEUILLAGE;
		return AUCUNE;
	}

	// ── Materiaux ────────────────────────────────────────────────────────────
	// Aplats et encres de arbre_cartoon.py (lignes 37-46), lus a la source.
	struct Palette {
			uint32 n;
			float32 seuils[8];
			NkVec3f couleurs[8];
	};

	Palette PaletteDe(const float32 *s, const char *const *hex, uint32 n) {
		Palette p{};
		p.n = n;
		for (uint32 k = 0; k < n; ++k) {
			p.seuils[k] = s[k];
			p.couleurs[k] = Hex(hex[k]);
		}
		return p;
	}

	NkMaterial *Dessine(Banc &b, const Palette &p, const char *encre, float32 encrePx, float32 interieurPx) {
		NkMaterial *m = NkMaterial::Create(b.mats, NkMaterialType::NK_MaterialType_Toon);
		if (!m)
			return nullptr;
		if (!Mut("sans_palette"))
			m->SetToonPalette(p.seuils, p.couleurs, p.n);
		m->SetInk(Mut("sans_encre") ? 0.f : encrePx, Hex(encre), interieurPx);
		return m;
	}

	NkMaterial *Unie(Banc &b, NkVec3f c) {
		NkMaterial *m = NkMaterial::Create(b.mats, NkMaterialType::NK_MaterialType_Toon);
		if (!m)
			return nullptr;
		const float32 s0 = 0.f;
		m->SetToonPalette(&s0, &c, 1);
		m->SetInk(0.f, {0.f, 0.f, 0.f}, 0.f);
		return m;
	}

	// ── (07/12/2026) D et M : la palette sort-elle telle quelle ? ──────────────────────────────────
	// '#RRGGBB' -> octets sRGB, tels que la bibliotheque les ecrit.
	void Octets(const char *h, uint8 o[3]) {
		if (h[0] == '#')
			++h;
		for (int c = 0; c < 3; ++c)
			o[c] = (uint8)(HexChiffre(h[2 * c]) * 16 + HexChiffre(h[2 * c + 1]));
	}

	// Couleurs EXACTES d'une region (sans regroupement : le critere est a +-1/255).
	struct Histo {
			int n = 0;
			uint8 c[256][3] = {};
			uint32 cnt[256] = {};
			uint32 total = 0;
			uint32 debord = 0;

			void Ajouter(const uint8 *p) {
				total++;
				for (int k = 0; k < n; ++k)
					if (c[k][0] == p[0] && c[k][1] == p[1] && c[k][2] == p[2]) {
						cnt[k]++;
						return;
					}
				if (n < 256) {
					c[n][0] = p[0];
					c[n][1] = p[1];
					c[n][2] = p[2];
					cnt[n] = 1;
					n++;
				} else
					debord++;
			}
	};

	// Chaque teinte significative (>= 0,5 % de la region) egale une couleur de la palette a +-1/255 par canal, et au
	// moins 2 couleurs de la palette sont atteintes.
	bool JugerRegionPalette(const Histo &h, const char *const *hex, uint32 nPal, const char *nom) {
		uint8 pal[8][3] = {};
		for (uint32 k = 0; k < nPal && k < 8u; ++k)
			Octets(hex[k], pal[k]);
		int nSig = 0, hors = 0;
		bool atteinte[8] = {};
		for (int i = 0; i < h.n; ++i) {
			if (h.cnt[i] < (uint32)(0.005 * h.total + 0.5))
				continue;
			nSig++;
			int meilleur = 1000, kb = 0;
			for (uint32 k = 0; k < nPal && k < 8u; ++k) {
				const int e = Ecart(h.c[i], pal[k]);
				if (e < meilleur) {
					meilleur = e;
					kb = (int)k;
				}
			}
			if (meilleur <= 1)
				atteinte[kb] = true;
			else
				hors++;
			printf("    %s : (%3d %3d %3d) %5.1f %% -> palette %d (%3d %3d %3d) ecart %d\n", nom, h.c[i][0], h.c[i][1],
				   h.c[i][2], 100.0 * h.cnt[i] / (h.total ? h.total : 1), kb, pal[kb][0], pal[kb][1], pal[kb][2],
				   meilleur);
		}
		int nAtt = 0;
		for (int k = 0; k < 8; ++k)
			nAtt += atteinte[k] ? 1 : 0;
		printf("  %s : %u px, %d teintes significatives, %d hors palette (+-1), %d couleurs de la palette atteintes\n",
			   nom, h.total, nSig, hors, nAtt);
		return hors == 0 && nAtt >= 2;
	}

	bool JugerPalette(const Image &im, const Image &rg, const char *const *hE, uint32 nE, const char *const *hF,
					  uint32 nF, const char *titre) {
		Histo *e = new Histo(), *f = new Histo();
		for (int y = 0; y < (int)kH; ++y)
			for (int x = 0; x < (int)kW; ++x) {
				const Region g = RegionDe(rg, x, y);
				if (g == AUCUNE || !Couvert(im, x, y))
					continue;
				(g == ECORCE ? e : f)->Ajouter(Px(im, x, y));
			}
		const bool okE = JugerRegionPalette(*e, hE, nE, "ecorce");
		const bool okF = JugerRegionPalette(*f, hF, nF, "feuillage");
		delete e;
		delete f;
		printf("%s %s\n", (okE && okF) ? "[ ok ]" : "[ROUGE]", titre);
		return okE && okF;
	}

	float32 EnvF(const char *nom, float32 defaut) {
		const char *v = getenv(nom);
		return (v && v[0]) ? (float32)atof(v) : defaut;
	}

	const char *EnvS(const char *nom, const char *defaut) {
		const char *v = getenv(nom);
		return (v && v[0]) ? v : defaut;
	}

	// ── SCENE ARBRE ──────────────────────────────────────────────────────────
	int SceneArbre(Banc &b) {
		printf("\n--- scene arbre : glb de la bibliotheque, de cote, contre le sprite ---\n");
		const char *glb =
			EnvS("NK_RD_GLB", "D:/Rihen/Assets/Bibliotheque_Rihen/Vegetation/arbre_cartoon/3d/arbre_cartoon.glb");
		const char *sprite =
			EnvS("NK_RD_SPRITE",
				 "D:/Rihen/Assets/Bibliotheque_Rihen/Vegetation/arbre_cartoon/2d/arbre_cartoon_cote_512.png");
		// mesures.json de l'arbre : sprite_cote_metres 8,0 ; sprite_cote_pivot (0,5019 ; 0,913).
		const float32 metres = EnvF("NK_RD_METRES", 8.0f);
		const float32 pu = EnvF("NK_RD_PIVOT_U", 0.5019f), pv = EnvF("NK_RD_PIVOT_V", 0.913f);

		NkGLTFMeshData data;
		if (!LoadGLTF(NkString(glb), data) || !data.IsValid()) {
			printf("[ECHEC] glb illisible : %s\n", glb);
			return 1;
		}
		printf("glb : %u sommets, %u indices, %u tranches, %u materiaux, %u images ; boite (%.2f %.2f %.2f)-(%.2f %.2f "
			   "%.2f)\n",
			   (uint32)data.vertices.Size(), (uint32)data.indices.Size(), (uint32)data.subMeshes.Size(),
			   (uint32)data.materials.Size(), (uint32)data.images.Size(), data.bounds.min.x, data.bounds.min.y,
			   data.bounds.min.z, data.bounds.max.x, data.bounds.max.y, data.bounds.max.z);
		NkImage spr;
		if (!spr.Load(sprite, 4) || spr.Width() != (int32)kW || spr.Height() != (int32)kH) {
			printf("[ECHEC] sprite illisible ou pas en %ux%u : %s\n", kW, kH, sprite);
			return 1;
		}
		NkMeshDesc md;
		md.layout = renderer::NkVertexLayout::Default3D();
		md.vertices = data.vertices.Data();
		md.vertexCount = (uint32)data.vertices.Size();
		md.indices = data.indices.Data();
		md.indexCount = (uint32)data.indices.Size();
		md.subMeshes = data.subMeshes;
		md.bounds = data.bounds;
		md.debugName = NkString("arbre_rendu_dessine");
		NkMeshHandle mesh = b.meshes->Create(md);
		if (!mesh.IsValid()) {
			printf("[ECHEC] maillage\n");
			return 1;
		}
		NkGLTFMaterialSet pbr;
		BuildGLTFMaterials(data, b.mats, b.tex, pbr);

		// Quelle tranche est le feuillage ? Le NOM du materiau glTF (« feuil »).
		const uint32 nT = (uint32)data.subMeshes.Size();
		NkVector<uint8> estFeuillage;
		for (uint32 i = 0; i < nT; ++i) {
			const int32 mi = i < data.subMeshMaterial.Size() ? data.subMeshMaterial[i] : -1;
			const char *nom = (mi >= 0 && (uint32)mi < data.materials.Size()) ? data.materials[mi].name.CStr() : "";
			// « feuil » (arbre) ou « aiguill » (pin) : le feuillage, quel que soit l'element.
			const bool f = strstr(nom, "euil") != nullptr || strstr(nom, "iguill") != nullptr;
			estFeuillage.PushBack((uint8)(f ? 1 : 0));
			printf("tranche %u : materiau %d « %s » -> %s\n", i, mi, nom, f ? "feuillage" : "ecorce");
		}

		// Palettes recopiees des scripts de la bibliotheque (lues, jamais modifiees) :
		// arbre_cartoon.py (BANDES_FEUILLES, BANDES_ECORCE, ENCRE_FEUILLES) et, avec
		// NK_RD_ELEMENT=pin, pin_cartoon.py (BANDES_AIGUILLES, BANDES_ECORCE,
		// ENCRE_AIGUILLES). Memes seuils, couleurs propres a chaque element.
		const bool pin = strcmp(EnvS("NK_RD_ELEMENT", "arbre"), "pin") == 0;
		const float32 sF[4] = {0.0f, 0.10f, 0.55f, 0.90f};
		const char *const hFArbre[4] = {"#2C6638", "#4A9A34", "#8BC53D", "#C4E26A"};
		const char *const hFPin[4] = {"#1F4D3A", "#2E7547", "#5AA04C", "#A3D16A"};
		const char *const *hF = pin ? hFPin : hFArbre;
		const float32 sE[3] = {0.0f, 0.10f, 0.60f};
		const char *const hEArbre[3] = {"#4B2E1C", "#7A4F2D", "#A87648"};
		const char *const hEPin[3] = {"#47281C", "#78432C", "#A86644"};
		const char *const *hE = pin ? hEPin : hEArbre;
		const char *encreF = pin ? "#0F2A1E" : "#12301C";
		printf("element : %s (palettes de %s)\n", pin ? "pin" : "arbre", pin ? "pin_cartoon.py" : "arbre_cartoon.py");
		const Palette palF = PaletteDe(sF, hF, 4), palE = PaletteDe(sE, hE, 3);
		// Contre-epreuve de C2b : sans_interieur -> aucun trait interieur (Ri = 0).
		const float32 interieurPx = Mut("sans_interieur") ? 0.f : 2.0f;
		NkMaterial *feuil = Dessine(b, palF, encreF, 3.6f, interieurPx);
		NkMaterial *ecorce = Dessine(b, palE, "#1B1712", 3.6f, interieurPx);
		NkMaterial *feuilSans = Dessine(b, palF, encreF, 0.f, 0.f);
		NkMaterial *ecorceSans = Dessine(b, palE, "#1B1712", 0.f, 0.f);
		NkMaterial *rgF = Unie(b, {1.f, 0.f, 0.f});
		NkMaterial *rgE = Unie(b, {0.f, 0.f, 1.f});
		if (!feuil || !ecorce || !feuilSans || !ecorceSans || !rgF || !rgE) {
			printf("[ECHEC] materiaux Toon\n");
			return 1;
		}
		// (07/12/2026) LES PLAQUES DE FEUILLES (glb « dessine » de la bibliotheque) : un materiau de
		// feuillage glTF en MASK porte sa texture (la feuille dans l'alpha) et son seuil ; les materiaux toon du
		// feuillage (dessine, sans encre, regions) les reprennent : SetAlbedoMap + SetAlphaCutout (meme seuil dans le
		// rendu, l'encre et l'ombre). Un seul texte de feuille attendu ; plusieurs : signale.
		{
			int32 imgMask = -1;
			float32 seuilMask = 0.5f;
			uint32 nImgs = 0;
			for (uint32 i = 0; i < nT; ++i) {
				const int32 mi = i < data.subMeshMaterial.Size() ? data.subMeshMaterial[i] : -1;
				if (!estFeuillage[i] || mi < 0 || (uint32)mi >= data.materials.Size())
					continue;
				const NkGLTFMaterial &gm = data.materials[(uint32)mi];
				if (gm.alphaMode != 1 || gm.baseColorImage < 0)
					continue;
				if (gm.baseColorImage != imgMask) {
					nImgs++;
					if (imgMask < 0) {
						imgMask = gm.baseColorImage;
						seuilMask = gm.alphaCutoff;
					}
				}
			}
			// mutation sans_plaques : le bloc ne s'arme pas (feuillage toon plein) ; C3 doit chuter.
			if (imgMask >= 0 && (uint32)imgMask < pbr.textures.Size() && !Mut("sans_plaques")) {
				const NkTexHandle tf = pbr.textures[(uint32)imgMask];
				NkMaterial *const fm[3] = {feuil, feuilSans, rgF};
				for (int k = 0; k < 3; ++k) {
					fm[k]->SetAlbedoMap(tf);
					fm[k]->SetAlphaCutout(seuilMask);
					fm[k]->SetCastShadowAlphaTest(true);
				}
				printf("feuilles en plaques : image %d, decoupe alpha %.2f%s\n", imgMask, seuilMask,
					   nImgs > 1 ? " [ATTENTION] plusieurs images de feuilles, la premiere seule est prise" : "");
			}
		}

		// Camera ORTHO de cote : le sprite couvre `metres` sur 512 px, le pied (origine)
		// au pivot (u, v depuis le haut). Le centre de l'image vise donc
		// x = (0,5 - u) x metres, y = (v - 0,5) x metres. Camera en +Z (le -Y de Blender).
		const float32 cx = (0.5f - pu) * metres + (Mut("decalage") ? 0.25f * metres : 0.f);
		const float32 cy = (pv - 0.5f) * metres;
		NkSceneContext ctx;
		ctx.camera.SetPosition({cx, cy, 30.f});
		ctx.camera.SetTarget({cx, cy, 0.f});
		ctx.camera.SetUp({0.f, 1.f, 0.f});
		ctx.camera.SetAspect(kW, kH);
		ctx.camera.SetNearFar(1.f, 60.f);
		ctx.camera.SetOrtho(true, 0.5f * metres);
		// LUMIERE de arbre_cartoon.py (0,613 ; 0,46 ; -0,643), sens de la source vers
		// l'arbre en Z haut ; en Y haut (glTF) : (x, z, -y).
		NkLightDesc soleil;
		soleil.type = NkLightType::NK_LightType_Directional;
		soleil.direction = {0.613f, -0.643f, -0.46f};
		soleil.color = {1.f, 1.f, 1.f};
		soleil.intensity = 3.f;
		ctx.lights.PushBack(soleil);

		auto Appels = [&](int mode) {
			// 0 = glb avant (ses materiaux PBR), 1 = regions, 2 = dessine sans encre, 3 = dessine
			NkVector<NkDrawCall3D> dcs;
			for (uint32 i = 0; i < nT; ++i) {
				NkDrawCall3D dc;
				dc.mesh = mesh;
				dc.subMeshIdx = i;
				dc.aabb = data.bounds;
				const bool f = estFeuillage[i] != 0;
				if (mode == 0) {
					const int32 mi = i < data.subMeshMaterial.Size() ? data.subMeshMaterial[i] : -1;
					dc.material = pbr.InstanceForMaterial(mi);
				} else if (mode == 1)
					dc.material = (f ? rgF : rgE)->GetInstHandle();
				else if (mode == 2)
					dc.material = (f ? feuilSans : ecorceSans)->GetInstHandle();
				else
					dc.material = (f ? feuil : ecorce)->GetInstHandle();
				dcs.PushBack(dc);
			}
			return dcs;
		};

		Image A, Rg, D0, D, D2;
		// Les regions d'abord : elles disent le sens des lignes relues.
		b.retourner = false;
		if (!Rendre(b, ctx, Appels(1), Rg)) {
			printf("[ECHEC] relecture\n");
			return 1;
		}
		{
			double yE = 0, yF = 0;
			uint32 nE = 0, nF = 0;
			for (int y = 0; y < (int)kH; ++y)
				for (int x = 0; x < (int)kW; ++x) {
					const Region g = RegionDe(Rg, x, y);
					if (g == ECORCE) {
						yE += y;
						nE++;
					} else if (g == FEUILLAGE) {
						yF += y;
						nF++;
					}
				}
			if (nE < 200 || nF < 200) {
				printf("[ECHEC] regions introuvables (ecorce %u px, feuillage %u px)\n", nE, nF);
				return 1;
			}
			b.retourner = (yE / nE) < (yF / nF);
			printf("regions : ecorce %u px (y moyen %.0f), feuillage %u px (y moyen %.0f) -> lignes %s\n", nE, yE / nE,
				   nF, yF / nF, b.retourner ? "de bas en haut (retournees)" : "de haut en bas");
			if (b.retourner)
				Retourner(Rg);
		}
		if (!Rendre(b, ctx, Appels(0), A) || !Rendre(b, ctx, Appels(2), D0) || !Rendre(b, ctx, Appels(3), D)) {
			printf("[ECHEC] relecture\n");
			return 1;
		}
		NkSceneContext ctx2 = ctx;
		if (!Mut("lumiere_figee")) {
			ctx2.lights.Clear();
			NkLightDesc s2 = soleil;
			s2.direction = {-0.613f, -0.643f, -0.46f};
			ctx2.lights.PushBack(s2);
		}
		if (!Rendre(b, ctx2, Appels(3), D2)) {
			printf("[ECHEC] relecture\n");
			return 1;
		}
		Ecrire(b, A, "arbre_avant");
		Ecrire(b, D, "arbre_dessine");
		Ecrire(b, D2, "arbre_dessine_soleil_tourne");
		Ecrire(b, Rg, "arbre_regions");

		// Planche : sprite (sur le fond du rendu) | glb avant | glb dessine | soleil tourne,
		// et sa vignette 512 x 128.
		{
			NkImage pl;
			if (pl.Create(kW * 4, kH, math::NkColor(0, 0, 0, 255), 4)) {
				uint8 *d = pl.Pixels();
				const uint8 *s = spr.Pixels();
				const uint8 *fond = D.Data();
				for (uint32 y = 0; y < kH; ++y)
					for (uint32 x = 0; x < kW; ++x) {
						const uint32 i = (y * kW + x) * 4u;
						const float32 a = s[i + 3] / 255.f;
						for (uint32 c = 0; c < 3; ++c) {
							d[(y * kW * 4 + x) * 4 + c] = (uint8)(s[i + c] * a + fond[c] * (1.f - a) + 0.5f);
							d[(y * kW * 4 + kW + x) * 4 + c] = A[i + c];
							d[(y * kW * 4 + 2 * kW + x) * 4 + c] = D[i + c];
							d[(y * kW * 4 + 3 * kW + x) * 4 + c] = D2[i + c];
						}
						for (uint32 k = 0; k < 4; ++k)
							d[(y * kW * 4 + k * kW + x) * 4 + 3] = 255;
					}
				char chemin[1024];
				snprintf(chemin, sizeof(chemin), "%s/%s_planche_arbre.png", b.sortie, b.nomApi);
				printf("%s : %s\n", pl.Save(chemin) ? "planche ecrite" : "[ECHEC] planche", chemin);
				NkImage vg;
				if (vg.Create(kW, kH / 4, math::NkColor(0, 0, 0, 255), 4)) {
					uint8 *v = vg.Pixels();
					for (uint32 y = 0; y < kH / 4; ++y)
						for (uint32 x = 0; x < kW; ++x)
							for (uint32 c = 0; c < 4; ++c)
								v[(y * kW + x) * 4 + c] = d[((y * 4) * kW * 4 + x * 4) * 4 + c];
					snprintf(chemin, sizeof(chemin), "%s/%s_planche_arbre_vignette.png", b.sortie, b.nomApi);
					printf("%s : %s\n", vg.Save(chemin) ? "vignette ecrite" : "[ECHEC] vignette", chemin);
				}
			}
		}

		int rouge = 0;
		// C1 aplats
		Teintes tE, tF;
		uint32 encrePx = 0;
		for (int y = 0; y < (int)kH; ++y)
			for (int x = 0; x < (int)kW; ++x) {
				const Region g = RegionDe(Rg, x, y);
				if (g == AUCUNE || !Couvert(D0, x, y))
					continue;
				if (Ecart(Px(D, x, y), Px(D0, x, y)) > 0) {
					encrePx++;
					continue;
				}
				(g == ECORCE ? tE : tF).Ajouter(Px(D, x, y));
			}
		int nsE = 0, nsF = 0;
		double pE = 0.0, pF = 0.0;
		tE.Juger(3, nsE, pE);
		tF.Juger(4, nsF, pF);
		printf("C1 aplats : ecorce %u px, %d teintes significatives (<= 3), 3 premieres %.4f ; feuillage %u px, %d "
			   "teintes (<= 4), 4 premieres %.4f ; %u px d'encre\n",
			   tE.total, nsE, pE, tF.total, nsF, pF, encrePx);
		for (int k = 0; k < tF.n && k < 6; ++k)
			printf("   teinte feuillage %d : (%u,%u,%u) x %u\n", k, tF.c[k][0], tF.c[k][1], tF.c[k][2], tF.cnt[k]);
		const bool c1 = nsE >= 2 && nsE <= 3 && pE >= 0.97 && nsF >= 2 && nsF <= 4 && pF >= 0.97;
		printf("%s C1 aplats\n", c1 ? "[ ok ]" : "[ROUGE]");
		if (!c1)
			rouge = 2;
		// C2 encre fermee
		uint32 nBord = 0;
		const double bord = BordEncre(D, nBord);
		const bool c2 = bord >= 0.98 && nBord > 100;
		printf("C2 encre : bord_encre %.4f sur %u px de bord (>= 0,98)\n%s C2 encre fermee\n", bord, nBord,
			   c2 ? "[ ok ]" : "[ROUGE]");
		if (!c2)
			rouge = 2;
		// C2b traits interieurs (critere ecrit le 07/12 a 07:16, avant ce code)
		uint32 nInterieur = 0;
		const double partInt = PartEncreInterieure(D, D0, nInterieur);
		const bool c2b = nInterieur > 1000 && partInt >= 0.01 && partInt <= 0.10;
		printf("C2b traits interieurs : %u px interieurs (a plus de 6 px du fond), part d'encre %.4f (dans [0,01 ; "
			   "0,10])\n"
			   "%s C2b traits interieurs\n",
			   nInterieur, partInt, c2b ? "[ ok ]" : "[ROUGE]");
		if (!c2b)
			rouge = 2;
		// C3 silhouette
		const double iouA = IoUSprite(A, spr), iouD = IoUSprite(D, spr);
		const bool c3 = iouD >= 0.80 && iouD >= iouA - 0.01;
		printf("C3 silhouette : IoU sprite -- glb avant %.4f | dessine %.4f (>= 0,80 et >= avant - 0,01)\n%s C3 "
			   "silhouette\n",
			   iouA, iouD, c3 ? "[ ok ]" : "[ROUGE]");
		if (!c3)
			rouge = 2;
		// C4 rien de cuit
		uint32 nF4 = 0, change = 0;
		for (int y = 0; y < (int)kH; ++y)
			for (int x = 0; x < (int)kW; ++x) {
				if (RegionDe(Rg, x, y) != FEUILLAGE || !Couvert(D0, x, y))
					continue;
				if (Ecart(Px(D, x, y), Px(D0, x, y)) > 0)
					continue;
				nF4++;
				if (Ecart(Px(D, x, y), Px(D2, x, y)) > 6)
					change++;
			}
		const double partC = nF4 ? (double)change / nF4 : 0.0;
		const double iouDD = IoU(D, D2);
		const bool c4 = partC >= 0.20 && iouDD >= 0.99;
		printf("C4 lumiere de la scene : %u px de feuillage hors encre, part qui change de teinte %.4f (>= 0,20) ; "
			   "IoU des silhouettes %.4f (>= 0,99)\n%s C4 rien de cuit\n",
			   nF4, partC, iouDD, c4 ? "[ ok ]" : "[ROUGE]");
		if (!c4)
			rouge = 2;

		// ── (07/12/2026) D, M et la planche des trois styles (criteres ecrits avant le code,
		// ETAT_rendu-dessine-2.md). L'arbre SANS encre (mode 2) : seuls les aplats sont juges.
		{
			const NkPostConfig ppAvant = b.r->GetConfig().postProcess;
			NkPostConfig ppD = ppAvant;
			ppD.renderLook = NkRenderLook::NK_RenderLook_Drawn;
			NkPostConfig ppP = ppAvant;
			ppP.renderLook = NkRenderLook::NK_RenderLook_Custom;
			ppP.curve = NkToneOperator::NK_ToneOperator_Neutral;
			ppP.exposure = 1.3f;
			ppP.contrast = 1.15f;
			ppP.saturation = 1.2f;
			Image Dd, Dp, Dm;
			b.r->SetPostConfig(ppD);
			bool ok = Rendre(b, ctx, Appels(2), Dd);
			b.r->SetPostConfig(ppP);
			ok = ok && Rendre(b, ctx, Appels(2), Dp);
			b.r->SetPostConfig(ppAvant);
			// M : le Realiste, et ces deux materiaux a COULEURS EXACTES (mutation sans_exacte : l'option non posee).
			feuilSans->SetExactColors(!Mut("sans_exacte"));
			ecorceSans->SetExactColors(!Mut("sans_exacte"));
			ok = ok && Rendre(b, ctx, Appels(2), Dm);
			feuilSans->SetExactColors(false);
			ecorceSans->SetExactColors(false);
			Image Dr;
			ok = ok && Rendre(b, ctx, Appels(2), Dr); // le Realiste de nouveau : rien ne doit rester
			if (!ok) {
				printf("[ECHEC] relecture (styles)\n");
				return 1;
			}
			Ecrire(b, Dd, "arbre_style_dessine");
			Ecrire(b, Dp, "arbre_style_personnalise");
			Ecrire(b, Dm, "arbre_realiste_couleurs_exactes");
			printf("\n-- D : style Dessine (palette exacte, +-1/255) --\n");
			const bool d = JugerPalette(Dd, Rg, hE, 3, hF, 4, "D style Dessine : la palette sort telle quelle");
			printf("-- M : Realiste + couleurs exactes par materiau --\n");
			const bool m = JugerPalette(Dm, Rg, hE, 3, hF, 4, "M couleurs exactes en scene realiste");
			uint32 nFond = 0, diffFond = 0, diffRetour = 0;
			for (int y = 0; y < (int)kH; ++y)
				for (int x = 0; x < (int)kW; ++x) {
					if (Ecart(Px(Dr, x, y), Px(D0, x, y)) > 0)
						diffRetour++;
					if (RegionDe(Rg, x, y) != AUCUNE)
						continue;
					nFond++;
					if (Ecart(Px(Dm, x, y), Px(D0, x, y)) > 0)
						diffFond++;
				}
			const bool mFond = nFond > 1000 && diffFond == 0;
			printf("M hors de l'arbre : %u px differents du Realiste sans option sur %u (0 attendu)\n%s M le reste de "
				   "l'image au bit\n",
				   diffFond, nFond, mFond ? "[ ok ]" : "[ROUGE]");
			printf("retour au Realiste : %u px differents de la premiere image (0 attendu)\n%s R retour au Realiste au "
				   "bit\n",
				   diffRetour, diffRetour == 0 ? "[ ok ]" : "[ROUGE]");
			printf("-- temoin : le Realiste sans option DOIT echouer au critere de palette (ACES eclaircit) --\n");
			const bool t = JugerPalette(D0, Rg, hE, 3, hF, 4, "temoin Realiste (attendu ROUGE)");
			if (t)
				printf("[ROUGE] le temoin passe : le critere de palette ne distingue rien\n");
			if (!d || !m || !mFond || diffRetour != 0 || t)
				rouge |= 2;

			// Planche des trois styles : Realiste | Dessine | Personnalise (neutre, expo 1,3, contraste 1,15, sat 1,2).
			NkImage pl;
			if (pl.Create(kW * 3, kH, math::NkColor(0, 0, 0, 255), 4)) {
				uint8 *dp = pl.Pixels();
				const Image *src[3] = {&D0, &Dd, &Dp};
				for (uint32 y = 0; y < kH; ++y)
					for (uint32 x = 0; x < kW; ++x)
						for (uint32 k = 0; k < 3; ++k)
							for (uint32 c = 0; c < 4; ++c)
								dp[(y * kW * 3 + k * kW + x) * 4 + c] = c == 3 ? 255 : (*src[k])[(y * kW + x) * 4 + c];
				NkImage vg;
				if (vg.Create(kW, kH / 3, math::NkColor(0, 0, 0, 255), 4)) {
					uint8 *v = vg.Pixels();
					for (uint32 y = 0; y < kH / 3; ++y)
						for (uint32 x = 0; x < kW; ++x)
							for (uint32 c = 0; c < 4; ++c)
								v[(y * kW + x) * 4 + c] = dp[((y * 3) * kW * 3 + x * 3) * 4 + c];
					char chemin[1024];
					snprintf(chemin, sizeof(chemin), "%s/%s_planche_trois_styles_vignette.png", b.sortie, b.nomApi);
					printf("%s : %s\n", vg.Save(chemin) ? "vignette ecrite" : "[ECHEC] vignette", chemin);
				}
			}
		}
		return rouge;
	}

	// ── SCENE FEUILLES : une plaque de test a decoupe alpha ──────────────────
	NkMeshHandle Plaque(Banc &b, bool horizontale) {
		NkVertex3D v[4] = {};
		const float32 u[4] = {0.f, 1.f, 1.f, 0.f}, w[4] = {1.f, 1.f, 0.f, 0.f};
		for (int k = 0; k < 4; ++k) {
			const float32 px = u[k] - 0.5f, py = 0.5f - w[k];
			if (horizontale) {
				v[k].pos = {px, 0.f, -py};
				v[k].normal = {0.f, 1.f, 0.f};
			} else {
				v[k].pos = {px, py, 0.f};
				v[k].normal = {0.f, 0.f, 1.f};
			}
			v[k].tangent = {1.f, 0.f, 0.f};
			v[k].uv = {u[k], w[k]};
			v[k].uv2 = {u[k], w[k]};
			v[k].color = 0xFFFFFFFFu;
		}
		const uint32 idx[6] = {0, 1, 2, 0, 2, 3};
		NkMeshDesc md = NkMeshDesc::Simple(renderer::NkVertexLayout::Default3D(), v, 4, idx, 6);
		md.bounds = {{-0.5f, -0.5f, -0.5f}, {0.5f, 0.5f, 0.5f}};
		md.debugName = NkString(horizontale ? "plaque_h" : "plaque_v");
		return b.meshes->Create(md);
	}

	// Feuille ovale : demi-axes 0,46 et 0,346 (en fraction du cote) -> aire pi a b = 0,50.
	NkTexHandle TextureFeuille(Banc &b) {
		const uint32 n = 128;
		NkVector<uint8> px;
		px.Resize(n * n * 4);
		for (uint32 y = 0; y < n; ++y)
			for (uint32 x = 0; x < n; ++x) {
				const float32 fx = ((float32)x + 0.5f) / n - 0.5f, fy = ((float32)y + 0.5f) / n - 0.5f;
				const float32 e = (fx * fx) / (0.346f * 0.346f) + (fy * fy) / (0.46f * 0.46f);
				uint8 *p = px.Data() + (y * n + x) * 4;
				p[0] = p[1] = p[2] = 255;
				p[3] = e <= 1.f ? 255 : 0;
			}
		NkTextureCreateDesc td;
		td.pixels = px.Data();
		td.width = n;
		td.height = n;
		td.srgb = false;
		td.genMips = false;
		td.debugName = "feuille_ovale";
		return b.tex->Create(td);
	}

	int SceneFeuilles(Banc &b) {
		printf("\n--- scene feuilles : plaque a decoupe alpha (feuille ovale, aire 0,50) ---\n");
		NkMeshHandle pv = Plaque(b, false), ph = Plaque(b, true);
		NkTexHandle tf = TextureFeuille(b);
		NkMeshHandle cube = b.meshes->GetCube();
		if (!pv.IsValid() || !ph.IsValid() || !tf.IsValid()) {
			printf("[ECHEC] plaque ou texture\n");
			return 1;
		}
		const float32 sF[4] = {0.0f, 0.10f, 0.55f, 0.90f};
		const char *const hF[4] = {"#2C6638", "#4A9A34", "#8BC53D", "#C4E26A"};
		const Palette palF = PaletteDe(sF, hF, 4);
		NkMaterial *feuille = Dessine(b, palF, "#12301C", 3.6f, 2.0f);
		NkMaterial *feuilleSansEncre = Dessine(b, palF, "#12301C", 0.f, 0.f);
		NkMaterial *feuillePleine = Dessine(b, palF, "#12301C", 0.f, 0.f);
		NkMaterial *sol = NkMaterial::Create(b.mats, NkMaterialType::NK_MaterialType_PBR_Metallic);
		if (!feuille || !feuilleSansEncre || !feuillePleine || !sol) {
			printf("[ECHEC] materiaux\n");
			return 1;
		}
		NkMaterial *const plaques[3] = {feuille, feuilleSansEncre, feuillePleine};
		for (int k = 0; k < 3; ++k) {
			plaques[k]->SetAlbedoMap(tf);
			plaques[k]->SetAlphaCutout(Mut("sans_decoupe") ? 0.f : 0.5f);
		}
		feuille->SetCastShadowAlphaTest(true);
		feuilleSansEncre->SetCastShadowAlphaTest(!Mut("ombre_pleine"));
		// L'ombre SANS decoupe : la reference du rapport (la plaque entiere).
		feuillePleine->SetCastShadowAlphaTest(false);
		sol->SetAlbedo({0.6f, 0.6f, 0.6f});
		sol->SetRoughness(0.8f);

		int rouge = 0;
		// C5a : la plaque de face, ortho (4 m de champ : la plaque de 2 m = 256 px au centre).
		{
			NkSceneContext ctx;
			ctx.camera.SetPosition({0.f, 0.f, 10.f});
			ctx.camera.SetTarget({0.f, 0.f, 0.f});
			ctx.camera.SetUp({0.f, 1.f, 0.f});
			ctx.camera.SetAspect(kW, kH);
			ctx.camera.SetNearFar(1.f, 30.f);
			ctx.camera.SetOrtho(true, 2.f);
			NkLightDesc s;
			s.type = NkLightType::NK_LightType_Directional;
			s.direction = {0.3f, -0.5f, -0.8f};
			s.color = {1.f, 1.f, 1.f};
			s.intensity = 3.f;
			ctx.lights.PushBack(s);
			NkVector<NkDrawCall3D> dcs;
			NkDrawCall3D dc;
			dc.mesh = pv;
			dc.material = feuille->GetInstHandle();
			NkMat4f m = NkMat4f::Identity();
			m[0][0] = m[1][1] = m[2][2] = 2.f;
			dc.transform = m;
			dc.aabb = {{-1.f, -1.f, -0.1f}, {1.f, 1.f, 0.1f}};
			dcs.PushBack(dc);
			Image P;
			if (!Rendre(b, ctx, dcs, P)) {
				printf("[ECHEC] relecture\n");
				return 1;
			}
			Ecrire(b, P, "feuille_plaque");
			uint32 cv = 0;
			for (int y = 128; y < 384; ++y)
				for (int x = 128; x < 384; ++x)
					cv += Couvert(P, x, y) ? 1u : 0u;
			const double couv = cv / 65536.0;
			uint32 nBord = 0;
			const double bord = BordEncre(P, nBord);
			const bool ok = couv >= 0.4 && couv <= 0.6 && bord >= 0.98 && nBord > 100;
			printf("C5a plaque : couverture %.4f du carre (dans [0,4 ; 0,6], ovale = 0,50) ; bord_encre %.4f sur %u px "
				   "(>= 0,98)\n%s C5a decoupe et encre du bord decoupe\n",
				   couv, bord, nBord, ok ? "[ ok ]" : "[ROUGE]");
			if (!ok)
				rouge = 2;
		}
		// C5b : l'ombre de la plaque horizontale (2,5 m) sur un sol, vue de dessus.
		{
			NkSceneContext ctx;
			ctx.camera.SetPosition({0.f, 12.f, 0.f});
			ctx.camera.SetTarget({0.f, 0.f, 0.f});
			ctx.camera.SetUp({0.f, 0.f, -1.f});
			ctx.camera.SetAspect(kW, kH);
			ctx.camera.SetNearFar(1.f, 30.f);
			ctx.camera.SetOrtho(true, 2.5f);
			NkLightDesc s;
			s.type = NkLightType::NK_LightType_Directional;
			s.direction = {0.6f, -0.8f, 0.f};
			s.color = {1.f, 1.f, 1.f};
			s.intensity = 3.f;
			ctx.lights.PushBack(s);
			NkDrawCall3D dsol;
			dsol.mesh = cube;
			dsol.material = sol->GetInstHandle();
			dsol.transform = NkMat4f::Identity();
			dsol.transform[0][0] = 10.f;
			dsol.transform[1][1] = 0.1f;
			dsol.transform[2][2] = 10.f;
			dsol.transform[3][1] = -0.05f;
			dsol.aabb = {{-5.f, -0.1f, -5.f}, {5.f, 0.f, 5.f}};
			auto PlaqueH = [&](NkMaterial *m, bool ombre) {
				NkDrawCall3D dc;
				dc.mesh = ph;
				dc.material = m->GetInstHandle();
				NkMat4f t = NkMat4f::Identity();
				t[0][0] = t[1][1] = t[2][2] = 1.5f;
				t[3][0] = -0.9f;
				t[3][1] = 2.5f;
				dc.transform = t;
				dc.aabb = {{-1.65f, 2.4f, -0.75f}, {-0.15f, 2.6f, 0.75f}};
				dc.castShadow = ombre;
				return dc;
			};
			NkVector<NkDrawCall3D> g, p, sAlpha, sPleine;
			g.PushBack(dsol);
			p.PushBack(dsol);
			p.PushBack(PlaqueH(feuilleSansEncre, false));
			sAlpha.PushBack(dsol);
			sAlpha.PushBack(PlaqueH(feuilleSansEncre, true));
			sPleine.PushBack(dsol);
			sPleine.PushBack(PlaqueH(feuillePleine, true));
			Image G, P, S, F;
			if (!Rendre(b, ctx, g, G) || !Rendre(b, ctx, p, P) || !Rendre(b, ctx, sAlpha, S) ||
				!Rendre(b, ctx, sPleine, F)) {
				printf("[ECHEC] relecture\n");
				return 1;
			}
			Ecrire(b, S, "feuille_ombre");
			Ecrire(b, F, "feuille_ombre_pleine");
			uint32 aS = 0, aF = 0, plaque = 0;
			for (int y = 0; y < (int)kH; ++y)
				for (int x = 0; x < (int)kW; ++x) {
					if (Ecart(Px(P, x, y), Px(G, x, y)) > 3) {
						plaque++;
						continue; // la plaque elle-meme, vue de dessus
					}
					const double lg = Lum01(Px(G, x, y));
					aS += (Lum01(Px(S, x, y)) < lg - 0.08) ? 1u : 0u;
					aF += (Lum01(Px(F, x, y)) < lg - 0.08) ? 1u : 0u;
				}
			const double rapport = aF ? (double)aS / aF : 0.0;
			const bool ok = aF > 2000 && rapport >= 0.4 && rapport <= 0.7;
			printf(
				"C5b ombre : plaque %u px ; ombre decoupee %u px, ombre pleine %u px, rapport %.4f (dans [0,4 ; 0,7])\n"
				"%s C5b ombre du bord decoupe\n",
				plaque, aS, aF, rapport, ok ? "[ ok ]" : "[ROUGE]");
			if (!ok)
				rouge = 2;
		}
		return rouge;
	}

} // namespace

namespace {
	// ── SCENE STYLES (07/12/2026) : P (courbes et reglages du Personnalise) et L (lumieres) ──────
	// Six plaques cote a cote. P : aplats toon d'une couleur sous une lumiere de face de couleur (2, 2, 2) : la HDR
	// vaut 2 x couleur (le toon a palette n'a ni intensite ni ambiance) ; chaque sortie est comparee a la formule du
	// nuanceur, recalculee ici. L : plaques PBR, courbe aucune, sortie decodee en lineaire.
	const int kPlaques = 6;
	const float32 kHdrP[kPlaques][3] = {{0.04f, 0.04f, 0.04f}, {0.18f, 0.18f, 0.18f}, {0.5f, 0.5f, 0.5f},
										{0.9f, 0.9f, 0.9f},	   {1.8f, 1.8f, 1.8f},	  {1.2f, 0.6f, 0.2f}};

	float32 Borne01(float32 v) {
		return v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
	}

	void CourbeCpu(int code, const float32 in[3], float32 out[3]) {
		if (code == 1) { // neutre (Khronos), la loi de pp_tonemap
			const float32 pl = in[0] < in[1] ? (in[0] < in[2] ? in[0] : in[2]) : (in[1] < in[2] ? in[1] : in[2]);
			const float32 dec = pl < 0.08f ? pl - 6.25f * pl * pl : 0.04f;
			float32 cn[3] = {in[0] - dec, in[1] - dec, in[2] - dec};
			const float32 cr = cn[0] > cn[1] ? (cn[0] > cn[2] ? cn[0] : cn[2]) : (cn[1] > cn[2] ? cn[1] : cn[2]);
			if (cr < 0.76f) {
				for (int c = 0; c < 3; ++c)
					out[c] = Borne01(cn[c]);
				return;
			}
			const float32 mg = 0.24f, nv = 1.f - mg * mg / (cr + mg - 0.76f);
			const float32 ds = 1.f - 1.f / (0.15f * (cr - nv) + 1.f);
			for (int c = 0; c < 3; ++c)
				out[c] = Borne01(cn[c] * nv / cr * (1.f - ds) + nv * ds);
			return;
		}
		for (int c = 0; c < 3; ++c) {
			const float32 x = in[c];
			if (code == 0)
				out[c] = Borne01((x * (2.51f * x + 0.03f)) / (x * (2.43f * x + 0.59f) + 0.14f));
			else if (code == 2)
				out[c] = Borne01(x / (1.f + x));
			else
				out[c] = Borne01(x);
		}
	}

	float32 SrgbCpu(float32 v) {
		return v <= 0.0031308f ? 12.92f * v : 1.055f * math::NkPow(v, 1.f / 2.4f) - 0.055f;
	}

	// La sortie attendue d'une plaque : code (0..3 courbe, 4 Dessine), exposition, contraste, saturation, gamma.
	void AttenduCpu(const float32 hdr[3], int code, float32 expo, float32 ct, float32 sat, float32 gamma,
					float32 o[3]) {
		if (code == 4) {
			for (int c = 0; c < 3; ++c)
				o[c] = gamma > 1.01f ? SrgbCpu(Borne01(hdr[c])) : Borne01(hdr[c]);
			return;
		}
		const float32 e[3] = {hdr[0] * expo, hdr[1] * expo, hdr[2] * expo};
		CourbeCpu(code, e, o);
		if (ct != 1.f) {
			const float32 l = 0.2126f * o[0] + 0.7152f * o[1] + 0.0722f * o[2];
			if (l > 1e-6f)
				for (int c = 0; c < 3; ++c)
					o[c] = Borne01(o[c] * (0.18f * math::NkPow(l / 0.18f, ct) / l));
		}
		if (gamma > 1.01f)
			for (int c = 0; c < 3; ++c)
				o[c] = math::NkPow(o[c], 1.f / gamma);
		if (sat != 1.f) {
			const float32 l = 0.2126f * o[0] + 0.7152f * o[1] + 0.0722f * o[2];
			for (int c = 0; c < 3; ++c)
				o[c] = Borne01(l + (o[c] - l) * sat);
		}
	}

	// Moyenne d'un carre de 9 x 9 au centre de la plaque k (0..5), en 0..255.
	void LirePlaque(const Image &im, int k, float32 o[3]) {
		const int cx = (int)((k + 0.5f) * kW / kPlaques), cy = (int)kH / 2;
		double s[3] = {0, 0, 0};
		for (int y = cy - 4; y <= cy + 4; ++y)
			for (int x = cx - 4; x <= cx + 4; ++x)
				for (int c = 0; c < 3; ++c)
					s[c] += Px(im, x, y)[c];
		for (int c = 0; c < 3; ++c)
			o[c] = (float32)(s[c] / 81.0);
	}

	int SceneStyles(Banc &b) {
		printf("\n--- scene styles : courbes, reglages du Personnalise, lumieres ---\n");
		NkMeshHandle pv = Plaque(b, false);
		if (!pv.IsValid()) {
			printf("[ECHEC] plaque\n");
			return 1;
		}
		NkSceneContext ctx;
		ctx.camera.SetPosition({0.f, 0.f, 10.f});
		ctx.camera.SetTarget({0.f, 0.f, 0.f});
		ctx.camera.SetUp({0.f, 1.f, 0.f});
		ctx.camera.SetAspect(kW, kH);
		ctx.camera.SetNearFar(1.f, 60.f);
		ctx.camera.SetOrtho(true, 0.5f * kPlaques);
		auto Placer = [&](int k, NkMaterial *m, NkVector<NkDrawCall3D> &dcs) {
			NkDrawCall3D dc;
			dc.mesh = pv;
			dc.material = m->GetInstHandle();
			dc.transform = NkMat4f::Identity();
			dc.transform[0][0] = 0.9f;
			dc.transform[1][1] = 0.9f;
			dc.transform[3][0] = (float32)k + 0.5f - 0.5f * kPlaques;
			dcs.PushBack(dc);
		};
		const float32 gamma = b.device->IsSwapchainSrgb() ? 1.f : b.r->GetConfig().postProcess.gamma;
		printf("gamma de sortie : %.2f\n", gamma);
		const NkPostConfig ppAvant = b.r->GetConfig().postProcess;
		int rouge = 0;

		// ── P ──
		{
			NkVector<NkDrawCall3D> dcs;
			for (int k = 0; k < kPlaques; ++k) {
				NkMaterial *m = Unie(b, {kHdrP[k][0] * 0.5f, kHdrP[k][1] * 0.5f, kHdrP[k][2] * 0.5f});
				if (!m) {
					printf("[ECHEC] materiau\n");
					return 1;
				}
				Placer(k, m, dcs);
			}
			NkSceneContext c = ctx;
			NkLightDesc l;
			l.type = NkLightType::NK_LightType_Directional;
			l.direction = {0.f, 0.f, -1.f};
			l.color = {2.f, 2.f, 2.f};
			l.intensity = 3.f;
			c.lights.PushBack(l);

			struct Cas {
					const char *nom;
					NkRenderLook style;
					int code;
					float32 expo, ct, sat;
			};

			const NkRenderLook R = NkRenderLook::NK_RenderLook_Realistic, P = NkRenderLook::NK_RenderLook_Custom,
							   D = NkRenderLook::NK_RenderLook_Drawn;
			const Cas cas[10] = {{"Realiste (ACES)", R, 0, 1.f, 1.f, 1.f},
								 {"Perso ACES", P, 0, 1.f, 1.f, 1.f},
								 {"Perso neutre", P, 1, 1.f, 1.f, 1.f},
								 {"Perso Reinhard", P, 2, 1.f, 1.f, 1.f},
								 {"Perso aucune", P, 3, 1.f, 1.f, 1.f},
								 {"Perso aucune expo 2", P, 3, 2.f, 1.f, 1.f},
								 {"Perso aucune contraste 1,5", P, 3, 1.f, 1.5f, 1.f},
								 {"Perso aucune saturation 0", P, 3, 1.f, 1.f, 0.f},
								 {"Perso aucune saturation 1,5", P, 3, 1.f, 1.f, 1.5f},
								 {"Dessine", D, 4, 1.f, 1.f, 1.f}};
			float32 lin1[kPlaques][3] = {}, lin2[kPlaques][3] = {};
			for (int i = 0; i < 10; ++i) {
				NkPostConfig pp = ppAvant;
				pp.renderLook = cas[i].style;
				pp.curve = (NkToneOperator)(cas[i].code < 4 ? cas[i].code : 0);
				pp.exposure = cas[i].expo;
				pp.contrast = cas[i].ct;
				pp.saturation = cas[i].sat;
				b.r->SetPostConfig(pp);
				Image im;
				if (!Rendre(b, c, dcs, im)) {
					printf("[ECHEC] relecture\n");
					return 1;
				}
				float32 pire = 0.f;
				for (int k = 0; k < kPlaques; ++k) {
					float32 mes[3], att[3];
					LirePlaque(im, k, mes);
					AttenduCpu(kHdrP[k], cas[i].code, cas[i].expo, cas[i].ct, cas[i].sat, gamma, att);
					for (int ch = 0; ch < 3; ++ch) {
						const float32 e = mes[ch] - att[ch] * 255.f;
						const float32 ae = e < 0.f ? -e : e;
						if (ae > pire)
							pire = ae;
						if (i == 4)
							lin1[k][ch] = gamma > 1.01f ? math::NkPow(mes[ch] / 255.f, gamma) : mes[ch] / 255.f;
						if (i == 5)
							lin2[k][ch] = gamma > 1.01f ? math::NkPow(mes[ch] / 255.f, gamma) : mes[ch] / 255.f;
					}
					if (k == 5 || k == 1)
						printf("    plaque %d : mesure (%.1f %.1f %.1f) attendu (%.1f %.1f %.1f)\n", k, mes[0], mes[1],
							   mes[2], att[0] * 255.f, att[1] * 255.f, att[2] * 255.f);
				}
				const bool ok = pire <= 2.f;
				printf("%s P %s : pire ecart a la formule %.2f / 255 (<= 2)\n", ok ? "[ ok ]" : "[ROUGE]", cas[i].nom,
					   pire);
				if (!ok)
					rouge |= 2;
			}
			// Exposition x 2, courbe aucune : lineaire x 2 a 2 % sur les plaques non ecretees (0, 1, 5 : HDR x 2 < 1).
			float32 pireR = 0.f;
			for (int k = 0; k < 2; ++k) {
				const float32 r = lin2[k][1] / (lin1[k][1] > 1e-6f ? lin1[k][1] : 1e-6f);
				const float32 e = r > 2.f ? r / 2.f - 1.f : 1.f - r / 2.f;
				if (e > pireR)
					pireR = e;
				printf("    plaque %d : lineaire %.4f -> %.4f, rapport %.4f\n", k, lin1[k][1], lin2[k][1], r);
			}
			printf("%s P exposition x 2 -> lineaire x 2 (ecart %.4f, <= 0,02)\n", pireR <= 0.02f ? "[ ok ]" : "[ROUGE]",
				   pireR);
			if (pireR > 0.02f)
				rouge |= 2;
		}

		// ── L : lumieres sur des plaques PBR (albedo 0,5), Personnalise courbe aucune, sortie decodee en lineaire ──
		{
			NkPostConfig pp = ppAvant;
			pp.renderLook = NkRenderLook::NK_RenderLook_Custom;
			pp.curve = NkToneOperator::NK_ToneOperator_None;
			pp.exposure = 1.f;
			b.r->SetPostConfig(pp);
			NkMaterial *clair = NkMaterial::Create(b.mats, NkMaterialType::NK_MaterialType_PBR_Metallic);
			NkMaterial *sombre = NkMaterial::Create(b.mats, NkMaterialType::NK_MaterialType_PBR_Metallic);
			if (!clair || !sombre) {
				printf("[ECHEC] materiaux PBR\n");
				return 1;
			}
			clair->SetAlbedo({0.8f, 0.8f, 0.8f});
			sombre->SetAlbedo({0.3f, 0.3f, 0.3f});
			clair->SetRoughness(1.f);
			sombre->SetRoughness(1.f);
			NkVector<NkDrawCall3D> dcs;
			for (int k = 0; k < kPlaques; ++k) {
				// Des PAVES plats (le cube du moteur, son enroulement), pas la plaque du banc : sous le PBR, la plaque
				// rendait 0 en lumiere directe et la bonne valeur en ambiance (sa face est vue comme une face arriere :
				// normale retournee, N.L < 0 ; l'ambiance uniforme ne depend pas de N). Mesure du 07/12, essai1.
				Placer(k, k < 3 ? clair : sombre, dcs);
				dcs[dcs.Size() - 1].mesh = b.meshes->GetCube();
				dcs[dcs.Size() - 1].transform[2][2] = 0.05f;
				// (07/12) L'ALBEDO DU PBR EN RASTER VIENT DU DRAW CALL, pas de l'instance. Mesure (essai2
				// de -2) : 0,8 et 0,3 donnaient tous deux 0,1113 = albedo 1 (0,4 x 0,866 / pi). Code : pbr.frag.nksl
				// lit albedo = texture x vColor, vColor = couleur de sommet x uObj.tint (= dc.tint) ; uMat.albedo n'y
				// est lu nulle part (choix ecrit dans pbr.frag.nksl, « albedo, metallic et roughness RESTENT sur uObj »
				// : NKCraft pose les deux, les multiplier mettrait l'albedo au carre). SetAlbedo / SetRoughness
				// ci-dessus ne servent qu'au traceur. Le banc pose donc l'albedo et la rugosite par le canal que le
				// raster lit. Mutation albedo_par_instance : l'ancien banc (instance seule) ; L4 doit rougir.
				if (!Mut("albedo_par_instance")) {
					const float32 alb = k < 3 ? 0.8f : 0.3f;
					dcs[dcs.Size() - 1].tint = {alb, alb, alb};
					dcs[dcs.Size() - 1].roughness = 1.f;
				}
			}
			auto Lin = [&](const Image &im, int k, float32 o[3]) {
				LirePlaque(im, k, o);
				for (int c = 0; c < 3; ++c)
					o[c] = gamma > 1.01f ? math::NkPow(o[c] / 255.f, gamma) : o[c] / 255.f;
			};
			auto Soleil = [&](NkVec3f coul, float32 inten) {
				NkSceneContext c = ctx;
				NkLightDesc l;
				l.type = NkLightType::NK_LightType_Directional;
				l.direction = {0.f, -0.5f, -0.866f};
				l.color = coul;
				l.intensity = inten;
				// NK_RD2_OMBRE=0 : le soleil sans ombre portee (diagnostic : une plaque face a la lumiere a 0 ?).
				l.castShadow = EnvF("NK_RD2_OMBRE", 1.f) > 0.5f;
				c.lights.PushBack(l);
				return c;
			};
			Image iBlanc, iCoul, iDouble, iAmb, iNoir;
			const NkVec3f coulSoleil = Mut("lumiere_ignoree") ? NkVec3f{1.f, 1.f, 1.f} : NkVec3f{1.f, 0.5f, 0.25f};
			bool ok = Rendre(b, Soleil({1.f, 1.f, 1.f}, 0.4f), dcs, iBlanc) &&
					  Rendre(b, Soleil(coulSoleil, 0.4f), dcs, iCoul) &&
					  Rendre(b, Soleil({1.f, 1.f, 1.f}, 0.8f), dcs, iDouble);
			// Ambiance seule (aucune lumiere) : SetIBLColor / SetIBLStrength, sans monde charge (ambiance uniforme).
			b.r3d->SetIBLStrength(0.3f);
			b.r3d->SetIBLColor({0.3f, 0.6f, 1.f});
			ok = ok && Rendre(b, ctx, dcs, iAmb);
			b.r3d->SetIBLStrength(0.f);
			b.r3d->SetIBLColor({1.f, 1.f, 1.f});
			ok = ok && Rendre(b, ctx, dcs, iNoir);
			b.r->SetPostConfig(ppAvant);
			if (!ok) {
				printf("[ECHEC] relecture (lumieres)\n");
				return 1;
			}
			Ecrire(b, iCoul, "lumieres_soleil_colore");
			Ecrire(b, iAmb, "lumieres_ambiance_coloree");
			float32 w[3], cc[3], d2[3], a[3], n[3], s[3];
			Lin(iBlanc, 1, w);
			Lin(iCoul, 1, cc);
			Lin(iDouble, 1, d2);
			Lin(iAmb, 1, a);
			Lin(iNoir, 1, n);
			Lin(iBlanc, 4, s);
			const float32 gR = cc[1] / cc[0], bR = cc[2] / cc[0];
			const bool l1 = gR > 0.49f && gR < 0.51f && bR > 0.245f && bR < 0.255f && w[0] < 0.9f;
			printf("L1 soleil (1 ; 0,5 ; 0,25) : lineaire (%.4f %.4f %.4f), G/R %.4f, B/R %.4f (0,5 et 0,25 a 2 "
				   "%%)\n%s L1 "
				   "couleur du soleil\n",
				   cc[0], cc[1], cc[2], gR, bR, l1 ? "[ ok ]" : "[ROUGE]");
			const float32 aG = a[1] / (a[2] > 1e-6f ? a[2] : 1e-6f), aR = a[0] / (a[2] > 1e-6f ? a[2] : 1e-6f);
			const bool l2 = a[2] > 0.01f && aG > 0.582f && aG < 0.618f && aR > 0.291f && aR < 0.309f;
			printf("L2 ambiance (0,3 ; 0,6 ; 1) : lineaire (%.4f %.4f %.4f), R/B %.4f, G/B %.4f (0,3 et 0,6 a 3 "
				   "%%)\n%s L2 "
				   "couleur de l'ambiance\n",
				   a[0], a[1], a[2], aR, aG, l2 ? "[ ok ]" : "[ROUGE]");
			const float32 r2 = d2[1] / (w[1] > 1e-6f ? w[1] : 1e-6f);
			const bool l3 = r2 > 1.9f && r2 < 2.1f && d2[1] < 0.95f;
			printf("L3 puissance x 2 : lineaire %.4f -> %.4f, rapport %.4f (2 a 5 %%)\n%s L3 puissance x 2\n", w[1],
				   d2[1], r2, l3 ? "[ ok ]" : "[ROUGE]");
			const bool l4 = w[1] > s[1] * 1.5f;
			printf("L4 murs clairs : albedo 0,8 -> %.4f ; albedo 0,3 -> %.4f\n%s L4 murs clairs, piece plus claire\n",
				   w[1], s[1], l4 ? "[ ok ]" : "[ROUGE]");
			const bool l5 = n[0] < 1.f / 255.f && n[1] < 1.f / 255.f && n[2] < 1.f / 255.f;
			printf("L5 sans lumiere ni ambiance : lineaire (%.5f %.5f %.5f)\n%s L5 sans lampe, noir\n", n[0], n[1],
				   n[2], l5 ? "[ ok ]" : "[ROUGE]");
			if (!l1 || !l2 || !l3 || !l4 || !l5)
				rouge |= 2;
		}
		return rouge;
	}
} // namespace

int main(int argc, char **argv) {
	(void)argc;
	(void)argv;
	gMutation = EnvS("NK_RD_MUTATION", "");
	const char *envApi = getenv("NK_RD_API");
	NkGraphicsApi api = NkGraphicsApi::NK_GraphicsApi_DX11;
	const char *nomApi = "dx11";
	if (envApi && envApi[0]) {
		if (strcmp(envApi, "gl") == 0) {
			api = NkGraphicsApi::NK_GraphicsApi_OpenGL;
			nomApi = "gl";
		} else if (strcmp(envApi, "vk") == 0) {
			api = NkGraphicsApi::NK_GraphicsApi_Vulkan;
			nomApi = "vk";
		} else if (strcmp(envApi, "dx12") == 0) {
			api = NkGraphicsApi::NK_GraphicsApi_DX12;
			nomApi = "dx12";
		} else if (strcmp(envApi, "dx11") != 0) {
			printf("[ECHEC] NK_RD_API inconnu : %s (dx11|dx12|gl|vk)\n", envApi);
			return 1;
		}
	}
	printf("\n=== NkRenduDessineProbe — dorsal %s, mutation « %s » ===\n", nomApi, gMutation);

	NkDeviceInitInfo di;
	di.api = api;
	di.width = 0; // pas de surface -> sans fenetre
	di.height = 0;
	NkIDevice *device = NkDeviceFactory::Create(di);
	if (!device || !device->IsValid()) {
		printf("[ECHEC] peripherique %s sans surface non cree\n", nomApi);
		return 1;
	}
	if (device->GetApi() != api) {
		printf("[ECHEC] le peripherique obtenu n'est pas %s\n", nomApi);
		return 1;
	}

	NkRendererConfig cfg = NkRendererConfig::ForGame(api, kW, kH);
	cfg.postProcess.bloom = false;
	cfg.postProcess.ssao = false;
	cfg.postProcess.hbao = false;
	cfg.postProcess.fxaa = false;
	cfg.postProcess.taa = false;
	cfg.postProcess.autoExposureStrength = 0.f;
	// Monde noir, soleil seul : la grandeur des aplats de la bibliotheque
	// (eclairage_bandes : soleil seul, monde noir).
	cfg.ibl.iblStrength = 0.f;
	cfg.vsync = false;

	NkRenderer *r = NkRenderer::Create(device, cfg);
	if (!r || !r->Initialize()) {
		printf("[ECHEC] NkRenderer::Initialize\n");
		return 1;
	}
	Banc b;
	b.device = device;
	b.r = r;
	b.meshes = r->GetMeshSystem();
	b.r3d = r->GetRender3D();
	b.mats = r->GetMaterials();
	b.tex = r->GetTextures();
	b.nomApi = nomApi;
	b.sortie = EnvS("NK_RD_SORTIE", "E:/Rihen_Rendus/rendu_dessine/banc");
	if (!b.tex || !b.meshes || !b.r3d || !b.mats) {
		printf("[ECHEC] sous-systemes absents\n");
		return 1;
	}

	NkOffscreenDesc od;
	od.width = kW;
	od.height = kH;
	od.hasDepth = true;
	// UNORM et non le defaut sRGB : OpenGL n'encode pas en sRGB comme les trois
	// autres dorsaux (mesure du 13/09, NkRenduLivresProbe).
	od.colorFmt = NkGPUFormat::NK_GPUFormat_RGBA8_Unorm;
	od.readable = true;
	od.readback = true;
	od.name = NkString("NkRenduDessineProbe");
	NkOffscreenTarget cible;
	if (!cible.Init(device, b.tex, od)) {
		printf("[ECHEC] cible hors ecran\n");
		return 1;
	}
	b.cible = &cible;
	r->SetRenderSizeOverride(kW, kH);
	r->SetFinalColorTarget(b.tex->GetRHIHandle(cible.GetColorResult()));
	// Fond CLAIR (le trait d'encre doit s'en distinguer), lu au coin par les mesures.
	r->SetBackgroundColor({0.78f, 0.80f, 0.84f, 1.f});

	int rouge = 0;
	rouge |= SceneArbre(b);
	rouge |= SceneFeuilles(b);
	rouge |= SceneStyles(b); // (07/12/2026)

	NkRenderer::Destroy(r);
	NkDeviceFactory::Destroy(device);
	printf("\n=== verdict : %s ===\n", rouge == 0 ? "VERT" : (rouge & 1 ? "ECHEC DU BANC" : "ROUGE"));
	return rouge;
}
