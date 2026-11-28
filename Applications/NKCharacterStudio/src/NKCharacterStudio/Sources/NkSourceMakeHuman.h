// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Applications/NKCharacterStudio/src/NKCharacterStudio/Sources/NkSourceMakeHuman.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//
// =============================================================================
//  LA SOURCE B DE NKCHARACTER STUDIO : MAKEHUMAN (CC0), essai du 25/11/2026
// =============================================================================
//  (25/11, coordinateur : « le code demenage, il ne disparait pas ») Ecrit d'abord comme une voie a cote de NKAvatar
//  (NKCraft/src/NKAvatar/NkAvatarMhVoie.h, mode --avatar-mh), puis DEMENAGE ici, inchange sur le fond : NKCraft est
//  revenu a son etat du matin. Les noms (namespace avatar, NkAvMh...) sont gardes : ce fichier appelle les sources
//  NKAvatar de NKCraft compilees par leur chemin (une DETTE : NKAvatar devra devenir une bibliotheque).
//  Rodolf (25/11) : « on essaie, mais on ne supprime pas notre ancien NKAvatar qu'on a laisse ce matin ». Cette voie
//  ne touche a rien d'autre : la voie realiste (NkAvatarHumain, donnees d'Anny), les zones, l'epousage, les chibis
//  restent tels quels. Elle n'a que ses fichiers et son mode (`NKCharacterStudio --source-mh`).
//
//  LES DONNEES, ET RIEN QUE LES DONNEES. La base hm08, les cibles (.target), les definitions des modificateurs
//  (.json) et le proxy des yeux (.mhclo + .obj) de MakeHuman, en CC0 1.0 (LICENSE.md § C du depot officiel, commit
//  a8bc2d54), pris dans D:\Rihen\References\personnages\makehuman_cc0\data (EMPRUNTS_A_REMPLACER.md). Aucune ligne
//  du code de MakeHuman (AGPL) : les fichiers sont lus par NOTRE lecteur (NkMakeHuman.h), et la facon de doser les
//  formes macro est une IDEE, reecrite ici :
//    - chaque reglage macro a des REPERES, et un poids lineaire entre deux reperes voisins (sans extrapolation) :
//        age (en annees) bebe 1, enfant 10, jeune 25, vieux 90 ; genre femme 0, homme 1 ;
//        muscle et poids : min 0, moyen 0,5, max 1 ; taille et proportions : 0 (min, inhabituelles), 0,5 (rien),
//        1 (max, ideales) ; poitrine (bonnet) et fermete : min 0, moyen 0,5, max 1 ;
//        les trois ascendances (africaine, asiatique, caucasienne) ramenees a une somme de 1 ;
//    - une forme macro recoit le PRODUIT des poids des reglages qu'elle nomme :
//        universal-<g>-<a>-<m>-<p>, <ascendance>-<g>-<a>, height/<g>-<a>-<m>-<p>-<min|max>height,
//        proportions/<g>-<a>-<m>-<p>-<uncommon|ideal>proportions, breast/<g>-<a>-<m>-<p>-<bonnet>-<fermete> ;
//      une forme voulue que les donnees n'ont pas n'est pas inventee : elle est COMPTEE et nommee (manquantes) ;
//    - un MODIFICATEUR (`cible <nom> <valeur>`, le nom tel que modeling_modifiers.json le donne) : une valeur
//      negative dose la cible « min » (nez-trans-down), positive la « max » (nez-trans-up), sans min ni max la cible
//      seule (head-oval, de 0 a 1). Le prefixe `lr-` vaut pour les deux cotes (l- et r-). La plage est [-1, 1] ;
//      `limite <v>` l'elargit (une cible d'echelle prolongee reste une echelle : la tete du heros stylise).
//
//  ZONE PAR ZONE, AVEC NOTRE SYSTEME DE ZONES (NkAvatarZonesParam.h, appele tel quel). `zones <f.nkzones>` puis
//  `zone <nom> <reglage> <valeur>` : dans cette zone, ce reglage prend cette valeur. Chaque zone surchargee donne sa
//  forme entiere ; puis, pour chaque sommet, pos = somme_z w_z forme_z + (1 - somme_z w_z) forme_globale (les poids
//  w_z calcules par NkAvZpCalculerPoids sur la base nue, le miroir compris ; ramenes a une somme <= 1). Un sommet
//  hors des zones garde la forme globale AU BIT ; un sommet de poids 1 la forme de sa zone au bit.
//
//  LA SORTIE : le corps (groupe `body` de hm08) en METRES, Y en haut, Z devant, les pieds a y = 0, en quads, avec ses
//  UV ; les yeux (proxy ajuste) dans un fichier a part, pour les planches. Fonction PURE : memes donnees et memes
//  reglages, meme maillage au bit (empreinte FNV-1a 64 des positions, imprimee).
//  Sans la bibliotheque standard (regle de Rodolf).
// -----------------------------------------------------------------------------
#pragma once

