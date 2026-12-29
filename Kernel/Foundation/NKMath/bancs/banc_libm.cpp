// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// banc_libm.cpp
// =============================================================================
// Description :
//   Le banc de NkLibm contre la libm : écart en ULP sur des valeurs tirées au hasard, valeurs spéciales au bit
//   près et temps. Le code de sortie vaut 0 seulement si tous les critères tiennent.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

// =============================================================================
// NKMath/bancs/banc_libm.cpp
// Le banc de NkLibm CONTRE la libm : écart en ULP sur des millions de valeurs
// tirées au hasard dans chaque plage, valeurs spéciales au bit près, et temps.
//
// Critères (code de sortie 0 seulement si tous tiennent) :
//   - Fabs, Copysign, Trunc, Floor, Ceil, Round, Sqrt : 0 ULP (identiques) ;
//   - Sin, Cos, Exp, Log (float64) : au plus 1 ULP de la libm ;
//   - Tan (float64) : au plus 2 ULP (quotient de deux noyaux) ;
//   - versions float32 : au plus 1 ULP (en float) de sinf, cosf, expf, logf.
// Contre-épreuves : compiler NkLibm.cpp avec -DNK_LIBM_CONTRE_EPREUVE=1 (un terme
// du sinus en moins) ou =2 (un bit de 2/pi faux) : le banc doit échouer.
//
// Ce banc emploie <math.h> et <stdio.h> : la libm est l'objet de la comparaison.
//
// DATE : 2026-10-22
// =============================================================================
#include "NKMath/NkLibm.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace L = nkentseu::math::libm;

namespace {

	uint64_t gState = 0x9E3779B97F4A7C15ull;

	uint64_t Alea() {
		gState ^= gState << 13;
		gState ^= gState >> 7;
		gState ^= gState << 17;
		return gState;
	}

	double Unif(double a, double b) {
		return a + (b - a) * ((double)(Alea() >> 11) * 0x1p-53);
	}

	// |x| réparti en logarithme entre a et b, signe au hasard si signe != 0.
	double LogUnif(double a, double b, int signe) {
		const double v = exp(Unif(log(a), log(b)));
		return (signe && (Alea() & 1)) ? -v : v;
	}

	int64_t Ordonne(double x) {
		int64_t i;
		memcpy(&i, &x, 8);
		return i < 0 ? INT64_MIN - i : i;
	}

	uint64_t Ulp(double a, double b) {
		if (a != a && b != b)
			return 0;
		if (a != a || b != b)
			return UINT64_MAX;
		const int64_t d = Ordonne(a) - Ordonne(b);
		return (uint64_t)(d < 0 ? -d : d);
	}

	int32_t Ordonne32(float x) {
		int32_t i;
		memcpy(&i, &x, 4);
		return i < 0 ? INT32_MIN - i : i;
	}

	uint64_t Ulp32(float a, float b) {
		if (a != a && b != b)
			return 0;
		if (a != a || b != b)
			return UINT64_MAX;
		const int64_t d = (int64_t)Ordonne32(a) - (int64_t)Ordonne32(b);
		return (uint64_t)(d < 0 ? -d : d);
	}

	double Seconds() {
		LARGE_INTEGER t, f;
		QueryPerformanceCounter(&t);
		QueryPerformanceFrequency(&f);
		return (double)t.QuadPart / (double)f.QuadPart;
	}

	const int kN = 1000000;
	double gX[kN];
	volatile double gPuits;
	int gFautes = 0;

	typedef double (*F64)(double);
	typedef float (*F32)(float);

