// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkSLSymbolTable.cpp
// =============================================================================
#include "NKSL/Frontend/NkSLSymbolTable.h"

namespace nkentseu {

	// =============================================================================
	// NkSLResolvedType
	// =============================================================================
	uint32 NkSLResolvedType::ComponentCount() const {
		switch (base) {
			case NkSLBaseType::NK_SLBaseType_Bool:
			case NkSLBaseType::NK_SLBaseType_Int:
			case NkSLBaseType::NK_SLBaseType_Uint:
			case NkSLBaseType::NK_SLBaseType_Float:
			case NkSLBaseType::NK_SLBaseType_Double:
			case NkSLBaseType::NK_SLBaseType_Half: // FP16 natif (additif)
				return 1;
			case NkSLBaseType::NK_SLBaseType_Ivec2:
			case NkSLBaseType::NK_SLBaseType_Uvec2:
			case NkSLBaseType::NK_SLBaseType_Vec2:
			case NkSLBaseType::NK_SLBaseType_Dvec2:
				return 2;
			case NkSLBaseType::NK_SLBaseType_Ivec3:
			case NkSLBaseType::NK_SLBaseType_Uvec3:
			case NkSLBaseType::NK_SLBaseType_Vec3:
			case NkSLBaseType::NK_SLBaseType_Dvec3:
				return 3;
			case NkSLBaseType::NK_SLBaseType_Ivec4:
			case NkSLBaseType::NK_SLBaseType_Uvec4:
			case NkSLBaseType::NK_SLBaseType_Vec4:
			case NkSLBaseType::NK_SLBaseType_Dvec4:
				return 4;
			case NkSLBaseType::NK_SLBaseType_Mat2:
				return 4;
			case NkSLBaseType::NK_SLBaseType_Mat3:
				return 9;
			case NkSLBaseType::NK_SLBaseType_Mat4:
				return 16;
			default:
				return 0;
		}
	}

	NkSLBaseType NkSLResolvedType::ScalarBase() const {
		if (base >= NkSLBaseType::NK_SLBaseType_Ivec2 && base <= NkSLBaseType::NK_SLBaseType_Ivec4)
			return NkSLBaseType::NK_SLBaseType_Int;
		if (base >= NkSLBaseType::NK_SLBaseType_Uvec2 && base <= NkSLBaseType::NK_SLBaseType_Uvec4)
			return NkSLBaseType::NK_SLBaseType_Uint;
		if (base >= NkSLBaseType::NK_SLBaseType_Vec2 && base <= NkSLBaseType::NK_SLBaseType_Vec4)
			return NkSLBaseType::NK_SLBaseType_Float;
		if (base >= NkSLBaseType::NK_SLBaseType_Dvec2 && base <= NkSLBaseType::NK_SLBaseType_Dvec4)
			return NkSLBaseType::NK_SLBaseType_Double;
		if (base >= NkSLBaseType::NK_SLBaseType_Mat2 && base <= NkSLBaseType::NK_SLBaseType_Mat4)
			return NkSLBaseType::NK_SLBaseType_Float;
		if (base >= NkSLBaseType::NK_SLBaseType_Dmat2 && base <= NkSLBaseType::NK_SLBaseType_Dmat4)
			return NkSLBaseType::NK_SLBaseType_Double;
		return base;
	}

	NkSLResolvedType NkSLResolvedType::FromNode(NkSLTypeNode *t) {
		if (!t)
			return Void();
		NkSLResolvedType r;
		r.base = t->baseType;
		r.typeName = t->typeName;
		r.arraySize = t->arraySize;
		r.isUnsized = t->isUnsized;
		return r;
	}

	// =============================================================================
	// NkSLScope
	// =============================================================================
	NkSLSymbol *NkSLScope::Find(const NkString &name) {
		auto *p = symbols.Find(name);
		if (p)
			return p;
		if (parent)
			return parent->Find(name);
		return nullptr;
	}

	bool NkSLScope::Define(const NkSLSymbol &sym) {
		if (symbols.Find(sym.name))
			return false; // déjà défini dans ce scope
		symbols[sym.name] = sym;
		return true;
	}

	bool NkSLScope::Has(const NkString &name) const {
		return symbols.Find(name) != nullptr;
	}

	// =============================================================================
	// NkSLSymbolTable
	// =============================================================================
	NkSLSymbolTable::NkSLSymbolTable() {
		// Scope global
		auto *global = new NkSLScope();
		mScopes.PushBack(global);
		mCurrent = global;
		RegisterBuiltins();
	}

	void NkSLSymbolTable::PushScope(bool isFunction, bool isLoop, NkSLResolvedType returnType) {
		auto *scope = new NkSLScope();
		scope->parent = mCurrent;
		scope->isFunction = isFunction;
		scope->isLoop = isLoop;
		scope->returnType = returnType;
		mScopes.PushBack(scope);
		mCurrent = scope;
	}

	void NkSLSymbolTable::PopScope() {
		if (!mCurrent || !mCurrent->parent)
			return;
		mCurrent = mCurrent->parent;
	}

	bool NkSLSymbolTable::Define(const NkSLSymbol &sym) {
		return mCurrent->Define(sym);
	}

	NkSLSymbol *NkSLSymbolTable::Resolve(const NkString &name) {
		return mCurrent->Find(name);
	}

	const NkSLFunctionOverload *NkSLSymbolTable::ResolveFunction(const NkString &name,
																 const NkVector<NkSLResolvedType> &argTypes) {
		NkSLSymbol *sym = Resolve(name);
		if (!sym || sym->kind != NkSLSymbolKind::NK_SLSymbolKind_Function &&
						sym->kind != NkSLSymbolKind::NK_SLSymbolKind_Builtin_Func)
			return nullptr;

		// Chercher la meilleure surcharge
		const NkSLFunctionOverload *best = nullptr;
		uint32 bestScore = UINT32_MAX;

		for (auto &overload : sym->overloads) {
			if (overload.paramTypes.Size() != argTypes.Size())
				continue;
			uint32 score = 0;
			bool valid = true;
			for (uint32 i = 0; i < (uint32)argTypes.Size(); i++) {
				if (argTypes[i] == overload.paramTypes[i]) {
					// Correspondance exacte
				} else if (IsImplicitlyConvertible(argTypes[i], overload.paramTypes[i])) {
					score += 10; // conversion implicite
				} else {
					valid = false;
					break;
				}
			}
			if (valid && score < bestScore) {
				bestScore = score;
				best = &overload;
			}
		}

		// Si aucune surcharge exacte, essayer les fonctions génériques (genType)
		// Pour les builtins comme abs(float), abs(vec2), abs(vec3)... on accepte
		// si le premier paramètre est numérique et que la signature a 1 param
		if (!best && sym->overloads.Size() > 0 && sym->overloads[0].isBuiltin) {
			auto &first = sym->overloads[0];
			if (argTypes.Size() == first.paramTypes.Size()) {
				bool compatible = true;
				for (uint32 i = 0; i < (uint32)argTypes.Size(); i++) {
					if (!argTypes[i].IsNumeric() && !argTypes[i].IsSampler()) {
						compatible = false;
						break;
					}
				}
				if (compatible)
					best = &first;
			}
		}

		return best;
	}

