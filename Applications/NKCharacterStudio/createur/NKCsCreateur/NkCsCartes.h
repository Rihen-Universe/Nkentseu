// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Applications/NKCharacterStudio/createur/NKCsCreateur/NkCsCartes.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//
// =============================================================================
//  LES CHEVEUX EN CARTES, TIREES DES MECHES (NKCharacter Studio, lot 2 du createur, 25/12/2026)
// =============================================================================
//  Une coiffure de dizaines de milliers de meches ne se dessine pas en temps reel : on la remplace par quelques
//  centaines de rubans (des « cartes ») texturees, dont la texture porte les meches. Ici les cartes sont TIREES des
//  meches calculees (le .nkmeches du lot 1), pas dessinees a la main :
//    1. le regroupement  chaque meche est decrite par quatre de ses S = 24 points reechantillonnes (0, 8, 16 et 23 :
//                        environ 0, 1/3, 2/3 et 1 de sa longueur d'arc) ; les
//                        meches sont rangees en groupes par k-moyennes sur ces 12 nombres et la longueur du trajet
//                        de la meche (25/12) ; graines par le point le plus eloigne, iterations en nombre fixe : le
//                        resultat est le meme au bit ;
//    2. la ligne du milieu chaque meche du groupe est reechantillonnee en S points a pas d'arc regulier ; la carte suit
//                        leur moyenne, de la racine a la pointe ;
//    3. la largeur       a chaque echantillon, les points du groupe sont projetes dans le plan perpendiculaire a la
//                        ligne ; leur axe d'etalement principal (analyse en composantes principales a deux dimensions,
//                        signe garde d'un echantillon a l'autre) donne la direction de la largeur, et deux ecarts types
//                        la demi-largeur ;
//    4. la poussee       un sommet entre dans le corps (distance signee de NkCsMaillage) est ressorti le long de la
//                        normale de la peau, a 1 mm ;
//    5. l'atlas          chaque carte a sa tuile ; les meches du groupe y sont tracees dans le repere de la carte
//                        (u en travers, v de la racine a la pointe) : couleur moyenne des meches qui passent (sRGB) et
//                        couverture (alpha, 0 la ou aucune meche ne passe). Au plus 24 meches par carte y sont
//                        tracees (a pas regulier dans le groupe) : tracer les ~80 meches d'un groupe sur des pixels de
//                        0,3 a 0,5 mm (une meche en fait 0,07) remplirait la tuile, et la carte perdrait les jours entre
//                        les meches qui font une texture de cheveux ; toutes les meches comptent pour la forme.
//                        Repere de l'atlas : v = 0 en bas de l'image (convention OBJ), la racine en haut de la tuile.
//  Sorties : <sortie.obj> (un groupe « g carte_<i> » par carte, suivi de « # meches i0 i1 ... »), <sortie>_atlas.ppm et
//  <sortie>_atlas_alpha.pgm. Criteres et contre-epreuves : Tests/agents_14-10/nkavatar_createur/criteres_cartes.json.
//  Les idees (cartes tirees de groupes de meches, texture par projection des meches dans le plan de la carte) sont
//  celles de la litterature sur les cheveux en temps reel ; le code est le notre.
// -----------------------------------------------------------------------------
#pragma once
#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace studio {

		/**
		 * @brief La commande `--cartes <corps.obj> <meches.nkmeches> <sortie.obj> [nombre de cartes] [coiffure]`.
		 * @param corps Le corps (OBJ, metres) sur lequel la coiffure a pousse : les cartes en sont repoussees.
		 * @param meches La coiffure calculee (.nkmeches v1, voir NkCsMeches.h).
		 * @param sortie Le fichier OBJ des cartes ; l'atlas s'ecrit a cote (<sortie>_atlas.ppm, <sortie>_atlas_alpha.pgm).
		 * @param nombre Le nombre de cartes voulu (texte), ou nullptr pour une carte par 80 meches (entre 64 et 1024).
		 * @param coiffure La .nkcoiffure de la coiffure (nullptr : aucune) : sa spire (rayon_boucle, pas_boucle) fixe la
		 *        fenetre du lissage des meches avant la ligne du milieu (les boucles vont dans la texture, pas la forme).
		 * @return 0 si les trois fichiers sont ecrits, 2 sinon (le motif est ecrit sur la sortie).
		 */
		int32 NkCsCartesCommande(const char *corps, const char *meches, const char *sortie, const char *nombre,
								 const char *coiffure);

	} // namespace studio
} // namespace nkentseu
