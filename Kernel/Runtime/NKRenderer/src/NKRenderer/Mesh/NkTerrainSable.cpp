// =============================================================================
// NkTerrainSand.cpp — NKRenderer / Mesh
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
#include "NkTerrainSable.h"

#include <math.h>

namespace nkentseu {
	namespace renderer {

		const char *NkSandStatusName(NkSandStatus s) {
			switch (s) {
				case NkSandStatus::NK_SandStatus_OK:
					return "NK_OK";
				case NkSandStatus::NK_SandStatus_Invalid_Field:
					return "NK_CHAMP_INVALIDE";
				case NkSandStatus::NK_SandStatus_Incompatible_Dimensions:
					return "NK_DIMENSIONS_INCOMPATIBLES";
				case NkSandStatus::NK_SandStatus_Parameter_Out_Of_Range:
					return "NK_PARAMETRE_HORS_DOMAINE";
			}
			return "?";
		}

		// ─────────────────────────────────────────────────────────────────────
		//  LOIS
		// ─────────────────────────────────────────────────────────────────────

		float32 NkSableDeniveleMax(const NkTerrainSandParams &p, float32 pas) {
			if (pas <= 0.f)
				return 0.f;
			// 🔴 LE GARDE DE 90°, ET SA RAISON EST DANS L'EN-TÊTE.
			// `tanf` près de π/2 rend un nombre fini énorme dont le SIGNE n'est pas
			// garanti (π/2 n'est pas représentable en float32). Un dhMax négatif
			// inverserait le négatif de (s3) : le tas s'effondrerait complètement
			// là où l'on exige qu'il ne bouge pas. On coupe AVANT tanf.
			if (p.angleReposDeg >= 89.9f)
				return 3.402823466e+38f; // ~FLT_MAX : aucune paire ne sera jamais excédentaire
			if (p.angleReposDeg <= 0.f)
				return 0.f; // tout dénivelé est excédentaire : le tas s'aplatit totalement
			const float32 rad = p.angleReposDeg * 3.14159265358979323846f / 180.f;
			return pas * tanf(rad);
		}

		float32 NkSablePenteGarantieDeg(const NkTerrainSandParams &p, float32 pas) {
			if (pas <= 0.f)
				return 0.f;
			const float32 dhMax = NkSableDeniveleMax(p, pas);
			float32 tol = p.toleranceExcesRelative;
			if (tol < 0.f)
				tol = 0.f;
			const float32 dhArret = dhMax * (1.f + tol);
			// Le cas 90° rend ~FLT_MAX : atan sature à 90°, ce qui est exactement
			// ce que la garantie vaut alors — aucune pente n'est interdite.
			return atanf(dhArret / pas) * 180.f / 3.14159265358979323846f;
		}

		// ─────────────────────────────────────────────────────────────────────
		//  INITIALISATION
		// ─────────────────────────────────────────────────────────────────────

		static void SableAllouer(NkTerrainSand &c, uint32 N, uint32 M) {
			const uint32 n = N * M;
			c.N = N;
			c.M = M;
			c.base.Resize(n);
			c.depot.Resize(n);
			c.combine.Resize(n);
			c.deformabilite.Resize(n);
		}

		NkSandStatus NkSandInitFromLevels(const float32 *levels, uint32 N, uint32 M,
											   const NkTerrainParams &p, NkTerrainSand &out) {
			if (levels == nullptr || N < 2u || M < 2u)
				return NkSandStatus::NK_SandStatus_Invalid_Field;
			if (p.pasX <= 0.f || p.pasZ <= 0.f)
				return NkSandStatus::NK_SandStatus_Parameter_Out_Of_Range;

			SableAllouer(out, N, M);
			out.pasX = p.pasX;
			out.pasZ = p.pasZ;
			// MÊME origine que `NkTerrainFromLevels` (NkTerrainHeightMap.cpp:90-92).
			// Recopiée et non devinée : deux conventions d'origine feraient poser
			// l'ornière à côté de la roue, sans qu'aucun nombre ne le dise.
			out.x0 = p.centre ? -0.5f * (float32)(N - 1u) * p.pasX : 0.f;
			out.z0 = p.centre ? -0.5f * (float32)(M - 1u) * p.pasZ : 0.f;

			const uint32 n = N * M;
			for (uint32 k = 0; k < n; ++k) {
				out.base[k] = NkTerrainHeightFromLevel(p, levels[k]);
				out.depot[k] = 0.f;
				out.combine[k] = out.base[k]; // chemin zéro : recopie, pas addition
				out.deformabilite[k] = 1.f;
			}
			return NkSandStatus::NK_SandStatus_OK;
		}

