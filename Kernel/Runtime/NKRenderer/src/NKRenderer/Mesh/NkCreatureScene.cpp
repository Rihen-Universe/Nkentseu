// -----------------------------------------------------------------------------
// FICHIER: Kernel\Runtime\NKRenderer\src\NKRenderer\Mesh\NkCreatureScene.cpp
// DESCRIPTION: Implementation du lecteur `.nkscene` v2 (voir NkCreatureScene.h).
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// DATE: 2026-09-29
// VERSION: 0.1.0
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
//
// ⚠️ AUCUN NOMBRE N'EST LU PAR LA LOCALE (`atof` rend 0,5 en fr-FR pour « 0.5 » ou
//    l'inverse) : lecture faite main, comme dans NkMeshR32.
// -----------------------------------------------------------------------------

// ============================================================
// INCLUDES
// ============================================================

// Header correspondant (TOUJOURS EN PREMIER)
#include "NKRenderer/Mesh/NkCreatureScene.h"

// (23/12, lot 2) la contre-epreuve du lecteur de volumes (NK_G3_MUTE=6)
#include "NKPlatform/NkEnv.h"

// Standard library
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>

// ============================================================
// ANONYMOUS NAMESPACE (helpers internes)
// ============================================================

namespace nkentseu {
	namespace renderer {
		namespace {

			// ========================================
			// CONSTANTS
			// ========================================

			const uint32 NK_SCENE_JETONS_MAX = 96u;
			const uint32 NK_SCENE_TOKEN_MAX = 64u;
			const float32 NK_SCENE_DEFAULT_RADIUS = 0.1f;

			// ========================================
			// TEXTE
			// ========================================

			void Dire(char *out, uint32 cap, const char *fmt, ...) {
				if (!out || cap == 0u) {
					return;
				}
				va_list args;
				va_start(args, fmt);
				std::vsnprintf(out, cap, fmt, args);
				va_end(args);
			}

			void Avertir(char *out, uint32 cap, const char *fmt, ...) {
				if (!out || cap == 0u) {
					return;
				}
				char line[256];
				va_list args;
				va_start(args, fmt);
				std::vsnprintf(line, sizeof(line), fmt, args);
				va_end(args);
				const uint32 n = (uint32)std::strlen(out);
				std::snprintf(out + n, cap - n, "%s\n", line);
			}

			bool Equal(const char *a, const char *b) {
				return a && b && std::strcmp(a, b) == 0;
			}

			void Copy(char *dst, const char *src, uint32 cap) {
				std::snprintf(dst, cap, "%s", src ? src : "");
			}

			// Lecture d'un reel, sans locale. Rend faux si le texte n'EST pas un nombre
			// (un reste non lu est une erreur : `0.5x` n'est pas 0,5).
			bool Real(const char *t, float32 &v, const char **end = nullptr) {
				const char *p = t;
				bool negatif = false;
				if (*p == '-' || *p == '+') {
					negatif = (*p == '-');
					++p;
				}
				if (!((*p >= '0' && *p <= '9') || *p == '.')) {
					return false;
				}
				float64 r = 0.0;
				while (*p >= '0' && *p <= '9') {
					r = r * 10.0 + (float64)(*p - '0');
					++p;
				}
				if (*p == '.') {
					++p;
					float64 e = 0.1;
					while (*p >= '0' && *p <= '9') {
						r += e * (float64)(*p - '0');
						e *= 0.1;
						++p;
					}
				}
				v = (float32)(negatif ? -r : r);
				if (end) {
					*end = p;
					return true;
				}
				return *p == 0;
			}

			bool Entier(const char *t, uint32 &v) {
				float32 f = 0.f;
				if (!Real(t, f) || f < 0.f || f != std::floor(f)) {
					return false;
				}
				v = (uint32)f;
				return true;
			}

			struct NkSceneLine {
					char jetons[NK_SCENE_JETONS_MAX][NK_SCENE_TOKEN_MAX];
					uint32 n = 0u;
					uint32 retrait = 0u;
			};

			// Decoupe une ligne en jetons (les guillemets groupent), sans le commentaire
			// (`#` ou `//`, hors guillemets). Rend le retrait (tabulation = 4).
			void Split(const char *begin, const char *end, NkSceneLine &l) {
				l.n = 0u;
				l.retrait = 0u;
				const char *p = begin;
				while (p < end && (*p == ' ' || *p == '\t')) {
					l.retrait += (*p == '\t') ? 4u : 1u;
					++p;
				}
				while (p < end) {
					while (p < end && (*p == ' ' || *p == '\t' || *p == '\r')) {
						++p;
					}
					if (p >= end || *p == '#' || (*p == '/' && p + 1 < end && p[1] == '/')) {
						return;
					}
					char *j = l.jetons[l.n < NK_SCENE_JETONS_MAX ? l.n : NK_SCENE_JETONS_MAX - 1u];
					uint32 k = 0u;
					if (*p == '"') {
						++p;
						while (p < end && *p != '"') {
							if (k + 1u < NK_SCENE_TOKEN_MAX) {
								j[k] = *p;
								++k;
							}
							++p;
						}
						++p;
					} else {
						while (p < end && *p != ' ' && *p != '\t' && *p != '\r') {
							if (k + 1u < NK_SCENE_TOKEN_MAX) {
								j[k] = *p;
								++k;
							}
							++p;
						}
					}
					j[k] = 0;
					if (l.n < NK_SCENE_JETONS_MAX) {
						++l.n;
					}
				}
			}

			// ========================================
			// GEOMETRIE
			// ========================================

			NkVec3f V3(float32 x, float32 y, float32 z) {
				NkVec3f v;
				v.x = x;
				v.y = y;
				v.z = z;
				return v;
			}

			float32 Scal(const NkVec3f &a, const NkVec3f &b) {
				return a.x * b.x + a.y * b.y + a.z * b.z;
			}

			NkVec3f Vect(const NkVec3f &a, const NkVec3f &b) {
				return V3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
			}

