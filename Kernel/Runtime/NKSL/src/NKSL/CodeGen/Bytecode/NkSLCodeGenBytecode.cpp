// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkSLCodeGenBytecode.cpp — AST NkSL → bytecode NkSLByteProgram
// =============================================================================
#include "NKSL/CodeGen/Bytecode/NkSLCodeGenBytecode.h"
#include "NKSL/CodeGen/NkSLCodeGen.h" // NkSLBaseTypeComponents, NkSLBaseTypeSize

namespace nkentseu {

	// ── Helpers bas niveau ───────────────────────────────────────────────────
	uint16 NkSLCodeGenBytecode::AllocReg() {
		return mNextReg++;
	}

	int32 NkSLCodeGenBytecode::AddConst(const NkSLValue &v) {
		mProg->constants.PushBack(v);
		return (int32)mProg->constants.Size() - 1;
	}

	void NkSLCodeGenBytecode::Emit(NkSLOp op, uint16 a, uint16 b, uint16 c, int32 imm, uint8 aux) {
		NkSLInstr in;
		in.op = op;
		in.a = a;
		in.b = b;
		in.c = c;
		in.imm = imm;
		in.aux = aux;
		mProg->code.PushBack(in);
	}

	void NkSLCodeGenBytecode::Error(uint32 line, const NkString &msg) {
		mErr->PushBack({line, 0, "", msg, true});
	}

	// ── std140 : alignement / taille d'un type de base ───────────────────────
	static void Std140(NkSLBaseType t, uint32 &align, uint32 &size) {
		switch (t) {
			case NkSLBaseType::NK_SLBaseType_Float:
			case NkSLBaseType::NK_SLBaseType_Int:
			case NkSLBaseType::NK_SLBaseType_Uint:
			case NkSLBaseType::NK_SLBaseType_Bool:
				align = 4;
				size = 4;
				break;
			case NkSLBaseType::NK_SLBaseType_Vec2:
			case NkSLBaseType::NK_SLBaseType_Ivec2:
				align = 8;
				size = 8;
				break;
			case NkSLBaseType::NK_SLBaseType_Vec3:
			case NkSLBaseType::NK_SLBaseType_Ivec3:
				align = 16;
				size = 12;
				break;
			case NkSLBaseType::NK_SLBaseType_Vec4:
			case NkSLBaseType::NK_SLBaseType_Ivec4:
				align = 16;
				size = 16;
				break;
			case NkSLBaseType::NK_SLBaseType_Mat3:
				align = 16;
				size = 48;
				break;
			case NkSLBaseType::NK_SLBaseType_Mat4:
				align = 16;
				size = 64;
				break;
			default:
				align = 4;
				size = 4;
				break;
		}
	}

	static inline uint32 AlignUp(uint32 v, uint32 a) {
		return (v + (a - 1)) & ~(a - 1);
	}

	static inline uint8 CompOf(NkSLBaseType t) {
		return (uint8)NkSLBaseTypeComponents(t);
	}

