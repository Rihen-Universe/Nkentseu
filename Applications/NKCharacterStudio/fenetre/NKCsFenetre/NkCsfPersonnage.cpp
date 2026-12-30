// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkCsfPersonnage.cpp
 * @brief Le personnage de la fenetre du studio (voir NkCsfPersonnage.h).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCsFenetre/NkCsfPersonnage.h"

#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKFileSystem/NkFile.h"
#include "NKMath/NkFunctions.h"
#include "NKPlatform/NkEnv.h"
#include "NKTime/NkChrono.h"

namespace nkentseu {
	namespace studio {

		namespace {

			bool Egal(const char *a, const char *b) {
				if (!a || !b)
					return false;
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			bool LireTexte(const char *chemin, NkString &out) {
				NkFile f(chemin, NkFileMode::NK_FileMode_Read_Binary);
				if (!f.IsOpen())
					return false;
				out = f.ReadAll();
				f.Close();
				return true;
			}

			void Copier(char *dst, usize cap, const char *src) {
				usize i = 0u;
				for (; src && src[i] && i + 1u < cap; ++i)
					dst[i] = src[i];
				dst[i] = 0;
			}

		} // namespace

		bool NkCsfPersonnage::Ouvrir(const char *fichier, char *pq, uint32 cap) {
			NkString t;
			if (!LireTexte(fichier, t)) {
				NkSnprintf(pq, cap, "%s illisible", fichier);
				return false;
			}
			geometry::NkGeoCharacter p;
			if (!geometry::NkGeoReadNkchar(t.Data(), t.Length(), p, pq, cap))
				return false;
			if (p.source != 'B') {
				NkSnprintf(pq, cap, "%s : source %c ; la fenetre lit la source B (MakeHuman CC0)", fichier, p.source);
				return false;
			}
			NkString td;
			geometry::NkGeoDefinitions d;
			if (!LireTexte(p.definitions, td)) {
				NkSnprintf(pq, cap, "definitions %s illisibles", p.definitions);
				return false;
			}
			if (!geometry::NkGeoReadDefinitions(td.Data(), td.Length(), d, pq, cap))
				return false;
			// chaque valeur doit nommer un parametre (une faute de frappe ne passe pas en silence, comme --visage)
			for (usize i = 0u; i < p.values.Size(); ++i)
				if (geometry::NkGeoParameterIndex(d, p.values[i].id) < 0) {
					NkSnprintf(pq, cap, "parametre inconnu : %s", p.values[i].id);
					return false;
				}
			// la base : NK_CS_DONNEES_MH la remplace (une autre machine), sinon celle du .nkchar
			const char *base = env::GetEnvVar("NK_CS_DONNEES_MH");
			if (!base || !base[0])
				base = p.base;
			if (!Egal(base, mBase)) {
				mDonnees = avatar::NkAvMhDonnees();
				if (!avatar::NkAvMhCharger(base, mDonnees, pq, cap)) {
					mBase[0] = 0;
					return false;
				}
				Copier(mBase, sizeof(mBase), base);
				// les triangles du corps (groupe body), en eventail, indices dans d.corps : une fois par base
				mTri.Clear();
				const NkString corpsNom("body");
				const avatar::NkMhMesh &b = mDonnees.base;
				for (uint32 fa = 0u; fa < b.NbFaces(); ++fa) {
					if (!(b.groups[b.faceGroup[fa]] == corpsNom))
						continue;
					const uint32 c0 = b.faceStart[fa], c1 = b.faceStart[fa + 1u];
					for (uint32 c = c0 + 1u; c + 1u < c1; ++c) {
						const int32 a = mDonnees.versCorps[b.faceVertices[c0]];
						const int32 e = mDonnees.versCorps[b.faceVertices[c]];
						const int32 f = mDonnees.versCorps[b.faceVertices[c + 1u]];
						if (a < 0 || e < 0 || f < 0)
							continue;
						mTri.PushBack((uint32)a);
						mTri.PushBack((uint32)e);
						mTri.PushBack((uint32)f);
					}
				}
			}
			perso = p;
			defs = d;
			valeurs.Clear();
			for (usize i = 0u; i < defs.params.Size(); ++i)
				valeurs.PushBack(geometry::NkGeoValueOf(perso, defs.params[i].id, defs.params[i].defaultValue));
			chemin = NkString(fichier);
			pret = true;
			return Construire(pq, cap);
		}

