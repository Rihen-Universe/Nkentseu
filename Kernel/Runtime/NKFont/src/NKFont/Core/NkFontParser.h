// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkFontParser.h
// =============================================================================
// Description :
//   Parser TTF/OTF/WOFF + rastériseur scanline + SDF.
//
// Formats supportés :
//   ✅ TTF SimpleGlyph + CompositeGlyph
//   ✅ TTC (TrueType Collection) via faceIndex
//   ✅ OTF avec table glyf (contours TrueType)
//   ✅ OTF/CFF (Type 2 charstrings — interpréteur intégré)
//   ✅ WOFF (décompresseur zlib intégré)
//   ⚠  WOFF2 (Brotli — non supporté, dépendance externe requise)
//   ✅ cmap format 4 (BMP) et format 12 (full Unicode)
//   ✅ kern table format 0
//   ✅ SDF generation (Signed Distance Field)
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

/**
 * @file NkFontParser.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Lecture des polices TTF, OTF, CFF et WOFF (tables, glyphes, mesures), rasteriseur de glyphes, calage, SDF.
 * @note Unités : les fonctions sans facteur d'échelle parlent en unités de dessin de la police (unitsPerEm par
 *       cadratin, y vers le haut) ; les fonctions de bitmap parlent en texels (y vers le bas).
 * @ingroup NKFont
 */

#pragma once

#ifndef NK_NKFONT_CORE_NKFONTPARSER_H
#define NK_NKFONT_CORE_NKFONTPARSER_H

#include "NkFontTypes.h"

namespace nkentseu {
	namespace nkfont {

		// ============================================================
		// Big-endian readers
		// ============================================================

		/**
		 * @fn NkReadU8
		 * @brief Lit un octet non signé.
		 * @param p Adresse de l'octet (non nulle, lisible).
		 * @return L'octet.
		 * @ingroup NKFont
		 */
		inline nkft_uint8 NkReadU8(const nkft_uint8 *p) {
			return p[0];
		}

		/**
		 * @fn NkReadU16
		 * @brief Lit un entier non signé de 16 bits rangé poids fort d'abord (ordre des polices).
		 * @param p Adresse des 2 octets.
		 * @return La valeur.
		 * @ingroup NKFont
		 */
		inline nkft_uint16 NkReadU16(const nkft_uint8 *p) {
			return (nkft_uint16)((p[0] << 8) | p[1]);
		}

		/**
		 * @fn NkReadU32
		 * @brief Lit un entier non signé de 32 bits rangé poids fort d'abord.
		 * @param p Adresse des 4 octets.
		 * @return La valeur.
		 * @ingroup NKFont
		 */
		inline nkft_uint32 NkReadU32(const nkft_uint8 *p) {
			return ((nkft_uint32)p[0] << 24) | ((nkft_uint32)p[1] << 16) | ((nkft_uint32)p[2] << 8) |
				   ((nkft_uint32)p[3]);
		}

		/**
		 * @fn NkReadI16
		 * @brief Lit un entier signé de 16 bits rangé poids fort d'abord.
		 * @param p Adresse des 2 octets.
		 * @return La valeur.
		 * @ingroup NKFont
		 */
		inline nkft_int16 NkReadI16(const nkft_uint8 *p) {
			return (nkft_int16)NkReadU16(p);
		}

		/**
		 * @fn NkReadI32
		 * @brief Lit un entier signé de 32 bits rangé poids fort d'abord.
		 * @param p Adresse des 4 octets.
		 * @return La valeur.
		 * @ingroup NKFont
		 */
		inline nkft_int32 NkReadI32(const nkft_uint8 *p) {
			return (nkft_int32)NkReadU32(p);
		}

		// ============================================================
		// NkFontDataSpan
		// ============================================================

		/**
		 * @struct NkFontDataSpan
		 * @brief Une vue sur les octets d'une police : une adresse et une taille, sans possession.
		 * @ingroup NKFont
		 */
		struct NkFontDataSpan {
				/** @brief Premier octet ; la mémoire appartient à qui a ouvert la police. */
				const nkft_uint8 *data = nullptr;
				/** @brief Nombre d'octets. */
				nkft_size size = 0;

				/**
				 * @fn IsValid
				 * @brief Dit si len octets à partir de offset sont dans la vue.
				 * @param offset Position du premier octet.
				 * @param len Nombre d'octets à lire (1 par défaut).
				 * @return true si data n'est pas nul et si offset + len ne dépasse pas size.
				 */
				bool IsValid(nkft_size offset, nkft_size len = 1) const {
					return data && (offset + len) <= size;
				}

