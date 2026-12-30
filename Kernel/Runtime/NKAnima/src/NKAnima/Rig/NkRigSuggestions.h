/**
 * @file NkRigSuggestions.h
 * @brief Les conseils du rig : placement des repères, noms des os, poids de peau et étape suivante, chacun avec son
 *        action annulable.
 * @details LES CONSEILS DU RIG : ce qu'un assistant (l'IA de l'editeur, ou un humain
 *            qui relit) proposerait de corriger dans un document de rig -- PLACEMENT des
 *            reperes, NOMMAGE des os, POIDS, et l'ETAPE suivante du rig automatique.
 *            Chaque conseil porte son ACTION ; l'appliquer est UNE operation annulable du
 *            document (NkRigApplySuggestion).
 *
 *          Caracteristiques :
 *            - Placement : paires .L / .R qui ne sont plus symetriques (le repere
 *              deplace a la main fait reference), reperes INTERIEURS sortis du volume
 *              (le centre des sommets voisins, s'il est dedans).
 *            - Nommage : un squelette IMPORTE (CesiumMan : « Skeleton_arm_joint_L__2_ »)
 *              reconnu par sa STRUCTURE (colonne, bras, jambes) et renomme selon le
 *              gabarit humanoide (hips, spine, chest, neck, head, shoulder.L,
 *              upperarm.L...) -- ce qui donne ensuite ses CONTROLES IK a un rig importe ;
 *              un os hors du milieu sans cote dans son nom ; un os de cote sans miroir.
 *            - Poids : sommes fausses, trop d'influences, sommets sans poids.
 *            - Etapes : detecter les reperes, construire le rig, creer les controles.
 *            - DETERMINISTE et sans modele : c'est la base que l'IA lit (son outil
 *              « rig_suggestions ») et que l'interface montre telle quelle.
 *
 *          Algorithmes implementes :
 *            - Reconnaissance de la structure d'un squelette : la colonne est le chemin
 *              de la racine a la feuille centrale la plus haute ; les bras partent de la
 *              colonne vers les cotes, les jambes partent vers le bas.
 * @ingroup NKAnima
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKANIMA_NKRIGSUGGESTIONS_H__
#define __NKENTSEU_NKANIMA_NKRIGSUGGESTIONS_H__

#include "NKAnima/Rig/NkRigDocument.h"

namespace nkentseu {
	namespace anim {

		/**
		 * @brief La famille d'un conseil (ce qu'il corrige).
		 */
		enum class NkRigSuggestionKind : uint8 {
			NK_RigSuggestionKind_Placement = 0, ///< les reperes du rig automatique
			NK_RigSuggestionKind_Naming,		///< les noms des os
			NK_RigSuggestionKind_Weights,		///< les poids de peau
			NK_RigSuggestionKind_Step,			///< l'etape suivante (detecter, construire, controles)
			NK_RigSuggestionKind_Count ///< Nombre de genres de conseil ; ce n'en est pas un.
		};
		/**
		 * @brief Le nom court d'une famille de conseils, pour l'interface et l'IA.
		 * @param k La famille.
		 * @return « placement », « nommage », « poids » ou « etape » ; « ? » hors de l'énumération. Chaîne statique, à
		 * ne pas libérer.
		 */
		const char *NkRigSuggestionKindName(NkRigSuggestionKind k);

		/**
		 * @brief Ce que fait un conseil quand on l'applique.
		 */
		enum class NkRigActionKind : uint8 {
			NK_RigActionKind_Move_Landmarks = 0, ///< `ids` vers `positions`
			NK_RigActionKind_Rename_Bones,		 ///< `bones` recoivent `names`
			NK_RigActionKind_Symmetrize_Bone,	 ///< le miroir de `bones[0]`
			NK_RigActionKind_Detect_Landmarks,	 ///< avec `rigTemplate`
			NK_RigActionKind_Build_Rig,			 ///< avec `rigTemplate`, poids automatiques
			NK_RigActionKind_Auto_Weights,		 ///< avec `method`
			NK_RigActionKind_Normalize_Weights, ///< Ramène la somme des poids de chaque sommet à 1.
			NK_RigActionKind_Limit_Weights,		///< 4 influences
			NK_RigActionKind_Generate_Controls, ///< les controles du gabarit `rigTemplate`
			NK_RigActionKind_Count ///< Nombre de genres d'action ; ce n'en est pas un.
		};

		/**
		 * @brief L'action d'un conseil : ce que NkRigApplySuggestion fait sur le document.
		 * Seuls les champs que cite la famille `kind` sont lus (voir NkRigActionKind).
		 * @ingroup NKAnima
		 */
		struct NkRigAction {
				NkRigActionKind kind = NkRigActionKind::NK_RigActionKind_Normalize_Weights; ///< Ce que fait l'action.
				NkVector<NkString> ids; ///< Identifiants des repères visés.
				NkVector<math::NkVec3f> positions; ///< Positions à donner aux repères.
				NkVector<int32> bones; ///< Indices des os visés.
				NkVector<NkString> names; ///< Noms à donner aux os.
				/// @brief Gabarit du rig, pour les actions qui en ont besoin.
				NkRigTemplate rigTemplate = NkRigTemplate::NK_RigTemplate_Humanoid;
				/// @brief Méthode des poids automatiques.
				NkAutoWeightMethod method = NkAutoWeightMethod::NK_AutoWeightMethod_Heat;
		};

		/**
		 * @brief UN CONSEIL.
		 */
		struct NkRigSuggestion {
				NkRigSuggestionKind kind = NkRigSuggestionKind::NK_RigSuggestionKind_Step; ///< Genre du conseil.
				/// @brief La cle STABLE du conseil (« placement:coude », « nommage:gabarit ») :
				/// l'interface et l'IA s'y referent d'une image a l'autre.
				NkString key;
				NkString title;	 ///< une phrase : ce qui est propose
				NkString detail; ///< pourquoi, et ce qui changera (quelques lignes)
				/// @brief 0..1 : la confiance (1 = sur ; un renommage par la structure, moins).
				float32 confidence = 1.f;
				NkRigAction action; ///< Ce que le conseil fait quand on l'applique.
		};

		/**
		 * @brief Les réglages de la recherche de conseils.
		 * @ingroup NKAnima
		 */
		struct NkRigSuggestOptions {
				/// @brief Le repere de l'OBJET (du repos a l'espace affiche) : la structure se lit
				/// Y en haut, et CesiumMan est rigge couche. Identite le plus souvent.
				math::NkMat4f object = math::NkMat4f::Identity();
				/// @brief Ecart de symetrie d'une paire de reperes, en part de la hauteur.
				float32 symmetryTolerance = 0.01f;
		};

		/**
		 * @brief Les conseils du document, du plus utile au moins utile.
		 * Déterministe et sans modèle : la même entrée donne la même liste.
		 * @param doc Le document de rig lu (non modifié).
		 * @param opt Le repère de l'objet et la tolérance de symétrie.
		 * @param out Reçoit les conseils, ajoutés à la suite de son contenu.
		 * @ingroup NKAnima
		 */
		void NkRigSuggest(const NkRigDocument &doc, const NkRigSuggestOptions &opt, NkVector<NkRigSuggestion> &out);

		/**
		 * @brief Applique un conseil : une seule opération du document, donc un seul Ctrl+Z.
		 * @param doc Le document modifié.
		 * @param s Le conseil, tel que NkRigSuggest l'a rendu.
		 * @param effect Optionnel (nullptr) : reçoit ce qui a changé, en une phrase.
		 * @return false si rien n'a pu être fait ; l'historique n'en garde alors aucune trace.
		 * @ingroup NKAnima
		 */
		bool NkRigApplySuggestion(NkRigDocument &doc, const NkRigSuggestion &s, NkString *effect = nullptr);

		/**
		 * @brief La structure d'un squelette humanoïde, lue dans ses positions : pour chaque os, le nom du gabarit («
		 *        upperarm.L »), vide s'il n'a pas de rôle reconnu.
		 * La colonne est le chemin de la racine à la feuille centrale la plus haute ; les bras partent de la colonne
		 * vers les côtés, les jambes vers le bas.
		 * @param a L'armature lue.
		 * @param object Le repère de l'objet (du repos à l'espace affiché) : la structure se lit Y en haut.
		 * @param names Reçoit un nom par os, dans l'ordre des os de `a`.
		 * @return Le nombre d'os nommés ; 0 si la structure n'est pas humanoïde.
		 * @ingroup NKAnima
		 */
		uint32 NkRigGuessHumanoidNames(const NkArmature &a, const math::NkMat4f &object, NkVector<NkString> &names);

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKRIGSUGGESTIONS_H__
