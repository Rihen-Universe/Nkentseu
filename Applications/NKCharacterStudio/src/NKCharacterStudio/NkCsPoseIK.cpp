// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkCsPoseIK.cpp
 * @brief Poser le squelette Rihen par des cibles (voir NkCsPoseIK.h). Sans la bibliotheque standard (regle de Rodolf).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCharacterStudio/NkCsPoseIK.h"
#include "NKAnima/Realtime/NkRtHingeIK.h"
#include "NKAnima/Realtime/NkRtMath.h"
#include "NKAnima/Realtime/NkRtRig.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKFileSystem/NkFile.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace studio {

		namespace {
			using namespace anim::rt;

			/// Un mot d'une ligne : [debut, fin).
			struct Word {
					const char *d = nullptr;
					const char *f = nullptr;
			};

			bool Egal(const Word &m, const char *s) {
				const char *c = m.d;
				while (c < m.f && *s && *c == *s) {
					++c;
					++s;
				}
				return c == m.f && *s == 0;
			}

			/// Les mots d'une ligne, separes par des espaces ou des tabulations.
			uint32 Couper(const char *l, const char *end, Word *words, uint32 cap) {
				uint32 n = 0u;
				const char *c = l;
				while (c < end && n < cap) {
					while (c < end && (*c == ' ' || *c == '\t' || *c == '\r'))
						++c;
					if (c >= end)
						break;
					words[n].d = c;
					while (c < end && *c != ' ' && *c != '\t' && *c != '\r')
						++c;
					words[n].f = c;
					++n;
				}
				return n;
			}

			/// Un reel ecrit en notation C (signe, chiffres, point, exposant) ; faux si le mot n'en est pas un.
			bool ParseReal(const Word &m, float32 &out) {
				const char *c = m.d;
				float64 s = 1.0, v = 0.0;
				if (c < m.f && (*c == '-' || *c == '+')) {
					s = (*c == '-') ? -1.0 : 1.0;
					++c;
				}
				bool digit = false;
				while (c < m.f && *c >= '0' && *c <= '9') {
					v = v * 10.0 + (float64)(*c++ - '0');
					digit = true;
				}
				if (c < m.f && *c == '.') {
					++c;
					float64 p = 0.1;
					while (c < m.f && *c >= '0' && *c <= '9') {
						v += p * (float64)(*c++ - '0');
						p *= 0.1;
						digit = true;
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
				return digit && c == m.f;
			}

			bool Integer(const Word &m, int32 &out) {
				float32 x = 0.f;
				if (!ParseReal(m, x))
					return false;
				out = (int32)x;
				return (float32)out == x;
			}

			bool Vec(const Word *m, NkVec3f &v) {
				return ParseReal(m[0], v.x) && ParseReal(m[1], v.y) && ParseReal(m[2], v.z);
			}

			int32 Index(const NkVector<NkString> &names, const Word &m) {
				for (usize i = 0; i < names.Size(); ++i)
					if (Egal(m, names[i].CStr()))
						return (int32)i;
				return -1;
			}

			bool Read(const char *path, NkString &t) {
				NkFile f(path, NkFileMode::NK_FileMode_Read_Binary);
				if (!f.IsOpen())
					return false;
				t = f.ReadAll();
				f.Close();
				return true;
			}

			/// Tourne l'os `o` (repere monde) autour de sa tete par `q`, rafraichit ses descendants et remet les locaux
			/// a jour.
			void Tourner(const NkRtRig &rig, NkVector<NkMat4f> &local, NkVector<NkMat4f> &world, uint32 o,
						 const NkRtQuat &q) {
				RotateAbout(world[o], q, Origin(world[o]));
				rig.RefreshDescendants(o, local.Data(), world.Data());
				rig.WorldToLocal(world.Data(), local.Data());
			}
		} // namespace

		int32 NkCsApplyIK(const char *squelette, const char *targets, const char *output) {
			NkString ts, tc;
			if (!Read(squelette, ts) || !Read(targets, tc)) {
				NkPrintfOutput("[poser-ik] ECHEC : entree illisible (%s, %s)\n", squelette, targets);
				return 2;
			}
			// 1. le squelette au repos
			NkVector<NkString> names;
			NkVector<int32> parents;
			NkVector<NkVec3f> heads;
			Word words[24];
			const char *c = ts.CStr();
			const char *end = c + ts.Length();
			while (c < end) {
				const char *l = c;
				while (c < end && *c != '\n')
					++c;
				const uint32 n = Couper(l, c, words, 24u);
				if (c < end)
					++c;
				int32 i = 0, p = 0;
				NkVec3f h;
				if (n >= 10u && Egal(words[0], "os") && Integer(words[1], i) && Integer(words[3], p) &&
					Vec(words + 4, h)) {
					if (i != (int32)names.Size()) {
						NkPrintfOutput("[poser-ik] ECHEC : os %d hors d'ordre\n", (int)i);
						return 2;
					}
					names.PushBack(NkString(words[2].d, (usize)(words[2].f - words[2].d)));
					parents.PushBack(p);
					heads.PushBack(h);
				}
			}
			const uint32 nos = (uint32)names.Size();
			NkRtRig rig;
			if (nos == 0u || !rig.Build(parents.Data(), nos)) {
				NkPrintfOutput("[poser-ik] ECHEC : squelette refuse (%u os)\n", (unsigned)nos);
				return 2;
			}
			NkVector<NkMat4f> local, world;
			local.Resize(nos);
			world.Resize(nos);
			for (uint32 i = 0; i < nos; ++i) {
				const NkVec3f o = (parents[i] >= 0) ? Sub(heads[i], heads[(uint32)parents[i]]) : heads[i];
				local[i] = MatFrom(QIdentity(), V3(1.f, 1.f, 1.f), o);
			}
			rig.LocalToWorld(local.Data(), world.Data());
			const char *mut = env::GetEnvVar("NK_CS_IK_MUTATION");
			const bool noIK = mut && mut[0] == '1';
			// 2. les commandes
			NkString report;
			char line[256];
			uint32 number = 0u, faites = 0u;
			c = tc.CStr();
			end = c + tc.Length();
			while (c < end) {
				const char *l = c;
				while (c < end && *c != '\n')
					++c;
				const uint32 n = Couper(l, c, words, 24u);
				if (c < end)
					++c;
				++number;
				if (n == 0u || *words[0].d == '#')
					continue;
				bool ok = false;
				if (Egal(words[0], "racine") && n >= 4u) {
					NkVec3f x;
					static const char kBassin[] = "bassin";
					const int32 b = Index(names, Word{kBassin, kBassin + sizeof(kBassin) - 1u});
					if (Vec(words + 1, x) && b >= 0) {
						const NkVec3f d = Sub(x, Origin(world[(uint32)b]));
						SetOrigin(world[0], Add(Origin(world[0]), d));
						rig.RefreshDescendants(0u, local.Data(), world.Data());
						rig.WorldToLocal(world.Data(), local.Data());
						ok = true;
					}
				} else if ((Egal(words[0], "viser") && n >= 8u) || (Egal(words[0], "cadre") && n >= 14u)) {
					const int32 o = Index(names, words[1]);
					NkVec3f u, U;
					if (o >= 0 && Vec(words + 2, u) && Vec(words + 5, U)) {
						const NkVec3f uc = Normalize(TransformDir(world[(uint32)o], u), V3(0.f, 1.f, 0.f));
						const NkVec3f Un = Normalize(U, uc);
						Tourner(rig, local, world, (uint32)o, QFromTo(uc, Un));
						ok = true;
						NkVec3f v, Vv;
						if (n >= 14u && Vec(words + 8, v) && Vec(words + 11, Vv)) {
							// le roulis autour de U : v et V projetes sur le plan normal a U
							const NkVec3f vc = TransformDir(world[(uint32)o], v);
							const NkVec3f a = Normalize(Madd(vc, Un, -Dot(vc, Un)), AnyPerpendicular(Un));
							const NkVec3f bb = Normalize(Madd(Vv, Un, -Dot(Vv, Un)), a);
							// l'angle de a vers bb (0 a pi, par le quaternion de l'un a l'autre), signe par le sens
							// autour de U
							float32 angle = QAngle(QFromTo(a, bb));
							if (Dot(Cross(a, bb), Un) < 0.f)
								angle = -angle;
							Tourner(rig, local, world, (uint32)o, QFromAxisAngle(Un, angle));
						}
					}
				} else if (Egal(words[0], "chaine") && n >= 10u) {
					const int32 a = Index(names, words[1]), b = Index(names, words[2]), cc = Index(names, words[3]);
					NkVec3f t, p;
					if (a >= 0 && b >= 0 && cc >= 0 && Vec(words + 4, t) && Vec(words + 7, p)) {
						if (!noIK) {
							NkRtSolveTwoBoneHinge(rig, local.Data(), world.Data(), (uint32)a, (uint32)b, (uint32)cc, t,
												  p);
							rig.WorldToLocal(world.Data(), local.Data());
						}
						const float32 rest = Distance(Origin(world[(uint32)cc]), t);
						NkSnprintf(line, sizeof(line), "chaine %s reste %.6f\n", names[(uint32)cc].CStr(),
								   (double)rest);
						report.Append(line);
						ok = true;
					}
				}
				if (!ok) {
					NkPrintfOutput("[poser-ik] ECHEC : commande %u refusee\n", (unsigned)number);
					return 2;
				}
				++faites;
			}
			// 3. la sortie : le repere monde pose de chaque os
			NkString t;
			for (uint32 i = 0; i < nos; ++i) {
				const NkVec3f o = Origin(world[i]), x = AxisX(world[i]), y = AxisY(world[i]), z = AxisZ(world[i]);
				NkSnprintf(line, sizeof(line),
						   "os %u %s %.7f %.7f %.7f  %.7f %.7f %.7f  %.7f %.7f %.7f  %.7f %.7f %.7f\n", (unsigned)i,
						   names[i].CStr(), (double)o.x, (double)o.y, (double)o.z, (double)x.x, (double)x.y,
						   (double)x.z, (double)y.x, (double)y.y, (double)y.z, (double)z.x, (double)z.y, (double)z.z);
				t.Append(line);
			}
			t.Append(report);
			NkFile fs(output, NkFileMode::NK_FileMode_Write_Binary);
			if (!fs.IsOpen()) {
				NkPrintfOutput("[poser-ik] ECHEC : sortie %s\n", output);
				return 2;
			}
			fs.Write(t.Data(), t.Length());
			fs.Close();
			NkPrintfOutput("[poser-ik] %u os, %u commandes%s -> %s\n", (unsigned)nos, (unsigned)faites,
						   noIK ? " (MUTATION : IK ignoree)" : "", output);
			return 0;
		}

	} // namespace studio
} // namespace nkentseu