	void Cas(const char *name, const char *plage, double (*nk)(double), double (*ref)(double), uint64_t tolere) {
		uint64_t worst = 0, sup1 = 0, egaux = 0;
		double worstX = 0.0;
		for (int i = 0; i < kN; ++i) {
			const uint64_t u = Ulp(nk(gX[i]), ref(gX[i]));
			if (u == 0)
				++egaux;
			if (u > 1)
				++sup1;
			if (u > worst) {
				worst = u;
				worstX = gX[i];
			}
		}
		// Le temps : meilleur de 5 passes ALTERNÉES (la machine fait autre chose).
		double tn = 1e30, tl = 1e30, s = 0.0;
		for (int passe = 0; passe < 5; ++passe) {
			double t0 = Seconds();
			for (int i = 0; i < kN; ++i)
				s += nk(gX[i]);
			double t1 = Seconds();
			for (int i = 0; i < kN; ++i)
				s += ref(gX[i]);
			double t2 = Seconds();
			if (t1 - t0 < tn)
				tn = t1 - t0;
			if (t2 - t1 < tl)
				tl = t2 - t1;
		}
		gPuits = s;
		const double t0 = 0.0, t1 = tn, t2 = tn + tl;
		const bool ok = worst <= tolere;
		if (!ok)
			++gFautes;
		printf("%-9s %-22s pire %-6llu >1ulp %-7llu identiques %6.2f%%  nk %6.1f ns  libm %6.1f ns  %s", name, plage,
			   (unsigned long long)worst, (unsigned long long)sup1, 100.0 * (double)egaux / kN, (t1 - t0) * 1e9 / kN,
			   (t2 - t1) * 1e9 / kN, ok ? "OK" : "FAUTE");
		if (worst > 0)
			printf("  (pire en x = %.17g)", worstX);
		printf("\n");
	}

	void Cas32(const char *name, const char *plage, float (*nk)(float), float (*ref)(float)) {
		uint64_t worst = 0;
		float worstX = 0.0f;
		for (int i = 0; i < kN; ++i) {
			const float x = (float)gX[i];
			const uint64_t u = Ulp32(nk(x), ref(x));
			if (u > worst) {
				worst = u;
				worstX = x;
			}
		}
		double tn = 1e30, tl = 1e30, s = 0.0;
		for (int passe = 0; passe < 5; ++passe) {
			double t0 = Seconds();
			for (int i = 0; i < kN; ++i)
				s += nk((float)gX[i]);
			double t1 = Seconds();
			for (int i = 0; i < kN; ++i)
				s += ref((float)gX[i]);
			double t2 = Seconds();
			if (t1 - t0 < tn)
				tn = t1 - t0;
			if (t2 - t1 < tl)
				tl = t2 - t1;
		}
		gPuits = s;
		const double t0 = 0.0, t1 = tn, t2 = tn + tl;
		const bool ok = worst <= 1;
		if (!ok)
			++gFautes;
		printf("%-9s %-22s pire %-6llu (float)                        nk %6.1f ns  libm %6.1f ns  %s", name, plage,
			   (unsigned long long)worst, (t1 - t0) * 1e9 / kN, (t2 - t1) * 1e9 / kN, ok ? "OK" : "FAUTE");
		if (worst > 0)
			printf("  (pire en x = %.9g)", (double)worstX);
		printf("\n");
	}

	// Les enveloppes : les mêmes signatures pour NkLibm et la libm.
	double NkSin(double x) {
		return L::Sin(x);
	}

	double NkCos(double x) {
		return L::Cos(x);
	}

	double NkTan(double x) {
		return L::Tan(x);
	}

	double NkExp(double x) {
		return L::Exp(x);
	}

	double NkLog(double x) {
		return L::Log(x);
	}

	double NkSqrt(double x) {
		return L::Sqrt(x);
	}

	double NkFloor(double x) {
		return L::Floor(x);
	}

	double NkCeil(double x) {
		return L::Ceil(x);
	}

	double NkTrunc(double x) {
		return L::Trunc(x);
	}

	double NkRound(double x) {
		return L::Round(x);
	}

	double NkFabs(double x) {
		return L::Fabs(x);
	}

	double CSin(double x) {
		return sin(x);
	}

	double CCos(double x) {
		return cos(x);
	}

	double CTan(double x) {
		return tan(x);
	}

