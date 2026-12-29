// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkVehicle.cpp — roue par raycast, suspension à trois gardes, adhérence en
// vitesse à annuler bornée par le cercle de friction. Tout DANS le pas fixe.
// =============================================================================
#include "NKPhysics/NkVehicle.h"
#include "NKPhysics/NkRoadSurface.h"

#include <cmath>

namespace nkentseu {
	namespace physics {

		namespace {
			inline float32 Len(const NkVec3f &v) noexcept {
				return std::sqrt(v.Dot(v));
			}

			inline NkVec3f Norm(const NkVec3f &v) noexcept {
				const float32 l = Len(v);
				return l > 1e-8f ? v * (1.f / l) : NkVec3f{0.f, 0.f, 0.f};
			}

			inline float32 Clamp(float32 x, float32 a, float32 b) noexcept {
				return x < a ? a : (x > b ? b : x);
			}

			// Masse effective du corps vue le long de `dir`, au point de bras `r`.
			// La MÊME formule que le solveur de contacts (nMass) — partagée, pas recopiée.
			inline float32 EffMass(const NkRigidBody &b, const NkVec3f &r, const NkVec3f &dir) noexcept {
				const NkVec3f rn = r.Cross(dir);
				const float32 k = b.invMass + rn.Dot(NkInvInertiaApply(b, rn));
				return k > 1e-9f ? 1.f / k : 0.f;
			}

			constexpr float32 kG = 9.81f;
			constexpr float32 kPi = 3.14159265358979f;

			// Une roue TENUE pendant ce sous-pas (25/11/2026) : ce que relisent les passes
			// de retenue de StepFixed (bloc d.). Impulsions cumulées de ce sous-pas.
			struct WheelHold {
					NkVec3f r{}, lat{}, fwd{};
					float32 mLat = 0.f, mLong = 0.f, Jlat = 0.f, Jlong = 0.f;
					float32 Jengine = 0.f, budget = 0.f, Jmax = 0.f;
			};

			constexpr uint32 kTenuesMax = 16u; // au-delà, une roue garde la seule première passe
			constexpr uint32 kHoldPasses = 8u; // passes de Gauss-Seidel sur les roues tenues

			// ── LA CHAUSSÉE SOUS UNE ROUE (16/11/2026) — voir NkRoadSurface.h ──────
			// Corrige le contact que le rayon a trouvé sur le sol nu : la carte dit de
			// combien l'enveloppe du pneu est au-dessus (bosse) ou au-dessous (trou)
			// de ce sol, ET OÙ l'anneau touche le long de la roue. Rend « la roue
			// touche » ; écrit dans `w` ce qu'elle a lu. Hors carte : le sol nu, comme
			// avant (seul le test de longueur est refait, sur la même longueur).
			bool ReadRoadway(const NkRoadSurface &road, NkWheel &w, const NkVec3f &anchor, const NkVec3f &up, float32 R,
							 float32 width, float32 rayLen, collision::NkRayHit3D &hit, float32 &gripF,
							 float32 &rollF) noexcept {
				const NkVec3f nB = Norm(hit.normal);
				// l'avant de la roue, couché dans le plan du sol touché
				const NkVec3f f = Norm(w.steerFwd - nB * w.steerFwd.Dot(nB));
				NkRoadContact rc;
				if (!road.Contact(hit.point.x, hit.point.z, f.x, f.z, R, width, rc))
					return hit.t <= rayLen;
				// La surcouche est portée par la normale du sol ; ramenée sur le rayon
				// (dirigé selon −up), elle se divise par cos(normale, up).
				const float32 cosA = nB.Dot(up);
				const float32 dT = rc.offset / (cosA > 0.2f ? cosA : 0.2f);
				hit.t -= dT;
				if (rc.sAlong == 0.f) {
					// l'anneau touche sous l'axe : le point glisse le long du rayon, la
					// normale du sol est gardée telle quelle
					hit.point = hit.point + up * dT;
				} else {
					// l'anneau touche EN AVANT (ou en arrière) de l'axe : la force passe par
					// le centre de la roue, la normale penche — un rebord freine.
					const float32 s = rc.sAlong;
					const float32 rr = R * R - s * s;
					const float32 cz = math::NkSqrt(rr > 0.f ? rr : 0.f);
					const NkVec3f nC = Norm(f * (-s) + nB * cz);
					const NkVec3f center = anchor - up * (hit.t - R);
					hit.point = center - nC * R;
					hit.normal = nC;
				}
				w.roadOffset = rc.offset;
				w.roadWater = rc.water;
				w.rollingFactor = rc.rolling;
				w.roadMaterial = (uint32)rc.material;
				gripF = rc.grip;
				rollF = rc.rolling;
				return hit.t <= rayLen;
			}
		} // namespace

		NkVehicle::NkVehicle(NkPhysicsWorld &world) noexcept : mWorld(world) {
			mWorld.RegisterVehicle(this);
		}

