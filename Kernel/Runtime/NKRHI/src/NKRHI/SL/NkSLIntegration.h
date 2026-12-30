// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRHI_NKSLINTEGRATION_H__
#define __NKENTSEU_NKRHI_NKSLINTEGRATION_H__
// =============================================================================
// NkSLIntegration.h : v4.0
//
// CORRECTIONS :
//   - GetCompiler() : singleton protégé par std::call_once (thread-safe)
//   - ApiToTarget() : distingue DX11 vs DX12, Vulkan GLSL vs SPIR-V
//
// NOUVEAUTÉS :
//   - ApiToGLSLVulkanTarget() : retourne NK_SLTarget_GLSL_Vulkan pour Vulkan
//   - ApiToHLSLTarget()       : retourne NK_SLTarget_HLSL_DX11 ou NK_SLTarget_HLSL_DX12 selon l'API
// =============================================================================
/**
 * @file NkSLIntegration.h
 * @brief Le pont entre le langage NkSL et NkIDevice : un compilateur partagé, le choix de la cible selon l'API, la
 *        création de nuanceurs depuis un texte ou un fichier .nksl.
 * @note Défaut connu (NkSLIntegration.cpp) : CreateShaderWithReflection et BuildShaderDescWithReflection rangent
 *       dans NkShaderStageDesc le pointeur du texte compilé d'une variable locale à la boucle ; ce texte est libéré
 *       avant CreateShader (ou avant le retour) : pointeur pendant. Le .cpp utilise aussi std::call_once.
 * @ingroup RHIModule
 */
#include "NKSL/NKSL.h"
#include "NKRHI/Core/NkIDevice.h"

namespace nkentseu {
	namespace nksl {

		// =============================================================================
		// Singleton du compilateur NkSL (thread-safe via std::call_once)
		// =============================================================================
		/**
		 * @fn GetCompiler
		 * @brief Le compilateur NkSL partagé, créé au premier appel (sans cache disque).
		 * @return Une référence vers le compilateur.
		 * @note La première création est protégée entre fils ; après ShutdownCompiler, la référence rendue est
		 *       invalide (le compilateur n'est pas recréé) : appeler InitCompiler avant.
		 */
		NkSLCompiler &GetCompiler();
		/**
		 * @fn InitCompiler
		 * @brief (Re)crée le compilateur partagé avec un dossier de cache ; l'ancien est vidé sur disque puis détruit.
		 * @param cacheDir Le dossier du cache ; vide : pas de cache.
		 * @note À appeler une fois au démarrage, depuis un seul fil.
		 */
		void InitCompiler(const NkString &cacheDir = "");
		/**
		 * @fn ShutdownCompiler
		 * @brief Vide le cache du compilateur partagé sur disque, puis le détruit.
		 */
		void ShutdownCompiler();

		// =============================================================================
		// Conversion NkGraphicsApi → NkSLTarget
		//
		// ApiToTarget() : comportement par défaut (SPIR-V pour Vulkan, HLSL SM5 pour DX)
		//   NK_GraphicsApi_OpenGL    → NK_SLTarget_GLSL
		//   NK_GraphicsApi_Vulkan    → NK_SLTarget_SPIRV     (SPIR-V binaire : chemin recommandé)
		//   NK_GraphicsApi_DX11 → NK_SLTarget_HLSL_DX11 (SM5, fxc)
		//   NK_GraphicsApi_DX12 → NK_SLTarget_HLSL_DX12 (SM6, dxc)
		//   NK_GraphicsApi_Metal     → NK_SLTarget_MSL        (SPIRV-Cross auto si dispo)
		//   NK_GraphicsApi_Software  → NK_SLTarget_Cplusplus
		//
		// ApiToGLSLTarget() : retourne toujours du GLSL texte (pas de SPIR-V)
		//   NK_GraphicsApi_Vulkan    → NK_SLTarget_GLSL_Vulkan (GLSL 4.50 avec set/binding Vulkan)
		//   NK_GraphicsApi_OpenGL    → NK_SLTarget_GLSL
		//
		// ApiToHLSLTarget() : retourne le HLSL approprié selon la version DX
		//   NK_GraphicsApi_DX12 → NK_SLTarget_HLSL_DX12
		//   NK_GraphicsApi_DX11 → NK_SLTarget_HLSL_DX11
		// =============================================================================
		/**
		 * @fn ApiToTarget
		 * @brief La cible NkSL par défaut d'une API graphique.
		 * @param api L'API.
		 * @return GLSL (OpenGL), SPIR-V (Vulkan), HLSL DX11 ou DX12, MSL (Metal), C++ (logiciel) ; GLSL sinon.
		 */
		inline NkSLTarget ApiToTarget(NkGraphicsApi api) {
			switch (api) {
				case NkGraphicsApi::NK_GraphicsApi_OpenGL:
					return NkSLTarget::NK_SLTarget_GLSL;
				case NkGraphicsApi::NK_GraphicsApi_Vulkan:
					return NkSLTarget::NK_SLTarget_SPIRV;
				case NkGraphicsApi::NK_GraphicsApi_DX11:
					return NkSLTarget::NK_SLTarget_HLSL_DX11;
				case NkGraphicsApi::NK_GraphicsApi_DX12:
					return NkSLTarget::NK_SLTarget_HLSL_DX12;
				case NkGraphicsApi::NK_GraphicsApi_Metal:
					return NkSLTarget::NK_SLTarget_MSL;
				case NkGraphicsApi::NK_GraphicsApi_Software:
					return NkSLTarget::NK_SLTarget_Cplusplus;
				default:
					return NkSLTarget::NK_SLTarget_GLSL;
			}
		}

