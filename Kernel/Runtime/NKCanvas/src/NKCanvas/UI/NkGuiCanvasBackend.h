#pragma once
/**
 * @file NkGuiCanvasBackend.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le pont qui dessine les listes de commandes de NKGui par NKCanvas.
 * @ingroup CanvasModule
 */
#include <cstdio>
#include <cstdlib>
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkGuiCanvasBackend.h — rend un nkgui::NkGuiDrawList via NKCanvas (NkIRenderer2D).
// Backend RÉUTILISABLE (lib) : le cœur NKGui reste render-agnostique ; ce pont
// traduit ses draw-lists en appels NkIRenderer2D. Gère l'atlas de police
// (gray8 -> RGBA blanc+alpha) et les images RGBA pour les commandes texturées.
//
// HEADER-ONLY : NKCanvas ne le compile pas (pas de .cpp) ; seuls les consommateurs
// (qui dépendent déjà de NKGui ET NKCanvas) l'incluent. Modelé sur NkUICanvasBackend.
// =============================================================================
#include "NKCanvas/Renderer/Core/NkIRenderer2D.h"
#include "NKCanvas/Renderer/Core/NkRenderer2DTypes.h" // NkVertex2D
#include "NKCanvas/Renderer/Resources/NkTexture.h"	  // NkTexture / NkTextureFilter
#include "NKContainers/Sequential/NkVector.h"
#include "NKMemory/NKMemory.h"	// NkGetDefaultAllocator
#include "NKMath/NkRectangle.h" // NkRect2i
#include "NKGui/NKGui.h"
#include "NKTime/NkChrono.h"	// NkChrono : chronometres de NK_PHASES. Inclus ICI : NKPA incluait ce fichier sans NKTime avant lui (transit 45149f118, 20 erreurs).

namespace nkentseu {
	namespace renderer {

		// =============================================================================
		// (28/11/2026, blueprint-refonte-3) L'ECHELLE DE RENDU : l'interface travaille en points LOGIQUES et le dorsal
		// multiplie chaque sommet et chaque rognage par k (2560 x 1440 a 100 % -> k = 4/3). Tout suit d'un seul geste :
		// polices, rangees, panneaux, noeuds, prises, fils, icones, marges. k = 1 (le defaut) : rien ne change, au bit pres.
		//
		// LE TEXTE RESTE NET : la police est rasterisee a sa taille PHYSIQUE (13 x k px), puis ses metriques sont
		// ramenees en points (NkEchelleConvertirFace). Chaque quad de glyphe est ensuite recale ICI sur la grille des
		// PIXELS : AddText (NKGui, fige) cale la ligne de base en points ; la table d'un glyphe (ses decalages
		// physiques, entiers) permet de retrouver cette ligne de base exacte et de poser le glyphe au pixel entier, a
		// sa taille d'atlas (un texel par pixel). Un glyphe sans table, ou d'un texte a l'echelle (taille differente
		// de son atlas), est simplement multiplie par k : juste, mais moins net.
		// =============================================================================
		/**
		 * @brief La case d'un glyphe dans la table de recalage d'une police convertie (NkTableEchelle) : sa clé (les
		 *        bits de u0 et v0 dans l'atlas), son haut en points (entier) et en pixels physiques, et sa taille en
		 *        pixels physiques (wp vaut -1 pour une case vide).
		 * @ingroup CanvasModule
		 */
		struct NkGlypheEchelle {
				nkentseu::uint32 cleU = 0u; ///< les bits de u0 (la cle, avec cleV)
				nkentseu::uint32 cleV = 0u;
				nkentseu::float32 ig = 0.f;	 ///< le haut du glyphe en points, ENTIER (ce qu'AddText ajoute a la ligne de base)
				nkentseu::float32 y0p = 0.f; ///< le haut du glyphe en pixels physiques (son decalage d'atlas)
				nkentseu::int32 wp = -1;	 ///< la taille du glyphe en pixels physiques (-1 : case vide)
				nkentseu::int32 hp = 0;
		};

		/**
		 * @brief Donne les 32 bits d'un float tels quels, copiés octet par octet ; sert de clé exacte aux coordonnées
		 *        de texture.
		 * @param f Le float à lire.
		 * @return Ses 32 bits, sous forme d'entier.
		 */
		inline nkentseu::uint32 NkEchelleBits(nkentseu::float32 f) noexcept {
			nkentseu::uint32 u = 0u;
			const unsigned char *s = reinterpret_cast<const unsigned char *>(&f);
			unsigned char *d = reinterpret_cast<unsigned char *>(&u);
			for (int i = 0; i < 4; ++i) {
				d[i] = s[i];
			}
			return u;
		}

		/**
		 * @brief Arrondit au plus proche, la moitié s'éloignant de zéro (-0,5 donne -1).
		 * @param v La valeur à arrondir.
		 * @return La valeur entière la plus proche, en float.
		 */
		inline nkentseu::float32 NkEchelleArrondi(nkentseu::float32 v) noexcept {
			return static_cast<nkentseu::float32>(static_cast<nkentseu::int32>(v < 0.f ? v - 0.5f : v + 0.5f));
		}

		/**
		 * @brief Le recalage d'UN quad de glyphe (pur, verifie par le banc de l'echelle). Entree : le quad en points tel
		 * qu'AddText l'a pose. Sortie : le quad en pixels, coin entier, taille de l'atlas. Faux = pas un glyphe a
		 * sa taille d'atlas (texte a l'echelle) : l'appelant garde la simple multiplication.
		 * @param k L'échelle de rendu (pixels par point).
		 * @param g La case du glyphe dans la table de sa police.
		 * @param x0 Bord gauche du quad, en points.
		 * @param y0 Bord haut du quad, en points.
		 * @param x1 Bord droit du quad, en points.
		 * @param y1 Bord bas du quad, en points.
		 * @param X0 En sortie : bord gauche en pixels, entier.
		 * @param Y0 En sortie : bord haut en pixels, entier.
		 * @param X1 En sortie : bord droit en pixels (X0 + largeur de l'atlas).
		 * @param Y1 En sortie : bord bas en pixels (Y0 + hauteur de l'atlas).
		 * @return Vrai si le quad est recalé ; faux si la case est vide ou si la taille du quad multipliée par k n'est
		 *         pas celle du glyphe dans l'atlas (les sorties ne sont alors pas écrites).
		 */
		inline bool NkEchelleCalerGlyphe(nkentseu::float32 k, const NkGlypheEchelle &g, nkentseu::float32 x0, nkentseu::float32 y0,
										 nkentseu::float32 x1, nkentseu::float32 y1, nkentseu::float32 &X0, nkentseu::float32 &Y0,
										 nkentseu::float32 &X1, nkentseu::float32 &Y1) noexcept {
			const nkentseu::int32 w = static_cast<nkentseu::int32>(NkEchelleArrondi((x1 - x0) * k));
			const nkentseu::int32 h = static_cast<nkentseu::int32>(NkEchelleArrondi((y1 - y0) * k));
			if (g.wp < 0 || w != g.wp || h != g.hp) {
				return false;
			}
			// x : la face convertie n'est pas calee en points (subpixelH), x0 = plume + x0p / k exactement.
			X0 = NkEchelleArrondi(x0 * k);
			// y : AddText a pose y0 = cale(ligne de base) + ig, ig entier : la ligne de base calee est y0 - ig.
			Y0 = NkEchelleArrondi((y0 - g.ig) * k + g.y0p);
			X1 = X0 + static_cast<nkentseu::float32>(g.wp);
			Y1 = Y0 + static_cast<nkentseu::float32>(g.hp);
			return true;
		}

		/**
		 * @brief La table d'une police convertie, par texId : une table de hachage ouverte (puissance de deux).
		 * @ingroup CanvasModule
		 */
		struct NkTableEchelle {
				nkentseu::uint32 texId = 0u;
				const ::nkentseu::NkFont *face = nullptr;
				nkentseu::float32 tailleLogique = 0.f; ///< face->fontSize APRES conversion (la marque : deja convertie)
				nkentseu::float32 k = 1.f;
				nkentseu::NkVector<NkGlypheEchelle> cases;
				nkentseu::uint32 masque = 0u;

				/**
				 * @brief Cherche la case d'un glyphe par sa clé (sondage linéaire dans la table de hachage).
				 * @param u Les bits de la coordonnée u du coin haut gauche du glyphe dans l'atlas (NkEchelleBits).
				 * @param v Les bits de la coordonnée v du même coin.
				 * @return La case trouvée, ou nullptr si la table est vide ou si la clé n'y est pas.
				 */
				const NkGlypheEchelle *Trouver(nkentseu::uint32 u, nkentseu::uint32 v) const noexcept {
					if (cases.Size() == 0u) {
						return nullptr;
					}
					nkentseu::uint32 i = (u * 2654435761u ^ v * 40503u) & masque;
					for (nkentseu::uint32 n = 0; n <= masque; ++n) {
						const NkGlypheEchelle &c = cases[i];
						if (c.wp < 0) {
							return nullptr;
						}
						if (c.cleU == u && c.cleV == v) {
							return &c;
						}
						i = (i + 1u) & masque;
					}
					return nullptr;
				}
		};

