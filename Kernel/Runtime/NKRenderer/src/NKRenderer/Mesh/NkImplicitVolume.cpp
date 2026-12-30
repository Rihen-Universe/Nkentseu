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
			/**
			 * @brief L'amortissement du placement par erreur quadratique, par zéro de la case.
			 * @details Une direction que les plans fixent avec un poids sous 5 % du nombre de zéros reste près du point
			 *          moyen : les plans presque parallèles d'une surface douce ne tirent pas le sommet au loin.
			 */
			const float32 NK_IMPLICIT_QUADRIC_DAMPING = 0.05f;

			/** @brief Les douze arêtes d'une case, par leurs coins (bit 0 : +x, bit 1 : +y, bit 2 : +z). */
			const uint32 NK_IMPLICIT_CELL_EDGES[12][2] = {{0u, 1u}, {2u, 3u}, {4u, 5u}, {6u, 7u}, {0u, 2u}, {1u, 3u},
														   {4u, 6u}, {5u, 7u}, {0u, 4u}, {1u, 5u}, {2u, 6u}, {3u, 7u}};

			/** @brief Les six faces d'une case, par leurs quatre coins pris dans l'ordre du tour de la face. */
			const uint32 NK_IMPLICIT_CELL_FACES[6][4] = {{0u, 2u, 6u, 4u}, {1u, 3u, 7u, 5u}, {0u, 1u, 5u, 4u},
														  {2u, 3u, 7u, 6u}, {0u, 1u, 3u, 2u}, {4u, 5u, 7u, 6u}};

			/**
			 * @brief Les arêtes du tour de chaque face : l'arête k va du coin k au coin k + 1 de
			 * NK_IMPLICIT_CELL_FACES (indices dans NK_IMPLICIT_CELL_EDGES).
			 */
			const uint32 NK_IMPLICIT_FACE_EDGES[6][4] = {{4u, 10u, 6u, 8u}, {5u, 11u, 7u, 9u}, {0u, 9u, 2u, 8u},
														  {1u, 11u, 3u, 10u}, {0u, 5u, 1u, 4u}, {2u, 7u, 3u, 6u}};

			/** @brief Pas de composante : l'arête n'est pas traversée par la surface. */
			const uint8 NK_IMPLICIT_NO_SHEET = 0xFFu;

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
				// Deux chiffres au plus : les contre-épreuves 10 et 11 suivent les neuf premières.
				if (e[1] >= '0' && e[1] <= '9') {
					return (uint32)(e[0] - '0') * 10u + (uint32)(e[1] - '0');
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

			/** @brief x à la puissance e, pour x >= 0 (0 à la puissance 0 vaut 1). */
			float32 Power(float32 x, float32 e) {
				if (!(x > 0.f)) {
					return e == 0.f ? 1.f : 0.f;
				}
				if (e == 2.f) {
					return x * x;
				}
				if (e == 1.f) {
					return x;
				}
				if (e == 0.5f) {
					return math::NkSqrt(x);
				}
				return math::NkExp(e * math::NkLog(x));
			}

			/** @brief La plus petite taille d'une section de loft : sous elle, une interpolation qui déborde est bornée. */
			const float32 NK_IMPLICIT_LOFT_FLOOR = 1e-4f;

			/** @brief Une grandeur d'une section : 0 centre x, 1 centre y, 2 demi-largeur, 3 avant, 4 arrière. */
			float32 SectionValue(const NkImplicitLoftSection &section, uint32 which) {
				if (which == 0u) {
					return section.centerX;
				}
				if (which == 1u) {
					return section.centerY;
				}
				if (which == 2u) {
					return section.halfWidth;
				}
				if (which == 3u) {
					return section.frontDepth;
				}
				return section.backDepth;
			}

			/**
			 * @brief La pente d'une grandeur à la section i.
			 * @details Différences centrées sur un pas irrégulier (exactes sur un profil linéaire), d'un seul côté aux
			 *          deux bouts.
			 */
			float32 SectionSlope(const NkImplicitLoftSection *sections, uint32 count, uint32 i, uint32 which) {
				if (i == 0u || i + 1u >= count) {
					const uint32 low = i == 0u ? 0u : count - 2u;
					const float32 span = sections[low + 1u].position - sections[low].position;
					return (SectionValue(sections[low + 1u], which) - SectionValue(sections[low], which)) / span;
				}
				const float32 before = sections[i].position - sections[i - 1u].position;
				const float32 after = sections[i + 1u].position - sections[i].position;
				const float32 previous = SectionValue(sections[i - 1u], which);
				const float32 current = SectionValue(sections[i], which);
				const float32 next = SectionValue(sections[i + 1u], which);
				return (before * before * next + (after * after - before * before) * current - after * after * previous) /
					   (before * after * (before + after));
			}

			/** @brief Les cinq grandeurs d'un loft à la position t (bornée à ses sections), par Hermite cubique. */
			void LoftSample(const NkImplicitLoftSection *sections, uint32 count, float32 t, float32 *values) {
				uint32 i = 0u;
				while (i + 2u < count && t > sections[i + 1u].position) {
					++i;
				}
				const float32 t0 = sections[i].position;
				const float32 span = sections[i + 1u].position - t0;
				const float32 u = Max(0.f, Min(1.f, (t - t0) / span));
				const float32 u2 = u * u;
				const float32 u3 = u2 * u;
				const float32 h00 = 2.f * u3 - 3.f * u2 + 1.f;
				const float32 h10 = u3 - 2.f * u2 + u;
				const float32 h01 = -2.f * u3 + 3.f * u2;
				const float32 h11 = u3 - u2;
				for (uint32 which = 0u; which < 5u; ++which) {
					const float32 v0 = SectionValue(sections[i], which);
					const float32 v1 = SectionValue(sections[i + 1u], which);
					const float32 m0 = SectionSlope(sections, count, i, which);
					const float32 m1 = SectionSlope(sections, count, i + 1u, which);
					values[which] = h00 * v0 + h10 * span * m0 + h01 * v1 + h11 * span * m1;
				}
			}

			/**
			 * @brief Le profil d'un bout arrondi : la taille moyenne de la section du bout et son taux de fermeture.
			 * @details Le bout se ferme comme un cercle qui prolonge la pente de la section : à la distance d au-delà du
			 *          bout, chaque taille est multipliée par rho(d) = racine(1 + 2 s d - (d / m)^2), où m est la moyenne
			 *          des trois tailles du bout et s la pente relative vers le dehors (somme des pentes d'Hermite des
			 *          trois tailles sur somme des tailles, bornée à 0 : un bout qui s'ouvre se ferme en demi-ellipse).
			 *          rho(0) = 1 et rho'(0) = s : le bout prolonge le loft sans pli ni marche.
			 * @param sections Les sections du loft.
			 * @param count Leur nombre.
			 * @param atLast Vrai pour le bout de la dernière section, faux pour celui de la première.
			 * @param meanSize La moyenne des trois tailles de la section du bout (sortie).
			 * @param rate La pente relative vers le dehors, négative ou nulle (sortie).
			 * @return La longueur du bout, de la section jusqu'à sa pointe arrondie.
			 */
			float32 LoftEndProfile(const NkImplicitLoftSection *sections, uint32 count, bool atLast, float32 &meanSize,
								   float32 &rate) {
				const uint32 index = atLast ? count - 1u : 0u;
				float32 sizeSum = 0.f;
				float32 slopeSum = 0.f;
				for (uint32 which = 2u; which < 5u; ++which) {
					sizeSum += Max(SectionValue(sections[index], which), NK_IMPLICIT_LOFT_FLOOR);
					// La pente d'Hermite suit les positions croissantes : vers le dehors, elle change de signe au début.
					const float32 slope = SectionSlope(sections, count, index, which);
					slopeSum += atLast ? slope : -slope;
				}
				meanSize = sizeSum / 3.f;
				rate = Min(slopeSum / sizeSum, 0.f);
				const float32 scaled = meanSize * rate;
				return meanSize * (scaled + math::NkSqrt(scaled * scaled + 1.f));
			}

			/** @brief Le facteur rho(d) des tailles à la distance d au-delà d'un bout arrondi (0 à sa pointe et après). */
			float32 LoftEndShrink(float32 distance, float32 meanSize, float32 rate) {
				const float32 ratio = distance / meanSize;
				return math::NkSqrt(Max(1.f + 2.f * rate * distance - ratio * ratio, 0.f));
			}

			/**
			 * @brief La distance signée (approchée) à un loft.
			 * @details Dans le plan de la section : k0 = (u^n + v^n)^(1/n) avec u = |x - cx| / largeur et v = |y - cy| /
			 *          profondeur (avant ou arrière selon le côté), puis (k0 - 1) / |grad k0| ; le gradient est borné par
			 *          l'inverse de la plus grande taille, comme pour l'ellipsoïde. Le long du tube : coiffé comme un
			 *          cylindre (zéro exact, champ continu aux deux bouts), ou, pour un bout arrondi
			 *          (NkImplicitPrimitive::roundLastEnd, roundFirstEnd), prolongé par la section du bout dont les
			 *          tailles se ferment selon LoftEndShrink jusqu'à la pointe.
			 */
			float32 LoftDistance(const NkImplicitVolume &volume, const NkImplicitPrimitive &primitive, const NkVec3f &p,
								 uint32 mutation) {
				const NkImplicitLoftSection *sections = &volume.loftSections[primitive.sectionFirst];
				const uint32 count = primitive.sectionCount;
				const NkVec3f offset = Sub(p, primitive.a);
				const float32 x = Dot(offset, Unit(primitive.axes[0]));
				const float32 y = Dot(offset, Unit(primitive.axes[1]));
				const float32 z = Dot(offset, Unit(primitive.axes[2]));
				float32 first = sections[0].position;
				float32 last = sections[count - 1u].position;
				float32 values[5];
				LoftSample(sections, count, Max(first, Min(last, z)), values);
				// Au-delà d'un bout arrondi, la section du bout se referme ; la coiffe recule jusqu'à la pointe.
				float32 shrink = 1.f;
				if (mutation != 11u && (primitive.roundLastEnd || primitive.roundFirstEnd)) {
					float32 meanSize = 0.f;
					float32 rate = 0.f;
					if (primitive.roundLastEnd) {
						const float32 length = LoftEndProfile(sections, count, true, meanSize, rate);
						if (z > last) {
							shrink = LoftEndShrink(z - last, meanSize, rate);
						}
						last += length;
					}
					if (primitive.roundFirstEnd) {
						const float32 length = LoftEndProfile(sections, count, false, meanSize, rate);
						if (z < first) {
							shrink = LoftEndShrink(first - z, meanSize, rate);
						}
						first -= length;
					}
				}
				const float32 width = Max(values[2] * shrink, NK_IMPLICIT_LOFT_FLOOR);
				const float32 front = Max(values[3] * shrink, NK_IMPLICIT_LOFT_FLOOR);
				const float32 back = mutation == 4u ? front : Max(values[4] * shrink, NK_IMPLICIT_LOFT_FLOOR);
				const float32 dy = y - values[1];
				const float32 depth = dy < 0.f ? front : back;
				const float32 u = Abs(x - values[0]) / width;
				const float32 v = Abs(dy) / depth;
				const float32 n = primitive.exponent;
				const float32 k0 = Max(Power(Power(u, n) + Power(v, n), 1.f / n), 1e-6f);
				const float32 gu = Power(u, n - 1.f) / width;
				const float32 gv = Power(v, n - 1.f) / depth;
				float32 slope = math::NkSqrt(gu * gu + gv * gv) / Power(k0, n - 1.f);
				slope = Max(slope, 1.f / Max(width, depth));
				const float32 radial = (k0 - 1.f) / slope;
				const float32 axial = Max(first - z, z - last);
				const float32 outRadial = Max(radial, 0.f);
				const float32 outAxial = Max(axial, 0.f);
				return Min(Max(radial, axial), 0.f) + math::NkSqrt(outRadial * outRadial + outAxial * outAxial);
			}

			/**
			 * @brief La boîte d'un loft dans son propre repère, et ses tailles extrêmes.
			 * @details Les sections sont lues entre elles (huit pas par intervalle) : une interpolation qui déborde reste
			 *          dans la boîte.
			 */
			void LoftLocalBox(const NkImplicitVolume &volume, const NkImplicitPrimitive &primitive, float32 *low,
							  float32 *high, float32 &smallest, float32 &largest) {
				const NkImplicitLoftSection *sections = &volume.loftSections[primitive.sectionFirst];
				const uint32 count = primitive.sectionCount;
				const float32 first = sections[0].position;
				const float32 last = sections[count - 1u].position;
				const uint32 samples = (count - 1u) * 8u;
				for (uint32 s = 0u; s <= samples; ++s) {
					const float32 t = first + (last - first) * (float32)s / (float32)samples;
					float32 values[5];
					LoftSample(sections, count, t, values);
					const float32 width = Max(values[2], NK_IMPLICIT_LOFT_FLOOR);
					const float32 front = Max(values[3], NK_IMPLICIT_LOFT_FLOOR);
					const float32 back = Max(values[4], NK_IMPLICIT_LOFT_FLOOR);
					const float32 lowX = values[0] - width;
					const float32 highX = values[0] + width;
					const float32 lowY = values[1] - front;
					const float32 highY = values[1] + back;
					const float32 small = Min(width, Min(front, back));
					const float32 large = Max(width, Max(front, back));
					if (s == 0u) {
						low[0] = lowX;
						high[0] = highX;
						low[1] = lowY;
						high[1] = highY;
						smallest = small;
						largest = large;
					} else {
						low[0] = Min(low[0], lowX);
						high[0] = Max(high[0], highX);
						low[1] = Min(low[1], lowY);
						high[1] = Max(high[1], highY);
						smallest = Min(smallest, small);
						largest = Max(largest, large);
					}
				}
				low[2] = first;
				high[2] = last;
				// Un bout arrondi prolonge le loft jusqu'à sa pointe (sans la contre-épreuve 11, qui le coiffe à plat).
				if (Mutation() != 11u) {
					float32 meanSize = 0.f;
					float32 rate = 0.f;
					if (primitive.roundLastEnd) {
						high[2] = last + LoftEndProfile(sections, count, true, meanSize, rate);
					}
					if (primitive.roundFirstEnd) {
						low[2] = first - LoftEndProfile(sections, count, false, meanSize, rate);
					}
				}
			}

			float32 PrimitiveDistance(const NkImplicitVolume &volume, const NkImplicitPrimitive &primitive, const NkVec3f &p,
									  uint32 mutation) {
				if (primitive.shape == NkImplicitShape::NK_ImplicitShape_Ellipsoid) {
					return EllipsoidDistance(primitive, p);
				}
				if (primitive.shape == NkImplicitShape::NK_ImplicitShape_Loft) {
					return LoftDistance(volume, primitive, p, mutation);
				}
				return CapsuleDistance(primitive, p);
			}

			/** @brief Vrai si le repère est aplati (trois axes presque dans un même plan). */
			bool IsFlatFrame(const NkImplicitPrimitive &primitive) {
				const NkVec3f u = Unit(primitive.axes[0]);
				const NkVec3f v = Unit(primitive.axes[1]);
				const NkVec3f w = Unit(primitive.axes[2]);
				return Abs(Dot(Cross(u, v), w)) < 1e-3f;
			}

			/** @brief Le refus d'un volume mal formé, ou nullptr s'il est bien formé. */
			const char *DegenerateReason(const NkImplicitVolume &volume, const NkImplicitPrimitive &primitive) {
				const char *broken = "volume dégénéré : rayon, demi-axe ou repère nul, ou fondu négatif";
				if (primitive.blend < 0.f) {
					return broken;
				}
				if (primitive.shape == NkImplicitShape::NK_ImplicitShape_Ellipsoid) {
					if (!(primitive.halfAxes.x > 0.f) || !(primitive.halfAxes.y > 0.f) ||
						!(primitive.halfAxes.z > 0.f)) {
						return broken;
					}
					return IsFlatFrame(primitive) ? broken : nullptr;
				}
				if (primitive.shape == NkImplicitShape::NK_ImplicitShape_Loft) {
					const char *loft = "loft mal formé : moins de deux sections, hors de la table, positions non "
									   "croissantes, taille nulle, exposant sous 1 ou repère aplati";
					const usize available = volume.loftSections.Size();
					if (primitive.sectionCount < 2u || (usize)primitive.sectionFirst >= available ||
						(usize)primitive.sectionCount > available - (usize)primitive.sectionFirst) {
						return loft;
					}
					if (!(primitive.exponent >= 1.f) || IsFlatFrame(primitive)) {
						return loft;
					}
					for (uint32 i = 0u; i < primitive.sectionCount; ++i) {
						const NkImplicitLoftSection &section = volume.loftSections[primitive.sectionFirst + i];
						if (!(section.halfWidth > 0.f) || !(section.frontDepth > 0.f) || !(section.backDepth > 0.f)) {
							return loft;
						}
						if (i > 0u && !(section.position > volume.loftSections[primitive.sectionFirst + i - 1u].position)) {
							return loft;
						}
					}
					return nullptr;
				}
				return (!(primitive.radiusA > 0.f) || !(primitive.radiusB > 0.f)) ? broken : nullptr;
			}

			/**
			 * @brief Ce qui permet d'écarter un volume d'un point sans l'évaluer : une borne basse de sa distance.
			 * @details Sphère (capsule, ellipsoïde) : distance >= (|p - c| - R) * ratio, hors de la sphère ; la capsule
			 *          (ratio 1) la vérifie partout, l'ellipsoïde approché avec ratio = petit / grand demi-axe.
			 *          Boîte (loft) : au-delà d'un bout, distance >= l'excès le long du tube ; à côté de la boîte, distance
			 *          >= écart * plus petite taille / (racine de 2 * plus grande taille).
			 */
			struct NkImplicitCullBound {
					/** @brief 0 = jamais écarté (intersection), 1 = sphère, 2 = boîte de loft. */
					uint32 kind = 0u;
					/** @brief Sphère : le centre. */
					NkVec3f center = {0.f, 0.f, 0.f};
					/** @brief Sphère : le rayon englobant. */
					float32 radius = 0.f;
					/** @brief Le facteur de la borne basse (1 pour une distance exacte). */
					float32 ratio = 1.f;
					/** @brief Boîte : le coin bas dans le repère du loft. */
					float32 low[3] = {0.f, 0.f, 0.f};
					/** @brief Boîte : le coin haut dans le repère du loft. */
					float32 high[3] = {0.f, 0.f, 0.f};
			};

			/** @brief Les bornes de tous les volumes d'une forme (une fois par maillage). */
			void PrepareCulling(const NkImplicitVolume &volume, NkVector<NkImplicitCullBound> &bounds) {
				const usize count = volume.primitives.Size();
				bounds.Resize(count);
				for (usize i = 0u; i < count; ++i) {
					const NkImplicitPrimitive &primitive = volume.primitives[i];
					NkImplicitCullBound bound;
					if (i != 0u && primitive.operation == NkImplicitOperation::NK_ImplicitOperation_Intersect) {
						bounds[i] = bound;
						continue;
					}
					if (primitive.shape == NkImplicitShape::NK_ImplicitShape_Capsule) {
						bound.kind = 1u;
						bound.center = Scale(Add(primitive.a, primitive.b), 0.5f);
						bound.radius = Length(Sub(primitive.b, primitive.a)) * 0.5f + Max(primitive.radiusA, primitive.radiusB);
						bound.ratio = 1.f;
					} else if (primitive.shape == NkImplicitShape::NK_ImplicitShape_Ellipsoid) {
						const NkVec3f &r = primitive.halfAxes;
						bound.kind = 1u;
						bound.center = primitive.a;
						bound.radius = Max(r.x, Max(r.y, r.z));
						bound.ratio = Min(r.x, Min(r.y, r.z)) / bound.radius;
					} else {
						float32 smallest = 0.f;
						float32 largest = 0.f;
						LoftLocalBox(volume, primitive, bound.low, bound.high, smallest, largest);
						bound.kind = 2u;
						// 0,9 : une marge contre les arrondis de la borne, jamais un écart de trop.
						bound.ratio = 0.9f * smallest / (1.41421356f * largest);
					}
					bounds[i] = bound;
				}
			}

			/**
			 * @brief Vrai si le volume ne peut pas descendre sous le seuil en p (sa distance dépasse `threshold`).
			 * @details Sous la contre-épreuve 5, la taille du volume est oubliée : la borne devient la distance au centre.
			 */
			bool FartherThan(const NkImplicitCullBound &bound, const NkImplicitPrimitive &primitive, const NkVec3f &p,
							 float32 threshold, uint32 mutation) {
				if (bound.kind == 1u) {
					const NkVec3f d = Sub(p, bound.center);
					const float32 s2 = Dot(d, d);
					if (mutation == 5u) {
						return threshold < 0.f || s2 > threshold * threshold;
					}
					if (bound.ratio >= 1.f) {
						// Capsule : distance >= s - R partout.
						const float32 limit = bound.radius + threshold;
						return limit < 0.f || s2 > limit * limit;
					}
					// Ellipsoïde : la borne ne vaut que hors de la sphère englobante.
					const float32 limit = bound.radius + Max(threshold, 0.f) / bound.ratio;
					return s2 > limit * limit;
				}
				if (bound.kind == 2u) {
					const NkVec3f offset = Sub(p, primitive.a);
					const float32 local[3] = {Dot(offset, Unit(primitive.axes[0])), Dot(offset, Unit(primitive.axes[1])),
											  Dot(offset, Unit(primitive.axes[2]))};
					const float32 axial = Max(bound.low[2] - local[2], local[2] - bound.high[2]);
					const float32 aside = Max(Max(bound.low[0] - local[0], local[0] - bound.high[0]),
											  Max(bound.low[1] - local[1], local[1] - bound.high[1]));
					// Dans la boîte, le loft peut être négatif : aucune borne, il est évalué.
					if (axial <= 0.f && aside <= 0.f) {
						return false;
					}
					const float32 lower = Max(axial, Max(aside, 0.f) * bound.ratio);
					return lower > threshold;
				}
				return false;
			}

			/**
			 * @brief Le champ en un point, la contre-épreuve étant déjà lue.
			 * @details La variable d'environnement se lit UNE fois par maillage, pas une fois par point : un maillage
			 *          évalue le champ des millions de fois.
			 */
			float32 Field(const NkImplicitVolume &volume, const NkVec3f &p, uint32 *region, uint32 mutation,
						  const NkImplicitCullBound *cull) {
				const bool sharp = mutation == 2u;
				// Une marge de dix microns contre les arrondis : un volume écarté ne change jamais le champ.
				const float32 margin = 1e-5f;
				float32 field = NK_IMPLICIT_FAR;
				float32 nearest = NK_IMPLICIT_FAR;
				uint32 nearestRegion = 0u;
				const usize count = volume.primitives.Size();
				for (usize i = 0u; i < count; ++i) {
					const NkImplicitPrimitive &primitive = volume.primitives[i];
					const float32 blend = sharp ? 0.f : primitive.blend;
					NkImplicitOperation operation = primitive.operation;
					if (i == 0u) {
						operation = NkImplicitOperation::NK_ImplicitOperation_Union;
					}
					if (cull && field < NK_IMPLICIT_FAR) {
						// Union : sans effet si sa distance dépasse f + k et le plus proche ; soustraction : si elle
						// dépasse -f + k (le creux n'atteint pas la surface).
						if (operation == NkImplicitOperation::NK_ImplicitOperation_Union &&
							FartherThan(cull[i], primitive, p, Max(field + blend, nearest) + margin, mutation)) {
							continue;
						}
						if (operation == NkImplicitOperation::NK_ImplicitOperation_Subtract &&
							FartherThan(cull[i], primitive, p, -field + blend + margin, mutation)) {
							continue;
						}
						// Épaississement : son poids est nul à plus d'un demi-passage hors de son volume.
						if (operation == NkImplicitOperation::NK_ImplicitOperation_Thicken &&
							FartherThan(cull[i], primitive, p, 0.5f * blend + margin, mutation)) {
							continue;
						}
					}
					const float32 distance = PrimitiveDistance(volume, primitive, p, mutation);
					if (operation == NkImplicitOperation::NK_ImplicitOperation_Union) {
						// La région : le dernier volume d'ajout qui passe SOUS le champ qu'il rejoint, celui qui fait la
						// surface à cet endroit. Un creux posé après ne la lui retire pas, et un globe posé dans une fente
						// creusée reprend la sienne (le plus enfoncé de tous, l'ancienne règle, la laissait à la
						// paupière). La contre-épreuve 6 remet l'ancienne règle.
						const bool owns = mutation == 6u ? distance < nearest : distance < field;
						if (owns) {
							nearestRegion = primitive.region;
						}
						if (distance < nearest) {
							nearest = distance;
						}
						field = NkImplicitSmoothUnion(field, distance, blend);
					} else if (operation == NkImplicitOperation::NK_ImplicitOperation_Subtract) {
						if (mutation == 3u) {
							continue;
						}
						// Creuser, c'est intersecter avec l'extérieur du volume : max(f, -d) = -min(-f, d).
						field = -NkImplicitSmoothUnion(-field, distance, blend);
					} else if (operation == NkImplicitOperation::NK_ImplicitOperation_Intersect) {
						field = -NkImplicitSmoothUnion(-field, -distance, blend);
					} else {
						if (mutation == 9u) {
							continue;
						}
						// La couche : pleine à plus d'un demi-passage dedans, nulle à plus d'un demi-passage dehors.
						float32 weight = distance < 0.f ? 1.f : 0.f;
						if (blend > 0.f) {
							const float32 t = Max(0.f, Min(1.f, 0.5f - distance / blend));
							weight = t * t * (3.f - 2.f * t);
						}
						field -= primitive.thickness * weight;
					}
				}
				if (region) {
					*region = nearestRegion;
				}
				return field;
			}

			/** @brief Le gradient du champ par différences centrées, la contre-épreuve étant déjà lue. */
			NkVec3f FieldGradient(const NkImplicitVolume &volume, const NkVec3f &p, float32 step, uint32 mutation,
								  const NkImplicitCullBound *cull) {
				const float32 e = step > 0.f ? step : 1e-3f;
				const float32 dx = Field(volume, V3(p.x + e, p.y, p.z), nullptr, mutation, cull) -
								   Field(volume, V3(p.x - e, p.y, p.z), nullptr, mutation, cull);
				const float32 dy = Field(volume, V3(p.x, p.y + e, p.z), nullptr, mutation, cull) -
								   Field(volume, V3(p.x, p.y - e, p.z), nullptr, mutation, cull);
				const float32 dz = Field(volume, V3(p.x, p.y, p.z + e), nullptr, mutation, cull) -
								   Field(volume, V3(p.x, p.y, p.z - e), nullptr, mutation, cull);
				const float32 scale = 0.5f / e;
				return V3(dx * scale, dy * scale, dz * scale);
			}

			/** @brief Ramène un point sur f = 0 par des pas de Newton le long du gradient, bornés à un pas de grille.
			 */
			NkVec3f Project(const NkImplicitVolume &volume, const NkVec3f &start, uint32 steps, float32 cellSize,
							uint32 mutation, const NkImplicitCullBound *cull) {
				NkVec3f p = start;
				const float32 gradientStep = cellSize * 0.01f;
				for (uint32 s = 0u; s < steps; ++s) {
					const float32 value = Field(volume, p, nullptr, mutation, cull);
					const NkVec3f gradient = FieldGradient(volume, p, gradientStep, mutation, cull);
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

			/**
			 * @brief Le départ d'un sommet au minimum de l'erreur quadratique des plans tangents aux zéros de sa case.
			 * @details Chaque arête traversée donne un zéro q (interpolé entre ses deux coins) et la normale n du champ
			 *          en q. Le point cherché minimise la somme des (n . (x - q))^2, amortie vers le point moyen c des
			 *          zéros : x = c + d avec (N + lambda I) d = r, N = somme des n n^T, r = somme des n (n . (q - c)).
			 *          Une direction que les plans ne fixent pas (le long d'une arête vive, ou partout sur une face
			 *          plate) garde le point moyen. Le système est symétrique défini positif (lambda > 0) : il se
			 * résout par ses cofacteurs. Le point est ensuite ramené dans sa case (sauf contre-épreuve 8). Tout se
			 *          calcule en unités de case, où les coins valent 0 ou 1.
			 * @param volume La forme.
			 * @param corners Les valeurs du champ aux huit coins (bit 0 : +x, bit 1 : +y, bit 2 : +z), de signes mêlés.
			 * @param cellLow Le coin minimal de la case, en coordonnées monde.
			 * @param h Le pas de la grille.
			 * @param mutation La contre-épreuve lue (7 : normales ignorées ; 8 : pas de borne à la case).
			 * @param cull Les bornes de l'écart des volumes lointains, ou nullptr.
			 * @return Le départ du sommet, en coordonnées monde.
			 */
			NkVec3f QuadricVertex(const NkImplicitVolume &volume, const float32 *corners, const NkVec3f &cellLow,
								  float32 h, uint32 mutation, const NkImplicitCullBound *cull) {
				NkVec3f zeros[12];
				uint32 count = 0u;
				NkVec3f mass = V3(0.f, 0.f, 0.f);
				for (uint32 edge = 0u; edge < 12u; ++edge) {
					const uint32 from = NK_IMPLICIT_CELL_EDGES[edge][0];
					const uint32 to = NK_IMPLICIT_CELL_EDGES[edge][1];
					const float32 a = corners[from];
					const float32 b = corners[to];
					if ((a < 0.f) == (b < 0.f)) {
						continue;
					}
					const float32 t = a / (a - b);
					const NkVec3f start =
						V3((float32)(from & 1u), (float32)((from >> 1u) & 1u), (float32)((from >> 2u) & 1u));
					const NkVec3f end = V3((float32)(to & 1u), (float32)((to >> 1u) & 1u), (float32)((to >> 2u) & 1u));
					zeros[count] = Add(start, Scale(Sub(end, start), t));
					mass = Add(mass, zeros[count]);
					++count;
				}
				// Des coins de signes mêlés ont toujours une arête qui change de signe ; la garde protège la division.
				if (count == 0u) {
					return Add(cellLow, V3(0.5f * h, 0.5f * h, 0.5f * h));
				}
				mass = Scale(mass, 1.f / (float32)count);

				// N + lambda I, symétrique : six termes ; puis le second membre r.
				const float32 lambda = NK_IMPLICIT_QUADRIC_DAMPING * (float32)count;
				float32 nxx = lambda;
				float32 nxy = 0.f;
				float32 nxz = 0.f;
				float32 nyy = lambda;
				float32 nyz = 0.f;
				float32 nzz = lambda;
				NkVec3f r = V3(0.f, 0.f, 0.f);
				if (mutation != 7u) {
					const float32 gradientStep = h * 0.01f;
					for (uint32 i = 0u; i < count; ++i) {
						const NkVec3f world = Add(cellLow, Scale(zeros[i], h));
						const NkVec3f n = Unit(FieldGradient(volume, world, gradientStep, mutation, cull));
						nxx += n.x * n.x;
						nxy += n.x * n.y;
						nxz += n.x * n.z;
						nyy += n.y * n.y;
						nyz += n.y * n.z;
						nzz += n.z * n.z;
						r = Add(r, Scale(n, Dot(n, Sub(zeros[i], mass))));
					}
				}
				const float32 cxx = nyy * nzz - nyz * nyz;
				const float32 cxy = nxz * nyz - nxy * nzz;
				const float32 cxz = nxy * nyz - nxz * nyy;
				const float32 cyy = nxx * nzz - nxz * nxz;
				const float32 cyz = nxy * nxz - nxx * nyz;
				const float32 czz = nxx * nyy - nxy * nxy;
				const float32 det = nxx * cxx + nxy * cxy + nxz * cxz;
				NkVec3f x = mass;
				// Le déterminant vaut au moins lambda^3 : la garde ne sert qu'à un gradient non fini.
				if (det > 1e-12f) {
					const float32 inverse = 1.f / det;
					x.x += (cxx * r.x + cxy * r.y + cxz * r.z) * inverse;
					x.y += (cxy * r.x + cyy * r.y + cyz * r.z) * inverse;
					x.z += (cxz * r.x + cyz * r.y + czz * r.z) * inverse;
				}
				// Dans sa case : un sommet qui en sort croiserait ceux des cases voisines et replierait leurs quads.
				if (mutation != 8u) {
					x.x = Max(0.f, Min(1.f, x.x));
					x.y = Max(0.f, Min(1.f, x.y));
					x.z = Max(0.f, Min(1.f, x.z));
				}
				return Add(cellLow, Scale(x, h));
			}

			/** @brief La racine d'une arête dans la forêt des nappes d'une case (avec raccourci du chemin). */
			uint8 SheetRoot(uint8 *parent, uint8 edge) {
				while (parent[edge] != edge) {
					parent[edge] = parent[parent[edge]];
					edge = parent[edge];
				}
				return edge;
			}

			/**
			 * @brief Les nappes d'une case : ses arêtes traversées, reliées face par face comme le contour d'un cube
			 * marchant.
			 * @details Sur une face, deux arêtes traversées sont reliées par un segment de la surface. Une face à quatre
			 *          arêtes traversées (deux coins dedans en diagonale) est ambiguë : le décideur asymptotique la
			 *          tranche par la valeur au col de l'interpolation bilinéaire, qui est négative (les deux coins dedans
			 *          se rejoignent) quand le produit des coins dedans dépasse celui des coins dehors. La règle ne lit que
			 *          les quatre valeurs de la face : les deux cases qui la partagent la tranchent de la même façon, ce
			 *          qui garde le maillage dual sans arête non variété. Chaque nappe reçoit son propre sommet : une fente
			 *          ou un coin plus fin qu'une case n'y colle plus ses deux bords en un seul sommet.
			 * @param corners Les valeurs du champ aux huit coins (bit 0 : +x, bit 1 : +y, bit 2 : +z).
			 * @param edgeSheet La nappe de chaque arête, numérotée dans l'ordre des arêtes, ou NK_IMPLICIT_NO_SHEET
			 *        pour une arête non traversée (sortie, douze cases).
			 * @return Le nombre de nappes (0 pour une case que la surface ne traverse pas).
			 */
			uint32 CellSheets(const float32 *corners, uint8 *edgeSheet) {
				uint8 parent[12];
				bool crossed[12];
				for (uint32 edge = 0u; edge < 12u; ++edge) {
					parent[edge] = (uint8)edge;
					const float32 a = corners[NK_IMPLICIT_CELL_EDGES[edge][0]];
					const float32 b = corners[NK_IMPLICIT_CELL_EDGES[edge][1]];
					crossed[edge] = (a < 0.f) != (b < 0.f);
				}
				for (uint32 face = 0u; face < 6u; ++face) {
					uint8 ends[4];
					uint32 crossings = 0u;
					for (uint32 k = 0u; k < 4u; ++k) {
						const uint32 edge = NK_IMPLICIT_FACE_EDGES[face][k];
						if (crossed[edge]) {
							ends[crossings] = (uint8)edge;
							++crossings;
						}
					}
					if (crossings == 2u) {
						parent[SheetRoot(parent, ends[0])] = SheetRoot(parent, ends[1]);
						continue;
					}
					if (crossings != 4u) {
						continue;
					}
					// Le coin `inner` et le coin `inner + 2` sont dedans ; on isole soit eux, soit les deux autres.
					const uint32 *ring = NK_IMPLICIT_CELL_FACES[face];
					const uint32 inner = corners[ring[0]] < 0.f ? 0u : 1u;
					const float32 insideProduct = corners[ring[inner]] * corners[ring[inner + 2u]];
					const float32 outsideProduct = corners[ring[inner + 1u]] * corners[ring[(inner + 3u) % 4u]];
					const uint32 isolated = insideProduct > outsideProduct ? inner + 1u : inner;
					// Le coin m touche les arêtes m - 1 et m du tour de la face.
					for (uint32 m = isolated; m <= isolated + 2u; m += 2u) {
						const uint8 before = (uint8)NK_IMPLICIT_FACE_EDGES[face][(m + 3u) % 4u];
						const uint8 after = (uint8)NK_IMPLICIT_FACE_EDGES[face][m % 4u];
						parent[SheetRoot(parent, before)] = SheetRoot(parent, after);
					}
				}
				uint8 rootSheet[12];
				for (uint32 edge = 0u; edge < 12u; ++edge) {
					rootSheet[edge] = NK_IMPLICIT_NO_SHEET;
				}
				uint32 sheets = 0u;
				for (uint32 edge = 0u; edge < 12u; ++edge) {
					edgeSheet[edge] = NK_IMPLICIT_NO_SHEET;
					if (!crossed[edge]) {
						continue;
					}
					const uint8 root = SheetRoot(parent, (uint8)edge);
					if (rootSheet[root] == NK_IMPLICIT_NO_SHEET) {
						rootSheet[root] = (uint8)sheets;
						++sheets;
					}
					edgeSheet[edge] = rootSheet[root];
				}
				return sheets;
			}

			/**
			 * @brief Le départ du sommet d'une nappe : le point moyen des zéros interpolés sur ses arêtes (le centre de
			 * la case serait à égale distance des deux nappes et pourrait partir sur l'autre).
			 * @param corners Les valeurs du champ aux huit coins de la case.
			 * @param edgeSheet La nappe de chaque arête (CellSheets).
			 * @param sheet La nappe dont on veut le départ, ou NK_IMPLICIT_NO_SHEET pour tous les zéros de la case.
			 * @param cellLow Le coin minimal de la case, en coordonnées monde.
			 * @param h Le pas de la grille.
			 * @return Le départ, en coordonnées monde.
			 */
			NkVec3f SheetStart(const float32 *corners, const uint8 *edgeSheet, uint32 sheet, const NkVec3f &cellLow,
							   float32 h) {
				NkVec3f sum = V3(0.f, 0.f, 0.f);
				uint32 zeros = 0u;
				for (uint32 edge = 0u; edge < 12u; ++edge) {
					// NK_IMPLICIT_NO_SHEET comme nappe voulue : tous les zéros de la case (un seul sommet pour elle).
					if (edgeSheet[edge] == NK_IMPLICIT_NO_SHEET ||
						(sheet != (uint32)NK_IMPLICIT_NO_SHEET && edgeSheet[edge] != (uint8)sheet)) {
						continue;
					}
					const uint32 from = NK_IMPLICIT_CELL_EDGES[edge][0];
					const uint32 to = NK_IMPLICIT_CELL_EDGES[edge][1];
					const float32 t = corners[from] / (corners[from] - corners[to]);
					const NkVec3f start =
						V3((float32)(from & 1u), (float32)((from >> 1u) & 1u), (float32)((from >> 2u) & 1u));
					const NkVec3f end = V3((float32)(to & 1u), (float32)((to >> 1u) & 1u), (float32)((to >> 2u) & 1u));
					sum = Add(sum, Add(start, Scale(Sub(end, start), t)));
					++zeros;
				}
				// Une nappe a toujours au moins deux arêtes ; la garde protège la division.
				const NkVec3f local = zeros > 0u ? Scale(sum, 1.f / (float32)zeros) : V3(0.5f, 0.5f, 0.5f);
				return Add(cellLow, Scale(local, h));
			}

			/** @brief La grille des valeurs du champ, lue par case. */
			struct NkImplicitGrid {
					/** @brief Les valeurs aux nœuds, x d'abord, puis y, puis z. */
					const float32 *values = nullptr;
					/** @brief Le nombre de cases selon x. */
					uint32 cellsX = 0u;
					/** @brief Le nombre de cases selon y. */
					uint32 cellsY = 0u;
					/** @brief Le nombre de nœuds d'une rangée (selon x). */
					uint32 rowNodes = 0u;
					/** @brief Le nombre de nœuds d'une tranche (plan x, y). */
					uint32 sliceNodes = 0u;

					/** @brief Les huit valeurs aux coins de la case (i, j, k) (bit 0 : +x, bit 1 : +y, bit 2 : +z). */
					void Corners(uint32 i, uint32 j, uint32 k, float32 *corners) const {
						for (uint32 corner = 0u; corner < 8u; ++corner) {
							corners[corner] = values[(usize)(i + (corner & 1u)) +
													 (usize)rowNodes * (usize)(j + ((corner >> 1u) & 1u)) +
													 (usize)sliceNodes * (usize)(k + ((corner >> 2u) & 1u))];
						}
					}

					/** @brief L'indice de la case (i, j, k). */
					usize Cell(uint32 i, uint32 j, uint32 k) const {
						return (usize)i + (usize)cellsX * ((usize)j + (usize)cellsY * (usize)k);
					}
			};

			/**
			 * @brief Le sommet que la case (i, j, k) donne au quad d'une de ses arêtes : le premier de la case, ou celui
			 * de la nappe de cette arête quand la case en a plusieurs.
			 * @param edge L'arête, dans la numérotation de NK_IMPLICIT_CELL_EDGES.
			 */
			uint32 SheetVertex(const NkImplicitGrid &grid, const NkVector<uint32> &cellVertex,
							   const NkVector<uint8> &cellSheets, uint32 i, uint32 j, uint32 k, uint32 edge) {
				const usize cell = grid.Cell(i, j, k);
				if (cellSheets[cell] <= 1u) {
					return cellVertex[cell];
				}
				float32 corners[8];
				grid.Corners(i, j, k, corners);
				uint8 edgeSheet[12];
				CellSheets(corners, edgeSheet);
				return cellVertex[cell] + (uint32)edgeSheet[edge];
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
						   NkVector<uint32> &counts, uint32 mutation, const NkImplicitCullBound *cull) {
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
					const NkVec3f normal = Unit(FieldGradient(volume, mesh.positions[v], gradientStep, mutation, cull));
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

			/** @brief Vrai si la face f regarde contre le gradient du champ en son centre (une face retournée). */
			bool FaceFlipped(const NkImplicitVolume &volume, const NkImplicitMesh &mesh, usize f, uint32 mutation,
							 const NkImplicitCullBound *cull) {
				const NkVec3f &p0 = mesh.positions[mesh.quads[f * 4u + 0u]];
				const NkVec3f &p1 = mesh.positions[mesh.quads[f * 4u + 1u]];
				const NkVec3f &p2 = mesh.positions[mesh.quads[f * 4u + 2u]];
				const NkVec3f &p3 = mesh.positions[mesh.quads[f * 4u + 3u]];
				const NkVec3f d0 = Sub(p2, p0);
				const NkVec3f d1 = Sub(p3, p1);
				const NkVec3f normal = V3(d0.y * d1.z - d0.z * d1.y, d0.z * d1.x - d0.x * d1.z, d0.x * d1.y - d0.y * d1.x);
				const NkVec3f center = Scale(Add(Add(p0, p1), Add(p2, p3)), 0.25f);
				const NkVec3f gradient = FieldGradient(volume, center, mesh.cellSize * 0.01f, mutation, cull);
				return !(Dot(normal, gradient) > 0.f);
			}

			/**
			 * @brief Remet dans leur case les sommets des faces retournées, puis les rapproche de f = 0 sans en sortir.
			 * @details Une face naît d'une arête de grille traversée, entre les quatre cases qui la bordent : tant que
			 *          ses quatre sommets restent chacun dans sa case, elle tourne dans le bon sens autour de cette
			 *          arête. Une reprojection libre, elle, peut tirer plusieurs sommets voisins sur le même pli (le
			 *          coin d'une paupière contre le globe, le bout d'une fente, le bord d'une couche) : la face s'y
			 *          écrase et se retourne. Seuls les sommets des faces retournées sont repris : ils repartent du
			 *          point moyen des zéros de leur nappe et descendent le gradient par pas de Newton bornés à leur
			 *          case. Jusqu'à quatre passes : les voisins d'un sommet repris peuvent à leur tour se montrer.
			 * @param vertexCell La case de chaque sommet.
			 * @param vertexSheet La nappe de chaque sommet (NK_IMPLICIT_NO_SHEET : tous les zéros de sa case).
			 */
			void RepairFlipped(const NkImplicitVolume &volume, const NkImplicitGrid &grid, const NkVec3f &low, float32 h,
							   const NkVector<uint32> &vertexCell, const NkVector<uint8> &vertexSheet,
							   NkImplicitMesh &mesh, uint32 steps, uint32 mutation, const NkImplicitCullBound *cull) {
				const usize vertexCount = mesh.positions.Size();
				const usize faceCount = mesh.quads.Size() / 4u;
				NkVector<uint8> marked;
				marked.Resize(vertexCount);
				const float32 gradientStep = h * 0.01f;
				for (uint32 pass = 0u; pass < 4u; ++pass) {
					for (usize v = 0u; v < vertexCount; ++v) {
						marked[v] = 0u;
					}
					uint32 flipped = 0u;
					for (usize f = 0u; f < faceCount; ++f) {
						if (!FaceFlipped(volume, mesh, f, mutation, cull)) {
							continue;
						}
						++flipped;
						for (uint32 k = 0u; k < 4u; ++k) {
							marked[mesh.quads[f * 4u + k]] = 1u;
						}
					}
					if (flipped == 0u) {
						return;
					}
					for (usize v = 0u; v < vertexCount; ++v) {
						if (marked[v] == 0u) {
							continue;
						}
						const uint32 cell = vertexCell[v];
						const uint32 i = cell % grid.cellsX;
						const uint32 j = (cell / grid.cellsX) % grid.cellsY;
						const uint32 k = cell / (grid.cellsX * grid.cellsY);
						float32 corners[8];
						grid.Corners(i, j, k, corners);
						uint8 edgeSheet[12];
						CellSheets(corners, edgeSheet);
						const NkVec3f cellLow = V3(low.x + h * (float32)i, low.y + h * (float32)j, low.z + h * (float32)k);
						const NkVec3f cellHigh = Add(cellLow, V3(h, h, h));
						NkVec3f p = SheetStart(corners, edgeSheet, vertexSheet[v], cellLow, h);
						for (uint32 s = 0u; s < steps; ++s) {
							const float32 value = Field(volume, p, nullptr, mutation, cull);
							const NkVec3f gradient = FieldGradient(volume, p, gradientStep, mutation, cull);
							const float32 slope2 = Dot(gradient, gradient);
							if (slope2 < 1e-12f) {
								break;
							}
							p = Sub(p, Scale(gradient, value / slope2));
							p = V3(Max(cellLow.x, Min(cellHigh.x, p.x)), Max(cellLow.y, Min(cellHigh.y, p.y)),
								   Max(cellLow.z, Min(cellHigh.z, p.z)));
						}
						mesh.positions[v] = p;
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
			return Field(volume, p, region, Mutation(), nullptr);
		}

		NkVec3f NkImplicitGradient(const NkImplicitVolume &volume, const NkVec3f &p, float32 step) {
			return FieldGradient(volume, p, step, Mutation(), nullptr);
		}

		bool NkImplicitBounds(const NkImplicitVolume &volume, NkVec3f &boundsMin, NkVec3f &boundsMax) {
			bool any = false;
			float32 largestBlend = 0.f;
			float32 largestThickness = 0.f;
			const usize count = volume.primitives.Size();
			for (usize i = 0u; i < count; ++i) {
				const NkImplicitPrimitive &primitive = volume.primitives[i];
				largestBlend = Max(largestBlend, primitive.blend);
				if (i != 0u && primitive.operation == NkImplicitOperation::NK_ImplicitOperation_Thicken) {
					largestThickness = Max(largestThickness, primitive.thickness);
				}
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
				} else if (primitive.shape == NkImplicitShape::NK_ImplicitShape_Loft) {
					// Un loft mal formé n'a pas de boîte (le maillage le refuse avant d'en demander une).
					if (DegenerateReason(volume, primitive)) {
						continue;
					}
					// Les huit coins de sa boîte locale, portés dans le monde.
					float32 localLow[3];
					float32 localHigh[3];
					float32 smallest = 0.f;
					float32 largest = 0.f;
					LoftLocalBox(volume, primitive, localLow, localHigh, smallest, largest);
					const NkVec3f u = Unit(primitive.axes[0]);
					const NkVec3f v = Unit(primitive.axes[1]);
					const NkVec3f w = Unit(primitive.axes[2]);
					low = primitive.a;
					high = primitive.a;
					for (uint32 corner = 0u; corner < 8u; ++corner) {
						const float32 cx = (corner & 1u) ? localHigh[0] : localLow[0];
						const float32 cy = (corner & 2u) ? localHigh[1] : localLow[1];
						const float32 cz = (corner & 4u) ? localHigh[2] : localLow[2];
						const NkVec3f q = Add(primitive.a, Add(Scale(u, cx), Add(Scale(v, cy), Scale(w, cz))));
						if (corner == 0u) {
							low = q;
							high = q;
						} else {
							low = V3(Min(low.x, q.x), Min(low.y, q.y), Min(low.z, q.z));
							high = V3(Max(high.x, q.x), Max(high.y, q.y), Max(high.z, q.z));
						}
					}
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
			// Un fondu de rayon k gonfle la surface d'au plus k / 4 ; une couche, de son épaisseur.
			const float32 swell = largestBlend * 0.25f + largestThickness;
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
				const char *reason = DegenerateReason(volume, volume.primitives[i]);
				if (reason) {
					return Refuse(why, cap, reason, i);
				}
			}
			const uint32 mutation = Mutation();
			// Les bornes des volumes, une fois pour tout le maillage ; sans elles, chaque point évalue tout.
			NkVector<NkImplicitCullBound> cullBounds;
			const NkImplicitCullBound *cull = nullptr;
			if (params.cullFarPrimitives) {
				PrepareCulling(volume, cullBounds);
				cull = &cullBounds[0];
			}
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
						values[(usize)(i + rowNodes * j + sliceNodes * k)] = Field(volume, p, nullptr, mutation, cull);
					}
				}
			}

			// Les grains isolés : un nœud dont le signe diffère de ses six voisins est une bulle (ou un éclat) plus
			// petite que deux pas dans les trois directions, sous la résolution de la grille. Gardée, elle donne une
			// composante de six faces écrasée en un point, toutes repliées (le coin d'une paupière contre le globe,
			// au pas de 2 mm). Le nœud prend le signe de ses voisins. Un trait mince réel (une tige, une feuille)
			// garde au moins un voisin de son signe : il n'est pas touché.
			if (params.dropIsolatedNodes && mutation != 13u && nx >= 2u && ny >= 2u && nz >= 2u) {
				const float32 tiny = h * 1e-4f;
				for (uint32 k = 1u; k < nz; ++k) {
					for (uint32 j = 1u; j < ny; ++j) {
						for (uint32 i = 1u; i < nx; ++i) {
							const usize at = (usize)(i + rowNodes * j + sliceNodes * k);
							const bool in = values[at] < 0.f;
							const usize around[6] = {at - 1u, at + 1u, at - rowNodes, at + rowNodes, at - sliceNodes,
													 at + sliceNodes};
							bool alone = true;
							for (uint32 n = 0u; n < 6u && alone; ++n) {
								alone = (values[around[n]] < 0.f) != in;
							}
							if (alone) {
								values[at] = in ? Max(-values[at], tiny) : -Max(values[at], tiny);
							}
						}
					}
				}
			}

			// Un sommet par nappe de case traversée (le plus souvent une seule), posé d'abord au centre de la case.
			NkImplicitGrid grid;
			grid.values = &values[0];
			grid.cellsX = nx;
			grid.cellsY = ny;
			grid.rowNodes = rowNodes;
			grid.sliceNodes = sliceNodes;
			const bool splitSheets = params.splitSheets && mutation != 10u;
			NkVector<uint32> cellVertex;
			cellVertex.Resize((usize)nx * (usize)ny * (usize)nz);
			// Le nombre de nappes de chaque case (0 : pas traversée ; plus d'une : un sommet par nappe, à la suite).
			NkVector<uint8> cellSheets;
			cellSheets.Resize((usize)nx * (usize)ny * (usize)nz);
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
							cellSheets[cell] = 0u;
							continue;
						}
						cellVertex[cell] = (uint32)out.positions.Size();
						cellSheets[cell] = 1u;
						// Plusieurs nappes (une fente, un coin plus fin que la case) : un sommet chacune, parti du point
						// moyen de ses zéros. La contre-épreuve 1 garde tout au centre.
						if (splitSheets && mutation != 1u) {
							float32 corners[8];
							grid.Corners(i, j, k, corners);
							uint8 edgeSheet[12];
							const uint32 sheets = CellSheets(corners, edgeSheet);
							if (sheets > 1u) {
								cellSheets[cell] = (uint8)sheets;
								const NkVec3f cellLow =
									V3(low.x + h * (float32)i, low.y + h * (float32)j, low.z + h * (float32)k);
								for (uint32 sheet = 0u; sheet < sheets; ++sheet) {
									out.positions.PushBack(SheetStart(corners, edgeSheet, sheet, cellLow, h));
								}
								continue;
							}
						}
						if (mutation == 1u || (!params.massPointStart && !params.quadricStart)) {
							out.positions.PushBack(V3(low.x + h * ((float32)i + 0.5f), low.y + h * ((float32)j + 0.5f),
													  low.z + h * ((float32)k + 0.5f)));
							continue;
						}
						// Sur demande, le minimum de l'erreur quadratique des plans tangents de ses zéros : voir
						// NkImplicitMeshParams::quadricStart.
						if (params.quadricStart) {
							float32 corners[8];
							for (uint32 corner = 0u; corner < 8u; ++corner) {
								corners[corner] =
									values[(usize)((i + (corner & 1u)) + rowNodes * (j + ((corner >> 1u) & 1u)) +
												   sliceNodes * (k + ((corner >> 2u) & 1u)))];
							}
							const NkVec3f cellLow =
								V3(low.x + h * (float32)i, low.y + h * (float32)j, low.z + h * (float32)k);
							out.positions.PushBack(QuadricVertex(volume, corners, cellLow, h, mutation, cull));
							continue;
						}
						// Sur demande, le sommet part du point moyen des zéros interpolés sur les arêtes traversées de
						// sa case. Mesuré sans vainqueur sur les bouts de loft plus petits qu'une case : voir
						// NkImplicitMeshParams::massPointStart.
						float32 sumX = 0.f;
						float32 sumY = 0.f;
						float32 sumZ = 0.f;
						uint32 crossings = 0u;
						for (uint32 edge = 0u; edge < 12u; ++edge) {
							const uint32 from = NK_IMPLICIT_CELL_EDGES[edge][0];
							const uint32 to = NK_IMPLICIT_CELL_EDGES[edge][1];
							const float32 a = values[(usize)((i + (from & 1u)) + rowNodes * (j + ((from >> 1u) & 1u)) +
															 sliceNodes * (k + ((from >> 2u) & 1u)))];
							const float32 b = values[(usize)((i + (to & 1u)) + rowNodes * (j + ((to >> 1u) & 1u)) +
															 sliceNodes * (k + ((to >> 2u) & 1u)))];
							if ((a < 0.f) == (b < 0.f)) {
								continue;
							}
							const float32 t = a / (a - b);
							sumX += (float32)(from & 1u) + t * ((float32)(to & 1u) - (float32)(from & 1u));
							sumY += (float32)((from >> 1u) & 1u) +
									t * ((float32)((to >> 1u) & 1u) - (float32)((from >> 1u) & 1u));
							sumZ += (float32)((from >> 2u) & 1u) +
									t * ((float32)((to >> 2u) & 1u) - (float32)((from >> 2u) & 1u));
							++crossings;
						}
						const float32 share = 1.f / (float32)crossings;
						out.positions.PushBack(V3(low.x + h * ((float32)i + sumX * share),
												  low.y + h * ((float32)j + sumY * share),
												  low.z + h * ((float32)k + sumZ * share)));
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
						// Chaque case donne le sommet de la nappe qui porte l'arête : son numéro d'arête dans la case
						// dépend de la place de la case autour de l'arête (NK_IMPLICIT_CELL_EDGES).
						const bool alongX = values[(usize)(i + 1u + rowNodes * j + sliceNodes * k)] < 0.f;
						if (alongX != here) {
							PushQuad(out, SheetVertex(grid, cellVertex, cellSheets, i, j - 1u, k - 1u, 3u),
									 SheetVertex(grid, cellVertex, cellSheets, i, j, k - 1u, 2u),
									 SheetVertex(grid, cellVertex, cellSheets, i, j, k, 0u),
									 SheetVertex(grid, cellVertex, cellSheets, i, j - 1u, k, 1u), !here);
						}
						const bool alongY = values[(usize)(i + rowNodes * (j + 1u) + sliceNodes * k)] < 0.f;
						if (alongY != here) {
							PushQuad(out, SheetVertex(grid, cellVertex, cellSheets, i - 1u, j, k - 1u, 7u),
									 SheetVertex(grid, cellVertex, cellSheets, i - 1u, j, k, 5u),
									 SheetVertex(grid, cellVertex, cellSheets, i, j, k, 4u),
									 SheetVertex(grid, cellVertex, cellSheets, i, j, k - 1u, 6u), !here);
						}
						const bool alongZ = values[(usize)(i + rowNodes * j + sliceNodes * (k + 1u))] < 0.f;
						if (alongZ != here) {
							PushQuad(out, SheetVertex(grid, cellVertex, cellSheets, i - 1u, j - 1u, k, 11u),
									 SheetVertex(grid, cellVertex, cellSheets, i, j - 1u, k, 10u),
									 SheetVertex(grid, cellVertex, cellSheets, i, j, k, 8u),
									 SheetVertex(grid, cellVertex, cellSheets, i - 1u, j, k, 9u), !here);
						}
					}
				}
			}
			out.cellSize = h;

			const usize vertexCount = out.positions.Size();
			if (mutation != 1u) {
				for (usize v = 0u; v < vertexCount; ++v) {
					out.positions[v] = Project(volume, out.positions[v], params.projectionSteps, h, mutation, cull);
				}
				NkVector<NkVec3f> sums;
				NkVector<uint32> counts;
				sums.Resize(vertexCount);
				counts.Resize(vertexCount);
				for (uint32 pass = 0u; pass < params.relaxPasses; ++pass) {
					RelaxOnce(volume, out, sums, counts, mutation, cull);
					for (usize v = 0u; v < vertexCount; ++v) {
						out.positions[v] = Project(volume, out.positions[v], params.projectionSteps, h, mutation, cull);
					}
				}
				// Les faces retournées : leurs sommets reviennent dans leur case (voir RepairFlipped).
				if (params.repairFlips && mutation != 12u) {
					NkVector<uint32> vertexCell;
					NkVector<uint8> vertexSheet;
					vertexCell.Resize(vertexCount);
					vertexSheet.Resize(vertexCount);
					const usize cellCount = (usize)nx * (usize)ny * (usize)nz;
					for (usize cell = 0u; cell < cellCount; ++cell) {
						const uint32 sheets = cellSheets[cell];
						for (uint32 sheet = 0u; sheet < sheets; ++sheet) {
							vertexCell[cellVertex[cell] + sheet] = (uint32)cell;
							vertexSheet[cellVertex[cell] + sheet] = sheets > 1u ? (uint8)sheet : NK_IMPLICIT_NO_SHEET;
						}
					}
					RepairFlipped(volume, grid, low, h, vertexCell, vertexSheet, out, params.projectionSteps, mutation,
								  cull);
				}
			}

			out.regions.Resize(vertexCount);
			for (usize v = 0u; v < vertexCount; ++v) {
				uint32 region = 0u;
				Field(volume, out.positions[v], &region, mutation, cull);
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
