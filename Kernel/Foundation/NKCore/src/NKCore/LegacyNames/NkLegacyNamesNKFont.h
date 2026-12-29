// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkLegacyNamesNKFont.h
// =============================================================================
// Description :
//   Les anciens noms publics du module NKFont, marqués obsolètes.
//   Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
//   ne pas modifier à la main.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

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
#pragma clang deprecated(NK_CALAGE_MAX, "ancien nom : NK_SNAPPING_MAX")
#pragma clang deprecated(NK_EmbeddedFontId_Deja_Vu_Sans_Mono, "ancien nom : NK_EmbeddedFontId_DejaVu_Sans_Mono")
#pragma clang deprecated(NK_FontKind_Vector_Cff, "ancien nom : NK_FontKind_Vector_CFF")
#pragma clang deprecated(NK_HAMPES_MAX, "ancien nom : NK_STEMS_MAX")
#pragma clang deprecated(NkBoiteCalee, "ancien nom : NkSnappedBox")
#pragma clang deprecated(NkCalageHampes, "ancien nom : NkStemSnapping")
#pragma clang deprecated(NkCalageVertical, "ancien nom : NkVerticalSnapping")
#pragma clang deprecated(NkCalerX, "ancien nom : NkSnapX")
#pragma clang deprecated(NkCalerY, "ancien nom : NkSnapY")
#pragma clang deprecated(NkDilaterGlyphe, "ancien nom : NkDilateGlyph")
#pragma clang deprecated(NkFiltrerSousPixel, "ancien nom : NkFilterSubpixel")
#pragma clang deprecated(NkFindGlyphIndexSymbolique, "ancien nom : NkFindGlyphIndexSymbol")
#pragma clang deprecated(NkFontMutationQuadDemi, "ancien nom : NkFontMutationQuadHalf")
#pragma clang deprecated(NkFontVerrou, "ancien nom : NkFontLock")
#pragma clang deprecated(NkFut, "ancien nom : NkStem")
#pragma clang deprecated(NkGetGlyphBitmapBoxCale, "ancien nom : NkGetGlyphBitmapBoxSnapped")
#pragma clang deprecated(NkInterpNoeuds, "ancien nom : NkInterpolateNodes")
#pragma clang deprecated(NkLireFuts, "ancien nom : NkReadStems")
#pragma clang deprecated(NkMakeGlyphBitmapCale, "ancien nom : NkMakeGlyphBitmapSnapped")
#pragma clang deprecated(NkPreparerBarres, "ancien nom : NkPrepareBars")
#pragma clang deprecated(NkPreparerCalageVertical, "ancien nom : NkPrepareVerticalSnapping")
#pragma clang deprecated(NkPreparerHampes, "ancien nom : NkPrepareStems")
#pragma clang deprecated(NkRangerNoeuds, "ancien nom : NkSortNodes")
#pragma clang deprecated(NkTestsDecodageUtf8, "ancien nom : NkTestsUtf8Decoding")
#pragma clang deprecated(NkTestsGlyphesComposes, "ancien nom : NkTestsCompositeGlyphs")
#pragma clang deprecated(NkTestsLectureFichier, "ancien nom : NkTestsFileReading")
#pragma clang deprecated(NkYCale, "ancien nom : NkSnappedY")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKFONT_H__
