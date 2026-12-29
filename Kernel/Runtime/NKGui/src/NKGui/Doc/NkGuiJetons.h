// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKGUI_NKGUIJETONS_H__
#define __NKENTSEU_NKGUI_NKGUIJETONS_H__
// -----------------------------------------------------------------------------
// @File    NkGuiJetons.h
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------

/**
 * @file NkGuiJetons.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les jetons de couleur `@nom`, et le thème qui les résout.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui-jetons-langues.md
 * @ingroup NKGui
 */

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"
#include "NKGui/Core/NkGuiTypes.h" // NkColor (l'alias de la couche, pas NKMath en direct)
#include "NKSerialization/NkGui/NkGuiArchive.h"

namespace nkentseu {
	namespace nkgui {

		/**
		 * @enum NkGuiThemeVariant
		 * @brief Les deux variantes qu'un thème porte. La spécification les nomme
		 * « Sombre (défaut) » et « Clair » (doc 09 §2).
		 */
		enum class NkGuiThemeVariant : uint8 { NK_GuiThemeVariant_Dark = 0, NK_GuiThemeVariant_Light = 1 };

		/**
		 * @struct NkGuiToken
		 * @brief Un jeton : son nom AVEC son `@`, ses deux valeurs, et son sens.
		 *
		 * ⚠️ LE SENS EST OBLIGATOIRE, ET CE N'EST PAS DE LA DOCUMENTATION. La
		 *    règle de la famille est « n'écris une couleur que si elle porte une
		 *    information » ; un jeton sans phrase ne dit pas QUELLE information,
		 *    donc il n'a pas de raison d'exister. Le document 20 §11.1 le pose
		 *    en toutes lettres : « un jeton sans phrase ne s'enregistre pas ».
		 */
		struct NkGuiToken {
				NkString name;		///< `@info.ecrit`, `@` compris
				NkString direction; ///< la phrase, obligatoire
				NkColor dark{0, 0, 0, 255};
				NkColor light{0, 0, 0, 255};
				bool aDark = false;
				bool aLight = false;
		};

		/**
		 * @struct NkGuiThemeReport
		 * @brief Ce qu'une lecture de thème a trouvé, et ce qu'elle a REFUSÉ.
		 *
		 * ⚠️ UN JETON REFUSÉ SE NOMME. Un thème qui laisserait tomber une entrée
		 *    en silence ferait retomber la couleur sur « non résolue » très loin
		 *    de là, dans un document qui n'y est pour rien.
		 */
		struct NkGuiThemeReport {
				NkString themeName;			 ///< `theme "UE5 Rihen"`
				uint32 tokens = 0;			 ///< entrées retenues
				uint32 noDirection = 0;		 ///< refusées faute de phrase
				uint32 noValue = 0;			 ///< refusées faute de couleur lisible
				uint32 overflowed = 0;		 ///< au-delà de la capacité de la table
				NkVector<NkString> rejected; ///< chacune, nommée

				/**
				 * @fn Own
				 * @brief Indique si la lecture du thème n'a rien refusé.
				 * @return Vrai sans jeton sans sens, sans valeur ni débordement de la table.
				 */
				bool Own() const noexcept {
					return noDirection == 0u && noValue == 0u && overflowed == 0u;
				}
		};

		/**
		 * @class NkGuiTokenTable
		 * @brief La table posée par l'hôte. Capacité fixe : ce noyau est zero-STL, et
		 * un thème de famille compte quelques dizaines de jetons.
		 *
		 * ⚠️ LA TABLE APPARTIENT À L'HÔTE, LE MONTEUR N'EN GARDE QU'UN POINTEUR.
		 *    Ce dépôt a payé la leçon (« le registre garde un pointeur : déclarer
		 *    par valeur = segfault mouvant ») : la table doit vivre AUSSI
		 *    LONGTEMPS que les montages qui la lisent. Une table locale à une
		 *    fonction qui rend la main est un défaut, pas une commodité.
		 */
		class NkGuiTokenTable {
			public:
				static const uint32 kMax = 128u;

