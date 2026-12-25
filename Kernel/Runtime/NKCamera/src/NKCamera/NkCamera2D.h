// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkCamera2D.h : la caméra 2D minimale que NkCameraSystem pilote par l'orientation de l'appareil.

/**
 * @file NkCamera2D.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief NkCamera2D : une position et une rotation, sans dorsal graphique, écrites par
 *        NkCameraSystem::UpdateVirtualCamera.
 * @defgroup CameraVirtual Caméra virtuelle
 * @ingroup NKCamera
 */

#pragma once

namespace nkentseu {

	/**
	 * @class NkCamera2D
	 * @brief Une caméra 2D réduite à une position et une rotation, que NkCameraSystem::UpdateVirtualCamera déplace ou tourne.
	 * @ingroup CameraVirtual
	 */
	class NkCamera2D {
		public:
			/**
			 * @fn SetPosition
			 * @brief Place la caméra.
			 * @param x l'abscisse
			 * @param y l'ordonnée
			 */
			void SetPosition(float x, float y) {
				mX = x;
				mY = y;
			}

			/**
			 * @fn SetRotation
			 * @brief Tourne la caméra.
			 * @param degrees la rotation, en degrés
			 */
			void SetRotation(float degrees) {
				mRotationDeg = degrees;
			}

			/**
			 * @fn GetX
			 * @brief L'abscisse de la caméra.
			 * @return l'abscisse
			 */
			float GetX() const {
				return mX;
			}

			/**
			 * @fn GetY
			 * @brief L'ordonnée de la caméra.
			 * @return l'ordonnée
			 */
			float GetY() const {
				return mY;
			}

			/**
			 * @fn GetRotation
			 * @brief La rotation de la caméra.
			 * @return la rotation, en degrés
			 */
			float GetRotation() const {
				return mRotationDeg;
			}

		private:
			float mX = 0.f; ///< abscisse
			float mY = 0.f; ///< ordonnée
			float mRotationDeg = 0.f; ///< rotation, en degrés
	};

} // namespace nkentseu
