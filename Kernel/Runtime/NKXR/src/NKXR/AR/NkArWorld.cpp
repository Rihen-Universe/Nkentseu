// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkArWorld.cpp
// =============================================================================
// Description :
//   Localisation de la caméra dans le monde depuis un marqueur connu, et
//   extension de la carte par les marqueurs vus en même temps.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include "NKXR/AR/NkArWorld.h"
#include "NKLogger/NkLog.h"

namespace nkentseu {
	namespace xr {

		void NkArWorld::Reset() {
			mMap.Clear();
			mAnchors.Clear();
			mCameraInWorld = NkXrPose::Identity();
			mFlow.Reset();
			mLastFlow = NkArFlowResult{};
			mFlowThisFrame = false;
			mBlindFrames = 0;
			mHasOrigin = false;
			mLocalizedThisFrame = false;
			mFramesSinceLocalized = 0;
			mNextHandle = 1;
		}

		NkVec3f NkArWorld::GetBlindRotationDeg() const {
			const float32 toDeg = 180.f / math::NK_PI_F;
			return NkVec3f(mBlindRotation.x * toDeg, mBlindRotation.y * toDeg, mBlindRotation.z * toDeg);
		}

		float32 NkArWorld::GetPoseConfidence() const {
			if (!mHasOrigin) {
				return 0.f;
			}

			if (mConfig.maxBlindFrames == 0u || mBlindFrames == 0u) {
				return 1.f;
			}

			if (mBlindFrames >= mConfig.maxBlindFrames) {
				return 0.f;
			}

			return 1.f - float32(mBlindFrames) / float32(mConfig.maxBlindFrames);
		}

		bool NkArWorld::IsPoseUsable() const {
			if (!mHasOrigin) {
				return false;
			}

			if (mConfig.maxBlindFrames == 0u) {
				return true; // l'application assume la dérive
			}

			return mBlindFrames < mConfig.maxBlindFrames;
		}

		const NkArMapEntry *NkArWorld::FindMapEntry(int32 id) const {
			for (nk_size i = 0; i < mMap.Size(); ++i) {
				if (mMap[i].id == id) {
					return &mMap[i];
				}
			}

			return nullptr;
		}