			NkVec3f Unitaire(const NkVec3f &a) {
				const float32 n = std::sqrt(Scal(a, a));
				if (n < 1e-12f) {
					return V3(0.f, 0.f, 0.f);
				}
				return V3(a.x / n, a.y / n, a.z / n);
			}

			NkVec3f DefaultReference(const NkVec3f &dir) {
				const NkVec3f d = Unitaire(dir);
				if (std::fabs(d.z) < 0.9f) {
					return V3(0.f, 0.f, 1.f);
				}
				return V3(0.f, 1.f, 0.f);
			}

			// La reference du parent, TRANSPORTEE sur l'axe de l'enfant par la rotation
			// minimale (Rodrigues) : le repere ne vrille pas au joint.
			NkVec3f Transporter(const NkR32Bone &parent, const NkVec3f &axeEnfant) {
				const NkVec3f ap = Unitaire(parent.direction);
				const NkVec3f ac = Unitaire(axeEnfant);
				const NkVec3f rp = parent.reference;
				NkVec3f e1 =
					Unitaire(V3(rp.x - ap.x * Scal(rp, ap), rp.y - ap.y * Scal(rp, ap), rp.z - ap.z * Scal(rp, ap)));
				const NkVec3f k = Vect(ap, ac);
				const float32 s = std::sqrt(Scal(k, k));
				const float32 c = Scal(ap, ac);
				if (s > 1e-9f) {
					const NkVec3f kh = V3(k.x / s, k.y / s, k.z / s);
					const NkVec3f kxv = Vect(kh, e1);
					const float32 kv = Scal(kh, e1);
					e1 = V3(e1.x * c + kxv.x * s + kh.x * kv * (1.f - c), e1.y * c + kxv.y * s + kh.y * kv * (1.f - c),
							e1.z * c + kxv.z * s + kh.z * kv * (1.f - c));
				}
				return Unitaire(e1);
			}

			// ========================================
			// LE LECTEUR
			// ========================================

			struct NkSceneString {
					char name[NK_R32_NAME_MAX] = {0};
					NkVector<uint32> os;
			};

			struct NkSceneProfile {
					char pattern[NK_R32_NAME_MAX] = {0};
					bool isSection = false;
					float32 width = 0.f;
					float32 height = 0.f;
					float32 exposant = 2.f;
					NkVector<NkR32Clef> clefs;
					uint32 line = 0u;
			};

			struct NkSceneState {
					NkR32Document *doc = nullptr;
					NkVector<NkSceneString> chains;
					NkVector<NkSceneProfile> profils;
					bool isMirror = false;
					// Le membre en cours : ses os se chainent a partir de `dernier`.
					bool isMember = false;
					uint32 retraitMembre = 0u;
					char suffixe[8] = {0};
					char last[NK_R32_NAME_MAX] = {0};
					NkVec3f directionMembre = {0.f, -1.f, 0.f};
					bool isLimbDirection = false;
			};

			// REF : un os, une chaine (son dernier os).
			int32 Solve(const NkSceneState &e, const char *ref) {
				const int32 i = e.doc->Find(ref);
				if (i >= 0) {
					return i;
				}
				for (uint32 c = 0u; c < (uint32)e.chains.Size(); ++c) {
					if (Equal(e.chains[c].name, ref) && !e.chains[c].os.Empty()) {
						return (int32)e.chains[c].os[(uint32)e.chains[c].os.Size() - 1u];
					}
				}
				return -1;
			}

			bool AddBone(NkSceneState &e, const char *name, int32 parent, const NkVec3f &position, const NkVec3f &dir,
						 float32 length, float32 r0, float32 r1, bool isReference, const NkVec3f &reference,
						 uint32 line, char *pourquoi, uint32 cap) {
				NkR32Bone o;
				Copy(o.name, name, NK_R32_NAME_MAX);
				o.root = position;
				o.direction = Unitaire(dir);
				o.length = length;
				o.radius0 = r0;
				o.radius1 = r1;
				if (parent >= 0) {
					Copy(o.parent, e.doc->os[(uint32)parent].name, NK_R32_NAME_MAX);
				}
				if (isReference) {
					o.reference = reference;
				} else if (parent >= 0) {
					o.reference = Transporter(e.doc->os[(uint32)parent], o.direction);
				} else {
					o.reference = DefaultReference(o.direction);
				}
				char reason[256];
				if (!e.doc->AddBone(o, reason, 256u)) {
					Dire(pourquoi, cap, "ligne %u : %s", line, reason);
					return false;
				}
				return true;
			}

			// Lit `x y z` a partir du jeton i.
			bool Three(const NkSceneLine &l, uint32 i, NkVec3f &v) {
				if (i + 2u >= l.n) {
					return false;
				}
				return Real(l.jetons[i], v.x) && Real(l.jetons[i + 1u], v.y) && Real(l.jetons[i + 2u], v.z);
			}

			bool Toward(const char *t, NkVec3f &v) {
				if (std::strlen(t) != 2u || (t[0] != '+' && t[0] != '-')) {
					return false;
				}
				const float32 s = (t[0] == '-') ? -1.f : 1.f;
				if (t[1] == 'X') {
					v = V3(s, 0.f, 0.f);
				} else if (t[1] == 'Y') {
					v = V3(0.f, s, 0.f);
				} else if (t[1] == 'Z') {
					v = V3(0.f, 0.f, s);
				} else {
					return false;
				}
				return true;
			}

