/**
 * @file NkFaceHandles.h
 * @brief LES POIGNEES DU VISAGE : DES POINTS DE PEAU QUI PILOTENT LEUR ZONE (26/12/2026, lot 1)
 * @details Rodolf (26/12/2026, deux videos de reference) : pas de banque d'expressions a choisir ; des POIGNEES posees sur
 *          la peau qu'on deplace, et chaque poignee deforme sa zone (sourcils, paupieres, joues, nez, coins des levres,
 *          levres, machoire, langue). VISAGE_RIG_ET_CAPTURE.md, etape 1.
 *
 *          CE QUE FAIT CE FICHIER (sans interface, sans GPU) :
 *            - une TABLE de poignees ecrite avec les noms des 52 formes standard (ARKit, celles d'Anny que NKAvatar
 *              exporte) : chaque poignee a ses MOTEURS (les formes de sa zone, une forme n'appartient qu'a une poignee) ;
 *            - l'ANCRE de chaque poignee : le sommet que ses formes primaires deplacent le plus, avec trois contraintes
 *              lues sur le visage lui-meme (au milieu ; sous une autre ancre ; au-dessus d'une autre ancre) : la machoire
 *              au menton et pas sur la levre, le nez sur l'aile du nez et pas au sourcil. Aucun indice de sommet ecrit en
 *              dur : la meme table vaut pour tout personnage qui porte ces formes ;
 *            - sa ZONE : les sommets que ses moteurs touchent (deplacement non nul) ;
 *            - la RESOLUTION d'un glisser : les poids (bornes du curseur de chaque forme) dont la somme des deplacements de
 *              l'ancre, VUS A L'ECRAN (projetes sur le plan perpendiculaire a la visee), egale le deplacement voulu.
 *              Moindres carres par descente par coordonnees, rappel faible vers les poids du debut du geste : le point suit
 *              la souris, et tirer le coin des levres vers le haut monte le sourire de ce cote.
 *
 *          LA PORTE DU LOT 2 (le vrai rig, sans limite de banque) : une poignee = une ancre + des moteurs lineaires dont
 *          on connait le deplacement a l'ancre. Un moteur « forme » aujourd'hui ; demain un os du visage ou une zone de
 *          peau ponderee, avec le meme contrat (son deplacement a l'ancre, et sa zone) : l'interface et le banc ne
 *          changent pas.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKANIMA_NKFACEHANDLES_H__
#define __NKENTSEU_NKANIMA_NKFACEHANDLES_H__

#include "NKAnima/Morph/NkShapeKeys.h"

namespace nkentseu {
	namespace anim {

		// (27/12/2026, lot 2) 6 -> 8 : la table garde ses moteurs, le rig ajoute ses deux moteurs libres
		// (« face.<id>.u / .v », NkFaceRig.h), et la levre basse prend mouthClose.
		// constexpr uint32 kNkFaceHandleMaxMotors = 6u;
		/// @brief Nombre maximal de moteurs (formes) par poignée : 8 depuis le 27/12/2026 (6 avant), pour les deux
		///        moteurs libres du rig.
		constexpr uint32 kNkFaceHandleMaxMotors = 8u;

		/// @brief Une ligne de la table (donnee constante, NkFaceHandles.cpp).
		struct NkFaceHandleDef {
				const char *id;								///< nom stable (anglais), pour les bancs et les outils
				const char *label;							///< ce que l'interface affiche
				const char *shapes[kNkFaceHandleMaxMotors]; ///< les moteurs, nullptr apres le dernier
				uint8 primary;								///< les `primary` premiers font l'ancre (0 : tous)
				bool central;								///< l'ancre sur le plan du milieu du visage
				const char *below; ///< l'ancre SOUS celle de cette poignee (y plus petit de `belowMargin`)
				float32 belowMargin; ///< Écart vertical minimal avec l'ancre désignée par below.
				const char *above; ///< l'ancre AU-DESSUS de celle-ci
				float32 aboveMargin; ///< Écart vertical minimal avec l'ancre désignée par above.
				const char *showWhen; ///< la poignee ne se montre que si cette forme depasse `showAbove` (la langue)
				float32 showAbove; ///< Seuil de la forme showWhen au-dessus duquel la poignée se montre.
				/// @brief (27/12/2026, lot 2) La BORNE d'un moteur par la valeur d'une autre forme : `cap` ne depasse
				///        pas la
				/// valeur de `capBy` (mouthClose ne ferme que ce que jawOpen ouvre). nullptr : aucune.
				const char *cap;
				const char *capBy; ///< La forme qui borne cap ; nullptr : aucune.
		};

		/// @brief Une poignee construite sur un jeu de formes.
		struct NkFaceHandle {
				uint32 def = 0u; ///< sa ligne dans la table
				const char *id = ""; ///< Nom stable de la poignée.
				const char *label = ""; ///< Ce que l'interface affiche.
				int32 shapes[kNkFaceHandleMaxMotors] = {}; ///< Indices des formes motrices dans le jeu de formes.
				uint32 shapeCount = 0u; ///< Nombre de moteurs valides dans shapes.
				uint32 anchor = 0u; ///< le sommet de peau qui porte la poignee
				/// @brief Le deplacement de chaque moteur a l'ancre, au REPOS (forme a 1, base a 0).
				math::NkVec3f deltas[kNkFaceHandleMaxMotors] = {};
				/// @brief Le sommet ou `deltas` a ete mesure (l'ancre ; un autre sous la contre-epreuve).
				uint32 deltaVertex = 0u;
				int32 side = 0;		 ///< 0 milieu, 1 gauche (du personnage), 2 droite
				int32 showWhen = -1; ///< la forme qui la montre (-1 : toujours)
				float32 showAbove = 0.f; ///< Seuil de la forme showWhen au-dessus duquel la poignée se montre.
				/// @brief (27/12/2026, lot 2) 1 : un moteur LIBRE du rig (« face.<id>.u / .v ») ; le glisser le resout
				///        APRES
				/// les formes standard, sur ce qu'elles n'ont pas su faire.
				uint8 freeMotor[kNkFaceHandleMaxMotors] = {};
				/// @brief La forme dont la valeur borne ce moteur (-1 : aucune).
				int32 capBy[kNkFaceHandleMaxMotors] = {-1, -1, -1, -1, -1, -1, -1, -1};
		};

		/// @brief Les mutations de la contre-epreuve (bancs seulement ; 0 = le produit).
		enum NkFaceHandleMutation : uint32 {
			/// @brief Le coin gauche des levres BRANCHE sur la zone du sourcil gauche : son ancre reste au coin, ses
			///        moteurs
			/// et leurs deplacements sont ceux du sourcil.
			NK_FaceHandleMutation_Wrong_Zone = 1u
		};

		/// @brief Les poignées du visage construites sur un jeu de formes : une poignée par zone, posée sur la peau.
		class NkFaceHandleSet {
			public:
				/// @brief Construit les poignees depuis les NOMS des formes ; rend leur nombre (0 : aucune forme du
				///        visage).
				uint32 Build(const NkShapeKeySet &shapes, uint32 mutation = 0u);
				/// @brief Retire toutes les poignées.
				void Clear();

				/// @brief Nombre de poignées construites.
				/// @return Le nombre de poignées.
				uint32 Count() const {
					return (uint32)mHandles.Size();
				}

				/// @brief Une poignée par son rang.
				/// @param h Rang, inférieur à Count() ; non vérifié.
				/// @return La poignée.
				const NkFaceHandle &Handle(uint32 h) const {
					return mHandles[h];
				}

				/// @brief L'indice de la poignee `id`, -1 sinon.
				int32 Find(const char *id) const;

				/// @brief L'empreinte du jeu de formes sur lequel les poignees ont ete construites (nombre de formes,
				/// de sommets, noms) : une autre empreinte = reconstruire.
				uint32 Signature() const {
					return mSignature;
				}

				/// @brief Calcule l'empreinte d'un jeu de formes (nombre de formes, de sommets, noms).
				/// @param shapes Jeu de formes.
				/// @return L'empreinte, à comparer à Signature().
				static uint32 SignatureOf(const NkShapeKeySet &shapes);
				/// @brief A reconstruire : une autre empreinte, ou une forme resculptee (le deplacement d'un moteur a
				///        son
				/// sommet de mesure n'est plus celui qu'on a garde, au bit).
				bool Stale(const NkShapeKeySet &shapes) const;
				/// @brief Le sommet `v` est-il dans la zone de la poignee `h` (un de ses moteurs le deplace) ?
				bool InZone(uint32 h, uint32 v) const;
				/// @brief La poignee se montre-t-elle avec ces valeurs de formes (la langue : bouche ouverte) ?
				bool Shown(uint32 h, const NkShapeKeySet &shapes) const;

				/// @brief LA RESOLUTION. `motors[j]` : le deplacement de l'ancre A L'ECRAN pour le moteur j a 1 ;
				///        `target` :
				/// le deplacement voulu de l'ancre (depuis le neutre) ; `viewAxis` : la visee (normee), l'ecart se
				/// mesure dans le plan qui lui est perpendiculaire ; `start` : les poids du debut du geste (le rappel)
				/// ; `lo`, `hi` : les bornes. Ecrit `n` poids dans `out`.
				static void Solve(const math::NkVec3f *motors, uint32 n, const math::NkVec3f &target,
								  const math::NkVec3f &viewAxis, const float32 *start, const float32 *lo,
								  const float32 *hi, float32 *out);

				/// @brief La table (pour l'interface et les bancs) : `n` lignes.
				static const NkFaceHandleDef *Table(uint32 &n);

			private:
				NkVector<NkFaceHandle> mHandles;
				/// Les zones : un bit par sommet et par poignee (ligne de `mZoneWords` mots).
				NkVector<uint32> mZones;
				uint32 mZoneWords = 0u;
				uint32 mSignature = 0u;
		};

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKFACEHANDLES_H__