		NkVehicle::~NkVehicle() {
			mWorld.UnregisterVehicle(this);
		}

		void NkVehicle::SetChassisBox(const NkVec3f &worldPos, const NkVec3f &half, float32 massKg) {
			NkBodyDef d;
			d.position = worldPos;
			d.orientation = NkQuatf::Identity();
			d.layer = kChassisLayer;				 // les rayons des roues masquent cette couche
			d.angularDamping = 0.5f;				 // une caisse ne tourne pas librement dans l'air
			d.linearDamping = mTuning.linearDamping; // plus un littéral : un réglage
			const float32 vol = 8.f * half.x * half.y * half.z;
			d.material.density = massKg / (vol > 1e-6f ? vol : 1e-6f);
			mMass = massKg;
			mHalf = half; // l'aire frontale s'en déduit (traînée)
			// Un second appel REMPLACE la caisse (25/12/2026) : avant, l'ancienne restait dans le monde, sans voiture,
			// et la nouvelle s'ajoutait à côté.
			if (mChassis != NK_INVALID_BODY)
				mWorld.DestroyBody(mChassis);
			// forme en repère MONDE (contrat CreateBody)
			mChassis = mWorld.CreateBody(d, collision::NkShape::Box3D(worldPos, half));
			mTuned = false;
		}

		uint32 NkVehicle::AddWheel(const NkVec3f &localPos, uint32 flags) {
			NkWheel w;
			w.localPos = localPos;
			w.flags = flags;
			mWheels.PushBack(w);
			mTuned = false;
			return (uint32)mWheels.Size() - 1u;
		}

		void NkVehicle::SetInput(float32 steer, float32 throttle, float32 brake) noexcept {
			mSteer = Clamp(steer, -1.f, 1.f);
			mThrottle = Clamp(throttle, -1.f, 1.f);
			mBrake = Clamp(brake, 0.f, 1.f);
		}

		float32 NkVehicle::ForwardSpeed() const noexcept {
			const NkRigidBody *b = mWorld.GetBody(mChassis);
			return b ? b->linearVelocity.Dot(b->orientation.Forward()) : 0.f;
		}

		// Les réglages laissés à zéro sont DÉRIVÉS de la masse : l'auteur décrit
		// une voiture (masse, roues), pas une simulation (N/m). Il peut tout écraser.
		void NkVehicle::Autotune() noexcept {
			const uint32 n = WheelCount() ? WheelCount() : 4u;
			uint32 powered = 0;
			for (uint32 i = 0; i < WheelCount(); ++i)
				if (mWheels[(NkVector<NkWheel>::SizeType)i].flags & NkWheel::kPowered)
					++powered;
			if (!powered)
				powered = n;
			const float32 mPerWheel = mMass / (float32)n;
			// Raideur : la voiture s'enfonce d'un TIERS de la course sous son poids.
			if (mTuning.stiffness <= 0.f)
				mTuning.stiffness = (mPerWheel * kG) / (mTuning.restLength / 3.f);
			// Amortissement : 60 % du critique (2*sqrt(k*m)) — souple, sans rebond.
			if (mTuning.damping <= 0.f)
				mTuning.damping = 0.6f * 2.f * std::sqrt(mTuning.stiffness * mPerWheel);
			if (mTuning.engineForce <= 0.f)
				mTuning.engineForce = 0.8f * kG * mMass / (float32)powered;
			if (mTuning.brakeForce <= 0.f)
				mTuning.brakeForce = 1.2f * kG * mMass / (float32)n;
			// L'amortissement a pu être posé APRÈS `SetChassisBox` — c'est même le
			// cas normal quand il vient d'un fichier de configuration. On le
			// repousse donc sur le corps ICI, au premier sous-pas, comme les autres
			// valeurs dérivées : sinon le réglage existerait sans jamais s'appliquer,
			// et c'est précisément la sorte de défaut qui ne dit rien.
			if (NkRigidBody *bd = mWorld.GetBody(mChassis))
				bd->linearDamping = mTuning.linearDamping;
			// ── D'OÙ VIENT `mu` (corrigé le 14/09) ──────────────────────────
			// Avant : du matériau du CHÂSSIS. Le châssis ne touche pas le sol ; ce
			// qui tient la route, c'est la gomme. La grandeur était fausse, pas
			// seulement sa valeur — et le repli à 0,8 le disait déjà tout haut.
			// Un `mu` posé explicitement (appel direct ou fichier de configuration)
			// gagne toujours : c'est le plus explicite qui décide.
			if (mTuning.mu <= 0.f) {
				if (mTuning.muFromChassis) {
					// LA MUTATION : le monde d'avant, atteignable et mesurable.
					const NkRigidBody *b = mWorld.GetBody(mChassis);
					mTuning.mu = b ? b->material.dynamicFriction : 0.8f;
				} else {
					mTuning.mu = mTuning.tyreFriction;
				}
				if (mTuning.mu <= 0.f)
					mTuning.mu = 0.8f;
			}
			// Empattement et voie, DÉRIVÉS des ancres — l'auteur décrit une voiture
			// (où sont les roues), pas une géométrie de direction. Ackermann s'en sert.
			{
				float32 zF = 0.f, zR = 0.f, xF = 0.f;
				uint32 nF = 0, nR = 0;
				for (uint32 i = 0; i < WheelCount(); ++i) {
					const NkWheel &w = mWheels[(NkVector<NkWheel>::SizeType)i];
					if (w.flags & NkWheel::kSteered) {
						zF += w.localPos.z;
						xF += std::fabs(w.localPos.x);
						++nF;
					} else {
						zR += w.localPos.z;
						++nR;
					}
				}
				mWheelBase = (nF && nR) ? (zF / (float32)nF - zR / (float32)nR) : 0.f;
				mTrack = nF ? (2.f * xF / (float32)nF) : 0.f;
			}
			mTuned = true;
		}

