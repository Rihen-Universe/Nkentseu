// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkDrapeCuit — le DRAPÉ CUIT (03/12/2026, § T de Tests/agents_14-10/MANDATS_01-12.md :
// « les tissus dans le moteur » ; Rodolf, 02/12 : « oui, c'est absolument ce que je veux »).
//
// Un tissu (NkCloth, XPBD, NKPhysics) tombe UNE fois sur les objets d'une scène fixe, puis
// sa forme de repos est écrite en .obj : la scène la rend comme n'importe quel maillage, le
// rendu ne coûte rien de plus. C'est la couette et le plaid du lit de la maison, puis les
// coussins et les vêtements sur cintres.
//
//   NkDrapeCuit.exe <patron.txt> [--mutation sans_maillage|sans_auto|energie]
//
// LE PATRON (texte, une directive par ligne, # = commentaire) :
//   nom <groupe>                       nom du groupe écrit dans le .obj
//   duree <s>  pas <dt>  sous_pas <n>  iterations <n>  gravite <x y z>
//   compliance <structurelle> <cisaillement> <flexion>    (m/N, XPBD : 0 = rigide)
//   amortissement <1/s>  frottement <mu>  epaisseur <m>  auto_collision <0|1>
//   grille <nx> <ny> <ox oy oz> <dux duy duz> <dvx dvy dvz> <masse>   nappe plane
//   grille_obj <fichier> <nx> <ny> <masse>   positions de REPOS lues (lignes « v »,
//                                            particule (i, j) = v n° j nx + i) : un plaid plié
//   tassement <fraction> <amplitude m> <longueur m> <graine>   le tissu posé plus serré que
//                                            sa taille (en travers de son plan) : il a du mou
//   froissage <amplitude m> <longueur m> <graine>   relief initial le long de la normale
//   maillage <fichier.obj> <préfixe> [<préfixe>...]  les groupes dont le nom commence par
//                                            un préfixe deviennent le maillage de collision
//                                            (NkBodyProximity : distance EXACTE, signée)
//   plan <px py pz> <nx ny nz>   boite <cx cy cz> <hx hy hz>   sphere <cx cy cz> <r>
//   sortie <fichier.obj>  journal <fichier.txt>  journal_pas <s>
//
// LA PRÉCISION : la scène est en coordonnées du document (x ~ 13 m, z ~ -15 m). En float32,
// un ulp y vaut 2e-6 m, et la chute d'un sous-pas (g h², h = 1/960 s) 1e-5 m : cinq ulps. Le
// tissu est donc simulé dans un repère LOCAL centré sur la nappe (tout est translaté à la
// lecture, et rendu à l'écriture).
//
// LE JOURNAL (lu par le banc, Tissus_03-12\outils\tx_banc.py) : énergie cinétique et
// potentielle toutes les `journal_pas` secondes, puis l'AUDIT de la forme finale, calculé ici
// et non pas déduit des statistiques du solveur :
//   dmin_maillage    distance signée minimale des particules libres au maillage de collision
//   dedans_maillage  particules dont le centre est SOUS la surface (distance < 0)
//   penet_formes     pénétration maximale des centres dans les plans et les boîtes
//   inter_auto       arêtes du tissu qui traversent un triangle du tissu (sans sommet commun)
//   inter_maillage   arêtes du tissu qui traversent un triangle du maillage de collision
// Les mutations (contre-épreuves) : sans_maillage (le maillage n'est pas branché : le tissu
// traverse le lit), sans_auto (l'auto-collision coupée : les couches d'un plaid plié se
// confondent), energie (amortissement négatif : l'énergie doit monter), sans_orientation (les
// groupes tournés vers l'intérieur ne sont pas retournés : voir OrienterGroupe), ancien_contact
// (03/12/2026 : le contact d'avant, frottement à la profondeur r et projection qui injecte de la vitesse).
// (03/12/2026) Le COUSSIN : « coussin <bombe> » coud deux panneaux de la grille par leur bord, et
// « pression <cible m³> <compliance> [rampe s] » le gonfle (contrainte de volume de NkCloth ; la rampe
// mène la cible du volume cousu à la cible en <rampe> s ; mutation sans_rampe = la cible dès le départ).
// (04/12/2026, tissus-xpbd-3) « pregonflage <s> » : le coussin gonflé sans gravité puis lâché au repos ; mutations
// ancien_signe (le côté lu sur un seul triangle, NkBodySDF.h), frottement_passe (NkCloth.h, frictionSubstepDepth),
// sans_pregonflage, sans_amort_flexion (« amort_flexion <beta> », XPBD éq. 26 sur la flexion) ; l'audit compte aussi dedans_enroulement (le nombre d'enroulement, sans code commun avec la requête).
//
// (04/12/2026, tissus-xpbd-5) « pregonflage <s> pose » : le prégonflage garde la gravité (le coussin s'affaisse
// pendant le gonflage amorti, il part au repos déjà posé) ; mutation preg_sans_pesanteur.
// Zéro STL : NkVector, NkFile ; le C (stdio) pour formater, comme les sondes du dépôt.
// =============================================================================
#include "NKPhysics/NkCloth.h"
#include "NKPhysics/NkBodySDF.h"
#include "NKFileSystem/NkFile.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKMath/NkFunctions.h"
#include <stdio.h>
#include <stdarg.h>

using namespace nkentseu;
using namespace nkentseu::physics;
using nkentseu::math::NkSqrt;

namespace {

	// ── texte ──────────────────────────────────────────────────────────────────
	struct Texte {
			NkVector<char> c;
			void Fmt(const char *fmt, ...) {
				char buf[1024];
				va_list ap;
				va_start(ap, fmt);
				const int n = vsnprintf(buf, sizeof(buf), fmt, ap);
				va_end(ap);
				for (int k = 0; k < n && k < (int)sizeof(buf) - 1; ++k)
					c.PushBack(buf[k]);
			}
			bool Ecrire(const char *chemin) {
				c.PushBack('\0');
				const bool ok = NkFile::WriteAllText(chemin, c.Data());
				c.Resize(c.Size() - 1);
				return ok;
			}
	};

	bool Egal(const char *a, const char *b) {
		while (*a && *a == *b) {
			++a;
			++b;
		}
		return *a == *b;
	}
	bool CommencePar(const char *s, const char *p) {
		while (*p) {
			if (*s != *p)
				return false;
			++s;
			++p;
		}
		return true;
	}
	void Copier(char *dst, uint32 cap, const char *src) {
		uint32 k = 0;
		while (src[k] && k + 1 < cap) {
			dst[k] = src[k];
			++k;
		}
		dst[k] = '\0';
	}

	// Un nombre décimal (signe, chiffres, point, exposant) ou une fraction « a/b ».
	float64 NombreSimple(const char *s, bool &ok) {
		float64 sgn = 1.0, v = 0.0;
		if (*s == '-' || *s == '+') {
			if (*s == '-')
				sgn = -1.0;
			++s;
		}
		bool chiffre = false;
		while (*s >= '0' && *s <= '9') {
			v = v * 10.0 + (float64)(*s - '0');
			++s;
			chiffre = true;
		}
		if (*s == '.') {
			++s;
			float64 f = 0.1;
			while (*s >= '0' && *s <= '9') {
				v += f * (float64)(*s - '0');
				f *= 0.1;
				++s;
				chiffre = true;
			}
		}
		if (*s == 'e' || *s == 'E') {
			++s;
			int32 es = 1, e = 0;
			if (*s == '-' || *s == '+') {
				if (*s == '-')
					es = -1;
				++s;
			}
			while (*s >= '0' && *s <= '9') {
				e = e * 10 + (*s - '0');
				++s;
			}
			for (int32 k = 0; k < e; ++k)
				v = es > 0 ? v * 10.0 : v * 0.1;
		}
		if (*s == '/') {
			bool ok2 = true;
			const float64 d = NombreSimple(s + 1, ok2);
			ok = ok && chiffre && ok2 && d != 0.0;
			return ok ? sgn * v / d : 0.0;
		}
		if (*s != '\0' || !chiffre)
			ok = false;
		return sgn * v;
	}
	float32 Nombre(const char *s, bool &ok) {
		return (float32)NombreSimple(s, ok);
	}
	int32 Entier(const char *s, bool &ok) {
		int32 sgn = 1, v = 0;
		if (*s == '-') {
			sgn = -1;
			++s;
		}
		if (!(*s >= '0' && *s <= '9'))
			ok = false;
		while (*s >= '0' && *s <= '9') {
			v = v * 10 + (*s - '0');
			++s;
		}
		return sgn * v;
	}

	// Découpe un tampon en lignes de mots (le tampon est modifié : '\0' aux séparateurs).
	struct Lignes {
			NkVector<char> buf;
			NkVector<uint32> debut, nombre; // par ligne : premier mot, nombre de mots
			NkVector<const char *> mots;
			bool Lire(const char *chemin) {
				NkVector<nk_uint8> b = NkFile::ReadAllBytes(chemin);
				if (b.Size() == 0)
					return false;
				buf.Resize(b.Size() + 1);
				for (uint32 k = 0; k < (uint32)b.Size(); ++k)
					buf[k] = (char)b[k];
				buf[b.Size()] = '\0';
				char *p = buf.Data();
				const uint32 n = (uint32)b.Size();
				uint32 k = 0;
				while (k < n) {
					debut.PushBack((uint32)mots.Size());
					uint32 nm = 0;
					bool comm = false;
					while (k < n && p[k] != '\n') {
						if (p[k] == ' ' || p[k] == '\t' || p[k] == '\r') {
							p[k] = '\0';
							++k;
							continue;
						}
						if (p[k] == '#' && nm == 0)
							comm = true;
						if (!comm) {
							mots.PushBack(p + k);
							++nm;
						}
						while (k < n && p[k] != ' ' && p[k] != '\t' && p[k] != '\r' && p[k] != '\n')
							++k;
					}
					if (k < n)
						p[k++] = '\0';
					nombre.PushBack(nm);
				}
				return true;
			}
			uint32 Count() const {
				return (uint32)debut.Size();
			}
			uint32 N(uint32 l) const {
				return nombre[l];
			}
			const char *M(uint32 l, uint32 m) const {
				return mots[debut[l] + m];
			}
	};

