/**
 * @file NkSculptPipelines.h
 * @brief Le registre des pipelines de calcul du sculpt pixol, compilés et gardés par NkComputeContext.
 * @details NKRenderer v5.0  (Tools/PixolSculpt/)
 *
 *          Registre des pipelines compute du sculpt pixol. S'appuie sur NkComputeContext
 *          (GetOrCompileGLSL) : les kernels GLSL embarques sont compiles + caches par le
 *          contexte.
 *
 *          ⚠️ OU VIT LE KERNEL QUI TOURNE VRAIMENT. Pas dans shaders/ : le chemin
 *             actif compile la chaine GLSL ECRITE EN DUR dans NkSculptPipelines.cpp. Les
 *             14 fichiers de shaders/ (6 dialectes) ne sont lus par PERSONNE aujourd'hui
 *             -- ils sont une reference, pas une source. Modifier un .glsl du dossier
 *             sans toucher le .cpp ne change donc RIEN a l'execution : c'est le genre de
 *             correctif qui ne deplace aucune mesure, et qui passe pour un placebo.
 *
 *          ⚠️ NkSL n'est pas utilise pour le chemin actif -- parce que GetOrCompileGLSL
 *             prend du GLSL, et NON parce que NkSL serait non fonctionnel : il l'est sur
 *             5 dorsaux sur 6 depuis 06/2026. Ce qui manque est son branchement dans le
 *             LOADER du renderer. (Precision du 19/09/2026 : la formulation d'avant se
 *             lisait comme un verdict sur le langage.)
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKSCULPTPIPELINES_H__
#define __NKENTSEU_NKRENDERER_NKSCULPTPIPELINES_H__
#include "NKRHI/Core/NkTypes.h"
#include "NKRenderer/Tools/PixolSculpt/NkSculptTypes.h"

namespace nkentseu {

	class NkComputeContext; // NKRHI/Core/NkComputeContext.h

	namespace renderer {

		/// @brief Les programmes de calcul de la sculpture par pixol.
		class NkSculptPipelines {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkSculptPipelines() noexcept = default;
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				~NkSculptPipelines() noexcept = default;

				/// @brief Crée les programmes de calcul.
				/// @param ctx Le contexte de calcul, gardé par l'appelant.
				/// @return Faux si la création échoue.
				bool Init(NkComputeContext *ctx) noexcept;
				/// @brief Libère les programmes de calcul.
				void Shutdown() noexcept;

				/// @brief Dit si les programmes sont prêts.
				/// @return Vrai après une initialisation réussie.
				[[nodiscard]] bool IsValid() const noexcept {
					return mCtx != nullptr;
				}

				/// @brief Un seul kernel de brosse (mode via push-constant).
				[[nodiscard]] NkPipelineHandle Brush() noexcept;
				/// @brief Composite pixol -> G-buffer.
				[[nodiscard]] NkPipelineHandle Resolve() noexcept;

			private:
				NkComputeContext *mCtx = nullptr;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKSCULPTPIPELINES_H__