				/**
				 * @fn At
				 * @brief L'adresse d'un octet de la vue, sans contrôle (vérifier avec IsValid).
				 * @param offset Position de l'octet.
				 * @return data + offset.
				 */
				const nkft_uint8 *At(nkft_size offset) const {
					return data + offset;
				}
		};

		// ============================================================
		// NkFontFaceInfo
		// ============================================================

		/**
		 * @struct NkFontFaceInfo
		 * @brief Une police ouverte : où sont ses tables dans ses octets, et ses mesures générales.
		 * @note Rempli par NkInitFontFace. Les octets ne sont pas copiés : garde-les vivants tant que tu t'en sers
		 *       (sauf WOFF, décompressé dans woffBuffer, que NkFreeFontFace libère). Les positions sont en octets
		 *       depuis le début des données ; 0 veut dire « table absente ».
		 * @ingroup NKFont
		 */
		struct NkFontFaceInfo {
				/** @brief Les octets de la police (ou du WOFF décompressé). */
				NkFontDataSpan data;

				// Offsets tables TTF
				/** @brief Position de la table cmap (caractères vers glyphes). */
				nkft_uint32 cmap = 0;
				/** @brief Position de la table loca (où commence chaque glyphe dans glyf). */
				nkft_uint32 loca = 0;
				/** @brief Position de la table head (en-tête). */
				nkft_uint32 head = 0;
				/** @brief Position de la table glyf (contours TrueType). */
				nkft_uint32 glyf = 0;
				/** @brief Position de la table hhea (mesures horizontales générales). */
				nkft_uint32 hhea = 0;
				/** @brief Position de la table hmtx (avance et approche de chaque glyphe). */
				nkft_uint32 hmtx = 0;
				/** @brief Position de la table kern (crénage, format 0). */
				nkft_uint32 kern = 0;
				/** @brief Position de la table GPOS (repérée, pas lue). */
				nkft_uint32 gpos = 0;
				/** @brief Position de la table OS/2. */
				nkft_uint32 os2 = 0;
				/** @brief Position de la table name. */
				nkft_uint32 name_ = 0;
				/** @brief Position de la table CFF d'un OpenType à contours PostScript. */
				nkft_uint32 cff = 0;

				// Métriques
				/** @brief Unités de dessin par cadratin (souvent 1000 ou 2048). */
				nkft_int32 unitsPerEm = 0;
				/** @brief Format de loca : 0 (positions sur 16 bits, divisées par 2) ou 1 (32 bits). */
				nkft_int32 indexToLocFormat = 0;
				/** @brief Hauteur au-dessus de la ligne de base, en unités de dessin. */
				nkft_int32 ascent = 0;
				/** @brief Profondeur sous la ligne de base, en unités de dessin (négative). */
				nkft_int32 descent = 0;
				/** @brief Interligne ajouté entre deux lignes, en unités de dessin. */
				nkft_int32 lineGap = 0;
				/** @brief Nombre de glyphes de la police. */
				nkft_int32 numGlyphs = 0;
				/** @brief Nombre d'entrées complètes de hmtx (les glyphes suivants reprennent la dernière avance). */
				nkft_int32 numHMetrics = 0;

				// cmap sélectionnée
				/** @brief Position de la sous-table cmap Unicode retenue (0 : aucune). */
				nkft_uint32 cmapTableOffset = 0;
				/** @brief Format de cette sous-table (4 ou 12). */
				nkft_int32 cmapFormat = 0;

				// Type
				/** @brief true si les contours sont en CFF (PostScript) plutôt qu'en glyf. */
				bool isCFF = false;

				// CFF base (offset dans data du début de la table CFF)
				/** @brief Début de la table CFF dans data. */
				nkft_uint32 cffBase = 0;