		NkSandStatus NkSableAdopterBaseDuMaillage(const NkEditMesh &mesh, NkTerrainSand &field) {
			if (!field.Valid())
				return NkSandStatus::NK_SandStatus_Invalid_Field;
			const uint32 n = field.Size();
			if ((uint32)mesh.verts.Size() != n)
				return NkSandStatus::NK_SandStatus_Incompatible_Dimensions;
			for (uint32 k = 0; k < n; ++k) {
				// RECOPIE, pas recalcul : c'est tout l'objet de cette porte.
				field.base[k] = mesh.verts[k].pos.y;
				field.combine[k] = NkSandCombinedHeight(field.base[k], field.depot[k]);
			}
			return NkSandStatus::NK_SandStatus_OK;
		}

		NkSandStatus NkSandDeformabilityFromWeights(const NkTerrainWeights *weights, uint32 weightCount,
													  NkTerrainSand &field) {
			if (!field.Valid())
				return NkSandStatus::NK_SandStatus_Invalid_Field;
			if (weights == nullptr || weightCount != field.Size())
				return NkSandStatus::NK_SandStatus_Incompatible_Dimensions;
			for (uint32 k = 0; k < weightCount; ++k) {
				// NK_TerrainCouche_Roche vaut 2, pas 0 — voir la correction écrite dans
				// l'en-tête. Une roche PURE (w = 1) donne exactement 0.f.
				float32 d = 1.f - weights[k].w[NK_TerrainLayer_Rock];
				if (d < 0.f)
					d = 0.f;
				if (d > 1.f)
					d = 1.f;
				field.deformabilite[k] = d;
			}
			return NkSandStatus::NK_SandStatus_OK;
		}

		NkSandStatus NkSableDeformabiliteUniforme(NkTerrainSand &field, float32 value) {
			if (!field.Valid())
				return NkSandStatus::NK_SandStatus_Invalid_Field;
			if (value < 0.f || value > 1.f)
				return NkSandStatus::NK_SandStatus_Parameter_Out_Of_Range;
			const uint32 n = field.Size();
			for (uint32 k = 0; k < n; ++k)
				field.deformabilite[k] = value;
			return NkSandStatus::NK_SandStatus_OK;
		}

		NkSandStatus NkSableReinitialiser(NkTerrainSand &field) {
			if (!field.Valid())
				return NkSandStatus::NK_SandStatus_Invalid_Field;
			const uint32 n = field.Size();
			for (uint32 k = 0; k < n; ++k) {
				field.depot[k] = 0.f;
				field.combine[k] = field.base[k]; // recopie, pas addition
			}
			return NkSandStatus::NK_SandStatus_OK;
		}

		// ─────────────────────────────────────────────────────────────────────
		//  GÉOMÉTRIE DE L'EMPREINTE
		// ─────────────────────────────────────────────────────────────────────

		// Distance d'un point au SEGMENT [A,B], dans le plan XZ. Un segment et non
		// une droite : une trace de roue s'arrête là où la roue s'est arrêtée.
		static float32 DistanceAuSegment(float32 px, float32 pz, float32 ax, float32 az, float32 bx,
										 float32 bz) {
			const float32 vx = bx - ax, vz = bz - az;
			const float32 len2 = vx * vx + vz * vz;
			float32 t = 0.f;
			if (len2 > 0.f) {
				t = ((px - ax) * vx + (pz - az) * vz) / len2;
				if (t < 0.f)
					t = 0.f;
				if (t > 1.f)
					t = 1.f;
			}
			const float32 dx = px - (ax + t * vx), dz = pz - (az + t * vz);
			return sqrtf(dx * dx + dz * dz);
		}

