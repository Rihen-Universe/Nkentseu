// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKSWSCAN_H__
#define __NKENTSEU_NKCANVAS_NKSWSCAN_H__
/**
 * @file NkSWScan.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le balayage d'un triangle du rendu logiciel (quelles lignes, quels pixels), tenu à part pour qu'une arête
 *        partagée ne soit peinte qu'une fois.
 * @ingroup CanvasModule
 */
// -----------------------------------------------------------------------------
// @File    NkSWScan.h
// @Brief   Le balayage d'un triangle du dorsal LOGICIEL : quelles lignes, quels pixels, quelles valeurs au
//          premier pixel. La couleur, la texture et le melange restent a NkSoftwareRenderer2D.
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// @License Proprietary - All Rights Reserved (see LICENSE)
//
// POURQUOI UN EN-TETE A PART (19/11/2026). Les captures logicielles montraient des FISSURES dans les formes
// translucides : un disque rempli en eventail laissait voir, a travers lui, une ligne plus claire le long de chaque
// arete interieure. Cause : le balayage couvrait un pixel de trop a droite (`floor(xR + 0.5)`) et ses lignes
// allaient de `ceil(yHaut)` a `floor(yBas)` en echantillonnant a `y + 0.5` ; une arete PARTAGEE par deux triangles
// etait donc peinte deux fois, et deux couches d'alpha font une ligne. Le balayage vit ici pour que le banc
// (NKCanvas_Tests, test_software_coverage.cpp) mesure LE MEME code que le rendu, sans fenetre.
//
// LA REGLE, celle des GPU (Direct3D, OpenGL, Vulkan) : un pixel est couvert quand son CENTRE (x + 0.5, y + 0.5)
// est dans le triangle ; un centre pose exactement sur une arete gauche ou haute est couvert, sur une arete droite
// ou basse il ne l'est pas. Deux triangles qui partagent une arete couvrent donc chaque pixel UNE fois : ni
// recouvrement (ligne claire), ni trou (fissure).
// -----------------------------------------------------------------------------

#include "NKCore/NkTypes.h"
#include <cmath>

namespace nkentseu {
	namespace renderer {

		/**
		 * @struct NkSWVertex
		 * @brief Un sommet tel que le balayage le lit : position en pixels, couleur 0..255, uv.
		 * @ingroup CanvasModule
		 */
		struct NkSWVertex {
				float32 x, y;
				float32 r, g, b, a;
				float32 u, v;
		};

		/**
		 * @struct NkSWSpan
		 * @brief Les valeurs portees par une ligne au premier pixel couvert, et leur pas par pixel.
		 * @ingroup CanvasModule
		 */
		struct NkSWSpan {
				int32 y = 0;
				int32 x0 = 0, x1 = -1; ///< pixels couverts, bornes comprises (x1 < x0 : aucun)
				float32 r = 0.f, g = 0.f, b = 0.f, a = 0.f, u = 0.f, v = 0.f;		///< au centre du pixel x0
				float32 dr = 0.f, dg = 0.f, db = 0.f, da = 0.f, du = 0.f, dv = 0.f; ///< par pixel
		};

		/**
		 * @fn NkSWCoveredLines
		 * @brief Les lignes dont le centre tombe dans [yHaut, yBas) : de `premiere` a `derniere` comprises.
		 * @param yTop Le haut de la zone, en pixels (bord inclus).
		 * @param yBottom Le bas de la zone, en pixels (bord exclu).
		 * @param first Reçoit l'indice de la première ligne couverte, ceil(yHaut - 0,5).
		 * @param last Reçoit l'indice de la dernière ligne couverte, ceil(yBas - 0,5) - 1 ; inférieur à premiere si
		 *                 aucune ligne n'est couverte.
		 */
		inline void NkSWCoveredLines(float32 yTop, float32 yBottom, int32 &first, int32 &last) noexcept {
			first = static_cast<int32>(ceilf(yTop - 0.5f));
			last = static_cast<int32>(ceilf(yBottom - 0.5f)) - 1;
		}

		/**
		 * @fn NkSWCoveredPixels
		 * @brief Les pixels d'une ligne dont le centre tombe dans [xLeft, xRight) : de `premier` a `dernier` compris.
		 * @param xLeft Le bord gauche, en pixels (inclus).
		 * @param xRight Le bord droit, en pixels (exclu).
		 * @param first Reçoit l'indice du premier pixel couvert, ceil(xLeft - 0,5).
		 * @param last Reçoit l'indice du dernier pixel couvert, ceil(xRight - 0,5) - 1 ; inférieur à premier si
		 *                aucun pixel n'est couvert.
		 */
		inline void NkSWCoveredPixels(float32 xLeft, float32 xRight, int32 &first, int32 &last) noexcept {
			first = static_cast<int32>(ceilf(xLeft - 0.5f));
			last = static_cast<int32>(ceilf(xRight - 0.5f)) - 1;
		}

		/**
		 * @fn NkSWUniformChannel
		 * @brief Un canal est UNI sur un span quand il varie de moins d'un demi-niveau sur TOUTE sa longueur (le chemin
		 * rapide peint alors une seule valeur). Avant le 19/11, le test portait sur le pas PAR PIXEL : un degrade
		 * lent (un halo qui s'eteint sur 150 pixels) passait pour uni et devenait un aplat par ligne.
		 * @param stepPerPixel La variation du canal d'un pixel au suivant.
		 * @param pixelCount Le nombre de pixels du span.
		 * @return Vrai si |stepPerPixel| x (pixelCount - 1) est sous 0,5 niveau : le canal peut être peint d'une seule
		 *         valeur.
		 */
		inline bool NkSWUniformChannel(float32 stepPerPixel, int32 pixelCount) noexcept {
			const float32 n = pixelCount > 1 ? static_cast<float32>(pixelCount - 1) : 0.f;
			return fabsf(stepPerPixel) * n < 0.5f;
		}