	// ── le bruit (valeur sur un réseau, interpolation douce) ─────────────────────
	float32 Hache(int32 x, int32 y, uint32 graine) {
		uint32 h = (uint32)x * 73856093u ^ (uint32)y * 19349663u ^ graine * 83492791u;
		h ^= h >> 13;
		h *= 0x5bd1e995u;
		h ^= h >> 15;
		return (float32)(h & 0xFFFFFFu) / (float32)0xFFFFFF * 2.f - 1.f;
	}
	int32 Plancher(float32 x) {
		const int32 i = (int32)x;
		return (x < (float32)i) ? i - 1 : i;
	}
	float32 BruitValeur(float32 x, float32 y, uint32 graine) {
		const int32 ix = Plancher(x), iy = Plancher(y);
		float32 fx = x - (float32)ix, fy = y - (float32)iy;
		fx = fx * fx * (3.f - 2.f * fx);
		fy = fy * fy * (3.f - 2.f * fy);
		const float32 a = Hache(ix, iy, graine), b = Hache(ix + 1, iy, graine);
		const float32 c = Hache(ix, iy + 1, graine), d = Hache(ix + 1, iy + 1, graine);
		return (a + (b - a) * fx) + ((c + (d - c) * fx) - (a + (b - a) * fx)) * fy;
	}
	// trois octaves (L, L/2, L/4), poids 1, 1/2, 1/4, normalisées : |bruit| <= 1
	float32 Bruit(float32 u, float32 v, float32 L, uint32 graine) {
		float32 s = 0.f, w = 1.f, tot = 0.f, f = 1.f / L;
		for (uint32 o = 0; o < 3; ++o) {
			s += w * BruitValeur(u * f, v * f, graine + 101u * o);
			tot += w;
			w *= 0.5f;
			f *= 2.f;
		}
		return s / tot;
	}

	// ── le .obj ──────────────────────────────────────────────────────────────────
	int32 IndiceFace(const char *s, int32 nv) {
		int32 sgn = 1, v = 0;
		if (*s == '-') {
			sgn = -1;
			++s;
		}
		while (*s >= '0' && *s <= '9') {
			v = v * 10 + (*s - '0');
			++s;
		}
		return sgn > 0 ? v - 1 : nv - v;
	}
	// L'ORIENTATION d'un groupe : NkBodyProximity signe la distance par la normale du triangle le
	// plus proche, donc un groupe tourné vers l'intérieur fait passer le DEHORS pour le dedans, et la
	// projection pousse le tissu DANS l'objet. Mesuré le 03/12 sur le lit de la suite : le matelas, le
	// cadre et la tête de la scène ont un volume signé NÉGATIF (-0,807 m³ pour 0,815 m³ de matelas) ;
	// la couette y explosait (étirement 257 % à 0,3 s, 1 522 traversées). Un groupe de volume signé
	// négatif est donc retourné (indices 1 et 2 échangés) ; un groupe ouvert (volume ~ 0) est gardé.
	bool gSansOrientation = false; // la mutation « sans_orientation » (contre-épreuve) : rien n'est retourné
	uint32 OrienterGroupe(const NkVector<NkVec3f> &V, NkVector<uint32> &I, uint32 t0) {
		if (gSansOrientation)
			return 0;
		// en float64 et relatif au premier sommet du groupe : à 16 m de l'origine, a·(b x c) en float32
		// perd ~4e-4 par triangle, autant que le volume d'un pied de lit
		float64 vol = 0.0;
		const uint32 t1 = (uint32)I.Size() / 3;
		if (t1 <= t0)
			return 0;
		const NkVec3f o = V[I[t0 * 3]];
		for (uint32 t = t0; t < t1; ++t) {
			const NkVec3f &a = V[I[t * 3]], &b = V[I[t * 3 + 1]], &c = V[I[t * 3 + 2]];
			const float64 ax = (float64)a.x - o.x, ay = (float64)a.y - o.y, az = (float64)a.z - o.z;
			const float64 bx = (float64)b.x - o.x, by = (float64)b.y - o.y, bz = (float64)b.z - o.z;
			const float64 cx = (float64)c.x - o.x, cy = (float64)c.y - o.y, cz = (float64)c.z - o.z;
			vol += (ax * (by * cz - bz * cy) - ay * (bx * cz - bz * cx) + az * (bx * cy - by * cx)) / 6.0;
		}
		if (vol >= 0.0)
			return 0;
		for (uint32 t = t0; t < t1; ++t) {
			const uint32 s = I[t * 3 + 1];
			I[t * 3 + 1] = I[t * 3 + 2];
			I[t * 3 + 2] = s;
		}
		return 1;
	}

	// Ajoute à (V, I) les triangles des groupes dont le nom commence par un des préfixes, chaque groupe
	// orienté vers le dehors (OrienterGroupe) ; `nRetournes` compte les groupes retournés.
	bool LireMaillage(const char *chemin, const char *const *pref, uint32 npref, NkVector<NkVec3f> &V,
					  NkVector<uint32> &I, uint32 &nFaces, uint32 &nRetournes) {
		Lignes L;
		if (!L.Lire(chemin))
			return false;
		NkVector<NkVec3f> tous;
		NkVector<int32> remap;
		bool garde = false;
		nFaces = 0;
		nRetournes = 0;
		uint32 debutGroupe = (uint32)I.Size() / 3;
		for (uint32 l = 0; l < L.Count(); ++l) {
			const uint32 n = L.N(l);
			if (n == 0)
				continue;
			const char *m0 = L.M(l, 0);
			if (Egal(m0, "v") && n >= 4) {
				bool ok = true;
				tous.PushBack(NkVec3f{Nombre(L.M(l, 1), ok), Nombre(L.M(l, 2), ok), Nombre(L.M(l, 3), ok)});
				remap.PushBack(-1);
			} else if ((Egal(m0, "g") || Egal(m0, "o")) && n >= 2) {
				nRetournes += OrienterGroupe(V, I, debutGroupe);
				debutGroupe = (uint32)I.Size() / 3;
				garde = false;
				for (uint32 k = 0; k < npref; ++k)
					if (CommencePar(L.M(l, 1), pref[k]))
						garde = true;
			} else if (Egal(m0, "f") && garde && n >= 4) {
				int32 idx[64];
				const uint32 nc = (n - 1) < 64u ? (n - 1) : 64u;
				bool bon = true;
				for (uint32 k = 0; k < nc; ++k) {
					idx[k] = IndiceFace(L.M(l, 1 + k), (int32)tous.Size());
					if (idx[k] < 0 || idx[k] >= (int32)tous.Size())
						bon = false;
				}
				if (!bon)
					continue;
				for (uint32 k = 0; k < nc; ++k)
					if (remap[idx[k]] < 0) {
						remap[idx[k]] = (int32)V.Size();
						V.PushBack(tous[idx[k]]);
					}
				for (uint32 k = 1; k + 1 < nc; ++k) { // éventail
					I.PushBack((uint32)remap[idx[0]]);
					I.PushBack((uint32)remap[idx[k]]);
					I.PushBack((uint32)remap[idx[k + 1]]);
				}
				++nFaces;
			}
		}
		nRetournes += OrienterGroupe(V, I, debutGroupe);
		return true;
	}