#include "NKAvatar/NkMakeHuman.h"

namespace nkentseu {
	namespace avatar {

		/// Les reglages macro (index dans NkAvMhReglages::macro).
		enum NkAvMhMacro : uint32 {
			kNkAvMhAge = 0u,	   ///< annees (1 a 90)
			kNkAvMhGenre,		   ///< 0 femme, 1 homme
			kNkAvMhPoids,		   ///< 0 maigre, 0,5 moyen, 1 lourd
			kNkAvMhMuscle,		   ///< 0, 0,5, 1
			kNkAvMhTaille,		   ///< 0 petit, 0,5 rien, 1 grand
			kNkAvMhProportions,	   ///< 0 inhabituelles, 0,5 rien, 1 ideales
			kNkAvMhPoitrine,	   ///< le bonnet : 0, 0,5, 1
			kNkAvMhFermete,		   ///< 0, 0,5, 1
			kNkAvMhAfricaine,	   ///< les ascendances (ramenees a une somme de 1)
			kNkAvMhAsiatique,
			kNkAvMhCaucasienne,
			kNkAvMhMacros
		};

		/// Le nom d'un reglage macro dans le fichier (age, genre, poids...) ; nullptr hors plage.
		const char *NkAvMhNomMacro(uint32 i);

		/// Un modificateur demande : son nom (tel que le .json le donne, ou `lr-...`) et sa valeur.
		struct NkAvMhModif {
				char nom[64] = {0};
				float32 v = 0.f;
		};

		/// Les reglages d'une forme entiere.
		struct NkAvMhReglages {
				float32 macro[kNkAvMhMacros] = {25.f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 1.f / 3.f, 1.f / 3.f, 1.f / 3.f};
				NkVector<NkAvMhModif> cibles;
				float32 limite = 1.f; ///< |valeur| d'un modificateur au plus (`limite`)
		};

		/// Une surcharge de zone : `zone <zone> <reglage> <valeur>` ou `zone <zone> cible <nom> <valeur>`.
		struct NkAvMhSurcharge {
				char zone[32] = {0};
				char reglage[64] = {0}; ///< un nom de macro, ou le nom d'un modificateur (cible)
				bool cible = false;
				float32 v = 0.f;
		};

		/// Un personnage : sa forme globale, ses zones.
		struct NkAvMhPersonnage {
				NkAvMhReglages global;
				NkVector<NkAvMhSurcharge> surcharges;
				char zones[260] = {0}; ///< le fichier .nkzones (vide : pas de zones)
				/// (25/11, nkcharacter-visage-4) le GLOBE grandit avec la paupiere : son facteur d'echelle est borne a
				/// [1/globeBorne ; globeBorne]. Par defaut 1,08 : la borne REALISTE (longueur axiale de l'oeil adulte
				/// 23,7 +- 0,96 mm, Bekerman et al. 2014 : 2 ecarts-types = 8 %) ; `globe_borne <b>` l'elargit (1 a 2,
				/// pour le stylise).
				float32 globeBorne = 1.08f;
		};

		/// La definition d'un modificateur, lue dans les .json (groupe, nom, extremites ; vides : cible seule).
		struct NkAvMhDefinition {
				char groupe[32] = {0};
				char nom[64] = {0};
				char mn[16] = {0};
				char mx[16] = {0};
		};

		/// Une cible lue a la demande, puis gardee.
		struct NkAvMhEntree {
				NkString rel; ///< le chemin sous targets/, sans .target
				bool existe = false;
				NkMhCible cible;
		};

		/// Le proxy des yeux (.mhclo + .obj) : chaque sommet = somme de 3 sommets hm08 ponderes + un decalage mis a
		/// l'echelle par trois mesures de la base.
		struct NkAvMhProxy {
				NkVector<uint32> ref;	   ///< 3 par sommet
				NkVector<float32> poids;   ///< 3 par sommet
				NkVector<math::NkVec3f> decalage;
				uint32 echelleSommets[3][2] = {{0u, 0u}, {0u, 0u}, {0u, 0u}};
				float32 echelleDist[3] = {1.f, 1.f, 1.f};
				NkMhMaillage maillage;
				bool pret = false;
		};