			// `os NOM ...` a partir du jeton `i` (qui vaut « os »). Rend l'indice du
			// jeton suivant la definition (plusieurs os par ligne dans un membre).
			bool ReadBone(NkSceneState &e, const NkSceneLine &l, uint32 &i, bool inLimb, uint32 line, char *pourquoi,
						  uint32 cap) {
				++i;
				if (i >= l.n) {
					Dire(pourquoi, cap, "ligne %u : nom d'os attendu apres `os`", line);
					return false;
				}
				char name[NK_R32_NAME_MAX];
				if (inLimb) {
					std::snprintf(name, sizeof(name), "%s%s", l.jetons[i], e.suffixe);
				} else {
					Copy(name, l.jetons[i], NK_R32_NAME_MAX);
				}
				++i;
				int32 parent = -1;
				NkVec3f position = V3(0.f, 0.f, 0.f);
				NkVec3f dir = V3(0.f, 1.f, 0.f);
				bool isDir = false;
				float32 length = 0.f;
				float32 r0 = NK_SCENE_DEFAULT_RADIUS;
				float32 r1 = -1.f;
				bool isRef = false;
				NkVec3f ref = V3(0.f, 0.f, 1.f);
				bool isRoot = false;
				if (inLimb) {
					parent = (e.last[0] != 0) ? e.doc->Find(e.last) : -1;
					isRoot = parent < 0;
				}
				while (i < l.n && !Equal(l.jetons[i], "os")) {
					const char *m = l.jetons[i];
					if (Equal(m, "racine")) {
						isRoot = true;
						i += 1u;
					} else if (Equal(m, "depuis") && i + 1u < l.n) {
						parent = Solve(e, l.jetons[i + 1u]);
						if (parent < 0) {
							Dire(pourquoi, cap, "ligne %u : `depuis %s` ne designe aucun os ni chaine", line,
								 l.jetons[i + 1u]);
							return false;
						}
						i += 2u;
					} else if (Equal(m, "position") && Three(l, i + 1u, position)) {
						i += 4u;
					} else if (Equal(m, "longueur") && i + 1u < l.n && Real(l.jetons[i + 1u], length)) {
						i += 2u;
					} else if (Equal(m, "direction") && Three(l, i + 1u, dir)) {
						isDir = true;
						i += 4u;
					} else if (Equal(m, "vers") && i + 1u < l.n && Toward(l.jetons[i + 1u], dir)) {
						isDir = true;
						i += 2u;
					} else if (Equal(m, "reference") && Three(l, i + 1u, ref)) {
						isRef = true;
						i += 4u;
					} else if (Equal(m, "rayon") && i + 1u < l.n && Real(l.jetons[i + 1u], r0)) {
						i += 2u;
						if (i < l.n && Real(l.jetons[i], r1)) {
							i += 1u;
						}
					} else {
						Dire(pourquoi, cap, "ligne %u : mot inconnu `%s` dans la definition de l'os `%s`", line, m,
							 name);
						return false;
					}
				}
				if (!(length > 0.f)) {
					Dire(pourquoi, cap, "ligne %u : l'os `%s` doit avoir une `longueur` positive", line, name);
					return false;
				}
				if (!isRoot && parent < 0) {
					Dire(pourquoi, cap, "ligne %u : l'os `%s` doit etre `racine` ou `depuis` un os", line, name);
					return false;
				}
				if (!isDir) {
					if (parent >= 0) {
						dir = e.doc->os[(uint32)parent].direction;
					} else if (inLimb && e.isLimbDirection) {
						dir = e.directionMembre;
					}
				}
				if (r1 < 0.f) {
					r1 = r0;
				}
				if (!AddBone(e, name, isRoot ? -1 : parent, position, dir, length, r0, r1, isRef, ref, line, pourquoi,
							 cap)) {
					return false;
				}
				if (inLimb) {
					Copy(e.last, name, NK_R32_NAME_MAX);
				}
				return true;
			}

			bool ReadString(NkSceneState &e, const NkSceneLine &l, uint32 line, char *pourquoi, uint32 cap) {
				if (l.n < 2u) {
					Dire(pourquoi, cap, "ligne %u : nom attendu apres `chaine`", line);
					return false;
				}
				NkSceneString ch;
				Copy(ch.name, l.jetons[1], NK_R32_NAME_MAX);
				int32 parent = -1;
				bool isRoot = false;
				uint32 segments = 0u;
				float32 length = 0.f;
				NkVec3f dir = V3(0.f, 1.f, 0.f);
				bool isDir = false;
				NkVec3f courbure = V3(0.f, 0.f, 0.f);
				float32 effilement = 1.f;
				float32 radius = NK_SCENE_DEFAULT_RADIUS;
				NkVec3f position = V3(0.f, 0.f, 0.f);
				uint32 i = 2u;
				while (i < l.n) {
					const char *m = l.jetons[i];
					if (Equal(m, "racine")) {
						isRoot = true;
						i += 1u;
					} else if (Equal(m, "depuis") && i + 1u < l.n) {
						parent = Solve(e, l.jetons[i + 1u]);
						if (parent < 0) {
							Dire(pourquoi, cap, "ligne %u : `depuis %s` ne designe aucun os ni chaine", line,
								 l.jetons[i + 1u]);
							return false;
						}
						i += 2u;
					} else if (Equal(m, "segments") && i + 1u < l.n && Entier(l.jetons[i + 1u], segments)) {
						i += 2u;
					} else if (Equal(m, "longueur") && i + 1u < l.n && Real(l.jetons[i + 1u], length)) {
						i += 2u;
					} else if (Equal(m, "direction") && Three(l, i + 1u, dir)) {
						isDir = true;
						i += 4u;
					} else if (Equal(m, "vers") && i + 1u < l.n && Toward(l.jetons[i + 1u], dir)) {
						isDir = true;
						i += 2u;
					} else if (Equal(m, "courbure") && Three(l, i + 1u, courbure)) {
						i += 4u;
					} else if (Equal(m, "effilement") && i + 1u < l.n && Real(l.jetons[i + 1u], effilement)) {
						i += 2u;
					} else if (Equal(m, "rayon") && i + 1u < l.n && Real(l.jetons[i + 1u], radius)) {
						i += 2u;
					} else if (Equal(m, "position") && Three(l, i + 1u, position)) {
						i += 4u;
					} else {
						Dire(pourquoi, cap, "ligne %u : mot inconnu `%s` dans la chaine `%s`", line, m, ch.name);
						return false;
					}
				}
				if (segments < 1u || !(length > 0.f)) {
					Dire(pourquoi, cap, "ligne %u : la chaine `%s` demande `segments` >= 1 et une `longueur` positive",
						 line, ch.name);
					return false;
				}
				if (!isRoot && parent < 0) {
					Dire(pourquoi, cap, "ligne %u : la chaine `%s` doit etre `racine` ou `depuis` un os", line,
						 ch.name);
					return false;
				}
				if (!isDir && parent >= 0) {
					dir = e.doc->os[(uint32)parent].direction;
				}
				const NkVec3f d0 = Unitaire(dir);
				int32 precedent = isRoot ? -1 : parent;
				for (uint32 k = 1u; k <= segments; ++k) {
					char name[NK_R32_NAME_MAX];
					std::snprintf(name, sizeof(name), "%s.%u", ch.name, k);
					// La courbure est le changement TOTAL de direction, reparti le long
					// de la chaine : l'os k prend la direction a son milieu.
					const float32 f = ((float32)k - 0.5f) / (float32)segments;
					const NkVec3f dk = V3(d0.x + courbure.x * f, d0.y + courbure.y * f, d0.z + courbure.z * f);
					const float32 ra = radius * (1.f + (effilement - 1.f) * (float32)(k - 1u) / (float32)segments);
					const float32 rb = radius * (1.f + (effilement - 1.f) * (float32)k / (float32)segments);
					if (!AddBone(e, name, precedent, position, dk, length / (float32)segments, ra, rb, false,
								 V3(0.f, 0.f, 1.f), line, pourquoi, cap)) {
						return false;
					}
					precedent = e.doc->Find(name);
					ch.os.PushBack((uint32)precedent);
				}
				e.chains.PushBack(ch);
				return true;
			}

