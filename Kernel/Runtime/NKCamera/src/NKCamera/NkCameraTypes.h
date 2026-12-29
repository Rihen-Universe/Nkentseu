// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkCameraTypes.h
// =============================================================================
// Description :
//   Les types communs de la capture caméra (appareils, réglages, images, états, erreurs).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkCameraTypes.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les types partagés par NkCameraSystem et par chaque dorsal de plateforme : un appareil et ses modes, le
 *        réglage d'ouverture, l'image livrée, l'enregistrement, les états, la permission et les codes d'erreur.
 * @defgroup CameraTypes Types de la capture caméra
 * @ingroup NKCamera
 *
 * Le format des pixels est IMPOSÉ par la plateforme : il se lit sur NkCameraFrame::format, et
 * NkCameraSystem::ConvertToRGBA8 convertit.
 *
 * @note Le détail (format, étendue des couleurs, orientation du capteur, choix du mode) :
 *       Docs/reference/fr/NKCamera/NkCameraFrame.md.
 */

#pragma once

#ifndef __NKENTSEU_NKCAMERA_NKCAMERATYPES_H__
#define __NKENTSEU_NKCAMERA_NKCAMERATYPES_H__

#include "NKWindow/Core/NkTypes.h"
#include "NKContainers/String/NkStringAlgorithms.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/Functional/NkFunction.h"

namespace nkentseu {

	// ---------------------------------------------------------------------------
	// NkPixelFormat
	// ---------------------------------------------------------------------------

	/**
	 * @fn NkCameraPixelFormatToString
	 * @brief Le nom court d'un format de pixels, pour un journal.
	 * @param f le format
	 * @return « RGBA8 », « BGRA8 », « RGB8 », « YUV420 », « NV12 », « YUYV », « MJPEG », ou « UNKNOWN » pour tout autre
	 * format
	 * @ingroup CameraTypes
	 */
	inline const char *NkCameraPixelFormatToString(NkPixelFormat f) {
		switch (f) {
			case NkPixelFormat::NK_PixelFormat_RGBA8:
				return "RGBA8";
			case NkPixelFormat::NK_PixelFormat_BGRA8:
				return "BGRA8";
			case NkPixelFormat::NK_PixelFormat_RGB8:
				return "RGB8";
			case NkPixelFormat::NK_PixelFormat_YUV420:
				return "YUV420";
			case NkPixelFormat::NK_PixelFormat_NV12:
				return "NV12";
			case NkPixelFormat::NK_PixelFormat_Yuyv:
				return "YUYV";
			case NkPixelFormat::NK_PixelFormat_MJPEG:
				return "MJPEG";
			default:
				return "UNKNOWN";
		}
	}

	// ---------------------------------------------------------------------------
	// NkColorRange — l'étendue réelle des composantes d'une image YUV
	// ---------------------------------------------------------------------------
	// Deux caméras peuvent livrer le MÊME format et deux signaux différents :
	// l'une étale ses composantes sur 0-255, l'autre les confine à 16-235. La
	// formule de déquantification n'est pas la même, et se tromper ne produit
	// aucune erreur — seulement des clairs brûlés et des sombres bouchés que
	// personne ne rattache à sa cause.
	//
	// TROIS états, et le troisième est le plus important. Un choix binaire
	// obligerait chaque producteur à mentir : celui qui ne déclare rien
	// recevrait silencieusement l'une des deux valeurs, et l'on remplacerait une
	// coïncidence par une autre. Avec INCONNUE, un producteur qui n'a pas
	// déclaré SE VOIT — il est journalisé une fois, jamais deviné.
	// Une valeur par défaut qui a l'air d'une mesure est pire que pas de valeur.
	/**
	 * @enum NkColorRange
	 * @brief L'étendue réelle des composantes d'une image YUV, déclarée par le producteur de l'image (trois états, dont
	 * « inconnue »).
	 * @ingroup CameraTypes
	 */
	enum class NkColorRange : uint32 {
		NK_ColorRange_Unknown = 0, ///< Non déclarée. Signalée, jamais supposée.
		NK_ColorRange_Full,		   ///< 0-255 (dite « JPEG »). Y compris Android YUV_420_888.
		NK_ColorRange_Video,	   ///< 16-235 luma, 16-240 chroma (dite « TV »).
	};

