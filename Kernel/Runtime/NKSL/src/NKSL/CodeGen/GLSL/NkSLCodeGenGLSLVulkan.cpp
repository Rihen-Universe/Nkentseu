/**
 * @file NkSLCodeGenGLSLVulkan.cpp
 * @brief v4.0
 * @details Backend GLSL 4.50+ pour Vulkan.
 *
 *          Différences fondamentales avec NK_SLTarget_GLSL (OpenGL) :
 *
 *            1. VERSION & EXTENSION
 *               #version 450
 *               #extension GL_KHR_vulkan_glsl : require
 *               (+ GL_EXT_debug_printf si opts.vkDebugPrintf)
 *
 *            2. BINDINGS OBLIGATOIREMENT EXPLICITES
 *               layout(set=N, binding=M) uniform ...
 *               Le set est obligatoire. Pas d'aplatissement.
 *
 *            3. PUSH CONSTANTS
 *               layout(push_constant) uniform PC { ... } pc;
 *               Un seul block push_constant par stage.
 *
 *            4. INPUT ATTACHMENTS (subpass)
 *               layout(input_attachment_index=N, set=S, binding=B) uniform subpassInput uInput;
 *               Accès : subpassLoad(uInput)
 *
 *            5. VERTEX BUILTINS RENOMMÉS
 *               gl_VertexID   → gl_VertexIndex    (Vulkan)
 *               gl_InstanceID → gl_InstanceIndex  (Vulkan)
 *
 *            6. DRAW PARAMS (optionnel, si opts.vkDrawParams)
 *               #extension GL_ARB_shader_draw_parameters : require
 *               → gl_BaseVertex, gl_BaseInstance, gl_DrawID
 *
 *            7. STORAGE BUFFERS (SSBO)
 *               layout(set=N, binding=M, std430) buffer ...
 *               std430 (et non std140) pour les SSBO.
 *
 *            8. SPÉCIALISATION CONSTANTS (future)
 *               layout(constant_id=N) const int VAL = default;
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKSL/CodeGen/NkSLCodeGen.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKPlatform/NkEnv.h" // (13/11/2026) NK_NKSL_RQ_MUTATION, la contre-epreuve du banc rayQuery

namespace nkentseu {

	// =============================================================================
	// Builtins : remapping OpenGL → Vulkan
	// =============================================================================
	NkString NkSLCodeGenGLSLVulkan::BuiltinToVkGLSL(const NkString &name, NkSLStage stage) {
		// Vulkan renomme gl_VertexID/InstanceID
		if (name == "gl_VertexID")
			return "gl_VertexIndex";
		if (name == "gl_InstanceID")
			return "gl_InstanceIndex";

		// (13/11/2026, plan RTX etape 2) les constantes du lancer de rayons en ligne -> GL_EXT_ray_query
		static const struct {
				const char *nksl;
				const char *glsl;
		} kRayQuery[] = {{"RAY_FLAG_NONE", "gl_RayFlagsNoneEXT"},
						 {"RAY_FLAG_OPAQUE", "gl_RayFlagsOpaqueEXT"},
						 {"RAY_FLAG_NO_OPAQUE", "gl_RayFlagsNoOpaqueEXT"},
						 {"RAY_FLAG_TERMINATE_ON_FIRST_HIT", "gl_RayFlagsTerminateOnFirstHitEXT"},
						 {"RAY_FLAG_SKIP_CLOSEST_HIT", "gl_RayFlagsSkipClosestHitShaderEXT"},
						 {"RAY_FLAG_CULL_BACK_FACING", "gl_RayFlagsCullBackFacingTrianglesEXT"},
						 {"RAY_FLAG_CULL_FRONT_FACING", "gl_RayFlagsCullFrontFacingTrianglesEXT"},
						 {"RAY_QUERY_COMMITTED_NONE", "gl_RayQueryCommittedIntersectionNoneEXT"},
						 {"RAY_QUERY_COMMITTED_TRIANGLE", "gl_RayQueryCommittedIntersectionTriangleEXT"},
						 {"RAY_QUERY_CANDIDATE_TRIANGLE", "gl_RayQueryCandidateIntersectionTriangleEXT"}};

		// NK_NKSL_RQ_MUTATION=constante : la contre-epreuve du banc -- l'impact retenu « triangle » devient « aucun »
		static const bool mutation = [] {
			const char *m = env::GetEnvVar("NK_NKSL_RQ_MUTATION");
			return m && m[0] == 'c';
		}();
		if (mutation && name == "RAY_QUERY_COMMITTED_TRIANGLE")
			return "gl_RayQueryCommittedIntersectionNoneEXT";
		for (const auto &c : kRayQuery)
			if (name == c.nksl)
				return c.glsl;
		// Tous les autres builtins sont identiques à OpenGL
		if (name == "gl_Position")
			return "gl_Position";
		if (name == "gl_FragCoord")
			return "gl_FragCoord";
		if (name == "gl_FragDepth")
			return "gl_FragDepth";
		if (name == "gl_FrontFacing")
			return "gl_FrontFacing";
		if (name == "gl_LocalInvocationID")
			return "gl_LocalInvocationID";
		if (name == "gl_GlobalInvocationID")
			return "gl_GlobalInvocationID";
		if (name == "gl_WorkGroupID")
			return "gl_WorkGroupID";
		if (name == "gl_WorkGroupSize")
			return "gl_WorkGroupSize";
		// Draw params (GL_ARB_shader_draw_parameters)
		if (name == "gl_BaseVertex")
			return "gl_BaseVertex";
		if (name == "gl_BaseInstance")
			return "gl_BaseInstance";
		if (name == "gl_DrawID")
			return "gl_DrawID";
		return name;
	}

	// =============================================================================
	// layout(set=N, binding=M [...]) : construction du qualificateur de layout
	// =============================================================================
	NkString NkSLCodeGenGLSLVulkan::LayoutQualifier(const NkSLBinding &b, bool isBlock, bool isStorage,
													bool isPushConstant, const char *extra) {
		if (isPushConstant) {
			return "layout(push_constant) ";
		}

		char buf[128];
		int set = b.HasSet() ? b.set : mAutoSet;
		int binding = b.HasBinding() ? b.binding : mAutoBinding++;

		if (b.HasInputAttachment()) {
			nkentseu::NkSnprintf(buf, sizeof(buf), "layout(input_attachment_index=%d, set=%d, binding=%d) ",
								 b.inputAttachment, set, binding);
			return NkString(buf);
		}

		if (extra && extra[0]) {
			nkentseu::NkSnprintf(buf, sizeof(buf), "layout(set=%d, binding=%d, %s) ", set, binding, extra);
		} else if (b.HasImageFormat()) {
			// Storage image : le qualifier de format est obligatoire en GLSL Vulkan.
			nkentseu::NkSnprintf(buf, sizeof(buf), "layout(set=%d, binding=%d, %s) ", set, binding,
								 b.imageFormat.CStr());
		} else {
			nkentseu::NkSnprintf(buf, sizeof(buf), "layout(set=%d, binding=%d) ", set, binding);
		}
		return NkString(buf);
	}

	// =============================================================================
	// Generate
	// =============================================================================
	NkSLCompileResult NkSLCodeGenGLSLVulkan::Generate(NkSLProgramNode *ast, NkSLStage stage,
													  const NkSLCompileOptions &opts) {
		mOpts = &opts;
		mStage = stage;
		mOutput = "";
		mAutoSet = 0;
		mAutoBinding = 0;
		mAutoInLoc = 0;
		mAutoOutLoc = 0;
		mErrors.Clear();
		mWarnings.Clear();

		GenProgram(ast);

		// FP16 natif (additif) : si `float16_t` apparaît dans le texte généré,
		// injecter l'extension requise juste après #version (post-traitement,
		// cf commentaire de NkSLInjectExtensionIfUsed dans NkSLCodeGen.h).
		mOutput = NkSLInjectExtensionIfUsed(mOutput, "float16_t",
											"#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require");
		// (13/11/2026, plan RTX etape 2) le lancer de rayons en ligne : l'extension, si un rayQueryEXT est ecrit
		mOutput = NkSLInjectExtensionIfUsed(mOutput, "rayQueryEXT", "#extension GL_EXT_ray_query : require");
		mOutput =
			NkSLInjectExtensionIfUsed(mOutput, "accelerationStructureEXT", "#extension GL_EXT_ray_query : require");

		NkSLCompileResult res;
		res.success = mErrors.Empty();
		res.source = mOutput;
		res.target = NkSLTarget::NK_SLTarget_GLSL_Vulkan;
		res.stage = stage;
		res.errors = mErrors;
		res.warnings = mWarnings;
		for (uint32 i = 0; i < (uint32)res.source.Size(); i++)
			res.bytecode.PushBack((uint8)res.source[i]);
		return res;
	}

	// =============================================================================
	// En-tête du fichier GLSL Vulkan
	// =============================================================================
	void NkSLCodeGenGLSLVulkan::GenProgram(NkSLProgramNode *prog) {
		uint32 ver = mOpts->glslVulkanVersion;
		if (ver < 450)
			ver = 450;
		// (13/11/2026, plan RTX etape 2) GL_EXT_ray_query exige GLSL 460 (banc du 13/11 : en 450, glslang refusait
		// « 'rayQueryEXT' : undeclared identifier » malgre l'extension)
		if (prog && prog->usesRayQuery && ver < 460)
			ver = 460;

		char buf[256];
		nkentseu::NkSnprintf(buf, sizeof(buf), "#version %u\n", ver);
		Emit(NkString(buf));

		// NOTE: NE PAS emettre "#extension GL_KHR_vulkan_glsl : require". Ce n'est PAS
		// une extension declarable dans la source : c'est le nom de la spec "Vulkan
		// GLSL", implicitement activee quand glslang compile en mode client Vulkan
		// (set/binding, push_constant, gl_VertexIndex...). L'emettre fait echouer
		// glslang ("extension not supported: GL_KHR_vulkan_glsl") -> SPIR-V echoue ->
		// fallback texte -> le device Vulkan refuse le shader -> crash.

		// Extensions optionnelles
		if (mOpts->vkDrawParams) {
			EmitLine("#extension GL_ARB_shader_draw_parameters : require");
		}
		if (mOpts->vkDebugPrintf) {
			EmitLine("#extension GL_EXT_debug_printf : enable");
		}
		mLocalSizeX = prog->localSizeX;
		mLocalSizeY = prog->localSizeY;
		mLocalSizeZ = prog->localSizeZ;
		if (mStage == NkSLStage::NK_SLStage_Compute) {
			EmitLine("#extension GL_ARB_compute_shader : require");
		}
		EmitNewLine();

		// Taille de workgroup compute.
		if (mStage == NkSLStage::NK_SLStage_Compute) {
			char lsbuf[96];
			nkentseu::NkSnprintf(lsbuf, sizeof(lsbuf),
								 "layout(local_size_x = %u, local_size_y = %u, local_size_z = %u) in;", mLocalSizeX,
								 mLocalSizeY, mLocalSizeZ);
			EmitLine(NkString(lsbuf));
			EmitNewLine();
		}

		// Déclarations globales
		for (auto *child : prog->children) {
			GenDecl(child);
		}
	}

	// =============================================================================
	// Dispatch des déclarations globales
	// =============================================================================
	void NkSLCodeGenGLSLVulkan::GenDecl(NkSLNode *node) {
		if (!node)
			return;
		switch (node->kind) {
			case NkSLNodeKind::NK_SLNodeKind_Decl_Struct:
				GenStruct(static_cast<NkSLStructDeclNode *>(node));
				break;
			case NkSLNodeKind::NK_SLNodeKind_Decl_Uniform_Block:
			case NkSLNodeKind::NK_SLNodeKind_Decl_Storage_Block:
			case NkSLNodeKind::NK_SLNodeKind_Decl_Push_Constant:
				GenBlock(static_cast<NkSLBlockDeclNode *>(node));
				break;
			case NkSLNodeKind::NK_SLNodeKind_Decl_Function:
				GenFunction(static_cast<NkSLFunctionDeclNode *>(node));
				break;
			case NkSLNodeKind::NK_SLNodeKind_Decl_Var:
			case NkSLNodeKind::NK_SLNodeKind_Decl_Input:
			case NkSLNodeKind::NK_SLNodeKind_Decl_Output:
				GenVarDecl(static_cast<NkSLVarDeclNode *>(node), true);
				break;
			default:
				break;
		}
	}

	// =============================================================================
	// Déclaration de variable globale
	// =============================================================================
	void NkSLCodeGenGLSLVulkan::GenVarDecl(NkSLVarDeclNode *v, bool isGlobal) {
		if (!v || !v->type)
			return;
		NkString line;

		if (isGlobal) {
			bool isSampler = NkSLTypeIsSampler(v->type->baseType);
			bool isImage = NkSLTypeIsImage(v->type->baseType);
			bool isSubpass = (v->type->baseType == NkSLBaseType::NK_SLBaseType_Subpass_Input ||
							  v->type->baseType == NkSLBaseType::NK_SLBaseType_Subpass_Input_MS);
			// (13/11/2026, plan RTX etape 2) layout(set=N, binding=M) uniform accelerationStructureEXT ...
			const bool isAccel = v->type->baseType == NkSLBaseType::NK_SLBaseType_Accel_Struct;

			if (isSampler || isImage || isSubpass || isAccel) {
				// layout(set=N, binding=M) uniform sampler2D ...
				// layout(input_attachment_index=K, set=N, binding=M) uniform subpassInput ...
				line += LayoutQualifier(v->binding, false, false, false);
				line += "uniform ";
			} else if (v->storage == NkSLStorageQual::NK_SLStorageQual_Uniform) {
				// Uniform scalaire isolé : layout(set=0, binding=N) uniform float x;
				// (rare en Vulkan, mais supporté)
				line += LayoutQualifier(v->binding, false, false, false);
				line += "uniform ";
			} else if (v->storage == NkSLStorageQual::NK_SLStorageQual_In ||
					   v->storage == NkSLStorageQual::NK_SLStorageQual_Out) {
				// Vulkan GLSL EXIGE une location explicite sur toute l'interface
				// in/out, sinon glslang refuse de generer le SPIR-V. Auto-assignation
				// dans l'ordre de declaration (compteurs separes in/out) quand la
				// source NkSL ne la precise pas.
				int loc;
				if (v->binding.HasLocation())
					loc = v->binding.location;
				else
					loc = (v->storage == NkSLStorageQual::NK_SLStorageQual_In) ? mAutoInLoc++ : mAutoOutLoc++;
				char buf[64];
				nkentseu::NkSnprintf(buf, sizeof(buf), "layout(location = %d) ", loc);
				line += NkString(buf);
			} else if (v->binding.HasLocation()) {
				char buf[64];
				nkentseu::NkSnprintf(buf, sizeof(buf), "layout(location = %d) ", v->binding.location);
				line += NkString(buf);
			}

			// Interpolation
			if (v->interp == NkSLInterpolation::NK_SLInterpolation_Flat)
				line += "flat ";
			if (v->interp == NkSLInterpolation::NK_SLInterpolation_Noperspective)
				line += "noperspective ";

			switch (v->storage) {
				case NkSLStorageQual::NK_SLStorageQual_In:
					line += "in ";
					break;
				case NkSLStorageQual::NK_SLStorageQual_Out:
					line += "out ";
					break;
				case NkSLStorageQual::NK_SLStorageQual_Shared:
					line += "shared ";
					break;
				default:
					break;
			}
			if (v->isConst)
				line += "const ";
		} else {
			if (v->isConst)
				line += "const ";
		}

		// Précision
		if (v->precision == NkSLPrecision::NK_SLPrecision_Lowp)
			line += "lowp ";
		else if (v->precision == NkSLPrecision::NK_SLPrecision_Mediump)
			line += "mediump ";
		else if (v->precision == NkSLPrecision::NK_SLPrecision_Highp)
			line += "highp ";

		// Type SANS dimension d'array + array postfixée C-style `type nom[N]` (cohérent
		// avec le générateur GL ; évite que TypeToString perde l'array des structs).
		NkString typeStr = (v->type->baseType == NkSLBaseType::NK_SLBaseType_Struct)
							   ? v->type->typeName
							   : BaseTypeToString(v->type->baseType);
		line += typeStr + " " + v->name;
		if (v->type->arraySize > 0) {
			char buf[32];
			nkentseu::NkSnprintf(buf, sizeof(buf), "[%u]", v->type->arraySize);
			line += NkString(buf);
		} else if (v->type->isUnsized) {
			line += "[]";
		}

		if (v->initializer) {
			line += " = " + GenExpr(v->initializer);
		}
		EmitLine(line + ";");
	}

	// =============================================================================
	// Block uniforme / storage / push_constant
	// =============================================================================
	void NkSLCodeGenGLSLVulkan::GenBlock(NkSLBlockDeclNode *b) {
		bool isPush = (b->storage == NkSLStorageQual::NK_SLStorageQual_Push_Constant);
		bool isStorage = (b->storage == NkSLStorageQual::NK_SLStorageQual_Buffer);

		// layout(...)
		if (isPush) {
			Emit("layout(push_constant) ");
		} else {
			NkString layoutStr = LayoutQualifier(b->binding, true, isStorage, false, isStorage ? "std430" : "std140");
			Emit(layoutStr);
		}

		// Qualificateur de stockage
		switch (b->storage) {
			case NkSLStorageQual::NK_SLStorageQual_Uniform:
				Emit("uniform ");
				break;
			case NkSLStorageQual::NK_SLStorageQual_Buffer:
				Emit("buffer ");
				break;
			case NkSLStorageQual::NK_SLStorageQual_Push_Constant:
				Emit("uniform ");
				break;
			default:
				break;
		}

		EmitLine(b->blockName);
		EmitLine("{");
		IndentPush();
		for (auto *m : b->members)
			GenVarDecl(m, false);
		IndentPop();

		if (!b->instanceName.Empty())
			EmitLine("} " + b->instanceName + ";");
		else
			EmitLine("};");
		EmitNewLine();
	}

	void NkSLCodeGenGLSLVulkan::GenStruct(NkSLStructDeclNode *s) {
		EmitLine("struct " + s->name);
		EmitLine("{");
		IndentPush();
		for (auto *m : s->members)
			GenVarDecl(m, false);
		IndentPop();
		EmitLine("};");
		EmitNewLine();
	}

	void NkSLCodeGenGLSLVulkan::GenFunction(NkSLFunctionDeclNode *fn) {
		NkString sig = TypeToString(fn->returnType) + " " + fn->name + "(";
		for (uint32 i = 0; i < (uint32)fn->params.Size(); i++) {
			auto *p = fn->params[i];
			if (i > 0)
				sig += ", ";
			switch (p->storage) {
				case NkSLStorageQual::NK_SLStorageQual_In:
					sig += "in ";
					break;
				case NkSLStorageQual::NK_SLStorageQual_Out:
					sig += "out ";
					break;
				case NkSLStorageQual::NK_SLStorageQual_Inout:
					sig += "inout ";
					break;
				default:
					break;
			}
			sig += TypeToString(p->type);
			if (!p->name.Empty())
				sig += " " + p->name;
		}
		sig += ")";

		if (!fn->body) {
			EmitLine(sig + ";");
			EmitNewLine();
			return;
		}
		EmitLine(sig);
		GenStmt(fn->body);
		EmitNewLine();
	}

	void NkSLCodeGenGLSLVulkan::GenStmt(NkSLNode *node) {
		if (!node)
			return;
		switch (node->kind) {
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Block: {
				EmitLine("{");
				IndentPush();
				for (auto *c : node->children)
					GenStmt(c);
				IndentPop();
				EmitLine("}");
				break;
			}
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Expr:
				if (!node->children.Empty())
					EmitLine(GenExpr(node->children[0]) + ";");
				break;
			case NkSLNodeKind::NK_SLNodeKind_Decl_Var:
				GenVarDecl(static_cast<NkSLVarDeclNode *>(node), false);
				break;
			case NkSLNodeKind::NK_SLNodeKind_Stmt_If: {
				auto *n = static_cast<NkSLIfNode *>(node);
				EmitLine("if (" + GenExpr(n->condition) + ")");
				GenStmt(n->thenBranch);
				if (n->elseBranch) {
					EmitLine("else");
					GenStmt(n->elseBranch);
				}
				break;
			}
			case NkSLNodeKind::NK_SLNodeKind_Stmt_For: {
				auto *n = static_cast<NkSLForNode *>(node);
				NkString init, cond, inc;
				if (n->init) {
					if (n->init->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Var) {
						auto *vd = static_cast<NkSLVarDeclNode *>(n->init);
						init = TypeToString(vd->type) + " " + vd->name;
						if (vd->initializer)
							init += " = " + GenExpr(vd->initializer);
					} else {
						init = GenExpr(n->init);
					}
				}
				if (n->condition)
					cond = GenExpr(n->condition);
				if (n->increment)
					inc = GenExpr(n->increment);
				EmitLine("for (" + init + "; " + cond + "; " + inc + ")");
				GenStmt(n->body);
				break;
			}
			case NkSLNodeKind::NK_SLNodeKind_Stmt_While: {
				auto *n = static_cast<NkSLWhileNode *>(node);
				EmitLine("while (" + GenExpr(n->condition) + ")");
				GenStmt(n->body);
				break;
			}
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Do_While:
				EmitLine("do");
				GenStmt(node->children[0]);
				EmitLine("while (" + GenExpr(node->children[1]) + ");");
				break;
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Return: {
				auto *n = static_cast<NkSLReturnNode *>(node);
				EmitLine(n->value ? ("return " + GenExpr(n->value) + ";") : "return;");
				break;
			}
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Break:
				EmitLine("break;");
				break;
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Continue:
				EmitLine("continue;");
				break;
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Discard:
				EmitLine("discard;");
				break;
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Switch:
				EmitLine("switch (" + GenExpr(node->children[0]) + ")");
				EmitLine("{");
				for (uint32 i = 1; i < (uint32)node->children.Size(); i++)
					GenStmt(node->children[i]);
				EmitLine("}");
				break;
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Case:
				if (!node->children.Empty())
					EmitLine("case " + GenExpr(node->children[0]) + ":");
				else
					EmitLine("default:");
				break;
			default:
				break;
		}
	}

	NkString NkSLCodeGenGLSLVulkan::GenExpr(NkSLNode *node) {
		if (!node)
			return "";
		switch (node->kind) {
			case NkSLNodeKind::NK_SLNodeKind_Expr_Literal:
				return LiteralToStr(static_cast<NkSLLiteralNode *>(node));
			case NkSLNodeKind::NK_SLNodeKind_Expr_Ident: {
				auto *id = static_cast<NkSLIdentNode *>(node);
				// Vulkan : remapper gl_VertexID → gl_VertexIndex, etc.
				return BuiltinToVkGLSL(id->name, mStage);
			}
			case NkSLNodeKind::NK_SLNodeKind_Expr_Unary: {
				auto *u = static_cast<NkSLUnaryNode *>(node);
				NkString op = GenExpr(u->operand);
				return u->prefix ? (u->op + op) : (op + u->op);
			}
			case NkSLNodeKind::NK_SLNodeKind_Expr_Binary: {
				auto *b = static_cast<NkSLBinaryNode *>(node);
				return "(" + GenExpr(b->left) + " " + b->op + " " + GenExpr(b->right) + ")";
			}
			case NkSLNodeKind::NK_SLNodeKind_Expr_Ternary:
				return "(" + GenExpr(node->children[0]) + " ? " + GenExpr(node->children[1]) + " : " +
					   GenExpr(node->children[2]) + ")";
			case NkSLNodeKind::NK_SLNodeKind_Expr_Assign: {
				auto *a = static_cast<NkSLAssignNode *>(node);
				return GenExpr(a->lhs) + " " + a->op + " " + GenExpr(a->rhs);
			}
			case NkSLNodeKind::NK_SLNodeKind_Expr_Call:
				return GenCall(static_cast<NkSLCallNode *>(node));
			case NkSLNodeKind::NK_SLNodeKind_Expr_Member: {
				auto *m = static_cast<NkSLMemberNode *>(node);
				return GenExpr(m->object) + "." + m->member;
			}
			case NkSLNodeKind::NK_SLNodeKind_Expr_Index: {
				auto *idx = static_cast<NkSLIndexNode *>(node);
				return GenExpr(idx->array) + "[" + GenExpr(idx->index) + "]";
			}
			case NkSLNodeKind::NK_SLNodeKind_Expr_Cast: {
				auto *c = static_cast<NkSLCastNode *>(node);
				return TypeToString(c->targetType) + "(" + GenExpr(c->expr) + ")";
			}
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Expr:
				return node->children.Empty() ? "" : GenExpr(node->children[0]);
			default:
				return "/* unknown */";
		}
	}

	NkString NkSLCodeGenGLSLVulkan::GenCall(NkSLCallNode *call) {
		NkString callee = call->calleeExpr ? GenExpr(call->calleeExpr) : call->callee;
		// FP16 natif (additif) : constructeur `half(x)` NkSL -> `float16_t(x)` GLSL.
		if (callee == "half")
			callee = "float16_t";
		// (13/11/2026, plan RTX etape 2) rayQueryInitialize(...) NkSL -> rayQueryInitializeEXT(...) GLSL
		{
			const char *pre = "rayQuery";
			bool rq = callee.Size() > 8;
			for (uint32 i = 0; rq && i < 8; ++i)
				rq = callee[i] == pre[i];
			if (rq)
				callee += "EXT";
		}

		// subpassLoad(attachment) → identique, juste vérifier le nom
		// En GLSL Vulkan standard, subpassLoad est une fonction builtin

		NkString args;
		for (uint32 i = 0; i < (uint32)call->args.Size(); i++) {
			if (i > 0)
				args += ", ";
			args += GenExpr(call->args[i]);
		}
		return callee + "(" + args + ")";
	}

	NkString NkSLCodeGenGLSLVulkan::LiteralToStr(NkSLLiteralNode *lit) {
		char buf[64];
		switch (lit->baseType) {
			case NkSLBaseType::NK_SLBaseType_Int:
				nkentseu::NkSnprintf(buf, sizeof(buf), "%lld", (long long)lit->intVal);
				return buf;
			case NkSLBaseType::NK_SLBaseType_Uint:
				nkentseu::NkSnprintf(buf, sizeof(buf), "%lluu", (unsigned long long)lit->uintVal);
				return buf;
			case NkSLBaseType::NK_SLBaseType_Float: {
				nkentseu::NkSnprintf(buf, sizeof(buf), "%.8g", lit->floatVal);
				bool hasDot = false;
				for (int i = 0; buf[i]; i++)
					if (buf[i] == '.' || buf[i] == 'e' || buf[i] == 'E')
						hasDot = true;
				NkString s(buf);
				if (!hasDot)
					s += ".0";
				return s;
			}
			case NkSLBaseType::NK_SLBaseType_Double:
				nkentseu::NkSnprintf(buf, sizeof(buf), "%.16glf", lit->floatVal);
				return buf;
			case NkSLBaseType::NK_SLBaseType_Bool:
				return lit->boolVal ? "true" : "false";
			default:
				return "0";
		}
	}

} // namespace nkentseu
