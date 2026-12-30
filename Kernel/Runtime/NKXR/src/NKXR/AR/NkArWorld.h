/**
 * @file NkArWorld.h
 * @brief Le monde AR : une carte de marqueurs, la pose de la caméra dans ce monde, et des objets posés.
 * @details Le MONDE de l'AR : un repère commun, stable, indépendant de la caméra.
 *            Les objets y sont posés une fois et y restent : la caméra peut se
 *            déplacer, sortir, revenir : elle les retrouve à leur place.
 *
 *          Le principe, sans SLAM :
 *            Une pose de marqueur seule dit « où est le marqueur PAR RAPPORT À
 *            L'OBJECTIF ». C'est insuffisant : si la caméra bouge, cette pose change
 *            alors que le marqueur n'a pas bougé. On inverse donc le raisonnement.
 *            Le PREMIER marqueur vu définit l'origine du monde. Voir un marqueur connu
 *            donne alors la pose de la CAMÉRA dans ce monde : et non l'inverse. Les
 *            objets, eux, sont rangés en coordonnées de MONDE : ils ne dépendent plus
 *            de ce que voit l'objectif à cet instant.
 *            Quand un marqueur INCONNU apparaît en même temps qu'un marqueur connu, on
 *            déduit sa place dans le monde et on l'ajoute à la carte. De proche en
 *            proche, la pièce entière devient repérable : on peut se déplacer d'un
 *            marqueur à l'autre : de planète en planète, sans jamais perdre la scène.
 *
 *          Ce que cela permet (et que le mode ancre simple ne permettait pas) :
 *            - décoration d'intérieur : un meuble posé reste à SA place dans la pièce ;
 *            - se déplacer autour d'une scène et la retrouver au retour ;
 *            - caméra virtuelle de cinéma : la prise de vue réelle et la scène
 *              virtuelle partagent un même repère, donc les deux tiennent ensemble.
 *
 *          La limite, dite franchement : entre deux marqueurs visibles, la pose de la
 *          caméra n'est plus mesurée : on garde la dernière connue. Combler ces trous
 *          demande une centrale inertielle (étage 3, Android) puis du SLAM (recherche).
 *          Autrement dit : ce module rend le monde PERSISTANT, pas le suivi CONTINU.
 * @ingroup NKXR
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_XR_NKARWORLD_H__
#define __NKENTSEU_XR_NKARWORLD_H__

#include "NKXR/AR/NkArSession.h"
#include "NKXR/AR/NkArFlow.h"
#include "NKXR/AR/NkArImu.h"

namespace nkentseu {
	namespace xr {

		// ── Un marqueur situé dans le monde ──────────────────────────────────
		/**
		 * @struct NkArMapEntry
		 * @brief Un marqueur situé dans le monde : son code, sa pose dans le monde, s'il en est l'origine, et combien
		 * de fois il a été confirmé.
		 * @ingroup NKXR
		 */
		struct NkArMapEntry {
				int32 id = -1; ///< Code du marqueur ; -1 : aucun.
				NkXrPose poseInWorld{};	 ///< Où est ce marqueur, dans le monde.
				bool isOrigin = false;	 ///< Le premier vu : il DÉFINIT le monde.
				uint32 observations = 0; ///< Combien de fois confirmé (confiance).
		};

		// ── Un objet posé dans le monde ──────────────────────────────────────
		/**
		 * @struct NkArAnchor
		 * @brief Un objet posé dans le monde : son handle (non nul) et sa pose dans le monde.
		 * @ingroup NKXR
		 */
		struct NkArAnchor {
				uint32 handle = 0; ///< Handle de l'ancre, non nul quand elle existe.
				NkXrPose poseInWorld{}; ///< Sa pose dans le monde.
		};

		/**
		 * @struct NkArWorldConfig
		 * @brief Les réglages du monde AR : extension de la carte, taille et durée minimales avant de croire un
		 * marqueur, suivi de la rotation par l'image ou les capteurs, pose perdue après maxBlindFrames.
		 * @ingroup NKXR
		 */
		struct NkArWorldConfig {
				/// @brief Étendre la carte : un marqueur inconnu vu EN MÊME TEMPS qu'un
				/// connu entre dans la carte. Sans cela, seul le premier marqueur
				/// compte et l'on ne peut pas parcourir une pièce.
				bool extendMap = true;

				/// @brief Un marqueur vu de très loin ou de trop biais donne une pose
				/// imprécise : l'inscrire dans la carte propagerait l'erreur à tout
				/// ce qui sera posé ensuite. On exige une taille minimale à l'image.
				float32 minEdgePixelsToMap = 60.f;

				/// @brief Nombre d'images consécutives pendant lesquelles un marqueur doit
				/// être vu AVANT qu'on ne lui confie quoi que ce soit.
				///
				/// Ce garde-fou n'est pas un luxe : fonder l'origine du monde est un
				/// engagement pour toute la session, et une détection fugace suffit
				/// à le prendre. Mesuré sur téléphone le 2026-08-12 : le monde s'est
				/// fondé sur un « marqueur 0 » qui n'existe pas, alors que le vrai
				/// portait le numéro 45. Tout en découlait : l'objet ancré sur un
				/// fantôme, incapable de coller au vrai marqueur, et paraissant
				/// suivre la caméra. Une fausse détection est fugace ; un vrai
				/// marqueur persiste. Exiger la durée les sépare sans rien coûter.
				uint32 minFramesToTrust = 5;

				/// @brief Suivre la ROTATION de la caméra par l'image quand aucun marqueur
				/// n'est visible. Sans cela, l'objet reste collé à l'écran dès qu'on
				/// pivote : le défaut le plus voyant de l'AR par marqueurs. Ne couvre
				/// PAS la translation (voir NkArFlow, qui l'explique).
				bool trackByImage = true;
				NkArFlowConfig flow; ///< Réglages du suivi de rotation par l'image.

				/// @brief Préférer les CAPTEURS à l'image quand l'appareil en a. Un
				/// gyroscope mesure la rotation sans texture, sans lumière, et sans
				/// se laisser tromper par quelqu'un qui traverse le champ ; tout le
				/// travail fait sur l'image n'existe que faute de mieux. Là où les
				/// deux sont disponibles, mesurer l'emporte sur deviner.
				///
				/// ⚠️ COUPÉ PAR DÉFAUT tant que `NkArImu` n'est pas réparé. Sa file
				/// d'événements s'attache au même `Looper` que la boucle de
				/// l'application et en perturbe la pompe : la boucle se fige à la
				/// première image. Constaté, mesuré et isolé le 13 août : mais isolé
				/// DANS UNE DÉMO, ce qui laissait tout autre consommateur hériter du
				/// gel puisque ce défaut valait `true`.
				/// Neutraliser chez soi n'est pas corriger : la valeur par défaut
				/// d'un module est ce que reçoivent ceux qui ne savent pas.
				/// À rebasculer le jour où l'IMU tournera sur son propre fil, avec sa
				/// propre boucle d'événements.
				bool preferSensors = false;

				/// @brief Au-delà de ce résidu d'ajustement, on refuse le mouvement estimé :
				/// la scène a changé (objet qui passe, forte parallaxe) plutôt que la
				/// caméra. Mieux vaut figer que partir n'importe où.
				float32 maxFlowResidualPixels = 2.5f;

				/// @brief Images sans aucun repère AVANT de déclarer la pose perdue. 0 =
				/// jamais. Passé ce délai, une pose entretenue à l'estime ne vaut
				/// plus rien : l'afficher tromperait l'utilisateur.
				uint32 maxBlindFrames = 240;
		};

		// ── Le monde ─────────────────────────────────────────────────────────
		/**
		 * @class NkArWorld
		 * @brief Le monde AR : une carte de marqueurs dont le premier fixe l'origine, la pose de la caméra dans ce
		 * monde, et des objets posés qui y restent. Sans marqueur en vue, la rotation est entretenue par l'image (ou
		 * les capteurs) ; la translation ne l'est pas.
		 * @note Le détail : Docs/reference/fr/NKXR/NkArWorld.md
		 * @ingroup NKXR
		 */
		class NkArWorld {
			public:
				/**
				 * @fn Initialize
				 * @brief Pose les réglages ; ne touche pas à la carte (voir Reset).
				 * @param config Les réglages (copiés).
				 */
				void Initialize(const NkArWorldConfig &config) {
					mConfig = config;
				}

				/**
				 * @fn Reset
				 * @brief Oublie le monde : carte, objets, pose de la caméra (identité), suivi par l'image et compteurs.
				 */
				void Reset();

				// À appeler après chaque NkArSession::ProcessFrame : met à jour
				// la pose de la caméra dans le monde et étend la carte.
				// Rend true si la caméra est localisée à CETTE image.
				/**
				 * @fn Update
				 * @brief Met à jour la pose de la caméra dans le monde et étend la carte ; à appeler après chaque
				 * NkArSession::ProcessFrame.
				 * @param session La session AR qui vient de traiter l'image.
				 * @return true si la caméra est localisée PAR UN MARQUEUR à cette image (false aussi quand la pose
				 * n'est qu'entretenue par l'image).
				 */
				bool Update(const NkArSession &session);

				// Pose de la caméra dans le monde. « localisée à cette image »
				// se lit avec IsLocalizedNow() : une pose ancienne reste
				// utilisable, mais l'application doit savoir qu'elle vieillit.
				/**
				 * @fn GetCameraPose
				 * @brief La pose de la caméra dans le monde ; une pose ancienne reste utilisable, IsLocalizedNow dit si
				 * elle est fraîche.
				 * @return La dernière pose connue (identité avant la première localisation).
				 */
				const NkXrPose &GetCameraPose() const {
					return mCameraInWorld;
				}

				/**
				 * @fn IsLocalizedNow
				 * @brief Dit si la caméra a été localisée par un marqueur à cette image.
				 * @return La valeur rendue par le dernier Update.
				 */
				bool IsLocalizedNow() const {
					return mLocalizedThisFrame;
				}

				/**
				 * @fn HasEverLocalized
				 * @brief Dit si le monde a une origine, c'est-à-dire si la caméra a déjà été localisée une fois.
				 * @return true après la première localisation.
				 */
				bool HasEverLocalized() const {
					return mHasOrigin;
				}

				/**
				 * @fn GetFramesSinceLocalized
				 * @brief Le nombre d'images depuis la dernière localisation par marqueur.
				 * @return 0 à l'image où la caméra est localisée.
				 */
				uint32 GetFramesSinceLocalized() const {
					return mFramesSinceLocalized;
				}

				// La caméra est suivie PAR L'IMAGE à cette image : aucun
				// marqueur en vue, mais sa rotation vient d'être mesurée. La
				// place affichée reste crédible en rotation, elle dérive en
				// translation : état à montrer, pas à taire.
				/**
				 * @fn IsTrackingByImage
				 * @brief Dit si la rotation de la caméra a été mesurée PAR L'IMAGE à cette image (aucun marqueur en
				 * vue) : crédible en rotation, dérive en translation.
				 * @return true si le suivi par l'image a servi à cette image.
				 */
				bool IsTrackingByImage() const {
					return mFlowThisFrame;
				}

				/**
				 * @fn IsTrackingBySensors
				 * @brief La rotation vient-elle des CAPTEURS à cette image ? Le dire
				 * permet à l'application d'afficher sur quoi elle s'appuie
				 * et ce n'est pas cosmétique : un suivi par capteur est fiable
				 * dans le noir, un suivi par image ne l'est pas.
				 * @return true si les capteurs ont donné la rotation à cette image.
				 */
				bool IsTrackingBySensors() const {
					return mImuThisFrame;
				}

				/**
				 * @fn Imu
				 * @brief La centrale inertielle du monde, pour l'interroger ou l'arrêter.
				 * @return Une référence sur la centrale.
				 */
				NkArImu &Imu() {
					return mImu;
				}

				/**
				 * @fn GetLastFlow
				 * @brief Le dernier résultat du suivi par l'image.
				 * @return Le résultat du dernier Track.
				 */
				const NkArFlowResult &GetLastFlow() const {
					return mLastFlow;
				}

				// Rotation CUMULÉE depuis la dernière localisation par marqueur,
				// en degrés (lacet, tangage, roulis). Le chiffre à comparer au
				// geste réel : c'est lui, et non l'estimation d'une seule image,
				// qui révèle une sous-estimation du suivi.
				/**
				 * @fn GetBlindRotationDeg
				 * @brief La rotation CUMULÉE depuis la dernière localisation par marqueur : le chiffre à comparer au
				 * geste réel.
				 * @return Lacet, tangage, roulis, en degrés.
				 */
				NkVec3f GetBlindRotationDeg() const;

				// La pose est-elle encore utilisable ? Faux quand plus rien ne
				// l'entretient depuis trop longtemps : l'application doit alors
				// CACHER ses objets plutôt que d'afficher une place inventée.
				/**
				 * @fn IsPoseUsable
				 * @brief Dit si la pose de la caméra est encore utilisable ; sinon l'application doit CACHER ses
				 * objets.
				 * @return false avant la première localisation, ou après maxBlindFrames images sans aucun repère
				 * (jamais si maxBlindFrames = 0).
				 */
				bool IsPoseUsable() const;

				// Confiance dans la pose : 1 quand la caméra vient d'être située,
				// puis DÉCROISSANTE tant que plus rien ne l'entretient, jusqu'à 0.
				// À utiliser comme opacité : un objet dont on ne sait plus où il
				// est doit s'effacer PROGRESSIVEMENT. Disparaître d'un coup fait
				// croire à une panne ; rester net fait croire à un mensonge.
				/**
				 * @fn GetPoseConfidence
				 * @brief La confiance dans la pose, à utiliser comme opacité : 1 quand la caméra vient d'être située,
				 * puis décroissante jusqu'à 0 après maxBlindFrames images sans repère.
				 * @return Entre 0 et 1 ; 0 avant la première localisation, 1 si maxBlindFrames = 0.
				 */
				float32 GetPoseConfidence() const;

				// ── Objets posés dans le monde ───────────────────────────────
				// Poser DEVANT la caméra, à une distance donnée : le geste le
				// plus courant (« place ça ici »).
				/**
				 * @fn PlaceInFrontOfCamera
				 * @brief Pose un objet DEVANT la caméra, à une distance donnée (le geste « place ça ici »).
				 * @param metersAhead La distance devant la caméra, en mètres.
				 * @return Le handle de l'objet, ou 0 si le monde n'a pas encore d'origine.
				 */
				uint32 PlaceInFrontOfCamera(float32 metersAhead);

				/**
				 * @fn Place
				 * @brief Pose un objet à une pose donnée du monde.
				 * @param poseInWorld La pose de l'objet dans le monde.
				 * @return Le handle de l'objet, non nul.
				 */
				uint32 Place(const NkXrPose &poseInWorld);

				/**
				 * @fn Remove
				 * @brief Retire un objet posé.
				 * @param handle Le handle rendu par Place ou PlaceInFrontOfCamera.
				 * @return true si l'objet existait et a été retiré.
				 */
				bool Remove(uint32 handle);

				/**
				 * @fn RemoveAll
				 * @brief Retire tous les objets posés ; la carte reste.
				 */
				void RemoveAll();

				// Pose d'un objet DANS LE REPÈRE CAMÉRA, pour le dessiner.
				// Rend false si la pose de la caméra n'est pas utilisable
				// (jamais localisée, ou perdue : voir IsPoseUsable).
				/**
				 * @fn GetAnchorInCamera
				 * @brief La pose d'un objet posé, dans le repère de la caméra, pour le dessiner.
				 * @param handle Le handle de l'objet.
				 * @param outPose Reçoit la pose dans le repère caméra.
				 * @return false si l'objet n'existe pas ou si la pose de la caméra n'est pas utilisable (voir
				 * IsPoseUsable).
				 */
				bool GetAnchorInCamera(uint32 handle, NkXrPose &outPose) const;

				// Transporter N'IMPORTE QUELLE pose du monde vers le repère de
				// l'objectif. C'est ce qu'il faut pour dessiner un marqueur de la
				// CARTE plutôt que sa détection : la détection n'existe que tant
				// qu'on voit le marqueur, la carte le garde. Un objet dessiné
				// depuis la carte ne disparaît donc pas quand on cache le
				// marqueur : il reste à sa place tant que la caméra sait où elle
				// est.
				/**
				 * @fn ToCamera
				 * @brief Transporte une pose du monde dans le repère de la caméra (pour dessiner un marqueur de la
				 * CARTE, qui reste quand on le cache).
				 * @param poseInWorld La pose dans le monde.
				 * @param outPose Reçoit la pose dans le repère caméra.
				 * @return false si la pose de la caméra n'est pas utilisable (voir IsPoseUsable).
				 */
				bool ToCamera(const NkXrPose &poseInWorld, NkXrPose &outPose) const;

				// Un marqueur de la carte, par son identifiant.
				/**
				 * @fn Find
				 * @brief Un marqueur de la carte, par son code.
				 * @param id Le code du marqueur.
				 * @return L'entrée de la carte, ou nullptr si le marqueur n'y est pas ; valide jusqu'au prochain Update
				 * ou Reset.
				 */
				const NkArMapEntry *Find(int32 id) const {
					return FindMapEntry(id);
				}

				/**
				 * @fn GetAnchors
				 * @brief Les objets posés dans le monde.
				 * @return La liste des objets.
				 */
				const NkVector<NkArAnchor> &GetAnchors() const {
					return mAnchors;
				}

				/**
				 * @fn GetMap
				 * @brief Les marqueurs de la carte.
				 * @return La liste des marqueurs situés dans le monde.
				 */
				const NkVector<NkArMapEntry> &GetMap() const {
					return mMap;
				}

			private:
				const NkArMapEntry *FindMapEntry(int32 id) const;

				NkArWorldConfig mConfig{};
				NkVector<NkArMapEntry> mMap;
				NkVector<NkArAnchor> mAnchors;
				NkXrPose mCameraInWorld{};
				NkArImageFlow mFlow;
				NkArFlowResult mLastFlow{};
				NkArImu mImu;
				bool mImuReady = false;
				bool mImuThisFrame = false;
				bool mFlowThisFrame = false;
				NkVec3f mBlindRotation{0.f, 0.f, 0.f}; ///< Cumul lacet/tangage/roulis, en radians.
				uint32 mBlindFrames = 0;			   ///< Images sans AUCUN repère (ni marqueur, ni image).
				bool mHasOrigin = false;
				bool mLocalizedThisFrame = false;
				uint32 mFramesSinceLocalized = 0;
				uint32 mNextHandle = 1;
		};

	} // namespace xr
} // namespace nkentseu

#endif // __NKENTSEU_XR_NKARWORLD_H__