	/**
	 * @fn NkColorRangeToString
	 * @brief Le nom d'une étendue de couleurs, pour un journal.
	 * @param r l'étendue
	 * @return « PLEINE », « REDUITE », ou « INCONNUE » pour toute autre valeur
	 * @ingroup CameraTypes
	 */
	inline const char *NkColorRangeToString(NkColorRange r) {
		switch (r) {
			case NkColorRange::NK_ColorRange_Full:
				return "PLEINE";
			case NkColorRange::NK_ColorRange_Video:
				return "REDUITE";
			default:
				return "INCONNUE";
		}
	}

	// ---------------------------------------------------------------------------
	// NkCameraFacing
	// ---------------------------------------------------------------------------
	/**
	 * @enum NkCameraFacing
	 * @brief Le côté de l'appareil vers lequel regarde une caméra.
	 * @ingroup CameraTypes
	 */
	enum class NkCameraFacing : uint32 {
		NK_CameraFacing_Any = 0,  ///< n'importe laquelle, ou côté inconnu
		NK_CameraFacing_Front,	  ///< côté écran
		NK_CameraFacing_Back,	  ///< dos de l'appareil
		NK_CameraFacing_External, ///< caméra branchée (webcam)
	};

	// ---------------------------------------------------------------------------
	// NkCameraResolution
	// ---------------------------------------------------------------------------
	/**
	 * @enum NkCameraResolution
	 * @brief Les tailles d'image nommées d'un réglage d'ouverture (NkCameraConfig::preset).
	 * @ingroup CameraTypes
	 */
	enum class NkCameraResolution : uint32 {
		NK_CameraResolution_Custom = 0, ///< taille libre : NkCameraConfig::width et height
		NK_CameraResolution_QVGA,		///<  320×240
		NK_CameraResolution_VGA,		///<  640×480
		NK_CameraResolution_HD,			///<  1280×720
		NK_CameraResolution_FHD,		///<  1920×1080
		NK_CameraResolution_4_K,		///<  3840×2160
	};

	/**
	 * @fn NkResolutionToSize
	 * @brief La largeur et la hauteur d'une taille nommée.
	 * @param r la taille nommée ; NK_CameraResolution_Custom et toute valeur inconnue donnent 640 × 480
	 * @param w reçoit la largeur, en pixels
	 * @param h reçoit la hauteur, en pixels
	 * @ingroup CameraTypes
	 */
	inline void NkResolutionToSize(NkCameraResolution r, uint32 &w, uint32 &h) {
		switch (r) {
			case NkCameraResolution::NK_CameraResolution_QVGA:
				w = 320;
				h = 240;
				break;
			case NkCameraResolution::NK_CameraResolution_VGA:
				w = 640;
				h = 480;
				break;
			case NkCameraResolution::NK_CameraResolution_HD:
				w = 1280;
				h = 720;
				break;
			case NkCameraResolution::NK_CameraResolution_FHD:
				w = 1920;
				h = 1080;
				break;
			case NkCameraResolution::NK_CameraResolution_4_K:
				w = 3840;
				h = 2160;
				break;
			default:
				w = 640;
				h = 480;
				break;
		}
	}

	// ---------------------------------------------------------------------------
	// NkCameraDevice
	// ---------------------------------------------------------------------------
	/**
	 * @struct NkCameraDevice
	 * @brief Une caméra trouvée par l'énumération : son rang, son identifiant système, son nom, son côté, l'inclinaison
	 * de son capteur et ses modes.
	 * @ingroup CameraTypes
	 */
	struct NkCameraDevice {
			uint32 index = 0; ///< rang dans la liste énumérée, celui que prend NkCameraConfig::deviceIndex
			NkString id;	  ///< Identifiant OS unique (path Linux, GUID Win32, uniqueID iOS/macOS)
			NkString name;	  ///< Nom lisible
			NkCameraFacing facing = NkCameraFacing::NK_CameraFacing_Any; ///< le côté de l'appareil

			/**
			 * Inclinaison du CAPTEUR par rapport au haut naturel de l'appareil,
			 * en degrés et dans le sens horaire (0, 90, 180 ou 270).
			 *
			 * Pourquoi ce champ existe : sur un téléphone, le capteur n'est
			 * presque jamais monté droit — un dos d'appareil Android rend
			 * habituellement 90. Sans cette information l'application reçoit une
			 * image COUCHÉE sans aucun moyen de le savoir : elle doit deviner,
			 * et une devinette juste sur un appareil est fausse sur le suivant.
			 * Sur poste de travail la valeur reste 0, une webcam étant montée
			 * droite. Constaté le 2026-08-12 sur Galaxy S22+.
			 */
			int32 sensorOrientation = 0;