		// Retourne du GLSL texte (jamais SPIR-V binaire)
		/**
		 * @fn ApiToGLSLTarget
		 * @brief La cible GLSL texte d'une API (jamais de SPIR-V binaire).
		 * @param api L'API.
		 * @return NK_GLSL_VULKAN pour Vulkan (GLSL 4.50 avec set et binding), NK_GLSL sinon.
		 */
		inline NkSLTarget ApiToGLSLTarget(NkGraphicsApi api) {
			switch (api) {
				case NkGraphicsApi::NK_GraphicsApi_Vulkan:
					return NkSLTarget::NK_SLTarget_GLSL_Vulkan;
				default:
					return NkSLTarget::NK_SLTarget_GLSL;
			}
		}

		// Retourne le HLSL approprié selon la version DX
		/**
		 * @fn ApiToHLSLTarget
		 * @brief La cible HLSL d'une API.
		 * @param api L'API.
		 * @return NK_HLSL_DX12 pour DirectX 12, NK_HLSL_DX11 pour toute autre API.
		 */
		inline NkSLTarget ApiToHLSLTarget(NkGraphicsApi api) {
			if (api == NkGraphicsApi::NK_GraphicsApi_DX12)
				return NkSLTarget::NK_SLTarget_HLSL_DX12;
			return NkSLTarget::NK_SLTarget_HLSL_DX11;
		}

		// =============================================================================
		// Créer un shader depuis source NkSL
		// =============================================================================
		/**
		 * @fn CreateShaderFromSource
		 * @brief Compile un texte NkSL pour l'API du périphérique et crée le nuanceur.
		 * @param device Le périphérique (nul : poignée nulle).
		 * @param source Le texte NkSL.
		 * @param stages Les étages à compiler (sommets, fragments, calcul).
		 * @param name Le nom, pour les messages et le cache.
		 * @param opts Les options de compilation (dont le point d'entrée).
		 * @return La poignée du nuanceur, nulle en cas d'échec (erreurs journalisées).
		 */
		NkShaderHandle CreateShaderFromSource(NkIDevice *device, const NkString &source,
											  const NkVector<NkSLStage> &stages, const NkString &name = "shader",
											  const NkSLCompileOptions &opts = {});

		/**
		 * @struct NkShaderWithReflection
		 * @brief Un nuanceur créé, la réflexion de son premier étage, et la réussite.
		 */
		struct NkShaderWithReflection {
				NkShaderHandle handle; ///< poignée du nuanceur créé ; invalide en cas d'échec
				NkSLReflection reflection; ///< réflexion du nuanceur compilé
				bool success = false; ///< vrai si la compilation et la création ont réussi
		};

		/**
		 * @fn CreateShaderWithReflection
		 * @brief Comme CreateShaderFromSource, en rendant aussi la réflexion du premier étage.
		 * @param device Le périphérique (nul : échec).
		 * @param source Le texte NkSL.
		 * @param stages Les étages à compiler ; le premier échec arrête tout.
		 * @param name Le nom, pour les messages et le cache.
		 * @param opts Les options de compilation.
		 * @return La poignée, la réflexion et `success` (faux si une compilation ou la création échoue).
		 * @note Sous Vulkan, le binaire n'est copié que si le résultat EST du SPIR-V. Voir la note du fichier
		 *       (pointeur pendant).
		 */
		NkShaderWithReflection CreateShaderWithReflection(NkIDevice *device, const NkString &source,
														const NkVector<NkSLStage> &stages,
														const NkString &name = "shader",
														const NkSLCompileOptions &opts = {});

		// =============================================================================
		// Créer depuis un fichier .nksl
		// =============================================================================
		/**
		 * @fn CreateShaderFromFile
		 * @brief Lit un fichier .nksl (par NKFileSystem) puis appelle CreateShaderFromSource.
		 * @param device Le périphérique.
		 * @param filePath Le chemin du fichier, qui sert aussi de nom.
		 * @param stages Les étages à compiler.
		 * @param opts Les options de compilation.
		 * @return La poignée, nulle si le fichier est absent ou vide, ou si la compilation échoue.
		 */
		NkShaderHandle CreateShaderFromFile(NkIDevice *device, const NkString &filePath,
											const NkVector<NkSLStage> &stages, const NkSLCompileOptions &opts = {});

