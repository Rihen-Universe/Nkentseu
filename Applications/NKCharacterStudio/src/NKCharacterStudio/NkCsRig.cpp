// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkCsRig.cpp
 * @brief Le rig de chaque identite (06/12/2026) : voir NkCsRig.h. Sans la bibliotheque standard (regle de Rodolf).
 *        Le meme calcul que rig_proto.lisser_metrique (Tests/agents_14-10/nkcharacter_visage), qui l'a choisi.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCharacterStudio/NkCsRig.h"

#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace studio {

		void NkCsLisserPoids(const avatar::NkMhWeight &entree, const NkVector<math::NkVec3f> &sommets,
							 const NkVector<uint32> &triangles, uint32 tours, float64 alpha, float64 pente,
							 avatar::NkMhWeight &sortie) {
			const uint32 nv = (uint32)sommets.Size();
			const uint32 nos = entree.start.Size() > 0u ? (uint32)entree.start.Size() - 1u : 0u;
			// les voisins de chaque sommet (aretes des triangles, chaque arete une fois)
			NkVector<uint32> debut;
			debut.Resize(nv + 1u);
			for (uint32 i = 0; i <= nv; ++i)
				debut[i] = 0u;
			const uint32 nt = (uint32)triangles.Size() / 3u;
			for (uint32 t = 0; t < nt; ++t)
				for (uint32 k = 0; k < 3u; ++k) {
					const uint32 u = triangles[3u * t + k];
					if (u < nv)
						debut[u + 1u] += 2u;
				}
			for (uint32 i = 0; i < nv; ++i)
				debut[i + 1u] += debut[i];
			NkVector<uint32> plein;
			plein.Resize(debut[nv]);
			NkVector<uint32> rempli;
			rempli.Resize(nv);
			for (uint32 i = 0; i < nv; ++i)
				rempli[i] = 0u;
			for (uint32 t = 0; t < nt; ++t)
				for (uint32 k = 0; k < 3u; ++k) {
					const uint32 u = triangles[3u * t + k];
					const uint32 a = triangles[3u * t + (k + 1u) % 3u];
					const uint32 b = triangles[3u * t + (k + 2u) % 3u];
					if (u >= nv || a >= nv || b >= nv)
						continue;
					plein[debut[u] + rempli[u]++] = a;
					plein[debut[u] + rempli[u]++] = b;
				}
			// tri par insertion de chaque liste (degre petit), doublons ecartes ; coefficients 1/l^2 normalises
			NkVector<uint32> vd;
			vd.Resize(nv + 1u);
			NkVector<uint32> vois;
			NkVector<float64> coef;
			NkVector<float64> longueur;
			vd[0] = 0u;
			for (uint32 v = 0; v < nv; ++v) {
				uint32 *l = plein.Data() + debut[v];
				const uint32 n = rempli[v];
				for (uint32 i = 1; i < n; ++i) {
					const uint32 x = l[i];
					uint32 j = i;
					while (j > 0u && l[j - 1u] > x) {
						l[j] = l[j - 1u];
						--j;
					}
					l[j] = x;
				}
				float64 somme = 0.0;
				const uint32 d0 = (uint32)vois.Size();
				for (uint32 i = 0; i < n; ++i) {
					if (i > 0u && l[i] == l[i - 1u])
						continue;
					const float64 dx = (float64)sommets[l[i]].x - (float64)sommets[v].x;
					const float64 dy = (float64)sommets[l[i]].y - (float64)sommets[v].y;
					const float64 dz = (float64)sommets[l[i]].z - (float64)sommets[v].z;
					const float64 l2 = dx * dx + dy * dy + dz * dz;
					const float64 c = l2 > 1e-20 ? 1.0 / l2 : 1e20;
					vois.PushBack(l[i]);
					coef.PushBack(c);
					longueur.PushBack(math::NkSqrt(l2));
					somme += c;
				}
				for (uint32 i = d0; i < (uint32)vois.Size(); ++i)
					coef[i] = alpha * coef[i] / somme;
				vd[v + 1u] = (uint32)vois.Size();
			}
			// la somme des poids de chaque sommet (les poids sont normalises avant le lissage, comme le validateur)
			NkVector<float64> total;
			total.Resize(nv);
			for (uint32 i = 0; i < nv; ++i)
				total[i] = 0.0;
			for (uint32 b = 0; b < nos; ++b)
				for (uint32 k = entree.start[b]; k < entree.start[b + 1u]; ++k)
					if (entree.vertices[k] < nv)
						total[entree.vertices[k]] += (float64)entree.weight[k];
#if 0
			// v1 (06/12, 18 h 20) : os par os, TOUS les sommets lisses. MESURE sur les formes d'entrainement : l'etirement
			// tombe (e02 hanche 12,4 -> 1,7 a 32 tours) mais les retournees du genou et du coude MONTENT (e03 genou 25 ->
			// 45) et la part change de 0,2 a 0,4 a plus de 12 cm de l'articulation (e02) : RG2 et RG3 echoueraient. Gardee
			// pour la trace ; la v2 ci-dessous avec pente <= 0 fait le meme calcul.
			NkVector<float64> A, B;
			A.Resize(nv);
			B.Resize(nv);
			sortie.start.Clear();
			sortie.vertices.Clear();
			sortie.weight.Clear();
			sortie.start.PushBack(0u);
			for (uint32 b = 0; b < nos; ++b) {
				for (uint32 i = 0; i < nv; ++i)
					A[i] = 0.0;
				for (uint32 k = entree.start[b]; k < entree.start[b + 1u]; ++k) {
					const uint32 v = entree.vertices[k];
					if (v < nv && total[v] > 0.0)
						A[v] += (float64)entree.weight[k] / total[v];
				}
				float64 *a = A.Data();
				float64 *c = B.Data();
				if (entree.start[b + 1u] > entree.start[b]) {
					for (uint32 t = 0; t < tours; ++t) {
						for (uint32 v = 0; v < nv; ++v) {
							// un sommet sans voisin ou sans poids garde les siens (comme le prototype)
							if (vd[v + 1u] == vd[v] || total[v] <= 0.0) {
								c[v] = a[v];
								continue;
							}
							float64 s = (1.0 - alpha) * a[v];
							for (uint32 k = vd[v]; k < vd[v + 1u]; ++k)
								s += coef[k] * a[vois[k]];
							c[v] = s;
						}
						float64 *x = a;
						a = c;
						c = x;
					}
				}
				for (uint32 v = 0; v < nv; ++v)
					if (a[v] > 1e-6) {
						sortie.vertices.PushBack(v);
						sortie.weight.PushBack((float32)a[v]);
					}
				sortie.start.PushBack((uint32)sortie.vertices.Size());
			}
#endif
			// v2 : tous les os ensemble (la partition de l'unite reste exacte), un sommet n'est lisse que si l'une de
			// ses aretes porte une pente de poids > `pente` (par unite de `sommets`) ; pente <= 0 : partout (= la v1)
			uint32 nb = nos;
			NkVector<float64> F, H;
			F.Resize((usize)nb * nv);
			H.Resize((usize)nb * nv);
			for (usize i = 0; i < F.Size(); ++i)
				F[i] = 0.0;
			for (uint32 b = 0; b < nb; ++b)
				for (uint32 k = entree.start[b]; k < entree.start[b + 1u]; ++k) {
					const uint32 v = entree.vertices[k];
					if (v < nv && total[v] > 0.0)
						F[(usize)b * nv + v] += (float64)entree.weight[k] / total[v];
				}
			NkVector<uint8> actif;
			actif.Resize(nv);
			float64 *a = F.Data();
			float64 *c = H.Data();
			for (uint32 t = 0; t < tours; ++t) {
				for (uint32 v = 0; v < nv; ++v) {
					actif[v] = (vd[v + 1u] > vd[v] && total[v] > 0.0) ? (pente <= 0.0 ? 1u : 0u) : 0u;
					if (pente <= 0.0 || vd[v + 1u] == vd[v] || total[v] <= 0.0)
						continue;
					for (uint32 k = vd[v]; k < vd[v + 1u] && !actif[v]; ++k) {
						const float64 lim = pente * longueur[k];
						for (uint32 b = 0; b < nb; ++b) {
							const float64 d = a[(usize)b * nv + v] - a[(usize)b * nv + vois[k]];
							if (d > lim || -d > lim) {
								actif[v] = 1u;
								break;
							}
						}
					}
				}
				for (uint32 b = 0; b < nb; ++b) {
					const float64 *ab = a + (usize)b * nv;
					float64 *cb = c + (usize)b * nv;
					for (uint32 v = 0; v < nv; ++v) {
						if (!actif[v]) {
							cb[v] = ab[v];
							continue;
						}
						float64 s = (1.0 - alpha) * ab[v];
						for (uint32 k = vd[v]; k < vd[v + 1u]; ++k)
							s += coef[k] * ab[vois[k]];
						cb[v] = s;
					}
				}
				float64 *x = a;
				a = c;
				c = x;
			}
			sortie.start.Clear();
			sortie.vertices.Clear();
			sortie.weight.Clear();
			sortie.start.PushBack(0u);
			for (uint32 b = 0; b < nb; ++b) {
				for (uint32 v = 0; v < nv; ++v)
					if (a[(usize)b * nv + v] > 1e-6) {
						sortie.vertices.PushBack(v);
						sortie.weight.PushBack((float32)a[(usize)b * nv + v]);
					}
				sortie.start.PushBack((uint32)sortie.vertices.Size());
			}
		}

	} // namespace studio
} // namespace nkentseu
