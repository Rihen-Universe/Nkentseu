/**
 * @file NkImplicitVolume.cpp
 * @brief L'évaluation du champ des volumes fondus et son maillage en quads reprojetés sur f = 0.
 * @details Le maillage est un contour dual sur une grille régulière : un sommet par case traversée, un quad par
 *          arête de grille traversée. La boîte de la grille déborde la forme de deux cases, ce qui garantit qu'aucune
 *          arête du bord n'est traversée : chaque quad trouve ses quatre cases, et la surface sort fermée.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKRenderer/Mesh/NkImplicitVolume.h"

#include "NKCore/Text/NkSnprintf.h"
#include "NKMath/NkFunctions.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace renderer {
		namespace {

			/** @brief La valeur du champ là où il n'y a encore aucune matière. */
			const float32 NK_IMPLICIT_FAR = 1.0e30f;
			/** @brief La marque d'une case sans sommet. */
			const uint32 NK_IMPLICIT_NO_VERTEX = 0xFFFFFFFFu;

			NkVec3f V3(float32 x, float32 y, float32 z) {
				NkVec3f v;
				v.x = x;
				v.y = y;
				v.z = z;
				return v;
			}

			NkVec3f Add(const NkVec3f &a, const NkVec3f &b) {
				return V3(a.x + b.x, a.y + b.y, a.z + b.z);
			}

			NkVec3f Sub(const NkVec3f &a, const NkVec3f &b) {
				return V3(a.x - b.x, a.y - b.y, a.z - b.z);
			}

			NkVec3f Scale(const NkVec3f &a, float32 k) {
				return V3(a.x * k, a.y * k, a.z * k);
			}

			float32 Dot(const NkVec3f &a, const NkVec3f &b) {
				return a.x * b.x + a.y * b.y + a.z * b.z;
			}

			NkVec3f Cross(const NkVec3f &a, const NkVec3f &b) {
				return V3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
			}

			float32 Length(const NkVec3f &a) {
				return math::NkSqrt(Dot(a, a));
			}

			NkVec3f Unit(const NkVec3f &a) {
				const float32 n = Length(a);
				return n > 1e-20f ? Scale(a, 1.f / n) : V3(0.f, 0.f, 0.f);
			}

			float32 Abs(float32 x) {
				return x < 0.f ? -x : x;
			}

			float32 Min(float32 a, float32 b) {
				return a < b ? a : b;
			}

			float32 Max(float32 a, float32 b) {
				return a > b ? a : b;
			}

			/** @brief La contre-épreuve demandée par NK_IMPLICIT_MUTE (0 = aucune). */
			uint32 Mutation() {
				const char *e = env::GetEnvVar("NK_IMPLICIT_MUTE");
				if (!e || e[0] < '0' || e[0] > '9') {
					return 0u;
				}
				return (uint32)(e[0] - '0');
			}

			/** @brief Écrit le refus nommé, si l'appelant a donné de quoi le recevoir. */
			bool Refuse(char *why, uint32 cap, const char *text, uint32 index) {
				if (why && cap > 0u) {
					NkSnprintf(why, (usize)cap, "%s (indice %u)", text, index);
				}
				return false;
			}

			/** @brief La distance signée à une capsule dont le rayon varie d'un bout à l'autre. */
			float32 CapsuleDistance(const NkImplicitPrimitive &primitive, const NkVec3f &p) {
				const NkVec3f segment = Sub(primitive.b, primitive.a);
				const float32 length2 = Dot(segment, segment);
				float32 t = 0.f;
				if (length2 > 1e-20f) {
					t = Dot(Sub(p, primitive.a), segment) / length2;
					t = Max(0.f, Min(1.f, t));
				}
				const float32 radius = primitive.radiusA + t * (primitive.radiusB - primitive.radiusA);
				return Length(Sub(p, Add(primitive.a, Scale(segment, t)))) - radius;
			}

			/**
			 * @brief La distance signée (approchée) à un ellipsoïde.
			 * @details k0 = |q / r|, k1 = |q / r^2|, distance = k0 (k0 - 1) / k1 : exacte pour une sphère, du bon
			 *          signe et de gradient régulier ailleurs. Au centre, k1 s'annule : on rend le plus petit demi-axe.
			 */
			float32 EllipsoidDistance(const NkImplicitPrimitive &primitive, const NkVec3f &p) {
				const NkVec3f offset = Sub(p, primitive.a);
				const float32 rx = primitive.halfAxes.x;
				const float32 ry = primitive.halfAxes.y;
				const float32 rz = primitive.halfAxes.z;
				const float32 qx = Dot(offset, Unit(primitive.axes[0]));
				const float32 qy = Dot(offset, Unit(primitive.axes[1]));
				const float32 qz = Dot(offset, Unit(primitive.axes[2]));
				const float32 k0 = math::NkSqrt((qx / rx) * (qx / rx) + (qy / ry) * (qy / ry) + (qz / rz) * (qz / rz));
				const float32 sx = qx / (rx * rx);
				const float32 sy = qy / (ry * ry);
				const float32 sz = qz / (rz * rz);
				const float32 k1 = math::NkSqrt(sx * sx + sy * sy + sz * sz);
				if (k1 < 1e-12f) {
					return -Min(rx, Min(ry, rz));
				}
				return k0 * (k0 - 1.f) / k1;
			}

			float32 PrimitiveDistance(const NkImplicitPrimitive &primitive, const NkVec3f &p) {
				if (primitive.shape == NkImplicitShape::NK_ImplicitShape_Ellipsoid) {
					return EllipsoidDistance(primitive, p);
				}
				return CapsuleDistance(primitive, p);
			}

			/** @brief Vrai si le volume est mal formé (rayon, demi-axe ou repère nul, fondu négatif). */
			bool IsDegenerate(const NkImplicitPrimitive &primitive) {
				if (primitive.blend < 0.f) {
					return true;
				}
				if (primitive.shape == NkImplicitShape::NK_ImplicitShape_Ellipsoid) {
					if (!(primitive.halfAxes.x > 0.f) || !(primitive.halfAxes.y > 0.f) ||
						!(primitive.halfAxes.z > 0.f)) {
						return true;
					}
					const NkVec3f u = Unit(primitive.axes[0]);
					const NkVec3f v = Unit(primitive.axes[1]);
					const NkVec3f w = Unit(primitive.axes[2]);
					return Abs(Dot(Cross(u, v), w)) < 1e-3f;
				}
				return !(primitive.radiusA > 0.f) || !(primitive.radiusB > 0.f);
			}

			/**
			 * @brief Le champ en un point, la contre-épreuve étant déjà lue.
			 * @details La variable d'environnement se lit UNE fois par maillage, pas une fois par point : un maillage
			 *          évalue le champ des millions de fois.
			 */
			float32 Field(const NkImplicitVolume &volume, const NkVec3f &p, uint32 *region, uint32 mutation) {
				const bool sharp = mutation == 2u;
				float32 field = NK_IMPLICIT_FAR;
				float32 nearest = NK_IMPLICIT_FAR;
				uint32 nearestRegion = 0u;
				const usize count = volume.primitives.Size();
				for (usize i = 0u; i < count; ++i) {
					const NkImplicitPrimitive &primitive = volume.primitives[i];
					const float32 distance = PrimitiveDistance(primitive, p);
					const float32 blend = sharp ? 0.f : primitive.blend;
					NkImplicitOperation operation = primitive.operation;
					if (i == 0u) {
						operation = NkImplicitOperation::NK_ImplicitOperation_Union;
					}
					if (operation == NkImplicitOperation::NK_ImplicitOperation_Union) {
						field = NkImplicitSmoothUnion(field, distance, blend);
						if (distance < nearest) {
							nearest = distance;
							nearestRegion = primitive.region;
						}
					} else if (operation == NkImplicitOperation::NK_ImplicitOperation_Subtract) {
						if (mutation == 3u) {
							continue;
						}
						// Creuser, c'est intersecter avec l'extérieur du volume : max(f, -d) = -min(-f, d).
						field = -NkImplicitSmoothUnion(-field, distance, blend);
					} else {
						field = -NkImplicitSmoothUnion(-field, -distance, blend);
					}
				}
				if (region) {
					*region = nearestRegion;
				}
				return field;
			}

			/** @brief Le gradient du champ par différences centrées, la contre-épreuve étant déjà lue. */
			NkVec3f FieldGradient(const NkImplicitVolume &volume, const NkVec3f &p, float32 step, uint32 mutation) {
				const float32 e = step > 0.f ? step : 1e-3f;
				const float32 dx = Field(volume, V3(p.x + e, p.y, p.z), nullptr, mutation) -
								   Field(volume, V3(p.x - e, p.y, p.z), nullptr, mutation);
				const float32 dy = Field(volume, V3(p.x, p.y + e, p.z), nullptr, mutation) -
								   Field(volume, V3(p.x, p.y - e, p.z), nullptr, mutation);
				const float32 dz = Field(volume, V3(p.x, p.y, p.z + e), nullptr, mutation) -
								   Field(volume, V3(p.x, p.y, p.z - e), nullptr, mutation);
				const float32 scale = 0.5f / e;
				return V3(dx * scale, dy * scale, dz * scale);
			}

			/** @brief Ramène un point sur f = 0 par des pas de Newton le long du gradient, bornés à un pas de grille.
			 */
			NkVec3f Project(const NkImplicitVolume &volume, const NkVec3f &start, uint32 steps, float32 cellSize,
							uint32 mutation) {
				NkVec3f p = start;
				const float32 gradientStep = cellSize * 0.01f;
				for (uint32 s = 0u; s < steps; ++s) {
					const float32 value = Field(volume, p, nullptr, mutation);
					const NkVec3f gradient = FieldGradient(volume, p, gradientStep, mutation);
					const float32 slope2 = Dot(gradient, gradient);
					if (slope2 < 1e-12f) {
						break;
					}
					float32 move = value / math::NkSqrt(slope2);
					// Un pas plus long qu'une case trahit un champ plat : on le borne plutôt que de quitter la surface.
					move = Max(-cellSize, Min(cellSize, move));
					p = Sub(p, Scale(gradient, move / math::NkSqrt(slope2)));
				}
				return p;
			}

			/** @brief Ajoute un quad, dans l'ordre donné ou à rebours. */
			void PushQuad(NkImplicitMesh &out, uint32 v0, uint32 v1, uint32 v2, uint32 v3, bool reversed) {
				if (reversed) {
					out.quads.PushBack(v0);
					out.quads.PushBack(v3);
					out.quads.PushBack(v2);
					out.quads.PushBack(v1);
				} else {
					out.quads.PushBack(v0);
					out.quads.PushBack(v1);
					out.quads.PushBack(v2);
					out.quads.PushBack(v3);
				}
			}

			/** @brief Une passe de détente tangente : chaque sommet glisse vers la moyenne de ses voisins, sans quitter
			 * son plan tangent. */
			void RelaxOnce(const NkImplicitVolume &volume, NkImplicitMesh &mesh, NkVector<NkVec3f> &sums,
						   NkVector<uint32> &counts, uint32 mutation) {
				const usize vertexCount = mesh.positions.Size();
				for (usize v = 0u; v < vertexCount; ++v) {
					sums[v] = V3(0.f, 0.f, 0.f);
					counts[v] = 0u;
				}
				const usize faceCount = mesh.quads.Size() / 4u;
				for (usize f = 0u; f < faceCount; ++f) {
					for (uint32 k = 0u; k < 4u; ++k) {
						const uint32 from = mesh.quads[f * 4u + k];
						const uint32 to = mesh.quads[f * 4u + ((k + 1u) % 4u)];
						sums[from] = Add(sums[from], mesh.positions[to]);
						++counts[from];
					}
				}
				const float32 gradientStep = mesh.cellSize * 0.01f;
				for (usize v = 0u; v < vertexCount; ++v) {
					if (counts[v] == 0u) {
						continue;
					}
					const NkVec3f target = Scale(sums[v], 1.f / (float32)counts[v]);
					const NkVec3f normal = Unit(FieldGradient(volume, mesh.positions[v], gradientStep, mutation));
					NkVec3f slide = Sub(target, mesh.positions[v]);
					slide = Sub(slide, Scale(normal, Dot(slide, normal)));
					// La moitié du chemin : la détente régularise sans faire fondre les reliefs fins.
					sums[v] = Add(mesh.positions[v], Scale(slide, 0.5f));
				}
				for (usize v = 0u; v < vertexCount; ++v) {
					if (counts[v] != 0u) {
						mesh.positions[v] = sums[v];
					}
				}
			}

		} // namespace

		float32 NkImplicitSmoothUnion(float32 a, float32 b, float32 k) {
			const float32 smallest = a < b ? a : b;
			if (!(k > 0.f)) {
				return smallest;
			}
			const float32 h = Max(k - Abs(a - b), 0.f) / k;
			return smallest - h * h * k * 0.25f;
		}

		float32 NkImplicitEvaluate(const NkImplicitVolume &volume, const NkVec3f &p, uint32 *region) {
			return Field(volume, p, region, Mutation());
		}

		NkVec3f NkImplicitGradient(const NkImplicitVolume &volume, const NkVec3f &p, float32 step) {
			return FieldGradient(volume, p, step, Mutation());
		}

		bool NkImplicitBounds(const NkImplicitVolume &volume, NkVec3f &boundsMin, NkVec3f &boundsMax) {
			bool any = false;
			float32 largestBlend = 0.f;
			const usize count = volume.primitives.Size();
			for (usize i = 0u; i < count; ++i) {
				const NkImplicitPrimitive &primitive = volume.primitives[i];
				largestBlend = Max(largestBlend, primitive.blend);
				if (i != 0u && primitive.operation != NkImplicitOperation::NK_ImplicitOperation_Union) {
					continue;
				}
				NkVec3f low;
				NkVec3f high;
				if (primitive.shape == NkImplicitShape::NK_ImplicitShape_Ellipsoid) {
					// Borne large : la sphère du plus grand demi-axe (le repère peut être tourné).
					const float32 r = Max(primitive.halfAxes.x, Max(primitive.halfAxes.y, primitive.halfAxes.z));
					low = Sub(primitive.a, V3(r, r, r));
					high = Add(primitive.a, V3(r, r, r));
				} else {
					const float32 ra = primitive.radiusA;
					const float32 rb = primitive.radiusB;
					low = V3(Min(primitive.a.x - ra, primitive.b.x - rb), Min(primitive.a.y - ra, primitive.b.y - rb),
							 Min(primitive.a.z - ra, primitive.b.z - rb));
					high = V3(Max(primitive.a.x + ra, primitive.b.x + rb), Max(primitive.a.y + ra, primitive.b.y + rb),
							  Max(primitive.a.z + ra, primitive.b.z + rb));
				}
				if (!any) {
					boundsMin = low;
					boundsMax = high;
					any = true;
				} else {
					boundsMin = V3(Min(boundsMin.x, low.x), Min(boundsMin.y, low.y), Min(boundsMin.z, low.z));
					boundsMax = V3(Max(boundsMax.x, high.x), Max(boundsMax.y, high.y), Max(boundsMax.z, high.z));
				}
			}
			if (!any) {
				return false;
			}
			// Un fondu de rayon k gonfle la surface d'au plus k / 4.
			const float32 swell = largestBlend * 0.25f;
			boundsMin = Sub(boundsMin, V3(swell, swell, swell));
			boundsMax = Add(boundsMax, V3(swell, swell, swell));
			return true;
		}

		bool NkImplicitBuildMesh(const NkImplicitVolume &volume, const NkImplicitMeshParams &params,
								 NkImplicitMesh &out, char *why, uint32 cap) {
			out.positions.Clear();
			out.quads.Clear();
			out.regions.Clear();
			out.cellSize = 0.f;
			const uint32 primitiveCount = (uint32)volume.primitives.Size();
			if (primitiveCount == 0u) {
				return Refuse(why, cap, "la forme n'a aucun volume", 0u);
			}
			for (uint32 i = 0u; i < primitiveCount; ++i) {
				if (IsDegenerate(volume.primitives[i])) {
					return Refuse(why, cap, "volume dégénéré : rayon, demi-axe ou repère nul, ou fondu négatif", i);
				}
			}
			const uint32 mutation = Mutation();
			const float32 h = params.cellSize;
			if (!(h > 0.f)) {
				return Refuse(why, cap, "pas de grille nul ou négatif", 0u);
			}
			NkVec3f low;
			NkVec3f high;
			if (!NkImplicitBounds(volume, low, high)) {
				return Refuse(why, cap, "la forme n'a aucun volume d'ajout", 0u);
			}
			// Deux cases de marge : aucune arête du bord de la grille n'est traversée par la surface.
			low = Sub(low, V3(2.f * h, 2.f * h, 2.f * h));
			high = Add(high, V3(2.f * h, 2.f * h, 2.f * h));
			const uint32 nx = (uint32)((high.x - low.x) / h) + 1u;
			const uint32 ny = (uint32)((high.y - low.y) / h) + 1u;
			const uint32 nz = (uint32)((high.z - low.z) / h) + 1u;
			const uint64 nodeCount = (uint64)(nx + 1u) * (uint64)(ny + 1u) * (uint64)(nz + 1u);
			if (nodeCount > (uint64)params.maxGridNodes) {
				return Refuse(why, cap, "grille au-delà du plafond : le pas est trop fin pour cette forme",
							  params.maxGridNodes);
			}
			const uint32 rowNodes = nx + 1u;
			const uint32 sliceNodes = (nx + 1u) * (ny + 1u);

			NkVector<float32> values;
			values.Resize((usize)nodeCount);
			for (uint32 k = 0u; k <= nz; ++k) {
				for (uint32 j = 0u; j <= ny; ++j) {
					for (uint32 i = 0u; i <= nx; ++i) {
						const NkVec3f p = V3(low.x + h * (float32)i, low.y + h * (float32)j, low.z + h * (float32)k);
						values[(usize)(i + rowNodes * j + sliceNodes * k)] = Field(volume, p, nullptr, mutation);
					}
				}
			}

			// Un sommet par case traversée, posé d'abord au centre de la case.
			NkVector<uint32> cellVertex;
			cellVertex.Resize((usize)nx * (usize)ny * (usize)nz);
			for (uint32 k = 0u; k < nz; ++k) {
				for (uint32 j = 0u; j < ny; ++j) {
					for (uint32 i = 0u; i < nx; ++i) {
						uint32 inside = 0u;
						for (uint32 corner = 0u; corner < 8u; ++corner) {
							const uint32 ci = i + (corner & 1u);
							const uint32 cj = j + ((corner >> 1u) & 1u);
							const uint32 ck = k + ((corner >> 2u) & 1u);
							if (values[(usize)(ci + rowNodes * cj + sliceNodes * ck)] < 0.f) {
								++inside;
							}
						}
						const usize cell = (usize)i + (usize)nx * ((usize)j + (usize)ny * (usize)k);
						if (inside == 0u || inside == 8u) {
							cellVertex[cell] = NK_IMPLICIT_NO_VERTEX;
							continue;
						}
						cellVertex[cell] = (uint32)out.positions.Size();
						out.positions.PushBack(V3(low.x + h * ((float32)i + 0.5f), low.y + h * ((float32)j + 0.5f),
												  low.z + h * ((float32)k + 0.5f)));
					}
				}
			}
			if (out.positions.Size() == 0u) {
				return Refuse(why, cap, "la surface f = 0 ne traverse aucune case", 0u);
			}

			// Un quad par arête de grille traversée, entre les quatre cases qui la bordent. L'ordre naturel tourne
			// autour de l'axe de l'arête : il regarde vers les indices croissants, donc dehors si le début est dedans.
			for (uint32 k = 1u; k < nz; ++k) {
				for (uint32 j = 1u; j < ny; ++j) {
					for (uint32 i = 1u; i < nx; ++i) {
						const bool here = values[(usize)(i + rowNodes * j + sliceNodes * k)] < 0.f;
						const usize c = (usize)i + (usize)nx * ((usize)j + (usize)ny * (usize)k);
						const usize stepI = 1u;
						const usize stepJ = (usize)nx;
						const usize stepK = (usize)nx * (usize)ny;
						const bool alongX = values[(usize)(i + 1u + rowNodes * j + sliceNodes * k)] < 0.f;
						if (alongX != here) {
							PushQuad(out, cellVertex[c - stepJ - stepK], cellVertex[c - stepK], cellVertex[c],
									 cellVertex[c - stepJ], !here);
						}
						const bool alongY = values[(usize)(i + rowNodes * (j + 1u) + sliceNodes * k)] < 0.f;
						if (alongY != here) {
							PushQuad(out, cellVertex[c - stepK - stepI], cellVertex[c - stepI], cellVertex[c],
									 cellVertex[c - stepK], !here);
						}
						const bool alongZ = values[(usize)(i + rowNodes * j + sliceNodes * (k + 1u))] < 0.f;
						if (alongZ != here) {
							PushQuad(out, cellVertex[c - stepI - stepJ], cellVertex[c - stepJ], cellVertex[c],
									 cellVertex[c - stepI], !here);
						}
					}
				}
			}
			out.cellSize = h;

			const usize vertexCount = out.positions.Size();
			if (mutation != 1u) {
				for (usize v = 0u; v < vertexCount; ++v) {
					out.positions[v] = Project(volume, out.positions[v], params.projectionSteps, h, mutation);
				}
				NkVector<NkVec3f> sums;
				NkVector<uint32> counts;
				sums.Resize(vertexCount);
				counts.Resize(vertexCount);
				for (uint32 pass = 0u; pass < params.relaxPasses; ++pass) {
					RelaxOnce(volume, out, sums, counts, mutation);
					for (usize v = 0u; v < vertexCount; ++v) {
						out.positions[v] = Project(volume, out.positions[v], params.projectionSteps, h, mutation);
					}
				}
			}

			out.regions.Resize(vertexCount);
			for (usize v = 0u; v < vertexCount; ++v) {
				uint32 region = 0u;
				Field(volume, out.positions[v], &region, mutation);
				out.regions[v] = region;
			}
			return true;
		}

		bool NkImplicitMeshToEditMesh(const NkImplicitMesh &mesh, NkEditMesh &out) {
			const uint32 vertexCount = (uint32)mesh.positions.Size();
			const uint32 faceCount = (uint32)mesh.quads.Size() / 4u;
			if (vertexCount == 0u || faceCount == 0u) {
				return false;
			}
			NkVector<NkVertex3D> vertices;
			vertices.Resize((usize)vertexCount);
			for (uint32 i = 0u; i < vertexCount; ++i) {
				NkVertex3D &vertex = vertices[i];
				vertex.pos = mesh.positions[i];
				vertex.normal = V3(0.f, 1.f, 0.f);
				vertex.tangent = V3(1.f, 0.f, 0.f);
				vertex.uv.x = 0.f;
				vertex.uv.y = 0.f;
				vertex.uv2.x = 0.f;
				vertex.uv2.y = 0.f;
				vertex.color = 0xFFFFFFFFu;
			}
			NkVector<uint32> faceStart;
			faceStart.Resize((usize)faceCount + 1u);
			for (uint32 f = 0u; f <= faceCount; ++f) {
				faceStart[f] = f * 4u;
			}
			out.BuildFromPolygons(&vertices[0], vertexCount, &faceStart[0], faceCount, &mesh.quads[0]);
			return true;
		}

	} // namespace renderer
} // namespace nkentseu
