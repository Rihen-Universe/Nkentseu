/**
 * @file NkGrid3D.h
 * @brief Une grille de sol 3D prévue pour un seul quadrilatère plein écran : le nuanceur devait retrouver le
 *        plan y = 0 par les matrices inverses et y dessiner lignes majeures, mineures et axes, avec un fondu.
 * @note Défauts connus : elle prend les nuanceurs de lignes de NkGrid3DShaders.h (attributs de sommets et
 *       u_mvp), pas un nuanceur de grille, donc elle n'affiche pas de grille ; et le pipeline déclare
 *       132 octets de constantes poussées alors que Draw en pousse 240. GLSL OpenGL seulement.
 * @ingroup RHIModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRHI_NKGRID3D_H__
#define __NKENTSEU_NKRHI_NKGRID3D_H__
#include "NKRHI/Core/NkIDevice.h"
#include "NKRHI/Commands/NkICommandBuffer.h"
#include "NKMath/NkColor.h"
#include "NKMath/NKMath.h"

namespace nkentseu {

	/**
	 * @struct NkGrid3DConfig
	 * @brief Les réglages de la grille : pas en unités du monde, subdivisions, étendue, fondu, épaisseurs des
	 *        lignes et couleurs (RGBA de 0 à 255).
	 */
	struct NkGrid3DConfig {
			float baseUnit = 1.0f; ///< taille d'une case principale, en unités du monde
			int subDivisions = 4; ///< nombre de subdivisions d'une case principale
			float extent = 50.0f; ///< étendue de la grille, en unités du monde
			bool infinite = true; ///< vrai : grille sans bord
			float fadeStart = 30.0f; ///< distance où le fondu commence
			float fadeEnd = 80.0f; ///< distance où la grille a disparu
			float lineWidthMajor = 0.02f; ///< épaisseur des lignes principales
			float lineWidthMinor = 0.008f; ///< épaisseur des lignes secondaires
			bool showAxes = true; ///< vrai : dessine les axes X et Z
			bool showSolidFloor = false; ///< vrai : dessine un sol plein sous la grille

			math::NkColor majorColor = {55, 60, 75, 200}; ///< couleur des lignes principales
			math::NkColor minorColor = {40, 45, 55, 120}; ///< couleur des lignes secondaires
			math::NkColor axisXColor = {220, 60, 60, 220}; ///< couleur de l'axe X
			math::NkColor axisZColor = {60, 120, 220, 220}; ///< couleur de l'axe Z
			math::NkColor solidColor = {25, 28, 35, 100}; ///< couleur du sol plein
	};

	/**
	 * @class NkGrid3D
	 * @brief La grille de sol : elle possède son nuanceur, son pipeline et un jeu de descripteurs (un
	 *        échantillonneur factice) ; le destructeur appelle Shutdown.
	 * @note Sur le fil du périphérique.
	 */
	class NkGrid3D {
		public:
			/// @brief Construit la grille.
			NkGrid3D();
			/// @brief Libère la grille.
			~NkGrid3D();

			/**
			 * @fn Init
			 * @brief Crée le nuanceur, le pipeline (bande de triangles, sans profondeur, mélange alpha) et le jeu
			 *        de descripteurs.
			 * @param device Le périphérique ; il doit survivre à la grille.
			 * @param renderPass La passe dans laquelle Draw sera appelé.
			 * @return Vrai si tout est créé ; faux si le périphérique est absent ou invalide, ou si une création
			 *         échoue (ce qui a été créé se rend à Shutdown).
			 */
			bool Init(NkIDevice *device, NkRenderPassHandle renderPass);
			/**
			 * @fn Shutdown
			 * @brief Détruit les objets GPU de la grille ; sans effet si elle n'est pas initialisée.
			 */
			void Shutdown();

			/**
			 * @fn IsValid
			 * @brief Dit si Init a réussi.
			 * @return Vrai si la grille peut se tracer.
			 */
			bool IsValid() const {
				return mInitialized;
			}

			/**
			 * @fn SetConfig
			 * @brief Remplace les réglages ; pris en compte au prochain Draw.
			 * @param cfg Les nouveaux réglages, copiés.
			 */
			void SetConfig(const NkGrid3DConfig &cfg) {
				mConfig = cfg;
			}

			/**
			 * @fn GetConfig
			 * @brief Les réglages actuels.
			 * @return Une référence valable tant que la grille vit.
			 */
			const NkGrid3DConfig &GetConfig() const {
				return mConfig;
			}

			/**
			 * @fn Draw
			 * @brief Enregistre le tracé de la grille (4 sommets sans tampon) dans un tampon de commandes ouvert
			 *        dans la passe donnée à Init.
			 * @param cmd Le tampon de commandes ; nul, ou grille non initialisée : rien.
			 * @param viewMatrix La matrice de vue de la caméra.
			 * @param projMatrix La matrice de projection.
			 * @param width La largeur de la cible en pixels ; inutilisée aujourd'hui.
			 * @param height La hauteur de la cible en pixels ; inutilisée aujourd'hui.
			 */
			void Draw(NkICommandBuffer *cmd, const math::NkMat4 &viewMatrix, const math::NkMat4 &projMatrix,
					  uint32 width, uint32 height);

		private:
			bool CreatePipeline(NkRenderPassHandle renderPass);
			void UpdatePushConstants(NkICommandBuffer *cmd, const math::NkMat4 &invView, const math::NkMat4 &invProj);

			NkIDevice *mDevice = nullptr;
			bool mInitialized = false;
			NkGrid3DConfig mConfig;

			NkPipelineHandle mPipeline;
			NkShaderHandle mShader; // shader combiné (vert+frag)
			NkDescSetHandle mDescriptorSetLayout;
			NkDescSetHandle mDescriptorSet; // set réutilisable (sans texture)
			NkSamplerHandle mDummySampler;	// inutilisé mais requis
	};
} // namespace nkentseu

#endif // __NKENTSEU_NKRHI_NKGRID3D_H__
