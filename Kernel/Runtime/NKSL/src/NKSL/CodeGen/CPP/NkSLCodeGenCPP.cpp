// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkSLCodeGenCPP.cpp
// Génération C++ (software rasterizer) depuis l'AST NkSL.
//
// Produit un fichier .h / .cpp qui expose :
//   NkSWVertexShader_<name>  : struct avec operator()
//   NkSWFragmentShader_<name>: struct avec operator()
//
// Les types GLSL sont mappés vers des types NkMath :
//   vec4 → NkVec4f, mat4 → NkMat4f, etc.
// Les intrinsèques GLSL sont mappées vers des fonctions NkMath.
// =============================================================================
#include "NKSL/CodeGen/NkSLCodeGen.h"
#include "NKCore/Text/NkSnprintf.h"

namespace nkentseu {

	// =============================================================================
	NkString NkSLCodeGenCPP::BaseTypeToCPP(NkSLBaseType t) {
		switch (t) {
			case NkSLBaseType::NK_SLBaseType_Void:
				return "void";
			case NkSLBaseType::NK_SLBaseType_Bool:
				return "bool";
			case NkSLBaseType::NK_SLBaseType_Int:
				return "int32";
			case NkSLBaseType::NK_SLBaseType_Ivec2:
				return "NkVec2i";
			case NkSLBaseType::NK_SLBaseType_Ivec3:
				return "NkVec3i";
			case NkSLBaseType::NK_SLBaseType_Ivec4:
				return "NkVec4i";
			case NkSLBaseType::NK_SLBaseType_Uint:
				return "uint32";
			case NkSLBaseType::NK_SLBaseType_Uvec2:
				return "NkVec2u";
			case NkSLBaseType::NK_SLBaseType_Uvec3:
				return "NkVec3u";
			case NkSLBaseType::NK_SLBaseType_Uvec4:
				return "NkVec4u";
			case NkSLBaseType::NK_SLBaseType_Float:
				return "float32";
			case NkSLBaseType::NK_SLBaseType_Vec2:
				return "NkVec2f";
			case NkSLBaseType::NK_SLBaseType_Vec3:
				return "NkVec3f";
			case NkSLBaseType::NK_SLBaseType_Vec4:
				return "NkVec4f";
			case NkSLBaseType::NK_SLBaseType_Double:
				return "float64";
			case NkSLBaseType::NK_SLBaseType_Dvec2:
				return "NkVec2d";
			case NkSLBaseType::NK_SLBaseType_Dvec3:
				return "NkVec3d";
			case NkSLBaseType::NK_SLBaseType_Dvec4:
				return "NkVec4d";
			case NkSLBaseType::NK_SLBaseType_Mat2:
				return "NkMat2f";
			case NkSLBaseType::NK_SLBaseType_Mat3:
				return "NkMat3f";
			case NkSLBaseType::NK_SLBaseType_Mat4:
				return "NkMat4f";
			// Pour les samplers en CPU: pointeur vers une texture software
			case NkSLBaseType::NK_SLBaseType_Sampler_2D:
			case NkSLBaseType::NK_SLBaseType_Sampler_2D_Shadow:
			case NkSLBaseType::NK_SLBaseType_Sampler_2D_Array:
				return "const NkSWTexture2D*";
			case NkSLBaseType::NK_SLBaseType_Sampler_Cube:
				return "const NkSWTextureCube*";
			// FP16 natif (additif) : pas de type half en C++ standard côté rasterizer
			// logiciel — calculé en float32 (comme NK_SLBaseType_Double côté MSL). Backend non
			// couvert par la validation de cette passe (hors des 5 cibles GPU visées).
			case NkSLBaseType::NK_SLBaseType_Half:
				return "float32";
			default:
				return "float32";
		}
	}

	NkString NkSLCodeGenCPP::TypeToCPP(NkSLTypeNode *t) {
		if (!t)
			return "void";
		if (t->baseType == NkSLBaseType::NK_SLBaseType_Struct)
			return t->typeName;
		NkString s = BaseTypeToCPP(t->baseType);
		if (t->arraySize > 0) {
			char buf[64];
			nkentseu::NkSnprintf(buf, sizeof(buf), "std::array<%s, %u>", s.CStr(), t->arraySize);
			return NkString(buf);
		}
		return s;
	}