			/**
			 * @struct Mode
			 * @brief Un mode que la caméra annonce : taille, cadence et format de pixels.
			 * @ingroup CameraTypes
			 */
			struct Mode {
					uint32 width = 0;  ///< largeur, en pixels
					uint32 height = 0; ///< hauteur, en pixels
					uint32 fps = 30;   ///< images par seconde
					NkPixelFormat format =
						NkPixelFormat::NK_PixelFormat_RGBA8; ///< format des pixels livrés dans ce mode
			};

			NkVector<Mode> modes; ///< les modes annoncés par la caméra

			/**
			 * @fn IsValid
			 * @brief Dit si l'appareil a un identifiant système.
			 * @return vrai si `id` n'est pas vide
			 */
			bool IsValid() const {
				return !id.Empty();
			}

			/**
			 * @fn ToString
			 * @brief Une ligne lisible pour un journal.
			 * @return « Camera[index] "nom" facing=<côté en nombre> modes=<nombre de modes> »
			 */
			NkString ToString() const {
				return NkString::Fmt("Camera[{0}] \"{1}\" facing={2} modes={3}", index, name, (uint32)facing,
									 (uint32)modes.Size());
			}
	};

	// ---------------------------------------------------------------------------
	// NkCameraConfig
	// ---------------------------------------------------------------------------
	/**
	 * @struct NkCameraConfig
	 * @brief Le réglage d'ouverture d'une caméra : l'appareil, la taille (nommée ou libre), la cadence, le côté, le
	 * miroir et la mise au point.
	 * @ingroup CameraTypes
	 */
	struct NkCameraConfig {
			uint32 deviceIndex = 0; ///< rang de la caméra dans la liste énumérée (NkCameraDevice::index)
			NkCameraResolution preset =
				NkCameraResolution::NK_CameraResolution_HD; ///< taille nommée ; NK_CameraResolution_Custom pour width
															///< et height
			uint32 width = 0;  ///< largeur voulue, lue si preset vaut NK_CameraResolution_Custom ; 0 donne 640
			uint32 height = 0; ///< hauteur voulue, lue si preset vaut NK_CameraResolution_Custom ; 0 donne 480
			uint32 fps = 30;   ///< cadence voulue ; 0 donne 30
			// ⚠️ TROIS CHAMPS RETIRÉS LE 2026-08-15 — ne pas les réintroduire
			// sans les câbler d'abord :
			//
			//   `outputFormat` — 3 écrivains, 0 lecteur. Trois applications
			//     demandaient `NK_PixelFormat_RGBA8` et recevaient du NV12 (Windows),
			//     YUV420 (Android), BGRA8 (Cocoa/UIKit) ou YUYV (Linux) : le
			//     format est IMPOSÉ par la plateforme, jamais choisi. Le format
			//     réellement livré se lit sur `NkCameraFrame::format`, et
			//     `NkCameraSystem::ConvertToRGBA8` fait la conversion — ce que
			//     les trois faisaient déjà, correctement.
			//   `autoExposure`, `autoWhiteBalance` — 0 lecteur, 0 écrivain.
			//     Utiliser `SetAutoExposure()` / `SetAutoWhiteBalance()`, qui
			//     fonctionnent.
			//
			// Un champ mort dans un en-tête public est une promesse que
			// quelqu'un finira par croire.
			NkCameraFacing facing = NkCameraFacing::NK_CameraFacing_Any; ///< le côté voulu
			bool flipHorizontal = false; ///< miroir horizontal demandé, reporté sur NkCameraFrame::flipHorizontal
			// ⚠️ Lu par le SEUL backend Android. Sur Windows, aucun code de mise
			// au point n'existe : le réglage y est ignoré en silence — invisible
			// sur une webcam à focale fixe, ce qui explique que personne ne l'ait
			// vu. Câbler `IAMCameraControl` avant de compter dessus.
			bool autoFocus = true; ///< mise au point automatique (lue par le seul dorsal Android, voir ci-dessus)

