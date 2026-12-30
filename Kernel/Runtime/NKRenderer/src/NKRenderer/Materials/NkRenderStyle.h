/**
 * @file NkRenderStyle.h
 * @brief Les styles de rendu nommés par usage (réaliste, cartoon, stylisé) sur le même système de matériaux,
 *        de lumières et d'ombres.
 * @details Demande de Rodolf (14/10/2026) : un rendu « prêt, calé et fonctionnel », qui
 *          serve au réaliste, au cartoon ou stylisé, pour des jeux ou des films précis.
 *          Pas un second moteur : les trois styles emploient le MÊME système de
 *          matériaux (PBR, Skin, Cloth, Toon), les mêmes lumières et les mêmes ombres.
 *          Un style décide seulement :
 *            - quel modèle de matière sert chaque MATIÈRE (plastique, métal, peau, tissu) ;
 *            - ses réglages (rampe cel, contour, reflet, diffusion) ;
 *            - quelques réglages d'image (saturation, bloom, SSAO).
 *
 *            NK_RenderStyle_Realiste : matières physiques (étude des livres, T3/T5/T44...).
 *            NK_RenderStyle_Cartoon  : cel à deux tons, ombre teintée, contour noir, reflet net.
 *            NK_RenderStyle_Rihen    : « anatomies stylisées, matières réalistes » -- les
 *                                matières du réaliste, une silhouette dessinée (contour
 *                                fin de la teinte de l'objet) et une image un peu plus
 *                                saturée.
 *
 *          Usage :
 *              NkApplyRenderStyle(cfg.postProcess, style);                 // à l'init
 *              NkStyledMaterial m = NkCreateStyledMaterial(mats, style, {NK_ProcMaterial_Skin, {0.8f, 0.6f, 0.5f}});
 *              m.ApplyTo(drawCall);                                        // matière + paramètres d'objet
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKRENDERSTYLE_H__
#define __NKENTSEU_NKRENDERER_NKRENDERSTYLE_H__

#include "NKRenderer/Core/NkRendererConfig.h"
#include "NKRenderer/Core/NkRendererTypes.h"

namespace nkentseu {
	namespace renderer {

		class NkMaterialSystem;
		class NkMaterialInstance;

		/// @brief Le style de rendu d'un matériau.
		enum class NkRenderStyle : uint8 {
			NK_RenderStyle_Realiste = 0, ///< Rendu réaliste.
			NK_RenderStyle_Cartoon = 1, ///< Rendu dessin animé.
			NK_RenderStyle_Rihen = 2, ///< Style Rihen.
		};

		/// @brief Les matières toutes faites.
		enum class NkProcMaterial : uint8 {
			NK_ProcMaterial_Plastic = 0, ///< Plastique.
			NK_ProcMaterial_Metal = 1, ///< Métal.
			NK_ProcMaterial_Skin = 2, ///< Peau.
			NK_ProcMaterial_Fabric = 3, ///< Tissu.
		};

		// Ce que l'appelant décrit : la matière et sa couleur. La rugosité < 0
		// prend celle de la matière (plastique 0,45 ; métal 0,3 ; peau 0,5 ;
		// tissu 0,75).
		/// @brief La demande d'un matériau stylé : matière, couleur et rugosité.
		struct NkStyledMaterialDesc {
				NkProcMaterial matiere = NkProcMaterial::NK_ProcMaterial_Plastic; ///< La matière.
				NkVec3f color = {0.8f, 0.8f, 0.8f}; ///< La couleur.
				float32 rugosite = -1.f; ///< Rugosité (-1 : celle de la matière).
		};

		/// @brief Ce que le style rend : l'instance de matériau ET les paramètres
		/// d'OBJET que le nuanceur lit dans le bloc objet (rugosité, métal,
		/// diffusion : NkDrawCall3D, pas l'instance -- cf. NkRender3D, bloc objet
		/// statique). ApplyTo pose les deux sur un appel de dessin.
		struct NkStyledMaterial {
				NkMaterialInstance *instance = nullptr; ///< L'instance de matériau.
				NkVec3f tint = {1.f, 1.f, 1.f}; ///< Teinte appliquée.
				float32 metallic = 0.f; ///< Métallicité.
				float32 roughness = 0.5f; ///< Rugosité.
				float32 subsurface = 0.f; ///< Force de la diffusion sous la surface.
				NkVec3f subsurfaceColor = {1.f, 1.f, 1.f}; ///< Couleur de la diffusion sous la surface.

				/// @brief Applique le matériau à une commande de dessin.
				/// @param dc La commande à remplir.
				void ApplyTo(NkDrawCall3D &dc) const;
		};

		/// @brief Le nom d'un style.
		/// @param s Le style.
		/// @return Le nom affichable.
		const char *NkRenderStyleName(NkRenderStyle s);

		/// @brief Réglages d'image du style. Les champs lus à chaque image (saturation)
		/// valent aussi à chaud (NkPostProcessStack::GetConfig()) ; bloom et SSAO
		/// ne valent qu'à l'initialisation.
		void NkApplyRenderStyle(NkPostConfig &pp, NkRenderStyle s);

		/// @brief Crée l'instance de matériau du style pour cette matière. nullptr si
		/// le système de matériaux est absent.
		NkStyledMaterial NkCreateStyledMaterial(NkMaterialSystem *mats, NkRenderStyle s, const NkStyledMaterialDesc &d);

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKRENDERSTYLE_H__
