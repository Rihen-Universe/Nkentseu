// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkPdfType1.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les polices Type 1 embarquées (/FontFile) : programme lu, glyphes dessinés.
 * @ingroup MediaModule
 * @note Les PDF de LaTeX (pdflatex, dvips) embarquent leurs polices en Type 1 brut ; NKFont lit le TrueType et le CFF,
 *       pas le Type 1, et les pages de texte d'un mémoire LaTeX sortaient blanches. Lu ici (Adobe Type 1 Font Format,
 *       1990) : la partie en clair (/FontMatrix, encodage interne « dup N /nom put » ou StandardEncoding) ; la partie
 *       chiffrée (eexec, r = 55665, binaire ou hexadécimal) ; le dictionnaire privé (/lenIV, /Subrs, /CharStrings) ;
 *       les charstrings (r = 4330) : tracés, closepath, callsubr et return, hsbw et sbw, seac (accents), div,
 *       callothersubr et pop (flex : othersubrs 0, 1, 2 ; remplacement d'indices : 3), setcurrentpoint, endchar. Les
 *       indices (hstem, vstem...) sont lus et ignorés : pas de hinting. Sortie : des contours (déplacement, ligne,
 *       courbe cubique, fermeture) en unités du programme, que NkPdfFont met à l'échelle par la /FontMatrix.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKPDFTYPE1_H__
#define __NKENTSEU_NKMEDIA_NKPDFTYPE1_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {
		namespace pdf {

			/**
			 * @struct NkPdfT1Op
			 * @brief Un élément de contour, en unités du programme Type 1 : type 0 déplacement, 1 ligne, 2 courbe
			 *        cubique (deux points de contrôle puis l'arrivée), 3 fermeture.
			 * @ingroup MediaModule
			 */
			struct NkPdfT1Op {
					uint8 type = 0; ///< 0 deplacement, 1 ligne, 2 courbe cubique, 3 fermeture
					double x0 = 0, y0 = 0, x1 = 0, y1 = 0, x2 = 0, y2 = 0; ///< courbe : 2 controles puis l'arrivee
			};

			/**
			 * @class NkPdfType1
			 * @brief Une police Type 1 chargée depuis son programme : encodage, glyphes nommés et contours.
			 * @ingroup MediaModule
			 */
			class NkPdfType1 {
				public:
					/**
					 * @fn Load
					 * @brief Lit le programme (le flux /FontFile décodé) ; oublie d'abord la police précédente.
					 * @param prog Les octets du programme.
					 * @param n Leur nombre.
					 * @param length1 Le /Length1 du flux (fin de la partie en clair) ; 0 si inconnu.
					 * @return Faux si prog est nul, fait moins de 16 octets, n'a pas de « eexec », si la partie
					 * chiffrée ou le dictionnaire privé est illisible, ou si aucun glyphe n'est trouvé ; vrai sinon.
					 */
					bool Load(const uint8 *prog, usize n, usize length1);

					/**
					 * @fn Valid
					 * @brief Dit si la police est chargée.
					 * @return Vrai après un Load réussi.
					 */
					bool Valid() const {
						return mValid;
					}

					/**
					 * @fn Matrix
					 * @brief La /FontMatrix [a b c d e f] du programme.
					 * @return Six nombres ; 0,001 0 0 0,001 0 0 si le programme n'en déclare pas.
					 */
					const double *Matrix() const {
						return mMatrix;
					}

					/**
					 * @fn BuiltinName
					 * @brief Le nom du glyphe d'un code dans l'encodage interne du programme, ou dans StandardEncoding
					 * si le programme le déclare.
					 * @param code Le code, de 0 à 255.
					 * @return Le nom ; nul si code vaut 256 ou plus, ou si aucun glyphe n'y est encodé.
					 */
					const char *BuiltinName(uint32 code) const;

					/**
					 * @fn GlyphIndex
					 * @brief L'indice d'un glyphe d'après son nom.
					 * @param name Le nom, sans barre oblique ; pas forcément terminé par un zéro.
					 * @param len La longueur du nom.
					 * @return L'indice ; -1 si nom est nul, len nul ou négatif, ou le glyphe absent.
					 */
					int32 GlyphIndex(const char *name, int32 len) const;

					/**
					 * @fn GlyphCount
					 * @brief Le nombre de glyphes du programme (/CharStrings).
					 * @return Le nombre ; 0 si rien n'est chargé.
					 */
					int32 GlyphCount() const {
						return static_cast<int32>(mGlyphs.Size());
					}

					/**
					 * @fn GlyphName
					 * @brief Le nom d'un glyphe.
					 * @param i L'indice, de 0 à GlyphCount() - 1 ; il n'est pas vérifié.
					 * @return Le nom.
					 */
					const NkString &GlyphName(int32 i) const {
						return mGlyphs[static_cast<usize>(i)].name;
					}

					/**
					 * @fn Outline
					 * @brief Dessine le contour d'un glyphe, en unités du programme.
					 * @param index L'indice du glyphe.
					 * @param ops Reçoit les éléments du contour, ajoutés à la suite.
					 * @param width Si non nul, reçoit l'avance du glyphe (hsbw ou sbw).
					 * @return Faux si le charstring est illisible ; vrai sinon.
					 */
					bool Outline(int32 index, NkVector<NkPdfT1Op> &ops, double *width = nullptr) const;

					/**
					 * @fn StandardName
					 * @brief Le nom du glyphe d'un code de StandardEncoding.
					 * @param code Le code.
					 * @return Le nom ; nul si le code est indéfini.
					 */
					static const char *StandardName(uint32 code);

				private:
					struct Glyph {
							NkString name;
							usize start = 0, length = 0; ///< dans mPrivate (charstring encore chiffre)
					};

					bool mValid = false;
					double mMatrix[6] = {0.001, 0.0, 0.0, 0.001, 0.0, 0.0};
					bool mStandardEncoding = false;
					NkString mEncoding[256];
					NkVector<uint8> mPrivate; ///< la partie eexec, dechiffree
					NkVector<Glyph> mGlyphs;
					NkVector<usize> mSubrStart, mSubrLength;
					int32 mLenIV = 4;

					bool Execute(int32 index, NkVector<NkPdfT1Op> &ops, double dx, double dy, double *width,
								 int32 seacDepth) const;
			};

		} // namespace pdf
	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKPDFTYPE1_H__