		// Plage de cellules couvrant une boîte du monde, bornée à la grille.
		struct CellRange {
				uint32 i0, i1, j0, j1;
				bool isEmpty;
		};

		static CellRange RangeOf(const NkTerrainSand &c, float32 xmin, float32 xmax, float32 zmin,
									 float32 zmax) {
			CellRange r{0u, 0u, 0u, 0u, true};
			const float32 fi0 = (xmin - c.x0) / c.pasX;
			const float32 fi1 = (xmax - c.x0) / c.pasX;
			const float32 fj0 = (zmin - c.z0) / c.pasZ;
			const float32 fj1 = (zmax - c.z0) / c.pasZ;
			// Entièrement hors grille : on le dit, on ne clampe pas en silence. Un
			// clamp rendrait une empreinte plaquée sur le bord du terrain, ce qui
			// ressemble à un résultat.
			if (fi1 < 0.f || fj1 < 0.f || fi0 > (float32)(c.N - 1u) || fj0 > (float32)(c.M - 1u))
				return r;
			int32 i0 = (int32)floorf(fi0), i1 = (int32)ceilf(fi1);
			int32 j0 = (int32)floorf(fj0), j1 = (int32)ceilf(fj1);
			if (i0 < 0)
				i0 = 0;
			if (j0 < 0)
				j0 = 0;
			if (i1 > (int32)c.N - 1)
				i1 = (int32)c.N - 1;
			if (j1 > (int32)c.M - 1)
				j1 = (int32)c.M - 1;
			if (i0 > i1 || j0 > j1)
				return r;
			r.i0 = (uint32)i0;
			r.i1 = (uint32)i1;
			r.j0 = (uint32)j0;
			r.j1 = (uint32)j1;
			r.isEmpty = false;
			return r;
		}

