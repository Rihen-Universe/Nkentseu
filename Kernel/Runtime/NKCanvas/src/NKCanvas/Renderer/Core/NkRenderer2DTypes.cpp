/**
 * @file NkRenderer2DTypes.cpp
 * @brief Matrix math for 2D renderer
 *        Orthographic projection (Y-down, maps to NDC [-1,+1])
 *        Column-major storage compatible with GLSL, HLSL (transposed at upload), MSL
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NkRenderer2DTypes.h"
#include <cmath>

namespace nkentseu {
	namespace renderer {

		// ── Helper: build a column-major 4x4 identity ────────────────────────────────
		static void MatIdentity(float32 m[16]) {
			m[0] = 1;
			m[1] = 0;
			m[2] = 0;
			m[3] = 0;
			m[4] = 0;
			m[5] = 1;
			m[6] = 0;
			m[7] = 0;
			m[8] = 0;
			m[9] = 0;
			m[10] = 1;
			m[11] = 0;
			m[12] = 0;
			m[13] = 0;
			m[14] = 0;
			m[15] = 1;
		}

		// =============================================================================
		// NkTransform2D::ToMatrix4
		// Produces a column-major TRS matrix:
		//   T(position) * R(rotation) * S(scale) * T(-origin)
		// =============================================================================
		void NkTransform2D::ToMatrix4(float32 m[16]) const {
			const float32 cos_r = cosf(rotation);
			const float32 sin_r = sinf(rotation);

			// Combined TRS (translate after rotate+scale to bake origin pivot)
			// Column-major layout: m[col*4 + row]
			m[0] = cos_r * scale.x;
			m[1] = sin_r * scale.x;
			m[2] = 0.f;
			m[3] = 0.f;

			m[4] = -sin_r * scale.y;
			m[5] = cos_r * scale.y;
			m[6] = 0.f;
			m[7] = 0.f;

			m[8] = 0.f;
			m[9] = 0.f;
			m[10] = 1.f;
			m[11] = 0.f;

			// Translation: position - R*S*origin
			m[12] = position.x - m[0] * origin.x - m[4] * origin.y;
			m[13] = position.y - m[1] * origin.x - m[5] * origin.y;
			m[14] = 0.f;
			m[15] = 1.f;
		}

		// =============================================================================
		// NkView2D::ToProjectionMatrix
		// Projection orthographique 2D :
		//   gauche = center.x - size.x/2
		//   droite = center.x + size.x/2
		//   haut   = center.y - size.y/2   (Y vers le bas : haut < bas dans le monde)
		//   bas    = center.y + size.y/2
		//
		// Envoie vers le repère normalisé [-1,+1] x [-1,+1] x [0,1] (convention DirectX).
		// Les dorsaux OpenGL doivent inverser l'échelle Y ou retourner dans le nuanceur.
		// On garde ici la convention DirectX et le retournement OpenGL se fait dans le nuanceur du dorsal
		// en passant la même matrice (le nuanceur de sommets peut poser
		// y = -y, ou l'on produit un repère à Y vers le bas
		// et on l'accepte : OpenGL affiche quand même juste puisqu'on
		// retourne la coordonnée V des textures).
		//
		// Sortie rangée par colonnes (compatible avec glUniformMatrix4fv et transpose=GL_FALSE,
		// et avec un cbuffer HLSL envoyé tel quel ; HLSL lisant par lignes,
		// les dorsaux DirectX transposent à l'envoi).
		// =============================================================================
		void NkView2D::ToProjectionMatrix(float32 m[16]) const {
			// Applique la rotation à la vue.
			const float32 cos_r = cosf(rotation);
			const float32 sin_r = sinf(rotation);

			const float32 half_w = size.x * 0.5f;
			const float32 half_h = size.y * 0.5f;

			// Sans rotation : projection orthographique directe.
			// Avec rotation : rotation 2D appliquée aux axes de la projection.
			const float32 a = 2.f / size.x;
			const float32 b = -2.f / size.y; // Y-down (positive Y goes down in screen space)
			const float32 c = -center.x * a;
			const float32 d = -center.y * b;

			// Rotation appliquée à la base orthographique :
			m[0] = a * cos_r;
			m[1] = a * sin_r;
			m[2] = 0.f;
			m[3] = 0.f;

			m[4] = b * (-sin_r);
			m[5] = b * cos_r;
			m[6] = 0.f;
			m[7] = 0.f;

			m[8] = 0.f;
			m[9] = 0.f;
			m[10] = 1.f;
			m[11] = 0.f;

			m[12] = c * cos_r + d * (-sin_r);
			m[13] = c * sin_r + d * cos_r;
			m[14] = 0.f;
			m[15] = 1.f;
		}

	} // namespace renderer
} // namespace nkentseu