	// =============================================================================
	// Collecte des symboles (in/out/uniform/sampler) + offsets
	// =============================================================================
	void NkSLCodeGenBytecode::CollectSymbols(NkSLProgramNode *ast, NkSLStage stage) {
		uint32 inOff = 0, outOff = 0;
		uint32 samplerIdx = 0;

		// gl_Position (builtin de sortie VERTEX) : RÉSERVÉ en outputs[0..3]. Les
		// varyings déclarés démarrent donc à l'offset 4. Contrat hôte (Software) :
		//   position = outputs[0..3] ; attrs[k] = outputs[4+k].
		if (stage == NkSLStage::NK_SLStage_Vertex) {
			Sym s;
			s.kind = SymKind::NK_SymKind_Output;
			s.type = NkSLBaseType::NK_SLBaseType_Vec4;
			s.offset = 0;
			s.count = 4;
			mSyms["gl_Position"] = s;
			NkSLVMSymbol sym;
			sym.name = "gl_Position";
			sym.offset = 0;
			sym.count = 4;
			sym.location = 0;
			mProg->outputs.PushBack(sym);
			outOff = 4;
		}

		for (auto *child : ast->children) {
			if (!child)
				continue;

			// Variables globales in/out
			if (child->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Var ||
				child->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Input ||
				child->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Output) {
				auto *v = static_cast<NkSLVarDeclNode *>(child);
				if (!v->type)
					continue;
				NkSLBaseType bt = v->type->baseType;

				if (NkSLTypeIsSampler(bt)) {
					Sym s;
					s.kind = SymKind::NK_SymKind_Sampler;
					s.type = bt;
					s.offset = samplerIdx;
					s.isShadow = (bt == NkSLBaseType::NK_SLBaseType_Sampler_2D_Shadow ||
								  bt == NkSLBaseType::NK_SLBaseType_Sampler_Cube_Shadow ||
								  bt == NkSLBaseType::NK_SLBaseType_Sampler_2D_Array_Shadow);
					if (v->binding.HasBinding())
						s.offset = (uint32)v->binding.binding;
					mSyms[v->name] = s;
					NkSLVMSampler smp;
					smp.name = v->name;
					smp.index = s.offset;
					smp.isShadow = s.isShadow;
					mProg->samplers.PushBack(smp);
					samplerIdx = s.offset + 1;
					continue;
				}

				uint8 comp = CompOf(bt);
				if (v->storage == NkSLStorageQual::NK_SLStorageQual_In) {
					Sym s;
					s.kind = SymKind::NK_SymKind_Input;
					s.type = bt;
					s.offset = inOff;
					s.count = comp;
					mSyms[v->name] = s;
					NkSLVMSymbol sym;
					sym.name = v->name;
					sym.offset = inOff;
					sym.count = comp;
					sym.location = (uint32)(v->binding.HasLocation() ? v->binding.location : 0);
					mProg->inputs.PushBack(sym);
					inOff += comp;
				} else if (v->storage == NkSLStorageQual::NK_SLStorageQual_Out) {
					Sym s;
					s.kind = SymKind::NK_SymKind_Output;
					s.type = bt;
					s.offset = outOff;
					s.count = comp;
					mSyms[v->name] = s;
					NkSLVMSymbol sym;
					sym.name = v->name;
					sym.offset = outOff;
					sym.count = comp;
					sym.location = (uint32)(v->binding.HasLocation() ? v->binding.location : 0);
					mProg->outputs.PushBack(sym);
					outOff += comp;
				}
				continue;
			}

			// Bloc UBO : instance + membres std140
			if (child->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Uniform_Block ||
				child->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Push_Constant) {
				auto *b = static_cast<NkSLBlockDeclNode *>(child);
				// Push constants (@push) traités comme un bloc uniforme, marqués set=0xFFFF
				// (l'hôte remplit ce blob depuis PushConstants, pas depuis un descriptor set).
				const bool isPush = (child->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Push_Constant) ||
									(b->storage == NkSLStorageQual::NK_SLStorageQual_Push_Constant);
				const uint16 blockIdx = (uint16)mProg->uboBlocks.Size();
				{
					NkSLUBOBlock ub;
					ub.set = isPush ? (uint16)0xFFFFu : (uint16)b->binding.set;
					ub.binding = isPush ? (uint16)0u : (uint16)b->binding.binding;
					mProg->uboBlocks.PushBack(ub);
				}
				if (!b->instanceName.Empty()) {
					mUboInstance = b->instanceName;
					Sym inst;
					inst.kind = SymKind::NK_SymKind_UBO_Instance;
					inst.block = blockIdx;
					mSyms[b->instanceName] = inst;
				}
				uint32 cursor = 0; // byteOffset std140 DANS ce bloc (reset par bloc)
				for (auto *m : b->members) {
					if (!m || !m->type)
						continue;
					NkSLBaseType bt = m->type->baseType;
					uint32 al, sz;
					Std140(bt, al, sz);
					cursor = AlignUp(cursor, al);
					Sym s;
					s.kind = SymKind::NK_SymKind_Uniform;
					s.type = bt;
					s.offset = cursor;
					s.count = CompOf(bt);
					s.block = blockIdx;
					// clé qualifiée "instance.membre" ET nom court
					if (!b->instanceName.Empty())
						mSyms[b->instanceName + "." + m->name] = s;
					mSyms[m->name] = s;
					NkSLVMSymbol sym;
					sym.name = m->name;
					sym.offset = cursor;
					sym.count = CompOf(bt);
					mProg->uniforms.PushBack(sym);
					cursor += sz;
				}
			}
		}

		mProg->inputFloats = inOff;
		mProg->outputFloats = outOff;
	}

	NkSLFunctionDeclNode *NkSLCodeGenBytecode::FindEntry(NkSLProgramNode *ast, NkSLStage stage) {
		NkSLFunctionDeclNode *fallbackMain = nullptr;
		for (auto *child : ast->children) {
			if (child && child->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Function) {
				auto *fn = static_cast<NkSLFunctionDeclNode *>(child);
				if (fn->isEntry)
					return fn;
				if (fn->name == "main")
					fallbackMain = fn;
			}
		}
		return fallbackMain;
	}

	// ── Tables builtins / constructeurs / swizzle ────────────────────────────
	int32 NkSLCodeGenBytecode::ParseSwizzle(const NkString &s) {
		if (s.Empty() || s.Size() > 4)
			return -1;
		uint8 idx[4] = {0xFF, 0xFF, 0xFF, 0xFF};
		for (usize i = 0; i < s.Size(); ++i) {
			char c = s.CStr()[i];
			switch (c) {
				case 'x':
				case 'r':
				case 's':
					idx[i] = 0;
					break;
				case 'y':
				case 'g':
				case 't':
					idx[i] = 1;
					break;
				case 'z':
				case 'b':
				case 'p':
					idx[i] = 2;
					break;
				case 'w':
				case 'a':
				case 'q':
					idx[i] = 3;
					break;
				default:
					return -1;
			}
		}
		return NkSLMakeSwizzle(idx[0], idx[1], idx[2], idx[3]);
	}

