// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkCsModeleDetail.h
 * @brief (25/12/2026, lot 4, remarques du coordinateur sur la planche modele4) Le detail des cheveux modelises, tire
 * des
 * @details memes meches :
 *           - les nattes en tubes, le long des lignes que --meches ecrit dans <meches>_nattes.txt ; le rayon de chaque
 * section est le 90e centile des distances a la ligne des points de meches de sa tranche (les nattes ne fondent plus en
 *             rideau ni en trainees) ; ces points sont retires du champ de la coque ;
 *           - l'atlas des meches : chaque segment de meche est projete sur le triangle le plus proche de la forme et
 * trace dans ses UV a la couleur de sa meche (sens, frisure et tissage viennent des meches elles-memes). Criteres : H12
 * a H15 de criteres_modelises.json (Tests/agents_14-10/nkavatar_createur), ecrits avant ce code.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#include "NKContainers/Sequential/NkVector.h"
#include "NKCsCreateur/NkCsMaillage.h"
#include "NKCsCreateur/NkCsMeches.h"

namespace nkentseu {
	namespace studio {

		/// Les lignes des nattes : largeur et points de chaque ligne.
		struct NkCsLignesNattes {
				NkVector<float32> largeur;
				NkVector<uint32> debut; ///< premier point de chaque ligne, puis le total
				NkVector<NkCsV3> p;
		};

		/// Lit les lignes de <meches>_nattes.txt (« natte g largeur L pas P ligne M collee C », puis M points) ; les
		/// brins sont sautes. Faux si le fichier manque ou ne contient aucune natte.
		bool NkCsLireLignesNattes(const char *chemin, NkCsLignesNattes &ln);

		/// Les tubes : sommets, normales, directions des cheveux, uv (u dans [0,5 ; 1] : une bande par natte),
		/// triangles (indices dans ces sommets).
		struct NkCsTubes {
				NkVector<NkCsV3> v, n, t;
				NkVector<float32> uv;
				NkVector<uint32> tri;
		};

		/// Le pas des sections des tubes (metres) et leur nombre de cotes.
		constexpr float32 kCsPasTube = 0.016f;
		constexpr uint32 kCsCotesTube = 6u;

		/// Le nombre de triangles des tubes, avant de les faire (pour le budget de la coque).
		uint32 NkCsTrianglesTubes(const NkCsLignesNattes &ln);

		/// (26/12) l'atlas de la coque : u dans [kCsUCoque0 ; kCsUCoque0 + kCsUEtendue], les sommets dedoubles de la
		/// couture du dos a u + kCsUEtendue (bornes a 0,495) ; les tubes des nattes dans [0,5 ; 1].
		constexpr float32 kCsUCoque0 = 0.005f;
		constexpr float32 kCsUEtendue = 0.45f;

		/// Marque (masque[p] = 1) les points de meches a moins de 0,75 largeur d'une ligne, et fait les tubes.
		void NkCsTuberNattes(const NkCsMechesLues &ml, const NkCsLignesNattes &ln, NkVector<uint8> &masque,
							 NkCsTubes &tubes);

		/// L'atlas des meches (A x A, sRGB, rangees de haut en bas : texel (u A, v A)) cuit sur la forme (sommets,
		/// triangles, uv par sommet). Sous les traits : la couleur moyenne des meches assombrie.
		/// (25/12) `dir` (nullptr : non cuite) : la carte des directions des memes traits, une direction par texel dans
		/// le repere de l'objet, codee 128 + 127 d (d.y <= 0 : le sens racine vers pointe des cheveux qui tombent) ;
		/// (128, 128, 128) la ou aucune meche ne passe. (26/12) Sa longueur porte la coherence des meches voisines :
		/// 0,55 + 0,45 c (c = 1 : toutes paralleles ; 0 : en tous sens).
		/// (26/12, seconde coque) `garder` (nullptr : tous) : les points de meches cuits (1) ; `alpha` (nullptr : non
		/// cuite) : la couverture des traits, 1 - exp(-tau), tau = traits du texel x epaisseur moyenne / cote du texel.
		/// (26/12, le voile) `lisserDirections` (vrai : comme avant) : la direction de chaque texel moyennee sur 5 x 5
		/// texels ; faux : chaque texel garde la direction de sa meche (la coherence est mesuree de meme).
		/// (27/12 01h00) la couverture se cuit en aire : tau = somme des (longueur du trait dans le monde x epaisseur
		/// moyenne) / aire d'un texel dans le monde ; `couvertureTexel` (vrai : la contre-epreuve « couverture_texel »)
		/// garde l'ancien compte (traits du texel x epaisseur / cote moyen du texel). Declaration d'avant :
		///   ..., NkVector<uint8> *alpha, bool lisserDirections = true);
		/// (27/12, la crepue) `fenetreMonde` (0 : la fenetre de 5 x 5 texels, comme avant) : la largeur, en metres dans
		/// le monde, de la fenetre du lissage et de la coherence des directions (ses demi-largeurs en texels tirees,
		/// rangee par rangee, de la taille d'un texel dans le monde, en u et en v) ; `triExclus` (nullptr : aucun) :
		/// les triangles (1) dont les points de meches les plus proches ne cuisent pas de direction (leur couleur et
		/// leur couverture comptent) ; personne ne le passe aujourd'hui (essai des nappes separees de la crepue non
		/// retenu, la raison est dans NkCsModele.cpp), il reste pour un prochain essai. Declaration d'avant :
		///   ..., NkVector<uint8> *alpha, bool lisserDirections = true, bool couvertureTexel = false);
		void NkCsCuireAtlas(const NkCsMechesLues &ml, const NkVector<NkCsV3> &v, const NkVector<uint32> &tri,
							const NkVector<float32> &uv, uint32 A, NkVector<uint8> &rgb, NkVector<uint8> *dir,
							const NkVector<uint8> *garder, NkVector<uint8> *alpha, bool lisserDirections = true,
							bool couvertureTexel = false, float32 fenetreMonde = 0.f,
							const NkVector<uint8> *triExclus = nullptr);

	} // namespace studio
} // namespace nkentseu
