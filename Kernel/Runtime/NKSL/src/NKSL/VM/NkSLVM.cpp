/**
 * @file NkSLVM.cpp
 * @brief Interpréteur du bytecode NkSL
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKSL/VM/NkSLVM.h"
#include "NKMemory/NkUtils.h"
// <cmath> reste : les fonctions de NKMath (NkSqrt, NkExp, NkPow...) n'ont pas la même sémantique aux bords
// (racine d'un négatif, exposant borné) ; leur remplacement change le rendu logiciel : lot à part, avec banc.
#include <cmath>

namespace nkentseu {

	// ── Helpers valeur ───────────────────────────────────────────────────────
	static inline NkSLValue VScalar(float x) {
		NkSLValue r;
		r.count = 1;
		r.v[0] = x;
		return r;
	}

	// Op composante par composante avec broadcast scalaire (count 1 -> N).
	template <typename F> static inline NkSLValue VBin(const NkSLValue &a, const NkSLValue &b, F f) {
		NkSLValue r;
		uint8 n = a.count >= b.count ? a.count : b.count;
		r.count = n;
		for (uint8 i = 0; i < n; ++i) {
			float av = a.count == 1 ? a.v[0] : a.v[i];
			float bv = b.count == 1 ? b.v[0] : b.v[i];
			r.v[i] = f(av, bv);
		}
		return r;
	}

	template <typename F> static inline NkSLValue VUnary(const NkSLValue &a, F f) {
		NkSLValue r;
		r.count = a.count;
		for (uint8 i = 0; i < a.count; ++i)
			r.v[i] = f(a.v[i]);
		return r;
	}

	static inline float VDot(const NkSLValue &a, const NkSLValue &b) {
		float s = 0.f;
		uint8 n = a.count < b.count ? a.count : b.count;
		for (uint8 i = 0; i < n; ++i)
			s += a.v[i] * b.v[i];
		return s;
	}

	static inline float VLen(const NkSLValue &a) {
		return std::sqrt(VDot(a, a));
	}

	// mat (column-major) × vec / mat × mat / vec × mat
	static NkSLValue VMatMul(const NkSLValue &A, const NkSLValue &B) {
		// dimensions par count : 9=mat3, 16=mat4 ; 2/3/4 = vec
		auto isMat = [](uint8 c) {
			// Le code désigne-t-il une matrice (9 ou 16 composantes) ?
			return c == 9 || c == 16;
		};
		if (isMat(A.count) && (B.count == 3 || B.count == 4)) {
			int n = A.count == 16 ? 4 : 3;
			NkSLValue r;
			r.count = (uint8)n;
			for (int row = 0; row < n; ++row) {
				float s = 0.f;
				for (int k = 0; k < n; ++k)
					s += A.v[k * n + row] * B.v[k]; // col-major: A[col=k][row]
				r.v[row] = s;
			}
			return r;
		}
		if (isMat(A.count) && isMat(B.count)) {
			int n = A.count == 16 ? 4 : 3;
			NkSLValue r;
			r.count = A.count;
			for (int col = 0; col < n; ++col)
				for (int row = 0; row < n; ++row) {
					float s = 0.f;
					for (int k = 0; k < n; ++k)
						s += A.v[k * n + row] * B.v[col * n + k];
					r.v[col * n + row] = s;
				}
			return r;
		}
		if ((A.count == 3 || A.count == 4) && isMat(B.count)) {
			int n = B.count == 16 ? 4 : 3;
			NkSLValue r;
			r.count = (uint8)n;
			for (int col = 0; col < n; ++col) {
				float s = 0.f;
				for (int k = 0; k < n; ++k)
					s += A.v[k] * B.v[col * n + k];
				r.v[col] = s;
			}
			return r;
		}
		// fallback : produit composante (broadcast)
		return VBin(A, B, [](float x, float y) {
			// Produit composante par composante.
			return x * y;
		});
	}

	static NkSLValue VTranspose(const NkSLValue &A) {
		int n = A.count == 16 ? 4 : (A.count == 9 ? 3 : 0);
		if (!n)
			return A;
		NkSLValue r;
		r.count = A.count;
		for (int c = 0; c < n; ++c)
			for (int row = 0; row < n; ++row)
				r.v[c * n + row] = A.v[row * n + c];
		return r;
	}

	static NkSLValue VInverse3(const NkSLValue &m) {
		// m col-major 3x3
		float a = m.v[0], b = m.v[3], c = m.v[6], d = m.v[1], e = m.v[4], f = m.v[7], g = m.v[2], h = m.v[5],
			  k = m.v[8];
		float det = a * (e * k - f * h) - b * (d * k - f * g) + c * (d * h - e * g);
		float inv = det != 0.f ? 1.f / det : 0.f;
		NkSLValue r;
		r.count = 9;
		r.v[0] = (e * k - f * h) * inv;
		r.v[1] = -(d * k - f * g) * inv;
		r.v[2] = (d * h - e * g) * inv;
		r.v[3] = -(b * k - c * h) * inv;
		r.v[4] = (a * k - c * g) * inv;
		r.v[5] = -(a * h - b * g) * inv;
		r.v[6] = (b * f - c * e) * inv;
		r.v[7] = -(a * f - c * d) * inv;
		r.v[8] = (a * e - b * d) * inv;
		return r;
	}

	// =============================================================================
	bool NkSLVM::Execute(const NkSLByteProgram &prog, NkSLVMEnv &env) {
		const uint32 nregs = prog.regCount + 1;
		// Petit register file sur la pile si possible, sinon heap.
		NkSLValue stackRegs[64];
		NkVector<NkSLValue> heapRegs;
		NkSLValue *reg = stackRegs;
		if (nregs > 64) {
			heapRegs.Resize(nregs);
			reg = heapRegs.Data();
		}

		const NkSLInstr *code = prog.code.Data();
		const int32 ncode = (int32)prog.code.Size();
		env.discarded = false;

		// Garde-fou : un bytecode mal formé (saut en boucle) ne doit JAMAIS geler le
		// process. Budget large mais borné (couvre les PCF imbriqués légitimes).
		uint64 budget = 1000000ull;

		for (int32 pc = 0; pc < ncode; ++pc) {
			if (--budget == 0)
				return false; // boucle suspecte -> bail
			const NkSLInstr &in = code[pc];
			NkSLValue &A = reg[in.a];
			switch (in.op) {
				case NkSLOp::NK_SLOp_Op_Nop:
					break;
				case NkSLOp::NK_SLOp_Op_Loadk:
					A = prog.constants[(uint32)in.imm];
					break;
				case NkSLOp::NK_SLOp_Op_MOV:
					A = reg[in.b];
					break;

				case NkSLOp::NK_SLOp_Op_Load_In: {
					A.count = in.aux;
					if (env.inputs)
						for (uint8 i = 0; i < in.aux; ++i)
							A.v[i] = env.inputs[(uint32)in.imm + i];
					break;
				}
				case NkSLOp::NK_SLOp_Op_Load_Uni: {
					A.count = in.aux;
					// Multi-UBO : in.c = index de bloc → blob dédié ; sinon fallback env.uniforms (bloc 0).
					const uint8 *blob = (in.c < 8 && env.uboBlobs[in.c]) ? env.uboBlobs[in.c] : env.uniforms;
					if (blob)
						memory::NkMemCopy(A.v, blob + (uint32)in.imm, (nk_size)in.aux * sizeof(float));
					break;
				}
				case NkSLOp::NK_SLOp_Op_Load_Vid:
					A = VScalar((float)env.vertexID);
					break;
				case NkSLOp::NK_SLOp_Op_Load_Iid:
					A = VScalar((float)env.instanceID);
					break;
				case NkSLOp::NK_SLOp_Op_Store_Out: {
					const NkSLValue &S = reg[in.b];
					if (env.outputs)
						for (uint8 i = 0; i < in.aux; ++i)
							env.outputs[(uint32)in.imm + i] = S.v[i];
					break;
				}

				case NkSLOp::NK_SLOp_Op_Construct: {
					// matN(matM) : extrait la sous-matrice supérieure-gauche (GLSL).
					// mat3(mat4) = colonnes 0..2 × lignes 0..2 (col-major) : pas les
					// 9 premiers floats ! Indispensable pour la matrice des normales.
					if (in.imm == 1 && in.aux == 9 && reg[in.b].count == 16) {
						NkSLValue r;
						r.count = 9;
						const NkSLValue &s = reg[in.b];
						for (int c = 0; c < 3; ++c)
							for (int rr = 0; rr < 3; ++rr)
								r.v[c * 3 + rr] = s.v[c * 4 + rr];
						A = r;
						break;
					}
					if (in.imm == 1 && in.aux == 16 && reg[in.b].count == 9) {
						NkSLValue r;
						r.count = 16;
						const NkSLValue &s = reg[in.b];
						for (uint8 i = 0; i < 16; ++i)
							r.v[i] = 0.f;
						for (int c = 0; c < 3; ++c)
							for (int rr = 0; rr < 3; ++rr)
								r.v[c * 4 + rr] = s.v[c * 3 + rr];
						r.v[15] = 1.f;
						A = r;
						break;
					}
					NkSLValue r;
					r.count = in.aux;
					uint8 w = 0;
					for (int32 k = 0; k < in.imm && w < 16; ++k) {
						const NkSLValue &s = reg[in.b + k];
						for (uint8 i = 0; i < s.count && w < 16; ++i)
							r.v[w++] = s.v[i];
					}
					// broadcast scalaire unique -> remplir (ex vec3(0.0))
					if (in.imm == 1 && reg[in.b].count == 1 && in.aux > 1)
						for (uint8 i = 1; i < in.aux; ++i)
							r.v[i] = r.v[0];
					A = r;
					break;
				}
				case NkSLOp::NK_SLOp_Op_Swizzle: {
					const NkSLValue &s = reg[in.b];
					uint32 n = NkSLSwizzleCount(in.imm);
					NkSLValue r;
					r.count = (uint8)n;
					for (uint32 i = 0; i < n; ++i)
						r.v[i] = s.v[NkSLSwizzleIdx(in.imm, i)];
					A = r;
					break;
				}
				case NkSLOp::NK_SLOp_Op_Write_Comp: {
					const NkSLValue &s = reg[in.b];
					uint32 n = NkSLSwizzleCount(in.imm);
					for (uint32 i = 0; i < n; ++i)
						A.v[NkSLSwizzleIdx(in.imm, i)] = (s.count == 1 ? s.v[0] : s.v[i]);
					break;
				}
				case NkSLOp::NK_SLOp_Op_Index: {
					const NkSLValue &b = reg[in.b];
					int idx = (int)reg[in.c].v[0];
					if (b.count == 9 || b.count == 16) {
						int n = b.count == 16 ? 4 : 3;
						NkSLValue r;
						r.count = (uint8)n;
						for (int i = 0; i < n; ++i)
							r.v[i] = b.v[idx * n + i];
						A = r;
					} else {
						A = VScalar(b.v[idx < (int)b.count ? idx : 0]);
					}
					break;
				}

				case NkSLOp::NK_SLOp_Op_Add:
					A = VBin(reg[in.b], reg[in.c], [](float x, float y) {
						// Addition.
						return x + y;
					});
					break;
				case NkSLOp::NK_SLOp_Op_Sub:
					A = VBin(reg[in.b], reg[in.c], [](float x, float y) {
						// Soustraction.
						return x - y;
					});
					break;
				case NkSLOp::NK_SLOp_Op_Mul:
					A = VBin(reg[in.b], reg[in.c], [](float x, float y) {
						// Multiplication.
						return x * y;
					});
					break;
				case NkSLOp::NK_SLOp_Op_Div:
					A = VBin(reg[in.b], reg[in.c], [](float x, float y) {
						// Division ; zéro si le diviseur est nul.
						return y != 0.f ? x / y : 0.f;
					});
					break;
				case NkSLOp::NK_SLOp_Op_Mod:
					A = VBin(reg[in.b], reg[in.c], [](float x, float y) {
						// Reste de la division.
						return std::fmod(x, y);
					});
					break;
				case NkSLOp::NK_SLOp_Op_Neg:
					A = VUnary(reg[in.b], [](float x) {
						// Opposé.
						return -x;
					});
					break;
				case NkSLOp::NK_SLOp_Op_Matmul:
					A = VMatMul(reg[in.b], reg[in.c]);
					break;

				case NkSLOp::NK_SLOp_Op_Lt:
					A = VScalar(reg[in.b].v[0] < reg[in.c].v[0] ? 1.f : 0.f);
					break;
				case NkSLOp::NK_SLOp_Op_Gt:
					A = VScalar(reg[in.b].v[0] > reg[in.c].v[0] ? 1.f : 0.f);
					break;
				case NkSLOp::NK_SLOp_Op_Le:
					A = VScalar(reg[in.b].v[0] <= reg[in.c].v[0] ? 1.f : 0.f);
					break;
				case NkSLOp::NK_SLOp_Op_Ge:
					A = VScalar(reg[in.b].v[0] >= reg[in.c].v[0] ? 1.f : 0.f);
					break;
				case NkSLOp::NK_SLOp_Op_Eq:
					A = VScalar(reg[in.b].v[0] == reg[in.c].v[0] ? 1.f : 0.f);
					break;
				case NkSLOp::NK_SLOp_Op_Ne:
					A = VScalar(reg[in.b].v[0] != reg[in.c].v[0] ? 1.f : 0.f);
					break;
				case NkSLOp::NK_SLOp_Op_And:
					A = VScalar((reg[in.b].v[0] != 0.f && reg[in.c].v[0] != 0.f) ? 1.f : 0.f);
					break;
				case NkSLOp::NK_SLOp_Op_Or:
					A = VScalar((reg[in.b].v[0] != 0.f || reg[in.c].v[0] != 0.f) ? 1.f : 0.f);
					break;
				case NkSLOp::NK_SLOp_Op_Not:
					A = VScalar(reg[in.b].v[0] == 0.f ? 1.f : 0.f);
					break;
				case NkSLOp::NK_SLOp_Op_Any: {
					const NkSLValue &B = reg[in.b];
					float a = 0.f;
					for (uint8 i = 0; i < B.count; ++i)
						if (B.v[i] != 0.f) {
							a = 1.f;
							break;
						}
					A = VScalar(a);
					break;
				}
				case NkSLOp::NK_SLOp_Op_All: {
					const NkSLValue &B = reg[in.b];
					float a = 1.f;
					for (uint8 i = 0; i < B.count; ++i)
						if (B.v[i] == 0.f) {
							a = 0.f;
							break;
						}
					A = VScalar(a);
					break;
				}
				case NkSLOp::NK_SLOp_Op_Cmp_Lt:
					A = VBin(reg[in.b], reg[in.c], [](float x, float y) {
						// Comparaison : inférieur.
						return x < y ? 1.f : 0.f;
					});
					break;
				case NkSLOp::NK_SLOp_Op_Cmp_Gt:
					A = VBin(reg[in.b], reg[in.c], [](float x, float y) {
						// Comparaison : supérieur.
						return x > y ? 1.f : 0.f;
					});
					break;
				case NkSLOp::NK_SLOp_Op_Cmp_Le:
					A = VBin(reg[in.b], reg[in.c], [](float x, float y) {
						// Comparaison : inférieur ou égal.
						return x <= y ? 1.f : 0.f;
					});
					break;
				case NkSLOp::NK_SLOp_Op_Cmp_Ge:
					A = VBin(reg[in.b], reg[in.c], [](float x, float y) {
						// Comparaison : supérieur ou égal.
						return x >= y ? 1.f : 0.f;
					});
					break;
				case NkSLOp::NK_SLOp_Op_Cmp_Eq:
					A = VBin(reg[in.b], reg[in.c], [](float x, float y) {
						// Comparaison : égal.
						return x == y ? 1.f : 0.f;
					});
					break;
				case NkSLOp::NK_SLOp_Op_Cmp_Ne:
					A = VBin(reg[in.b], reg[in.c], [](float x, float y) {
						// Comparaison : différent.
						return x != y ? 1.f : 0.f;
					});
					break;

				case NkSLOp::NK_SLOp_Op_Dot:
					A = VScalar(VDot(reg[in.b], reg[in.c]));
					break;
				case NkSLOp::NK_SLOp_Op_Length:
					A = VScalar(VLen(reg[in.b]));
					break;
				case NkSLOp::NK_SLOp_Op_Distance:
					A = VScalar(VLen(VBin(reg[in.b], reg[in.c], [](float x, float y) {
						// Différence, dont on prend ensuite la longueur.
						return x - y;
					})));
					break;
				case NkSLOp::NK_SLOp_Op_Normalize: {
					float l = VLen(reg[in.b]);
					A = VUnary(reg[in.b], [l](float x) {
						// Divise par la longueur ; zéro si elle est quasi nulle.
						return l > 1e-12f ? x / l : 0.f;
					});
					break;
				}
				case NkSLOp::NK_SLOp_Op_Cross: {
					const NkSLValue &u = reg[in.b];
					const NkSLValue &v = reg[in.c];
					NkSLValue r;
					r.count = 3;
					r.v[0] = u.v[1] * v.v[2] - u.v[2] * v.v[1];
					r.v[1] = u.v[2] * v.v[0] - u.v[0] * v.v[2];
					r.v[2] = u.v[0] * v.v[1] - u.v[1] * v.v[0];
					A = r;
					break;
				}
				case NkSLOp::NK_SLOp_Op_Reflect: { // I - 2*dot(N,I)*N
					const NkSLValue &I = reg[in.b];
					const NkSLValue &N = reg[in.c];
					float d = 2.f * VDot(N, I);
					NkSLValue r;
					r.count = I.count;
					for (uint8 i = 0; i < I.count; ++i)
						r.v[i] = I.v[i] - d * N.v[i];
					A = r;
					break;
				}
				case NkSLOp::NK_SLOp_Op_Mix: { // mix(a,b,t)  -> b/c regs + t dans reg[in.imm]
					const NkSLValue &a = reg[in.b];
					const NkSLValue &b = reg[in.c];
					const NkSLValue &t = reg[(uint16)in.imm];
					NkSLValue r;
					r.count = a.count;
					for (uint8 i = 0; i < a.count; ++i) {
						float ti = (t.count == 1 ? t.v[0] : t.v[i]);
						r.v[i] = a.v[i] * (1.f - ti) + b.v[i] * ti;
					}
					A = r;
					break;
				}
				case NkSLOp::NK_SLOp_Op_Clamp: { // clamp(x,lo,hi) : x=b, lo=c, hi=reg[imm]
					const NkSLValue &x = reg[in.b];
					const NkSLValue &lo = reg[in.c];
					const NkSLValue &hi = reg[(uint16)in.imm];
					NkSLValue r;
					r.count = x.count;
					for (uint8 i = 0; i < x.count; ++i) {
						float l = (lo.count == 1 ? lo.v[0] : lo.v[i]);
						float h = (hi.count == 1 ? hi.v[0] : hi.v[i]);
						float v = x.v[i];
						r.v[i] = v < l ? l : (v > h ? h : v);
					}
					A = r;
					break;
				}
				case NkSLOp::NK_SLOp_Op_Saturate:
					A = VUnary(reg[in.b], [](float x) {
						// Borne dans [0, 1].
						return x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
					});
					break;
				case NkSLOp::NK_SLOp_Op_Step: { // step(edge,x) edge=b x=c
					A = VBin(reg[in.b], reg[in.c], [](float e, float x) {
						// Marche : 0 sous le seuil, 1 sinon.
						return x < e ? 0.f : 1.f;
					});
					break;
				}
				case NkSLOp::NK_SLOp_Op_Smoothstep: { // smoothstep(e0,e1,x) e0=b e1=c x=reg[imm]
					const NkSLValue &e0 = reg[in.b];
					const NkSLValue &e1 = reg[in.c];
					const NkSLValue &x = reg[(uint16)in.imm];
					NkSLValue r;
					r.count = x.count;
					for (uint8 i = 0; i < x.count; ++i) {
						float a = (e0.count == 1 ? e0.v[0] : e0.v[i]);
						float b = (e1.count == 1 ? e1.v[0] : e1.v[i]);
						float t = (x.v[i] - a) / ((b - a) != 0.f ? (b - a) : 1.f);
						t = t < 0.f ? 0.f : (t > 1.f ? 1.f : t);
						r.v[i] = t * t * (3.f - 2.f * t);
					}
					A = r;
					break;
				}
				case NkSLOp::NK_SLOp_Op_Pow:
					A = VBin(reg[in.b], reg[in.c], [](float x, float y) {
						// Puissance.
						return std::pow(x, y);
					});
					break;
				case NkSLOp::NK_SLOp_Op_Min:
					A = VBin(reg[in.b], reg[in.c], [](float x, float y) {
						// Minimum.
						return x < y ? x : y;
					});
					break;
				case NkSLOp::NK_SLOp_Op_Max:
					A = VBin(reg[in.b], reg[in.c], [](float x, float y) {
						// Maximum.
						return x > y ? x : y;
					});
					break;
				case NkSLOp::NK_SLOp_Op_Sqrt:
					A = VUnary(reg[in.b], [](float x) {
						// Racine carrée.
						return std::sqrt(x);
					});
					break;
				case NkSLOp::NK_SLOp_Op_Invsqrt:
					A = VUnary(reg[in.b], [](float x) {
						// Inverse de la racine carrée ; zéro si x n'est pas positif.
						return x > 0.f ? 1.f / std::sqrt(x) : 0.f;
					});
					break;
				case NkSLOp::NK_SLOp_Op_Abs:
					A = VUnary(reg[in.b], [](float x) {
						// Valeur absolue.
						return std::fabs(x);
					});
					break;
				case NkSLOp::NK_SLOp_Op_Sign:
					A = VUnary(reg[in.b], [](float x) {
						// Signe : -1, 0 ou 1.
						return (x > 0.f) - (x < 0.f);
					});
					break;
				case NkSLOp::NK_SLOp_Op_Floor:
					A = VUnary(reg[in.b], [](float x) {
						// Partie entière inférieure.
						return std::floor(x);
					});
					break;
				case NkSLOp::NK_SLOp_Op_Ceil:
					A = VUnary(reg[in.b], [](float x) {
						// Partie entière supérieure.
						return std::ceil(x);
					});
					break;
				case NkSLOp::NK_SLOp_Op_Fract:
					A = VUnary(reg[in.b], [](float x) {
						// Partie fractionnaire.
						return x - std::floor(x);
					});
					break;
				case NkSLOp::NK_SLOp_Op_Exp:
					A = VUnary(reg[in.b], [](float x) {
						// Exponentielle.
						return std::exp(x);
					});
					break;
				case NkSLOp::NK_SLOp_Op_Log:
					A = VUnary(reg[in.b], [](float x) {
						// Logarithme népérien.
						return std::log(x);
					});
					break;
				case NkSLOp::NK_SLOp_Op_Exp_2:
					A = VUnary(reg[in.b], [](float x) {
						// Exponentielle de base 2.
						return std::exp2(x);
					});
					break;
				case NkSLOp::NK_SLOp_Op_Log_2:
					A = VUnary(reg[in.b], [](float x) {
						// Logarithme de base 2.
						return std::log2(x);
					});
					break;
				case NkSLOp::NK_SLOp_Op_Sin:
					A = VUnary(reg[in.b], [](float x) {
						// Sinus.
						return std::sin(x);
					});
					break;
				case NkSLOp::NK_SLOp_Op_Cos:
					A = VUnary(reg[in.b], [](float x) {
						// Cosinus.
						return std::cos(x);
					});
					break;
				case NkSLOp::NK_SLOp_Op_Tan:
					A = VUnary(reg[in.b], [](float x) {
						// Tangente.
						return std::tan(x);
					});
					break;
				case NkSLOp::NK_SLOp_Op_Asin:
					A = VUnary(reg[in.b], [](float x) {
						// Arc sinus.
						return std::asin(x);
					});
					break;
				case NkSLOp::NK_SLOp_Op_Acos:
					A = VUnary(reg[in.b], [](float x) {
						// Arc cosinus.
						return std::acos(x);
					});
					break;
				case NkSLOp::NK_SLOp_Op_Atan:
					A = VUnary(reg[in.b], [](float x) {
						// Arc tangente.
						return std::atan(x);
					});
					break;
				case NkSLOp::NK_SLOp_Op_Radians:
					A = VUnary(reg[in.b], [](float x) {
						// Degrés en radians.
						return x * 0.01745329252f;
					});
					break;
				case NkSLOp::NK_SLOp_Op_Degrees:
					A = VUnary(reg[in.b], [](float x) {
						// Radians en degrés.
						return x * 57.2957795131f;
					});
					break;
				case NkSLOp::NK_SLOp_Op_Transpose:
					A = VTranspose(reg[in.b]);
					break;
				case NkSLOp::NK_SLOp_Op_Inverse:
					A = (reg[in.b].count == 9) ? VInverse3(reg[in.b]) : reg[in.b];
					break;

				case NkSLOp::NK_SLOp_Op_Tex_Sample: {
					const NkSLValue &uv = reg[in.b];
					float lod = 0.f;
					NkSLValue r;
					r.count = 4;
					r.v[0] = r.v[1] = r.v[2] = 0.f;
					r.v[3] = 1.f;
					if (env.sampleTex)
						env.sampleTex(env.ctx, in.imm, uv.v[0], uv.v[1], lod, r.v);
					A = r;
					break;
				}
				case NkSLOp::NK_SLOp_Op_Tex_Sample_Shadow: {
					const NkSLValue &uvz = reg[in.b];
					float s = 1.f;
					if (env.sampleShadow)
						s = env.sampleShadow(env.ctx, in.imm, uvz.v[0], uvz.v[1], uvz.v[2]);
					A = VScalar(s);
					break;
				}
				case NkSLOp::NK_SLOp_Op_Tex_Size: {
					NkSLValue r;
					r.count = 2;
					r.v[0] = r.v[1] = 1.f;
					if (env.texSize)
						env.texSize(env.ctx, in.imm, r.v);
					A = r;
					break;
				}

				case NkSLOp::NK_SLOp_Op_Jmp:
					pc = in.imm - 1;
					break;
				case NkSLOp::NK_SLOp_Op_Jz:
					if (reg[in.b].v[0] == 0.f)
						pc = in.imm - 1;
					break;
				case NkSLOp::NK_SLOp_Op_Jnz:
					if (reg[in.b].v[0] != 0.f)
						pc = in.imm - 1;
					break;
				case NkSLOp::NK_SLOp_Op_Discard:
					env.discarded = true;
					return false;
				case NkSLOp::NK_SLOp_Op_Ret:
					return true;
				default:
					break;
			}
		}
		return true;
	}

} // namespace nkentseu
