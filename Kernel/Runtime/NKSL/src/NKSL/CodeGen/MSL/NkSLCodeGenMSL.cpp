// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkSLCodeGen_MSL.cpp
// Génération MSL 2.0+ depuis l'AST NkSL.
//
// Différences majeures GLSL→MSL :
//   - #include <metal_stdlib> + using namespace metal;
//   - Les in/out deviennent des structs avec [[attribute(N)]] / [[position]] etc.
//   - Les uniforms deviennent des constant buffers (constant T& name [[buffer(N)]])
//   - Les samplers et textures sont séparés (texture2d<float> + sampler)
//   - vec4 → float4, mat4 → float4x4 (même types SIMD qu'HLSL)
//   - dot(), cross(), normalize() → identiques
//   - discard_fragment() au lieu de discard
// =============================================================================
#include "NKSL/CodeGen/NkSLCodeGen.h"
#include "NKCore/Text/NkSnprintf.h"

namespace nkentseu {

	// Scan récursif pour détecter si gl_FragDepth est écrit dans le corps d'un shader MSL
	static bool ScanWritesDepthMSL(NkSLNode *node) {
		if (!node)
			return false;
		if (node->kind == NkSLNodeKind::NK_SLNodeKind_Expr_Assign) {
			auto *a = static_cast<NkSLAssignNode *>(node);
			if (a->lhs && a->lhs->kind == NkSLNodeKind::NK_SLNodeKind_Expr_Ident) {
				auto *id = static_cast<NkSLIdentNode *>(a->lhs);
				if (id->name == "gl_FragDepth")
					return true;
			}
		}
		for (auto *c : node->children)
			if (ScanWritesDepthMSL(c))
				return true;
		return false;
	}

