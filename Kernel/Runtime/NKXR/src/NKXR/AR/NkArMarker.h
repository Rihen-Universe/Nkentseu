// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
/**
 * @file NkArMarker.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La détection de marqueurs plans et l'estimation de leur pose, écrites de zéro.
 * @ingroup NKXR
 */
//
// NkArMarker.h
// =============================================================================
// Description :
//   Détection de marqueurs plans et estimation de pose 6DoF, ÉCRITES DE ZÉRO :
//   seuillage, suivi de contours, réduction en quadrilatères, redressement par
//   homographie, lecture du code, puis pose depuis l'homographie.
//   C'est la voie d'accès à l'AR que la mission juge réaliste : le SLAM est un
//   projet de recherche, un marqueur imprimé est de la vision classique.
//
// Caractéristiques :
//   - ZÉRO STL, zéro dépendance vision. Entrée = une image en niveaux de gris.
//   - Testable SANS caméra : une image de synthèse d'un marqueur à pose connue
//     suffit à vérifier la chaîne complète (même méthode que le simulateur XR
//     pour la VR — c'est ce qui permet d'avancer sans matériel).
//   - Le dictionnaire est une grille de N×N bits avec bordure noire ; la
//     lecture essaie les 4 rotations, ce qui donne l'orientation du marqueur
//     en même temps que son identité.
//
// Algorithmes implémentés :
//   - Seuillage d'Otsu (le seuil qui sépare le mieux deux populations de gris)
//   - Suivi de contour de Moore (parcours du bord d'une composante connexe)
//   - Simplification de polygone type Douglas-Peucker
//   - Homographie par DLT sur 4 correspondances (résolution 8×8 par Gauss)
//   - Pose plane depuis l'homographie (décomposition de Zhang, réorthonormée)
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_XR_NKARMARKER_H__
#define __NKENTSEU_XR_NKARMARKER_H__

