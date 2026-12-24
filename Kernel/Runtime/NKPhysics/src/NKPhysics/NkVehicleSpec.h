#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkVehicleSpec.h — la FICHE TECHNIQUE d'un véhicule, branchée à NkVehicle
// (18/11/2026, accord de Rodolf du 17/11 : « une fiche technique branchée au
// moteur physique »).
//
// POURQUOI CE FICHIER
// -------------------
// `NkVehicle` connaît une force motrice CONSTANTE par roue (`engineForce`). Une
// voiture réelle n'en a pas : elle a une courbe de couple, une boîte, un pont,
// des pertes et des pièces qui tournent. Avec une force constante, on ne peut
// pas tenir À LA FOIS le 0-100 et la vitesse de pointe d'une voiture publiée :
// l'un fixe la force à bas régime, l'autre la puissance en haut.
//
// Ce fichier ne touche PAS `NkVehicle` (le contact pneu-route, le cercle de
// frottement, la suspension restent les siens). Il ajoute deux choses :
//   1. `NkVehicleSpec` : la fiche, en données pures (unités SI) ;
//   2. `NkDrivetrain`  : la chaîne de traction. Avant chaque pas, elle calcule
//      la force à la roue (couple au régime × rapport × pont × rendement / rayon,
//      divisée par le facteur de masse tournante) et la pose dans
//      `Tuning().engineForce`. Le cercle de frottement de `NkVehicle` la borne
//      ensuite, comme il borne tout le reste.
//
// La lecture du fichier (JSON) vit dans Noge (`Noge/Physics/NkVehicleSpecIO.h`),
// pour la même raison que `NkVehicleTuningIO.h` : NKPhysics reste une
// bibliothèque de simulation PURE, sans format ni fichier.
//
// LA MASSE NOMINALE ET LA MASSE SIMULÉE
// --------------------------------------
// Les freins, les ressorts et la hauteur de caisse sont du MATÉRIEL : ils sont
// calculés une fois, à la masse de la fiche (`nominalMassKg`), puis ne bougent
// plus. `massKg` est la masse simulée. Une fiche faussée (masse ×2) garde donc
// les freins et les ressorts de la vraie voiture — c'est ce que la contre-épreuve
// du banc exige : une erreur de fiche doit se VOIR, pas être compensée.
// =============================================================================
#include "NKPhysics/NkVehicle.h"

namespace nkentseu {
	namespace physics {

		enum class NkDriveLayout : uint32 { kFront = 0, kRear = 1, kAll = 2 };

		struct NkVehicleSpec {
				static constexpr uint32 kMaxGears = 10;
				static constexpr uint32 kMaxCurve = 16;
				// ── la caisse ──────────────────────────────────────────────────
				float32 massKg = 0.f;		 // masse SIMULÉE (kg)
				float32 nominalMassKg = 0.f; // masse de la fiche : freins, ressorts, assiette
				float32 length = 0.f, width = 0.f, height = 0.f;
				float32 wheelBase = 0.f;
				float32 trackFront = 0.f; // 0 avec trois roues : une seule roue avant, au milieu
				float32 trackRear = 0.f;
				uint32 wheelCount = 4;		  // 4, ou 3 (une roue avant)
				float32 frontWeight = 0.5f;	  // part du poids sur l'essieu avant, à l'arrêt
				float32 cgHeight = 0.5f;	  // hauteur du centre de gravité (m)
				float32 groundClearance = 0.15f;
				float32 wheelRadiusFront = 0.33f, wheelRadiusRear = 0.33f; // rayon SOUS CHARGE (m)
				// ── suspension, pneus, freins (matériel : calculé à nominalMassKg) ──
				float32 suspTravel = 0.2f;	 // course (m)
				float32 stiffness = 0.f;	 // N/m par roue
				float32 damping = 0.f;		 // N.s/m par roue
				float32 brakeForceN = 0.f;	 // N par roue (ABS : c'est l'adhérence qui borne)
				float32 tyreMu = 0.9f;
				float32 tyreLoadSensitivity = 0.f; // k de NkVehicleTuning::loadSensitivity (0 = aucune)
				float32 rollingResistance = 0.012f;
				float32 corneringDrag = 0.083f;
				float32 maxSteerDeg = 33.f;
				float32 dragCd = 0.35f, frontalArea = 2.f;
				// ── le moteur ──────────────────────────────────────────────────
				uint32 curveCount = 0;
				float32 curveRpm[kMaxCurve] = {};
				float32 curveNm[kMaxCurve] = {};
				float32 powerW = 0.f, powerRpm = 0.f; // publics : servent au contrôle
				float32 torqueNm = 0.f, torqueRpm = 0.f;
				float32 idleRpm = 750.f;
				float32 launchRpm = 2000.f; // départ embrayé (manuelle) ou calage du convertisseur
				float32 redlineRpm = 6000.f; // coupure d'allumage
				float32 engineBrakeFrac = 0.15f; // couple de frein moteur / couple maxi
				// ── la transmission ────────────────────────────────────────────
				NkDriveLayout layout = NkDriveLayout::kRear;
				bool automatic = false;
				float32 converterStall = 0.f; // multiplication au calage (0 = embrayage sec)
				uint32 gearCount = 0;
				float32 gears[kMaxGears] = {};
				float32 finalDrive = 1.f;
				float32 efficiency = 0.87f;
				float32 shiftTime = 0.4f; // s sans traction pendant un passage
				float32 rotInertiaA = 0.04f, rotInertiaB = 0.0025f; // 1 + a + b·(rapport total)²
				float32 speedLimitMs = 0.f; // limiteur de vitesse (0 = aucun)
				// ── l'échelle (23/12/2026) ─────────────────────────────────────
				// Plancher de la DEMI-HAUTEUR de la boîte du châssis (m). 0,1 m était
				// écrit en dur dans NkBuildVehicle : juste pour une voiture, mais un
				// jouet de 12 cm (cg 2 cm, garde 6 mm) y recevait une caisse de 20 cm
				// de haut enfoncée de 8 cm dans le sol. Le défaut garde 0,1 : rien ne
				// bouge pour les fiches existantes (NkBancConduite identique au bit).
				float32 chassisMinHalfHeight = 0.1f;
		};