		void NkVehicle::StepFixed(float32 h) {
			NkRigidBody *b = mWorld.GetBody(mChassis);
			if (!b || h <= 0.f || WheelCount() == 0)
				return;
			if (!mTuned)
				Autotune();
			// RÉVEIL — mesuré le 2026-09-03 : posée 2 s, la caisse s'endort
			// (UpdateSleep). Mes impulsions montaient alors sa vitesse à 5,9 m/s
			// pendant que l'intégration de POSITION, gardée par IsAwake(), était
			// sautée : dz = 0. Le solveur de contacts réveille via WakeContacts ;
			// une roue est une source de force externe, elle réveille pareil.
			b->flags &= ~NK_BodyFlags_Sleeping;
			b->sleepTimer = 0.f;

			const NkVec3f up = b->orientation.Up();
			const NkVec3f fwd = b->orientation.Forward();
			// L'axe latéral revient à `Right()` : la CONTRADICTION a été corrigée à sa
			// SOURCE (NkQuat.h, 14/09), où `Right()` rendait `+X` alors que
			// `Forward() = +Z` et `Up() = +Y` imposent `−X`. Le contournement local
			// (`Norm(fwd.Cross(up))`) n'a plus lieu d'être, et le véhicule ne porte
			// plus de compensation : c'était le risque — ce dépôt a déjà payé sept
			// retournements pour une négation à la source et six compensations
			// par-dessus. Mesure après retrait : mêmes signes, même ordre de grandeur.
			const NkVec3f right = b->orientation.Right();
			const float32 maxSteer = mTuning.maxSteerDeg * kPi / 180.f;
			const float32 steerStep = mTuning.steerRateDegPerSec * kPi / 180.f * h;
			const float32 rayLen = mTuning.restLength + mTuning.wheelRadius;
			const float32 weightPerWheel = mMass * kG / (float32)WheelCount();

			// ── TRAÎNÉE AÉRODYNAMIQUE (2026-09-13) ─────────────────────────
			// F = ½·ρ·Cd·A·v², opposée à la vitesse, appliquée AU CENTRE DE MASSE et
			// UNE SEULE FOIS par sous-pas — ce n'est pas une force de roue. Elle ne
			// passe donc PAS par le cercle de friction (l'air ne pousse pas la gomme)
			// et elle agit aussi roues en l'air. Sans elle, mesure du 13/09 : plein
			// gaz 90,7 s → 1 097 km/h, et ça montait encore de 1,64 m/s².
			if (mTuning.dragCd > 0.f && mTuning.airDensity > 0.f) {
				const float32 sp = Len(b->linearVelocity);
				if (sp > 1e-3f) {
					const float32 area = (mTuning.frontalArea > 0.f) ? mTuning.frontalArea : (4.f * mHalf.x * mHalf.y);
					const float32 F = 0.5f * mTuning.airDensity * mTuning.dragCd * area * sp * sp;
					b->ApplyForce(b->linearVelocity * (-F / sp));
				}
			}

			// BALAYAGE ALTERNÉ : un sous-pas sur deux parcourt les roues à l'envers.
			// Voir NkVehicle.h — sans cela, la roue traitée en premier laisse un lacet
			// résiduel du même signe à chaque pas, et il s'accumule.
			const bool aUpsideDown = mTuning.alternateSweep && ((mSweep++ & 1u) != 0u);
			for (uint32 k = 0; k < WheelCount(); ++k) {
				const uint32 i = aUpsideDown ? (WheelCount() - 1u - k) : k;
				NkWheel &w = mWheels[(NkVector<NkWheel>::SizeType)i];

				// ── braquage : lissé vers la consigne (un créneau sur l'axe de
				//    frottement fait sauter la voiture) ─────────────────────
				// ── ACKERMANN (2026-09-13) ── la roue INTÉRIEURE braque PLUS. Sans lui,
				// les deux roues avant sont parallèles : elles demandent deux rayons
				// différents, se contredisent, et la voiture « racle » (conception §4).
				// R = L/tan(δ) ; intérieure : atan(L/(R−T/2)), extérieure : atan(L/(R+T/2)).
				float32 target = 0.f;
				if (w.flags & NkWheel::kSteered) {
					const float32 base = mSteer * maxSteer; // la roue VIRTUELLE du centre
					target = base;
					if (mTuning.ackermann > 0.f && mWheelBase > 1e-3f && std::fabs(base) > 1e-4f) {
						const float32 R = mWheelBase / std::tan(std::fabs(base));
						// ⚠️ RÉVÉLÉ LE 14/09 par la correction de `NkQuat::Right()`.
						// Ce test disait `localPos.x * base > 0` — il encodait « positif = vers
						// +X », vrai tant que `Right()` rendait +X. La contradiction retirée à
						// sa source, il désignait l'extérieur comme intérieur : l'ANTI-Ackermann,
						// la roue extérieure braquant PLUS que l'intérieure. Mesuré : 34,19°
						// sur la roue extérieure contre 26,65° sur l'intérieure, exactement
						// l'inverse de ce que la conception §4 demande.
						// On ne remet PAS un signe : le côté intérieur se dérive du MÊME
						// vecteur `right` que la consigne, ramené en repère local. Si la
						// convention rebouge un jour, cette ligne suivra toute seule.
						const NkVec3f rightLocal = b->orientation.Conjugate() * right;
						const bool inner = (w.localPos.Dot(rightLocal) * base) > 0.f;
						const float32 Ri = inner ? (R - mTrack * 0.5f) : (R + mTrack * 0.5f);
						const float32 geo = (Ri > 1e-3f) ? std::atan(mWheelBase / Ri) : (kPi * 0.5f);
						const float32 sign = (base > 0.f) ? 1.f : -1.f;
						// mélange : 0 = parallèle (le comportement d'avant), 1 = géométrie exacte.
						target = base + mTuning.ackermann * (sign * geo - base);
						// plafond de sûreté : quand R passe sous T/2, la géométrie exige un
						// angle qui tend vers 90°. Aucune direction ne fait ça.
						target = Clamp(target, -2.f * maxSteer, 2.f * maxSteer);
					}
				}
				w.steerAngle += Clamp(target - w.steerAngle, -steerStep, steerStep);
				// La direction de pointage, EN MONDE, publiée ici et pas ailleurs : c'est
				// la même expression que `wheelFwd` plus bas, et le rendu la lit au lieu
				// de la re-dériver avec un axe écrit en dur. Écrite avant le test de
				// contact pour rester valide roue en l'air.
				{
					const float32 cs0 = std::cos(w.steerAngle), sn0 = std::sin(w.steerAngle);
					w.steerFwd = fwd * cs0 + right * sn0;
				}

				// ── a. contact : un rayon vers le bas, en ignorant les châssis ──
				const NkVec3f anchor = b->position + b->orientation * w.localPos;
				collision::NkRay3D ray;
				ray.origin = anchor;
				ray.dir = up * -1.f;
				// LA CHAUSSÉE (16/11/2026) : une bosse de la carte peut remonter le sol DANS
				// la course alors que le sol nu est au-delà ; le rayon regarde plus loin
				// d'autant, et SEULEMENT quand une carte est posée (sinon : rayLen, au bit).
				const float32 rayLook = mRoad ? (rayLen + mRoad->MaxBump()) : rayLen;
				ray.maxT = rayLook;
				NkBodyId hitBody = NK_INVALID_BODY;
				collision::NkRayHit3D hit;
				bool touching = mWorld.Raycast(ray, hitBody, hit, ~kChassisLayer) && hit.t <= rayLook;
				float32 gripF = 1.f, rollF = 1.f; // facteurs de la matière ; 1 sans carte (exact)
				if (touching && mRoad)
					touching =
						ReadRoadway(*mRoad, w, anchor, up, mTuning.wheelRadius, mTyreWidth, rayLen, hit, gripF, rollF);
				// (23/12/2026) le sol posé par l'hôte sous CETTE roue (SetWheelSurface) ; 1 et 1 par
				// défaut : x * 1 = x exactement, le chemin d'avant au bit.
				gripF *= w.hostGrip;
				rollF *= w.hostRolling;

				const float32 prevComp = w.compression;
				if (!touching) {
					// en l'air : AUCUNE force, et on le dit — pas de force fantôme
					w.grounded = false;
					w.compression = 0.f;
					w.suspForce = 0.f;
					w.slipLat = w.slipLong = 0.f;
					w.sliding = false;
					w.worldPos = anchor - up * mTuning.restLength;
					continue;
				}
				w.grounded = true;
				w.contactPoint = hit.point;
				w.contactNormal = Norm(hit.normal);
				w.worldPos = anchor - up * (hit.t - mTuning.wheelRadius);
				w.gripFactorStep = gripF; // relus par l'adhérence, plus bas (25/11)
				w.rollFactorStep = rollF;

				// ── b. suspension : ressort + amortisseur, trois gardes ────────
				w.compression = Clamp((rayLen - hit.t) / mTuning.restLength, 0.f, 1.f);
				// ⚠️ UNITÉS — mesuré le 2026-09-03 par la sonde du banc : la raideur est
				// en N/m, donc elle multiplie une DISTANCE (m), pas la fraction [0,1].
				// Avec la fraction, la voiture s'enfonçait de course/9 au lieu de course/3
				// (Fs juste, x faux d'un facteur restLength). Le banc « hauteur
				// d'équilibre = sag du ressort » l'a vu : 1,159 m au lieu de 1,083.
				const float32 x = w.compression * mTuning.restLength; // m
				// vitesse de compression MESURÉE par différence entre sous-pas :
				// c'est ce qui rend l'amortisseur stable quand la caisse tourne.
				const float32 xVel = (w.compression - prevComp) * mTuning.restLength / h; // m/s
				float32 Fs = mTuning.stiffness * x + mTuning.damping * xVel;
				if (Fs < 0.f)
					Fs = 0.f; // un ressort ne TIRE pas vers le sol
				const float32 FsMax = mTuning.maxSuspFactor * weightPerWheel;
				if (Fs > FsMax)
					Fs = FsMax; // un enfoncement d'une image n'éjecte pas au ciel
				w.suspForce = Fs;
				b->ApplyForceAtPoint(w.contactNormal * Fs, hit.point);
			}

			// ── c. adhérence : vitesse à annuler, bornée par le cercle ────────────
			// DEUX BOUCLES (25/11/2026) : toutes les suspensions d'abord, puis toutes
			// les adhérences, DANS LE MÊME ORDRE. C'est le même calcul qu'avant, au bit :
			// une suspension est une FORCE (elle s'accumule, elle ne touche à aucune
			// vitesse) et le rayon ne lit que les positions ; l'adhérence, elle, ne lit
			// que les vitesses. Ce qui change : quand l'adhérence part, les forces et
			// couples de TOUT le sous-pas sont connus, et la retenue peut viser la
			// vitesse de fin de pas qu'ils donneront (`staticFrictionForces`, NkVehicle.h).
			const NkVec3f aForces = b->force * b->invMass;				  // m/s², hors gravité
			const NkVec3f alphaForces = NkInvInertiaApply(*b, b->torque); // rad/s²
			WheelHold tenues[kTenuesMax];								  // les roues tenues (d., plus bas)
			uint32 nTenues = 0;
			for (uint32 k = 0; k < WheelCount(); ++k) {
				const uint32 i = aUpsideDown ? (WheelCount() - 1u - k) : k;
				NkWheel &w = mWheels[(NkVector<NkWheel>::SizeType)i];
				if (!w.grounded)
					continue; // en l'air : déjà dit plus haut, aucune force
				const float32 Fs = w.suspForce;
				const float32 gripF = w.gripFactorStep, rollF = w.rollFactorStep;
				const NkVec3f r = w.contactPoint - b->position;
				const NkVec3f vC = b->linearVelocity + b->angularVelocity.Cross(r);
				const float32 cs = std::cos(w.steerAngle), sn = std::sin(w.steerAngle);
				NkVec3f wheelFwd = fwd * cs + right * sn;
				wheelFwd = Norm(wheelFwd - w.contactNormal * wheelFwd.Dot(w.contactNormal));
				const NkVec3f lat = Norm(w.contactNormal.Cross(wheelFwd));
				const float32 vLat = vC.Dot(lat);
				w.slipLatPre = vLat; // diagnostic : ce qui ENTRE, pour juger du dépassement
				const float32 vLong = vC.Dot(wheelFwd);
				const float32 mLat = EffMass(*b, r, lat);
				const float32 mLong = EffMass(*b, r, wheelFwd);

				// latéral : l'impulsion qui ANNULE le glissement pendant ce pas
				float32 Jlat = -vLat * mLat;
				// longitudinal : moteur + frein (le frein ne peut pas inverser le sens)
				float32 Jlong = 0.f;
				const bool throttleReleased = std::fabs(mThrottle) < 0.05f;
				if (w.flags & NkWheel::kPowered)
					Jlong += mThrottle * mTuning.engineForce * h;
				// ── TOUT CE QUI RETARDE, PLAFONNÉ ENSEMBLE (2026-09-13) ──────────
				// frein pilote + résistance au roulement + frein moteur. Le plafond
				// « de quoi l'arrêter, pas plus » porte sur leur SOMME, et c'est le
				// point : plafonnés chacun dans son coin, deux freinages qui s'arrêtent
				// chacun juste à temps INVERSENT la voiture à eux deux. Le frein seul
				// était plafonné dans son propre `if` : le défaut était latent, il ne
				// s'est jamais montré parce qu'il n'y avait qu'un seul freinage.
				// Les trois restent à l'INTÉRIEUR du cercle de friction ci-dessous :
				// sur la glace, aucun d'eux ne peut freiner plus que mu ne le permet.
				float32 Jresist = 0.f;
				if (mBrake > 0.f) {
					// × la répartition du freinage (23/12/2026, NkWheel::hostBrake, posé par
					// l'hôte). Taux 1 (défaut) : branche non prise, le freinage d'avant au bit.
					// Première version : NkVehicleTuning::brakeUnsteeredRatio sur les roues
					// non directrices (retiré du Tuning : sa taille est gardée, voir NkVehicle.h).
					const float32 tauxFrein = w.hostBrake;
					if (tauxFrein > 0.f && tauxFrein < 1.f)
						Jresist += mBrake * mTuning.brakeForce * tauxFrein * h;
					else
						Jresist += mBrake * mTuning.brakeForce * h;
				}
				if (mTuning.rollingResistance > 0.f)
					Jresist +=
						mTuning.rollingResistance * rollF * Fs * h; // ∝ la CHARGE : nulle roue en l'air ; × matière
				if (throttleReleased && mTuning.engineBrake > 0.f && (w.flags & NkWheel::kPowered))
					Jresist += mTuning.engineBrake * mTuning.engineForce * h;
				// ── LE FROTTEMENT STATIQUE (2026-09-13) ────────────────────
				// Mesuré : frein à fond sur 10°, la voiture FLUAIT en arrière à
				// 3,9 cm/s — 14 cm toutes les quatre secondes, visible à l'œil.
				// La cause n'est pas « rien ne freine » : c'est UN PAS DE RETARD.
				// `StepFixed` applique les impulsions AVANT que l'intégrateur
				// n'ajoute la gravité. À l'arrêt vLong vaut 0 au début du sous-pas,
				// donc le plafond « de quoi l'arrêter » vaut 0 et AUCUNE impulsion
				// ne part ; la gravité ajoute ensuite g·sinθ·h, que le sous-pas
				// SUIVANT annule — après que la voiture a avancé. La vitesse fait
				// une dent de scie entre 0 et g·sinθ·h, et la voiture descend.
				// La retenue vise donc la vitesse que la roue AURA à la fin du pas.
				// Le cercle de friction, lui, borne le tout juste en dessous, PAR
				// ROUE : c'est lui qui donne le frottement statique, et c'est lui
				// qui refusera de tenir une pente au-delà de tanθ = mu.
				// ⚠️ Sur le PLAT, gravité·wheelFwd = 0 exactement (gravité verticale,
				// wheelFwd horizontal) : le comportement plat est inchangé AU BIT.
				// Seule la gravité est anticipée : la suspension est portée par la
				// normale (projection nulle sur wheelFwd) et la poussée moteur est
				// déjà dans Jlong.
				float32 vLongEnd = mTuning.staticFriction ? (vLong + mWorld.Config().gravity.Dot(wheelFwd) * h) : vLong;
				// 25/11 : la gravité seule ne suffisait pas (glissade de 112 mm en 10 s sur
				// 10 %, voir NkVehicle.h) ; on ajoute ce que les forces et couples déjà
				// posés feront à CE point pendant le pas. false : au bit le calcul d'avant.
				if (mTuning.staticFriction && mTuning.staticFrictionForces)
					vLongEnd += (aForces + alphaForces.Cross(r)).Dot(wheelFwd) * h;
				const float32 JresistBudget = Jresist; // tout ce qui peut retenir cette roue pendant ce pas
				const float32 JlongEngine = Jlong;
				bool boundedHold = false; // la retenue suffit à ARRÊTER la roue : elle la tient
				if (Jresist > 0.f) {
					const float32 Jstop = std::fabs(vLongEnd) * mLong; // de quoi l'arrêter, pas plus
					if (Jresist > Jstop) {
						Jresist = Jstop;
						boundedHold = true;
					}
					Jlong += (vLongEnd > 0.f ? -Jresist : Jresist);
				}
				// ── TRAÎNÉE INDUITE DE VIRAGE (2026-09-14) ─────────────────
				// F_drag = c · F_lat² / Fs (voir NkVehicle.h). Calculée sur le Jlat
				// AVANT le cercle, puis versée dans Jlong AVANT lui aussi : la traînée
				// induite est une force de PNEU, elle appartient donc au même budget
				// d'adhérence. À la limite, la demander revient à en retirer au latéral
				// — ce qui est vrai d'une vraie voiture.
				// Plafonnée par « de quoi l'arrêter, pas plus » : elle ne peut donc ni
				// inverser la marche, ni fabriquer de l'énergie.
				if (mTuning.corneringDrag > 0.f && Fs > 1e-3f) {
					const float32 Flat = std::fabs(w.latForceFilt);
					float32 Jd = mTuning.corneringDrag * (Flat * Flat / Fs) * h;
					const float32 JdStop = std::fabs(vLongEnd) * mLong;
					if (Jd > JdStop)
						Jd = JdStop;
					Jlong += (vLongEnd > 0.f ? -Jd : Jd);
					w.dragLat = Jd / h; // N, lu par les bancs
				} else
					w.dragLat = 0.f;

				// LE CERCLE DE FRICTION — la borne unique qui donne le survirage
				// × la matière sous CETTE roue (16/11/2026) ; sans carte gripF = 1, exact.
				float32 muW = mTuning.mu * gripF;
				// × la sensibilité à la charge (18/11/2026, voir NkVehicle.h). k = 0 : branche
				// non prise, le contact d'avant au bit.
				const float32 kLoad = mTuning.loadSensitivity;
				if (kLoad > 0.f && kLoad < 1.f && weightPerWheel > 0.f) {
					float32 dfz = (Fs - weightPerWheel) / weightPerWheel;
					const float32 dfzMax = (1.f - kLoad) / (2.f * kLoad);
					if (dfz > dfzMax)
						dfz = dfzMax;
					muW *= 1.f - kLoad * dfz;
				}
				// × l'adhérence de glissement (23/12/2026, NkWheel::hostSlideGrip, posé par
				// l'hôte) : la roue qui glissait au sous-pas d'avant tient moins. Taux 1
				// (défaut) : branche non prise, le contact d'avant au bit. Première version :
				// NkVehicleTuning::slideGripSteered / slideGripUnsteered (retirés du Tuning).
				const float32 tauxGlisse = w.hostSlideGrip;
				if (w.sliding && tauxGlisse > 0.f && tauxGlisse < 1.f)
					muW *= tauxGlisse;
				w.grip = muW;
				const float32 Jmax = muW * Fs * h;
				// LE PNEU À COURBE (23/12/2026 ; voir NkWheel::hostSlipPeakRad) : la
				// capacité latérale suit l'angle de dérive, f(a / pic) · mu·Fs ; l'impulsion reste au
				// plus celle qui annule le glissement (elle ne le dépasse jamais). Le cercle passe
				// ensuite, inchangé : le gaz sur une roue motrice lui retire du latéral. Pic 0
				// (défaut) : branche non prise, le contact d'avant au bit.
				bool curveLimited = false, auDelaDuPic = false;
				const float32 picDerive = w.hostSlipPeakRad;
				if (picDerive > 0.f) {
					const float32 aDerive = math::NkAtan2(math::NkFabs(vLat), math::NkFabs(vLong)); // [0, pi/2]
					const float32 x = aDerive / picDerive;
					float32 palier = w.hostSlipPlateau;
					if (!(palier > 0.f) || palier > 1.f)
						palier = 1.f;
					float32 f = palier;
					if (x <= 1.f)
						f = x * (2.f - x);
					else if (x < 2.f)
						f = 1.f - (1.f - palier) * (x - 1.f);
					auDelaDuPic = x > 1.f;
					const float32 forceAuPic = w.hostSlipPeakForce;
					if (forceAuPic > 0.f && forceAuPic < 1.f)
						f *= forceAuPic; // en latéral seul : Jmax (le cercle) reste entier
					const float32 Jcourbe = f * Jmax;
					if (math::NkFabs(Jlat) > Jcourbe) {
						Jlat = Jlat > 0.f ? Jcourbe : -Jcourbe;
						curveLimited = true;
					}
				}
				const float32 Jn = std::sqrt(Jlat * Jlat + Jlong * Jlong);
				const bool slides = Jn > Jmax && Jn > 1e-12f;
				// Avant (première version, 23/12) : w.sliding = slides; (identique pneu à courbe éteint : les deux
				// drapeaux restent faux)
				w.sliding = slides || (curveLimited && auDelaDuPic);
				if (slides) {
					const float32 s = Jmax / Jn;
					Jlat *= s;
					Jlong *= s;
				}
				// ⚠️ LA TRAÎNÉE SE CALCULE SUR LA FORCE RÉELLE, PAS SUR LA DEMANDE.
				// Première version : le filtre lisait Jlat AVANT le cercle de friction.
				// Or `Jlat = -vLat·mLat` est l'impulsion qui annule le glissement en UN
				// sous-pas : divisée par h elle vaut des dizaines de milliers de newtons
				// (18 000 N pour 0,5 m/s de glissement), ce qui n'est pas une force de
				// pneu mais une grandeur impulsionnelle. Élevée au carré, elle demandait
				// **8,36 m/s²** de traînée là où la loi en prédit 0,078 — cent fois trop,
				// et seul le plafond « de quoi l'arrêter » empêchait l'absurde.
				// Le filtre lit donc désormais l'impulsion APRÈS le cercle : celle que la
				// gomme a vraiment pu passer, bornée par mu·Fs. La traînée de ce sous-pas
				// sert au suivant — il n'y a donc aucune circularité, et le lissage sur
				// 0,1 s rend ce décalage d'un pas invisible.
				{
					const float32 tau = mTuning.corneringDragTau > 1e-4f ? mTuning.corneringDragTau : 1e-4f;
					const float32 aF = 1.f - std::exp(-h / tau);
					w.latForceFilt += ((Jlat / h) - w.latForceFilt) * aF;
				}
				NkApplyImpulseAtPoint(*b, lat * Jlat + wheelFwd * Jlong, w.contactPoint);

				// glissements RÉSIDUELS après impulsion (ce que les bancs lisent)
				const NkVec3f vC2 = b->linearVelocity + b->angularVelocity.Cross(r);
				w.slipLat = vC2.Dot(lat);
				w.slipLong = vC2.Dot(wheelFwd) - vLong;
				if (std::fabs(w.slipLat) < mTuning.freezeSpeed)
					w.slipLat = 0.f; // gel sous la vitesse plancher : pas de vibration à l'arrêt

				// la roue est TENUE (25/11) : la retenue l'arrête, MOTEUR COMPRIS (une roue que
				// son moteur emporte n'est pas tenue), et la gomme ne glisse pas.
				// (23/12) une roue que le pneu à courbe laisse dériver n'est pas tenue non plus : les passes
				// de retenue lui rendraient l'adhérence pleine (faux quand le pneu à courbe est éteint).
				const bool tenue = boundedHold && !slides && !curveLimited &&
								   math::NkFabs(vLongEnd * mLong + JlongEngine) <= JresistBudget;
				if (tenue && mTuning.staticFriction && mTuning.staticFrictionForces && nTenues < kTenuesMax) {
					WheelHold &t = tenues[nTenues++];
					t.r = r;
					t.lat = lat;
					t.fwd = wheelFwd;
					t.mLat = mLat;
					t.mLong = mLong;
					t.Jlat = Jlat;
					t.Jlong = Jlong;
					t.Jengine = JlongEngine;
					t.budget = JresistBudget;
					t.Jmax = Jmax;
				}
			}

			// ── d. LES PASSES DE RETENUE (25/11/2026) ─────────────────────────────
			// Mesuré (test_relief, V1b) après l'anticipation des forces : 6,9 mm en 10 s
			// sur 10 %, et toujours en O(h) (4 sous-pas : 1,8 mm). Le reste vient du
			// balayage roue par roue : l'impulsion d'une roue fait tourner la caisse
			// (lacet, tangage) et change la vitesse au contact des trois autres, qu'une
			// seule passe ne revoit pas. Et en TRAVERS de la pente, la voiture garée
			// glissait de 672 mm en 10 s : le latéral annule la vitesse du DÉBUT du pas,
			// la gravité la recrée pendant le pas. Pour les seules roues TENUES (la
			// retenue les arrête, la gomme ne glisse pas), on reprend donc les deux
			// directions en impulsions CUMULÉES (Gauss-Seidel, plusieurs passes) vers la
			// vitesse de FIN de pas, gravité et forces du pas comprises ; chaque roue
			// reste bornée par sa retenue (frein, roulement, frein moteur) et par son
			// cercle de friction. Une voiture qui roule n'a aucune roue tenue : pour elle,
			// rien ne change.
			if (nTenues > 0u) {
				const NkVec3f gH = mWorld.Config().gravity * h;
				for (uint32 pass = 0; pass < kHoldPasses; ++pass)
					for (uint32 k = 0; k < nTenues; ++k) {
						WheelHold &t = tenues[k];
						const NkVec3f vEnd = b->linearVelocity + b->angularVelocity.Cross(t.r) + gH +
											 (aForces + alphaForces.Cross(t.r)) * h;
						float32 JlongN = t.Jlong - vEnd.Dot(t.fwd) * t.mLong;
						const float32 Jr = Clamp(JlongN - t.Jengine, -t.budget, t.budget);
						JlongN = t.Jengine + Jr;
						float32 JlatN = t.Jlat - vEnd.Dot(t.lat) * t.mLat;
						const float32 n = math::NkSqrt(JlatN * JlatN + JlongN * JlongN);
						if (n > t.Jmax && n > 1e-12f) {
							const float32 s = t.Jmax / n;
							JlatN *= s;
							JlongN *= s;
						}
						NkApplyImpulseAtPoint(*b, t.lat * (JlatN - t.Jlat) + t.fwd * (JlongN - t.Jlong),
											  b->position + t.r);
						t.Jlat = JlatN;
						t.Jlong = JlongN;
					}
			}
		}

	} // namespace physics
} // namespace nkentseu