		NkSandStatus NkSandCapsuleFootprint(NkTerrainSand &field, const NkTerrainSandParams &p,
											  float32 ax, float32 az, float32 bx, float32 bz,
											  float32 halfWidth, float32 depth,
											  float32 *outVolumeRetire, float32 *outVolumeRedepose) {
			if (outVolumeRetire)
				*outVolumeRetire = 0.f;
			if (outVolumeRedepose)
				*outVolumeRedepose = 0.f;
			if (!field.Valid())
				return NkSandStatus::NK_SandStatus_Invalid_Field;
			if (halfWidth <= 0.f || p.rimWidth < 1.f)
				return NkSandStatus::NK_SandStatus_Parameter_Out_Of_Range;
			// Profondeur nulle : ce n'est pas une erreur, c'est une roue qui ne
			// s'enfonce pas. Le champ doit rester INTACT AU BIT — on sort avant
			// d'écrire quoi que ce soit.
			if (depth <= 0.f)
				return NkSandStatus::NK_SandStatus_OK;

			const float32 aireCellule = field.pasX * field.pasZ;
			const float32 rExt = halfWidth * p.rimWidth;

			// ── PASSE 1 : ON CREUSE ─────────────────────────────────────────
			const float32 xmin = (ax < bx ? ax : bx) - rExt;
			const float32 xmax = (ax > bx ? ax : bx) + rExt;
			const float32 zmin = (az < bz ? az : bz) - rExt;
			const float32 zmax = (az > bz ? az : bz) + rExt;
			const CellRange pl = RangeOf(field, xmin, xmax, zmin, zmax);
			if (pl.isEmpty)
				return NkSandStatus::NK_SandStatus_OK;

			float32 volumeRetire = 0.f;
			for (uint32 j = pl.j0; j <= pl.j1; ++j) {
				const float32 pz = field.z0 + (float32)j * field.pasZ;
				for (uint32 i = pl.i0; i <= pl.i1; ++i) {
					const uint32 k = j * field.N + i;
					const float32 def = field.deformabilite[k];
					if (def <= 0.f)
						continue; // roche : aucun creusement, et c'est le négatif de (s2)
					const float32 px = field.x0 + (float32)i * field.pasX;
					const float32 q = DistanceAuSegment(px, pz, ax, az, bx, bz) / halfWidth;
					if (q > 1.f)
						continue;
					// `NkTerrainLisser` vient de NkTerrainSplat.h : le smoothstep du
					// dépôt, pas un second.
					const float32 creuse = depth * (1.f - NkTerrainLisser(q, 0.f, 1.f)) * def;
					if (creuse <= 0.f)
						continue;
					const float32 target = -creuse;
					if (target < field.depot[k]) {
						volumeRetire += (field.depot[k] - target) * aireCellule;
						field.depot[k] = target;
					}
				}
			}

			// ── PASSE 2 : LE BOURRELET, À VOLUME ÉGAL ───────────────────────
			float32 volumeRedepose = 0.f;
			if (volumeRetire > 0.f && p.rimWidth > 1.f) {
				// Somme des poids d'abord : on ne peut pas normaliser en un seul
				// parcours, et une normalisation approchée ferait fuir le volume.
				float32 weightSum = 0.f;
				for (uint32 j = pl.j0; j <= pl.j1; ++j) {
					const float32 pz = field.z0 + (float32)j * field.pasZ;
					for (uint32 i = pl.i0; i <= pl.i1; ++i) {
						const uint32 k = j * field.N + i;
						const float32 def = field.deformabilite[k];
						if (def <= 0.f)
							continue;
						const float32 px = field.x0 + (float32)i * field.pasX;
						const float32 q = DistanceAuSegment(px, pz, ax, az, bx, bz) / halfWidth;
						if (q <= 1.f || q > p.rimWidth)
							continue;
						weightSum += (1.f - NkTerrainLisser(q, 1.f, p.rimWidth)) * def;
					}
				}
				if (weightSum > 0.f) {
					const float32 heightPerWeight = volumeRetire / (weightSum * aireCellule);
					for (uint32 j = pl.j0; j <= pl.j1; ++j) {
						const float32 pz = field.z0 + (float32)j * field.pasZ;
						for (uint32 i = pl.i0; i <= pl.i1; ++i) {
							const uint32 k = j * field.N + i;
							const float32 def = field.deformabilite[k];
							if (def <= 0.f)
								continue;
							const float32 px = field.x0 + (float32)i * field.pasX;
							const float32 q = DistanceAuSegment(px, pz, ax, az, bx, bz) / halfWidth;
							if (q <= 1.f || q > p.rimWidth)
								continue;
							const float32 w = (1.f - NkTerrainLisser(q, 1.f, p.rimWidth)) * def;
							const float32 ajout = w * heightPerWeight;
							field.depot[k] += ajout;
							volumeRedepose += ajout * aireCellule;
						}
					}
				}
				// weightSum == 0 : l'anneau est entièrement de la roche. Le volume
				// est PERDU, et `outVolumeRedepose` restera à 0. On ne le cache pas :
				// un appelant qui compare les deux nombres le verra.
			}

			// Réécrire `combine` UNIQUEMENT sur la plage touchée : le reste du
			// terrain garde ses octets d'origine, il n'est pas réécrit à
			// l'identique. C'est ce qui rend le négatif capital insensible au
			// nombre d'empreintes posées ailleurs.
			for (uint32 j = pl.j0; j <= pl.j1; ++j)
				for (uint32 i = pl.i0; i <= pl.i1; ++i) {
					const uint32 k = j * field.N + i;
					field.combine[k] = NkSandCombinedHeight(field.base[k], field.depot[k]);
				}

			if (outVolumeRetire)
				*outVolumeRetire = volumeRetire;
			if (outVolumeRedepose)
				*outVolumeRedepose = volumeRedepose;
			return NkSandStatus::NK_SandStatus_OK;
		}

