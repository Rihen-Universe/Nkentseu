/**
 * @file NkVehicleSpec.h
 * @brief Fiche technique d'un véhicule (caisse, moteur, transmission) et chaîne de traction branchée à NkVehicle.
 * @details POURQUOI CE FICHIER
 *
 *          `NkVehicle` connaît une force motrice CONSTANTE par roue (`engineForce`). Une
 *          voiture réelle n'en a pas : elle a une courbe de couple, une boîte, un pont,
 *          des pertes et des pièces qui tournent. Avec une force constante, on ne peut
 *          pas tenir À LA FOIS le 0-100 et la vitesse de pointe d'une voiture publiée :
 *          l'un fixe la force à bas régime, l'autre la puissance en haut.
 *
 *          Ce fichier ne touche PAS `NkVehicle` (le contact pneu-route, le cercle de
 *          frottement, la suspension restent les siens). Il ajoute deux choses :
 *            1. `NkVehicleSpec` : la fiche, en données pures (unités SI) ;
 *            2. `NkDrivetrain`  : la chaîne de traction. Avant chaque pas, elle calcule
 *               la force à la roue (couple au régime × rapport × pont × rendement / rayon,
 *               divisée par le facteur de masse tournante) et la pose dans
 *               `Tuning().engineForce`. Le cercle de frottement de `NkVehicle` la borne
 *               ensuite, comme il borne tout le reste.
 *
 *          La lecture du fichier (JSON) vit dans Noge (`Noge/Physics/NkVehicleSpecIO.h`),
 *          pour la même raison que `NkVehicleTuningIO.h` : NKPhysics reste une
 *          bibliothèque de simulation PURE, sans format ni fichier.
 *
 *          LA MASSE NOMINALE ET LA MASSE SIMULÉE
 *
 *          Les freins, les ressorts et la hauteur de caisse sont du MATÉRIEL : ils sont
 *          calculés une fois, à la masse de la fiche (`nominalMassKg`), puis ne bougent
 *          plus. `massKg` est la masse simulée. Une fiche faussée (masse ×2) garde donc
 *          les freins et les ressorts de la vraie voiture : c'est ce que la contre-épreuve
 *          du banc exige : une erreur de fiche doit se VOIR, pas être compensée.
 * @ingroup PhysicsModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKPHYSICS_NKVEHICLESPEC_H__
#define __NKENTSEU_NKPHYSICS_NKVEHICLESPEC_H__
#include "NKPhysics/NkVehicle.h"

namespace nkentseu {
	namespace physics {

		/**
		 * @brief Roues motrices d'une fiche : NK_DriveLayout_Front (avant), NK_DriveLayout_Rear (arrière),
		 *        NK_DriveLayout_All (toutes).
		 */
		enum class NkDriveLayout : uint32 { NK_DriveLayout_Front = 0, NK_DriveLayout_Rear = 1, NK_DriveLayout_All = 2 };

		/**
		 * @brief Fiche technique d'un véhicule, en données pures (unités SI) : caisse et géométrie, suspension, pneus
		 *        et freins, courbe de couple, transmission. Le matériel (raideur, amortissement, freins) se calcule à
		 *        nominalMassKg (NkSpecDeriveHardware) ; massKg est la masse simulée.
		 * @ingroup PhysicsModule
		 */
		struct NkVehicleSpec {
				/** @brief Le nombre maximal de rapports de boîte (taille de gears). */
				static constexpr uint32 kMaxGears = 10;
				/** @brief Le nombre maximal de points de la courbe de couple (taille de curveRpm et curveNm). */
				static constexpr uint32 kMaxCurve = 16;
				// ── la caisse ──────────────────────────────────────────────────
				float32 massKg = 0.f;		 ///< masse SIMULÉE (kg)
				float32 nominalMassKg = 0.f; ///< masse de la fiche : freins, ressorts, assiette
				float32 length = 0.f, width = 0.f, height = 0.f; ///< Longueur, largeur et hauteur, en mètres.
				float32 wheelBase = 0.f; ///< Empattement.
				float32 trackFront = 0.f; ///< 0 avec trois roues : une seule roue avant, au milieu
				float32 trackRear = 0.f; ///< Voie arrière.
				uint32 wheelCount = 4;		///< 4, ou 3 (une roue avant)
				float32 frontWeight = 0.5f; ///< part du poids sur l'essieu avant, à l'arrêt
				float32 cgHeight = 0.5f;	///< hauteur du centre de gravité (m)
				float32 groundClearance = 0.15f; ///< Garde au sol.
				float32 wheelRadiusFront = 0.33f, wheelRadiusRear = 0.33f; ///< rayon SOUS CHARGE (m)
				// ── suspension, pneus, freins (matériel : calculé à nominalMassKg) ──
				float32 suspTravel = 0.2f; ///< course (m)
				float32 stiffness = 0.f;   ///< N/m par roue
				float32 damping = 0.f;	   ///< N.s/m par roue
				float32 brakeForceN = 0.f; ///< N par roue (ABS : c'est l'adhérence qui borne)
				float32 tyreMu = 0.9f; ///< Adhérence des pneus.
				float32 tyreLoadSensitivity = 0.f; ///< k de NkVehicleTuning::loadSensitivity (0 = aucune)
				float32 rollingResistance = 0.012f; ///< Coefficient de résistance au roulement.
				float32 corneringDrag = 0.083f; ///< Coefficient de traînée en virage.
				float32 maxSteerDeg = 33.f; ///< Braquage maximal, en degrés.
				float32 dragCd = 0.35f, frontalArea = 2.f; ///< Coefficient de traînée et surface frontale.
				// ── le moteur ──────────────────────────────────────────────────
				uint32 curveCount = 0; ///< Nombre de points de la courbe de couple.
				float32 curveRpm[kMaxCurve] = {}; ///< Régimes de la courbe.
				float32 curveNm[kMaxCurve] = {}; ///< Couples de la courbe, en N.m.
				float32 powerW = 0.f, powerRpm = 0.f; ///< publics : servent au contrôle
				float32 torqueNm = 0.f, torqueRpm = 0.f; ///< Couple maximal et son régime.
				float32 idleRpm = 750.f; ///< Régime de ralenti.
				float32 launchRpm = 2000.f;		 ///< départ embrayé (manuelle) ou calage du convertisseur
				float32 redlineRpm = 6000.f;	 ///< coupure d'allumage
				float32 engineBrakeFrac = 0.15f; ///< couple de frein moteur / couple maxi
				// ── la transmission ────────────────────────────────────────────
				NkDriveLayout layout = NkDriveLayout::NK_DriveLayout_Rear; ///< Roues motrices.
				bool automatic = false; ///< Vrai si la boîte est automatique.
				float32 converterStall = 0.f; ///< multiplication au calage (0 = embrayage sec)
				uint32 gearCount = 0; ///< Nombre de rapports.
				float32 gears[kMaxGears] = {}; ///< Les rapports.
				float32 finalDrive = 1.f; ///< Rapport du pont.
				float32 efficiency = 0.87f; ///< Rendement de la transmission.
				float32 shiftTime = 0.4f;							///< s sans traction pendant un passage
				float32 rotInertiaA = 0.04f, rotInertiaB = 0.0025f; ///< 1 + a + b·(rapport total)²
				float32 speedLimitMs = 0.f;							///< limiteur de vitesse (0 = aucun)
				// ── l'échelle (23/12/2026) ─────────────────────────────────────
				/// @brief Plancher de la DEMI-HAUTEUR de la boîte du châssis (m). 0,1 m était
				/// écrit en dur dans NkBuildVehicle : juste pour une voiture, mais un
				/// jouet de 12 cm (cg 2 cm, garde 6 mm) y recevait une caisse de 20 cm
				/// de haut enfoncée de 8 cm dans le sol. Le défaut garde 0,1 : rien ne
				/// bouge pour les fiches existantes (NkDrivingBench identique au bit).
				float32 chassisMinHalfHeight = 0.1f;
		};

		// Couple moteur (N.m) au régime donné, interpolé sur la courbe ; 0 au-delà
		// du régime maxi (coupure), constant sous le premier point.
		/**
		 * @brief Couple du moteur à un régime, interpolé linéairement sur la courbe : la valeur du premier point sous
		 *        son régime, celle du dernier point au-delà de la courbe, et 0 à partir du régime de coupure
		 *        (redlineRpm) ou sans courbe.
		 * @param s Fiche (curveCount, curveRpm, curveNm, redlineRpm).
		 * @param rpm Régime du moteur, en tours par minute.
		 * @return Le couple, en N·m.
		 */
		float32 NkSpecTorque(const NkVehicleSpec &s, float32 rpm) noexcept;
		// Plus grande puissance (W) de la courbe, échantillonnée finement.
		/**
		 * @brief Plus grande puissance de la courbe : couple × régime, échantillonné en 2 001 points du premier au
		 *        dernier régime de la courbe (borné juste sous la coupure).
		 * @param s Fiche.
		 * @return La puissance en watts ; 0 si la courbe a moins de deux points.
		 */
		float32 NkSpecCurvePeakPower(const NkVehicleSpec &s) noexcept;
		// Plus grand couple (N.m) de la courbe.
		/**
		 * @brief Plus grand couple parmi les points de la courbe.
		 * @param s Fiche.
		 * @return Le couple en N·m ; 0 sans courbe.
		 */
		float32 NkSpecCurvePeakTorque(const NkVehicleSpec &s) noexcept;
		// Calcule le MATÉRIEL (raideur, amortissement, freins) depuis la masse de la
		// fiche. `suspFreqHz`, `dampingRatio` : règles de classe de la fiche. Les
		// freins sont dimensionnés pour bloquer la roue la plus chargée en freinage
		// à l'adhérence `tyreMu`, avec 10 % de marge (l'ABS borne ensuite).
		/**
		 * @brief Calcule le matériel depuis la masse de la fiche (nominalMassKg) : raideur par roue pour la fréquence
		 *        de suspension voulue, amortissement au taux voulu du critique, et force de frein par roue capable de
		 *        bloquer, avec 10 % de marge, la roue avant la plus chargée en freinage à l'adhérence tyreMu.
		 * @param s Fiche modifiée : stiffness, damping et brakeForceN sont réécrits.
		 * @param suspFreqHz Fréquence propre de la suspension, en hertz.
		 * @param dampingRatio Taux d'amortissement, en fraction de l'amortissement critique.
		 */
		void NkSpecDeriveHardware(NkVehicleSpec &s, float32 suspFreqHz, float32 dampingRatio) noexcept;
		// Contrôle de cohérence : nullptr si la fiche est utilisable, sinon la raison.
		/**
		 * @brief Contrôle la cohérence d'une fiche : masses, nombre de roues (3 ou 4), géométrie, répartition des
		 *        masses, centre de gravité, matériel dérivé, rapports strictement décroissants, pont et rendement,
		 *        courbe à régimes croissants qui rend le couple public (à 1 %) et la puissance publique (à 2,5 %),
		 *        course plus longue que l'enfoncement statique.
		 * @param s Fiche contrôlée.
		 * @return nullptr si la fiche est utilisable, sinon la raison du refus (texte statique).
		 */
		const char *NkSpecCheck(const NkVehicleSpec &s) noexcept;
		// Pose la caisse et les roues d'une voiture NEUVE (aucune roue encore), les
		// roues au sol sous `groundPos`, l'avant vers +Z, et règle son Tuning.
		// Le centre de masse est la boîte du châssis : il est placé entre les essieux
		// selon `frontWeight`, à `cgHeight` du sol. Rend false si la fiche est refusée.
		/**
		 * @brief Monte une voiture neuve d'après la fiche : règle son Tuning (linearDamping à 0 compris), crée le
		 *        châssis (centre de masse entre les essieux selon frontWeight, à cgHeight du sol) et ajoute les roues
		 *        au sol sous groundPos, l'avant vers +Z, la caisse à plat sous la charge nominale. Ordre des roues :
		 *        avant x < 0, avant x > 0, arrière x < 0, arrière x > 0 (une seule roue avant, en x = 0, pour trois
		 *        roues).
		 * @param car Véhicule sans aucune roue.
		 * @param s Fiche ; elle doit passer NkSpecCheck.
		 * @param groundPos Point du sol sous le véhicule, en repère monde.
		 * @return false si la fiche est refusée ou si le véhicule a déjà des roues (rien n'est alors modifié) ; true
		 *         sinon.
		 */
		bool NkBuildVehicle(NkVehicle &car, const NkVehicleSpec &s, const NkVec3f &groundPos) noexcept;

		// ── LA CHAÎNE DE TRACTION ─────────────────────────────────────────────
		// À appeler AVANT chaque `world.Step(h)` (un sous-pas par Step) : elle lit la
		// vitesse, choisit le rapport, calcule la force, la pose dans le Tuning et
		// appelle `SetInput`. Le conducteur ne donne que volant, gaz, frein.
		/**
		 * @brief Chaîne de traction d'une fiche. Drive, appelé avant chaque pas du monde, lit la vitesse, choisit le
		 *        rapport (montée et descente automatiques), calcule la force à la roue, la pose dans le Tuning du
		 *        véhicule et appelle SetInput. Pas de marche arrière : un gaz négatif ne donne aucune traction.
		 * @ingroup PhysicsModule
		 */
		class NkDrivetrain {
			public:
				/**
				 * @brief Attache une fiche et remet la chaîne au premier rapport, au ralenti, sans passage en cours.
				 * @param s Fiche, non copiée (elle doit vivre tant que la chaîne s'en sert), ou nullptr pour détacher.
				 */
				void Bind(const NkVehicleSpec *s) noexcept {
					mSpec = s;
					mGear = 0;
					mShiftLeft = 0.f;
					mRpm = s ? s->idleRpm : 0.f;
					mForce = 0.f;
				}

				/**
				 * @brief Avance la chaîne d'un pas : pendant un passage de rapport, aucune traction ; sinon, force sur
				 *        le rapport engagé et choix du rapport ; gaz relâché, frein moteur. Écrit engineForce et
				 *        engineBrake du Tuning, puis appelle car.SetInput. Ne fait rien sans fiche ou sans rapport.
				 * @param car Véhicule piloté.
				 * @param steer Direction, de -1 à 1, transmise telle quelle.
				 * @param throttle Gaz, de 0 à 1 ; jusqu'à 0,05, c'est un gaz relâché.
				 * @param brake Frein, de 0 à 1, transmis tel quel.
				 * @param h Durée du pas, en secondes (elle décompte le passage de rapport).
				 */
				void Drive(NkVehicle &car, float32 steer, float32 throttle, float32 brake, float32 h) noexcept;

				/**
				 * @brief Rapport engagé.
				 * @return Le rapport, 1 pour le premier.
				 */
				uint32 Gear() const noexcept {
					return mGear + 1u;
				} // 1 = premier rapport

				/**
				 * @brief Régime du moteur au dernier Drive.
				 * @return Le régime, en tours par minute.
				 */
				float32 Rpm() const noexcept {
					return mRpm;
				}

				/**
				 * @brief Force totale à la roue calculée au dernier Drive, avant le cercle de frottement.
				 * @return La force en newtons (0 pendant un passage de rapport ou gaz relâché).
				 */
				float32 WheelForce() const noexcept {
					return mForce;
				} // N, total, avant le cercle de frottement

				/**
				 * @brief Indique si un passage de rapport est en cours.
				 * @return true pendant le passage (aucune traction).
				 */
				bool Shifting() const noexcept {
					return mShiftLeft > 0.f;
				}

				// Force à la roue (N) sur le rapport g, à la vitesse v, gaz `throttle`.
				/**
				 * @brief Force à la roue sur un rapport, à une vitesse et un gaz donnés : couple au régime (embrayage
				 *        qui patine au départ, ou convertisseur), × rapport × pont × rendement / rayon, corrigée des
				 *        masses tournantes, puis coupée par le limiteur de vitesse. Une fiche doit être attachée
				 *        (Bind).
				 * @param g Indice du rapport, 0 pour le premier, inférieur à gearCount.
				 * @param v Vitesse du véhicule, en m/s.
				 * @param throttle Gaz, de 0 à 1 ; jusqu'à 0,05, la force est nulle.
				 * @param rpmOut Reçoit le régime du moteur sur ce rapport.
				 * @return La force totale, en newtons.
				 */
				float32 ForceInGear(uint32 g, float32 v, float32 throttle, float32 &rpmOut) const noexcept;

			private:
				const NkVehicleSpec *mSpec = nullptr;
				uint32 mGear = 0;
				float32 mShiftLeft = 0.f;
				float32 mRpm = 0.f;
				float32 mForce = 0.f;
		};

	} // namespace physics
} // namespace nkentseu

#endif // __NKENTSEU_NKPHYSICS_NKVEHICLESPEC_H__