	// ── l'audit des traversées : arête contre triangle (Möller et Trumbore 1997) ────────
	// tissus-moteur-5 (04/12/2026) : le calcul passe en DOUBLE (positions float32 converties, sans perte) et le seuil du
	// déterminant devient RELATIF : det^2 <= 1e-18 * |d|^2 * |e1|^2 * |e2|^2 (|det| <= 1e-9 * |d||e1||e2|, sans racine).
	// Cause : deux revers v10 comptaient 1 auto-traversée fausse (une diagonale et le triangle du carreau voisin, sans
	// sommet commun, dans un pan plat) : en float32 det = 2,8e-14, du bruit ; en double v = -0,998, hors du triangle.
	// L'ancien code (float32, seuil absolu 1e-14f) est gardé en commentaire à la suite (« ne supprime pas »).
	bool SegmentTriangle(const NkVec3f &p, const NkVec3f &q, const NkVec3f &a, const NkVec3f &b, const NkVec3f &c) {
		const float64 px = (float64)p.x, py = (float64)p.y, pz = (float64)p.z;
		const float64 dx = (float64)q.x - px, dy = (float64)q.y - py, dz = (float64)q.z - pz;
		const float64 e1x = (float64)b.x - (float64)a.x, e1y = (float64)b.y - (float64)a.y, e1z = (float64)b.z - (float64)a.z;
		const float64 e2x = (float64)c.x - (float64)a.x, e2y = (float64)c.y - (float64)a.y, e2z = (float64)c.z - (float64)a.z;
		const float64 hx = dy * e2z - dz * e2y, hy = dz * e2x - dx * e2z, hz = dx * e2y - dy * e2x; // d x e2
		const float64 det = e1x * hx + e1y * hy + e1z * hz;
		const float64 nd = dx * dx + dy * dy + dz * dz, n1 = e1x * e1x + e1y * e1y + e1z * e1z, n2 = e2x * e2x + e2y * e2y + e2z * e2z;
		if (det * det <= 1e-18 * nd * n1 * n2)
			return false;
		const float64 f = 1.0 / det;
		const float64 sx = px - (float64)a.x, sy = py - (float64)a.y, sz = pz - (float64)a.z;
		const float64 u = f * (sx * hx + sy * hy + sz * hz);
		if (u < 0.0 || u > 1.0)
			return false;
		const float64 qx = sy * e1z - sz * e1y, qy = sz * e1x - sx * e1z, qz = sx * e1y - sy * e1x; // s x e1
		const float64 v = f * (dx * qx + dy * qy + dz * qz);
		if (v < 0.0 || u + v > 1.0)
			return false;
		const float64 t = f * (e2x * qx + e2y * qy + e2z * qz);
		return t >= 0.0 && t <= 1.0;
	}
	// ANCIEN (avant tissus-moteur-5) :
	// bool SegmentTriangle(const NkVec3f &p, const NkVec3f &q, const NkVec3f &a, const NkVec3f &b, const NkVec3f &c) {
	//	const NkVec3f d = q - p, e1 = b - a, e2 = c - a;
	//	const NkVec3f h = d.Cross(e2);
	//	const float32 det = e1.Dot(h);
	//	if (det > -1e-14f && det < 1e-14f)
	//		return false;
	//	const float32 f = 1.f / det;
	//	const NkVec3f s = p - a;
	//	const float32 u = f * s.Dot(h);
	//	if (u < 0.f || u > 1.f)
	//		return false;
	//	const NkVec3f qq = s.Cross(e1);
	//	const float32 v = f * d.Dot(qq);
	//	if (v < 0.f || u + v > 1.f)
	//		return false;
	//	const float32 t = f * e2.Dot(qq);
	//	return t >= 0.f && t <= 1.f;
	// }

	// Grille de hachage des triangles (CSR sur une table de taille fixe).
	struct GrilleTri {
			float32 cell = 0.02f, inv = 50.f;
			static constexpr uint32 kTable = 1u << 20;
			NkVector<uint32> start, tri;
			static uint32 H(int32 i, int32 j, int32 k) {
				return ((uint32)i * 73856093u ^ (uint32)j * 19349663u ^ (uint32)k * 83492791u) & (kTable - 1u);
			}
			void Construire(const NkVec3f *V, const uint32 *I, uint32 nt, float32 c) {
				cell = c;
				inv = 1.f / c;
				start.Resize(kTable + 1);
				for (uint32 k = 0; k <= kTable; ++k)
					start[k] = 0;
				for (uint32 pass = 0; pass < 2; ++pass) {
					if (pass == 1) {
						uint32 acc = 0;
						for (uint32 k = 0; k <= kTable; ++k) {
							const uint32 n = start[k];
							start[k] = acc;
							acc += n;
						}
						tri.Resize(acc);
					}
					NkVector<uint32> cur;
					if (pass == 1) {
						cur.Resize(kTable);
						for (uint32 k = 0; k < kTable; ++k)
							cur[k] = start[k];
					}
					for (uint32 t = 0; t < nt; ++t) {
						const NkVec3f &a = V[I[t * 3]], &b = V[I[t * 3 + 1]], &cc = V[I[t * 3 + 2]];
						NkVec3f mn = a, mx = a;
						const NkVec3f pts[2] = {b, cc};
						for (const NkVec3f &p : pts) {
							mn.x = p.x < mn.x ? p.x : mn.x;
							mn.y = p.y < mn.y ? p.y : mn.y;
							mn.z = p.z < mn.z ? p.z : mn.z;
							mx.x = p.x > mx.x ? p.x : mx.x;
							mx.y = p.y > mx.y ? p.y : mx.y;
							mx.z = p.z > mx.z ? p.z : mx.z;
						}
						for (int32 k = Plancher(mn.z * inv); k <= Plancher(mx.z * inv); ++k)
							for (int32 j = Plancher(mn.y * inv); j <= Plancher(mx.y * inv); ++j)
								for (int32 i = Plancher(mn.x * inv); i <= Plancher(mx.x * inv); ++i) {
									const uint32 h = H(i, j, k);
									if (pass == 0)
										++start[h];
									else
										tri[cur[h]++] = t;
								}
					}
				}
			}
	};

	// Nombre d'arêtes (ea, eb) qui traversent un triangle de (TV, TI), sans sommet commun quand
	// `meme` (le tissu contre lui-même : un triangle voisin ne compte pas).
	// (04/12/2026, tissus-moteur-4) `quoi` (facultatif) : les 8 premières traversées (arête, triangle), pour les dire
	// au journal (ligne TRAVERSEE) ; le compte est inchangé.
	uint32 CompterTraversees(const NkVec3f *EV, const uint32 *EA, const uint32 *EB, uint32 ne, const NkVec3f *TV,
							 const uint32 *TI, uint32 nt, const GrilleTri &G, bool meme, NkVector<uint32> *quoi = nullptr) {
		NkVector<uint32> vu;
		vu.Resize(nt);
		for (uint32 t = 0; t < nt; ++t)
			vu[t] = 0xFFFFFFFFu;
		uint32 total = 0;
		for (uint32 e = 0; e < ne; ++e) {
			const NkVec3f &p = EV[EA[e]], &q = EV[EB[e]];
			const NkVec3f mn{p.x < q.x ? p.x : q.x, p.y < q.y ? p.y : q.y, p.z < q.z ? p.z : q.z};
			const NkVec3f mx{p.x > q.x ? p.x : q.x, p.y > q.y ? p.y : q.y, p.z > q.z ? p.z : q.z};
			bool touche = false;
			for (int32 k = Plancher(mn.z * G.inv); k <= Plancher(mx.z * G.inv) && !touche; ++k)
				for (int32 j = Plancher(mn.y * G.inv); j <= Plancher(mx.y * G.inv) && !touche; ++j)
					for (int32 i = Plancher(mn.x * G.inv); i <= Plancher(mx.x * G.inv) && !touche; ++i) {
						const uint32 h = GrilleTri::H(i, j, k);
						for (uint32 s = G.start[h]; s < G.start[h + 1]; ++s) {
							const uint32 t = G.tri[s];
							if (vu[t] == e)
								continue;
							vu[t] = e;
							const uint32 a = TI[t * 3], b = TI[t * 3 + 1], c = TI[t * 3 + 2];
							if (meme && (a == EA[e] || a == EB[e] || b == EA[e] || b == EB[e] || c == EA[e] || c == EB[e]))
								continue;
							if (SegmentTriangle(p, q, TV[a], TV[b], TV[c])) {
								touche = true;
								if (quoi && quoi->Size() < 16) {
									quoi->PushBack(e);
									quoi->PushBack(t);
								}
								break;
							}
						}
					}
			if (touche)
				++total;
		}
		return total;
	}

