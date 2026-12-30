/**
 * @file NkImplicitVolume.h
 * @brief Un modeleur par volumes implicites : capsules, ellipsoïdes et lofts fondus, maillés en quads sur f = 0.
 * @details Lot P1 du plan « chaîne de personnage » (geste 1). Une forme se décrit par une LISTE de volumes simples,
 *          appliqués dans l'ordre : chacun s'unit à ce qui précède, s'en soustrait ou s'y intersecte, avec son propre
 *          rayon de fondu. Le champ f est négatif dedans, positif dehors, et vaut une distance (approchée) près de
 *          la surface. C'est ce qui donne une peau continue : une épaule, un cou et un tronc deviennent une seule
 *          surface, et un détail (un nez, une orbite) s'ajoute au champ, jamais à la topologie.
 *
 *          Le fondu est l'union lisse polynomiale : pour deux distances a et b et un rayon k,
 *            h = max(k - |a - b|, 0) / k ; union = min(a, b) - h * h * k / 4.
 *          La soustraction est l'intersection lisse avec l'opposé ; l'intersection lisse est l'opposé de l'union
 *          des opposés. Loi mesurée par le banc : deux sphères de rayon R dont les centres sont distants de D,
 *          fondues avec k, ont un col de rayon sqrt((R + k / 4)^2 - D^2 / 4). L'épaississement n'est pas une
 *          combinaison de deux formes : il abaisse le champ dans un volume-région (voir
 *          NkImplicitPrimitive::thickness), comme un vêtement posé sur le corps (maillot, pantalon, semelle).
 *
 *          Le maillage : une grille de pas h ; une case traversée par la surface porte UN sommet par nappe (le plus
 *          souvent une seule ; voir NkImplicitMeshParams::splitSheets) ; une arête de grille traversée donne UN quad
 *          entre les quatre cases qui la bordent (contour dual : 100 % de quads).
 *          Le sommet part du centre de sa case (ou, sur demande, du point moyen des zéros de ses arêtes : voir
 *          NkImplicitMeshParams::massPointStart, ou du minimum de l'erreur quadratique des plans tangents de ses zéros
 * : NkImplicitMeshParams::quadricStart), puis il est REPROJETÉ sur f = 0 par des pas de Newton le long du gradient ;
 * une détente tangente régularise ensuite les quads, chaque passe suivie d'une reprojection. Enfin, les sommets des
 * faces retournées reviennent dans leur case (NkImplicitMeshParams::repairFlips).
 *
 *          Chaque sommet porte la RÉGION du volume qui fait la surface à cet endroit : le dernier volume d'ajout dont
 *          la distance passe sous le champ qu'il rejoint (un creux posé après ne la lui retire pas ; un globe posé
 *          dans une fente creusée garde la sienne) : de quoi peindre, peser ou sélectionner par pièce sans rien
 *          redessiner.
 *
 *          Le bourrelet d'un raccord : là où deux distances sont égales, le fondu gonfle la surface de k / 4. Deux
 *          capsules qui se suivent (bras puis avant-bras, du même rayon au point commun) ont des distances égales tout
 *          autour de l'articulation : un fondu k y fait un anneau de k / 4. Une articulation se pose donc avec k = 0
 *          (l'union exacte de deux capsules d'un même bout est déjà lisse du côté convexe), ou par un loft continu.
 *
 *          Le loft : un tube le long du troisième axe de son repère, décrit par des SECTIONS mesurées sur les vues
 *          (position, centre, demi-largeur, profondeur avant, profondeur arrière). Les sections se lisent par une
 *          interpolation d'Hermite (pentes par différences centrées sur un pas irrégulier : exacte sur un profil
 *          linéaire), et chaque section est une superellipse d'exposant n, plus profonde derrière que devant si on
 *          le veut. C'est la forme d'une tête, d'un tronc ou d'une jambe prise sur une planche de face et de profil.
 *
 *          L'écart des volumes lointains : au maillage, un volume dont une borne basse de la distance dépasse
 *          f + k ne peut pas changer le champ (l'union lisse rend alors exactement f) ; il n'est pas évalué. Le
 *          résultat est le même au bit près, en bien moins de temps sur une forme de cent volumes.
 *
 *          Contre-épreuves (variable NK_IMPLICIT_MUTE, lue à chaque maillage ou évaluation) :
 *            1 = la reprojection est coupée (les sommets restent au centre de leur case) ;
 *            2 = tous les rayons de fondu valent 0 (les raccords deviennent des arêtes vives) ;
 *            3 = les soustractions sont ignorées (rien n'est creusé) ;
 *            4 = le loft ignore sa profondeur arrière (l'avant sert des deux côtés) ;
 *            5 = l'écart des volumes lointains oublie leur taille (il écarte des volumes qui comptent) ;
 *            6 = la région revient au volume le plus enfoncé (l'ancienne règle : le globe prend la région de la
 *                paupière creusée autour de lui) ;
 *            7 = le placement par erreur quadratique ignore les normales (le sommet reste au point moyen) ;
 *            8 = le placement par erreur quadratique n'est plus borné à sa case (il peut partir loin de la surface) ;
 *            9 = les épaississements sont ignorés (aucune couche n'est posée) ;
 *            10 = un seul sommet par case, quel que soit son nombre de nappes (l'ancien maillage) ;
 *            11 = les bouts arrondis des lofts sont coiffés à plat ;
 *            12 = les sommets des faces retournées ne sont pas repris (NkImplicitMeshParams::repairFlips) ;
 *            13 = les grains isolés de la grille sont gardés (NkImplicitMeshParams::dropIsolatedNodes).
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKIMPLICITVOLUME_H__
#define __NKENTSEU_NKRENDERER_NKIMPLICITVOLUME_H__

#include "NKRenderer/Mesh/NkEditMesh.h"

namespace nkentseu {
	namespace renderer {

		/** @brief La forme d'un volume simple. */
		enum class NkImplicitShape : uint32 {
			NK_ImplicitShape_Capsule = 0,  ///< Un segment épaissi, d'un rayon à chaque bout (une sphère si a = b).
			NK_ImplicitShape_Ellipsoid = 1, ///< Un ellipsoïde de trois demi-axes, orienté par son repère.
			NK_ImplicitShape_Loft = 2		///< Un tube de sections superelliptiques mesurées, le long de son repère.
		};

		/**
		 * @brief Une section d'un loft, dans le repère de son volume.
		 * @details Le repère du loft : son origine est `a`, sa largeur suit `axes[0]`, sa profondeur `axes[1]` (l'avant
		 *          est du côté négatif) et sa longueur `axes[2]`.
		 */
		struct NkImplicitLoftSection {
				/** @brief La position le long de `axes[2]`, depuis l'origine (croissante d'une section à la suivante). */
				float32 position = 0.f;
				/** @brief Le décalage du centre le long de `axes[0]`. */
				float32 centerX = 0.f;
				/** @brief Le décalage du centre le long de `axes[1]`. */
				float32 centerY = 0.f;
				/** @brief La demi-largeur, le long de `axes[0]`. */
				float32 halfWidth = 0.1f;
				/** @brief La demi-profondeur du côté avant (le long de `-axes[1]`). */
				float32 frontDepth = 0.1f;
				/** @brief La demi-profondeur du côté arrière (le long de `axes[1]`). */
				float32 backDepth = 0.1f;
		};

		/** @brief Comment un volume se combine à ce qui le précède dans la liste. */
		enum class NkImplicitOperation : uint32 {
			NK_ImplicitOperation_Union = 0,		///< Ajoute de la matière.
			NK_ImplicitOperation_Subtract = 1,	///< Creuse (une orbite, une bouche).
			NK_ImplicitOperation_Intersect = 2, ///< Ne garde que la partie commune.
			NK_ImplicitOperation_Thicken = 3	///< Épaissit la forme dans le volume (un vêtement, une semelle).
		};

		/** @brief Un volume simple, sa combinaison et son fondu. */
		struct NkImplicitPrimitive {
				/** @brief La forme. */
				NkImplicitShape shape = NkImplicitShape::NK_ImplicitShape_Capsule;
				/** @brief La combinaison avec ce qui précède (le premier volume de la liste est toujours une union). */
				NkImplicitOperation operation = NkImplicitOperation::NK_ImplicitOperation_Union;
				/** @brief Capsule : le premier bout. Ellipsoïde : le centre. Loft : l'origine de son repère. */
				NkVec3f a = {0.f, 0.f, 0.f};
				/** @brief Capsule : le second bout. Ellipsoïde : inutilisé. */
				NkVec3f b = {0.f, 0.f, 0.f};
				/** @brief Capsule : le rayon au premier bout. */
				float32 radiusA = 1.f;
				/** @brief Capsule : le rayon au second bout. */
				float32 radiusB = 1.f;
				/** @brief Ellipsoïde et loft : les trois axes du repère (rendus unitaires à l'évaluation). */
				NkVec3f axes[3] = {{1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}};
				/** @brief Ellipsoïde : les trois demi-axes, dans l'ordre de `axes`. */
				NkVec3f halfAxes = {1.f, 1.f, 1.f};
				/** @brief Loft : l'indice de sa première section dans `NkImplicitVolume::loftSections`. */
				uint32 sectionFirst = 0u;
				/** @brief Loft : le nombre de ses sections (au moins deux, de positions strictement croissantes). */
				uint32 sectionCount = 0u;
				/** @brief Loft : l'exposant n de la superellipse des sections (2 = ellipse ; plus grand = plus carré). */
				float32 exponent = 2.f;
				/**
				 * @brief Loft : fermer le bout de la dernière section par un arrondi au lieu d'une coiffe plate.
				 * @details Au-delà de la section, ses tailles se referment comme un cercle qui prolonge leur pente
				 *          (le bout d'un crâne, d'un doigt) : le loft gagne une pointe ronde, de longueur m (s m +
				 *          racine(s^2 m^2 + 1)), m étant la taille moyenne de la section et s sa pente relative vers le
				 *          dehors (négative quand le loft se referme, nulle sinon : une demi-ellipse). Faux (le défaut) :
				 *          coiffé à plat comme un cylindre. Une coiffe plate sur une section bien plus petite que la
				 *          précédente laisse au-dessus d'elle un champ au gradient presque parallèle au dôme : la
				 *          reprojection n'y converge pas (mesuré sur le sommet d'une tête au pas de 2 mm).
				 */
				bool roundLastEnd = false;
				/** @brief Loft : la même chose pour le bout de la première section. */
				bool roundFirstEnd = false;
				/**
				 * @brief Le rayon de fondu k avec ce qui précède, en unités monde (0 = raccord vif).
				 * @details Pour un épaississement, c'est la largeur du passage doux au bord du volume.
				 */
				float32 blend = 0.f;
				/**
				 * @brief Épaississement (NK_ImplicitOperation_Thicken) : la hauteur ajoutée à la forme dans ce volume,
				 * en unités monde ; négative, la forme s'amincit.
				 * @details Le champ devient f - thickness x s(1/2 - d / blend), d étant la distance de ce volume et s
				 * le pas lisse t^2 (3 - 2 t) borné à [0, 1] : pleine épaisseur à plus de blend / 2 dedans, rien à plus
				 *          de blend / 2 dehors (blend nul : un saut net au bord). C'est la couche d'un vêtement posée
				 * sur le corps fini : elle se place après les volumes qu'elle habille. Elle ne prend la région de
				 *          personne : la surface garde celle du volume qu'elle couvre.
				 */
				float32 thickness = 0.f;
				/** @brief La région portée par les sommets que ce volume domine. */
				uint32 region = 0u;
		};

		/** @brief Une forme : la liste ordonnée de ses volumes. */
		struct NkImplicitVolume {
				/** @brief Les volumes, appliqués du premier au dernier. */
				NkVector<NkImplicitPrimitive> primitives;
				/** @brief Les sections de tous les lofts ; chaque loft en désigne une suite par son premier indice. */
				NkVector<NkImplicitLoftSection> loftSections;
		};

		/** @brief Les réglages du maillage d'un champ. */
		struct NkImplicitMeshParams {
				/** @brief Le pas h de la grille, en unités monde. */
				float32 cellSize = 0.05f;
				/** @brief Le nombre de pas de Newton de chaque reprojection. */
				uint32 projectionSteps = 6u;
				/** @brief Le nombre de passes de détente tangente (chacune suivie d'une reprojection). */
				uint32 relaxPasses = 2u;
				/** @brief Le plafond du nombre de nœuds de la grille (un pas trop fin est refusé, pas tronqué). */
				uint32 maxGridNodes = 16000000u;
				/**
				 * @brief Écarter les volumes trop loin pour changer le champ (même résultat au bit près, plus vite).
				 * @details Faux : chaque point évalue tous les volumes (la référence des bancs).
				 */
				bool cullFarPrimitives = true;
				/**
				 * @brief Faire partir chaque sommet du point moyen des zéros interpolés sur les arêtes de sa case.
				 * @details Faux (le défaut) : il part du centre de sa case. Mesuré sans vainqueur, d'où le défaut gardé :
				 *          sur une gélule en loft dont les bouts se ferment sur une section minuscule (un détail plus
				 *          petit qu'une case), le point moyen replie 12 faces là où le centre n'en replie aucune pour un
				 *          calage de la grille, et le centre en replie 9 contre 1 pour un autre calage. Les replis
				 *          viennent du détail sous la case, pas du départ.
				 */
				bool massPointStart = false;
				/**
				 * @brief Faire partir chaque sommet du minimum de l'erreur quadratique des plans tangents aux zéros de
				 * sa case (placement du contour dual classique), borné à la case.
				 * @details Chaque arête traversée donne un zéro (interpolé) et la normale du champ en ce zéro ; le
				 * sommet est le point le plus proche de tous ces plans à la fois, amorti vers le point moyen des zéros
				 *          (une direction que les plans ne fixent pas reste au point moyen), puis ramené dans sa case.
				 *          Il se pose ainsi SUR une arête vive ou un coin (le bord d'une lentille, d'une paupière,
				 * d'une fente) au lieu de l'arrondir. Prioritaire sur `massPointStart`. Faux (le défaut) tant que la
				 *          mesure ne le donne pas gagnant partout : voir le banc de placement du harnais.
				 */
				bool quadricStart = false;
				/**
				 * @brief Donner un sommet à chaque NAPPE d'une case, et non un seul à toute la case.
				 * @details Les zéros des arêtes d'une case se relient face par face (une face ambiguë se tranche par
				 *          le décideur asymptotique, qui ne lit que ses quatre valeurs) : deux nappes séparées, comme
				 *          les deux lèvres d'une fente ou les deux bords d'un coin de paupière plus fins qu'une case,
				 *          ont chacune leur sommet, parti du point moyen de leurs zéros. Un seul sommet les collait :
				 *          arêtes non variétés et faces retournées. Une case à une seule nappe (presque toutes) garde
				 *          exactement le départ réglé ci-dessus. Vrai (le défaut).
				 */
				bool splitSheets = true;
				/**
				 * @brief Reprendre les sommets des faces retournées : ils reviennent dans leur case (voir le détail).
				 * @details Après la détente, une face dont la normale va contre le gradient du champ en son centre
				 *          fait repartir ses quatre sommets du point moyen des zéros de leur nappe, et descendre le
				 *          gradient par pas de Newton bornés à LEUR case (jusqu'à quatre passes). Un sommet qui reste
				 *          dans sa case garde chaque face tournée dans le bon sens autour de l'arête qui l'a fait naître ;
				 *          la reprojection libre, elle, écrase plusieurs sommets sur un même pli (coin de paupière,
				 *          bout de fente, bord d'une couche). Les autres sommets ne bougent pas. Vrai (le défaut).
				 */
				bool repairFlips = true;
				/**
				 * @brief Efface les grains isolés de la grille : un nœud dont le signe diffère de ses six voisins.
				 * @details Une bulle plus petite que deux pas dans les trois directions est sous la résolution de la
				 *          grille ; gardée, elle donne une composante de six faces écrasée en un point, repliées. Le
				 *          nœud prend le signe de ses voisins. Une tige ou une feuille mince garde au moins un voisin
				 *          de son signe et n'est pas touchée. Vrai (le défaut).
				 */
				bool dropIsolatedNodes = true;
		};

		/** @brief Le maillage d'un champ : des positions, des quads, une région par sommet. */
		struct NkImplicitMesh {
				/** @brief Les sommets, sur f = 0. */
				NkVector<NkVec3f> positions;
				/** @brief Les quads, quatre indices par face, tournés vers l'extérieur (vers f > 0). */
				NkVector<uint32> quads;
				/** @brief La région de chaque sommet. */
				NkVector<uint32> regions;
				/** @brief Le pas de grille qui a servi. */
				float32 cellSize = 0.f;
		};

		/**
		 * @brief Évalue le champ en un point.
		 * @param volume La forme.
		 * @param p Le point, en coordonnées monde.
		 * @param region Reçoit, s'il est donné, la région du dernier volume d'ajout passé sous le champ en p.
		 * @return f(p) : négatif dedans, positif dehors ; un grand positif si la liste est vide.
		 */
		float32 NkImplicitEvaluate(const NkImplicitVolume &volume, const NkVec3f &p, uint32 *region = nullptr);

		/**
		 * @brief Le gradient du champ en un point, par différences centrées.
		 * @param volume La forme.
		 * @param p Le point.
		 * @param step Le demi-écart des différences, en unités monde.
		 * @return Le gradient (non unitaire).
		 */
		NkVec3f NkImplicitGradient(const NkImplicitVolume &volume, const NkVec3f &p, float32 step);

		/**
		 * @brief L'union lisse polynomiale de deux distances.
		 * @param a La première distance.
		 * @param b La seconde distance.
		 * @param k Le rayon de fondu (0 ou moins : le minimum exact).
		 * @return La distance de l'union fondue.
		 */
		float32 NkImplicitSmoothUnion(float32 a, float32 b, float32 k);

		/**
		 * @brief La boîte englobante de la forme, fondus compris.
		 * @param volume La forme.
		 * @param boundsMin Reçoit le coin minimal.
		 * @param boundsMax Reçoit le coin maximal.
		 * @return false si la forme n'a aucun volume d'ajout.
		 */
		bool NkImplicitBounds(const NkImplicitVolume &volume, NkVec3f &boundsMin, NkVec3f &boundsMax);

		/**
		 * @brief Maille la surface f = 0 en quads, sommets reprojetés puis détendus.
		 * @param volume La forme.
		 * @param params Les réglages (pas, reprojection, détente).
		 * @param out Reçoit le maillage (vidé d'abord).
		 * @param why Reçoit le refus nommé.
		 * @param cap La capacité de `why`, en octets.
		 * @return false avec un refus nommé : forme vide, volume dégénéré (rayon ou demi-axe nul, repère aplati), loft
		 *         mal formé (moins de deux sections, sections hors de la table, positions non croissantes, taille nulle,
		 *         exposant sous 1), pas nul, grille au-delà du plafond, surface absente.
		 */
		bool NkImplicitBuildMesh(const NkImplicitVolume &volume, const NkImplicitMeshParams &params,
								 NkImplicitMesh &out, char *why, uint32 cap);

		/**
		 * @brief Verse le maillage du champ dans un maillage éditable (les quads restent des quads).
		 * @param mesh Le maillage du champ.
		 * @param out Reçoit le maillage éditable (reconstruit en entier).
		 * @return false si le maillage est vide.
		 */
		bool NkImplicitMeshToEditMesh(const NkImplicitMesh &mesh, NkEditMesh &out);

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKIMPLICITVOLUME_H__
