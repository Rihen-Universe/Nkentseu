// =============================================================================
// NkCanvasTexte.h — ecrire du texte AILLEURS QU'A LA LIGNE DE BASE
//
// A QUOI SERT CE FICHIER
//   `NkGuiDrawList::AddText` ne sait ecrire qu'a la LIGNE DE BASE : ni centrer,
//   ni caler a droite, ni tronquer proprement, ni mesurer une hauteur de ligne.
//   C'est ce manque — et lui seul — qui fait que chaque application reecrit les
//   memes quinze lignes.
//
// ⚠️ POURQUOI DES FONCTIONS LIBRES, ET PAS DES METHODES
//   Elles ont d'abord ete ecrites en METHODES PROTEGEES de NkCanvasGuiApp. Le
//   resultat s'est mesure tout seul : les trois jeux de plateau dessinent depuis
//   des fonctions libres (leur fichier d'ecran ne connait pas la classe de
//   l'application), donc aucun des trois n'a pu s'en servir — et les trois les
//   ont RE-ECRITES. Une aide rangee dans une classe n'est disponible que pour
//   ce qui herite de cette classe ; c'est une portee, pas un detail de style.
//
//   Compte au 2026-09-01 : SIX copies dans le depot (MouDraw.h, Nkoung,
//   NkGemHud.cpp, puis NkDames, NkEchecs, NkLudo). Les trois dernieres sont de
//   moi, et elles datent du jour ou j'ai range les aides au mauvais endroit.
//
// ⚠️ AUCUN .cpp — VOIR NkCanvasGuiApp.h
//   Un `.cpp` dans un module cree une dependance dure pour TOUS ses dependants.
//   Ce fichier n'en a pas, et ne doit pas en avoir.
//
// 📌 SA PLACE DEFINITIVE RESTE NKGUI, pas NKCanvas : une application qui utilise
//   NKGui SANS NKCanvas (NKCode, NKCraft) ne les voit toujours pas. Le jour
//   ou quelqu'un ouvre NKGui pour autre chose, ce fichier y descend sous le nom
//   NkGuiDrawText.h et celui-ci le re-exporte. Tant que ce n'est pas fait, il
//   evite au moins que le compte monte.
//
// LA CONVENTION QUI COMPTE
//   `topY` est le HAUT du texte, pas sa ligne de base. C'est la difference qui
//   oblige a ajouter Ascent(), et c'est exactement ce que les six copies
//   corrigeaient chacune de leur cote.
//   Toutes ces fonctions tolerent une police nulle : une application sans police
//   doit rester dessinable, pas planter.
// =============================================================================
#pragma once

#include "NKGui/Core/NkGuiContext.h"
#include "NKGui/Core/NkGuiFont.h"

namespace nkentseu {
	namespace renderer {

		/**
		 * @brief Largeur d'une chaine, en pixels. 0 si la police ou le texte manque.
		 * @param f À ÉCRIRE
		 * @param s À ÉCRIRE
		 * @return À ÉCRIRE
		 */
		inline float32 NkTexteLargeur(nkgui::NkGuiFont *f, const char *s) noexcept {
			return (f != nullptr && s != nullptr) ? f->MeasureWidth(s) : 0.f;
		}

		/**
		 * @brief Hauteur d'une ligne. `secours` sert quand la police n'est pas chargee —
		 * une mise en page qui divise par zero est pire qu'une mise en page fausse.
		 * @param f À ÉCRIRE
		 * @param secours À ÉCRIRE
		 * @return À ÉCRIRE
		 */
		inline float32 NkTexteHauteurLigne(nkgui::NkGuiFont *f, float32 secours) noexcept {
			return (f != nullptr && f->Face() != nullptr) ? f->LineHeight() : secours;
		}

		/**
		 * @brief Texte cale a gauche, `topY` etant le HAUT du texte.
		 * `maxWidth >= 0` tronque proprement au lieu de deborder.
		 * @param dl À ÉCRIRE
		 * @param f À ÉCRIRE
		 * @param x À ÉCRIRE
		 * @param topY À ÉCRIRE
		 * @param s À ÉCRIRE
		 * @param c À ÉCRIRE
		 * @param maxWidth À ÉCRIRE
		 */
		inline void NkTexte(nkgui::NkGuiDrawList &dl, nkgui::NkGuiFont *f, float32 x, float32 topY, const char *s,
							const nkgui::NkColor &c, float32 maxWidth = -1.f) noexcept {
			if (f != nullptr && f->Face() != nullptr && s != nullptr) {
				dl.AddText(f->Face(), f->TexId(), math::NkVec2f(x, topY + f->Ascent()), s, c, maxWidth);
			}
		}