			/**
			 * @fn Resolve
			 * @brief Complète le réglage avant l'ouverture : une taille nommée remplace largeur et hauteur ; un zéro
			 * devient 640, 480 ou 30 images par seconde.
			 */
			void Resolve() {
				if (preset != NkCameraResolution::NK_CameraResolution_Custom)
					NkResolutionToSize(preset, width, height);
				if (width == 0)
					width = 640;
				if (height == 0)
					height = 480;
				if (fps == 0)
					fps = 30;
			}
	};

	// ---------------------------------------------------------------------------
	// NkCameraFrame
	// ---------------------------------------------------------------------------
	/**
	 * @struct NkCameraFrame
	 * @brief Une image livrée par la caméra : taille, format imposé par la plateforme, horodatage, rang, pas de ligne,
	 * étendue des couleurs, miroir demandé et octets.
	 * @ingroup CameraTypes
	 */
	struct NkCameraFrame {
			uint32 width = 0;											///< largeur, en pixels
			uint32 height = 0;											///< hauteur, en pixels
			NkPixelFormat format = NkPixelFormat::NK_PixelFormat_RGBA8; ///< format livré, imposé par la plateforme
			uint64 timestampUs = 0;										///< horodatage de l'image, en microsecondes
			uint32 frameIndex = 0; ///< rang de l'image dans le flux, compté par le dorsal
			uint32 stride = 0;	   ///< octets d'une ligne de pixels
			// Étendue des composantes, DÉCLARÉE PAR LE PRODUCTEUR. Non renseignée
			// = INCONNUE, et c'est voulu : le défaut ne prétend rien. Cf.
			// NkColorRange, et NkCameraSystem::ConvertToRGBA8 qui choisit la
			// formule par la PLAGE, jamais par le format.
			NkColorRange range =
				NkColorRange::NK_ColorRange_Unknown; ///< étendue des composantes, déclarée par le producteur
			// Miroir horizontal DEMANDÉ par la configuration, reporté ici par le
			// système pour que la conversion puisse l'appliquer. Faux par défaut :
			// l'image brute d'un capteur est géométriquement VRAIE, et c'est la
			// seule utilisable pour de l'AR, de la calibration ou de la mesure.
			// On ne miroite que pour un affichage de SOI, où l'habitude prime sur
			// la géométrie — et cela reste une demande explicite.
			bool flipHorizontal = false; ///< miroir horizontal à appliquer à la conversion
			NkVector<uint8> data;		 ///< les octets de l'image, `stride` par ligne

			/**
			 * @fn IsValid
			 * @brief Dit si l'image porte des pixels.
			 * @return vrai si largeur et hauteur sont non nulles et si `data` n'est pas vide
			 */
			bool IsValid() const {
				return width > 0 && height > 0 && !data.Empty();
			}

			/**
			 * @fn GetPixelRGBA
			 * @brief Accès pixel RGBA8 (uniquement si format == NK_PixelFormat_RGBA8)
			 * @param x la colonne
			 * @param y la ligne
			 * @return le pixel en 0xRRGGBBAA, ou 0 hors de l'image ou si le format n'est pas RGBA8
			 */
			uint32 GetPixelRGBA(uint32 x, uint32 y) const {
				if (x >= width || y >= height || format != NkPixelFormat::NK_PixelFormat_RGBA8)
					return 0;
				const uint8 *p = data.Data() + y * stride + x * 4;
				return ((uint32)p[0] << 24) | ((uint32)p[1] << 16) | ((uint32)p[2] << 8) | (uint32)p[3];
			}

			/**
			 * @fn DefaultStride
			 * @brief Le pas de ligne par défaut d'une largeur et d'un format.
			 * @param w la largeur, en pixels
			 * @param fmt le format
			 * @return 4 octets par pixel en RGBA8 et BGRA8, 3 en RGB8, et 4 pour tout autre format (valeur de repli,
			 * pas une mesure)
			 */
			static uint32 DefaultStride(uint32 w, NkPixelFormat fmt) {
				switch (fmt) {
					case NkPixelFormat::NK_PixelFormat_RGBA8:
					case NkPixelFormat::NK_PixelFormat_BGRA8:
						return w * 4;
					case NkPixelFormat::NK_PixelFormat_RGB8:
						return w * 3;
					default:
						return w * 4;
				}
			}
	};

