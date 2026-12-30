// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
/**
 * @file NkArImu.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La centrale inertielle : la rotation de l'appareil par ses capteurs (Android).
 * @ingroup NKXR
 */
//
// NkArImu.h
// =============================================================================
// Description :
//   La centrale inertielle : mesurer la rotation de l'appareil par ses CAPTEURS
//   plutôt que par l'image.
//
// Pourquoi ce fichier existe :
//   Tout le travail fait sur `NkArFlow` — retrouver la rotation en comparant
//   deux images — n'existe que parce qu'une webcam de bureau n'a pas de
//   capteurs. Un téléphone, lui, porte un gyroscope : il donne la rotation
//   directement, à deux cents mesures par seconde, sans avoir besoin de la
//   moindre texture, et sans se laisser tromper par quelqu'un qui traverse le
//   champ. Sur téléphone, mesurer vaut mieux que deviner.
//
// Ce que ce module apporte, et ce qu'il n'apporte pas :
//   - il donne la ROTATION, et elle est excellente ;
//   - il ne donne PAS la translation. L'accéléromètre mesure une accélération,
//     dont il faudrait intégrer deux fois le signal pour obtenir une position :
//     le moindre biais devient alors des mètres d'erreur en quelques secondes.
//     Marcher restera donc non suivi tant qu'il n'y aura pas de SLAM.
//   - il donne en revanche la VERTICALE (la pesanteur mesurée à l'arrêt), qui
//     est un cadeau : elle donne gratuitement la normale du sol, dont la
//     détection de plans aura besoin.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_XR_NKARIMU_H__
#define __NKENTSEU_XR_NKARIMU_H__

#include "NKXR/NkXrPose.h"

namespace nkentseu {
	namespace xr {

		/**
		 * @struct NkArImuSample
		 * @brief Ce que rend la centrale inertielle à chaque lecture : l'incrément de rotation et la direction de la
		 * pesanteur, dans le repère de l'appareil.
		 * @ingroup NKXR
		 */
		struct NkArImuSample {
				bool valid = false;

				/// Rotation accumulée depuis la dernière lecture, dans le repère de
				/// l'appareil. C'est un INCRÉMENT : l'appelant le compose, il ne le
				/// remplace pas.
				NkQuatf deltaRotation{};

				/// Direction de la pesanteur dans le repère de l'appareil, normalisée.
				/// Utile telle quelle : elle dit où est le bas, donc l'inclinaison
				/// réelle de l'appareil, sans aucune image.
				NkVec3f gravity{0.f, -1.f, 0.f};
				bool hasGravity = false;
				uint32 samples = 0; ///< Mesures consommées depuis le dernier appel.
		};

		// ── La centrale inertielle ───────────────────────────────────────────
		// Implémentée sur Android (ASensorManager) ; ailleurs, elle rend
		// poliment « pas disponible » — une application peut donc l'appeler
		// partout sans se garder elle-même.
		/**
		 * @class NkArImu
		 * @brief La centrale inertielle : la rotation de l'appareil mesurée par ses capteurs (gyroscope,
		 * accéléromètre), pas par l'image. Sur Android seulement (ASensorManager) ; ailleurs elle rend « pas disponible
		 * ». Ne donne PAS la translation.
		 * @note Le détail : Docs/reference/fr/NKXR/NkArImu.md
		 * @ingroup NKXR
		 */
		class NkArImu {
			public:
				/**
				 * @fn Initialize
				 * @brief Ouvre les capteurs (gyroscope, accéléromètre) et leur file d'événements sur le fil appelant.
				 * @return false hors d'Android, ou si l'appareil n'a ni gyroscope ni accéléromètre, ou si la file est
				 * refusée (journalisé).
				 */
				bool Initialize();

				/**
				 * @fn Shutdown
				 * @brief Ferme les capteurs et la file ; la centrale n'est plus disponible.
				 */
				void Shutdown();

				/**
				 * @fn IsAvailable
				 * @brief Dit si la centrale a été ouverte avec succès.
				 * @return true après un Initialize réussi et avant Shutdown.
				 */
				bool IsAvailable() const {
					return mAvailable;
				}

				/**
				 * @fn Poll
				 * @brief Consomme les mesures arrivées depuis l'appel précédent et rend
				 * la rotation cumulée sur cet intervalle. À appeler une fois par
				 * image : les mesures arrivent beaucoup plus vite que les images,
				 * et les cumuler ici évite d'en perdre.
				 * @return Les mesures cumulées ; valid = false si la centrale n'est pas disponible ou si aucune mesure
				 * n'est arrivée.
				 */
				NkArImuSample Poll();

			private:
				void *mManager = nullptr;
				void *mQueue = nullptr;
				const void *mGyro = nullptr;
				const void *mAccel = nullptr;
				int64 mLastTimestamp = 0;
				bool mAvailable = false;
		};

	} // namespace xr
} // namespace nkentseu

#endif // __NKENTSEU_XR_NKARIMU_H__