				// ── CFF COMPLET (06/10, NkFontCff.cpp) ─────────────────────────────
				// Rempli par NkCffInit, pour la table « CFF » d'un OpenType (OTTO) comme
				// pour un CFF NU (PDF /FontFile3 : Type1C, CIDFontType0C), qui n'a ni
				// en-tete sfnt, ni cmap, ni hmtx. Offsets ABSOLUS dans `data` ; 0 = absent.
				/** @brief CFF sans enveloppe OpenType. */
				bool bareCff = false;
				/** @brief longueur de la table CFF. */
				nkft_uint32 cffLen = 0;
				/** @brief INDEX CharStrings. */
				nkft_uint32 cffCharStrings = 0;
				/** @brief Nombre de glyphes des CharStrings. */
				nkft_int32 cffNumGlyphs = 0;
				/** @brief INDEX des subroutines GLOBALES. */
				nkft_uint32 cffGSubrs = 0;
				/** @brief INDEX des chaines (SID >= 391). */
				nkft_uint32 cffStrings = 0;
				/** @brief DICT prive (police non CID) : position et longueur. */
				nkft_uint32 cffPrivate = 0, cffPrivateLen = 0;
				/** @brief valeur du DICT : 0/1/2 predefini, sinon relatif. */
				nkft_uint32 cffCharset = 0;
				/** @brief valeur du DICT : 0/1 predefini, sinon relatif. */
				nkft_uint32 cffEncoding = 0;
				/** @brief police CID (ROS) : FDArray + FDSelect. */
				bool cffCid = false;
				/** @brief INDEX FDArray d'une police CID. */
				nkft_uint32 cffFDArray = 0;
				/** @brief Table FDSelect d'une police CID (formats 0 et 3). */
				nkft_uint32 cffFDSelect = 0;
				/** @brief Matrice de la police (FontMatrix), 0,001 par défaut. */
				nkft_float32 cffMatrix[6] = {0.001f, 0.f, 0.f, 0.001f, 0.f, 0.f};

				// cmaps NON Unicode, gardees pour les polices SYMBOLIQUES des PDF :
				// (3,0) Microsoft Symbol et (1,0) Macintosh Roman (ISO 32000, 9.6.6.4).
				/** @brief Position de la sous-table cmap (3,0) Microsoft Symbol (0 : absente). */
				nkft_uint32 cmapSymOffset = 0;
				/** @brief Son format. */
				nkft_int32 cmapSymFormat = 0;
				/** @brief Position de la sous-table cmap (1,0) Macintosh Roman (0 : absente). */
				nkft_uint32 cmapMacOffset = 0;
				/** @brief Son format. */
				nkft_int32 cmapMacFormat = 0;

				// WOFF : buffer décompressé (à libérer via FreeFontFace)
				/** @brief Octets décompressés d'un WOFF, possédés par cette structure (NkFreeFontFace). */
				nkft_uint8 *woffBuffer = nullptr;
				/** @brief Leur taille. */
				nkft_uint32 woffBufferSize = 0;
		};

		// ============================================================
		// Vertex
		// ============================================================

		/**
		 * @struct NkFontVertex
		 * @brief Un sommet de contour, en unités de dessin : un déplacement, une ligne ou une courbe vers (x, y).
		 * @ingroup NKFont
		 */
		struct NkFontVertex {
				/** @brief Point d'arrivée (x, y), point de contrôle (cx, cy), second point de contrôle (cx1, cy1) des
				 * cubiques. */
				nkft_int16 x, y, cx, cy, cx1, cy1;
				/** @brief Nature (NK_FONT_VERTEX_*) ; padding n'est pas lu. */
				nkft_uint8 type, padding;
		};

		/**
		 * @brief Sommet qui commence un contour.
		 * @ingroup NKFont
		 */
		static constexpr nkft_uint8 NK_FONT_VERTEX_MOVE = 0;
		/**
		 * @brief Ligne droite jusqu'au sommet.
		 * @ingroup NKFont
		 */
		static constexpr nkft_uint8 NK_FONT_VERTEX_LINE = 1;
		/**
		 * @brief Bézier quadratique.
		 * @ingroup NKFont
		 */
		static constexpr nkft_uint8 NK_FONT_VERTEX_CURVE = 2;
		/**
		 * @brief Bézier cubique (CFF).
		 * @ingroup NKFont
		 */
		static constexpr nkft_uint8 NK_FONT_VERTEX_CUBIC = 3;

		/**
		 * @brief Nombre de sommets que tient un NkFontVertexBuffer.
		 * @ingroup NKFont
		 */
		static constexpr nkft_uint32 NK_FONT_MAX_VERTICES = 2048u;

