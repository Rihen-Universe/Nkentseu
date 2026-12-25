// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Applications/NKCharacterStudio/createur/NKCsCreateur/NkCsMeches.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//
// =============================================================================
//  LES CHEVEUX EN MECHES, PROCEDURAUX (NKCharacter Studio, lot 1 du createur, 24/12/2026)
// =============================================================================
//  Le niveau vise : les coiffures en meches des createurs de personnages de reference (densite, eparpillement des
//  racines, meches guides et interpolation, touffes a deux niveaux, boucles, frisottis, meches folles, couleur et
//  epaisseur ; tableau d'ecart dans le dossier de travail). Aucune coiffure scannee : TOUT se calcule, sur
//  n'importe quel corps du studio, et couvre les cheveux raides, ondules, boucles et crepus.
//
//  LA CHAINE (une coiffure = un petit fichier texte .nkcoiffure, cle valeur ; la meme entree donne le meme fichier au bit)
//   1. LE REPERE DU CRANE : la tranche du crane a 9 cm sous le sommet donne le centre (cx, cz) et les demi-axes (ax, az) ;
//      un point a l'azimut phi = atan2(x - cx, z - cz) (0 : la face, +Z) et l'elevation theta = atan2(v, racine(u2 + w2))
//      avec u = (x - cx) / ax, w = (z - cz) / az, v = (y - ys) / 9 cm (0 : la tranche, 90 deg : le sommet).
//   2. LA LIGNE DES CHEVEUX : une elevation par azimut (front, tempe, cote au-dessus de l'oreille, pattes, nuque), en
//      degres, interpolee par cosinus ; la densite passe de 0 a 1 entre (ligne - fondu) et (ligne + fondu).
//   3. LES RACINES : tirees sur les triangles du crane, proportionnellement a leur aire, gardees avec la probabilite de
//      la densite au point (le fondu de la ligne des cheveux) : `densite` racines par cm2 la ou la densite vaut 1.
//   4. LES GUIDES : une meche guide par 2 cm2 environ, POUSSEE pas a pas depuis sa racine : direction de depart entre la
//      normale et le sens du peigne (epi, raie au milieu, raie a gauche, raie a droite, en arriere), gravite (la
//      tangente tourne vers le bas), collision avec le corps (le point est repousse a la surface plus une marge qui
//      croit avec l'elevation de la racine : les meches du haut se posent PAR-DESSUS, c'est le volume).
//   5. L'INTERPOLATION : chaque meche suit ses 4 guides les plus proches (poids en 1 / d2), sa longueur propre
//      (variation tiree) ; puis les TOUFFES (deux niveaux : la meche est attiree vers le centre de sa touffe, de plus en
//      plus vers la pointe), la LONGUEUR rendue exacte segment par segment, la collision.
//   6. LES BOUCLES : une helice autour de la ligne moyenne (repere transporte parallelement), rayon `rayon_boucle`, pas
//      `pas_boucle`, montee en 1 cm depuis la racine, phase partagee par touffe selon `coherence` (les anglaises), 12
//      points par tour exactement ; frisottis (bruit lent qui croit vers la pointe), meches folles. Collision finale.
//   7. LA MATIERE : epaisseur a la racine (la pointe a 30 %), COULEUR PAR LA MELANINE (comme la peau) : absorption
//      sigma_a = eumelanine x (0,419 ; 0,697 ; 1,37) + pheomelanine x (0,187 ; 0,4 ; 1,05) (Chiang, Bitterli, Tappan,
//      Burley 2016, « A Practical and Controllable Hair and Fur Model for Production Path Tracing » ; coefficients repris
//      par un moteur de rendu libre de reference, licence BSD), puis la couleur c = exp(-racine(sigma_a) x f(beta_n)) avec f le polynome de la meme
//      source a beta_n = 0,3 ; variation par meche, part de cheveux blancs (`gris`, le poivre et sel).
//
//  SORTIES : <sortie>.nkmeches (binaire, ci-dessous) ; facultatif <obj> : les meches en lignes OBJ (« l »), lisibles par
//  tout modeleur 3D. Format .nkmeches v1 (petit-boutiste) : « NKMECHES » (8 octets), uint32 version = 1, uint32 nbMeches,
//  uint32 nbPoints ; uint32 points[nbMeches] ; float32 [nbMeches][4] (epaisseur racine en metres, r, g, b lineaires) ;
//  float32 [nbPoints][3] (x, y, z en metres).
//
//  CONTRE-EPREUVES (criteres_meches.json) : NK_CS_MECHES_MUTATION = collision | visage | boucle | gravite | couleur |
//  densite | racine.
// -----------------------------------------------------------------------------
#pragma once