				/**
				 * @fn Clear
				 * @brief Vide la table des jetons.
				 */
				void Clear() noexcept {
					mNb = 0u;
				}

				/**
				 * @fn Count
				 * @brief Nombre de jetons de la table.
				 * @return Le nombre de jetons.
				 */
				uint32 Count() const noexcept {
					return mNb;
				}

				/**
				 * @fn A
				 * @brief Un jeton par indice.
				 * @param i L'indice, de 0 à Nombre() - 1 (non vérifié).
				 * @return Le jeton.
				 */
				const NkGuiToken &A(uint32 i) const noexcept {
					return mTokens[i];
				}

				/**
				 * @fn Variant
				 * @brief La variante de thème courante (sombre ou claire).
				 * @return La variante.
				 */
				NkGuiThemeVariant Variant() const noexcept {
					return mVariant;
				}

				/**
				 * @fn SetVariant
				 * @brief Changer de variante ne relit RIEN : c'est ce qui rend le
				 * basculement Sombre / Clair immédiat.
				 * @param v La variante.
				 */
				void SetVariant(NkGuiThemeVariant v) noexcept {
					mVariant = v;
				}

				/**
				 * @fn Add
				 * @brief Ajoute un jeton à la table.
				 * @param j Le jeton, copié.
				 * @return Faux si la table est pleine.
				 */
				bool Add(const NkGuiToken &j) noexcept {
					if (mNb >= kMax)
						return false;
					mTokens[mNb++] = j;
					return true;
				}

				/**
				 * @fn Resolve
				 * @brief Rend la couleur du jeton `nom` (avec son `@`) dans la variante
				 * courante. Faux = jeton inconnu, ou sans valeur pour CETTE
				 * variante — deux causes distinctes, jamais confondues avec
				 * « noir ».
				 * @param name Le nom du jeton, avec son `@`.
				 * @param out Reçoit la couleur.
				 * @return Faux si le jeton est inconnu ou sans valeur pour la variante courante.
				 */
				bool Resolve(NkStringView name, NkColor &out) const noexcept {
					for (uint32 i = 0; i < mNb; ++i) {
						if (!SameName(NkStringView(mTokens[i].name.CStr()), name))
							continue;
						const NkGuiToken &j = mTokens[i];
						if (mVariant == NkGuiThemeVariant::NK_GuiThemeVariant_Light) {
							if (!j.aLight)
								return false;
							out = j.light;
							return true;
						}
						if (!j.aDark)
							return false;
						out = j.dark;
						return true;
					}
					return false;
				}

			private:
				static bool SameName(NkStringView a, NkStringView b) noexcept {
					if (a.Size() != b.Size())
						return false;
					for (usize i = 0; i < a.Size(); ++i)
						if (a.Data()[i] != b.Data()[i])
							return false;
					return true;
				}

				NkGuiToken mTokens[kMax];
				uint32 mNb = 0u;
				NkGuiThemeVariant mVariant = NkGuiThemeVariant::NK_GuiThemeVariant_Dark;
		};

		/**
		 * @fn NkGuiTokensSet
		 * @brief Le registre : l'hôte pose SA table, le lecteur de couleur la consulte.
		 *
		 * ⚠️ POURQUOI UN REGISTRE ET PAS UN PARAMÈTRE. La couleur se lit dans six
		 *    endroits dont aucun n'a de contexte sous la main
		 *    (`NkGuiReadRestAppearance(w)` ne reçoit qu'un bloc d'archive). Faire
		 *    descendre une table jusque-là aurait changé la signature de tout le
		 *    monteur pour une propriété que le document déclare. C'est la même
		 *    forme que les tables d'actions et de zones, déjà posées par l'hôte.
		 * @return La table posée par l'hôte, ou nul.
		 */
		NkGuiTokenTable *NkGuiTokensSet() noexcept;
		/**
		 * @fn NkGuiSetTokens
		 * @brief Pose la table de jetons de l'hôte, lue par le lecteur de couleurs.
		 * @param table La table, possédée par l'hôte ; nul : aucune.
		 */
		void NkGuiSetTokens(NkGuiTokenTable *table) noexcept;