	// ── le patron ────────────────────────────────────────────────────────────────
	struct Patron {
			char nom[128] = "drape";
			float32 duree = 4.f, dt = 1.f / 60.f, journalPas = 0.1f;
			uint32 sousPas = 16, iterations = 2;
			NkVec3f gravite{0.f, -9.81f, 0.f};
			float32 cStruct = 0.f, cCis = 1e-4f, cFlex = 0.1f;
			float32 amort = 1.f, frott = 0.4f, ep = 0.01f;
			bool autoCol = true;
			uint32 nx = 0, ny = 0;
			NkVec3f o{}, du{}, dv{};
			float32 masse = 1.f;
			char grilleObj[512] = "";
			float32 tassF = 0.f, tassA = 0.f, tassL = 0.3f;
			uint32 tassG = 1;
			float32 froA = 0.f, froL = 0.3f;
			uint32 froG = 2;
			NkVector<collision::NkShape> formes;
			NkVector<NkVec3f> mv;
			NkVector<uint32> mi;
			uint32 retournes = 0;
			char sortie[512] = "";
			char journal[512] = "";
			// (03/12/2026, tissus-xpbd-2) le COUSSIN : deux panneaux de la grille, cousus par leur bord commun
			// (mêmes particules), l'intérieur bombé de +/- coussinBombe le long de la normale u x v ; < 0 = une
			// nappe (l'ancien chemin). La pression : la contrainte de volume de NkCloth (cible m³, compliance).
			float32 coussinBombe = -1.f;
			float32 pCible = 0.f, pCompliance = 0.f;
			// la RAMPE de la pression (s) : « pression <cible> <compliance> <rampe> ». Mesuré le 03/12 : la cible
			// imposée dès le premier pas gonfle le coussin d'un coup (grand oreiller : vmax 4,1 m/s à 0,1 s ; carré :
			// 1,2 m/s puis divergence au contact de l'oreiller voisin). Avec une rampe, la cible va du volume du
			// premier pas (cousu, sans pression) à la cible, linéairement en <rampe> s. 0 = l'ancien chemin.
			float32 pRampe = 0.f;
			// (04/12/2026, tissus-xpbd-3) LE PRÉGONFLAGE (s) : « pregonflage <durée> ». Mesuré le 03/12 (O0 rouge
			// partout, 1,3 à 2,2 m/s à 0,1 s) : le coussin cousu part à 95 % de son volume (moins quand la bombe est
			// plafonnée) et la contrainte de volume rattrape l'écart au premier sous-pas : un déplacement de quelques
			// mm en 0,7 ms, une vitesse de plusieurs m/s. Ici le coussin est d'abord gonflé SANS gravité (amortissement
			// fort, contacts actifs), puis ses vitesses sont remises à zéro : il part GONFLÉ et AU REPOS, la chute
			// commence ensuite. 0 = l'ancien chemin ; mutation sans_pregonflage.
			float32 preGonflage = 0.f;
			// (04/12/2026, tissus-xpbd-5) « pregonflage <durée> pose » : le prégonflage GARDE la gravité (le coussin est
			// gonflé là où il est posé, sous l'amortissement fort). Mesuré le 04/12 (T\diag_or) : gonflé sans gravité,
			// le grand oreiller part dans une forme sans affaissement ; posé, il s'affaisse d'un coup et le volume, quasi
			// incompressible, chasse les coutures de côté (pic 2,35 m/s à 0,117 s ; compliance du volume x100 : 0,75).
			// Posé pendant le prégonflage, il part déjà affaissé, au repos. Sans le mot « pose » : l'ancien chemin ;
			// mutation preg_sans_pesanteur = l'ancien chemin malgré le mot.
			bool prePose = false;
			// (04/12/2026, tissus-xpbd-3) « amort_flexion <zeta, 1 = critique> » : l'amortissement propre des contraintes de
			// flexion (NkClothParams::bendDamping, XPBD éq. 26) ; 0 = l'ancien chemin ; mutation sans_amort_flexion.
			float32 amortFlexion = 0.f;
			// (04/12/2026, tissus-xpbd-4) « frottement_mode cumul|passe|hybride » : le frottement de CET OBJET
			// (NkClothParams : cumul = frictionSubstepDepth, le défaut du moteur ; passe = sans le cumul ; hybride = le
			// seuil statique sur le cumul, le cinétique au passage, frictionKineticPass). Absent (-1) : le défaut du
			// moteur, intact. Donné DEUX fois : refus (un bloc commun écrit après l'objet ne peut pas l'écraser en
			// silence). Mutation defaut_commun : la directive est lue puis ignorée (la contre-épreuve du témoin).
			int32 frottMode = -1;
			// (04/12/2026, tissus-xpbd-4) LE VÊTEMENT PENDU (la chemise sur cintre) : « anneau 1 » coud la colonne 0 de la
			// grille à la dernière (un tube : structurelles, diagonales, flexion à travers la couture, longueurs de repos
			// lues sur la grille de départ) ; « epingle_rangee <j> » épingle la rangée j (la ligne d'épaule tenue par le
			// cintre), après le tassement et le froissage. Absents : rien ne change.
			bool anneau = false;
			int32 epingleRangee = -1;
			// (04/12/2026, tissus-xpbd-3) LA TRACE d'une particule de la grille : « trace <i> <j> » ; NkCloth note,
			// phase par phase (prédiction, distances, pression, auto-collision, colliders, départ déplacé), ses 64
			// derniers sous-pas, tous au journal (lignes TRACE). -1 = pas de trace.
			int32 traceI = -1, traceJ = -1;
	};

	NkVec3f V3(const Lignes &L, uint32 l, uint32 m, bool &ok) {
		return NkVec3f{Nombre(L.M(l, m), ok), Nombre(L.M(l, m + 1), ok), Nombre(L.M(l, m + 2), ok)};
	}

	bool LirePatron(const char *chemin, Patron &P) {
		Lignes L;
		if (!L.Lire(chemin)) {
			fprintf(stderr, "[NkDrapeCuit] patron illisible : %s\n", chemin);
			return false;
		}
		for (uint32 l = 0; l < L.Count(); ++l) {
			const uint32 n = L.N(l);
			if (n == 0)
				continue;
			const char *d = L.M(l, 0);
			bool ok = true;
			if (Egal(d, "nom") && n >= 2)
				Copier(P.nom, sizeof(P.nom), L.M(l, 1));
			else if (Egal(d, "duree") && n >= 2)
				P.duree = Nombre(L.M(l, 1), ok);
			else if (Egal(d, "pas") && n >= 2)
				P.dt = Nombre(L.M(l, 1), ok);
			else if (Egal(d, "journal_pas") && n >= 2)
				P.journalPas = Nombre(L.M(l, 1), ok);
			else if (Egal(d, "sous_pas") && n >= 2)
				P.sousPas = (uint32)Entier(L.M(l, 1), ok);
			else if (Egal(d, "iterations") && n >= 2)
				P.iterations = (uint32)Entier(L.M(l, 1), ok);
			else if (Egal(d, "gravite") && n >= 4)
				P.gravite = V3(L, l, 1, ok);
			else if (Egal(d, "compliance") && n >= 4) {
				P.cStruct = Nombre(L.M(l, 1), ok);
				P.cCis = Nombre(L.M(l, 2), ok);
				P.cFlex = Nombre(L.M(l, 3), ok);
			} else if (Egal(d, "amortissement") && n >= 2)
				P.amort = Nombre(L.M(l, 1), ok);
			else if (Egal(d, "frottement") && n >= 2)
				P.frott = Nombre(L.M(l, 1), ok);
			else if (Egal(d, "epaisseur") && n >= 2)
				P.ep = Nombre(L.M(l, 1), ok);
			else if (Egal(d, "auto_collision") && n >= 2)
				P.autoCol = Entier(L.M(l, 1), ok) != 0;
			else if (Egal(d, "grille") && n >= 13) {
				P.nx = (uint32)Entier(L.M(l, 1), ok);
				P.ny = (uint32)Entier(L.M(l, 2), ok);
				P.o = V3(L, l, 3, ok);
				P.du = V3(L, l, 6, ok);
				P.dv = V3(L, l, 9, ok);
				P.masse = Nombre(L.M(l, 12), ok);
			} else if (Egal(d, "grille_obj") && n >= 5) {
				Copier(P.grilleObj, sizeof(P.grilleObj), L.M(l, 1));
				P.nx = (uint32)Entier(L.M(l, 2), ok);
				P.ny = (uint32)Entier(L.M(l, 3), ok);
				P.masse = Nombre(L.M(l, 4), ok);
			} else if (Egal(d, "tassement") && n >= 5) {
				P.tassF = Nombre(L.M(l, 1), ok);
				P.tassA = Nombre(L.M(l, 2), ok);
				P.tassL = Nombre(L.M(l, 3), ok);
				P.tassG = (uint32)Entier(L.M(l, 4), ok);
			} else if (Egal(d, "froissage") && n >= 4) {
				P.froA = Nombre(L.M(l, 1), ok);
				P.froL = Nombre(L.M(l, 2), ok);
				P.froG = (uint32)Entier(L.M(l, 3), ok);
			} else if (Egal(d, "maillage") && n >= 3) {
				const char *pref[32];
				uint32 np = 0;
				for (uint32 k = 2; k < n && np < 32; ++k)
					pref[np++] = L.M(l, k);
				uint32 nf = 0, nr = 0;
				if (!LireMaillage(L.M(l, 1), pref, np, P.mv, P.mi, nf, nr)) {
					fprintf(stderr, "[NkDrapeCuit] maillage illisible : %s\n", L.M(l, 1));
					return false;
				}
				P.retournes += nr;
				fprintf(stderr, "[NkDrapeCuit] maillage %s : %u faces gardées, %u groupes retournés vers le dehors\n",
						L.M(l, 1), nf, nr);
			} else if (Egal(d, "plan") && n >= 7) {
				NkVec3f nn = V3(L, l, 4, ok);
				nn = nn.Normalized();
				P.formes.PushBack(collision::NkShape::Plane3D(V3(L, l, 1, ok), nn));
			} else if (Egal(d, "boite") && n >= 7)
				P.formes.PushBack(collision::NkShape::Box3D(V3(L, l, 1, ok), V3(L, l, 4, ok)));
			else if (Egal(d, "sphere") && n >= 5)
				P.formes.PushBack(collision::NkShape::Sphere(V3(L, l, 1, ok), Nombre(L.M(l, 4), ok)));
			else if (Egal(d, "coussin") && n >= 2)
				P.coussinBombe = Nombre(L.M(l, 1), ok);
			else if (Egal(d, "pression") && n >= 3) {
				P.pCible = Nombre(L.M(l, 1), ok);
				P.pCompliance = Nombre(L.M(l, 2), ok);
				if (n >= 4)
					P.pRampe = Nombre(L.M(l, 3), ok);
			} else if (Egal(d, "pregonflage") && n >= 2) {
				P.preGonflage = Nombre(L.M(l, 1), ok);
				P.prePose = n >= 3 && Egal(L.M(l, 2), "pose"); // (04/12/2026, tissus-xpbd-5)
			}
			else if (Egal(d, "amort_flexion") && n >= 2)
				P.amortFlexion = Nombre(L.M(l, 1), ok);
			else if (Egal(d, "frottement_mode") && n >= 2) { // (04/12/2026, tissus-xpbd-4)
				const char *m = L.M(l, 1);
				const int32 v = Egal(m, "cumul") ? 0 : (Egal(m, "passe") ? 1 : (Egal(m, "hybride") ? 2 : -1));
				if (v < 0 || P.frottMode >= 0) {
					fprintf(stderr, "[NkDrapeCuit] frottement_mode « %s » %s\n", m,
							v < 0 ? "inconnu (cumul, passe, hybride)" : "donne deux fois : refus");
					ok = false;
				} else
					P.frottMode = v;
			} else if (Egal(d, "anneau") && n >= 2) // (04/12/2026, tissus-xpbd-4)
				P.anneau = Entier(L.M(l, 1), ok) != 0;
			else if (Egal(d, "epingle_rangee") && n >= 2) // (04/12/2026, tissus-xpbd-4)
				P.epingleRangee = (int32)Entier(L.M(l, 1), ok);
			else if (Egal(d, "trace") && n >= 3) {
				P.traceI = (int32)Nombre(L.M(l, 1), ok);
				P.traceJ = (int32)Nombre(L.M(l, 2), ok);
			} else if (Egal(d, "sortie") && n >= 2)
				Copier(P.sortie, sizeof(P.sortie), L.M(l, 1));
			else if (Egal(d, "journal") && n >= 2)
				Copier(P.journal, sizeof(P.journal), L.M(l, 1));
			else
				ok = false;
			if (!ok) {
				fprintf(stderr, "[NkDrapeCuit] ligne %u incomprise : « %s » (%u mots)\n", l + 1, d, n);
				return false;
			}
		}
		if (P.nx < 2 || P.ny < 2 || P.sortie[0] == '\0') {
			fprintf(stderr, "[NkDrapeCuit] il faut une grille (ou grille_obj) et une sortie\n");
			return false;
		}
		return true;
	}