	NkString NkSLCodeGenCPP::IntrinsicToCPP(const NkString &name) {
		// FP16 natif (additif) : pas de type `half` en C++ standard — le rasterizer
		// logiciel calcule tout en float32 (cf BaseTypeToCPP). Backend non couvert
		// par la validation de cette passe (hors des 5 cibles GPU visées).
		if (name == "half")
			return "float32";
		// Mappages GLSL → NkMath / std
		if (name == "dot")
			return "NkDot";
		if (name == "cross")
			return "NkCross";
		if (name == "normalize")
			return "NkNormalize";
		if (name == "length")
			return "NkLength";
		if (name == "distance")
			return "NkDistance";
		if (name == "reflect")
			return "NkReflect";
		if (name == "refract")
			return "NkRefract";
		if (name == "mix")
			return "NkMix";
		if (name == "clamp")
			return "NkClamp";
		if (name == "saturate")
			return "NkSaturate";
		if (name == "smoothstep")
			return "NkSmoothstep";
		if (name == "step")
			return "NkStep";
		if (name == "pow")
			return "NkPow";
		if (name == "sqrt")
			return "NkSqrt";
		if (name == "inversesqrt")
			return "NkInverseSqrt";
		if (name == "abs")
			return "NkAbs";
		if (name == "sign")
			return "NkSign";
		if (name == "floor")
			return "NkFloor";
		if (name == "ceil")
			return "NkCeil";
		if (name == "round")
			return "NkRound";
		if (name == "fract")
			return "NkFract";
		if (name == "mod")
			return "NkMod";
		if (name == "min")
			return "NkMin";
		if (name == "max")
			return "NkMax";
		if (name == "sin")
			return "NkSin";
		if (name == "cos")
			return "NkCos";
		if (name == "tan")
			return "NkTan";
		if (name == "asin")
			return "NkAsin";
		if (name == "acos")
			return "NkAcos";
		if (name == "atan")
			return "NkAtan";
		if (name == "atan2")
			return "NkAtan2";
		if (name == "exp")
			return "NkExp";
		if (name == "exp2")
			return "NkExp2";
		if (name == "log")
			return "NkLog";
		if (name == "log2")
			return "NkLog2";
		if (name == "radians")
			return "NkToRadians";
		if (name == "degrees")
			return "NkToDegrees";
		if (name == "transpose")
			return "NkTranspose";
		if (name == "inverse")
			return "NkInverse";
		if (name == "determinant")
			return "NkDeterminant";
		// Texture sampling (implémenté via NkSWTexture2D)
		if (name == "texture")
			return "NkSWTexture_Sample";
		if (name == "textureLod")
			return "NkSWTexture_SampleLod";
		// Constructeurs vec
		if (name == "vec2")
			return "NkVec2f";
		if (name == "vec3")
			return "NkVec3f";
		if (name == "vec4")
			return "NkVec4f";
		if (name == "ivec2")
			return "NkVec2i";
		if (name == "ivec3")
			return "NkVec3i";
		if (name == "ivec4")
			return "NkVec4i";
		if (name == "mat3")
			return "NkMat3f";
		if (name == "mat4")
			return "NkMat4f";
		return name;
	}

	// =============================================================================
	NkSLCompileResult NkSLCodeGenCPP::Generate(NkSLProgramNode *ast, NkSLStage stage, const NkSLCompileOptions &opts) {
		mOpts = &opts;
		mStage = stage;
		mOutput = "";
		mErrors.Clear();

		GenProgram(ast);

		NkSLCompileResult res;
		res.success = mErrors.Empty();
		res.source = mOutput;
		res.target = NkSLTarget::NK_SLTarget_Cplusplus;
		res.stage = stage;
		res.errors = mErrors;
		res.warnings = mWarnings;
		for (uint32 i = 0; i < (uint32)res.source.Size(); i++)
			res.bytecode.PushBack((uint8)res.source[i]);
		return res;
	}

