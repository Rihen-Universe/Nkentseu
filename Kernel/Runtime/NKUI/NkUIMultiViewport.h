/**
 * @file NkUIMultiViewport.h
 * @brief Système multi-viewport pour NkUI : fenêtres OS natives ou overlays flottants.
 *
 *        COMPORTEMENT :
 *
 *          Mode ACTIVÉ (enableMultiViewport = true) :
 *            Quand une NkUIWindowState dockée sort du viewport principal (pos hors des
 *            bounds [0, viewW] x [0, viewH]), elle devient un "viewport secondaire" :
 *            - Une vraie fenêtre OS (NkWindow) est créée
 *            - Elle a son propre NkUINKRHIBackend (swapchain dédié)
 *            - Elle reçoit ses propres événements et les injecte dans NkUIInputState
 *            - La fenêtre flottante NkUI est rendue dans ce viewport secondaire
 *
 *          Mode DÉSACTIVÉ (enableMultiViewport = false) :
 *            Comportement standard : les fenêtres flottantes restent des overlays
 *            dans le viewport principal, même hors des bounds visuels.
 *
 *        USAGE :
 *
 *          // Initialisation
 *          NkUIMultiViewportManager mvp;
 *          mvp.Init(device, swapchainRenderPass, api, &mainWindow, ctx.viewW, ctx.viewH);
 *          mvp.SetEnabled(true); // activer/désactiver à chaud
 *
 *          // Boucle principale (avant BeginFrame UI)
 *          mvp.BeginFrame(ctx, wm, dt, ctx.viewW, ctx.viewH);
 *
 *          // Rendu (après ctx.EndFrame())
 *          mvp.Submit(ctx, wm); // rend dans chaque fenêtre OS secondaire
 *
 *          // Nettoyage
 *          mvp.Destroy();
 *
 *        CONTRAINTES :
 *          - NkWindow::Create() doit être capable de créer plusieurs fenêtres
 *            (NkAppData::enableMultiWindow = true dans NkInitialize)
 *          - Chaque viewport secondaire a son propre contexte GPU (device partagé)
 *          - Max 16 viewports secondaires simultanés
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKUI_NKUIMULTIVIEWPORT_H__
#define __NKENTSEU_NKUI_NKUIMULTIVIEWPORT_H__

#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKWindow/Core/NkEvent.h"
#include "NKUI/NKUI.h"
#include "NkUINKRHIBackend.h"
#include <memory>

namespace nkentseu {
	namespace nkui {

		// ─────────────────────────────────────────────────────────────────────
		//  NkUIViewportState : un viewport secondaire (fenêtre OS + backend)
		// ─────────────────────────────────────────────────────────────────────

		/**
		 * @struct NkUIViewportState
		 * @brief Un viewport secondaire : une fenêtre du système, son moteur de rendu, la fenêtre NKUI qu'elle montre,
		 *        son tampon de commandes, sa taille, vivante ou non, et ses entrées locales.
		 */
		struct NkUIViewportState {
				/// @brief Fenêtre OS native
				NkWindow osWindow;

				/// @brief Backend GPU dédié à cette fenêtre
				NkUINKRHIBackend backend;

				/// @brief ID de la NkUIWindowState associée (dans le NkUIWindowManager)
				NkUIID windowId = NKUI_ID_NONE;

				/// @brief Commande buffer pour le rendu dans cette fenêtre
				NkICommandBuffer *cmd = nullptr;

				/// @brief Taille courante (mise à jour sur resize)
				uint32 width = 0;
				uint32 height = 0; ///< hauteur courante en pixels

				/// @brief Vrai quand la fenêtre est valide et ouverte
				bool alive = false;

				/// @brief Input isolé pour cette fenêtre (souris relative à la fenêtre OS)
				NkUIInputState localInput;
		};

		// ─────────────────────────────────────────────────────────────────────
		//  NkUIMultiViewportManager
		// ─────────────────────────────────────────────────────────────────────

		/**
		 * @class NkUIMultiViewportManager
		 * @brief Sort les fenêtres NKUI qui quittent le viewport principal dans de vraies fenêtres du système (16 au
		 *        plus). Non compilé : ce fichier est hors de src/ et inclut NkUINKRHIBackend.h, qui n'existe plus.
		 */
		class NkUIMultiViewportManager {
			public:
				static constexpr int32 MAX_VIEWPORTS = 16; ///< nombre maximal de fenêtres secondaires

				// ── Initialisation ────────────────────────────────────────────────
				/**
				 * @fn Init
				 * @brief Prépare le gestionnaire ; aucun viewport secondaire n'est créé ici.
				 * @param device            Device GPU partagé (une chaîne d'échange par fenêtre y est créée).
				 * @param mainRenderPass    Passe de rendu de la chaîne d'échange principale (modèle des secondaires).
				 * @param api               API graphique courante.
				 * @param mainWindow        Fenêtre principale (pour hériter de son contexte).
				 * @param mainViewW         Largeur du viewport principal, en pixels.
				 * @param mainViewH         Hauteur du viewport principal, en pixels.
				 * @return Vrai si device et mainWindow sont non nuls.
				 */
				bool Init(NkIDevice *device, NkRenderPassHandle mainRenderPass, NkGraphicsApi api, NkWindow *mainWindow,
						  int32 mainViewW, int32 mainViewH) noexcept;

				/**
				 * @fn Destroy
				 * @brief Détruit tous les viewports secondaires.
				 */
				void Destroy() noexcept;

				// ── Activation ────────────────────────────────────────────────────
				/**
				 * @fn SetEnabled
				 * @brief Active ou coupe les viewports secondaires, à chaud.
				 * @param enabled Vrai pour les activer.
				 */
				void SetEnabled(bool enabled) noexcept {
					mEnabled = enabled;
				}

				/**
				 * @fn IsEnabled
				 * @brief Dit si les viewports secondaires sont actifs.
				 * @return Vrai s'ils sont actifs.
				 */
				bool IsEnabled() const noexcept {
					return mEnabled;
				}

				// ── Par frame ─────────────────────────────────────────────────────
				/**
				 * @fn BeginFrame
				 * @brief BeginFrame :
				 *   - Détecte les fenêtres NkUI qui sortent du viewport principal
				 *   - Crée des fenêtres OS si nécessaire
				 *   - Détruit les viewports secondaires dont la fenêtre NkUI est fermée
				 *   - Pump les événements OS des fenêtres secondaires → localInput
				 *   - Met à jour mainViewW/H si la fenêtre principale a été redimensionnée
				 * @param ctx Le contexte de l'image.
				 * @param wm Le gestionnaire des fenêtres NKUI.
				 * @param dt Durée de l'image en secondes.
				 * @param mainViewW Largeur du viewport principal, en pixels.
				 * @param mainViewH Hauteur du viewport principal, en pixels.
				 */
				void BeginFrame(NkUIContext &ctx, NkUIWindowManager &wm, float32 dt, int32 mainViewW,
								int32 mainViewH) noexcept;

				/**
				 * @fn Submit
				 * @brief Submit :
				 *   - Pour chaque viewport secondaire vivant, rend le contenu
				 *     de la NkUIWindowState associée dans sa fenêtre OS
				 *   - Appelle BeginFrame GPU → draw → Present
				 * @param ctx Le contexte de l'image.
				 * @param wm Le gestionnaire des fenêtres NKUI.
				 */
				void Submit(NkUIContext &ctx, NkUIWindowManager &wm) noexcept;

				// ── Requêtes ──────────────────────────────────────────────────────

				/**
				 * @fn IsSecondaryViewport
				 * @brief Retourne true si windowId est géré par un viewport secondaire.
				 * Dans ce cas, ne pas l'inclure dans le rendu principal.
				 * @param windowId Identifiant de la fenêtre NKUI.
				 * @return Vrai si un viewport secondaire la montre.
				 */
				bool IsSecondaryViewport(NkUIID windowId) const noexcept;

				/**
				 * @fn GetLocalInput
				 * @brief Retourne l'input local du viewport secondaire associé à windowId.
				 * Utilisé pour injecter les events souris relatifs à la fenêtre OS.
				 * Retourne nullptr si windowId n'est pas un viewport secondaire.
				 * @param windowId Identifiant de la fenêtre NKUI.
				 * @return Les entrées de sa fenêtre du système, ou nullptr.
				 */
				const NkUIInputState *GetLocalInput(NkUIID windowId) const noexcept;

				/**
				 * @fn GetViewportCount
				 * @brief Nombre de viewports secondaires.
				 * @return Le nombre de viewports secondaires vivants.
				 */
				int32 GetViewportCount() const noexcept {
					return mCount;
				}

			private:
				NkIDevice *mDevice = nullptr;
				NkGraphicsApi mApi = NkGraphicsApi::NK_GraphicsApi_OpenGL;
				NkWindow *mMainWindow = nullptr;
				bool mEnabled = false;
				int32 mMainViewW = 0;
				int32 mMainViewH = 0;

				// Pool de viewports (max MAX_VIEWPORTS)
				NkUIViewportState mViewports[MAX_VIEWPORTS] = {};
				int32 mCount = 0;

				// ── Helpers ───────────────────────────────────────────────────────

				// Crée un viewport secondaire pour une NkUIWindowState flottante
				bool CreateViewport(NkUIID windowId, NkUIWindowManager &wm) noexcept;

				// Détruit un viewport secondaire (index dans mViewports)
				void DestroyViewport(int32 idx) noexcept;

				// Trouve le viewport par windowId (-1 si non trouvé)
				int32 FindViewport(NkUIID windowId) const noexcept;

				// Teste si une fenêtre NkUI est hors du viewport principal
				bool IsOutsideMainViewport(const NkUIWindowState &ws) const noexcept;

				// Synchronise pos/size NkUIWindowState ↔ fenêtre OS
				void SyncWindowToOS(NkUIViewportState &vp, NkUIWindowState &ws) noexcept;
				void SyncOSToWindow(NkUIViewportState &vp, NkUIWindowState &ws) noexcept;
		};

	} // namespace nkui
} // namespace nkentseu

#endif // __NKENTSEU_NKUI_NKUIMULTIVIEWPORT_H__
