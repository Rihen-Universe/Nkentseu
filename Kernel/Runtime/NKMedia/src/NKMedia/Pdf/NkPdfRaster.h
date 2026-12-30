// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkPdfRaster.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Rastérisation anticrénelée de tracés vers un bitmap RGBA : la pièce centrale du lecteur PDF.
 * @ingroup MediaModule
 * @note Elle sert aux deux usages, délibérément : les graphiques vectoriels d'une page (re, m, l, c, f, S...) et le
 *       texte, que NKFont rend en contours (segments, Bézier quadratiques et cubiques). On rastérise vers un bitmap
 *       plutôt que vers des primitives NKGui : le découpage et les transformations arbitraires du format se prêtent
 *       mal à une interface immédiate ; la page devient une texture. Les coordonnées sont en pixels de sortie :
 *       l'interpréteur applique la matrice courante avant d'ajouter les points.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKPDFRASTER_H__
#define __NKENTSEU_NKMEDIA_NKPDFRASTER_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {
		namespace pdf {

			/**
			 * @struct NkPdfPt
			 * @brief Un point d'un tracé, en pixels de sortie.
			 * @ingroup MediaModule
			 */
			struct NkPdfPt {
					double x = 0.0, y = 0.0;
			};

			/**
			 * @class NkPdfPath
			 * @brief Un tracé : une suite de sous-tracés, chacun une polyligne fermée au remplissage ; les courbes sont
			 *        aplaties à l'ajout, le rastériseur ne voit que des segments.
			 * @ingroup MediaModule
			 */
			class NkPdfPath {
				public:
					/**
					 * @fn Clear
					 * @brief Vide le tracé.
					 */
					void Clear() {
						mPts.Clear();
						mStarts.Clear();
						mHasCur = false;
					}

					/**
					 * @fn Empty
					 * @brief Dit si le tracé n'a aucun sous-tracé.
					 * @return Vrai si aucun MoveTo n'a été fait depuis Clear.
					 */
					bool Empty() const {
						return mStarts.Empty();
					}

					/**
					 * @fn MoveTo
					 * @brief Commence un sous-tracé au point (x, y).
					 * @param x Abscisse.
					 * @param y Ordonnée.
					 */
					void MoveTo(double x, double y);
					/**
					 * @fn LineTo
					 * @brief Ajoute un segment jusqu'à (x, y) ; sans point courant, vaut MoveTo (tracé malformé).
					 * @param x Abscisse.
					 * @param y Ordonnée.
					 */
					void LineTo(double x, double y);
					/**
					 * @fn CurveTo
					 * @brief Ajoute une Bézier cubique (opérateur c du PDF, contours CFF), aplatie à FlatTolerance près
					 * ; sans point courant, part de (x1, y1).
					 * @param x1 Abscisse du premier point de contrôle.
					 * @param y1 Ordonnée du premier point de contrôle.
					 * @param x2 Abscisse du second point de contrôle.
					 * @param y2 Ordonnée du second point de contrôle.
					 * @param x3 Abscisse de l'arrivée.
					 * @param y3 Ordonnée de l'arrivée.
					 */
					void CurveTo(double x1, double y1, double x2, double y2, double x3, double y3);
					/**
					 * @fn QuadTo
					 * @brief Ajoute une Bézier quadratique (contours TrueType), aplatie ; sans point courant, part du
					 * point de contrôle.
					 * @param cx Abscisse du point de contrôle.
					 * @param cy Ordonnée du point de contrôle.
					 * @param x Abscisse de l'arrivée.
					 * @param y Ordonnée de l'arrivée.
					 */
					void QuadTo(double cx, double cy, double x, double y);
					/**
					 * @fn Close
					 * @brief Ferme le sous-tracé courant : un segment revient au point de départ s'il en est distinct.
					 */
					void Close();

					/**
					 * @fn Rect
					 * @brief Ajoute un rectangle fermé (opérateur re).
					 * @param x Abscisse du coin de départ.
					 * @param y Ordonnée du coin de départ.
					 * @param w Largeur (peut être négative).
					 * @param h Hauteur (peut être négative).
					 */
					void Rect(double x, double y, double w, double h);

					/**
					 * @fn Points
					 * @brief Les points de tous les sous-tracés, à la suite.
					 * @return La liste des points.
					 */
					const NkVector<NkPdfPt> &Points() const {
						return mPts;
					}

					/**
					 * @fn Starts
					 * @brief L'indice du premier point de chaque sous-tracé dans Points().
					 * @return La liste des débuts.
					 */
					const NkVector<int32> &Starts() const {
						return mStarts;
					}

					/**
					 * @fn Bounds
					 * @brief La boîte englobante des points du tracé.
					 * @param x0 Reçoit l'abscisse minimale ; peut être nul.
					 * @param y0 Reçoit l'ordonnée minimale ; peut être nul.
					 * @param x1 Reçoit l'abscisse maximale ; peut être nul.
					 * @param y1 Reçoit l'ordonnée maximale ; peut être nul.
					 * @return Faux si le tracé n'a aucun point ; vrai sinon.
					 */
					bool Bounds(double *x0, double *y0, double *x1, double *y1) const;

					/**
					 * @fn FlatTolerance
					 * @brief La tolérance d'aplatissement des courbes, en pixels.
					 * @return 0,25 px : invisible à l'œil, sans faire exploser le nombre de segments d'une page
					 * chargée.
					 */
					static double FlatTolerance() {
						return 0.25;
					}

				private:
					void Flatten(double x0, double y0, double x1, double y1, double x2, double y2, double x3, double y3,
								 int32 depth);

					NkVector<NkPdfPt> mPts;
					NkVector<int32> mStarts; // index de debut de chaque sous-trace
					bool mHasCur = false;
					double mCurX = 0.0, mCurY = 0.0;	 // point courant
					double mStartX = 0.0, mStartY = 0.0; // debut du sous-trace (pour Close)
			};

			/**
			 * @class NkPdfCanvas
			 * @brief La cible de rendu : un bitmap RGBA 8 bits par canal, non prémultiplié, et son masque de découpage.
			 * @ingroup MediaModule
			 */
			class NkPdfCanvas {
				public:
					/**
					 * @fn Create
					 * @brief Crée le bitmap, rempli de blanc opaque ; détruit d'abord le précédent.
					 * @param w Largeur en pixels.
					 * @param h Hauteur en pixels.
					 * @return Faux si une dimension est nulle ou négative, ou dépasse 20 000 pixels (garde-fou contre
					 * une page aux dimensions aberrantes) ; vrai sinon.
					 */
					bool Create(int32 w, int32 h);
					/**
					 * @fn Destroy
					 * @brief Libère le bitmap et le découpage.
					 */
					void Destroy();

					/**
					 * @fn Valid
					 * @brief Dit si le bitmap existe.
					 * @return Vrai après un Create réussi.
					 */
					bool Valid() const {
						return mW > 0 && mH > 0 && !mPix.Empty();
					}

					/**
					 * @fn Width
					 * @brief La largeur du bitmap.
					 * @return La largeur en pixels ; 0 sans bitmap.
					 */
					int32 Width() const {
						return mW;
					}

					/**
					 * @fn Height
					 * @brief La hauteur du bitmap.
					 * @return La hauteur en pixels ; 0 sans bitmap.
					 */
					int32 Height() const {
						return mH;
					}

					/**
					 * @fn Pixels
					 * @brief Les pixels, en lecture : Width x Height x 4 octets, ligne par ligne, de haut en bas.
					 * @return Le tampon ; nul sans bitmap.
					 */
					const uint8 *Pixels() const {
						return mPix.Data();
					}

					/**
					 * @fn Pixels
					 * @brief Les pixels, en écriture.
					 * @return Le tampon ; nul sans bitmap.
					 */
					uint8 *Pixels() {
						return mPix.Data();
					}

					/**
					 * @fn Clear
					 * @brief Remplit tout le bitmap d'une couleur ; le découpage n'est pas appliqué.
					 * @param r Rouge.
					 * @param g Vert.
					 * @param b Bleu.
					 * @param a Alpha.
					 */
					void Clear(uint8 r, uint8 g, uint8 b, uint8 a);

					/**
					 * @fn Swap
					 * @brief Échange le contenu de deux canevas en temps constant, pour transmettre une page rendue
					 * depuis un fil de travail sans copier des mégaoctets sous verrou.
					 * @param o L'autre canevas.
					 */
					void Swap(NkPdfCanvas &o) {
						const int32 w = mW, h = mH;
						mW = o.mW;
						mH = o.mH;
						o.mW = w;
						o.mH = h;
						mPix.Swap(o.mPix);
						mClip.Swap(o.mClip);
						mScratch.Swap(o.mScratch);
						mClipStack.Swap(o.mClipStack);
					}

					/**
					 * @fn FillPath
					 * @brief Remplit un tracé d'une couleur, mélangée au fond selon a et la couverture calculée
					 *        (l'anticrénelage), dans le découpage courant.
					 * @param path Le tracé, en pixels.
					 * @param evenOdd Faux : règle non nulle (opérateur f) ; vrai : pair-impair (f*).
					 * @param r Rouge.
					 * @param g Vert.
					 * @param b Bleu.
					 * @param a Opacité ; 0 ne peint rien. Sans bitmap, rien n'est peint.
					 */
					void FillPath(const NkPdfPath &path, bool evenOdd, uint8 r, uint8 g, uint8 b, uint8 a);

					/**
					 * @fn StrokePath
					 * @brief Trace le contour d'un tracé (opérateur S), en construisant le tracé du contour (un
					 *        quadrilatère par segment, une pastille carrée à chaque jonction) puis en le remplissant.
					 * @param path Le tracé.
					 * @param width L'épaisseur en pixels ; moins d'un pixel est ramené à un (en PDF, 0 veut dire « le
					 * plus fin possible »).
					 * @param r Rouge.
					 * @param g Vert.
					 * @param b Bleu.
					 * @param a Opacité ; 0 ne peint rien. Un tracé vide ou un canevas sans bitmap non plus.
					 * @note Les jointures sont approximatives : suffisant pour la lecture.
					 */
					void StrokePath(const NkPdfPath &path, double width, uint8 r, uint8 g, uint8 b, uint8 a);

					/**
					 * @fn ComputeCoverage
					 * @brief La couverture d'un tracé, sans peindre, découpage courant déjà appliqué : pour une couleur
					 * qui varie par pixel (dégradés, motifs).
					 * @param path Le tracé.
					 * @param evenOdd La règle de remplissage (voir FillPath).
					 * @param cov Reçoit Width x Height octets de couverture, 0 hors du tracé.
					 */
					void ComputeCoverage(const NkPdfPath &path, bool evenOdd, NkVector<uint8> &cov) const;
					/**
					 * @fn ComputeCoverageRaw
					 * @brief La couverture d'un tracé, sans le découpage courant, remise à zéro partout ailleurs : ce
					 * dont a besoin le découpage lui-même.
					 * @param path Le tracé.
					 * @param evenOdd La règle de remplissage.
					 * @param cov Reçoit Width x Height octets de couverture.
					 */
					void ComputeCoverageRaw(const NkPdfPath &path, bool evenOdd, NkVector<uint8> &cov) const;

					/**
					 * @fn BlendPixel
					 * @brief Mélange une couleur dans un pixel (« source over ») ; le découpage n'est pas appliqué.
					 * @param x Colonne ; hors du bitmap, rien n'est fait.
					 * @param y Ligne ; hors du bitmap, rien n'est fait.
					 * @param r Rouge.
					 * @param g Vert.
					 * @param b Bleu.
					 * @param alpha Opacité, ramenée à 255 au plus ; 0 ne fait rien.
					 */
					void BlendPixel(int32 x, int32 y, uint8 r, uint8 g, uint8 b, uint32 alpha);

					// ── Decoupage (operateurs W / W*) ──
					// Le masque est une couverture 8 bits par pixel. Absent = pas de
					// decoupage. Intersecter plutot que remplacer : les `q`/`Q` du PDF
					// empilent des decoupages successifs.
					/**
					 * @fn SetClipFromPath
					 * @brief Restreint le découpage à un tracé (opérateurs W et W*) : intersection avec le découpage
					 *        courant, jamais remplacement.
					 * @param path Le tracé.
					 * @param evenOdd La règle de remplissage.
					 */
					void SetClipFromPath(const NkPdfPath &path, bool evenOdd);
					/**
					 * @fn ClearClip
					 * @brief Retire tout découpage.
					 */
					void ClearClip();

					/**
					 * @fn HasClip
					 * @brief Dit si un découpage est actif.
					 * @return Vrai si un masque de découpage existe.
					 */
					bool HasClip() const {
						return !mClip.Empty();
					}

					// ── Pile de decoupage, a COPIE PARESSEUSE ──
					// Les operateurs q/Q du PDF sont TRES frequents (des centaines par
					// page), alors que la plupart des blocs ne touchent PAS au
					// decoupage. Copier le masque — de la taille de la page — a chaque
					// `q` etait le principal cout du rendu : c'est ce qui rendait le
					// defilement et le zoom inutilisables.
					//
					// On n'empile donc qu'un MARQUEUR. La copie n'a lieu qu'au moment ou
					// le decoupage est reellement modifie, et une seule fois par niveau.
					/**
					 * @fn PushClipState
					 * @brief Ouvre un niveau de découpage (opérateur q), sans copie : le masque n'est sauvé que si le
					 *        niveau le modifie.
					 */
					void PushClipState();
					/**
					 * @fn PopClipState
					 * @brief Ferme le niveau de découpage (opérateur Q) et rétablit le masque s'il a été modifié ; sans
					 *        effet si aucun niveau n'est ouvert.
					 */
					void PopClipState();

				private:
					// Calcule la couverture de `path` dans `cov` (mW*mH octets) et REND
					// la boite touchee. Seule cette boite est remise a zero et parcourue.
					//
					// C'est LE point de performance du lecteur : une page de texte
					// contient des milliers de traces, et remettre a zero un tampon de la
					// taille de la page a chaque fois representait des GIGA-octets de
					// memoire ecrite pour rien. Le defilement et le zoom en devenaient
					// inutilisables.
					void Rasterize(const NkPdfPath &path, bool evenOdd, NkVector<uint8> &cov, int32 *bx0, int32 *by0,
								   int32 *bx1, int32 *by1) const;

					int32 mW = 0, mH = 0;
					NkVector<uint8> mPix;  // RGBA, mW*mH*4
					NkVector<uint8> mClip; // couverture de decoupage, mW*mH (vide = aucun)
					// Tampon de travail REUTILISE : le reallouer a chaque trace coutait
					// une allocation par glyphe.
					mutable NkVector<uint8> mScratch;

					// Pile de decoupage : `saved` vide = le niveau n'a rien modifie.
					struct ClipLevel {
							NkVector<uint8> saved;
							bool dirty = false;
					};

					NkVector<ClipLevel> mClipStack;
			};

		} // namespace pdf
	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKPDFRASTER_H__
