// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Kernel/Runtime/NKGeometry/src/NKGeometry/NkGeoParametres.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//
// =============================================================================
//  LES PARAMETRES VERSIONNES (NKGeometry, 25/11/2026, NKCharacter Studio : le visage)
// =============================================================================
//  Rodolf (25/11) : « faire n'importe quel type de tete et de visage, realiste comme stylise ». Un PARAMETRE est un
//  curseur interpretable (nez_largeur, machoire_angle...) ; il ne deplace rien lui-meme : il pilote des CIBLES dans une
//  SOURCE (A : nos zones ; B : les formes de MakeHuman ; C : FLAME...). La meme valeur pilote donc la meme intention
//  dans chaque source, et le test des sources compare des methodes, pas des curseurs.
//
//  POURQUOI UN TYPE NEUF (regle du coordinateur : NKGeometry ne double rien). Les pilotes de NKAnima (NkShapeKeys) sont
//  des rampes depuis la rotation d'un os ; NkAvatarDetails (NKCraft) lit les curseurs de MakeHuman et ne sait rien
//  d'une autre source ; rien n'existait pour un parametre a plage, defaut, categorie et plusieurs sources, ecrit dans
//  un fichier versionne et independant de l'editeur (cahier des charges § 5.5).
//
//  LE FICHIER (.nkparams, texte) :
//    nkparams 1
//    param <id> <categorie> <min> <max> <defaut> [symetrie]
//      pilote <source> <cible> <k1>[,<k2>,<k3>] [neg <k1>[,<k2>,<k3>]]
//  `pilote` s'attache au dernier `param`. Pour une valeur v, chaque sortie vaut (v - defaut) * k (k de `neg` si
//  v < defaut et si `neg` est donne) : le defaut est le NEUTRE, il ne pilote rien ; la source ajoute son propre neutre
//  (une macro d'age de MakeHuman repart de 25 ans). Deux parametres qui pilotent la meme cible de la meme source s'ADDITIONNENT (une seule commande,
//  dans l'ordre de premiere apparition : le resultat ne depend pas de l'ordre des curseurs). `#` commente.
//  Fonctions PURES, sans la bibliotheque standard, sans fichier : l'appelant lit le texte.
// -----------------------------------------------------------------------------
#pragma once

#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace geometry {

		/// Ce qu'un parametre met en mouvement dans une source.
		struct NkGeoDriver {
				char source = 'B';
				char target[96] = {0}; ///< B : un modificateur ou une macro ; A : `zone:operateur`
				float32 kPos[3] = {1.f, 0.f, 0.f};
				float32 kNeg[3] = {1.f, 0.f, 0.f};
				uint32 outputCount = 1u; ///< 1 a 3 sorties
		};

		/// Un parametre : un curseur borne, avec son defaut et ses pilotes.
		struct NkGeoParameter {
				char id[48] = {0};
				char category[24] = {0};
				float32 minValue = -1.f, maxValue = 1.f, defaultValue = 0.f;
				bool symmetric = false;
				NkVector<NkGeoDriver> drivers;
		};

		/// Les definitions (un fichier .nkparams).
		struct NkGeoDefinitions {
				uint32 version = 0u;
				NkVector<NkGeoParameter> params;
		};

		/// Une commande pour une source : la cible et ses valeurs (sommes des pilotes).
		struct NkGeoCommand {
				char source = 'B';
				char target[96] = {0};
				float32 v[3] = {0.f, 0.f, 0.f};
				uint32 valueCount = 1u;
		};

		/// Lit un .nkparams (texte en memoire). Faux, avec le motif, sur une ligne inconnue ou mal formee.
		bool NkGeoReadDefinitions(const char *text, usize n, NkGeoDefinitions &d, char *reason, uint32 cap);

		/// L'indice du parametre `id`, -1 s'il n'existe pas.
		int32 NkGeoParameterIndex(const NkGeoDefinitions &d, const char *id);

		/// Les commandes d'une source pour des valeurs (une par parametre, dans l'ordre des definitions). Une valeur hors
		/// de [min, max] est ramenee (comptee dans `ramenees`). `couper` (contre-epreuve, nullptr sinon) : le parametre de
		/// cet id est laisse a son defaut. Une valeur egale au defaut ne pilote rien.
		void NkGeoEvaluate(const NkGeoDefinitions &d, const float32 *values, char source, NkVector<NkGeoCommand> &out,
						  uint32 &clamped, const char *disable = nullptr);

	} // namespace geometry
} // namespace nkentseu
