// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// @File    Kernel/Runtime/NKGeometry/src/NKGeometry/NkGeoNkchar.h
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// Description :
//
// =============================================================================
//  LE FORMAT .nkchar (NKGeometry, 25/11/2026) : un personnage de NKCharacter Studio, versionne, sans perte
// =============================================================================
//  Mandat (25/11) : « la sauvegarde et le rechargement se font sans perte (un format minimal, par exemple .nkchar,
//  versionne) ». Un .nkchar ne garde que des DECISIONS (la source, les definitions de parametres, la base, le style,
//  les valeurs) : le maillage s'en deduit (fonction pure). Il est ecrit en texte, chaque reel avec 9 chiffres
//  significatifs : le relire redonne chaque float32 AU BIT. Une ligne qu'une version de ce lecteur ne connait pas est
//  GARDEE telle quelle et reecrite (un fichier d'une version plus recente traverse un vieil outil sans rien perdre).
//
//  POURQUOI UN TYPE NEUF : .nkavatar (NKAvatar) est l'identite de la voie realiste (age, genre, style de
//  NkAvatarHumain), liee a ses donnees ; le cahier des charges (§ 7) veut un format du studio, independant de la
//  source.
//
//    nkchar 1
//    source B
//    definitions D:\...\visage.nkparams
//    base D:\...\makehuman_cc0\data
//    zones D:\...\tete.nkzones          (source A seulement)
//    style realiste
//    valeur nez_largeur 0.35
// -----------------------------------------------------------------------------
#pragma once

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace geometry {

		/**
		 * @brief Une valeur de parametre d'un personnage : l'identifiant du parametre (texte, 47 caracteres au plus) et
		 * sa valeur (reel 32 bits).
		 * @ingroup NKGeometry
		 */
		struct NkGeoValue {
				char id[48] = {0};
				float32 v = 0.f;
		};

		/**
		 * @brief Le contenu d'un .nkchar : version, source (A, B ou C), chemins des definitions, de la base et des
		 * zones, style, niveaux de subdivision, valeurs, et lignes non comprises gardees telles quelles. Les chemins
		 * sont des tableaux de 260 caracteres : le type est copiable, sans memoire a liberer.
		 * @ingroup NKGeometry
		 */
		struct NkGeoCharacter {
				uint32 version = 1u;
				char source = 'B';
				char definitions[260] = {0};
				char base[260] = {0};
				char zones[260] = {0}; ///< les zones de la base (source A : nos zones), vide sinon
				char style[24] = {0};
				/**
				 * @brief (25/11, nkcharacter-visage-2) les niveaux de subdivision Catmull-Clark APPLIQUES PAR-DESSUS la
				 * cage deformee (0 = la cage seule) : non destructif, les reglages deforment toujours la cage. Ecrit
				 * seulement s'il n'est pas nul (les .nkchar d'avant se relisent et se reecrivent au bit).
				 */
				uint32 subdivision = 0u;
				NkVector<NkGeoValue> values;
				NkVector<NkString> unknownLines; ///< lignes non comprises, gardees dans l'ordre
		};

		/** @brief La version que ce code ecrit (et la plus haute qu'il comprend entierement). */
		static constexpr uint32 kNkGeoNkcharVersion = 1u;

		/**
		 * @brief Lit un .nkchar (texte en memoire). Faux, avec le motif, s'il est corrompu (en-tete absent, valeur
		 * illisible, identifiant en double, subdivision hors de 0 a 4).
		 * @param text Le texte du fichier.
		 * @param n Sa longueur, en octets.
		 * @param p Recoit le personnage ; remis a zero avant la lecture. Les lignes inconnues vont dans `unknownLines`.
		 * @param reason Recoit le motif d'un refus (« ligne 3 : ... »), tronque a `cap` octets.
		 * @param cap La capacite de `reason`, 0 final compris.
		 * @return true si le fichier est lu ; false s'il est corrompu.
		 */
		bool NkGeoReadNkchar(const char *text, usize n, NkGeoCharacter &p, char *reason, uint32 cap);

		/**
		 * @brief Ecrit le .nkchar (le texte que NkGeoReadNkchar relit au bit).
		 * @param p Le personnage ; une version nulle s'ecrit kNkGeoNkcharVersion.
		 * @param out Recoit le texte (apres avoir ete vide).
		 */
		void NkGeoWriteNkchar(const NkGeoCharacter &p, NkString &out);

		/**
		 * @brief La valeur d'un parametre du personnage.
		 * @param p Le personnage.
		 * @param id L'identifiant du parametre.
		 * @param fallback La valeur rendue si le personnage ne donne pas `id`.
		 * @return La valeur de `id`, ou `fallback`.
		 */
		float32 NkGeoValueOf(const NkGeoCharacter &p, const char *id, float32 fallback);

	} // namespace geometry
} // namespace nkentseu