	// ---------------------------------------------------------------------------
	// NkPhotoCaptureResult
	// ---------------------------------------------------------------------------
	/**
	 * @struct NkPhotoCaptureResult
	 * @brief Le résultat d'une prise de photo : réussite, message d'erreur, image et chemin du fichier écrit.
	 * @ingroup CameraTypes
	 */
	struct NkPhotoCaptureResult {
			bool success = false; ///< vrai si la photo est prise
			NkString errorMsg;	  ///< la cause de l'échec, en clair
			NkCameraFrame frame;  ///< l'image prise
			NkString savedPath;	  ///< le fichier écrit, vide si rien n'a été écrit

			/**
			 * @brief Le résultat se teste comme un booléen.
			 * @return `success`
			 */
			explicit operator bool() const {
				return success;
			}
	};

	// ---------------------------------------------------------------------------
	// NkVideoRecordConfig
	// ---------------------------------------------------------------------------
	/**
	 * @struct NkVideoRecordConfig
	 * @brief Le réglage d'un enregistrement vidéo : fichier de sortie, débits, codecs, conteneur et voie
	 * d'enregistrement.
	 * @ingroup CameraTypes
	 */
	struct NkVideoRecordConfig {
			/**
			 * @enum Mode
			 * @brief La voie d'enregistrement : vidéo native, suite d'images, ou choix automatique.
			 * @ingroup CameraTypes
			 */
			enum class Mode : uint32 {
				NK_Mode_Auto = 0,			 ///< Choisit la meilleure voie (vidéo native, puis fallback)
				NK_Mode_Video_Only,			 ///< Force un enregistrement vidéo (échec si indisponible)
				NK_Mode_Image_Sequence_Only, ///< Force un enregistrement image par image
			};

			NkString outputPath;			///< le fichier de sortie
			uint32 bitrateBps = 4000000;	///< débit vidéo, en bits par seconde
			uint32 audioSampleRate = 44100; ///< fréquence d'échantillonnage du son, en hertz
			bool captureAudio = false;		///< enregistrer aussi le son
			NkString videoCodec = "h264";	///< codec vidéo
			NkString audioCodec = "aac";	///< codec audio
			NkString container = "mp4";		///< conteneur
			Mode mode = Mode::NK_Mode_Auto; ///< voie d'enregistrement
	};

	// ---------------------------------------------------------------------------
	// NkCameraState
	// ---------------------------------------------------------------------------
	/**
	 * @enum NkCameraState
	 * @brief L'état d'une caméra, du point de vue de NkCameraSystem.
	 * @ingroup CameraTypes
	 */
	enum class NkCameraState : uint32 {
		NK_CameraState_Closed = 0, ///< fermée
		NK_CameraState_Opening,	   ///< ouverture en cours
		NK_CameraState_Streaming,  ///< flux d'images en cours
		NK_CameraState_Recording,  ///< enregistrement en cours
		NK_CameraState_Paused,	   ///< en pause
		NK_CameraState_Error,	   ///< en erreur
	};

	// ---------------------------------------------------------------------------
	// NkCameraPermission / NkCameraErrorCode — (15/12/2026)
	// ---------------------------------------------------------------------------
	// `GetLastError()` rend une phrase : bonne pour un journal, inutilisable pour choisir le message à montrer au
	// joueur. Chaque situation qui mérite SON message porte donc un code.
	/**
	 * @enum NkCameraPermission
	 * @brief L'état de la permission d'utiliser la caméra.
	 * @ingroup CameraTypes
	 */
	enum class NkCameraPermission : uint32 {
		NK_CameraPermission_Granted = 0,	///< accordée, ou sans objet sur cette plateforme
		NK_CameraPermission_Not_Asked,		///< jamais demandée
		NK_CameraPermission_Pending,		///< la question est à l'écran
		NK_CameraPermission_Denied,			///< refusée : on peut redemander
		NK_CameraPermission_Denied_Forever, ///< refusée pour de bon : seuls les réglages du téléphone la rendent
	};

	/**
	 * @enum NkCameraErrorCode
	 * @brief La cause d'un échec, assez précise pour choisir le message à montrer à l'utilisateur.
	 * @ingroup CameraTypes
	 */
	enum class NkCameraErrorCode : uint32 {
		NK_CameraErrorCode_None = 0,	///< aucune erreur
		NK_CameraErrorCode_Permission,	///< permission absente
		NK_CameraErrorCode_No_Device,	///< aucune caméra
		NK_CameraErrorCode_Busy,		///< prise par une autre application
		NK_CameraErrorCode_Disabled,	///< coupée par le système (administrateur, interrupteur de vie privée)
		NK_CameraErrorCode_Interrupted, ///< reprise ou débranchée pendant l'usage
		NK_CameraErrorCode_Internal,	///< tout le reste ; le détail est dans GetLastError()
	};

