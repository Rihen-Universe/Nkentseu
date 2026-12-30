/**
 * @file NkArCalibration.h
 * @brief La calibration d'une caméra par une planche de marqueurs.
 * @details Mesurer la GÉOMÉTRIE RÉELLE de l'objectif, au lieu de la supposer.
 *
 *          Pourquoi ce fichier existe :
 *            Jusqu'ici la chaîne AR devinait la focale à partir d'un champ de vision
 *            « probablement 60° ». Cette supposition se paie partout : la distance
 *            annoncée est fausse de plusieurs pour cent, la perspective ne colle pas à
 *            l'image, et l'inclinaison des objets pivote : ce que Rihen résume d'un
 *            « l'orientation et la perspective ne sont pas vraiment top ». Aucun
 *            filtrage ne rattrape une focale fausse : il faut la MESURER.
 *
 *          La méthode, et pourquoi celle-ci :
 *            On montre à la caméra une planche PLANE dont on connaît la géométrie, sous
 *            plusieurs angles. Chaque vue donne une homographie entre le plan de la
 *            planche et l'image ; deux contraintes s'en déduisent sur la matrice de
 *            l'objectif, et trois vues suffisent à la résoudre (méthode de Zhang).
 *
 *            La planche est faite de NOS marqueurs, à positions connues : pas d'un
 *            damier. Deux raisons : le détecteur de marqueurs existe déjà et il est
 *            éprouvé, et surtout chaque marqueur porte son IDENTITÉ, donc on sait quel
 *            coin est lequel même si la planche est partiellement visible ou tournée.
 *            Un damier, lui, exige de retrouver l'ordre des coins : un problème de plus,
 *            sans rapport avec ce qu'on cherche.
 *
 *          Ce que la calibration NE fait PAS :
 *            elle ne corrige pas la DISTORSION de l'objectif (les lignes droites qui
 *            s'incurvent près des bords). C'est un second chantier ; sur un téléphone
 *            moderne à champ modéré, elle reste sous le pour cent au centre de l'image,
 *            là où on regarde un marqueur.
 * @ingroup NKXR
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_XR_NKARCALIBRATION_H__
#define __NKENTSEU_XR_NKARCALIBRATION_H__

#include "NKXR/AR/NkArMarker.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace xr {

		// ── La planche de calibration ────────────────────────────────────────
		// Une grille de marqueurs à positions CONNUES. L'identifiant du premier
		// marqueur est `firstId` ; ils se suivent en balayant les lignes.
		/**
		 * @struct NkArCalibrationBoard
		 * @brief La planche de calibration : une grille cols × rows de marqueurs à positions CONNUES, numérotés depuis
		 * firstId en balayant les lignes. Tailles en mètres : le côté du carré noir (markerSizeMeters) donne l'échelle.
		 * @ingroup NKXR
		 */
		struct NkArCalibrationBoard {
				uint32 cols = 3; ///< Nombre de colonnes de marqueurs.
				uint32 rows = 3; ///< Nombre de lignes de marqueurs.
				uint32 gridBits = 4; ///< Côté de la grille de bits d'un marqueur.
				int32 firstId = 100; ///< Code du premier marqueur de la planche.

				/// @brief Côté du CARRÉ NOIR d'un marqueur, en mètres, tel qu'il est
				/// affiché ou imprimé. C'est lui qui donne l'échelle.
				float32 markerSizeMeters = 0.04f;

				/// @brief Distance entre les CENTRES de deux marqueurs voisins.
				float32 spacingMeters = 0.06f;

				/**
				 * @fn CenterOf
				 * @brief Position du centre d'un marqueur dans le plan de la planche.
				 * @param id Le code du marqueur.
				 * @param outX Reçoit l'abscisse du centre, en mètres, origine au centre de la planche.
				 * @param outY Reçoit l'ordonnée du centre, en mètres, vers le haut.
				 * @return false si le marqueur n'appartient pas à la planche (sorties inchangées).
				 */
				bool CenterOf(int32 id, float32 &outX, float32 &outY) const;
		};

		// ── Résultat ─────────────────────────────────────────────────────────
		/**
		 * @struct NkArCalibrationResult
		 * @brief Le résultat d'une calibration : intrinsèques résolues, nombre de vues utilisées, erreur moyenne de
		 * reprojection (pixels) et champ horizontal (degrés).
		 * @ingroup NKXR
		 */
		struct NkArCalibrationResult {
				bool valid = false; ///< false tant que la calibration n'a pas abouti.
				NkArCameraIntrinsics intrinsics{}; ///< Les intrinsèques résolues.
				uint32 viewsUsed = 0; ///< Nombre de vues prises en compte.

				/// @brief Erreur moyenne de reprojection, en pixels. C'est LE chiffre qui
				/// dit si la calibration vaut quelque chose : sous un pixel, elle
				/// est bonne ; au-delà de trois, quelque chose cloche (planche non
				/// plane, vues trop semblables, détections fausses).
				float32 reprojectionErrorPixels = 0.f;

				/// @brief Champ horizontal correspondant, en degrés : pour comparer d'un
				/// coup d'œil à la valeur qu'on supposait.
				float32 fovXDegrees = 0.f;
		};

		// ── Le calibrateur ───────────────────────────────────────────────────
		/**
		 * @class NkArCalibration
		 * @brief Le calibrateur de caméra : il accumule des vues de la planche sous des angles différents et en résout
		 * les intrinsèques. Sans fichier : l'application range le résultat où elle veut.
		 * @note Le détail : Docs/reference/fr/NKXR/NkArCalibration.md
		 * @ingroup NKXR
		 */
		class NkArCalibration {
			public:
				/**
				 * @fn Initialize
				 * @brief Pose la planche et la taille des images, et oublie les vues déjà prises.
				 * @param board La planche filmée.
				 * @param imageWidth La largeur des images, en pixels.
				 * @param imageHeight La hauteur des images, en pixels.
				 */
				void Initialize(const NkArCalibrationBoard &board, uint32 imageWidth, uint32 imageHeight);

				/**
				 * @fn Reset
				 * @brief Oublie les vues déjà prises ; garde la planche et la taille des images.
				 */
				void Reset();

				/**
				 * @fn AddView
				 * @brief Ajoute une vue depuis les marqueurs détectés dans une image.
				 * Rend false si la vue n'apporte rien (trop peu de marqueurs,
				 * ou point de vue trop proche d'une vue déjà prise : deux vues
				 * identiques donnent deux fois la même équation, donc aucune
				 * information supplémentaire).
				 * @param detections Les marqueurs détectés dans l'image ; ceux qui n'appartiennent pas à la planche
				 * sont ignorés.
				 * @return true si la vue est retenue ; false s'il y a moins de trois marqueurs de la planche, si la
				 * forme est trop proche d'une vue déjà prise, ou si l'homographie est dégénérée.
				 */
				bool AddView(const NkVector<NkArDetection> &detections);

				/**
				 * @fn GetViewCount
				 * @brief Le nombre de vues retenues.
				 * @return Le nombre de vues.
				 */
				uint32 GetViewCount() const {
					return uint32(mViews.Size());
				}

				/**
				 * @fn IsReady
				 * @brief Trois vues suffisent en théorie ; on en demande davantage,
				 * car chacune est bruitée et la moyenne vaut mieux qu'un pari.
				 * @return true dès que le nombre de vues retenues atteint le minimum demandé (6).
				 */
				bool IsReady() const {
					return mViews.Size() >= mMinViews;
				}

				/**
				 * @fn Solve
				 * @brief Résout la géométrie de l'objectif. À appeler quand IsReady().
				 * @return Le résultat ; valid = false s'il y a moins de trois vues ou si la solution n'est pas
				 * physique.
				 */
				NkArCalibrationResult Solve() const;

				/**
				 * @fn SetAssumeCenteredPrincipalPoint
				 * @brief Supposer le centre optique AU MILIEU de l'image et ne
				 * résoudre que les deux focales (le défaut, et le bon compromis).
				 * @note Pourquoi : Docs/reference/fr/NKXR/NkArCalibration.md.
				 * @param centered true (défaut) : centre supposé au milieu, seules les focales sont résolues ; false :
				 * le centre est résolu aussi.
				 */
				void SetAssumeCenteredPrincipalPoint(bool centered) {
					mAssumeCentered = centered;
				}

				// Volontairement SANS lecture ni écriture de fichier : un module
				// de calcul géométrique n'a pas à connaître le disque, et NKXR ne
				// dépend pas du système de fichiers. C'est à l'application de
				// ranger le résultat où elle veut : quatre nombres suffisent.

			private:
				struct View {
						NkVector<NkVec2f> imagePoints; ///< coins observés, en pixels
						NkVector<NkVec2f> boardPoints; ///< mêmes coins sur la planche, en mètres
						float32 homography[9] = {};
				};

				NkArCalibrationBoard mBoard{};
				NkVector<View> mViews;
				uint32 mWidth = 0;
				uint32 mHeight = 0;
				uint32 mMinViews = 6;

				/// Différence minimale de FORME entre deux vues retenues, une fois
				/// leur centre et leur échelle retirés.
				///
				/// C'est bien la forme qu'il faut mesurer, et non la position :
				/// déplacer la planche ou s'en éloigner ne change que son endroit
				/// et sa taille à l'image, sans rien apprendre au système. Seul
				/// un changement d'ANGLE la déforme, et seule cette déformation
				/// apporte une équation nouvelle.
				/// 0,10 vaut dix pour cent de l'étendue apparente de la planche :
				/// bien au-delà d'un tremblement de main, atteignable d'un simple
				/// mouvement du poignet. Mesuré : à 0,05 six vues étaient retenues
				/// en un sixième de seconde : six fois le même point de vue.
				float32 mMinShapeDifference = 0.14f;
				bool mAssumeCentered = true;
		};

		/**
		 * @fn NkArRenderCalibrationBoard
		 * @brief Dessine la planche de calibration en niveaux de gris (255 = blanc).
		 * L'appelant fournit un tampon de `outWidth * outHeight`.
		 * @param board La planche à dessiner.
		 * @param outGray Le tampon de outWidth × outHeight octets.
		 * @param outWidth La largeur de l'image, en pixels (64 au moins).
		 * @param outHeight La hauteur de l'image, en pixels (64 au moins).
		 * @return false si le tampon est nul ou l'image trop petite.
		 */
		bool NkArRenderCalibrationBoard(const NkArCalibrationBoard &board, uint8 *outGray, uint32 outWidth,
										uint32 outHeight);

	} // namespace xr
} // namespace nkentseu

#endif // __NKENTSEU_XR_NKARCALIBRATION_H__
