/**
 * @file NkGLSLCompiler.h
 * @brief Compilation GLSL vers SPIR-V par libglslang (NKGLSlang, dans l'arbre).
 * @ingroup NKSL
 *
 *          Ne dépend QUE de glslang, PAS de Vulkan : la déclaration est toujours visible (module NKSL). La vraie
 *          implémentation est compilée quand glslang est présent (NK_RHI_GLSLANG_ENABLED) ; sinon le .cpp fournit un
 *          remplaçant qui échoue proprement. Les appelants n'ont donc pas à connaître l'état de glslang.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKSL_NKGLSLCOMPILER_H__
#define __NKENTSEU_NKSL_NKGLSLCOMPILER_H__
#include "NKSL/Core/NkSLTypes.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {

	/**
	 * @struct NkGLSLCompileResult
	 * @brief Résultat d'une compilation GLSL vers SPIR-V.
	 * @ingroup NKSL
	 */
	struct NkGLSLCompileResult {
			bool success = false; ///< Vrai si la compilation a réussi.
			NkVector<uint32> spirv;			///< mots SPIR-V (vides si échec)
			const char *errorLog = nullptr; ///< pointeur vers buffer statique interne
	};

	/**
	 * @fn NkGLSLToSPIRV
	 * @brief Compile un nuanceur GLSL 450 en SPIR-V pour Vulkan.
	 * @param stage        L'étage du nuanceur (sommet, fragment, géométrie, tessellation, calcul) ; un étage
	 *                     inconnu est traité comme un nuanceur de sommets.
	 * @param glslSrc      Le texte GLSL, terminé par un zéro ; nul ou vide : échec sans appel à glslang.
	 * @param entry        Le nom du point d'entrée (« main » si nul).
	 * @param spirvVersion La version SPIR-V du nuanceur : 100 = 1.0 (défaut), 103 = 1.3 et 104 = 1.4 (client
	 *                     Vulkan 1.1), 105 = 1.5 (Vulkan 1.2), 106 = 1.6 (Vulkan 1.3) ; toute autre valeur donne 1.0.
	 * @return Le résultat : success vrai et les mots SPIR-V, ou success faux et errorLog renseigné (analyse,
	 *         édition des liens, zéro mot produit, ou glslang absent de la construction).
	 * @note errorLog pointe un tampon statique de 4 096 octets réécrit à chaque échec, ou une chaîne littérale :
	 *       le recopier avant l'appel suivant. glslang est initialisé une fois par processus au premier appel.
	 *       Version SPIR-V ajoutée le 10/11/2026 (plan RTX, étape 0) ; NkSLCompileOptions.spirvVersion la porte.
	 */
	NkGLSLCompileResult NkGLSLToSPIRV(NkSLStage stage, const char *glslSrc, const char *entry = "main",
									  uint32 spirvVersion = 100u);
	/**
	 * @fn NkGLSLCompilerInit
	 * @brief Initialise glslang pour le processus (glslang::InitializeProcess).
	 * @note Facultatif : NkGLSLToSPIRV initialise glslang lui-même au premier appel. Sans glslang : ne fait rien.
	 */
	void NkGLSLCompilerInit();
	/**
	 * @fn NkGLSLCompilerShutdown
	 * @brief Libère glslang pour le processus (glslang::FinalizeProcess).
	 * @note À appeler à la fermeture, après la dernière compilation. Sans glslang : ne fait rien.
	 */
	void NkGLSLCompilerShutdown();

} // namespace nkentseu

#endif // __NKENTSEU_NKSL_NKGLSLCOMPILER_H__