		/**
		 * @brief Ramene une face rasterisee a sa taille PHYSIQUE en points (k > 1) et remplit sa table. Rend vrai si la face
		 * a ete convertie (fausse si k vaut 1 ou si la face l'est deja).
		 * @param face La police rasterisée à sa taille physique ; ses métriques et ses glyphes sont divisés par k EN
		 *             PLACE, et son réglage sousPixelH est allumé.
		 * @param k L'échelle de rendu (pixels par point).
		 * @param t La table à remplir (vidée puis refaite).
		 * @return Vrai si la police a été convertie ; faux si k vaut 1 (à 0,001 près) ou si elle l'a déjà été avec ce k
		 *         par cette table.
		 */
		inline bool NkEchelleConvertirFace(::nkentseu::NkFont &face, nkentseu::float32 k, NkTableEchelle &t) noexcept {
			if (k > 0.999f && k < 1.001f) {
				return false;
			}
			if (t.face == &face && t.k == k && face.fontSize == t.tailleLogique) {
				return false; // deja convertie
			}
			const nkentseu::float32 ik = 1.f / k;
			nkentseu::uint32 cap = 16u;
			while (cap < face.glyphCount * 2u + 2u) {
				cap <<= 1u;
			}
			t.cases.Clear();
			t.cases.Resize(cap);
			for (nkentseu::uint32 i = 0; i < cap; ++i) {
				t.cases[i] = NkGlypheEchelle();
			}
			t.masque = cap - 1u;
			for (nkentseu::uint32 gi = 0; gi < face.glyphCount; ++gi) {
				::nkentseu::NkFontGlyph &g = face.glyphs[gi];
				const nkentseu::float32 x0p = g.x0, y0p = g.y0, y1p = g.y1;
				const nkentseu::int32 wp = static_cast<nkentseu::int32>(NkEchelleArrondi(g.x1 - g.x0));
				const nkentseu::int32 hp = static_cast<nkentseu::int32>(NkEchelleArrondi(g.y1 - g.y0));
				const nkentseu::float32 ig = NkEchelleArrondi(y0p * ik);
				g.x0 = x0p * ik;
				g.x1 = g.x1 * ik;
				g.y0 = ig;
				g.y1 = ig + (y1p - y0p) * ik;
				g.advanceX = g.advanceX * ik;
				if (!g.visible) {
					continue;
				}
				NkGlypheEchelle e;
				e.cleU = NkEchelleBits(g.u0);
				e.cleV = NkEchelleBits(g.v0);
				e.ig = ig;
				e.y0p = y0p;
				e.wp = wp;
				e.hp = hp;
				nkentseu::uint32 s = (e.cleU * 2654435761u ^ e.cleV * 40503u) & t.masque;
				while (t.cases[s].wp >= 0 && !(t.cases[s].cleU == e.cleU && t.cases[s].cleV == e.cleV)) {
					s = (s + 1u) & t.masque;
				}
				t.cases[s] = e;
			}
			face.fontSize *= ik;
			face.ascent *= ik;
			face.descent *= ik;
			face.lineAdvance *= ik;
			face.fallbackAdvanceX *= ik;
			// AddText ne cale plus x en points (il le ferait sur une grille de 1/k pixel) : le dorsal le cale au pixel.
			face.config.subpixelH = true;
			t.face = &face;
			t.k = k;
			t.tailleLogique = face.fontSize;
			return true;
		}

		/**
		 * @brief Convertit une police (rasterisee a sa taille physique) et range sa table sous son texId dans `tables`.
		 * @param f La police NKGui ; rien si sa face est nulle.
		 * @param k L'échelle de rendu (pixels par point).
		 * @param tables Les tables, une par texId : celle de f.texId est créée si elle manque.
		 * @return Le résultat de NkEchelleConvertirFace ; faux aussi si la face est nulle ou si k vaut 1.
		 */
		inline bool NkEchelleConvertirPolice(nkgui::NkGuiFont &f, nkentseu::float32 k, nkentseu::NkVector<NkTableEchelle> &tables) noexcept {
			if (f.face == nullptr || (k > 0.999f && k < 1.001f)) {
				return false;
			}
			NkTableEchelle *t = nullptr;
			for (nkentseu::uint32 i = 0; i < tables.Size(); ++i) {
				if (tables[i].texId == f.texId) {
					t = &tables[i];
					break;
				}
			}
			if (t == nullptr) {
				tables.PushBack(NkTableEchelle());
				t = &tables[tables.Size() - 1u];
				t->texId = f.texId;
			}
			return NkEchelleConvertirFace(*f.face, k, *t);
		}

		/**
		 * @brief La table d'un texId parmi `n` (nullptr si aucune).
		 * @param tables Le tableau des tables (nul accepté).
		 * @param n Le nombre de tables.
		 * @param texId L'identifiant de texture de la police cherchée.
		 * @return La table de ce texId, ou nullptr.
		 */
		inline const NkTableEchelle *NkEchelleTable(const NkTableEchelle *tables, nkentseu::uint32 n, nkentseu::uint32 texId) noexcept {
			for (nkentseu::uint32 i = 0; tables != nullptr && i < n; ++i) {
				if (tables[i].texId == texId) {
					return &tables[i];
				}
			}
			return nullptr;
		}

		/**
		 * @brief (28/11/2026, blueprint-refonte-3) Une liste d'affichage en points -> en pixels, EN PLACE : les captures la
		 * rasterisent ensuite a la taille physique (NkGuiDrawListRaster, NKGui). Le meme recalage des glyphes que le
		 * dorsal (NkEchelleCalerGlyphe). Rend le nombre de glyphes recales.
		 * @param dl La liste d'affichage, modifiée EN PLACE : sommets et rognages passent en pixels.
		 * @param k L'échelle de rendu (pixels par point).
		 * @param tables Les tables des polices converties.
		 * @param nTables Le nombre de tables.
		 * @return Le nombre de quads de glyphes recalés au pixel ; 0, et la liste inchangée, si k vaut 1 (à 0,001
		 *         près). Les autres sommets sont simplement multipliés par k.
		 */
		inline nkentseu::uint32 NkEchelleAppliquerListe(nkgui::NkGuiDrawList &dl, nkentseu::float32 k, const NkTableEchelle *tables,
														nkentseu::uint32 nTables) noexcept {
			using namespace nkentseu;
			if (k > 0.999f && k < 1.001f) {
				return 0u;
			}
			NkVector<uint8> fait;
			fait.Resize(dl.vtx.Size());
			for (uint32 i = 0; i < fait.Size(); ++i) {
				fait[i] = 0u;
			}
			uint32 recales = 0u;
			for (uint32 ci = 0; ci < dl.cmds.Size(); ++ci) {
				nkgui::NkGuiDrawCmd &dc = dl.cmds[ci];
				const NkTableEchelle *te = dc.texId != 0u ? NkEchelleTable(tables, nTables, dc.texId) : nullptr;
				for (uint32 q = 0; te != nullptr && q + 5u < dc.idxCount; q += 6u) {
					const uint32 b = dc.idxOffset + q;
					const uint32 i0 = dl.idx[b], i1 = dl.idx[b + 1u], i2 = dl.idx[b + 2u], i3 = dl.idx[b + 5u];
					if (dl.idx[b + 3u] != i0 || dl.idx[b + 4u] != i2 || i0 >= dl.vtx.Size() || i1 >= dl.vtx.Size() ||
						i2 >= dl.vtx.Size() || i3 >= dl.vtx.Size() || fait[i0] != 0u) {
						continue;
					}
					nkgui::NkGuiVertex &a = dl.vtx[i0];
					nkgui::NkGuiVertex &c = dl.vtx[i2];
					if (dl.vtx[i1].pos.y != a.pos.y || dl.vtx[i3].pos.x != a.pos.x || dl.vtx[i1].pos.x != c.pos.x ||
						dl.vtx[i3].pos.y != c.pos.y) {
						continue;
					}
					const NkGlypheEchelle *g = te->Trouver(NkEchelleBits(a.uv.x), NkEchelleBits(a.uv.y));
					float32 X0 = 0.f, Y0 = 0.f, X1 = 0.f, Y1 = 0.f;
					if (g == nullptr || !NkEchelleCalerGlyphe(k, *g, a.pos.x, a.pos.y, c.pos.x, c.pos.y, X0, Y0, X1, Y1)) {
						continue;
					}
					dl.vtx[i0].pos = nkgui::NkVec2{X0, Y0};
					dl.vtx[i1].pos = nkgui::NkVec2{X1, Y0};
					dl.vtx[i2].pos = nkgui::NkVec2{X1, Y1};
					dl.vtx[i3].pos = nkgui::NkVec2{X0, Y1};
					fait[i0] = fait[i1] = fait[i2] = fait[i3] = 1u;
					++recales;
				}
				if (dc.clipRect.w < 1.0e8f && dc.clipRect.h < 1.0e8f) {
					const float32 x0 = NkEchelleArrondi(dc.clipRect.x * k), y0 = NkEchelleArrondi(dc.clipRect.y * k);
					const float32 x1 = NkEchelleArrondi((dc.clipRect.x + dc.clipRect.w) * k);
					const float32 y1 = NkEchelleArrondi((dc.clipRect.y + dc.clipRect.h) * k);
					dc.clipRect = nkgui::NkRect{x0, y0, x1 - x0, y1 - y0};
				}
			}
			for (uint32 i = 0; i < dl.vtx.Size(); ++i) {
				if (fait[i] == 0u) {
					dl.vtx[i].pos.x *= k;
					dl.vtx[i].pos.y *= k;
				}
			}
			return recales;
		}

