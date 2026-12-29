// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKSL_NKSLVM_H__
#define __NKENTSEU_NKSL_NKSLVM_H__
/**
 * @file NkSLVM.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Machine virtuelle qui exécute le bytecode NkSL (rendu logiciel).
 * @ingroup NKSL
 *
 * Interprète un NkSLByteProgram (un étage) pour UN sommet ou UN fragment, en lisant et en écrivant les tableaux
 * plats de l'environnement NkSLVMEnv.
 *
 * Usage typique (périphérique logiciel) :
 *   NkSLVMEnv env;  env.inputs=...; env.outputs=...; env.uniforms=...; env.sampleTex=...;
 *   NkSLVM::Execute(fragProgram, env);   // remplit env.outputs (ou env.discarded)
 */
#include "NKSL/VM/NkSLByteCode.h"

namespace nkentseu {

	/**
	 * @class NkSLVM
	 * @brief Interpréteur du bytecode NkSL : une seule fonction, sans état entre deux appels.
	 * @ingroup NKSL
	 */
	class NkSLVM {
		public:
			/**
			 * @fn Execute
			 * @brief Exécute le programme pour un sommet ou un fragment.
			 * @param prog Le programme compilé (un étage), lu sans être modifié.
			 * @param env  L'environnement : entrées, uniformes et textures lus, sorties écrites dans env.outputs.
			 * @return false si le fragment a été rejeté (NK_SLOp_Op_Discard, env.discarded passe à true), true sinon.
			 * @note Les registres vivent sur la pile jusqu'à 64, au-delà sur le tas : appel réentrant, sans état.
			 */
			static bool Execute(const NkSLByteProgram &prog, NkSLVMEnv &env);
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKSL_NKSLVM_H__