	void NkSLCodeGenCPP::GenProgram(NkSLProgramNode *prog) {
		// Taille de workgroup compute (depuis l'AST) — informatif côté software.
		mLocalSizeX = prog->localSizeX;
		mLocalSizeY = prog->localSizeY;
		mLocalSizeZ = prog->localSizeZ;
		EmitLine("// Generated by NkSL Shader Compiler");
		EmitLine("// Target: C++ Software Rasterizer");
		EmitLine("#pragma once");
		EmitLine("#include \"NKMath/NKMath.h\"");
		EmitLine("#include \"NKRHI/Software/NkSoftwareDevice.h\"");
		EmitNewLine();
		EmitLine("namespace nkentseu {");
		EmitNewLine();

		// Structs utilisateur
		for (auto *child : prog->children) {
			if (child && child->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Struct) {
				EmitLine("struct " + static_cast<NkSLStructDeclNode *>(child)->name);
				EmitLine("{");
				IndentPush();
				for (auto *m : static_cast<NkSLStructDeclNode *>(child)->members)
					EmitLine(TypeToCPP(m->type) + " " + m->name + ";");
				IndentPop();
				EmitLine("};");
				EmitNewLine();
			}
		}

		// Variables globales uniformes → membres d'une struct UBO
		bool hasUniforms = false;
		for (auto *child : prog->children) {
			if (!child)
				continue;
			if (child->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Uniform_Block ||
				child->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Push_Constant) {
				if (!hasUniforms) {
					EmitLine("// Uniform data (matches CPU-side struct layout)");
					hasUniforms = true;
				}
				auto *b = static_cast<NkSLBlockDeclNode *>(child);
				EmitLine("struct " + b->blockName + "_CPU {");
				IndentPush();
				for (auto *m : b->members)
					EmitLine(TypeToCPP(m->type) + " " + m->name + ";");
				IndentPop();
				EmitLine("};");
				EmitNewLine();
			}
		}

		// Fonctions helper
		for (auto *child : prog->children) {
			if (child && child->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Function) {
				auto *fn = static_cast<NkSLFunctionDeclNode *>(child);
				if (!fn->isEntry && fn->name != "main")
					GenFunction(fn, false);
			}
		}

		// Entry points comme lambdas / fonctions statiques
		for (auto *child : prog->children) {
			if (child && child->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Function) {
				auto *fn = static_cast<NkSLFunctionDeclNode *>(child);
				if (fn->isEntry || fn->name == "main")
					GenFunction(fn, true);
			}
		}

		EmitNewLine();
		EmitLine("} // namespace nkentseu");
	}

	void NkSLCodeGenCPP::GenFunction(NkSLFunctionDeclNode *fn, bool asEntry) {
		if (asEntry) {
			// Entry point : génère une fonction statique
			NkString stageName = (mStage == NkSLStage::NK_SLStage_Vertex)	  ? "vertex"
								 : (mStage == NkSLStage::NK_SLStage_Fragment) ? "fragment"
																			  : "compute";
			EmitLine("// Entry point: " + stageName);
			if (mStage == NkSLStage::NK_SLStage_Compute)
				EmitLine("// (compute: la taille de workgroup local_size est gérée "
						 "par le dispatcher software, pas dans la signature)");
			EmitLine("static inline void NkSW_" + fn->name + "_entry(");
			IndentPush();
			EmitLine("const void* vertexData,");
			EmitLine("uint32_t vertexIndex,");
			EmitLine("const void* uniformData,");
			EmitLine("NkSWVertex& output");
			IndentPop();
			EmitLine(") {");
			IndentPush();
			EmitLine("// Cast des données d'entrée");
			EmitLine("(void)vertexData; (void)vertexIndex; (void)uniformData;");
			if (fn->body) {
				for (auto *s : fn->body->children)
					GenStmt(s);
			}
			IndentPop();
			EmitLine("}");
			EmitNewLine();
			return;
		}

		// Fonction helper régulière
		NkString sig = TypeToCPP(fn->returnType) + " " + fn->name + "(";
		for (uint32 i = 0; i < (uint32)fn->params.Size(); i++) {
			auto *p = fn->params[i];
			if (i > 0)
				sig += ", ";
			if (p->storage == NkSLStorageQual::NK_SLStorageQual_Out ||
				p->storage == NkSLStorageQual::NK_SLStorageQual_Inout) {
				sig += TypeToCPP(p->type) + "& " + p->name;
			} else if (NkSLTypeIsMatrix(p->type->baseType) || p->type->baseType == NkSLBaseType::NK_SLBaseType_Struct) {
				sig += "const " + TypeToCPP(p->type) + "& " + p->name;
			} else {
				sig += TypeToCPP(p->type) + " " + p->name;
			}
		}
		sig += ")";

		if (!fn->body) {
			EmitLine("inline " + sig + ";");
			return;
		}
		EmitLine("inline " + sig);
		GenStmt(fn->body);
		EmitNewLine();
	}