	NkSLOp NkSLCodeGenBytecode::BuiltinOp(const NkString &n) {
		if (n == "dot")
			return NkSLOp::NK_SLOp_Op_Dot;
		if (n == "any")
			return NkSLOp::NK_SLOp_Op_Any;
		if (n == "all")
			return NkSLOp::NK_SLOp_Op_All;
		if (n == "lessThan")
			return NkSLOp::NK_SLOp_Op_Cmp_Lt;
		if (n == "greaterThan")
			return NkSLOp::NK_SLOp_Op_Cmp_Gt;
		if (n == "lessThanEqual")
			return NkSLOp::NK_SLOp_Op_Cmp_Le;
		if (n == "greaterThanEqual")
			return NkSLOp::NK_SLOp_Op_Cmp_Ge;
		if (n == "equal")
			return NkSLOp::NK_SLOp_Op_Cmp_Eq;
		if (n == "notEqual")
			return NkSLOp::NK_SLOp_Op_Cmp_Ne;
		if (n == "cross")
			return NkSLOp::NK_SLOp_Op_Cross;
		if (n == "normalize")
			return NkSLOp::NK_SLOp_Op_Normalize;
		if (n == "length")
			return NkSLOp::NK_SLOp_Op_Length;
		if (n == "distance")
			return NkSLOp::NK_SLOp_Op_Distance;
		if (n == "reflect")
			return NkSLOp::NK_SLOp_Op_Reflect;
		if (n == "mix")
			return NkSLOp::NK_SLOp_Op_Mix;
		if (n == "lerp")
			return NkSLOp::NK_SLOp_Op_Mix;
		if (n == "clamp")
			return NkSLOp::NK_SLOp_Op_Clamp;
		if (n == "saturate")
			return NkSLOp::NK_SLOp_Op_Saturate;
		if (n == "step")
			return NkSLOp::NK_SLOp_Op_Step;
		if (n == "smoothstep")
			return NkSLOp::NK_SLOp_Op_Smoothstep;
		if (n == "pow")
			return NkSLOp::NK_SLOp_Op_Pow;
		if (n == "sqrt")
			return NkSLOp::NK_SLOp_Op_Sqrt;
		if (n == "inversesqrt")
			return NkSLOp::NK_SLOp_Op_Invsqrt;
		if (n == "abs")
			return NkSLOp::NK_SLOp_Op_Abs;
		if (n == "sign")
			return NkSLOp::NK_SLOp_Op_Sign;
		if (n == "floor")
			return NkSLOp::NK_SLOp_Op_Floor;
		if (n == "ceil")
			return NkSLOp::NK_SLOp_Op_Ceil;
		if (n == "fract")
			return NkSLOp::NK_SLOp_Op_Fract;
		if (n == "min")
			return NkSLOp::NK_SLOp_Op_Min;
		if (n == "max")
			return NkSLOp::NK_SLOp_Op_Max;
		if (n == "exp")
			return NkSLOp::NK_SLOp_Op_Exp;
		if (n == "log")
			return NkSLOp::NK_SLOp_Op_Log;
		if (n == "exp2")
			return NkSLOp::NK_SLOp_Op_Exp_2;
		if (n == "log2")
			return NkSLOp::NK_SLOp_Op_Log_2;
		if (n == "sin")
			return NkSLOp::NK_SLOp_Op_Sin;
		if (n == "cos")
			return NkSLOp::NK_SLOp_Op_Cos;
		if (n == "tan")
			return NkSLOp::NK_SLOp_Op_Tan;
		if (n == "asin")
			return NkSLOp::NK_SLOp_Op_Asin;
		if (n == "acos")
			return NkSLOp::NK_SLOp_Op_Acos;
		if (n == "atan")
			return NkSLOp::NK_SLOp_Op_Atan;
		if (n == "radians")
			return NkSLOp::NK_SLOp_Op_Radians;
		if (n == "degrees")
			return NkSLOp::NK_SLOp_Op_Degrees;
		if (n == "transpose")
			return NkSLOp::NK_SLOp_Op_Transpose;
		if (n == "inverse")
			return NkSLOp::NK_SLOp_Op_Inverse;
		return NkSLOp::NK_SLOp_Op_Nop;
	}

	uint8 NkSLCodeGenBytecode::ConstructorCount(const NkString &n) {
		if (n == "float" || n == "int" || n == "uint" || n == "bool")
			return 1;
		if (n == "vec2" || n == "ivec2")
			return 2;
		if (n == "vec3" || n == "ivec3")
			return 3;
		if (n == "vec4" || n == "ivec4")
			return 4;
		if (n == "mat3")
			return 9;
		if (n == "mat4")
			return 16;
		return 0;
	}

	NkSLBaseType NkSLCodeGenBytecode::TypeFromCtor(const NkString &n) {
		if (n == "vec2")
			return NkSLBaseType::NK_SLBaseType_Vec2;
		if (n == "vec3")
			return NkSLBaseType::NK_SLBaseType_Vec3;
		if (n == "vec4")
			return NkSLBaseType::NK_SLBaseType_Vec4;
		if (n == "mat3")
			return NkSLBaseType::NK_SLBaseType_Mat3;
		if (n == "mat4")
			return NkSLBaseType::NK_SLBaseType_Mat4;
		return NkSLBaseType::NK_SLBaseType_Float;
	}

