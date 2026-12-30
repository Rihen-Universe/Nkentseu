// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkPdfShading.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Fonctions PDF et dégradés (§ 8.7.4) : une géométrie, axiale ou radiale, et une fonction qui donne la couleur.
 * @ingroup MediaModule
 * @note Les deux se traitent à part, et la fonction sert aussi ailleurs (transparence, transfert). Périmètre, par
 *       fréquence réelle : dégradés axiaux (type 2) et radiaux (type 3), 8 % du corpus mesuré ; les types 1, 4, 5, 6
 *       et 7 (maillages) sont rares et seraient une deuxième mécanique entière. Fonctions : types 2 (exponentielle),
 *       3 (raccordement) et 0 (échantillonnée) ; le type 4, un petit langage PostScript, est signalé, pas deviné.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKPDFSHADING_H__
#define __NKENTSEU_NKMEDIA_NKPDFSHADING_H__

#include "NKMedia/Pdf/NkPdf.h"

namespace nkentseu {
	namespace media {
		namespace pdf {

			/**
			 * @class NkPdfFunction
			 * @brief Une fonction PDF à une entrée, de son domaine (par défaut [0, 1]) vers au plus 8 composantes.
			 * @ingroup MediaModule
			 */
			class NkPdfFunction {
				public:
					/**
					 * @fn Load
					 * @brief Charge la fonction d'un dictionnaire ou d'un flux /FunctionType.
					 * @param doc Le document qui possède fn.
					 * @param fn Le dictionnaire (types 2 et 3) ou le flux (type 0) de la fonction.
					 * @return Faux si fn n'a pas de clés, n'a pas de /FunctionType, est de type 4 (PostScript) ou
					 * inconnu, ou si ses données sont incomplètes ; vrai sinon.
					 */
					bool Load(const NkPdfDoc &doc, const NkPdfVal &fn);

					/**
					 * @fn Valid
					 * @brief Dit si la fonction est chargée et utilisable.
					 * @return Vrai si un type a été reconnu.
					 */
					bool Valid() const {
						return mType >= 0;
					}

					/**
					 * @fn Eval
					 * @brief Évalue la fonction en t, ramené dans son domaine (au-delà, la valeur est celle du bord).
					 * @param t L'entrée.
					 * @param out Reçoit les composantes.
					 * @param maxOut La place dans out.
					 * @return Le nombre de composantes écrites, au plus maxOut ; 0 si la fonction n'est pas valide, si
					 * out est nul ou si maxOut est nul ou négatif.
					 */
					int32 Eval(double t, double *out, int32 maxOut) const;

					/**
					 * @fn OutCount
					 * @brief Le nombre de composantes en sortie.
					 * @return Le nombre, s'il est connu ; 0 sinon.
					 */
					int32 OutCount() const {
						return mOutN;
					}

				private:
					int32 mType = -1;
					double mD0 = 0.0, mD1 = 1.0; // domaine
					int32 mOutN = 0;

					// Type 2 : C0 + t^N * (C1 - C0)
					double mC0[8] = {0, 0, 0, 0, 0, 0, 0, 0};
					double mC1[8] = {1, 1, 1, 1, 1, 1, 1, 1};
					double mN = 1.0;

					// Type 3 : sous-fonctions raccordees
					NkVector<NkPdfFunction> mSubs;
					NkVector<double> mBounds;
					NkVector<double> mEncode;

					// Type 0 : echantillons
					NkVector<double> mSamples; // normalises dans [0,1]
					int32 mSize = 0;
					NkVector<double> mRange;
			};

			/**
			 * @class NkPdfShading
			 * @brief Un dégradé PDF axial (type 2) ou radial (type 3) : sa géométrie et sa ou ses fonctions de couleur.
			 * @ingroup MediaModule
			 */
			class NkPdfShading {
				public:
					/**
					 * @fn Load
					 * @brief Charge un dégradé (/ShadingType, /Coords, /Domain, /Extend, /ColorSpace, /Function).
					 * @param doc Le document qui possède sh.
					 * @param sh Le dictionnaire ou le flux du dégradé.
					 * @return Faux si sh n'a pas de clés, si son type n'est ni 2 ni 3, s'il manque des coordonnées
					 *         (4 en axial, 6 en radial), ou si aucune fonction ne se charge ; vrai sinon.
					 * @note L'espace de couleur est lu comme gris (DeviceGray), CMJN (DeviceCMYK) ou, pour tout le
					 * reste, RVB.
					 */
					bool Load(const NkPdfDoc &doc, const NkPdfVal &sh);

					/**
					 * @fn Valid
					 * @brief Dit si le dégradé est d'un type pris en charge.
					 * @return Vrai pour les types 2 et 3.
					 */
					bool Valid() const {
						return mType == 2 || mType == 3;
					}

					/**
					 * @fn Type
					 * @brief Le type du dégradé lu par Load.
					 * @return Le /ShadingType ; 0 avant Load.
					 */
					int32 Type() const {
						return mType;
					}

					/**
					 * @fn ColorAt
					 * @brief La couleur RVB au point (x, y), exprimé dans l'espace du dégradé.
					 * @param x Abscisse du point.
					 * @param y Ordonnée du point.
					 * @param r Reçoit le rouge, de 0 à 1 ; non nul.
					 * @param g Reçoit le vert, de 0 à 1 ; non nul.
					 * @param b Reçoit le bleu, de 0 à 1 ; non nul.
					 * @return Faux si le point est hors du dégradé et que ce côté n'est pas étendu, ou si la géométrie
					 * est dégénérée : l'appelant ne peint alors rien à cet endroit. Vrai sinon.
					 */
					bool ColorAt(double x, double y, double *r, double *g, double *b) const;

				private:
					void FnColor(double t, double *r, double *g, double *b) const;

					int32 mType = 0;
					double mCoords[6] = {0, 0, 0, 0, 0, 0};
					bool mExtend0 = false, mExtend1 = false;
					double mT0 = 0.0, mT1 = 1.0;
					int32 mComps = 3;			  // 1 = gris, 3 = RVB, 4 = CMJN
					NkVector<NkPdfFunction> mFns; // 1 fonction a n sorties, ou n fonctions
			};

		} // namespace pdf
	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKPDFSHADING_H__
