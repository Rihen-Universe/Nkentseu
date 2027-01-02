/**
 * @file NkRender3DInternal.h
 * @brief NkRender3D : ce que ses unités de compilation partagent (taille du bloc caméra, liaisons des reflets, miroir).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once


#include "NkRender3D.h"
#include "../Shadow/NkShadowSystem.h"
#include "../Shadow/NkVirtualShadowMaps.h"
#include "../Environment/NkEnvironmentSystem.h"
#include "../VoxelAO/NkVoxelAOSystem.h"
#include "NKRenderer/Shader/NkShaderLibrary.h"
#include "NKRenderer/Core/NkResources.h"
#include "NKRenderer/Core/NkRendererConfig.h" // NkUnits() pour triplanar
#include "NKRenderer/Core/NkLightLaw.h"		  // ce qu'une lampe envoie : la meme loi que le rebond
#include "NKRenderer/Materials/NkMaterialCollection.h"
#include "NKRenderer/Materials/NkMatcapLibrary.h"
#include "NKFileSystem/NkFile.h" // tables LTC (Resources/NKRenderer/LUT)
#include "NKRenderer/Core/NkRendererResourcePath.h"
#include "NkDepthSort.h"							   // (sim-cabine, 12/11) le tri stable des dessins
#include "NKRenderer/Tools/PostProcess/NkTAAVersion.h" // (18/11/2026) NkMotionLikeGeometryGL (NK_MOTION_GL_FLIP)
#include "NKRenderer/Tools/PostProcess/NkRenderFilm.h" // (19/11/2026) la gigue des sous-images du mode film
#include "NKRenderer/Tools/PostProcess/NkReadReal.h"   // (23/12/2026) NK_DEFLIGHT_NDCY, sans atof
#include "NKPlatform/NkEnv.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h" // les compteurs de la passe miroir, sur la sortie
#include "NKLogger/NkLog.h"
#include <cstring>
#include <algorithm>

namespace nkentseu {
	namespace renderer {

		/// @brief Taille du bloc CAMERA reellement ecrit par UploadUBOs (PBRCamUBO), et
		/// donc taille a allouer. A NE PAS confondre avec sizeof(NkCameraUBO), qui
		/// est une AUTRE disposition (528 octets, avec invView/invProj separes) que
		/// ce chemin n'utilise pas. Allouer d'apres elle tronquait silencieusement
		/// la fin du bloc.
		/// Un static_assert dans UploadUBOs verifie l'accord : agrandir PBRCamUBO
		/// sans toucher a cette constante casse la COMPILATION, au lieu de perdre
		/// les derniers champs sans un mot.
		/// 864 depuis l'ajout du BROUILLARD AU SOL (un vec4 en fin de bloc) :
		/// 848 auparavant. Le static_assert d'UploadUBOs verifie l'accord.
		/// (09/11/2026) 896 : les BORNES DE LA GRILLE VOXEL (deux vec4 en fin de bloc).
		/// (20/11/2026) 1024 : les REFLETS DANS L'ECRAN (une mat4 et deux vec4 en fin de bloc ; NkSsr.glsli).
		/// static constexpr uint32 kPBRCamUBOSize = 1024; // (avant : sans giFlags)
		static constexpr uint32 kPBRCamUBOSize =
			1120; // (10/11/2026) + probeMin, probeMax ; (20/11) + ssr ; (08/12) + giFlags ; (02/01/2027) + la pluie, 80

		/// @brief Dit si les réflexions en espace écran sont branchées sur le jeu de liaisons global.
		/// @param api L'interface graphique du périphérique.
		/// @param requested Vrai si les réflexions sont demandées.
		/// @return Vrai si le branchement doit se faire avec cette interface.
		bool NkSsrGlobalBindings(::nkentseu::NkGraphicsApi api, bool requested);
		/// @brief Boîte englobante d'une boîte vue dans un miroir.
		/// @param miroir La matrice de réflexion.
		/// @param b La boîte d'origine.
		/// @return La boîte alignée sur les axes qui englobe l'image réfléchie.
		NkAABB AABBInMirror(const NkMat4f &miroir, const NkAABB &b);
		/// @brief Dit si le rendu en miroir doit désactiver l'élimination des faces arrière.
		/// @return Vrai si l'élimination est désactivée.
		bool MirrorWithoutCull();
		extern uint32 sDrawMirror;
		extern uint32 sMiroirEcartes;
	} // namespace renderer
} // namespace nkentseu
