// =============================================================================
// FICHIER  : Modules/System/NKReflection/src/NKReflection/NkReflectMeta.h
// MODULE   : NKReflection
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// DATE     : 2026-06-24
// VERSION  : 1.0.0
// LICENCE  : Proprietaire - usage régi par le fichier LICENSE à la racine du dépôt
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// DESCRIPTION :
//   Metadonnees d'edition pour les proprietes reflechies (Phase 3). Porte
//   l'enumeration de flags 64 bits (issue de NKECS/Reflect::NkMetaFlag) dans
//   NKReflection, source de verite unique de la reflexion. Ces flags pilotent
//   l'inspecteur de l'editeur (visibilite, edition, range, tooltip, categorie,
//   serialisation, blueprint, reseau...).
//
//   Zero-STL : aucune dependance std::, types primitifs NKCore.
// =============================================================================

#pragma once

#ifndef NK_REFLECTION_NKREFLECTMETA_H
#define NK_REFLECTION_NKREFLECTMETA_H

/**
 * @file NkReflectMeta.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief NkReflectMeta, les drapeaux d'édition sur 64 bits d'une propriété (visibilité, édition, plage, aide,
 *        catégorie, sérialisation, Blueprint, réseau) et le bloc NkEditMeta qui les accompagne.
 * @ingroup ReflectionModule
 */

#include "NKCore/NkTypes.h"

namespace nkentseu {

	namespace reflection {

		// =================================================================
		// ENUMERATION : NkReflectMeta (flags 64 bits)
		// =================================================================
		/**
		 * @enum NkReflectMeta
		 * @brief Metadonnees extensibles (drapeaux 64 bits) pour les
		 *        proprietes reflechies.
		 *
		 * Portage de NKECS/Reflect::NkMetaFlag dans NKReflection afin que la
		 * couche System (source de verite reflexion) possede les memes
		 * qualificatifs d'edition que l'ancien systeme ECS. Les valeurs sont
		 * des puissances de 2 combinables via OR bit-a-bit.
		 *
		 * @note Les codes de bits sont IDENTIQUES a NkMetaFlag (NKECS) pour
		 *       permettre un pont 1:1 si necessaire.
		 * @ingroup ReflectionModule
		 */
		enum NkReflectMeta : nk_uint64 {
			// -- Aucun --------------------------------------------------
			NK_ReflectMeta_None = 0ULL,

			// -- Visibilite ---------------------------------------------
			NK_ReflectMeta_Visible = 1ULL << 0,
			NK_ReflectMeta_Hide_Editor = 1ULL << 1,
			NK_ReflectMeta_Read_Only = 1ULL << 2,
			NK_ReflectMeta_Advanced = 1ULL << 3,

			// -- Serialisation ------------------------------------------
			NK_ReflectMeta_Serialize = 1ULL << 4,
			NK_ReflectMeta_Transient = 1ULL << 5, // = NK_MetaFlag_No_Serialize
			NK_ReflectMeta_Serialize_Def = 1ULL << 6,

			// -- Edition ------------------------------------------------
			NK_ReflectMeta_Edit_Anywhere = 1ULL << 8,
			NK_ReflectMeta_Edit_Defaults = 1ULL << 9,
			NK_ReflectMeta_Edit_Fixed_Size = 1ULL << 10,
			NK_ReflectMeta_No_Edit = 1ULL << 11,

			// -- Blueprint / Scripting ----------------------------------
			NK_ReflectMeta_Bp_Read_Write = 1ULL << 16,
			NK_ReflectMeta_Bp_Read_Only = 1ULL << 17,
			NK_ReflectMeta_Bp_Callable = 1ULL << 18,
			NK_ReflectMeta_Bp_Pure = 1ULL << 19,

			// -- Reseau -------------------------------------------------
			NK_ReflectMeta_Replicated = 1ULL << 24,
			NK_ReflectMeta_Rep_Notify = 1ULL << 25,
			NK_ReflectMeta_Rep_Skip_Owner = 1ULL << 26,

			// -- UI / Affichage -----------------------------------------
			NK_ReflectMeta_Range = 1ULL << 32,
			NK_ReflectMeta_Password = 1ULL << 33,
			NK_ReflectMeta_Multiline = 1ULL << 34,
			NK_ReflectMeta_Color_Picker = 1ULL << 35,

			// -- Utilitaires --------------------------------------------
			NK_ReflectMeta_Instanced = 1ULL << 40,
			NK_ReflectMeta_Duplicate = 1ULL << 42,
			NK_ReflectMeta_Never_Dup = 1ULL << 43,

			// -- Reserve utilisateur ------------------------------------
			NK_ReflectMeta_User_0 = 1ULL << 56,
			NK_ReflectMeta_User_1 = 1ULL << 57,
			NK_ReflectMeta_User_2 = 1ULL << 58,
			NK_ReflectMeta_User_3 = 1ULL << 59,
			NK_ReflectMeta_User_4 = 1ULL << 60,
			NK_ReflectMeta_User_5 = 1ULL << 61,
			NK_ReflectMeta_User_6 = 1ULL << 62,
			NK_ReflectMeta_User_7 = 1ULL << 63,
		};

		// =================================================================
		// STRUCTURE : NkEditMeta (metadonnees d'edition d'une propriete)
		// =================================================================
		/**
		 * @struct NkEditMeta
		 * @brief Bloc optionnel de metadonnees d'edition attache a une
		 *        NkProperty (range slider, tooltip, categorie d'inspecteur).
		 *
		 * Tous les champs sont a duree de vie statique (literaux) ou par
		 * valeur (range). Permet a l'inspecteur de generer le bon widget.
		 * @ingroup ReflectionModule
		 */
		struct NkEditMeta {
				nk_float32 rangeMin = 0.0f;		   ///< Borne min (slider) si NK_ReflectMeta_Range
				nk_float32 rangeMax = 0.0f;		   ///< Borne max (slider) si NK_ReflectMeta_Range
				const nk_char *tooltip = nullptr;  ///< Texte d'aide au survol
				const nk_char *category = nullptr; ///< Categorie / regroupement UI
				const nk_char *display = nullptr;  ///< Nom lisible (optionnel)
		};

	} // namespace reflection

} // namespace nkentseu

#endif // NK_REFLECTION_NKREFLECTMETA_H

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================