		/**
		 * @fn CreateShaderFromFileWithReflection
		 * @brief Lit un fichier .nksl puis appelle CreateShaderWithReflection.
		 * @param device Le périphérique.
		 * @param filePath Le chemin du fichier, qui sert aussi de nom.
		 * @param stages Les étages à compiler.
		 * @param opts Les options de compilation.
		 * @return Le résultat ; `success` faux si le fichier est absent ou vide.
		 */
		NkShaderWithReflection CreateShaderFromFileWithReflection(NkIDevice *device, const NkString &filePath,
																const NkVector<NkSLStage> &stages,
																const NkSLCompileOptions &opts = {});

		// =============================================================================
		// Reflection seule
		// =============================================================================
		/**
		 * @fn GetReflection
		 * @brief La réflexion d'un étage, sans rien compiler pour une API.
		 * @param source Le texte NkSL.
		 * @param stage L'étage.
		 * @param filename Le nom, pour les messages.
		 * @return Les entrées, sorties et ressources trouvées.
		 */
		NkSLReflection GetReflection(const NkString &source, NkSLStage stage, const NkString &filename = "shader");

		// =============================================================================
		// NkShaderDesc
		// =============================================================================
		/**
		 * @fn BuildShaderDesc
		 * @brief Remplit une NkShaderDesc pour une API, sans créer de nuanceur.
		 * @param api L'API visée.
		 * @param source Le texte NkSL.
		 * @param stages Les étages à compiler.
		 * @param outDesc Reçoit un étage par compilation réussie.
		 * @param name Le nom, pour les messages et le cache.
		 * @param opts Les options de compilation.
		 * @return Faux au premier échec (outDesc peut alors être partiellement rempli).
		 */
		bool BuildShaderDesc(NkGraphicsApi api, const NkString &source, const NkVector<NkSLStage> &stages,
							 NkShaderDesc &outDesc, const NkString &name = "shader",
							 const NkSLCompileOptions &opts = {});

		/**
		 * @fn BuildShaderDescWithReflection
		 * @brief Comme BuildShaderDesc, en rendant aussi la réflexion du premier étage.
		 * @param api L'API visée.
		 * @param source Le texte NkSL.
		 * @param stages Les étages à compiler.
		 * @param outDesc Reçoit les étages.
		 * @param outReflection Reçoit la réflexion du premier étage qui en a une.
		 * @param name Le nom, pour les messages et le cache.
		 * @param opts Les options de compilation.
		 * @return Faux au premier échec.
		 * @note Les textes rangés dans outDesc pointent vers des chaînes déjà libérées au retour : défaut connu,
		 *       voir la note du fichier. Sous la cible C++ (logiciel), aucun texte n'est rangé.
		 */
		bool BuildShaderDescWithReflection(NkGraphicsApi api, const NkString &source, const NkVector<NkSLStage> &stages,
										   NkShaderDesc &outDesc, NkSLReflection &outReflection,
										   const NkString &name = "shader", const NkSLCompileOptions &opts = {});

		// =============================================================================
		// Validation
		// =============================================================================
		/**
		 * @fn Validate
		 * @brief Vérifie un texte NkSL sans le compiler pour une cible.
		 * @param source Le texte.
		 * @param filename Le nom, pour les messages.
		 * @return Les erreurs trouvées ; vide si le texte est valide.
		 */
		NkVector<NkSLCompileError> Validate(const NkString &source, const NkString &filename = "shader");

		// =============================================================================
		// Debug : code généré
		// =============================================================================
		/**
		 * @fn GetGeneratedSource
		 * @brief Diagnostic : le texte généré pour une API et un étage.
		 * @param api L'API ; pour Vulkan, le GLSL Vulkan est rendu à la place du SPIR-V binaire.
		 * @param source Le texte NkSL.
		 * @param stage L'étage.
		 * @param opts Les options de compilation.
		 * @return Le texte généré, vide si la compilation échoue.
		 */
		NkString GetGeneratedSource(NkGraphicsApi api, const NkString &source, NkSLStage stage,
									const NkSLCompileOptions &opts = {});

		// =============================================================================
		// Génération automatique du layout
		// =============================================================================
		/**
		 * @fn GenerateLayoutCPP
		 * @brief Écrit en C++ la disposition des sommets tirée de la réflexion d'un étage.
		 * @param source Le texte NkSL.
		 * @param stage L'étage (en général les sommets).
		 * @param varName Le nom de la variable C++ générée.
		 * @param filename Le nom, pour les messages.
		 * @return Le code C++.
		 */
		NkString GenerateLayoutCPP(const NkString &source, NkSLStage stage, const NkString &varName = "layout",
								   const NkString &filename = "shader");

		/**
		 * @fn GenerateLayoutJSON
		 * @brief Écrit en JSON la disposition tirée de la réflexion d'un étage.
		 * @param source Le texte NkSL.
		 * @param stage L'étage.
		 * @param filename Le nom, pour les messages.
		 * @return Le JSON.
		 */
		NkString GenerateLayoutJSON(const NkString &source, NkSLStage stage, const NkString &filename = "shader");

	} // namespace nksl
} // namespace nkentseu

#endif // __NKENTSEU_NKRHI_NKSLINTEGRATION_H__
