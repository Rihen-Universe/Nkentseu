// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKSL_NKSL_H__
#define __NKENTSEU_NKSL_NKSL_H__
/**
 * @file NKSL.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief En-tête parapluie du module NKSL (Nkentseu Shader Language) : inclure ce seul fichier donne toute
 *        l'API publique (types et options, fonctions de langage, NkSLCompiler et NkSLShaderLibrary,
 *        NkGLSLToSPIRV, NkShaderConverter et les annotations).
 * @note Usage : #include "NKSL/NKSL.h". Les en-têtes internes (Frontend, Core/NkSLAST.h, CodeGen) restent
 *       inclus un par un par qui étend le compilateur. NKSL ne dépend que de Foundation et System (NKCore,
 *       NKContainers, NKMemory, NKMath, NKLogger, NKThreading, NKFileSystem), plus glslang et SPIRV-Cross
 *       en option ; il ne connaît pas NKRHI : c'est NKRHI (NkSLIntegration) qui convertit une sortie NKSL
 *       en NkShaderDesc.
 * @ingroup NKSL
 */

// ── Core : types, enums, features ────────────────────────────────────────────
#include "NKSL/Core/NkSLTypes.h"
#include "NKSL/Core/NkSLFeatures.h"

// ── Compilateur + bibliothèque + cache ───────────────────────────────────────
#include "NKSL/Compiler/NkSLCompiler.h"
#include "NKSL/Compiler/NkGLSLCompiler.h"

// ── ShaderConvert (glslang + SPIRV-Cross) ────────────────────────────────────
#include "NKSL/ShaderConvert/NkShaderConvert.h"
#include "NKSL/ShaderConvert/NkShaderAnnotations.h"

#endif // __NKENTSEU_NKSL_NKSL_H__
