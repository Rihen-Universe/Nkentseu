// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Applications/NKCharacterStudio/createur/NKCsCreateur/NkCsNattes.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//
// =============================================================================
//  LES NATTES (NKCharacter Studio, lot 3 du createur, 25/12/2026)
// =============================================================================
//  Rodolf, devant les cheveux du lot 1 : « on pourrait natter ca ? ». Deux coiffures, par le meme chemin que les
//  autres (des meches dans un .nkmeches, puis des cartes) :
//    les nattes pendantes  le cuir chevelu est partage en sections (une par natte, par le point le plus eloigne puis
//                          la section la plus proche) ; chaque natte part du centre de sa section et tombe le long
//                          d'une ligne guide (gravite, sortie du corps) ;
//    les nattes collees    le cuir chevelu est partage en bandes de l'avant vers l'arriere ; la ligne de chaque natte
//                          suit le milieu de sa bande sur la peau (sa raie), puis pend derriere la nuque ; une meche
//                          rejoint la natte a la hauteur de sa racine.
//  LA TRESSE A TROIS BRINS : le long de la ligne, dans le repere (T, D, W) transporte parallelement (D vers
//  l'exterieur, W en travers), le brin b est au centre
//      G(s) + W a sin(t + 2 pi b / 3) + D p sin(2 (t + 2 pi b / 3)),   t = pi s / (3 pas)
//  Deux brins echangent leur place en travers tous les `pas` (un croisement), en passant l'un au-dessus de l'autre :
//  a un croisement, leur ecart en profondeur vaut 1,73 p. Avec un brin de rayon r : a = 1,8 r, p = 1,15 r (une natte
//  plus large que profonde), largeur de la natte 2 a + 2 r = 5,6 r. La largeur decroit de la base a la pointe
//  (affinement). Chaque meche garde sa place dans le disque de son brin.
//  Sortie en plus du .nkmeches : <sortie>_nattes.txt (NkCsEcrireNattes) : par natte, sa largeur, son pas, la ligne
//  qu'elle suit (pour une collee, d'abord sa raie relevee de la demi-epaisseur, puis la partie pendante) et les meches
//  de chacun de ses trois brins. Criteres et contre-epreuves : Tests/agents_14-10/nkavatar_createur/criteres_nattes.json.
// -----------------------------------------------------------------------------
#pragma once
#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/NkTypes.h"
#include "NKCsCreateur/NkCsMaillage.h"
#include "NKCsCreateur/NkCsMeches.h"

namespace nkentseu {
	namespace studio {

		/// Les reglages des nattes (cles de la .nkcoiffure).
		struct NkCsNattesReglages {
			uint32 nombre = 0u;		   ///< [nattes] 0 : aucune natte
			uint32 type = 0u;		   ///< [natte_type] 0 pendantes, 1 collees
			float32 largeur = 0.012f;  ///< [largeur_natte] metres, a la base
			float32 pas = 0.012f;	   ///< [pas_natte] metres entre deux croisements
			float32 affinement = 0.4f; ///< [affinement_natte] largeur a la pointe / largeur a la base
			float32 queue = 0.10f;	   ///< [queue_natte] collees : longueur qui pend apres la nuque (metres)
			/// [nattes_avant] devant (defaut) : les nattes de l'avant tombent devant le visage, comme la planche que
			/// Rodolf a aimee (25/12, nattes2 : « c'est pas des defauts ») ; derriere : elles partent vers l'arriere et
			/// leur cote.
			bool avantDerriere = false;
			/// [entree_meches] commun (defaut) : une meche entre dans une natte collee au point de la tranche de sa racine
			/// (au debut de la natte si sa tranche n'a pas de point : l'eventail de nattes2) ; proche : au point de la
			/// raie le plus proche de sa racine.
			bool entreeProche = false;
		};

		/// Le repere du crane (les champs de NkCsMechesCalculees).
		struct NkCsRepereCrane {
			float32 cx = 0.f, cz = 0.f, ax = 0.1f, az = 0.1f, ys = 0.f;
		};

		/// Ce que les nattes ecrivent a cote du .nkmeches.
		struct NkCsNattesInfo {
			uint32 nombre = 0u, type = 0u;
			NkVector<float32> largeur, pas;		///< par natte
			NkVector<uint32> ligneDebut, ligneNb; ///< par natte : ses points dans `lignes`
			NkVector<uint32> colleeNb;			///< par natte : points de sa partie collee (0 : pendante)
			NkVector<float32> lignes;			///< x, y, z
			NkVector<uint32> brinDeMeche;		///< par meche : natte * 3 + brin
		};

		/**
		 * @brief Tresse les meches dont les racines sont donnees (lot 3).
		 * @param m Le corps : la grille doit couvrir les nattes (posee par l'appelant).
		 * @param k La coiffure (longueur, gravite, soulevement, epaisseur et couleur des meches).
		 * @param r Les reglages des nattes.
		 * @param c Le repere du crane.
		 * @param rac Les racines (sur la peau).
		 * @param nrm Les normales de la peau aux racines.
		 * @param graine La graine du tirage (meme graine, meme resultat au bit).
		 * @param out Les meches calculees (nbPoints, attributs, points, guides = nombre de nattes).
		 * @param info Les nattes, pour <sortie>_nattes.txt.
		 * @param pq Le motif d'un echec.
		 * @param cap La taille de `pq`.
		 * @return Faux, avec le motif, s'il n'y a pas de quoi faire une natte.
		 */
		bool NkCsTresser(const NkCsMaillage &m, const NkCsCoiffure &k, const NkCsNattesReglages &r,
						 const NkCsRepereCrane &c, const NkVector<NkCsV3> &rac, const NkVector<NkCsV3> &nrm, uint64 graine,
						 NkCsMechesCalculees &out, NkCsNattesInfo &info, char *pq, uint32 cap);

		/**
		 * @brief Ecrit <sortie>_nattes.txt.
		 * @param chemin Le fichier texte.
		 * @param info Les nattes.
		 * @return Faux si le fichier n'est pas ecrit.
		 */
		bool NkCsEcrireNattes(const char *chemin, const NkCsNattesInfo &info);

	} // namespace studio
} // namespace nkentseu