#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace studio {

		struct NkCsMaillage;
		struct NkCsNattesInfo; // (25/12, lot 3) voir NkCsNattes.h

		/// Une coiffure : les reglages d'un .nkcoiffure (les noms entre crochets sont les cles du fichier).
		struct NkCsCoiffure {
			// la ligne des cheveux, en degres d'elevation du repere du crane
			float32 ligneFront = 22.f;	///< [ligne_front] au milieu du front
			float32 ligneTempe = 30.f;	///< [ligne_tempe] aux tempes (golfes)
			float32 ligneCote = -6.f;	///< [ligne_cote] au-dessus de l'oreille et derriere
			float32 pattes = 12.f;		///< [pattes] descente des pattes devant l'oreille (degres sous ligne_cote)
			float32 ligneNuque = -42.f; ///< [ligne_nuque] au milieu de la nuque
			float32 fondu = 4.f;		///< [fondu] demi-largeur du fondu de densite
			// les racines
			float32 densite = 120.f; ///< [densite] racines par cm2
			uint32 raie = 0u;		 ///< [raie] 0 epi, 1 milieu, 2 gauche, 3 droite, 4 en arriere
			// la forme
			float32 longueur = 0.12f;	///< [longueur] metres, la ligne moyenne (avant boucles)
			float32 variation = 0.15f;	///< [variation] longueur : +/- cette part
			float32 gravite = 0.6f;		///< [gravite] 0 : la meche part droit ; 1 : elle tombe
			float32 soulevement = 0.3f; ///< [soulevement] 0 : le long du crane ; 1 : selon la normale
			float32 volume = 0.008f;	///< [volume] metres : epaisseur de la couche des meches du haut
			uint32 guides = 0u;			///< [guides] 0 : automatique (un par 2 cm2)
			uint32 segments = 24u;		///< [segments] de la ligne moyenne
			// les touffes
			uint32 touffes = 250u;		 ///< [touffes] nombre de touffes principales
			float32 forceTouffes = 0.5f; ///< [force_touffes] 0 a 1
			float32 touffesFines = 0.3f; ///< [touffes_fines] force des touffes secondaires (4 fois plus nombreuses)
			// les boucles
			float32 rayonBoucle = 0.f; ///< [rayon_boucle] metres (0 : raide)
			float32 pasBoucle = 0.f;   ///< [pas_boucle] metres par tour
			float32 coherence = 0.6f;  ///< [coherence] part de la phase partagee par la touffe
			float32 frisottis = 0.f;   ///< [frisottis] metres, amplitude a la pointe
			float32 mechesFolles = 0.f; ///< [meches_folles] part des meches qui s'echappent
			// la matiere
			float32 epaisseur = 70e-6f;		 ///< [epaisseur] metres, a la racine
			float32 eumelanine = 1.3f;		 ///< [eumelanine] concentration (0 a 8 ; 8 : noir)
			float32 pheomelanine = 0.2f;	 ///< [pheomelanine] concentration (roux)
			float32 variationCouleur = 0.1f; ///< [variation_couleur] part tiree par meche
			float32 gris = 0.f;				 ///< [gris] part des meches sans melanine
			uint32 graine = 1u;				 ///< [graine]
			// les nattes (lot 3, 25/12 ; voir NkCsNattes.h) : nattes > 0 tresse les meches au lieu des guides
			uint32 nattes = 0u;				 ///< [nattes] 0 : aucune natte
			uint32 natteType = 0u;			 ///< [natte_type] 0 pendantes, 1 collees
			float32 largeurNatte = 0.012f;	 ///< [largeur_natte] metres, a la base
			float32 pasNatte = 0.012f;		 ///< [pas_natte] metres entre deux croisements
			float32 affinementNatte = 0.4f;	 ///< [affinement_natte] largeur a la pointe / a la base
			float32 queueNatte = 0.10f;		 ///< [queue_natte] collees : longueur qui pend apres la nuque
			uint32 nattesAvant = 0u;		 ///< [nattes_avant] 0 devant (defaut), 1 derriere (voir NkCsNattes.h)
			uint32 entreeMeches = 0u;		 ///< [entree_meches] 0 commun (defaut), 1 proche (voir NkCsNattes.h)
		};

		/// Lit un .nkcoiffure (une cle et une valeur par ligne, « # » commente) ; faux si une cle est inconnue.
		bool NkCsLireCoiffure(const char *chemin, NkCsCoiffure &c);

		/// La couleur LINEAIRE d'une meche par la melanine (Chiang et al. 2016 ; voir l'en-tete).
		void NkCsCouleurCheveux(float32 eumelanine, float32 pheomelanine, float32 rgb[3]);

		/// Une coiffure calculee, en memoire : le contenu d'un .nkmeches, et de quoi la decrire.
		struct NkCsMechesCalculees {
			NkVector<uint32> nbPoints;	 ///< points par meche
			NkVector<float32> attributs; ///< par meche : epaisseur a la racine (metres), r, g, b lineaires
			NkVector<float32> points;	 ///< par point : x, y, z (metres)
			uint32 guides = 0u;
			float32 aireUtile = 0.f; ///< m2 de cuir chevelu (densite 1)
			float32 aire = 0.f;		 ///< m2 de triangles candidats
			float32 craneCx = 0.f, craneCz = 0.f, craneAx = 0.f, craneAz = 0.f, craneYs = 0.f; ///< le repere du crane
			uint32 NbMeches() const { return (uint32)nbPoints.Size(); }
		};

		/// (24/12) Fait pousser la coiffure `k` sur le corps `m` (positions et triangles remplis, Finaliser fait ; la grille
		/// est posee ici). Faux, avec le motif dans `pq`, si le crane ou les racines manquent. La meme entree donne le meme
		/// resultat au bit. C'est le coeur de `--meches`, et ce qu'appelle la fenetre du studio.
		/// (25/12, lot 3) `nattes` (facultatif) recoit les nattes quand la coiffure en a (pour <sortie>_nattes.txt).
		bool NkCsPousserMeches(NkCsMaillage &m, const NkCsCoiffure &k, NkCsMechesCalculees &out, char *pq, uint32 cap,
							   NkCsNattesInfo *nattes = nullptr);

		/// (24/12) Ecrit une coiffure calculee au format .nkmeches v1 (voir l'en-tete). Faux si le fichier n'est pas ecrit.
		bool NkCsEcrireMeches(const char *chemin, const NkCsMechesCalculees &r);

		/// (25/12) Un .nkmeches v1 lu : ce que lisent l'apercu et les cartes (lot 2). Deplace de NkCsApercu.cpp, ou il
		/// vivait dans un espace anonyme, pour que les deux lecteurs n'en fassent qu'un.
		struct NkCsMechesLues {
			uint32 n = 0u, p = 0u;	///< meches, points
			NkVector<uint32> nb;	///< points par meche
			NkVector<uint32> debut; ///< premier point de chaque meche
			NkVector<float32> attr; ///< epaisseur, r, g, b par meche
			NkVector<float32> pts;	///< x, y, z par point
		};

		/// (25/12) Lit un .nkmeches v1. Faux si le fichier manque, ou si la signature, la version ou la taille ne vont pas.
		bool NkCsLireMeches(const char *chemin, NkCsMechesLues &m);

		/// `--meches <corps.obj> <coiffure.nkcoiffure> <sortie.nkmeches> [lignes.obj]` : 0 si ecrit.
		int32 NkCsMechesCommande(const char *corps, const char *coiffure, const char *sortie, const char *obj);

		/// `--couleur-cheveux <eumelanine> <pheomelanine>` : ecrit la couleur lineaire puis sRGB ; 0.
		int32 NkCsCouleurCommande(const char *eu, const char *pheo);

	} // namespace studio
} // namespace nkentseu