	// =============================================================================
	// Expressions
	// =============================================================================
	uint16 NkSLCodeGenBytecode::GenExpr(NkSLNode *n, uint8 *outCount) {
		uint8 dummy;
		if (!outCount)
			outCount = &dummy;
		*outCount = 1;
		if (!n) {
			uint16 r = AllocReg();
			Emit(NkSLOp::NK_SLOp_Op_Loadk, r, 0, 0, AddConst(NkSLValue::Scalar(0.f)));
			return r;
		}

		switch (n->kind) {
			case NkSLNodeKind::NK_SLNodeKind_Expr_Literal: {
				auto *lit = static_cast<NkSLLiteralNode *>(n);
				float val = (lit->baseType == NkSLBaseType::NK_SLBaseType_Bool) ? (lit->boolVal ? 1.f : 0.f)
							: (lit->baseType == NkSLBaseType::NK_SLBaseType_Int ||
							   lit->baseType == NkSLBaseType::NK_SLBaseType_Uint)
								? (float)lit->intVal
								: (float)lit->floatVal;
				uint16 r = AllocReg();
				Emit(NkSLOp::NK_SLOp_Op_Loadk, r, 0, 0, AddConst(NkSLValue::Scalar(val)));
				*outCount = 1;
				return r;
			}
			case NkSLNodeKind::NK_SLNodeKind_Expr_Ident: {
				auto *id = static_cast<NkSLIdentNode *>(n);
				// Built-ins vertex fournis par l'hôte (env.vertexID / instanceID).
				if (id->name == "gl_VertexID") {
					uint16 r = AllocReg();
					Emit(NkSLOp::NK_SLOp_Op_Load_Vid, r);
					*outCount = 1;
					return r;
				}
				if (id->name == "gl_InstanceID") {
					uint16 r = AllocReg();
					Emit(NkSLOp::NK_SLOp_Op_Load_Iid, r);
					*outCount = 1;
					return r;
				}
				auto *s = mSyms.Find(id->name);
				if (!s) {
					Error(n->line, NkString("symbole inconnu: ") + id->name);
					return AllocReg();
				}
				if (s->kind == SymKind::NK_SymKind_Local) {
					*outCount = s->count;
					return s->reg;
				}
				if (s->kind == SymKind::NK_SymKind_Input) {
					uint16 r = AllocReg();
					Emit(NkSLOp::NK_SLOp_Op_Load_In, r, 0, 0, (int32)s->offset, s->count);
					*outCount = s->count;
					return r;
				}
				if (s->kind == SymKind::NK_SymKind_Uniform) {
					uint16 r = AllocReg();
					Emit(NkSLOp::NK_SLOp_Op_Load_Uni, r, 0, s->block, (int32)s->offset, s->count);
					*outCount = s->count;
					return r;
				}
				Error(n->line, NkString("identifiant non chargeable: ") + id->name);
				return AllocReg();
			}
			case NkSLNodeKind::NK_SLNodeKind_Expr_Member: {
				auto *m = static_cast<NkSLMemberNode *>(n);
				// ubo.field ?
				if (m->object && m->object->kind == NkSLNodeKind::NK_SLNodeKind_Expr_Ident) {
					auto *obj = static_cast<NkSLIdentNode *>(m->object);
					auto *os = mSyms.Find(obj->name);
					if (os && os->kind == SymKind::NK_SymKind_UBO_Instance) {
						auto *fs = mSyms.Find(obj->name + "." + m->member);
						if (!fs)
							fs = mSyms.Find(m->member);
						if (fs) {
							uint16 r = AllocReg();
							Emit(NkSLOp::NK_SLOp_Op_Load_Uni, r, 0, fs->block, (int32)fs->offset, fs->count);
							*outCount = fs->count;
							return r;
						}
					}
				}
				// sinon : swizzle
				uint8 oc;
				uint16 ro = GenExpr(m->object, &oc);
				int32 mask = ParseSwizzle(m->member);
				if (mask < 0) {
					Error(n->line, NkString("membre invalide: ") + m->member);
					*outCount = oc;
					return ro;
				}
				uint16 r = AllocReg();
				uint32 nc = NkSLSwizzleCount(mask);
				Emit(NkSLOp::NK_SLOp_Op_Swizzle, r, ro, 0, mask, (uint8)nc);
				*outCount = (uint8)nc;
				return r;
			}
			case NkSLNodeKind::NK_SLNodeKind_Expr_Binary: {
				auto *b = static_cast<NkSLBinaryNode *>(n);
				uint8 lc, rc;
				uint16 lr = GenExpr(b->left, &lc);
				uint16 rr = GenExpr(b->right, &rc);
				uint16 r = AllocReg();
				NkSLOp op = NkSLOp::NK_SLOp_Op_Add;
				uint8 oc = lc >= rc ? lc : rc;
				const NkString &o = b->op;
				if (o == "+")
					op = NkSLOp::NK_SLOp_Op_Add;
				else if (o == "-")
					op = NkSLOp::NK_SLOp_Op_Sub;
				else if (o == "*") { // mat*vec / mat*mat -> MATMUL si une matrice
					bool lm = (lc == 9 || lc == 16), rm = (rc == 9 || rc == 16);
					if (lm || rm) {
						op = NkSLOp::NK_SLOp_Op_Matmul;
						oc = lm ? (lc == 16 ? 4 : 3) : rc;
						if (lm && rm)
							oc = lc;
					} else
						op = NkSLOp::NK_SLOp_Op_Mul;
				} else if (o == "/")
					op = NkSLOp::NK_SLOp_Op_Div;
				else if (o == "%")
					op = NkSLOp::NK_SLOp_Op_Mod;
				else if (o == "<") {
					op = NkSLOp::NK_SLOp_Op_Lt;
					oc = 1;
				} else if (o == ">") {
					op = NkSLOp::NK_SLOp_Op_Gt;
					oc = 1;
				} else if (o == "<=") {
					op = NkSLOp::NK_SLOp_Op_Le;
					oc = 1;
				} else if (o == ">=") {
					op = NkSLOp::NK_SLOp_Op_Ge;
					oc = 1;
				} else if (o == "==") {
					op = NkSLOp::NK_SLOp_Op_Eq;
					oc = 1;
				} else if (o == "!=") {
					op = NkSLOp::NK_SLOp_Op_Ne;
					oc = 1;
				} else if (o == "&&") {
					op = NkSLOp::NK_SLOp_Op_And;
					oc = 1;
				} else if (o == "||") {
					op = NkSLOp::NK_SLOp_Op_Or;
					oc = 1;
				}
				Emit(op, r, lr, rr);
				*outCount = oc;
				return r;
			}
			case NkSLNodeKind::NK_SLNodeKind_Expr_Unary: {
				auto *u = static_cast<NkSLUnaryNode *>(n);
				uint8 oc;
				uint16 rr = GenExpr(u->operand, &oc);
				// ++ / -- : modifient EN PLACE le registre de l'opérande (un local
				// renvoie son propre registre via GenExpr) — indispensable pour les
				// boucles for, sinon la variable ne change jamais (boucle infinie).
				if (u->op == "++" || u->op == "--") {
					uint16 kreg = AllocReg();
					Emit(NkSLOp::NK_SLOp_Op_Loadk, kreg, 0, 0, AddConst(NkSLValue::Scalar(1.f)));
					NkSLOp aop = (u->op == "++") ? NkSLOp::NK_SLOp_Op_Add : NkSLOp::NK_SLOp_Op_Sub;
					if (u->prefix) {
						Emit(aop, rr, rr, kreg);
						*outCount = oc;
						return rr;
					}
					uint16 old = AllocReg();
					Emit(NkSLOp::NK_SLOp_Op_MOV, old, rr); // postfix : valeur d'avant
					Emit(aop, rr, rr, kreg);
					*outCount = oc;
					return old;
				}
				uint16 r = AllocReg();
				if (u->op == "-")
					Emit(NkSLOp::NK_SLOp_Op_Neg, r, rr);
				else if (u->op == "!") {
					Emit(NkSLOp::NK_SLOp_Op_Not, r, rr);
					oc = 1;
				} else
					Emit(NkSLOp::NK_SLOp_Op_MOV, r, rr);
				*outCount = oc;
				return r;
			}
			case NkSLNodeKind::NK_SLNodeKind_Expr_Ternary: {
				// cond ? a : b  -> via sauts
				uint8 cc;
				uint16 cr = GenExpr(n->children.Size() > 0 ? n->children[0] : nullptr, &cc);
				uint16 res = AllocReg();
				Emit(NkSLOp::NK_SLOp_Op_Jz, 0, cr, 0, 0);
				int32 jzPos = (int32)mProg->code.Size() - 1;
				uint8 ac;
				uint16 ar = GenExpr(n->children.Size() > 1 ? n->children[1] : nullptr, &ac);
				Emit(NkSLOp::NK_SLOp_Op_MOV, res, ar);
				Emit(NkSLOp::NK_SLOp_Op_Jmp, 0, 0, 0, 0);
				int32 jmpPos = (int32)mProg->code.Size() - 1;
				mProg->code[jzPos].imm = (int32)mProg->code.Size();
				uint8 bc;
				uint16 br = GenExpr(n->children.Size() > 2 ? n->children[2] : nullptr, &bc);
				Emit(NkSLOp::NK_SLOp_Op_MOV, res, br);
				mProg->code[jmpPos].imm = (int32)mProg->code.Size();
				*outCount = ac;
				return res;
			}
			case NkSLNodeKind::NK_SLNodeKind_Expr_Call: {
				auto *call = static_cast<NkSLCallNode *>(n);
				const NkString &name = call->callee;
				// Texture sampling
				if (name == "texture" || name == "textureLod") {
					// arg0 = sampler ident, arg1 = uv
					int samp = 0;
					bool shadow = false;
					if (call->args.Size() > 0 && call->args[0]->kind == NkSLNodeKind::NK_SLNodeKind_Expr_Ident) {
						auto *sid = static_cast<NkSLIdentNode *>(call->args[0]);
						auto *ss = mSyms.Find(sid->name);
						if (ss) {
							samp = (int)ss->offset;
							shadow = ss->isShadow;
						}
					}
					uint8 uc;
					uint16 uvr = GenExpr(call->args.Size() > 1 ? call->args[1] : nullptr, &uc);
					uint16 r = AllocReg();
					if (shadow) {
						Emit(NkSLOp::NK_SLOp_Op_Tex_Sample_Shadow, r, uvr, 0, samp);
						*outCount = 1;
					} else {
						Emit(NkSLOp::NK_SLOp_Op_Tex_Sample, r, uvr, 0, samp);
						*outCount = 4;
					}
					return r;
				}
				if (name == "textureSize") {
					int samp = 0;
					if (call->args.Size() > 0 && call->args[0]->kind == NkSLNodeKind::NK_SLNodeKind_Expr_Ident) {
						auto *ss = mSyms.Find(static_cast<NkSLIdentNode *>(call->args[0])->name);
						if (ss)
							samp = (int)ss->offset;
					}
					uint16 r = AllocReg();
					Emit(NkSLOp::NK_SLOp_Op_Tex_Size, r, 0, 0, samp);
					*outCount = 2;
					return r;
				}
				// Constructeur vecN/matN
				uint8 ctorCount = ConstructorCount(name);
				if (ctorCount) {
					// 1. Évaluer TOUS les args d'abord (GenExpr alloue des registres
					//    en interne → ne PAS capturer 'base' avant, sinon les MOV ne
					//    sont pas contigus et CONSTRUCT lit les mauvais registres).
					NkVector<uint16> argRegs;
					for (auto *a : call->args) {
						uint8 ac;
						uint16 ar = GenExpr(a, &ac);
						(void)ac;
						argRegs.PushBack(ar);
					}
					// 2. Bloc de registres CONTIGUS : MOV chaque arg dedans.
					uint16 base = mNextReg;
					for (usize i = 0; i < argRegs.Size(); ++i) {
						uint16 dst = AllocReg();
						Emit(NkSLOp::NK_SLOp_Op_MOV, dst, argRegs[i]);
					}
					uint16 r = AllocReg();
					Emit(NkSLOp::NK_SLOp_Op_Construct, r, base, 0, (int32)call->args.Size(), ctorCount);
					*outCount = ctorCount;
					return r;
				}
				// Builtin
				NkSLOp bop = BuiltinOp(name);
				if (bop != NkSLOp::NK_SLOp_Op_Nop) {
					uint8 c0 = 1, c1 = 1, c2 = 1;
					uint16 r0 = 0, r1 = 0, r2 = 0;
					if (call->args.Size() > 0)
						r0 = GenExpr(call->args[0], &c0);
					if (call->args.Size() > 1)
						r1 = GenExpr(call->args[1], &c1);
					if (call->args.Size() > 2)
						r2 = GenExpr(call->args[2], &c2);
					uint16 r = AllocReg();
					// 3 args : 3e opérande passé via imm (=registre)
					if (call->args.Size() > 2)
						Emit(bop, r, r0, r1, (int32)r2);
					else
						Emit(bop, r, r0, r1);
					// count résultat : scalaire pour dot/length/distance, sinon count arg0
					*outCount = (bop == NkSLOp::NK_SLOp_Op_Dot || bop == NkSLOp::NK_SLOp_Op_Length ||
								 bop == NkSLOp::NK_SLOp_Op_Distance || bop == NkSLOp::NK_SLOp_Op_Any ||
								 bop == NkSLOp::NK_SLOp_Op_All)
									? 1
									: c0;
					return r;
				}
				// Dérivées écran (dFdx/dFdy/fwidth) : incalculables en VM par-pixel (pas de voisins)
				// → stub (0 pour dFdx/dFdy, ε pour fwidth), même count que l'argument. Débloque la compil.
				if (name == "dFdx" || name == "dFdy" || name == "fwidth" || name == "isnan" || name == "isinf") {
					uint8 ac = 1;
					if (call->args.Size() > 0) {
						uint16 tmp = GenExpr(call->args[0], &ac);
						(void)tmp;
					}
					NkSLValue z;
					z.count = ac ? ac : 1;
					for (uint8 i = 0; i < z.count; ++i)
						z.v[i] = (name == "fwidth") ? 1e-3f : 0.f; // isnan/isinf → false(0)
					int32 k = AddConst(z);
					uint16 r = AllocReg();
					Emit(NkSLOp::NK_SLOp_Op_Loadk, r, 0, 0, k);
					*outCount = z.count;
					return r;
				}
				// E4 : fonction utilisateur → INLINING au site d'appel (pas de pile d'appels).
				if (NkSLFunctionDeclNode *fn = FindFunc(name)) {
					NkVector<uint16> argRegs;
					NkVector<uint8> argCounts;
					for (auto *a : call->args) {
						uint8 ac;
						uint16 ar = GenExpr(a, &ac);
						argRegs.PushBack(ar);
						argCounts.PushBack(ac);
					}
					const usize scope = mSyms.Size();
					for (uint32 i = 0; i < (uint32)fn->params.Size() && i < (uint32)argRegs.Size(); ++i) {
						Sym s;
						s.kind = SymKind::NK_SymKind_Local;
						s.reg = argRegs[i];
						s.count = argCounts[i];
						s.type =
							fn->params[i]->type ? fn->params[i]->type->baseType : NkSLBaseType::NK_SLBaseType_Float;
						mSyms.Push(fn->params[i]->name, s); // masque l'externe le temps de l'inline
					}
					uint16 resReg = AllocReg();
					mInline.PushBack(InlineFrame{resReg, {}});
					GenStmt(fn->body);
					{
						InlineFrame &fr = mInline[mInline.Size() - 1];
						for (int32 j : fr.retJumps)
							mProg->code[(usize)j].imm = (int32)mProg->code.Size();
					}
					mInline.PopBack();
					mSyms.Truncate(scope);
					*outCount = fn->returnType ? CompOf(fn->returnType->baseType) : 1;
					return resReg;
				}
				Error(n->line, NkString("fonction non supportée (VM): ") + name);
				return AllocReg();
			}
			case NkSLNodeKind::NK_SLNodeKind_Expr_Cast: {
				auto *c = static_cast<NkSLCastNode *>(n);
				return GenExpr(c->expr, outCount); // cast numérique : no-op (tout est float)
			}
			case NkSLNodeKind::NK_SLNodeKind_Expr_Index: {
				auto *ix = static_cast<NkSLIndexNode *>(n);
				uint8 ac;
				uint16 ar = GenExpr(ix->array, &ac);
				uint8 ic;
				uint16 ir = GenExpr(ix->index, &ic);
				uint16 r = AllocReg();
				Emit(NkSLOp::NK_SLOp_Op_Index, r, ar, ir);
				*outCount = (ac == 16) ? 4 : (ac == 9 ? 3 : 1);
				return r;
			}
			case NkSLNodeKind::NK_SLNodeKind_Expr_Assign: {
				auto *as = static_cast<NkSLAssignNode *>(n);
				uint8 rc;
				uint16 rr = GenExpr(as->rhs, &rc);
				GenAssign(as->lhs, rr, rc);
				*outCount = rc;
				return rr;
			}
			default:
				Error(n->line, "noeud expression non supporté (VM)");
				return AllocReg();
		}
	}

