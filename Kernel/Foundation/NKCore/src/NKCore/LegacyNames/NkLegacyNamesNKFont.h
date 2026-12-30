/**
 * @file NkLegacyNamesNKFont.h
 * @brief Les anciens noms publics du module NKFont, marqués obsolètes.
 * @details Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
 *          ne pas modifier à la main.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKFONT_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKFONT_H__

#define NK_CALAGE_MAX NK_SNAPPING_MAX
#define NK_EmbeddedFontId_Deja_Vu_Sans_Mono NK_EmbeddedFontId_DejaVu_Sans_Mono
#define NK_FontKind_Vector_Cff NK_FontKind_Vector_CFF
#define NK_HAMPES_MAX NK_STEMS_MAX
#define NkBoiteCalee NkSnappedBox
#define NkCalageHampes NkStemSnapping
#define NkCalageVertical NkVerticalSnapping
#define NkCalerX NkSnapX
#define NkCalerY NkSnapY
#define NkDilaterGlyphe NkDilateGlyph
#define NkFiltrerSousPixel NkFilterSubpixel
#define NkFindGlyphIndexSymbolique NkFindGlyphIndexSymbol
#define NkFontMutationQuadDemi NkFontMutationQuadHalf
#define NkFontVerrou NkFontLock
#define NkFut NkStem
#define NkGetGlyphBitmapBoxCale NkGetGlyphBitmapBoxSnapped
#define NkInterpNoeuds NkInterpolateNodes
#define NkLireFuts NkReadStems
#define NkMakeGlyphBitmapCale NkMakeGlyphBitmapSnapped
#define NkPreparerBarres NkPrepareBars
#define NkPreparerCalageVertical NkPrepareVerticalSnapping
#define NkPreparerHampes NkPrepareStems
#define NkRangerNoeuds NkSortNodes
#define NkTestsDecodageUtf8 NkTestsUtf8Decoding
#define NkTestsGlyphesComposes NkTestsCompositeGlyphs
#define NkTestsLectureFichier NkTestsFileReading
#define NkYCale NkSnappedY

#if defined(__clang__)
#pragma clang deprecated(NK_CALAGE_MAX, "ancien nom, remplacé par NK_SNAPPING_MAX")
#pragma clang deprecated(NK_EmbeddedFontId_Deja_Vu_Sans_Mono, "ancien nom, remplacé par NK_EmbeddedFontId_DejaVu_Sans_Mono")
#pragma clang deprecated(NK_FontKind_Vector_Cff, "ancien nom, remplacé par NK_FontKind_Vector_CFF")
#pragma clang deprecated(NK_HAMPES_MAX, "ancien nom, remplacé par NK_STEMS_MAX")
#pragma clang deprecated(NkBoiteCalee, "ancien nom, remplacé par NkSnappedBox")
#pragma clang deprecated(NkCalageHampes, "ancien nom, remplacé par NkStemSnapping")
#pragma clang deprecated(NkCalageVertical, "ancien nom, remplacé par NkVerticalSnapping")
#pragma clang deprecated(NkCalerX, "ancien nom, remplacé par NkSnapX")
#pragma clang deprecated(NkCalerY, "ancien nom, remplacé par NkSnapY")
#pragma clang deprecated(NkDilaterGlyphe, "ancien nom, remplacé par NkDilateGlyph")
#pragma clang deprecated(NkFiltrerSousPixel, "ancien nom, remplacé par NkFilterSubpixel")
#pragma clang deprecated(NkFindGlyphIndexSymbolique, "ancien nom, remplacé par NkFindGlyphIndexSymbol")
#pragma clang deprecated(NkFontMutationQuadDemi, "ancien nom, remplacé par NkFontMutationQuadHalf")
#pragma clang deprecated(NkFontVerrou, "ancien nom, remplacé par NkFontLock")
#pragma clang deprecated(NkFut, "ancien nom, remplacé par NkStem")
#pragma clang deprecated(NkGetGlyphBitmapBoxCale, "ancien nom, remplacé par NkGetGlyphBitmapBoxSnapped")
#pragma clang deprecated(NkInterpNoeuds, "ancien nom, remplacé par NkInterpolateNodes")
#pragma clang deprecated(NkLireFuts, "ancien nom, remplacé par NkReadStems")
#pragma clang deprecated(NkMakeGlyphBitmapCale, "ancien nom, remplacé par NkMakeGlyphBitmapSnapped")
#pragma clang deprecated(NkPreparerBarres, "ancien nom, remplacé par NkPrepareBars")
#pragma clang deprecated(NkPreparerCalageVertical, "ancien nom, remplacé par NkPrepareVerticalSnapping")
#pragma clang deprecated(NkPreparerHampes, "ancien nom, remplacé par NkPrepareStems")
#pragma clang deprecated(NkRangerNoeuds, "ancien nom, remplacé par NkSortNodes")
#pragma clang deprecated(NkTestsDecodageUtf8, "ancien nom, remplacé par NkTestsUtf8Decoding")
#pragma clang deprecated(NkTestsGlyphesComposes, "ancien nom, remplacé par NkTestsCompositeGlyphs")
#pragma clang deprecated(NkTestsLectureFichier, "ancien nom, remplacé par NkTestsFileReading")
#pragma clang deprecated(NkYCale, "ancien nom, remplacé par NkSnappedY")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKFONT_H__