	// =============================================================================
	NkString NkSLCodeGen_MSL::BaseTypeToMSL(NkSLBaseType t) {
		switch (t) {
			case NkSLBaseType::NK_SLBaseType_Void:
				return "void";
			case NkSLBaseType::NK_SLBaseType_Bool:
				return "bool";
			case NkSLBaseType::NK_SLBaseType_Int:
				return "int";
			case NkSLBaseType::NK_SLBaseType_Ivec2:
				return "int2";
			case NkSLBaseType::NK_SLBaseType_Ivec3:
				return "int3";
			case NkSLBaseType::NK_SLBaseType_Ivec4:
				return "int4";
			case NkSLBaseType::NK_SLBaseType_Uint:
				return "uint";
			case NkSLBaseType::NK_SLBaseType_Uvec2:
				return "uint2";
			case NkSLBaseType::NK_SLBaseType_Uvec3:
				return "uint3";
			case NkSLBaseType::NK_SLBaseType_Uvec4:
				return "uint4";
			case NkSLBaseType::NK_SLBaseType_Float:
				return "float";
			case NkSLBaseType::NK_SLBaseType_Vec2:
				return "float2";
			case NkSLBaseType::NK_SLBaseType_Vec3:
				return "float3";
			case NkSLBaseType::NK_SLBaseType_Vec4:
				return "float4";
			case NkSLBaseType::NK_SLBaseType_Double:
				return "float";					   // Metal ne supporte pas double sur GPU
			case NkSLBaseType::NK_SLBaseType_Half: // FP16 natif (additif) — mot-clé MSL natif
				return "half";
			case NkSLBaseType::NK_SLBaseType_Dvec2:
				return "float2";
			case NkSLBaseType::NK_SLBaseType_Dvec3:
				return "float3";
			case NkSLBaseType::NK_SLBaseType_Dvec4:
				return "float4";
			case NkSLBaseType::NK_SLBaseType_Mat2:
				return "float2x2";
			case NkSLBaseType::NK_SLBaseType_Mat3:
				return "float3x3";
			case NkSLBaseType::NK_SLBaseType_Mat4:
				return "float4x4";
			case NkSLBaseType::NK_SLBaseType_Mat2x3:
				return "float2x3";
			case NkSLBaseType::NK_SLBaseType_Mat2x4:
				return "float2x4";
			case NkSLBaseType::NK_SLBaseType_Mat3x2:
				return "float3x2";
			case NkSLBaseType::NK_SLBaseType_Mat3x4:
				return "float3x4";
			case NkSLBaseType::NK_SLBaseType_Mat4x2:
				return "float4x2";
			case NkSLBaseType::NK_SLBaseType_Mat4x3:
				return "float4x3";
			// Samplers Metal (texture + sampler séparés)
			case NkSLBaseType::NK_SLBaseType_Sampler_2D:
				return "texture2d<float>";
			case NkSLBaseType::NK_SLBaseType_Sampler_2D_Shadow:
				return "depth2d<float>";
			case NkSLBaseType::NK_SLBaseType_Sampler_2D_Array:
				return "texture2d_array<float>";
			case NkSLBaseType::NK_SLBaseType_Sampler_2D_Array_Shadow:
				return "depth2d_array<float>";
			case NkSLBaseType::NK_SLBaseType_Sampler_Cube:
				return "texturecube<float>";
			case NkSLBaseType::NK_SLBaseType_Sampler_Cube_Shadow:
				return "depthcube<float>";
			case NkSLBaseType::NK_SLBaseType_Sampler_3D:
				return "texture3d<float>";
			case NkSLBaseType::NK_SLBaseType_Isampler_2D:
				return "texture2d<int>";
			case NkSLBaseType::NK_SLBaseType_Usampler_2D:
				return "texture2d<uint>";
			case NkSLBaseType::NK_SLBaseType_Image_2D:
				return "texture2d<float, access::read_write>";
			case NkSLBaseType::NK_SLBaseType_Iimage_2D:
				return "texture2d<int, access::read_write>";
			case NkSLBaseType::NK_SLBaseType_Uimage_2D:
				return "texture2d<uint, access::read_write>";
			// --- Samplers/images additionnels (types MSL) ---
			case NkSLBaseType::NK_SLBaseType_Sampler_1D:
				return "texture1d<float>";
			case NkSLBaseType::NK_SLBaseType_Sampler_1D_Array:
				return "texture1d_array<float>";
			case NkSLBaseType::NK_SLBaseType_Sampler_Cube_Array:
				return "texturecube_array<float>";
			case NkSLBaseType::NK_SLBaseType_Sampler_Cube_Array_Shadow:
				return "depthcube_array<float>";
			case NkSLBaseType::NK_SLBaseType_Sampler_2_Dms:
				return "texture2d_ms<float>";
			case NkSLBaseType::NK_SLBaseType_Isampler_1D:
				return "texture1d<int>";
			case NkSLBaseType::NK_SLBaseType_Usampler_1D:
				return "texture1d<uint>";
			case NkSLBaseType::NK_SLBaseType_Isampler_3D:
				return "texture3d<int>";
			case NkSLBaseType::NK_SLBaseType_Usampler_3D:
				return "texture3d<uint>";
			case NkSLBaseType::NK_SLBaseType_Isampler_Cube:
				return "texturecube<int>";
			case NkSLBaseType::NK_SLBaseType_Usampler_Cube:
				return "texturecube<uint>";
			case NkSLBaseType::NK_SLBaseType_Isampler_2D_Array:
				return "texture2d_array<int>";
			case NkSLBaseType::NK_SLBaseType_Usampler_2D_Array:
				return "texture2d_array<uint>";
			case NkSLBaseType::NK_SLBaseType_Isampler_Cube_Array:
				return "texturecube_array<int>";
			case NkSLBaseType::NK_SLBaseType_Usampler_Cube_Array:
				return "texturecube_array<uint>";
			case NkSLBaseType::NK_SLBaseType_Image_1D:
				return "texture1d<float, access::read_write>";
			case NkSLBaseType::NK_SLBaseType_Iimage_1D:
				return "texture1d<int, access::read_write>";
			case NkSLBaseType::NK_SLBaseType_Uimage_1D:
				return "texture1d<uint, access::read_write>";
			case NkSLBaseType::NK_SLBaseType_Image_3D:
				return "texture3d<float, access::read_write>";
			case NkSLBaseType::NK_SLBaseType_Iimage_3D:
				return "texture3d<int, access::read_write>";
			case NkSLBaseType::NK_SLBaseType_Uimage_3D:
				return "texture3d<uint, access::read_write>";
			case NkSLBaseType::NK_SLBaseType_Image_Cube:
				return "texturecube<float, access::read_write>";
			case NkSLBaseType::NK_SLBaseType_Iimage_Cube:
				return "texturecube<int, access::read_write>";
			case NkSLBaseType::NK_SLBaseType_Uimage_Cube:
				return "texturecube<uint, access::read_write>";
			case NkSLBaseType::NK_SLBaseType_Image_2D_Array:
				return "texture2d_array<float, access::read_write>";
			case NkSLBaseType::NK_SLBaseType_Iimage_2D_Array:
				return "texture2d_array<int, access::read_write>";
			case NkSLBaseType::NK_SLBaseType_Uimage_2D_Array:
				return "texture2d_array<uint, access::read_write>";
			default:
				return "float";
		}
	}