		bool NkCsfPersonnage::Enregistrer(const char *fichier, char *pq, uint32 cap) {
			if (!pret) {
				NkSnprintf(pq, cap, "rien d'ouvert");
				return false;
			}
			geometry::NkGeoCharacter p = perso;
			p.values.Clear();
			// une valeur egale au defaut ne pilote rien : elle n'est pas ecrite (le fichier reste court et lisible)
			for (usize i = 0u; i < defs.params.Size(); ++i) {
				if (valeurs[i] == defs.params[i].defaultValue)
					continue;
				geometry::NkGeoValue v;
				Copier(v.id, sizeof(v.id), defs.params[i].id);
				v.v = valeurs[i];
				p.values.PushBack(v);
			}
			NkString t;
			geometry::NkGeoWriteNkchar(p, t);
			NkFile f(fichier, NkFileMode::NK_FileMode_Write_Binary);
			if (!f.IsOpen() || f.Write(t.Data(), t.Length()) != t.Length()) {
				NkSnprintf(pq, cap, "%s non ecrit", fichier);
				return false;
			}
			f.Close();
			perso = p;
			chemin = NkString(fichier);
			return true;
		}

		void NkCsfPersonnage::Reinitialiser() {
			for (usize i = 0u; i < defs.params.Size(); ++i)
				valeurs[i] = defs.params[i].defaultValue;
		}