		// Couple moteur (N.m) au régime donné, interpolé sur la courbe ; 0 au-delà
		// du régime maxi (coupure), constant sous le premier point.
		float32 NkSpecTorque(const NkVehicleSpec &s, float32 rpm) noexcept;
		// Plus grande puissance (W) de la courbe, échantillonnée finement.
		float32 NkSpecCurvePeakPower(const NkVehicleSpec &s) noexcept;
		// Plus grand couple (N.m) de la courbe.
		float32 NkSpecCurvePeakTorque(const NkVehicleSpec &s) noexcept;
		// Calcule le MATÉRIEL (raideur, amortissement, freins) depuis la masse de la
		// fiche. `suspFreqHz`, `dampingRatio` : règles de classe de la fiche. Les
		// freins sont dimensionnés pour bloquer la roue la plus chargée en freinage
		// à l'adhérence `tyreMu`, avec 10 % de marge (l'ABS borne ensuite).
		void NkSpecDeriveHardware(NkVehicleSpec &s, float32 suspFreqHz, float32 dampingRatio) noexcept;
		// Contrôle de cohérence : nullptr si la fiche est utilisable, sinon la raison.
		const char *NkSpecCheck(const NkVehicleSpec &s) noexcept;
		// Pose la caisse et les roues d'une voiture NEUVE (aucune roue encore), les
		// roues au sol sous `groundPos`, l'avant vers +Z, et règle son Tuning.
		// Le centre de masse est la boîte du châssis : il est placé entre les essieux
		// selon `frontWeight`, à `cgHeight` du sol. Rend false si la fiche est refusée.
		bool NkBuildVehicle(NkVehicle &car, const NkVehicleSpec &s, const NkVec3f &groundPos) noexcept;

		// ── LA CHAÎNE DE TRACTION ─────────────────────────────────────────────
		// À appeler AVANT chaque `world.Step(h)` (un sous-pas par Step) : elle lit la
		// vitesse, choisit le rapport, calcule la force, la pose dans le Tuning et
		// appelle `SetInput`. Le conducteur ne donne que volant, gaz, frein.
		class NkDrivetrain {
			public:
				void Bind(const NkVehicleSpec *s) noexcept {
					mSpec = s;
					mGear = 0;
					mShiftLeft = 0.f;
					mRpm = s ? s->idleRpm : 0.f;
					mForce = 0.f;
				}
				void Drive(NkVehicle &car, float32 steer, float32 throttle, float32 brake, float32 h) noexcept;
				uint32 Gear() const noexcept { return mGear + 1u; } // 1 = premier rapport
				float32 Rpm() const noexcept { return mRpm; }
				float32 WheelForce() const noexcept { return mForce; } // N, total, avant le cercle de frottement
				bool Shifting() const noexcept { return mShiftLeft > 0.f; }
				// Force à la roue (N) sur le rapport g, à la vitesse v, gaz `throttle`.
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