		/**
		 * @struct NkFontVertexBuffer
		 * @brief Tampon fixe de sommets (2048) qui reçoit le contour d'un glyphe.
		 * @note Il pèse environ 28 Ko : à garder hors de la pile dans une boucle ou un fil au petit tas (static).
		 * @ingroup NKFont
		 */
		struct NkFontVertexBuffer {
				/** @brief Les sommets ; seuls les count premiers sont valides. */
				NkFontVertex verts[NK_FONT_MAX_VERTICES];
				/** @brief Nombre de sommets valides. */
				nkft_uint32 count = 0;

				/**
				 * @fn Push
				 * @brief Ajoute un sommet à la fin.
				 * @param v Le sommet.
				 * @return false si le tampon est plein (le sommet est perdu).
				 */
				bool Push(NkFontVertex v) {
					if (count >= NK_FONT_MAX_VERTICES)
						return false;
					verts[count++] = v;
					return true;
				}

				/**
				 * @fn Clear
				 * @brief Vide le tampon (count = 0).
				 */
				void Clear() {
					count = 0;
				}
		};

		// ============================================================
		// API principale
		// ============================================================

		/**
		 * @fn NkInitFontFace
		 * @brief Initialise depuis un buffer TTF/OTF/WOFF.
		 * WOFF est décompressé automatiquement (buffer alloué dans info->woffBuffer).
		 * Appelez FreeFontFace() pour libérer la mémoire WOFF.
		 * @note `cmapUnicodeRequired` (06/10) : vrai par defaut -- une police SANS table
		 * Unicode est refusee, comme avant (l'atlas d'interface se rabat alors sur
		 * une autre). Faux : le lecteur PDF, qui adresse les glyphes lui-meme
		 * (CID, nom, code) ; sont alors aussi acceptes un TrueType sans cmap
		 * Unicode (sous-ensembles embarques) et un CFF NU (/FontFile3).
		 * @param info La structure à remplir.
		 * @param data Les octets de la police ; ils ne sont pas copiés (sauf WOFF) : garde-les vivants.
		 * @param size Taille de data en octets.
		 * @param faceIndex Indice de la face dans une collection TTC, 0 sinon.
		 * @param cmapUnicodeRequired true : refuser une police sans table Unicode.
		 * @return false si les octets ne sont pas une police lisible.
		 * @ingroup NKFont
		 */
		bool NkInitFontFace(NkFontFaceInfo *info, const nkft_uint8 *data, nkft_size size, nkft_int32 faceIndex = 0,
							bool cmapUnicodeRequired = true);

		/**
		 * @fn NkFindGlyphIndexSymbol
		 * @brief (06/10) Glyphe d'une police SYMBOLIQUE (PDF, ISO 32000 9.6.6.4) : cmap
		 * (3,0) avec le code puis 0xF000/0xF100/0xF200 + code, sinon (1,0). 0 si rien.
		 * @param info La police.
		 * @param code Le code du caractère dans l'encodage du PDF.
		 * @return L'indice du glyphe, 0 si rien.
		 * @ingroup NKFont
		 */
		NkGlyphId NkFindGlyphIndexSymbol(const NkFontFaceInfo *info, nkft_uint32 code);

		/**
		 * @fn NkFreeFontFace
		 * @brief Libère les ressources allouées par InitFontFace (buffer WOFF).
		 * @param info La police ; les octets donnés à NkInitFontFace restent à l'appelant.
		 * @ingroup NKFont
		 */
		void NkFreeFontFace(NkFontFaceInfo *info);

		/**
		 * @fn NkFindGlyphIndex
		 * @brief Trouve le glyphe d'un caractère Unicode (cmap format 4 ou 12).
		 * @param info La police.
		 * @param cp Le point de code.
		 * @return L'indice du glyphe ; 0 (le glyphe « absent ») si le caractère n'est pas dans la police.
		 * @ingroup NKFont
		 */
		NkGlyphId NkFindGlyphIndex(const NkFontFaceInfo *info, NkFontCodepoint cp);

		/**
		 * @fn NkScaleForPixelHeight
		 * @brief Le facteur qui donne une hauteur de px pixels de l'ascendant au descendant (convention de l'atlas).
		 * @param info La police.
		 * @param px La hauteur voulue en pixels.
		 * @return px / (ascent - descent) ; 1 si la police n'a pas ces mesures.
		 * @ingroup NKFont
		 */
		nkft_float32 NkScaleForPixelHeight(const NkFontFaceInfo *info, nkft_float32 px);
		/**
		 * @fn NkScaleForEmToPixels
		 * @brief Le facteur qui donne un cadratin de px pixels (convention de CSS et SVG).
		 * @param info La police.
		 * @param px La taille du cadratin en pixels.
		 * @return px / unitsPerEm ; 1 si unitsPerEm vaut 0.
		 * @ingroup NKFont
		 */
		nkft_float32 NkScaleForEmToPixels(const NkFontFaceInfo *info, nkft_float32 px);