		NkSandStatus NkSablePassageRoue(NkTerrainSand &field, const NkTerrainSandParams &p,
										 float32 ax, float32 az, float32 bx, float32 bz,
										 float32 halfWidth, float32 contactLength, float32 masseKg,
										 float32 *outEnfoncement, float32 *outVolumeRetire,
										 float32 *outVolumeRedepose) {
			if (outEnfoncement)
				*outEnfoncement = 0.f;
			if (halfWidth <= 0.f || contactLength <= 0.f)
				return NkSandStatus::NK_SandStatus_Parameter_Out_Of_Range;
			// L'APPELANT NE DONNE PAS LA PROFONDEUR : elle est dérivée de la masse
			// et de l'aire de contact. C'est ce qui rend (s2) vérifiable — un banc
			// recalcule le même nombre avec la même fonction publique.
			const float32 aireContact = 2.f * halfWidth * contactLength;
			const float32 d = NkSableEnfoncement(p, masseKg, aireContact);
			if (outEnfoncement)
				*outEnfoncement = d;
			return NkSandCapsuleFootprint(field, p, ax, az, bx, bz, halfWidth, d, outVolumeRetire,
										   outVolumeRedepose);
		}

		// ─────────────────────────────────────────────────────────────────────
		//  LE TALUS
		// ─────────────────────────────────────────────────────────────────────

		float32 NkSablePenteMaxDeg(const NkTerrainSand &field) {
			if (!field.Valid())
				return 0.f;
			float32 tanMax = 0.f;
			for (uint32 j = 0; j < field.M; ++j) {
				for (uint32 i = 0; i < field.N; ++i) {
					const uint32 k = j * field.N + i;
					const float32 h = NkSandCombinedHeight(field.base[k], field.depot[k]);
					if (i + 1u < field.N) {
						const uint32 k2 = k + 1u;
						const float32 h2 = NkSandCombinedHeight(field.base[k2], field.depot[k2]);
						const float32 t = fabsf(h2 - h) / field.pasX;
						if (t > tanMax)
							tanMax = t;
					}
					if (j + 1u < field.M) {
						const uint32 k2 = k + field.N;
						const float32 h2 = NkSandCombinedHeight(field.base[k2], field.depot[k2]);
						const float32 t = fabsf(h2 - h) / field.pasZ;
						if (t > tanMax)
							tanMax = t;
					}
				}
			}
			return atanf(tanMax) * 180.f / 3.14159265358979323846f;
		}

		float32 NkSableVolumeDepot(const NkTerrainSand &field) {
			if (!field.Valid())
				return 0.f;
			// Somme en float64 : le volume est une somme de N*M termes de signes
			// opposés (le creux et le bourrelet s'annulent presque exactement).
			// En float32 l'annulation catastrophique donnerait un résidu du même
			// ordre que ce qu'on cherche à mesurer, et le critère de conservation
			// mesurerait alors l'arithmétique du banc, pas le code.
			float64 s = 0.0;
			const uint32 n = field.Size();
			for (uint32 k = 0; k < n; ++k)
				s += (float64)field.depot[k];
			return (float32)(s * (float64)field.pasX * (float64)field.pasZ);
		}