			bool ReadProfile(NkSceneState &e, const NkSceneLine &l, uint32 line, char *pourquoi, uint32 cap,
							 char *avert, uint32 capAvert) {
				if (l.n < 3u) {
					Dire(pourquoi, cap, "ligne %u : `profil MOTIF section ...` ou `profil MOTIF clefs ...` attendu",
						 line);
					return false;
				}
				NkSceneProfile p;
				Copy(p.pattern, l.jetons[1], NK_R32_NAME_MAX);
				p.line = line;
				uint32 i = 2u;
				if (Equal(l.jetons[i], "section")) {
					p.isSection = true;
					++i;
					if (i < l.n && Equal(l.jetons[i], "superellipse")) {
						++i;
					}
					while (i < l.n) {
						const char *m = l.jetons[i];
						if (Equal(m, "largeur") && i + 1u < l.n && Real(l.jetons[i + 1u], p.width)) {
							i += 2u;
						} else if (Equal(m, "hauteur") && i + 1u < l.n && Real(l.jetons[i + 1u], p.height)) {
							i += 2u;
						} else if (Equal(m, "exposant") && i + 1u < l.n && Real(l.jetons[i + 1u], p.exposant)) {
							i += 2u;
						} else if (Equal(m, "muscle")) {
							Avertir(avert, capAvert, "ligne %u : `muscle` ignore (bosses de profil : G3)", line);
							break;
						} else {
							Dire(pourquoi, cap, "ligne %u : mot inconnu `%s` dans le profil `%s`", line, m, p.pattern);
							return false;
						}
					}
					if (!(p.width > 0.f) || !(p.height > 0.f) || !(p.exposant >= 1.f)) {
						Dire(pourquoi, cap,
							 "ligne %u : la section de `%s` demande largeur, hauteur > 0 et exposant >= 1", line,
							 p.pattern);
						return false;
					}
				} else if (Equal(l.jetons[i], "clefs")) {
					++i;
					while (i < l.n) {
						if (Equal(l.jetons[i], "muscle")) {
							Avertir(avert, capAvert, "ligne %u : `muscle` ignore (bosses de profil : G3)", line);
							break;
						}
						NkR32Clef c;
						const char *q = l.jetons[i];
						const char *f = nullptr;
						const bool lu = Real(q, c.s, &f) && *f == ':' && Real(f + 1, c.width, &f) && *f == 'x' &&
										Real(f + 1, c.height, &f) && *f == 0;
						if (!lu || c.s < 0.f || c.s > 1.f || !(c.width > 0.f) || !(c.height > 0.f)) {
							Dire(pourquoi, cap,
								 "ligne %u : clef `%s` : forme attendue `s:LARGEURxHAUTEUR`, s dans [0, 1]", line, q);
							return false;
						}
						if (!p.clefs.Empty() && c.s <= p.clefs[(uint32)p.clefs.Size() - 1u].s) {
							Dire(pourquoi, cap, "ligne %u : les clefs de `%s` doivent etre en s CROISSANT", line,
								 p.pattern);
							return false;
						}
						p.clefs.PushBack(c);
						++i;
					}
					if (p.clefs.Empty()) {
						Dire(pourquoi, cap, "ligne %u : `clefs` sans aucune clef", line);
						return false;
					}
				} else if (Equal(l.jetons[i], "membrane")) {
					Dire(pourquoi, cap, "ligne %u : profil `membrane` (aile, nageoire) : G2c", line);
					return false;
				} else {
					Dire(pourquoi, cap, "ligne %u : profil `%s` : `section` ou `clefs` attendu, `%s` trouve", line,
						 p.pattern, l.jetons[i]);
					return false;
				}
				e.profils.PushBack(p);
				return true;
			}

			bool Correspond(const char *pattern, const char *name) {
				const uint32 n = (uint32)std::strlen(pattern);
				if (n > 0u && pattern[n - 1u] == '*') {
					return std::strncmp(pattern, name, n - 1u) == 0;
				}
				return Equal(pattern, name);
			}

			NkR32Clef ClefA(const NkVector<NkR32Clef> &clefs, float32 t) {
				NkR32Clef r = clefs[0];
				r.s = t;
				if (t <= clefs[0].s) {
					return r;
				}
				for (uint32 i = 1u; i < (uint32)clefs.Size(); ++i) {
					if (t <= clefs[i].s) {
						const float32 d = clefs[i].s - clefs[i - 1u].s;
						const float32 u = d > 1e-9f ? (t - clefs[i - 1u].s) / d : 0.f;
						r.width = clefs[i - 1u].width + (clefs[i].width - clefs[i - 1u].width) * u;
						r.height = clefs[i - 1u].height + (clefs[i].height - clefs[i - 1u].height) * u;
						return r;
					}
				}
				r = clefs[(uint32)clefs.Size() - 1u];
				r.s = t;
				return r;
			}

