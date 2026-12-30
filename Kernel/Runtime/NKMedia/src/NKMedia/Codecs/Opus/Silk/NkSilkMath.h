// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkSilkMath.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les primitives à virgule fixe de SILK (RFC 6716 § 4.2), port fidèle de SigProc_FIX.h et macros.h,
 *        exactes au bit.
 * @ingroup MediaModule
 * @note Servent à toutes les briques SILK (gains, NLSF et LPC, LTP, excitation, synthèse) : décalages
 *       arithmétiques, multiplications 16 et 32 bits, produits par intermédiaire 64 bits.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKSILKMATH_H__
#define __NKENTSEU_NKMEDIA_NKSILKMATH_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {

		// Toutes les opérations reproduisent libopus (fixed-point). Regroupées en
		// méthodes statiques pour ne pas polluer le namespace (évite les collisions
		// avec les macros CELT/H.264).
		/**
		 * @struct NkSilkMath
		 * @brief Les opérations à virgule fixe de libopus, en fonctions statiques pour ne pas entrer en collision
		 *        avec les macros de CELT et de H.264.
		 * @ingroup MediaModule
		 */
		struct NkSilkMath {
				static constexpr int32 kInt32Max = 0x7FFFFFFF;

				/**
				 * @fn LSHIFT
				 * @brief Décalage à gauche, calculé en non signé (silk_LSHIFT).
				 * @param a La valeur.
				 * @param s Le décalage.
				 * @return a << s.
				 */
				static inline int32 LSHIFT(int32 a, int32 s) {
					return (int32)((uint32)a << s);
				}

				/**
				 * @fn RSHIFT
				 * @brief Décalage arithmétique à droite (silk_RSHIFT).
				 * @param a La valeur.
				 * @param s Le décalage.
				 * @return a >> s.
				 */
				static inline int32 RSHIFT(int32 a, int32 s) {
					return a >> s;
				}

				/**
				 * @fn ADD_RSHIFT32
				 * @brief silk_ADD_RSHIFT32 : a + (b >> s).
				 * @param a Le premier terme.
				 * @param b Le terme décalé.
				 * @param s Le décalage.
				 * @return La somme.
				 */
				static inline int32 ADD_RSHIFT32(int32 a, int32 b, int32 s) {
					return a + (b >> s);
				}

				/**
				 * @fn MUL
				 * @brief Produit 32 bits (silk_MUL).
				 * @param a Le premier facteur.
				 * @param b Le second facteur.
				 * @return a x b.
				 */
				static inline int32 MUL(int32 a, int32 b) {
					return a * b;
				}

				// silk_SMULWB : a (32b) × 16 bits bas de b, résultat >>16.
				/**
				 * @fn SMULWB
				 * @brief silk_SMULWB : a sur 32 bits fois les 16 bits bas de b, décalé de 16.
				 * @param a Le facteur 32 bits.
				 * @param b Le facteur dont seuls les 16 bits bas comptent.
				 * @return (a x (int16)b) >> 16.
				 */
				static inline int32 SMULWB(int32 a, int32 b) {
					return (int32)(((int64)a * (int16)b) >> 16);
				}

				/**
				 * @fn SMLAWB
				 * @brief silk_SMLAWB : a + SMULWB(b, c).
				 * @param a L'accumulateur.
				 * @param b Le facteur 32 bits.
				 * @param c Le facteur 16 bits.
				 * @return La somme.
				 */
				static inline int32 SMLAWB(int32 a, int32 b, int32 c) {
					return a + SMULWB(b, c);
				}

				// silk_SMULBB : 16 bits × 16 bits → 32.
				/**
				 * @fn SMULBB
				 * @brief silk_SMULBB : produit des 16 bits bas de a et de b, sur 32 bits.
				 * @param a Le premier facteur.
				 * @param b Le second facteur.
				 * @return (int16)a x (int16)b.
				 */
				static inline int32 SMULBB(int32 a, int32 b) {
					return (int32)((int16)a) * (int32)((int16)b);
				}

				/**
				 * @fn MLA
				 * @brief silk_MLA : a + b x c.
				 * @param a L'accumulateur.
				 * @param b Le premier facteur.
				 * @param c Le second facteur.
				 * @return La somme.
				 */
				static inline int32 MLA(int32 a, int32 b, int32 c) {
					return a + b * c;
				}

				/**
				 * @fn maxInt
				 * @brief Le plus grand de deux entiers.
				 * @param a Le premier.
				 * @param b Le second.
				 * @return Le maximum.
				 */
				static inline int32 maxInt(int32 a, int32 b) {
					return a > b ? a : b;
				}

				/**
				 * @fn minInt
				 * @brief Le plus petit de deux entiers.
				 * @param a Le premier.
				 * @param b Le second.
				 * @return Le minimum.
				 */
				static inline int32 minInt(int32 a, int32 b) {
					return a < b ? a : b;
				}

				/**
				 * @fn min32
				 * @brief Le plus petit de deux entiers 32 bits (silk_min_32).
				 * @param a Le premier.
				 * @param b Le second.
				 * @return Le minimum.
				 */
				static inline int32 min32(int32 a, int32 b) {
					return a < b ? a : b;
				}

				// silk_LIMIT_int(a, lo, hi) — cas lo <= hi (clamp).
				/**
				 * @fn LIMIT_int
				 * @brief silk_LIMIT_int : borne a dans [lo, hi], pour lo <= hi.
				 * @param a La valeur.
				 * @param lo La borne basse.
				 * @param hi La borne haute.
				 * @return La valeur bornée.
				 */
				static inline int32 LIMIT_int(int32 a, int32 lo, int32 hi) {
					return maxInt(minInt(a, hi), lo);
				}

				// ── Primitives supplémentaires (NLSF/LPC) — port fidèle SigProc_FIX.h ──
				static constexpr int32 kInt32Min = (int32)(-2147483647 - 1);
				static constexpr int32 kInt16Max = 32767;
				static constexpr int32 kInt16Min = -32768;

				// SILK_FIX_CONST(C, Q) = round(C * 2^Q). Constante à virgule fixe.
				/**
				 * @fn FIX_CONST
				 * @brief SILK_FIX_CONST : la constante c en virgule fixe Qq, arrondie.
				 * @param c La constante réelle.
				 * @param q Le nombre de bits fractionnaires.
				 * @return (int32)(c x 2^q + 0,5).
				 */
				static constexpr int32 FIX_CONST(double c, int32 q) {
					return (int32)(c * (double)((int64)1 << q) + 0.5);
				}

				/**
				 * @fn ADD32
				 * @brief Somme 32 bits (silk_ADD32).
				 * @param a Le premier terme.
				 * @param b Le second terme.
				 * @return a + b.
				 */
				static inline int32 ADD32(int32 a, int32 b) {
					return a + b;
				}

				/**
				 * @fn SUB32
				 * @brief Différence 32 bits (silk_SUB32).
				 * @param a Le premier terme.
				 * @param b Le terme retranché.
				 * @return a - b.
				 */
				static inline int32 SUB32(int32 a, int32 b) {
					return a - b;
				}

				/**
				 * @fn ADD16
				 * @brief Somme de valeurs 16 bits (silk_ADD16), calculée sur 32 bits.
				 * @param a Le premier terme.
				 * @param b Le second terme.
				 * @return a + b.
				 */
				static inline int32 ADD16(int32 a, int32 b) {
					return a + b;
				}

				/**
				 * @fn SUB16
				 * @brief Différence de valeurs 16 bits (silk_SUB16), calculée sur 32 bits.
				 * @param a Le premier terme.
				 * @param b Le terme retranché.
				 * @return a - b.
				 */
				static inline int32 SUB16(int32 a, int32 b) {
					return a - b;
				}

				/**
				 * @fn DIV32_16
				 * @brief Division d'un 32 bits par un 16 bits (silk_DIV32_16).
				 * @param a Le dividende.
				 * @param b Le diviseur, non nul.
				 * @return a / b, tronqué vers zéro.
				 */
				static inline int32 DIV32_16(int32 a, int32 b) {
					return (int32)(a / b);
				}

				/**
				 * @fn DIV32
				 * @brief Division 32 bits (silk_DIV32).
				 * @param a Le dividende.
				 * @param b Le diviseur, non nul.
				 * @return a / b, tronqué vers zéro.
				 */
				static inline int32 DIV32(int32 a, int32 b) {
					return (int32)(a / b);
				}

				/**
				 * @fn ADD_LSHIFT32
				 * @brief silk_ADD_LSHIFT32 : a + (b << s).
				 * @param a Le premier terme.
				 * @param b Le terme décalé.
				 * @param s Le décalage.
				 * @return La somme.
				 */
				static inline int32 ADD_LSHIFT32(int32 a, int32 b, int32 s) {
					return a + LSHIFT(b, s);
				}

				/**
				 * @fn RSHIFT64
				 * @brief Décalage arithmétique à droite sur 64 bits.
				 * @param a La valeur.
				 * @param s Le décalage.
				 * @return a >> s.
				 */
				static inline int64 RSHIFT64(int64 a, int32 s) {
					return a >> s;
				}

				/**
				 * @fn SMULL
				 * @brief silk_SMULL : produit 32 x 32 bits sur 64 bits.
				 * @param a Le premier facteur.
				 * @param b Le second facteur.
				 * @return Le produit sur 64 bits.
				 */
				static inline int64 SMULL(int32 a, int32 b) {
					return (int64)a * (int64)b;
				}

				/**
				 * @fn SMMUL
				 * @brief silk_SMMUL : les 32 bits hauts du produit 64 bits.
				 * @param a Le premier facteur.
				 * @param b Le second facteur.
				 * @return (a x b) >> 32.
				 */
				static inline int32 SMMUL(int32 a, int32 b) {
					return (int32)(SMULL(a, b) >> 32);
				}

				/**
				 * @fn SMULWW
				 * @brief silk_SMULWW : produit 32 x 32 bits décalé de 16.
				 * @param a Le premier facteur.
				 * @param b Le second facteur.
				 * @return (a x b) >> 16.
				 */
				static inline int32 SMULWW(int32 a, int32 b) {
					return (int32)(((int64)a * b) >> 16);
				}

				/**
				 * @fn SMLAWW
				 * @brief silk_SMLAWW : a + ((b x c) >> 16).
				 * @param a L'accumulateur.
				 * @param b Le premier facteur.
				 * @param c Le second facteur.
				 * @return La somme.
				 */
				static inline int32 SMLAWW(int32 a, int32 b, int32 c) {
					return (int32)(a + (((int64)b * c) >> 16));
				}

				/**
				 * @fn abs32
				 * @brief Valeur absolue 32 bits (silk_abs_int32).
				 * @param a La valeur.
				 * @return |a|.
				 */
				static inline int32 abs32(int32 a) {
					return a > 0 ? a : -a;
				}

				/**
				 * @fn SAT16
				 * @brief silk_SAT16 : sature dans [-32768, 32767].
				 * @param a La valeur.
				 * @return La valeur saturée.
				 */
				static inline int32 SAT16(int32 a) {
					return a > kInt16Max ? kInt16Max : (a < kInt16Min ? kInt16Min : a);
				}

				// silk_ADD_SAT16 : addition saturée dans le domaine int16.
				/**
				 * @fn ADD_SAT16
				 * @brief silk_ADD_SAT16 : somme saturée dans le domaine int16.
				 * @param a Le premier terme.
				 * @param b Le second terme.
				 * @return SAT16(a + b).
				 */
				static inline int32 ADD_SAT16(int32 a, int32 b) {
					return SAT16(a + b);
				}

				// silk_SUB_SAT32 : soustraction saturée dans le domaine int32.
				/**
				 * @fn SUB_SAT32
				 * @brief silk_SUB_SAT32 : différence saturée dans le domaine int32.
				 * @param a Le premier terme.
				 * @param b Le terme retranché.
				 * @return a - b, saturé.
				 */
				static inline int32 SUB_SAT32(int32 a, int32 b) {
					int64 r = (int64)a - (int64)b;
					if (r > kInt32Max)
						r = kInt32Max;
					else if (r < kInt32Min)
						r = kInt32Min;
					return (int32)r;
				}

				// silk_LIMIT(a, l1, l2) général (l1 et l2 dans n'importe quel ordre).
				/**
				 * @fn LIMIT
				 * @brief silk_LIMIT : borne a entre l1 et l2, donnés dans n'importe quel ordre.
				 * @param a La valeur.
				 * @param l1 Une borne.
				 * @param l2 L'autre borne.
				 * @return La valeur bornée.
				 */
				static inline int32 LIMIT(int32 a, int32 l1, int32 l2) {
					return l1 > l2 ? (a > l1 ? l1 : (a < l2 ? l2 : a)) : (a > l2 ? l2 : (a < l1 ? l1 : a));
				}

				// Décalage gauche saturé (borne l'entrée pour éviter l'overflow après <<).
				/**
				 * @fn LSHIFT_SAT32
				 * @brief silk_LSHIFT_SAT32 : décalage à gauche saturé (l'entrée est bornée avant le décalage).
				 * @param a La valeur.
				 * @param s Le décalage.
				 * @return a << s, saturé.
				 */
				static inline int32 LSHIFT_SAT32(int32 a, int32 s) {
					return LSHIFT(LIMIT(a, RSHIFT(kInt32Min, s), RSHIFT(kInt32Max, s)), s);
				}

				// silk_RSHIFT_ROUND (arrondi au plus proche lors d'un décalage droit).
				/**
				 * @fn RSHIFT_ROUND
				 * @brief silk_RSHIFT_ROUND : décalage à droite arrondi au plus proche.
				 * @param a La valeur.
				 * @param s Le décalage, au moins 1.
				 * @return a / 2^s, arrondi.
				 */
				static inline int32 RSHIFT_ROUND(int32 a, int32 s) {
					return s == 1 ? (a >> 1) + (a & 1) : ((a >> (s - 1)) + 1) >> 1;
				}

				/**
				 * @fn RSHIFT_ROUND64
				 * @brief silk_RSHIFT_ROUND64 : décalage à droite arrondi, sur 64 bits.
				 * @param a La valeur.
				 * @param s Le décalage, au moins 1.
				 * @return a / 2^s, arrondi.
				 */
				static inline int64 RSHIFT_ROUND64(int64 a, int32 s) {
					return s == 1 ? (a >> 1) + (a & 1) : ((a >> (s - 1)) + 1) >> 1;
				}

				// MUL32_FRAC_Q(a, b, Q) = arrondi( a*b / 2^Q ) via produit 64 bits.
				/**
				 * @fn MUL32_FRAC_Q
				 * @brief silk_MUL32_FRAC_Q : a x b / 2^Q arrondi, par un produit 64 bits.
				 * @param a Le premier facteur.
				 * @param b Le second facteur.
				 * @param Q Le nombre de bits fractionnaires.
				 * @return Le produit arrondi.
				 */
				static inline int32 MUL32_FRAC_Q(int32 a, int32 b, int32 Q) {
					return (int32)RSHIFT_ROUND64(SMULL(a, b), Q);
				}

				// silk_CLZ32 : nombre de bits de tête à zéro (0 → 32).
				/**
				 * @fn CLZ32
				 * @brief silk_CLZ32 : le nombre de bits de tête à zéro.
				 * @param in32 La valeur.
				 * @return Le compte ; 32 pour 0.
				 * @note S'appuie sur __builtin_clz, propre à GCC et Clang.
				 */
				static inline int32 CLZ32(int32 in32) {
					return in32 ? (int32)__builtin_clz((uint32)in32) : 32;
				}

				// ── Arithmétique à débordement autorisé (synthèse : RAND, filtres) ──
				/**
				 * @fn ADD32_ovflw
				 * @brief Somme avec débordement permis, calculée en non signé.
				 * @param a Le premier terme.
				 * @param b Le second terme.
				 * @return a + b modulo 2^32.
				 */
				static inline int32 ADD32_ovflw(int32 a, int32 b) {
					return (int32)((uint32)a + (uint32)b);
				}

				/**
				 * @fn SUB32_ovflw
				 * @brief Différence avec débordement permis, calculée en non signé.
				 * @param a Le premier terme.
				 * @param b Le terme retranché.
				 * @return a - b modulo 2^32.
				 */
				static inline int32 SUB32_ovflw(int32 a, int32 b) {
					return (int32)((uint32)a - (uint32)b);
				}

				/**
				 * @fn MLA_ovflw
				 * @brief a + b x c avec débordement permis.
				 * @param a L'accumulateur.
				 * @param b Le premier facteur.
				 * @param c Le second facteur.
				 * @return Le résultat modulo 2^32.
				 */
				static inline int32 MLA_ovflw(int32 a, int32 b, int32 c) {
					return ADD32_ovflw(a, (int32)((uint32)b * (uint32)c));
				}

				/**
				 * @fn LSHIFT_ovflw
				 * @brief Décalage à gauche avec débordement permis.
				 * @param a La valeur.
				 * @param s Le décalage.
				 * @return a << s modulo 2^32.
				 */
				static inline int32 LSHIFT_ovflw(int32 a, int32 s) {
					return (int32)((uint32)a << s);
				}

				/**
				 * @fn SMLABB_ovflw
				 * @brief a + SMULBB(b, c) avec débordement permis.
				 * @param a L'accumulateur.
				 * @param b Le premier facteur 16 bits.
				 * @param c Le second facteur 16 bits.
				 * @return Le résultat modulo 2^32.
				 */
				static inline int32 SMLABB_ovflw(int32 a, int32 b, int32 c) {
					return ADD32_ovflw(a, SMULBB(b, c));
				}

				// silk_ADD_SAT32 : addition saturée dans le domaine int32.
				/**
				 * @fn ADD_SAT32
				 * @brief silk_ADD_SAT32 : somme saturée dans le domaine int32.
				 * @param a Le premier terme.
				 * @param b Le second terme.
				 * @return a + b, saturé.
				 */
				static inline int32 ADD_SAT32(int32 a, int32 b) {
					int64 r = (int64)a + (int64)b;
					if (r > kInt32Max)
						r = kInt32Max;
					else if (r < kInt32Min)
						r = kInt32Min;
					return (int32)r;
				}

				// silk_RAND : LCG (RAND_INCREMENT + seed*RAND_MULTIPLIER, débordement ok).
				/**
				 * @fn RAND
				 * @brief silk_RAND : le générateur congruentiel linéaire de SILK.
				 * @param seed La graine courante.
				 * @return 907633515 + seed x 196314165, modulo 2^32.
				 */
				static inline int32 RAND(int32 seed) {
					return MLA_ovflw(907633515, seed, 196314165);
				}

				// silk_DIV32_varQ : approximation de (a32<<Qres)/b32.
				/**
				 * @fn DIV32_varQ
				 * @brief silk_DIV32_varQ : approximation de (a32 << Qres) / b32.
				 * @param a32 Le numérateur.
				 * @param b32 Le dénominateur, non nul.
				 * @param Qres Le format du résultat.
				 * @return Le quotient approché, saturé.
				 */
				static int32 DIV32_varQ(int32 a32, int32 b32, int32 Qres);
				// silk_INVERSE32_varQ : approximation de (1<<Qres)/b32.
				/**
				 * @fn INVERSE32_varQ
				 * @brief silk_INVERSE32_varQ : approximation de (1 << Qres) / b32.
				 * @param b32 Le dénominateur, non nul.
				 * @param Qres Le format du résultat.
				 * @return L'inverse approché, saturé.
				 */
				static int32 INVERSE32_varQ(int32 b32, int32 Qres);

				// silk_log2lin : approximation de 2^() (inverse de silk_lin2log). Q7 → linéaire.
				/**
				 * @fn log2lin
				 * @brief silk_log2lin : approximation de 2^x, l'inverse de silk_lin2log.
				 * @param inLog_Q7 L'exposant en Q7.
				 * @return La valeur linéaire ; 0 si inLog_Q7 < 0, kInt32Max si inLog_Q7 >= 3967.
				 */
				static int32 log2lin(int32 inLog_Q7);
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKSILKMATH_H__