		/**
		 * @brief Le pont entre NKGui et NKCanvas : il dessine une nkgui::NkGuiDrawList par un NkIRenderer2D (rognage,
		 *        mode de mélange, texture de chaque commande), et tient les textures que NKGui désigne par texId (atlas
		 *        de police en gris étendus en blanc et alpha, images RGBA). Il porte l'échelle de rendu (points vers
		 *        pixels) et sait refaire ses textures après la perte du périphérique graphique (OublierGPU,
		 *        RecreerGPU). En-tête seul : seuls les programmes qui dépendent de NKGui et de NKCanvas l'incluent.
		 * @ingroup CanvasModule
		 */
		class NkGuiCanvasBackend {
			public:
				// (28/11/2026, blueprint-refonte-3) L'ECHELLE DE RENDU (voir NkGlypheEchelle) : 1 = l'identite.
				/**
				 * @brief Pose l'échelle de rendu : chaque sommet et chaque rognage sont multipliés par k au dessin.
				 * @param k Pixels par point (1 = identité) ; une valeur nulle ou négative pose 1.
				 */
				void PoserEchelle(nkentseu::float32 k) noexcept {
					mEchelle = (k > 0.f) ? k : 1.f;
				}
				/**
				 * @brief Donne l'échelle de rendu.
				 * @return Pixels par point (1 par défaut).
				 */
				nkentseu::float32 Echelle() const noexcept {
					return mEchelle;
				}
				/**
				 * @brief Convertit la police (rasterisee a sa taille physique) et garde sa table de recalage sous son texId.
				 * @param f La police NKGui, rasterisée à sa taille physique (taille en points multipliée par
				 *          l'échelle).
				 * @return Vrai si la police a été convertie (voir NkEchelleConvertirPolice) ; faux à l'échelle 1, sans
				 *         face, ou si elle l'était déjà.
				 */
				bool ConvertirPolice(nkgui::NkGuiFont &f) noexcept {
					return NkEchelleConvertirPolice(f, mEchelle, mTables);
				}
				/**
				 * @brief Pour les bancs : la table d'un texId (nullptr si aucune).
				 * @param texId L'identifiant de texture de la police.
				 * @return La table de recalage de cette police, ou nullptr.
				 */
				const NkTableEchelle *TableEchelle(nkentseu::uint32 texId) const noexcept {
					for (nkentseu::uint32 i = 0; i < mTables.Size(); ++i) {
						if (mTables[i].texId == texId) {
							return &mTables[i];
						}
					}
					return nullptr;
				}

				~NkGuiCanvasBackend() {
					auto &alloc = nkentseu::memory::NkGetDefaultAllocator();
					for (nkentseu::uint32 i = 0; i < mFonts.Size(); ++i)
						if (mFonts[i].tex)
							alloc.Delete(mFonts[i].tex);
					for (nkentseu::uint32 i = 0; i < mImages.Size(); ++i)
						if (mImages[i].tex)
							alloc.Delete(mImages[i].tex);
				}

				/**
				 * @brief Retient le moteur de rendu 2D qui dessinera ; ne crée rien.
				 * @param renderer Le moteur de rendu (gardé par adresse).
				 * @return Vrai si renderer n'est pas nul.
				 */
				bool Init(nkentseu::renderer::NkIRenderer2D *renderer) {
					mRenderer = renderer;
					return renderer != nullptr;
				}

				// ═══════════════════════════════════════════════════════════════
				//  (28/11/2026, nkora-plantage-07) LA PERTE DU PERIPHERIQUE GRAPHIQUE
				// ═══════════════════════════════════════════════════════════════
				//  Chaque texture garde la copie CPU de ses pixels (NkTexture, pour le
				//  dorsal logiciel ; Update la tient a jour). Quand le peripherique
				//  est perdu, NkCanvasApp detruit puis recree la cible et son dorsal :
				//  1. OublierGPU AVANT la destruction : chaque texture lache son
				//     identifiant de dorsal SANS l'appeler (le registre du dorsal mort
				//     est vide par son Shutdown ; les identifiants du nouveau dorsal
				//     repartent de 1 : un Destroy ulterieur detruirait une texture
				//     NEUVE d'un autre proprietaire) ;
				//  2. RecreerGPU APRES : chaque texture est refaite UNE fois sur le
				//     nouveau dorsal depuis sa copie CPU, sous le MEME texId. Les
				//     applications n'ont rien a retéléverser.
				//  Rend le nombre de textures refaites ; `echecs` : celles qui n'ont
				//  pas pu l'etre (pas de copie CPU, ou le dorsal refuse).
				/**
				 * @brief À appeler AVANT la destruction du dorsal perdu : chaque texture tenue oublie son identifiant
				 *        de dorsal sans le rendre (le dorsal mort a déjà vidé son registre, et ses identifiants seront
				 *        réemployés par le nouveau), et le moteur de rendu est oublié. Les copies en mémoire centrale
				 *        restent.
				 */
				void OublierGPU() noexcept {
					for (nkentseu::uint32 i = 0; i < mFonts.Size(); ++i)
						if (mFonts[i].tex) {
							mFonts[i].tex->SetGPUId(0u);
							mFonts[i].tex->SetHandle(nullptr);
						}
					for (nkentseu::uint32 i = 0; i < mImages.Size(); ++i)
						if (mImages[i].tex) {
							mImages[i].tex->SetGPUId(0u);
							mImages[i].tex->SetHandle(nullptr);
						}
					mRenderer = nullptr;
				}

				/**
				 * @brief À appeler APRÈS la création du nouveau dorsal : chaque texture tenue est refaite depuis sa
				 *        copie en mémoire centrale, avec son filtrage et sa répétition, sous le même texId ; les
				 *        applications n'ont rien à renvoyer.
				 * @param renderer Le nouveau moteur de rendu (retenu comme par Init).
				 * @param echecs En sortie si non nul : le nombre de textures qui n'ont pas pu être refaites (pas de
				 *               copie en mémoire centrale, ou le dorsal refuse).
				 * @return Le nombre de textures refaites.
				 */
				nkentseu::int32 RecreerGPU(nkentseu::renderer::NkIRenderer2D *renderer, nkentseu::int32 *echecs) noexcept {
					mRenderer = renderer;
					nkentseu::int32 refaites = 0, rates = 0;
					for (nkentseu::uint32 i = 0; i < mFonts.Size(); ++i) {
						if (RecreerUne(mFonts[i].tex)) {
							++refaites;
						} else if (mFonts[i].tex != nullptr) {
							++rates;
						}
					}
					for (nkentseu::uint32 i = 0; i < mImages.Size(); ++i) {
						if (RecreerUne(mImages[i].tex)) {
							++refaites;
						} else if (mImages[i].tex != nullptr) {
							++rates;
						}
					}
					if (echecs != nullptr) {
						*echecs = rates;
					}
					return refaites;
				}

				/**
				 * @brief Les textures que ce dorsal d'interface tient (polices + images) : un nombre STABLE quand une
				 * application retéléverse sous les memes identifiants (les bancs de NKORA le mesurent).
				 * @return Le nombre de textures tenues, polices et images ; il reste stable quand une application
				 *         renvoie ses images sous les mêmes texId.
				 */
				nkentseu::uint32 TexturesTenues() const noexcept {
					return mFonts.Size() + mImages.Size();
				}

				/**
				 * @brief (03/12/2026, antialiasing-2) LE TEXTE COUPE (NkCanvasApp::TexteCoupe, le pixel art « texte
				 * compris ») : les atlas televerses APRES cet appel sont seuilles a 50 % (alpha 0 ou 255, rien entre)
				 * et lus au plus proche. Faux (defaut) : la couverture de l'atlas telle quelle, lue en lineaire.
				 * @param coupe Vrai pour seuiller les atlas à 50 % (alpha 0 ou 255) et les lire au plus proche ; faux
				 *              pour la couverture telle quelle, lue en linéaire.
				 */
				void PoserTexteCoupe(bool coupe) noexcept {
					mTexteCoupe = coupe;
				}
				/**
				 * @brief Dit si le texte coupé est en vigueur.
				 * @return Le dernier réglage passé à PoserTexteCoupe (faux par défaut).
				 */
				bool TexteCoupe() const noexcept {
					return mTexteCoupe;
				}

				// Upload (ou ré-upload) d'un atlas alpha8 sous l'id `texId` : étend gray ->
				// RGBA (blanc + alpha = couverture du glyphe).
				/**
				 * @brief Envoie (ou renvoie) un atlas de police en gris sous texId : chaque pixel devient blanc,
				 *        d'alpha égal à sa couverture (0 ou 255 en texte coupé). La texture est créée, ou refaite si la
				 *        taille change ; sinon elle est mise à jour, et son filtrage suit le texte coupé.
				 * @param texId L'identifiant que NKGui donne à cet atlas (0 refusé).
				 * @param gray Les w * h octets de couverture, ligne par ligne.
				 * @param w Largeur de l'atlas, en pixels.
				 * @param h Hauteur de l'atlas, en pixels.
				 * @return Vrai si l'atlas est envoyé ; faux sans moteur de rendu, pour gray nul, une taille nulle ou
				 *         négative, texId 0, ou si la texture n'a pas pu être créée.
				 */
				bool UploadFontGray8(nkentseu::uint32 texId, const nkentseu::uint8 *gray, nkentseu::int32 w,
									 nkentseu::int32 h) {
					using namespace nkentseu;
					if (!mRenderer || !gray || w <= 0 || h <= 0 || texId == 0u)
						return false;

					const usize n = static_cast<usize>(w) * static_cast<usize>(h);
					mExpand.Resize(n * 4u);
					// (gels-11) UN mot de 32 bits par pixel (blanc + alpha) au lieu de quatre octets : l'extension d'un atlas
					// de 2048 x 2048 coutait 28 ms au fil de l'interface. Meme octets : R, G, B a 255, A en dernier
					// (l'ordre d'octets est celui du processeur : petit-boutiste sur toutes nos cibles).
					uint8 *d = mExpand.Data();
					uint32 *d32 = reinterpret_cast<uint32 *>(d);
					if (mTexteCoupe) { // (antialiasing-2) le texte coupe : encre ou fond, au seuil de 50 %
						for (usize i = 0; i < n; ++i)
							d32[i] = gray[i] >= 128u ? 0xFFFFFFFFu : 0x00FFFFFFu;
					} else {
						for (usize i = 0; i < n; ++i)
							d32[i] = 0x00FFFFFFu | (static_cast<uint32>(gray[i]) << 24);
					}

					// Cherche l'atlas de police existant pour ce texId (UI, code, ...).
					FontTex *ft = nullptr;
					for (uint32 i = 0; i < mFonts.Size(); ++i)
						if (mFonts[i].id == texId) {
							ft = &mFonts[i];
							break;
						}

					// (Re)créer la texture si elle n'existe pas OU si la taille change (rechargement
					// de police à une autre taille = zoom / DPI). Sinon Update() déborderait l'ancienne taille.
					auto &alloc = memory::NkGetDefaultAllocator();
					const renderer::NkTextureFilter filtre =
						mTexteCoupe ? renderer::NkTextureFilter::NK_NEAREST : renderer::NkTextureFilter::NK_LINEAR;
					if (!ft) {
						mFonts.PushBack(FontTex{texId, nullptr, 0, 0});
						ft = &mFonts[mFonts.Size() - 1u];
					}
					if (!ft->tex || ft->w != w || ft->h != h) {
						if (ft->tex) {
							alloc.Delete(ft->tex);
							ft->tex = nullptr;
						}
						ft->tex = alloc.New<renderer::NkTexture>();
						if (!ft->tex)
							return false;
						// (gels-11) la texture naît AVEC ses pixels, un seul envoi : avant, Create la faisait vide
						// (remplissage + envoi) puis Update la recopiait et l'envoyait une seconde fois.
						if (!ft->tex->LoadFromRGBA(*mRenderer, mExpand.Data(), static_cast<uint32>(w),
												   static_cast<uint32>(h))) {
							alloc.Delete(ft->tex);
							ft->tex = nullptr;
							return false;
						}
						// (antialiasing-2) le filtre suit le texte coupe (avant : NK_LINEAR, toujours)
						ft->tex->SetFilter(filtre);
						ft->w = w;
						ft->h = h;
						return true;
					} else if (ft->tex->GetFilter() != filtre) {
						// un changement en cours de route garde la meme taille, donc la meme texture : seul le filtre change
						// (DX11 refait son echantillonneur a chaque SetFilter : seulement quand il change)
						ft->tex->SetFilter(filtre);
					}
					return ft->tex->Update(mExpand.Data(), static_cast<uint32>(w), static_cast<uint32>(h), 0, 0);
				}