	// =============================================================================
	// Assignation
	// =============================================================================
	void NkSLCodeGenBytecode::GenAssign(NkSLNode *lhs, uint16 rhsReg, uint8 rhsCount) {
		if (!lhs)
			return;
		if (lhs->kind == NkSLNodeKind::NK_SLNodeKind_Expr_Ident) {
			auto *id = static_cast<NkSLIdentNode *>(lhs);
			auto *s = mSyms.Find(id->name);
			if (!s) {
				Error(lhs->line, NkString("affectation symbole inconnu: ") + id->name);
				return;
			}
			if (s->kind == SymKind::NK_SymKind_Output) {
				Emit(NkSLOp::NK_SLOp_Op_Store_Out, 0, rhsReg, 0, (int32)s->offset, s->count);
				return;
			}
			if (s->kind == SymKind::NK_SymKind_Local) {
				Emit(NkSLOp::NK_SLOp_Op_MOV, s->reg, rhsReg);
				return;
			}
			Error(lhs->line, NkString("affectation non supportée: ") + id->name);
			return;
		}
		if (lhs->kind == NkSLNodeKind::NK_SLNodeKind_Expr_Member) {
			auto *m = static_cast<NkSLMemberNode *>(lhs);
			// swizzle d'un local : out.xyz = ... ou v.xy = ...
			if (m->object && m->object->kind == NkSLNodeKind::NK_SLNodeKind_Expr_Ident) {
				auto *obj = static_cast<NkSLIdentNode *>(m->object);
				auto *os = mSyms.Find(obj->name);
				int32 mask = ParseSwizzle(m->member);
				if (os && os->kind == SymKind::NK_SymKind_Local && mask >= 0) {
					Emit(NkSLOp::NK_SLOp_Op_Write_Comp, os->reg, rhsReg, 0, mask, (uint8)NkSLSwizzleCount(mask));
					return;
				}
				// out.xyz : charger via reg de travail non géré -> TODO (rare). Fallback store complet.
				if (os && os->kind == SymKind::NK_SymKind_Output && mask >= 0) {
					Emit(NkSLOp::NK_SLOp_Op_Store_Out, 0, rhsReg, 0, (int32)os->offset, (uint8)NkSLSwizzleCount(mask));
					return;
				}
			}
		}
		Error(lhs->line, "cible d'affectation non supportée (VM)");
	}