		bool NkArWorld::Update(const NkArSession &session) {
			mLocalizedThisFrame = false;
			mFlowThisFrame = false;
			mImuThisFrame = false;

			// ── 0a) Les CAPTEURS, s'il y en a ────────────────────────────────
			// Ouverts à la première mise à jour et non à la construction : un
			// monde peut être créé avant que l'application n'ait ses droits, et
			// échouer une fois pour toutes serait dommage.
			NkArImuSample imu;
			if (mConfig.preferSensors) {
				if (!mImuReady) {
					mImuReady = mImu.Initialize();
				}

				if (mImu.IsAvailable()) {
					imu = mImu.Poll();
				}
			}

			const NkVector<NkArTrackedMarker> &tracked = session.GetTracked();

			// ── 0) Mesurer le mouvement de l'image, à CHAQUE image ───────────
			// Même quand un marqueur est visible : l'estimateur compare deux
			// images CONSÉCUTIVES. Ne l'alimenter qu'en cas de perte le ferait
			// comparer des images éloignées, donc échouer exactement au moment
			// où l'on compte sur lui.
			if (mConfig.trackByImage) {
				mFlow.Initialize(mConfig.flow);
				mLastFlow = mFlow.Track(session.GetGray(), session.GetGrayWidth(), session.GetGrayHeight(),
										session.GetIntrinsics());
			}

			// ── 1) Origine : le PREMIER marqueur vu définit le monde ─────────
			// Choix assumé : il devient l'origine, sa pose dans le monde est
			// l'identité. Tout le reste s'exprime par rapport à lui — c'est ce
			// qui rend le repère STABLE et indépendant de la caméra.
			if (!mHasOrigin) {
				for (nk_size i = 0; i < tracked.Size(); ++i) {
					// Vu à l'instant ET depuis assez longtemps : fonder le monde
					// sur une détection fugace le condamne pour toute la session.
					if (!tracked[i].visibleThisFrame || tracked[i].framesTracked < mConfig.minFramesToTrust) {
						continue;
					}

					NkArMapEntry origin;
					origin.id = tracked[i].id;
					origin.poseInWorld = NkXrPose::Identity();
					origin.isOrigin = true;
					origin.observations = 1;
					mMap.PushBack(origin);
					mHasOrigin = true;
					logger.Infof("[NkArWorld] Origine du monde posée sur le marqueur %d.\n", origin.id);
					break;
				}
			}

			if (!mHasOrigin) {
				++mFramesSinceLocalized;
				return false;
			}

			// ── 2) Localiser la CAMÉRA depuis un marqueur connu ──────────────
			// La détection donne T_camera_marqueur (le marqueur dans le repère
			// de l'objectif). On veut l'inverse du raisonnement :
			//   T_monde_camera = T_monde_marqueur * inverse(T_camera_marqueur)
			// Le plus GRAND marqueur à l'image est retenu : plus il occupe de
			// pixels, plus sa pose est précise — un marqueur lointain
			// entraînerait tout le monde dans son erreur.
			const NkArTrackedMarker *best = nullptr;
			const NkArMapEntry *bestEntry = nullptr;
			for (nk_size i = 0; i < tracked.Size(); ++i) {
				if (!tracked[i].visibleThisFrame) {
					continue;
				}

				const NkArMapEntry *entry = FindMapEntry(tracked[i].id);
				if (entry == nullptr) {
					continue;
				}

				if (best == nullptr || tracked[i].pose.position.LenSq() < best->pose.position.LenSq()) {
					best = &tracked[i];
					bestEntry = entry;
				}
			}

			if (best != nullptr) {
				mCameraInWorld = bestEntry->poseInWorld * best->pose.Inverted();
				mLocalizedThisFrame = true;
				mFramesSinceLocalized = 0;
				mBlindFrames = 0;
				mBlindRotation = NkVec3f(0.f, 0.f, 0.f);
			} else {
				++mFramesSinceLocalized;

				// ── 2bis) Aucun marqueur : entretenir la pose par l'image ────
				// La rotation mesurée est exprimée dans le repère de l'objectif,
				// donc elle se compose À DROITE de l'orientation courante. La
				// position, elle, reste inchangée : l'image ne dit RIEN d'une
				// translation sans profondeur, et inventer un déplacement serait
				// pire que d'admettre qu'on l'ignore.
				// Le suivi ne CONCLUT pas à chaque image : il attend que le
				// glissement sorte du bruit. Ne pas conclure n'est donc pas une
				// panne — il faut distinguer « il travaille et se tait » de « il
				// ne voit rien ». Sans cette distinction, l'état affiché
				// clignoterait à chaque image et la pose serait déclarée perdue
				// alors que le suivi se porte bien.
				// ── Le CAPTEUR d'abord ───────────────────────────────────────
				// Quand le gyroscope a parlé, on ne consulte pas l'image : sa
				// mesure est meilleure sur tous les plans — plus rapide, plus
				// fine, insensible à la texture, à la lumière et aux objets qui
				// passent. L'image reste le recours des appareils qui n'ont pas
				// de capteurs, c'est-à-dire des postes de travail.
				if (imu.valid && imu.samples > 0u) {
					mCameraInWorld.orientation = (mCameraInWorld.orientation * imu.deltaRotation).Normalized();
					mImuThisFrame = true;
					mBlindFrames = 0;
					return false; // pas localisé par marqueur, mais la pose est ENTRETENUE
				}

				const bool alive = mLastFlow.inliers > 0;
				const bool trusted = mLastFlow.valid && mLastFlow.residualPixels <= mConfig.maxFlowResidualPixels;
				if (mConfig.trackByImage && alive) {
					mFlowThisFrame = true;
					mBlindFrames = 0;
				} else {
					++mBlindFrames;
				}

				if (mConfig.trackByImage && trusted) {
					const NkQuatf delta = NkQuatf::RotateZ(math::NkAngle::FromRad(mLastFlow.rollRad)) *
										  NkQuatf::RotateY(math::NkAngle::FromRad(mLastFlow.yawRad)) *
										  NkQuatf::RotateX(math::NkAngle::FromRad(mLastFlow.pitchRad));
					mCameraInWorld.orientation = (mCameraInWorld.orientation * delta).Normalized();
					mBlindRotation.y += mLastFlow.yawRad;
					mBlindRotation.x += mLastFlow.pitchRad;
					mBlindRotation.z += mLastFlow.rollRad;
				}
			}

			// ── 3) Étendre la carte ──────────────────────────────────────────
			// Un marqueur INCONNU vu alors que la caméra est localisée entre
			// dans la carte : T_monde_nouveau = T_monde_camera * T_camera_nouveau.
			// De proche en proche, la pièce devient repérable — c'est ce qui
			// permet de se déplacer d'un marqueur à l'autre sans perdre la scène.
			if (mConfig.extendMap && mLocalizedThisFrame) {
				for (nk_size i = 0; i < tracked.Size(); ++i) {
					const NkArTrackedMarker &marker = tracked[i];
					if (!marker.visibleThisFrame || FindMapEntry(marker.id) != nullptr) {
						continue;
					}

					// Même exigence que pour l'origine : une détection fugace
					// n'entre pas dans la carte. Elle y resterait, et tout ce
					// qu'on poserait ensuite hériterait de son erreur.
					if (marker.framesTracked < mConfig.minFramesToTrust) {
						continue;
					}

					NkArMapEntry entry;
					entry.id = marker.id;
					entry.poseInWorld = mCameraInWorld * marker.pose;
					entry.observations = 1;
					mMap.PushBack(entry);
					logger.Infof("[NkArWorld] Marqueur %d ajouté à la carte (%u connus).\n", entry.id,
								 uint32(mMap.Size()));
				}
			}

			return mLocalizedThisFrame;
		}

