/**
 * @file NkReflectMeta.h
 * @brief NkReflectMeta, les drapeaux d'édition sur 64 bits d'une propriété (visibilité, édition, plage, aide,
 *        catégorie, sérialisation, Blueprint, réseau) et le bloc NkEditMeta qui les accompagne.
 * @details MODULE   : NKReflection
 *          VERSION  : 1.0.0
 *
 *            Metadonnees d'edition pour les proprietes reflechies (Phase 3). Porte
 *            l'enumeration de flags 64 bits (issue de NKECS/Reflect::NkMetaFlag) dans
 *            NKReflection, source de verite unique de la reflexion. Ces flags pilotent
 *            l'inspecteur de l'editeur (visibilite, edition, range, tooltip, categorie,
 *            serialisation, blueprint, reseau...).
 *
 *            Zéro STL : aucune dépendance à std::, types primitifs de NKCore.
 * @ingroup ReflectionModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef NK_REFLECTION_NKREFLECTMETA_H
#define NK_REFLECTION_NKREFLECTMETA_H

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
			NK_ReflectMeta_None = 0ULL, ///< aucun qualificatif

			// -- Visibilité ---------------------------------------------
			NK_ReflectMeta_Visible = 1ULL << 0,		///< visible dans l'éditeur
			NK_ReflectMeta_Hide_Editor = 1ULL << 1, ///< cachée dans l'éditeur
			NK_ReflectMeta_Read_Only = 1ULL << 2,	///< affichée mais non modifiable
			NK_ReflectMeta_Advanced = 1ULL << 3,	///< rangée dans la section avancée

			// -- Sérialisation ------------------------------------------
			NK_ReflectMeta_Serialize = 1ULL << 4,	  ///< enregistrée avec l'objet
			NK_ReflectMeta_Transient = 1ULL << 5,	  ///< jamais enregistrée (= NK_MetaFlag_No_Serialize)
			NK_ReflectMeta_Serialize_Def = 1ULL << 6, ///< enregistrée même quand elle vaut sa valeur par défaut

			// -- Édition ------------------------------------------------
			NK_ReflectMeta_Edit_Anywhere = 1ULL << 8,	 ///< modifiable sur le modèle comme sur l'instance
			NK_ReflectMeta_Edit_Defaults = 1ULL << 9,	 ///< modifiable seulement sur les valeurs par défaut
			NK_ReflectMeta_Edit_Fixed_Size = 1ULL << 10, ///< conteneur modifiable sans changer sa taille
			NK_ReflectMeta_No_Edit = 1ULL << 11,		 ///< jamais modifiable dans l'éditeur

			// -- Blueprint / scripts ------------------------------------
			NK_ReflectMeta_Bp_Read_Write = 1ULL << 16, ///< lue et écrite par les scripts
			NK_ReflectMeta_Bp_Read_Only = 1ULL << 17,  ///< lue seulement par les scripts
			NK_ReflectMeta_Bp_Callable = 1ULL << 18,   ///< fonction appelable depuis les scripts
			NK_ReflectMeta_Bp_Pure = 1ULL << 19,	   ///< fonction pure (sans effet de bord) pour les scripts

			// -- Réseau -------------------------------------------------
			NK_ReflectMeta_Replicated = 1ULL << 24,		///< répliquée sur le réseau
			NK_ReflectMeta_Rep_Notify = 1ULL << 25,		///< répliquée, avec un rappel à la réception
			NK_ReflectMeta_Rep_Skip_Owner = 1ULL << 26, ///< répliquée sauf vers le propriétaire

			// -- Interface / affichage ----------------------------------
			NK_ReflectMeta_Range = 1ULL << 32,		  ///< bornée par un minimum et un maximum
			NK_ReflectMeta_Password = 1ULL << 33,	  ///< texte masqué à la saisie
			NK_ReflectMeta_Multiline = 1ULL << 34,	  ///< texte sur plusieurs lignes
			NK_ReflectMeta_Color_Picker = 1ULL << 35, ///< éditée par un sélecteur de couleur

			// -- Utilitaires --------------------------------------------
			NK_ReflectMeta_Instanced = 1ULL << 40, ///< sous-objet propre à chaque instance
			NK_ReflectMeta_Duplicate = 1ULL << 42, ///< copiée quand l'objet est dupliqué
			NK_ReflectMeta_Never_Dup = 1ULL << 43, ///< jamais copiée quand l'objet est dupliqué

			// -- Réservé à l'utilisateur ------------------------------
			NK_ReflectMeta_User_0 = 1ULL << 56, ///< bit libre pour l'utilisateur (0)
			NK_ReflectMeta_User_1 = 1ULL << 57, ///< bit libre pour l'utilisateur (1)
			NK_ReflectMeta_User_2 = 1ULL << 58, ///< bit libre pour l'utilisateur (2)
			NK_ReflectMeta_User_3 = 1ULL << 59, ///< bit libre pour l'utilisateur (3)
			NK_ReflectMeta_User_4 = 1ULL << 60, ///< bit libre pour l'utilisateur (4)
			NK_ReflectMeta_User_5 = 1ULL << 61, ///< bit libre pour l'utilisateur (5)
			NK_ReflectMeta_User_6 = 1ULL << 62, ///< bit libre pour l'utilisateur (6)
			NK_ReflectMeta_User_7 = 1ULL << 63, ///< bit libre pour l'utilisateur (7)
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
