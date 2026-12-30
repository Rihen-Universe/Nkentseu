/**
 * @file NkVehicle.h
 * @brief Véhicule à roues par rayons, avancé par NkPhysicsWorld dans son sous-pas fixe.
 * @details Conception : Engine/Noge/CONCEPTION_VEHICULE.md (2026-09-03). L'essentiel :
 *          - une roue = un rayon vers le bas + trois forces (suspension, adhérence
 *            longitudinale, adhérence latérale) appliquées EN UN POINT du châssis ;
 *          - l'adhérence se calcule en VITESSE À ANNULER (impulsion), puis se borne
 *            par le cercle de friction |J| <= mu * Fsusp * h. Une impulsion qui vise
 *            l'annulation exacte ne peut pas dépasser sa cible, donc pas osciller ;
 *          - le jeu n'appelle JAMAIS Step() : le véhicule s'enregistre auprès du
 *            monde et avance dans NkPhysicsWorld::Substep, au pas fixe. L'appelant
 *            n'a pas de bouton pour se tromper de cadence.
 * @ingroup PhysicsModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKPHYSICS_NKVEHICLE_H__
#define __NKENTSEU_NKPHYSICS_NKVEHICLE_H__
#include "NKPhysics/NkPhysicsWorld.h"

namespace nkentseu {
	namespace physics {

		/**
		 * @brief Une roue du véhicule : son ancrage de suspension (repère du châssis) et ses drapeaux, puis l'état
		 *        écrit à chaque sous-pas et lu par le rendu et les bancs (contact, compression, angle et direction de
		 *        braquage en monde, force de suspension, glissements, traînée de virage, chaussée sous la roue,
		 *        adhérence employée).
		 * @ingroup PhysicsModule
		 */
		struct NkWheel {
				/**
				 * @brief Drapeaux d'une roue : kSteered (directrice), kPowered (motrice ; seules les roues motrices
				 *        reçoivent la force du moteur et le frein moteur).
				 */
				enum : uint32 { kSteered = 1u << 0, kPowered = 1u << 1 };

				NkVec3f localPos{}; ///< ancrage de suspension, repère châssis
				uint32 flags = 0; ///< Drapeaux de la roue.
				/// @brief état (lu par le rendu / les bancs)
				bool grounded = false;
				float32 compression = 0.f; ///< 0 = détendue, 1 = butée
				float32 steerAngle = 0.f;  ///< radians, courant (lissé)
				/// @brief ⚠️ LA DIRECTION DE POINTAGE DE LA ROUE, EN MONDE (2026-09-14).
				/// `steerAngle` est un SCALAIRE : il ne dit pas autour de quel axe ni dans
				/// quel sens. Le rendu le ré-dérivait donc avec un axe ÉCRIT EN DUR
				/// (`{0,1,0}`), c'est-à-dire une DEUXIÈME vérité à côté de celle de la
				/// physique. Les deux ne coïncidaient que tant que `NkQuat::Right()`
				/// rendait +X ; la contradiction corrigée à sa source, elles ont divergé
				/// les roues penchaient à droite quand la voiture tournait à gauche.
				/// Ce champ EST la direction que la physique utilise, et le rendu la LIT
				/// au lieu de la recalculer. Une seule vérité pour la roue qui tourne et
				/// la roue qu'on voit. Écrit même roue en l'air.
				NkVec3f steerFwd{};
				NkVec3f worldPos{}; ///< centre de la roue, monde
				NkVec3f contactPoint{}, contactNormal{}; ///< Point et normale du contact au sol.
				float32 suspForce = 0.f;			   ///< N, dernière valeur
				float32 slipLat = 0.f, slipLong = 0.f; ///< m/s résiduels APRÈS impulsion
				// Le glissement latéral AVANT l'impulsion (2026-09-13). `slipLat` dit ce
				// qui RESTE ; sans ce qui y ENTRAIT, on ne peut pas savoir si le balayage
				// converge, sous-corrige, ou DÉPASSE sa cible. Le rapport des deux est la
				// seule manière de répondre à « une impulsion qui vise l'annulation exacte
				// peut-elle dépasser quand le pas est grand ? » -- question qui ne se pose
				// que parce qu'il y a QUATRE contraintes appliquées en séquence, alors que
				// la conception §3c raisonne, elle, sur une seule.
				float32 slipLatPre = 0.f; ///< m/s, lu AVANT l'impulsion (diagnostic)
				float32 dragLat = 0.f;	  ///< N, traînée induite de virage de CETTE roue
				/// @brief Force latérale SIGNÉE et LISSÉE de cette roue (N). Voir NkVehicle.h,
				/// bloc traînée de virage : la traînée va comme le CARRÉ de la force, et
				/// le carré d'un signal qui oscille autour de zéro ne vaut PAS zéro.
				float32 latForceFilt = 0.f;
				// ── LA CHAUSSÉE SOUS CETTE ROUE (16/11/2026) : voir NkRoadSurface.h ──
				// Écrits à chaque contact quand une carte est posée (SetRoadSurface) ;
				// sans carte, ils gardent ces valeurs, sauf `grip` qui vaut toujours le
				// mu réellement employé par le cercle de friction de cette roue.
				float32 roadOffset = 0.f;	 ///< m : relief lu par l'enveloppe (+ bosse, − trou)
				float32 roadWater = 0.f;	 ///< m d'eau sous l'axe (la roue lit le FOND, pas l'eau)
				float32 grip = 0.f;			 ///< mu EFFECTIF de cette roue : mu × facteur de la matière (× charge, 18/11)
				float32 rollingFactor = 1.f; ///< facteur de la matière sur C_rr
				uint32 roadMaterial = 0;	 ///< NkRoadMaterial (0 = bitume, ou pas de carte)
				/// @brief Les facteurs de la matière EMPLOYÉS à ce sous-pas (1 hors carte), écrits
				/// par le contact et relus par l'adhérence (25/11/2026 : StepFixed pose
				/// d'abord toutes les suspensions, puis toutes les adhérences ; voir
				/// `staticFrictionForces`). `rollingFactor` ne suffit pas : hors carte, il
				/// garde sa dernière valeur, alors que le facteur employé vaut 1.
				float32 gripFactorStep = 1.f, rollFactorStep = 1.f;
				/// @brief ── LE SOL POSÉ PAR L'HÔTE SOUS CETTE ROUE (23/12/2026) ──
				/// Facteurs sur le mu du pneu et sur C_rr, posés par l'hôte avant chaque pas
				/// (SetWheelSurface) d'après SA carte des sols (par exemple ciment, carrelage,
				/// sable, flaque...). Ils MULTIPLIENT ceux de la carte NkRoadSurface
				/// quand elle est posée. 1 et 1 par défaut : x * 1 = x exactement, le chemin
				/// d'avant au bit (NkBancConduite identique).
				float32 hostGrip = 1.f, hostRolling = 1.f;
				/// @brief ── L'ADHÉRENCE DE GLISSEMENT ET LE FREIN, POSÉS PAR L'HÔTE (23/12/2026) ──
				/// `hostSlideGrip` : taux sur mu TANT QUE la roue glisse (un pneu qui glisse
				/// tient moins qu'un pneu qui adhère ; hystérésis : elle raccroche quand la
				/// demande repasse sous la borne réduite). Mesuré sur de petits véhicules de
				/// jouet : avec ce pneu qui colle ou glisse (sans rigidité de dérive), un taux constant
				/// par essieu rend le dérapage bistable (sous-virage ou toupie) : laissé à 1.
				/// `hostBrake` : taux sur `brakeForce` pour cette roue. `brakeForce` est le même
				/// sur les quatre roues, taillé pour bloquer l'avant le plus chargé : l'arrière
				/// délesté se bloque dès le demi-frein et la pédale n'est plus dosable (banc
				/// d'un jeu hôte : demi-frein = 0,76 du plein) ; une voiture répartit 60 à 75 %
				/// sur l'avant. Posés par SetWheelSlideGrip / SetWheelBrake ; 1 et 1 = le chemin
				/// d'avant AU BIT (branches non prises). Ici et pas dans NkVehicleTuning : sa
				/// taille est gardée par NkVehicleTuningIO.h (Noge), qui sauvegarde chaque champ.
				/// Première version (même jour) : NkVehicleTuning::slideGripSteered /
				/// slideGripUnsteered / brakeUnsteeredRatio, retirés pour cette raison.
				float32 hostSlideGrip = 1.f, hostBrake = 1.f;
				/// @brief Vrai quand le cercle de friction a écrêté l'impulsion de cette roue au
				/// sous-pas précédent (la roue glisse) ; remis à faux roue en l'air. Lu par
				/// `hostSlideGrip`, et par qui veut savoir qu'une roue glisse (traces, crissement).
				bool sliding = false;
				/// @brief ── LE PNEU À COURBE, POSÉ PAR L'HÔTE (23/12/2026) ──
				/// Sans lui, le latéral ANNULE le glissement en un sous-pas, borné par mu : le
				/// pneu colle ou glisse, tout ou rien, sans rigidité de dérive ; aucun moment
				/// ne freine le lacet quand les roues glissent et le contre-braquage bascule la
				/// force avant de 0 au plein : le dérapage est bistable (toupie ou rien).
				/// Avec lui, la capacité latérale suit l'angle de dérive a = atan2(|vLat|,
				/// |vLong|) : mu·Fs·f(a / pic), f(x) = x(2 - x) jusqu'au pic (rigidité
				/// 2·mu·Fs / pic, pente nulle au pic), puis descente linéaire jusqu'au palier
				/// `hostSlipPlateau` à 2·pic, puis le palier. L'impulsion reste au plus celle
				/// qui annule le glissement : jamais de dépassement, quel que soit le pas.
				/// `hostSlipPeakRad` = 0 (défaut) : ÉTEINT, branche non prise, le contact
				/// d'avant AU BIT (NkBancConduite identique). Posé par SetWheelTyreCurve. Ici et
				/// pas dans NkVehicleTuning, pour la même raison que plus haut.
				float32 hostSlipPeakRad = 0.f, hostSlipPlateau = 1.f;
				/// @brief `hostSlipPeakForce` : la part de mu·Fs que la courbe atteint à son pic, EN
				/// LATÉRAL SEUL (le cercle, donc le frein et la traction, restent à mu). Un arrière
				/// qui tient un peu moins que l'avant en latéral décroche le premier à la limite (le
				/// dérapage d'arcade), sans rien changer au freinage. 1 : la courbe pleine.
				float32 hostSlipPeakForce = 1.f;
		};

		class NkRoadSurface; // NkRoadSurface.h : la carte n'est lue que par le .cpp

		/**
		 * @brief Réglages d'un véhicule : suspension, rayon de roue, forces du moteur et du frein, direction,
		 *        frottement du pneu sur la route et sensibilité à la charge, résistance au roulement, traînée de l'air,
		 *        Ackermann, choix du solveur d'adhérence, frein moteur, amortissement du châssis. Raideur,
		 *        amortissement de suspension, forces du moteur et du frein et mu laissés à 0 sont dérivés de la masse
		 *        et des roues au premier sous-pas ; une aire frontale à 0 est tirée des demi-tailles du châssis à
		 *        chaque sous-pas.
		 * @ingroup PhysicsModule
		 */
		struct NkVehicleTuning {
				float32 restLength = 0.35f;	 ///< course de suspension (m)
				float32 wheelRadius = 0.35f; ///< m
				float32 stiffness = 0.f;	 ///< N/m : 0 = dérivé de la masse (Autotune)
				float32 damping = 0.f;		 ///< N.s/m : 0 = dérivé (60 % du critique)
				float32 maxSuspFactor = 4.f; ///< plafond : x fois le poids porté par roue
				float32 engineForce = 0.f;	 ///< N par roue motrice : 0 = dérivé (0.8 g)
				float32 brakeForce = 0.f;	 ///< N par roue : 0 = dérivé (1.2 g)
				float32 maxSteerDeg = 30.f; ///< Braquage maximal, en degrés.
				float32 steerRateDegPerSec = 180.f; ///< lissage d'une consigne créneau
				// ⚠️ 0 = DÉRIVÉ DU PNEU (2026-09-14). Cette ligne disait « 0 = friction
				// dynamique du matériau CHÂSSIS », et c'était la mauvaise GRANDEUR, pas
				// une valeur mal choisie : le contact qui décide de la tenue de route
				// est PNEU ↔ ROUTE, et le châssis ne touche jamais le sol : s'il le
				// touche, c'est un accident.
				// Ce que la mesure a montré : `SetChassisBox` ne pose que la DENSITÉ du
				// matériau. Les 0,40 ne venaient donc de personne : c'est le défaut de
				// `NkPhysicsMaterial::dynamicFriction`, jamais choisi pour une voiture.
				// Et le repli, lui, valait déjà 0,8 : le code savait quelle grandeur il
				// lui fallait, il ne la demandait simplement pas.
				float32 mu = 0.f; ///< 0 = dérivé de tyreFriction ci-dessous
				// LE FROTTEMENT DU PNEU SUR LA ROUTE. Défaut 0,90 : valeur d'une
				// gomme de routière sur bitume sec, et le choix de Rodolf
				// (« je dirais configurable meme si 0.90 me convient »).
				// Mesuré le 14/09 : accélération x2,7 à 5 m/s, 0->90 km/h de 14,45 s à
				// 4,91 s, freinage de 71,72 m à 35,15 m.
				// ⚠️ CE N'EST PAS ENCORE LE MODÈLE COMPLET, et je le dis ici plutôt que
				// de le laisser croire : `NkPhysicsMaterial` + `NkMixFriction(a, b)`
				// existent déjà et combinent DEUX surfaces ; le modèle exact serait
				// `NkMixFriction(pneu, matériau du sol touché par le rayon)`, donc un mu
				// PAR ROUE ET PAR CONTACT : la glace et le bitume cesseraient d'être le
				// même sol. Ce pas-là change le comportement sur TOUS les sols : il
				// attend une décision, pas une initiative.
				float32 tyreFriction = 0.90f; ///< mu du pneu ; sert quand mu vaut 0
				/// @brief ── LA SENSIBILITÉ À LA CHARGE (18/11/2026, arbitrage du coordinateur) ──
				/// Un vrai pneu adhère MOINS par newton quand on le charge plus (Magic
				/// Formula : mu = PDY1 + PDY2·dfz, PDY2 < 0). Sans elle, le cercle de
				/// friction est linéaire en Fs : la somme des forces vaut mu·m·g quel que
				/// soit le transfert de charge, et un tout-terrain haut sur pattes tient
				/// l'anneau à mu, comme une sportive basse.
				///   mu(Fs) = mu · (1 − k·dfz),  dfz = (Fs − Fz0) / Fz0,  Fz0 = m·g / n
				/// (la charge statique MOYENNE par roue). dfz est borné à (1 − k)/(2k) :
				/// au-delà, mu·Fs DÉCROÎTRAIT avec la charge, ce qu'aucun pneu ne fait.
				/// Un seul k pour le long. et le lat. : c'est un seul cercle de friction.
				/// ⚠️ 0 (le défaut) = le contact d'avant AU BIT : la branche n'est pas
				/// prise (empreinte de NkBancConduite, NK_BANC_EMPREINTE, 18/11). Pris en
				/// compte pour 0 < k < 1 seulement. Pneu de tourisme : ~0,16 (−PDY2/PDY1).
				float32 loadSensitivity = 0.f;
				/// @brief (23/12/2026) L'adhérence de glissement et la répartition du freinage
				/// sont par roue, posées par l'hôte : NkWheel::hostSlideGrip / hostBrake (la
				/// taille de ce Tuning est gardée par NkVehicleTuningIO.h).
				/// LE MONDE D'AVANT, pour pouvoir le remesurer (comme `alternateSweep` et
				/// `staticFriction`). true = on redérive mu du matériau du CHÂSSIS,
				/// c'est-à-dire 0,40, c'est-à-dire le comportement d'avant le 14/09.
				bool muFromChassis = false;
				// ── LE RELACHEMENT (2026-09-13) ───────────────────────────
				// Mesuré le 13/09 dans renderdemo : gaz relâchés, la voiture passait de
				// 6,318 à 5,951 m/s en 3 s. Or 6,318·exp(-0,02·3) = 5,950 : la SEULE
				// décélération était le `linearDamping` du corps. Autrement dit le
				// véhicule n'avait NI résistance au roulement NI frein moteur, et roulait
				// 300 m au point mort. Les deux sont des impulsions LONGITUDINALES,
				// donc elles passent par le cercle de friction comme tout le reste :
				// sur la glace elles ne peuvent pas freiner plus que mu ne le permet.
				float32 rollingResistance = 0.015f; ///< C_rr, sans dimension. Force = C_rr·Fsusp, donc
													// proportionnelle à la CHARGE : elle croît au transfert
													// et vaut zéro roue en l'air, sans une ligne de plus.
													// Pneu sur asphalte : 0,010 à 0,015.
				// ── LA TRAINÉE AÉRODYNAMIQUE (2026-09-13) ─────────────────────
				// ⚠️ CE COMMENTAIRE A ÉTÉ CORRIGÉ LE JOUR MÊME. Il affirmait d'abord
				// que toute la force moteur passe et que l'asymptote sans traînée vaut
				// 385 m/s. LES DEUX SONT FAUX, et la manière dont ils l'étaient vaut
				// d'être garde ici.
				//
				// Le chiffre venait d'un banc « plein gaz 90 s » posé sur un sol de
				// 400 × 400 m. La voiture atteignait le bord à t = 14,96 s et TOMBAIT
				// DANS LE VIDE : au verdict, 0 roue sur 4 touchait le sol et la somme
				// des forces de suspension valait 0,0 N. Le « palier » mesuré était la
				// vitesse limite d'un corps en CHUTE, et la force motrice qu'on en
				// déduisait (9 458 N ≈ 2·engineForce à 0,4 %) était une coïncidence.
				// *Un chiffre qui confirme trop bien l'hypothèse qu'on avait déjà est
				// le premier à vérifier.* Ce qui l'a détrompé n'est pas la vitesse,
				// c'est le compte des roues au sol.
				//
				// Remesuré sur un sol de 40 km, 4 roues au sol de bout en bout :
				//   • mu = 0,4000 → traction plafonnée à mu·ΣFsusp(motrices) = 2 354 N
				//     statique, quand 2·engineForce en demande 9 418 : la voiture est
				//     LIMITÉE PAR L'ADHÉRENCE et ne délivre que ~27 % de son moteur ;
				//   • avec le transfert de charge vers l'arrière, 2 505 N → vitesse de
				//     pointe prédite 50,73 m/s, MESURÉE 50,575 m/s (− 0,3 %).
				// Sans traînée, la même voiture dépasse 82 m/s (296 km/h) et monte
				// encore : c'est bien elle qui borne la vitesse de pointe.
				// ⚠️ DIFFÉRENCE DE NATURE avec le roulement et le frein moteur : ceux-là
				// passent par la gomme, donc le cercle de friction les borne. L'air
				// pousse la CAISSE : la traînée s'applique au centre de masse, HORS du
				// cercle, et elle agit aussi roues en l'air.
				float32 dragCd = 0.30f;		 ///< coefficient de traînée (voiture moderne)
				float32 airDensity = 1.225f; ///< kg/m³, air au niveau de la mer
				float32 frontalArea = 0.f;	 ///< m² : 0 = dérivé : 4·demiX·demiY, le RECTANGLE
											 // englobant du châssis. La vraie aire frontale d'une
											 // voiture vaut ~85 % de ce rectangle : ce défaut
											 // SURESTIME d'environ 15 %. C'est dit plutôt que
											 // corrigé par un 0,85 sorti de nulle part.
				// ── ACKERMANN (2026-09-13, conception §4 « une ligne ») ─────────
				// Les quatre roues doivent tourner autour du MÊME centre : la roue
				// intérieure braque PLUS que l'extérieure. L'empattement et la voie sont
				// DÉRIVÉS des ancres (Autotune), jamais saisis.
				// ⚠️ CE CHAMP CHANGE LE SENS DE maxSteerDeg : celui-ci devient l'angle de
				// la roue VIRTUELLE du centre, et la roue intérieure le DÉPASSE (34,19°
				// pour 30° sur la voiture du dépôt). Un plafond à 2·maxSteer empêche
				// l'absurde quand le rayon demandé descend sous la demi-voie.
				float32 ackermann = 1.f; ///< 0 = roues parallèles (avant le 13/09), 1 = géométrie exacte
				// ── BALAYAGE ALTERNÉ (2026-09-13) ────────────────────────
				// `NkApplyImpulseAtPoint` modifie le corps IMMÉDIATEMENT : la roue i+1
				// calcule son glissement sur un état déjà corrigé par la roue i. Le couple
				// gauche/droite n'est donc pas traité symétriquement, et il reste à chaque
				// sous-pas une impulsion de lacet résiduelle dont le signe est celui de
				// « quelle roue est passée la première ». Elle s'accumule : braquage NUL,
				// la voiture finissait à 700 m de côté pour 3 500 m parcourus.
				// Mesuré le 13/09 : lacet à t = 20 s, plein gaz, braquage nul :
				//    30 Hz 0,011559 | 60 Hz 0,003476 | 120 Hz 0,001448 | 240 Hz 0,000668
				// soit un rapport qui converge vers ~2,1 quand h est divisé par deux : la
				// dérive est en O(h) et TEND VERS ZÉRO quand h tend vers zéro. Il n'existe
				// donc AUCUN couple réel : c'est un artefact du solveur séquentiel. Et
				// l'ordre en donne le signe : balayage inversé → cap −7,854° au lieu de
				// +7,854°, au chiffre près.
				// Le correctif alterne le sens du balayage à chaque sous-pas : le biais du
				// pas n est compensé par le biais opposé du pas n+1. On ne passe PAS en
				// Jacobi (calculer les quatre impulsions sur le même état) : cela change
				// la nature du solveur et perd la stabilité que le Gauss-Seidel donne
				// gratuitement. L'alternance ne touche qu'à l'ordre.
				bool alternateSweep = true; ///< false = l'ordre fixe d'avant le 13/09
				/// @brief false = la retenue vise la vitesse du DÉBUT du pas (le comportement
				/// d'avant le 13/09, qui laissait la voiture fluer en pente frein serré).
				bool staticFriction = true;
				// ── LA RETENUE ANTICIPE AUSSI LES FORCES DU PAS (25/11/2026) ──────
				/// @brief Mesuré (test_relief, V1) : garée frein serré sur 10 %, la voiture
				/// glissait de 112 mm en 10 s, autant sur une boîte que sur le relief, et
				/// quatre sous-pas divisaient le glissement par 4 (O(h)). La cause : la
				/// retenue n'anticipait que la GRAVITÉ. Son impulsion, posée sous le centre
				/// de masse, se partage entre l'avance et le TANGAGE (masse effective
				/// 1/(1/M + h²/I) < M) ; le couple des suspensions, intégré APRÈS, annule
				/// ce tangage, et la part manquante de l'avance reste : g·sinθ·h·M·h²/I,
				/// soit 11 mm/s pour cette caisse. true = la vitesse visée en fin de pas
				/// compte aussi les forces et couples DÉJÀ posés pendant ce sous-pas
				/// (suspensions, traînée), et les roues TENUES (la retenue les arrête, la
				/// gomme ne glisse pas) repassent en impulsions cumulées, en long ET en
				/// travers (NkVehicle.cpp, bloc d.) ; false = le calcul d'avant le 25/11.
				/// Ne joue que là où la retenue est plafonnée par « de quoi l'arrêter »,
				/// c'est-à-dire près de l'arrêt.
				bool staticFrictionForces = true;
				// ── TRAÎNÉE DE VIRAGE (2026-09-14) ──────────────────────
				/// @brief Mesuré : sous saturation un virage coûtait **0,6 %** de vitesse, et
				/// au-delà la voiture en courbe décélérait 13 % de MOINS qu'en ligne
				/// droite. Autrement dit : on ne pouvait pas racler de la vitesse dans
				/// un virage, et négocier une courbe ne coûtait jamais rien.
				///
				/// Ce zéro n'était PAS un oubli : l'impulsion latérale annule le
				/// glissement EXACTEMENT (0,000000 m/s mesuré), et une force sans
				/// glissement ne travaille pas. Il n'y avait rien à dissiper.
				/// Ce qui manquait est ailleurs, et c'est physique : **un vrai pneu a
				/// besoin d'un ANGLE DE DÉRIVE pour produire sa force latérale.** La
				/// force est perpendiculaire au plan de la roue, la vitesse fait un
				/// angle alpha avec ce plan, donc la force a une composante OPPOSÉE À LA
				/// VITESSE. C'est la traînée INDUITE, et elle existe même sans glisser.
				///
				///   modèle linéaire : alpha = F_lat / C_alpha, C_alpha = k·Fs
				///   F_drag = F_lat·alpha = **c · F_lat² / Fs**,  c = 1/k
				///
				/// À l'échelle du véhicule, si la charge répartit la force latérale, cela
				/// se résume à **a_drag = c · a_lat² / g** : quadratique en accélération
				/// latérale, indépendant de la vitesse ET de la masse.
				///
				/// ⚠️ LE ZÉRO EST STRUCTUREL : F_lat = 0 donne F_drag = 0 par un produit
				/// par zéro, pas par un seuil. En ligne droite le comportement est donc
				/// inchangé AU BIT, et ce n'est pas une observation mais une garantie.
				///
				/// Défaut 0,083 = 1/12 : C_alpha/F_z vaut 10 à 15 par radian sur un pneu
				/// de tourisme. 0 = aucune traînée (le comportement d'avant le 14/09).
				float32 corneringDrag = 0.083f;
				// ⚠️ POURQUOI UN LISSAGE, ET POURQUOI IL N'EST PAS UN RÉGLAGE DE CONFORT.
				// Première version : la traînée lisait |Jlat|/h, l'impulsion du sous-pas.
				// Mon propre volet négatif l'a refusée : en LIGNE DROITE la décélération
				// passait de 1,16076 à 1,16158 m/s² au lieu de rester identique au bit.
				// Cause : la force latérale par roue OSCILLE autour de zéro (corrections
				// de suspension, léger lacet résiduel), et **la moyenne d'un carré n'est
				// pas le carré de la moyenne** : une traînée en F² transforme du bruit de
				// signe alterné en frottement permanent. 480 fois ce que la loi prédit.
				// On lisse donc la force latérale SIGNÉE avant de l'élever au carré : le
				// bruit à moyenne nulle s'annule, la force de virage soutenue survit.
				// C'est aussi ce que la physique dit : l'angle de dérive répond à la
				// force SOUTENUE, pas à une correction d'un sous-pas.
				// 0,1 s : vingt fois le sous-pas (assez pour moyenner), et vingt fois
				// moins qu'un virage (assez pour le suivre).
				float32 corneringDragTau = 0.1f; ///< s
				float32 engineBrake = 0.10f;	 ///< fraction de engineForce, par roue MOTRICE, gaz
												 // relâchés (|throttle| < 0,05). 0 = aucun frein moteur.
				float32 freezeSpeed = 0.05f;	 ///< m/s : sous ce glissement, on annule sec
				// ── L'AMORTISSEMENT DU CHÂSSIS (2026-09-14) ───────────────────────
				// ⚠️ Ce frottement était écrit EN DUR dans `SetChassisBox`
				// (`d.linearDamping = 0.02f`) : c'était le SEUL réglage du véhicule
				// absent de cette structure. Mesuré le 14/09 sur le banc 10, à 90 km/h :
				//
				//     amortissement 608,1 N  |  aéro 321,1 N  |  roulement 176,6 N
				//
				// soit **55 % de tout ce qui retient la voiture, et 1,9 fois l'air**.
				// Un frottement invisible, plus fort que l'aérodynamique, que personne
				// ne pouvait régler. Ce n'est pas un modèle de voiture : c'est un
				// amortisseur NUMÉRIQUE, et il doit pouvoir se dire.
				//
				// ⚠️ LA VALEUR PAR DÉFAUT NE BOUGE PAS : 0.02f, exactement ce qui était
				// écrit en dur. EXPOSER N'EST PAS CHANGER : le comportement du produit
				// est identique au bit tant que personne n'y touche.
				float32 linearDamping = 0.02f; ///< 1/s : v *= 1/(1 + linearDamping·dt)
		};

		/**
		 * @brief Véhicule à roues par rayons : un châssis rigide et des roues, chacune un rayon vers le bas et trois
		 *        forces (suspension, adhérence longitudinale et latérale) appliquées en un point du châssis. Il
		 *        s'enregistre auprès du monde, qui l'avance dans son sous-pas fixe.
		 * @note Conception : Engine/Noge/CONCEPTION_VEHICULE.md.
		 * @ingroup PhysicsModule
		 */
		class NkVehicle {
			public:
				/**
				 * @brief Crée un véhicule vide et l'enregistre auprès du monde.
				 * @param world Monde qui l'avancera ; il doit vivre plus longtemps que le véhicule.
				 */
				explicit NkVehicle(NkPhysicsWorld &world) noexcept;
				/**
				 * @brief Retire le véhicule du monde. Le corps du châssis reste dans le monde.
				 */
				~NkVehicle();
				/** @brief La copie est interdite. */
				NkVehicle(const NkVehicle &) = delete;
				/** @brief L'affectation par copie est interdite. */
				NkVehicle &operator=(const NkVehicle &) = delete;

				// ── la surface : voir CONCEPTION_VEHICULE.md §5 (16 lignes) ──
				/**
				 * @brief Crée le corps du châssis : une boîte dynamique de masse massKg (la densité en est tirée), dans
				 *        la couche kChassisLayer, amortissement angulaire 0,5 et linéaire Tuning().linearDamping. Un
				 *        second appel retire l'ancien corps du monde et le remplace. Les réglages dérivés seront
				 *        recalculés au prochain sous-pas.
				 * @param worldPos Centre de la boîte, en repère monde.
				 * @param halfExtents Demi-tailles de la boîte, en mètres (elles donnent aussi l'aire frontale dérivée).
				 * @param massKg Masse du châssis, en kilogrammes.
				 */
				void SetChassisBox(const NkVec3f &worldPos, const NkVec3f &halfExtents, float32 massKg);
				/**
				 * @brief Ajoute une roue ; les réglages dérivés (forces, empattement, voie) seront recalculés au
				 *        prochain sous-pas.
				 * @param localPos Ancrage de la suspension, en repère du châssis (le rayon part de là vers le bas du
				 *                 châssis).
				 * @param flags Drapeaux NkWheel::kSteered et NkWheel::kPowered, combinables.
				 * @return L'indice de la roue ajoutée.
				 */
				uint32 AddWheel(const NkVec3f &localPos, uint32 flags);
				// steer ∈ [-1,1], throttle ∈ [-1,1] (négatif = marche arrière), brake ∈ [0,1]
				/**
				 * @brief Pose les commandes du conducteur, lues au prochain sous-pas ; chaque valeur est bornée à son
				 *        intervalle.
				 * @param steer Direction, de -1 à 1.
				 * @param throttle Gaz, de -1 à 1 (négatif : marche arrière).
				 * @param brake Frein, de 0 à 1.
				 */
				void SetInput(float32 steer, float32 throttle, float32 brake) noexcept;

				// ── lecture ────────────────────────────────────────────────
				/**
				 * @brief Identifiant du corps du châssis.
				 * @return L'identifiant, ou NK_INVALID_BODY avant SetChassisBox.
				 */
				NkBodyId Chassis() const noexcept {
					return mChassis;
				}

				/**
				 * @brief Nombre de roues ajoutées.
				 * @return Ce nombre.
				 */
				uint32 WheelCount() const noexcept {
					return (uint32)mWheels.Size();
				}

				/**
				 * @brief État d'une roue, tel que le dernier sous-pas l'a écrit.
				 * @param i Indice de la roue, inférieur à WheelCount() (aucun contrôle).
				 * @return La roue, en lecture seule.
				 */
				const NkWheel &Wheel(uint32 i) const noexcept {
					return mWheels[(NkVector<NkWheel>::SizeType)i];
				}

				/**
				 * @brief (23/12/2026) Le sol sous la roue i, lu par l'hôte dans SA carte (voir
				 *        NkWheel::hostGrip) : facteur sur le mu du pneu, facteur sur C_rr. Reste posé
				 *        jusqu'au prochain appel ; (1, 1) rend le chemin d'avant au bit.
				 * @param i Indice de la roue ; hors de WheelCount(), rien n'est posé.
				 * @param grip Facteur sur le mu du pneu.
				 * @param rolling Facteur sur C_rr.
				 */
				void SetWheelSurface(uint32 i, float32 grip, float32 rolling) noexcept {
					if (i < WheelCount()) {
						mWheels[(NkVector<NkWheel>::SizeType)i].hostGrip = grip;
						mWheels[(NkVector<NkWheel>::SizeType)i].hostRolling = rolling;
					}
				}

				/**
				 * @brief (23/12/2026) Voir NkWheel::hostSlideGrip / hostBrake ; 1 rend le chemin d'avant au bit.
				 * @param i Indice de la roue ; hors de WheelCount(), rien n'est posé.
				 * @param taux Taux sur mu tant que la roue glisse.
				 */
				void SetWheelSlideGrip(uint32 i, float32 taux) noexcept {
					if (i < WheelCount())
						mWheels[(NkVector<NkWheel>::SizeType)i].hostSlideGrip = taux;
				}

				/**
				 * @brief Taux sur brakeForce pour la roue i (voir NkWheel::hostBrake) ; 1 rend le chemin d'avant au
				 * bit.
				 * @param i Indice de la roue ; hors de WheelCount(), rien n'est posé.
				 * @param taux Taux sur brakeForce.
				 */
				void SetWheelBrake(uint32 i, float32 taux) noexcept {
					if (i < WheelCount())
						mWheels[(NkVector<NkWheel>::SizeType)i].hostBrake = taux;
				}

				/**
				 * @brief (23/12/2026) Voir NkWheel::hostSlipPeakRad : picRad = 0 éteint le pneu à
				 *        courbe (le chemin d'avant au bit) ; palier et peakForce dans ]0, 1].
				 * @param i Indice de la roue ; hors de WheelCount(), rien n'est posé.
				 * @param picRad Angle de glissement du pic, en radians ; 0 éteint la courbe.
				 * @param plateau Part de la force gardée au-delà du pic, dans ]0, 1].
				 * @param peakForce Facteur sur la force au pic, dans ]0, 1].
				 */
				void SetWheelTyreCurve(uint32 i, float32 picRad, float32 plateau, float32 peakForce = 1.f) noexcept {
					if (i < WheelCount()) {
						NkWheel &w = mWheels[(NkVector<NkWheel>::SizeType)i];
						w.hostSlipPeakRad = picRad;
						w.hostSlipPlateau = plateau;
						w.hostSlipPeakForce = peakForce;
					}
				}

				/**
				 * @brief Réglages modifiables. Une valeur changée est lue au sous-pas suivant ; linearDamping n'est
				 *        reporté sur le châssis qu'au recalcul des valeurs dérivées (après SetChassisBox ou AddWheel).
				 * @return Les réglages, en écriture.
				 */
				NkVehicleTuning &Tuning() noexcept {
					return mTuning;
				}

				/**
				 * @brief Réglages en lecture seule.
				 * @return Les réglages.
				 */
				const NkVehicleTuning &Tuning() const noexcept {
					return mTuning;
				}

				/**
				 * @brief Vitesse du châssis le long de son axe avant (Forward() de son orientation).
				 * @return La vitesse en m/s, signée (négative en marche arrière) ; 0 sans châssis.
				 */
				float32 ForwardSpeed() const noexcept; // m/s, signé, le long de l'axe du châssis

				// ── la chaussée (16/11/2026) : voir NkRoadSurface.h ──
				// Une carte de relief et de matières posée SUR le sol que les rayons
				// touchent. nullptr (le défaut) : le chemin d'avant, au bit. La carte
				// n'est pas copiée : elle doit vivre plus longtemps que ce véhicule, ou
				// être retirée (SetRoadSurface(nullptr)) avant d'être détruite.
				// `tyreWidth` : largeur du pneu (m) sur laquelle l'enveloppe lit le relief.
				/**
				 * @brief Pose une carte de chaussée (relief, matières, eau) lue par les roues sur le sol que touchent
				 *        leurs rayons. La carte n'est pas copiée : elle doit vivre plus longtemps que le véhicule, ou
				 *        être retirée avant d'être détruite. nullptr (le défaut) rend le comportement sans carte.
				 * @param road Carte de chaussée, non possédée, ou nullptr pour la retirer.
				 * @param tyreWidth Largeur du pneu sur laquelle la roue lit le relief, en mètres (0,20 par défaut).
				 */
				void SetRoadSurface(const NkRoadSurface *road, float32 tyreWidth = 0.20f) noexcept {
					mRoad = road;
					mTyreWidth = tyreWidth;
				}

				/**
				 * @brief Carte de chaussée posée.
				 * @return La carte, ou nullptr.
				 */
				const NkRoadSurface *RoadSurface() const noexcept {
					return mRoad;
				}

				// Appelé par le monde, DANS le sous-pas fixe. Pas par le jeu.
				/**
				 * @brief Avance le véhicule d'un sous-pas : recalcule les réglages dérivés si besoin, réveille le
				 *        châssis, puis pour chaque roue lance le rayon, applique la suspension et l'adhérence au
				 *        châssis. Appelé par NkPhysicsWorld dans son sous-pas fixe ; le jeu ne l'appelle pas. Ne fait
				 *        rien sans châssis, sans roue ou si h n'est pas positif.
				 * @param h Durée du sous-pas, en secondes.
				 */
				void StepFixed(float32 h);

				// Couche de collision réservée aux châssis : les rayons des roues
				// l'ignorent, sinon chaque rayon touche son propre châssis.
				/** @brief La couche de collision des châssis (bit 8), que les rayons des roues ignorent. */
				static constexpr uint32 kChassisLayer = 1u << 8;

			private:
				void Autotune() noexcept;

				NkPhysicsWorld &mWorld;
				NkBodyId mChassis = NK_INVALID_BODY;
				float32 mMass = 0.f;
				NkVector<NkWheel> mWheels;
				NkVehicleTuning mTuning;
				NkVec3f mHalf{};		  // demi-tailles du châssis (aire frontale dérivée)
				float32 mWheelBase = 0.f; // empattement, dérivé des ancres (Ackermann)
				float32 mTrack = 0.f;	  // voie avant, dérivée des ancres (Ackermann)
				float32 mSteer = 0.f, mThrottle = 0.f, mBrake = 0.f;
				bool mTuned = false;
				uint32 mSweep = 0;					  // parité du sous-pas (balayage alterné)
				const NkRoadSurface *mRoad = nullptr; // la chaussée (16/11/2026), non possédée
				float32 mTyreWidth = 0.20f;			  // m
		};

	} // namespace physics
} // namespace nkentseu

#endif // __NKENTSEU_NKPHYSICS_NKVEHICLE_H__
