/**
 * @file NkSandTerrain.h
 * @brief Le sol meuble : une roue laisse son ornière, et un tas s'effondre au-delà de son angle de repos.
 * @details NkTerrainSand.h : NKRenderer / Mesh
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

// =============================================================================
// UNE ROUE PASSE, LE SOL GARDE SON ORNIÈRE : ET LE TAS S'EFFONDRE AU-DELÀ DE SON
// ANGLE DE REPOS. C'est la seule promesse de ce fichier. Banc : `NkSableCheck`.
//
// ── CE FICHIER EST L'AUTRE MOITIÉ, ET LES DEUX NE SE CONFONDENT PAS ────────
// `NkTerrainSplat` fait le sable COMME COUCHE : une couleur pondérée sur une
// surface QUI NE BOUGE PAS. Son en-tête (l. 49-52) nomme lui-même ce qui manquait
// « le sable comme MATIÈRE GRANULAIRE [...] est un tout autre chantier ». Le
// voici. Les deux cohabitent : la couche dit de quoi le sol est fait, ce
// fichier-ci dit ce que le sol DEVIENT quand on marche dessus. Et l'un renseigne
// l'autre : c'est la couche ROCHE qui interdit le creusement
// (`NkSandDeformabilityFromWeights`).
//
// ── LE SOL EST UN ÉTAT, PLUS UNE IMAGE ─────────────────────────────────────
// Aujourd'hui la hauteur EST la carte de hauteurs : `NkTerrainFromLevels`
// écrit `pos.y` une fois, puis le tableau des niveaux meurt. Il n'existe AUCUNE
// fonction `NkTerrainHauteur(x, z)` à interroger : contrairement à l'eau, dont
// `NkWaterEval` est une fonction pure de (x, z, t) rappelable à chaque image.
// C'est cette différence qui décide de tout le montage ci-dessous : on n'ajoute
// pas un terme à une formule, **on ajoute une mémoire à côté de l'image**.
//
//     base[k]     la hauteur que l'image dit, en unités du monde. JAMAIS écrite
//                 après l'initialisation. C'est la promesse de NkTerrainHeightMap,
//                 et ce fichier n'a pas le droit d'y toucher.
//     depot[k]    la déformation. 0 = sol intact. < 0 = creusé. > 0 = bourrelet.
//     combine[k]  base + depot, matérialisé, parce qu'un TIERS le pointe (voir
//                 ci-dessous) et qu'un tiers ne peut pas appeler une fonction.
//
// 🔴 LE NÉGATIF CAPITAL, ET POURQUOI IL EST OBTENU PAR CONSTRUCTION.
// « Sans aucune déformation, la hauteur vaut EXACTEMENT celle de l'image, AU
// BIT. » Une implémentation naïve écrirait `base + depot` partout et s'en
// remettrait à `x + 0.0f == x`. **C'est faux dans un cas** : en IEEE-754,
// `(-0.0f) + (+0.0f) = +0.0f`, un autre motif de bits : et `hauteurMin = -0.f`
// est représentable, `FromMinMax` peut le produire. Le critère « au bit »
// tomberait alors sur un montage correct, ce qui est exactement le défaut que la
// maison a déjà payé : « un attendu en dur se périme sans prévenir et se met à
// crier rouge sur un montage correct ».
// Donc : **quand `depot[k]` vaut exactement 0.f, la valeur de base est RECOPIÉE,
// elle ne traverse aucune addition.** Le zéro n'est pas un cas particulier de la
// somme, c'est un chemin distinct. Voir `NkSandCombinedHeight`.
//
// ── CE QU'ON N'A PAS EU À ÉCRIRE : LA SURFACE REPOUSSE DÉJÀ LE CORPS ───────
// `NKCollision/NkColShapes.h:206` porte `NkShape::Heightfield3D(origin, cellX,
// cellZ, const float32 *heights, rows, cols)` et **conserve le pointeur tel
// quel** ; `NkColConcave.h:46` (`NkConvexVsHeightfield3D`) **relit ce tableau à
// chaque appel** pour en refaire deux triangles par cellule et les passer à
// GJK/EPA. Il suffit donc de lui donner `NkSandHeights(champ)` : c'est-à-dire
// `combine.Data()` : pour qu'un corps collisionne la surface DÉFORMÉE, sans une
// seule ligne de couplage dans ce fichier.
//
// 🔴 CONSÉQUENCE DURE DE CE POINTEUR NON-OWNANT : le champ **ne réalloue
// jamais** après `NkSableInit*`. `N`/`M` sont figés. Une fonction qui
// redimensionnerait le champ invaliderait en silence le collideur d'un tiers
// il n'y a donc aucune fonction de redimensionnement, et il ne faut pas en
// ajouter une sans donner au collideur un moyen d'être prévenu.
//
// ── ET LA MISE À JOUR DU MAILLAGE PASSE PAR LA PORTE QUI EXISTE ────────────
// `NkMeshSystem::UpdateVertices` (NkMeshSystem.cpp:200) a sept appelants vivants.
// Sa garde est `if (!e || !e->dynamic) return false;` : **un maillage non déclaré
// dynamique refuse la mise à jour en rendant `false`**, sans message. Les sept
// appelants gardent tous un tableau `NkVertex3D` côté processeur et le
// repoussent ; `NkSandWriteVertices` produit exactement ce tableau-là. On ne
// reconstruit PAS le `NkEditMesh` par image : `BuildFromPolygons` refait toute la
// demi-arête.
//
// ── CE QUE CE FICHIER NE FAIT PAS, ET C'EST NOMMÉ, PAS OUBLIÉ ──────────────
//  · Aucune simulation de grains individuels. Un champ de hauteur déformable
//    avec relaxation, c'est tout.
//  · Aucune érosion par l'eau, aucune poussière, aucun effacement des traces
//    avec le temps.
//  · Aucun écoulement continu sous gravité : la relaxation de l'angle de repos
//    est ITÉRATIVE ET LOCALE (quatre voisins), elle ne transporte pas de matière
//    sur de longues distances en une passe.
//  · Aucune compaction, aucune densité variable : le sable retiré réapparaît en
//    bourrelet à volume égal, il ne se tasse pas.
//  · Aucune déformation côté GPU. Le nuanceur de sommets GL de `Shaders/Terrain/`
//    déplace DÉJÀ Y depuis une carte de hauteurs en texture (dénoncé dans
//    `NkTerrainSplat.h`, note 3) : c'est un SECOND chemin, non arbitré. Activer
//    les deux déplacerait deux fois. On ne l'active pas.
//  · Un second passage EXACTEMENT au même endroit ne creuse pas davantage
//    (`NkSandCapsuleFootprint` prend un minimum, il n'accumule pas) : c'est
//    délibéré, sinon un trajet fait de segments qui se recouvrent creuserait
//    proportionnellement au recouvrement, donc à la discrétisation. Le vrai
//    tassement progressif multi-passages n'est pas écrit.
// =============================================================================
#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKSANDTERRAIN_H__
#define __NKENTSEU_NKRENDERER_NKSANDTERRAIN_H__

#include "NkTerrainSplat.h"

namespace nkentseu {
	namespace renderer {

		// ── POURQUOI UN STATUT NOMMÉ ────────────────────────────────────────
		/// @brief Même raison que `NkTerrainStatus` : un `false` rendrait « le champ
		/// n'est pas initialisé » indiscernable de « tes dimensions ne collent
		/// pas au maillage », et l'appelant retomberait sur « ça n'a pas marché ».
		enum class NkSandStatus : uint8 {
			NK_SandStatus_OK = 0, ///< Succès.
			NK_SandStatus_Invalid_Field,		   ///< N < 2, M < 2, ou tableaux non alloués
			NK_SandStatus_Incompatible_Dimensions, ///< le maillage / le tableau n'a pas N*M éléments
			NK_SandStatus_Parameter_Out_Of_Range,  ///< pas <= 0, angle hors [0,90], aire <= 0…
		};

		/// @brief Le nom lisible d'un statut.
		/// @param s Statut.
		/// @return Le nom, texte statique.
		const char *NkSandStatusName(NkSandStatus s);

		// ═══════════════════════════════════════════════════════════════════
		//  LES PARAMÈTRES DU LIT GRANULAIRE
		// ═══════════════════════════════════════════════════════════════════
		/// @brief Les paramètres du lit de sable.
		struct NkTerrainSandParams {
				// ── PORTANCE ET RAIDEUR : DEUX GRANDEURS, PAS UNE ───────────
				// Un seul « coefficient d'enfoncement » ne saurait pas dire la
				// différence entre « le sol tient » et « le sol cède lentement ».
				// Ici la loi est écrite, et exposée plus bas pour qu'un banc
				// calcule l'attendu SANS redemander au champ ce qu'il vérifie :
				//
				//     pression p  = masse * gravite / contactArea      [Pa]
				//     enfoncement = 0                       si p <= portance
				//                 = (p - portance) / raideur  sinon    [m]
				//
				// `portance` est la pression que le lit porte sans céder ;
				// `raideur` est la pression supplémentaire par mètre d'enfoncement.
				// Ordres de grandeur d'un sable sec meuble : portance quelques
				// kPa, raideur quelques dizaines de kPa/m. ⚠️ NON TRANCHÉ : les
				// valeurs exactes sont les yeux de Rodolf, pas une mesure.
				float32 portance = 6000.f; ///< Pa
				float32 raideur = 60000.f; ///< Pa/m
				float32 gravity = 9.81f;   ///< m/s²

				// Garde-fou d'enfoncement. Sans lui, une masse absurde ferait un
				// puits traversant le terrain, et l'image ne dirait pas pourquoi.
				float32 enfoncementMax = 0.5f; ///< m

				// ── L'ANGLE DE REPOS : CE QUI SÉPARE DU SABLE D'UNE PÂTE ────
				/// @brief Une pâte à modeler tient n'importe quelle pente. Du sable non :
				/// au-delà de son angle de repos, le tas S'EFFONDRE. 30-35° pour du
				/// sable sec ; 33 par défaut.
				float32 reposeAngleDeg = 33.f;

				/// @brief Fraction de l'excès transférée à chaque itération et par paire
				/// de voisins. 1.0 nivellerait la paire d'un coup, mais chaque
				/// cellule a QUATRE voisins : quatre transferts pleins sur la même
				/// cellule dans la même itération la feraient osciller. 0.5 est la
				/// valeur stable usuelle ; elle est exposée pour être mutée.
				float32 relaxationFactor = 0.5f;

				// ── LE CRITERE D'ARRET, ET POURQUOI IL EXISTE ──────────────
				/// @brief 🔴 MESURÉ LE 14/09, PREMIÈRE EXÉCUTION DU BANC, ET C'ÉTAIT UN
				/// VRAI DÉFAUT. Sans tolérance, la relaxation NE S'ARRÊTE JAMAIS :
				/// chaque passe ne retire qu'une FRACTION de l'excès, donc l'écart
				/// à `dhMax` décroît géométriquement sans jamais l'atteindre. Le
				/// banc a mesuré 33,0003° après 4000 itérations, plafond atteint
				/// et c'est le critère « converge = s'arrête AVANT le plafond » qui
				/// l'a dit. Un banc qui se serait contenté de « pente <= 33° + un
				/// peu » aurait rendu vert sur une boucle qui ne termine pas.
				///
				/// La tolérance est RELATIVE à `dhMax`, jamais absolue : un seuil
				/// en mètres se périmerait dès qu'on change le pas ou l'angle.
				/// Conséquence exposée, et le banc la calcule au lieu de la croire :
				///     pente finale <= atan(dhMax * (1 + tolérance) / pas)
				///
				/// ⚠️ CAS LIMITE NOMMÉ : avec `reposeAngleDeg = 0`, `dhMax` vaut 0 et
				/// la tolérance relative vaut 0 aussi : la relaxation converge alors
				/// asymptotiquement vers une nappe parfaitement plate sans jamais
				/// terminer, et s'arrête au plafond d'itérations. C'est correct
				/// mathématiquement ; ce n'est pas un réglage de production, c'est
				/// le contre-négatif du banc.
				float32 toleranceExcesRelative = 1e-3f;

				// ── LES DIAGONALES, ET C'EST UNE IMAGE QUI LES A EXIGÉES ───
				/// @brief 🔴 MESURÉ LE 14/09. Avec les QUATRE voisins seuls, la matière
				/// ne peut descendre que selon les axes : un cône posé s'effondre
				/// en **PYRAMIDE CARRÉE**. Tous les nombres du banc étaient verts
				/// pente finale 33,03°, volume conservé à 1e-6, convergence en
				/// 830 itérations : et aucun d'eux ne pouvait voir la forme. C'est
				/// l'image oblique qui l'a montrée, en une seconde.
				/// « 138 critères verts ne voyaient pas trois infidélités que les
				/// images ont montrées en une minute. » En voici une quatrième.
				///
				/// Avec les diagonales, la distance entre voisins vaut
				/// sqrt(pasX² + pasZ²) et le dénivelé toléré suit : c'est le MÊME
				/// angle, sur une base plus longue. Une diagonale qui réutiliserait
				/// `dhMax` du pas droit tolèrerait un angle plus FAIBLE en
				/// diagonale, et l'on aurait déplacé l'artefact au lieu de le
				/// réduire.
				///
				/// ⚠️ CE QUE ÇA CORRIGE, ET CE QUE ÇA NE CORRIGE PAS : mesuré sur
				/// image, pas prédit. Le carré est devenu un OCTOGONE : la symétrie
				/// passe de 4 à 8, elle ne devient pas circulaire. C'est une limite
				/// du VOISINAGE, pas du réglage : une isotropie complète demanderait
				/// un stencil plus large, qui n'est pas écrit. La carte vue de
				/// dessus, elle, est ronde : l'octogone ne se lit que sur les
				/// facettes de l'ombrage oblique. Les deux faits sont vrais, et le
				/// second n'annule pas le premier.
				///
				/// Laissé réglable pour que l'anisotropie soit MUTABLE : c'est le
				/// seul moyen de prouver que ce champ sert à quelque chose.
				bool diagonales = true;

				// ── LE BOURRELET, EN FRACTION ET JAMAIS EN UNITÉS ───────────
				/// @brief Rayon extérieur du bourrelet, en multiple de la demi-largeur de
				/// l'empreinte. Une valeur en mètres se périmerait dès qu'on change
				/// la taille de la roue. 1 = pas de bourrelet du tout (le volume
				/// retiré disparaîtrait : la conservation deviendrait invérifiable,
				/// c'est pourquoi le défaut est > 1).
				float32 rimWidth = 1.8f;
		};

		// ── LA LOI D'ENFONCEMENT, EXPOSÉE ───────────────────────────────────
		/// @brief Publique et `inline` pour la même raison que
		/// `NkTerrainHeightFromLevel` : un banc doit calculer l'attendu avec
		/// EXACTEMENT cette arithmétique, sans la recopier.
		inline float32 NkSableEnfoncement(const NkTerrainSandParams &p, float32 masseKg, float32 contactArea) {
			if (contactArea <= 0.f || p.raideur <= 0.f || masseKg <= 0.f)
				return 0.f;
			const float32 pression = masseKg * p.gravity / contactArea;
			if (pression <= p.portance)
				return 0.f;
			float32 d = (pression - p.portance) / p.raideur;
			if (d > p.enfoncementMax)
				d = p.enfoncementMax;
			return d;
		}

		// ── LA LOI DU TALUS, EXPOSÉE ────────────────────────────────────────
		/// @brief Dénivelé maximal toléré entre deux cellules voisines distantes de `pas` :
		///     dhMax = pas * tan(angleRepos)
		/// Au-delà, la relaxation transfère de la matière du haut vers le bas.
		///
		/// 🔴 LE PIÈGE DE 90° EST RÉEL ET IL EST À L'ENVERS DE L'INTUITION.
		/// Le négatif exigé est « angle de repos à 90° -> le tas NE s'effondre
		/// PAS ». On serait tenté d'écrire `pas * tanf(rad(90))` et de laisser
		/// l'infini faire le travail. Or π/2 n'est pas représentable en float32 :
		/// `tanf(1.5707964f)` rend un nombre fini ÉNORME **et de signe non garanti**
		/// selon la bibliothèque mathématique. Un dhMax négatif rendrait TOUTE
		/// paire excédentaire : le négatif ne se contenterait pas d'échouer, il
		/// s'inverserait : le tas s'effondrerait totalement là où on exige qu'il
		/// ne bouge pas. Le garde est donc explicite, dans le .cpp, et il est
		/// nommé ici pour que personne ne le retire en le croyant décoratif.
		float32 NkSableDeniveleMax(const NkTerrainSandParams &p, float32 pas);

		/// @brief La pente que la relaxation GARANTIT, en degrés : c'est-à-dire l'angle de
		/// repos élargi de la tolérance d'arrêt. Exposée pour que le banc calcule
		/// son attendu au lieu de le recopier ; un attendu en dur se périmerait dès
		/// qu'on touche `toleranceExcesRelative` ou le pas.
		float32 NkSablePenteGarantieDeg(const NkTerrainSandParams &p, float32 pas);

		// ═══════════════════════════════════════════════════════════════════
		//  LE CHAMP
		// ═══════════════════════════════════════════════════════════════════
		/// @brief Le champ de sable sur une grille.
		struct NkTerrainSand {
				uint32 N = 0, M = 0; ///< figés après l'init (voir l'en-tête)
				float32 pasX = 1.f, pasZ = 1.f; ///< Pas de la grille en X et en Z.
				float32 x0 = 0.f, z0 = 0.f; ///< coin (i=0, j=0), convention de NkTerrainHeightMap

				NkVector<float32> base;	   ///< hauteur du monde dite par l'image : JAMAIS réécrite
				NkVector<float32> deposit;   ///< déformation ; 0.f exactement = intact
				NkVector<float32> combine; ///< base (+ depot) : c'est CE tableau que le collideur pointe

				// 🔴 `combine` EST UN CACHE, ET LES FONCTIONS DE CE FICHIER SONT
				// LES SEULES À LE TENIR À JOUR. Écrire directement dans `depot`
				// sans réécrire `combine` laisse un collideur : qui, lui, pointe
				// sur `combine` : sur une surface d'hier, SANS AUCUN MESSAGE. Le
				// banc a dû prendre cette précaution pour ses propres mutations ;
				// c'est écrit ici pour que personne d'autre ne la redécouvre.
				// Un appelant qui veut vraiment écrire à la main repasse par
				// `NkSandCombinedHeight(base[k], depot[k])` sur chaque cellule
				// touchée : la même fonction, jamais une addition.

				// ── LA DÉFORMABILITÉ, ET POURQUOI ELLE EST CONTINUE ────────
				/// @brief 1 = sable pur, 0 = roche indéformable. Pas un booléen : la
				/// splatmap donne des poids continus, et un seuil binaire ferait
				/// apparaître un escalier là où la matière change graduellement.
				/// La roche PURE donne exactement 0.f, donc « aucun creusement »
				/// reste mesurable au bit.
				NkVector<float32> deformabilite;

				/// @brief Le nombre de cases.
				/// @return N fois M.
				uint32 Size() const {
					return N * M;
				}

				/// @brief Dit si le champ est utilisable.
				/// @return Vrai s'il est alloué et cohérent.
				bool Valid() const {
					return N >= 2u && M >= 2u && base.Size() == (usize)(N * M) && deposit.Size() == (usize)(N * M) &&
						   combine.Size() == (usize)(N * M) && deformabilite.Size() == (usize)(N * M);
				}
		};

		// ── LA COMBINAISON, ET SON CHEMIN ZÉRO DISTINCT ─────────────────────
		/// @brief Voir le 🔴 de l'en-tête : le zéro ne traverse aucune addition.
		inline float32 NkSandCombinedHeight(float32 base, float32 deposit) {
			return (deposit == 0.f) ? base : (base + deposit);
		}

		/// @brief Hauteur combinée d'une cellule. `i` = colonne (0..N-1), `j` = ligne.
		inline float32 NkSandHeight(const NkTerrainSand &c, uint32 i, uint32 j) {
			const uint32 k = j * c.N + i;
			return NkSandCombinedHeight(c.base[k], c.deposit[k]);
		}

		/// @brief Le tableau que `NkShape::Heightfield3D` doit recevoir. Nommé plutôt que
		/// laissé à `combine.Data()` : c'est un CONTRAT (non-ownant, non réalloué),
		/// et un contrat se nomme.
		inline const float32 *NkSandHeights(const NkTerrainSand &c) {
			return c.combine.Data();
		}

		// ═══════════════════════════════════════════════════════════════════
		//  INITIALISATION
		// ═══════════════════════════════════════════════════════════════════

		/// @brief Depuis les niveaux bruts, avec la MÊME loi et les MÊMES conventions
		/// d'origine que `NkTerrainFromLevels` (x0/z0 centrés ou non).
		NkSandStatus NkSandInitFromLevels(const float32 *levels, uint32 N, uint32 M, const NkTerrainParams &p,
										  NkTerrainSand &out);

		// ── ADOPTER LA BASE DU MAILLAGE, ET POURQUOI CETTE PORTE EXISTE ─────
		/// @brief `NkSandInitFromLevels` RECALCULE `hauteurMin + niveau * pas`. Le
		/// compilateur a le droit de fusionner cette expression en un FMA dans une
		/// unité de compilation et pas dans l'autre : les deux résultats
		/// différeraient alors d'un ULP, et le négatif capital tomberait pour une
		/// raison qui n'a rien à voir avec le sable. Cette fonction RECOPIE les
		/// hauteurs du maillage au lieu de les recalculer : la base devient
		/// bit-identique par construction, quelle que soit la façon dont le
		/// maillage a été produit. C'est le chemin que le banc emprunte.
		/// Le maillage doit avoir exactement N*M sommets, dans l'ordre des pixels.
		NkSandStatus NkSandAdoptMeshBase(const NkEditMesh &mesh, NkTerrainSand &field);

		// ── LA ROCHE N'EST PAS DÉFORMABLE ───────────────────────────────────
		/// @brief `deformabilite[k] = 1 - poids[k].w[NK_TerrainCouche_Roche]`.
		///
		/// ⚠️ CORRECTION D'UN ÉNONCÉ DU CANAL, ET ELLE COMPTE. Le lot demande
		/// « corps posé sur de la ROCHE (couche 0 dominante) -> aucun creusement ».
		/// **La roche n'est pas la couche 0.** `NkTerrainSplat.h` l. 68-73 :
		/// `NK_TerrainCouche_Herbe = 0`, `NK_TerrainCouche_Terre = 1`, `NK_TerrainCouche_Roche = 2`,
		/// `NK_TerrainCouche_Neige = 3` : et cet ordre n'est pas inventé, il vient des
		/// commentaires de prises du nuanceur GL qui fait foi. Coder « couche 0 »
		/// aurait rendu l'HERBE indéformable et la ROCHE molle, avec un banc vert.
		NkSandStatus NkSandDeformabilityFromWeights(const NkTerrainWeights *weights, uint32 weightCount,
													NkTerrainSand &field);

		/// @brief Pose une déformabilité uniforme (bancs, sols d'une seule matière).
		NkSandStatus NkSableDeformabiliteUniforme(NkTerrainSand &field, float32 value);

		/// @brief Remet `depot` à zéro EXACT et recalcule `combine`. Le sol redevient
		/// l'image, au bit.
		NkSandStatus NkSandReset(NkTerrainSand &field);

		// ═══════════════════════════════════════════════════════════════════
		//  UN CORPS CREUSE
		// ═══════════════════════════════════════════════════════════════════

		// ── UNE SEULE FORME D'EMPREINTE : LA CAPSULE ────────────────────────
		// Un appui statique et une trace de roue sont la MÊME chose à un degré de
		// liberté près : la capsule (segment A->B, demi-largeur `halfWidth`).
		// A == B redonne le disque. Deux fonctions auraient divergé au premier
		// correctif ; il n'y en a qu'une, et `NkSandFootprint` est un appel.
		//
		// Profil de creusement, en distance NORMALISÉE q = dist(P, segment) /
		// halfWidth :
		//     q <= 1 : creuse = profondeur * (1 - NkTerrainLisser(q, 0, 1))
		//     q >  1 : rien
		// `NkTerrainLisser` est le smoothstep DÉJÀ écrit dans `NkTerrainSplat.h`
		// réutilisé et non recopié, précisément pour que l'attendu d'un banc se
		// calcule avec la même fonction que le code.
		//
		// 🔴 LE CREUSEMENT PREND UN MINIMUM, IL N'ACCUMULE PAS.
		//     depot[k] <- min(depot[k], -creuse)
		// La profondeur est comptée DEPUIS LA BASE, jamais depuis la surface
		// courante. Sans ce minimum, un trajet découpé en segments qui se
		// recouvrent creuserait proportionnellement au recouvrement : c'est-à-dire
		// que le résultat dépendrait de la DISCRÉTISATION de l'appelant, et pas de
		// la physique. Le prix est nommé dans l'en-tête : un second passage au
		// même endroit ne creuse pas davantage.
		//
		// ── LA MATIÈRE RETIRÉE REVIENT EN BOURRELET, À VOLUME ÉGAL ─────────
		/// @brief Deuxième passe, dans l'anneau 1 < q <= rimWidth, de poids
		/// `1 - NkTerrainLisser(q, 1, rimWidth)` (1 au bord de l'empreinte,
		/// 0 au bord extérieur), pondéré par la déformabilité. Le volume ajouté
		/// vaut le volume retiré : c'est ce qui fait les deux crêtes de part et
		/// d'autre d'une ornière, et c'est un critère mesurable
		/// (`NkSandDepositVolume` avant / après).
		/// Si l'anneau est entièrement de la roche, la somme des poids est nulle :
		/// le volume est alors PERDU, et la fonction le dit en rendant le volume
		/// effectivement redéposé dans `outVolumeRedepose`. On ne le cache pas.
		///
		/// `outVolumeRetire` / `outVolumeRedepose` : m³, facultatifs.
		NkSandStatus NkSandCapsuleFootprint(NkTerrainSand &field, const NkTerrainSandParams &p, float32 ax, float32 az,
											float32 bx, float32 bz, float32 halfWidth, float32 depth,
											float32 *outVolumeRetire = nullptr, float32 *outVolumeRedepose = nullptr);

		/// @brief Appui statique : la capsule dégénérée.
		inline NkSandStatus NkSandFootprint(NkTerrainSand &field, const NkTerrainSandParams &p, float32 cx, float32 cz,
											float32 radius, float32 depth, float32 *outVolumeRetire = nullptr,
											float32 *outVolumeRedepose = nullptr) {
			return NkSandCapsuleFootprint(field, p, cx, cz, cx, cz, radius, depth, outVolumeRetire, outVolumeRedepose);
		}

		// ── LA ROUE ─────────────────────────────────────────────────────────
		/// @brief L'enfoncement n'est pas donné : il est CALCULÉ par `NkSableEnfoncement`
		/// à partir de la masse portée par la roue et de son aire de contact
		/// `contactArea = 2 * halfWidth * contactLength`. L'appelant ne peut
		/// donc pas inventer une profondeur ; c'est ce qui rend (s2) dérivable.
		/// `outEnfoncement`, quand il est fourni, reçoit la profondeur retenue :
		/// un banc doit pouvoir confronter le nombre utilisé à celui qu'il a
		/// calculé lui-même, et non le supposer.
		NkSandStatus NkSablePassageRoue(NkTerrainSand &field, const NkTerrainSandParams &p, float32 ax, float32 az,
										float32 bx, float32 bz, float32 halfWidth, float32 contactLength,
										float32 masseKg, float32 *outEnfoncement = nullptr,
										float32 *outVolumeRetire = nullptr, float32 *outVolumeRedepose = nullptr);

		// ═══════════════════════════════════════════════════════════════════
		//  LE TALUS NATUREL
		// ═══════════════════════════════════════════════════════════════════

		// ── RELAXATION DE L'ANGLE DE REPOS ──────────────────────────────────
		/// @brief Huit voisins (quatre droits + quatre diagonaux, voir `diagonales`).
		/// Pour chaque paire, si |h_haut - h_bas| > dhMax(distance), on transfère
		/// `(excès) * 0.5 * relaxationFactor * min(def_i, def_j)` du haut vers le
		/// bas : le facteur étant divisé par deux quand les diagonales sont
		/// actives, puisque chaque cellule participe alors à huit paires au lieu
		/// de quatre ; sans cette division elle pourrait dépasser et osciller.
		///
		/// ⚠️ JACOBI, PAS GAUSS-SEIDEL. Les deltas sont accumulés dans un tampon
		/// et appliqués À LA FIN de l'itération. En place, le résultat dépendrait
		/// de l'ORDRE de parcours de la grille : un tas parfaitement symétrique
		/// s'effondrerait de biais, et personne ne saurait dire si c'est la
		/// physique ou la boucle. Le prix est une passe de mémoire de plus.
		/// Bénéfice second, et il est mesurable : chaque transfert retire x d'un
		/// côté et ajoute x de l'autre, donc **le volume est conservé par
		/// construction** : la relaxation ne crée ni ne détruit de sable.
		///
		/// S'arrête dès qu'une itération ne trouve plus aucun excès AU-DELÀ DE LA
		/// TOLÉRANCE (voir `toleranceExcesRelative`, et le défaut qu'elle corrige).
		/// Rend le NOMBRE D'ITÉRATIONS RÉELLEMENT EXÉCUTÉES : un banc qui lirait 0
		/// saurait que rien n'a bougé, au lieu de croire à une convergence
		/// immédiate ; et un banc qui lit le PLAFOND sait qu'il n'y a PAS eu
		/// convergence, quel que soit le bel angle final.
		/// `outPenteMaxDeg` reçoit la pente maximale APRÈS relaxation.
		uint32 NkSableRelaxer(NkTerrainSand &field, const NkTerrainSandParams &p, uint32 iterationsMax,
							  float32 *outPenteMaxDeg = nullptr);

		// ── MESURER LA PENTE, ET MESURER LA CONDITION D'ESSAI ───────────────
		/// @brief Pente maximale de la surface COMBINÉE, en degrés, sur les paires de
		/// voisins. C'est ce qui juge (s3) : et c'est aussi ce qui doit être
		/// mesuré sur le terrain NU avant de poser le tas : « un banc a mesuré une
		/// pente de 10 degrés sur un sol parfaitement plat ».
		float32 NkSablePenteMaxDeg(const NkTerrainSand &field);

		/// @brief Volume total du dépôt (m³, signé : négatif si on a plus creusé que
		/// déposé). `somme(depot[k]) * pasX * pasZ`.
		float32 NkSandDepositVolume(const NkTerrainSand &field);

		/// @brief Pose un cône de sable de hauteur `hauteur` et de rayon `rayon` centré en
		/// (cx, cz). Sert au négatif de (s3) : un cône plus raide que l'angle de
		/// repos DOIT s'effondrer. La pente initiale est `atan(hauteur / rayon)`
		/// dérivable, donc le banc sait ce qu'il a posé avant de mesurer.
		NkSandStatus NkSandPlaceCone(NkTerrainSand &field, float32 cx, float32 cz, float32 radius, float32 height);

		// ═══════════════════════════════════════════════════════════════════
		//  RENDRE VISIBLE
		// ═══════════════════════════════════════════════════════════════════

		/// @brief Réécrit le seul `.y` des sommets d'un tableau de N*M `NkVertex3D` : le
		/// tableau que les sept appelants de `NkMeshSystem::UpdateVertices`
		/// gardent côté processeur. Ne touche ni X, ni Z, ni UV, ni couleur.
		NkSandStatus NkSandWriteVertices(const NkTerrainSand &field, NkVertex3D *vertices, uint32 vertexCount);

		/// @brief Réécrit le `.y` des sommets du maillage éditable puis recalcule les
		/// normales (sans quoi l'ornière serait creusée mais éclairée comme un
		/// sol plat : c'est-à-dire invisible).
		NkSandStatus NkSandApplyToMesh(const NkTerrainSand &field, NkEditMesh &mesh);

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKSANDTERRAIN_H__