		bool NkCsfPersonnage::Construire(char *pq, uint32 cap) {
			if (!pret) {
				NkSnprintf(pq, cap, "rien d'ouvert");
				return false;
			}
			const float64 t0 = NkChrono::Now().ToMilliseconds();
			// la contre-epreuve : ce curseur est debranche (sa valeur ne pilote rien)
			const char *couper = env::GetEnvVar("NK_CS_FENETRE_COUPER");
			if (couper && !couper[0])
				couper = nullptr;
			NkVector<geometry::NkGeoCommand> cmd;
			ramenees = 0u;
			geometry::NkGeoEvaluate(defs, valeurs.Data(), perso.source, cmd, ramenees, couper);
			// la traduction de --visage (NkCsVisage.cpp) : une macro repart de son neutre, le reste est une cible
			avatar::NkAvMhReglages r;
			const float32 neutre[avatar::kNkAvMhMacros] = {25.f, 0.5f, 0.5f,	  0.5f,		 0.5f,	   0.5f,
														   0.5f, 0.5f, 1.f / 3.f, 1.f / 3.f, 1.f / 3.f};
			for (uint32 k = 0u; k < avatar::kNkAvMhMacros; ++k)
				r.macro[k] = neutre[k];
			r.limite = 4.f;
			for (usize c = 0u; c < cmd.Size(); ++c) {
				bool estMacro = false;
				for (uint32 k = 0u; k < avatar::kNkAvMhMacros; ++k)
					if (Egal(cmd[c].target, avatar::NkAvMhNomMacro(k))) {
						r.macro[k] += cmd[c].v[0];
						estMacro = true;
					}
				if (!estMacro) {
					avatar::NkAvMhModif m;
					Copier(m.nom, sizeof(m.nom), cmd[c].target);
					m.v = cmd[c].v[0];
					r.cibles.PushBack(m);
				}
			}
			NkVector<math::NkVec3f> G;
			bilan = avatar::NkAvMhBilan();
			if (!avatar::NkAvMhConstruire(mDonnees, r, G, bilan, pq, cap))
				return false;
			// le corps en metres, les pieds a y = 0 (la meme regle que --source-mh)
			float64 ymin = 1e30;
			for (usize i = 0u; i < mDonnees.corps.Size(); ++i)
				if ((float64)G[mDonnees.corps[i]].y < ymin)
					ymin = (float64)G[mDonnees.corps[i]].y;
			NkCsfMaillage &M = maillage;
			M.p.Clear();
			for (usize i = 0u; i < mDonnees.corps.Size(); ++i) {
				const math::NkVec3f &q = G[mDonnees.corps[i]];
				M.p.PushBack(math::NkVec3f((float32)(0.1 * (float64)q.x), (float32)(0.1 * ((float64)q.y - ymin)),
										   (float32)(0.1 * (float64)q.z)));
			}
			M.tri = mTri;
			// les normales par sommet (aire ponderee)
			M.n.Clear();
			M.n.Resize(M.p.Size(), math::NkVec3f(0.f, 0.f, 0.f));
			for (usize t = 0u; t + 2u < M.tri.Size(); t += 3u) {
				const math::NkVec3f &a = M.p[M.tri[t]], &b = M.p[M.tri[t + 1u]], &c = M.p[M.tri[t + 2u]];
				const float32 ux = b.x - a.x, uy = b.y - a.y, uz = b.z - a.z;
				const float32 vx = c.x - a.x, vy = c.y - a.y, vz = c.z - a.z;
				const math::NkVec3f f(uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx);
				for (uint32 k = 0u; k < 3u; ++k) {
					math::NkVec3f &n = M.n[M.tri[t + k]];
					n = math::NkVec3f(n.x + f.x, n.y + f.y, n.z + f.z);
				}
			}
			for (usize i = 0u; i < M.n.Size(); ++i) {
				math::NkVec3f &n = M.n[i];
				const float32 l = math::NkSqrt(n.x * n.x + n.y * n.y + n.z * n.z);
				n = l > 1e-12f ? math::NkVec3f(n.x / l, n.y / l, n.z / l) : math::NkVec3f(0.f, 1.f, 0.f);
			}
			M.bmin = M.bmax = M.p.Size() > 0u ? M.p[0] : math::NkVec3f(0.f, 0.f, 0.f);
			for (usize i = 1u; i < M.p.Size(); ++i) {
				const math::NkVec3f &q = M.p[i];
				M.bmin = math::NkVec3f(q.x < M.bmin.x ? q.x : M.bmin.x, q.y < M.bmin.y ? q.y : M.bmin.y,
									   q.z < M.bmin.z ? q.z : M.bmin.z);
				M.bmax = math::NkVec3f(q.x > M.bmax.x ? q.x : M.bmax.x, q.y > M.bmax.y ? q.y : M.bmax.y,
									   q.z > M.bmax.z ? q.z : M.bmax.z);
			}
			// les mesures : la taille, et le volume par les tetraedres (centre de la boite, triangle)
			M.taille = M.bmax.y - M.bmin.y;
			{
				const float32 ox = 0.5f * (M.bmin.x + M.bmax.x), oy = 0.5f * (M.bmin.y + M.bmax.y),
							  oz = 0.5f * (M.bmin.z + M.bmax.z);
				float64 v6 = 0.0;
				for (usize t = 0u; t + 2u < M.tri.Size(); t += 3u) {
					const math::NkVec3f &a = M.p[M.tri[t]], &b = M.p[M.tri[t + 1u]], &c = M.p[M.tri[t + 2u]];
					const float64 ax = a.x - ox, ay = a.y - oy, az = a.z - oz;
					const float64 bx = b.x - ox, by = b.y - oy, bz = b.z - oz;
					const float64 cx = c.x - ox, cy = c.y - oy, cz = c.z - oz;
					v6 += ax * (by * cz - bz * cy) - ay * (bx * cz - bz * cx) + az * (bx * cy - by * cx);
				}
				M.volume = (float32)((v6 < 0.0 ? -v6 : v6) / 6.0);
			}
			M.empreinte = avatar::NkAvMhEmpreinte(M.p);
			++version;
			dureeMs = (float32)(NkChrono::Now().ToMilliseconds() - t0);
			return true;
		}

		bool NkCsfPersonnage::EcrireObj(const char *fichier) const {
			NkFile f(fichier, NkFileMode::NK_FileMode_Write_Binary);
			if (!f.IsOpen())
				return false;
			char l[160];
			int32 k =
				NkSnprintf(l, sizeof(l), "# NKCharacter Studio (fenetre) : %u sommets\n", (uint32)maillage.p.Size());
			f.Write(l, (usize)k);
			for (usize i = 0u; i < maillage.p.Size(); ++i) {
				k = NkSnprintf(l, sizeof(l), "v %.7f %.7f %.7f\n", (float64)maillage.p[i].x, (float64)maillage.p[i].y,
							   (float64)maillage.p[i].z);
				f.Write(l, (usize)k);
			}
			for (usize t = 0u; t + 2u < maillage.tri.Size(); t += 3u) {
				k = NkSnprintf(l, sizeof(l), "f %u %u %u\n", maillage.tri[t] + 1u, maillage.tri[t + 1u] + 1u,
							   maillage.tri[t + 2u] + 1u);
				f.Write(l, (usize)k);
			}
			f.Close();
			return true;
		}

	} // namespace studio
} // namespace nkentseu