	// (03/12/2026, tissus-xpbd-2) LE COUSSIN COUSU : le panneau du dessus = la grille (indices 0..nx ny - 1,
	// ceux de la nappe), le panneau du dessous = ses particules INTÉRIEURES ajoutées ensuite, le bord est
	// commun (la couture). Longueurs de repos prises à plat ; triangles orientés DEHORS (dessus selon
	// u x v, dessous à l'opposé) pour la contrainte de volume ; puis l'intérieur bombé de +/- bombe.
	void ConstruireCoussin(NkCloth &c, uint32 nx, uint32 ny, const NkVec3f *rows, float32 masse, float32 bombe,
						   const NkVec3f &en) {
		const uint32 np = nx * ny, nint = (nx - 2) * (ny - 2);
		const float32 m = masse / (float32)(np + nint);
		NkVector<uint32> T, B;
		for (uint32 k = 0; k < np; ++k)
			T.PushBack(c.AddParticle(rows[k], m));
		auto bord = [&](uint32 i, uint32 j) { return i == 0 || j == 0 || i == nx - 1 || j == ny - 1; };
		for (uint32 j = 0; j < ny; ++j)
			for (uint32 i = 0; i < nx; ++i)
				B.PushBack(bord(i, j) ? T[j * nx + i] : c.AddParticle(rows[j * nx + i], m));
		for (uint32 p = 0; p < 2; ++p) {
			const NkVector<uint32> &G = p == 0 ? T : B;
			auto ajoute = [&](uint32 i0, uint32 j0, uint32 i1, uint32 j1, NkCloth::Kind k) {
				if (p == 1 && bord(i0, j0) && bord(i1, j1))
					return; // déjà posée par le dessus (le bord commun)
				c.AddDistance(G[j0 * nx + i0], G[j1 * nx + i1], k);
			};
			for (uint32 j = 0; j < ny; ++j)
				for (uint32 i = 0; i < nx; ++i) {
					if (i + 1 < nx)
						ajoute(i, j, i + 1, j, NkCloth::NK_Cloth_Structural);
					if (j + 1 < ny)
						ajoute(i, j, i, j + 1, NkCloth::NK_Cloth_Structural);
					if (i + 1 < nx && j + 1 < ny) {
						ajoute(i, j, i + 1, j + 1, NkCloth::NK_Cloth_Shear);
						ajoute(i + 1, j, i, j + 1, NkCloth::NK_Cloth_Shear);
					}
					if (i + 2 < nx)
						ajoute(i, j, i + 2, j, NkCloth::NK_Cloth_Bend);
					if (j + 2 < ny)
						ajoute(i, j, i, j + 2, NkCloth::NK_Cloth_Bend);
				}
		}
		for (uint32 j = 0; j + 1 < ny; ++j)
			for (uint32 i = 0; i + 1 < nx; ++i) {
				const uint32 a = j * nx + i, b = a + 1, cc = a + nx + 1, d = a + nx;
				c.AddTriangle(T[a], T[b], T[cc]); // dessus : (u) x (u + v) = u x v
				c.AddTriangle(T[a], T[cc], T[d]);
				c.AddTriangle(B[a], B[cc], B[b]); // dessous : l'opposé
				c.AddTriangle(B[a], B[d], B[cc]);
			}
		const float32 pi = 3.14159265f;
		for (uint32 j = 1; j + 1 < ny; ++j)
			for (uint32 i = 1; i + 1 < nx; ++i) {
				const float32 u = (float32)i / (float32)(nx - 1), v = (float32)j / (float32)(ny - 1);
				const float32 b = bombe * math::NkSin(pi * u) * math::NkSin(pi * v);
				c.SetPosition(T[j * nx + i], rows[j * nx + i] + en * b);
				c.SetPosition(B[j * nx + i], rows[j * nx + i] - en * b);
			}
	}

} // namespace