				// (gels-12) UN ATLAS DE POLICE EN DEUX TEMPS, pour qu'un atlas de 2048 x 2048 ne fige plus l'interface :
				//   1. PreparerAtlas : l'extension gris -> RGBA (11 ms), STATIQUE, des pixels en memoire seulement (ni GPU, ni dorsal) :
				//      appelable depuis un fil de fond ;
				//   2. PoserAtlas : sur le fil de l'interface, UNE bande de lignes par appel (creation vide, puis envoi des bandes).
				/**
				 * @brief Un atlas de police déjà étendu en RGBA par PreparerAtlas, en attente d'envoi par bandes
				 *        (PoserAtlas) : ses pixels, sa taille, les lignes déjà envoyées et le réglage de texte coupé du
				 *        moment.
				 */
				struct AtlasPrepare {
						nkentseu::NkVector<nkentseu::uint8> rgba;
						nkentseu::int32 w = 0, h = 0;
						nkentseu::int32 ligne = 0; ///< les lignes deja envoyees
						bool coupe = false;
				};

				// (gels-13) STATIQUE : ne lit AUCUN membre du dorsal ; `coupe` (TexteCoupe) est lu par l'appelant sur le fil principal.
				/**
				 * @brief Première moitié d'un envoi d'atlas en deux temps : étend le gris en RGBA en mémoire seulement,
				 *        sans toucher au dorsal ; peut tourner sur un fil de fond.
				 * @param gray Les w * h octets de couverture, ligne par ligne.
				 * @param w Largeur de l'atlas, en pixels.
				 * @param h Hauteur de l'atlas, en pixels.
				 * @param coupe Le réglage de texte coupé, lu par l'appelant sur le fil de l'interface (TexteCoupe).
				 * @return L'atlas préparé, à passer à PoserAtlas ou à libérer par LibererAtlas ; nullptr si gray est
				 *         nul, pour une taille nulle ou si l'allocation échoue.
				 */
				static AtlasPrepare *PreparerAtlas(const nkentseu::uint8 *gray, nkentseu::int32 w, nkentseu::int32 h, bool coupe) {
					using namespace nkentseu;
					if (!gray || w <= 0 || h <= 0)
						return nullptr;
					AtlasPrepare *p = memory::NkGetDefaultAllocator().New<AtlasPrepare>();
					if (!p)
						return nullptr;
					const usize n = static_cast<usize>(w) * static_cast<usize>(h);
					p->rgba.Resize(n * 4u);
					p->w = w;
					p->h = h;
					p->coupe = coupe;
					uint32 *d32 = reinterpret_cast<uint32 *>(p->rgba.Data());
					if (p->coupe) {
						for (usize i = 0; i < n; ++i)
							d32[i] = gray[i] >= 128u ? 0xFFFFFFFFu : 0x00FFFFFFu;
					} else {
						for (usize i = 0; i < n; ++i)
							d32[i] = 0x00FFFFFFu | (static_cast<uint32>(gray[i]) << 24);
					}
					return p;
				}

				/**
				 * @brief Libère un atlas préparé (rien s'il est nul).
				 * @param p L'atlas préparé par PreparerAtlas.
				 */
				void LibererAtlas(AtlasPrepare *p) {
					if (p)
						nkentseu::memory::NkGetDefaultAllocator().Delete(p);
				}

				/**
				 * @brief 1 = l'atlas est pose (p libere), 0 = encore des bandes (rappeler a l'image suivante), -1 = echec ou texte
				 * coupe change entre-temps (p libere : l'appelant retombe sur UploadFontGray8).
				 * @param texId L'identifiant que NKGui donne à cet atlas (0 fait échouer).
				 * @param p L'atlas préparé ; remis à nullptr (et libéré) quand l'envoi est fini ou échoue.
				 * @param bande Le nombre de lignes envoyées par appel (128 par défaut).
				 * @return 1 si l'atlas est posé ; 0 s'il reste des bandes (rappeler à l'image suivante ; le premier
				 *         appel ne fait que créer la texture vide quand elle manque ou change de taille) ; -1 en cas
				 *         d'échec, sans moteur de rendu, pour texId 0, ou si le texte coupé a changé depuis la
				 *         préparation (l'appelant retombe alors sur UploadFontGray8).
				 */
				nkentseu::int32 PoserAtlas(nkentseu::uint32 texId, AtlasPrepare *&p, nkentseu::int32 bande = 128) {
					using namespace nkentseu;
					if (!p)
						return -1;
					if (!mRenderer || texId == 0u || p->coupe != mTexteCoupe) {
						LibererAtlas(p);
						p = nullptr;
						return -1;
					}
					FontTex *ft = nullptr;
					for (uint32 i = 0; i < mFonts.Size(); ++i)
						if (mFonts[i].id == texId) {
							ft = &mFonts[i];
							break;
						}
					if (!ft) {
						mFonts.PushBack(FontTex{texId, nullptr, 0, 0});
						ft = &mFonts[mFonts.Size() - 1u];
					}
					auto &alloc = memory::NkGetDefaultAllocator();
					if (p->ligne == 0 && (!ft->tex || ft->w != p->w || ft->h != p->h)) {
						if (ft->tex) {
							alloc.Delete(ft->tex);
							ft->tex = nullptr;
						}
						ft->tex = alloc.New<renderer::NkTexture>();
						if (!ft->tex || !ft->tex->Reserver(*mRenderer, static_cast<uint32>(p->w), static_cast<uint32>(p->h))) {
							if (ft->tex) {
								alloc.Delete(ft->tex);
								ft->tex = nullptr;
							}
							LibererAtlas(p);
							p = nullptr;
							return -1;
						}
						ft->w = p->w;
						ft->h = p->h;
						return 0; // la creation a son image a elle ; les bandes suivent
					}
					if (!ft->tex || ft->w != p->w || ft->h != p->h) {
						LibererAtlas(p);
						p = nullptr;
						return -1;
					}
					int32 lignes = p->h - p->ligne;
					if (lignes > bande)
						lignes = bande;
					if (!ft->tex->Update(p->rgba.Data() + static_cast<usize>(p->ligne) * static_cast<usize>(p->w) * 4u,
										 static_cast<uint32>(p->w), static_cast<uint32>(lignes), 0u, static_cast<uint32>(p->ligne))) {
						LibererAtlas(p);
						p = nullptr;
						return -1;
					}
					p->ligne += lignes;
					if (p->ligne < p->h)
						return 0;
					ft->tex->SetFilter(p->coupe ? renderer::NkTextureFilter::NK_NEAREST : renderer::NkTextureFilter::NK_LINEAR);
					LibererAtlas(p);
					p = nullptr;
					return 1;
				}

