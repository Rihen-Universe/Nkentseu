/**
 * @file NkCameraController.h
 * @brief Les contrôleurs de caméra (orbite, vol libre) indépendants des événements : l'application appelle
 *        Rotate, Pan, Zoom ou Move, puis Apply met à jour une NkCamera3D.
 * @details NKRenderer Core
 *
 *          Controllers de camera independants de l'input/event system. Ils tiennent
 *          un etat (yaw, pitch, distance, target) et exposent une API pure (Rotate,
 *          Pan, Zoom, Move) que l'application appelle quand un input survient.
 *
 *          La logique est SEPAREE des events car NKRenderer doit rester independant
 *          de NKEvent/NKWindow. C'est l'application (ou un wrapper dans Sandbox/Editor)
 *          qui hook les events et traduit les deltas vers Rotate/Pan/Zoom.
 *
 *          Apply(cam) met a jour position/target d'un NkCamera3D existant ; pas de
 *          possession de la cam, juste de la modification.
 *
 *          Usage :
 *            NkOrbitCameraController3D orbit;
 *            orbit.SetCenter({0,0.5f,0}, 9.f, 0.f, -0.2f);
 *            // dans le code input :
 *            if (leftDrag) orbit.Rotate(dx, dy);
 *            if (wheel)    orbit.Zoom(wheelStep);
 *            // dans Frame() :
 *            orbit.Update(dt);
 *            orbit.Apply(myCam);   // myCam = NkCamera3D
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKCAMERACONTROLLER_H__
#define __NKENTSEU_NKRENDERER_NKCAMERACONTROLLER_H__
#include "NkCamera.h"
#include <cmath>

namespace nkentseu {
	namespace renderer {

		/**
		 * @brief Camera orbit autour d'un point cible. Coordonnees spheriques (yaw,
		 *        pitch, distance). Clamp pitch a +-89 deg pour eviter gimbal lock.
		 */
		class NkOrbitCameraController3D {
			public:
				/// @brief Reset l'etat complet (center + reset state pour Recenter()).
				void SetCenter(NkVec3f target, float32 distance, float32 yaw, float32 pitch) {
					mTarget = target;
					mDistance = distance;
					mYaw = yaw;
					mPitch = pitch;
					mResetTarget = target;
					mResetDistance = distance;
					mResetYaw = yaw;
					mResetPitch = pitch;
				}

				/// @brief Orbite RIGIDE autour de `pivot` (comportement Blender « orbit around
				/// selection ») : fait tourner ENSEMBLE la position ET la cible autour du
				/// pivot, sans JAMAIS re-viser -> AUCUN saut de vue au premier orbit.
				/// (Un simple mTarget=pivot re-viserait le pivot : la direction de vue
				/// changerait d'un coup à la 1re frame = le saut signalé.) dx/dy = delta
				/// souris BRUT ; la sensibilité mRotateSpeed est appliquée ICI, UNE fois.
				/// Réduction exacte à Rotate() quand pivot == mTarget (même sens/feel).
				void OrbitAroundPivot(NkVec3f pivot, float32 dx, float32 dy) {
					const float32 kLimit = 1.553f; // ~89°, cohérent avec ClampPitch
					float32 dyaw = dx * mRotateSpeed;
					float32 dpitch = dy * mRotateSpeed;
					// Borne le pas de pitch pour ne pas basculer par-dessus le pôle
					// (sinon yaw flip = saut). Exact quand pivot == cible.
					const float32 targetPitch = mPitch + dpitch;
					if (targetPitch > kLimit)
						dpitch = kLimit - mPitch;
					if (targetPitch < -kLimit)
						dpitch = -kLimit - mPitch;

					NkVec3f P = GetPosition();
					NkVec3f T = mTarget;

					// 1) Yaw : rotation rigide de P ET T autour de l'axe vertical world-Y
					//    passant par pivot (angle -dyaw -> reproduit le sens de Rotate()).
					const NkVec3f U = {0.f, 1.f, 0.f};
					P = RotateAxis(P - pivot, U, -dyaw) + pivot;
					T = RotateAxis(T - pivot, U, -dyaw) + pivot;

					// 2) Pitch : rotation rigide autour de l'axe camera-right passant par
					//    pivot (recalculé APRÈS le yaw pour rester cohérent).
					const NkVec3f fwd = Norm(T - P);
					const NkVec3f rgt = Norm(Cross(fwd, U));
					P = RotateAxis(P - pivot, rgt, -dpitch) + pivot;
					T = RotateAxis(T - pivot, rgt, -dpitch) + pivot;

					// 3) Ré-dérive l'état orbit depuis P/T tournés. On NE re-vise PAS le
					//    pivot : mTarget = ancienne cible TOURNÉE -> aucun changement brutal.
					mTarget = T;
					const NkVec3f d = {P.x - T.x, P.y - T.y, P.z - T.z};
					mDistance = Length(d);
					if (mDistance < 1e-5f)
						return;
					float32 sy = d.y / mDistance;
					if (sy > 1.f)
						sy = 1.f;
					if (sy < -1.f)
						sy = -1.f;
					mPitch = asinf(sy);
					mYaw = atan2f(d.z, d.x);
					ClampPitch();
				}

				/// @brief Reset a la derniere position passee a SetCenter.
				void Recenter() {
					mTarget = mResetTarget;
					mDistance = mResetDistance;
					mYaw = mResetYaw;
					mPitch = mResetPitch;
				}

				/// @brief Rotation : dx en pixels (souris) ou unite arbitraire. Sensibilite
				/// appliquee en interne via mRotateSpeed.
				void Rotate(float32 dx, float32 dy) {
					mYaw += dx * mRotateSpeed;
					mPitch += dy * mRotateSpeed;
					ClampPitch();
				}

				/**
				 * @brief translate target dans le plan camera (right * dx + up * dy).
				 *
				 * Echelle proportionnelle a la distance (panSpeed * distance).
				 */
				void Pan(float32 dx, float32 dy) {
					const NkVec3f f = ForwardDir();
					const NkVec3f r = RightDir(f);
					const NkVec3f u = CrossSafe(r, f);
					const float32 scale = mPanSpeed * mDistance;
					mTarget = mTarget - r * (dx * scale) + u * (dy * scale);
				}

				/**
				 * @brief step positif = zoom-in (distance plus petite). Factor
				 *
				 * multiplicatif pow(mZoomStep, step) pour echelle naturelle.
				 */
				void Zoom(float32 step) {
					const float32 factor = powf(mZoomStep, step);
					mDistance *= factor;
					if (mDistance < mMinDistance)
						mDistance = mMinDistance;
					if (mDistance > mMaxDistance)
						mDistance = mMaxDistance;
				}

				/// @brief Move target : delta en world-space direct (pas de scaling par dt,
				/// l'appelant gere son scaling). Pratique pour pan-en-Y pur.
				void MoveTarget(NkVec3f delta) {
					mTarget = mTarget + delta;
				}

				/// @brief Move target dans le repere camera-XZ (forward planaire + right).
				/// dx = strafe droite, dz = forward, dy = elevation directe.
				void MoveCameraRelative(float32 dx, float32 dy, float32 dz) {
					NkVec3f f = ForwardDir();
					NkVec3f fXZ = f;
					fXZ.y = 0.f;
					const float32 fXZlen = Length(fXZ);
					if (fXZlen > 1e-6f)
						fXZ = fXZ * (1.f / fXZlen);
					NkVec3f r = RightDir(f);
					NkVec3f move = fXZ * dz + r * dx + NkVec3f{0, dy, 0};
					mTarget = mTarget + move;
				}

				/// @brief REFOCALISER : la cible glisse le long de la direction de vue pour se
				/// poser a `distance` de la camera, SANS bouger la camera ni yaw/pitch
				/// (T' = T + f (d - D), et P = T + D u = T' + d u puisque f = -u).
				/// Pan et Zoom se reglent sur mDistance : apres un cadrage large puis une
				/// approche, cette distance est la PROFONDEUR PERIMEE de la cible (pan
				/// 46x trop rapide, zoom vers un point derriere l'objet, NKCraft
				/// 12/09). L'appelant lui donne la profondeur de ce qu'on regarde.
				/// Ne touche pas l'etat de Recenter, contrairement a SetCenter.
				void RefocusAt(float32 distance) {
					if (distance < 1e-4f)
						return;
					const NkVec3f f = ForwardDir();
					mTarget = mTarget + f * (distance - mDistance);
					mDistance = distance;
				}

				/// @brief Tick auto-orbit (continu en yaw). Active via SetAutoOrbit.
				void Update(float32 dt) {
					if (mAutoOrbit)
						mYaw += mAutoOrbitSpeed * dt;
				}

				/// @brief Applique l'etat orbit (position calculee, target) au NkCamera3D
				/// passe en parametre. Ne touche pas a fov/aspect/near/far.
				void Apply(NkCamera3D &cam) const {
					cam.SetPosition(GetPosition());
					cam.SetTarget(mTarget);
				}

				/// @brief Position camera calculee depuis yaw/pitch/distance/target.
				NkVec3f GetPosition() const {
					const float32 cp = cosf(mPitch);
					const float32 x = mDistance * cp * cosf(mYaw);
					const float32 y = mDistance * sinf(mPitch);
					const float32 z = mDistance * cp * sinf(mYaw);
					return {mTarget.x + x, mTarget.y + y, mTarget.z + z};
				}

				/// @brief Accessors etat
				NkVec3f GetTarget() const {
					return mTarget;
				}

				/// @brief La distance au point visé.
				/// @return La distance.
				float32 GetDistance() const {
					return mDistance;
				}

				/// @brief L'angle de lacet.
				/// @return L'angle.
				float32 GetYaw() const {
					return mYaw;
				}

				/// @brief L'angle de tangage.
				/// @return L'angle.
				float32 GetPitch() const {
					return mPitch;
				}

				/// @brief Configuration sensibilites
				void SetRotateSpeed(float32 v) {
					mRotateSpeed = v;
				}

				/// @brief Fixe la vitesse de translation.
				/// @param v Vitesse.
				void SetPanSpeed(float32 v) {
					mPanSpeed = v;
				}

				/// @brief Fixe le pas de zoom.
				/// @param v Pas.
				void SetZoomStep(float32 v) {
					mZoomStep = v;
				}

				/// @brief Active ou coupe la rotation automatique.
				/// @param on Vrai pour l'activer.
				void SetAutoOrbit(bool on) {
					mAutoOrbit = on;
				}

				/// @brief Fixe la vitesse de la rotation automatique.
				/// @param v Vitesse.
				void SetAutoOrbitSpeed(float32 v) {
					mAutoOrbitSpeed = v;
				}

				/// @brief Fixe la distance minimale.
				/// @param v Distance.
				void SetMinDistance(float32 v) {
					mMinDistance = v;
				}

				/// @brief Fixe la distance maximale.
				/// @param v Distance.
				void SetMaxDistance(float32 v) {
					mMaxDistance = v;
				}

				/// @brief Dit si la rotation automatique est active.
				/// @return Vrai si oui.
				bool IsAutoOrbit() const {
					return mAutoOrbit;
				}

			private:
				void ClampPitch() {
					const float32 kLimit = 1.553f; // ~89 deg
					if (mPitch > kLimit)
						mPitch = kLimit;
					if (mPitch < -kLimit)
						mPitch = -kLimit;
				}

				NkVec3f ForwardDir() const {
					const float32 cp = cosf(mPitch);
					return {-cp * cosf(mYaw), -sinf(mPitch), -cp * sinf(mYaw)};
				}

				NkVec3f RightDir(NkVec3f f) const {
					NkVec3f up = {0, 1, 0};
					NkVec3f r = {f.z * up.y - f.y * up.z, f.x * up.z - f.z * up.x, f.y * up.x - f.x * up.y};
					const float32 len = Length(r);
					if (len > 1e-6f)
						r = r * (1.f / len);
					return r;
				}

				static NkVec3f CrossSafe(NkVec3f a, NkVec3f b) {
					NkVec3f c = {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
					const float32 len = Length(c);
					if (len > 1e-6f)
						c = c * (1.f / len);
					return c;
				}

				static float32 Length(NkVec3f v) {
					return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
				}

				// Produit vectoriel BRUT (non normalisé) : pour OrbitAroundPivot.
				static NkVec3f Cross(NkVec3f a, NkVec3f b) {
					return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
				}

				static NkVec3f Norm(NkVec3f v) {
					const float32 l = Length(v);
					return (l > 1e-6f) ? v * (1.f / l) : v;
				}

				// Rotation de Rodrigues de v autour de l'axe UNITAIRE k, angle ang (rad).
				static NkVec3f RotateAxis(NkVec3f v, NkVec3f k, float32 ang) {
					const float32 c = cosf(ang), s = sinf(ang);
					const NkVec3f kxv = Cross(k, v);
					const float32 kv = k.x * v.x + k.y * v.y + k.z * v.z;
					return {v.x * c + kxv.x * s + k.x * kv * (1.f - c), v.y * c + kxv.y * s + k.y * kv * (1.f - c),
							v.z * c + kxv.z * s + k.z * kv * (1.f - c)};
				}

				// Etat orbit
				NkVec3f mTarget = {0, 0.5f, 0};
				float32 mDistance = 9.f;
				float32 mYaw = 0.f;
				float32 mPitch = -0.2f;

				// Etat reset (Recenter)
				NkVec3f mResetTarget = {0, 0.5f, 0};
				float32 mResetDistance = 9.f;
				float32 mResetYaw = 0.f;
				float32 mResetPitch = -0.2f;

				// Mode
				bool mAutoOrbit = false;

				// Sensibilites
				float32 mRotateSpeed = 0.005f;	 // radians par unite de delta
				float32 mPanSpeed = 0.0015f;	 // unit par delta * distance
				float32 mZoomStep = 0.88f;		 // multiplicateur par tick
				float32 mAutoOrbitSpeed = 0.35f; // radians par seconde
				float32 mMinDistance = 0.5f;
				float32 mMaxDistance = 200.f;
		};

		/**
		 * @brief Caméra LIBRE (fly / FPS) pour jeu / simulation / archviz. Position +
		 *        yaw/pitch. Look() tourne le regard, Move() translate dans le repère
		 *        local (avant / droite / haut). Apply() écrit position + target
		 *        (= position + direction du regard). Indépendant de l'input comme l'orbit.
		 *
		 * Usage :
		 *   NkFlyCameraController3D fly;
		 *   fly.SetPose({0,1.5f,6.f}, -1.57f, 0.f);
		 *   if (rightDrag) fly.Look(dx, dy);
		 *   fly.Move(fwd*spd*dt, right*spd*dt, up*spd*dt);   // WASD/EQ
		 *   fly.Apply(myCam);
		 */
		class NkFlyCameraController3D {
			public:
				/// @brief Place la caméra.
				/// @param position Position.
				/// @param yaw Lacet.
				/// @param pitch Tangage.
				void SetPose(NkVec3f position, float32 yaw, float32 pitch) {
					mPos = position;
					mYaw = yaw;
					mPitch = pitch;
				}

				/// @brief Regard : dx/dy en pixels souris. Clamp pitch (±89°) anti gimbal-lock.
				void Look(float32 dx, float32 dy) {
					mYaw += dx * mLookSpeed;
					mPitch += dy * mLookSpeed;
					ClampPitch();
				}

				/// @brief Déplacement local : forward/right/up en unités monde (l'appelant
				/// multiplie par vitesse*dt). Si mFlyVertical=false, l'avant reste
				/// horizontal (FPS au sol) ; sinon il suit le pitch (vol libre).
				void Move(float32 forward, float32 right, float32 up) {
					NkVec3f f = ForwardDir();
					NkVec3f fMove = f;
					if (!mFlyVertical) {
						fMove.y = 0.f;
					}
					const float32 l = Length(fMove);
					if (l > 1e-6f)
						fMove = fMove * (1.f / l);
					NkVec3f r = RightDir(f);
					mPos = mPos + fMove * forward + r * right + NkVec3f{0.f, up, 0.f};
				}

				/// @brief Déplace la caméra dans les axes du monde.
				/// @param delta Déplacement.
				void MoveWorld(NkVec3f delta) {
					mPos = mPos + delta;
				}

				/// @brief Écrit la pose dans une caméra.
				/// @param cam La caméra.
				void Apply(NkCamera3D &cam) const {
					cam.SetPosition(mPos);
					cam.SetTarget(mPos + ForwardDir());
				}

				/// @brief La position.
				/// @return La position.
				NkVec3f GetPosition() const {
					return mPos;
				}

				/// @brief La direction du regard.
				/// @return Le vecteur avant.
				NkVec3f GetForward() const {
					return ForwardDir();
				}

				/// @brief L'angle de lacet.
				/// @return L'angle.
				float32 GetYaw() const {
					return mYaw;
				}

				/// @brief L'angle de tangage.
				/// @return L'angle.
				float32 GetPitch() const {
					return mPitch;
				}

				/// @brief Fixe la vitesse du regard.
				/// @param v Vitesse.
				void SetLookSpeed(float32 v) {
					mLookSpeed = v;
				}

				/// @brief Choisit si la caméra peut monter et descendre en volant.
				/// @param on Vrai pour le permettre.
				void SetFlyVertical(bool on) {
					mFlyVertical = on;
				}

			private:
				void ClampPitch() {
					const float32 kLimit = 1.553f; // ~89°
					if (mPitch > kLimit)
						mPitch = kLimit;
					if (mPitch < -kLimit)
						mPitch = -kLimit;
				}

				NkVec3f ForwardDir() const {
					const float32 cp = cosf(mPitch);
					return {cp * cosf(mYaw), sinf(mPitch), cp * sinf(mYaw)};
				}

				NkVec3f RightDir(NkVec3f f) const {
					NkVec3f up = {0, 1, 0};
					NkVec3f r = {f.z * up.y - f.y * up.z, f.x * up.z - f.z * up.x, f.y * up.x - f.x * up.y};
					const float32 len = Length(r);
					if (len > 1e-6f)
						r = r * (1.f / len);
					return r;
				}

				static float32 Length(NkVec3f v) {
					return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
				}

				NkVec3f mPos = {0.f, 1.5f, 6.f};
				float32 mYaw = -1.5708f; // regard vers -Z
				float32 mPitch = 0.f;
				float32 mLookSpeed = 0.004f; // radians par pixel
				bool mFlyVertical = true;	 // true = vol libre ; false = FPS au sol
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKCAMERACONTROLLER_H__