	double CExp(double x) {
		return exp(x);
	}

	double CLog(double x) {
		return log(x);
	}

	double CSqrt(double x) {
		return sqrt(x);
	}

	double CFloor(double x) {
		return floor(x);
	}

	double CCeil(double x) {
		return ceil(x);
	}

	double CTrunc(double x) {
		return trunc(x);
	}

	double CRound(double x) {
		return round(x);
	}

	double CFabs(double x) {
		return fabs(x);
	}

	float NkSinf(float x) {
		return L::Sin(x);
	}

	float NkCosf(float x) {
		return L::Cos(x);
	}

	float NkExpf(float x) {
		return L::Exp(x);
	}

	float NkLogf(float x) {
		return L::Log(x);
	}

	float NkSqrtf(float x) {
		return L::Sqrt(x);
	}

	float CSinf(float x) {
		return sinf(x);
	}

	float CCosf(float x) {
		return cosf(x);
	}

	float CExpf(float x) {
		return expf(x);
	}

	float CLogf(float x) {
		return logf(x);
	}

	float CSqrtf(float x) {
		return sqrtf(x);
	}

	void Fill(double a, double b) {
		for (int i = 0; i < kN; ++i)
			gX[i] = Unif(a, b);
	}

	void FillLog(double a, double b, int signe) {
		for (int i = 0; i < kN; ++i)
			gX[i] = LogUnif(a, b, signe);
	}

	// Les valeurs spéciales, au bit près.
	void Speciales() {
		const double inf = 1.0 / 0.0 * 1.0, nan = inf - inf;
		const double v[] = {0.0,
							-0.0,
							inf,
							-inf,
							nan,
							1e-310,
							-1e-310,
							5e-324,
							1e-20,
							0.5,
							-0.5,
							1.0,
							-1.0,
							2.5,
							-2.5,
							0.49999999999999994,
							-0.49999999999999994,
							4503599627370495.5,
							1e22,
							-1e22,
							1e300,
							1.5707963267948966,
							3.141592653589793,
							6.283185307179586,
							7.0e15,
							709.78,
							-745.1,
							710.0};
		int fautes = 0;
		for (double x : v) {
			struct {
					const char *name;
					double a, b;
					uint64_t tol;
			} t[] = {
				{"fabs", L::Fabs(x), fabs(x), 0},	 {"trunc", L::Trunc(x), trunc(x), 0},
				{"floor", L::Floor(x), floor(x), 0}, {"ceil", L::Ceil(x), ceil(x), 0},
				{"round", L::Round(x), round(x), 0}, {"sqrt", L::Sqrt(x), sqrt(x), 0},
				{"sin", L::Sin(x), sin(x), 1},		 {"cos", L::Cos(x), cos(x), 1},
				{"tan", L::Tan(x), tan(x), 2},		 {"exp", L::Exp(x), exp(x), 1},
				{"log", L::Log(x), log(x), 1},
			};

			for (auto &c : t) {
				// Les zéros signés doivent garder leur signe : 0 ULP s'entend au bit près.
				uint64_t ba, bb;
				memcpy(&ba, &c.a, 8);
				memcpy(&bb, &c.b, 8);
				const bool sameBits = ba == bb || (c.a != c.a && c.b != c.b);
				if (Ulp(c.a, c.b) > c.tol || (c.tol == 0 && !sameBits)) {
					printf("  SPECIALE FAUTE %s(%.17g) : nk %.17g, libm %.17g\n", c.name, x, c.a, c.b);
					++fautes;
				}
			}
		}
		printf("valeurs speciales : %d fautes sur %d\n", fautes, (int)(sizeof(v) / sizeof(v[0])) * 11);
		gFautes += fautes;
	}

	// ── Contre les résultats CORRECTS (reference_libm.py) ───────────────────
	struct Summary {
			const char *name;
			uint64_t tol, n = 0, worstNk = 0, worstLibm = 0, exactNk = 0, exactLibm = 0, sup1Nk = 0, sup1Libm = 0;
			double worstX = 0.0;
	};