	// =============================================================================
	// Statements
	// =============================================================================
	void NkSLCodeGenBytecode::GenStmt(NkSLNode *n) {
		if (!n)
			return;
		switch (n->kind) {
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Block:
				for (auto *c : n->children)
					GenStmt(c);
				break;
			case NkSLNodeKind::NK_SLNodeKind_Decl_Var: {
				auto *v = static_cast<NkSLVarDeclNode *>(n);
				uint16 reg = AllocReg();
				Sym s;
				s.kind = SymKind::NK_SymKind_Local;
				s.reg = reg;
				s.type = v->type ? v->type->baseType : NkSLBaseType::NK_SLBaseType_Float;
				s.count = v->type ? CompOf(v->type->baseType) : 1;
				if (v->initializer) {
					uint8 ic;
					uint16 ir = GenExpr(v->initializer, &ic);
					Emit(NkSLOp::NK_SLOp_Op_MOV, reg, ir);
					s.count = ic;
				}
				mSyms[v->name] = s;
				break;
			}
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Expr:
				if (n->children.Size() > 0) {
					uint8 c;
					GenExpr(n->children[0], &c);
				}
				break;
			case NkSLNodeKind::NK_SLNodeKind_Expr_Assign: {
				uint8 c;
				GenExpr(n, &c);
				break;
			}
			case NkSLNodeKind::NK_SLNodeKind_Stmt_If: {
				auto *f = static_cast<NkSLIfNode *>(n);
				uint8 cc;
				uint16 cr = GenExpr(f->condition, &cc);
				Emit(NkSLOp::NK_SLOp_Op_Jz, 0, cr, 0, 0);
				int32 jz = (int32)mProg->code.Size() - 1;
				GenStmt(f->thenBranch);
				if (f->elseBranch) {
					Emit(NkSLOp::NK_SLOp_Op_Jmp, 0, 0, 0, 0);
					int32 jmp = (int32)mProg->code.Size() - 1;
					mProg->code[jz].imm = (int32)mProg->code.Size();
					GenStmt(f->elseBranch);
					mProg->code[jmp].imm = (int32)mProg->code.Size();
				} else {
					mProg->code[jz].imm = (int32)mProg->code.Size();
				}
				break;
			}
			case NkSLNodeKind::NK_SLNodeKind_Stmt_For: {
				auto *fr = static_cast<NkSLForNode *>(n);
				if (fr->init)
					GenStmt(fr->init);
				int32 top = (int32)mProg->code.Size();
				int32 jz = -1;
				if (fr->condition) {
					uint8 cc;
					uint16 cr = GenExpr(fr->condition, &cc);
					Emit(NkSLOp::NK_SLOp_Op_Jz, 0, cr, 0, 0);
					jz = (int32)mProg->code.Size() - 1;
				}
				GenStmt(fr->body);
				if (fr->increment) {
					uint8 c;
					GenExpr(fr->increment, &c);
				}
				Emit(NkSLOp::NK_SLOp_Op_Jmp, 0, 0, 0, top);
				if (jz >= 0)
					mProg->code[jz].imm = (int32)mProg->code.Size();
				break;
			}
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Return: {
				if (!mInline.Empty()) {
					// Dans une fonction inlinée : évaluer la valeur, MOV vers le registre résultat,
					// puis saut vers la fin de l'inline (fixé après génération du corps).
					auto *ret = static_cast<NkSLReturnNode *>(n);
					if (ret->value) {
						uint8 rc;
						uint16 rr = GenExpr(ret->value, &rc);
						Emit(NkSLOp::NK_SLOp_Op_MOV, mInline[mInline.Size() - 1].resultReg, rr);
					}
					Emit(NkSLOp::NK_SLOp_Op_Jmp, 0, 0, 0, 0);
					mInline[mInline.Size() - 1].retJumps.PushBack((int32)mProg->code.Size() - 1);
				} else {
					Emit(NkSLOp::NK_SLOp_Op_Ret); // entrée (main void) : fin du shader
				}
				break;
			}
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Discard:
				Emit(NkSLOp::NK_SLOp_Op_Discard);
				break;
			default:
				// statements non gérés : ignorés (best-effort MVP)
				break;
		}
	}