		uint32 NkSableRelaxer(NkTerrainSand &field, const NkTerrainSandParams &p, uint32 iterationsMax,
							  float32 *outPenteMaxDeg) {
			if (!field.Valid()) {
				if (outPenteMaxDeg)
					*outPenteMaxDeg = 0.f;
				return 0u;
			}
			// ── LES QUATRE DIRECTIONS, CHACUNE AVEC SA DISTANCE ─────────────
			// Chaque paire de voisins n'est visitee QU'UNE fois : on ne regarde
			// que vers la droite et vers le bas. La visiter deux fois doublerait
			// le transfert sans que rien ne le dise.
			// La distance DIAGONALE vaut sqrt(pasX^2 + pasZ^2) et le denivele
			// tolere en decoule : c'est le MEME angle sur une base plus longue.
			// Reutiliser dhMax du pas droit en diagonale tolererait un angle plus
			// FAIBLE en diagonale, et le tas deviendrait un octogone -- l'artefact
			// serait deplace, pas retire.
			const float32 diag = sqrtf(field.pasX * field.pasX + field.pasZ * field.pasZ);
			const int32 dirI[4] = {1, 0, 1, 1};
			const int32 dirJ[4] = {0, 1, 1, -1};
			const float32 dirDist[4] = {field.pasX, field.pasZ, diag, diag};
			const uint32 nbDir = p.diagonales ? 4u : 2u;
			float32 dirDhMax[4], dirDhArret[4];
			// Les deux seuils d'ARRÊT, distincts des seuils de TRANSFERT. On
			// transfère dès qu'on dépasse `dhMax` (sinon on convergerait vers la
			// tolérance au lieu de l'angle), mais on ne déclare « ça bouge encore »
			// qu'au-delà de `dhArret`. Sans cette distinction la boucle ne termine
			// JAMAIS : chaque passe ne retire qu'une fraction de l'excès. Mesuré le
			// 14/09 — 4000 itérations, plafond atteint, 33,0003° au lieu de 33°.
			float32 tol = p.toleranceExcesRelative;
			if (tol < 0.f)
				tol = 0.f;
			for (uint32 d = 0; d < 4u; ++d) {
				dirDhMax[d] = NkSableDeniveleMax(p, dirDist[d]);
				dirDhArret[d] = dirDhMax[d] * (1.f + tol);
			}
			// Divise par deux quand les diagonales sont actives : chaque cellule
			// participe alors a HUIT paires au lieu de quatre, et sans cette
			// division elle pourrait depasser sa cible et osciller.
			const float32 fac = p.relaxationFactor * 0.5f * (p.diagonales ? 0.5f : 1.f);

			const uint32 n = field.Size();
			NkVector<float32> delta;
			delta.Resize(n);

			uint32 iterations = 0;
			for (uint32 it = 0; it < iterationsMax; ++it) {
				for (uint32 k = 0; k < n; ++k)
					delta[k] = 0.f;
				bool bouge = false;

				// JACOBI : on LIT la hauteur courante, on ÉCRIT dans `delta`.
				for (uint32 j = 0; j < field.M; ++j) {
					for (uint32 i = 0; i < field.N; ++i) {
						const uint32 k = j * field.N + i;
						const float32 h = NkSandCombinedHeight(field.base[k], field.depot[k]);
						const float32 defK = field.deformabilite[k];
						for (uint32 d = 0; d < nbDir; ++d) {
							const int32 ii = (int32)i + dirI[d];
							const int32 jj = (int32)j + dirJ[d];
							if (ii < 0 || jj < 0 || ii >= (int32)field.N || jj >= (int32)field.M)
								continue;
							const uint32 k2 = (uint32)jj * field.N + (uint32)ii;
							const float32 dhMax = dirDhMax[d];
							const float32 dhArret = dirDhArret[d];
							const float32 h2 = NkSandCombinedHeight(field.base[k2], field.depot[k2]);
							const float32 dh = h2 - h;
							const float32 a = dh < 0.f ? -dh : dh;
							if (a <= dhMax)
								continue;
							const float32 def = field.deformabilite[k2] < defK ? field.deformabilite[k2]
																			  : defK;
							if (def <= 0.f)
								continue; // la roche ne coule pas
							const float32 transfert = (a - dhMax) * fac * def;
							if (transfert <= 0.f)
								continue;
							// Du HAUT vers le BAS. Ce qu'on retire d'un côté, on
							// l'ajoute de l'autre : le volume est conservé par
							// construction, terme à terme.
							if (dh > 0.f) {
								delta[k2] -= transfert;
								delta[k] += transfert;
							} else {
								delta[k] -= transfert;
								delta[k2] += transfert;
							}
							// « Ça bouge encore » se juge sur le seuil d'ARRÊT,
							// pas sur celui du transfert : c'est cette ligne, et
							// elle seule, qui fait terminer la boucle.
							if (a > dhArret)
								bouge = true;
						}
					}
				}

				++iterations;
				if (!bouge)
					break;
				for (uint32 k = 0; k < n; ++k) {
					if (delta[k] != 0.f) {
						field.depot[k] += delta[k];
						field.combine[k] = NkSandCombinedHeight(field.base[k], field.depot[k]);
					}
				}
			}

			if (outPenteMaxDeg)
				*outPenteMaxDeg = NkSablePenteMaxDeg(field);
			return iterations;
		}

