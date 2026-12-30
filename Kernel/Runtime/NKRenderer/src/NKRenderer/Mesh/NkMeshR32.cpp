// -----------------------------------------------------------------------------
// FICHIER: Kernel\Runtime\NKRenderer\src\NKRenderer\Mesh\NkMeshR32.cpp
// DESCRIPTION: Implementation de R32 (voir NkMeshR32.h pour le pourquoi).
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// DATE: 2026-09-29
// VERSION: 0.1.0
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
//
// LE CHEMIN D'UNE OPERATION AU REJEU
//   1. lire la designation (texte) ;
//   2. si elle vise un os : la faire passer par la LIGNEE posterieure a son
//      epoque (renomme, coupe, fusion, reorientation, suppression) ;
//   3. verifier la reference d'orientation GELEE (cas 4, le dangereux) ;
//   4. resoudre en faces du maillage COURANT, par `Face::origine` — jamais par
//      indice ;
//   5. appliquer par `NkMeshEditCommand::Apply`, le chemin de l'editeur, et
//      pousser la commande resolue dans le journal classique ;
//   6. donner une identite aux faces nees de l'operation (bout, flanc).
//
// ⚠️ AUCUNE EXTRUSION « A ZERO PUIS DEPLACEE ». L'adjacence de NkEditMesh est
//    POSITIONNELLE (LinkTwins sur l'identite soudee) : des sommets laisses a
//    la meme place que les anciens seraient re-soudes (cf. NkEdgeSplitParams).
//    On extrude donc directement a la distance voulue ; un CREUX passe par
//    `inserer` a profondeur negative, comme les panneaux de NkMeshFamilles.
// ⚠️ AUCUN NOMBRE N'EST ECRIT OU LU PAR LA LOCALE. `atof`/`printf("%f")`
//    donnent une virgule en fr-FR : le piege est deja paye dans ce depot
//    (ETAT_REPRISE_GENIA3D, NK_UV_ALPHA). Lecture et ecriture sont faites main.
// -----------------------------------------------------------------------------

// ============================================================
// INCLUDES
// ============================================================

// Header correspondant (TOUJOURS EN PREMIER)
#include "NKRenderer/Mesh/NkMeshR32.h"
#include "NKRenderer/Mesh/NkCreaturePeau.h"

