// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Kernel/Runtime/NKGeometry/src/NKGeometry/NkGeoNkchar.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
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
//  POURQUOI UN TYPE NEUF : .nkavatar (NKAvatar) est l'identite de la voie realiste (age, genre, style de NkAvatarHumain),
//  liee a ses donnees ; le cahier des charges (§ 7) veut un format du studio, independant de la source.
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

		/// Une valeur de parametre d'un personnage : l'identifiant du parametre (texte, 47 caracteres au plus) et sa valeur (reel 32 bits).
		struct NkGeoValue {
				char id[48] = {0};
				float32 v = 0.f;
		};

		/// Le contenu d'un .nkchar : version, source (A, B ou C), chemins des definitions, de la base et des zones, style, niveaux de subdivision, valeurs, et lignes non comprises gardees telles quelles.
		/// Les chemins sont des tableaux de 260 caracteres : le type est copiable, sans memoire a liberer.
		struct NkGeoCharacter {
				uint32 version = 1u;
				char source = 'B';
				char definitions[260] = {0};
				char base[260] = {0};
				char zones[260] = {0}; ///< les zones de la base (source A : nos zones), vide sinon
				char style[24] = {0};
				/// (25/11, nkcharacter-visage-2) les niveaux de subdivision Catmull-Clark APPLIQUES PAR-DESSUS la cage
				/// deformee (0 = la cage seule) : non destructif, les reglages deforment toujours la cage. Ecrit seulement
				/// s'il n'est pas nul (les .nkchar d'avant se relisent et se reecrivent au bit).
				uint32 subdivision = 0u;
				NkVector<NkGeoValue> values;
				NkVector<NkString> unknownLines; ///< lignes non comprises, gardees dans l'ordre
		};

		/// La version que ce code ecrit (et la plus haute qu'il comprend entierement).
		static constexpr uint32 kNkGeoNkcharVersion = 1u;

		/// Lit un .nkchar (texte en memoire). Faux, avec le motif, s'il est corrompu (en-tete absent, valeur illisible,
		/// identifiant en double).
		bool NkGeoReadNkchar(const char *text, usize n, NkGeoCharacter &p, char *reason, uint32 cap);

		/// Ecrit le .nkchar (le texte que NkGeoReadNkchar relit au bit).
		void NkGeoWriteNkchar(const NkGeoCharacter &p, NkString &out);

		/// La valeur de `id`, ou `defaut` si le personnage ne la donne pas.
		float32 NkGeoValueOf(const NkGeoCharacter &p, const char *id, float32 fallback);

	} // namespace geometry
} // namespace nkentseu