	bool NkSLSymbolTable::IsInLoop() const {
		NkSLScope *s = mCurrent;
		while (s) {
			if (s->isLoop)
				return true;
			if (s->isFunction)
				return false;
			s = s->parent;
		}
		return false;
	}

	NkSLResolvedType NkSLSymbolTable::CurrentReturnType() const {
		NkSLScope *s = mCurrent;
		while (s) {
			if (s->isFunction)
				return s->returnType;
			s = s->parent;
		}
		return NkSLResolvedType::Void();
	}

	bool NkSLSymbolTable::IsInFunction() const {
		NkSLScope *s = mCurrent;
		while (s) {
			if (s->isFunction)
				return true;
			s = s->parent;
		}
		return false;
	}

	// =============================================================================
	// Compatibilité de types
	// =============================================================================
	bool NkSLSymbolTable::IsAssignable(const NkSLResolvedType &from, const NkSLResolvedType &to) {
		if (from == to)
			return true;
		return IsImplicitlyConvertible(from, to);
	}

	bool NkSLSymbolTable::IsImplicitlyConvertible(const NkSLResolvedType &from, const NkSLResolvedType &to) {
		// int → float, int → uint (avec warning), float → double
		if (from.base == NkSLBaseType::NK_SLBaseType_Int && to.base == NkSLBaseType::NK_SLBaseType_Float)
			return true;
		if (from.base == NkSLBaseType::NK_SLBaseType_Int && to.base == NkSLBaseType::NK_SLBaseType_Uint)
			return true;
		if (from.base == NkSLBaseType::NK_SLBaseType_Float && to.base == NkSLBaseType::NK_SLBaseType_Double)
			return true;
		if (from.base == NkSLBaseType::NK_SLBaseType_Int && to.base == NkSLBaseType::NK_SLBaseType_Double)
			return true;
		// ivec → vec (même dimension)
		if (from.base == NkSLBaseType::NK_SLBaseType_Ivec2 && to.base == NkSLBaseType::NK_SLBaseType_Vec2)
			return true;
		if (from.base == NkSLBaseType::NK_SLBaseType_Ivec3 && to.base == NkSLBaseType::NK_SLBaseType_Vec3)
			return true;
		if (from.base == NkSLBaseType::NK_SLBaseType_Ivec4 && to.base == NkSLBaseType::NK_SLBaseType_Vec4)
			return true;
		return false;
	}

	uint32 NkSLSymbolTable::VectorSize(NkSLBaseType t) {
		switch (t) {
			case NkSLBaseType::NK_SLBaseType_Ivec2:
			case NkSLBaseType::NK_SLBaseType_Uvec2:
			case NkSLBaseType::NK_SLBaseType_Vec2:
			case NkSLBaseType::NK_SLBaseType_Dvec2:
				return 2;
			case NkSLBaseType::NK_SLBaseType_Ivec3:
			case NkSLBaseType::NK_SLBaseType_Uvec3:
			case NkSLBaseType::NK_SLBaseType_Vec3:
			case NkSLBaseType::NK_SLBaseType_Dvec3:
				return 3;
			case NkSLBaseType::NK_SLBaseType_Ivec4:
			case NkSLBaseType::NK_SLBaseType_Uvec4:
			case NkSLBaseType::NK_SLBaseType_Vec4:
			case NkSLBaseType::NK_SLBaseType_Dvec4:
				return 4;
			default:
				return 1;
		}
	}

	NkSLResolvedType NkSLSymbolTable::BinaryResultType(const NkString &op, const NkSLResolvedType &lhs,
													   const NkSLResolvedType &rhs) {
		// Opérateurs de comparaison → bool
		if (op == "==" || op == "!=" || op == "<" || op == ">" || op == "<=" || op >= "<=")
			return NkSLResolvedType::Bool();

		// Opérateurs logiques → bool
		if (op == "&&" || op == "||")
			return NkSLResolvedType::Bool();

		// Arithmétique
		if (lhs == rhs)
			return lhs;

		// scalar op vector → vector
		if (rhs.IsVector() && lhs.IsScalar())
			return rhs;
		if (lhs.IsVector() && rhs.IsScalar())
			return lhs;

		// scalar op matrix → matrix
		if (rhs.IsMatrix() && lhs.IsScalar())
			return rhs;
		if (lhs.IsMatrix() && rhs.IsScalar())
			return lhs;

		// matrix * vector (vec4 = mat4 * vec4)
		if (op == "*") {
			if (lhs.base == NkSLBaseType::NK_SLBaseType_Mat4 && rhs.base == NkSLBaseType::NK_SLBaseType_Vec4)
				return NkSLResolvedType::Vec4();
			if (lhs.base == NkSLBaseType::NK_SLBaseType_Mat3 && rhs.base == NkSLBaseType::NK_SLBaseType_Vec3)
				return NkSLResolvedType::Vec3();
			if (lhs.base == NkSLBaseType::NK_SLBaseType_Mat4 && rhs.base == NkSLBaseType::NK_SLBaseType_Mat4)
				return NkSLResolvedType::Mat4();
			if (lhs.base == NkSLBaseType::NK_SLBaseType_Mat3 && rhs.base == NkSLBaseType::NK_SLBaseType_Mat3)
				return NkSLResolvedType::Mat3();
		}

		// int op float → float
		if (IsImplicitlyConvertible(lhs, rhs))
			return rhs;
		if (IsImplicitlyConvertible(rhs, lhs))
			return lhs;

		return lhs; // fallback
	}