				// Upload (ou ré-upload) d'une VRAIE image RGBA (4 octets/pixel, tight) sous
				// `texId` → texture résolue par Submit pour les commandes Image().
				/**
				 * @brief Envoie (ou renvoie) une image RGBA sous texId, pour les commandes Image de NKGui. La texture
				 *        est refaite si la taille change ou si la demande de niveaux de détail de ce texId
				 *        (NkMipmapsImageDemandee) a changé ; sinon elle est mise à jour. Filtrage linéaire.
				 * @param texId L'identifiant que NKGui donne à cette image (0 refusé).
				 * @param rgba Les pixels RGBA8 compacts (w * h * 4 octets).
				 * @param w Largeur en pixels.
				 * @param h Hauteur en pixels.
				 * @return Vrai si l'image est envoyée ; faux sans moteur de rendu, pour rgba nul, une taille nulle ou
				 *         négative, texId 0, ou si la texture n'a pas pu être créée.
				 */
				bool UploadImageRGBA(nkentseu::uint32 texId, const nkentseu::uint8 *rgba, nkentseu::int32 w,
									 nkentseu::int32 h) {
					using namespace nkentseu;
					if (!mRenderer || !rgba || w <= 0 || h <= 0 || texId == 0u)
						return false;
					renderer::NkTexture *tex = nullptr;
					uint32 rang = 0u;
					for (uint32 i = 0; i < mImages.Size(); ++i)
						if (mImages[i].id == texId) {
							tex = mImages[i].tex;
							rang = i;
							break;
						}
					// (28/11/2026, nkora-plantage-07) UNE AUTRE TAILLE : la texture est REFAITE, l'ancienne liberee.
					// Avant, la texture de l'id etait reutilisee telle quelle et Update ecrivait la nouvelle image
					// dans l'ancienne taille : plus grande, la boite d'UpdateSubresource sortait de la texture
					// (DirectX 11 : comportement indefini). Chez Rodolf (NKORA 0.7, 28/11, 17 h 30) un pion rendu
					// en 23x32 dans une texture 20x27 : « Device lost » deux images plus tard. Plus petite, la
					// texture gardait un reste de l'image d'avant autour. Meme regle qu'UploadFontGray8 ci-dessus.
					if (tex && (tex->GetWidth() != static_cast<uint32>(w) || tex->GetHeight() != static_cast<uint32>(h))) {
						memory::NkGetDefaultAllocator().Delete(tex); // ~NkTexture -> Destroy : la texture du dorsal
						tex = nullptr;
						(void)mImages.Erase(mImages.Begin() + rang);
					}
					// (mips-1) Le reglage « niveaux reduits » de cet identifiant a change depuis la creation : la texture est
					// refaite (le moteur de jeu pose le reglage par NkMipmapsPoserImage AVANT de televerser).
					const bool veutNiveaux = renderer::NkMipmapsImageDemandee(texId);
					if (tex && tex->GetMipmaps() != veutNiveaux) {
						memory::NkGetDefaultAllocator().Delete(tex);
						tex = nullptr;
						(void)mImages.Erase(mImages.Begin() + rang);
					}
					if (!tex && veutNiveaux) {
						auto &alloc = memory::NkGetDefaultAllocator();
						tex = alloc.New<renderer::NkTexture>();
						if (!tex)
							return false;
						tex->SetMipmaps(true);
						if (!tex->LoadFromRGBA(*mRenderer, rgba, static_cast<uint32>(w), static_cast<uint32>(h))) {
							alloc.Delete(tex);
							return false;
						}
						tex->SetFilter(renderer::NkTextureFilter::NK_LINEAR);
						mImages.PushBack(ImgTex{texId, tex});
						return true;
					}
					if (!tex) {
						auto &alloc = memory::NkGetDefaultAllocator();
						tex = alloc.New<renderer::NkTexture>();
						if (!tex)
							return false;
						// (21/12/2026) nee AVEC ses pixels, un seul envoi (meme regle que la police, gels-11) : avant, Create
						// la remplissait de vide et l'envoyait, puis Update l'envoyait une seconde fois (NK_ENVOI_AVANT & 4).
						const bool enDeuxFois = (EnvoiAvant() & 4) != 0;
						if (!(enDeuxFois ? tex->Create(*mRenderer, static_cast<uint32>(w), static_cast<uint32>(h))
										 : tex->LoadFromRGBA(*mRenderer, rgba, static_cast<uint32>(w), static_cast<uint32>(h)))) {
							alloc.Delete(tex);
							return false;
						}
						tex->SetFilter(renderer::NkTextureFilter::NK_LINEAR);
						mImages.PushBack(ImgTex{texId, tex});
						if (!enDeuxFois)
							return true;
					}
					return tex->Update(rgba, static_cast<uint32>(w), static_cast<uint32>(h), 0, 0);
				}

				// ═══════════════════════════════════════════════════════════════
				//  LE RELEVE DE `Submit` (NK_PHASES=2) — les 92 % vus de l'interieur
				// ═══════════════════════════════════════════════════════════════
				//  La coquille a montre que **92 % de l'image** part dans les deux
				//  appels a `SubmitDrawList`, et que la presentation ne pese que
				//  0,84 % -- donc ni attente d'ecran, ni synchronisation : du TRAVAIL.
				//  Mais « SubmitDrawList » nomme l'appel, pas son contenu. Voici la
				//  borne d'un cran plus bas, en TROIS postes, et la decoupe suit la
				//  structure reelle de la fonction -- elle n'est pas plaquee :
				//
				//    1. CONVERSION   les sommets NKGui -> sommets du dorsal (une
				//                    boucle sur tout le tampon, pur calcul)
				//    2. RESSOURCES   la recherche de texture : deux balayages
				//                    LINEAIRES (polices puis images) par commande
				//                    texturee. C'est le poste « creation ou recherche
				//                    de ressources ».
				//    3. PILOTE       `SetClip`, `SetBlendMode` et `DrawVertices` --
				//                    les appels qui traversent vers le dorsal
				//                    graphique. **C'est le seul des trois qui puisse
				//                    porter une attente implicite**, et donc le seul
				//                    qui expliquerait une image geante isolee.
				//    (le rebasage des indices est compte avec 1 : c'est du calcul sur
				//     le tampon, meme nature, meme absence de traversee)
				//
				//  ⚠️ LES TROIS REGLES, appliquees ici comme au-dessus :
				//     le TOTAL est la SOMME des trois (il ne peut pas en diverger) ;
				//     le DENOMINATEUR est imprime ; l'ECART DE FERMETURE est dit.
				//
				//  ⚠️ ET CE QUE CETTE DECOUPE NE PEUT PAS FAIRE, dit avec elle : elle
				//     ne distingue pas, DANS le poste 3, l'enregistrement d'une
				//     commande d'une attente du pilote. Les deux se produisent
				//     derriere le meme appel. Ce qu'elle permet, c'est de savoir s'il
				//     faut descendre la -- ou ailleurs.
				/**
				 * @brief Le relevé des temps et des comptes de Submit, allumé par la variable d'environnement NK_PHASES
				 *        (2 : un chronomètre par commande, 3 : un seul autour de la boucle) : conversion, rebasage,
				 *        ressources, appels au dorsal, réallocations, transitions de texture, de mélange et de rognage.
				 */
				struct NkReleveSubmit {
						bool actif = false;
						bool fin = false; ///< les chronos PAR COMMANDE (NK_PHASES=2)
						bool decide = false;
						nkentseu::float64 boucle = 0.0; ///< UN seul chrono autour de toute la boucle
						nkentseu::float64 conversion = 0.0, rebasage = 0.0, ressources = 0.0, pilote = 0.0;
						nkentseu::float64 total = 0.0;
						nkentseu::int32 appels = 0;
						// ⚠️ DES COMPTES, PAS DES DUREES. Deduire une allocation d'un
						//    temps long, c'est confirmer ce qu'on croyait deja. On
						//    compte donc un CHANGEMENT DE CAPACITE -- le seul fait qui
						//    dise qu'une reallocation a eu lieu.
						nkentseu::int64 reallocIdx = 0, reallocVtx = 0;
						nkentseu::int64 derniereRealloc = -1; ///< a quel appel, la derniere
						nkentseu::int64 zerosPerdus = 0;	  ///< elements remplis a zero par Resize
						nkentseu::int64 indicesTraites = 0;	  ///< les deux passes utiles
						nkentseu::int64 commandes = 0;		  ///< combien de commandes de dessin
						nkentseu::float64 balayage = 0.0;	  ///< la passe lo/hi
						nkentseu::float64 recopie = 0.0;	  ///< la passe de soustraction
						nkentseu::float64 popclip = 0.0;	  ///< PopClip, un appel au dorsal
						// ⚠️ DEUX COMPTEURS SANS CODE COMMUN, et c'est voulu.
						//    `setclips`/`popclips` comptent ce que CE fichier DEMANDE au
						//    dorsal ; `drawCalls` (NkRenderStats2D) compte ce que le
						//    DORSAL a reellement soumis au GPU. Si le correctif divise le
						//    premier sans toucher au second, il n'a rien change la ou ca
						//    coute -- un compteur seul l'aurait dit vert.
						//    ⚠️ Et `drawCalls` compte des GROUPES, pas des vidages : un
						//       vidage porte un groupe par changement de texture. Il ne
						//       tombera donc pas forcement autant que les rognages -- on
						//       le lit pour ce qu'il est.
						nkentseu::int64 setclips = 0, popclips = 0;
						nkentseu::uint32 drawCallsDepart = 0, vidagesDepart = 0, neufsDepart = 0;
						// ── LES TRANSITIONS ENTRE COMMANDES CONSECUTIVES ──────────────
						// Le lot de dessin compte les GROUPES qu'il ouvre ; ici on compte
						// ce que ce fichier DEMANDE, sans une ligne de code commune. Les
						// transitions de texture et de rognage doivent EGALER, a l'unite,
						// les groupes etiquetes T et C par le lot. Le melange peut
						// differer vers le HAUT : plusieurs modes NKGui retombent sur le
						// meme mode alpha du dorsal.
						bool prevValide = false;
						const nkentseu::renderer::NkTexture *prevTex = nullptr;
						nkentseu::nkgui::NkGuiBlend prevBlend = nkentseu::nkgui::NkGuiBlend::Alpha;
						bool prevClip = false;
						nkentseu::int32 prevX = 0, prevY = 0, prevW = 0, prevH = 0;
						nkentseu::int64 transT = 0, transB = 0, transC = 0, cmdsExec = 0;
						// ⚠️ LE PIXEL BLANC ne supprime QUE les transitions ou un cote
						//    n'a AUCUNE texture (aplat). Une transition entre deux vraies
						//    textures (atlas <-> image, atlas A <-> atlas B) reste.
						nkentseu::int64 transTNul = 0, cmdsSansTexture = 0;
						nkentseu::int64 transTNulRognageIdentique = 0;
				};
				/**
				 * @brief Donne le relevé partagé par tous les ponts du processus.
				 * @return Le relevé unique (variable statique).
				 */
				static NkReleveSubmit &Releve() {
					static NkReleveSubmit r;
					return r;
				}

