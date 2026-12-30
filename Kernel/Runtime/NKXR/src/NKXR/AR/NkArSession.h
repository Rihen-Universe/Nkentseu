/**
 * @file NkArSession.h
 * @brief La session AR : une image de caméra entre, des poses de marqueurs suivis et lissés en sortent.
 * @details La session AR : une image de caméra entre, des poses de marqueurs en
 *            sortent, prêtes à être consommées comme n'importe quelle pose XR.
 *            Elle tient ce que la détection seule ne peut pas tenir : la conversion en
 *            niveaux de gris, la CONTINUITÉ d'un marqueur d'une image à l'autre, et le
 *            lissage qui rend une pose regardable.
 *
 *          Caractéristiques :
 *            - Pas de dépendance à NKCamera : l'application fournit les octets. Une
 *              webcam, un téléphone, un fichier ou une image de synthèse marchent donc
 *              à l'identique : c'est ce qui a permis de tout prouver sans caméra.
 *            - Le suivi donne à chaque marqueur une VIE : apparu, suivi, perdu. Sans
 *              lui, un objet virtuel disparaîtrait à la première image ratée ; avec
 *              lui, il tient quelques images le temps que la détection revienne.
 *            - Lissage exponentiel sur la position ET l'orientation (slerp) : une pose
 *              brute tremble, et le tremblement se voit bien plus qu'une petite erreur.
 * @ingroup NKXR
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_XR_NKARSESSION_H__
#define __NKENTSEU_XR_NKARSESSION_H__

#include "NKXR/AR/NkArMarker.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace xr {

		// ── Format des octets fournis par l'application ──────────────────────
		/**
		 * @enum NkArImageFormat
		 * @brief Le format des octets de caméra fournis par l'application : gris 8 bits, RGBA 8 bits ou BGRA 8 bits.
		 * @ingroup NKXR
		 */
		enum class NkArImageFormat : uint8 {
			NK_ArImageFormat_Gray8 = 0, ///< Déjà en niveaux de gris : rien à convertir.
			NK_ArImageFormat_RGBA8 = 1, ///< Quatre octets par pixel, dans l'ordre RVBA.
			NK_ArImageFormat_BGRA8 = 2, ///< Quatre octets par pixel, dans l'ordre BVRA.
		};

		// ── Que fait-on d'un marqueur qu'on ne voit plus ? ───────────────────
		/**
		 * @enum NkArAnchorMode
		 * @brief Ce que devient la scène d'un marqueur qu'on ne voit plus : SUIVI (elle disparaît après
		 * lostToleranceFrames) ou ANCRÉ (elle reste jusqu'à Forget). Le mode ANCRÉ ne vaut que si la caméra ne bouge
		 * pas (pas de SLAM).
		 * @ingroup NKXR
		 */
		enum class NkArAnchorMode : uint8 {
			/// @brief SUIVI : l'objet colle au marqueur et disparaît quand il s'en va
			/// (après lostToleranceFrames). Pour manipuler un objet en le
			/// bougeant à la main.
			NK_ArAnchorMode_Tracked = 0,
			/// @brief ANCRÉ : le marqueur sert à POSER la scène une fois ; ensuite il
			/// peut disparaître, la scène reste : pour toute la durée de
			/// l'application, jusqu'à Forget(). C'est le modèle « carte qui
			/// fait apparaître un système solaire » : on montre la carte, on la
			/// range, la scène demeure.
			/// ⚠️ Valable tant que la CAMÉRA NE BOUGE PAS (poste fixe, borne,
			/// cabine). Si la caméra se déplace, garder l'objet à sa place dans
			/// le MONDE demanderait de suivre le mouvement de la caméra
			/// c'est du SLAM, que nous n'avons pas : l'objet resterait figé par
			/// rapport à l'objectif, ce qui se voit immédiatement.
			NK_ArAnchorMode_Persistent = 1,
		};

		// ── Réglages de la session AR ────────────────────────────────────────
		/**
		 * @struct NkArSessionConfig
		 * @brief Les réglages de la session AR : mode d'ancrage, détecteur, intrinsèques (ou champ supposé), taille du
		 * marqueur, tolérance de perte, lissage. Tailles en mètres, angles en radians (sauf fallbackFovXDegrees, en
		 * degrés).
		 * @ingroup NKXR
		 */
		struct NkArSessionConfig {
				/// @brief Sort d'un marqueur qu'on ne voit plus.
				NkArAnchorMode anchorMode = NkArAnchorMode::NK_ArAnchorMode_Tracked;
				NkArDetectorConfig detector; ///< Les réglages du détecteur de marqueurs.
				NkArCameraIntrinsics intrinsics;	///< fx=0 → déduites du FOV ci-dessous
				float32 fallbackFovXDegrees = 60.f; ///< champ supposé si non calibrée
				float32 markerSizeMeters = 0.10f;	///< côté du marqueur imprimé

				/// @brief Combien d'images un marqueur survit sans être revu. 0 = il
				/// disparaît dès la première image ratée (scintillement garanti).
				uint32 lostToleranceFrames = 8;

				/// @brief Lissage : 0 = pose brute (tremble), 1 = figée. 0,35 tient le
				/// compromis entre stabilité et réactivité, mesuré à l'œil.
				float32 smoothing = 0.35f;

				// Déplacement à partir duquel le lissage s'efface COMPLÈTEMENT.
				// En deçà, l'écart est traité comme du bruit et fortement filtré ;
				// au-delà, comme un vrai geste et suivi sans retard. 2 cm sépare
				// bien les deux à distance de bras : le tremblement d'une pose
				// mesurée reste millimétrique, un mouvement de la main non.
				/// @brief Déplacement, en mètres, à partir duquel le lissage s'efface.
				float32 motionReferenceMeters = 0.015f;

				/// @brief Même principe pour la ROTATION, avec sa propre référence : vue de
				/// face, un marqueur plan contraint mal son inclinaison, et un bruit
				/// d'un pixel sur un coin fait basculer l'objet de plusieurs degrés.
				/// En deçà de ~12°, on tient le changement pour du bruit et on le
				/// filtre fort ; au-delà, c'est un vrai geste, on le suit.
				float32 turnReferenceRadians = 0.20f;
		};

		// ── Un marqueur SUIVI (pas seulement détecté) ────────────────────────
		/**
		 * @struct NkArTrackedMarker
		 * @brief Un marqueur SUIVI d'une image à l'autre : code, pose lissée dans le repère caméra, derniers coins vus,
		 * visibilité et ancienneté.
		 * @ingroup NKXR
		 */
		struct NkArTrackedMarker {
				int32 id = -1; ///< Code du marqueur ; -1 : aucun.
				NkXrPose pose{};	  ///< Lissée, dans le repère caméra.
				NkVec2f corners[4]{}; ///< Derniers coins vus, en pixels.
				bool visibleThisFrame = false; ///< Revu dans l'image en cours.
				uint32 framesSinceSeen = 0; ///< Nombre d'images écoulées depuis la dernière vue.
				uint32 framesTracked = 0; ///< Ancienneté : un marqueur jeune est moins sûr.
		};

		// ── La session ───────────────────────────────────────────────────────
		/**
		 * @class NkArSession
		 * @brief La session AR : une image de caméra entre, des poses de marqueurs en sortent ; elle convertit en gris,
		 * suit les marqueurs d'une image à l'autre et lisse leur pose. L'application fournit les octets : pas de
		 * dépendance à une caméra.
		 * @note Le détail : Docs/reference/fr/NKXR/NkArSession.md
		 * @ingroup NKXR
		 */
		class NkArSession {
			public:
				/**
				 * @fn Initialize
				 * @brief Prépare la session pour une taille d'image : tampons de gris et de masque, intrinsèques
				 * (déduites du champ supposé si config.intrinsics.fx <= 0), suivis effacés.
				 * @param config Les réglages (copiés).
				 * @param imageWidth La largeur des images, en pixels (16 au moins).
				 * @param imageHeight La hauteur des images, en pixels (16 au moins).
				 * @return false si l'image est trop petite.
				 */
				bool Initialize(const NkArSessionConfig &config, uint32 imageWidth, uint32 imageHeight);

				/**
				 * @fn Shutdown
				 * @brief Libère les tampons et oublie tous les marqueurs suivis.
				 */
				void Shutdown();

				// Une image → des poses. Rend le nombre de marqueurs VISIBLES.
				/**
				 * @fn ProcessFrame
				 * @brief Traite une image : conversion en gris, détection, suivi et lissage des marqueurs.
				 * @param pixels Les octets de l'image.
				 * @param width La largeur ; doit être celle donnée à Initialize.
				 * @param height La hauteur ; doit être celle donnée à Initialize.
				 * @param stride Les octets par ligne ; 0 = lignes contiguës (width, ou width × 4 en RGBA/BGRA).
				 * @param format Le format des octets.
				 * @return Le nombre de marqueurs VISIBLES dans cette image (0 si l'image est absente ou de taille
				 * différente).
				 */
				uint32 ProcessFrame(const uint8 *pixels, uint32 width, uint32 height, uint32 stride,
									NkArImageFormat format);

				// Tous les marqueurs suivis, y compris ceux momentanément
				// perdus (framesSinceSeen > 0) : à l'application de décider si
				// elle les affiche encore : elle a le chiffre pour trancher.
				/**
				 * @fn GetTracked
				 * @brief Tous les marqueurs suivis, y compris ceux momentanément perdus (framesSinceSeen > 0) :
				 * l'application décide de les afficher.
				 * @return La liste des marqueurs suivis, valide jusqu'au prochain ProcessFrame.
				 */
				const NkVector<NkArTrackedMarker> &GetTracked() const {
					return mTracked;
				}

				/**
				 * @fn Find
				 * @brief Cherche un marqueur suivi par son code.
				 * @param id Le code du marqueur.
				 * @return Le marqueur, ou nullptr s'il n'est pas suivi ; valide jusqu'au prochain ProcessFrame.
				 */
				const NkArTrackedMarker *Find(int32 id) const;

				/**
				 * @fn GetDetections
				 * @brief Les détections BRUTES de la dernière image : sans suivi ni
				 * lissage. La calibration en a besoin telles quelles : lisser
				 * des coins avant de mesurer la géométrie de l'objectif
				 * reviendrait à calibrer le filtre en même temps que l'optique.
				 * @return Les détections de la dernière image.
				 */
				const NkVector<NkArDetection> &GetDetections() const {
					return mDetections;
				}

				// Oublier une ancre (ou toutes) : le pendant indispensable du
				// mode ANCRÉ : sans lui, une scène posée par erreur ne
				// pourrait plus jamais être retirée.
				/**
				 * @fn Forget
				 * @brief Oublie un marqueur suivi (ou une scène ancrée), le pendant indispensable du mode ANCRÉ.
				 * @param id Le code du marqueur.
				 * @return true si le marqueur était suivi et a été oublié.
				 */
				bool Forget(int32 id);

				/**
				 * @fn ForgetAll
				 * @brief Oublie tous les marqueurs suivis.
				 */
				void ForgetAll();

				// L'image en niveaux de gris de la dernière frame : utile pour
				// afficher ce que la détection a réellement vu (diagnostic).
				/**
				 * @fn GetGray
				 * @brief L'image en niveaux de gris de la dernière frame, pour voir ce que la détection a vu.
				 * @return GetGrayWidth() × GetGrayHeight() octets, ou nullptr avant Initialize.
				 */
				const uint8 *GetGray() const {
					return mGray.Size() ? &mGray[0] : nullptr;
				}

				// Masque après seuillage (255 = encre) : à enregistrer en image
				// quand un marqueur n'est pas vu : c'est le seul moyen de
				// savoir si le problème est le seuillage ou la géométrie.
				/**
				 * @fn GetMask
				 * @brief Le masque de la dernière frame après seuillage (255 = encre), pour savoir si un échec vient du
				 * seuillage ou de la géométrie.
				 * @return GetGrayWidth() × GetGrayHeight() octets, ou nullptr avant Initialize.
				 */
				const uint8 *GetMask() const {
					return mMask.Size() ? &mMask[0] : nullptr;
				}

				/**
				 * @fn GetGrayWidth
				 * @brief La largeur des images traitées.
				 * @return La largeur en pixels donnée à Initialize.
				 */
				uint32 GetGrayWidth() const {
					return mWidth;
				}

				/**
				 * @fn GetGrayHeight
				 * @brief La hauteur des images traitées.
				 * @return La hauteur en pixels donnée à Initialize.
				 */
				uint32 GetGrayHeight() const {
					return mHeight;
				}

				/**
				 * @fn Config
				 * @brief Les réglages, modifiables en cours de route (lissage, tolérance, mode d'ancrage).
				 * @return Une référence sur les réglages de la session.
				 */
				NkArSessionConfig &Config() {
					return mConfig;
				}

				/**
				 * @fn GetIntrinsics
				 * @brief Les intrinsèques utilisées pour les poses (données, ou déduites du champ supposé).
				 * @return Les intrinsèques de la session.
				 */
				const NkArCameraIntrinsics &GetIntrinsics() const {
					return mIntrinsics;
				}

			private:
				NkArSessionConfig mConfig{};
				NkArCameraIntrinsics mIntrinsics{};
				NkVector<uint8> mGray;
				NkVector<uint8> mMask;
				NkVector<NkArDetection> mDetections;
				NkVector<NkArTrackedMarker> mTracked;
				uint32 mWidth = 0;
				uint32 mHeight = 0;
		};

	} // namespace xr
} // namespace nkentseu

#endif // __NKENTSEU_XR_NKARSESSION_H__
