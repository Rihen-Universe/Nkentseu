/**
 * @file NkRingTube.cpp
 * @brief La construction du tube d'anneaux en quads, et la table de tranches qui le pilote.
 * @details L'ordre des sommets est fixe : les anneaux d'abord (anneau i, segment j à l'indice i * segments + j),
 *          puis l'intérieur de la coiffe de début, puis celui de la coiffe de fin. Une coiffe est une grille de
 *          a x b cases dont le pourtour EST l'anneau (2a + 2b = segments) ; ses sommets intérieurs sont posés par
 *          une interpolation transfinie du pourtour (carreau de Coons), ce qui garde la coiffe plane sur un anneau
 *          plan et régulière sur une section carrée.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKRenderer/Mesh/NkRingTube.h"

#include "NKCore/Text/NkSnprintf.h"
#include "NKMath/NkFunctions.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace renderer {
		namespace {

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

			/** @brief La contre-épreuve demandée par NK_RINGTUBE_MUTE (0 = aucune). */
			uint32 Mutation() {
				const char *e = env::GetEnvVar("NK_RINGTUBE_MUTE");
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

			/**
			 * @brief Une coordonnée de superellipse : signe(c) * |c|^(2 / exposant).
			 * @details L'exposant 2 rend c lui-même : l'ellipse ne paie pas une puissance.
			 */
			float32 SuperCoordinate(float32 c, float32 exponent) {
				if (exponent == 2.f) {
					return c;
				}
				const float32 a = c < 0.f ? -c : c;
				if (a < 1e-12f) {
					return 0.f;
				}
				const float32 p = math::NkPow(a, 2.f / exponent);
				return c < 0.f ? -p : p;
			}

			/** @brief Le sens de parcours de l'axe à l'anneau i (du voisin précédent au voisin suivant). */
			NkVec3f RingDirection(const NkRingSection *sections, uint32 count, uint32 i) {
				const uint32 before = i > 0u ? i - 1u : 0u;
				const uint32 after = i + 1u < count ? i + 1u : count - 1u;
				return Sub(sections[after].center, sections[before].center);
			}

			/**
			 * @brief L'indice du nœud (p, q) d'une coiffe de a x b cases.
			 * @details Le pourtour de la grille est l'anneau lui-même, parcouru dans son sens : le bas (q = 0), la
			 *          droite (p = a), le haut à rebours (q = b), la gauche à rebours (p = 0).
			 */
			uint32 CapNode(uint32 p, uint32 q, uint32 a, uint32 b, uint32 ringBase, uint32 interiorBase) {
				if (q == 0u) {
					return ringBase + p;
				}
				if (p == a) {
					return ringBase + a + q;
				}
				if (q == b) {
					return ringBase + a + b + (a - p);
				}
				if (p == 0u) {
					return ringBase + 2u * a + b + (b - q);
				}
				return interiorBase + (q - 1u) * (a - 1u) + (p - 1u);
			}

			/** @brief Ajoute un quad, dans l'ordre donné ou à rebours. */
			void PushQuad(NkRingTubeMesh &out, uint32 v0, uint32 v1, uint32 v2, uint32 v3, bool reversed, uint32 mark) {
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
				out.faceRing.PushBack(mark);
			}

			/**
			 * @brief Ferme un bout : pose les sommets intérieurs de la grille, puis ses quads.
			 * @param ring L'anneau fermé.
			 * @param outward Le sens unitaire vers l'extérieur du tube à ce bout.
			 * @param reversed Vrai si les cases s'enroulent à rebours du sens de l'anneau.
			 */
			void BuildCap(NkRingTubeMesh &out, uint32 ring, const NkVec3f &outward, float32 bulge, bool reversed,
						  uint32 mark) {
				const uint32 segments = out.segments;
				const uint32 a = segments / 4u > 0u ? segments / 4u : 1u;
				const uint32 b = segments / 2u - a;
				const uint32 ringBase = ring * segments;
				const uint32 interiorBase = (uint32)out.positions.Size();
				const NkVec3f c00 = out.positions[CapNode(0u, 0u, a, b, ringBase, interiorBase)];
				const NkVec3f c10 = out.positions[CapNode(a, 0u, a, b, ringBase, interiorBase)];
				const NkVec3f c01 = out.positions[CapNode(0u, b, a, b, ringBase, interiorBase)];
				const NkVec3f c11 = out.positions[CapNode(a, b, a, b, ringBase, interiorBase)];
				for (uint32 q = 1u; q < b; ++q) {
					for (uint32 p = 1u; p < a; ++p) {
						const float32 s = (float32)p / (float32)a;
						const float32 t = (float32)q / (float32)b;
						const NkVec3f bottom = out.positions[CapNode(p, 0u, a, b, ringBase, interiorBase)];
						const NkVec3f top = out.positions[CapNode(p, b, a, b, ringBase, interiorBase)];
						const NkVec3f left = out.positions[CapNode(0u, q, a, b, ringBase, interiorBase)];
						const NkVec3f right = out.positions[CapNode(a, q, a, b, ringBase, interiorBase)];
						// Carreau de Coons : les deux interpolations réglées, moins le bilinéaire des coins.
						NkVec3f point = Add(Scale(bottom, 1.f - t), Scale(top, t));
						point = Add(point, Add(Scale(left, 1.f - s), Scale(right, s)));
						point = Sub(point, Add(Scale(c00, (1.f - s) * (1.f - t)), Scale(c10, s * (1.f - t))));
						point = Sub(point, Add(Scale(c01, (1.f - s) * t), Scale(c11, s * t)));
						// Le bombé s'annule au pourtour : la coiffe reste cousue à son anneau.
						const float32 dome = 16.f * s * (1.f - s) * t * (1.f - t);
						point = Add(point, Scale(outward, bulge * dome));
						out.positions.PushBack(point);
						out.vertexRing.PushBack(ring);
					}
				}
				for (uint32 q = 0u; q < b; ++q) {
					for (uint32 p = 0u; p < a; ++p) {
						const uint32 n00 = CapNode(p, q, a, b, ringBase, interiorBase);
						const uint32 n10 = CapNode(p + 1u, q, a, b, ringBase, interiorBase);
						const uint32 n11 = CapNode(p + 1u, q + 1u, a, b, ringBase, interiorBase);
						const uint32 n01 = CapNode(p, q + 1u, a, b, ringBase, interiorBase);
						PushQuad(out, n00, n10, n11, n01, reversed, mark);
					}
				}
			}

			/** @brief La normale (non unitaire) d'un quad, par le produit de ses diagonales. */
			NkVec3f QuadNormal(const NkRingTubeMesh &mesh, uint32 face) {
				const NkVec3f &p0 = mesh.positions[mesh.quads[face * 4u + 0u]];
				const NkVec3f &p1 = mesh.positions[mesh.quads[face * 4u + 1u]];
				const NkVec3f &p2 = mesh.positions[mesh.quads[face * 4u + 2u]];
				const NkVec3f &p3 = mesh.positions[mesh.quads[face * 4u + 3u]];
				return Cross(Sub(p2, p0), Sub(p3, p1));
			}

			/** @brief Le centre d'un quad. */
			NkVec3f QuadCenter(const NkRingTubeMesh &mesh, uint32 face) {
				NkVec3f sum = V3(0.f, 0.f, 0.f);
				for (uint32 k = 0u; k < 4u; ++k) {
					sum = Add(sum, mesh.positions[mesh.quads[face * 4u + k]]);
				}
				return Scale(sum, 0.25f);
			}

		} // namespace

		bool NkRingTubeBuild(const NkRingSection *sections, uint32 count, const NkRingTubeParams &params,
							 NkRingTubeMesh &out, char *why, uint32 cap) {
			out.positions.Clear();
			out.quads.Clear();
			out.vertexRing.Clear();
			out.faceRing.Clear();
			out.ringCount = 0u;
			out.segments = 0u;
			if (!sections || count < 2u) {
				return Refuse(why, cap, "il faut au moins 2 anneaux", count);
			}
			const uint32 segments = params.segments;
			const bool closedStart = params.capStart == NkRingTubeCap::NK_RingTubeCap_Grid;
			const bool closedEnd = params.capEnd == NkRingTubeCap::NK_RingTubeCap_Grid;
			if (segments < 3u) {
				return Refuse(why, cap, "il faut au moins 3 segments par anneau", segments);
			}
			if ((closedStart || closedEnd) && (segments < 4u || (segments % 2u) != 0u)) {
				return Refuse(why, cap, "une coiffe en grille demande un nombre pair de segments, au moins 4",
							  segments);
			}

			// Le sens du repère (axisU x axisV) contre le sens de l'axe : il décide de l'enroulement. Tous les
			// anneaux doivent s'accorder, sinon une bande se vrillerait d'un demi-tour.
			float32 handedness = 0.f;
			for (uint32 i = 0u; i < count; ++i) {
				const NkRingSection &ring = sections[i];
				if (!(ring.radiusU > 0.f) || !(ring.radiusV > 0.f)) {
					return Refuse(why, cap, "rayon nul ou négatif", i);
				}
				if (!(ring.exponent > 0.f)) {
					return Refuse(why, cap, "exposant de superellipse nul ou négatif", i);
				}
				const NkVec3f direction = RingDirection(sections, count, i);
				if (Length(direction) < 1e-12f ||
					(i + 1u < count && Length(Sub(sections[i + 1u].center, ring.center)) < 1e-12f)) {
					return Refuse(why, cap, "centres d'anneaux confondus", i);
				}
				const NkVec3f normal = Cross(Unit(ring.axisU), Unit(ring.axisV));
				if (Length(normal) < 1e-6f) {
					return Refuse(why, cap, "axes de section dégénérés", i);
				}
				const float32 side = Dot(normal, Unit(direction));
				if (side > -1e-6f && side < 1e-6f) {
					return Refuse(why, cap, "section couchée le long de l'axe", i);
				}
				if (handedness != 0.f && (side > 0.f) != (handedness > 0.f)) {
					return Refuse(why, cap, "anneau retourné par rapport aux précédents", i);
				}
				handedness = side;
			}
			const uint32 mutation = Mutation();
			// Repère direct (axisU x axisV dans le sens de l'axe) : l'ordre naturel regarde dehors. Indirect : à
			// rebours.
			bool reversed = handedness < 0.f;
			if (mutation == 1u) {
				reversed = false;
			}

			out.ringCount = count;
			out.segments = segments;
			const uint32 ringVertices = count * segments;
			out.positions.Reserve((usize)ringVertices);
			out.vertexRing.Reserve((usize)ringVertices);
			for (uint32 i = 0u; i < count; ++i) {
				const NkRingSection &ring = sections[i];
				const NkVec3f u = Unit(ring.axisU);
				const NkVec3f v = Unit(ring.axisV);
				for (uint32 j = 0u; j < segments; ++j) {
					const float32 angle = 2.f * math::NK_PI_F * (float32)j / (float32)segments;
					const float32 x = ring.radiusU * SuperCoordinate(math::NkCos(angle), ring.exponent);
					const float32 y = ring.radiusV * SuperCoordinate(math::NkSin(angle), ring.exponent);
					out.positions.PushBack(Add(ring.center, Add(Scale(u, x), Scale(v, y))));
					out.vertexRing.PushBack(i);
				}
			}

			for (uint32 i = 0u; i + 1u < count; ++i) {
				for (uint32 j = 0u; j < segments; ++j) {
					const uint32 next = (j + 1u) % segments;
					const uint32 v0 = i * segments + j;
					const uint32 v1 = i * segments + next;
					const uint32 v2 = (i + 1u) * segments + next;
					const uint32 v3 = (i + 1u) * segments + j;
					PushQuad(out, v0, v1, v2, v3, reversed, i);
				}
			}

			// Les cases d'une coiffe tournent dans le sens de l'anneau : leur normale suit axisU x axisV. La coiffe
			// de fin regarde dans le sens de l'axe, celle de début à l'opposé.
			const bool direct = handedness > 0.f;
			if (closedStart) {
				const NkVec3f outward = Unit(Sub(sections[0].center, sections[1].center));
				BuildCap(out, 0u, outward, params.capBulge, direct, NK_RING_TUBE_FACE_CAP_START);
			}
			if (closedEnd) {
				const NkVec3f outward = Unit(Sub(sections[count - 1u].center, sections[count - 2u].center));
				const bool capReversed = mutation == 2u ? direct : !direct;
				BuildCap(out, count - 1u, outward, params.capBulge, capReversed, NK_RING_TUBE_FACE_CAP_END);
			}
			return true;
		}

		bool NkRingTubeSectionsFromTable(const NkRingTableRow *rows, uint32 count, const NkRingTableFrame &frame,
										 NkVector<NkRingSection> &out, char *why, uint32 cap) {
			out.Clear();
			if (!rows || count < 2u) {
				return Refuse(why, cap, "il faut au moins 2 lignes dans la table", count);
			}
			const NkVec3f axis = Unit(frame.axis);
			const NkVec3f width = Unit(frame.width);
			const NkVec3f depth = Unit(frame.depth);
			if (Length(axis) < 0.5f || Length(Cross(width, depth)) < 1e-6f) {
				return Refuse(why, cap, "repère de table dégénéré", 0u);
			}
			for (uint32 i = 0u; i < count; ++i) {
				const NkRingTableRow &row = rows[i];
				if (i > 0u && !(row.station > rows[i - 1u].station)) {
					return Refuse(why, cap, "stations non strictement croissantes", i);
				}
				if (!(row.halfWidth > 0.f) || !(row.halfDepth > 0.f)) {
					return Refuse(why, cap, "demi-largeur ou demi-profondeur nulle", i);
				}
				if (!(row.exponent > 0.f)) {
					return Refuse(why, cap, "exposant de superellipse nul ou négatif", i);
				}
				NkRingSection ring;
				ring.center = Add(frame.origin, Scale(axis, row.station));
				ring.center = Add(ring.center, Add(Scale(width, row.offsetWidth), Scale(depth, row.offsetDepth)));
				ring.axisU = width;
				ring.axisV = depth;
				ring.radiusU = row.halfWidth;
				ring.radiusV = row.halfDepth;
				ring.exponent = row.exponent;
				out.PushBack(ring);
			}
			return true;
		}

		uint32 NkRingTableScaleZone(NkRingTableRow *rows, uint32 count, float32 stationMin, float32 stationMax,
									float32 widthFactor, float32 depthFactor) {
			if (!rows || Mutation() == 3u) {
				return 0u;
			}
			uint32 touched = 0u;
			for (uint32 i = 0u; i < count; ++i) {
				if (rows[i].station < stationMin || rows[i].station > stationMax) {
					continue;
				}
				rows[i].halfWidth *= widthFactor;
				rows[i].halfDepth *= depthFactor;
				++touched;
			}
			return touched;
		}

		uint32 NkRingTubeCountFlippedFaces(const NkRingTubeMesh &mesh, const NkRingSection *sections, uint32 count) {
			const uint32 faces = (uint32)mesh.faceRing.Size();
			if (!sections || count < 2u || mesh.ringCount != count || (uint32)mesh.quads.Size() != faces * 4u) {
				return faces;
			}
			uint32 flipped = 0u;
			for (uint32 f = 0u; f < faces; ++f) {
				const NkVec3f normal = QuadNormal(mesh, f);
				const uint32 mark = mesh.faceRing[f];
				NkVec3f outward;
				if (mark == NK_RING_TUBE_FACE_CAP_START) {
					outward = Sub(sections[0].center, sections[1].center);
				} else if (mark == NK_RING_TUBE_FACE_CAP_END) {
					outward = Sub(sections[count - 1u].center, sections[count - 2u].center);
				} else if (mark + 1u < count) {
					// Le pied du centre de la face sur la droite des deux centres : dehors, c'est en s'en éloignant.
					const NkVec3f &c0 = sections[mark].center;
					const NkVec3f axis = Sub(sections[mark + 1u].center, c0);
					const NkVec3f center = QuadCenter(mesh, f);
					const float32 t = Dot(Sub(center, c0), axis) / Dot(axis, axis);
					outward = Sub(center, Add(c0, Scale(axis, t)));
				} else {
					++flipped;
					continue;
				}
				if (!(Dot(normal, outward) > 0.f)) {
					++flipped;
				}
			}
			return flipped;
		}

		bool NkRingTubeToEditMesh(const NkRingTubeMesh &mesh, NkEditMesh &out) {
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
