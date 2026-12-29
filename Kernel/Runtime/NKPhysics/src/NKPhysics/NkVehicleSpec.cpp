// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkVehicleSpec.cpp — la fiche technique branchée à NkVehicle (18/11/2026).
// Voir NkVehicleSpec.h. Aucune valeur de NkVehicle n'est changée par défaut :
// rien de ceci ne tourne tant qu'un appelant ne construit pas une voiture par
// `NkBuildVehicle` et ne la conduit pas par `NkDrivetrain`.
// =============================================================================
#include "NKPhysics/NkVehicleSpec.h"
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace physics {

		namespace {
			constexpr float32 kGrav = 9.81f;
			constexpr float32 kTwoPi = 6.28318530718f;
			constexpr float32 kRpmToRad = kTwoPi / 60.f; // tr/min -> rad/s

			inline float32 Mx(float32 a, float32 b) {
				return a > b ? a : b;
			}

			inline float32 Mn(float32 a, float32 b) {
				return a < b ? a : b;
			}

			inline float32 Cl(float32 x, float32 a, float32 b) {
				return x < a ? a : (x > b ? b : x);
			}

			float32 DrivenRadius(const NkVehicleSpec &s) {
				if (s.layout == NkDriveLayout::NK_DriveLayout_Front)
					return s.wheelRadiusFront;
				if (s.layout == NkDriveLayout::NK_DriveLayout_Rear)
					return s.wheelRadiusRear;
				return 0.5f * (s.wheelRadiusFront + s.wheelRadiusRear);
			}

			uint32 PoweredCount(const NkVehicleSpec &s) {
				if (s.layout == NkDriveLayout::NK_DriveLayout_All)
					return s.wheelCount;
				if (s.layout == NkDriveLayout::NK_DriveLayout_Front)
					return s.wheelCount == 3u ? 1u : 2u;
				return 2u;
			}

			// Part du poids portée par UNE roue avant (à l'arrêt, puis avec un
			// transfert longitudinal `transfer` = a·h/empattement en g).
			float32 FrontWheelShare(const NkVehicleSpec &s, float32 transfer) {
				const float32 axle = s.frontWeight + transfer;
				return s.wheelCount == 3u ? axle : 0.5f * axle;
			}
		} // namespace

		float32 NkSpecTorque(const NkVehicleSpec &s, float32 rpm) noexcept {
			const uint32 n = s.curveCount;
			if (n == 0u)
				return 0.f;
			if (rpm >= s.redlineRpm)
				return 0.f; // coupure d'allumage
			if (rpm <= s.curveRpm[0])
				return s.curveNm[0];
			for (uint32 i = 1; i < n; ++i) {
				if (rpm <= s.curveRpm[i]) {
					const float32 r0 = s.curveRpm[i - 1], r1 = s.curveRpm[i];
					const float32 t = (r1 > r0) ? (rpm - r0) / (r1 - r0) : 1.f;
					return s.curveNm[i - 1] + (s.curveNm[i] - s.curveNm[i - 1]) * t;
				}
			}
			return s.curveNm[n - 1u];
		}

		float32 NkSpecCurvePeakPower(const NkVehicleSpec &s) noexcept {
			if (s.curveCount < 2u)
				return 0.f;
			const float32 r0 = s.curveRpm[0];
			const float32 r1 = Mn(s.curveRpm[s.curveCount - 1u], s.redlineRpm - 1.f);
			float32 best = 0.f;
			for (int32 i = 0; i <= 2000; ++i) {
				const float32 r = r0 + (r1 - r0) * (float32)i / 2000.f;
				best = Mx(best, NkSpecTorque(s, r) * r * kRpmToRad);
			}
			return best;
		}

		float32 NkSpecCurvePeakTorque(const NkVehicleSpec &s) noexcept {
			float32 best = 0.f;
			for (uint32 i = 0; i < s.curveCount; ++i)
				best = Mx(best, s.curveNm[i]);
			return best;
		}

		void NkSpecDeriveHardware(NkVehicleSpec &s, float32 suspFreqHz, float32 dampingRatio) noexcept {
			const float32 n = (float32)(s.wheelCount ? s.wheelCount : 4u);
			const float32 mWheel = s.nominalMassKg / n;
			const float32 w = kTwoPi * suspFreqHz;
			s.stiffness = mWheel * w * w;
			s.damping = dampingRatio * 2.f * math::NkSqrt(s.stiffness * mWheel);
			// La roue avant la plus chargée en freinage à l'adhérence : transfert
			// mu·h/empattement. Des freins capables de la BLOQUER (marge 10 %) : ce
			// n'est plus le frein qui borne mais le pneu, comme avec l'ABS.
			const float32 transfer = (s.wheelBase > 0.f) ? s.tyreMu * s.cgHeight / s.wheelBase : 0.f;
			s.brakeForceN = 1.1f * s.tyreMu * s.nominalMassKg * kGrav * FrontWheelShare(s, transfer);
		}

		const char *NkSpecCheck(const NkVehicleSpec &s) noexcept {
			if (s.massKg <= 0.f || s.nominalMassKg <= 0.f)
				return "masse nulle";
			if (s.wheelCount != 3u && s.wheelCount != 4u)
				return "nombre de roues (3 ou 4)";
			if (s.wheelBase <= 0.f || s.trackRear <= 0.f || (s.wheelCount == 4u && s.trackFront <= 0.f))
				return "empattement ou voies";
			if (s.wheelRadiusFront <= 0.f || s.wheelRadiusRear <= 0.f)
				return "rayon de roue";
			if (s.frontWeight <= 0.05f || s.frontWeight >= 0.95f)
				return "repartition des masses";
			if (s.cgHeight <= s.groundClearance)
				return "centre de gravite sous la garde au sol";
			if (s.stiffness <= 0.f || s.damping <= 0.f || s.brakeForceN <= 0.f)
				return "materiel non derive (NkSpecDeriveHardware)";
			if (s.gearCount == 0u || s.gearCount > NkVehicleSpec::kMaxGears)
				return "rapports de boite";
			for (uint32 i = 0; i < s.gearCount; ++i)
				if (s.gears[i] <= 0.f || (i > 0u && s.gears[i] >= s.gears[i - 1u]))
					return "rapports non decroissants";
			if (s.finalDrive <= 0.f || s.efficiency <= 0.f || s.efficiency > 1.f)
				return "pont ou rendement";
			if (s.curveCount < 2u || s.curveCount > NkVehicleSpec::kMaxCurve)
				return "courbe de couple";
			for (uint32 i = 1; i < s.curveCount; ++i)
				if (s.curveRpm[i] <= s.curveRpm[i - 1u])
					return "courbe : regimes non croissants";
			// La courbe doit RENDRE les chiffres publics : couple maxi a 1 %, puissance a 2,5 %.
			if (s.torqueNm > 0.f && math::NkFabs(NkSpecCurvePeakTorque(s) / s.torqueNm - 1.f) > 0.01f)
				return "courbe : couple maxi different du couple public";
			if (s.powerW > 0.f && math::NkFabs(NkSpecCurvePeakPower(s) / s.powerW - 1.f) > 0.025f)
				return "courbe : puissance maxi differente de la puissance publique";
			const float32 xMax =
				Mx(FrontWheelShare(s, 0.f), 0.5f * (1.f - s.frontWeight)) * s.nominalMassKg * kGrav / s.stiffness;
			if (xMax >= s.suspTravel)
				return "course plus courte que l'enfoncement statique";
			return nullptr;
		}

		bool NkBuildVehicle(NkVehicle &car, const NkVehicleSpec &s, const NkVec3f &groundPos) noexcept {
			if (NkSpecCheck(s) != nullptr || car.WheelCount() != 0u)
				return false;
			// Le Tuning d'abord : `SetChassisBox` lit `linearDamping` à la création.
			NkVehicleTuning &t = car.Tuning();
			const float32 r = 0.5f * (s.wheelRadiusFront + s.wheelRadiusRear);
			t.restLength = s.suspTravel;
			t.wheelRadius = r;
			t.stiffness = s.stiffness;
			t.damping = s.damping;
			t.engineForce = 1.f; // > 0 : Autotune n'en dérive pas une ; NkDrivetrain l'écrase à chaque pas
			t.engineBrake = 0.f;
			t.brakeForce = s.brakeForceN;
			t.maxSteerDeg = s.maxSteerDeg;
			t.mu = s.tyreMu;
			t.tyreFriction = s.tyreMu;
			t.loadSensitivity = s.tyreLoadSensitivity;
			t.rollingResistance = s.rollingResistance;
			t.corneringDrag = s.corneringDrag;
			t.dragCd = s.dragCd;
			t.frontalArea = s.frontalArea;
			t.airDensity = 1.225f;
			// Un amortissement NUMÉRIQUE n'est pas une donnée de voiture : avec une
			// fiche, ce qui retient la voiture est l'air, le roulement et le moteur.
			t.linearDamping = 0.f;

			// Le centre de masse = le centre de la boîte : entre les essieux selon la
			// répartition, à cgHeight du sol ; le bas de la boîte à la garde au sol.
			const float32 a = s.wheelBase * (1.f - s.frontWeight); // CdM -> essieu avant
			const float32 b = s.wheelBase * s.frontWeight;		   // CdM -> essieu arrière
			// Ancienne ligne (le plancher 0,1 m en dur, faux à l'échelle d'un jouet ; le
			// défaut du champ garde la même valeur) :
			// const float32 hy = Mx(0.1f, s.cgHeight - s.groundClearance);
			const float32 hy = Mx(s.chassisMinHalfHeight, s.cgHeight - s.groundClearance);
			const NkVec3f half{s.width * 0.5f, hy, s.length * 0.5f};
			car.SetChassisBox({groundPos.x, groundPos.y + s.cgHeight, groundPos.z}, half, s.massKg);

			// Ancres posées pour que la caisse soit À PLAT sous la charge NOMINALE :
			// enfoncement statique x = charge / k ; hauteur de l'ancre au-dessus du sol
			// = course + rayon − x (NkVehicle : x = course + rayon − distance au sol).
			const float32 xF = FrontWheelShare(s, 0.f) * s.nominalMassKg * kGrav / s.stiffness;
			const float32 xR = 0.5f * (1.f - s.frontWeight) * s.nominalMassKg * kGrav / s.stiffness;
			const float32 yF = (s.suspTravel + r - xF) - s.cgHeight;
			const float32 yR = (s.suspTravel + r - xR) - s.cgHeight;
			const uint32 fF =
				NkWheel::kSteered | (s.layout != NkDriveLayout::NK_DriveLayout_Rear ? NkWheel::kPowered : 0u);
			const uint32 fR = (s.layout != NkDriveLayout::NK_DriveLayout_Front) ? NkWheel::kPowered : 0u;
			// Ordre des roues (celui des bancs) : 0 avant x<0 · 1 avant x>0 · 2 arrière x<0 · 3 arrière x>0.
			if (s.wheelCount == 3u) {
				car.AddWheel({0.f, yF, a}, fF);
			} else {
				car.AddWheel({-0.5f * s.trackFront, yF, a}, fF);
				car.AddWheel({0.5f * s.trackFront, yF, a}, fF);
			}
			car.AddWheel({-0.5f * s.trackRear, yR, -b}, fR);
			car.AddWheel({0.5f * s.trackRear, yR, -b}, fR);
			return true;
		}

		float32 NkDrivetrain::ForceInGear(uint32 g, float32 v, float32 throttle, float32 &rpmOut) const noexcept {
			const NkVehicleSpec &s = *mSpec;
			const float32 r = DrivenRadius(s);
			const float32 total = s.gears[g] * s.finalDrive;
			const float32 rpmW = Mx(v, 0.f) / r * total / kRpmToRad; // régime imposé par les roues
			float32 rpmE = rpmW;
			float32 mult = 1.f;
			if (s.automatic && s.converterStall > 1.f) {
				// Convertisseur : le moteur ne descend pas sous son régime de calage
				// tant qu'il patine ; multiplication de couple de `stall` à 1 à 85 %.
				rpmE = Mx(rpmW, s.launchRpm);
				const float32 sr = rpmW / s.launchRpm;
				if (sr < 0.85f)
					mult = s.converterStall - (s.converterStall - 1.f) * sr / 0.85f;
			} else if (g == 0u && throttle > 0.05f) {
				rpmE = Mx(rpmW, s.launchRpm); // embrayage qui patine au départ
			} else {
				rpmE = Mx(rpmW, s.idleRpm);
			}
			rpmOut = rpmE;
			if (throttle <= 0.05f)
				return 0.f;
			const float32 torque = NkSpecTorque(s, rpmE) * Cl(throttle, 0.f, 1.f);
			// LES PIÈCES QUI TOURNENT ne freinent que l'ACCÉLÉRATION : a = (F − R) / (m (1 + d)).
			// Corrigé le 18/11 après la première mesure : diviser F seule par (1 + d) laissait,
			// à vitesse constante, un frein fantôme de d·F (la Vmax en perdait 1 à 5 %).
			// La caisse ne reçoit qu'une force : F' = (F + d·R) / (1 + d), R = air + roulement
			// estimés de la fiche ; alors F' − R = (F − R) / (1 + d), et F' = R au palier.
			const float32 d = s.rotInertiaA + s.rotInertiaB * total * total;
			const float32 fEngine = torque * mult * total * s.efficiency / r;
			const float32 resist =
				0.5f * 1.225f * s.dragCd * s.frontalArea * v * v + s.rollingResistance * s.massKg * kGrav;
			float32 f = (fEngine + d * resist) / (1.f + d);
			if (s.speedLimitMs > 0.f)
				f *= Cl((s.speedLimitMs - v) / 1.f, 0.f, 1.f); // limiteur : coupe sur le dernier m/s
			return f;
		}

		void NkDrivetrain::Drive(NkVehicle &car, float32 steer, float32 throttle, float32 brake, float32 h) noexcept {
			if (!mSpec || mSpec->gearCount == 0u)
				return;
			const NkVehicleSpec &s = *mSpec;
			const float32 v = car.ForwardSpeed();
			float32 force = 0.f;
			float32 rpm = mRpm;
			if (mShiftLeft > 0.f) {
				mShiftLeft -= h; // embrayage débrayé : aucune traction
				(void)ForceInGear(mGear, v, 0.f, rpm);
			} else {
				force = ForceInGear(mGear, v, throttle, rpm);
				if (throttle > 0.05f && mGear + 1u < s.gearCount) {
					// Le conducteur d'essai passe au régime maxi, ou dès que le rapport
					// suivant pousse autant que celui-ci.
					float32 rC = 0.f, rN = 0.f;
					const float32 fC = ForceInGear(mGear, v, 1.f, rC);
					const float32 fN = ForceInGear(mGear + 1u, v, 1.f, rN);
					if (rC >= 0.985f * s.redlineRpm || (fN >= fC && rN > s.launchRpm)) {
						++mGear;
						mShiftLeft = s.shiftTime;
						force = 0.f;
					}
				}
				if (mGear > 0u && mShiftLeft <= 0.f) {
					// Rétrograder quand le moteur tombe sous la moitié de son régime de
					// couple, si le rapport inférieur ne dépasse pas le régime maxi.
					float32 rC = 0.f, rL = 0.f;
					(void)ForceInGear(mGear, v, 0.f, rC);
					(void)ForceInGear(mGear - 1u, v, 0.f, rL);
					if (rC < 0.5f * s.torqueRpm && rL < 0.85f * s.redlineRpm) {
						--mGear;
						mShiftLeft = s.shiftTime;
						force = 0.f;
					}
				}
			}
			mRpm = rpm;
			mForce = force;
			NkVehicleTuning &t = car.Tuning();
			const float32 np = (float32)PoweredCount(s);
			if (throttle <= 0.05f && mShiftLeft <= 0.f) {
				// Gaz relâchés, rapport engagé : frein moteur (couple de frottement ramené à la roue).
				const float32 total = s.gears[mGear] * s.finalDrive;
				const float32 feb = s.engineBrakeFrac * s.torqueNm * total / DrivenRadius(s);
				t.engineForce = Mx(feb / np, 1e-3f);
				t.engineBrake = (v > 0.5f) ? 1.f : 0.f;
				car.SetInput(steer, 0.f, brake);
			} else {
				t.engineForce = Mx(force / np, 1e-3f);
				t.engineBrake = 0.f;
				car.SetInput(steer, force > 0.f ? 1.f : 0.f, brake);
			}
		}

	} // namespace physics
} // namespace nkentseu