	// =============================================================================
	// Enregistrement des builtins GLSL
	// =============================================================================
	void NkSLSymbolTable::RegisterBuiltins() {
		RegisterBuiltinVars();
		RegisterBuiltinFunctions();
	}

	void NkSLSymbolTable::RegisterBuiltinVars() {
		auto defVar = [&](const NkString &name, NkSLBaseType type) {
			NkSLSymbol sym;
			sym.name = name;
			sym.kind = NkSLSymbolKind::NK_SLSymbolKind_Builtin_Var;
			sym.type.base = type;
			mCurrent->Define(sym);
		};
		defVar("gl_Position", NkSLBaseType::NK_SLBaseType_Vec4);
		defVar("gl_FragCoord", NkSLBaseType::NK_SLBaseType_Vec4);
		defVar("gl_FragDepth", NkSLBaseType::NK_SLBaseType_Float);
		defVar("gl_VertexID", NkSLBaseType::NK_SLBaseType_Int);
		defVar("gl_InstanceID", NkSLBaseType::NK_SLBaseType_Int);
		defVar("gl_FrontFacing", NkSLBaseType::NK_SLBaseType_Bool);
		defVar("gl_LocalInvocationID", NkSLBaseType::NK_SLBaseType_Uvec3);
		// (13/11/2026, plan RTX etape 2) les drapeaux et les types d'impact du lancer de rayons en ligne (uint) ;
		// le generateur GLSL Vulkan les ecrit avec les noms gl_*EXT
		defVar("RAY_FLAG_NONE", NkSLBaseType::NK_SLBaseType_Uint);
		defVar("RAY_FLAG_OPAQUE", NkSLBaseType::NK_SLBaseType_Uint);
		defVar("RAY_FLAG_NO_OPAQUE", NkSLBaseType::NK_SLBaseType_Uint);
		defVar("RAY_FLAG_TERMINATE_ON_FIRST_HIT", NkSLBaseType::NK_SLBaseType_Uint);
		defVar("RAY_FLAG_SKIP_CLOSEST_HIT", NkSLBaseType::NK_SLBaseType_Uint);
		defVar("RAY_FLAG_CULL_BACK_FACING", NkSLBaseType::NK_SLBaseType_Uint);
		defVar("RAY_FLAG_CULL_FRONT_FACING", NkSLBaseType::NK_SLBaseType_Uint);
		defVar("RAY_QUERY_COMMITTED_NONE", NkSLBaseType::NK_SLBaseType_Uint);
		defVar("RAY_QUERY_COMMITTED_TRIANGLE", NkSLBaseType::NK_SLBaseType_Uint);
		defVar("RAY_QUERY_CANDIDATE_TRIANGLE", NkSLBaseType::NK_SLBaseType_Uint);
		defVar("gl_GlobalInvocationID", NkSLBaseType::NK_SLBaseType_Uvec3);
		defVar("gl_WorkGroupID", NkSLBaseType::NK_SLBaseType_Uvec3);
		defVar("gl_WorkGroupSize", NkSLBaseType::NK_SLBaseType_Uvec3);
		defVar("gl_NumWorkGroups", NkSLBaseType::NK_SLBaseType_Uvec3);
		defVar("gl_PointSize", NkSLBaseType::NK_SLBaseType_Float);
		defVar("gl_ClipDistance", NkSLBaseType::NK_SLBaseType_Float); // array
		defVar("gl_Layer", NkSLBaseType::NK_SLBaseType_Int);
		defVar("gl_ViewportIndex", NkSLBaseType::NK_SLBaseType_Int);
	}

	// Nom GLSL d'un type de base (pour les constructeurs)
	static const char *BaseTypeNameGLSL(NkSLBaseType t) {
		switch (t) {
			case NkSLBaseType::NK_SLBaseType_Vec2:
				return "vec2";
			case NkSLBaseType::NK_SLBaseType_Vec3:
				return "vec3";
			case NkSLBaseType::NK_SLBaseType_Vec4:
				return "vec4";
			case NkSLBaseType::NK_SLBaseType_Ivec2:
				return "ivec2";
			case NkSLBaseType::NK_SLBaseType_Ivec3:
				return "ivec3";
			case NkSLBaseType::NK_SLBaseType_Ivec4:
				return "ivec4";
			case NkSLBaseType::NK_SLBaseType_Uvec2:
				return "uvec2";
			case NkSLBaseType::NK_SLBaseType_Uvec3:
				return "uvec3";
			case NkSLBaseType::NK_SLBaseType_Uvec4:
				return "uvec4";
			case NkSLBaseType::NK_SLBaseType_Mat2:
				return "mat2";
			case NkSLBaseType::NK_SLBaseType_Mat3:
				return "mat3";
			case NkSLBaseType::NK_SLBaseType_Mat4:
				return "mat4";
			case NkSLBaseType::NK_SLBaseType_Float:
				return "float";
			case NkSLBaseType::NK_SLBaseType_Int:
				return "int";
			case NkSLBaseType::NK_SLBaseType_Uint:
				return "uint";
			case NkSLBaseType::NK_SLBaseType_Bool:
				return "bool";
			default:
				return "unknown";
		}
	}