		// =====================================================================
		//  P12 — LE JEU D'ICÔNES, POSÉ PAR L'HÔTE
		// =====================================================================
		//  `icon` est au schéma de `Button`, `ToggleButton`, `Tile`,
		//  `SplitButton`, `MenuItem`… et les spécifications d'interface en
		//  écrivent des centaines (noms Lucide). Le monteur ne peut pas les
		//  porter : un jeu d'icônes est une RESSOURCE de l'application, comme
		//  ses actions et ses zones.
		//
		//  ⚠️ MÊME FORME QUE LES JETONS, ET C'EST DÉLIBÉRÉ. Trois tables posées
		//     par l'hôte (actions, zones, jetons) : une quatrième qui s'y
		//     ajoute ne demande rien de nouveau à apprendre. Et `NkGuiIconSet`
		//     distingue déjà `Glyph` de `Fallback` : le monteur peut donc
		//     COMPTER une icône manquante au lieu de peindre un carré muet.
		class NkGuiIconSet;
		/**
		 * @fn NkGuiIconsSet
		 * @brief Le jeu d'icônes posé par l'hôte, lu par le monteur.
		 * @return Le jeu, ou nul.
		 */
		const NkGuiIconSet *NkGuiIconsSet() noexcept;
		/**
		 * @fn NkGuiSetIcons
		 * @brief Pose le jeu d'icônes de l'hôte.
		 * @param set Le jeu, possédé par l'hôte ; nul : aucun.
		 */
		void NkGuiSetIcons(const NkGuiIconSet *set) noexcept;

		/**
		 * @fn NkGuiColor
		 * @brief ⚠️ DÉCLARÉE ICI, DÉFINIE DANS `NkGuiMonteur.h` — et c'est voulu. Lire
		 *    un thème, c'est lire des couleurs : si ce fichier en analysait une
		 *    lui-même, il y aurait **trois** analyseurs de la même syntaxe là où
		 *    P1 vient justement d'en ramener deux à un. La déclaration suffit :
		 *    la définition est dans la même unité de traduction, plus bas.
		 * @param lex Le lexème : couleur littérale ou jeton `@nom`.
		 * @param out Reçoit la couleur.
		 * @return Faux si le lexème n'est pas une couleur lisible ou si le jeton ne se résout pas.
		 */
		inline bool NkGuiColor(NkStringView lex, NkColor &out) noexcept;

		/**
		 * @fn NkGuiReadTheme
		 * @brief Lit la section `theme "nom" { jeton "@x" { sombre = #..., clair = #...,
		 * sens = "..." } }` d'un document et remplit la table.
		 *
		 * ⚠️ ELLE N'EFFACE PAS LA TABLE. Un thème peut se composer de plusieurs
		 *    documents (`Commun/theme.nkgui` puis celui de l'application) ;
		 *    effacer d'office interdirait la surcharge. L'appelant vide s'il veut
		 *    repartir de zéro.
		 * @param doc Le document .nkgui lu.
		 * @param table La table, complétée des jetons lus.
		 * @param rap Le rapport, complété des comptes et des refus.
		 * @return Vrai si au moins une section `theme` a été lue ; faux sans corps de document ou sans section.
		 */
		bool NkGuiReadTheme(const NkArchive &doc, NkGuiTokenTable &table, NkGuiThemeReport &rap) noexcept;

	} // namespace nkgui
} // namespace nkentseu

#include "NKGui/Doc/NkGuiJetons.inl"

#endif // __NKENTSEU_NKGUI_NKGUIJETONS_H__