		/**
		 * @fn NkGetGlyphHMetrics
		 * @brief L'avance et l'approche gauche d'un glyphe, en unités de dessin.
		 * @param info La police.
		 * @param glyph L'indice du glyphe.
		 * @param aw Reçoit l'avance horizontale (facultatif).
		 * @param lsb Reçoit l'approche gauche (facultatif).
		 * @note Sans table hmtx (CFF nu), les deux valent 0.
		 * @ingroup NKFont
		 */
		void NkGetGlyphHMetrics(const NkFontFaceInfo *info, NkGlyphId glyph, nkft_int32 *aw, nkft_int32 *lsb);

		/**
		 * @fn NkGetGlyphBox
		 * @brief La boîte englobante d'un glyphe, en unités de dessin (y vers le haut).
		 * @param info La police.
		 * @param glyph L'indice du glyphe.
		 * @param x0 Reçoit le bord gauche (facultatif).
		 * @param y0 Reçoit le bas (facultatif).
		 * @param x1 Reçoit le bord droit (facultatif).
		 * @param y1 Reçoit le haut (facultatif).
		 * @return false si le glyphe n'a pas de contour (espace) ou ne se lit pas.
		 * @ingroup NKFont
		 */
		bool NkGetGlyphBox(const NkFontFaceInfo *info, NkGlyphId glyph, nkft_int32 *x0, nkft_int32 *y0, nkft_int32 *x1,
						   nkft_int32 *y1);

		/**
		 * @fn NkGetGlyphKernAdvance
		 * @brief Le crénage entre deux glyphes voisins (table kern, format 0), en unités de dessin.
		 * @param info La police.
		 * @param g1 Le glyphe de gauche.
		 * @param g2 Le glyphe de droite.
		 * @return L'ajustement à ajouter à l'avance de g1 (souvent négatif) ; 0 sans table kern.
		 * @note La table GPOS n'est pas lue : beaucoup de polices récentes n'ont de crénage que là.
		 * @ingroup NKFont
		 */
		nkft_int32 NkGetGlyphKernAdvance(const NkFontFaceInfo *info, NkGlyphId g1, NkGlyphId g2);

		/**
		 * @fn NkGetGlyphShape
		 * @brief Décode les contours d'un glyphe (TTF simple/composite, ou CFF Type 2).
		 * @param info La police.
		 * @param glyph L'indice du glyphe.
		 * @param buf Tampon de sortie, en unités de dessin.
		 * @return false si le glyphe ne se lit pas ; un glyphe sans contour peut rendre true avec count = 0.
		 * @ingroup NKFont
		 */
		bool NkGetGlyphShape(const NkFontFaceInfo *info, NkGlyphId glyph, NkFontVertexBuffer *buf);

		/**
		 * @fn NkGetFontVMetrics
		 * @brief Les mesures verticales générales, en unités de dessin.
		 * @param info La police (rien n'est écrit si elle est nulle).
		 * @param a Reçoit l'ascendant (facultatif).
		 * @param d Reçoit le descendant, négatif (facultatif).
		 * @param lg Reçoit l'interligne (facultatif).
		 * @ingroup NKFont
		 */
		void NkGetFontVMetrics(const NkFontFaceInfo *info, nkft_int32 *a, nkft_int32 *d, nkft_int32 *lg);

		/**
		 * @fn NkGetFontName
		 * @brief Prévue pour lire un nom de la table name (famille, style...).
		 * @param info La police.
		 * @param nameID L'identifiant du nom (1 : famille, 2 : style, 4 : nom complet).
		 * @param buf Tampon de sortie.
		 * @param bufLen Sa taille en octets.
		 * @return true si le nom a été écrit.
		 * @note Déclarée mais définie nulle part au 24/12/2026 : un appel ne se lie pas.
		 * @ingroup NKFont
		 */
		bool NkGetFontName(const NkFontFaceInfo *info, nkft_int32 nameID, char *buf, nkft_int32 bufLen);

		// ============================================================
		// Rastériseur
		// ============================================================