	// =============================================================================
	// Entrée
	// =============================================================================
	NkSLFunctionDeclNode *NkSLCodeGenBytecode::FindFunc(const NkString &name) {
		for (auto *f : mFuncs)
			if (f->name == name)
				return f;
		return nullptr;
	}

	bool NkSLCodeGenBytecode::Generate(NkSLProgramNode *ast, NkSLStage stage, NkSLByteProgram &out,
									   NkVector<NkSLCompileError> &errors) {
		mProg = &out;
		mErr = &errors;
		mNextReg = 0;
		mSyms.Clear();
		out.stage = stage;

		CollectSymbols(ast, stage);
		NkSLFunctionDeclNode *entry = FindEntry(ast, stage);
		if (!entry || !entry->body) {
			Error(0, "VM: fonction d'entrée introuvable");
			return false;
		}

		// E4 : collecter les fonctions utilisateur (hors entrée) pour l'inlining au site d'appel.
		mFuncs.Clear();
		mInline.Clear();
		for (auto *child : ast->children)
			if (child && child->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Function) {
				auto *fn = static_cast<NkSLFunctionDeclNode *>(child);
				if (fn != entry && fn->body)
					mFuncs.PushBack(fn);
			}

		// Constantes/variables GLOBALES (const hors fonction : PI, seuils…) : générées comme
		// locaux au tout début du shader → disponibles pour toute la fonction d'entrée + inlines.
		for (auto *child : ast->children)
			if (child && child->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Var)
				GenStmt(child);

		GenStmt(entry->body);
		Emit(NkSLOp::NK_SLOp_Op_Ret);
		out.regCount = mNextReg;
		return errors.Empty();
	}

} // namespace nkentseu