		/// Les donnees chargees.
		struct NkAvMhDonnees {
				NkString racine; ///< le dossier data/
				NkMhMaillage base;
				NkVector<uint32> corps;	   ///< les sommets hm08 du groupe body, croissants
				NkVector<int32> versCorps; ///< sommet hm08 -> indice dans `corps` (-1 hors du corps)
				NkVector<NkAvMhDefinition> definitions;
				NkVector<NkAvMhEntree> entrees;
				NkAvMhProxy yeux;
		};

		/// Une forme a doser : son chemin sous targets/ (sans .target) et son poids.
		struct NkAvMhDose {
				char rel[160] = {0};
				float32 w = 0.f;
				/// une famille que les donnees n'ont pas pour tous les cas (taille, proportions, poitrine : ni bebe, ni
				/// poitrine d'homme) : son absence est comptee a part, pas comme une manquante
				bool optionnelle = false;
		};

		/// Ce que la construction a fait.
		struct NkAvMhBilan {
				uint32 dosees = 0u;	   ///< formes appliquees (poids non nul, fichier present)
				uint32 manquantes = 0u; ///< formes voulues absentes des donnees (familles completes : universelles, ascendances,
										///< modificateurs)
				uint32 absentes = 0u;	///< formes optionnelles absentes (NkAvMhDose::optionnelle)
				uint32 ramenees = 0u;  ///< valeurs ramenees a leur plage
				char premiereManquante[160] = {0};
		};

		/// Charge la base, le corps, les definitions des modificateurs et le proxy des yeux de `racine` (le dossier data/).
		bool NkAvMhCharger(const char *racine, NkAvMhDonnees &d, char *pourquoi, uint32 cap);

		/// Lit un fichier de reglages (.nkmh). Faux, avec le motif, sur une ligne inconnue ou mal formee.
		bool NkAvMhLireReglages(const char *chemin, NkAvMhPersonnage &p, char *pourquoi, uint32 cap);

		/// Les doses des formes macro et des modificateurs. `couper` (contre-epreuve, nullptr sinon) : le reglage ou le
		/// modificateur de ce nom est laisse a sa valeur neutre. Faux si un modificateur est inconnu.
		bool NkAvMhDoses(const NkAvMhDonnees &d, const NkAvMhReglages &r, NkVector<NkAvMhDose> &out, NkAvMhBilan &b,
						 char *pourquoi, uint32 cap, const char *couper = nullptr);

		/// La forme entiere (tous les sommets hm08, decimetres, repere du fichier) : base + somme des doses.
		/// (25/11, nkcharacter-visage-3) `identiteSeule` : seules les doses des macros (`macrodetails/...`, `breast/...`)
		/// sont gardees (la reference des paupieres qui suivent le globe) ; b.dosees compte alors les doses gardees.
		bool NkAvMhConstruire(NkAvMhDonnees &d, const NkAvMhReglages &r, NkVector<math::NkVec3f> &out, NkAvMhBilan &b,
							  char *pourquoi, uint32 cap, const char *couper = nullptr, bool identiteSeule = false);

		/// Les sommets du proxy des yeux poses sur `hm08` (decimetres).
		void NkAvMhAjusterYeux(const NkAvMhProxy &p, const NkVector<math::NkVec3f> &hm08, NkVector<math::NkVec3f> &out);

		/// L'empreinte FNV-1a 64 des positions (les octets des flottants).
		uint64 NkAvMhEmpreinte(const NkVector<math::NkVec3f> &pos);

		/// Le mode `--source-mh <donnees> <reglages.nkmh> <sortie.obj>` : ecrit sortie.obj (le corps), sortie.yeux.obj,
		/// sortie.repos.obj (la base nue au meme repere), sortie.poids.txt (les zones), et le rapport (sortie standard :
		/// doses, manquantes, garde, empreinte). Variable : NK_AV_MH_COUPER=<nom> (la contre-epreuve ; `zones` : les
		/// surcharges ignorees).
		int32 NkAvBancMh(const char *donnees, const char *reglages, const char *sortie);

	} // namespace avatar
} // namespace nkentseu