		/**
		 * @brief Texte centre horizontalement sur `cx`.
		 * @param dl À ÉCRIRE
		 * @param f À ÉCRIRE
		 * @param cx À ÉCRIRE
		 * @param topY À ÉCRIRE
		 * @param s À ÉCRIRE
		 * @param c À ÉCRIRE
		 */
		inline void NkTexteCentre(nkgui::NkGuiDrawList &dl, nkgui::NkGuiFont *f, float32 cx, float32 topY,
								  const char *s, const nkgui::NkColor &c) noexcept {
			NkTexte(dl, f, cx - NkTexteLargeur(f, s) * 0.5f, topY, s, c);
		}

		/**
		 * @brief Texte centre horizontalement sur `cx`, a une TAILLE donnee (hauteur de ligne en
		 * pixels). La police est chargee a une taille de base ; on l'echelonne par
		 *     echelle = taille / hauteur de ligne de base,
		 * et la largeur mesuree est multipliee par la meme echelle pour le centrage
		 * (sinon un texte agrandi serait decale vers la droite). `topY` est le haut du texte.
		 * Pour un jeu : titres, scores et etiquettes de tailles variables, sans charger
		 * une police par taille.
		 * @param dl À ÉCRIRE
		 * @param f À ÉCRIRE
		 * @param cx À ÉCRIRE
		 * @param topY À ÉCRIRE
		 * @param s À ÉCRIRE
		 * @param c À ÉCRIRE
		 * @param taille À ÉCRIRE
		 */
		inline void NkTexteCentreTaille(nkgui::NkGuiDrawList &dl, nkgui::NkGuiFont *f, float32 cx, float32 topY,
										const char *s, const nkgui::NkColor &c, float32 taille) noexcept {
			if (f == nullptr || f->Face() == nullptr || s == nullptr || taille <= 0.f) {
				return;
			}
			const float32 base = f->LineHeight();
			const float32 echelle = (base > 0.f) ? taille / base : 1.f;
			const float32 x = cx - f->MeasureWidth(s) * echelle * 0.5f;
			dl.AddTextScaled(f->Face(), f->TexId(), math::NkVec2f(x, topY + f->Ascent() * echelle), s, c, echelle);
		}

		/**
		 * @brief Texte cale a droite de `droite`.
		 * @param dl À ÉCRIRE
		 * @param f À ÉCRIRE
		 * @param droite À ÉCRIRE
		 * @param topY À ÉCRIRE
		 * @param s À ÉCRIRE
		 * @param c À ÉCRIRE
		 */
		inline void NkTexteADroite(nkgui::NkGuiDrawList &dl, nkgui::NkGuiFont *f, float32 droite, float32 topY,
								   const char *s, const nkgui::NkColor &c) noexcept {
			NkTexte(dl, f, droite - NkTexteLargeur(f, s), topY, s, c);
		}

		/**
		 * @brief Centre dans une boite, horizontalement ET verticalement.
		 * C'est la forme d'un libelle de bouton — celle qu'on veut neuf fois sur
		 * dix, et que personne n'ecrit juste du premier coup.
		 * @param dl À ÉCRIRE
		 * @param f À ÉCRIRE
		 * @param box À ÉCRIRE
		 * @param s À ÉCRIRE
		 * @param c À ÉCRIRE
		 */
		inline void NkTexteDansBoite(nkgui::NkGuiDrawList &dl, nkgui::NkGuiFont *f, const nkgui::NkRect &box,
									 const char *s, const nkgui::NkColor &c) noexcept {
			if (f == nullptr || f->Face() == nullptr) {
				return;
			}
			const float32 topY = box.y + (box.h - f->LineHeight()) * 0.5f;
			NkTexte(dl, f, box.x + (box.w - NkTexteLargeur(f, s)) * 0.5f, topY, s, c);
		}

	} // namespace renderer
} // namespace nkentseu