		/**
		 * @fn NkGetGlyphBitmapBox
		 * @brief Le rectangle de texels que couvre un glyphe à une échelle et un décalage donnés (y vers le bas).
		 * @param info La police.
		 * @param glyph L'indice du glyphe.
		 * @param sx Échelle horizontale (texels par unité de dessin).
		 * @param sy Échelle verticale (texels par unité de dessin).
		 * @param shx Décalage horizontal en texels.
		 * @param shy Décalage vertical en texels.
		 * @param ix0 Reçoit la colonne de gauche, arrondie vers le bas (facultatif).
		 * @param iy0 Reçoit la rangée du haut (facultatif).
		 * @param ix1 Reçoit la colonne de droite, arrondie vers le haut (facultatif).
		 * @param iy1 Reçoit la rangée du bas (facultatif).
		 * @note Un glyphe sans contour rend un rectangle vide (tout à 0).
		 * @ingroup NKFont
		 */
		void NkGetGlyphBitmapBox(const NkFontFaceInfo *info, NkGlyphId glyph, nkft_float32 sx, nkft_float32 sy,
								 nkft_float32 shx, nkft_float32 shy, nkft_int32 *ix0, nkft_int32 *iy0, nkft_int32 *ix1,
								 nkft_int32 *iy1);

		/**
		 * @fn NkMakeGlyphBitmap
		 * @brief Rasterise un glyphe : la couverture de chaque texel, de 0 à 255, anticrénelée.
		 * @param info La police.
		 * @param output Image de sortie (un octet par texel), possédée par l'appelant.
		 * @param outW Largeur de l'image en texels (celle de NkGetGlyphBitmapBox).
		 * @param outH Hauteur en texels.
		 * @param outStride Octets entre deux rangées de output.
		 * @param sx Échelle horizontale.
		 * @param sy Échelle verticale.
		 * @param shx Décalage horizontal en texels.
		 * @param shy Décalage vertical en texels.
		 * @param glyph L'indice du glyphe.
		 * @note Prend NkFontLock : le rasteriseur garde ses tampons dans des statiques.
		 * @ingroup NKFont
		 */
		void NkMakeGlyphBitmap(const NkFontFaceInfo *info, nkft_uint8 *output, nkft_int32 outW, nkft_int32 outH,
							   nkft_int32 outStride, nkft_float32 sx, nkft_float32 sy, nkft_float32 shx,
							   nkft_float32 shy, NkGlyphId glyph);

		// ============================================================
		// (27/11/2026, scripts-23) Le CALAGE VERTICAL (NkFontConfig::verticalSnapping)
		// ============================================================

		/**
		 * @struct NkVerticalSnapping
		 * @brief Des noeuds, du plus bas au plus haut : un y de la face (en unites) et le y CALE (en unites, mais
		 * tombant sur une rangee entiere de texels a l'echelle de la preparation). Entre deux noeuds : lineaire ;
		 * au-dela des bouts : la pente 1 (le contour d'origine, decale).
		 * @ingroup NKFont
		 */
		struct NkVerticalSnapping {
				/** @brief Nombre de noeuds au plus. */
				static constexpr nkft_int32 NK_SNAPPING_MAX = 12;
				/** @brief Nombre de noeuds remplis. */
				nkft_int32 n = 0;
				/** @brief Les y d'origine des noeuds, en unités de dessin, croissants. */
				nkft_float32 src[NK_SNAPPING_MAX] = {};
				/** @brief Les y calés correspondants. */
				nkft_float32 dst[NK_SNAPPING_MAX] = {};
				/**
				 * @brief (scripts-23) Les HAMPES (NkFontConfig::stemSnapping) : chaque glyphe cale aussi ses fûts
				 * verticaux sur des colonnes entieres (largeur entiere, au moins un texel), calcules sur sa forme. Ne
				 * se pose qu'a un texel par pixel (oversampleH = 1).
				 */
				bool stems = false;
				/** @brief La hauteur d'x de la face, en unites (0 : inconnue) : la longueur minimale d'un fût s'en
				 * deduit. */
				nkft_float32 xHeight = 0.f;
		};

		/**
		 * @fn NkPrepareVerticalSnapping
		 * @brief Les noeuds de `info` a l'echelle verticale `sy` (texels par unite, oversampleV compris) : la ligne de
		 * base, la hauteur d'x (le haut de « x »), les capitales (« H »), les montantes (« d »), les descendantes (« p
		 * »), et les depassements des rondes (« o », « O ») arrondis a part. false : aucune lettre de reference.
		 * @param info La police.
		 * @param sy L'échelle verticale (texels par unité de dessin).
		 * @param out Les noeuds à remplir.
		 * @return false si la police n'a aucune des lettres de référence (out est alors sans noeud).
		 * @ingroup NKFont
		 */
		bool NkPrepareVerticalSnapping(const NkFontFaceInfo *info, nkft_float32 sy, NkVerticalSnapping *out);