				/**
				 * @brief NK_ENVOI_AVANT : le chemin d'avant, garde pour COMPARER dans le meme binaire (1 : une decoupe par
				 * commande ; 2 : un tampon neuf par envoi, dans le dorsal DirectX 11 ; 4 : une image neuve envoyee deux fois ;
				 * 7 : tout). 8, la CONTRE-EPREUVE des bancs : la premiere decoupe posee n'est plus changee, l'image est
				 * donc fausse, et une comparaison d'images doit le voir. Rien d'autre ne le lit.
				 * @return La valeur de NK_ENVOI_AVANT, lue une fois (premier chiffre ; 0 si absente) : les anciens
				 *         chemins gardés pour comparer dans le même binaire (1 : un rognage par commande ; 2 : un
				 *         tampon neuf par envoi en DirectX 11 ; 4 : une image neuve envoyée deux fois ; 8 :
				 *         contre-épreuve, le premier rognage n'est plus changé).
				 */
				static nkentseu::int32 EnvoiAvant() {
					static const nkentseu::int32 v = [] {
						const char *e = getenv("NK_ENVOI_AVANT");
						return e ? static_cast<nkentseu::int32>(e[0] - '0') : 0;
					}();
					return v;
				}

				/**
				 * @brief Dessine une liste d'affichage NKGui : les sommets passent à l'échelle de rendu, chaque
				 *        commande pose son rognage (gardé tant que la suivante garde le même), son mode de mélange et
				 *        sa texture (cherchée par texId parmi les polices puis les images), puis ses triangles par
				 *        NkIRenderer2D::DrawVertices. Le mélange repart en alpha à la fin. Rien sans moteur de rendu ou
				 *        pour une liste vide.
				 * @param dl La liste d'affichage, en points.
				 * @param fbW Largeur de l'image en pixels : les rognages y sont bornés.
				 * @param fbH Hauteur de l'image en pixels : les rognages y sont bornés.
				 */
				void Submit(const nkentseu::nkgui::NkGuiDrawList &dl, nkentseu::uint32 fbW, nkentseu::uint32 fbH) {
					using namespace nkentseu;
					if (!mRenderer || dl.vtx.Size() == 0 || dl.idx.Size() == 0)
						return;

					NkReleveSubmit &rel = Releve();
					if (!rel.decide) {
						rel.decide = true;
						const char *v = getenv("NK_PHASES");
						// ⚠️ DEUX MODES, ET C'EST LE BANC DE L'INSTRUMENT LUI-MEME.
						//    `=2` pose un chronometre PAR COMMANDE ; `=3` n'en pose
						//    qu'UN, autour de toute la boucle. Si le total de `=2` est
						//    tres superieur a celui de `=3`, **c'est l'instrument qui
						//    coute**, et aucun de ses pourcentages ne vaut.
						rel.actif = v && (v[0] == '2' || v[0] == '3');
						rel.fin = v && v[0] == '2';
					}
					NkChrono hTotal, hPoste;
					if (rel.actif) {
						++rel.appels;
						// L'amorce AVANT les vidages de ce premier appel : le delta
						// couvre alors exactement les appels comptes.
						if (rel.appels == 1) {
							const renderer::NkRenderStats2D depart = mRenderer->GetStats();
							rel.drawCallsDepart = depart.drawCalls;
							rel.vidagesDepart = depart.vidages;
							rel.neufsDepart = depart.tamponsNeufs;
						}
					}

					// (21/12/2026) Les deux sommets ont la MEME forme (x, y, u, v, puis rouge, vert, bleu, alpha octet par
					// octet : le petit bout d'abord, comme sur toutes nos machines). Sans echelle, ceux de la liste partent
					// donc TELS QUELS ; mScratch ne sert qu'a l'echelle, et il ne retrecit plus (le regrossir ecrit des zeros).
					static_assert(sizeof(nkgui::NkGuiVertex) == 20u && sizeof(renderer::NkVertex2D) == 20u,
								  "les deux sommets n'ont plus la meme forme : refaire la copie champ par champ");
					const renderer::NkVertex2D *sommets = reinterpret_cast<const renderer::NkVertex2D *>(dl.vtx.Data());
					// (28/11/2026, blueprint-refonte-3) l'echelle de rendu : les points deviennent des pixels.
					const bool echelle = !(mEchelle > 0.999f && mEchelle < 1.001f);
					if (echelle) {
						if (mScratch.Size() < dl.vtx.Size()) {
							const uint32 capAvant = mScratch.Capacity();
							mScratch.Resize(dl.vtx.Size());
							if (rel.actif && mScratch.Capacity() != capAvant) {
								++rel.reallocVtx;
								rel.derniereRealloc = rel.appels;
							}
						}
						memory::NkMemCopy(mScratch.Data(), sommets, static_cast<usize>(dl.vtx.Size()) * sizeof(renderer::NkVertex2D));
						sommets = mScratch.Data();
						for (uint32 i = 0; i < dl.vtx.Size(); ++i) {
							mScratch[i].x *= mEchelle;
							mScratch[i].y *= mEchelle;
						}
					}

					if (rel.actif) {
						rel.conversion += hPoste.Elapsed().ToSeconds() * 1000.0;
						hPoste = NkChrono();
					}
					NkChrono hBoucle;

					// (21/12/2026) LA DECOUPE RESTE POSEE tant que la commande suivante garde la meme. Avant, chaque commande
					// posait puis retirait la sienne, et chaque retrait VIDE le lot : la salle de NKAgency a 40 postes faisait
					// 519 envois par image pour 33 vrais changements. L'ordre des triangles, leur texture et leur decoupe
					// sont les memes (tests/test_envoi_gui.cpp les compare un par un).
					bool poseClip = false;
					int32 poseX = 0, poseY = 0, poseW = 0, poseH = 0;
					const bool uneParCommande = (EnvoiAvant() & 1) != 0, decoupeFigee = (EnvoiAvant() & 8) != 0;

					for (uint32 ci = 0; ci < dl.cmds.Size(); ++ci) {
						const nkgui::NkGuiDrawCmd &dc = dl.cmds[ci];
						if (dc.idxCount == 0u)
							continue;

						const bool hasClip = (dc.clipRect.w < 1.0e8f && dc.clipRect.h < 1.0e8f);
						int32 rcX = 0, rcY = 0, rcW = 0, rcH = 0; // le rognage de CETTE commande
						if (hasClip) {
							float32 x0 = dc.clipRect.x < 0.f ? 0.f : dc.clipRect.x;
							float32 y0 = dc.clipRect.y < 0.f ? 0.f : dc.clipRect.y;
							float32 x1 = dc.clipRect.x + dc.clipRect.w;
							float32 y1 = dc.clipRect.y + dc.clipRect.h;
							if (echelle) {
								// le rognage aussi passe en pixels (bords arrondis : un pixel entier de plus ou de moins)
								x0 = NkEchelleArrondi(x0 * mEchelle);
								y0 = NkEchelleArrondi(y0 * mEchelle);
								x1 = NkEchelleArrondi(x1 * mEchelle);
								y1 = NkEchelleArrondi(y1 * mEchelle);
							}
							if (x1 > static_cast<float32>(fbW))
								x1 = static_cast<float32>(fbW);
							if (y1 > static_cast<float32>(fbH))
								y1 = static_cast<float32>(fbH);
							if (x1 <= x0 || y1 <= y0)
								continue;
							if (rel.fin) {
								rel.rebasage += hPoste.Elapsed().ToSeconds() * 1000.0;
								hPoste = NkChrono();
							}
							rcX = static_cast<int32>(x0);
							rcY = static_cast<int32>(y0);
							rcW = static_cast<int32>(x1 - x0);
							rcH = static_cast<int32>(y1 - y0);
						}
						if (poseClip && !decoupeFigee && (!hasClip || rcX != poseX || rcY != poseY || rcW != poseW || rcH != poseH)) {
							if (rel.actif)
								++rel.popclips;
							mRenderer->PopClip();
							poseClip = false;
							if (rel.fin) {
								rel.popclip += hPoste.Elapsed().ToSeconds() * 1000.0;
								hPoste = NkChrono();
							}
						}
						if (hasClip && !poseClip) {
							if (rel.actif)
								++rel.setclips;
							mRenderer->SetClip(math::NkRect2i{rcX, rcY, rcW, rcH});
							poseClip = true;
							poseX = rcX;
							poseY = rcY;
							poseW = rcW;
							poseH = rcH;
							if (rel.fin) {
								rel.pilote += hPoste.Elapsed().ToSeconds() * 1000.0;
								hPoste = NkChrono();
							}
						}

						// 2026-09-04 : le mode de melange de la commande -> l'etat du dorsal
						switch (dc.blend) {
							case nkgui::NkGuiBlend::Multiply:
								mRenderer->SetBlendMode(renderer::NkBlendMode::NK_MULTIPLY);
								break;
							case nkgui::NkGuiBlend::Screen:
								mRenderer->SetBlendMode(renderer::NkBlendMode::NK_SCREEN);
								break;
							case nkgui::NkGuiBlend::Darken:
								mRenderer->SetBlendMode(renderer::NkBlendMode::NK_DARKEN);
								break;
							case nkgui::NkGuiBlend::Lighten:
								mRenderer->SetBlendMode(renderer::NkBlendMode::NK_LIGHTEN);
								break;
							case nkgui::NkGuiBlend::PlusLighter:
								mRenderer->SetBlendMode(renderer::NkBlendMode::NK_PLUS_LIGHTER);
								break;
							default:
								mRenderer->SetBlendMode(renderer::NkBlendMode::NK_ALPHA);
								break;
						}

						if (rel.fin) {
							rel.pilote += hPoste.Elapsed().ToSeconds() * 1000.0; // SetBlendMode
							hPoste = NkChrono();
						}
						renderer::NkTexture *tex = nullptr;
						if (dc.type == nkgui::NkGuiDrawCmdType::TexturedTriangles) {
							for (uint32 fi = 0; fi < mFonts.Size(); ++fi)
								if (mFonts[fi].id == dc.texId) {
									tex = mFonts[fi].tex;
									break;
								}
							// (28/11/2026, blueprint-refonte-3) les glyphes d'une police convertie : recales au pixel.
							if (echelle && tex != nullptr) {
								const NkTableEchelle *te = TableEchelle(dc.texId);
								if (te != nullptr) {
									RecalerGlyphes(dl, dc, *te);
								}
							}
							if (!tex)
								for (uint32 ti = 0; ti < mImages.Size(); ++ti)
									if (mImages[ti].id == dc.texId) {
										tex = mImages[ti].tex;
										break;
									}
						}

						// Ne soumet que le SOUS-ENSEMBLE de vertices reference par cette
						// commande (indices rebases). Indispensable : passer tout le buffer
						// depasse kMaxVertices (65536) des qu'un draw list est gros -> crash.
						if (rel.fin) {
							rel.ressources += hPoste.Elapsed().ToSeconds() * 1000.0;
							hPoste = NkChrono();
						}
						uint32 lo = 0xFFFFFFFFu, hi = 0u;
						{
							const uint32 *src = dl.idx.Data() + dc.idxOffset;
							for (uint32 k = 0; k < dc.idxCount; ++k) {
								const uint32 v = src[k];
								lo = v < lo ? v : lo;
								hi = v > hi ? v : hi;
							}
						}
						if (rel.fin) {
							rel.balayage += hPoste.Elapsed().ToSeconds() * 1000.0;
							++rel.commandes;
							hPoste = NkChrono();
						}
						if (rel.actif) {
							const uint32 capAvant = mIdxTmp.Capacity();
							const uint32 tailleAvant = mIdxTmp.Size();
							// la PASSE PERDUE : `Resize` initialise a zero tout ce qu'il
							// ajoute, et on recrase ces zeros trois lignes plus bas.
							if (dc.idxCount > tailleAvant)
								rel.zerosPerdus += (int64)(dc.idxCount - tailleAvant);
							if (tailleAvant < dc.idxCount)
								mIdxTmp.Resize(dc.idxCount);
							if (mIdxTmp.Capacity() != capAvant) {
								++rel.reallocIdx;
								rel.derniereRealloc = rel.appels;
							}
							rel.indicesTraites += (int64)dc.idxCount * 2; // balayage + recopie
						} else if (mIdxTmp.Size() < dc.idxCount)
							mIdxTmp.Resize(dc.idxCount);
						// (21/12/2026) LA PASSE PERDUE EST CORRIGEE (mIdxTmp ne retrecit plus). Le correctif abandonne ci-dessous
						// ne gagnait rien TANT QUE PopClip prenait 94 % du temps ; la decoupe gardee posee, il compte. La note
						// d'avant reste, pour qui relira ces chiffres :
						// ⚠️ UNE PASSE PERDUE EXISTE ICI, ET ELLE N'EST PAS CORRIGEE.
						//    Ce bloc de commentaire garde la mesure parce qu'elle vaut
						//    plus que le correctif qu'elle a fait abandonner.
						// ⚠️ MESURE D'ABORD, ET ELLE A TUE MON PROPRE SOUPCON. J'avais
						//    accuse la REALLOCATION. Les COMPTES disent : 5 reallocations
						//    de `mIdxTmp` et 3 de `mScratch` sur 600 appels, la derniere
						//    a l'appel n°5. `NkVector` ne rend jamais sa capacite
						//    (`ShrinkToFit` n'est pas appele), donc apres cinq appels il
						//    n'alloue plus rien. **Ce n'etait pas l'allocation.**
						//
						// ⚠️ CE QUE LES COMPTES ONT TROUVE A LA PLACE : `Resize(n)` avec
						//    `n > mSize` fait `ConstructAt` sur chaque element ajoute --
						//    pour un `uint32`, il ECRIT UN ZERO. Comme `mIdxTmp`
						//    retrecissait a chaque commande (`Resize` vers une taille plus
						//    petite detruit, donc la suivante re-grossit), on ecrivait des
						//    zeros qu'on ecrasait trois lignes plus bas :
						//        8 023 344 zeros ecrits puis ecrases
						//        contre 19 830 096 indices traites utilement
						//        -> **40 % de travail perdu**, a chaque image.
						//
						// 🔴 J'AI ECRIT LE CORRECTIF (ne plus retrecir : `if (Size() <
						//    idxCount) Resize(...)`), MESURE, ET JE L'AI RETIRE.
						//    Les zeros sont bien passes de 8 023 344 a 14 652 -- le geste
						//    faisait ce qu'il annoncait -- et le temps N'A PAS BOUGE :
						//        AVANT  1853,17 | 1802,18 | 1808,77 ms
						//        APRES  1798,81 | 1801,68 | 1807,16 ms
						//    (courses ENTRELACEES, meme machine, meme minute -- cette
						//     machine rend 62 a 140 images/s pour la meme mesure, deux
						//     courses eloignees ne se comparent pas.)
						//    Supprimer huit millions d'ecritures inutiles n'a rien change :
						//    **ce n'etait pas la le cout.** Un changement sans gain mesure
						//    dans du code de noyau PARTAGE ne se garde pas -- il ajoute un
						//    risque a quatre autres applications contre rien. La MESURE
						//    reste ; le correctif part.
						//
						// ⚠️ ET LE VRAI COUT EST AILLEURS : `PopClip`, 1 827 ms sur
						//    1 940 -- 94 %. Voir le releve.
						{
							const uint32 *src = dl.idx.Data() + dc.idxOffset;
							uint32 *dst = mIdxTmp.Data();
							for (uint32 k = 0; k < dc.idxCount; ++k)
								dst[k] = src[k] - lo;
						}
						if (rel.fin) {
							rel.recopie += hPoste.Elapsed().ToSeconds() * 1000.0;
							hPoste = NkChrono();
						}
						if (rel.actif) {
							if (rel.prevValide) {
								if (tex != rel.prevTex) {
									++rel.transT;
									if (!tex || !rel.prevTex) {
										++rel.transTNul;
										// ... et le rognage NE change PAS : la seule
										// transition que le pixel blanc ET un rognage
										// non vide ensemble feraient disparaitre.
										if (hasClip == rel.prevClip
											&& (!hasClip || (rcX == rel.prevX && rcY == rel.prevY && rcW == rel.prevW && rcH == rel.prevH)))
											++rel.transTNulRognageIdentique;
									}
								}
								if (dc.blend != rel.prevBlend)
									++rel.transB;
								if (hasClip != rel.prevClip
									|| (hasClip && (rcX != rel.prevX || rcY != rel.prevY || rcW != rel.prevW || rcH != rel.prevH)))
									++rel.transC;
							}
							rel.prevValide = true;
							rel.prevTex = tex;
							rel.prevBlend = dc.blend;
							rel.prevClip = hasClip;
							rel.prevX = rcX;
							rel.prevY = rcY;
							rel.prevW = rcW;
							rel.prevH = rcH;
							++rel.cmdsExec;
							if (!tex)
								++rel.cmdsSansTexture;
						}
						mRenderer->DrawVertices(sommets + lo, hi - lo + 1u, mIdxTmp.Data(), dc.idxCount, tex);
						if (rel.fin) {
							rel.pilote += hPoste.Elapsed().ToSeconds() * 1000.0;
							hPoste = NkChrono();
						}

						// 🔴 `PopClip` N'ETAIT MESURE PAR RIEN, et il tombait dans le
						//    seau du COUP D'APRES. C'est un appel au DORSAL, au meme
						//    titre que `SetClip` -- le compter avec le rebasage etait une
						//    erreur d'etiquette, pas de chronometre.
						if (hasClip && uneParCommande) {
							if (rel.actif)
								++rel.popclips;
							mRenderer->PopClip();
							poseClip = false;
							if (rel.fin) {
								rel.popclip += hPoste.Elapsed().ToSeconds() * 1000.0;
								hPoste = NkChrono();
							}
						}
					}
					if (poseClip) { // la derniere : rien ne reste pose, ni en attente, apres cet appel
						if (rel.actif)
							++rel.popclips;
						mRenderer->PopClip();
						if (rel.fin) {
							rel.popclip += hPoste.Elapsed().ToSeconds() * 1000.0;
							hPoste = NkChrono();
						}
					}
					mRenderer->SetBlendMode(renderer::NkBlendMode::NK_ALPHA); // ce qui suit repart en alpha
					if (rel.actif) {
						if (rel.fin)
							rel.pilote += hPoste.Elapsed().ToSeconds() * 1000.0;
						rel.boucle += hBoucle.Elapsed().ToSeconds() * 1000.0;
						rel.total += hTotal.Elapsed().ToSeconds() * 1000.0;
						// Deux appels par image (la liste normale et l'incrustation) :
						// 600 appels = 300 images, la meme cadence que la coquille.
						if ((rel.appels % 600) == 0) {
							const float64 somme = rel.conversion + rel.rebasage + rel.balayage + rel.recopie + rel.popclip + rel.ressources + rel.pilote;
							printf("[submit] %s -- %d appels (= %d images) ; TOTAL %.2f ms ; "
								   "la BOUCLE DE COMMANDES a elle seule %.2f ms\n"
								   "[submit]   conversion des sommets %9.2f ms  (%5.1f %%)\n"
								   "[submit]   rebasage des indices  %9.2f ms  (%5.1f %%)\n"
								   "[submit]   recherche de texture  %9.2f ms  (%5.1f %%)\n"
								   "[submit]   appels au PILOTE      %9.2f ms  (%5.1f %%)\n"
								   "[submit]   FERMETURE : somme des quatre %.2f ms contre %.2f ms "
								   "de total -- il manque %.1f %%\n",
								   rel.fin ? "chronos PAR COMMANDE" : "UN SEUL chrono (grossier)",
								   rel.appels, rel.appels / 2, rel.total, rel.boucle,
								   rel.conversion, 100.0 * rel.conversion / (rel.total > 0.0 ? rel.total : 1.0),
								   rel.rebasage + rel.balayage + rel.recopie,
								   100.0 * (rel.rebasage + rel.balayage + rel.recopie) / (rel.total > 0.0 ? rel.total : 1.0),
								   rel.ressources, 100.0 * rel.ressources / (rel.total > 0.0 ? rel.total : 1.0),
								   rel.pilote + rel.popclip,
								   100.0 * (rel.pilote + rel.popclip) / (rel.total > 0.0 ? rel.total : 1.0),
								   somme, rel.total,
								   rel.total > 0.0 ? 100.0 * (rel.total - somme) / rel.total : 0.0);
							{
								const nkentseu::uint32 dcNow = mRenderer->GetStats().drawCalls;
								// (21/12/2026) ce que le banc de NKAgency lit (manche salle_envois)
								printf("[submit]   ENVOIS par image : vidages %.1f | tampons neufs %.1f\n",
									   (nkentseu::float64)(mRenderer->GetStats().vidages - rel.vidagesDepart) / ((nkentseu::float64)rel.appels / 2.0),
									   (nkentseu::float64)(mRenderer->GetStats().tamponsNeufs - rel.neufsDepart) / ((nkentseu::float64)rel.appels / 2.0));
								const nkentseu::float64 images = (nkentseu::float64)rel.appels / 2.0;
								printf("[submit]   ROGNAGES demandes au dorsal : SetClip %lld | PopClip %lld "
									   "(= %.0f + %.0f par image)\n"
									   "[submit]   drawCalls SOUMIS (NkRenderStats2D, compteur independant) : "
									   "%u (= %.0f par image)\n",
									   (long long)rel.setclips, (long long)rel.popclips,
									   images > 0.0 ? (nkentseu::float64)rel.setclips / images : 0.0,
									   images > 0.0 ? (nkentseu::float64)rel.popclips / images : 0.0,
									   (unsigned)(dcNow - rel.drawCallsDepart),
									   images > 0.0 ? (nkentseu::float64)(dcNow - rel.drawCallsDepart) / images : 0.0);
							}
							{
								const nkentseu::float64 imgT = (nkentseu::float64)rel.appels / 2.0;
								printf("[submit]   TRANSITIONS demandees entre commandes executees (%lld commandes) : "
									   "texture %lld | melange %lld | rognage %lld  (= %.1f | %.1f | %.1f par image)\n",
									   (long long)rel.cmdsExec, (long long)rel.transT, (long long)rel.transB,
									   (long long)rel.transC,
									   imgT > 0.0 ? (nkentseu::float64)rel.transT / imgT : 0.0,
									   imgT > 0.0 ? (nkentseu::float64)rel.transB / imgT : 0.0,
									   imgT > 0.0 ? (nkentseu::float64)rel.transC / imgT : 0.0);
								printf("[submit]     dont texture AUCUNE <-> une texture : %lld (= %.1f par image) ; "
									   "entre DEUX vraies textures : %lld (= %.1f par image)\n"
									   "[submit]     dont AUCUNE <-> texture a rognage IDENTIQUE : %lld (= %.1f par image)\n"
									   "[submit]     commandes SANS texture (aplats) : %lld sur %lld (= %.1f par image)\n",
									   (long long)rel.transTNul, imgT > 0.0 ? (nkentseu::float64)rel.transTNul / imgT : 0.0,
									   (long long)(rel.transT - rel.transTNul),
									   imgT > 0.0 ? (nkentseu::float64)(rel.transT - rel.transTNul) / imgT : 0.0,
									   (long long)rel.transTNulRognageIdentique,
									   imgT > 0.0 ? (nkentseu::float64)rel.transTNulRognageIdentique / imgT : 0.0,
									   (long long)rel.cmdsSansTexture, (long long)rel.cmdsExec,
									   imgT > 0.0 ? (nkentseu::float64)rel.cmdsSansTexture / imgT : 0.0);
							}
							printf("[submit]   COMPTES (pas des durees) :\n"
								   "[submit]     reallocations mIdxTmp : %lld   mScratch : %lld\n"
								   "[submit]     derniere realloc a l'appel n°%lld sur %d\n"
								   "[submit]     zeros ECRITS PUIS ECRASES par Resize : %lld\n"
								   "[submit]     indices traites par les deux passes utiles : %lld\n"
								   "[submit]     -> la passe PERDUE pese %.0f %% des passes utiles\n"
								   "[submit]     commandes de dessin : %lld (= %.0f par image)\n"
								   "[submit]     DANS le rebasage : balayage lo/hi %.2f ms | "
								   "recopie %.2f ms | PopClip %.2f ms | reste %.2f ms\n",
								   (long long)rel.reallocIdx, (long long)rel.reallocVtx,
								   (long long)rel.derniereRealloc, rel.appels,
								   (long long)rel.zerosPerdus, (long long)rel.indicesTraites,
								   rel.indicesTraites > 0
									   ? 100.0 * (float64)rel.zerosPerdus / (float64)rel.indicesTraites
									   : 0.0,
								   (long long)rel.commandes,
								   rel.appels > 0 ? (float64)rel.commandes / ((float64)rel.appels / 2.0) : 0.0,
								   rel.balayage, rel.recopie, rel.popclip,
								   rel.rebasage);
							fflush(stdout);
						}
					}
				}

