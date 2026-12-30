// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkCsYeux.cpp
 * @brief Les yeux et les paupieres bougent ensemble (voir NkCsYeux.h).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCharacterStudio/NkCsYeux.h"

#include "NKAvatar/NkAvatarZonesParam.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKFileSystem/NkFile.h"
#include "NKGeometry/NkGeoText.h"
#include "NKMath/NkFunctions.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace studio {

		namespace {

			/// L'anneau des paupieres (m) : la peau a moins de kAnneau d'un sommet du globe prend tout son mouvement ;
			/// de kAnneau a kRampe, une rampe douce ; au-dela, le deplacement de A reste entier.
			constexpr float32 kAnneau = 0.004f;
			constexpr float32 kRampe = 0.012f;

			bool LireTexte(const char *chemin, NkString &out) {
				NkFile f(chemin, NkFileMode::NK_FileMode_Read_Binary);
				if (!f.IsOpen())
					return false;
				out = f.ReadAll();
				f.Close();
				return true;
			}

			bool EcrireTexte(const char *chemin, const NkString &t) {
				NkFile f(chemin, NkFileMode::NK_FileMode_Write_Binary);
				if (!f.IsOpen())
					return false;
				f.Write(t.Data(), t.Length());
				f.Close();
				return true;
			}

			/// Les lignes `v` d'un OBJ, dans l'ordre. Faux si une ligne `v` est illisible.
			bool LirePositions(const NkString &t, NkVector<math::NkVec3f> &P) {
				geometry::text::NkLines L(t.Data(), t.Length());
				char j[geometry::text::kTokens][geometry::text::kTokenSize];
				uint32 nj = 0u;
				while (L.Next(j, nj)) {
					if (nj == 0u || nj > geometry::text::kTokens || !geometry::text::Equal(j[0], "v"))
						continue;
					float64 x = 0.0, y = 0.0, z = 0.0;
					if (nj < 4u || !geometry::text::Real(j[1], x) || !geometry::text::Real(j[2], y) ||
						!geometry::text::Real(j[3], z))
						return false;
					P.PushBack(math::NkVec3f((float32)x, (float32)y, (float32)z));
				}
				return true;
			}

			/// Le texte `t` avec ses lignes `v` remplacees, dans l'ordre, par `P` (les autres lignes restent telles
			/// quelles : uv, faces, groupes, commentaires).
			NkString RemplacerPositions(const NkString &t, const NkVector<math::NkVec3f> &P) {
				NkString o;
				const char *d = t.Data();
				const usize n = t.Length();
				usize a = 0u, k = 0u;
				char l[128];
				while (a < n) {
					usize b = a;
					while (b < n && d[b] != '\n')
						++b;
					const usize fin = b < n ? b + 1u : b;
					if (b - a >= 2u && d[a] == 'v' && (d[a + 1u] == ' ' || d[a + 1u] == '\t') && k < P.Size()) {
						const int32 w = NkSnprintf(l, sizeof(l), "v %.7f %.7f %.7f\n", (double)P[k].x, (double)P[k].y,
												   (double)P[k].z);
						o.Append(l, (usize)w);
						++k;
					} else {
						o.Append(d + a, fin - a);
					}
					a = fin;
				}
				return o;
			}

			float32 Distance2(const math::NkVec3f &a, const math::NkVec3f &b) {
				const float32 x = a.x - b.x, y = a.y - b.y, z = a.z - b.z;
				return x * x + y * y + z * z;
			}

		} // namespace

		int32 NkCsYeuxSuivent(const char *base, const char *sortie) {
			NkString chy(base);
			chy.Append(".yeux.obj");
			NkString ty;
			if (!LireTexte(chy.CStr(), ty))
				return 0; // la base n'a pas d'yeux : rien a faire
			NkString cho(sortie);
			cho.Append(".yeux.obj");
			const char *libres = env::GetEnvVar("NK_CS_YEUX_LIBRES");
			if (libres && libres[0] == '1') {
				NkPrintfOutput("[yeux] CONTRE-EPREUVE (NK_CS_YEUX_LIBRES) : les yeux de la base copies tels quels\n");
				return EcrireTexte(cho.CStr(), ty) ? 0 : 2;
			}
			NkVector<math::NkVec3f> E;
			if (!LirePositions(ty, E) || E.Size() == 0u) {
				NkPrintfOutput("[yeux] ECHEC : %s : sommets illisibles\n", chy.CStr());
				return 2;
			}
			avatar::NkAvZpMesh m;
			char pq[256] = {0};
			if (!avatar::NkAvZpLoad(base, m, pq, sizeof(pq))) {
				NkPrintfOutput("[yeux] ECHEC : base %s : %s\n", base, pq);
				return 2;
			}
			NkString ts;
			NkVector<math::NkVec3f> P;
			if (!LireTexte(sortie, ts) || !LirePositions(ts, P) || P.Size() != m.restPose.Size()) {
				NkPrintfOutput("[yeux] ECHEC : %s : %u points, la base en a %u\n", sortie, (unsigned)P.Size(),
							   (unsigned)m.restPose.Size());
				return 2;
			}
			m.pos = P;
			const usize np = m.restPose.Size();
			uint32 ramenes = 0u;
			for (int32 cote = 1; cote >= -1; cote -= 2) {
				// la boite du globe de ce cote, elargie de la rampe
				math::NkVec3f bmin(1e9f, 1e9f, 1e9f), bmax(-1e9f, -1e9f, -1e9f);
				uint32 ne = 0u;
				for (usize e = 0; e < E.Size(); ++e) {
					if ((float32)cote * E[e].x <= 0.f)
						continue;
					bmin.x = E[e].x < bmin.x ? E[e].x : bmin.x;
					bmin.y = E[e].y < bmin.y ? E[e].y : bmin.y;
					bmin.z = E[e].z < bmin.z ? E[e].z : bmin.z;
					bmax.x = E[e].x > bmax.x ? E[e].x : bmax.x;
					bmax.y = E[e].y > bmax.y ? E[e].y : bmax.y;
					bmax.z = E[e].z > bmax.z ? E[e].z : bmax.z;
					++ne;
				}
				if (ne == 0u)
					continue;
				// la distance (au repos) de chaque point proche au globe ; le deplacement moyen de l'anneau
				NkVector<float32> dist;
				for (usize i = 0; i < np; ++i) {
					const math::NkVec3f &p = m.restPose[i];
					float32 d2 = kRampe * kRampe;
					if (p.x >= bmin.x - kRampe && p.x <= bmax.x + kRampe && p.y >= bmin.y - kRampe &&
						p.y <= bmax.y + kRampe && p.z >= bmin.z - kRampe && p.z <= bmax.z + kRampe)
						for (usize e = 0; e < E.Size(); ++e)
							if ((float32)cote * E[e].x > 0.f) {
								const float32 q = Distance2(p, E[e]);
								d2 = q < d2 ? q : d2;
							}
					dist.PushBack((float32)math::NkSqrt((float64)d2));
				}
				float64 t[3] = {0.0, 0.0, 0.0};
				uint32 na = 0u;
				for (usize i = 0; i < np; ++i)
					if (dist[i] <= kAnneau) {
						t[0] += (float64)(m.pos[i].x - m.restPose[i].x);
						t[1] += (float64)(m.pos[i].y - m.restPose[i].y);
						t[2] += (float64)(m.pos[i].z - m.restPose[i].z);
						++na;
					}
				if (na == 0u)
					continue;
				const math::NkVec3f T((float32)(t[0] / na), (float32)(t[1] / na), (float32)(t[2] / na));
				// les paupieres suivent le globe : la peau proche prend le mouvement T
				for (usize i = 0; i < np; ++i) {
					if (dist[i] >= kRampe)
						continue;
					float32 a = 1.f;
					if (dist[i] > kAnneau) {
						const float32 s = (kRampe - dist[i]) / (kRampe - kAnneau);
						a = s * s * (3.f - 2.f * s);
					}
					const math::NkVec3f &r = m.restPose[i];
					math::NkVec3f &p = m.pos[i];
					p.x = r.x + a * T.x + (1.f - a) * (p.x - r.x);
					p.y = r.y + a * T.y + (1.f - a) * (p.y - r.y);
					p.z = r.z + a * T.z + (1.f - a) * (p.z - r.z);
					++ramenes;
				}
				// le globe suit la paupiere
				for (usize e = 0; e < E.Size(); ++e)
					if ((float32)cote * E[e].x > 0.f) {
						E[e].x += T.x;
						E[e].y += T.y;
						E[e].z += T.z;
					}
				NkPrintfOutput("[yeux] cote %s : anneau %u points, globe deplace de (%.3f, %.3f, %.3f) mm\n",
							   cote > 0 ? "x>0" : "x<0", (unsigned)na, (double)(1000.f * T.x), (double)(1000.f * T.y),
							   (double)(1000.f * T.z));
			}
			if (!avatar::NkAvZpWriteObj(m, sortie) || !EcrireTexte(cho.CStr(), RemplacerPositions(ty, E))) {
				NkPrintfOutput("[yeux] ECHEC : %s ou %s non ecrit\n", sortie, cho.CStr());
				return 2;
			}
			NkPrintfOutput("[yeux] %u points de peau ramenes vers le mouvement du globe ; %s ecrit\n",
						   (unsigned)ramenes, cho.CStr());
			return 0;
		}

	} // namespace studio
} // namespace nkentseu