		/**
		 * @fn NkSnapY
		 * @brief Le y cale (en unites) de `y` (en unites).
		 * @param c Les noeuds de NkPrepareVerticalSnapping.
		 * @param y Un y de la police, en unités de dessin.
		 * @return Le y calé, en unités de dessin.
		 * @ingroup NKFont
		 */
		nkft_float32 NkSnapY(const NkVerticalSnapping &c, nkft_float32 y);

		/**
		 * @fn NkGetGlyphBitmapBoxSnapped
		 * @brief NkGetGlyphBitmapBox et NkMakeGlyphBitmap, le contour cale par `c` (nul : exactement les fonctions
		 * d'avant).
		 * @param info La police.
		 * @param glyph L'indice du glyphe.
		 * @param sx Échelle horizontale.
		 * @param sy Échelle verticale.
		 * @param shx Décalage horizontal en texels.
		 * @param shy Décalage vertical en texels.
		 * @param ix0 Reçoit la colonne de gauche (facultatif).
		 * @param iy0 Reçoit la rangée du haut (facultatif).
		 * @param ix1 Reçoit la colonne de droite (facultatif).
		 * @param iy1 Reçoit la rangée du bas (facultatif).
		 * @param c Les noeuds du calage, ou nullptr.
		 * @ingroup NKFont
		 */
		void NkGetGlyphBitmapBoxSnapped(const NkFontFaceInfo *info, NkGlyphId glyph, nkft_float32 sx, nkft_float32 sy,
										nkft_float32 shx, nkft_float32 shy, nkft_int32 *ix0, nkft_int32 *iy0,
										nkft_int32 *ix1, nkft_int32 *iy1, const NkVerticalSnapping *c);

		/**
		 * @fn NkMakeGlyphBitmapSnapped
		 * @brief Rasterise un glyphe dont le contour est d'abord calé par c (NkMakeGlyphBitmap si c est nul).
		 * @param info La police.
		 * @param output Image de sortie, possédée par l'appelant.
		 * @param outW Largeur en texels (celle de NkGetGlyphBitmapBoxSnapped).
		 * @param outH Hauteur en texels.
		 * @param outStride Octets entre deux rangées.
		 * @param sx Échelle horizontale.
		 * @param sy Échelle verticale.
		 * @param shx Décalage horizontal en texels.
		 * @param shy Décalage vertical en texels.
		 * @param glyph L'indice du glyphe.
		 * @param c Les noeuds du calage, ou nullptr.
		 * @note Prend NkFontLock.
		 * @ingroup NKFont
		 */
		void NkMakeGlyphBitmapSnapped(const NkFontFaceInfo *info, nkft_uint8 *output, nkft_int32 outW, nkft_int32 outH,
									  nkft_int32 outStride, nkft_float32 sx, nkft_float32 sy, nkft_float32 shx,
									  nkft_float32 shy, NkGlyphId glyph, const NkVerticalSnapping *c);

		// ============================================================
		// SDF — Signed Distance Field
		// ============================================================

		/**
		 * @fn NkMakeSDFFromBitmap
		 * @brief Génère une texture SDF depuis un bitmap alpha 8 bits.
		 *
		 * Chaque pixel SDF contient la distance signée au contour du glyphe,
		 * normalisée dans [0, 255] :
		 *   > 127 = intérieur du glyphe
		 *   = 127 = exactement sur le contour
		 *   < 127 = extérieur
		 *
		 * Le shader doit lire : float alpha = smoothstep(0.5 - smooth, 0.5 + smooth, sdf/255.0);
		 *
		 * @param alpha    Bitmap alpha 8 bits source (1 octet/pixel).
		 * @param w        Largeur du bitmap.
		 * @param h        Hauteur du bitmap.
		 * @param sdfOut   Buffer de sortie (même taille que alpha).
		 * @param spread   Rayon de la zone de transition en pixels (typ. 4-8).
		 * @ingroup NKFont
		 */
		void NkMakeSDFFromBitmap(const nkft_uint8 *alpha, nkft_int32 w, nkft_int32 h, nkft_uint8 *sdfOut,
								 nkft_int32 spread = 6);