			// Les clefs d'une CHAINE, redistribuees sur son os k (de N) : la tranche
			// [(k-1)/N, k/N] ramenee a [0, 1], bornes interpolees.
			void SliceKeys(const NkVector<NkR32Clef> &clefs, float32 t0, float32 t1, NkVector<NkR32Clef> &out) {
				out.Clear();
				NkR32Clef a = ClefA(clefs, t0);
				a.s = 0.f;
				out.PushBack(a);
				for (uint32 i = 0u; i < (uint32)clefs.Size(); ++i) {
					if (clefs[i].s > t0 + 1e-6f && clefs[i].s < t1 - 1e-6f) {
						NkR32Clef c = clefs[i];
						c.s = (c.s - t0) / (t1 - t0);
						out.PushBack(c);
					}
				}
				NkR32Clef b = ClefA(clefs, t1);
				b.s = 1.f;
				out.PushBack(b);
			}

			bool AppliquerProfils(NkSceneState &e, char *pourquoi, uint32 cap) {
				for (uint32 k = 0u; k < (uint32)e.profils.Size(); ++k) {
					const NkSceneProfile &p = e.profils[k];
					NkVector<NkR32Clef> clefs;
					if (p.isSection) {
						NkR32Clef c;
						c.s = 0.f;
						c.width = p.width;
						c.height = p.height;
						clefs.PushBack(c);
						c.s = 1.f;
						clefs.PushBack(c);
					} else {
						clefs = p.clefs;
					}
					uint32 hits = 0u;
					for (uint32 c = 0u; c < (uint32)e.chains.Size(); ++c) {
						const NkSceneString &ch = e.chains[c];
						if (!Correspond(p.pattern, ch.name)) {
							continue;
						}
						const uint32 n = (uint32)ch.os.Size();
						for (uint32 b = 0u; b < n; ++b) {
							NkR32Bone &o = e.doc->os[ch.os[b]];
							SliceKeys(clefs, (float32)b / (float32)n, (float32)(b + 1u) / (float32)n, o.clefs);
							o.exposant = p.exposant;
							++hits;
						}
					}
					for (uint32 i = 0u; i < (uint32)e.doc->os.Size(); ++i) {
						NkR32Bone &o = e.doc->os[i];
						if (!Correspond(p.pattern, o.name)) {
							continue;
						}
						o.clefs = clefs;
						o.exposant = p.exposant;
						++hits;
					}
					if (hits == 0u) {
						Dire(pourquoi, cap, "ligne %u : le profil `%s` ne designe aucun os ni aucune chaine", p.line,
							 p.pattern);
						return false;
					}
				}
				return true;
			}

			// `_g` -> `_d` (en fin de nom, ou avant `.k` pour un os de chaine).
			bool MirrorName(const char *name, char *out, uint32 cap) {
				const uint32 n = (uint32)std::strlen(name);
				Copy(out, name, cap);
				if (n >= 2u && name[n - 2u] == '_' && name[n - 1u] == 'g') {
					out[n - 1u] = 'd';
					return true;
				}
				const char *p = std::strstr(name, "_g.");
				if (p) {
					out[(uint32)(p - name) + 1u] = 'd';
					return true;
				}
				return false;
			}

			bool AppliquerMiroir(NkSceneState &e, char *pourquoi, uint32 cap) {
				const uint32 n = (uint32)e.doc->os.Size();
				for (uint32 i = 0u; i < n; ++i) {
					NkR32Bone o = e.doc->os[i];
					char name[NK_R32_NAME_MAX];
					if (!MirrorName(o.name, name, NK_R32_NAME_MAX)) {
						continue;
					}
					char parent[NK_R32_NAME_MAX];
					if (o.parent[0] != 0 && MirrorName(o.parent, parent, NK_R32_NAME_MAX)) {
						Copy(o.parent, parent, NK_R32_NAME_MAX);
					}
					Copy(o.name, name, NK_R32_NAME_MAX);
					// Le plan de symetrie est x = 0 : x change de signe. Le repere miroir
					// renverse le sens de a -- l'adresse miroir est (os_d, s, 1 - a).
					o.root.x = -o.root.x;
					o.direction.x = -o.direction.x;
					o.reference.x = -o.reference.x;
					char reason[256];
					if (!e.doc->AddBone(o, reason, 256u)) {
						Dire(pourquoi, cap, "miroir : %s", reason);
						return false;
					}
				}
				const uint32 nc = (uint32)e.chains.Size();
				for (uint32 c = 0u; c < nc; ++c) {
					char name[NK_R32_NAME_MAX];
					if (!MirrorName(e.chains[c].name, name, NK_R32_NAME_MAX)) {
						continue;
					}
					NkSceneString ch;
					Copy(ch.name, name, NK_R32_NAME_MAX);
					for (uint32 b = 0u; b < (uint32)e.chains[c].os.Size(); ++b) {
						char nb[NK_R32_NAME_MAX];
						MirrorName(e.doc->os[e.chains[c].os[b]].name, nb, NK_R32_NAME_MAX);
						ch.os.PushBack((uint32)e.doc->Find(nb));
					}
					e.chains.PushBack(ch);
				}
				return true;
			}

			struct NkSceneRefusal {
					const char *word;
					const char *palier;
			};

			const NkSceneRefusal NK_SCENE_REFUSAL[] = {
				{"extremite", "une extremite (main, pied, aile, pince) est une JONCTION preparee : G2"},
				{"appendice", "un appendice part d'une adresse de surface : G2c"},
				{"repeter", "la repetition de membres : G2c"},
				{"boucle", "une chaine qui rejoint un os (g = 1) : G2c"},
				{"corps", "les plans de corps (fuseau, disque, radial, cloche, segmente) : G2b"},
				{"nageoire", "les nageoires a rayons : G2c"},
				{"aile", "les ailes : G2c"},
				{"tentacule", "les tentacules souples : G2c"},
				{"segment", "les segments rigides : G2b"},
				{"semis", "les ornements en semis : G2c"},
				{"greffe", "la greffe de gabarits : G2c"},
				{"volumes", "les volumes du blockout (C1) : G3"},
				{"volume", "les volumes du blockout (C1) : G3"},
				{"tete", "le gabarit de tete et le visage : G4"},
			};

