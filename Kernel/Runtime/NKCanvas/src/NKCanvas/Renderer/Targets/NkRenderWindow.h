/**
 * @file NkRenderWindow.h
 * @brief La cible de rendu d'une fenêtre (NkWindow).
 * @details NkRenderTarget concret : rendu dans une NkWindow
 *
 *          Equivalent de sf::RenderWindow. Wrappe :
 *            - une NkWindow& (la fenetre cible)
 *            - un NkIGraphicsContext* cree via NkContextFactory (le contexte GPU lie a
 *              la fenetre, choisit l'API : OpenGL / Vulkan / DX11 / DX12 / Software)
 *            - un NkIRenderer2D* cree via NkRenderer2DFactory (le moteur de rendu 2D
 *              du backend correspondant)
 *
 *          LIFECYCLE
 *            Constructor : cree contexte + renderer. Detruits en sequence inverse au
 *            destructor (renderer d'abord, puis contexte). Auto-resize : le swapchain
 *            doit etre recree quand la fenetre change de taille (callee externe via
 *            NkWindowResizeEvent / NkWindowDpiEvent : voir aussi project_session_20260529_d_harmony).
 *
 *          CHOIX D'API
 *            Par defaut, on prend le NkGraphicsApi de NkContextDesc fourni. Si tu veux
 *            un fallback automatique (essaie Vulkan puis OpenGL puis Software), utilise
 *            NkContextFactory::CreateWithFallback (ctor surcharge a venir).
 *
 *          USAGE
 *            NkContextDesc desc;
 *            desc.api = NkGraphicsApi::NK_OPENGL;
 *            NkRenderWindow target(window, desc);
 *            while (open) {
 *                target.Clear({30, 30, 30, 255});
 *                target.Draw(sprite);
 *                target.Display();
 *            }
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKRENDERWINDOW_H__
#define __NKENTSEU_NKCANVAS_NKRENDERWINDOW_H__

#include "NKCanvas/Renderer/Targets/NkRenderTarget.h"
#include "NKCanvas/Renderer/Core/NkRenderer2D.h" // facade en valeur
#include "NKCanvas/Core/NkContextDesc.h"
#include "NKMemory/NkUniquePtr.h"

namespace nkentseu {

	class NkWindow;
	class NkIGraphicsContext;
	class NkImage; // capture mémoire (readback backbuffer → pixels), défini dans NKImage

	namespace renderer {

		class NkIRenderer2D;

		/**
		 * @class NkRenderWindow
		 * @brief La cible de rendu d'une fenêtre : elle crée le contexte graphique (NkContextFactory) et le moteur 2D
		 *        (NkRenderer2DFactory) de la NkWindow donnée, ouvre et ferme la trame autour de Clear et Display, suit
		 *        le redimensionnement, le changement de DPI et la perte de surface, et sait capturer l'image présentée.
		 *        Le moteur est détruit avant le contexte.
		 * @ingroup CanvasModule
		 */
		class NkRenderWindow : public NkRenderTarget {
			public:
				/**
				 * @brief Cree contexte + renderer pour la NkWindow donnee, avec la
				 * configuration NkContextDesc (API graphique, swap interval, …).
				 * CHEMIN NORMAL : NKCanvas possede et detruit le contexte.
				 * @param window La fenêtre dont la surface reçoit le rendu.
				 * @param desc La description du contexte à créer (API et réglages).
				 */
				NkRenderWindow(NkWindow &window, const NkContextDesc &desc) noexcept;

				/**
				 * @brief Variante AVANCEE : l'utilisateur fournit lui-meme le
				 * NkIGraphicsContext (deja Initialize()). NKCanvas cree juste le
				 * Renderer2D par-dessus et NE POSSEDE PAS le contexte (l'appelant
				 * reste responsable de son Shutdown()/destruction, APRES celle du
				 * NkRenderWindow). Utile quand l'app veut piloter elle-meme la
				 * creation du contexte (partage multi-target, backend custom, etc.).
				 * @param window La fenêtre dont la surface reçoit le rendu.
				 * @param externalContext Le contexte déjà initialisé, non possédé.
				 */
				NkRenderWindow(NkWindow &window, NkIGraphicsContext *externalContext) noexcept;

				/**
				 * @brief Detruit renderer puis contexte dans l'ordre (le
				 * contexte uniquement s'il est possede : cf. ctor a contexte fourni).
				 */
				~NkRenderWindow() noexcept override;

				/// @brief Copie interdite.
				NkRenderWindow(const NkRenderWindow &) = delete;
				/// @brief Affectation interdite.
				NkRenderWindow &operator=(const NkRenderWindow &) = delete;

				// ── Validite ───────────────────────────────────────────────────
				/**
				 * @fn IsValid
				 * @brief Retourne true si le contexte + renderer ont ete cree avec succes.
				 * @return Vrai si le contexte existe et si le moteur 2D est créé et valide.
				 */
				bool IsValid() const noexcept;

				// ── NkRenderTarget : implementations virtuelles ────────────────

				/// @brief Efface la cible avec une couleur.
				void Clear(const NkColor2D &color = NkColor2D::Black) override;
				/// @brief Présente l'image à l'écran.
				void Display() override;

				/// @brief Choisit la vue courante.
				void SetView(const NkView2D &view) override;
				/// @brief Rend la vue courante.
				NkView2D GetView() const override;
				/// @brief Rend la vue par défaut de la cible.
				NkView2D GetDefaultView() const override;
				/// @brief Remet la vue par défaut.
				void ResetView() override;
				/// @brief Dit si une vue autre que celle par défaut est posée.
				bool IsViewCustom() const override;

				/// @brief Choisit la zone de la cible où l'on dessine.
				void SetViewport(NkRect2i viewport) override;
				/// @brief Rend la zone de la cible où l'on dessine.
				NkRect2i GetViewport() const override;

				/// @brief Choisit la façon d'adapter le dessin quand la cible change de taille.
				void SetResizePolicy(NkResizePolicy policy, NkVec2f designSize = NkVec2f{0.f, 0.f}) override;
				/// @brief Rend la façon d'adapter le dessin au changement de taille.
				NkResizePolicy GetResizePolicy() const override;
				/// @brief Rend la taille de conception.
				NkVec2f GetDesignSize() const override;

				/// @brief Rend la taille.
				math::NkVec2u GetSize() const override;

				// ── Re-expose les surcharges Draw du parent NkRenderTarget ─────
				// (name-hiding C++ : declarer un override de Draw(raw vertices)
				// cache les autres signatures heritees ; `using` les ramene).
				using NkRenderTarget::Draw;

				/// @brief Dessine l'objet sur la cible.
				void Draw(const NkVertex *vertices, uint32 count, NkPrimitiveType primitive,
						  const NkRenderStates &states = NkRenderStates::Default()) override;

				/// @brief Convertit un pixel de la fenêtre en point du monde.
				NkVec2f MapPixelToCoords(NkVec2i pixel) const override;
				/// @brief Convertit un point du monde en pixel de la fenêtre.
				NkVec2i MapCoordsToPixel(NkVec2f point) const override;

				/// @brief Rend le moteur de rendu 2D.
				NkIRenderer2D *GetRenderer() noexcept override {
					return mRenderer.Get();
				}

				/// @brief Rend le moteur de rendu 2D en lecture.
				const NkIRenderer2D *GetRenderer() const noexcept override {
					return mRenderer.Get();
				}

				/// @brief Rend le moteur de rendu 2D concret.
				NkRenderer2D &GetRenderer2D() noexcept override {
					return mFacade;
				}

				/// @brief Rend le moteur de rendu 2D concret en lecture.
				const NkRenderer2D &GetRenderer2D() const noexcept override {
					return mFacade;
				}

				/**
				 * @brief Capture le backbuffer presente vers `path` (format selon extension
				 * via NkImage) : CaptureToImage puis NkImage::Save, donc les memes dorsaux.
				 * A appeler apres Display(). Cf. NkRenderWindowCapture.cpp.
				 * @param path Le chemin du fichier image à écrire (non vide).
				 * @return Vrai si l'image est lue puis enregistrée.
				 */
				bool Capture(const char *path) const override;

				/**
				 * @fn PrepareCapture
				 * @brief A appeler AVANT l'image a capturer (au moins une image avant) : les
				 * dorsaux qui ne gardent pas l'image presentee s'y preparent (OpenGL, Metal,
				 * Direct3D 12 et Vulkan gardent une copie de chaque image presentee a partir
				 * de la). Sans effet en Direct3D 11 et en logiciel. NkCanvasApp --capture et
				 * NK_CAPTURE_IMAGE l'appellent.
				 * (21/12/2026) `garder` faux : on cesse de garder les images (la copie coute a chaque image).
				 * @param keep Vrai pour garder les images présentées à partir de maintenant, faux pour cesser (la
				 *               copie coûte à chaque image).
				 */
				void PrepareCapture(bool keep = true);

				/**
				 * @fn CaptureToImage
				 * @brief Capture le backbuffer présenté DANS `out` (RGBA32, en mémoire) au lieu d'un fichier,
				 * pour enregistrer une vidéo du rendu (cf. NKMedia NkVideoRecorder). Direct3D 11, Direct3D 12, Metal,
				 * logiciel, OpenGL (ES, WebGL) et Vulkan.
				 * @param out Le tampon où écrire l'image capturée, en RGBA.
				 * @return Vrai si l'image est lue ; faux sans contexte, pour une API sans relecture, ou si la relecture
				 *         échoue.
				 */
				bool CaptureToImage(NkImage &out) const;

				// ── Acces avance ───────────────────────────────────────────────
				/**
				 * @fn GetContext
				 * @brief Le contexte graphique de la fenêtre.
				 * @return Le contexte, ou nullptr si sa création a échoué.
				 */
				NkIGraphicsContext *GetContext() noexcept {
					return mContext;
				}

				/**
				 * @fn GetContext
				 * @brief Le contexte graphique de la fenêtre (lecture seule).
				 * @return Le contexte, ou nullptr si sa création a échoué.
				 */
				const NkIGraphicsContext *GetContext() const noexcept {
					return mContext;
				}

				/**
				 * @fn GetWindow
				 * @brief La fenêtre cible.
				 * @return La NkWindow donnée au constructeur ; elle n'appartient pas à la cible.
				 */
				NkWindow &GetWindow() noexcept {
					return *mWindow;
				}

				/**
				 * @fn GetWindow
				 * @brief La fenêtre cible (lecture seule).
				 * @return La NkWindow donnée au constructeur.
				 */
				const NkWindow &GetWindow() const noexcept {
					return *mWindow;
				}

				// ── Swapchain recreation (a appeler par l'app sur events) ──────
				//
				// L'app doit ecouter NkWindowResizeEvent ET NkWindowDpiEvent et
				// appeler OnResize() avec les nouvelles dimensions physiques.
				// Le NkIGraphicsContext recree alors la swapchain en interne
				// (chaque backend : Vulkan vkDeviceWaitIdle + destroy/create
				// swapchain ; OpenGL viewport ; DX11/12 ResizeBuffers ; Metal
				// CAMetalLayer.drawableSize). Voir doctrine DPI dans la memoire
				// session 20260529 : NkWindowDpiEvent et NkWindowResizeEvent
				// doivent appeler la meme routine.

				/**
				 * @fn OnResize
				 * @brief A appeler depuis le handler NkWindowResizeEvent.
				 * width/height en pixels PHYSIQUES (post-DPI).
				 * @param width Nouvelle largeur, en pixels physiques.
				 * @param height Nouvelle hauteur, en pixels physiques.
				 * @return Le résultat du redimensionnement du contexte (et, sous Wayland, de la recréation de la
				 *         surface) ; faux sans contexte. Une trame ouverte est d'abord fermée ; le moteur 2D suit la
				 *         nouvelle taille si elle n'est pas nulle.
				 */
				bool OnResize(uint32 width, uint32 height) noexcept;

				/**
				 * @fn OnDpiChange
				 * @brief A appeler depuis le handler NkWindowDpiEvent. Recalcule la
				 * taille physique courante via NkWindow::GetSize() et delegue
				 * a OnResize. (Le NkWindow a deja absorbe le DPI change a ce
				 * stade : sa GetSize() retourne la nouvelle taille pixel.)
				 * @return Le résultat de OnResize avec la taille physique actuelle de la fenêtre ; faux sans fenêtre.
				 */
				bool OnDpiChange() noexcept;

				/**
				 * @fn RecreateSurface
				 * @brief À appeler au retour d'arrière-plan (Android : NkWindowShownEvent).
				 * Recrée la surface de présentation depuis le native window courant
				 * (sinon écran noir après un passage en arrière-plan).
				 * @return Vrai si le contexte a recréé sa surface ; faux sans contexte ou sans fenêtre. Une trame
				 *         ouverte est d'abord fermée.
				 */
				bool RecreateSurface() noexcept;

			private:
				NkWindow *mWindow{nullptr};
				NkIGraphicsContext *mContext{nullptr};
				memory::NkUniquePtr<NkIRenderer2D> mRenderer;
				NkRenderer2D mFacade;	 ///< facade user-facing (rebind apres init)
				bool mFrameOpen{false};	 ///< true entre Begin() et End() interne
				bool mOwnsContext{true}; ///< false si contexte fourni par l'utilisateur
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKRENDERWINDOW_H__