		/**
		 * @fn NkMakeSDFFromBitmapStride
		 * @brief (14/10/2026) Le meme SDF pour une image posee dans un tampon PLUS LARGE qu'elle (un glyphe dans
		 * l'atlas) : `strideIn` et `strideOut` sont le nombre d'octets d'une ligne de `alpha` et de `sdfOut`
		 * (au moins `w`). Seul le rectangle w x h de `sdfOut` est ecrit. NkMakeSDFFromBitmap est cette
		 * fonction avec les deux pas egaux a `w` (une image contigue).
		 * @param alpha Image source, un octet par pixel.
		 * @param w Largeur du rectangle en pixels.
		 * @param h Hauteur du rectangle en pixels.
		 * @param strideIn Octets entre deux lignes de alpha.
		 * @param sdfOut Image de sortie.
		 * @param strideOut Octets entre deux lignes de sdfOut.
		 * @param spread Rayon de la transition en pixels.
		 * @note Ne fait rien si une entrée est nulle, si spread n'est pas positif ou si un pas est plus petit que w.
		 * @ingroup NKFont
		 */
		void NkMakeSDFFromBitmapStride(const nkft_uint8 *alpha, nkft_int32 w, nkft_int32 h, nkft_int32 strideIn,
									   nkft_uint8 *sdfOut, nkft_int32 strideOut, nkft_int32 spread = 6);

		// ============================================================
		// (19/11/2026) Contour par distance et position sous le pixel (NkFontContour.cpp)
		// ============================================================

		/**
		 * @fn NkDilateGlyph
		 * @brief Dilate un glyphe deja rasterise de `radius` pixels ecran (NkFontConfig::contourPx).
		 *
		 * `buf` (w x h texels, `stride` octets par ligne) porte la couverture du glyphe ; chaque texel recoit
		 * max(couverture, clamp(radius + 0,5 - d, 0, 1)), d = distance du centre du texel au trace vectoriel. Un sommet
		 * de police (x, y) est au texel (x * sx + ox, -y * sy + oy) ; un texel mesure stepX x stepY pixels ecran.
		 * @return false si rien n'a ete ecrit (entree invalide, memoire).
		 * @param info La police.
		 * @param glyph L'indice du glyphe.
		 * @param sx Échelle horizontale (texels par unité de dessin).
		 * @param sy Échelle verticale.
		 * @param ox Décalage horizontal en texels.
		 * @param oy Décalage vertical en texels.
		 * @param buf La couverture, modifiée sur place.
		 * @param w Largeur en texels.
		 * @param h Hauteur en texels.
		 * @param stride Octets entre deux rangées.
		 * @param stepX Largeur d'un texel en pixels écran.
		 * @param stepY Hauteur d'un texel en pixels écran.
		 * @param radius Rayon de la dilatation en pixels écran.
		 * @ingroup NKFont
		 */
		bool NkDilateGlyph(const NkFontFaceInfo *info, NkGlyphId glyph, nkft_float32 sx, nkft_float32 sy,
						   nkft_float32 ox, nkft_float32 oy, nkft_uint8 *buf, nkft_int32 w, nkft_int32 h,
						   nkft_int32 stride, nkft_float32 stepX, nkft_float32 stepY, nkft_float32 radius);

		/**
		 * @fn NkFilterSubpixel
		 * @brief Filtre horizontal d'un pixel ecran pour un glyphe rasterise a `factor` fois la resolution
		 * (NkFontConfig::subpixelH) : texel i = moyenne des texels [i - factor + 1, i]. Le texel i couvre alors le
		 * pixel centre a (i + 0,5) - (factor - 1) / 2 texels : la face decale ses quads de -(factor - 1) / (2 factor)
		 * pixel.
		 * @param buf L'image, filtrée sur place.
		 * @param w Largeur en texels.
		 * @param h Hauteur en texels.
		 * @param stride Octets entre deux rangées.
		 * @param factor Texels par pixel écran ; rien ne se fait sous 2.
		 * @ingroup NKFont
		 */
		void NkFilterSubpixel(nkft_uint8 *buf, nkft_int32 w, nkft_int32 h, nkft_int32 stride, nkft_int32 factor);

	} // namespace nkfont
} // namespace nkentseu

#endif // NK_NKFONT_CORE_NKFONTPARSER_H

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
// Tous droits réservés.
// ============================================================