			bool Refuse(const char *word, uint32 line, char *pourquoi, uint32 cap) {
				for (uint32 k = 0u; k < (uint32)(sizeof(NK_SCENE_REFUSAL) / sizeof(NK_SCENE_REFUSAL[0])); ++k) {
					if (Equal(word, NK_SCENE_REFUSAL[k].word)) {
						Dire(pourquoi, cap, "ligne %u : `%s` n'est pas lu en G1 -- %s", line, word,
							 NK_SCENE_REFUSAL[k].palier);
						return true;
					}
				}
				return false;
			}

			// ========================================
			// (23/12, lot 2) LA SECTION `volumes` : les muscles (G3)
			// ========================================

			// Contre-epreuve du lecteur : NK_G3_MUTE=6, `decalage` lu mais OUBLIE.
			bool ReaderMutationG3() {
				const char *e = env::GetEnvVar("NK_G3_MUTE");
				return e && e[0] == '6';
			}

			uint32 Length(const char *t) {
				uint32 n = 0u;
				while (t && t[n]) {
					++n;
				}
				return n;
			}

			bool FinitPar(const char *t, const char *suffixe) {
				const uint32 n = Length(t);
				const uint32 m = Length(suffixe);
				return n >= m && Equal(t + (n - m), suffixe);
			}

			// `volume <nom> sur <os> ellipsoide s <s> [vers x y z] [decalage d]
			//  demi_axes <long> <vers> <travers> [fondu k] [miroir]`
			bool ReadVolume(const NkSceneLine &l, uint32 line, NkCreatureVolume &v, bool &miroir, char *pourquoi,
							uint32 cap) {
				v = NkCreatureVolume();
				miroir = false;
				if (l.n < 5u || !Equal(l.jetons[2], "sur")) {
					Dire(pourquoi, cap, "ligne %u : `volume <nom> sur <os> ellipsoide ...` attendu", line);
					return false;
				}
				if (Length(l.jetons[1]) + 3u > NK_R32_NAME_MAX || Length(l.jetons[3]) + 1u > NK_R32_NAME_MAX) {
					Dire(pourquoi, cap, "ligne %u : nom de volume ou d'os trop long", line);
					return false;
				}
				Copy(v.name, l.jetons[1], sizeof(v.name));
				Copy(v.os, l.jetons[3], sizeof(v.os));
				if (!Equal(l.jetons[4], "ellipsoide")) {
					Dire(pourquoi, cap,
						 "ligne %u : volume `%s` : la forme `%s` n'est pas lue -- seul l'ellipsoide l'est (les autres "
						 "formes du §5.8 : G3 suite)",
						 line, v.name, l.jetons[4]);
					return false;
				}
				bool aS = false;
				bool aHalfAxes = false;
				for (uint32 i = 5u; i < l.n;) {
					const char *m = l.jetons[i];
					if (Equal(m, "s") && i + 1u < l.n && Real(l.jetons[i + 1u], v.s)) {
						aS = true;
						i += 2u;
					} else if (Equal(m, "vers") && Three(l, i + 1u, v.before)) {
						i += 4u;
					} else if (Equal(m, "decalage") && i + 1u < l.n && Real(l.jetons[i + 1u], v.offsetBefore)) {
						if (ReaderMutationG3()) {
							v.offsetBefore = 0.f;
						}
						i += 2u;
					} else if (Equal(m, "demi_axes") && i + 3u < l.n && Real(l.jetons[i + 1u], v.longHalfAxis) &&
							   Real(l.jetons[i + 2u], v.forwardHalfAxis) && Real(l.jetons[i + 3u], v.crossHalfAxis)) {
						aHalfAxes = true;
						i += 4u;
					} else if (Equal(m, "fondu") && i + 1u < l.n && Real(l.jetons[i + 1u], v.fusion)) {
						i += 2u;
					} else if (Equal(m, "miroir")) {
						miroir = true;
						i += 1u;
					} else {
						Dire(pourquoi, cap, "ligne %u : volume `%s` : mot inconnu ou valeur illisible `%s`", line,
							 v.name, m);
						return false;
					}
				}
				if (!aS || !aHalfAxes) {
					Dire(pourquoi, cap, "ligne %u : volume `%s` : `s` et `demi_axes` sont obligatoires", line, v.name);
					return false;
				}
				if (v.longHalfAxis <= 0.f || v.forwardHalfAxis <= 0.f || v.crossHalfAxis <= 0.f || v.fusion <= 0.f) {
					Dire(pourquoi, cap, "ligne %u : volume `%s` : demi-axes et fondu doivent etre > 0", line, v.name);
					return false;
				}
				char osMiroir[NK_R32_NAME_MAX];
				if (miroir && !MirrorName(v.os, osMiroir, sizeof(osMiroir))) {
					Dire(pourquoi, cap,
						 "ligne %u : volume `%s` : `miroir` demande un os en `_g` (`%s` n'en est pas un)", line, v.name,
						 v.os);
					return false;
				}
				return true;
			}

			// Le miroir d'un NOM DE VOLUME : `_g` final -> `_d`, sinon `_d` ajoute (l'os, lui,
			// suit la regle des os, `MirrorName`).
			void MirrorVolumeName(const char *name, char *output, uint32 cap) {
				Copy(output, name, cap);
				const uint32 n = Length(output);
				if (FinitPar(output, "_g")) {
					output[n - 1u] = 'd';
				} else if (n + 2u < cap) {
					output[n] = '_';
					output[n + 1u] = 'd';
					output[n + 2u] = 0;
				}
			}

		} // namespace

		// ============================================================
		// IMPLEMENTATIONS
		// ============================================================

