/**
 * @file NkGeoParameters.h
 * @brief LES PARAMETRES VERSIONNES (NKGeometry, 25/11/2026, NKCharacter Studio : le visage)
 * @details Rodolf (25/11) : « faire n'importe quel type de tete et de visage, realiste comme stylise ». Un PARAMETRE est un
 *          curseur interpretable (nez_largeur, machoire_angle...) ; il ne deplace rien lui-meme : il pilote des CIBLES dans une
 *          SOURCE (A : nos zones ; B : les formes de MakeHuman ; C : FLAME...). La meme valeur pilote donc la meme intention
 *          dans chaque source, et le test des sources compare des methodes, pas des curseurs.
 *
 *          POURQUOI UN TYPE NEUF (regle du coordinateur : NKGeometry ne double rien). Les pilotes de NKAnima (NkShapeKeys) sont
 *          des rampes depuis la rotation d'un os ; NkAvatarDetails (NKCraft) lit les curseurs de MakeHuman et ne sait rien
 *          d'une autre source ; rien n'existait pour un parametre a plage, defaut, categorie et plusieurs sources, ecrit dans
 *          un fichier versionne et independant de l'editeur (cahier des charges § 5.5).
 *
 *          LE FICHIER (.nkparams, texte) :
 *            nkparams 1
 *            param <id> <categorie> <min> <max> <defaut> [symetrie]
 *              pilote <source> <cible> <k1>[,<k2>,<k3>] [neg <k1>[,<k2>,<k3>]]
 *          `pilote` s'attache au dernier `param`. Pour une valeur v, chaque sortie vaut (v - defaut) * k (k de `neg` si
 *          v < defaut et si `neg` est donne) : le defaut est le NEUTRE, il ne pilote rien ; la source ajoute son propre neutre
 *          (une macro d'age de MakeHuman repart de 25 ans). Deux parametres qui pilotent la meme cible de la meme source
 *          s'ADDITIONNENT (une seule commande, dans l'ordre de premiere apparition : le resultat ne depend pas de l'ordre des
 *          curseurs). `#` commente. Fonctions PURES, sans la bibliotheque standard, sans fichier : l'appelant lit le texte.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace geometry {

		/**
		 * @brief Ce qu'un parametre met en mouvement dans une source : une ligne « pilote » du .nkparams.
		 * @ingroup NKGeometry
		 */
		struct NkGeoDriver {
				char source = 'B'; ///< source visée : 'A', 'B' ou 'C'
				char target[96] = {0}; ///< B : un modificateur ou une macro ; A : `zone:operateur`
				/// @brief coefficients des sorties quand la valeur du paramètre est positive ou nulle
				float32 kPos[3] = {1.f, 0.f, 0.f};
				/// @brief coefficients des sorties quand la valeur est négative (ceux de kPos si le fichier n'en donne
				///        pas)
				float32 kNeg[3] = {1.f, 0.f, 0.f};
				uint32 outputCount = 1u; ///< 1 a 3 sorties
		};

		/**
		 * @brief Un parametre : un curseur borne, avec son defaut et ses pilotes (une ligne « param » du .nkparams).
		 * @ingroup NKGeometry
		 */
		struct NkGeoParameter {
				char id[48] = {0}; ///< identifiant du paramètre, terminé par zéro (47 caractères au plus)
				char category[24] = {0}; ///< catégorie du paramètre
				float32 minValue = -1.f, maxValue = 1.f, defaultValue = 0.f; ///< bornes du curseur et valeur par défaut
				bool symmetric = false; ///< true si la ligne « param » porte la marque de symétrie
				NkVector<NkGeoDriver> drivers; ///< pilotes du paramètre, dans l'ordre du fichier
		};

		/**
		 * @brief Les definitions d'un fichier .nkparams : sa version et ses parametres, dans l'ordre du fichier.
		 * @ingroup NKGeometry
		 */
		struct NkGeoDefinitions {
				uint32 version = 0u; ///< version du format du fichier
				NkVector<NkGeoParameter> params; ///< paramètres, dans l'ordre du fichier
		};

		/**
		 * @brief Une commande pour une source : la cible et ses valeurs (sommes des pilotes qui la visent).
		 * @ingroup NKGeometry
		 */
		struct NkGeoCommand {
				char source = 'B'; ///< source visée : 'A', 'B' ou 'C'
				char target[96] = {0}; ///< cible dans la source (même forme que NkGeoDriver::target)
				float32 v[3] = {0.f, 0.f, 0.f}; ///< valeurs de la commande ; seules les valueCount premières comptent
				uint32 valueCount = 1u; ///< nombre de valeurs utiles, de 1 à 3
		};

		/**
		 * @brief Lit un .nkparams (texte en memoire). Faux, avec le motif, sur une ligne inconnue ou mal formee.
		 * @param text Le texte du fichier.
		 * @param n Sa longueur, en octets.
		 * @param d Recoit les definitions ; remises a zero avant la lecture.
		 * @param reason Recoit le motif d'un refus (« ligne 3 : ... »), tronque a `cap` octets.
		 * @param cap La capacite de `reason`, 0 final compris.
		 * @return true si tout le fichier est lu ; false sur un en-tete absent, une ligne inconnue, un parametre
		 *         illisible ou en double (ou dont le defaut sort de [min, max]), un pilote illisible.
		 */
		bool NkGeoReadDefinitions(const char *text, usize n, NkGeoDefinitions &d, char *reason, uint32 cap);

		/**
		 * @brief L'indice d'un parametre, par son identifiant.
		 * @param d Les definitions.
		 * @param id L'identifiant cherche.
		 * @return Son indice dans `d.params`, ou -1 s'il n'existe pas.
		 */
		int32 NkGeoParameterIndex(const NkGeoDefinitions &d, const char *id);

		/**
		 * @brief Les commandes d'une source pour des valeurs (une par parametre, dans l'ordre des definitions). Une
		 * valeur hors de [min, max] est ramenee a la borne. Une valeur egale au defaut ne pilote rien ; deux pilotes de
		 * la meme cible s'additionnent dans une seule commande.
		 * @param d Les definitions.
		 * @param values Une valeur par parametre, dans l'ordre de `d.params`.
		 * @param source La source dont on veut les commandes (A, B, C...) ; les pilotes des autres sont ignores.
		 * @param out Recoit les commandes, dans l'ordre de premiere apparition ; videe avant d'etre remplie.
		 * @param clamped Augmente de un par valeur ramenee ; il n'est pas remis a zero (l'appelant l'initialise).
		 * @param disable Contre-epreuve : le parametre de cet identifiant est laisse a son defaut ; nullptr sinon.
		 */
		void NkGeoEvaluate(const NkGeoDefinitions &d, const float32 *values, char source, NkVector<NkGeoCommand> &out,
						   uint32 &clamped, const char *disable = nullptr);

	} // namespace geometry
} // namespace nkentseu
