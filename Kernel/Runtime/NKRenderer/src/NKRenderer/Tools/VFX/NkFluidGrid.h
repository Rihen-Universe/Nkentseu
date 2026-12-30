/**
 * @file NkFluidGrid.h
 * @brief La fumée : un fluide eulérien sur grille 3D (advection semi-lagrangienne puis projection de la
 *        pression).
 * @details MÉTHODE : Jos STAM, « Stable Fluids », SIGGRAPH 1999, p. 121-128, advection
 *          SEMI-LAGRANGIENNE (inconditionnellement stable) + PROJECTION de pression
 *          (décomposition de Helmholtz-Hodge, § 2.3 : on retranche le gradient du champ
 *          de pression qui annule la divergence). Flottabilité et champs de fumée :
 *          Ronald FEDKIW, Jos STAM, Henrik Wann JENSEN, « Visual Simulation of Smoke »,
 *          SIGGRAPH 2001, p. 15-22 : équation (8) :
 *              f_flottabilité = -alpha * s * ŷ + beta * (T - T_ambiante) * ŷ
 *          où s est la densité de fumée et T la température.
 *
 *          ⚠️ CE QUE CE FICHIER N'EST PAS : `NkGrid3D` (NKRHI/Tools/Grid3D) est la GRILLE
 *          DE SOL DU VIEWPORT (lignes, axes, fondu) : un décor, pas un solveur. Le nom
 *          est le même, l'objet n'a rien à voir. Mesuré le 05/09 avant d'écrire ici.
 *
 *          ⚠️ POURQUOI PAS LE NOYAU DE PROJECTION DU DFSPH : mesuré le 05/09 (§ « ce qui
 *          existe »). `NkSPHSolver` n'expose AUCUN solveur de Poisson réutilisable : sa
 *          « projection » DFSPH est une correction de vitesse par facteur alpha_i sur des
 *          listes de VOISINES, écrite en ligne dans `StepOnce`, sans matrice ni
 *          Laplacien. Ici la discrétisation est un Laplacien à 6 voisins sur grille
 *          régulière : c'est un AUTRE opérateur. Le partage sera le stockage GPU (SSBO),
 *          pas le noyau. Dit plutôt que supposé.
 *
 *          GRILLE : COLOCALISEE (tout au centre de cellule, comme le code de référence de
 *          Stam), (nx+2) x (ny+2) x (nz+2) : une COUCHE DE BORD sur chaque face. La
 *          POPULATION que les témoins comptent est l'INTÉRIEUR : nx*ny*nz cellules. La
 *          résolution est pilotée par `cellSize` (m), jamais par un nombre figé.
 *
 *          🔴 CE QUE LA GRILLE COLOCALISEE COUTE, MESURE LE 05/09 : a lire avant de croire
 *          qu'un solveur de pression qui converge rend la divergence nulle.
 *          La projection resout lap(p) = -div avec le Laplacien a 6 voisins de PAS 1.
 *          Mais quand on retranche le gradient CENTRE, la divergence CENTREE de la
 *          vitesse corrigee fait apparaitre p[i+2] - 2p[i] + p[i-2] : un Laplacien de
 *          PAS 2. Les deux operateurs ne sont pas le meme -- la grille se decouple en
 *          sous-reseaux pair/impair (le mode « damier » classique). CONSEQUENCE MESUREE :
 *          on a force le solveur a converger 78 fois plus loin (residu max 3,175e-6 ->
 *          4,075e-8 m/s, 35 -> 180 balayages, puis 4 000 balayages), et le rapport
 *          |div|*h / |u| n'a PAS bouge : 5,4084 % -> 5,4070 % -> 5,4070 %. Le temoin (b)
 *          est donc ROUGE par la DISCRETISATION, pas par le solveur, et une iteration de
 *          plus n'y changera rien. Le correctif est nomme et NON FAIT : la grille
 *          DECALEE (MAC) de Harlow & Welch, « Numerical Calculation of Time-Dependent
 *          Viscous Incompressible Flow of Fluid with Free Surface », Physics of Fluids 8,
 *          1965, p. 2182-2189 -- ou la divergence et le Laplacien sont adjoints exacts.
 *          C'est la grille qu'utilise Fedkiw, Stam & Jensen 2001 ; le code de
 *          demonstration de Stam 1999, lui, est colocalise comme ici.
 *
 *          📌 LA BASCULE EST PRE-ENREGISTREE (2026-09-07) : seuils, controles d'instrument
 *          a refaire dans le nouveau repere, et liste des temoins qui DOIVENT changer de
 *          valeur -- tout est ecrit AVANT la premiere ligne de code, dans
 *          PLAN_GRILLE_MAC.md, a cote de ce fichier. Ce qui ne traverse pas un renvoi et
 *          doit donc etre lu ICI, ce sont les DEUX choses qui decident :
 *            (1) LE CRITERE DECISIF. Sur une grille decalee, l'operateur de divergence et
 *                le Laplacien de pression sont ADJOINTS EXACTS : la divergence residuelle
 *                cesse d'avoir un plancher de discretisation et devient bornee par la
 *                TOLERANCE. Donc la contre-epreuve du plancher DOIT CHANGER DE VERDICT --
 *                resserrer la tolerance doit faire BOUGER le rapport, ce qu'elle ne fait
 *                pas aujourd'hui. Seuil fixe d'avance : rapport(200,1e-4)/rapport(4000,
 *                1e-8) >= 10, alors qu'il vaut 1,00013 (eps=0) et 1,00005 (eps=8) ici.
 *            (2) CE QU'ELLE NE CORRIGE PAS : la MASSE. L'advection reste
 *                semi-lagrangienne a interpolation trilineaire, et la perte de 45,9 % est
 *                SPATIALE (mesure : diviser le pas de temps par 4 ne la change pas).
 *                Promettre que la grille decalee la repare serait promettre ce qu'on ne
 *                livre pas ; son correctif reste l'advection conservative en flux.
 *          (Hypothese ECARTEE en chemin : « c'est la couche collee aux parois ». Faux --
 *          mesure sur l'interieur STRICT, qui ne touche aucune paroi : 0,417 % contre
 *          0,389 % sur tout l'interieur. Le defaut est partout, pas au bord.)
 *
 *          ORDRE D'UN PAS (Stam 1999, § 2.2, adapté fumée par Fedkiw 2001) :
 *            1. sources (densité, température, carburant) : Emit*()
 *            2. forces  : flottabilité (Fedkiw eq. 8) + gravité de la fumée froide
 *            3. advection de la VITESSE (semi-lagrangienne)
 *            4. PROJECTION (Poisson, Gauss-Seidel, résidu et itérations MESURÉS)
 *            5. advection des SCALAIRES (densité, température, carburant)
 *            6. dissipation
 *
 *          ZÉRO STL : NkVector (NKContainers), fonctions de NKMath. Aucun std::.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKFLUIDGRID_H__
#define __NKENTSEU_NKRENDERER_NKFLUIDGRID_H__
#include "NKContainers/Sequential/NkVector.h"
#include "NKMath/NKMath.h"
#include "NKMath/NkIForceField.h" // le CONTRAT du vent, partage avec le tissu et le SPH (newtons)

namespace nkentseu {
	namespace renderer {

		// =====================================================================
		/// @brief LIMITEUR DE FLUX : l'ORDRE SUPÉRIEUR de l'advection conservative.
		/// Van LEER, « Towards the Ultimate Conservative Difference Scheme V »,
		/// JCP 32, 1979 ; SWEBY, SIAM J. Numer. Anal. 21(5), 1984.
		/// Pré-enregistrement complet : PLAN_ORDRE_SUPERIEUR.md.
		///
		/// Le donor-cell d'ordre 1 DIFFUSE, de D = (u·h/2)(1 − CFL). Mesuré le
		/// 12/09 : ce prix vaut `Tmax / 3,18` sur la scène (e), et il ne vient
		/// PAS d'un réglage : faire varier la cible de sous-cyclage de 0,40 à
		/// 1,20 ne déplace Tmax que de 2,1 %. On ajoute donc sur CHAQUE FACE un
		/// second flux, dit ANTIDIFFUSIF, qui annule l'erreur en O(h) :
		///     F = F_donor + 0.5·|c|·(1 − |c|)·psi(r)·(phi[i] − phi[i-1])
		/// avec `c` le Courant LOCAL de la face et `r` le rapport du gradient
		/// AMONT au gradient local. `psi = 1` redonne exactement Lax-Wendroff.
		///
		/// ⚠️ SANS limiteur, l'ordre 2 OSCILLE et fabrique des densités
		/// NÉGATIVES : c'est le théorème de Godunov, pas un défaut de portage.
		/// `Aucun` est donc gardé et CODÉ EXPRÈS comme TÉMOIN NÉGATIF du banc :
		/// il conserve la masse AUSSI EXACTEMENT que les autres tout en étant
		/// faux, et c'est lui qui prouve que le détecteur de densité négative
		/// sait rendre autre chose que zéro.
		enum class NkFluidFluxLimiter : uint8 {
			/// @brief L'EXISTANT, et le DÉFAUT : donor-cell nu. Ce mode n'emprunte
			/// même pas le code d'ordre supérieur : il appelle la fonction
			/// d'origine, INTACTE, pour que « les chiffres d'aujourd'hui au
			/// bit » se lise dans le diff avant d'être mesuré.
			NK_FluidFluxLimiter_Order_1 = 0,
			/// @brief Lax-Wendroff NU. ⚠️ TÉMOIN NÉGATIF, jamais un réglage.
			NK_FluidFluxLimiter_None = 1,
			/// @brief Le plus prudent : min(|d|, |du|). Diffuse plus que van Leer.
			NK_FluidFluxLimiter_Min_Mod = 2,
			/// @brief Van Leer 1979 : lisse, différentiable, le choix par défaut de
			/// la littérature quand il faut en choisir un seul.
			NK_FluidFluxLimiter_Van_Leer = 3,
			/// @brief Roe 1986 : le plus raide des limiteurs TVD ; il raidit les
			/// fronts, au risque de les « escaliériser ».
			NK_FluidFluxLimiter_Superbee = 4
		};

		// =====================================================================
		// Paramètres : la résolution vient de cellSize, pas d'un compte de cellules
		// =====================================================================
		/// @brief Les paramètres d'une grille de fluide, de fumée et de feu.
		struct NkFluidGridParams {
				/// @brief Domaine (m) et taille de cellule (m). nx = ceil((max.x-min.x)/cellSize), etc.
				math::NkVec3f boundsMin = {-0.5f, 0.f, -0.5f};
				math::NkVec3f boundsMax = {0.5f, 2.f, 0.5f}; ///< Coin maximal du volume simulé.
				float32 cellSize = 0.05f; ///< Côté d'une cellule.

				// FLOTTABILITÉ : Fedkiw, Stam & Jensen 2001, eq. (8).
				// buoyancyBeta <= 0 => BOUSSINESQ : beta = gravity / ambientTemperature,
				// c'est-à-dire l'accélération d'Archimède a = g (T - T_amb) / T_amb pour un
				// gaz parfait à pression constante. Le témoin (c) compare à CETTE loi.
				float32 ambientTemperature = 300.f; ///< K
				float32 gravity = 9.81f;			///< m/s^2
				/// @brief Flottabilité due à la température, nulle ou moins pour l'approximation de Boussinesq.
				float32 buoyancyBeta = -1.f;		// <= 0 : Boussinesq (g / T_amb), en m/(s^2 K)
				float32 buoyancyAlpha = 0.f;		///< poids de la densité (fumée qui pèse), m/s^2 par unité de densité

				/// @brief DISSIPATION (1/s) : d <- d * exp(-diss * dt). 0 = aucune (témoin de masse).
				float32 densityDissipation = 0.f;
				float32 temperatureDissipation = 0.f; ///< Perte de température par seconde.

				/// @brief PROJECTION : Gauss-Seidel SUR-RELAXÉ (SOR). On sort dès que le résidu max
				/// passe sous `pressureTolerance * résidu de départ` ; le nombre d'itérations
				/// réellement faites et le résidu final sont dits dans les stats.
				/// MESURÉ le 05/09 : sans sur-relaxation (omega = 1), 80 balayages laissaient
				/// 0,90 % de divergence résiduelle sur 40^3 : le témoin (b) rougissait à cause
				/// du SOLVEUR, pas de la formulation.
				uint32 pressureIterations = 400;
				float32 pressureTolerance = 1.0e-3f; ///< RELATIF au résidu de départ
				/// @brief <= 1 ou >= 2 : la valeur optimale théorique 2/(1 + sin(pi/N)) est utilisée
				/// (Press & al., « Numerical Recipes » 3e éd., eq. 20.5.19), N = plus grande dimension.
				float32 pressureOmega = -1.f;
				/// @brief Le résidu n'est mesuré que tous les N balayages : le mesurer à chaque
				/// balayage DOUBLE le coût du solveur (mesuré).
				uint32 residualCheckEvery = 8;
				/// @brief DEMARRAGE A CHAUD : on repart du champ de pression du pas precedent au lieu
				/// de zero (comme le kappa du DFSPH). MESURE le 05/09 : 493 -> 63 balayages
				/// moyens pour la meme tolerance. Le residu de reference reste celui de p = 0,
				/// donc le critere ne devient pas plus facile parce qu'on part de plus pres.
				bool pressureWarmStart = true;
				/// @brief BACKTRACE : ordre 2 (point milieu, RK2) au lieu de l'ordre 1 de Stam.
				/// MESURE le 05/09 : l'ordre 1 perdait 45 a 51 % de la masse en 500 pas dans un
				/// panache (0,1 % seulement en translation pure) -- l'erreur en dt^2 |grad u|^2
				/// du point de depart, pas les parois : c'est le cas T du banc qui l'a tranche.
				bool advectRK2 = true;
				/// @brief CORRECTION MacCORMACK des SCALAIRES (Selle, Fedkiw, Kim, Liu & Rossignac,
				/// « An Unconditionally Stable MacCormack Method », Journal of Scientific
				/// Computing 35, 2008, p. 350-371) : on advecte en avant, puis en arriere, et
				/// on retranche la MOITIE de l'erreur d'aller-retour, avec le limiteur aux
				/// bornes du pochoir d'interpolation (sans quoi le schema n'est pas borne).
				/// C'est le correctif que la mesure DESIGNE : la perte de masse ne bouge pas
				/// quand on divise le pas de temps par 4 (-51,6 / -51,4 / -51,2 %), donc elle
				/// n'est pas temporelle -- c'est la diffusion de l'interpolation trilineaire.
				/// DEFAUT : FAUX, et c'est la MESURE qui a tranche, pas le gout. Sur la meme
				/// scene et les memes temoins (05/09) :
				///   sans MacCormack : masse -45,9 % / transport 0,070 cellule / divergence 0,39 %
				///   avec MacCormack : masse +25,8 % / transport 1,331 cellule / divergence 0,56 %
				/// Le limiteur ecrete le front, donc le barycentre RETARDE : le seul temoin
				/// qui etait VERT le devient ROUGE, contre une erreur de masse qui change de
				/// signe sans changer d'ordre de grandeur. On garde le schema disponible et
				/// mesure, eteint par defaut, jusqu'a une advection vraiment conservative.
				bool advectMacCormack = false;

				// ── ADVECTION CONSERVATIVE EN FLUX (donor-cell d'ordre 1) ───────
				/// @brief Courant, Isaacson & Rees 1952 ; cadre : Lentine, Aanjaneya &
				/// Fedkiw, « Mass and Momentum Conservation for Fluid Simulation »,
				/// SCA 2011. On ne demande plus « d'ou vient ce qui arrive ici ? »
				/// (le semi-lagrangien, qui n'a AUCUN bilan) mais « combien traverse
				/// CETTE FACE ? » : un flux par face, retranche a l'amont, ajoute a
				/// l'aval. La masse est donc conservee PAR CONSTRUCTION.
				/// ⚠️ EXIGE la grille DECALEE : un flux vit sur une FACE, et sur une
				/// grille colocalisee il n'existait aucun endroit ou le poser.
				/// Pre-enregistrement complet : PLAN_ADVECTION_FLUX.md.
				/// ⚠️ ALLUME PAR DEFAUT LE 2026-09-13, et ce n'est pas un gout : DEUX
				/// COMPTAGES A LA MAIN, faits HORS du solveur, disent que ce schema
				/// porte EXACTEMENT ce qu'on lui injecte, la ou le semi-lagrangien
				/// FABRIQUE de la matiere et de la chaleur.
				///   masse   : flux 3,9e-07 d'ecart | semi-lagrangien x 15,264   (j1)
				///   chaleur : flux 1,4e-06 d'ecart | semi-lagrangien x  8,720   (k1)
				/// Le << prix >> mesure le 12/09 (Tmax / 3,18) n'etait donc PAS une
				/// perte de detail : c'etait le RETRAIT d'une chaleur qu'aucune source
				/// n'avait fournie. Il n'y avait rien a racheter -- et c'est pourquoi
				/// aucun schema d'ordre superieur ne pouvait le faire (h1).
				/// Le vrai cout est le TEMPS : +27 % sur le donor-cell, soit a peu pres
				/// ce que coutait deja le semi-lagrangien (107,4 contre 104,5 ms/pas).
				bool advectFluxConservative = true;
				/// @brief ORDRE DU SCHEMA EN FLUX. `Ordre1` = le donor-cell nu, qui appelle
				/// `AdvectFluxSinglePass` -- fonction jamais touchee, de sorte que la
				/// bit-identite de ce mode avec les chiffres du 12/09 se LIT DANS LE
				/// DIFF. Les autres valeurs passent par `AdvectFluxSinglePassLimited`.
				/// ⚠️ DEFAUT PASSE A `VanLeer` LE 2026-09-13. C'etait le choix ECRIT
				/// DANS LE PLAN AVANT de connaitre les chiffres, et il n'a pas ete
				/// revise apres : superbee rend 1,6 % de Tmax en plus pour 3,5 % de
				/// temps en moins, mais un choix qu'on revise apres la mesure n'est
				/// plus un choix pre-enregistre.
				/// ⚠️ CE QUE LE LIMITEUR N'A PAS FAIT, et il faut le savoir en lisant
				/// ce defaut : il ne rachete PAS le detail. Tmax/ref passe de 0,3147 a
				/// 0,3268, soit 3,8 %. Meme un Lax-Wendroff NU, sans aucune diffusion
				/// au premier ordre, plafonne a 0,4030. Il est ici pour la MONOTONIE
				/// -- sans limiteur, l'ordre 2 fabrique des densites negatives
				/// (Godunov) : mesure -2,576e-01 contre +0,000e+00 avec.
				/// ⚠️ Ce parametre n'a d'effet QUE si `advectFluxConservative`
				/// est vrai -- un limiteur de flux n'a pas de sens sans flux.
				NkFluidFluxLimiter advectFluxLimiter = NkFluidFluxLimiter::NK_FluidFluxLimiter_Van_Leer;
				/// @brief ⚠️ LA STABILITE CHANGE DE NATURE. Le semi-lagrangien est
				/// INCONDITIONNELLEMENT stable ; un flux explicite ne l'est pas. La
				/// condition est celle de Courant-Friedrichs-Lewy, sous sa forme 3D
				/// non-splittee : (|u| + |v| + |w|) * dt / h <= 1. On sous-cycle donc
				/// les SCALAIRES pour la respecter -- ce n'est pas un contournement,
				/// c'est ce que le schema EXIGE : hors de sa condition, il ne « marche
				/// presque » pas, il DIVERGE.
				/// ⚠️⚠️ CE NOMBRE N'EST PAS UN CFL DE MANUEL, ET SA DEFINITION VOYAGE
				/// AVEC LUI. `MaxCFL` prend, PAR AXE, le MAX des deux faces de la
				/// cellule, alors que la condition vraie porte sur la SOMME DES FLUX
				/// SORTANTS : il SURESTIME le CFL theorique, d'un facteur qui depend
				/// du champ. MESURE du 12/09 : le schema est encore SAIN a 1,077 dans
				/// ces unites, et la rupture est ENCADREE entre 1,2433 et 1,2436 --
				/// PAS a 1,0. Lire « cible 0,9 » comme un CFL theorique de 0,9 serait
				/// donc une erreur d'un QUART. Un nombre dont l'unite n'est pas
				/// standard doit porter sa definition PARTOUT ou il passe.
				float32 advectCFLTarget = 0.9f;
				/// @brief Borne de securite sur le nombre de sous-pas : si elle mord, le cout
				/// explose et le dire vaut mieux que le subir (`advectSubstepCapHit`).
				uint32 advectMaxSubsteps = 64;

				/// @brief CONFINEMENT DE VORTICITE : Fedkiw, Stam & Jensen, « Visual Simulation of
				/// Smoke », SIGGRAPH 2001, § 4, eq. (9)-(11). C'est ce qui fait d'un jet un
				/// PANACHE : l'advection semi-lagrangienne DISSIPE la vorticite (c'est le
				/// prix de sa stabilite inconditionnelle), et sans elle la colonne monte
				/// tout droit. Le confinement la REINJECTE la ou elle est deja, sans en
				/// creer ailleurs :
				///     omega  = rot(u)                          (eq. 9)
				///     N      = grad|omega| / | grad|omega| |   (eq. 10, normalise)
				///     f_conf = epsilon * h * (N x omega)       (eq. 11)
				/// Le facteur h rend l'effet independant de la resolution (Fedkiw, § 4 :
				/// « to ensure that as h -> 0 the physically correct solution is obtained »).
				/// UNITE : f_conf est une ACCELERATION (m/s^2), Fedkiw ecrit l'equation de
				/// quantite de mouvement a densite unite ; epsilon est sans dimension.
				///
				/// 0 = eteint (defaut). NEGATIF = force INVERSEE : ce n'est pas un reglage,
				/// c'est la MUTATION du banc : elle doit faire CHUTER l'enstrophie et donc
				/// rougir le temoin. Sans elle, le critere « l'enstrophie augmente » ne
				/// prouverait que « du code tourne », pas que le SIGNE du produit vectoriel
				/// est le bon : et c'est l'erreur la plus probable de cette formule.
				float32 vorticityConfinement = 0.f;

				/// @brief Borne de sécurité, dite si elle mord.
				float32 maxSpeed = 100.f;

				// ── VENT (2026-09-06) : le champ de force EXTERNE, commun a tout le depot.
				// CONTRAT (math::NkIForceField, NKMath) : Force(position, temps) rend des
				// NEWTONS sur une particule PONCTUELLE ; CHAQUE CONSOMMATEUR DIVISE PAR LA
				// MASSE DE SA PARTICULE. On suit la convention, on ne la reinvente pas.
				// Ici la « particule » est une cellule, et sa masse est DECLAREE, pas
				// derivee : la densite de cette grille est une concentration de fumee, pas
				// une masse volumique en kg/m^3 : en tirer des kilogrammes serait inventer
				// une unite. `fieldParticleMass` joue donc exactement le role de
				// `NkEmitterDesc::particleMass` (kg, explicite), et le temoin le verifie :
				// doubler la masse DOIT diviser l'acceleration par deux.
				const math::NkIForceField *field = nullptr; ///< EMPRUNTE, jamais possede
				float32 fieldParticleMass = 1.f;			///< kg
				bool fieldEnabled = true;					///< faux -> le temoin du vent DOIT rougir

				// ── INTERRUPTEURS DE MUTATION (les témoins DOIVENT rougir) ──────────
				bool projectionEnabled = true; ///< faux -> témoin (b) divergence rouge
				/// @brief ⚠️⚠️ LES TEMOINS DE MESURE. DEFAUT : ALLUMES, et ce defaut est la
				/// regle, pas une commodite. Decide par Rodolf via le coordinateur le
				/// 2026-09-13, et la FORMULATION compte plus que la decision :
				///
				///   DANS LE BANC, ils restent TOUJOURS allumes, SANS INTERRUPTEUR
				///   c'est lui le juge, et UN JUGE QUI PEUT FERMER LES YEUX NE JUGE
				///   PLUS. Aucun mode du banc ne touche ce champ, et aucune variable
				///   d'environnement ne l'expose.
				///
				///   SUR LE CHEMIN TEMPS REEL (NK_FIRE_PROBE et tout ce qui vise
				///   l'affichage), ils sont ETEINTS : et c'est l'EXTINCTION qui
				///   s'annonce, dans le bandeau ET dans le journal, jamais l'allumage.
				///   Un reglage qu'il faut penser a ARMER se fait oublier ; un bandeau
				///   qui dit « temoins eteints » se voit.
				///
				/// CE QUI S'ETEINT : les trois MeasureDivergence, la SECONDE
				/// ComputeVorticity (celle refaite « pour l'appelant »), et les trois
				/// reductions TotalMass / TotalHeat / TotalFuel. Toutes sont `const` ou
				/// sans effet sur le pas suivant : les couper ne change AUCUN champ.
				///
				/// ⚠️ CE QUI NE S'ETEINT PAS, ET POURQUOI : mesure du 13/09 :
				/// `MeasureVelocity` N'EST PAS UNE MESURE. Son nom ment : quand une
				/// cellule depasse `maxSpeed`, elle MULTIPLIE les six vitesses de face
				/// par `lim/s`. C'est un FILET DE SECURITE, donc de la physique. La
				/// couper changerait le champ, pas seulement le rapport. Elle porte
				/// aussi le comptage des NaN, qu'un chemin temps reel a tout interet a
				/// garder. Le balayage de Tmax reste lui aussi : le bandeau l'affiche,
				/// et c'est un seul parcours sans arithmetique.
				bool measureControls = true;
				bool advectionEnabled = true; ///< faux -> témoin (d) transport rouge
				bool buoyancyEnabled = true;  ///< faux -> témoin (c) rouge

				/// @brief ── COMBUSTION (palier ③) : 0 = éteinte, la grille reste de la fumée pure.
				/// Taux de réaction (1/s) : carburant consommé par seconde à concentration 1.
				float32 burnRate = 0.f;
				/// @brief Chaleur dégagée par unité de carburant brûlé (K par unité de carburant).
				float32 heatPerFuel = 0.f;
				/// @brief Fumée (suie) produite par unité de carburant brûlé.
				float32 sootPerFuel = 0.f;
				/// @brief Refroidissement de la flamme vers l'ambiante (1/s) : Fedkiw 2001 § 5 utilise
				/// un refroidissement en (T/T_max)^4 ; ici, exponentiel simple, DIT tel quel.
				float32 coolingRate = 0.f;
				float32 fuelDissipation = 0.f; ///< Perte de combustible par seconde.
		};

		// =====================================================================
		// Ce que le dernier pas a MESURÉ : les témoins lisent ici, pas une impression.
		// La population comptée est écrite dans chaque champ.
		// =====================================================================
		/// @brief Les mesures d'un pas de simulation.
		struct NkFluidGridStats {
				uint32 cellsTotal = 0;	  ///< (nx+2)(ny+2)(nz+2), bords compris
				uint32 cellsInterior = 0; ///< nx*ny*nz : LA population de tous les témoins

				/// @brief Masse = somme(densité) * cellSize^3 sur l'INTÉRIEUR (unité : densité x m^3)
				float32 mass = 0.f;
				float32 heat = 0.f; ///< somme(T - T_amb) * cellSize^3, intérieur
				float32 fuel = 0.f; ///< somme(carburant) * cellSize^3, intérieur

				/// @brief DIVERGENCE, en m/s (div * cellSize), moyenne des |.|.
				/// DEUX POPULATIONS, et il faut les distinguer -- c'est mesure, pas suppose :
				///  - « intérieur » = les nx*ny*nz cellules interieures. La couche COLLEE aux
				///    parois y est comprise, or sa divergence apparente vient de la CONVENTION
				///    de bord (le fantome porte -u_normal), pas d'un residu du solveur : quand
				///    on force le solveur a converger 78 fois plus loin (residu 3,2e-6 ->
				///    4,1e-8), ce rapport ne bouge PAS (5,408 % -> 5,407 %). Mesure du 05/09.
				///  - « strict » = les cellules qui ne touchent AUCUNE paroi, (nx-2)(ny-2)(nz-2).
				///    C'est la population sur laquelle la projection agit vraiment, et c'est
				///    celle que le temoin (b) juge. Les deux chiffres sont publies.
				float32 divBeforeMean = 0.f, divBeforeMax = 0.f;
				/// @brief Divergence restante moyenne et maximale après projection.
				float32 divAfterMean = 0.f, divAfterMax = 0.f;
				float32 velocityMean = 0.f; ///< |u| moyen sur l'intérieur (m/s)
				float32 divRatio = 0.f;		///< divAfterMean / velocityMean (sans unité)
				uint32 cellsStrict = 0;		///< (nx-2)(ny-2)(nz-2)
				/// @brief Les mêmes, sur les seules cellules intérieures strictes.
				float32 divAfterMeanStrict = 0.f, divAfterMaxStrict = 0.f;
				float32 velocityMeanStrict = 0.f; ///< Vitesse moyenne sur les cellules intérieures strictes.
				float32 divRatioStrict = 0.f; ///< Rapport de divergence sur les cellules intérieures strictes.

				uint32 pressureIters = 0;		 ///< balayages SOR RÉELLEMENT faits
				float32 pressureResidual = 0.f;	 ///< résidu max final du Poisson (m/s)
				float32 pressureResidual0 = 0.f; ///< résidu max de départ (p = 0), m/s
				float32 pressureOmega = 0.f;	 ///< sur-relaxation réellement appliquée
				bool pressureCapHit = false;	 ///< la borne d'itérations a mordu

				/// @brief VORTICITE (2026-09-06), mesuree sur l'INTERIEUR STRICT : la meme
				/// population que la divergence stricte, et pour la meme raison : la couche
				/// collee aux parois porte une vorticite de CONVENTION (le fantome tangentiel
				/// est recopie, le normal inverse), pas une vorticite du fluide.
				///   enstrophy      = somme |omega|^2 * h^3   (unite : m^3/s^2)
				///   vorticityMean  = |omega| moyen           (1/s)
				float32 enstrophy = 0.f;
				float32 vorticityMean = 0.f, vorticityMax = 0.f; ///< Vorticité moyenne et maximale.
				/// @brief Acceleration moyenne REELLEMENT ajoutee par le confinement au dernier pas
				/// (m/s^2), et par le vent. Un parametre non honore est pire qu'un parametre
				/// absent : ces deux chiffres disent que la force est PARTIE.
				float32 confinementAccelMean = 0.f;
				float32 windAccelMean = 0.f; ///< Accélération moyenne due au vent.

				float32 maxSpeed = 0.f; ///< Vitesse maximale.
				float32 maxTemperature = 0.f; ///< Température maximale.
				uint32 speedClamped = 0; ///< cellules bornées par maxSpeed (0 attendu)
				uint32 nanCount = 0;	 ///< NaN/Inf trouvés (0 attendu)
				float32 ms = 0.f; ///< Durée du pas, en millisecondes.

				// ── (s0) LA VENTILATION DU PAS, par phase, en millisecondes ──────
				// Ajoutee le 2026-09-13 pour repondre a UNE question : quelle part du
				// pas est la PROJECTION ? Sans elle, annoncer un gain de portage GPU
				// serait de la foi -- AMDAHL : un facteur 10 sur une phase qui pese
				// 60 % ne donne que 2,17 sur le total.
				// ⚠️ LES PHASES SONT RANGEES EN DEUX FAMILLES, et le rangement est le
				// resultat : `msMeasures` compte ce que le solveur depense a SE JUGER
				// (trois parcours de divergence, deux vorticites, quatre reductions).
				// Un moteur qui n'a pas besoin de ces temoins ne paierait pas ce prix.
				// ⚠️ GARDE : msPhysics + msMeasures doit valoir `ms` a 2 % pres. Sinon
				// une phase echappe au comptage et AUCUN pourcentage n'est lisible.
				float32 msCombustion = 0.f;	  ///< Combust
				float32 msFlottabilite = 0.f; ///< AddBuoyancy
				float32 msVorticite1 = 0.f;	  ///< ComputeVorticity, celle que le confinement LIT
				float32 msConfinement = 0.f;  ///< AddVorticityConfinement
				float32 msWind = 0.f;		  ///< AddWind
				float32 msVelocityAdvection = 0.f;	  ///< AdvectVelocity (semi-lagrangienne)
				float32 msProjection = 0.f;	  ///< Project : LA CIBLE PRESUMEE du portage
				float32 msCFL = 0.f;		  ///< MaxCFL + choix du nombre de sous-pas
				float32 msAdvScalaires = 0.f; ///< AdvectScalar x3 (densite, temperature, carburant)
				float32 msDissipation = 0.f;  ///< les trois rappels multiplicatifs
				// L'INSTRUMENTATION, en DEUX parts : parce que toute ne peut pas
				// s'eteindre, et qu'annoncer « 18,64 ms d'economie » sans ce partage
				// serait promettre ce qu'on ne peut pas rendre.
				float32 msMeasuresOff = 0.f; ///< ce que le temps reel PEUT couper
				float32 msMeasuresKept = 0.f;	 ///< ce qu'il doit garder (voir plus bas)
				float32 msMeasures = 0.f;		 ///< la somme des deux
				float32 msPhysics = 0.f;		 ///< somme de la famille PHYSIQUE
				/// @brief Vrai quand les temoins coupables ont ete SAUTES a ce pas. Les stats
				/// qu'ils alimentent valent alors ZERO : et ce zero ne dit pas « mesure
				/// a zero », il dit « PAS MESURE ». C'est pour cela que ce drapeau
				/// existe : un zero sans drapeau serait un mensonge silencieux.
				bool controlsOff = false;

				/// @brief ADVECTION EN FLUX : le nombre de Courant reellement vu au dernier
				/// pas, et le nombre de SOUS-PAS qu'il a fallu pour rester sous la
				/// condition. Ces deux chiffres se PUBLIENT : nomme, le sous-cyclage
				/// est une propriete connue du schema ; tu, c'est une regression de
				/// performance qu'on decouvrira dans six mois.
				/// ⚠️ `advectCFL` est dans les UNITES DU BANC, pas celles de la
				/// theorie : max des deux faces par axe au lieu de la somme des flux
				/// sortants, donc SURESTIME. Rupture mesuree entre 1,2433 et 1,2436.
				float32 advectCFL = 0.f;
				uint32 advectSubsteps = 0; ///< Nombre de sous-pas d'advection.
				bool advectSubstepCapHit = false; ///< la borne de securite a mordu
		};

		// =====================================================================
		// La grille
		// =====================================================================
		/// @brief Un fluide sur grille régulière : vitesse, densité, température et combustible.
		class NkFluidGrid final {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkFluidGrid() = default;
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				~NkFluidGrid() = default;

				/// @brief Alloue la grille.
				/// @param p Paramètres.
				/// @return Faux en cas d'échec.
				bool Init(const NkFluidGridParams &p);
				/// @brief Remet les champs à zéro en gardant l'allocation.
				void Reset(); // remet les champs à zéro, garde l'allocation

				/// @brief Fait avancer le fluide d'un pas.
				/// @param dt Durée, en secondes.
				void Step(float32 dt);

				// ── Sources (coordonnées MONDE) ─────────────────────────────────
				/// @brief Sphère de rayon r : ajoute densité/température/carburant, additif.
				void EmitSphere(const math::NkVec3f &centerWorld, float32 radius, float32 density, float32 temperature,
								float32 fuel = 0.f);
				/// @brief Impose une vitesse uniforme à TOUT l'intérieur (témoin d'advection).
				void SetUniformVelocity(const math::NkVec3f &v);

				// ── Lecture (témoins et rendu) ──────────────────────────────────
				/// @brief Nombre de cellules en X.
				/// @return Le nombre.
				uint32 Nx() const {
					return mNx;
				}

				/// @brief Nombre de cellules en Y.
				/// @return Le nombre.
				uint32 Ny() const {
					return mNy;
				}

				/// @brief Nombre de cellules en Z.
				/// @return Le nombre.
				uint32 Nz() const {
					return mNz;
				}

				/// @brief Le côté d'une cellule.
				/// @return La longueur.
				float32 CellSize() const {
					return mParams.cellSize;
				}

				/// @brief Les paramètres.
				/// @return Les paramètres.
				const NkFluidGridParams &Params() const {
					return mParams;
				}

				/// @brief Les paramètres, modifiables.
				/// @return Les paramètres.
				NkFluidGridParams &Params() {
					return mParams;
				}

				/// @brief Les mesures du dernier pas.
				/// @return Les mesures.
				const NkFluidGridStats &Stats() const {
					return mStats;
				}

				/// @brief Index dans les tableaux (i,j,k dans [0, N+1] : 0 et N+1 = bord).
				uint32 Idx(uint32 i, uint32 j, uint32 k) const {
					return i + (mNx + 2) * (j + (mNy + 2) * k);
				}

				/// @brief Le champ de densité.
				/// @return Son premier élément.
				const float32 *Density() const {
					return mDensity.Data();
				}

				/// @brief Le champ de densité, modifiable.
				/// @return Son premier élément.
				float32 *Density() {
					return mDensity.Data();
				}

				/// @brief Le champ de température.
				/// @return Son premier élément.
				const float32 *Temperature() const {
					return mTemperature.Data();
				}

				/// @brief Le champ de température, modifiable.
				/// @return Son premier élément.
				float32 *Temperature() {
					return mTemperature.Data();
				}

				/// @brief Le champ de combustible.
				/// @return Son premier élément.
				const float32 *Fuel() const {
					return mFuel.Data();
				}

				/// @brief La vitesse en X.
				/// @return Le champ.
				const float32 *VelocityX() const {
					return mU.Data();
				}

				/// @brief La vitesse en Y.
				/// @return Le champ.
				const float32 *VelocityY() const {
					return mV.Data();
				}

				/// @brief La vitesse en Z.
				/// @return Le champ.
				const float32 *VelocityZ() const {
					return mW.Data();
				}

				// ── LA VITESSE AU CENTRE D'UNE CELLULE ──────────────────────────
				/// @brief ⚠️ C'EST LE CHEMIN QUE LA BASCULE MAC REND DANGEREUX, et c'est
				/// pour ça qu'il porte un nom AVANT d'avoir un contenu. Tout ce qui
				/// lit la vitesse au centre d'une cellule : flottabilité, vorticité,
				/// statistiques, rendu, vent : devra passer par ici.
				///   La grille est DECALEE : u vit sur les FACES, et cette fonction rend
				///   la MOYENNE DES DEUX FACES qui bordent la cellule. MESURE du 12/09,
				///   a code d'essai IDENTIQUE A L'OCTET PRES : le controle (m1) est passe
				///   de ROUGE (1,250e-01 puis 9,375e-02, quand la grille etait encore
				///   colocalisee) a VERT (1,192e-07 puis 4,773e-08). C'est CE PASSAGE qui
				///   est le verdict -- un temoin ne vert n'aurait rien dit du tout.
				/// CONVENTION DE FACE, ecrite ici parce que c'est elle qui decide de
				/// tout : la face x d'indice i est la face GAUCHE de la cellule
				/// (i,j,k), a x = boundsMin.x + (i-1)*h ; le centre de la cellule
				/// reste a (i-0.5)*h. La face DROITE de la cellule i est donc la face
				/// GAUCHE de la cellule i+1 : UNE case pour UNE face, jamais deux --
				/// c'est exactement ce qui rend la divergence COMPACTE et adjointe
				/// exacte du Laplacien de pression. L'allocation ne change pas.
				void VelocityAtCenter(uint32 i, uint32 j, uint32 k, float32 &ux, float32 &uy, float32 &uz) const;

				/// @brief Échantillonnage trilinéaire d'un champ en coordonnées MONDE (rendu).
				float32 SampleDensityWorld(const math::NkVec3f &p) const;
				/// @brief La température interpolée en un point du monde.
				/// @param p Point.
				/// @return La température.
				float32 SampleTemperatureWorld(const math::NkVec3f &p) const;

				/// @brief Barycentres pondérés (témoins de transport et de flottabilité), en MONDE.
				/// Rendent false et ne touchent pas `out` si le poids total est nul.
				bool DensityCentroid(math::NkVec3f &out) const;
				/// @brief Le centre de la chaleur, pondéré par l'excès de température.
				/// @param out Reçoit le point.
				/// @return Faux s'il n'y a pas de chaleur.
				bool TemperatureCentroid(math::NkVec3f &out) const; // pondéré par (T - T_amb) positif

				/// @brief Vitesse verticale moyenne pondérée par (T - T_amb) positif (témoin (c)).
				float32 HotVerticalVelocity() const;

				/// @brief Totaux sur l'INTÉRIEUR (les témoins les relisent hors d'un pas).
				float32 TotalMass() const;
				/// @brief Masse portee par la COUCHE INTERIEURE COLLEE AUX PAROIS (les six faces).
				/// C'est le compteur qui dit si un temoin de conservation est encore VALIDE :
				/// l'advection semi-lagrangienne DETRUIT la masse qui touche une paroi (voir .cpp).
				float32 WallLayerMass() const;
				/// @brief La chaleur totale du volume.
				/// @return La somme.
				float32 TotalHeat() const;
				/// @brief Le combustible total.
				/// @return La somme.
				float32 TotalFuel() const;

				/// @brief Le beta de flottabilité RÉELLEMENT appliqué (Boussinesq si params <= 0).
				float32 EffectiveBeta() const;

				// ── VORTICITE (2026-09-06) ──────────────────────────────────────
				/// @brief Renseignes par le dernier Step, sur l'INTERIEUR STRICT.
				float32 Enstrophy() const {
					return mStats.enstrophy;
				}

				/// @brief La vorticité moyenne.
				/// @return La moyenne.
				float32 VorticityMean() const {
					return mStats.vorticityMean;
				}

				/// @brief omega = rot(u) TEL QUE LE SOLVEUR LE CALCULE (au centre des cellules, a
				/// partir des faces moyennees) et tel que le confinement le LIT : renseigne
				/// par le dernier Step. Lecture SEULE, indexee par Idx() : l'instrument
				/// d'echelle de longueur (PLAN_VOLUTES.md) mesure la meme grandeur que
				/// celle qui agit, pas une recopie qui pourrait deriver. Aucune physique
				/// ne passe par ici.
				const float32 *OmegaX() const {
					return mOmegaX.Data();
				}

				/// @brief La composante Y de la vorticité.
				/// @return Le champ.
				const float32 *OmegaY() const {
					return mOmegaY.Data();
				}

				/// @brief La composante Z de la vorticité.
				/// @return Le champ.
				const float32 *OmegaZ() const {
					return mOmegaZ.Data();
				}

				/// @brief La norme de la vorticité.
				/// @return Le champ.
				const float32 *OmegaMag() const {
					return mOmegaMag.Data();
				}

				/// @brief RAYON DE GIRATION HORIZONTAL de la densite dans la tranche horizontale la
				/// plus proche de `worldY` (m). C'est LA quantite qui separe un jet d'un
				/// panache : la racine de la moyenne des carres des distances au barycentre
				/// de la tranche, ponderee par la densite. Un jet mince a un petit rayon,
				/// un panache qui tournoie s'etale.
				///  - `sliceMassOut` : la masse de la tranche. Il FAUT la publier : comparer
				///    deux rayons sans comparer les masses comparerait deux populations.
				///  - `rowOut` : l'indice j reellement lu (la tranche n'est pas exactement a
				///    worldY, elle est a la rangee la plus proche).
				/// Rend false et ne touche a rien si la tranche est vide.
				bool PlumeRadius(float32 worldY, float32 &radiusOut, float32 &sliceMassOut, uint32 &rowOut) const;

				/// @brief L'instant que le champ de force voit (s). Avance de dt a chaque Step.
				float32 FieldTime() const {
					return mFieldTime;
				}

			private:
				void Allocate();
				void AddSources(float32 dt);
				void AddBuoyancy(float32 dt);
				void Combust(float32 dt);
				// omega = rot(u) par differences centrees, + |omega|, bords recopies.
				// TOUJOURS appelee (le confinement en a besoin, les temoins aussi) : elle
				// coute une passe contre les dizaines de balayages du Poisson.
				void ComputeVorticity();
				void AddVorticityConfinement(float32 dt); // Fedkiw 2001, eq. (11)
				void AddWind(float32 dt);				  // NkIForceField : newtons / masse declaree
				// La VITESSE au point de GRILLE (gx,gy,gz), interpolee depuis les FACES.
				// gx est en unites de CENTRE (le centre de la cellule i vaut i) ; comme
				// u vit a i-0,5, on passe gx+0,5 a Trilinear, qui indexe les centres.
				// C'est LE decalage de la grille decalee, et il tient en trois additions.
				void VelocityAtGrid(const NkVector<float32> &fu, const NkVector<float32> &fv,
									const NkVector<float32> &fw, float32 gx, float32 gy, float32 gz, float32 &vx,
									float32 &vy, float32 &vz) const;
				// Position de depart (coordonnees de GRILLE) d'ou vient ce qui arrive au
				// point (gx,gy,gz). Prend des FLOTTANTS : sur grille decalee le point de
				// depart d'une face n'est pas un centre de cellule.
				void BacktraceAt(float32 gx, float32 gy, float32 gz, float32 dt0, const NkVector<float32> &fu,
								 const NkVector<float32> &fv, const NkVector<float32> &fw, float32 &x, float32 &y,
								 float32 &z) const;
				// Les bords de VITESSE sur grille decalee. Rien a voir avec SetBoundary :
				// la composante NORMALE n'est plus « inversee dans un fantome », elle est
				// imposee NULLE SUR la face de paroi, exactement la ou la paroi est.
				void SetVelocityWalls();
				// Un aller SEUL, semi-lagrangien. `sens` vaut +1 (remonter le temps) ou -1.
				void AdvectSemiLagrangien(NkVector<float32> &dst, const NkVector<float32> &src, float32 dt, int32 bnd,
										  float32 sens);
				// Bornes du pochoir trilineaire autour d'une position (limiteur MacCormack).
				void TrilinearBornes(const NkVector<float32> &f, float32 x, float32 y, float32 z, float32 &mn,
									 float32 &mx) const;
				void AdvectScalar(NkVector<float32> &dst, const NkVector<float32> &src, float32 dt, int32 bnd);
				// Le nombre de Courant MAXIMAL vu sur l'interieur pour le pas `dt`.
				float32 MaxCFL(float32 dt) const;
				// UN sous-pas de donor-cell : un flux par FACE, retranche a l'amont
				// et ajoute a l'aval, tous calcules depuis `src`.
				void AdvectFluxSinglePass(NkVector<float32> &dst, const NkVector<float32> &src, float32 dt, int32 bnd);
				// UN sous-pas d'ORDRE SUPERIEUR : le meme flux donor-cell, PLUS un
				// flux ANTIDIFFUSIF limite sur la meme face. Fonction SEPAREE, pour
				// que `AdvectFluxSinglePass` reste intacte au bit. Voir
				// PLAN_ORDRE_SUPERIEUR.md, § 2 et § 3.
				void AdvectFluxSinglePassLimited(NkVector<float32> &dst, const NkVector<float32> &src, float32 dt,
												 int32 bnd);
				// L'advection en flux complete, SOUS-CYCLEE pour respecter le CFL.
				void AdvectScalarFlux(NkVector<float32> &dst, const NkVector<float32> &src, float32 dt, int32 bnd);
				void AdvectVelocity(float32 dt);
				void Project(float32 dt);
				void SetBoundary(int32 b, NkVector<float32> &f);
				float32 Trilinear(const NkVector<float32> &f, float32 x, float32 y, float32 z) const;
				// `strict` : ne compte que les cellules qui ne touchent aucune paroi.
				void MeasureDivergence(float32 &meanOut, float32 &maxOut, bool strict) const;
				void MeasureVelocity();

				NkFluidGridParams mParams;
				NkFluidGridStats mStats;
				uint32 mNx = 0, mNy = 0, mNz = 0; // cellules INTÉRIEURES
				uint32 mCount = 0;				  // (nx+2)(ny+2)(nz+2)
				bool mReady = false;

				NkVector<float32> mU, mV, mW;	 // vitesse (m/s), centre de cellule
				NkVector<float32> mU0, mV0, mW0; // tampons d'advection / travail
				NkVector<float32> mDensity, mDensity0;
				NkVector<float32> mTemperature, mTemperature0;
				NkVector<float32> mFuel, mFuel0;
				NkVector<float32> mPressure, mDivergence;
				NkVector<float32> mScratchA, mScratchB;					// aller-retour de MacCormack
				NkVector<float32> mOmegaX, mOmegaY, mOmegaZ, mOmegaMag; // rot(u) et son module
				float32 mFieldTime = 0.f;								// l'instant vu par le champ de force (s)
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKFLUIDGRID_H__