	double De64(uint64_t u) {
		double d;
		memcpy(&d, &u, 8);
		return d;
	}

	float De32(uint32_t u) {
		float f;
		memcpy(&f, &u, 4);
		return f;
	}

	void Compter(Summary &b, uint64_t uNk, uint64_t uLibm, double x) {
		++b.n;
		if (uNk == 0)
			++b.exactNk;
		if (uLibm == 0)
			++b.exactLibm;
		if (uNk > 1)
			++b.sup1Nk;
		if (uLibm > 1)
			++b.sup1Libm;
		if (uNk > b.worstNk) {
			b.worstNk = uNk;
			b.worstX = x;
		}
		if (uLibm > b.worstLibm)
			b.worstLibm = uLibm;
	}

	int Reference(const char *path) {
		FILE *f = fopen(path, "r");
		if (f == nullptr) {
			printf("reference introuvable : %s\n", path);
			return 2;
		}
		Summary b[] = {{"sin", 1},	{"cos", 1},	 {"tan", 2},  {"exp", 1},  {"log", 1},	{"sqrt", 0},
					   {"sinf", 1}, {"cosf", 1}, {"expf", 1}, {"logf", 1}, {"sqrtf", 0}};
		char name[16];
		unsigned long long ux, uy;
		while (fscanf(f, "%15s %llx %llx", name, &ux, &uy) == 3) {
			for (Summary &c : b) {
				if (strcmp(name, c.name) != 0)
					continue;
				if (name[strlen(name) - 1] == 'f') {
					const float x = De32((uint32_t)ux), juste = De32((uint32_t)uy);
					float nk = 0, lm = 0;
					if (c.name[0] == 's' && c.name[1] == 'i') {
						nk = L::Sin(x);
						lm = sinf(x);
					} else if (c.name[0] == 'c') {
						nk = L::Cos(x);
						lm = cosf(x);
					} else if (c.name[0] == 'e') {
						nk = L::Exp(x);
						lm = expf(x);
					} else if (c.name[0] == 'l') {
						nk = L::Log(x);
						lm = logf(x);
					} else {
						nk = L::Sqrt(x);
						lm = sqrtf(x);
					}
					Compter(c, Ulp32(nk, juste), Ulp32(lm, juste), (double)x);
				} else {
					const double x = De64(ux), juste = De64(uy);
					double nk = 0, lm = 0;
					switch (c.name[0] == 's'
								? (c.name[1] == 'i' ? 0 : 5)
								: (c.name[0] == 'c' ? 1 : (c.name[0] == 't' ? 2 : (c.name[0] == 'e' ? 3 : 4)))) {
						case 0:
							nk = L::Sin(x);
							lm = sin(x);
							break;
						case 1:
							nk = L::Cos(x);
							lm = cos(x);
							break;
						case 2:
							nk = L::Tan(x);
							lm = tan(x);
							break;
						case 3:
							nk = L::Exp(x);
							lm = exp(x);
							break;
						case 4:
							nk = L::Log(x);
							lm = log(x);
							break;
						default:
							nk = L::Sqrt(x);
							lm = sqrt(x);
							break;
					}
					Compter(c, Ulp(nk, juste), Ulp(lm, juste), x);
				}
			}
		}
		fclose(f);
		int fautes = 0;
		printf("ecart au resultat CORRECT (arrondi exact, calcule a 50 chiffres) :\n");
		printf("%-6s %8s | %-28s | %-28s\n", "", "points", "NkLibm : pire, >1 ulp, exacts",
			   "libm : pire, >1 ulp, exacts");
		for (Summary &c : b) {
			const bool ok = c.n > 0 && c.worstNk <= c.tol;
			if (!ok)
				++fautes;
			printf("%-6s %8llu | %4llu ulp %6llu %7.3f%%   | %4llu ulp %6llu %7.3f%%   %s", c.name,
				   (unsigned long long)c.n, (unsigned long long)c.worstNk, (unsigned long long)c.sup1Nk,
				   c.n ? 100.0 * (double)c.exactNk / (double)c.n : 0.0, (unsigned long long)c.worstLibm,
				   (unsigned long long)c.sup1Libm, c.n ? 100.0 * (double)c.exactLibm / (double)c.n : 0.0,
				   ok ? "OK" : "FAUTE");
			if (c.worstNk > 0)
				printf("  (pire nk en x = %.17g)", c.worstX);
			printf("\n");
		}
		printf("fautes : %d\n", fautes);
		return fautes == 0 ? 0 : 1;
	}

} // namespace