		uint32 NkArWorld::Place(const NkXrPose &poseInWorld) {
			NkArAnchor anchor;
			anchor.handle = mNextHandle;
			++mNextHandle;
			anchor.poseInWorld = poseInWorld;
			mAnchors.PushBack(anchor);
			return anchor.handle;
		}

		uint32 NkArWorld::PlaceInFrontOfCamera(float32 metersAhead) {
			if (!mHasOrigin) {
				return 0; // sans monde, « devant » ne veut rien dire
			}

			// « Devant » = -Z dans le repère caméra, transporté dans le monde.
			NkXrPose local;
			local.position = NkVec3f(0.f, 0.f, -metersAhead);
			return Place(mCameraInWorld * local);
		}

		bool NkArWorld::Remove(uint32 handle) {
			for (nk_size i = 0; i < mAnchors.Size(); ++i) {
				if (mAnchors[i].handle == handle) {
					mAnchors[i] = mAnchors[mAnchors.Size() - 1u];
					mAnchors.PopBack();
					return true;
				}
			}

			return false;
		}

		void NkArWorld::RemoveAll() {
			mAnchors.Clear();
		}

		bool NkArWorld::ToCamera(const NkXrPose &poseInWorld, NkXrPose &outPose) const {
			// Pose trop vieille pour être crue : refuser, plutôt que de laisser
			// l'application dessiner un objet à une place inventée. C'est le
			// refus qui rend l'AR honnête — un objet qui reste à l'écran alors
			// que la caméra est partie ailleurs détruit la crédibilité entière.
			if (!IsPoseUsable()) {
				return false;
			}

			// Le passage inverse : du monde vers l'objectif. La pose de caméra
			// utilisée peut dater (aucun marqueur en vue) — c'est délibéré, et
			// c'est à l'appelant de le DIRE à l'utilisateur via IsLocalizedNow().
			outPose = mCameraInWorld.Inverted() * poseInWorld;
			return true;
		}

		bool NkArWorld::GetAnchorInCamera(uint32 handle, NkXrPose &outPose) const {
			for (nk_size i = 0; i < mAnchors.Size(); ++i) {
				if (mAnchors[i].handle == handle) {
					return ToCamera(mAnchors[i].poseInWorld, outPose);
				}
			}

			return false;
		}

	} // namespace xr
} // namespace nkentseu