		/**
		 * @fn NkSWOnEdge
		 * @brief La valeur d'une arete (a -> b) a la hauteur y. Le parametre est borne a l'arete : une ligne n'est
		 * balayee que si son centre est dans le triangle, mais l'arrondi peut deborder d'un epsilon.
		 * @param a Le sommet de départ de l'arête.
		 * @param b Le sommet d'arrivée de l'arête.
		 * @param y La hauteur où lire l'arête, en pixels.
		 * @param o Reçoit le point de l'arête à cette hauteur, avec ses couleurs et ses uv interpolées ; si l'arête est
		 *          horizontale (écart en y sous 1e-6), reçoit a.
		 */
		inline void NkSWOnEdge(const NkSWVertex &a, const NkSWVertex &b, float32 y, NkSWVertex &o) noexcept {
			const float32 dy = b.y - a.y;
			if (fabsf(dy) < 1e-6f) {
				o = a;
				return;
			}
			float32 t = (y - a.y) / dy;
			if (t < 0.f)
				t = 0.f;
			else if (t > 1.f)
				t = 1.f;
			o.x = a.x + (b.x - a.x) * t;
			o.y = y;
			o.r = a.r + (b.r - a.r) * t;
			o.g = a.g + (b.g - a.g) * t;
			o.b = a.b + (b.b - a.b) * t;
			o.a = a.a + (b.a - a.a) * t;
			o.u = a.u + (b.u - a.u) * t;
			o.v = a.v + (b.v - a.v) * t;
		}

		/**
		 * @fn NkSWScanTriangle
		 * @brief Balaye un triangle dans la zone [cx0, cx1) x [cy0, cy1) et appelle `paint(const NkSWSpan &)` pour
		 * chaque ligne non vide.
		 * @param s0 Le premier sommet du triangle, en pixels (l'ordre n'importe pas : la fonction les trie par y).
		 * @param s1 Le deuxième sommet du triangle.
		 * @param s2 Le troisième sommet du triangle.
		 * @param cx0 Le bord gauche de la zone de découpe, en pixels (inclus).
		 * @param cy0 Le bord haut de la zone de découpe, en pixels (inclus).
		 * @param cx1 Le bord droit de la zone de découpe, en pixels (exclu).
		 * @param cy1 Le bord bas de la zone de découpe, en pixels (exclu).
		 * @param paint L'appelable reçu pour chaque ligne non vide, avec un const NkSWSpan & : les pixels x0 à x1 de la
		 *              ligne y, la valeur au centre de x0 et le pas par pixel.
		 */
		template <typename FnSpan>
		inline void NkSWScanTriangle(const NkSWVertex &s0, const NkSWVertex &s1, const NkSWVertex &s2, int32 cx0,
									 int32 cy0, int32 cx1, int32 cy1, FnSpan &&paint) {
			NkSWVertex sv[3] = {s0, s1, s2};
			// Tri par y croissant (stable, trois elements).
			if (sv[0].y > sv[1].y) {
				const NkSWVertex t = sv[0];
				sv[0] = sv[1];
				sv[1] = t;
			}
			if (sv[1].y > sv[2].y) {
				const NkSWVertex t = sv[1];
				sv[1] = sv[2];
				sv[2] = t;
			}
			if (sv[0].y > sv[1].y) {
				const NkSWVertex t = sv[0];
				sv[0] = sv[1];
				sv[1] = t;
			}
			int32 yMin = 0, yMax = -1;
			NkSWCoveredLines(sv[0].y, sv[2].y, yMin, yMax);
			if (yMin < cy0)
				yMin = cy0;
			if (yMax > cy1 - 1)
				yMax = cy1 - 1;
			if (yMin > yMax || cx0 >= cx1)
				return;

			NkSWSpan s;
			for (int32 y = yMin; y <= yMax; ++y) {
				const float32 fy = static_cast<float32>(y) + 0.5f;
				NkSWVertex g, d;
				NkSWOnEdge(sv[0], sv[2], fy, g); // cote long
				if (fy < sv[1].y)
					NkSWOnEdge(sv[0], sv[1], fy, d);
				else
					NkSWOnEdge(sv[1], sv[2], fy, d);
				if (g.x > d.x) {
					const NkSWVertex t = g;
					g = d;
					d = t;
				}
				int32 x0 = 0, x1 = -1;
				NkSWCoveredPixels(g.x, d.x, x0, x1);
				if (x0 < cx0)
					x0 = cx0;
				if (x1 > cx1 - 1)
					x1 = cx1 - 1;
				if (x0 > x1)
					continue;
				const float32 l = d.x - g.x;
				const float32 inv = l > 1e-6f ? 1.f / l : 0.f;
				s.y = y;
				s.x0 = x0;
				s.x1 = x1;
				s.dr = (d.r - g.r) * inv;
				s.dg = (d.g - g.g) * inv;
				s.db = (d.b - g.b) * inv;
				s.da = (d.a - g.a) * inv;
				s.du = (d.u - g.u) * inv;
				s.dv = (d.v - g.v) * inv;
				const float32 dx = static_cast<float32>(x0) + 0.5f - g.x; // du bord gauche au centre de x0
				s.r = g.r + s.dr * dx;
				s.g = g.g + s.dg * dx;
				s.b = g.b + s.db * dx;
				s.a = g.a + s.da * dx;
				s.u = g.u + s.du * dx;
				s.v = g.v + s.dv * dx;
				paint(s);
			}
		}

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKSWSCAN_H__
