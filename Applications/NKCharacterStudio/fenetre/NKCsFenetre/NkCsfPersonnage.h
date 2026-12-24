// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Applications/NKCharacterStudio/fenetre/NKCsFenetre/NkCsfPersonnage.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//
// =============================================================================
//  LE PERSONNAGE DE LA FENETRE DU STUDIO (24/12/2026, nkavatar-createur-1)
// =============================================================================
//  Rodolf a lance NKCharacterStudio.exe le 24/12 : une ligne de commande seule. Le coeur d'un createur de personnages,
//  c'est un personnage qu'on voit et des reglages qu'on bouge en direct. Ce fichier est le MODELE de la fenetre :
//    - un .nkchar (NKGeometry, NkGeoNkchar.h : la source, les definitions, la base, les valeurs) ;
//    - ses definitions .nkparams (NkGeoParametres.h : un curseur par parametre, sa plage, son defaut, ses pilotes) ;
//    - la SOURCE B (MakeHuman, donnees CC0 lues par NOTRE lecteur, NkSourceMakeHuman.h) chargee UNE fois, ses cibles
//      gardees en memoire : chaque changement de curseur reconstruit la forme en quelques millisecondes.
//  LA MEME TRADUCTION QUE `--visage` (NkCsVisage.cpp) : les valeurs donnent des commandes (NkGeoEvaluate) ; une macro
//  (age, genre, poids, muscle, taille, proportions, poitrine, fermete, ascendances) repart de son neutre et recoit la
//  somme de ses commandes ; tout autre pilote devient une cible (`cible <nom> <valeur>`), limite 4.
//  CE QUE LA VUE MONTRE : la FORME GLOBALE de la source B (NkAvMhConstruire), le corps (groupe body de hm08) en metres,
//  les pieds a y = 0. Les passes fines de `--source-mh` (paupieres qui suivent le globe, contact et fente des levres,
//  plis des origines : quelques millimetres) ne sont pas rejouees a chaque image ; elles le sont a l'export par
//  `NKCharacterStudio --visage <f.nkchar> <sortie.obj>`, qui lit le meme .nkchar.
//  Contre-epreuve : NK_CS_FENETRE_COUPER=<id> debranche ce curseur (sa valeur bouge, la forme non).
// -----------------------------------------------------------------------------
#pragma once

#include "NKCharacterStudio/Sources/NkSourceMakeHuman.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"
#include "NKGeometry/NkGeoNkchar.h"
#include "NKGeometry/NkGeoParametres.h"
#include "NKMath/NKMath.h"

namespace nkentseu {
	namespace studio {

		/// Le maillage affiche : sommets du corps (metres), normales, triangles.
		struct NkCsfMaillage {
			NkVector<math::NkVec3f> p;
			NkVector<math::NkVec3f> n;
			NkVector<uint32> tri;
			uint64 empreinte = 0u; ///< FNV-1a 64 des positions (NkAvMhEmpreinte)
			math::NkVec3f bmin, bmax;
			/// (24/12) les mesures affichees : la taille (des pieds au sommet) et le volume (somme des tetraedres signes
			/// centre-triangle ; le corps a de petites ouvertures, aux yeux : une estimation). Masse = volume x 980 kg/m3,
			/// la densite moyenne du corps humain qu'utilise aussi Anny (anthropometry.py, Apache 2.0, idee seulement).
			float32 taille = 0.f;  ///< metres
			float32 volume = 0.f;  ///< metres cubes
		};

		class NkCsfPersonnage {
			public:
				/// Le .nkchar livre avec le studio (relatif a la racine Nkentseu\, d'ou l'application se lance).
				static constexpr const char *kDefaut = "Applications/NKCharacterStudio/donnees/personnage_defaut.nkchar";

				/// Ouvre un .nkchar : ses definitions, la base de la source B (chargee si elle change), les valeurs.
				bool Ouvrir(const char *chemin, char *pq, uint32 cap);
				/// Ecrit le .nkchar (valeurs differentes du defaut seulement ; le reste tel qu'ouvert).
				bool Enregistrer(const char *chemin, char *pq, uint32 cap);
				/// Reconstruit le maillage depuis les valeurs.
				bool Construire(char *pq, uint32 cap);
				/// Toutes les valeurs a leur defaut.
				void Reinitialiser();
				/// Ecrit le maillage courant en .obj (instrument des bancs).
				bool EcrireObj(const char *chemin) const;

				uint32 NbParametres() const { return (uint32)defs.params.Size(); }

				geometry::NkGeoCharacter perso;
				geometry::NkGeoDefinitions defs;
				NkVector<float32> valeurs; ///< une par parametre, dans l'ordre des definitions
				NkString chemin;		   ///< le fichier ouvert (vide : aucun)
				NkCsfMaillage maillage;
				uint32 version = 0u;	   ///< +1 a chaque reconstruction reussie
				bool pret = false;		   ///< donnees et definitions chargees
				uint32 ramenees = 0u;
				avatar::NkAvMhBilan bilan;
				float32 dureeMs = 0.f; ///< la derniere reconstruction

			private:
				avatar::NkAvMhDonnees mDonnees;
				char mBase[260] = {0}; ///< la base chargee dans mDonnees
				NkVector<uint32> mTri;   ///< les triangles du corps (indices dans d.corps), calcules au chargement
		};

	} // namespace studio
} // namespace nkentseu