			private:
				/**
				 * Les quads d'AddText (i0 i1 i2, i0 i2 i3 ; i0 en haut a gauche) d'une commande de police convertie.
				 */
				void RecalerGlyphes(const nkentseu::nkgui::NkGuiDrawList &dl, const nkentseu::nkgui::NkGuiDrawCmd &dc,
									const NkTableEchelle &te) noexcept {
					using namespace nkentseu;
					for (uint32 q = 0; q + 5u < dc.idxCount; q += 6u) {
						const uint32 b = dc.idxOffset + q;
						const uint32 i0 = dl.idx[b], i1 = dl.idx[b + 1u], i2 = dl.idx[b + 2u], i3 = dl.idx[b + 5u];
						if (dl.idx[b + 3u] != i0 || dl.idx[b + 4u] != i2 || i0 >= dl.vtx.Size() || i1 >= dl.vtx.Size() ||
							i2 >= dl.vtx.Size() || i3 >= dl.vtx.Size()) {
							continue;
						}
						const nkgui::NkGuiVertex &a = dl.vtx[i0];
						const nkgui::NkGuiVertex &c = dl.vtx[i2];
						// un quad droit seulement (ni penche ni tourne)
						if (dl.vtx[i1].pos.y != a.pos.y || dl.vtx[i3].pos.x != a.pos.x || dl.vtx[i1].pos.x != c.pos.x ||
							dl.vtx[i3].pos.y != c.pos.y) {
							continue;
						}
						const NkGlypheEchelle *g = te.Trouver(NkEchelleBits(a.uv.x), NkEchelleBits(a.uv.y));
						if (g == nullptr) {
							continue;
						}
						float32 X0 = 0.f, Y0 = 0.f, X1 = 0.f, Y1 = 0.f;
						if (!NkEchelleCalerGlyphe(mEchelle, *g, a.pos.x, a.pos.y, c.pos.x, c.pos.y, X0, Y0, X1, Y1)) {
							continue;
						}
						mScratch[i0].x = X0;
						mScratch[i0].y = Y0;
						mScratch[i1].x = X1;
						mScratch[i1].y = Y0;
						mScratch[i2].x = X1;
						mScratch[i2].y = Y1;
						mScratch[i3].x = X0;
						mScratch[i3].y = Y1;
					}
				}