	/**
	 * @fn NkCameraChooseMode
	 * @brief Le mode le plus proche de la taille demandée : l'exact s'il existe, sinon celui de moindre coût. Le coût
	 * est l'écart de surface rapporté à la surface demandée, quatre fois plus cher quand le mode est plus petit (on
	 * agrandirait) que plus grand, plus 1 et l'écart des rapports largeur sur hauteur quand cet écart dépasse 0,02.
	 * Ainsi 800 x 600 parmi 640 x 480, 1280 x 720 et 4032 x 3024 donne 640 x 480 (coût 1,44), pas 4032 x 3024 (coût
	 * 24,4) : un mode un peu trop petit peut battre un mode qui couvre. Prendre « le premier de la liste », comme
	 * avant, donnait sur un téléphone la taille maximale du capteur (12 millions de pixels par image).
	 * @param modes les modes annoncés par la caméra
	 * @param width la largeur voulue, en pixels
	 * @param height la hauteur voulue, en pixels
	 * @return le rang du mode choisi dans `modes`, ou -1 si aucun mode n'a une largeur et une hauteur non nulles (liste
	 * vide comprise)
	 * @ingroup CameraTypes
	 */
	inline int32 NkCameraChooseMode(const NkVector<NkCameraDevice::Mode> &modes, uint32 width, uint32 height) {
		int32 best = -1;
		float64 bestCost = 0.0;
		const float64 surface = float64(width) * float64(height);
		for (usize i = 0; i < modes.Size(); ++i) {
			const NkCameraDevice::Mode &m = modes[i];
			if (m.width == 0 || m.height == 0)
				continue;
			if (m.width == width && m.height == height)
				return int32(i);
			const float64 s = float64(m.width) * float64(m.height);
			// Écart de surface, plus cher quand le mode est trop petit (on agrandirait) que trop grand.
			float64 cout = s >= surface ? (s - surface) / (surface + 1.0) : 4.0 * (surface - s) / (surface + 1.0);
			const float64 cross = float64(m.width) * float64(height) - float64(m.height) * float64(width);
			const float64 gap = (cross < 0.0 ? -cross : cross) / (float64(m.height) * float64(height) + 1.0);
			if (gap > 0.02)
				cout += 1.0 + gap;
			if (best < 0 || cout < bestCost) {
				best = int32(i);
				bestCost = cout;
			}
		}
		return best;
	}

	// ---------------------------------------------------------------------------
	// Callbacks
	// ---------------------------------------------------------------------------
	/**
	 * @typedef NkFrameCallback
	 * @brief La fonction appelée pour chaque image livrée.
	 * @ingroup CameraTypes
	 */
	using NkFrameCallback = NkFunction<void(const NkCameraFrame &)>;
	/**
	 * @typedef NkCameraHotPlugCallback
	 * @brief La fonction appelée avec la nouvelle liste des caméras quand un appareil est branché ou débranché.
	 * @ingroup CameraTypes
	 */
	using NkCameraHotPlugCallback = NkFunction<void(const NkVector<NkCameraDevice> &)>;

	// ---------------------------------------------------------------------------
	// NkCameraOrientation — pour le mapping caméra virtuelle / caméra réelle
	// ---------------------------------------------------------------------------
	/**
	 * @struct NkCameraOrientation
	 * @brief L'orientation de l'appareil (lacet, tangage, roulis) et son accélération, pour mouvoir une caméra
	 * virtuelle.
	 * @ingroup CameraTypes
	 */
	struct NkCameraOrientation {
			float yaw = 0.f;								///< Rotation autour de Y (gauche/droite), degrés
			float pitch = 0.f;								///< Rotation autour de X (haut/bas), degrés
			float roll = 0.f;								///< Rotation autour de Z (inclinaison), degrés
			float accelX = 0.f, accelY = 0.f, accelZ = 0.f; ///< Accéléromètre (m/s²)
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKCAMERA_NKCAMERATYPES_H__
