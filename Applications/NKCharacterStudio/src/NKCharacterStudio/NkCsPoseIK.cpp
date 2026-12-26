// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Applications/NKCharacterStudio/src/NKCharacterStudio/NkCsPoseIK.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// Poser le squelette Rihen par des cibles (voir NkCsPoseIK.h). Sans la bibliotheque standard (regle de Rodolf).
// -----------------------------------------------------------------------------
#include "NKCharacterStudio/NkCsPoseIK.h"
#include "NKAnima/Realtime/NkRtHingeIK.h"
#include "NKAnima/Realtime/NkRtMath.h"
#include "NKAnima/Realtime/NkRtRig.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkSortie.h"
#include "NKFileSystem/NkFile.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace studio {

		namespace {
			using namespace anim::rt;

			/// Un mot d'une ligne : [debut, fin).
			struct Mot {
					const char *d = nullptr;
					const char *f = nullptr;
			};

			bool Egal(const Mot &m, const char *s) {
				const char *c = m.d;
				while (c < m.f && *s && *c == *s) {
					++c;
					++s;
				}
				return c == m.f && *s == 0;
			}

			/// Les mots d'une ligne, separes par des espaces ou des tabulations.
			uint32 Couper(const char *l, const char *fin, Mot *mots, uint32 cap) {
				uint32 n = 0u;
				const char *c = l;
				while (c < fin && n < cap) {
					while (c < fin && (*c == ' ' || *c == '\t' || *c == '\r'))
						++c;
					if (c >= fin)
						break;
					mots[n].d = c;
					while (c < fin && *c != ' ' && *c != '\t' && *c != '\r')
						++c;
					mots[n].f = c;
					++n;
				}
				return n;
			}

			/// Un reel ecrit en notation C (signe, chiffres, point, exposant) ; faux si le mot n'en est pas un.
			bool Reel(const Mot &m, float32 &out) {
				const char *c = m.d;
				float64 s = 1.0, v = 0.0;
				if (c < m.f && (*c == '-' || *c == '+')) {
					s = (*c == '-') ? -1.0 : 1.0;
					++c;
				}
				bool chiffre = false;
				while (c < m.f && *c >= '0' && *c <= '9') {
					v = v * 10.0 + (float64)(*c++ - '0');
					chiffre = true;
				}
				if (c < m.f && *c == '.') {
					++c;
					float64 p = 0.1;
					while (c < m.f && *c >= '0' && *c <= '9') {
						v += p * (float64)(*c++ - '0');
						p *= 0.1;
						chiffre = true;
					}
				}
				if (c < m.f && (*c == 'e' || *c == 'E')) {
					++c;
					int32 se = 1, e = 0;
					if (c < m.f && (*c == '-' || *c == '+')) {
						se = (*c == '-') ? -1 : 1;
						++c;
					}
					while (c < m.f && *c >= '0' && *c <= '9')
						e = e * 10 + (int32)(*c++ - '0');
					for (int32 k = 0; k < e; ++k)
						v = (se > 0) ? v * 10.0 : v * 0.1;
				}
				out = (float32)(s * v);
				return chiffre && c == m.f;
			}

			bool Entier(const Mot &m, int32 &out) {
				float32 x = 0.f;
				if (!Reel(m, x))
					return false;
				out = (int32)x;
				return (float32)out == x;
			}

			bool Vec(const Mot *m, NkVec3f &v) {
				return Reel(m[0], v.x) && Reel(m[1], v.y) && Reel(m[2], v.z);
			}

			int32 Indice(const NkVector<NkString> &noms, const Mot &m) {
				for (usize i = 0; i < noms.Size(); ++i)
					if (Egal(m, noms[i].CStr()))
						return (int32)i;
				return -1;
			}

			bool Lire(const char *chemin, NkString &t) {
				NkFile f(chemin, NkFileMode::NK_READ_BINARY);
				if (!f.IsOpen())
					return false;
				t = f.ReadAll();
				f.Close();
				return true;
			}

			/// Tourne l'os `o` (repere monde) autour de sa tete par `q`, rafraichit ses descendants et remet les locaux a jour.
			void Tourner(const NkRtRig &rig, NkVector<NkMat4f> &local, NkVector<NkMat4f> &world, uint32 o, const NkRtQuat &q) {
				RotateAbout(world[o], q, Origin(world[o]));
				rig.RefreshDescendants(o, local.Data(), world.Data());
				rig.WorldToLocal(world.Data(), local.Data());
			}
		} // namespace

		int32 NkCsPoserIK(const char *squelette, const char *cibles, const char *sortie) {
			NkString ts, tc;
			if (!Lire(squelette, ts) || !Lire(cibles, tc)) {
				NkPrintfSortie("[poser-ik] ECHEC : entree illisible (%s, %s)\n", squelette, cibles);
				return 2;
			}
			// 1. le squelette au repos
			NkVector<NkString> noms;
			NkVector<int32> parents;
			NkVector<NkVec3f> tetes;
			Mot mots[24];
			const char *c = ts.CStr();
			const char *fin = c + ts.Length();
			while (c < fin) {
				const char *l = c;
				while (c < fin && *c != '\n')
					++c;
				const uint32 n = Couper(l, c, mots, 24u);
				if (c < fin)
					++c;
				int32 i = 0, p = 0;
				NkVec3f h;
				if (n >= 10u && Egal(mots[0], "os") && Entier(mots[1], i) && Entier(mots[3], p) && Vec(mots + 4, h)) {
					if (i != (int32)noms.Size()) {
						NkPrintfSortie("[poser-ik] ECHEC : os %d hors d'ordre\n", (int)i);
						return 2;
					}
					noms.PushBack(NkString(mots[2].d, (usize)(mots[2].f - mots[2].d)));
					parents.PushBack(p);
					tetes.PushBack(h);
				}
			}
			const uint32 nos = (uint32)noms.Size();
			NkRtRig rig;
			if (nos == 0u || !rig.Build(parents.Data(), nos)) {
				NkPrintfSortie("[poser-ik] ECHEC : squelette refuse (%u os)\n", (unsigned)nos);
				return 2;
			}
			NkVector<NkMat4f> local, world;
			local.Resize(nos);
			world.Resize(nos);
			for (uint32 i = 0; i < nos; ++i) {
				const NkVec3f o = (parents[i] >= 0) ? Sub(tetes[i], tetes[(uint32)parents[i]]) : tetes[i];
				local[i] = MatFrom(QIdentity(), V3(1.f, 1.f, 1.f), o);
			}
			rig.LocalToWorld(local.Data(), world.Data());
			const char *mut = env::GetEnvVar("NK_CS_IK_MUTATION");
			const bool sansIK = mut && mut[0] == '1';
			// 2. les commandes
			NkString rapport;
			char ligne[256];
			uint32 numero = 0u, faites = 0u;
			c = tc.CStr();
			fin = c + tc.Length();
			while (c < fin) {
				const char *l = c;
				while (c < fin && *c != '\n')
					++c;
				const uint32 n = Couper(l, c, mots, 24u);
				if (c < fin)
					++c;
				++numero;
				if (n == 0u || *mots[0].d == '#')
					continue;
				bool ok = false;
				if (Egal(mots[0], "racine") && n >= 4u) {
					NkVec3f x;
					static const char kBassin[] = "bassin";
					const int32 b = Indice(noms, Mot{kBassin, kBassin + sizeof(kBassin) - 1u});
					if (Vec(mots + 1, x) && b >= 0) {
						const NkVec3f d = Sub(x, Origin(world[(uint32)b]));
						SetOrigin(world[0], Add(Origin(world[0]), d));
						rig.RefreshDescendants(0u, local.Data(), world.Data());
						rig.WorldToLocal(world.Data(), local.Data());
						ok = true;
					}
				} else if ((Egal(mots[0], "viser") && n >= 8u) || (Egal(mots[0], "cadre") && n >= 14u)) {
					const int32 o = Indice(noms, mots[1]);
					NkVec3f u, U;
					if (o >= 0 && Vec(mots + 2, u) && Vec(mots + 5, U)) {
						const NkVec3f uc = Normalize(TransformDir(world[(uint32)o], u), V3(0.f, 1.f, 0.f));
						const NkVec3f Un = Normalize(U, uc);
						Tourner(rig, local, world, (uint32)o, QFromTo(uc, Un));
						ok = true;
						NkVec3f v, Vv;
						if (n >= 14u && Vec(mots + 8, v) && Vec(mots + 11, Vv)) {
							// le roulis autour de U : v et V projetes sur le plan normal a U
							const NkVec3f vc = TransformDir(world[(uint32)o], v);
							const NkVec3f a = Normalize(Madd(vc, Un, -Dot(vc, Un)), AnyPerpendicular(Un));
							const NkVec3f bb = Normalize(Madd(Vv, Un, -Dot(Vv, Un)), a);
							// l'angle de a vers bb (0 a pi, par le quaternion de l'un a l'autre), signe par le sens autour de U
							float32 angle = QAngle(QFromTo(a, bb));
							if (Dot(Cross(a, bb), Un) < 0.f)
								angle = -angle;
							Tourner(rig, local, world, (uint32)o, QFromAxisAngle(Un, angle));
						}
					}
				} else if (Egal(mots[0], "chaine") && n >= 10u) {
					const int32 a = Indice(noms, mots[1]), b = Indice(noms, mots[2]), cc = Indice(noms, mots[3]);
					NkVec3f t, p;
					if (a >= 0 && b >= 0 && cc >= 0 && Vec(mots + 4, t) && Vec(mots + 7, p)) {
						if (!sansIK) {
							NkRtSolveTwoBoneHinge(rig, local.Data(), world.Data(), (uint32)a, (uint32)b, (uint32)cc, t, p);
							rig.WorldToLocal(world.Data(), local.Data());
						}
						const float32 reste = Distance(Origin(world[(uint32)cc]), t);
						NkSnprintf(ligne, sizeof(ligne), "chaine %s reste %.6f\n", noms[(uint32)cc].CStr(), (double)reste);
						rapport.Append(ligne);
						ok = true;
					}
				}
				if (!ok) {
					NkPrintfSortie("[poser-ik] ECHEC : commande %u refusee\n", (unsigned)numero);
					return 2;
				}
				++faites;
			}
			// 3. la sortie : le repere monde pose de chaque os
			NkString t;
			for (uint32 i = 0; i < nos; ++i) {
				const NkVec3f o = Origin(world[i]), x = AxisX(world[i]), y = AxisY(world[i]), z = AxisZ(world[i]);
				NkSnprintf(ligne, sizeof(ligne), "os %u %s %.7f %.7f %.7f  %.7f %.7f %.7f  %.7f %.7f %.7f  %.7f %.7f %.7f\n",
						   (unsigned)i, noms[i].CStr(), (double)o.x, (double)o.y, (double)o.z, (double)x.x, (double)x.y,
						   (double)x.z, (double)y.x, (double)y.y, (double)y.z, (double)z.x, (double)z.y, (double)z.z);
				t.Append(ligne);
			}
			t.Append(rapport);
			NkFile fs(sortie, NkFileMode::NK_WRITE_BINARY);
			if (!fs.IsOpen()) {
				NkPrintfSortie("[poser-ik] ECHEC : sortie %s\n", sortie);
				return 2;
			}
			fs.Write(t.Data(), t.Length());
			fs.Close();
			NkPrintfSortie("[poser-ik] %u os, %u commandes%s -> %s\n", (unsigned)nos, (unsigned)faites,
						   sansIK ? " (MUTATION : IK ignoree)" : "", sortie);
			return 0;
		}

	} // namespace studio
} // namespace nkentseu
