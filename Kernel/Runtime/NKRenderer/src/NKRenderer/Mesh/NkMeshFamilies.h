#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKMESHFAMILIES_H__
#define __NKENTSEU_NKRENDERER_NKMESHFAMILIES_H__
/**
 * @file NkMeshFamilies.h
 * @brief Les familles d'objets paramétriques en bibliothèque partagée (paramètres, pièces, liaisons).
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */
// -----------------------------------------------------------------------------
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkMeshFamilies.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LES FAMILLES D'OBJETS, EN BIBLIOTHEQUE PARTAGEE (22/09, Q10.1)
//
// POURQUOI ELLES ONT DEMENAGE. Ecrites le 21/09, elles vivaient dans
// `Applications/NKCraft/.../NkCreaFamilles.cpp` : Noge, Nogee et NKScena ne
// pouvaient pas construire une table sans passer par le modeleur. Or une table
// n'est pas une affaire de modeleur, c'est de la GEOMETRIE. Elles sont donc ici,
// a cote de `NkEditMesh` dont elles se servent, et NKCraft n'est plus qu'un
// appelant parmi d'autres.
//
// ⚠️ CE MODULE NE CONNAIT PAS LA SCENE, ET C'EST LA COUPURE QUI COMPTE. L'ancien
//    code appelait `Demo3DHostCreateMeshNode` : il fabriquait des NOEUDS, donc il
//    ne pouvait servir qu'a l'application qui possede ces noeuds. Ici on rend des
//    MAILLAGES (sommets + indices + nom + matiere), en coordonnees objet. C'est
//    a l'hote de decider ce qu'il en fait : un noeud de scene, une entite ECS,
//    un export .obj, ou rien du tout. Un banc sans fenetre le prouve
//    (`NKEditMeshHarness`, batterie `famille/*`).
//
// ⚠️ LE DETAIL FAIT PARTIE DU CONTRAT (Rodolf, 21/09 : « je ne vois pas de
//    details, des creux »). En niveau « detaille », chaque constructeur pose ce
//    qui fait reconnaitre l'objet de pres, avec les operations qui EXISTENT DEJA
//    dans NkEditMesh : InsetSelectedFaces a profondeur negative (panneau en
//    creux), BevelSelected (chanfreins), SubdivideSelectedFaces, le modificateur
//    Array (rangees), SpinSelected (pieces tournees), BuildSweep (balayage le
//    long d'une courbe). Rien n'est recode.
// -----------------------------------------------------------------------------
#include "NkMeshSystem.h" // NkVertex3D + NkVector + NkVec3f (transitif), comme NkEditMesh.h

namespace nkentseu {
	namespace renderer {

		/// @brief Les parametres qu'un appelant (ou un modele de langue) remplit. Tout est
		/// optionnel : zero = « prends ton defaut », et chaque constructeur borne ce
		/// qu'il recoit. Un objet sort TOUJOURS, meme d'un formulaire vide.
		struct NkFamilyParams {
				char family[24] = {0}; ///< Famille.
				char style[24] = {0}; ///< Style.
				float32 width = 0.f, height = 0.f, depth = 0.f; ///< Largeur, hauteur et profondeur.
				int32 number = 0;	///< battants, etages, marches, pieds... selon la famille
				int32 fenetres = 0; ///< maison : fenetres par facade et par etage
				bool detaille = true; ///< Vrai pour la version détaillée.
		};

		/// @brief UNE PIECE : un maillage triangule, nomme, avec sa matiere. Les coordonnees
		/// sont celles de l'OBJET : le sol a y = 0, centre en x = z = 0.
		/// ── LES LIAISONS (25/09, Q18.1) ────────────────────────────────────────
		/// Rodolf : « les parties s'articulent : la poignee ouvre la porte ».
		/// ⚠️ CE N'EST PAS UNE SECONDE HIERARCHIE. Le modeleur en a deja une
		///    (`Demo3DHostSetNodeParent`) et chaque noeud a deja un PIVOT
		///    (`Demo3DHostSetNodeOrigin` : « point autour duquel il tourne, et la
		///    deplacer NE DEPLACE PAS la matiere »). Ce que la famille ajoute, c'est
		///    la seule chose qu'elle est seule a savoir : QUI porte QUI, OU passe
		///    l'axe, et jusqu'ou ca tourne. Le reste est deja en place, et une
		///    seconde mecanique aurait diverge de la premiere.
		/// ⚠️ ET UNE PARTIE RESTE UNE PARTIE : parente ne veut pas dire fondue. Elle
		///    garde son nom, sa matiere, sa selection ; on peut la casser du parent.
		enum class NkJointFamily : uint8 {
			NK_JointFamily_Fixed = 0, ///< solidaire du parent
			NK_JointFamily_Hinge,	  ///< tourne autour de `axe` passant par `pivot` (butees en DEGRES)
			NK_JointFamily_Slider,	  ///< coulisse le long de `axe` (butees en METRES)
		};

