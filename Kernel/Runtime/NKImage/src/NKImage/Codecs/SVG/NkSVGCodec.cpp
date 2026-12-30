/**
 * @file NkSVGCodec.cpp
 * @brief Reecriture complete from scratch 2026-05-19, inspiree de NanoSVG par
 *        Mikko Mononen (sans inclure la lib). Single-file rasterizer SVG -> NkImage RGBA.
 * @details Architecture :
 *            1. Parser XML stream-based avec stack pour <g> (push/pop style + transform).
 *            2. Chaque shape produit une NkShape interne (path polyligne apres flatten,
 *               style cumule, CTM cumule deja applique aux points).
 *            3. Rasterizer scanline avec supersample 2x AA, fill-rule nonzero/evenodd,
 *               alpha blending sur l'image RGBA32 destination.
 *
 *          Features supportees :
 *            - <svg> avec viewBox + width/height
 *            - <g> avec transform cascade correcte (BUG fixe vs ancienne version)
 *            - <path> M L H V C S Q T A Z (absolu/relatif) avec text-to-path 24+ KB OK
 *            - <rect> <circle> <ellipse> <line> <polyline> <polygon>
 *            - Cubic + quadratic Bezier flatten adaptatif
 *            - Arc elliptique conversion W3C SVG 1.1 Appendix F.6
 *            - fill, opacity, fill-opacity, fill-rule
 *            - STROKE RASTERISE : stroke, stroke-width, stroke-opacity, stroke-linecap
 *              (butt/round/square), stroke-linejoin (miter/round/bevel), stroke-miterlimit.
 *              Le trait est converti en contour plein (BuildStrokeShape) puis rempli.
 *            - Gradients lineaires et radiaux (objectBoundingBox / userSpaceOnUse)
 *            - transform: translate, scale, rotate, matrix
 *            - Couleurs : #RGB #RRGGBB rgb() rgba() + 148 noms CSS
 *            - Attribut style="..." CSS inline
 *
 *          Non implemente :
 *            - <text> <tspan> (necessite font system)
 *            - <defs><style> avec class CSS
 *            - stroke-dasharray (le trait est toujours continu)
 *            - patterns, masks, clip-path, filters
 *            - <use> <symbol> <image>
 *
 *          ATTENTION : cette liste a menti pendant un temps. Elle annoncait « Stroke
 *          (uniquement fill rendu pour Phase 1) » et « Gradients » comme absents, alors
 *          que les deux etaient implementes -- au point de faire dessiner des icones
 *          entieres en contours evides pour contourner une limite qui n'existait plus
 *          (13 aout 2026). Une capacite qu'on ajoute se declare ICI dans le meme
 *          changement, sans quoi personne ne s'en sert.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKImage/Codecs/SVG/NkSVGCodec.h"
#include "NKImage/Core/NkImage.h"
#include "NKImage/Codecs/PNG/NkPNGCodec.h" // 25/12/2026 : Encode enrobe un PNG
#include "NKMemory/NkUtils.h"			   // 25/12/2026 : NkMemCopy pour Encode
#include "NKFileSystem/NkFile.h"
#include "NKMemory/NkAllocator.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/Encoding/NkBase64.h"
#include "NKCore/Text/NkIGlyphSource.h"
#include "NKLogger/NkLog.h"
#include "NKMath/NkFunctions.h" // 25/12/2026 (lot 2) : les maths du codec par NKMath
// #include <cmath> // 25/12/2026 (lot 2) : std::sqrt, fabs, floor, ceil, sin, cos, tan, fmin, fmax, pow, exp, acos
//                  // remplacées par math::NkSqrt, NkFabs, NkFloor, NkCeil, NkSin, NkCos, NkTan, NkMin, NkMax, NkPow,
//                  // NkExp, NkAcos
// #include <cstring> // 25/12/2026 (lot 1) : strcmp, strncmp, strlen, strncpy, strncat remplacées par les Svg*
// ci-dessous,
//                    // memset et memcpy par NKMemory
#include "NKCore/NkTraits.h" // 25/12/2026 (lot 3) : traits::NkMove et traits::NkSwap (avant : std::move, std::swap)
#include "NKCore/Text/NkSnprintf.h" // 25/12/2026 (lot 3) : NkSnprintf (avant : std::snprintf)
#include "NKContainers/NkCompat.h" // 25/12/2026 (lot 3) : le new de placement (new (impl) NkSVGImageImpl()), par Foundation

// #include <cstdlib> // 25/12/2026 (lot 3) : rien n'en était employé
// #include <utility> // 25/12/2026 (lot 3) : remplacé par NKCore/NkTraits.h
// #include <new>     // 25/12/2026 (lot 3) : remplacé par NKContainers/NkCompat.h

namespace nkentseu {

	using namespace nkentseu::memory;

	namespace { // file-local helpers (anonymous namespace)

#include "NKImage/Codecs/SVG/NkSVGParsingHelpers.inl" // SECTIONS 0 à 2 : chaînes C, lecture du texte, couleurs nommées
	} // anonymous namespace

	// ─────────────────────────────────────────────────────────────────────────────
	// SECTION 3 — NkSVGColor / NkSVGTransform (API publique du header)
	// ─────────────────────────────────────────────────────────────────────────────

	NkSVGColor NkSVGColor::Parse(const char *str) noexcept {
		if (!str)
			return Black();
		while (*str && IsSpace(*str))
			++str;
		if (!*str)
			return Black();
		if (StrCaseCmp(str, "none") == 0)
			return None();
		if (StrCaseCmp(str, "transparent") == 0)
			return Transparent();
		if (StrCaseCmp(str, "currentColor") == 0)
			return Black(); // pas de cascade currentColor

		// #RGB / #RRGGBB / #RRGGBBAA
		if (*str == '#') {
			++str;
			int32 len = 0;
			while (str[len] && HexDigit(str[len]) >= 0)
				++len;
			NkSVGColor c;
			c.a = 255;
			if (len == 3) {
				c.r = (uint8)(HexDigit(str[0]) * 17);
				c.g = (uint8)(HexDigit(str[1]) * 17);
				c.b = (uint8)(HexDigit(str[2]) * 17);
			} else if (len == 6 || len == 8) {
				c.r = (uint8)(HexDigit(str[0]) * 16 + HexDigit(str[1]));
				c.g = (uint8)(HexDigit(str[2]) * 16 + HexDigit(str[3]));
				c.b = (uint8)(HexDigit(str[4]) * 16 + HexDigit(str[5]));
				if (len == 8) {
					c.a = (uint8)(HexDigit(str[6]) * 16 + HexDigit(str[7]));
				}
			}
			return c;
		}

		// rgb(r,g,b) / rgba(r,g,b,a)
		if (str[0] == 'r' && str[1] == 'g' && str[2] == 'b') {
			const char *p = str + 3;
			if (*p == 'a')
				++p;
			while (*p && *p != '(')
				++p;
			if (*p == '(')
				++p;
			const float32 r = ParseFloat(p, &p);
			p = SkipWSComma(p);
			const float32 g = ParseFloat(p, &p);
			p = SkipWSComma(p);
			const float32 b = ParseFloat(p, &p);
			p = SkipWSComma(p);
			float32 a = 1.f;
			if (*p && *p != ')')
				a = ParseFloat(p, &p);
			const auto clamp255 = [](float32 v) -> uint8 {
				if (v < 0.f)
					return 0;
				if (v > 255.f)
					return 255;
				return (uint8)v;
			};
			NkSVGColor c;
			c.r = clamp255(r);
			c.g = clamp255(g);
			c.b = clamp255(b);
			c.a = (a <= 1.f) ? clamp255(a * 255.f) : clamp255(a);
			return c;
		}

		// Nom CSS (recherche lineaire, ~150 entrees).
		for (int32 i = 0; i < kNamedColorsCount; ++i) {
			if (StrCaseCmp(str, kNamedColors[i].name) == 0) {
				return {kNamedColors[i].r, kNamedColors[i].g, kNamedColors[i].b, 255, false};
			}
		}
		return Black();
	}

	NkSVGTransform NkSVGTransform::Rotate(float32 deg) noexcept {
		const float32 r = deg * 0.017453292519943295f;
		const float32 c = math::NkCos(r), s = math::NkSin(r);
		return {c, s, -s, c, 0, 0};
	}

	NkSVGTransform NkSVGTransform::operator*(const NkSVGTransform &o) const noexcept {
		// (*this) * o : applique o d'abord, puis (*this).
		// En forme matricielle :
		//   [a c e]   [oa oc oe]
		//   [b d f] x [ob od of]
		//   [0 0 1]   [0  0  1 ]
		NkSVGTransform r;
		r.a = a * o.a + c * o.b;
		r.b = b * o.a + d * o.b;
		r.c = a * o.c + c * o.d;
		r.d = b * o.c + d * o.d;
		r.e = a * o.e + c * o.f + e;
		r.f = b * o.e + d * o.f + f;
		return r;
	}

	NkSVGTransform NkSVGTransform::Parse(const char *str) noexcept {
		NkSVGTransform result = Identity();
		if (!str)
			return result;
		const char *p = str;
		while (*p) {
			p = SkipWS(p);
			if (!*p)
				break;
			// Lit le nom de l'op (matrix/translate/scale/rotate/skewX/skewY).
			char op[16] = {0};
			int32 oi = 0;
			while (*p && *p != '(' && !IsSpace(*p) && oi < 15)
				op[oi++] = *p++;
			op[oi] = 0;
			p = SkipWS(p);
			if (*p != '(') {
				if (*p)
					++p;
				continue;
			}
			++p;
			// Lit jusqu'a 6 floats.
			float32 args[6] = {0};
			int32 nargs = 0;
			while (*p && *p != ')' && nargs < 6) {
				p = SkipWSComma(p);
				if (*p == ')')
					break;
				args[nargs++] = ParseFloat(p, &p);
			}
			if (*p == ')')
				++p;

			NkSVGTransform t = Identity();
			if (SvgStrCmp(op, "matrix") == 0 && nargs >= 6) {
				t.a = args[0];
				t.b = args[1];
				t.c = args[2];
				t.d = args[3];
				t.e = args[4];
				t.f = args[5];
			} else if (SvgStrCmp(op, "translate") == 0) {
				t = Translate(args[0], nargs > 1 ? args[1] : 0.f);
			} else if (SvgStrCmp(op, "scale") == 0) {
				t = Scale(args[0], nargs > 1 ? args[1] : args[0]);
			} else if (SvgStrCmp(op, "rotate") == 0) {
				if (nargs >= 3) {
					// rotate(angle cx cy) = T(cx,cy) * R(angle) * T(-cx,-cy)
					t = Translate(args[1], args[2]) * Rotate(args[0]) * Translate(-args[1], -args[2]);
				} else {
					t = Rotate(args[0]);
				}
			} else if (SvgStrCmp(op, "skewX") == 0) {
				const float32 rd = args[0] * 0.017453292519943295f;
				t.a = 1.f;
				t.b = 0.f;
				t.c = math::NkTan(rd);
				t.d = 1.f;
			} else if (SvgStrCmp(op, "skewY") == 0) {
				const float32 rd = args[0] * 0.017453292519943295f;
				t.a = 1.f;
				t.b = math::NkTan(rd);
				t.c = 0.f;
				t.d = 1.f;
			}
			// SVG : "transform=A B C" applique A puis B puis C, lecture
			// gauche-droite. Donc result = result * t.
			result = result * t;
		}
		return result;
	}

	// ═════════════════════════════════════════════════════════════════════════════
	// SECTION 4 — Structures internes : NkShape + NkPathBuilder + NkParseState
	// ═════════════════════════════════════════════════════════════════════════════

	namespace {

#include "NKImage/Codecs/SVG/NkSVGTypes.inl"       // SECTION 4 : NkShape, NkPathBuilder, NkParseState, dégradés, filtres
#include "NKImage/Codecs/SVG/NkSVGPath.inl"        // SECTION 5 : construction des chemins, Bézier, arcs
#include "NKImage/Codecs/SVG/NkSVGStyle.inl"       // SECTION 6 : style, attributs CSS et individuels
#include "NKImage/Codecs/SVG/NkSVGElements.inl"    // SECTION 7 : une NkShape par élément SVG
#include "NKImage/Codecs/SVG/NkSVGText.inl"        // SECTION 7bis : <text>, contours des glyphes
#include "NKImage/Codecs/SVG/NkSVGUse.inl"         // SECTION 7ter : <use> et <symbol>
#include "NKImage/Codecs/SVG/NkSVGParser.inl"      // SECTION 8 : analyseur XML en flux, pile des <g>
#include "NKImage/Codecs/SVG/NkSVGRasterizer.inl"  // SECTION 9 : rasteriseur scanline anticrénelé
#include "NKImage/Codecs/SVG/NkSVGStroke.inl"      // SECTION 9 : le trait (pointillés, ruban)
#include "NKImage/Codecs/SVG/NkSVGFilters.inl"     // SECTION 9 : les filtres (flou, ombre, composition)

		/// Donnees opaques d'un NkSVGImage : shapes vectorielles + dimensions natives.
		/// Pointe par NkSVGImage::mImpl (PIMPL).
		struct NkSVGImageImpl {
				NkVector<NkShape> shapes;
				NkVector<NkGradient> gradients;
				NkVector<NkFilter> filters;
				NkVector<NkClipPath> clips;
				NkVector<NkPattern> patterns;
				float32 vbX = 0, vbY = 0, vbW = 0, vbH = 0;
				float32 svgW = 0, svgH = 0;
				NkSkipList skips; ///< ce que le decodage a saute (dit une fois par nom)
		};

		/// Trouve un motif par id.
		const NkPattern *FindPattern(const NkSVGImageImpl *impl, const char *id) noexcept {
			if (!impl || !id || !id[0])
				return nullptr;
			for (uint32 i = 0; i < impl->patterns.Size(); ++i)
				if (SvgStrCmp(impl->patterns[i].id, id) == 0)
					return &impl->patterns[i];
			return nullptr;
		}

		/// Trouve un clipPath par id.
		const NkClipPath *FindClip(const NkSVGImageImpl *impl, const char *id) noexcept {
			if (!impl || !id || !id[0])
				return nullptr;
			for (uint32 i = 0; i < impl->clips.Size(); ++i)
				if (SvgStrCmp(impl->clips[i].id, id) == 0)
					return &impl->clips[i];
			return nullptr;
		}

		/// Trouve un filtre par id. nullptr si absent (ou sans feDropShadow).
		const NkFilter *FindFilter(const NkSVGImageImpl *impl, const char *id) noexcept {
			if (!impl || !id || !id[0])
				return nullptr;
			for (uint32 i = 0; i < impl->filters.Size(); ++i)
				if (SvgStrCmp(impl->filters[i].id, id) == 0)
					return impl->filters[i].prims.IsEmpty() ? nullptr : &impl->filters[i];
			return nullptr;
		}

		/// Trouve un gradient par id (recherche lineaire). nullptr si absent.
		const NkGradient *FindGradient(const NkSVGImageImpl *impl, const char *id) noexcept {
			if (!impl || !id || !id[0])
				return nullptr;
			for (uint32 i = 0; i < impl->gradients.Size(); ++i) {
				if (SvgStrCmp(impl->gradients[i].id, id) == 0)
					return &impl->gradients[i];
			}
			return nullptr;
		}

		/// Construit une NkGradPaint (geometrie en pixels destination) pour un ref donne.
		/// @p localPts = shape deja transformee (pour le bbox objectBoundingBox).
		/// @p ctm/@p mView = transforms pour le mode userSpaceOnUse.
		/// @return false si le gradient/les stops sont introuvables.
		bool BuildGradPaint(const NkSVGImageImpl *impl, const char *ref, const NkShape &localPts, const NkSVGTransform &ctm,
							const NkSVGTransform &mView, NkGradPaint &gp) noexcept {
			const NkGradient *g = FindGradient(impl, ref);
			if (!g)
				return false;

			// ── L'HERITAGE PAR href ──────────────────────────────────────────
			// Un gradient qui en reference un autre herite TOUT ce qu'il n'a pas dit
			// lui-meme : ses arrets, mais aussi sa geometrie, ses unites, sa matrice
			// et son etalement. N'heriter que les arrets (ce qu'on faisait) donne des
			// degrades geometriquement FAUX des qu'un fichier factorise ses
			// definitions -- une pratique courante des exporteurs.
			const NkGradient *base = g->href[0] ? FindGradient(impl, g->href) : nullptr;
			const NkGradient *sg = g;
			if (g->stops.IsEmpty() && base)
				sg = base;
			if (sg->stops.IsEmpty())
				return false;
			gp.stops = &sg->stops[0];
			gp.nStops = (int32)sg->stops.Size();
			gp.kind = g->kind;
			gp.spread = (g->hasSpread || !base) ? g->spread : base->spread;
			const bool userSpace = (g->hasUnits || !base) ? g->userSpace : base->userSpace;
			const NkSVGTransform gxf = (g->hasXform || !base) ? g->xform : base->xform;
			const float32 gx1 = (g->hasX1 || !base) ? g->x1 : base->x1;
			const float32 gy1 = (g->hasY1 || !base) ? g->y1 : base->y1;
			const float32 gx2 = (g->hasX2 || !base) ? g->x2 : base->x2;
			const float32 gy2 = (g->hasY2 || !base) ? g->y2 : base->y2;
			const float32 gcx = (g->hasCx || !base) ? g->cx : base->cx;
			const float32 gcy = (g->hasCy || !base) ? g->cy : base->cy;
			const float32 gr = (g->hasR || !base) ? g->r : base->r;
			const bool focal = g->hasFocal || (base && base->hasFocal);
			const float32 gfx = g->hasFocal ? g->fx : (base && base->hasFocal ? base->fx : gcx);
			const float32 gfy = g->hasFocal ? g->fy : (base && base->hasFocal ? base->fy : gcy);

			gp.x1 = gx1;
			gp.y1 = gy1;
			gp.x2 = gx2;
			gp.y2 = gy2;
			gp.cx = gcx;
			gp.cy = gcy;
			gp.r = gr;
			gp.fx = focal ? gfx : gcx;
			gp.fy = focal ? gfy : gcy;
			// LE FOYER DOIT RESTER DANS LE CERCLE (la norme le ramene sur le bord
			// sinon) : au-dehors, le rayon ne coupe plus le cercle et la couleur
			// partirait a l'infini.
			{
				const float32 ddx = gp.fx - gp.cx, ddy = gp.fy - gp.cy;
				const float32 d2 = ddx * ddx + ddy * ddy;
				if (gp.r > 1e-6f && d2 > gp.r * gp.r * 0.9801f) { // 0.99 r
					const float32 d = math::NkSqrt(d2);
					const float32 k = (gp.r * 0.99f) / d;
					gp.fx = gp.cx + ddx * k;
					gp.fy = gp.cy + ddy * k;
				}
			}

			// LA MATRICE : espace du degrade -> pixels. On l'inverse une fois par
			// forme, pas une fois par pixel.
			NkSVGTransform toPixels;
			if (!userSpace) {
				// objectBoundingBox : le degrade est decrit dans le carre unite de la
				// BOITE de la forme. bbox <- points DEJA transformes (destination).
				float32 minx = 1e30f, miny = 1e30f, maxx = -1e30f, maxy = -1e30f;
				for (uint32 k = 0; k < localPts.xs.Size(); ++k) {
					const float32 x = localPts.xs[k], y = localPts.ys[k];
					if (x < minx)
						minx = x;
					if (x > maxx)
						maxx = x;
					if (y < miny)
						miny = y;
					if (y > maxy)
						maxy = y;
				}
				float32 w = maxx - minx, h = maxy - miny;
				if (w <= 0.f)
					w = 1.f;
				if (h <= 0.f)
					h = 1.f;
				// unite -> boite, PUIS gradientTransform (qui s'applique dans l'espace
				// du degrade) : c'est cette composition qui manquait.
				toPixels = NkSVGTransform::Translate(minx, miny) * NkSVGTransform::Scale(w, h) * gxf;
			} else {
				// userSpaceOnUse : user -> dest, gradientTransform comprise.
				toPixels = mView * (ctm * gxf);
			}
			if (!Invert(toPixels, gp.inv))
				return false;
			return true;
		}

		// LA SOURCE DE GLYPHES PAR DEFAUT. Un pointeur, pose UNE FOIS au demarrage
		// par l'application qui veut du texte (elle seule sait quelles polices elle
		// embarque). Nul par defaut : le texte est alors saute ET DIT. Ce n'est pas
		// un etat mutable en cours de route -- le poser depuis plusieurs fils
		// pendant un decodage n'aurait aucun sens.
		NkIGlyphSource *gDefaultSource = nullptr;

	} // anonymous namespace

	// ═════════════════════════════════════════════════════════════════════════════
	// SECTION 9.5 — Triangulation : ear-clipping pour acces mesh 3D / collision
	// ═════════════════════════════════════════════════════════════════════════════

	namespace {

		/// Signed area (algorithm shoelace). Positif = CCW, negatif = CW.
		float32 SignedArea(const float32 *xs, const float32 *ys, int32 n) noexcept {
			float32 s = 0.f;
			for (int32 i = 0; i < n; ++i) {
				const int32 j = (i + 1) % n;
				s += xs[i] * ys[j] - xs[j] * ys[i];
			}
			return s * 0.5f;
		}

		/// Test point-in-triangle via signes des aires (barycentric-like).
		bool PointInTriangle(float32 px, float32 py, float32 ax, float32 ay, float32 bx, float32 by, float32 cx,
							 float32 cy) noexcept {
			const float32 d1 = (px - bx) * (ay - by) - (ax - bx) * (py - by);
			const float32 d2 = (px - cx) * (by - cy) - (bx - cx) * (py - cy);
			const float32 d3 = (px - ax) * (cy - ay) - (cx - ax) * (py - ay);
			const bool hasNeg = (d1 < 0) || (d2 < 0) || (d3 < 0);
			const bool hasPos = (d1 > 0) || (d2 > 0) || (d3 > 0);
			return !(hasNeg && hasPos);
		}

		/// Triangule un contour simple par ear-clipping. Output : indices triangle-list
		/// dans le repere original (les indices pointent dans @p xs / @p ys, decales
		/// par @p baseIndex). @return nombre de triangles produits.
		/// Algo O(N²) -- OK pour contours < ~500 vertices.
		int32 EarClipContour(const float32 *xs, const float32 *ys, int32 n, uint32 baseIndex,
							 NkVector<uint32> &outIndices) noexcept {
			if (n < 3)
				return 0;
			// Detection orientation. Si CW, on inverse l'ordre (ear-clipping veut CCW).
			const bool isCCW = (SignedArea(xs, ys, n) > 0.f);

			// Liste de vertices restants (indices dans xs/ys).
			NkVector<int32> verts;
			verts.Reserve((usize)n);
			if (isCCW) {
				for (int32 i = 0; i < n; ++i)
					verts.PushBack(i);
			} else {
				for (int32 i = n - 1; i >= 0; --i)
					verts.PushBack(i);
			}

			int32 triCount = 0;
			int32 guard = 2 * n; // protection anti-boucle infinie (cas degenere)
			while (verts.Size() >= 3 && guard-- > 0) {
				const int32 nv = (int32)verts.Size();
				bool earFound = false;
				for (int32 i = 0; i < nv; ++i) {
					const int32 i0 = verts[(i - 1 + nv) % nv];
					const int32 i1 = verts[i];
					const int32 i2 = verts[(i + 1) % nv];
					const float32 ax = xs[i0], ay = ys[i0];
					const float32 bx = xs[i1], by = ys[i1];
					const float32 cx = xs[i2], cy = ys[i2];
					// Convexite (cross product positif en CCW).
					const float32 cross = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
					if (cross <= 0.f)
						continue;
					// Aucun autre vertex du polygone a l'interieur du triangle ?
					bool inside = false;
					for (int32 k = 0; k < nv && !inside; ++k) {
						const int32 ki = verts[k];
						if (ki == i0 || ki == i1 || ki == i2)
							continue;
						if (PointInTriangle(xs[ki], ys[ki], ax, ay, bx, by, cx, cy)) {
							inside = true;
						}
					}
					if (inside)
						continue;
					// Ear trouve : output triangle + retire i1.
					outIndices.PushBack(baseIndex + (uint32)i0);
					outIndices.PushBack(baseIndex + (uint32)i1);
					outIndices.PushBack(baseIndex + (uint32)i2);
					++triCount;
					verts.RemoveAt((uint32)i);
					earFound = true;
					break;
				}
				if (!earFound)
					break; // Polygone degenere ou non-simple
			}
			return triCount;
		}

		/// Pack RGBA8 -> uint32 (little-endian : R=byte0, G=byte1, B=byte2, A=byte3).
		uint32 PackRGBA(uint8 r, uint8 g, uint8 b, uint8 a) noexcept {
			return ((uint32)r) | ((uint32)g << 8) | ((uint32)b << 16) | ((uint32)a << 24);
		}

	} // anonymous namespace

	// ═════════════════════════════════════════════════════════════════════════════
	// SECTION 9.6 — NkSVGShapeView : implementation
	// ═════════════════════════════════════════════════════════════════════════════

	int32 NkSVGShapeView::ContourCount() const noexcept {
		const NkShape *sh = (const NkShape *)mShapePtr;
		return sh ? (int32)sh->contourStart.Size() : 0;
	}

	int32 NkSVGShapeView::ContourPointCount(int32 ci) const noexcept {
		const NkShape *sh = (const NkShape *)mShapePtr;
		if (!sh || ci < 0 || (uint32)ci >= sh->contourLen.Size())
			return 0;
		return sh->contourLen[(uint32)ci];
	}

	const float32 *NkSVGShapeView::ContourXs(int32 ci) const noexcept {
		const NkShape *sh = (const NkShape *)mShapePtr;
		if (!sh || ci < 0 || (uint32)ci >= sh->contourStart.Size())
			return nullptr;
		return &sh->xs[(uint32)sh->contourStart[(uint32)ci]];
	}

	const float32 *NkSVGShapeView::ContourYs(int32 ci) const noexcept {
		const NkShape *sh = (const NkShape *)mShapePtr;
		if (!sh || ci < 0 || (uint32)ci >= sh->contourStart.Size())
			return nullptr;
		return &sh->ys[(uint32)sh->contourStart[(uint32)ci]];
	}

	NkSVGColor NkSVGShapeView::FillColor() const noexcept {
		const NkShape *sh = (const NkShape *)mShapePtr;
		return sh ? sh->style.fill : NkSVGColor::Black();
	}

	NkSVGColor NkSVGShapeView::StrokeColor() const noexcept {
		const NkShape *sh = (const NkShape *)mShapePtr;
		return sh ? sh->style.stroke : NkSVGColor::None();
	}

	float32 NkSVGShapeView::StrokeWidth() const noexcept {
		const NkShape *sh = (const NkShape *)mShapePtr;
		return sh ? sh->style.strokeWidth : 1.f;
	}

	float32 NkSVGShapeView::Opacity() const noexcept {
		const NkShape *sh = (const NkShape *)mShapePtr;
		return sh ? sh->style.opacity : 1.f;
	}

	bool NkSVGShapeView::FillEvenOdd() const noexcept {
		const NkShape *sh = (const NkShape *)mShapePtr;
		return sh && sh->style.fillEvenOdd;
	}

	int32 NkSVGShapeView::Triangulate(NkVector<float32> &outXs, NkVector<float32> &outYs, NkVector<uint32> &outIndices,
									  uint32 baseIndex) const noexcept {
		const NkShape *sh = (const NkShape *)mShapePtr;
		if (!sh)
			return 0;

		// Si baseIndex == 0 et que les buffers de sortie sont vides, on peut
		// commencer a 0. Sinon on utilise baseIndex pour chainer (appel par
		// TriangulateAll en boucle sur les shapes).
		uint32 curBase = baseIndex;
		int32 totalTris = 0;
		for (uint32 ci = 0; ci < sh->contourStart.Size(); ++ci) {
			const int32 start = sh->contourStart[ci];
			const int32 len = sh->contourLen[ci];
			if (len < 3)
				continue;
			// Le contour peut etre ferme (dernier point == premier). On detecte
			// et on l'ignore pour l'ear clipping.
			const float32 fx = sh->xs[(uint32)start];
			const float32 fy = sh->ys[(uint32)start];
			const float32 lx = sh->xs[(uint32)(start + len - 1)];
			const float32 ly = sh->ys[(uint32)(start + len - 1)];
			int32 n = len;
			if (math::NkFabs(fx - lx) < 1e-5f && math::NkFabs(fy - ly) < 1e-5f) {
				n = len - 1;
			}
			if (n < 3)
				continue;

			// Copie locale des vertices pour ear-clipping (puis push dans outXs/Ys).
			for (int32 k = 0; k < n; ++k) {
				outXs.PushBack(sh->xs[(uint32)(start + k)]);
				outYs.PushBack(sh->ys[(uint32)(start + k)]);
			}
			const uint32 contourBase = curBase;
			totalTris += EarClipContour(&sh->xs[(uint32)start], &sh->ys[(uint32)start], n, contourBase, outIndices);
			curBase += (uint32)n;
		}
		return totalTris;
	}

	// ═════════════════════════════════════════════════════════════════════════════
	// SECTION 10 — NkSVGImage API publique : stockage vectoriel + rasterize ondemand
	// ═════════════════════════════════════════════════════════════════════════════

	NkSVGImage *NkSVGImage::LoadFromMemory(const uint8 *data, usize size) noexcept {
		return LoadFromMemory(data, size, nullptr, gDefaultSource);
	}

	NkSVGImage *NkSVGImage::LoadFromMemory(const uint8 *data, usize size, const char *baseDir) noexcept {
		return LoadFromMemory(data, size, baseDir, gDefaultSource);
	}

	NkSVGImage *NkSVGImage::LoadFromMemory(const uint8 *data, usize size, const char *baseDir,
										   NkIGlyphSource *glyphs) noexcept {
		if (!data || size < 5)
			return nullptr;
		const char *xml = reinterpret_cast<const char *>(data);

		// Alloc impl + parse.
		NkSVGImageImpl *impl = (NkSVGImageImpl *)NkAlloc(sizeof(NkSVGImageImpl));
		if (!impl)
			return nullptr;
		new (impl) NkSVGImageImpl();
		NkUseCtx useCtx; // l'index des id vit le temps du decodage, pas au-dela
		ParseSVGDocument(xml, size, impl->shapes, impl->gradients, impl->filters, impl->clips, impl->patterns,
						 impl->vbX, impl->vbY, impl->vbW, impl->vbH, impl->svgW, impl->svgH, impl->skips, baseDir,
						 glyphs, useCtx);

		// Si parsing a echoue (aucun shape ET aucune viewBox), on libere.
		if (impl->shapes.IsEmpty() && impl->vbW <= 0.f && impl->svgW <= 0.f) {
			impl->~NkSVGImageImpl();
			NkFree(impl);
			return nullptr;
		}

		// Defauts raisonnables si l'auteur du SVG a omis viewBox ou width/height.
		if (impl->vbW <= 0.f)
			impl->vbW = (impl->svgW > 0.f) ? impl->svgW : 800.f;
		if (impl->vbH <= 0.f)
			impl->vbH = (impl->svgH > 0.f) ? impl->svgH : 600.f;
		if (impl->svgW <= 0.f)
			impl->svgW = impl->vbW;
		if (impl->svgH <= 0.f)
			impl->svgH = impl->vbH;

		// Alloc l'image vectorielle (objet + impl).
		NkSVGImage *svg = (NkSVGImage *)NkAlloc(sizeof(NkSVGImage));
		if (!svg) {
			impl->~NkSVGImageImpl();
			NkFree(impl);
			return nullptr;
		}
		new (svg) NkSVGImage();
		svg->mImpl = impl;
		return svg;
	}

	NkSVGImage *NkSVGImage::LoadFromFile(const char *path) noexcept {
		if (!path)
			return nullptr;
		NkFile f;
		if (!f.Open(path, NkFileMode::NK_FileMode_Read))
			return nullptr;
		const usize sz = (usize)f.Size();
		if (sz == 0) {
			f.Close();
			return nullptr;
		}
		uint8 *buf = (uint8 *)NkAlloc(sz + 1);
		if (!buf) {
			f.Close();
			return nullptr;
		}
		const usize read = f.Read(buf, sz);
		buf[read] = 0;
		f.Close();
		// LE DOSSIER DU FICHIER : un href relatif se resout par rapport au .svg qui
		// le porte, jamais par rapport au repertoire courant du processus.
		char base[1024];
		SvgStrNCpy(base, path, sizeof(base) - 1);
		base[sizeof(base) - 1] = 0;
		usize cut = 0;
		for (usize i = 0; base[i]; ++i)
			if (base[i] == '/' || base[i] == '\\')
				cut = i;
		base[cut] = 0; // "" si le chemin n'a pas de dossier : le courant, et c'est juste
		NkSVGImage *svg = LoadFromMemory(buf, read, base, gDefaultSource);
		NkFree(buf);
		return svg;
	}

	NkImage NkSVGImage::Rasterize(int32 outW, int32 outH) const noexcept {
		const NkSVGImageImpl *impl = (const NkSVGImageImpl *)mImpl;
		if (!impl)
			return NkImage();

		// Resolution de la taille de sortie.
		if (outW <= 0 && outH <= 0) {
			outW = (int32)impl->svgW;
			outH = (int32)impl->svgH;
		} else if (outW <= 0) {
			outW = (int32)((float32)outH * impl->vbW / impl->vbH);
		} else if (outH <= 0) {
			outH = (int32)((float32)outW * impl->vbH / impl->vbW);
		}
		if (outW <= 0)
			outW = 1;
		if (outH <= 0)
			outH = 1;

		// Mapping viewBox -> taille de sortie.
		const NkSVGTransform mView = NkSVGTransform::Scale((float32)outW / impl->vbW, (float32)outH / impl->vbH) *
									 NkSVGTransform::Translate(-impl->vbX, -impl->vbY);

		// Alloc image RGBA32 (zero-initialise = fond transparent).
		NkImage img = NkImage::Alloc(outW, outH, NkImagePixelFormat::NK_ImagePixelFormat_RGBA32);
		if (!img.IsValid())
			return NkImage();

		// Copie locale des shapes + applique le mapping a leurs points, puis
		// rasterise. On NE modifie PAS l'impl source (pour que Rasterize() puisse
		// etre appele plusieurs fois avec des tailles differentes).
		// ── LES MASQUES DE DECOUPE, calcules a la demande et GARDES ────────────
		//    Un meme <clipPath> sert souvent a des dizaines de formes : le rasteriser
		//    une fois par forme serait le travail refait pour rien.
		struct MaskCache {
				char id[64] = {0};
				NkVector<uint8> px;
		};

		NkVector<MaskCache> masks;

		// ── LE TRAIT D'UNE FORME (18/12/2026) ───────────────────
		//    Le bloc vivait dans `peindre` (plus bas) ; il est DEPLACE ici, mot pour mot
		//    (seul mView devient `vers`), pour servir aussi au contenu d'un <mask>, qui
		//    ne peignait que les remplissages : voir maskOf.
		auto paintStroke = [&](NkImage &target, const NkShape &src, const NkShape &local, const NkSVGTransform &to,
							   const uint8 *mask) {
			// ── Rasterise le stroke si present ─────────────────────────────────
			// On construit une nouvelle NkShape "ruban" autour des contours et on
			// la rasterise comme un fill avec la couleur stroke. strokeWidth est
			// en unites SVG (avant view->out scale) : on le convertit en pixels
			// via la moyenne des facteurs du mView (mView est diagonal en pratique).
			const bool hasStroke = (!src.style.stroke.none || src.strokeRef[0]) && src.style.strokeWidth > 0.f;
			if (hasStroke) {
				const float32 sx = math::NkSqrt(to.a * to.a + to.b * to.b);
				const float32 sy = math::NkSqrt(to.c * to.c + to.d * to.d);
				const float32 swPx = src.style.strokeWidth * ((sx + sy) * 0.5f);
				if (swPx >= 0.1f) {
					NkShape strokeShape;
					strokeShape.style = src.style;
					// RasterizeShape regarde "fill" -> on copie stroke dedans.
					strokeShape.style.fill = src.style.stroke;
					strokeShape.style.fillOpacity = src.style.strokeOpacity;
					strokeShape.style.fillEvenOdd = false;
					// LES TIRETS D'ABORD : on coupe le chemin, puis on epaissit chaque
					// morceau -- l'inverse (effacer des bouts du ruban) ne saurait pas
					// donner ses terminaisons a chaque tiret.
					NkShape dashes;
					const NkShape *toThicken = &local;
					if (src.style.nDashes > 0) {
						const float32 scaleDash = (sx + sy) * 0.5f;
						SplitIntoDashes(local, src.style, scaleDash, dashes);
						toThicken = &dashes;
					}
					BuildStrokeShape(*toThicken, swPx * 0.5f, src.style.strokeLineCap, src.style.strokeLineJoin,
									 src.style.strokeMiterLimit, strokeShape);
					NkGradPaint strokeGP;
					bool hasStrokeGP = false;
					if (src.strokeRef[0])
						hasStrokeGP = BuildGradPaint(impl, src.strokeRef, strokeShape, src.ctm, to, strokeGP);
					const bool strokeRefUnresolved = (src.strokeRef[0] && !hasStrokeGP);
					if (strokeShape.contourStart.Size() > 0 && !strokeRefUnresolved) {
						RasterizeShape(target, strokeShape, hasStrokeGP ? &strokeGP : nullptr, mask);
					}
				}
			}
		};

		auto maskOf = [&](const char *ref, const NkShape &forShape) -> const uint8 * {
			if (!ref || !ref[0])
				return nullptr;
			const NkClipPath *cp = FindClip(impl, ref);
			if (!cp || cp->shapes.IsEmpty())
				return nullptr;
			// objectBoundingBox : le clip est decrit dans le carre unite de la boite
			// de CETTE forme -- il ne peut donc pas etre partage entre formes.
			const bool shareable = cp->userSpace;
			if (shareable) {
				for (uint32 i = 0; i < masks.Size(); ++i)
					if (SvgStrCmp(masks[i].id, ref) == 0)
						return masks[i].px.IsEmpty() ? nullptr : &masks[i].px[0];
			}
			// bbox de la forme a decouper (en destination), pour objectBoundingBox
			NkSVGTransform toDest = mView;
			if (!cp->userSpace) {
				float32 minx = 1e30f, miny = 1e30f, maxx = -1e30f, maxy = -1e30f;
				for (uint32 k = 0; k < forShape.xs.Size(); ++k) {
					float32 x = forShape.xs[k], y = forShape.ys[k];
					mView.Apply(x, y);
					if (x < minx)
						minx = x;
					if (x > maxx)
						maxx = x;
					if (y < miny)
						miny = y;
					if (y > maxy)
						maxy = y;
				}
				float32 w = maxx - minx, h = maxy - miny;
				if (w <= 0.f)
					w = 1.f;
				if (h <= 0.f)
					h = 1.f;
				toDest = NkSVGTransform::Translate(minx, miny) * NkSVGTransform::Scale(w, h);
			}
			// on rasterise les formes du clip en BLANC OPAQUE : leur alpha EST le masque
			NkImage buffer = NkImage::Alloc(outW, outH, NkImagePixelFormat::NK_ImagePixelFormat_RGBA32);
			if (!buffer.IsValid())
				return nullptr;
			for (uint32 f = 0; f < cp->shapes.Size(); ++f) {
				const NkShape &src = cp->shapes[f];
				NkShape loc;
				loc.style = src.style;
				if (!cp->mask) {
					// UN DECOUPAGE NE CONNAIT QUE DEDANS / DEHORS : la couleur des
					// formes du <clipPath> n'a aucun sens, on peint en blanc opaque et
					// c'est leur COUVERTURE qui devient le masque.
					loc.style.fill = NkSVGColor::White();
					loc.style.stroke = NkSVGColor::None();
					loc.style.opacity = 1.f;
					loc.style.fillOpacity = 1.f;
				}
				// UN MASQUE, lui, garde ses couleurs : c'est leur LUMINANCE qu'on lira.
				loc.style.visible = true;
				// `clip-rule` est le fill-rule des formes du clip : il est deja dans
				// leur style, lu comme n'importe quel attribut.
				for (uint32 k = 0; k < src.xs.Size(); ++k) {
					float32 x = src.xs[k], y = src.ys[k];
					toDest.Apply(x, y);
					loc.xs.PushBack(x);
					loc.ys.PushBack(y);
				}
				for (uint32 k = 0; k < src.contourStart.Size(); ++k) {
					loc.contourStart.PushBack(src.contourStart[k]);
					loc.contourLen.PushBack(src.contourLen[k]);
				}
				// LE DEGRADE D'UN MASQUE DOIT ETRE RESOLU COMME LES AUTRES. Sans ca,
				// `fill="url(#g)"` n'est pas une couleur lisible et retombe sur du
				// NOIR -- or un masque noir cache tout : le fondu, qui est l'usage
				// principal d'un <mask>, rendait une image entierement vide.
				NkGradPaint gp;
				bool aGrad = false;
				if (cp->mask && src.fillRef[0])
					aGrad = BuildGradPaint(impl, src.fillRef, loc, src.ctm, toDest, gp);
				if (cp->mask && src.fillRef[0] && !aGrad)
					continue; // reference morte : ne rien peindre plutot que du noir
				RasterizeShape(buffer, loc, aGrad ? &gp : nullptr, nullptr);
				// (18/12/2026) LE TRAIT D'UNE FORME DE <mask>. La norme peint le contenu d'un masque
				// comme tout dessin : le remplissage PUIS le trait. Seul le remplissage etait peint, en silence : un
				// anneau trace au trait (fill="none" stroke="#fff") disparaissait du masque, et l'embleme d'Unkeny
				// perdait son anneau exterieur et son sourire. Un <clipPath>, lui, ne garde que la geometrie : son
				// trait reste ignore. Banc : NKImage_Tests, palier <mask>, M5 (sans cette ligne : alpha 0 sur l'anneau,
				// M5 ROUGE).
				if (cp->mask)
					paintStroke(buffer, src, loc, toDest, nullptr);
			}
			MaskCache mc;
			SvgStrNCpy(mc.id, ref, sizeof(mc.id) - 1);
			mc.px.Resize((usize)outW * (usize)outH);
			const uint8 *tp = buffer.Pixels();
			for (int32 i = 0; i < outW * outH; ++i) {
				const usize o = (usize)i * 4u;
				if (!cp->mask || cp->typeAlpha) {
					mc.px[(uint32)i] = tp[o + 3u];
				} else {
					// LUMINANCE (coefficients de luminosite de sRGB, ceux que la norme
					// SVG donne pour `mask`), ponderee par l'alpha : un blanc opaque
					// laisse tout passer, un noir opaque bloque tout, un transparent
					// aussi.
					const float32 lum =
						0.2125f * (float32)tp[o + 0u] + 0.7154f * (float32)tp[o + 1u] + 0.0721f * (float32)tp[o + 2u];
					const float32 v = lum * ((float32)tp[o + 3u] / 255.f);
					mc.px[(uint32)i] = (uint8)(v > 255.f ? 255.f : (v < 0.f ? 0.f : v));
				}
			}
			masks.PushBack(traits::NkMove(mc));
			return &masks[masks.Size() - 1].px[0];
		};

		/// L'INTERSECTION des masques herites. Un seul clip : on rend le sien, sans
		/// copie. Plusieurs : on multiplie -- ne garder que ce que TOUS gardent.
		NkVector<uint8> clipComposed;
		auto clipDe = [&](const NkShape &src) -> const uint8 * {
			if (src.nClips <= 0)
				return nullptr;
			if (src.nClips == 1)
				return maskOf(src.clipRefs[0], src);
			clipComposed.Clear();
			clipComposed.Resize((usize)outW * (usize)outH);
			for (int32 i = 0; i < outW * outH; ++i)
				clipComposed[(uint32)i] = 255u;
			bool un = false;
			for (int32 c = 0; c < src.nClips; ++c) {
				const uint8 *m = maskOf(src.clipRefs[c], src);
				if (!m)
					continue;
				un = true;
				for (int32 i = 0; i < outW * outH; ++i)
					clipComposed[(uint32)i] = (uint8)(((int32)clipComposed[(uint32)i] * (int32)m[i] + 127) / 255);
			}
			return un ? &clipComposed[0] : nullptr;
		};

		// ── LES TUILES DE MOTIF, rasterisees a la demande et GARDEES ───────────
		struct TileCache {
				char id[64] = {0};
				NkImage img;
				float32 perX = 1.f, perY = 1.f;
				NkSVGTransform base; ///< motif -> pixels (sans le modulo)
		};

		NkVector<TileCache> tiles;

		/// @return false si le motif est inconnu ou vide (l'appelant ne peint alors
		///         RIEN plutot qu'un aplat noir : une reference morte n'est pas une
		///         couleur).
		auto patternFor = [&](const char *ref, const NkShape &forShape, NkPatternPaint &mp) -> bool {
			const NkPattern *m = FindPattern(impl, ref);
			if (!m)
				return false;
			// un pattern peut heriter le CONTENU d'un autre (href) : c'est ainsi que
			// les exporteurs declinent un motif en plusieurs couleurs.
			const NkPattern *content = m;
			if (m->shapes.IsEmpty() && m->href[0]) {
				const NkPattern *h = FindPattern(impl, m->href);
				if (h)
					content = h;
			}
			if (content->shapes.IsEmpty())
				return false;

			// la bbox de la forme a remplir (objectBoundingBox est le defaut ici)
			float32 minx = 1e30f, miny = 1e30f, maxx = -1e30f, maxy = -1e30f;
			for (uint32 k = 0; k < forShape.xs.Size(); ++k) {
				const float32 x = forShape.xs[k], y = forShape.ys[k];
				if (x < minx)
					minx = x;
				if (x > maxx)
					maxx = x;
				if (y < miny)
					miny = y;
				if (y > maxy)
					maxy = y;
			}
			float32 bw = maxx - minx, bh = maxy - miny;
			if (bw <= 0.f)
				bw = 1.f;
			if (bh <= 0.f)
				bh = 1.f;

			// la periode et l'origine, en PIXELS de destination
			const float32 scaleX = math::NkSqrt(mView.a * mView.a + mView.b * mView.b);
			const float32 scaleY = math::NkSqrt(mView.c * mView.c + mView.d * mView.d);
			float32 perX, perY, ox, oy;
			if (m->userSpace) {
				perX = m->w * scaleX;
				perY = m->h * scaleY;
				float32 px = m->x, py = m->y;
				mView.Apply(px, py);
				ox = px;
				oy = py;
			} else { // objectBoundingBox : fractions de la boite
				perX = m->w * bw;
				perY = m->h * bh;
				ox = minx + m->x * bw;
				oy = miny + m->y * bh;
			}
			if (perX <= 0.5f || perY <= 0.5f)
				return false;

			char key[80];
			NkSnprintf(key, sizeof(key), "%s|%d|%d", ref, (int32)(perX * 4.f), (int32)(perY * 4.f));
			TileCache *tc = nullptr;
			for (uint32 i = 0; i < tiles.Size(); ++i)
				if (SvgStrCmp(tiles[i].id, key) == 0)
					tc = &tiles[i];
			if (!tc) {
				int32 tw = (int32)math::NkCeil(perX), th = (int32)math::NkCeil(perY);
				if (tw < 1)
					tw = 1;
				if (th < 1)
					th = 1;
				if (tw > 2048)
					tw = 2048;
				if (th > 2048)
					th = 2048;
				TileCache newTile;
				SvgStrNCpy(newTile.id, key, sizeof(newTile.id) - 1);
				newTile.img = NkImage::Alloc(tw, th, NkImagePixelFormat::NK_ImagePixelFormat_RGBA32);
				if (!newTile.img.IsValid())
					return false;
				newTile.perX = perX;
				newTile.perY = perY;
				// le contenu -> la tuile : viewBox si elle existe, sinon l'echelle
				// des unites utilisateur.
				NkSVGTransform toTile;
				if (m->aViewBox)
					toTile = NkSVGTransform::Scale((float32)tw / m->vbW, (float32)th / m->vbH) *
							 NkSVGTransform::Translate(-m->vbX, -m->vbY);
				else if (m->contentUserSpace)
					toTile = NkSVGTransform::Scale(perX / (m->userSpace ? m->w : (m->w * bw / scaleX)),
												   perY / (m->userSpace ? m->h : (m->h * bh / scaleY)));
				else
					toTile = NkSVGTransform::Scale((float32)tw, (float32)th);
				for (uint32 f = 0; f < content->shapes.Size(); ++f) {
					const NkShape &sf = content->shapes[f];
					NkShape loc;
					loc.style = sf.style;
					loc.style.visible = true;
					for (uint32 k = 0; k < sf.xs.Size(); ++k) {
						float32 x = sf.xs[k], y = sf.ys[k];
						toTile.Apply(x, y);
						loc.xs.PushBack(x);
						loc.ys.PushBack(y);
					}
					for (uint32 k = 0; k < sf.contourStart.Size(); ++k) {
						loc.contourStart.PushBack(sf.contourStart[k]);
						loc.contourLen.PushBack(sf.contourLen[k]);
					}
					NkGradPaint gp;
					bool aGrad = false;
					if (sf.fillRef[0])
						aGrad = BuildGradPaint(impl, sf.fillRef, loc, sf.ctm, toTile, gp);
					if (sf.fillRef[0] && !aGrad)
						continue;
					RasterizeShape(newTile.img, loc, aGrad ? &gp : nullptr, nullptr, nullptr);
				}
				tiles.PushBack(traits::NkMove(newTile));
				tc = &tiles[tiles.Size() - 1];
			}
			// pixel -> espace du motif : on translate a l'origine, puis on defait
			// `patternTransform`.
			NkSVGTransform toPixels = NkSVGTransform::Translate(ox, oy) * m->xform;
			if (!Invert(toPixels, mp.inv))
				return false;
			mp.tile = &tc->img;
			mp.periodX = tc->perX;
			mp.periodY = tc->perY;
			return true;
		};

		auto paint = [&](NkImage &target, const NkShape &src) {
			// ── UNE IMAGE SE POSE (pas de remplissage, pas de trait) ───────────
			if (src.IsImage()) {
				NkShape imageShape;
				imageShape.style = src.style;
				imageShape.ix = src.ix;
				imageShape.iy = src.iy;
				imageShape.iw = src.iw;
				imageShape.ih = src.ih;
				imageShape.fit = src.fit;
				imageShape.alignX = src.alignX;
				imageShape.alignY = src.alignY;
				for (uint32 k = 0; k < src.xs.Size(); ++k) {
					float32 x = src.xs[k], y = src.ys[k];
					mView.Apply(x, y);
					imageShape.xs.PushBack(x);
					imageShape.ys.PushBack(y);
				}
				// les pixels sont REFERENCES, jamais copies ni deplaces : Rasterize()
				// reste const et rejouable a plusieurs tailles, comme son contrat le dit.
				RasterizeImage(target, imageShape, src.img, mView * src.ctm);
				return;
			}
			// Construit un NkShape transforme localement (sans toucher la source).
			NkShape local;
			local.style = src.style;
			local.xs.Reserve(src.xs.Size());
			local.ys.Reserve(src.ys.Size());
			for (uint32 k = 0; k < src.xs.Size(); ++k) {
				float32 x = src.xs[k], y = src.ys[k];
				mView.Apply(x, y);
				local.xs.PushBack(x);
				local.ys.PushBack(y);
			}
			for (uint32 k = 0; k < src.contourStart.Size(); ++k) {
				local.contourStart.PushBack(src.contourStart[k]);
				local.contourLen.PushBack(src.contourLen[k]);
			}
			// ── Rasterise le fill (couleur unie OU gradient) ───────────────────
			NkGradPaint fillGP;
			NkPatternPaint fillMP;
			bool hasFillGP = false, hasFillMP = false;
			if (src.fillRef[0]) {
				hasFillGP = BuildGradPaint(impl, src.fillRef, local, src.ctm, mView, fillGP);
				if (!hasFillGP)
					hasFillMP = patternFor(src.fillRef, local, fillMP);
			}
			const bool fillRefUnresolved = (src.fillRef[0] && !hasFillGP && !hasFillMP);
			const uint8 *mask = clipDe(src);
			if (!fillRefUnresolved)
				RasterizeShape(target, local, hasFillGP ? &fillGP : nullptr, mask, hasFillMP ? &fillMP : nullptr);

			// ── Le stroke : le bloc est DEPLACE dans paintStroke (plus haut, 18/12/2026), qui sert aussi au <mask>.
			paintStroke(target, src, local, mView, mask);
		};

		// ─────────────────────────────────────────────────────────────────────────
		// L'ORDRE DE PEINTURE : forme par forme, SAUF un groupe filtre, qui part
		// dans un calque. Les formes d'un meme <g filter> se suivent (parcours en
		// profondeur), et chaque OUVERTURE de groupe filtre a son propre numero
		// d'instance : deux freres qui portent le meme filtre font deux ombres, pas
		// une ombre sur leur union.
		// ─────────────────────────────────────────────────────────────────────────
		const float32 scaleX = math::NkSqrt(mView.a * mView.a + mView.b * mView.b);
		const float32 scaleY = math::NkSqrt(mView.c * mView.c + mView.d * mView.d);
		uint32 i = 0;
		while (i < impl->shapes.Size()) {
			const int32 inst = impl->shapes[i].filterInst;
			if (inst == 0) {
				paint(img, impl->shapes[i]);
				++i;
				continue;
			}
			uint32 j = i;
			while (j < impl->shapes.Size() && impl->shapes[j].filterInst == inst)
				++j;
			const NkFilter *fl = FindFilter(impl, impl->shapes[i].filterRef);
			NkImage layer;
			if (fl)
				layer = NkImage::Alloc(outW, outH, NkImagePixelFormat::NK_ImagePixelFormat_RGBA32);
			if (!fl || !layer.IsValid()) {
				// filtre inconnu, sans feDropShadow, ou memoire refusee : on peint le
				// groupe TEL QUEL. Perdre l'ombre est un moindre mal ; perdre le
				// groupe n'en serait pas un.
				for (uint32 k = i; k < j; ++k)
					paint(img, impl->shapes[k]);
				i = j;
				continue;
			}
			for (uint32 k = i; k < j; ++k)
				paint(layer, impl->shapes[k]);
			// LE GRAPHE remplace le groupe par son resultat -- l'ombre n'est plus un
			// cas particulier, c'est une primitive parmi d'autres.
			NkImage filter = EvaluateFilter(*fl, layer, scaleX, scaleY);
			ComposeLayer(img, filter.IsValid() ? filter : layer);
			i = j;
		}
		return img;
	}

	int32 NkSVGImage::NaturalWidth() const noexcept {
		const NkSVGImageImpl *impl = (const NkSVGImageImpl *)mImpl;
		return impl ? (int32)impl->svgW : 0;
	}

	int32 NkSVGImage::NaturalHeight() const noexcept {
		const NkSVGImageImpl *impl = (const NkSVGImageImpl *)mImpl;
		return impl ? (int32)impl->svgH : 0;
	}

	int32 NkSVGImage::SkippedCount() const noexcept {
		const NkSVGImageImpl *impl = (const NkSVGImageImpl *)mImpl;
		return impl ? impl->skips.nb : 0;
	}

	const char *NkSVGImage::SkippedAt(int32 idx) const noexcept {
		const NkSVGImageImpl *impl = (const NkSVGImageImpl *)mImpl;
		if (!impl || idx < 0 || idx >= impl->skips.nb)
			return nullptr;
		return impl->skips.names[idx];
	}

	int32 NkSVGImage::ShapeCount() const noexcept {
		const NkSVGImageImpl *impl = (const NkSVGImageImpl *)mImpl;
		return impl ? (int32)impl->shapes.Size() : 0;
	}

	NkSVGShapeView NkSVGImage::GetShape(int32 idx) const noexcept {
		NkSVGShapeView v;
		const NkSVGImageImpl *impl = (const NkSVGImageImpl *)mImpl;
		if (!impl || idx < 0 || (uint32)idx >= impl->shapes.Size())
			return v;
		v.mShapePtr = &impl->shapes[(uint32)idx];
		return v;
	}

	bool NkSVGImage::TriangulateAll(NkVector<float32> &outXs, NkVector<float32> &outYs, NkVector<uint32> &outIndices,
									NkVector<uint32> &outTriColors) const noexcept {
		const NkSVGImageImpl *impl = (const NkSVGImageImpl *)mImpl;
		if (!impl)
			return false;
		outXs.Clear();
		outYs.Clear();
		outIndices.Clear();
		outTriColors.Clear();
		for (uint32 i = 0; i < impl->shapes.Size(); ++i) {
			const NkShape &sh = impl->shapes[i];
			if (sh.style.fill.none)
				continue;
			// Triangulate cette shape : chaque triangle produit hérite la couleur fill.
			NkSVGShapeView v;
			v.mShapePtr = &sh;
			const uint32 baseIdx = (uint32)outXs.Size();
			const int32 trisBefore = (int32)(outIndices.Size() / 3);
			v.Triangulate(outXs, outYs, outIndices, baseIdx);
			const int32 trisAfter = (int32)(outIndices.Size() / 3);
			// Couleur fill premultipliee par opacity * fillOpacity.
			const float32 a = (float32)sh.style.fill.a / 255.f * sh.style.opacity * sh.style.fillOpacity;
			const uint32 col = PackRGBA(sh.style.fill.r, sh.style.fill.g, sh.style.fill.b, (uint8)(a * 255.f));
			for (int32 k = trisBefore; k < trisAfter; ++k) {
				outTriColors.PushBack(col);
			}
		}
		return true;
	}

	void NkSVGImage::Free() noexcept {
		NkSVGImageImpl *impl = (NkSVGImageImpl *)mImpl;
		if (impl) {
			impl->~NkSVGImageImpl();
			NkFree(impl);
			mImpl = nullptr;
		}
		this->~NkSVGImage();
		NkFree(this);
	}

	// ═════════════════════════════════════════════════════════════════════════════
	// SECTION 11 — NkSVGCodec API publique
	// ═════════════════════════════════════════════════════════════════════════════

	NkImage NkSVGCodec::Decode(const uint8 *data, usize size, int32 outW, int32 outH) noexcept {
		// Pipe-through : on parse en NkSVGImage puis on rasterise. Une seule passe
		// si l'appelant n'a pas besoin de conserver la representation vectorielle.
		NkSVGImage *svg = NkSVGImage::LoadFromMemory(data, size);
		if (!svg)
			return NkImage();
		// NkSVGImage reste une ressource tas explicite : on la libere ici.
		// Seule l'image rasterisee est un type valeur, rendue par valeur.
		NkImage img = svg->Rasterize(outW, outH);
		svg->Free();
		return img;
	}

	void NkSVGCodec::SetDefaultGlyphSource(NkIGlyphSource *source) noexcept {
		gDefaultSource = source;
	}

	NkIGlyphSource *NkSVGCodec::GetDefaultGlyphSource() noexcept {
		return gDefaultSource;
	}

	NkImage NkSVGCodec::Decode(const uint8 *data, usize size, int32 outW, int32 outH, const char *baseDir,
							   NkIGlyphSource *glyphs) noexcept {
		NkSVGImage *svg = NkSVGImage::LoadFromMemory(data, size, baseDir, glyphs);
		if (!svg)
			return NkImage();
		NkImage img = svg->Rasterize(outW, outH);
		svg->Free();
		return img;
	}

	NkImage NkSVGCodec::DecodeFromFile(const char *path, int32 outW, int32 outH) noexcept {
		NkSVGImage *svg = NkSVGImage::LoadFromFile(path);
		if (!svg)
			return NkImage();
		NkImage img = svg->Rasterize(outW, outH);
		svg->Free();
		return img;
	}

	// L'encodage SVG (NkImage -> SVG enrobant un PNG base64) n'est pas prioritaire.
	// On le laisse stub pour l'instant ; a implementer si besoin.
	// 25/12/2026 : ÉCRIT (c'était un bouchon qui rendait toujours false). Ancien bouchon gardé :
	// bool NkSVGCodec::Encode(const NkImage &, uint8 *&, usize &) noexcept {
	// 	return false;
	// }
	//
	// bool NkSVGCodec::EncodeToFile(const NkImage &, const char *) noexcept {
	// 	return false;
	// }

	// L'image est encodée en PNG (sans perte), puis enrobée dans un <image> de même taille, en base64 :
	// le document se relit par Decode (le chemin « data:image/png;base64 » de <image>). Ce n'est pas une
	// vectorisation. Une image en flottants passe d'abord en RGBA32 ou RGB24 (le PNG veut des entiers).
	bool NkSVGCodec::Encode(const NkImage &img, uint8 *&out, usize &outSize) noexcept {
		out = nullptr;
		outSize = 0;
		if (!img.IsValid())
			return false;
		const NkImage *src = &img;
		NkImage conv;
		if (img.Format() == NkImagePixelFormat::NK_ImagePixelFormat_RGBA128_F ||
			img.Format() == NkImagePixelFormat::NK_ImagePixelFormat_RGB96_F) {
			conv = img.Convert(img.Channels() == 4 ? NkImagePixelFormat::NK_ImagePixelFormat_RGBA32
												   : NkImagePixelFormat::NK_ImagePixelFormat_RGB24);
			if (!conv.IsValid())
				return false;
			src = &conv;
		}
		uint8 *png = nullptr;
		usize pngSize = 0;
		if (!NkPNGCodec::Encode(*src, png, pngSize) || !png || pngSize == 0) {
			if (png)
				memory::NkFree(png);
			return false;
		}
		const NkString b64 = encoding::base64::NkEncode(png, pngSize);
		memory::NkFree(png);
		if (b64.Length() == 0)
			return false;
		const int32 w = src->Width();
		const int32 h = src->Height();
		NkString svg =
			NkString::Fmtf("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
						   "<svg xmlns=\"http://www.w3.org/2000/svg\" xmlns:xlink=\"http://www.w3.org/1999/xlink\" "
						   "width=\"%d\" height=\"%d\" viewBox=\"0 0 %d %d\">\n"
						   "<image x=\"0\" y=\"0\" width=\"%d\" height=\"%d\" href=\"data:image/png;base64,",
						   w, h, w, h, w, h);
		svg.Append(b64);
		svg.Append("\"/>\n</svg>\n");
		const usize n = static_cast<usize>(svg.Length());
		out = static_cast<uint8 *>(memory::NkAlloc(n));
		if (!out)
			return false;
		memory::NkMemCopy(out, svg.CStr(), n);
		outSize = n;
		return true;
	}

	bool NkSVGCodec::EncodeToFile(const NkImage &img, const char *path) noexcept {
		if (!path)
			return false;
		uint8 *data = nullptr;
		usize size = 0;
		if (!Encode(img, data, size))
			return false;
		NkVector<nk_uint8> bytes;
		bytes.Resize(size);
		memory::NkMemCopy(bytes.Data(), data, size);
		memory::NkFree(data);
		return NkFile::WriteAllBytes(path, bytes);
	}

} // namespace nkentseu
