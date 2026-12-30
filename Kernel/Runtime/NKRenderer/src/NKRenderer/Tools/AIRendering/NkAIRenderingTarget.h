/**
 * @file NkAIRenderingTarget.h
 * @brief La cible de rendu des traitements par IA (agrandissement, segmentation, débruitage neuronal...).
 * @details NKRenderer v4.0  (Tools/AIRendering/)
 *
 *          Cible de rendu pour pipelines d'inférence IA (upscaling, super-resolution,
 *          segmentation sémantique, débruitage neural, etc.).
 *
 *          Fonctionnalités :
 *            • Readback GPU → CPU asynchrone (non-bloquant, ring buffer N frames)
 *            • Conversion de format GPU → format CPU pour inférence (fp16, fp32, uint8)
 *            • Callback à la réception des données (frame latency configurable)
 *            • Plusieurs canaux (couleur, profondeur, normal, segmentation, custom)
 *            • Mode synchrone pour tests / offline rendering
 *
 *          Usage :
 *            NkAIRenderingTarget* t = sys.Create({
 *                .width=1920, .height=1080,
 *                .channels=NkAIChannel::NK_AIChannel_Color | NkAIChannel::NK_AIChannel_Depth,
 *                .format=NkAIDataFormat::NK_AIDataFormat_FP32,
 *                .ringSize=3,
 *                .callback=[](const NkAIFrame& f){ runInference(f); }
 *            });
 *            // par frame
 *            t->Capture(cmd, colorTex, depthTex);
 *            sys.FlushReadbacks();   // déclenchement des callbacks prêts
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKAIRENDERINGTARGET_H__
#define __NKENTSEU_NKRENDERER_NKAIRENDERINGTARGET_H__
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRHI/Core/NkIDevice.h"
#include "NKRHI/Commands/NkICommandBuffer.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Functional/NkFunction.h"

namespace nkentseu {
	namespace renderer {

		// =========================================================================
		// Canaux de données capturés
		// =========================================================================
		/// @brief Les canaux exportés pour l'apprentissage.
		enum class NkAIChannel : uint32 {
			NK_AIChannel_None = 0, ///< Aucun canal.
			NK_AIChannel_Color = 1 << 0,	   ///< RGBA rendu
			NK_AIChannel_Depth = 1 << 1,	   ///< profondeur linéarisée
			NK_AIChannel_Normal = 1 << 2,	   ///< normales world-space
			NK_AIChannel_Albedo = 1 << 3,	   ///< albedo G-buffer
			NK_AIChannel_Motion = 1 << 4,	   ///< motion vectors
			NK_AIChannel_Instance_ID = 1 << 5, ///< ID instance (segmentation)
			NK_AIChannel_Custom = 1 << 6,	   ///< texture user-définie
		};

		/// @brief Réunit des canaux.
		/// @param a Premier.
		/// @param b Second.
		/// @return La réunion.
		inline NkAIChannel operator|(NkAIChannel a, NkAIChannel b) {
			return (NkAIChannel)((uint32)a | (uint32)b);
		}

		/// @brief Dit si un masque contient un canal.
		/// @param mask Masque.
		/// @param flag Canal.
		/// @return Vrai s'il le contient.
		inline bool NkAIHas(NkAIChannel mask, NkAIChannel flag) {
			return ((uint32)mask & (uint32)flag) != 0;
		}

		// =========================================================================
		// Format des données CPU après readback
		// =========================================================================
		/// @brief Le format des données exportées.
		enum class NkAIDataFormat : uint8 {
			NK_AIDataFormat_Uint8 = 0, ///< [0,255] normalisé : inference légère
			NK_AIDataFormat_FP16 = 1,  ///< float16 : inférence GPU (ONNX, TensorRT)
			NK_AIDataFormat_FP32 = 2,  ///< float32 : précision maximale / OIDN
		};

		// =========================================================================
		// Frame de données prête pour l'inférence
		// =========================================================================
		/// @brief Une image exportée avec ses canaux.
		struct NkAIFrame {
				uint64 frameIndex = 0; ///< Numéro de l'image.
				uint32 width = 0; ///< Largeur.
				uint32 height = 0; ///< Hauteur.
				NkAIChannel channels = NkAIChannel::NK_AIChannel_None; ///< Canaux présents.
				NkAIDataFormat format = NkAIDataFormat::NK_AIDataFormat_FP32; ///< Format des données.
				float32 timestamp = 0.f; ///< Instant de capture.

				/// @brief Pointeurs vers les buffers CPU (durée de vie limitée au callback)
				const void *colorData = nullptr;
				const void *depthData = nullptr; ///< Profondeur, nul si absente.
				const void *normalData = nullptr; ///< Normales, nul si absentes.
				const void *albedoData = nullptr; ///< Albédo, nul si absent.
				const void *motionData = nullptr; ///< Mouvement, nul si absent.
				const void *instanceIdData = nullptr; ///< Identifiants d'instance, nul si absents.
				const void *customData = nullptr; ///< Canal libre, nul si absent.

				uint32 strideBytes = 0; ///< stride par ligne en bytes
		};

		// =========================================================================
		// Callback déclenché quand une frame est prête côté CPU
		// =========================================================================
		/// @brief Fonction appelée quand une image est prête.
		using NkAIFrameCallback = NkFunction<void(const NkAIFrame &)>;

		// =========================================================================
		// Descripteur de création
		// =========================================================================
		/// @brief La description d'une cible d'export.
		struct NkAITargetDesc {
				uint32 width = 1920; ///< Largeur.
				uint32 height = 1080; ///< Hauteur.
				NkAIChannel channels = NkAIChannel::NK_AIChannel_Color; ///< Canaux demandés.
				NkAIDataFormat format = NkAIDataFormat::NK_AIDataFormat_FP32; ///< Format demandé.
				uint32 ringSize = 3; ///< frames en vol simultanément
				bool sync = false;	 ///< bloquant (mode debug/offline)
				NkAIFrameCallback callback; ///< Fonction appelée pour chaque image.
				NkString name; ///< Nom de la cible.
				NkTexHandle customTex; ///< si NK_AIChannel_Custom
		};

		/**
		 * @brief une cible unique
		 */
		class NkAIRenderingTarget {
			public:
				/// @brief Construit une cible d'export.
				/// @param desc Description.
				explicit NkAIRenderingTarget(const NkAITargetDesc &desc);
				/// @brief Libère la cible.
				~NkAIRenderingTarget();

				// ── Capture (appelé chaque frame voulue) ─────────────────────────────
				/// @brief Demande la capture de l'image.
				/// @param cmd Liste de commandes.
				/// @param colorTex Couleur.
				/// @param depthTex Profondeur.
				/// @param normalTex Normales.
				/// @param albedoTex Albédo.
				/// @param motionTex Mouvement.
				/// @param instanceTex Identifiants d'instance.
				void Capture(NkICommandBuffer *cmd, NkTexHandle colorTex, NkTexHandle depthTex = NkTexHandle::Null(),
							 NkTexHandle normalTex = NkTexHandle::Null(), NkTexHandle albedoTex = NkTexHandle::Null(),
							 NkTexHandle motionTex = NkTexHandle::Null(),
							 NkTexHandle instanceTex = NkTexHandle::Null());

				/// @brief Flush les readbacks prêts et déclenche les callbacks
				void Flush();

				/// @brief Attendre que tous les readbacks soient terminés (sync)
				void WaitAll();

				// ── Config dynamique ──────────────────────────────────────────────────
				/// @brief Change la fonction appelée.
				/// @param cb La fonction.
				void SetCallback(NkAIFrameCallback cb);
				/// @brief Active ou coupe la cible.
				/// @param e Vrai pour l'activer.
				void Enable(bool e);

				/// @brief Dit si la cible est active.
				/// @return Vrai si oui.
				bool IsEnabled() const {
					return mEnabled;
				}

				// ── Accès ─────────────────────────────────────────────────────────────
				/// @brief La description de la cible.
				/// @return La description.
				const NkAITargetDesc &GetDesc() const {
					return mDesc;
				}

				/// @brief Le nombre d'images capturées.
				/// @return Le compte.
				uint64 GetFrameCount() const {
					return mCaptureCount;
				}

			private:
				friend class NkAIRenderingSystem;

				NkAITargetDesc mDesc;
				bool mEnabled = true;
				uint64 mCaptureCount = 0;

				struct RingSlot {
						NkBufferHandle stagingBuf; // buffer readback CPU-visible
						uint64 frameIdx = 0;
						bool pending = false;
						float32 timestamp = 0.f;
						// mapped pointers par canal
						void *ptrs[7] = {};
				};

				NkVector<RingSlot> mRing;
				uint32 mWriteSlot = 0;
				uint32 mReadSlot = 0;

				void IssueCopy(NkICommandBuffer *cmd, NkTexHandle src, RingSlot &slot, uint32 chanIdx);
				void TriggerCallback(const RingSlot &slot);
		};

		/**
		 * @brief gestionnaire de toutes les cibles IA
		 */
		class NkAIRenderingSystem {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkAIRenderingSystem() = default;
				/// @brief Détruit les cibles.
				~NkAIRenderingSystem();

				/// @brief Initialise le système d'export.
				/// @param device Périphérique.
				/// @return Faux en cas d'échec.
				bool Init(NkIDevice *device);
				/// @brief Libère le système.
				void Shutdown();

				// ── Gestion des cibles ────────────────────────────────────────────────
				/// @brief Crée une cible.
				/// @param desc Description.
				/// @return La cible, ou nul.
				NkAIRenderingTarget *Create(const NkAITargetDesc &desc);
				/// @brief Détruit une cible et remet le pointeur à nul.
				/// @param target La cible.
				void Destroy(NkAIRenderingTarget *&target);

				// ── Flush global (appeler en fin de frame, après Submit) ───────────────
				/// @brief Traite les relectures terminées.
				void FlushReadbacks();

				// ── Capacités ─────────────────────────────────────────────────────────
				/// @brief Dit si la relecture asynchrone est possible.
				/// @return Vrai si oui.
				bool IsAsyncReadbackSupported() const {
					return mAsyncSupported;
				}

				/// @brief Le nombre de cibles.
				/// @return Le compte.
				uint32 GetTargetCount() const {
					return (uint32)mTargets.Size();
				}

			private:
				NkIDevice *mDevice = nullptr;
				bool mAsyncSupported = false;
				bool mReady = false;
				NkVector<NkAIRenderingTarget *> mTargets;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKAIRENDERINGTARGET_H__
