/**
 * @file NkCameraSystem.h
 * @brief NkCameraSystem, la façade unique de la capture caméra : énumérer, ouvrir une caméra, lire ses images,
 *        photographier, enregistrer, régler, convertir en RGBA8 ; NkMultiCamera pour plusieurs caméras à la fois.
 * @defgroup CameraSystem Système de caméra
 * @ingroup NKCamera
 *
 *          Chaque dorsal ouvre UNE caméra à la fois, choisie par NkCameraConfig::deviceIndex ; NkMultiCamera donne un dorsal
 *          indépendant à chaque caméra. Le dorsal est choisi à la compilation (NkCameraBackend).
 * @note Le détail (cycle, images, file, enregistrement, caméra virtuelle) et un exemple :
 *       Docs/reference/fr/NKCamera/NkCameraSystem.md.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCAMERA_NKCAMERASYSTEM_H__
#define __NKENTSEU_NKCAMERA_NKCAMERASYSTEM_H__

#include "NkICameraBackend.h"
#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP) && !defined(NKENTSEU_PLATFORM_XBOX)
#include "NKCamera/Backend/NkWin32CameraBackend.h"
#elif defined(NKENTSEU_PLATFORM_MACOS)
#include "NKCamera/Backend/NkCocoaCameraBackend.h"
#elif defined(NKENTSEU_PLATFORM_IOS)
#include "NKCamera/Backend/NkUIKitCameraBackend.h"
#elif defined(NKENTSEU_PLATFORM_ANDROID)
#include "NKCamera/Backend/NkAndroidCameraBackend.h"
#elif defined(NKENTSEU_PLATFORM_HARMONYOS) // avant Linux : HarmonyOS définit AUSSI NKENTSEU_PLATFORM_LINUX
#include "NKCamera/Backend/NkHarmonyCameraBackend.h"
#elif defined(NKENTSEU_PLATFORM_LINUX)
#include "NKCamera/Backend/NkLinuxCameraBackend.h"
#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
#include "NKCamera/Backend/NkEmscriptenCameraBackend.h"
#else
#include "NKCamera/Backend/NkNoopCameraBackend.h"
#endif

#include "NKContainers/Adapters/NkQueue.h"
#include "NKCore/NkTraits.h"
#include "NKMemory/NkUniquePtr.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"

namespace nkentseu {
#if defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP) && !defined(NKENTSEU_PLATFORM_XBOX)
	/**
	 * @typedef NkCameraBackend
	 * @brief Le dorsal de la plateforme compilée : NkWin32CameraBackend sous Windows, sinon celui de macOS, iOS,
	 * Android, HarmonyOS, Linux ou Emscripten, sinon NkNoopCameraBackend.
	 * @ingroup CameraSystem
	 */
	using NkCameraBackend = NkWin32CameraBackend;
#elif defined(NKENTSEU_PLATFORM_MACOS)
	using NkCameraBackend = NkCocoaCameraBackend; ///< Dorsal de macOS.
#elif defined(NKENTSEU_PLATFORM_IOS)
	using NkCameraBackend = NkUIKitCameraBackend; ///< Dorsal d'iOS.
#elif defined(NKENTSEU_PLATFORM_ANDROID)
	using NkCameraBackend = NkAndroidCameraBackend; ///< Dorsal d'Android.
#elif defined(NKENTSEU_PLATFORM_HARMONYOS)
	using NkCameraBackend = NkHarmonyCameraBackend; ///< Dorsal d'HarmonyOS.
#elif defined(NKENTSEU_PLATFORM_LINUX)
	using NkCameraBackend = NkLinuxCameraBackend; ///< Dorsal de Linux.
#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
	using NkCameraBackend = NkEmscriptenCameraBackend; ///< Dorsal du navigateur (Emscripten).
#else
	using NkCameraBackend = NkNoopCameraBackend; ///< Dorsal sans caméra, pour les plateformes non prises en charge.