	NkString NkSLCodeGen_MSL::TypeToMSL(NkSLTypeNode *t) {
		if (!t)
			return "void";
		if (t->baseType == NkSLBaseType::NK_SLBaseType_Struct)
			return t->typeName;
		NkString s = BaseTypeToMSL(t->baseType);
		if (t->arraySize > 0) {
			char buf[32];
			nkentseu::NkSnprintf(buf, sizeof(buf), "[%u]", t->arraySize);
			s = "array<" + s + ", " + NkString(buf + 1, t->arraySize) + ">";
		}
		return s;
	}

	NkString NkSLCodeGen_MSL::BuiltinToMSL(const NkString &name, NkSLStage stage) {
		// NB: le membre position des structs IO s'appelle `_position` et le param
		// d'entrée `_in` (cf GenInputOutputStructs / BuildEntryPointSignature).
		if (name == "gl_Position")
			return "out._position";
		if (name == "gl_FragCoord")
			return "_in._position";
		if (name == "gl_FragDepth")
			return "out.depth";
		if (name == "gl_VertexID")
			return "vertex_id";
		if (name == "gl_InstanceID")
			return "instance_id";
		if (name == "gl_FrontFacing")
			return "front_facing";
		// Compute : renvoyer le NOM DU PARAMÈTRE (pas l'attribut). Ces params sont
		// déclarés dans BuildEntryPointSignature : _thread_pos_in_grid, etc.
		if (name == "gl_LocalInvocationID")
			return "_thread_pos_in_group";
		if (name == "gl_GlobalInvocationID")
			return "_thread_pos_in_grid";
		if (name == "gl_WorkGroupID")
			return "_threadgroup_pos_in_grid";
		return name;
	}

	NkString NkSLCodeGen_MSL::AddressSpaceFor(NkSLStorageQual s) {
		switch (s) {
			case NkSLStorageQual::NK_SLStorageQual_Uniform:
				return "constant";
			case NkSLStorageQual::NK_SLStorageQual_Buffer:
				return "device";
			case NkSLStorageQual::NK_SLStorageQual_Push_Constant:
				return "constant";
			case NkSLStorageQual::NK_SLStorageQual_Shared:
			case NkSLStorageQual::NK_SLStorageQual_Workgroup:
				return "threadgroup";
			default:
				return "thread";
		}
	}

	NkString NkSLCodeGen_MSL::IntrinsicToMSL(const NkString &name) {
		if (name == "mix")
			return "mix"; // MSL supporte mix() nativement
		if (name == "fract")
			return "fract"; // MSL aussi
		if (name == "mod")
			return "fmod";
		if (name == "inversesqrt")
			return "rsqrt";
		// (13/11/2026) les reinterpretations de bits (le traceur : indices au bit pres)
		if (name == "floatBitsToInt")
			return "as_type<int>";
		if (name == "intBitsToFloat" || name == "uintBitsToFloat")
			return "as_type<float>";
		if (name == "dFdx")
			return "dfdx";
		if (name == "dFdy")
			return "dfdy";
		if (name == "discard")
			return "discard_fragment()";
		return name;
	}

	// =============================================================================
	NkSLCompileResult NkSLCodeGen_MSL::Generate(NkSLProgramNode *ast, NkSLStage stage, const NkSLCompileOptions &opts) {
		mOpts = &opts;
		mStage = stage;
		mOutput = "";
		mErrors.Clear();
		CollectDecls(ast);
		GenProgram(ast);

		NkSLCompileResult res;
		res.success = mErrors.Empty();
		res.source = mOutput;
		res.target = NkSLTarget::NK_SLTarget_MSL;
		res.stage = stage;
		res.errors = mErrors;
		res.warnings = mWarnings;
		for (uint32 i = 0; i < (uint32)res.source.Size(); i++)
			res.bytecode.PushBack((uint8)res.source[i]);
		return res;
	}