int main(int argc, char **argv) {
	if (argc >= 3 && strcmp(argv[1], "--reference") == 0)
		return Reference(argv[2]);
	const double pi = 3.141592653589793;
	Speciales();

	Fill(-pi / 4, pi / 4);
	Cas("sin", "[-pi/4, pi/4]", NkSin, CSin, 1);
	Cas("cos", "[-pi/4, pi/4]", NkCos, CCos, 1);
	Cas("tan", "[-pi/4, pi/4]", NkTan, CTan, 2);
	Fill(-100.0, 100.0);
	Cas("sin", "[-100, 100]", NkSin, CSin, 1);
	Cas("cos", "[-100, 100]", NkCos, CCos, 1);
	Cas("tan", "[-100, 100]", NkTan, CTan, 2);
	Fill(-1e6, 1e6);
	Cas("sin", "[-1e6, 1e6]", NkSin, CSin, 1);
	Cas("cos", "[-1e6, 1e6]", NkCos, CCos, 1);
	FillLog(2e6, 1e22, 1);
	Cas("sin", "|x| 2e6..1e22", NkSin, CSin, 1);
	Cas("cos", "|x| 2e6..1e22", NkCos, CCos, 1);
	Cas("tan", "|x| 2e6..1e22", NkTan, CTan, 2);
	FillLog(1e22, 1e308, 1);
	Cas("sin", "|x| 1e22..1e308", NkSin, CSin, 1);
	Cas("cos", "|x| 1e22..1e308", NkCos, CCos, 1);

	Fill(-745.0, 709.0);
	Cas("exp", "[-745, 709]", NkExp, CExp, 1);
	Fill(-1.0, 1.0);
	Cas("exp", "[-1, 1]", NkExp, CExp, 1);
	FillLog(1e-307, 1e308, 0);
	Cas("log", "1e-307..1e308", NkLog, CLog, 1);
	Fill(0.5, 2.0);
	Cas("log", "[0,5 ; 2]", NkLog, CLog, 1);

	FillLog(1e-300, 1e300, 0);
	Cas("sqrt", "1e-300..1e300", NkSqrt, CSqrt, 0);
	FillLog(1e-3, 1e17, 1);
	Cas("floor", "|x| 1e-3..1e17", NkFloor, CFloor, 0);
	Cas("ceil", "|x| 1e-3..1e17", NkCeil, CCeil, 0);
	Cas("trunc", "|x| 1e-3..1e17", NkTrunc, CTrunc, 0);
	Cas("round", "|x| 1e-3..1e17", NkRound, CRound, 0);
	Cas("fabs", "|x| 1e-3..1e17", NkFabs, CFabs, 0);

	Fill(-100.0, 100.0);
	Cas32("sinf", "[-100, 100]", NkSinf, CSinf);
	Cas32("cosf", "[-100, 100]", NkCosf, CCosf);
	Fill(-87.0, 88.0);
	Cas32("expf", "[-87, 88]", NkExpf, CExpf);
	FillLog(1e-37, 1e38, 0);
	Cas32("logf", "1e-37..1e38", NkLogf, CLogf);
	Cas32("sqrtf", "1e-37..1e38", NkSqrtf, CSqrtf);

	printf("fautes : %d\n", gFautes);
	return gFautes == 0 ? 0 : 1;
}