	void NkSLCodeGenCPP::GenStmt(NkSLNode *node) {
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
			case NkSLNodeKind::NK_SLNodeKind_Decl_Var: {
				auto *v = static_cast<NkSLVarDeclNode *>(node);
				NkString line = (v->isConst ? "const " : "") + TypeToCPP(v->type) + " " + v->name;
				if (v->initializer)
					line += " = " + GenExpr(v->initializer);
				EmitLine(line + ";");
				break;
			}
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
						init = TypeToCPP(vd->type) + " " + vd->name;
						if (vd->initializer)
							init += " = " + GenExpr(vd->initializer);
					} else
						init = GenExpr(n->init);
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
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Return: {
				auto *n = static_cast<NkSLReturnNode *>(node);
				if (n->value)
					EmitLine("return " + GenExpr(n->value) + ";");
				else
					EmitLine("return;");
				break;
			}
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Break:
				EmitLine("break;");
				break;
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Continue:
				EmitLine("continue;");
				break;
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Discard:
				EmitLine("return; // discard");
				break;
			default:
				break;
		}
	}

	NkString NkSLCodeGenCPP::GenExpr(NkSLNode *node) {
		if (!node)
			return "";
		switch (node->kind) {
			case NkSLNodeKind::NK_SLNodeKind_Expr_Literal:
				return LiteralToStr(static_cast<NkSLLiteralNode *>(node));
			case NkSLNodeKind::NK_SLNodeKind_Expr_Ident: {
				auto *id = static_cast<NkSLIdentNode *>(node);
				// Builtins GL → équivalents software
				if (id->name == "gl_Position")
					return "output.position";
				if (id->name == "gl_FragCoord")
					return "input.fragCoord";
				if (id->name == "gl_FragDepth")
					return "output.depth";
				if (id->name == "gl_VertexID")
					return "vertexIndex";
				return id->name;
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
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Expr:
				return node->children.Empty() ? "" : GenExpr(node->children[0]);
			default:
				return "/* unknown */";
		}
	}

	NkString NkSLCodeGenCPP::GenCall(NkSLCallNode *call) {
		NkString name = call->calleeExpr ? GenExpr(call->calleeExpr) : call->callee;
		name = IntrinsicToCPP(name);

		NkString args;
		for (uint32 i = 0; i < (uint32)call->args.Size(); i++) {
			if (i > 0)
				args += ", ";
			args += GenExpr(call->args[i]);
		}

		// texture(sampler, uv) → NkSWTexture_Sample(sampler, uv)
		if (name == "NkSWTexture_Sample" && call->args.Size() >= 2) {
			return "NkSWTexture_Sample(" + GenExpr(call->args[0]) + ", " + GenExpr(call->args[1]) + ")";
		}

		return name + "(" + args + ")";
	}

	// =============================================================================
	// LiteralToStr C++
	// =============================================================================
	NkString NkSLCodeGenCPP::LiteralToStr(NkSLLiteralNode *lit) {
		char buf[64];
		switch (lit->baseType) {
			case NkSLBaseType::NK_SLBaseType_Int:
				nkentseu::NkSnprintf(buf, sizeof(buf), "%lld", (long long)lit->intVal);
				return buf;
			case NkSLBaseType::NK_SLBaseType_Uint:
				nkentseu::NkSnprintf(buf, sizeof(buf), "%lluu", (unsigned long long)lit->uintVal);
				return buf;
			case NkSLBaseType::NK_SLBaseType_Float:
				nkentseu::NkSnprintf(buf, sizeof(buf), "%.8gf", lit->floatVal);
				return buf;
			case NkSLBaseType::NK_SLBaseType_Double:
				nkentseu::NkSnprintf(buf, sizeof(buf), "%.16g", lit->floatVal);
				return buf;
			case NkSLBaseType::NK_SLBaseType_Bool:
				return lit->boolVal ? "true" : "false";
			default:
				return "0";
		}
	}

} // namespace nkentseu