// Standard library
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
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

			const float32 NK_R32_PI = 3.14159265358979323846f;
			const float32 NK_R32_EPS_ADDRESS = 1e-5f;
			const float32 NK_R32_EPS_REFERENCE = 1e-6f;

			// ========================================
			// CHAINES
			// ========================================

			void Copy(char *dst, const char *src, uint32 cap) {
				if (!dst || cap == 0u) {
					return;
				}
				uint32 i = 0u;
				if (src) {
					while (src[i] != 0 && i + 1u < cap) {
						dst[i] = src[i];
						++i;
					}
				}
				dst[i] = 0;
			}

			bool Equal(const char *a, const char *b) {
				return a && b && std::strcmp(a, b) == 0;
			}

			void Dire(char *out, uint32 cap, const char *fmt, ...) {
				if (!out || cap == 0u) {
					return;
				}
				va_list args;
				va_start(args, fmt);
				std::vsnprintf(out, cap, fmt, args);
				va_end(args);
			}

			// Ajoute a la fin de `out` (sans jamais deborder).
			void Add(char *out, uint32 cap, const char *text) {
				const uint32 n = (uint32)std::strlen(out);
				if (n + 1u >= cap) {
					return;
				}
				Copy(out + n, text, cap - n);
			}

			// ========================================
			// NOMBRES SANS LOCALE
			// ========================================

			// Six decimales : assez pour une adresse (une face fait au plus 1/4 de
			// tour), et l'ecriture est la meme sur toutes les plateformes.
			void WriteReal(char *out, uint32 cap, float32 v) {
				const bool negatif = v < 0.f;
				const float64 a = negatif ? -(float64)v : (float64)v;
				const uint64 millioniemes = (uint64)(a * 1000000.0 + 0.5);
				const uint64 entier = millioniemes / 1000000u;
				const uint64 fraction = millioniemes % 1000000u;
				std::snprintf(out, cap, "%s%llu.%06llu", negatif ? "-" : "", (unsigned long long)entier,
							  (unsigned long long)fraction);
			}

			void SauterEspaces(const char *&p) {
				while (*p == ' ' || *p == '\t') {
					++p;
				}
			}

			bool ReadReal(const char *&p, float32 &v) {
				SauterEspaces(p);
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
				// ⚠️ « 0..1 » : le premier point d'une PLAGE n'est pas une virgule
				//    decimale. On ne mange le point que s'il est suivi d'un chiffre.
				if (*p == '.' && p[1] >= '0' && p[1] <= '9') {
					++p;
					float64 scale = 0.1;
					while (*p >= '0' && *p <= '9') {
						r += scale * (float64)(*p - '0');
						scale *= 0.1;
						++p;
					}
				}
				v = (float32)(negatif ? -r : r);
				return true;
			}

			bool ReadInteger(const char *&p, uint32 &v) {
				SauterEspaces(p);
				if (!(*p >= '0' && *p <= '9')) {
					return false;
				}
				uint64 r = 0u;
				while (*p >= '0' && *p <= '9') {
					r = r * 10u + (uint64)(*p - '0');
					++p;
				}
				v = (uint32)r;
				return true;
			}

			bool ReadName(const char *&p, char *name, uint32 cap) {
				SauterEspaces(p);
				uint32 n = 0u;
				while ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9') || *p == '_' ||
					   *p == '.') {
					if (n + 1u < cap) {
						name[n] = *p;
						++n;
					}
					++p;
				}
				name[n] = 0;
				return n > 0u;
			}

			bool Wait(const char *&p, const char *word) {
				SauterEspaces(p);
				const uint32 n = (uint32)std::strlen(word);
				if (std::strncmp(p, word, n) != 0) {
					return false;
				}
				p += n;
				return true;
			}

			// ========================================
			// MUTATIONS
			// ========================================

			int32 Mutation() {
				const char *e = std::getenv("NK_R32_MUTE");
				if (!e) {
					return 0;
				}
				return (int32)std::atoi(e);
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

			NkVec3f Plus(const NkVec3f &a, const NkVec3f &b) {
				return V3(a.x + b.x, a.y + b.y, a.z + b.z);
			}

			NkVec3f Moins(const NkVec3f &a, const NkVec3f &b) {
				return V3(a.x - b.x, a.y - b.y, a.z - b.z);
			}

			NkVec3f Times(const NkVec3f &a, float32 k) {
				return V3(a.x * k, a.y * k, a.z * k);
			}

			float32 Scal(const NkVec3f &a, const NkVec3f &b) {
				return a.x * b.x + a.y * b.y + a.z * b.z;
			}

			NkVec3f Vect(const NkVec3f &a, const NkVec3f &b) {
				return V3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
			}

			float32 Norme(const NkVec3f &a) {
				return std::sqrt(Scal(a, a));
			}

			NkVec3f Unitaire(const NkVec3f &a) {
				const float32 n = Norme(a);
				if (n < 1e-12f) {
					return V3(0.f, 0.f, 0.f);
				}
				return Times(a, 1.f / n);
			}

			bool NearV3(const NkVec3f &a, const NkVec3f &b, float32 eps) {
				return std::fabs(a.x - b.x) <= eps && std::fabs(a.y - b.y) <= eps && std::fabs(a.z - b.z) <= eps;
			}

			// a ramene dans [0, 1[.
			float32 Tour(float32 a) {
				float32 r = a - std::floor(a);
				if (r >= 1.f) {
					r = 0.f;
				}
				return r;
			}

			// ========================================
			// DESIGNATIONS
			// ========================================

			enum class NkR32Kind : uint8 {
				NK_R32Kind_Part = 0,
				NK_R32Kind_Address,
				NK_R32Kind_Criterion,
				NK_R32Kind_Group
			};

			struct NkR32Designation {
					NkR32Kind genre = NkR32Kind::NK_R32Kind_Part;
					char os[NK_R32_NAME_MAX] = {0};
					float32 s0 = 0.f;
					float32 s1 = 1.f;
					float32 a0 = 0.f;
					float32 a1 = 1.f;
					/** 0..5 = +X -X +Y -Y +Z -Z */
					int32 axe = 2;
					float32 threshold = 0.70710678f;
					char group[NK_R32_NAME_MAX] = {0};
			};

			bool ReadDesignation(const char *text, NkR32Designation &d, NkR32Cause &cause, char *pourquoi, uint32 cap) {
				d = NkR32Designation{};
				const char *p = text;
				SauterEspaces(p);
				if (Wait(p, "zone:") || Wait(p, "boucle:")) {
					cause = NkR32Cause::NK_R32Cause_Designation_Pas_En_G0;
					Dire(pourquoi, cap,
						 "`%s` : les designations par zone de visage et par boucle arrivent en G1/G4, pas en G0", text);
					return false;
				}
				cause = NkR32Cause::NK_R32Cause_Unknown_Designation;
				if (Wait(p, "partie:")) {
					d.genre = NkR32Kind::NK_R32Kind_Part;
					if (!ReadName(p, d.os, NK_R32_NAME_MAX)) {
						Dire(pourquoi, cap, "`%s` : nom d'os attendu apres `partie:`", text);
						return false;
					}
				} else if (Wait(p, "groupe:")) {
					d.genre = NkR32Kind::NK_R32Kind_Group;
					if (!ReadName(p, d.group, NK_R32_NAME_MAX)) {
						Dire(pourquoi, cap, "`%s` : nom de groupe attendu apres `groupe:`", text);
						return false;
					}
				} else if (Wait(p, "adresse:")) {
					d.genre = NkR32Kind::NK_R32Kind_Address;
					const bool lu = Wait(p, "(") && ReadName(p, d.os, NK_R32_NAME_MAX) && Wait(p, ",") &&
									ReadReal(p, d.s0) && Wait(p, "..") && ReadReal(p, d.s1) && Wait(p, ",") &&
									ReadReal(p, d.a0) && Wait(p, "..") && ReadReal(p, d.a1) && Wait(p, ")");
					if (!lu) {
						Dire(pourquoi, cap, "`%s` : forme attendue `adresse:(os, s0..s1, a0..a1)`", text);
						return false;
					}
					if (d.s0 > d.s1 || d.s0 < 0.f || d.s1 > 1.f) {
						Dire(pourquoi, cap, "`%s` : la plage de s doit etre croissante et dans [0, 1]", text);
						return false;
					}
				} else if (Wait(p, "faces:normale>")) {
					d.genre = NkR32Kind::NK_R32Kind_Criterion;
					SauterEspaces(p);
					const char signe = *p;
					const char axe = p[1];
					if ((signe != '+' && signe != '-') || (axe != 'X' && axe != 'Y' && axe != 'Z')) {
						Dire(pourquoi, cap, "`%s` : axe attendu (+X, -X, +Y, -Y, +Z ou -Z)", text);
						return false;
					}
					p += 2;
					d.axe = (axe == 'X' ? 0 : (axe == 'Y' ? 2 : 4)) + (signe == '-' ? 1 : 0);
					if (Wait(p, ":")) {
						if (!ReadReal(p, d.threshold)) {
							Dire(pourquoi, cap, "`%s` : seuil numerique attendu apres `:`", text);
							return false;
						}
					}
					if (Wait(p, "@partie:")) {
						if (!ReadName(p, d.os, NK_R32_NAME_MAX)) {
							Dire(pourquoi, cap, "`%s` : nom d'os attendu apres `@partie:`", text);
							return false;
						}
					}
				} else {
					Dire(pourquoi, cap, "`%s` : designation inconnue (partie:, adresse:, faces:normale>, groupe:)",
						 text);
					return false;
				}
				SauterEspaces(p);
				if (*p != 0) {
					Dire(pourquoi, cap, "`%s` : texte en trop apres la designation", text);
					return false;
				}
				cause = NkR32Cause::NK_R32Cause_None;
				return true;
			}

			// ========================================
			// BOITES D'ADRESSE ET LIGNEE
			// ========================================

			struct NkR32Boite {
					char os[NK_R32_NAME_MAX] = {0};
					char osOrigine[NK_R32_NAME_MAX] = {0};
					float32 s0 = 0.f;
					float32 s1 = 1.f;
					float32 a0 = 0.f;
					float32 a1 = 1.f;
					bool isFullTurn = true;
					bool isViaMerge = false;
					// ⚠️ LA REFERENCE GELEE VOYAGE AVEC LA BOITE, PAS AVEC L'OPERATION.
					//    La relecture du 29/09 l'a prouve : une boite coupee en deux, puis
					//    deux reorientations (une par morceau) -- suivie par operation, la
					//    version passait a 2 au premier morceau et le second ne tournait
					//    PLUS ; la moitie de la bosse partait d'un quart de tour, statut
					//    « reportee ». Chaque morceau a sa propre histoire de reference.
					uint32 refVersion = 0u;
					NkVec3f refInstantane;
			};

			bool InArc(float32 a, const NkR32Boite &b) {
				if (b.isFullTurn) {
					return true;
				}
				if (b.a0 <= b.a1) {
					return a >= b.a0 - NK_R32_EPS_ADDRESS && a <= b.a1 + NK_R32_EPS_ADDRESS;
				}
				return a >= b.a0 - NK_R32_EPS_ADDRESS || a <= b.a1 + NK_R32_EPS_ADDRESS;
			}

			// Chevauchement d'aire positive entre deux arcs (eventuellement a cheval sur 0).
			bool ArcsSeChevauchent(const NkR32Boite &x, const NkR32Boite &y) {
				if (x.isFullTurn || y.isFullTurn) {
					return true;
				}
				float32 xi[4];
				float32 yi[4];
				uint32 nx = 0u;
				uint32 ny = 0u;
				if (x.a0 <= x.a1) {
					xi[0] = x.a0;
					xi[1] = x.a1;
					nx = 1u;
				} else {
					xi[0] = x.a0;
					xi[1] = 1.f;
					xi[2] = 0.f;
					xi[3] = x.a1;
					nx = 2u;
				}
				if (y.a0 <= y.a1) {
					yi[0] = y.a0;
					yi[1] = y.a1;
					ny = 1u;
				} else {
					yi[0] = y.a0;
					yi[1] = 1.f;
					yi[2] = 0.f;
					yi[3] = y.a1;
					ny = 2u;
				}
				for (uint32 i = 0u; i < nx; ++i) {
					for (uint32 j = 0u; j < ny; ++j) {
						const float32 lo = xi[2u * i] > yi[2u * j] ? xi[2u * i] : yi[2u * j];
						const float32 hi = xi[2u * i + 1u] < yi[2u * j + 1u] ? xi[2u * i + 1u] : yi[2u * j + 1u];
						if (hi - lo > 1e-6f) {
							return true;
						}
					}
				}
				return false;
			}

			float32 ArcLength(const NkR32Boite &b) {
				if (b.isFullTurn) {
					return 1.f;
				}
				if (b.a0 <= b.a1) {
					return b.a1 - b.a0;
				}
				return 1.f - b.a0 + b.a1;
			}

			float32 Recouvrement(float32 x0, float32 x1, float32 y0, float32 y1) {
				const float32 lo = x0 > y0 ? x0 : y0;
				const float32 hi = x1 < y1 ? x1 : y1;
				return hi > lo ? hi - lo : 0.f;
			}

			// UNE FACE EST VISEE SI ELLE RECOUVRE LA BOITE D'AU MOINS LA MOITIE DE
			// LA PLUS PETITE DES DEUX AIRES (en (s, a)).
			// ⚠️ « le centre de la face est dans la boite » etait la premiere regle,
			//    et elle casse des que la resolution GROSSIT : une boite plus etroite
			//    qu'une face ne contient plus aucun centre, et la retouche devenait
			//    orpheline A TORT. A resolution egale, les deux regles designent
			//    exactement les memes faces (le banc le verifie par la conversion).
			// L'aire (en (s, a)) commune a une face et a une boite.
			float32 AireCommune(const NkR32FaceAddress &address, const NkR32Boite &b) {
				const float32 rs = Recouvrement(address.s0, address.s1, b.s0, b.s1);
				float32 ra = 0.f;
				if (b.isFullTurn) {
					ra = address.a1 - address.a0;
				} else if (b.a0 <= b.a1) {
					ra = Recouvrement(address.a0, address.a1, b.a0, b.a1);
				} else {
					ra = Recouvrement(address.a0, address.a1, b.a0, 1.f) +
						 Recouvrement(address.a0, address.a1, 0.f, b.a1);
				}
				return rs * ra;
			}

			bool FaceInBox(const NkR32FaceAddress &address, const NkR32Boite &b) {
				const float32 rs = Recouvrement(address.s0, address.s1, b.s0, b.s1);
				float32 ra = 0.f;
				if (b.isFullTurn) {
					ra = address.a1 - address.a0;
				} else if (b.a0 <= b.a1) {
					ra = Recouvrement(address.a0, address.a1, b.a0, b.a1);
				} else {
					ra = Recouvrement(address.a0, address.a1, b.a0, 1.f) +
						 Recouvrement(address.a0, address.a1, 0.f, b.a1);
				}
				const float32 aireFace = (address.s1 - address.s0) * (address.a1 - address.a0);
				const float32 aireBoite = (b.s1 - b.s0) * ArcLength(b);
				const float32 smallest = aireFace < aireBoite ? aireFace : aireBoite;
				if (smallest <= 1e-12f) {
					// Boite degeneree (s0 == s1) : on retombe sur le centre de la face.
					const float32 sm = 0.5f * (address.s0 + address.s1);
					const float32 am = 0.5f * (address.a0 + address.a1);
					const bool insideS = sm >= b.s0 - NK_R32_EPS_ADDRESS && sm <= b.s1 + NK_R32_EPS_ADDRESS;
					return insideS && InArc(am, b);
				}
				return rs * ra >= 0.5f * smallest - 1e-9f;
			}

			void DecalerArc(NkR32Boite &b, float32 da) {
				if (b.isFullTurn) {
					return;
				}
				b.a0 = Tour(b.a0 + da);
				b.a1 = Tour(b.a1 + da);
			}

			const NkR32Confirmation *ChercherConfirmation(const NkR32Confirmation *c, uint32 n, const char *old,
														  const char *fresh) {
				for (uint32 i = 0u; i < n; ++i) {
					if (Equal(c[i].old, old) && Equal(c[i].fresh, fresh)) {
						return &c[i];
					}
				}
				return nullptr;
			}

			// Fait traverser la lignee posterieure a l'epoque de l'operation.
			// Rend faux quand l'operation ne doit PAS s'appliquer (orpheline ou a
			// confirmer) ; `res` dit alors pourquoi, en toutes lettres.
			bool TraverserLignee(const NkR32Document &doc, const NkR32Operation &op, uint32 indiceOp,
								 const NkR32Confirmation *conf, uint32 nConf, bool checkReference,
								 NkVector<NkR32Boite> &boites, bool &isDeferred, NkR32Result &res) {
				const int32 mute = Mutation();
				for (uint32 k = 0u; k < (uint32)boites.Size(); ++k) {
					boites[k].refVersion = op.refVersion;
					boites[k].refInstantane = op.refInstantane;
				}
				for (uint32 i = op.epoque; i < (uint32)doc.lignee.Size(); ++i) {
					const NkR32Lineage &l = doc.lignee[i];
					NkVector<NkR32Boite> suivantes;
					for (uint32 k = 0u; k < (uint32)boites.Size(); ++k) {
						NkR32Boite b = boites[k];
						if (!Equal(b.os, l.a) &&
							!(l.type == NkR32LineageType::NK_R32LineageType_Merge && Equal(b.os, l.b))) {
							suivantes.PushBack(b);
							continue;
						}
						switch (l.type) {
							case NkR32LineageType::NK_R32LineageType_Renamed: {
								const NkR32Confirmation *c = ChercherConfirmation(conf, nConf, l.a, l.b);
								if (!c && mute != 4) {
									res.statut = NkR32Status::NK_R32Status_To_Confirm;
									res.cause = NkR32Cause::NK_R32Cause_Renommage_A_Confirmer;
									Dire(res.message, NK_R32_MESSAGE_MAX,
										 "la retouche %u vise `%s`, renomme en `%s` : report PROPOSE, a confirmer",
										 indiceOp, l.a, l.b);
									return false;
								}
								if (c && !c->isAccepted) {
									res.statut = NkR32Status::NK_R32Status_Orphan;
									res.cause = NkR32Cause::NK_R32Cause_Renommage_Refuse;
									Dire(res.message, NK_R32_MESSAGE_MAX,
										 "la retouche %u vise `%s` ; le report vers `%s` a ete REFUSE : orpheline",
										 indiceOp, l.a, l.b);
									return false;
								}
								Copy(b.os, l.b, NK_R32_NAME_MAX);
								isDeferred = true;
								suivantes.PushBack(b);
								break;
							}
							case NkR32LineageType::NK_R32LineageType_Cut: {
								isDeferred = true;
								if (mute == 2) {
									// MUTATION : le morceau du haut, s inchange.
									Copy(b.os, l.b, NK_R32_NAME_MAX);
									suivantes.PushBack(b);
									break;
								}
								const float32 t = l.t;
								if (b.s0 < t) {
									NkR32Boite h = b;
									Copy(h.os, l.b, NK_R32_NAME_MAX);
									h.s0 = b.s0 / t;
									h.s1 = ((b.s1 < t) ? b.s1 : t) / t;
									suivantes.PushBack(h);
								}
								if (b.s1 > t) {
									NkR32Boite g = b;
									Copy(g.os, l.c, NK_R32_NAME_MAX);
									g.s0 = (((b.s0 > t) ? b.s0 : t) - t) / (1.f - t);
									g.s1 = (b.s1 - t) / (1.f - t);
									suivantes.PushBack(g);
								}
								break;
							}
							case NkR32LineageType::NK_R32LineageType_Merge: {
								const float32 t = l.t;
								if (Equal(b.os, l.a)) {
									b.s0 = b.s0 * t;
									b.s1 = b.s1 * t;
								} else {
									b.s0 = t + b.s0 * (1.f - t);
									b.s1 = t + b.s1 * (1.f - t);
								}
								Copy(b.os, l.c, NK_R32_NAME_MAX);
								b.isViaMerge = true;
								isDeferred = true;
								suivantes.PushBack(b);
								break;
							}
							case NkR32LineageType::NK_R32LineageType_Reoriented: {
								if (b.refVersion == l.versionBefore) {
									if (mute != 1) {
										// L'angle dont la reference a tourne autour de l'os. Un point a
										// l'angle phi de l'ancienne reference est a phi - theta de la
										// nouvelle : a' = a - theta / 2pi.
										const NkVec3f ax = Unitaire(l.axe);
										const NkVec3f ra =
											Unitaire(Moins(l.refBefore, Times(ax, Scal(l.refBefore, ax))));
										const NkVec3f rb = Unitaire(Moins(l.refAfter, Times(ax, Scal(l.refAfter, ax))));
										const float32 theta = std::atan2(Scal(Vect(ra, rb), ax), Scal(ra, rb));
										DecalerArc(b, -theta / (2.f * NK_R32_PI));
									}
									res.alertes = (uint8)(res.alertes | NK_R32_ALERTE_REORIENTATION);
									isDeferred = true;
									b.refVersion = l.versionAfter;
									b.refInstantane = l.refAfter;
								}
								suivantes.PushBack(b);
								break;
							}
							case NkR32LineageType::NK_R32LineageType_Removed: {
								res.statut = NkR32Status::NK_R32Status_Orphan;
								res.cause = NkR32Cause::NK_R32Cause_OS_Disparu;
								Dire(res.message, NK_R32_MESSAGE_MAX,
									 "la retouche %u vise `%s`, qui a ete supprime : orpheline GARDEE", indiceOp, l.a);
								return false;
							}
						}
					}
					boites = suivantes;
				}
				for (uint32 k = 0u; k < (uint32)boites.Size(); ++k) {
					const int32 io = doc.Find(boites[k].os);
					if (io < 0) {
						res.statut = NkR32Status::NK_R32Status_Orphan;
						res.cause = NkR32Cause::NK_R32Cause_OS_Disparu;
						Dire(res.message, NK_R32_MESSAGE_MAX,
							 "la retouche %u vise `%s`, qui n'existe plus : orpheline GARDEE", indiceOp, boites[k].os);
						return false;
					}
					if (checkReference && mute != 1) {
						const NkR32Bone &o = doc.os[(uint32)io];
						const bool sameVersion = (o.versionReference == boites[k].refVersion);
						const bool sameVector = NearV3(o.reference, boites[k].refInstantane, NK_R32_EPS_REFERENCE);
						if (!sameVersion || !sameVector) {
							res.statut = NkR32Status::NK_R32Status_Orphan;
							res.cause = NkR32Cause::NK_R32Cause_Reference_Changed_Outside_Version;
							Dire(res.message, NK_R32_MESSAGE_MAX,
								 "la retouche %u : la reference d'orientation de `%s` a change HORS "
								 "versionnement (gelee v%u, trouvee v%u, vecteur %s) ; reporter la placerait "
								 "au mauvais endroit sans le dire -- REFUSE. Passer par ReorienterOs.",
								 indiceOp, boites[k].os, boites[k].refVersion, o.versionReference,
								 sameVector ? "inchange" : "MODIFIE");
							return false;
						}
					}
				}
				return true;
			}

			// ========================================
			// RESOLUTION SUR LE MAILLAGE COURANT
			// ========================================

			const NkR32Origin *OrigineDe(const NkR32State &e, uint32 f) {
				const uint32 id = e.maillage.faces[f].origine;
				if (id == 0u || id > (uint32)e.origines.Size()) {
					return nullptr;
				}
				return &e.origines[id - 1u];
			}

			const char *OsDeBase(const NkR32State &e, uint32 faceBase) {
				const NkR32FaceAddress &address = e.peau.adresses[faceBase];
				return e.peau.os[address.os].name;
			}

			NkVec3f AxeCritere(int32 axe) {
				const float32 s = (axe % 2 == 0) ? 1.f : -1.f;
				if (axe < 2) {
					return V3(s, 0.f, 0.f);
				}
				if (axe < 4) {
					return V3(0.f, s, 0.f);
				}
				return V3(0.f, 0.f, s);
			}

			bool BonesInBoxes(const char *os, const NkVector<NkR32Boite> &boites) {
				for (uint32 k = 0u; k < (uint32)boites.Size(); ++k) {
					if (Equal(boites[k].os, os)) {
						return true;
					}
				}
				return false;
			}

			// Les faces vivantes du maillage courant que designe `d` (boites deja
			// passees par la lignee quand elles s'appliquent).
			bool Solve(const NkR32State &e, const NkR32Designation &d, const NkVector<NkR32Boite> &boites,
					   NkVector<uint32> &faces, NkR32Cause &cause) {
				faces.Clear();
				const NkEditMesh &m = e.maillage;
				if (d.genre == NkR32Kind::NK_R32Kind_Group) {
					int32 g = -1;
					for (uint32 i = 0u; i < (uint32)e.groups.Size(); ++i) {
						if (Equal(e.groups[i].name, d.group)) {
							g = (int32)i;
						}
					}
					if (g < 0) {
						cause = NkR32Cause::NK_R32Cause_Unknown_Group;
						return false;
					}
					NkVector<uint8> within;
					within.Resize((uint32)e.origines.Size() + 1u);
					for (uint32 i = 0u; i < (uint32)within.Size(); ++i) {
						within[i] = 0u;
					}
					const NkR32Group &gr = e.groups[(uint32)g];
					for (uint32 i = 0u; i < (uint32)gr.origines.Size(); ++i) {
						if (gr.origines[i] < (uint32)within.Size()) {
							within[gr.origines[i]] = 1u;
						}
					}
					for (uint32 f = 0u; f < m.FaceCount(); ++f) {
						const uint32 id = m.faces[f].origine;
						if (m.faces[f].alive && id != 0u && id < (uint32)within.Size() && within[id]) {
							faces.PushBack(f);
						}
					}
				} else {
					const NkVec3f axe = AxeCritere(d.axe);
					for (uint32 f = 0u; f < m.FaceCount(); ++f) {
						if (!m.faces[f].alive) {
							continue;
						}
						const NkR32Origin *o = OrigineDe(e, f);
						if (!o) {
							continue;
						}
						const char *osBase = OsDeBase(e, o->faceBase);
						if (d.genre == NkR32Kind::NK_R32Kind_Part) {
							if (BonesInBoxes(osBase, boites)) {
								faces.PushBack(f);
							}
						} else if (d.genre == NkR32Kind::NK_R32Kind_Criterion) {
							const bool inRange = (d.os[0] == 0) || BonesInBoxes(osBase, boites);
							if (inRange && Scal(m.faces[f].normal, axe) > d.threshold) {
								faces.PushBack(f);
							}
						} else {
							if (o->role != NkR32Role::NK_R32Role_Base) {
								continue;
							}
							const NkR32FaceAddress &address = e.peau.adresses[o->faceBase];
							if (address.lieu != NkR32Place::NK_R32Place_Tube) {
								continue;
							}
							for (uint32 k = 0u; k < (uint32)boites.Size(); ++k) {
								const NkR32Boite &b = boites[k];
								if (Equal(osBase, b.os) && FaceInBox(address, b)) {
									faces.PushBack(f);
									break;
								}
							}
						}
					}
				}
				// ── LA BOITE A CHEVAL SUR DEUX FACES (04 §10.7, reechantillonnage) ──
				// Quand la grille de la nouvelle peau est DECALEE par rapport a la
				// boite, aucune face n'en couvre la moitie : une bosse sur 0,4..0,5
				// tombe sur deux faces 0,22..0,45 et 0,45..0,67 qui en ont chacune
				// ~50 %. Mesure du 29/09 (banc R32 sur la peau G1) : la retouche
				// devenait ORPHELINE. On retient alors les faces qui recouvrent au
				// moins la moitie du MEILLEUR recouvrement, si ENSEMBLE elles couvrent
				// la moitie de la boite ; sinon la boite ne vise vraiment rien.
				// Mutation 5 : sans ce repli (le banc G1 doit rougir, cas 3).
				if (faces.Empty() && d.genre == NkR32Kind::NK_R32Kind_Address && Mutation() != 5) {
					NkVector<uint32> candidats;
					NkVector<float32> aires;
					float32 bestOne = 0.f;
					float32 aireBoites = 0.f;
					for (uint32 k = 0u; k < (uint32)boites.Size(); ++k) {
						aireBoites += (boites[k].s1 - boites[k].s0) * ArcLength(boites[k]);
					}
					for (uint32 f = 0u; f < m.FaceCount(); ++f) {
						if (!m.faces[f].alive) {
							continue;
						}
						const NkR32Origin *o = OrigineDe(e, f);
						if (!o || o->role != NkR32Role::NK_R32Role_Base) {
							continue;
						}
						const NkR32FaceAddress &address = e.peau.adresses[o->faceBase];
						if (address.lieu != NkR32Place::NK_R32Place_Tube) {
							continue;
						}
						const char *osBase = OsDeBase(e, o->faceBase);
						float32 aire = 0.f;
						for (uint32 k = 0u; k < (uint32)boites.Size(); ++k) {
							if (Equal(osBase, boites[k].os)) {
								aire += AireCommune(address, boites[k]);
							}
						}
						if (aire > 1e-12f) {
							candidats.PushBack(f);
							aires.PushBack(aire);
							bestOne = aire > bestOne ? aire : bestOne;
						}
					}
					float32 couverte = 0.f;
					for (uint32 i = 0u; i < (uint32)candidats.Size(); ++i) {
						if (aires[i] >= 0.5f * bestOne) {
							faces.PushBack(candidats[i]);
							couverte += aires[i];
						}
					}
					if (couverte < 0.5f * aireBoites - 1e-9f) {
						faces.Clear();
					}
				}
				if (faces.Empty()) {
					cause = NkR32Cause::NK_R32Cause_Target_Empty;
					return false;
				}
				return true;
			}

			// Boites de depart d'une designation (avant lignee).
			void BoitesInitiales(const NkR32Designation &d, NkVector<NkR32Boite> &boites) {
				boites.Clear();
				if (d.genre == NkR32Kind::NK_R32Kind_Group) {
					return;
				}
				if (d.genre == NkR32Kind::NK_R32Kind_Criterion && d.os[0] == 0) {
					return;
				}
				NkR32Boite b;
				Copy(b.os, d.os, NK_R32_NAME_MAX);
				Copy(b.osOrigine, d.os, NK_R32_NAME_MAX);
				if (d.genre == NkR32Kind::NK_R32Kind_Address) {
					b.s0 = d.s0;
					b.s1 = d.s1;
					// ⚠️ `0.917..1.083` et `-0.083..0.083` sont le MEME arc que `0.917..0.083` :
					//    on ramene chaque borne dans [0, 1[ (une fin qui tombe pile sur un
					//    tour complet vaut 1). La premiere version TRONQUAIT a1 > 1 a 1, et
					//    l'arc perdait sa moitie en passant par 0 (relecture du 29/09).
					b.isFullTurn = (d.a1 - d.a0) >= 1.f - NK_R32_EPS_ADDRESS;
					if (b.isFullTurn) {
						b.a0 = 0.f;
						b.a1 = 1.f;
					} else {
						b.a0 = Tour(d.a0);
						b.a1 = Tour(d.a1);
						if (b.a1 <= NK_R32_EPS_ADDRESS && d.a1 > d.a0) {
							b.a1 = 1.f;
						}
					}
				}
				boites.PushBack(b);
			}

			// ========================================
			// APPLICATION
			// ========================================

			void Command(const NkEditMesh &m, const NkVector<uint32> &faces, NkMeshEditCommand &cmd) {
				NkVector<uint8> mark;
				mark.Resize(m.VertCount());
				for (uint32 i = 0u; i < m.VertCount(); ++i) {
					mark[i] = 0u;
				}
				NkVector<NkEmId> fv;
				for (uint32 k = 0u; k < (uint32)faces.Size(); ++k) {
					m.GetFaceVerts((NkEmId)faces[k], fv);
					for (uint32 j = 0u; j < (uint32)fv.Size(); ++j) {
						if (fv[j] < m.VertCount()) {
							mark[fv[j]] = 1u;
						}
					}
				}
				cmd.selection.Clear();
				for (uint32 i = 0u; i < m.VertCount(); ++i) {
					if (mark[i]) {
						cmd.selection.PushBack(i);
					}
				}
				cmd.faceSel.Clear();
				cmd.faceSel.Resize(m.FaceCount());
				for (uint32 f = 0u; f < m.FaceCount(); ++f) {
					cmd.faceSel[f] = 0u;
				}
				for (uint32 k = 0u; k < (uint32)faces.Size(); ++k) {
					cmd.faceSel[faces[k]] = 1u;
				}
			}

			NkVec3f AverageNormal(const NkEditMesh &m, const NkVector<uint32> &faces) {
				NkVec3f n = V3(0.f, 0.f, 0.f);
				for (uint32 k = 0u; k < (uint32)faces.Size(); ++k) {
					const float32 aire = m.FaceArea((NkEmId)faces[k]);
					n = Plus(n, Times(m.faces[faces[k]].normal, aire));
				}
				return Unitaire(n);
			}

			uint32 NewOrigin(NkR32State &e, uint32 parent, int32 op, NkR32Role role) {
				NkR32Origin o;
				o.parent = parent;
				o.faceBase = (parent != 0u) ? e.origines[parent - 1u].faceBase : 0u;
				o.op = op;
				o.role = role;
				e.origines.PushBack(o);
				return (uint32)e.origines.Size();
			}

			// Apres une operation qui fait naitre des faces (extruder, inserer) :
			// les faces de la cible dont TOUS les sommets sont selectionnes sont le
			// BOUT (les sommets neufs sont ceux que l'operation laisse selectionnes) ;
			// les autres faces de meme origine sont les FLANCS.
			void Identifier(NkR32State &e, const NkVector<uint8> &originalTarget, int32 op, NkVector<uint32> &bouts) {
				NkEditMesh &m = e.maillage;
				NkVector<uint32> flancDe;
				flancDe.Resize((uint32)originalTarget.Size());
				for (uint32 i = 0u; i < (uint32)flancDe.Size(); ++i) {
					flancDe[i] = 0u;
				}
				NkVector<NkEmId> fv;
				bouts.Clear();
				for (uint32 f = 0u; f < m.FaceCount(); ++f) {
					const uint32 id = m.faces[f].origine;
					if (!m.faces[f].alive || id == 0u || id >= (uint32)originalTarget.Size() || !originalTarget[id]) {
						continue;
					}
					m.GetFaceVerts((NkEmId)f, fv);
					bool allPicked = !fv.Empty();
					for (uint32 j = 0u; j < (uint32)fv.Size(); ++j) {
						if (fv[j] >= m.VertCount() || !m.verts[fv[j]].sel) {
							allPicked = false;
						}
					}
					if (allPicked) {
						const uint32 nid = NewOrigin(e, id, op, NkR32Role::NK_R32Role_Bout);
						m.faces[f].origine = nid;
						bouts.PushBack(nid);
						// UN GROUPE SUIT LE BOUT DE SES MEMBRES. Sans cela, extruder
						// `groupe:g` sans renommer le resultat vidait g : la mere prend
						// une nouvelle identite, et g designait un identifiant que plus
						// aucune face ne porte (relecture du 29/09).
						for (uint32 g = 0u; g < (uint32)e.groups.Size(); ++g) {
							NkVector<uint32> &membres = e.groups[g].origines;
							for (uint32 q = 0u; q < (uint32)membres.Size(); ++q) {
								if (membres[q] == id) {
									membres[q] = nid;
								}
							}
						}
					} else {
						if (flancDe[id] == 0u) {
							flancDe[id] = NewOrigin(e, id, op, NkR32Role::NK_R32Role_Flanc);
						}
						m.faces[f].origine = flancDe[id];
					}
				}
			}

			void SetGroup(NkR32State &e, const char *name, const NkVector<uint32> &origines) {
				if (!name || name[0] == 0) {
					return;
				}
				for (uint32 i = 0u; i < (uint32)e.groups.Size(); ++i) {
					if (Equal(e.groups[i].name, name)) {
						e.groups[i].origines = origines;
						return;
					}
				}
				NkR32Group g;
				Copy(g.name, name, NK_R32_NAME_MAX);
				g.origines = origines;
				e.groups.PushBack(g);
			}

			bool Appliquer(NkR32State &e, const NkR32Operation &op, int32 indiceOp, const NkVector<uint32> &faces,
						   const NkVector<NkR32Frame> &reps, const NkR32Document &doc, char *pourquoi, uint32 cap) {
				NkEditMesh &m = e.maillage;
				NkVector<uint8> originalTarget;
				originalTarget.Resize((uint32)e.origines.Size() + 1u);
				for (uint32 i = 0u; i < (uint32)originalTarget.Size(); ++i) {
					originalTarget[i] = 0u;
				}
				NkVector<uint32> targetOrigins;
				for (uint32 k = 0u; k < (uint32)faces.Size(); ++k) {
					const uint32 id = m.faces[faces[k]].origine;
					if (id != 0u && id < (uint32)originalTarget.Size() && !originalTarget[id]) {
						originalTarget[id] = 1u;
						targetOrigins.PushBack(id);
					}
				}
				NkMeshEditCommand cmd;
				Command(m, faces, cmd);
				switch (op.verbe) {
					case NkR32Verb::NK_R32Verb_Extrude: {
						if (!(op.value > 0.f)) {
							Dire(pourquoi, cap,
								 "extruder demande une distance POSITIVE (un creux passe par `inserer` a "
								 "profondeur negative)");
							return false;
						}
						cmd.op = NkMeshEditOp::NK_MeshEditOp_Extrude;
						cmd.extrude.offset = op.value;
						cmd.extrude.direction = NkExtrudeParams::NK_Direction_Region;
						cmd.extrude.individual = false;
						if (!cmd.Apply(m)) {
							Dire(pourquoi, cap, "l'extrusion a echoue sur %u faces", (uint32)faces.Size());
							return false;
						}
						e.logOnce.Push(cmd);
						NkVector<uint32> bouts;
						Identifier(e, originalTarget, indiceOp, bouts);
						if (bouts.Empty()) {
							Dire(pourquoi, cap, "l'extrusion n'a laisse aucun bout identifiable");
							return false;
						}
						SetGroup(e, op.group, bouts);
						return true;
					}
					case NkR32Verb::NK_R32Verb_Insert: {
						cmd.op = NkMeshEditOp::NK_MeshEditOp_Inset;
						cmd.inset.thickness = op.value;
						cmd.inset.depth = op.value2;
						cmd.inset.individual = false;
						if (!cmd.Apply(m)) {
							Dire(pourquoi, cap, "l'insertion a echoue sur %u faces", (uint32)faces.Size());
							return false;
						}
						e.logOnce.Push(cmd);
						NkVector<uint32> bouts;
						Identifier(e, originalTarget, indiceOp, bouts);
						if (bouts.Empty()) {
							Dire(pourquoi, cap, "l'insertion n'a laisse aucune face interieure identifiable");
							return false;
						}
						SetGroup(e, op.group, bouts);
						return true;
					}
					case NkR32Verb::NK_R32Verb_Move:
					case NkR32Verb::NK_R32Verb_Scale: {
						NkVector<NkVec3f> deltas;
						deltas.Resize((uint32)cmd.selection.Size());
						if (op.verbe == NkR32Verb::NK_R32Verb_Move) {
							// LE REPERE LOCAL : la normale de la cible, la tangente de l'os,
							// la bitangente. Il suit l'os quand l'os tourne ou s'allonge.
							const NkVec3f n = AverageNormal(m, faces);
							NkVec3f t = V3(0.f, 1.f, 0.f);
							const NkR32Origin *o = OrigineDe(e, faces[0]);
							if (o) {
								const int32 io = doc.Find(OsDeBase(e, o->faceBase));
								if (io >= 0) {
									t = reps[(uint32)io].axe;
								}
							}
							NkVec3f b = Unitaire(Vect(n, t));
							if (Norme(b) < 0.5f) {
								b = Unitaire(Vect(n, V3(1.f, 0.f, 0.f)));
							}
							t = Vect(b, n);
							const NkVec3f d =
								Plus(Plus(Times(n, op.local.x), Times(t, op.local.y)), Times(b, op.local.z));
							for (uint32 k = 0u; k < (uint32)deltas.Size(); ++k) {
								deltas[k] = d;
							}
						} else {
							NkVec3f c = V3(0.f, 0.f, 0.f);
							for (uint32 k = 0u; k < (uint32)cmd.selection.Size(); ++k) {
								c = Plus(c, m.verts[cmd.selection[k]].pos);
							}
							c = Times(c, 1.f / (float32)cmd.selection.Size());
							for (uint32 k = 0u; k < (uint32)deltas.Size(); ++k) {
								const NkVec3f p = m.verts[cmd.selection[k]].pos;
								deltas[k] = Moins(Plus(c, Times(Moins(p, c), op.value)), p);
							}
						}
						cmd.op = NkMeshEditOp::NK_MeshEditOp_Move;
						cmd.moveDeltas = deltas;
						if (!cmd.Apply(m)) {
							Dire(pourquoi, cap, "le deplacement n'a rien change");
							return false;
						}
						m.RecomputeNormals();
						e.logOnce.Push(cmd);
						SetGroup(e, op.group, targetOrigins);
						return true;
					}
					case NkR32Verb::NK_R32Verb_Delete: {
						cmd.op = NkMeshEditOp::NK_MeshEditOp_Delete;
						if (!cmd.Apply(m)) {
							Dire(pourquoi, cap, "la suppression a echoue");
							return false;
						}
						e.logOnce.Push(cmd);
						return true;
					}
				}
				return false;
			}

			// ========================================
			// NOMS DES VALEURS (texte de la pile)
			// ========================================

			const char *AuthorName(NkR32Auteur a) {
				switch (a) {
					case NkR32Auteur::NK_R32Auteur_Humain:
						return "humain";
					case NkR32Auteur::NK_R32Auteur_Auto:
						return "auto";
					case NkR32Auteur::NK_R32Auteur_Ia:
						return "ia";
				}
				return "humain";
			}

			const char *VerbName(NkR32Verb v) {
				switch (v) {
					case NkR32Verb::NK_R32Verb_Extrude:
						return "extruder";
					case NkR32Verb::NK_R32Verb_Move:
						return "deplacer";
					case NkR32Verb::NK_R32Verb_Scale:
						return "echelle";
					case NkR32Verb::NK_R32Verb_Insert:
						return "inserer";
					case NkR32Verb::NK_R32Verb_Delete:
						return "supprimer";
				}
				return "extruder";
			}

		} // namespace

		// ============================================================
		// IMPLEMENTATIONS
		// ============================================================

		// ========================================
		// REPERES ET SECTIONS (publics : partages par la peau G1 et les bancs)
		// ========================================

		bool NkR32CalculerReperes(const NkR32Document &doc, NkVector<NkR32Frame> &reps, char *pourquoi, uint32 cap) {
			reps.Clear();
			reps.Resize((uint32)doc.os.Size());
			for (uint32 i = 0u; i < (uint32)doc.os.Size(); ++i) {
				const NkR32Bone &o = doc.os[i];
				NkR32Frame r;
				if (o.parent[0] == 0) {
					r.root = o.root;
				} else {
					int32 p = -1;
					for (uint32 j = 0u; j < i; ++j) {
						if (Equal(doc.os[j].name, o.parent)) {
							p = (int32)j;
						}
					}
					if (p < 0) {
						Dire(pourquoi, cap, "l'os `%s` a pour parent `%s`, inconnu ou declare APRES lui", o.name,
							 o.parent);
						return false;
					}
					const NkR32Frame &rp = reps[(uint32)p];
					r.root = Plus(rp.root, Times(rp.axe, rp.length));
				}
				r.axe = Unitaire(o.direction);
				if (Norme(r.axe) < 0.5f) {
					Dire(pourquoi, cap, "l'os `%s` a une direction nulle", o.name);
					return false;
				}
				const NkVec3f ref = Unitaire(o.reference);
				if (Norme(ref) < 0.5f || std::fabs(Scal(ref, r.axe)) > 0.99f) {
					Dire(pourquoi, cap,
						 "la reference d'orientation de `%s` est nulle ou presque parallele a l'os : a = 0 n'y "
						 "est pas defini",
						 o.name);
					return false;
				}
				r.e1 = Unitaire(Moins(ref, Times(r.axe, Scal(ref, r.axe))));
				r.e2 = Vect(r.axe, r.e1);
				r.length = o.length;
				reps[i] = r;
			}
			return true;
		}

		void NkR32Section(const NkR32Bone &o, float32 s, float32 &halfWidth, float32 &halfHeight) {
			if (o.clefs.Empty()) {
				const float32 r = o.radius0 + (o.radius1 - o.radius0) * s;
				halfWidth = r;
				halfHeight = r;
				return;
			}
			const uint32 n = (uint32)o.clefs.Size();
			if (s <= o.clefs[0].s || n == 1u) {
				halfWidth = 0.5f * o.clefs[0].width;
				halfHeight = 0.5f * o.clefs[0].height;
				return;
			}
			for (uint32 i = 1u; i < n; ++i) {
				if (s <= o.clefs[i].s) {
					const NkR32Clef &c0 = o.clefs[i - 1u];
					const NkR32Clef &c1 = o.clefs[i];
					const float32 d = c1.s - c0.s;
					const float32 t = d > 1e-9f ? (s - c0.s) / d : 0.f;
					halfWidth = 0.5f * (c0.width + (c1.width - c0.width) * t);
					halfHeight = 0.5f * (c0.height + (c1.height - c0.height) * t);
					return;
				}
			}
			halfWidth = 0.5f * o.clefs[n - 1u].width;
			halfHeight = 0.5f * o.clefs[n - 1u].height;
		}

		// ── a EST UNE FRACTION DE PERIMETRE, PAS UN ANGLE DE PARAMETRE ─────────
		// Sur un cercle, les deux coincident (et G0 reste identique au bit : voir
		// le chemin du cercle dans NkR32PointSection). Sur une ellipse ou une superellipse, un parametre theta
		// uniforme ENTASSE les sommets pres des flancs : mesure du 29/09, un pied en
		// superellipse aplatie (0,09 x 0,05, exposant 3) montrait des quads de
		// rapport 6 a 8. En prenant a = fraction de perimetre depuis la reference,
		// les sommets sont equidistants autour de l'os, et a garde un sens stable.
		// Le perimetre est integre en NK_R32_ARC_SAMPLES cordes : deterministe.
		namespace {
			const uint32 NK_R32_ARC_SAMPLES = 512u;

			bool IsCircle(float32 A, float32 B, float32 n) {
				return n == 2.f && A == B;
			}

			void PointParametre(float32 A, float32 B, float32 n, float32 th, float32 &x, float32 &y) {
				const float32 c = std::cos(th);
				const float32 sn = std::sin(th);
				if (n == 2.f) {
					x = A * c;
					y = B * sn;
					return;
				}
				const float32 e = 2.f / n;
				const float32 ac = std::pow(std::fabs(c), e);
				const float32 as = std::pow(std::fabs(sn), e);
				x = A * (c < 0.f ? -ac : ac);
				y = B * (sn < 0.f ? -as : as);
			}

			// theta tel que l'arc [0, theta] soit la fraction `a` du perimetre.
			float32 ThetaDeA(float32 A, float32 B, float32 n, float32 a) {
				if (IsCircle(A, B, n)) {
					return 2.f * NK_R32_PI * a;
				}
				float32 total[NK_R32_ARC_SAMPLES + 1u];
				total[0] = 0.f;
				float32 px = 0.f;
				float32 py = 0.f;
				PointParametre(A, B, n, 0.f, px, py);
				for (uint32 k = 1u; k <= NK_R32_ARC_SAMPLES; ++k) {
					float32 x = 0.f;
					float32 y = 0.f;
					PointParametre(A, B, n, 2.f * NK_R32_PI * (float32)k / (float32)NK_R32_ARC_SAMPLES, x, y);
					total[k] = total[k - 1u] + std::sqrt((x - px) * (x - px) + (y - py) * (y - py));
					px = x;
					py = y;
				}
				const float32 target = (a - std::floor(a)) * total[NK_R32_ARC_SAMPLES];
				uint32 k = 1u;
				while (k < NK_R32_ARC_SAMPLES && total[k] < target) {
					++k;
				}
				const float32 d = total[k] - total[k - 1u];
				const float32 t = d > 1e-20f ? (target - total[k - 1u]) / d : 0.f;
				return 2.f * NK_R32_PI * ((float32)(k - 1u) + t) / (float32)NK_R32_ARC_SAMPLES;
			}

			// L'inverse : la fraction de perimetre de [0, theta].
			float32 ADeTheta(float32 A, float32 B, float32 n, float32 th) {
				float32 t = th / (2.f * NK_R32_PI);
				t = t - std::floor(t);
				if (IsCircle(A, B, n)) {
					return t;
				}
				float32 total = 0.f;
				float32 jusque = 0.f;
				float32 px = 0.f;
				float32 py = 0.f;
				PointParametre(A, B, n, 0.f, px, py);
				const float32 kt = t * (float32)NK_R32_ARC_SAMPLES;
				for (uint32 k = 1u; k <= NK_R32_ARC_SAMPLES; ++k) {
					float32 x = 0.f;
					float32 y = 0.f;
					PointParametre(A, B, n, 2.f * NK_R32_PI * (float32)k / (float32)NK_R32_ARC_SAMPLES, x, y);
					const float32 l = std::sqrt((x - px) * (x - px) + (y - py) * (y - py));
					total += l;
					if ((float32)k <= kt) {
						jusque += l;
					} else if ((float32)(k - 1u) < kt) {
						jusque += l * (kt - (float32)(k - 1u));
					}
					px = x;
					py = y;
				}
				return total > 1e-20f ? jusque / total : t;
			}
		} // namespace

		NkVec3f NkR32PointSection(const NkR32Frame &r, const NkR32Bone &o, float32 s, float32 a, NkVec3f *normal) {
			float32 A = 0.f;
			float32 B = 0.f;
			NkR32Section(o, s, A, B);
			const float32 th = ThetaDeA(A, B, o.exposant, a);
			if (IsCircle(A, B, o.exposant)) {
				// Le cercle est calcule EXACTEMENT comme en G0 (meme ordre des
				// operations) : l'empreinte des peaux G0 livrees ne bouge pas d'un bit.
				// Mesure : l'ordre e1 (A cos) au lieu de (e1 cos) A changeait
				// l'empreinte de base (cff553b84f65b9f8 -> 9721d9b589ed66d7).
				const NkVec3f u = Plus(Times(r.e1, std::cos(th)), Times(r.e2, std::sin(th)));
				if (normal) {
					*normal = u;
				}
				return Plus(Plus(r.root, Times(r.axe, s * r.length)), Times(u, A));
			}
			const float32 c = std::cos(th);
			const float32 sn = std::sin(th);
			float32 x = A * c;
			float32 y = B * sn;
			float32 nx = c / (A > 1e-12f ? A : 1e-12f);
			float32 ny = sn / (B > 1e-12f ? B : 1e-12f);
			if (o.exposant != 2.f) {
				const float32 e = 2.f / o.exposant;
				const float32 ac = std::pow(std::fabs(c), e);
				const float32 as = std::pow(std::fabs(sn), e);
				x = A * (c < 0.f ? -ac : ac);
				y = B * (sn < 0.f ? -as : as);
				// Gradient de |x/A|^n + |y/B|^n : la normale de la superellipse.
				const float32 gx = std::pow(std::fabs(x / A), o.exposant - 1.f) / A;
				const float32 gy = std::pow(std::fabs(y / B), o.exposant - 1.f) / B;
				nx = x < 0.f ? -gx : gx;
				ny = y < 0.f ? -gy : gy;
			}
			if (normal) {
				*normal = Unitaire(Plus(Times(r.e1, nx), Times(r.e2, ny)));
			}
			return Plus(Plus(r.root, Times(r.axe, s * r.length)), Plus(Times(r.e1, x), Times(r.e2, y)));
		}

		// ========================================
		// NkR32Document
		// ========================================

		int32 NkR32Document::Find(const char *name) const {
			for (uint32 i = 0u; i < (uint32)os.Size(); ++i) {
				if (Equal(os[i].name, name)) {
					return (int32)i;
				}
			}
			return -1;
		}

		bool NkR32Document::AddBone(const NkR32Bone &o, char *pourquoi, uint32 cap) {
			if (o.name[0] == 0) {
				Dire(pourquoi, cap, "un os doit avoir un nom (c'est la cle de toute adresse)");
				return false;
			}
			if (Find(o.name) >= 0) {
				Dire(pourquoi, cap, "l'os `%s` existe deja : un nom en double est refuse", o.name);
				return false;
			}
			if (o.parent[0] != 0 && Find(o.parent) < 0) {
				Dire(pourquoi, cap, "l'os `%s` a pour parent `%s`, inconnu", o.name, o.parent);
				return false;
			}
			if (!(o.length > 0.f) || !(o.radius0 > 0.f) || !(o.radius1 > 0.f)) {
				Dire(pourquoi, cap, "l'os `%s` doit avoir une longueur et des rayons positifs", o.name);
				return false;
			}
			os.PushBack(o);
			return true;
		}

		bool NkR32Document::RenommerOs(const char *old, const char *fresh, char *pourquoi, uint32 cap) {
			const int32 i = Find(old);
			if (i < 0) {
				Dire(pourquoi, cap, "renommer : l'os `%s` n'existe pas", old);
				return false;
			}
			if (!fresh || fresh[0] == 0 || Find(fresh) >= 0) {
				Dire(pourquoi, cap, "renommer : le nom `%s` est vide ou deja pris", fresh ? fresh : "");
				return false;
			}
			Copy(os[(uint32)i].name, fresh, NK_R32_NAME_MAX);
			for (uint32 k = 0u; k < (uint32)os.Size(); ++k) {
				if (Equal(os[k].parent, old)) {
					Copy(os[k].parent, fresh, NK_R32_NAME_MAX);
				}
			}
			NkR32Lineage l;
			l.type = NkR32LineageType::NK_R32LineageType_Renamed;
			Copy(l.a, old, NK_R32_NAME_MAX);
			Copy(l.b, fresh, NK_R32_NAME_MAX);
			lignee.PushBack(l);
			return true;
		}

		bool NkR32Document::CouperOs(const char *name, float32 t, const char *top, const char *bas, char *pourquoi,
									 uint32 cap) {
			const int32 i = Find(name);
			if (i < 0) {
				Dire(pourquoi, cap, "couper : l'os `%s` n'existe pas", name);
				return false;
			}
			if (!(t > 0.f && t < 1.f)) {
				Dire(pourquoi, cap, "couper `%s` : t doit etre strictement entre 0 et 1", name);
				return false;
			}
			if (Find(top) >= 0 || Find(bas) >= 0 || Equal(top, bas)) {
				Dire(pourquoi, cap, "couper `%s` : `%s` ou `%s` existe deja", name, top, bas);
				return false;
			}
			const NkR32Bone o = os[(uint32)i];
			const float32 rt = o.radius0 + (o.radius1 - o.radius0) * t;
			NkR32Bone h = o;
			Copy(h.name, top, NK_R32_NAME_MAX);
			h.length = o.length * t;
			h.radius1 = rt;
			NkR32Bone g = o;
			Copy(g.name, bas, NK_R32_NAME_MAX);
			Copy(g.parent, top, NK_R32_NAME_MAX);
			g.length = o.length * (1.f - t);
			g.radius0 = rt;
			// LE PROFIL SE COUPE AVEC L'OS : chaque morceau garde ses clefs, ramenees
			// a son propre s, et une clef interpolee a la coupure. Sans cela la peau
			// des deux morceaux ne serait pas celle de l'os entier.
			if (!o.clefs.Empty()) {
				float32 wt = 0.f;
				float32 ht = 0.f;
				NkR32Section(o, t, wt, ht);
				NkR32Clef ct;
				ct.width = 2.f * wt;
				ct.height = 2.f * ht;
				h.clefs.Clear();
				g.clefs.Clear();
				for (uint32 k = 0u; k < (uint32)o.clefs.Size(); ++k) {
					NkR32Clef c = o.clefs[k];
					if (c.s < t) {
						c.s = c.s / t;
						h.clefs.PushBack(c);
					}
				}
				ct.s = 1.f;
				h.clefs.PushBack(ct);
				ct.s = 0.f;
				g.clefs.PushBack(ct);
				for (uint32 k = 0u; k < (uint32)o.clefs.Size(); ++k) {
					NkR32Clef c = o.clefs[k];
					if (c.s > t) {
						c.s = (c.s - t) / (1.f - t);
						g.clefs.PushBack(c);
					}
				}
			}
			NkVector<NkR32Bone> nouveaux;
			for (uint32 k = 0u; k < (uint32)os.Size(); ++k) {
				if (k == (uint32)i) {
					nouveaux.PushBack(h);
					nouveaux.PushBack(g);
					continue;
				}
				NkR32Bone c = os[k];
				if (Equal(c.parent, name)) {
					Copy(c.parent, bas, NK_R32_NAME_MAX);
				}
				nouveaux.PushBack(c);
			}
			os = nouveaux;
			NkR32Lineage l;
			l.type = NkR32LineageType::NK_R32LineageType_Cut;
			Copy(l.a, name, NK_R32_NAME_MAX);
			Copy(l.b, top, NK_R32_NAME_MAX);
			Copy(l.c, bas, NK_R32_NAME_MAX);
			l.t = t;
			lignee.PushBack(l);
			return true;
		}

		bool NkR32Document::MergeBones(const char *top, const char *bas, const char *fresh, char *pourquoi,
									   uint32 cap) {
			const int32 ih = Find(top);
			const int32 ib = Find(bas);
			if (ih < 0 || ib < 0) {
				Dire(pourquoi, cap, "fusionner : `%s` ou `%s` n'existe pas", top, bas);
				return false;
			}
			const NkR32Bone h = os[(uint32)ih];
			const NkR32Bone g = os[(uint32)ib];
			if (!Equal(g.parent, top)) {
				Dire(pourquoi, cap, "fusionner : `%s` n'a pas `%s` pour parent", bas, top);
				return false;
			}
			uint32 topChildren = 0u;
			for (uint32 k = 0u; k < (uint32)os.Size(); ++k) {
				if (Equal(os[k].parent, top)) {
					++topChildren;
				}
			}
			if (topChildren != 1u) {
				Dire(pourquoi, cap, "fusionner : `%s` porte d'autres os que `%s` ; ils perdraient leur point d'attache",
					 top, bas);
				return false;
			}
			if (h.versionReference != g.versionReference || !NearV3(h.reference, g.reference, NK_R32_EPS_REFERENCE)) {
				Dire(pourquoi, cap,
					 "fusionner : `%s` et `%s` n'ont pas la meme reference d'orientation ; reorienter d'abord, "
					 "EXPLICITEMENT",
					 top, bas);
				return false;
			}
			// ⚠️ G0 NE FUSIONNE QUE DES OS COLINEAIRES. L'os fusionne a pour axe la
			//    corde des deux ; si les deux n'etaient pas alignes, la reference y
			//    serait projetee autrement et a = 0 TOURNERAIT sans lignee ni alerte
			//    (relecture du 29/09). Une fusion coudee est une jonction : G2.
			if (Scal(Unitaire(h.direction), Unitaire(g.direction)) < 1.f - 1e-6f) {
				Dire(pourquoi, cap,
					 "fusionner : `%s` et `%s` ne sont pas alignes ; a = 0 tournerait sans rien dire -- refuse en G0",
					 top, bas);
				return false;
			}
			if (h.exposant != g.exposant) {
				Dire(pourquoi, cap, "fusionner : `%s` et `%s` n'ont pas le meme exposant de section", top, bas);
				return false;
			}
			if (Find(fresh) >= 0 && !Equal(fresh, top) && !Equal(fresh, bas)) {
				Dire(pourquoi, cap, "fusionner : le nom `%s` est deja pris", fresh);
				return false;
			}
			NkVector<NkR32Frame> reps;
			if (!NkR32CalculerReperes(*this, reps, pourquoi, cap)) {
				return false;
			}
			const NkR32Frame &rh = reps[(uint32)ih];
			const NkR32Frame &rb = reps[(uint32)ib];
			const NkVec3f end = Plus(rb.root, Times(rb.axe, rb.length));
			NkR32Bone n = h;
			Copy(n.name, fresh, NK_R32_NAME_MAX);
			n.direction = Unitaire(Moins(end, rh.root));
			n.length = Norme(Moins(end, rh.root));
			n.radius1 = g.radius1;
			// Le profil fusionne : les clefs des deux morceaux, ramenees au s du tout.
			if (!h.clefs.Empty() || !g.clefs.Empty()) {
				const float32 tf = h.length / (h.length + g.length);
				NkR32Bone hc = h;
				NkR32Bone gc = g;
				n.clefs.Clear();
				if (hc.clefs.Empty()) {
					NkR32Clef c;
					c.s = 0.f;
					c.width = 2.f * h.radius0;
					c.height = 2.f * h.radius0;
					hc.clefs.PushBack(c);
				}
				if (gc.clefs.Empty()) {
					NkR32Clef c;
					c.s = 1.f;
					c.width = 2.f * g.radius1;
					c.height = 2.f * g.radius1;
					gc.clefs.PushBack(c);
				}
				for (uint32 k = 0u; k < (uint32)hc.clefs.Size(); ++k) {
					NkR32Clef c = hc.clefs[k];
					c.s = c.s * tf;
					n.clefs.PushBack(c);
				}
				for (uint32 k = 0u; k < (uint32)gc.clefs.Size(); ++k) {
					NkR32Clef c = gc.clefs[k];
					c.s = tf + c.s * (1.f - tf);
					if (!n.clefs.Empty() && c.s <= n.clefs[(uint32)n.clefs.Size() - 1u].s + 1e-6f) {
						continue;
					}
					n.clefs.PushBack(c);
				}
			}
			NkVector<NkR32Bone> nouveaux;
			for (uint32 k = 0u; k < (uint32)os.Size(); ++k) {
				if (k == (uint32)ib) {
					continue;
				}
				if (k == (uint32)ih) {
					nouveaux.PushBack(n);
					continue;
				}
				NkR32Bone c = os[k];
				if (Equal(c.parent, bas)) {
					Copy(c.parent, fresh, NK_R32_NAME_MAX);
				}
				nouveaux.PushBack(c);
			}
			os = nouveaux;
			NkR32Lineage l;
			l.type = NkR32LineageType::NK_R32LineageType_Merge;
			Copy(l.a, top, NK_R32_NAME_MAX);
			Copy(l.b, bas, NK_R32_NAME_MAX);
			Copy(l.c, fresh, NK_R32_NAME_MAX);
			l.t = h.length / (h.length + g.length);
			lignee.PushBack(l);
			return true;
		}

		bool NkR32Document::ReorienterOs(const char *name, const NkVec3f &newReference, char *pourquoi, uint32 cap) {
			const int32 i = Find(name);
			if (i < 0) {
				Dire(pourquoi, cap, "reorienter : l'os `%s` n'existe pas", name);
				return false;
			}
			NkR32Bone &o = os[(uint32)i];
			NkR32Lineage l;
			l.type = NkR32LineageType::NK_R32LineageType_Reoriented;
			Copy(l.a, name, NK_R32_NAME_MAX);
			l.refBefore = o.reference;
			l.refAfter = newReference;
			l.axe = Unitaire(o.direction);
			l.versionBefore = o.versionReference;
			l.versionAfter = o.versionReference + 1u;
			o.reference = newReference;
			o.versionReference = l.versionAfter;
			lignee.PushBack(l);
			return true;
		}

		bool NkR32Document::SupprimerOs(const char *name, char *pourquoi, uint32 cap) {
			const int32 i = Find(name);
			if (i < 0) {
				Dire(pourquoi, cap, "supprimer : l'os `%s` n'existe pas", name);
				return false;
			}
			for (uint32 k = 0u; k < (uint32)os.Size(); ++k) {
				if (Equal(os[k].parent, name)) {
					Dire(pourquoi, cap, "supprimer : `%s` porte encore `%s`", name, os[k].name);
					return false;
				}
			}
			NkVector<NkR32Bone> nouveaux;
			for (uint32 k = 0u; k < (uint32)os.Size(); ++k) {
				if (k != (uint32)i) {
					nouveaux.PushBack(os[k]);
				}
			}
			os = nouveaux;
			NkR32Lineage l;
			l.type = NkR32LineageType::NK_R32LineageType_Removed;
			Copy(l.a, name, NK_R32_NAME_MAX);
			lignee.PushBack(l);
			return true;
		}

		// ========================================
		// C2 — LA PEAU
		// ========================================

		bool NkR32BuildSkin(const NkR32Document &doc, NkR32Skin &out, char *pourquoi, uint32 cap) {
			if (doc.generateur == 2u) {
				return NkCreatureBuildSkin(doc, out, pourquoi, cap);
			}
			if (doc.generateur != 1u) {
				Dire(pourquoi, cap, "generateur %u inconnu (1 = tubes G0, 2 = chaines G1)", doc.generateur);
				return false;
			}
			out.maillage.Clear();
			out.adresses.Clear();
			out.sommets.Clear();
			out.os = doc.os;
			if (doc.anneaux < 4u || (doc.anneaux % 2u) != 0u) {
				Dire(pourquoi, cap, "anneaux = %u : il faut un nombre PAIR et au moins 4 (04 §5.4)", doc.anneaux);
				return false;
			}
			if (!(doc.densite > 0.f)) {
				Dire(pourquoi, cap, "densite nulle : aucun anneau le long des os");
				return false;
			}
			if (doc.os.Empty()) {
				Dire(pourquoi, cap, "aucun os : pas de peau");
				return false;
			}
			NkVector<NkR32Frame> reps;
			if (!NkR32CalculerReperes(doc, reps, pourquoi, cap)) {
				return false;
			}
			const uint32 M = doc.anneaux;
			// ── LES OS QUI PROLONGENT EXACTEMENT LEUR PARENT PARTAGENT SON ANNEAU ──
			// ⚠️ SANS CELA, COUPER UN OS FABRIQUAIT DEUX ANNEAUX CONFONDUS (la fin du
			//    morceau haut, le debut du morceau bas). L'adjacence de NkEditMesh est
			//    POSITIONNELLE : ils auraient ete soudes, avec des aretes portees par
			//    quatre faces. La regle est etroite a dessein -- meme axe, meme
			//    reference, meme rayon au joint, enfant UNIQUE : c'est le cas d'une
			//    coupe, pas celui d'une articulation (qui est une jonction, G2).
			NkVector<int32> prolonge;
			NkVector<uint32> enfants;
			prolonge.Resize((uint32)doc.os.Size());
			enfants.Resize((uint32)doc.os.Size());
			for (uint32 io = 0u; io < (uint32)doc.os.Size(); ++io) {
				prolonge[io] = -1;
				enfants[io] = 0u;
			}
			for (uint32 io = 0u; io < (uint32)doc.os.Size(); ++io) {
				const int32 p = doc.Find(doc.os[io].parent);
				if (p >= 0) {
					enfants[(uint32)p] += 1u;
				}
			}
			for (uint32 io = 0u; io < (uint32)doc.os.Size(); ++io) {
				const int32 p = doc.Find(doc.os[io].parent);
				if (p < 0 || enfants[(uint32)p] != 1u) {
					continue;
				}
				const NkR32Frame &rp = reps[(uint32)p];
				const NkR32Frame &rc = reps[io];
				const bool sameAxis = Scal(rp.axe, rc.axe) > 1.f - 1e-6f;
				const bool sameRef = NearV3(rp.e1, rc.e1, 1e-6f);
				float32 ap = 0.f;
				float32 bp = 0.f;
				float32 ac = 0.f;
				float32 bc = 0.f;
				NkR32Section(doc.os[(uint32)p], 1.f, ap, bp);
				NkR32Section(doc.os[io], 0.f, ac, bc);
				const bool sameRadius = std::fabs(ap - ac) < 1e-6f && std::fabs(bp - bc) < 1e-6f &&
										doc.os[(uint32)p].exposant == doc.os[io].exposant;
				if (sameAxis && sameRef && sameRadius) {
					prolonge[io] = p;
				}
			}
			NkVector<uint8> isExtended;
			isExtended.Resize((uint32)doc.os.Size());
			for (uint32 io = 0u; io < (uint32)doc.os.Size(); ++io) {
				isExtended[io] = 0u;
			}
			for (uint32 io = 0u; io < (uint32)doc.os.Size(); ++io) {
				if (prolonge[io] >= 0) {
					isExtended[(uint32)prolonge[io]] = 1u;
				}
			}
			NkVector<uint32> lastRing;
			lastRing.Resize((uint32)doc.os.Size());
			NkVector<NkVertex3D> sommets;
			NkVector<uint32> begin;
			NkVector<uint32> boucles;
			NkVector<NkEditMesh::FaceAttrib> attribs;
			begin.PushBack(0u);
			for (uint32 io = 0u; io < (uint32)doc.os.Size(); ++io) {
				const NkR32Frame &r = reps[io];
				uint32 pas = (uint32)(r.length * doc.densite + 0.5f);
				if (pas < 1u) {
					pas = 1u;
				}
				const uint32 nAnneaux = pas + 1u;
				const bool partage = prolonge[io] >= 0;
				// Indice du sommet (i, j) : l'anneau 0 d'un os qui prolonge son parent
				// EST le dernier anneau du parent.
				const uint32 premier = (uint32)sommets.Size();
				const uint32 ring0 = partage ? lastRing[(uint32)prolonge[io]] : premier;
				auto indice = [&](uint32 i, uint32 j) -> uint32 {
					if (i == 0u) {
						return ring0 + j;
					}
					return premier + (partage ? (i - 1u) : i) * M + j;
				};
				for (uint32 i = partage ? 1u : 0u; i < nAnneaux; ++i) {
					const float32 s = (float32)i / (float32)pas;
					for (uint32 j = 0u; j < M; ++j) {
						const float32 a = (float32)j / (float32)M;
						NkVec3f radial;
						NkVertex3D v{};
						v.pos = NkR32PointSection(r, doc.os[io], s, a, &radial);
						v.normal = radial;
						v.tangent = r.axe;
						v.uv = NkVec2f{a, s};
						v.uv2 = NkVec2f{a, s};
						v.color = 0xFFFFFFFFu;
						sommets.PushBack(v);
					}
				}
				// Tube : l'ordre (i,j) (i+1,j) (i+1,j+1) (i,j+1) donne une normale
				// SORTANTE dans la convention de NkEditMesh.
				// ⚠️ LA PREMIERE VERSION AVAIT L'ORDRE INVERSE, deduit « sur le papier ».
				//    Le banc (base/normales-sortantes) a mesure 0/276 : toute la peau
				//    etait retournee, et chaque extrusion partait VERS L'INTERIEUR --
				//    alors que les six operations se disaient « appliquees ».
				for (uint32 i = 0u; i < pas; ++i) {
					for (uint32 j = 0u; j < M; ++j) {
						const uint32 j1 = (j + 1u) % M;
						boucles.PushBack(indice(i, j));
						boucles.PushBack(indice(i + 1u, j));
						boucles.PushBack(indice(i + 1u, j1));
						boucles.PushBack(indice(i, j1));
						begin.PushBack((uint32)boucles.Size());
						NkR32FaceAddress address;
						address.os = (uint16)io;
						address.lieu = NkR32Place::NK_R32Place_Tube;
						address.s0 = (float32)i / (float32)pas;
						address.s1 = (float32)(i + 1u) / (float32)pas;
						address.a0 = (float32)j / (float32)M;
						address.a1 = (float32)(j + 1u) / (float32)M;
						out.adresses.PushBack(address);
					}
				}
				lastRing[io] = indice(pas, 0u);
				// Les deux bouts : un n-gone chacun (G1 les remplacera par des capuchons
				// en quads) -- sauf au joint d'une chaine droite, ou il n'y a pas de bout.
				if (!partage) {
					for (uint32 j = 0u; j < M; ++j) {
						boucles.PushBack(indice(0u, j));
					}
					begin.PushBack((uint32)boucles.Size());
					NkR32FaceAddress address;
					address.os = (uint16)io;
					address.lieu = NkR32Place::NK_R32Place_Start_End;
					address.a1 = 1.f;
					out.adresses.PushBack(address);
				}
				if (!isExtended[io]) {
					for (uint32 j = 0u; j < M; ++j) {
						boucles.PushBack(indice(pas, M - 1u - j));
					}
					begin.PushBack((uint32)boucles.Size());
					NkR32FaceAddress address;
					address.os = (uint16)io;
					address.lieu = NkR32Place::NK_R32Place_Far_End;
					address.s0 = 1.f;
					address.s1 = 1.f;
					address.a1 = 1.f;
					out.adresses.PushBack(address);
				}
			}
			const uint32 nFaces = (uint32)begin.Size() - 1u;
			attribs.Resize(nFaces);
			for (uint32 f = 0u; f < nFaces; ++f) {
				attribs[f] = NkEditMesh::FaceAttrib{};
				attribs[f].origine = f + 1u;
			}
			out.maillage.BuildFromPolygons(sommets.Data(), (uint32)sommets.Size(), begin.Data(), nFaces, boucles.Data(),
										   attribs.Data());
			out.maillage.RecomputeNormals();
			if (out.maillage.FaceCount() != nFaces) {
				Dire(pourquoi, cap, "BuildFromPolygons a rendu %u faces pour %u : l'adresse f -> f+1 ne tient plus",
					 out.maillage.FaceCount(), nFaces);
				return false;
			}
			for (uint32 f = 0u; f < nFaces; ++f) {
				if (out.maillage.faces[f].origine != f + 1u) {
					Dire(pourquoi, cap, "la face %u ne porte pas son origine : l'ordre des faces a change", f);
					return false;
				}
			}
			return true;
		}

		bool NkR32PointAnalytique(const NkR32Document &doc, const char *os, float32 s, float32 a, NkVec3f &point,
								  NkVec3f &normal, float32 *radius) {
			NkVector<NkR32Frame> reps;
			char pourquoi[NK_R32_MESSAGE_MAX];
			if (!NkR32CalculerReperes(doc, reps, pourquoi, NK_R32_MESSAGE_MAX)) {
				return false;
			}
			const int32 i = doc.Find(os);
			if (i < 0) {
				return false;
			}
			const NkR32Frame &r = reps[(uint32)i];
			point = NkR32PointSection(r, doc.os[(uint32)i], s, a, &normal);
			if (radius) {
				// Distance a l'axe DANS LA DIRECTION a : c'est le rayon qu'un point de
				// peau a en (s, a), cercle ou superellipse.
				const NkVec3f v = Moins(point, Plus(r.root, Times(r.axe, s * r.length)));
				*radius = Norme(v);
			}
			return true;
		}

		bool NkR32Projeter(const NkR32Document &doc, const char *os, const NkVec3f &p, float32 &s, float32 &a,
						   float32 &rho) {
			NkVector<NkR32Frame> reps;
			char pourquoi[NK_R32_MESSAGE_MAX];
			if (!NkR32CalculerReperes(doc, reps, pourquoi, NK_R32_MESSAGE_MAX)) {
				return false;
			}
			const int32 i = doc.Find(os);
			if (i < 0) {
				return false;
			}
			const NkR32Frame &r = reps[(uint32)i];
			const NkVec3f v = Moins(p, r.root);
			const float32 le = Scal(v, r.axe);
			s = le / r.length;
			const NkVec3f radial = Moins(v, Times(r.axe, le));
			rho = Norme(radial);
			// Le parametre theta de la superellipse sur ce rayon (invariant par
			// homothetie), puis la fraction de perimetre -- l'inverse exact de
			// NkR32PointSection.
			const NkR32Bone &o = doc.os[(uint32)i];
			float32 A = 0.f;
			float32 B = 0.f;
			const float32 sc = s < 0.f ? 0.f : (s > 1.f ? 1.f : s);
			NkR32Section(o, sc, A, B);
			const float32 X = Scal(radial, r.e1) / (A > 1e-12f ? A : 1e-12f);
			const float32 Y = Scal(radial, r.e2) / (B > 1e-12f ? B : 1e-12f);
			const float32 e = 0.5f * o.exposant;
			const float32 cx = (X < 0.f ? -1.f : 1.f) * std::pow(std::fabs(X), e);
			const float32 cy = (Y < 0.f ? -1.f : 1.f) * std::pow(std::fabs(Y), e);
			a = Tour(ADeTheta(A, B, o.exposant, std::atan2(cy, cx)));
			return true;
		}

		// ========================================
		// C3 — LA PILE
		// ========================================

		bool NkR32Stack::Add(const NkR32Document &doc, const NkR32Operation &op, char *pourquoi, uint32 cap) {
			NkR32Designation d;
			NkR32Cause cause = NkR32Cause::NK_R32Cause_None;
			if (!ReadDesignation(op.target, d, cause, pourquoi, cap)) {
				if (cause != NkR32Cause::NK_R32Cause_Designation_Pas_En_G0) {
					return false;
				}
			}
			NkR32Operation o = op;
			o.epoque = (uint32)doc.lignee.Size();
			o.refVersion = 0u;
			o.refInstantane = V3(0.f, 0.f, 0.f);
			if (cause == NkR32Cause::NK_R32Cause_None && d.genre == NkR32Kind::NK_R32Kind_Address) {
				const int32 i = doc.Find(d.os);
				if (i < 0) {
					Dire(pourquoi, cap, "`%s` : l'os `%s` n'existe pas dans le document", op.target, d.os);
					return false;
				}
				o.refVersion = doc.os[(uint32)i].versionReference;
				o.refInstantane = doc.os[(uint32)i].reference;
			}
			ops.PushBack(o);
			return true;
		}

		void NkR32StackWrite(const NkR32Stack &p, char *out, uint32 cap) {
			if (!out || cap == 0u) {
				return;
			}
			out[0] = 0;
			char line[512];
			char r[8][40];
			for (uint32 i = 0u; i < (uint32)p.ops.Size(); ++i) {
				const NkR32Operation &o = p.ops[i];
				WriteReal(r[0], 40u, o.value);
				WriteReal(r[1], 40u, o.value2);
				WriteReal(r[2], 40u, o.local.x);
				WriteReal(r[3], 40u, o.local.y);
				WriteReal(r[4], 40u, o.local.z);
				WriteReal(r[5], 40u, o.refInstantane.x);
				WriteReal(r[6], 40u, o.refInstantane.y);
				WriteReal(r[7], 40u, o.refInstantane.z);
				std::snprintf(line, sizeof(line),
							  "op auteur=%s verbe=%s valeur=%s valeur2=%s local=%s;%s;%s epoque=%u ref=%u;%s;%s;%s "
							  "groupe=%s cible=%s\n",
							  AuthorName(o.auteur), VerbName(o.verbe), r[0], r[1], r[2], r[3], r[4], o.epoque,
							  o.refVersion, r[5], r[6], r[7], o.group[0] ? o.group : "-", o.target);
				Add(out, cap, line);
			}
		}

		bool NkR32StackRead(const char *text, NkR32Stack &p, char *pourquoi, uint32 cap) {
			p.ops.Clear();
			const char *c = text;
			uint32 numero = 0u;
			while (c && *c) {
				++numero;
				SauterEspaces(c);
				if (*c == '\n') {
					++c;
					continue;
				}
				NkR32Operation o;
				char word[32];
				bool lu = Wait(c, "op") && Wait(c, "auteur=") && ReadName(c, word, 32u);
				if (lu) {
					if (Equal(word, "humain")) {
						o.auteur = NkR32Auteur::NK_R32Auteur_Humain;
					} else if (Equal(word, "auto")) {
						o.auteur = NkR32Auteur::NK_R32Auteur_Auto;
					} else if (Equal(word, "ia")) {
						o.auteur = NkR32Auteur::NK_R32Auteur_Ia;
					} else {
						lu = false;
					}
				}
				lu = lu && Wait(c, "verbe=") && ReadName(c, word, 32u);
				if (lu) {
					if (Equal(word, "extruder")) {
						o.verbe = NkR32Verb::NK_R32Verb_Extrude;
					} else if (Equal(word, "deplacer")) {
						o.verbe = NkR32Verb::NK_R32Verb_Move;
					} else if (Equal(word, "echelle")) {
						o.verbe = NkR32Verb::NK_R32Verb_Scale;
					} else if (Equal(word, "inserer")) {
						o.verbe = NkR32Verb::NK_R32Verb_Insert;
					} else if (Equal(word, "supprimer")) {
						o.verbe = NkR32Verb::NK_R32Verb_Delete;
					} else {
						lu = false;
					}
				}
				lu = lu && Wait(c, "valeur=") && ReadReal(c, o.value);
				lu = lu && Wait(c, "valeur2=") && ReadReal(c, o.value2);
				lu = lu && Wait(c, "local=") && ReadReal(c, o.local.x) && Wait(c, ";") && ReadReal(c, o.local.y) &&
					 Wait(c, ";") && ReadReal(c, o.local.z);
				lu = lu && Wait(c, "epoque=") && ReadInteger(c, o.epoque);
				lu = lu && Wait(c, "ref=") && ReadInteger(c, o.refVersion) && Wait(c, ";") &&
					 ReadReal(c, o.refInstantane.x) && Wait(c, ";") && ReadReal(c, o.refInstantane.y) && Wait(c, ";") &&
					 ReadReal(c, o.refInstantane.z);
				lu = lu && Wait(c, "groupe=");
				if (lu) {
					if (Wait(c, "-")) {
						o.group[0] = 0;
					} else {
						lu = ReadName(c, o.group, NK_R32_NAME_MAX);
					}
				}
				lu = lu && Wait(c, "cible=");
				if (!lu) {
					Dire(pourquoi, cap, "pile, ligne %u : forme non reconnue", numero);
					return false;
				}
				uint32 n = 0u;
				while (*c && *c != '\n' && *c != '\r') {
					if (n + 1u < NK_R32_TARGET_MAX) {
						o.target[n] = *c;
						++n;
					}
					++c;
				}
				while (n > 0u && o.target[n - 1u] == ' ') {
					--n;
				}
				o.target[n] = 0;
				while (*c == '\r' || *c == '\n') {
					++c;
				}
				p.ops.PushBack(o);
			}
			return true;
		}

		// ========================================
		// LE REJEU
		// ========================================

		bool NkR32Rejouer(const NkR32Document &doc, const NkR32Stack &stack, const NkR32Confirmation *confirmations,
						  uint32 nbConfirmations, NkR32State &out, char *pourquoi, uint32 cap) {
			out.origines.Clear();
			out.groups.Clear();
			out.resultats.Clear();
			out.logOnce.Clear();
			if (!NkR32BuildSkin(doc, out.peau, pourquoi, cap)) {
				return false;
			}
			NkVector<NkR32Frame> reps;
			if (!NkR32CalculerReperes(doc, reps, pourquoi, cap)) {
				return false;
			}
			out.maillage = out.peau.maillage;
			for (uint32 f = 0u; f < (uint32)out.peau.adresses.Size(); ++f) {
				NkR32Origin o;
				o.faceBase = f;
				out.origines.PushBack(o);
			}
			const int32 mute = Mutation();
			bool isInterrupted = false;
			// ── LES COLLISIONS SE DETECTENT SUR LES FACES, PAS SUR LES BOITES ──
			// ⚠️ LA PREMIERE VERSION COMPARAIT LES BOITES, et le banc l'a prise en
			//    defaut : apres une fusion, deux retouches ADJACENTES (0,4..0,5 et
			//    0,5..0,6) retombaient, a la resolution de l'os fusionne, sur LA MEME
			//    face -- deplacee deux fois, 0,0765 au lieu de 0,04, et rien ne le
			//    disait. Deux boites qui se touchent ne se recouvrent pas ; deux
			//    retouches qui visent la meme face, si. C'est ce qui compte.
			NkVector<uint32> hasBaseFace; // faces de base visees, a plat
			NkVector<uint32> alreadyOp;	  // l'operation qui visait chacune
			NkVector<uint8> alreadyMerged;
			NkVector<uint32> nameOriginSet; // indice dans originNames
			NkVector<NkR32Boite> originNames;
			for (uint32 k = 0u; k < (uint32)stack.ops.Size(); ++k) {
				const NkR32Operation &op = stack.ops[k];
				NkR32Result res;
				if (isInterrupted) {
					res.statut = NkR32Status::NK_R32Status_Orphan;
					res.cause = NkR32Cause::NK_R32Cause_Rejeu_Interrompu;
					Dire(res.message, NK_R32_MESSAGE_MAX, "la retouche %u n'a pas ete rejouee (rejeu interrompu)", k);
					out.resultats.PushBack(res);
					continue;
				}
				out.maillage.RecomputeNormals();
				NkR32Designation d;
				NkR32Cause cause = NkR32Cause::NK_R32Cause_None;
				char reason[NK_R32_MESSAGE_MAX];
				reason[0] = 0;
				bool isApplicable = ReadDesignation(op.target, d, cause, reason, NK_R32_MESSAGE_MAX);
				if (!isApplicable) {
					res.statut = NkR32Status::NK_R32Status_Orphan;
					res.cause = cause;
					Dire(res.message, NK_R32_MESSAGE_MAX, "la retouche %u : %s", k, reason);
				}
				NkVector<NkR32Boite> boites;
				bool isDeferred = false;
				if (isApplicable) {
					BoitesInitiales(d, boites);
					const bool checkRef = (d.genre == NkR32Kind::NK_R32Kind_Address);
					isApplicable =
						TraverserLignee(doc, op, k, confirmations, nbConfirmations, checkRef, boites, isDeferred, res);
				}
				NkVector<uint32> faces;
				if (isApplicable) {
					NkR32Cause c2 = NkR32Cause::NK_R32Cause_None;
					if (!Solve(out, d, boites, faces, c2)) {
						isApplicable = false;
						res.statut = NkR32Status::NK_R32Status_Orphan;
						res.cause = c2;
						if (c2 == NkR32Cause::NK_R32Cause_Unknown_Group) {
							Dire(res.message, NK_R32_MESSAGE_MAX,
								 "la retouche %u vise le groupe `%s`, qu'aucune operation n'a produit", k, d.group);
						} else {
							Dire(res.message, NK_R32_MESSAGE_MAX,
								 "la retouche %u : `%s` ne designe AUCUNE face sur ce maillage", k, op.target);
						}
					}
				}
				NkVector<uint32> baseVisees;
				if (isApplicable) {
					for (uint32 f = 0u; f < (uint32)faces.Size(); ++f) {
						const NkR32Origin *o = OrigineDe(out, faces[f]);
						if (o && o->role == NkR32Role::NK_R32Role_Base) {
							baseVisees.PushBack(o->faceBase);
						}
					}
				}
				if (isApplicable) {
					if (!Appliquer(out, op, (int32)k, faces, reps, doc, reason, NK_R32_MESSAGE_MAX)) {
						isApplicable = false;
						res.statut = NkR32Status::NK_R32Status_Orphan;
						res.cause = NkR32Cause::NK_R32Cause_Operation_Echouee;
						Dire(res.message, NK_R32_MESSAGE_MAX, "la retouche %u : %s", k, reason);
					}
				}
				if (isApplicable) {
					res.statut = isDeferred ? NkR32Status::NK_R32Status_Postponed : NkR32Status::NK_R32Status_Applied;
					res.cause = NkR32Cause::NK_R32Cause_None;
					res.facesVisees = (uint32)faces.Size();
					Dire(res.message, NK_R32_MESSAGE_MAX, "la retouche %u : %s sur %u faces", k,
						 isDeferred ? "REPORTEE" : "appliquee", res.facesVisees);
					if (res.alertes & NK_R32_ALERTE_REORIENTATION) {
						Add(res.message, NK_R32_MESSAGE_MAX,
							" -- ATTENTION : la reference d'orientation a ete reorientee (versionnee), a verifier");
					}
					if (d.genre == NkR32Kind::NK_R32Kind_Address && !boites.Empty()) {
						bool viaFusion = false;
						for (uint32 b = 0u; b < (uint32)boites.Size(); ++b) {
							viaFusion = viaFusion || boites[b].isViaMerge;
						}
						NkR32Boite name;
						Copy(name.osOrigine, boites[0].osOrigine, NK_R32_NAME_MAX);
						originNames.PushBack(name);
						const uint32 iName = (uint32)originNames.Size() - 1u;
						NkVector<uint32> already; // operations deja signalees pour celle-ci
						for (uint32 q = 0u; q < (uint32)hasBaseFace.Size(); ++q) {
							const bool fusion = viaFusion || alreadyMerged[q] != 0u;
							const bool otherBone = !Equal(originNames[nameOriginSet[q]].osOrigine, name.osOrigine);
							if (!fusion || !otherBone) {
								continue;
							}
							bool commune = false;
							for (uint32 f = 0u; f < (uint32)baseVisees.Size() && !commune; ++f) {
								commune = (baseVisees[f] == hasBaseFace[q]);
							}
							bool alreadySaid = false;
							for (uint32 w = 0u; w < (uint32)already.Size(); ++w) {
								alreadySaid = alreadySaid || already[w] == alreadyOp[q];
							}
							if (!commune || alreadySaid) {
								continue;
							}
							already.PushBack(alreadyOp[q]);
							char note[96];
							res.alertes = (uint8)(res.alertes | NK_R32_ALERTE_COLLISION);
							Dire(note, 96u, " -- COLLISION avec la retouche %u apres fusion", alreadyOp[q]);
							Add(res.message, NK_R32_MESSAGE_MAX, note);
							NkR32Result &other = out.resultats[alreadyOp[q]];
							if (!(other.alertes & NK_R32_ALERTE_COLLISION)) {
								other.alertes = (uint8)(other.alertes | NK_R32_ALERTE_COLLISION);
								Dire(note, 96u, " -- COLLISION avec la retouche %u apres fusion", k);
								Add(other.message, NK_R32_MESSAGE_MAX, note);
							}
						}
						for (uint32 f = 0u; f < (uint32)baseVisees.Size(); ++f) {
							hasBaseFace.PushBack(baseVisees[f]);
							alreadyOp.PushBack(k);
							alreadyMerged.PushBack(viaFusion ? 1u : 0u);
							nameOriginSet.PushBack(iName);
						}
					}
				} else if (mute == 3) {
					isInterrupted = true;
				}
				out.resultats.PushBack(res);
			}
			out.maillage.RecomputeNormals();
			return true;
		}

		// ========================================
		// SELECTION LIBRE -> ADRESSE
		// ========================================

		bool NkR32ConvertirSelection(const NkR32State &state, const uint8 *faceSel, uint32 nbFaces, char *outTarget,
									 uint32 targetCap, char *pourquoi, uint32 cap) {
			if (!faceSel || !outTarget) {
				Dire(pourquoi, cap, "selection absente");
				return false;
			}
			const NkEditMesh &m = state.maillage;
			int32 os = -1;
			float32 s0 = 1.f;
			float32 s1 = 0.f;
			uint32 choisies = 0u;
			// Les intervalles d'arc des faces choisies, EXACTS (bornes des faces).
			// ⚠️ La premiere version les rangeait sur une grille de 4096 : l'adresse
			//    ecrite devenait 0.166748 au lieu de 1/6 -- une adresse approchee,
			//    donc un report approche.
			NkVector<float32> arcStart;
			NkVector<float32> arcEnd;
			for (uint32 f = 0u; f < nbFaces && f < m.FaceCount(); ++f) {
				if (!faceSel[f] || !m.faces[f].alive) {
					continue;
				}
				const NkR32Origin *o = OrigineDe(state, f);
				if (!o || o->role != NkR32Role::NK_R32Role_Base) {
					Dire(pourquoi, cap,
						 "la face %u n'est pas une face d'origine de la peau : la viser par `groupe:` ou `faces:`", f);
					return false;
				}
				const NkR32FaceAddress &address = state.peau.adresses[o->faceBase];
				if (address.lieu != NkR32Place::NK_R32Place_Tube) {
					Dire(pourquoi, cap, "la face %u ferme un bout d'os : G0 ne sait pas l'adresser", f);
					return false;
				}
				if (os >= 0 && (int32)address.os != os) {
					Dire(pourquoi, cap,
						 "la selection couvre plusieurs os : une adresse par os (en faire deux retouches)");
					return false;
				}
				os = (int32)address.os;
				s0 = address.s0 < s0 ? address.s0 : s0;
				s1 = address.s1 > s1 ? address.s1 : s1;
				arcStart.PushBack(address.a0);
				arcEnd.PushBack(address.a1);
				++choisies;
			}
			if (choisies == 0u) {
				Dire(pourquoi, cap, "selection vide");
				return false;
			}
			// L'arc le plus court qui couvre la selection : le complement du plus
			// grand trou entre intervalles (tries par debut, trou circulaire compris).
			const uint32 n = (uint32)arcStart.Size();
			for (uint32 i = 1u; i < n; ++i) {
				for (uint32 j = i; j > 0u && arcStart[j] < arcStart[j - 1u]; --j) {
					const float32 td = arcStart[j];
					const float32 tf = arcEnd[j];
					arcStart[j] = arcStart[j - 1u];
					arcEnd[j] = arcEnd[j - 1u];
					arcStart[j - 1u] = td;
					arcEnd[j - 1u] = tf;
				}
			}
			float32 currentEnd = arcEnd[0];
			float32 bestHole = 0.f;
			float32 a0 = 0.f;
			float32 a1 = 1.f;
			for (uint32 i = 1u; i < n; ++i) {
				const float32 trou = arcStart[i] - currentEnd;
				if (trou > bestHole + NK_R32_EPS_ADDRESS) {
					bestHole = trou;
					a0 = arcStart[i];
					a1 = currentEnd;
				}
				if (arcEnd[i] > currentEnd) {
					currentEnd = arcEnd[i];
				}
			}
			const float32 trouCirculaire = 1.f - currentEnd + arcStart[0];
			if (trouCirculaire > bestHole + NK_R32_EPS_ADDRESS) {
				bestHole = trouCirculaire;
				a0 = arcStart[0];
				a1 = currentEnd;
			}
			if (bestHole <= NK_R32_EPS_ADDRESS) {
				a0 = 0.f;
				a1 = 1.f;
			}
			char e[4][40];
			WriteReal(e[0], 40u, s0);
			WriteReal(e[1], 40u, s1);
			WriteReal(e[2], 40u, a0);
			WriteReal(e[3], 40u, a1);
			Dire(outTarget, targetCap, "adresse:(%s, %s..%s, %s..%s)", state.peau.os[(uint32)os].name, e[0], e[1], e[2],
				 e[3]);
			// LA BOITE DOIT ETRE LA SELECTION, ni plus ni moins : sinon la retouche
			// rejouee viserait AUTRE CHOSE que ce que la main a choisi.
			NkVector<uint32> faces;
			char reason[NK_R32_MESSAGE_MAX];
			if (!NkR32Designer(state, outTarget, faces, reason, NK_R32_MESSAGE_MAX)) {
				Dire(pourquoi, cap, "conversion : %s", reason);
				return false;
			}
			bool identique = ((uint32)faces.Size() == choisies);
			for (uint32 k = 0u; k < (uint32)faces.Size() && identique; ++k) {
				if (faces[k] >= nbFaces || !faceSel[faces[k]]) {
					identique = false;
				}
			}
			if (!identique) {
				Dire(pourquoi, cap,
					 "la selection (%u faces) n'est pas une boite en (s, a) : sa boite en couvre %u. G0 ne la "
					 "convertit pas sans en changer le sens",
					 choisies, (uint32)faces.Size());
				return false;
			}
			return true;
		}

		bool NkR32Designer(const NkR32State &state, const char *target, NkVector<uint32> &faces, char *pourquoi,
						   uint32 cap) {
			NkR32Designation d;
			NkR32Cause cause = NkR32Cause::NK_R32Cause_None;
			if (!ReadDesignation(target, d, cause, pourquoi, cap)) {
				return false;
			}
			NkVector<NkR32Boite> boites;
			BoitesInitiales(d, boites);
			if (!Solve(state, d, boites, faces, cause)) {
				Dire(pourquoi, cap, "`%s` : %s", target, NkR32CauseName(cause));
				return false;
			}
			return true;
		}

		uint64 NkR32Fingerprint(const NkEditMesh &m) {
			NkVector<NkVertex3D> v;
			NkVector<uint32> begin;
			NkVector<uint32> boucles;
			m.ToPolygons(v, begin, boucles);
			uint64 h = 1469598103934665603ull;
			auto blend = [&h](uint32 x) {
				for (uint32 i = 0u; i < 4u; ++i) {
					h ^= (uint64)((x >> (8u * i)) & 0xFFu);
					h *= 1099511628211ull;
				}
			};
			blend((uint32)v.Size());
			for (uint32 i = 0u; i < (uint32)v.Size(); ++i) {
				uint32 b[3];
				std::memcpy(&b[0], &v[i].pos.x, 4u);
				std::memcpy(&b[1], &v[i].pos.y, 4u);
				std::memcpy(&b[2], &v[i].pos.z, 4u);
				blend(b[0]);
				blend(b[1]);
				blend(b[2]);
			}
			blend((uint32)begin.Size());
			for (uint32 i = 0u; i < (uint32)begin.Size(); ++i) {
				blend(begin[i]);
			}
			for (uint32 i = 0u; i < (uint32)boucles.Size(); ++i) {
				blend(boucles[i]);
			}
			return h;
		}

		const char *NkR32StatusName(NkR32Status s) {
			switch (s) {
				case NkR32Status::NK_R32Status_Applied:
					return "appliquee";
				case NkR32Status::NK_R32Status_Postponed:
					return "reportee";
				case NkR32Status::NK_R32Status_Orphan:
					return "orpheline";
				case NkR32Status::NK_R32Status_To_Confirm:
					return "a-confirmer";
			}
			return "?";
		}

		const char *NkR32CauseName(NkR32Cause c) {
			switch (c) {
				case NkR32Cause::NK_R32Cause_None:
					return "aucune";
				case NkR32Cause::NK_R32Cause_OS_Disparu:
					return "os-disparu";
				case NkR32Cause::NK_R32Cause_Renommage_A_Confirmer:
					return "renommage-a-confirmer";
				case NkR32Cause::NK_R32Cause_Renommage_Refuse:
					return "renommage-refuse";
				case NkR32Cause::NK_R32Cause_Reference_Changed_Outside_Version:
					return "reference-changee-hors-version";
				case NkR32Cause::NK_R32Cause_Target_Empty:
					return "cible-vide";
				case NkR32Cause::NK_R32Cause_Unknown_Designation:
					return "designation-inconnue";
				case NkR32Cause::NK_R32Cause_Designation_Pas_En_G0:
					return "designation-pas-en-g0";
				case NkR32Cause::NK_R32Cause_Unknown_Group:
					return "groupe-inconnu";
				case NkR32Cause::NK_R32Cause_Operation_Echouee:
					return "operation-echouee";
				case NkR32Cause::NK_R32Cause_Rejeu_Interrompu:
					return "rejeu-interrompu";
			}
			return "?";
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