		/// @brief Une partie d'un objet d'une famille.
		struct NkFamilyPart {
				char name[24] = {0}; ///< Nom de la partie.
				char matiere[24] = {0}; ///< Nom de la matière.
				NkVector<NkVertex3D> verts; ///< Les sommets.
				NkVector<uint32> indices; ///< Les indices.
				uint32 faces = 0; ///< faces AVANT triangulation (n-gons) : la mesure « simple contre detaille »
				// ── ARTICULATION ───────────────────────────────────────────────
				int32 parent = -1; ///< indice d'une piece DEJA emise, ou -1
				NkJointFamily binding = NkJointFamily::NK_JointFamily_Fixed; ///< Liaison de la partie avec le reste.
				/// @brief Le pivot est en coordonnees OBJET, comme les sommets : c'est le
				/// point que la rotation ne doit pas bouger (l'arete des gonds, l'axe
				/// d'une roue). Il vaut (0,0,0) tant qu'aucune famille ne le place --
				/// et (0,0,0) est alors le centre de l'objet, pas « pas de pivot ».
				float32 pivot[3] = {0.f, 0.f, 0.f};
				float32 axis[3] = {0.f, 1.f, 0.f}; ///< Axe de la liaison.
				float32 butee[2] = {0.f, 0.f}; ///< min, max ; egales = pas de butee ecrite
		};

		/// @brief Construit la famille. Rend le nombre de pieces, ou -1 avec `pourquoi`.
		/// `out` est vide au depart ; il est rempli dans l'ordre de construction.
		int32 NkFamilyBuild(const NkFamilyParams &p, NkVector<NkFamilyPart> &out, char *why, uint32 whyCapacity);

		/// @brief La famille est-elle construite ici ?
		bool NkFamilyKnown(const char *family);

		/// @brief Le nom de la i-eme famille, ou nullptr au-dela. Sert a ecrire la liste sans
		/// la recopier a la main (une liste recopiee se perime : c'est arrive au
		/// lexique de reconnaissance, qui connaissait des familles inexistantes).
		const char *NkFamilyName(int32 i);

		// ── LE FORMULAIRE, AVEC SES VALEURS AUTORISEES (Q10.1) ─────────────────
		/// ⚠️ DEFAUT PAYE LE 21/09 : le modele a ecrit `silhouette vase` -- un mot pris
		///    dans la demande, absent de la table -- et le DOCUMENT ENTIER a ete refuse.
		///    Un formulaire qui demande une valeur sans dire lesquelles existe pour
		///    etre mal rempli. Chaque champ enumere donc ses valeurs ici, a la source,
		///    et le meme texte sert a l'invite ET au controle.
		/// Ecrit dans `out` les lignes du formulaire de `famille`. Rend faux si la
		/// famille est inconnue.
		/// @brief La forme d'une famille.
		/// @param family Nom.
		/// @param out Reçoit la description.
		/// @param cap Taille du tampon.
		/// @return Faux si la famille est inconnue.
		bool NkFamilyForm(const char *family, char *out, uint32 cap);

		// ── LES DIMENSIONS PLAUSIBLES D'UNE FAMILLE (25/09) ───────────────────
		/// Rodolf a vu un objet mis a l'echelle d'un assemblage haut de 5,30 m, et
		/// ces 5,30 m venaient du 7B. Quand aucune reference n'est jointe, la taille
		/// ne doit pas venir de l'imagination du modele : elle vient d'ici.
		/// ⚠️ CE SONT DES INTERVALLES, PAS DES VALEURS. Une porte fait 2,0 a 2,2 m,
		///    une table 0,72 a 0,78 m de haut : donner un nombre unique ferait croire
		///    a une precision qui n'existe pas, et empecherait le modele de dire
		///    « une table basse ». Le milieu sert de defaut ; les bornes servent a
		///    REFUSER ce qui est hors du monde (une table de 4 m de haut).
		/// ⚠️ ET CE N'EST PAS LA MEME CHOSE QUE `Borne(...)` DANS LES CONSTRUCTEURS :
		///    celles-la sont des bornes de CONSTRUCTION (ce que la geometrie supporte
		///    sans casser) ; celles-ci sont des bornes de VRAISEMBLANCE. Les
		///    confondre laisserait passer une porte de 8 m parce qu'elle se construit.
		/// Rend faux si la famille n'a pas de dimensions ecrites. `axe` : 0 largeur,
		/// 1 hauteur, 2 profondeur.
		/// @brief La plage plausible d'une dimension d'une famille.
		/// @param family Famille.
		/// @param axis Axe.
		/// @param lo Reçoit la borne basse.
		/// @param hi Reçoit la borne haute.
		/// @param fallback Valeur de repli.
		/// @return Faux si elle est inconnue.
		bool NkFamilyPlausibleDimension(const char *family, int32 axis, float32 *lo, float32 *hi, float32 *fallback);

		/// @brief `valeur` est-elle autorisee pour `champ` de `famille` ? Rend vrai aussi
		/// quand le champ est libre (un nombre). Quand elle est refusee, `remplacement`
		/// recoit la valeur par defaut -- on CORRIGE au lieu de rejeter le document.
		bool NkFamilyAllowedValue(const char *family, const char *field, const char *value, char *remplacement,
								  uint32 cap);

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKMESHFAMILIES_H__