int main(int argc, char **argv) {
	if (argc < 2) {
		fprintf(stderr, "usage : NkDrapeCuit <patron.txt> [--mutation sans_maillage|sans_auto|energie|sans_orientation|ancien_contact|ancienne_profondeur|injection|sans_rampe|ancien_signe|frottement_passe|cinetique_passe|sans_pregonflage|preg_sans_pesanteur|sans_amort_flexion|defaut_commun|vitesse_decalee]\n");
		return 2;
	}
	const char *mutation = "";
	for (int k = 2; k + 1 < argc; ++k)
		if (Egal(argv[k], "--mutation"))
			mutation = argv[k + 1];
	gSansOrientation = Egal(mutation, "sans_orientation");
	Patron P;
	if (!LirePatron(argv[1], P))
		return 2;
	const uint32 nx = P.nx, ny = P.ny, np = nx * ny;

	// ── les positions de repos ──
	NkVector<NkVec3f> repos;
	repos.Resize(np);
	if (P.grilleObj[0]) {
		Lignes L;
		if (!L.Lire(P.grilleObj)) {
			fprintf(stderr, "[NkDrapeCuit] grille_obj illisible : %s\n", P.grilleObj);
			return 2;
		}
		uint32 k = 0;
		for (uint32 l = 0; l < L.Count() && k < np; ++l)
			if (L.N(l) >= 4 && Egal(L.M(l, 0), "v")) {
				bool ok = true;
				repos[k++] = V3(L, l, 1, ok);
			}
		if (k != np) {
			fprintf(stderr, "[NkDrapeCuit] grille_obj : %u sommets lus, %u attendus\n", k, np);
			return 2;
		}
	} else {
		for (uint32 j = 0; j < ny; ++j)
			for (uint32 i = 0; i < nx; ++i)
				repos[j * nx + i] = P.o + P.du * (float32)i + P.dv * (float32)j;
	}
	// repère LOCAL (en-tête : la précision du float32 loin de l'origine)
	NkVec3f centre{0.f, 0.f, 0.f};
	for (uint32 k = 0; k < np; ++k)
		centre += repos[k];
	centre = centre * (1.f / (float32)np);
	for (uint32 k = 0; k < np; ++k)
		repos[k] -= centre;
	for (uint32 k = 0; k < (uint32)P.mv.Size(); ++k)
		P.mv[k] -= centre;
	for (uint32 k = 0; k < (uint32)P.formes.Size(); ++k) {
		collision::NkShape &s = P.formes[k];
		if (s.type == collision::NkShapeType::NK_ShapeType_Plane_3D || s.type == collision::NkShapeType::NK_ShapeType_Box_3D ||
			s.type == collision::NkShapeType::NK_ShapeType_Sphere)
			s.p0 -= centre;
	}
	// le repère du panneau (pour le tassement et le froissage)
	NkVec3f eu = repos[nx - 1] - repos[0], ev = repos[(ny - 1) * nx] - repos[0];
	const float32 lu = eu.Len(), lv = ev.Len();
	eu = eu.Normalized();
	ev = ev.Normalized();
	const NkVec3f en = eu.Cross(ev).Normalized();

	NkCloth cloth;
	const bool coussin = P.coussinBombe >= 0.f;
	if (coussin)
		ConstruireCoussin(cloth, nx, ny, repos.Data(), P.masse, P.coussinBombe, en);
	else
		cloth.AppendPanel(nx, ny, repos.Data(), P.masse, false);
	// (04/12/2026, tissus-xpbd-4) le tube (Patron::anneau) : la colonne nx-1 cousue à la colonne 0, rangée par rangée
	if (P.anneau && !coussin && nx >= 3) {
		auto id = [&](uint32 i, uint32 j) { return j * nx + i; };
		for (uint32 j = 0; j < ny; ++j) {
			cloth.AddDistance(id(nx - 1, j), id(0, j), NkCloth::NK_Cloth_Structural);
			if (j + 1 < ny) {
				cloth.AddDistance(id(nx - 1, j), id(0, j + 1), NkCloth::NK_Cloth_Shear);
				cloth.AddDistance(id(0, j), id(nx - 1, j + 1), NkCloth::NK_Cloth_Shear);
			}
			cloth.AddDistance(id(nx - 2, j), id(0, j), NkCloth::NK_Cloth_Bend);
			cloth.AddDistance(id(nx - 1, j), id(1, j), NkCloth::NK_Cloth_Bend);
		}
	}
	NkClothParams &q = cloth.params;
	// (03/12/2026) la pression et la mutation du contact (NkCloth.h : frictionTrueDepth, contactNoInjection)
	q.volumeTarget = P.pCible;
	q.volumeCompliance = P.pCompliance;
	// (04/12/2026, tissus-xpbd-4) le frottement de CET objet (Patron::frottMode), posé AVANT les mutations (une mutation
	// de frottement reste la comparaison voulue) ; mutation defaut_commun : ignoré, le défaut du moteur reste
	if (P.frottMode >= 0 && !Egal(mutation, "defaut_commun")) {
		q.frictionSubstepDepth = P.frottMode != 1;
		q.frictionKineticPass = P.frottMode == 2;
	}
	if (Egal(mutation, "ancien_contact")) {
		q.frictionTrueDepth = false;
		q.contactNoInjection = false;
	}
	// les deux moitiés de l'ancien contact, séparées (la mesure de la cause) : le frottement à la profondeur r
	// seul ; l'injection seule
	if (Egal(mutation, "ancienne_profondeur"))
		q.frictionTrueDepth = false;
	if (Egal(mutation, "injection"))
		q.contactNoInjection = false;
	// (04/12/2026, tissus-moteur-2) la vitesse normale vers le contact GARDÉE après le décalage du départ (NkCloth.h,
	// contactNoInjectionVelocity = faux : l'ancien chemin, la vitesse fictive du coussin long)
	// (15:20) le moteur la laisse à faux par défaut (NkGarment inchangé) : NkDrapeCuit la met à vrai pour tous ses tissus.
	// Avant : if (Egal(mutation, "vitesse_decalee")) q.contactNoInjectionVelocity = false;
	q.contactNoInjectionVelocity = !Egal(mutation, "vitesse_decalee");
	// (04/12/2026) le frottement jugé sur la poussée du SEUL passage (NkCloth.h, frictionSubstepDepth = faux)
	if (Egal(mutation, "frottement_passe"))
		q.frictionSubstepDepth = false;
	// (04/12/2026, 09:55) le seuil statique sur le cumul, le cinétique au passage (NkCloth.h, frictionKineticPass)
	if (Egal(mutation, "cinetique_passe"))
		q.frictionKineticPass = true;
	q.compliance = P.cStruct;
	q.shearCompliance = P.cCis;
	q.bendCompliance = P.cFlex;
	q.bendDamping = Egal(mutation, "sans_amort_flexion") ? 0.f : P.amortFlexion; // (04/12/2026)
	q.damping = Egal(mutation, "energie") ? -2.f : P.amort;
	q.friction = P.frott;
	q.thickness = P.ep;
	q.substeps = P.sousPas;
	q.iterations = P.iterations;
	q.gravity = P.gravite;
	q.selfCollision = P.autoCol && !Egal(mutation, "sans_auto");
	q.collisions = true;
	// (04/12/2026) la trace d'une particule (Patron::traceI, traceJ) : l'anneau vit ici, sur la pile de main, tant
	// que le tissu vit
	NkClothTrace trace;
	if (P.traceI >= 0 && P.traceJ >= 0 && (uint32)P.traceI < nx && (uint32)P.traceJ < ny) {
		trace.particle = (uint32)P.traceJ * nx + (uint32)P.traceI;
		q.trace = &trace;
	}
	// la position de départ : tassée (du mou dans le plan) et froissée (relief le long de la normale) ;
	// le coussin garde sa forme bombée (ConstruireCoussin)
	for (uint32 j = 0; j < (coussin ? 0u : ny); ++j)
		for (uint32 i = 0; i < nx; ++i) {
			const uint32 k = j * nx + i;
			const float32 u = lu * (float32)i / (float32)(nx - 1), v = lv * (float32)j / (float32)(ny - 1);
			NkVec3f p = repos[k];
			if (P.tassF != 0.f || P.tassA != 0.f) {
				const float32 dn = p.Dot(en);
				const NkVec3f dans = p - en * dn;
				p = dans * (1.f - P.tassF) + en * dn;
				p += eu * (P.tassA * Bruit(u, v, P.tassL, P.tassG)) + ev * (P.tassA * Bruit(u, v, P.tassL, P.tassG + 7u));
			}
			if (P.froA != 0.f)
				p += en * (P.froA * Bruit(u, v, P.froL, P.froG));
			cloth.SetPosition(k, p);
		}
	// (04/12/2026, tissus-xpbd-4) la ligne d'épaule tenue par le cintre (Patron::epingleRangee)
	if (P.epingleRangee >= 0 && (uint32)P.epingleRangee < ny && !coussin)
		for (uint32 i = 0; i < nx; ++i)
			cloth.Pin((uint32)P.epingleRangee * nx + i, true);
	for (uint32 k = 0; k < (uint32)P.formes.Size(); ++k)
		cloth.colliders.PushBack(P.formes[k]);
	NkBodyProximity prox;
	const uint32 nmt = (uint32)P.mi.Size() / 3;
	if (nmt > 0) {
		prox.Build(P.mv.Data(), (uint32)P.mv.Size(), P.mi.Data(), nmt);
		// (04/12/2026) mutation « ancien_signe » : le côté lu sur UN triangle (NkBodySDF.h, pseudoNormal = faux).
		// Elle vaut aussi pour l'AUDIT ci-dessous (même requête) : l'audit de l'ancien signe compte ses faux « dedans ».
		prox.pseudoNormal = !Egal(mutation, "ancien_signe");
		if (!Egal(mutation, "sans_maillage"))
			cloth.bodyProx = &prox;
	}
	if (cloth.colliders.Size() == 0 && nmt > 0)
		fprintf(stderr, "[NkDrapeCuit] ATTENTION : aucune forme ; NkCloth ne lit le maillage qu'avec au moins une forme\n");

	// ── la chute ──
	Texte J;
	J.Fmt("# NkDrapeCuit %s : %u x %u particules, epaisseur %.4f m, compliances %g %g %g, amortissement %g, "
		  "frottement %g, %u x %u, auto %d, mutation « %s »\n",
		  P.nom, nx, ny, (double)P.ep, (double)P.cStruct, (double)P.cCis, (double)P.cFlex, (double)q.damping,
		  (double)P.frott, P.sousPas, P.iterations, q.selfCollision ? 1 : 0, mutation);
	// J.Fmt("# amortissement de flexion zeta %g (1 = critique, XPBD eq. 26)\n", (double)q.bendDamping); // (04/12/2026)
	// (04/12/2026, tissus-xpbd-4) l'éq. 26 est écartée : c'est la vitesse de la flèche (NkCloth.h, bendDamping)
	J.Fmt("# amortissement de flexion zeta %g (1 = critique, vitesse de la fleche)\n", (double)q.bendDamping);
	J.Fmt("# frottement_mode patron %d (-1 absent, 0 cumul, 1 passe, 2 hybride)\n", P.frottMode);
	J.Fmt("# t K U E vmax etirement contacts auto_contacts sdf_contacts penet_formes penet_sdf dmin_auto\n");
	const uint32 nPas = (uint32)(P.duree / P.dt + 0.5f);
	const uint32 tous = P.journalPas > 0.f ? (uint32)(P.journalPas / P.dt + 0.5f) : 1u;
	bool fini = true;
	// la rampe de la pression (Patron::pRampe) : le premier pas se fait SANS la contrainte de volume (cible 0),
	// son volume (le coussin cousu, bombé) est le départ de la rampe
	const bool rampe = coussin && P.pCible > 0.f && P.pRampe > 0.f && !Egal(mutation, "sans_rampe");
	// (04/12/2026) le PRÉGONFLAGE (Patron::preGonflage) : sans gravité, amortissement fort, la cible pleine ; puis
	// les vitesses remises à zéro (SetPosition garde la position et annule la vitesse). Le journal le dit.
	if (coussin && P.pCible > 0.f && P.preGonflage > 0.f && !Egal(mutation, "sans_pregonflage")) {
		const NkVec3f g0 = q.gravity;
		const float32 a0 = q.damping;
		// (04/12/2026, tissus-xpbd-5) « pose » : la gravité reste (Patron::prePose) ; avant : toujours nulle
		const bool pose = P.prePose && !Egal(mutation, "preg_sans_pesanteur");
		if (!pose)
			q.gravity = {0.f, 0.f, 0.f};
		q.damping = 30.f;
		const uint32 nPre = (uint32)(P.preGonflage / P.dt + 0.5f);
		// (04/12/2026, tissus-xpbd-5) les contacts avec les maillages à la PREMIÈRE image du prégonflage et à sa fin :
		// posée, la pièce s'assoit pendant le prégonflage ; O2 (« plus de contacts qu'au départ ») compare à ce départ
		uint32 sdfDebut = 0u;
		for (uint32 s = 1; s <= nPre; ++s) {
			cloth.Step(P.dt, -(float32)(nPre - s + 1) * P.dt);
			if (s == 1)
				sdfDebut = cloth.Stats().sdfContacts;
		}
		const float32 vPre = cloth.Stats().volume, vmaxPre = cloth.Stats().maxSpeed;
		const uint32 sdfFin = cloth.Stats().sdfContacts;
		for (uint32 k = 0; k < cloth.ParticleCount(); ++k)
			cloth.SetPosition(k, cloth.Positions()[k]);
		q.gravity = g0;
		q.damping = a0;
		J.Fmt("# pregonflage %.2f s%s : volume %.6f m3 (cible %.6f, %.1f %%), vmax %.4f m/s avant la remise a zero ; "
			  "sdf_contacts_debut=%u sdf_contacts_fin=%u\n",
			  (double)P.preGonflage, pose ? " pose (gravite gardee)" : "", (double)vPre, (double)P.pCible,
			  (double)(100.f * vPre / P.pCible), (double)vmaxPre, sdfDebut, sdfFin);
	}
	float32 vDepart = 0.f;
	// (04/12/2026, tissus-xpbd-4) le témoin du frottement hybride, cumulé sur la chute (NkClothStats::frictionKineticPassUses)
	unsigned long long kinPasse = 0ull;
	if (rampe)
		q.volumeTarget = 0.f;
	for (uint32 s = 1; s <= nPas; ++s) {
		if (rampe && s > 1) {
			const float32 a = (float32)(s - 1) * P.dt / P.pRampe;
			q.volumeTarget = vDepart + (P.pCible - vDepart) * (a < 1.f ? a : 1.f);
		}
		cloth.Step(P.dt, (float32)s * P.dt);
		const NkClothStats &st = cloth.Stats();
		kinPasse += st.frictionKineticPassUses; // (04/12/2026, tissus-xpbd-4)
		if (rampe && s == 1)
			vDepart = st.volume > 0.f ? st.volume : P.pCible;
		if (!(st.kineticEnergy == st.kineticEnergy) || st.maxSpeed > 1e3f) {
			fprintf(stderr, "[NkDrapeCuit] DIVERGENCE au pas %u\n", s);
			fini = false;
			J.Fmt("DIVERGENCE pas %u\n", s);
			break;
		}
		if (s % (tous ? tous : 1u) == 0 || s == nPas)
			J.Fmt("%.4f %.6e %.6e %.6e %.5f %.5f %u %u %u %.5f %.5f %.5f\n", (double)((float32)s * P.dt),
				  (double)st.kineticEnergy, (double)st.potentialEnergy,
				  (double)(st.kineticEnergy + st.potentialEnergy), (double)st.maxSpeed, (double)st.maxStretch,
				  st.contacts, st.selfContacts, st.sdfContacts, (double)st.maxPenetration,
				  (double)st.maxSdfPenetration, (double)st.minSelfDistance);
	}
	const NkVec3f *X = cloth.Positions();
	const uint32 npt = cloth.ParticleCount(); // = np pour une nappe ; + l'intérieur du dessous pour un coussin

	// ── l'audit de la forme finale ──
	float32 dmin = 1e30f;
	uint32 dedans = 0;
	// (04/12/2026) le second témoin, sans code commun avec la requête : le NOMBRE D'ENROULEMENT du maillage de
	// collision (NkBodySDF::WindingNumber, exact sur des groupes fermés) pour chaque particule lue « dedans ».
	// dedans_enroulement = celles qui le sont VRAIMENT ; l'écart = des signes faux de la requête.
	uint32 dedansEnr = 0;
	if (nmt > 0)
		for (uint32 k = 0; k < npt; ++k) {
			float32 d = 0.f;
			NkVec3f nn{};
			if (prox.Query(X[k], 0.5f, d, nn)) {
				dmin = d < dmin ? d : dmin;
				if (d < 0.f) {
					++dedans;
					if (NkBodySDF::WindingNumber(X[k], P.mv.Data(), P.mi.Data(), nmt) > 0.5f)
						++dedansEnr;
				}
			}
		}
	float32 penForme = 0.f;
	for (uint32 f = 0; f < (uint32)P.formes.Size(); ++f) {
		const collision::NkShape &s = P.formes[f];
		for (uint32 k = 0; k < npt; ++k) {
			float32 pen = 0.f;
			if (s.type == collision::NkShapeType::NK_ShapeType_Plane_3D)
				pen = -(X[k] - s.p0).Dot(s.p1);
			else if (s.type == collision::NkShapeType::NK_ShapeType_Box_3D) {
				const NkVec3f d = X[k] - s.p0;
				const float32 ax = s.p1.x - (d.x < 0.f ? -d.x : d.x), ay = s.p1.y - (d.y < 0.f ? -d.y : d.y),
							  az = s.p1.z - (d.z < 0.f ? -d.z : d.z);
				if (ax > 0.f && ay > 0.f && az > 0.f)
					pen = ax < ay ? (ax < az ? ax : az) : (ay < az ? ay : az);
			} else if (s.type == collision::NkShapeType::NK_ShapeType_Sphere)
				pen = s.radius - (X[k] - s.p0).Len();
			penForme = pen > penForme ? pen : penForme;
		}
	}
	// triangles et arêtes de la grille (du coussin : ses triangles cousus, chaque arête une fois, prise dans
	// le sens a < b du triangle : sur un maillage fermé orienté, l'autre triangle la parcourt à l'envers)
	NkVector<uint32> TI, EA, EB;
	if (coussin) {
		cloth.Triangles(TI);
		for (uint32 t = 0; t + 2 < (uint32)TI.Size(); t += 3)
			for (uint32 e = 0; e < 3; ++e) {
				const uint32 a = TI[t + e], b = TI[t + (e + 1) % 3];
				if (a < b) {
					EA.PushBack(a);
					EB.PushBack(b);
				}
			}
	}
	for (uint32 j = 0; j + 1 < (coussin ? 0u : ny); ++j)
		for (uint32 i = 0; i + 1 < nx; ++i) {
			const uint32 a = j * nx + i, b = a + 1, c = a + nx + 1, d = a + nx;
			const uint32 t6[6] = {a, b, c, a, c, d};
			for (uint32 m = 0; m < 6; ++m)
				TI.PushBack(t6[m]);
		}
	for (uint32 j = 0; j < (coussin ? 0u : ny); ++j)
		for (uint32 i = 0; i < nx; ++i) {
			const uint32 a = j * nx + i;
			if (i + 1 < nx) {
				EA.PushBack(a);
				EB.PushBack(a + 1);
			}
			if (j + 1 < ny) {
				EA.PushBack(a);
				EB.PushBack(a + nx);
			}
			if (i + 1 < nx && j + 1 < ny) {
				EA.PushBack(a);
				EB.PushBack(a + nx + 1);
			}
		}
	float32 cell = (repos[1] - repos[0]).Len();
	const float32 cv = (repos[nx] - repos[0]).Len();
	cell = (cv > cell ? cv : cell) * 1.5f;
	if (cell < 1e-3f)
		cell = 1e-3f;
	GrilleTri G;
	G.Construire(X, TI.Data(), (uint32)TI.Size() / 3, cell);
	NkVector<uint32> quoiAuto; // (04/12/2026, tissus-moteur-4) les traversées du tissu contre lui-même, pour le journal
	const uint32 interAuto = CompterTraversees(X, EA.Data(), EB.Data(), (uint32)EA.Size(), X, TI.Data(),
											   (uint32)TI.Size() / 3, G, true, &quoiAuto);
	uint32 interMaillage = 0;
	if (nmt > 0) {
		GrilleTri GM;
		GM.Construire(P.mv.Data(), P.mi.Data(), nmt, cell);
		interMaillage = CompterTraversees(X, EA.Data(), EB.Data(), (uint32)EA.Size(), P.mv.Data(), P.mi.Data(), nmt,
										  GM, false);
	}
	const NkClothStats &st = cloth.Stats();
	J.Fmt("AUDIT groupes_retournes=%u dedans_enroulement=%u ", P.retournes, dedansEnr);
	J.Fmt("particules=%u triangles_maillage=%u epaisseur=%.5f dmin_maillage=%.5f dedans_maillage=%u "
		  "penet_formes=%.5f inter_auto=%u inter_maillage=%u etirement_max=%.5f K_final=%.6e vmax_final=%.5f "
		  "fini=%d volume=%.6f pression=%.3f coussin=%d\n",
		  npt, nmt, (double)P.ep, (double)(nmt > 0 ? dmin : 0.f), dedans, (double)penForme, interAuto, interMaillage,
		  (double)st.maxStretch, (double)st.kineticEnergy, (double)st.maxSpeed, fini ? 1 : 0, (double)st.volume,
		  (double)st.pressure, coussin ? 1 : 0);
	// (04/12/2026, tissus-xpbd-4) le frottement que le solveur a FAIT (lu sur le tissu à la fin, et compté pendant la
	// chute), à côté de ce que le patron demandait : un réglage d'objet écrasé par un défaut commun se lit ici
	J.Fmt("FROTTEMENT patron=%d cumul=%d cinetique_passe=%d kin_passe=%llu\n", P.frottMode,
		  cloth.params.frictionSubstepDepth ? 1 : 0, cloth.params.frictionKineticPass ? 1 : 0, kinPasse);
	// (04/12/2026, tissus-moteur-2) le témoin de la vitesse après le décalage (NkCloth.h, contactNoInjectionVelocity),
	// au dernier sous-pas : 1 = actif ; le nombre de vitesses normales ramenées à 0 et la plus grande ôtée (m/s)
	J.Fmt("VITESSE_DECALAGE actif=%d ramenees=%u max_otee=%.5f\n",
		  (cloth.params.contactNoInjection && cloth.params.contactNoInjectionVelocity) ? 1 : 0,
		  st.contactVelocityClamped, (double)st.contactVelocityClampedMax);
	// (04/12/2026, tissus-moteur-4) OÙ est l'inter_auto : chaque traversée gardée (8 au plus), l'arête (a b), le triangle
	// (i j k), le point (repère de la scène), puis det, u, v, t du test en float32 (celui qui compte) et en double (le
	// même calcul, en double, sur les mêmes positions) : une traversée réelle a les deux d'accord ; un det presque nul
	// (arête presque dans le plan du triangle) donne en float32 des u, v, t de bruit.
	for (uint32 m = 0; m + 1 < (uint32)quoiAuto.Size(); m += 2) {
		const uint32 e = quoiAuto[m], tr = quoiAuto[m + 1];
		const uint32 ia = EA[e], ib = EB[e], ta = TI[tr * 3], tb = TI[tr * 3 + 1], tc = TI[tr * 3 + 2];
		const NkVec3f d = X[ib] - X[ia], e1 = X[tb] - X[ta], e2 = X[tc] - X[ta], s = X[ia] - X[ta];
		const NkVec3f h = d.Cross(e2), qq = s.Cross(e1);
		const float32 det = e1.Dot(h), f = 1.f / det;
		const float32 u = f * s.Dot(h), v = f * d.Dot(qq), tt = f * e2.Dot(qq);
		const auto moins = [](const NkVec3f &p, const NkVec3f &q, double *r) {
			r[0] = (double)p.x - (double)q.x;
			r[1] = (double)p.y - (double)q.y;
			r[2] = (double)p.z - (double)q.z;
		};
		double D[3], E1[3], E2[3], S[3];
		moins(X[ib], X[ia], D);
		moins(X[tb], X[ta], E1);
		moins(X[tc], X[ta], E2);
		moins(X[ia], X[ta], S);
		const double H[3] = {D[1] * E2[2] - D[2] * E2[1], D[2] * E2[0] - D[0] * E2[2], D[0] * E2[1] - D[1] * E2[0]};
		const double Q[3] = {S[1] * E1[2] - S[2] * E1[1], S[2] * E1[0] - S[0] * E1[2], S[0] * E1[1] - S[1] * E1[0]};
		const double dd = E1[0] * H[0] + E1[1] * H[1] + E1[2] * H[2];
		const double fd = dd != 0.0 ? 1.0 / dd : 0.0;
		const double ud = fd * (S[0] * H[0] + S[1] * H[1] + S[2] * H[2]), vd = fd * (D[0] * Q[0] + D[1] * Q[1] + D[2] * Q[2]);
		const double td = fd * (E2[0] * Q[0] + E2[1] * Q[1] + E2[2] * Q[2]);
		const NkVec3f pt = X[ia] + d * tt + centre;
		J.Fmt("TRAVERSEE arete %u %u triangle %u %u %u en %.6f %.6f %.6f float32 det %.3e u %.4f v %.4f t %.4f "
			  "double det %.3e u %.4f v %.4f t %.4f longueur %.5f\n",
			  ia, ib, ta, tb, tc, (double)pt.x, (double)pt.y, (double)pt.z, (double)det, (double)u, (double)v, (double)tt,
			  dd, ud, vd, td, (double)d.Len());
	}
	// (tissus-xpbd-3, 04/12) les cinq particules les plus rapides à la fin, dans le repère de la scène : le plaid de la
	// couette piquée restait à 0,18 m/s pour une énergie de 2,7e-4 J (quelques particules qui vibrent, pas un drap qui
	// glisse) ; ce relevé dit OÙ, pour chercher la cause sur la forme du support plutôt que de la deviner.
	{
		const NkVec3f *Vv = cloth.Velocities();
		uint32 top[5] = {0, 0, 0, 0, 0};
		float32 tv[5] = {-1.f, -1.f, -1.f, -1.f, -1.f};
		for (uint32 k = 0; k < npt; ++k) {
			float32 v = Vv[k].Len();
			uint32 id = k;
			for (uint32 m = 0; m < 5; ++m)
				if (v > tv[m]) {
					const float32 tvm = tv[m];
					const uint32 tim = top[m];
					tv[m] = v;
					top[m] = id;
					v = tvm;
					id = tim;
				}
		}
		J.Fmt("RAPIDES");
		for (uint32 m = 0; m < 5 && tv[m] >= 0.f; ++m) {
			const NkVec3f p = X[top[m]] + centre;
			J.Fmt(" %u:(%.4f,%.4f,%.4f)=%.4f", top[m], (double)p.x, (double)p.y, (double)p.z, (double)tv[m]);
		}
		J.Fmt("\n");
	}
	// (04/12/2026) la trace : les 24 derniers sous-pas de la particule suivie, chaque phase en mm (sa norme, puis sa
	// composante verticale), la vitesse de fin en m/s, les passages en contact
	if (q.trace && trace.count > 0) {
		J.Fmt("# TRACE particule %u (i %d j %d) : sous-pas, y debut (m), pred, dist, vol, auto, col, depart (mm : "
			  "norme/vertical), v fin (m/s), passages contact, passages corps\n",
			  trace.particle, P.traceI, P.traceJ);
		const uint32 nRing = 64u;
		// (04/12 ; avant : 24 sous-pas, moins d'une demi-période de la vibration du plaid ; l'anneau entier)
		const uint32 nAff = trace.count < nRing ? trace.count : nRing;
		for (uint32 m = trace.count - nAff; m < trace.count; ++m) {
			const NkClothTraceSub &s = trace.ring[m % nRing];
			const NkVec3f pr = s.predicted - s.start;
			J.Fmt("TRACE %u y %.5f pred %.3f/%.3f dist %.3f/%.3f vol %.3f/%.3f auto %.3f/%.3f col %.3f/%.3f "
				  "depart %.3f/%.3f v %.4f (%.4f %.4f %.4f) contacts %u corps %u\n",
				  m, (double)(s.start.y + centre.y), (double)(1e3f * pr.Len()), (double)(1e3f * pr.y),
				  (double)(1e3f * s.dist.Len()), (double)(1e3f * s.dist.y), (double)(1e3f * s.volume.Len()),
				  (double)(1e3f * s.volume.y), (double)(1e3f * s.self.Len()), (double)(1e3f * s.self.y),
				  (double)(1e3f * s.col.Len()), (double)(1e3f * s.col.y), (double)(1e3f * s.prevShift.Len()),
				  (double)(1e3f * s.prevShift.y), (double)s.vel.Len(), (double)s.vel.x, (double)s.vel.y,
				  (double)s.vel.z, s.contactPasses, s.bodyPasses);
			// le premier passage du corps (maillage) : la distance signée lue, la poussée, la part rendue au départ (mm)
			if (s.bodyPasses > 0)
				J.Fmt("TRACE_CORPS %u d %.3f poussee %.3f exces %.3f n (%.3f %.3f %.3f)\n", m, (double)(1e3f * s.bodyD[0]),
					  (double)(1e3f * s.bodyPush[0]), (double)(1e3f * s.bodyExcess[0]), (double)s.bodyN[0].x,
					  (double)s.bodyN[0].y, (double)s.bodyN[0].z);
		}
	}

	// ── le .obj cuit (repère de la scène) ──
	// (coussin : les nx ny sommets du dessus d'abord, dans l'ordre de la grille, puis l'intérieur du dessous ;
	// pas de vt, la couture est le bord de la grille du dessus)
	Texte O;
	O.Fmt("# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen\n# NkDrapeCuit : drapé cuit %s, %u x %u%s\n", P.nom, nx,
		  ny, coussin ? " (coussin cousu)" : "");
	O.Fmt("o %s\n", P.nom);
	for (uint32 k = 0; k < npt; ++k) {
		const NkVec3f p = X[k] + centre;
		O.Fmt("v %.6f %.6f %.6f\n", (double)p.x, (double)p.y, (double)p.z);
	}
	for (uint32 j = 0; j < (coussin ? 0u : ny); ++j)
		for (uint32 i = 0; i < nx; ++i)
			O.Fmt("vt %.6f %.6f\n", (double)i / (double)(nx - 1), (double)j / (double)(ny - 1));
	for (uint32 t = 0; t < (uint32)TI.Size() / 3; ++t) {
		if (coussin)
			O.Fmt("f %u %u %u\n", TI[t * 3] + 1, TI[t * 3 + 1] + 1, TI[t * 3 + 2] + 1);
		else
			O.Fmt("f %u/%u %u/%u %u/%u\n", TI[t * 3] + 1, TI[t * 3] + 1, TI[t * 3 + 1] + 1, TI[t * 3 + 1] + 1,
				  TI[t * 3 + 2] + 1, TI[t * 3 + 2] + 1);
	}
	if (!O.Ecrire(P.sortie)) {
		fprintf(stderr, "[NkDrapeCuit] écriture impossible : %s\n", P.sortie);
		return 3;
	}
	if (P.journal[0] && !J.Ecrire(P.journal)) {
		fprintf(stderr, "[NkDrapeCuit] journal impossible : %s\n", P.journal);
		return 3;
	}
	fprintf(stderr, "[NkDrapeCuit] %s : dmin %.4f, dedans %u, inter_auto %u, inter_maillage %u, K %.3e -> %s\n",
			P.nom, (double)(nmt > 0 ? dmin : 0.f), dedans, interAuto, interMaillage, (double)st.kineticEnergy,
			P.sortie);
	return fini ? 0 : 4;
}