				struct ImgTex {
						nkentseu::uint32 id;
						nkentseu::renderer::NkTexture *tex;
				};

				/**
				 * (nkora-plantage-07) Refait `tex` sur mRenderer depuis sa copie CPU (RecreerGPU) ; l'ancienne,
				 * sans identifiant de dorsal depuis OublierGPU, est liberee sans appeler le dorsal.
				 */
				bool RecreerUne(nkentseu::renderer::NkTexture *&tex) noexcept {
					using namespace nkentseu;
					if (tex == nullptr || mRenderer == nullptr) {
						return false;
					}
					const uint8 *px = tex->GetCPUPixels();
					const uint32 w = tex->GetWidth(), h = tex->GetHeight();
					if (px == nullptr || w == 0u || h == 0u) {
						return false;
					}
					auto &alloc = memory::NkGetDefaultAllocator();
					renderer::NkTexture *neuve = alloc.New<renderer::NkTexture>();
					if (neuve == nullptr) {
						return false;
					}
					if (!neuve->Create(*mRenderer, w, h)) {
						alloc.Delete(neuve);
						return false;
					}
					neuve->SetFilter(tex->GetFilter());
					neuve->SetWrap(tex->GetWrap());
					(void)neuve->Update(px, w, h, 0u, 0u);
					alloc.Delete(tex);
					tex = neuve;
					return true;
				}

				// Un atlas de police par texId (interface, code, ...). Plusieurs polices
				// = plusieurs textures resolues par Submit selon le texId de la commande.
				struct FontTex {
						nkentseu::uint32 id;
						nkentseu::renderer::NkTexture *tex;
						nkentseu::int32 w;
						nkentseu::int32 h;
				};

				nkentseu::renderer::NkIRenderer2D *mRenderer = nullptr;
				nkentseu::NkVector<FontTex> mFonts;
				nkentseu::NkVector<ImgTex> mImages;
				nkentseu::NkVector<nkentseu::renderer::NkVertex2D> mScratch;
				nkentseu::NkVector<nkentseu::uint32> mIdxTmp; // indices rebases par commande
				nkentseu::NkVector<nkentseu::uint8> mExpand;
				nkentseu::float32 mEchelle = 1.f;		  ///< (blueprint-refonte-3) l'echelle de rendu
				nkentseu::NkVector<NkTableEchelle> mTables; ///< les tables de recalage des polices converties
				bool mTexteCoupe = false; ///< (antialiasing-2) PoserTexteCoupe : atlas seuilles, lus au plus proche
		};

	} // namespace renderer
} // namespace nkentseu