	void NkSLCodeGen_MSL::GenProgram(NkSLProgramNode *prog) {
		EmitLine("// Generated by NkSL Shader Compiler");
		EmitLine("// Target: MSL 2.0+");
		EmitLine("#include <metal_stdlib>");
		EmitLine("using namespace metal;");
		EmitNewLine();

		// Structs
		for (auto *child : prog->children) {
			if (child && child->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Struct)
				GenStruct(static_cast<NkSLStructDeclNode *>(child));
		}

		// Structs in/out déterministes (implémentées dans NkSLCodeGenHLSL_Structs.cpp)
		GenInputOutputStructs();

		// Fonctions helper (non-entry)
		for (auto *child : prog->children) {
			if (child && child->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Function) {
				auto *fn = static_cast<NkSLFunctionDeclNode *>(child);
				if (!fn->isEntry && fn->name != "main")
					GenFunction(fn);
			}
		}

		// Entry point
		for (auto *child : prog->children) {
			if (child && child->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Function) {
				auto *fn = static_cast<NkSLFunctionDeclNode *>(child);
				if (fn->isEntry || fn->name == "main")
					GenFunction(fn);
			}
		}
	}

	void NkSLCodeGen_MSL::GenStruct(NkSLStructDeclNode *s) {
		EmitLine("struct " + s->name);
		EmitLine("{");
		IndentPush();
		for (auto *m : s->members)
			EmitLine(TypeToMSL(m->type) + " " + m->name + ";");
		IndentPop();
		EmitLine("};");
		EmitNewLine();
	}

	void NkSLCodeGen_MSL::GenFunction(NkSLFunctionDeclNode *fn) {
		// Entry point Metal
		if (fn->isEntry || fn->name == "main") {
			// Passe depth-only (fragment sans sortie couleur ni depth explicite) → void
			bool isDepthOnly = (mStage == NkSLStage::NK_SLStage_Fragment) && mOutputVars.Empty() && !mWritesDepth;
			NkString outType = (mStage == NkSLStage::NK_SLStage_Vertex)						? "VertexOut"
							   : (mStage == NkSLStage::NK_SLStage_Fragment && !isDepthOnly) ? "FragOut"
																							: "void";
			NkString sig = BuildEntryPointSignature(fn);
			EmitLine(sig);
			EmitLine("{");
			IndentPush();
			if (outType != "void")
				EmitLine(outType + " out;");
			if (fn->body) {
				for (auto *s : fn->body->children)
					GenStmt(s);
			}
			if (mStage != NkSLStage::NK_SLStage_Compute && outType != "void")
				EmitLine("return out;");
			IndentPop();
			EmitLine("}");
			EmitNewLine();
			return;
		}

		// Fonction régulière
		NkString sig = TypeToMSL(fn->returnType) + " " + fn->name + "(";
		for (uint32 i = 0; i < (uint32)fn->params.Size(); i++) {
			auto *p = fn->params[i];
			if (i > 0)
				sig += ", ";
			if (p->storage == NkSLStorageQual::NK_SLStorageQual_Inout)
				sig += "thread ";
			sig += TypeToMSL(p->type);
			if (p->storage == NkSLStorageQual::NK_SLStorageQual_Out ||
				p->storage == NkSLStorageQual::NK_SLStorageQual_Inout)
				sig += "&";
			if (!p->name.Empty())
				sig += " " + p->name;
		}
		sig += ")";
		if (!fn->body) {
			EmitLine(sig + ";");
			return;
		}
		EmitLine(sig);
		GenStmt(fn->body);
		EmitNewLine();
	}