		NkSandStatus NkSandPlaceCone(NkTerrainSand &field, float32 cx, float32 cz, float32 radius,
									   float32 height) {
			if (!field.Valid())
				return NkSandStatus::NK_SandStatus_Invalid_Field;
			if (radius <= 0.f)
				return NkSandStatus::NK_SandStatus_Parameter_Out_Of_Range;
			const CellRange pl = RangeOf(field, cx - radius, cx + radius, cz - radius, cz + radius);
			if (pl.isEmpty)
				return NkSandStatus::NK_SandStatus_OK;
			for (uint32 j = pl.j0; j <= pl.j1; ++j) {
				const float32 pz = field.z0 + (float32)j * field.pasZ;
				for (uint32 i = pl.i0; i <= pl.i1; ++i) {
					const uint32 k = j * field.N + i;
					const float32 px = field.x0 + (float32)i * field.pasX;
					const float32 dx = px - cx, dz = pz - cz;
					const float32 r = sqrtf(dx * dx + dz * dz);
					if (r >= radius)
						continue;
					// Cône EXACT (linéaire), pas un lissage : la pente initiale vaut
					// alors `atan(hauteur / rayon)` partout, donc le banc SAIT ce
					// qu'il a posé avant de mesurer.
					field.depot[k] += height * (1.f - r / radius);
					field.combine[k] = NkSandCombinedHeight(field.base[k], field.depot[k]);
				}
			}
			return NkSandStatus::NK_SandStatus_OK;
		}

		// ─────────────────────────────────────────────────────────────────────
		//  RENDRE VISIBLE
		// ─────────────────────────────────────────────────────────────────────

		NkSandStatus NkSandWriteVertices(const NkTerrainSand &field, NkVertex3D *sommets,
										   uint32 nbSommets) {
			if (!field.Valid())
				return NkSandStatus::NK_SandStatus_Invalid_Field;
			if (sommets == nullptr || nbSommets != field.Size())
				return NkSandStatus::NK_SandStatus_Incompatible_Dimensions;
			for (uint32 k = 0; k < nbSommets; ++k)
				sommets[k].pos.y = NkSandCombinedHeight(field.base[k], field.depot[k]);
			return NkSandStatus::NK_SandStatus_OK;
		}

		NkSandStatus NkSableAppliquerAuMaillage(const NkTerrainSand &field, NkEditMesh &mesh) {
			if (!field.Valid())
				return NkSandStatus::NK_SandStatus_Invalid_Field;
			const uint32 n = field.Size();
			if ((uint32)mesh.verts.Size() != n)
				return NkSandStatus::NK_SandStatus_Incompatible_Dimensions;
			for (uint32 k = 0; k < n; ++k)
				mesh.verts[k].pos.y = NkSandCombinedHeight(field.base[k], field.depot[k]);
			// Sans ce recalcul, l'ornière serait creusée mais éclairée comme un sol
			// plat — c'est-à-dire invisible sur l'image, alors que les nombres
			// seraient justes. C'est exactement la famille de défaut que ce lot doit
			// rendre impossible.
			mesh.RecomputeNormals();
			return NkSandStatus::NK_SandStatus_OK;
		}

	} // namespace renderer
} // namespace nkentseu