#include "NKXR/NkXrTypes.h"
#include "NKXR/NkXrPose.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace xr {

		// ── Paramètres intrinsèques de la caméra ─────────────────────────────
		// Sans eux, une pose n'a pas d'échelle : c'est la focale qui dit si un
		// marqueur est petit et proche ou grand et loin.
		/**
		 * @struct NkArCameraIntrinsics
		 * @brief Les paramètres intrinsèques d'une caméra : focales et centre optique, en pixels. Sans eux, une pose
		 * n'a pas d'échelle.
		 * @ingroup NKXR
		 */
		struct NkArCameraIntrinsics {
				float32 fx = 0.f; ///< Focale en pixels (axe X).
				float32 fy = 0.f; ///< Focale en pixels (axe Y).
				float32 cx = 0.f; ///< Centre optique X (souvent largeur/2).
				float32 cy = 0.f; ///< Centre optique Y (souvent hauteur/2).

				// Estimation utilisable quand la caméra n'est pas calibrée : un
				// champ horizontal supposé. Approximatif et ASSUMÉ — une vraie
				// calibration viendra (damier), mais mieux vaut une pose à 10 %
				// près que pas d'AR du tout.
				/**
				 * @fn FromFovX
				 * @brief Estime les intrinsèques d'une caméra non calibrée à partir d'un champ horizontal supposé
				 * (pixels carrés, centre au milieu).
				 * @param width La largeur de l'image, en pixels.
				 * @param height La hauteur de l'image, en pixels.
				 * @param fovXDegrees Le champ horizontal supposé, en degrés.
				 * @return Les intrinsèques estimées (approximatives : une calibration fait mieux, voir
				 * NkArCalibration).
				 */
				static NkArCameraIntrinsics FromFovX(uint32 width, uint32 height, float32 fovXDegrees) {
					NkArCameraIntrinsics k;
					const float32 half = fovXDegrees * 0.5f * math::NK_PI_F / 180.f;
					k.fx = (float32(width) * 0.5f) / math::NkTan(half);
					k.fy = k.fx; // pixels carrés
					k.cx = float32(width) * 0.5f;
					k.cy = float32(height) * 0.5f;
					return k;
				}
		};

		// ── Un marqueur détecté ──────────────────────────────────────────────
		/**
		 * @struct NkArDetection
		 * @brief Un marqueur détecté : son code, ses quatre coins en pixels (sens horaire, coin 0 = repère du code) et
		 * son côté moyen.
		 * @ingroup NKXR
		 */
		struct NkArDetection {
				int32 id = -1;			  ///< Code lu, -1 si le quad n'en portait pas.
				NkVec2f corners[4]{};	  ///< Coins en pixels, sens horaire, coin 0 = repère du code.
				float32 edgeLength = 0.f; ///< Côté moyen en pixels (indice de distance).
		};

		// ── Réglages de détection ────────────────────────────────────────────
		/**
		 * @struct NkArDetectorConfig
		 * @brief Les réglages du détecteur de marqueurs : taille de la grille du code, taille minimale,
		 * échantillonnage, seuillage (Otsu, fixe ou adaptatif), compteurs de diagnostic.
		 * @ingroup NKXR
		 */
		struct NkArDetectorConfig {
				uint32 gridBits = 4;	   ///< Grille du code (4x4 utiles + bordure).
				uint32 minEdgePixels = 24; ///< Sous cette taille, le code est illisible.
				uint32 samplesPerCell = 3; ///< Échantillons par cellule (médiane).

				// ── Seuillage ────────────────────────────────────────────────
				// OTSU GLOBAL par défaut : éprouvé (23/23 au self-test), rapide,
				// suffisant sous éclairage uniforme.
				// ADAPTATIF (opt-in) : seuil calculé LOCALEMENT dans une fenêtre
				// autour de chaque pixel, par image intégrale — fait pour les cas
				// où un seuil global échoue : marqueur affiché sur un ÉCRAN
				// (halos, reflets), éclairage de biais, ombre portée sur la
				// feuille. ⚠️ ÉTAT HONNÊTE : il RATE sur nos images de SYNTHÈSE
				// (fonds parfaitement uniformes, où la moyenne locale égale le
				// pixel), donc il n'est pas activé par défaut et n'est pas encore
				// couvert par le self-test. À valider sur caméra réelle, cas pour
				// lequel il a été écrit.
				bool adaptive = false;
				uint32 adaptiveWindow = 41; ///< côté de la fenêtre, impair
				int32 adaptiveBias = 7;		///< marge sous la moyenne locale
				bool useOtsu = true;		///< si adaptive == false
				uint8 fixedThreshold = 128;

				// Journalise OÙ la chaîne abandonne (contours, quads, bordure,
				// code). Un champ et non une variable d'environnement : une
				// application doit pouvoir l'allumer depuis son interface.
				bool debugCounters = false;
		};

		// ── L'API ────────────────────────────────────────────────────────────

		// Détecte les marqueurs d'une image en niveaux de gris (ligne = width).
		// Rend le nombre de marqueurs trouvés.
		// outMask (optionnel, width*height octets) reçoit le masque binaire
		// APRÈS seuillage : 255 = sombre (ce que la chaîne considère comme de
		// l'encre). C'est LA façon de savoir pourquoi un marqueur n'est pas vu
		// — on regarde ce que le détecteur regarde, au lieu de supposer.
		/**
		 * @fn NkArDetectMarkers
		 * @brief Détecte les marqueurs d'une image en niveaux de gris (seuillage, contours, quadrilatères, lecture du
		 * code).
		 * @param gray L'image, un octet par pixel, width × height, lignes contiguës.
		 * @param width La largeur, en pixels (8 au moins).
		 * @param height La hauteur, en pixels (8 au moins).
		 * @param config Les réglages du détecteur.
		 * @param outDetections Vidé, puis reçoit les marqueurs dont le code a été lu.
		 * @param outMask Optionnel (width × height octets) : reçoit le masque binaire après seuillage, 255 = sombre ;
		 * sert à voir ce que voit le détecteur.
		 * @return Le nombre de marqueurs trouvés (0 si l'image est absente ou trop petite).
		 */
		uint32 NkArDetectMarkers(const uint8 *gray, uint32 width, uint32 height, const NkArDetectorConfig &config,
								 NkVector<NkArDetection> &outDetections, uint8 *outMask = nullptr);

		// Pose du marqueur DANS le repère caméra (avant = -Z, comme partout
		// dans NKXR) : le marqueur est un carré de côté sizeMeters, centré sur
		// son origine, dans le plan z = 0.
		/**
		 * @fn NkArPoseFromDetection
		 * @brief La pose d'un marqueur dans le repère de la caméra (avant = -Z), par l'homographie de ses coins.
		 *   Le marqueur est un carré de côté sizeMeters, centré sur son origine, dans le plan z = 0.
		 * @param detection Le marqueur détecté.
		 * @param sizeMeters Le côté réel du carré noir, en mètres, positif.
		 * @param intrinsics Les paramètres de la caméra (focales positives).
		 * @param outPose Reçoit la pose du marqueur.
		 * @return false si la taille ou les focales sont invalides, ou si l'homographie est dégénérée.
		 */
		bool NkArPoseFromDetection(const NkArDetection &detection, float32 sizeMeters,
								   const NkArCameraIntrinsics &intrinsics, NkXrPose &outPose);

		// Fabrique l'image d'un marqueur (pour l'imprimer, et pour les tests) :
		// MARGE BLANCHE d'une cellule (indispensable — sans elle, un marqueur
		// affiché sur fond sombre n'a plus de contour fermé), puis la bordure
		// noire d'une cellule, puis gridBits × gridBits cellules utiles.
		// Le carré NOIR mesure donc (gridBits+2)/(gridBits+4) de l'image.
		/**
		 * @fn NkArRenderMarker
		 * @brief Dessine l'image carrée d'un marqueur (pour l'imprimer, et pour les tests) : marge blanche d'une
		 * cellule, bordure noire d'une cellule, puis gridBits × gridBits cellules du code.
		 * @param id Le code à dessiner ; ses bits remplissent les cellules utiles.
		 * @param gridBits Le nombre de cellules utiles par côté.
		 * @param outGray Reçoit l'image, size × size octets.
		 * @param size Le côté de l'image, en pixels.
		 * @return false si outGray est nul ou si gridBits ou size vaut 0.
		 */
		bool NkArRenderMarker(int32 id, uint32 gridBits, uint8 *outGray, uint32 size);

	} // namespace xr
} // namespace nkentseu

#endif // __NKENTSEU_XR_NKARMARKER_H__