		// (23/12, lot 2) Le corps de l'ancienne NkCreatureReadScene, deplace ici pour
		// servir les deux entrees : `volumes` nul = l'ancienne lecture (section refusee).
		static bool ReadSceneInternal(const char *text, NkR32Document &doc, NkVector<NkCreatureVolume> *volumes,
									  char *pourquoi, uint32 cap, char *avertissements, uint32 capAvertissements) {
			doc = NkR32Document{};
			NkVector<NkCreatureVolume> lus;
			NkVector<uint8> miroirs;
			NkVector<uint32> volumeLines;
			doc.generateur = 2u;
			doc.densite = 0.f;
			// LA BANDE DE PLI PAR DEFAUT : 1,1 RAYON de part et d'autre du joint.
			// Plier a 90 degres (quaternions duaux) fait tourner l'interieur du coude
			// autour du joint : il ne se replie pas si la bande depasse r tan(45) = r.
			// Mesure du 29/09 : a 1,0 le coude du bras garde 1 pliure, a 1,1 aucune
			// (serpent, bras, jambe) ; au-dela de ~1,25 les quads de la bande
			// s'allongent (regularite < 95 % sur la jambe). 1,1 = r + 10 % de marge.
			doc.creaseWidth = 1.1f;
			if (avertissements && capAvertissements > 0u) {
				avertissements[0] = 0;
			}
			if (!text) {
				Dire(pourquoi, cap, "document vide");
				return false;
			}
			NkSceneState e;
			e.doc = &doc;
			// Une ligne decoupee (~6 Ko) : une seule, reutilisee. Pas de `static` ni de
			// `thread_local` : le lecteur doit rester reentrant sur toutes les cibles.
			NkSceneLine l;
			enum class NkSceneSection : uint8 {
				NK_SceneSection_Header = 0,
				NK_SceneSection_Squelette,
				NK_SceneSection_Shape,
				NK_SceneSection_Volumes ///< (lot 2) lue seulement par l'entree avec volumes
			};
			NkSceneSection section = NkSceneSection::NK_SceneSection_Header;
			bool isVersion = false;
			uint32 line = 0u;
			const char *p = text;
			while (*p) {
				const char *end = p;
				while (*end && *end != '\n') {
					++end;
				}
				++line;
				Split(p, end, l);
				p = (*end == '\n') ? end + 1 : end;
				if (l.n == 0u) {
					continue;
				}
				const char *m = l.jetons[0];
				if (!isVersion) {
					uint32 v = 0u;
					if (!Equal(m, "nkscene") || l.n < 2u || !Entier(l.jetons[1], v) || v != 2u) {
						Dire(pourquoi, cap, "ligne %u : le document doit commencer par `nkscene 2`", line);
						return false;
					}
					isVersion = true;
					continue;
				}
				// Un membre se termine a la premiere ligne qui n'est pas plus indentee que lui.
				if (e.isMember && !(Equal(m, "os") && l.retrait > e.retraitMembre)) {
					if (Equal(m, "extremite") && l.retrait > e.retraitMembre) {
						Refuse(m, line, pourquoi, cap);
						return false;
					}
					e.isMember = false;
				}
				const bool isVolume = volumes && (Equal(m, "volumes") || Equal(m, "volume"));
				if (!isVolume && Refuse(m, line, pourquoi, cap)) {
					return false;
				}
				if (Equal(m, "creature")) {
					if (l.n >= 2u) {
						Copy(doc.name, l.jetons[1], sizeof(doc.name));
					}
					for (uint32 i = 2u; i + 1u < l.n; i += 2u) {
						if (Equal(l.jetons[i], "style")) {
							Avertir(avertissements, capAvertissements,
									"ligne %u : `style %s` ignore (prereglages : G3)", line, l.jetons[i + 1u]);
						} else if (Equal(l.jetons[i], "symetrie")) {
							if (!Equal(l.jetons[i + 1u], "X")) {
								Dire(pourquoi, cap, "ligne %u : symetrie `%s` : seule la symetrie X est lue", line,
									 l.jetons[i + 1u]);
								return false;
							}
						} else {
							Dire(pourquoi, cap, "ligne %u : mot inconnu `%s` apres `creature`", line, l.jetons[i]);
							return false;
						}
					}
				} else if (Equal(m, "squelette")) {
					section = NkSceneSection::NK_SceneSection_Squelette;
				} else if (Equal(m, "forme")) {
					section = NkSceneSection::NK_SceneSection_Shape;
				} else if (volumes && Equal(m, "volumes")) {
					section = NkSceneSection::NK_SceneSection_Volumes;
				} else if (volumes && section == NkSceneSection::NK_SceneSection_Volumes && Equal(m, "volume")) {
					NkCreatureVolume v;
					bool miroir = false;
					if (!ReadVolume(l, line, v, miroir, pourquoi, cap)) {
						return false;
					}
					lus.PushBack(v);
					miroirs.PushBack(miroir ? (uint8)1u : (uint8)0u);
					volumeLines.PushBack(line);
				} else if (Equal(m, "retouches") || Equal(m, "sculpt")) {
					Avertir(avertissements, capAvertissements,
							"ligne %u : `%s` ignore ici (la pile C3 et le sculpt se chargent a part)", line, m);
				} else if (section == NkSceneSection::NK_SceneSection_Squelette && Equal(m, "os")) {
					for (uint32 i = 0u; i < l.n;) {
						if (!Equal(l.jetons[i], "os")) {
							Dire(pourquoi, cap, "ligne %u : `os` attendu, `%s` trouve", line, l.jetons[i]);
							return false;
						}
						if (!ReadBone(e, l, i, e.isMember, line, pourquoi, cap)) {
							return false;
						}
					}
				} else if (section == NkSceneSection::NK_SceneSection_Squelette && Equal(m, "chaine")) {
					if (!ReadString(e, l, line, pourquoi, cap)) {
						return false;
					}
				} else if (section == NkSceneSection::NK_SceneSection_Squelette && Equal(m, "membre")) {
					if (l.n < 2u) {
						Dire(pourquoi, cap, "ligne %u : nom attendu apres `membre`", line);
						return false;
					}
					const char *name = l.jetons[1];
					const uint32 n = (uint32)std::strlen(name);
					e.suffixe[0] = 0;
					if (n >= 2u && name[n - 2u] == '_' && (name[n - 1u] == 'g' || name[n - 1u] == 'd')) {
						Copy(e.suffixe, name + n - 2u, sizeof(e.suffixe));
					}
					e.last[0] = 0;
					e.isLimbDirection = false;
					for (uint32 i = 2u; i < l.n;) {
						if (Equal(l.jetons[i], "depuis") && i + 1u < l.n) {
							const int32 r = Solve(e, l.jetons[i + 1u]);
							if (r < 0) {
								Dire(pourquoi, cap, "ligne %u : `depuis %s` ne designe aucun os ni chaine", line,
									 l.jetons[i + 1u]);
								return false;
							}
							Copy(e.last, doc.os[(uint32)r].name, NK_R32_NAME_MAX);
							i += 2u;
						} else if (Equal(l.jetons[i], "racine")) {
							i += 1u;
						} else if (Equal(l.jetons[i], "direction") && Three(l, i + 1u, e.directionMembre)) {
							e.isLimbDirection = true;
							i += 4u;
						} else {
							Dire(pourquoi, cap, "ligne %u : mot inconnu `%s` apres `membre`", line, l.jetons[i]);
							return false;
						}
					}
					e.isMember = true;
					e.retraitMembre = l.retrait;
				} else if (section == NkSceneSection::NK_SceneSection_Squelette && Equal(m, "miroir")) {
					if (l.n != 4u || !Equal(l.jetons[1], "*_g") || !Equal(l.jetons[2], "->") ||
						!Equal(l.jetons[3], "*_d")) {
						Dire(pourquoi, cap, "ligne %u : seule la regle `miroir *_g -> *_d` est lue", line);
						return false;
					}
					e.isMirror = true;
				} else if (section == NkSceneSection::NK_SceneSection_Shape && Equal(m, "profil")) {
					if (!ReadProfile(e, l, line, pourquoi, cap, avertissements, capAvertissements)) {
						return false;
					}
				} else if (section == NkSceneSection::NK_SceneSection_Shape && Equal(m, "resolution")) {
					for (uint32 i = 1u; i < l.n; i += 2u) {
						uint32 v = 0u;
						if (Equal(l.jetons[i], "bande_pli")) {
							if (i + 1u >= l.n || !Real(l.jetons[i + 1u], doc.creaseWidth) || doc.creaseWidth < 0.f) {
								Dire(pourquoi, cap, "ligne %u : `bande_pli` attend un nombre de rayons >= 0", line);
								return false;
							}
							continue;
						}
						if (i + 1u >= l.n || !Entier(l.jetons[i + 1u], v)) {
							Dire(pourquoi, cap, "ligne %u : `resolution anneaux M boucles_articulation K` attendu",
								 line);
							return false;
						}
						if (Equal(l.jetons[i], "anneaux")) {
							doc.anneaux = v;
						} else if (Equal(l.jetons[i], "boucles_articulation")) {
							doc.boucles = v;
						} else {
							Dire(pourquoi, cap, "ligne %u : mot inconnu `%s` dans `resolution`", line, l.jetons[i]);
							return false;
						}
					}
				} else {
					Dire(pourquoi, cap, "ligne %u : directive inconnue `%s`%s", line, m,
						 section == NkSceneSection::NK_SceneSection_Header ? " (hors section squelette / forme)" : "");
					return false;
				}
			}
			if (!isVersion) {
				Dire(pourquoi, cap, "document vide (il doit commencer par `nkscene 2`)");
				return false;
			}
			if (e.isMirror && !AppliquerMiroir(e, pourquoi, cap)) {
				return false;
			}
			if (!AppliquerProfils(e, pourquoi, cap)) {
				return false;
			}
			if (doc.os.Empty()) {
				Dire(pourquoi, cap, "aucun os dans le squelette");
				return false;
			}
			if (volumes) {
				// Les os sont connus (miroir des os applique) : on verifie, puis on ajoute
				// le miroir de chaque volume qui le demande, JUSTE APRES lui.
				volumes->Clear();
				for (uint32 i = 0u; i < (uint32)lus.Size(); ++i) {
					if (doc.Find(lus[i].os) < 0) {
						Dire(pourquoi, cap, "ligne %u : volume `%s` : l'os `%s` n'existe pas", volumeLines[i],
							 lus[i].name, lus[i].os);
						return false;
					}
					volumes->PushBack(lus[i]);
					if (miroirs[i]) {
						NkCreatureVolume d = lus[i];
						MirrorVolumeName(lus[i].name, d.name, sizeof(d.name));
						MirrorName(lus[i].os, d.os, sizeof(d.os));
						if (doc.Find(d.os) < 0) {
							Dire(pourquoi, cap, "ligne %u : volume `%s` : l'os miroir `%s` n'existe pas",
								 volumeLines[i], lus[i].name, d.os);
							return false;
						}
						volumes->PushBack(d);
					}
				}
				for (uint32 a = 0u; a < (uint32)volumes->Size(); ++a) {
					for (uint32 b = a + 1u; b < (uint32)volumes->Size(); ++b) {
						if (Equal((*volumes)[a].name, (*volumes)[b].name)) {
							Dire(pourquoi, cap, "volume `%s` en double", (*volumes)[a].name);
							return false;
						}
					}
				}
			}
			return true;
		}

		bool NkCreatureReadScene(const char *text, NkR32Document &doc, char *pourquoi, uint32 cap, char *avertissements,
								 uint32 capAvertissements) {
			return ReadSceneInternal(text, doc, nullptr, pourquoi, cap, avertissements, capAvertissements);
		}

		bool NkCreatureReadScene(const char *text, NkR32Document &doc, NkVector<NkCreatureVolume> &volumes,
								 char *pourquoi, uint32 cap, char *avertissements, uint32 capAvertissements) {
			return ReadSceneInternal(text, doc, &volumes, pourquoi, cap, avertissements, capAvertissements);
		}

	} // namespace renderer
} // namespace nkentseu

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// Proprietary License - Free to use and modify
//
// Creation Date: 2026-09-29
// ============================================================