	void NkSLSymbolTable::RegisterBuiltinFunctions() {
		// Helper pour enregistrer une surcharge builtin
		auto defFunc = [&](const NkString &name, std::initializer_list<NkSLBaseType> params, NkSLBaseType ret) {
			// Construire la surcharge d'abord.
			NkSLFunctionOverload ov;
			ov.isBuiltin = true;
			ov.returnType.base = ret;
			for (auto p : params) {
				NkSLResolvedType pt;
				pt.base = p;
				ov.paramTypes.PushBack(pt);
			}
			// NE PAS faire Define()+re-Find()+deref : NkUnorderedMap peut rehasher dans
			// operator[] (Define) et le Find suivant retourne intermittemment null ->
			// SIGSEGV. Ajouter au symbole existant (pointeur frais) sinon construire le
			// symbole COMPLET et l'inserer une seule fois.
			NkSLSymbol *existing = mCurrent->symbols.Find(name);
			if (existing) {
				existing->overloads.PushBack(ov);
			} else {
				NkSLSymbol sym;
				sym.name = name;
				sym.kind = NkSLSymbolKind::NK_SLSymbolKind_Builtin_Func;
				sym.overloads.PushBack(ov);
				mCurrent->Define(sym);
			}
		};

		// Utiliser un type générique "genType" représenté par FLOAT
		// Les surcharges pour vec2/vec3/vec4 sont enregistrées séparément
		// (dans la résolution on accepte tout type numérique pour les builtins)

		// ── Trigonométrie ─────────────────────────────────────────────────────────
		for (auto t : {NkSLBaseType::NK_SLBaseType_Float, NkSLBaseType::NK_SLBaseType_Vec2,
					   NkSLBaseType::NK_SLBaseType_Vec3, NkSLBaseType::NK_SLBaseType_Vec4}) {
			defFunc("radians", {t}, t);
			defFunc("degrees", {t}, t);
			defFunc("sin", {t}, t);
			defFunc("cos", {t}, t);
			defFunc("tan", {t}, t);
			defFunc("asin", {t}, t);
			defFunc("acos", {t}, t);
			defFunc("atan", {t}, t);
			defFunc("atan", {t, t}, t); // atan(y, x)
			defFunc("sinh", {t}, t);
			defFunc("cosh", {t}, t);
			defFunc("tanh", {t}, t);
			defFunc("asinh", {t}, t);
			defFunc("acosh", {t}, t);
			defFunc("atanh", {t}, t);
		}

		// ── Exponentielle ─────────────────────────────────────────────────────────
		for (auto t : {NkSLBaseType::NK_SLBaseType_Float, NkSLBaseType::NK_SLBaseType_Vec2,
					   NkSLBaseType::NK_SLBaseType_Vec3, NkSLBaseType::NK_SLBaseType_Vec4}) {
			defFunc("pow", {t, t}, t);
			defFunc("exp", {t}, t);
			defFunc("log", {t}, t);
			defFunc("exp2", {t}, t);
			defFunc("log2", {t}, t);
			defFunc("sqrt", {t}, t);
			defFunc("inversesqrt", {t}, t);
		}

		// ── Fonctions courantes ────────────────────────────────────────────────────
		for (auto t :
			 {NkSLBaseType::NK_SLBaseType_Float, NkSLBaseType::NK_SLBaseType_Vec2, NkSLBaseType::NK_SLBaseType_Vec3,
			  NkSLBaseType::NK_SLBaseType_Vec4, NkSLBaseType::NK_SLBaseType_Int, NkSLBaseType::NK_SLBaseType_Ivec2,
			  NkSLBaseType::NK_SLBaseType_Ivec3, NkSLBaseType::NK_SLBaseType_Ivec4}) {
			defFunc("abs", {t}, t);
			defFunc("sign", {t}, t);
			defFunc("min", {t, t}, t);
			defFunc("max", {t, t}, t);
		}
		for (auto t : {NkSLBaseType::NK_SLBaseType_Float, NkSLBaseType::NK_SLBaseType_Vec2,
					   NkSLBaseType::NK_SLBaseType_Vec3, NkSLBaseType::NK_SLBaseType_Vec4}) {
			defFunc("floor", {t}, t);
			defFunc("trunc", {t}, t);
			defFunc("round", {t}, t);
			defFunc("roundEven", {t}, t);
			defFunc("ceil", {t}, t);
			defFunc("fract", {t}, t);
			defFunc("mod", {t, t}, t);
			defFunc("mod", {t, NkSLBaseType::NK_SLBaseType_Float}, t);
			defFunc("modf", {t, t}, t); // out param simplifié
			defFunc("min", {t, NkSLBaseType::NK_SLBaseType_Float}, t);
			defFunc("max", {t, NkSLBaseType::NK_SLBaseType_Float}, t);
			defFunc("clamp", {t, t, t}, t);
			defFunc("clamp", {t, NkSLBaseType::NK_SLBaseType_Float, NkSLBaseType::NK_SLBaseType_Float}, t);
			defFunc("mix", {t, t, t}, t);
			defFunc("mix", {t, t, NkSLBaseType::NK_SLBaseType_Float}, t);
			defFunc("step", {t, t}, t);
			defFunc("step", {NkSLBaseType::NK_SLBaseType_Float, t}, t);
			defFunc("smoothstep", {t, t, t}, t);
			defFunc("smoothstep", {NkSLBaseType::NK_SLBaseType_Float, NkSLBaseType::NK_SLBaseType_Float, t}, t);
			defFunc("isnan", {t}, NkSLBaseType::NK_SLBaseType_Bool);
			defFunc("isinf", {t}, NkSLBaseType::NK_SLBaseType_Bool);
		}

		// ── Géométrie ──────────────────────────────────────────────────────────────
		for (auto t :
			 {NkSLBaseType::NK_SLBaseType_Vec2, NkSLBaseType::NK_SLBaseType_Vec3, NkSLBaseType::NK_SLBaseType_Vec4}) {
			defFunc("length", {t}, NkSLBaseType::NK_SLBaseType_Float);
			defFunc("distance", {t, t}, NkSLBaseType::NK_SLBaseType_Float);
			defFunc("dot", {t, t}, NkSLBaseType::NK_SLBaseType_Float);
			defFunc("normalize", {t}, t);
			defFunc("reflect", {t, t}, t);
			defFunc("refract", {t, t, NkSLBaseType::NK_SLBaseType_Float}, t);
			defFunc("faceforward", {t, t, t}, t);
		}
		defFunc("dot", {NkSLBaseType::NK_SLBaseType_Float, NkSLBaseType::NK_SLBaseType_Float},
				NkSLBaseType::NK_SLBaseType_Float);
		defFunc("cross", {NkSLBaseType::NK_SLBaseType_Vec3, NkSLBaseType::NK_SLBaseType_Vec3},
				NkSLBaseType::NK_SLBaseType_Vec3);

		// ── Matrices ───────────────────────────────────────────────────────────────
		defFunc("matrixCompMult", {NkSLBaseType::NK_SLBaseType_Mat2, NkSLBaseType::NK_SLBaseType_Mat2},
				NkSLBaseType::NK_SLBaseType_Mat2);
		defFunc("matrixCompMult", {NkSLBaseType::NK_SLBaseType_Mat3, NkSLBaseType::NK_SLBaseType_Mat3},
				NkSLBaseType::NK_SLBaseType_Mat3);
		defFunc("matrixCompMult", {NkSLBaseType::NK_SLBaseType_Mat4, NkSLBaseType::NK_SLBaseType_Mat4},
				NkSLBaseType::NK_SLBaseType_Mat4);
		defFunc("transpose", {NkSLBaseType::NK_SLBaseType_Mat4}, NkSLBaseType::NK_SLBaseType_Mat4);
		defFunc("transpose", {NkSLBaseType::NK_SLBaseType_Mat3}, NkSLBaseType::NK_SLBaseType_Mat3);
		defFunc("transpose", {NkSLBaseType::NK_SLBaseType_Mat2}, NkSLBaseType::NK_SLBaseType_Mat2);
		defFunc("inverse", {NkSLBaseType::NK_SLBaseType_Mat4}, NkSLBaseType::NK_SLBaseType_Mat4);
		defFunc("inverse", {NkSLBaseType::NK_SLBaseType_Mat3}, NkSLBaseType::NK_SLBaseType_Mat3);
		defFunc("inverse", {NkSLBaseType::NK_SLBaseType_Mat2}, NkSLBaseType::NK_SLBaseType_Mat2);
		defFunc("determinant", {NkSLBaseType::NK_SLBaseType_Mat4}, NkSLBaseType::NK_SLBaseType_Float);
		defFunc("determinant", {NkSLBaseType::NK_SLBaseType_Mat3}, NkSLBaseType::NK_SLBaseType_Float);
		defFunc("outerProduct", {NkSLBaseType::NK_SLBaseType_Vec4, NkSLBaseType::NK_SLBaseType_Vec4},
				NkSLBaseType::NK_SLBaseType_Mat4);
		defFunc("outerProduct", {NkSLBaseType::NK_SLBaseType_Vec3, NkSLBaseType::NK_SLBaseType_Vec3},
				NkSLBaseType::NK_SLBaseType_Mat3);

		// ── Textures ───────────────────────────────────────────────────────────────
		defFunc("texture", {NkSLBaseType::NK_SLBaseType_Sampler_2D, NkSLBaseType::NK_SLBaseType_Vec2},
				NkSLBaseType::NK_SLBaseType_Vec4);
		defFunc("texture", {NkSLBaseType::NK_SLBaseType_Sampler_2D_Shadow, NkSLBaseType::NK_SLBaseType_Vec3},
				NkSLBaseType::NK_SLBaseType_Float);
		defFunc("texture", {NkSLBaseType::NK_SLBaseType_Sampler_2D_Array, NkSLBaseType::NK_SLBaseType_Vec3},
				NkSLBaseType::NK_SLBaseType_Vec4);
		defFunc("texture", {NkSLBaseType::NK_SLBaseType_Sampler_2D_Array_Shadow, NkSLBaseType::NK_SLBaseType_Vec4},
				NkSLBaseType::NK_SLBaseType_Float);
		defFunc("texture", {NkSLBaseType::NK_SLBaseType_Sampler_Cube, NkSLBaseType::NK_SLBaseType_Vec3},
				NkSLBaseType::NK_SLBaseType_Vec4);
		defFunc("texture", {NkSLBaseType::NK_SLBaseType_Sampler_Cube_Shadow, NkSLBaseType::NK_SLBaseType_Vec4},
				NkSLBaseType::NK_SLBaseType_Float);
		defFunc("texture", {NkSLBaseType::NK_SLBaseType_Sampler_3D, NkSLBaseType::NK_SLBaseType_Vec3},
				NkSLBaseType::NK_SLBaseType_Vec4);
		defFunc("textureLod",
				{NkSLBaseType::NK_SLBaseType_Sampler_2D, NkSLBaseType::NK_SLBaseType_Vec2,
				 NkSLBaseType::NK_SLBaseType_Float},
				NkSLBaseType::NK_SLBaseType_Vec4);
		defFunc("textureLod",
				{NkSLBaseType::NK_SLBaseType_Sampler_3D, NkSLBaseType::NK_SLBaseType_Vec3,
				 NkSLBaseType::NK_SLBaseType_Float},
				NkSLBaseType::NK_SLBaseType_Vec4);
		defFunc("textureOffset",
				{NkSLBaseType::NK_SLBaseType_Sampler_2D, NkSLBaseType::NK_SLBaseType_Vec2,
				 NkSLBaseType::NK_SLBaseType_Ivec2},
				NkSLBaseType::NK_SLBaseType_Vec4);
		defFunc("textureGrad",
				{NkSLBaseType::NK_SLBaseType_Sampler_2D, NkSLBaseType::NK_SLBaseType_Vec2,
				 NkSLBaseType::NK_SLBaseType_Vec2, NkSLBaseType::NK_SLBaseType_Vec2},
				NkSLBaseType::NK_SLBaseType_Vec4);
		defFunc("textureGather", {NkSLBaseType::NK_SLBaseType_Sampler_2D, NkSLBaseType::NK_SLBaseType_Vec2},
				NkSLBaseType::NK_SLBaseType_Vec4);
		defFunc(
			"textureGather",
			{NkSLBaseType::NK_SLBaseType_Sampler_2D, NkSLBaseType::NK_SLBaseType_Vec2, NkSLBaseType::NK_SLBaseType_Int},
			NkSLBaseType::NK_SLBaseType_Vec4);
		defFunc("textureSize", {NkSLBaseType::NK_SLBaseType_Sampler_2D, NkSLBaseType::NK_SLBaseType_Int},
				NkSLBaseType::NK_SLBaseType_Ivec2);
		defFunc("textureSize", {NkSLBaseType::NK_SLBaseType_Sampler_3D, NkSLBaseType::NK_SLBaseType_Int},
				NkSLBaseType::NK_SLBaseType_Ivec3);
		defFunc("textureSize", {NkSLBaseType::NK_SLBaseType_Sampler_Cube, NkSLBaseType::NK_SLBaseType_Int},
				NkSLBaseType::NK_SLBaseType_Ivec2);
		defFunc("texelFetch",
				{NkSLBaseType::NK_SLBaseType_Sampler_2D, NkSLBaseType::NK_SLBaseType_Ivec2,
				 NkSLBaseType::NK_SLBaseType_Int},
				NkSLBaseType::NK_SLBaseType_Vec4);
		// --- Overloads pour les dimensionalites additionnelles ---
		defFunc("texture", {NkSLBaseType::NK_SLBaseType_Sampler_1D, NkSLBaseType::NK_SLBaseType_Float},
				NkSLBaseType::NK_SLBaseType_Vec4);
		defFunc("texture", {NkSLBaseType::NK_SLBaseType_Sampler_1D_Array, NkSLBaseType::NK_SLBaseType_Vec2},
				NkSLBaseType::NK_SLBaseType_Vec4);
		defFunc("texture", {NkSLBaseType::NK_SLBaseType_Sampler_Cube_Array, NkSLBaseType::NK_SLBaseType_Vec4},
				NkSLBaseType::NK_SLBaseType_Vec4);
		defFunc("texture", {NkSLBaseType::NK_SLBaseType_Isampler_3D, NkSLBaseType::NK_SLBaseType_Vec3},
				NkSLBaseType::NK_SLBaseType_Ivec4);
		defFunc("texture", {NkSLBaseType::NK_SLBaseType_Usampler_3D, NkSLBaseType::NK_SLBaseType_Vec3},
				NkSLBaseType::NK_SLBaseType_Uvec4);
		defFunc("textureLod",
				{NkSLBaseType::NK_SLBaseType_Sampler_1D, NkSLBaseType::NK_SLBaseType_Float,
				 NkSLBaseType::NK_SLBaseType_Float},
				NkSLBaseType::NK_SLBaseType_Vec4);
		defFunc("textureLod",
				{NkSLBaseType::NK_SLBaseType_Sampler_Cube_Array, NkSLBaseType::NK_SLBaseType_Vec4,
				 NkSLBaseType::NK_SLBaseType_Float},
				NkSLBaseType::NK_SLBaseType_Vec4);
		defFunc("textureSize", {NkSLBaseType::NK_SLBaseType_Sampler_1D, NkSLBaseType::NK_SLBaseType_Int},
				NkSLBaseType::NK_SLBaseType_Int);
		defFunc("textureSize", {NkSLBaseType::NK_SLBaseType_Sampler_Cube_Array, NkSLBaseType::NK_SLBaseType_Int},
				NkSLBaseType::NK_SLBaseType_Ivec3);
		defFunc("textureSize", {NkSLBaseType::NK_SLBaseType_Sampler_2_Dms}, NkSLBaseType::NK_SLBaseType_Ivec2);
		defFunc("texelFetch",
				{NkSLBaseType::NK_SLBaseType_Sampler_2_Dms, NkSLBaseType::NK_SLBaseType_Ivec2,
				 NkSLBaseType::NK_SLBaseType_Int},
				NkSLBaseType::NK_SLBaseType_Vec4);

		// ── Image load/store ───────────────────────────────────────────────────────
		defFunc("imageLoad", {NkSLBaseType::NK_SLBaseType_Image_2D, NkSLBaseType::NK_SLBaseType_Ivec2},
				NkSLBaseType::NK_SLBaseType_Vec4);
		defFunc(
			"imageStore",
			{NkSLBaseType::NK_SLBaseType_Image_2D, NkSLBaseType::NK_SLBaseType_Ivec2, NkSLBaseType::NK_SLBaseType_Vec4},
			NkSLBaseType::NK_SLBaseType_Void);
		defFunc(
			"imageAtomicAdd",
			{NkSLBaseType::NK_SLBaseType_Image_2D, NkSLBaseType::NK_SLBaseType_Ivec2, NkSLBaseType::NK_SLBaseType_Int},
			NkSLBaseType::NK_SLBaseType_Int);
		defFunc(
			"imageAtomicMin",
			{NkSLBaseType::NK_SLBaseType_Image_2D, NkSLBaseType::NK_SLBaseType_Ivec2, NkSLBaseType::NK_SLBaseType_Int},
			NkSLBaseType::NK_SLBaseType_Int);
		defFunc(
			"imageAtomicMax",
			{NkSLBaseType::NK_SLBaseType_Image_2D, NkSLBaseType::NK_SLBaseType_Ivec2, NkSLBaseType::NK_SLBaseType_Int},
			NkSLBaseType::NK_SLBaseType_Int);
		defFunc(
			"imageAtomicAnd",
			{NkSLBaseType::NK_SLBaseType_Image_2D, NkSLBaseType::NK_SLBaseType_Ivec2, NkSLBaseType::NK_SLBaseType_Int},
			NkSLBaseType::NK_SLBaseType_Int);
		defFunc(
			"imageAtomicOr",
			{NkSLBaseType::NK_SLBaseType_Image_2D, NkSLBaseType::NK_SLBaseType_Ivec2, NkSLBaseType::NK_SLBaseType_Int},
			NkSLBaseType::NK_SLBaseType_Int);
		defFunc(
			"imageAtomicXor",
			{NkSLBaseType::NK_SLBaseType_Image_2D, NkSLBaseType::NK_SLBaseType_Ivec2, NkSLBaseType::NK_SLBaseType_Int},
			NkSLBaseType::NK_SLBaseType_Int);
		defFunc(
			"imageAtomicExchange",
			{NkSLBaseType::NK_SLBaseType_Image_2D, NkSLBaseType::NK_SLBaseType_Ivec2, NkSLBaseType::NK_SLBaseType_Int},
			NkSLBaseType::NK_SLBaseType_Int);
		defFunc("imageAtomicCompSwap",
				{NkSLBaseType::NK_SLBaseType_Image_2D, NkSLBaseType::NK_SLBaseType_Ivec2,
				 NkSLBaseType::NK_SLBaseType_Int, NkSLBaseType::NK_SLBaseType_Int},
				NkSLBaseType::NK_SLBaseType_Int);
		defFunc("imageSize", {NkSLBaseType::NK_SLBaseType_Image_2D}, NkSLBaseType::NK_SLBaseType_Ivec2);
		// --- imageLoad/Store/Size pour les autres dimensionalites (dont image3D : voxel) ---
		defFunc("imageLoad", {NkSLBaseType::NK_SLBaseType_Image_3D, NkSLBaseType::NK_SLBaseType_Ivec3},
				NkSLBaseType::NK_SLBaseType_Vec4);
		defFunc(
			"imageStore",
			{NkSLBaseType::NK_SLBaseType_Image_3D, NkSLBaseType::NK_SLBaseType_Ivec3, NkSLBaseType::NK_SLBaseType_Vec4},
			NkSLBaseType::NK_SLBaseType_Void);
		defFunc("imageSize", {NkSLBaseType::NK_SLBaseType_Image_3D}, NkSLBaseType::NK_SLBaseType_Ivec3);
		defFunc("imageLoad", {NkSLBaseType::NK_SLBaseType_Iimage_3D, NkSLBaseType::NK_SLBaseType_Ivec3},
				NkSLBaseType::NK_SLBaseType_Ivec4);
		defFunc("imageStore",
				{NkSLBaseType::NK_SLBaseType_Iimage_3D, NkSLBaseType::NK_SLBaseType_Ivec3,
				 NkSLBaseType::NK_SLBaseType_Ivec4},
				NkSLBaseType::NK_SLBaseType_Void);
		defFunc("imageLoad", {NkSLBaseType::NK_SLBaseType_Uimage_3D, NkSLBaseType::NK_SLBaseType_Ivec3},
				NkSLBaseType::NK_SLBaseType_Uvec4);
		defFunc("imageStore",
				{NkSLBaseType::NK_SLBaseType_Uimage_3D, NkSLBaseType::NK_SLBaseType_Ivec3,
				 NkSLBaseType::NK_SLBaseType_Uvec4},
				NkSLBaseType::NK_SLBaseType_Void);
		defFunc("imageLoad", {NkSLBaseType::NK_SLBaseType_Image_2D_Array, NkSLBaseType::NK_SLBaseType_Ivec3},
				NkSLBaseType::NK_SLBaseType_Vec4);
		defFunc("imageStore",
				{NkSLBaseType::NK_SLBaseType_Image_2D_Array, NkSLBaseType::NK_SLBaseType_Ivec3,
				 NkSLBaseType::NK_SLBaseType_Vec4},
				NkSLBaseType::NK_SLBaseType_Void);
		defFunc("imageSize", {NkSLBaseType::NK_SLBaseType_Image_2D_Array}, NkSLBaseType::NK_SLBaseType_Ivec3);
		defFunc("imageLoad", {NkSLBaseType::NK_SLBaseType_Image_1D, NkSLBaseType::NK_SLBaseType_Int},
				NkSLBaseType::NK_SLBaseType_Vec4);
		defFunc(
			"imageStore",
			{NkSLBaseType::NK_SLBaseType_Image_1D, NkSLBaseType::NK_SLBaseType_Int, NkSLBaseType::NK_SLBaseType_Vec4},
			NkSLBaseType::NK_SLBaseType_Void);
		defFunc("imageSize", {NkSLBaseType::NK_SLBaseType_Image_1D}, NkSLBaseType::NK_SLBaseType_Int);
		defFunc("imageLoad", {NkSLBaseType::NK_SLBaseType_Image_Cube, NkSLBaseType::NK_SLBaseType_Ivec3},
				NkSLBaseType::NK_SLBaseType_Vec4);
		defFunc("imageStore",
				{NkSLBaseType::NK_SLBaseType_Image_Cube, NkSLBaseType::NK_SLBaseType_Ivec3,
				 NkSLBaseType::NK_SLBaseType_Vec4},
				NkSLBaseType::NK_SLBaseType_Void);
		defFunc("imageSize", {NkSLBaseType::NK_SLBaseType_Image_Cube}, NkSLBaseType::NK_SLBaseType_Ivec2);

		// ── Constructeurs vecteurs / matrices ──────────────────────────────────────
		for (auto t :
			 {NkSLBaseType::NK_SLBaseType_Vec2, NkSLBaseType::NK_SLBaseType_Vec3, NkSLBaseType::NK_SLBaseType_Vec4,
			  NkSLBaseType::NK_SLBaseType_Ivec2, NkSLBaseType::NK_SLBaseType_Ivec3, NkSLBaseType::NK_SLBaseType_Ivec4,
			  NkSLBaseType::NK_SLBaseType_Uvec2, NkSLBaseType::NK_SLBaseType_Uvec3, NkSLBaseType::NK_SLBaseType_Uvec4,
			  NkSLBaseType::NK_SLBaseType_Mat2, NkSLBaseType::NK_SLBaseType_Mat3, NkSLBaseType::NK_SLBaseType_Mat4}) {
			NkSLSymbol *sym = mCurrent->symbols.Find(BaseTypeNameGLSL(t));
			if (!sym) {
				NkSLSymbol s;
				s.name = BaseTypeNameGLSL(t);
				s.kind = NkSLSymbolKind::NK_SLSymbolKind_Builtin_Func;
				mCurrent->Define(s);
				sym = mCurrent->symbols.Find(s.name);
			}
			// Surcharge générique (le vrai nombre de composantes est vérifié dans le sémantique)
			NkSLFunctionOverload ov;
			ov.isBuiltin = true;
			ov.returnType.base = t;
			// Un seul param générique (la vérification du nombre est faite dans le sémantique)
			NkSLResolvedType gf;
			gf.base = NkSLBaseType::NK_SLBaseType_Float;
			ov.paramTypes.PushBack(gf);
			sym->overloads.PushBack(ov);
		}

		// ── Divers ─────────────────────────────────────────────────────────────────
		defFunc("discard", {}, NkSLBaseType::NK_SLBaseType_Void);
		defFunc("dFdx", {NkSLBaseType::NK_SLBaseType_Float}, NkSLBaseType::NK_SLBaseType_Float);
		defFunc("dFdx", {NkSLBaseType::NK_SLBaseType_Vec2}, NkSLBaseType::NK_SLBaseType_Vec2);
		defFunc("dFdx", {NkSLBaseType::NK_SLBaseType_Vec3}, NkSLBaseType::NK_SLBaseType_Vec3);
		defFunc("dFdx", {NkSLBaseType::NK_SLBaseType_Vec4}, NkSLBaseType::NK_SLBaseType_Vec4);
		defFunc("dFdy", {NkSLBaseType::NK_SLBaseType_Float}, NkSLBaseType::NK_SLBaseType_Float);
		defFunc("dFdy", {NkSLBaseType::NK_SLBaseType_Vec2}, NkSLBaseType::NK_SLBaseType_Vec2);
		defFunc("dFdy", {NkSLBaseType::NK_SLBaseType_Vec3}, NkSLBaseType::NK_SLBaseType_Vec3);
		defFunc("dFdy", {NkSLBaseType::NK_SLBaseType_Vec4}, NkSLBaseType::NK_SLBaseType_Vec4);
		defFunc("fwidth", {NkSLBaseType::NK_SLBaseType_Float}, NkSLBaseType::NK_SLBaseType_Float);
		// Atomiques sur MEMBRE DE BLOC DE STOCKAGE (2026-09-05) : les memes noms qu'en GLSL (passage tel quel
		// vers GLSL et GLSL-Vulkan, donc SPIR-V par glslang, donc HLSL/MSL par SPIRV-Cross) ; les generateurs
		// natifs HLSL/MSL les mappent comme imageAtomic* (Interlocked*, atomic_fetch_*_explicit). Le premier
		// argument est une LVALUE (C.c[i]) : la table ne le verifie pas, le compilateur du dorsal le fera.
		// Temoin : NkGpuAtomicWitness (1 048 576 invocations -> compte exact ; mutation `+=` -> faux).
		for (NkSLBaseType t : {NkSLBaseType::NK_SLBaseType_Uint, NkSLBaseType::NK_SLBaseType_Int}) {
			defFunc("atomicAdd", {t, t}, t);
			defFunc("atomicMin", {t, t}, t);
			defFunc("atomicMax", {t, t}, t);
			defFunc("atomicAnd", {t, t}, t);
			defFunc("atomicOr", {t, t}, t);
			defFunc("atomicXor", {t, t}, t);
			defFunc("atomicExchange", {t, t}, t);
			defFunc("atomicCompSwap", {t, t, t}, t);
		}
		defFunc("barrier", {}, NkSLBaseType::NK_SLBaseType_Void);
		defFunc("memoryBarrier", {}, NkSLBaseType::NK_SLBaseType_Void);
		defFunc("groupMemoryBarrier", {}, NkSLBaseType::NK_SLBaseType_Void);
		defFunc("allInvocationsEqual", {NkSLBaseType::NK_SLBaseType_Bool}, NkSLBaseType::NK_SLBaseType_Bool);
		defFunc("packUnorm2x16", {NkSLBaseType::NK_SLBaseType_Vec2}, NkSLBaseType::NK_SLBaseType_Uint);
		defFunc("unpackUnorm2x16", {NkSLBaseType::NK_SLBaseType_Uint}, NkSLBaseType::NK_SLBaseType_Vec2);
		defFunc("packHalf2x16", {NkSLBaseType::NK_SLBaseType_Vec2}, NkSLBaseType::NK_SLBaseType_Uint);
		defFunc("unpackHalf2x16", {NkSLBaseType::NK_SLBaseType_Uint}, NkSLBaseType::NK_SLBaseType_Vec2);
		defFunc("bitfieldExtract",
				{NkSLBaseType::NK_SLBaseType_Int, NkSLBaseType::NK_SLBaseType_Int, NkSLBaseType::NK_SLBaseType_Int},
				NkSLBaseType::NK_SLBaseType_Int);
		defFunc("bitfieldInsert",
				{NkSLBaseType::NK_SLBaseType_Int, NkSLBaseType::NK_SLBaseType_Int, NkSLBaseType::NK_SLBaseType_Int,
				 NkSLBaseType::NK_SLBaseType_Int},
				NkSLBaseType::NK_SLBaseType_Int);
		defFunc("bitCount", {NkSLBaseType::NK_SLBaseType_Int}, NkSLBaseType::NK_SLBaseType_Int);
		defFunc("findLSB", {NkSLBaseType::NK_SLBaseType_Int}, NkSLBaseType::NK_SLBaseType_Int);
		defFunc("findMSB", {NkSLBaseType::NK_SLBaseType_Int}, NkSLBaseType::NK_SLBaseType_Int);
		defFunc("floatBitsToInt", {NkSLBaseType::NK_SLBaseType_Float}, NkSLBaseType::NK_SLBaseType_Int);
		defFunc("intBitsToFloat", {NkSLBaseType::NK_SLBaseType_Int}, NkSLBaseType::NK_SLBaseType_Float);
		defFunc("uintBitsToFloat", {NkSLBaseType::NK_SLBaseType_Uint}, NkSLBaseType::NK_SLBaseType_Float);
		defFunc("emit", {}, NkSLBaseType::NK_SLBaseType_Void); // geometry shader
		defFunc("EndPrimitive", {}, NkSLBaseType::NK_SLBaseType_Void);
		defFunc("EmitVertex", {}, NkSLBaseType::NK_SLBaseType_Void);

		// (13/11/2026, plan RTX etape 2) LE LANCER DE RAYONS EN LIGNE (GL_EXT_ray_query sans le suffixe EXT ; le
		// generateur GLSL Vulkan l'ajoute). `committed` : vrai = l'impact retenu, faux = le candidat en cours.
		const NkSLBaseType RQ = NkSLBaseType::NK_SLBaseType_Ray_Query, B = NkSLBaseType::NK_SLBaseType_Bool;
		defFunc("rayQueryInitialize",
				{RQ, NkSLBaseType::NK_SLBaseType_Accel_Struct, NkSLBaseType::NK_SLBaseType_Uint,
				 NkSLBaseType::NK_SLBaseType_Uint, NkSLBaseType::NK_SLBaseType_Vec3, NkSLBaseType::NK_SLBaseType_Float,
				 NkSLBaseType::NK_SLBaseType_Vec3, NkSLBaseType::NK_SLBaseType_Float},
				NkSLBaseType::NK_SLBaseType_Void);
		defFunc("rayQueryProceed", {RQ}, NkSLBaseType::NK_SLBaseType_Bool);
		defFunc("rayQueryTerminate", {RQ}, NkSLBaseType::NK_SLBaseType_Void);
		defFunc("rayQueryConfirmIntersection", {RQ}, NkSLBaseType::NK_SLBaseType_Void);
		defFunc("rayQueryGetRayTMin", {RQ}, NkSLBaseType::NK_SLBaseType_Float);
		defFunc("rayQueryGetIntersectionType", {RQ, B}, NkSLBaseType::NK_SLBaseType_Uint);
		defFunc("rayQueryGetIntersectionT", {RQ, B}, NkSLBaseType::NK_SLBaseType_Float);
		defFunc("rayQueryGetIntersectionInstanceCustomIndex", {RQ, B}, NkSLBaseType::NK_SLBaseType_Int);
		defFunc("rayQueryGetIntersectionInstanceId", {RQ, B}, NkSLBaseType::NK_SLBaseType_Int);
		defFunc("rayQueryGetIntersectionPrimitiveIndex", {RQ, B}, NkSLBaseType::NK_SLBaseType_Int);
		defFunc("rayQueryGetIntersectionGeometryIndex", {RQ, B}, NkSLBaseType::NK_SLBaseType_Int);
		defFunc("rayQueryGetIntersectionBarycentrics", {RQ, B}, NkSLBaseType::NK_SLBaseType_Vec2);
		defFunc("rayQueryGetIntersectionFrontFace", {RQ, B}, NkSLBaseType::NK_SLBaseType_Bool);
	}

} // namespace nkentseu