#endif

	// Forward déclarations
	class NkCamera2D;

	// ===========================================================================
	// NkCameraSystem : Une caméra physique à la fois (multi via NkMultiCamera)
	// ===========================================================================

	/**
	 * @class NkCameraSystem
	 * @brief La façade unique de la capture caméra : un dorsal de plateforme, une caméra ouverte à la fois, la dernière
	 * image, une file d'images, la photo, l'enregistrement et la caméra virtuelle.
	 * @ingroup CameraSystem
	 */
	class NkCameraSystem {
		public:
			// -----------------------------------------------------------------------
			// Singleton
			// -----------------------------------------------------------------------
			/**
			 * @fn Instance
			 * @brief L'instance unique, créée au premier appel.
			 * @return l'instance
			 */
			static NkCameraSystem &Instance() {
				static NkCameraSystem s;
				return s;
			}

			/// @brief Copie interdite : le système de caméra est unique (Instance).
			NkCameraSystem(const NkCameraSystem &) = delete;
			/// @brief Affectation par copie interdite, pour la même raison.
			NkCameraSystem &operator=(const NkCameraSystem &) = delete;

			// -----------------------------------------------------------------------
			// Cycle de vie : Init et Shutdown sont appelés par l'application
			// -----------------------------------------------------------------------
			/**
			 * @fn Init
			 * @brief Prépare le dorsal et branche la réception des images ; sans effet si le système est déjà prêt.
			 * @return vrai si le système est prêt
			 */
			bool Init();
			/**
			 * @fn Shutdown
			 * @brief Arrête l'enregistrement et le flux, libère le dorsal et oublie la caméra virtuelle ; sans effet si
			 * le système n'est pas prêt.
			 */
			void Shutdown();

			/**
			 * @fn IsReady
			 * @brief Dit si Init() a réussi.
			 * @return vrai si le système est prêt
			 */
			bool IsReady() const {
				return mReady;
			}

			// -----------------------------------------------------------------------
			// Énumération de TOUS les périphériques disponibles
			//
			// Retourne la liste complète. Pour en choisir un, passer l'index dans
			// NkCameraConfig::deviceIndex. L'index correspond à devices[i].index.
			// -----------------------------------------------------------------------
			/**
			 * @fn EnumerateDevices
			 * @brief Liste toutes les caméras disponibles.
			 * @return les caméras ; une liste vide si le système n'est pas prêt
			 */
			NkVector<NkCameraDevice> EnumerateDevices();
			/**
			 * @fn SetHotPlugCallback
			 * @brief Pose la fonction appelée quand une caméra est branchée ou débranchée (ignoré si le système n'est
			 * pas prêt).
			 * @param cb la fonction, qui reçoit la nouvelle liste
			 */
			void SetHotPlugCallback(NkCameraHotPlugCallback cb);

			// -----------------------------------------------------------------------
			// Streaming : ouvrir LE périphérique de config.deviceIndex
			//
			// Pour changer de caméra : StopStreaming() puis StartStreaming(newCfg)
			// -----------------------------------------------------------------------
			/**
			 * @fn StartStreaming
			 * @brief Ouvre la caméra `config.deviceIndex` et démarre le flux ; le réglage est complété par
			 * NkCameraConfig::Resolve, et sa demande de miroir est reportée sur chaque image.
			 * @param config le réglage d'ouverture
			 * @return vrai si le flux a démarré ; faux si le système n'est pas prêt ou si le dorsal refuse (cause :
			 * GetLastError())
			 */
			bool StartStreaming(const NkCameraConfig &config = {});
			/**
			 * @fn StopStreaming
			 * @brief Arrête le flux et ferme la caméra.
			 */
			void StopStreaming();
			/**
			 * @fn GetState
			 * @brief L'état de la caméra.
			 * @return l'état du dorsal, ou NK_CameraState_Closed si le système n'est pas prêt
			 */
			NkCameraState GetState() const;
			/**
			 * @fn IsStreaming
			 * @brief Dit si des images arrivent.
			 * @return vrai dans les états NK_CameraState_Streaming et NK_CameraState_Recording
			 */
			bool IsStreaming() const;

			/**
			 * @fn SetFrameCallback
			 * @brief Pose la fonction appelée pour chaque image reçue, sur le fil qui la livre, avec la demande de
			 * miroir du flux.
			 * @param cb la fonction ; vide pour n'en plus appeler
			 */
			void SetFrameCallback(NkFrameCallback cb);

			// Thread-safe : copie la dernière frame disponible
			/**
			 * @fn GetLastFrame
			 * @brief Copie la dernière image reçue, avec la demande de miroir du flux.
			 * @param outFrame reçoit la copie
			 * @return vrai si une image a déjà été reçue
			 */
			bool GetLastFrame(NkCameraFrame &outFrame);

			// Queue thread-safe : recommandé dans la boucle principale
			/**
			 * @fn EnableFrameQueue
			 * @brief Active la file des images reçues ; quand elle est pleine, la plus ancienne sort.
			 * @param maxQueueSize la taille de la file
			 */
			void EnableFrameQueue(uint32 maxQueueSize = 4);
			/**
			 * @fn DrainFrameQueue
			 * @brief Rend l'image la plus RÉCENTE de la file, puis vide la file.
			 * @param outFrame reçoit l'image
			 * @return vrai si la file n'était pas vide
			 * @note Les images de la file ne portent pas la demande de miroir du flux, à la différence de GetLastFrame.
			 */
			bool DrainFrameQueue(NkCameraFrame &outFrame);

			// -----------------------------------------------------------------------
			// Capture photo
			// -----------------------------------------------------------------------
			/**
			 * @fn CapturePhoto
			 * @brief Prend une photo par le dorsal.
			 * @param outResult reçoit le résultat
			 * @return vrai si la photo est prise ; faux, avec « Camera not initialised », si le système n'est pas prêt
			 */
			bool CapturePhoto(NkPhotoCaptureResult &outResult);
			// La photo s'écrit par SaveFrameToFile (NKImage) ; son format suit l'extension du chemin.
			/**
			 * @fn CapturePhotoToFile
			 * @brief Prend une photo, ou à défaut reprend la dernière image reçue, et l'écrit dans un fichier.
			 * @param path le fichier ; vide : GenerateAutoPath("photo", "png")
			 * @return le chemin écrit, ou une chaîne vide en cas d'échec
			 */
			NkString CapturePhotoToFile(const NkString &path = "");

			// -----------------------------------------------------------------------
			// Enregistrement vidéo
			// -----------------------------------------------------------------------
			/**
			 * @fn StartVideoRecord
			 * @brief Démarre un enregistrement : suite d'images écrite par le système (NK_Mode_Image_Sequence_Only),
			 * vidéo native du dorsal (NK_Mode_Video_Only), ou vidéo native puis repli en suite d'images (NK_Mode_Auto).
			 * @param config le réglage ; un chemin vide devient GenerateAutoPath("video", container)
			 * @return vrai si l'enregistrement a démarré
			 */
			bool StartVideoRecord(const NkVideoRecordConfig &config = {});
			/**
			 * @fn StopVideoRecord
			 * @brief Arrête la suite d'images et l'enregistrement du dorsal.
			 */
			void StopVideoRecord();
			/**
			 * @fn IsRecording
			 * @brief Dit si un enregistrement est en cours (suite d'images ou vidéo native).
			 * @return vrai pendant l'enregistrement
			 */
			bool IsRecording() const;
			/**
			 * @fn GetRecordingDurationSeconds
			 * @brief La durée de l'enregistrement en cours.
			 * @return en secondes ; 0 si le système n'est pas prêt
			 */
			float GetRecordingDurationSeconds() const;

			// -----------------------------------------------------------------------
			// Contrôles caméra physique
			// -----------------------------------------------------------------------
			/**
			 * @fn SetAutoFocus
			 * @brief Active ou coupe la mise au point automatique, par le dorsal.
			 * @param e vrai pour l'activer
			 * @return vrai si le système est prêt et si le dorsal l'a appliquée
			 */
			bool SetAutoFocus(bool e);
			/**
			 * @fn SetAutoExposure
			 * @brief Active ou coupe l'exposition automatique, par le dorsal.
			 * @param e vrai pour l'activer
			 * @return vrai si le système est prêt et si le dorsal l'a appliquée
			 */
			bool SetAutoExposure(bool e);
			/**
			 * @fn SetAutoWhiteBalance
			 * @brief Active ou coupe la balance des blancs automatique, par le dorsal.
			 * @param e vrai pour l'activer
			 * @return vrai si le système est prêt et si le dorsal l'a appliquée
			 */
			bool SetAutoWhiteBalance(bool e);
			/**
			 * @fn SetZoom
			 * @brief Règle le zoom, par le dorsal.
			 * @param level le niveau ; 1.0 = aucun zoom
			 * @return vrai si le système est prêt et si le dorsal l'a appliqué
			 */
			bool SetZoom(float level); ///< 1.0 = aucun zoom
			/**
			 * @fn SetFlash
			 * @brief Active ou coupe le flash des photos, par le dorsal.
			 * @param e vrai pour l'activer
			 * @return vrai si le système est prêt et si le dorsal l'a appliqué
			 */
			bool SetFlash(bool e);
			/**
			 * @fn SetTorch
			 * @brief Allume ou éteint la torche, par le dorsal.
			 * @param e vrai pour l'allumer
			 * @return vrai si le système est prêt et si le dorsal l'a appliqué
			 */
			bool SetTorch(bool e);
			/**
			 * @fn SetFocusPoint
			 * @brief Fait la mise au point sur un point de l'image, par le dorsal.
			 * @param normX l'abscisse normalisée du point, transmise au dorsal
			 * @param normY l'ordonnée normalisée du point, transmise au dorsal
			 * @return vrai si le système est prêt et si le dorsal l'a appliquée
			 */
			bool SetFocusPoint(float normX, float normY);

			// -----------------------------------------------------------------------
			// Informations session courante
			// -----------------------------------------------------------------------
			/**
			 * @fn GetWidth
			 * @brief La largeur des images du flux ouvert.
			 * @return en pixels ; 0 si le système n'est pas prêt
			 */
			uint32 GetWidth() const;
			/**
			 * @fn GetHeight
			 * @brief La hauteur des images du flux ouvert.
			 * @return en pixels ; 0 si le système n'est pas prêt
			 */
			uint32 GetHeight() const;
			/**
			 * @fn GetFPS
			 * @brief La cadence du flux ouvert.
			 * @return en images par seconde ; 0 si le système n'est pas prêt
			 */
			uint32 GetFPS() const;
			/**
			 * @fn GetFormat
			 * @brief Le format des pixels livrés par le flux ouvert.
			 * @return le format du dorsal ; NK_PIXEL_UNKNOWN si le système n'est pas prêt
			 */
			NkPixelFormat GetFormat() const;
			/**
			 * @fn GetLastError
			 * @brief La cause du dernier échec, en clair.
			 * @return le message du dorsal ; « Camera system not initialised » si le système n'est pas prêt
			 */
			NkString GetLastError() const;

			/**
			 * @fn GetCurrentDeviceIndex
			 * @brief Le rang de la caméra demandée au dernier StartStreaming.
			 * @return NkCameraConfig::deviceIndex du dernier StartStreaming
			 */
			uint32 GetCurrentDeviceIndex() const {
				return mCurrentDeviceIndex;
			}

			/**
			 * @fn GetBackend
			 * @brief Le dorsal, pour ce que la façade ne relaie pas.
			 * @return le dorsal, jamais nul
			 */
			NkICameraBackend *GetBackend() {
				return &mBackend;
			}

			/**
			 * @fn GetBackend
			 * @brief Le dorsal, en lecture.
			 * @return le dorsal, jamais nul
			 */
			const NkICameraBackend *GetBackend() const {
				return &mBackend;
			}

			// -----------------------------------------------------------------------
			// MAPPING CAMÉRA VIRTUELLE ← CAMÉRA RÉELLE (IMU)
			//
			// Quand activé, les données d'orientation IMU de la caméra physique
			// (gyroscope / accéléromètre) sont utilisées pour déplacer une NkCamera2D.
			//
			// Usage :
			//   cam.SetVirtualCameraTarget(&myCamera2D);   // lier la caméra 2D
			//   cam.SetVirtualCameraMapping(true);          // activer le mapping
			//   // Dans la boucle :
			//   cam.UpdateVirtualCamera(dt);                // appliquer les mouvements
			// -----------------------------------------------------------------------

			/**
			 * @fn SetVirtualCameraTarget
			 * @brief Lie une NkCamera2D cible dont la position/rotation sera pilotée par l'IMU
			 * @param cam2D la caméra 2D pilotée ; nullptr pour n'en piloter aucune (une nouvelle référence sera prise)
			 */
			void SetVirtualCameraTarget(NkCamera2D *cam2D);

			/**
			 * @fn SetVirtualCameraMapping
			 * @brief Active / désactive le mapping physique → virtuel
			 * @param enable vrai pour activer ; une nouvelle orientation de référence est prise au prochain
			 * UpdateVirtualCamera
			 */
			void SetVirtualCameraMapping(bool enable);

			/**
			 * @fn IsVirtualCameraMappingEnabled
			 * @brief Dit si la caméra virtuelle est pilotée.
			 * @return vrai si le pilotage est activé
			 */
			bool IsVirtualCameraMappingEnabled() const {
				return mVirtualMappingEnabled;
			}

			/**
			 * @struct VirtualCameraMapConfig
			 * @brief Paramètres de sensibilité du mapping
			 * @ingroup CameraSystem
			 */
			struct VirtualCameraMapConfig {
					float yawSensitivity = 1.0f;   ///< Sensibilité rotation gauche/droite
					float pitchSensitivity = 1.0f; ///< Sensibilité rotation haut/bas
					float translationScale = 0.f;  ///< Translation (0 = rotation seulement)
					bool invertX = false;		   ///< inverse le lacet
					bool invertY = false;		   ///< inverse le tangage
					bool smoothing = true;		   ///< lisse par interpolation, au pas smoothFactor
					float smoothFactor = 0.15f;	   ///< Lerp de lissage (0.05 très lisse, 1.0 instantané)
			};

			/**
			 * @fn SetVirtualCameraMapConfig
			 * @brief Pose les sensibilités du pilotage.
			 * @param cfg les sensibilités
			 */
			void SetVirtualCameraMapConfig(const VirtualCameraMapConfig &cfg) {
				mMapConfig = cfg;
			}

			/**
			 * @fn GetVirtualCameraMapConfig
			 * @brief Les sensibilités du pilotage.
			 * @return les sensibilités en cours
			 */
			const VirtualCameraMapConfig &GetVirtualCameraMapConfig() const {
				return mMapConfig;
			}

			/**
			 * @fn UpdateVirtualCamera
			 * @brief À appeler chaque frame (boucle principale)
			 * Met à jour la caméra virtuelle selon l'orientation IMU courante
			 * @param dt la durée de l'image, en secondes (non lue : le lissage se fait par appel)
			 */
			void UpdateVirtualCamera(float dt);

			/**
			 * @fn GetCurrentOrientation
			 * @brief Retourne l'orientation IMU courante (si supportée par le backend)
			 * @param out reçoit l'orientation
			 * @return vrai si le système est prêt et si le dorsal fournit une orientation
			 */
			bool GetCurrentOrientation(NkCameraOrientation &out) const;

			// -----------------------------------------------------------------------
			// Utilitaires statiques
			// -----------------------------------------------------------------------

			/**
			 * @fn ConvertToRGBA8
			 * @brief Convertit sur place une image en RGBA8 (depuis BGRA8, RGB8, YUYV, MJPEG, NV12 ou YUV420), puis
			 * applique une fois le miroir demandé.
			 * @param frame l'image, convertie sur place (octets, format, pas de ligne ; et taille pour le MJPEG)
			 * @return vrai si l'image est en RGBA8 ; faux pour un autre format ou un MJPEG illisible
			 * @note Pour BGRA8, RGB8, YUYV et NV12, les lignes sont supposées serrées : `stride` n'est pas lu.
			 */
			static bool ConvertToRGBA8(NkCameraFrame &frame);

			/**
			 * @fn SaveFrameToFile
			 * @brief Écrit une image dans un fichier par NKImage, après conversion en RGBA8 sur une copie.
			 * @param frame l'image ; elle n'est pas modifiée
			 * @param path le fichier ; son extension choisit le format (png, jpg, bmp, tga, qoi, gif, ppm, webp)
			 * @param quality la qualité, pour les formats avec perte
			 * @return vrai si le fichier est écrit ; faux pour une image vide, un chemin vide, ou un échec de
			 * conversion ou d'écriture
			 */
			static bool SaveFrameToFile(const NkCameraFrame &frame, const NkString &path, int quality = 90);

			/**
			 * @fn GenerateAutoPath
			 * @brief Génère un chemin automatique pour sauvegarder une photo
			 * @param prefix le début du nom
			 * @param ext l'extension, sans point
			 * @return « <prefix>_<horodatage compact>.<ext> », ou « <prefix>_00000000_000000.<ext> » si l'heure est
			 * illisible
			 */
			static NkString GenerateAutoPath(const NkString &prefix, const NkString &ext);

		private:
			NkCameraSystem() = default;

			void OnFrame(const NkCameraFrame &frame);

			// Backend
			NkCameraBackend mBackend;
			bool mReady = false;
			uint32 mCurrentDeviceIndex = 0;
			// Miroir horizontal demandé par la configuration du flux en cours.
			// Relayé sur chaque trame, appliqué par `ConvertToRGBA8`.
			bool mFlipHorizontal = false;

			// Frame thread-safe
			mutable threading::NkMutex mFrameMutex;
			NkCameraFrame mLastFrame;
			bool mHasFrame = false;
			NkFrameCallback mUserCallback;

			// Queue optionnelle
			bool mQueueEnabled = false;
			uint32 mMaxQueueSize = 4;
			NkQueue<NkCameraFrame> mFrameQueue;
			mutable threading::NkMutex mQueueMutex;

			// Mapping caméra virtuelle
			NkCamera2D *mVirtualCamera = nullptr;
			bool mVirtualMappingEnabled = false;
			VirtualCameraMapConfig mMapConfig;

			// Mode NK_Mode_Image_Sequence_Only : fallback cross-platform sans encodeur
			// video natif. Quand actif, OnFrame sauve chaque frame en PNG/JPG.
			bool mImageSequenceActive = false;
			NkString mImageSequenceDir; ///< dossier ou prefix
			NkString mImageSequenceExt; ///< "png" / "jpg" / "bmp"
			uint32 mImageSequenceIndex = 0;
			int32 mImageSequenceQuality = 90;
			uint64 mImageSequenceStartUs = 0;

			// Orientation de référence (lors de l'activation du mapping)
			NkCameraOrientation mRefOrientation{};
			bool mRefCaptured = false;

			// Orientation lissée courante
			float mSmoothedYaw = 0.f;
			float mSmoothedPitch = 0.f;
	};

	// ---------------------------------------------------------------------------
	// Raccourci global
	// ---------------------------------------------------------------------------
	/**
	 * @fn NkCamera
	 * @brief Raccourci de NkCameraSystem::Instance().
	 * @return l'instance unique
	 * @ingroup CameraSystem
	 */
	inline NkCameraSystem &NkCamera() {
		return NkCameraSystem::Instance();
	}

	// ===========================================================================
	// NkMultiCamera : Gérer PLUSIEURS caméras physiques simultanément
	//
	// Chaque NkMultiCamera::Stream encapsule un backend indépendant.
	// Utilisation :
	//   NkMultiCamera multi;
	//   auto& s0 = multi.Open(0, cfg0);  // caméra index 0
	//   auto& s1 = multi.Open(1, cfg1);  // caméra index 1
	//   NkCameraFrame f0, f1;
	//   s0.GetLastFrame(f0);
	//   s1.GetLastFrame(f1);
	// ===========================================================================

	/**
	 * @class NkMultiCamera
	 * @brief Plusieurs caméras ouvertes à la fois : un Stream par caméra, chacun avec son propre dorsal.
	 * @ingroup CameraSystem
	 */
	class NkMultiCamera {
		public:
			// Un stream = une caméra physique ouverte
			/**
			 * @class Stream
			 * @brief Une caméra ouverte par NkMultiCamera, avec son dorsal, sa dernière image et sa file.
			 * @ingroup CameraSystem
			 */
			class Stream {
				public:
					/**
					 * @brief Prépare un dorsal pour la caméra de ce rang.
					 * @param deviceIndex le rang de la caméra (NkCameraDevice::index)
					 */
					explicit Stream(uint32 deviceIndex);
					/// @brief Arrête le flux puis libère son dorsal s'il avait été préparé.
					~Stream();

					/**
					 * @fn Start
					 * @brief Ouvre la caméra du flux et démarre ses images ; le rang du flux remplace celui du réglage.
					 * @param cfg le réglage d'ouverture
					 * @return vrai si le flux a démarré ; faux si le dorsal n'a pas pu être préparé ou refuse
					 * @note NkCameraConfig::flipHorizontal n'est pas reporté sur les images d'un flux de NkMultiCamera.
					 */
					bool Start(const NkCameraConfig &cfg);
					/**
					 * @fn Stop
					 * @brief Arrête l'enregistrement et le flux.
					 */
					void Stop();
					/**
					 * @fn GetLastFrame
					 * @brief Copie la dernière image reçue.
					 * @param out reçoit la copie
					 * @return vrai si une image a déjà été reçue
					 */
					bool GetLastFrame(NkCameraFrame &out);
					/**
					 * @fn DrainFrame
					 * @brief Rend l'image la plus récente de la file, puis vide la file.
					 * @param out reçoit l'image
					 * @return vrai si la file n'était pas vide
					 */
					bool DrainFrame(NkCameraFrame &out);
					/**
					 * @fn EnableQueue
					 * @brief Active la file des images reçues.
					 * @param sz la taille de la file ; pleine, la plus ancienne sort
					 */
					void EnableQueue(uint32 sz = 4);
					/**
					 * @fn GetState
					 * @brief L'état de la caméra du flux.
					 * @return l'état du dorsal, ou NK_CameraState_Closed si le dorsal n'a pas pu être préparé
					 */
					NkCameraState GetState() const;

					/**
					 * @fn DeviceIndex
					 * @brief Le rang de la caméra du flux.
					 * @return le rang donné à la construction
					 */
					uint32 DeviceIndex() const {
						return mDeviceIndex;
					}

					/**
					 * @fn GetLastError
					 * @brief La cause du dernier échec, en clair.
					 * @return le message du dorsal ; « camera backend init failed » si le dorsal n'a pas pu être
					 * préparé
					 */
					NkString GetLastError() const;

					/**
					 * @fn CapturePhotoToFile
					 * @brief Prend une photo, ou à défaut reprend la dernière image reçue, et l'écrit dans un fichier.
					 * @param path le fichier ; vide : GenerateAutoPath("photo_cam<rang>", "png")
					 * @return vrai si le fichier est écrit
					 */
					bool CapturePhotoToFile(const NkString &path = "");

				private:
					void OnFrame(const NkCameraFrame &f);

					uint32 mDeviceIndex;
					NkCameraBackend mBackend;
					bool mBackendReady = false;
					mutable threading::NkMutex mMutex;
					NkCameraFrame mLastFrame;
					bool mHasFrame = false;
					bool mQueueEnabled = false;
					uint32 mMaxQueue = 4;
					NkQueue<NkCameraFrame> mQueue;
					mutable threading::NkMutex mQueueMutex;
			};

			/**
			 * @fn Open
			 * @brief Ouvre la caméra d'index deviceIndex et démarre le streaming
			 * @param deviceIndex le rang de la caméra
			 * @param config le réglage d'ouverture, ignoré si la caméra est déjà ouverte
			 * @return le flux de cette caméra, rendu même si son démarrage a échoué (lire Stream::GetState)
			 */
			Stream &Open(uint32 deviceIndex, const NkCameraConfig &config = {});

			/**
			 * @fn Close
			 * @brief Ferme une caméra par index
			 * @param deviceIndex le rang de la caméra à fermer
			 */
			void Close(uint32 deviceIndex);

			/**
			 * @fn CloseAll
			 * @brief Ferme toutes les caméras
			 */
			void CloseAll();

			/**
			 * @fn Get
			 * @brief Accès à un stream par index de device
			 * @param deviceIndex le rang de la caméra
			 * @return le flux, ou nullptr si cette caméra n'est pas ouverte
			 */
			Stream *Get(uint32 deviceIndex);

			/**
			 * @fn Count
			 * @brief Le nombre de caméras ouvertes.
			 * @return le nombre de flux
			 */
			uint32 Count() const {
				return static_cast<uint32>(mStreams.Size());
			}

		private:
			NkVector<memory::NkUniquePtr<Stream>> mStreams;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKCAMERA_NKCAMERASYSTEM_H__