	void NkSLCodeGen_MSL::GenStmt(NkSLNode *node) {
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
				NkString line = (v->isConst ? "const " : "") + TypeToMSL(v->type) + " " + v->name;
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
						init = TypeToMSL(vd->type) + " " + vd->name;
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
				EmitLine("discard_fragment();");
				break;
			default:
				break;
		}
	}

	NkString NkSLCodeGen_MSL::GenExpr(NkSLNode *node) {
		if (!node)
			return "";
		switch (node->kind) {
			case NkSLNodeKind::NK_SLNodeKind_Expr_Literal:
				return LiteralToStr(static_cast<NkSLLiteralNode *>(node));
			case NkSLNodeKind::NK_SLNodeKind_Expr_Ident: {
				auto *id = static_cast<NkSLIdentNode *>(node);
				const NkString &nm = id->name;
				// Builtins (gl_*) : mapping dédié (out._position, thread_position_in_grid…).
				if (nm.Size() > 3 && nm[0] == 'g' && nm[1] == 'l' && nm[2] == '_')
					return BuiltinToMSL(nm, mStage);
				// En MSL, les in/out deviennent des membres de structs : une variable
				// d'ENTRÉE se lit `_in.NAME`, une variable de SORTIE s'écrit `out.NAME`.
				// (Sans ça, le code référençait des identifiants hors portée -> MSL invalide.)
				for (uint32 i = 0; i < mInputVars.Size(); i++)
					if (mInputVars[i] && mInputVars[i]->name == nm)
						return "_in." + nm;
				for (uint32 i = 0; i < mOutputVars.Size(); i++)
					if (mOutputVars[i] && mOutputVars[i]->name == nm)
						return "out." + nm;
				// Locaux / uniformes / alias de blocs : nom inchangé.
				return BuiltinToMSL(nm, mStage);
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

	NkString NkSLCodeGen_MSL::GenCall(NkSLCallNode *call) {
		NkString name = call->calleeExpr ? GenExpr(call->calleeExpr) : call->callee;
		name = IntrinsicToMSL(name);

		// texture(sampler, uv) → sampler_tex.sample(sampler_smp, uv)
		if (name == "texture" && call->args.Size() >= 2) {
			NkString texName = GenExpr(call->args[0]);
			NkString coord = GenExpr(call->args[1]);
			return texName + "_tex.sample(" + texName + "_smp, " + coord + ")";
		}
		// textureLod(s, uv, lod) → s_tex.sample(s_smp, uv, level(lod))
		if (name == "textureLod" && call->args.Size() >= 3) {
			NkString t = GenExpr(call->args[0]);
			return t + "_tex.sample(" + t + "_smp, " + GenExpr(call->args[1]) + ", level(" + GenExpr(call->args[2]) +
				   "))";
		}
		// textureGrad(s, uv, dPdx, dPdy) → s_tex.sample(s_smp, uv, gradient2d(dPdx, dPdy))
		if (name == "textureGrad" && call->args.Size() >= 4) {
			NkString t = GenExpr(call->args[0]);
			return t + "_tex.sample(" + t + "_smp, " + GenExpr(call->args[1]) + ", gradient2d(" +
				   GenExpr(call->args[2]) + ", " + GenExpr(call->args[3]) + "))";
		}
		// texelFetch(s, coord, lod) → s_tex.read(uint2(coord), lod)
		if (name == "texelFetch" && call->args.Size() >= 2) {
			NkString t = GenExpr(call->args[0]);
			NkString lod = (call->args.Size() >= 3) ? GenExpr(call->args[2]) : NkString("0");
			return t + "_tex.read(uint2(" + GenExpr(call->args[1]) + "), " + lod + ")";
		}
		// imageLoad(img, coord) → img_tex.read(uint2(coord))
		// ⚠️ chemin MSL NATIF (fallback) : coord supposé 2D. Pour image3D/array,
		//    utiliser le chemin SPIRV-Cross (preferSpirvCrossForMSL = true par défaut).
		if (name == "imageLoad" && call->args.Size() >= 2) {
			NkString t = GenExpr(call->args[0]);
			return t + "_tex.read(uint2(" + GenExpr(call->args[1]) + "))";
		}
		// imageStore(img, coord, val) → img_tex.write(val, uint2(coord))
		if (name == "imageStore" && call->args.Size() >= 3) {
			NkString t = GenExpr(call->args[0]);
			return t + "_tex.write(" + GenExpr(call->args[2]) + ", uint2(" + GenExpr(call->args[1]) + "))";
		}

		NkString args;
		for (uint32 i = 0; i < (uint32)call->args.Size(); i++) {
			if (i > 0)
				args += ", ";
			args += GenExpr(call->args[i]);
		}

		// Constructeurs : vec4(x,y,z,w) → float4(x,y,z,w)
		NkString mapped = name;
		if (name == "vec2" || name == "vec3" || name == "vec4")
			mapped = "float" + name.SubStr(3);
		if (name == "ivec2" || name == "ivec3" || name == "ivec4")
			mapped = "int" + name.SubStr(4);
		if (name == "uvec2" || name == "uvec3" || name == "uvec4")
			mapped = "uint" + name.SubStr(4);
		if (name == "mat4")
			mapped = "float4x4";
		if (name == "mat3")
			mapped = "float3x3";
		if (name == "mat2")
			mapped = "float2x2";

		return mapped + "(" + args + ")";
	}

	// =============================================================================
	// LiteralToStr MSL
	// =============================================================================
	NkString NkSLCodeGen_MSL::LiteralToStr(NkSLLiteralNode *lit) {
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
				NkString s(buf);
				bool hasDot = false;
				for (int i = 0; buf[i]; i++)
					if (buf[i] == '.' || buf[i] == 'e')
						hasDot = true;
				if (!hasDot)
					s += ".0";
				return s + "f";
			}
			case NkSLBaseType::NK_SLBaseType_Bool:
				return lit->boolVal ? "true" : "false";
			default:
				return "0";
		}
	}

	// =============================================================================
	// CollectDecls MSL
	// =============================================================================
	void NkSLCodeGen_MSL::CollectDecls(NkSLProgramNode *prog) {
		mInputVars.Clear();
		mOutputVars.Clear();
		mUniformVars.Clear();
		mBufferDecls.Clear();
		mWritesDepth = false;
		for (auto *child : prog->children) {
			if (!child)
				continue;
			switch (child->kind) {
				case NkSLNodeKind::NK_SLNodeKind_Decl_Input:
					mInputVars.PushBack(static_cast<NkSLVarDeclNode *>(child));
					break;
				case NkSLNodeKind::NK_SLNodeKind_Decl_Output:
					mOutputVars.PushBack(static_cast<NkSLVarDeclNode *>(child));
					break;
				case NkSLNodeKind::NK_SLNodeKind_Decl_Uniform_Block:
				case NkSLNodeKind::NK_SLNodeKind_Decl_Push_Constant:
				case NkSLNodeKind::NK_SLNodeKind_Decl_Storage_Block:
					mBufferDecls.PushBack(static_cast<NkSLBlockDeclNode *>(child));
					break;
				case NkSLNodeKind::NK_SLNodeKind_Decl_Var: {
					auto *v = static_cast<NkSLVarDeclNode *>(child);
					if (v->storage == NkSLStorageQual::NK_SLStorageQual_Uniform)
						mUniformVars.PushBack(v);
					break;
				}
				case NkSLNodeKind::NK_SLNodeKind_Decl_Function:
					if (mStage == NkSLStage::NK_SLStage_Fragment && ScanWritesDepthMSL(child))
						mWritesDepth = true;
					break;
				default:
					break;
			}
		}
	}

	// =============================================================================
	// GenDecl + GenVarDecl MSL
	// =============================================================================
	void NkSLCodeGen_MSL::GenDecl(NkSLNode *node) {
		if (!node)
			return;
		switch (node->kind) {
			case NkSLNodeKind::NK_SLNodeKind_Decl_Struct:
				GenStruct(static_cast<NkSLStructDeclNode *>(node));
				break;
			case NkSLNodeKind::NK_SLNodeKind_Decl_Function:
				GenFunction(static_cast<NkSLFunctionDeclNode *>(node));
				break;
			case NkSLNodeKind::NK_SLNodeKind_Decl_Var:
				GenVarDecl(static_cast<NkSLVarDeclNode *>(node), false);
				break;
			default:
				break;
		}
	}

	void NkSLCodeGen_MSL::GenVarDecl(NkSLVarDeclNode *v, bool inStruct) {
		if (!v || !v->type)
			return;
		if (!inStruct && !v->isConst)
			return; // les buffers/uniformes gérés via entry point sig
		NkString line = (v->isConst ? "constant " : "") + TypeToMSL(v->type) + " " + v->name;
		if (v->initializer)
			line += " = " + GenExpr(v->initializer);
		EmitLine(line + ";");
	}

} // namespace nkentseu