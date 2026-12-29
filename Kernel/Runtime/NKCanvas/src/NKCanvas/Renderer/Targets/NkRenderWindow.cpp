// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkRenderWindow.cpp — Implementation NkRenderTarget pour une NkWindow.
//
// Cree NkIGraphicsContext + NkIRenderer2D via les factories existantes et
// delegue les operations virtuelles au renderer interne. Le submit raw
// vertices (Draw(NkVertex*, count, primitive, states)) applique le transform
// states.transform cote CPU avant DrawVertices car NkIRenderer2D ne dispose
// pas encore d'uniform `uModel` (a ajouter dans une passe ulterieure).
//
// SUPPORT PRIMITIVES (premiere passe)
//   - NK_PrimitiveType_Triangles         : pris en charge (identity indices).
//   - NK_PrimitiveType_Lines / NK_PrimitiveType_Points : delegues a DrawLine / DrawPoint en boucle.
//   - NK_PrimitiveType_Triangle_Strip / NK_PrimitiveType_Triangle_Fan / NK_PrimitiveType_Line_Strip : TODO — l'appel
//     est ignore et un warning est emis (a implementer si refonte Pong en a
//     besoin, sinon dans A.6 quand on aura NkRenderer2D facade).
// =============================================================================

#include "NKCanvas/Renderer/Targets/NkRenderWindow.h"
#include "NKCanvas/Renderer/Core/NkIRenderer2D.h"
#include "NKCanvas/Renderer/Core/NkRenderer2DFactory.h"
#include "NKCanvas/Core/NkIGraphicsContext.h"
#include "NKCanvas/Factory/NkContextFactory.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKMemory/NkAllocator.h"
#include <cstdio>
#include <cstdlib>

namespace nkentseu {
	namespace renderer {

		// -------------------------------------------------------------------------
		// Helpers : conversion NkVertex (struct interne) ↔ float (x,y) avec
		// application d'un NkTransform. Place en TU-local pour eviter d'exposer.
		// -------------------------------------------------------------------------
		namespace {
			inline NkVertex TransformVertex(const NkVertex &v, const NkTransform &t) noexcept {
				NkVertex out = v;
				const NkVec2f p = t.TransformPoint({v.x, v.y});
				out.x = p.x;
				out.y = p.y;
				return out;
			}

			// Buffer temporaire : stack si petit, heap sinon. Libere a la destruction.
			struct ScratchVertices {
					NkVertex stack[256];
					NkVertex *heap{nullptr};
					uint32 count{0};

					NkVertex *Acquire(uint32 n) {
						count = n;
						if (n <= 256)
							return stack;
						heap = static_cast<NkVertex *>(nkentseu::memory::NkAlloc(sizeof(NkVertex) * n));
						return heap;
					}

					~ScratchVertices() {
						if (heap)
							nkentseu::memory::NkFree(heap);
					}
			};

			struct ScratchIndices {
					uint32 stack[256];
					uint32 *heap{nullptr};

					uint32 *Acquire(uint32 n) {
						if (n <= 256)
							return stack;
						heap = static_cast<uint32 *>(nkentseu::memory::NkAlloc(sizeof(uint32) * n));
						return heap;
					}

					~ScratchIndices() {
						if (heap)
							nkentseu::memory::NkFree(heap);
					}
			};
		} // namespace

		// =========================================================================
		// Ctor / Dtor
		// =========================================================================

		NkRenderWindow::NkRenderWindow(NkWindow &window, const NkContextDesc &desc) noexcept : mWindow(&window) {
			mContext = NkContextFactory::Create(window, desc);
			if (!mContext) {
				// Echec creation contexte — IsValid() retournera false, l'appelant
				// doit verifier. (NkLogger pris en charge dans une iteration ulterieure
				// avec un logger global ; pour l'instant on reste minimal.)
				return;
			}
			mRenderer = NkRenderer2DFactory::CreateUnique(mContext);
			if (!mRenderer)
				return;
			// NB : NE PAS appeler mRenderer->Initialize(mContext) ici !
			// NkRenderer2DFactory::Create l'a deja fait (cf. NkRenderer2DFactory.cpp:83).
			// Double-init -> NkOpenGLRenderer2D::Initialize log "Already initialized"
			// ERR et corrompt l'etat (rectangles creux observes en runtime).

			// Wire la facade user-facing sur le backend + ce target.
			mFacade.Bind(mRenderer.Get(), this);
		}

		// Variante a contexte fourni par l'utilisateur : on ne cree PAS le contexte,
		// on cree juste le Renderer2D par-dessus. mOwnsContext=false => le destructeur
		// ne detruira PAS le contexte (l'appelant en reste proprietaire).
		NkRenderWindow::NkRenderWindow(NkWindow &window, NkIGraphicsContext *externalContext) noexcept
			: mWindow(&window) {
			mOwnsContext = false;
			mContext = externalContext;
			if (!mContext)
				return; // IsValid() == false
			mRenderer = NkRenderer2DFactory::CreateUnique(mContext);
			if (!mRenderer)
				return;
			mFacade.Bind(mRenderer.Get(), this);
		}

		NkRenderWindow::~NkRenderWindow() noexcept {
			// Renderer detruit en premier (via NkUniquePtr) — puis contexte.
			if (mRenderer) {
				mRenderer->Shutdown();
				mRenderer.Reset();
			}
			if (mContext) {
				// On ne detruit le contexte que si on le POSSEDE (ctor a contexte
				// fourni => mOwnsContext=false, l'appelant en reste responsable).
				// Liberation via NkContextFactory::Destroy (symetrique de Create) : le
				// contexte est alloue par NKMemory (alloc.New) -> JAMAIS `delete` global
				// (mismatch alloc/free -> heap corruption c0000374 au shutdown).
				if (mOwnsContext)
					NkContextFactory::Destroy(mContext);
				mContext = nullptr;
			}
		}

		bool NkRenderWindow::IsValid() const noexcept {
			return mContext != nullptr && mRenderer && mRenderer->IsValid();
		}

		// =========================================================================
		// Clear / Display
		// =========================================================================

		void NkRenderWindow::Clear(const NkColor2D &color) {
			if (!mRenderer)
				return;
			// Pousser la couleur de clear au contexte AVANT Begin() : sur Vulkan/
			// Software, BeginFrame() ouvre le render pass / clear le back-buffer avec
			// cette couleur (sinon ils utilisent un gris en dur -> fond incorrect).
			// No-op sur OpenGL/DX (ils clearent via le renderer->Clear ci-dessous).
			if (mContext) {
				mContext->SetClearColor(color.r / 255.f, color.g / 255.f, color.b / 255.f, color.a / 255.f);
			}
			// Begin() ouvre la frame si pas deja ouverte (idempotent par convention
			// du backend) ; Clear() est appelable en milieu de frame.
			if (!mFrameOpen) {
				mRenderer->Begin();
				mFrameOpen = true;
			}
			mRenderer->Clear(color);
		}

		void NkRenderWindow::Display() {
			if (mRenderer && mFrameOpen) {
				mRenderer->End();
				mFrameOpen = false;
			}
			if (mContext)
				mContext->Present();

			// ═══════════════════════════════════════════════════════════════════
			//  LA PORTE DE CAPTURE — `NK_CAPTURE_IMAGE=<n>:<chemin.png>`
			// ═══════════════════════════════════════════════════════════════════
			//  POURQUOI ICI : un correctif dans `NkGuiCanvasBackend` touche TOUT
			//  consommateur de NKCanvas -- le kit d'edition, et trois jeux livres
			//  (Gemcrush, Mou, Nkoung). Le negatif qui compte est donc qu'une
			//  application qui n'a RIEN demande rende une image IDENTIQUE AU BIT.
			//  Aucun de ces jeux n'a de drapeau de capture ; `NKGuiDemo` n'en a qu'un
			//  sur F12, c'est-a-dire une touche injectee -- interdit. `Display()` est
			//  la porte par laquelle TOUS passent : la capture s'y pose une fois, et
			//  pas une ligne d'application ne bouge.
			//
			//  ⚠️ ELLE NE SAIT LIRE QUE DX11, et elle le DIT. `Capture` rend `false`
			//     sur les autres dorsaux (« a venir »). Un echec muet donnerait
			//     « pas d'image » -- et « pas d'image contre pas d'image » est un
			//     negatif vert qui ne compare rien. Le refus est donc imprime, nomme.
			//
			//  ⚠️ ETEINTE PAR DEFAUT : sans la variable, une lecture d'environnement
			//     a la premiere image, puis un booleen. Rien d'autre.
			{
				static int32 sTarget = -2; // -2 = pas encore lu ; -1 = eteint
				static char sPath[512] = {0};
				static int32 sShown = 0;
				if (sTarget == -2) {
					sTarget = -1;
					if (const char *v = std::getenv("NK_CAPTURE_IMAGE")) {
						const int32 n = (int32)std::atoi(v);
						const char *d = v;
						while (*d && *d != ':')
							++d;
						if (n > 0 && *d == ':' && d[1]) {
							std::snprintf(sPath, sizeof(sPath), "%s", d + 1);
							sTarget = n;
							PrepareCapture(); // Metal : garder les images presentees
							// ⚠️ LA FENETRE SE DENONCE. Une fenetre ouverte pour une mesure porte
							//    la phrase, sans qu'aucune application ait a le prevoir : un jeu
							//    n'a pas de drapeau de titre, et Rodolf a deja pris une fenetre
							//    d'agent pour son application. Le titre est le seul endroit qu'on
							//    regarde.
							// ⚠️ CE QUE CA NE COUVRE PAS, dit plutot que suppose : `SetTitle` change
							//    le titre du SYSTEME (barre de taches, Alt+Tab, cadre natif). Une
							//    application qui dessine SA propre barre de titre sans cadre natif
							//    n'affichera pas forcement la phrase dans cette barre-la -- d'ou le
							//    cadre natif a demander au lancement quand l'application le permet.
							if (mWindow) {
								NkString title("*** SONDE DE MESURE - CETTE FENETRE N'EST PAS LE PRODUIT *** ");
								title += mWindow->GetTitle();
								mWindow->SetTitle(title);
							}
						} else {
							std::fprintf(stderr,
										 "[capture] REFUS : NK_CAPTURE_IMAGE mal forme"
										 " (attendu <n>:<chemin.png>) : \"%s\"\n",
										 v);
						}
					}
				}
				if (sTarget > 0 && ++sShown == sTarget) {
					const bool ok = Capture(sPath);
					if (ok)
						std::fprintf(stderr, "[capture] image %d ecrite : %s\n", (int)sTarget, sPath);
					else
						std::fprintf(stderr,
									 "[capture] REFUS : image %d NON ecrite (%s) -- "
									 "Capture ne sait lire que les dorsaux DX11, Metal et "
									 "logiciel : relancer avec l'un d'eux\n",
									 (int)sTarget, sPath);
					std::fflush(stderr);
				}
			}
		}

		// =========================================================================
		// View / Viewport / Size — delegues au renderer.
		// =========================================================================

		void NkRenderWindow::SetView(const NkView2D &view) {
			if (mRenderer)
				mRenderer->SetView(view);
		}

		NkView2D NkRenderWindow::GetView() const {
			return mRenderer ? mRenderer->GetView() : NkView2D{};
		}

		NkView2D NkRenderWindow::GetDefaultView() const {
			return mRenderer ? mRenderer->GetDefaultView() : NkView2D{};
		}

		void NkRenderWindow::ResetView() {
			if (mRenderer)
				mRenderer->ResetView();
		}

		bool NkRenderWindow::IsViewCustom() const {
			return mRenderer ? mRenderer->IsViewCustom() : false;
		}

		void NkRenderWindow::SetViewport(NkRect2i viewport) {
			if (mRenderer)
				mRenderer->SetViewport(viewport);
		}

		NkRect2i NkRenderWindow::GetViewport() const {
			return mRenderer ? mRenderer->GetViewport() : NkRect2i{};
		}

		// =========================================================================
		// Politique de redimensionnement — ce que devient l'image quand la fenetre
		// change de taille. Toute la logique vit dans NkBatchRenderer2D::OnResize.
		// =========================================================================
		void NkRenderWindow::SetResizePolicy(NkResizePolicy policy, NkVec2f designSize) {
			if (mRenderer)
				mRenderer->SetResizePolicy(policy, designSize);
		}

		NkResizePolicy NkRenderWindow::GetResizePolicy() const {
			return mRenderer ? mRenderer->GetResizePolicy() : NkResizePolicy::NK_ResizePolicy_Follow_Window;
		}

		NkVec2f NkRenderWindow::GetDesignSize() const {
			return mRenderer ? mRenderer->GetDesignSize() : NkVec2f{0.f, 0.f};
		}

		math::NkVec2u NkRenderWindow::GetSize() const {
			return mWindow ? mWindow->GetSize() : math::NkVec2u{0, 0};
		}

		// =========================================================================
		// Submit raw vertices : applique transform + blend + texture, dispatch
		// selon le primitive type.
		// =========================================================================

		void NkRenderWindow::Draw(const NkVertex *vertices, uint32 count, NkPrimitiveType primitive,
								  const NkRenderStates &states) {
			if (!mRenderer || !vertices || count == 0)
				return;
			if (!mFrameOpen) {
				mRenderer->Begin();
				mFrameOpen = true;
			}

			mRenderer->SetBlendMode(states.blendMode);

			// Applique le transform cote CPU (un uniform `uModel` cote backend
			// sera plus efficace ; a faire dans une passe ulterieure).
			ScratchVertices sv;
			NkVertex *tv = sv.Acquire(count);
			const bool needsTransform = !(states.transform == NkTransform::Identity());
			if (needsTransform) {
				for (uint32 i = 0; i < count; ++i)
					tv[i] = TransformVertex(vertices[i], states.transform);
			} else {
				for (uint32 i = 0; i < count; ++i)
					tv[i] = vertices[i];
			}

			switch (primitive) {
				case NkPrimitiveType::NK_PrimitiveType_Triangles: {
					// Identity indices : 0, 1, 2, …
					ScratchIndices si;
					uint32 *idx = si.Acquire(count);
					for (uint32 i = 0; i < count; ++i)
						idx[i] = i;
					mRenderer->DrawVertices(tv, count, idx, count, states.texture);
					break;
				}
				case NkPrimitiveType::NK_PrimitiveType_Points: {
					for (uint32 i = 0; i < count; ++i) {
						const NkVertex &v = tv[i];
						const NkColor2D c{v.r, v.g, v.b, v.a};
						mRenderer->DrawPoint({v.x, v.y}, c, 1.f);
					}
					break;
				}
				case NkPrimitiveType::NK_PrimitiveType_Lines: {
					// Paires consecutives : (v[0],v[1]), (v[2],v[3]), …
					const uint32 pairs = count / 2;
					for (uint32 i = 0; i < pairs; ++i) {
						const NkVertex &a = tv[2 * i + 0];
						const NkVertex &b = tv[2 * i + 1];
						const NkColor2D c{a.r, a.g, a.b, a.a}; // couleur du 1er vertex
						mRenderer->DrawLine({a.x, a.y}, {b.x, b.y}, c, 1.f);
					}
					break;
				}
				case NkPrimitiveType::NK_PrimitiveType_Line_Strip: {
					// Polyline continue : (v[0],v[1]), (v[1],v[2]), … (v[n-2],v[n-1]).
					// count vertices -> count-1 segments.
					for (uint32 i = 0; i + 1 < count; ++i) {
						const NkVertex &a = tv[i];
						const NkVertex &b = tv[i + 1];
						const NkColor2D c{a.r, a.g, a.b, a.a};
						mRenderer->DrawLine({a.x, a.y}, {b.x, b.y}, c, 1.f);
					}
					break;
				}
				case NkPrimitiveType::NK_PrimitiveType_Triangle_Strip: {
					// Triangle strip : (v[0],v[1],v[2]), (v[2],v[1],v[3]),
					// (v[2],v[3],v[4]), … Winding alterne pour orientation
					// coherente. count vertices -> count-2 triangles, soit
					// 3*(count-2) sommets pour le list TRIANGLES.
					if (count < 3)
						break;
					const uint32 triCount = count - 2;
					ScratchIndices si;
					ScratchVertices sv2;
					NkVertex *expanded = sv2.Acquire(triCount * 3);
					for (uint32 i = 0; i < triCount; ++i) {
						if (i % 2 == 0) {
							expanded[i * 3 + 0] = tv[i + 0];
							expanded[i * 3 + 1] = tv[i + 1];
							expanded[i * 3 + 2] = tv[i + 2];
						} else {
							// Swap pour conserver le winding.
							expanded[i * 3 + 0] = tv[i + 1];
							expanded[i * 3 + 1] = tv[i + 0];
							expanded[i * 3 + 2] = tv[i + 2];
						}
					}
					uint32 *idx = si.Acquire(triCount * 3);
					for (uint32 i = 0; i < triCount * 3; ++i)
						idx[i] = i;
					mRenderer->DrawVertices(expanded, triCount * 3, idx, triCount * 3, states.texture);
					break;
				}
				case NkPrimitiveType::NK_PrimitiveType_Triangle_Fan: {
					// Triangle fan : (v[0],v[1],v[2]), (v[0],v[2],v[3]), …
					// count vertices -> count-2 triangles depuis v[0] central.
					if (count < 3)
						break;
					const uint32 triCount = count - 2;
					ScratchIndices si;
					ScratchVertices sv2;
					NkVertex *expanded = sv2.Acquire(triCount * 3);
					for (uint32 i = 0; i < triCount; ++i) {
						expanded[i * 3 + 0] = tv[0];
						expanded[i * 3 + 1] = tv[i + 1];
						expanded[i * 3 + 2] = tv[i + 2];
					}
					uint32 *idx = si.Acquire(triCount * 3);
					for (uint32 i = 0; i < triCount * 3; ++i)
						idx[i] = i;
					mRenderer->DrawVertices(expanded, triCount * 3, idx, triCount * 3, states.texture);
					break;
				}
				default:
					// NkPrimitiveType inconnu — ignorer.
					break;
			}
		}

		// =========================================================================
		// Coord mapping — delegue.
		// =========================================================================

		NkVec2f NkRenderWindow::MapPixelToCoords(NkVec2i pixel) const {
			return mRenderer ? mRenderer->MapPixelToCoords(pixel) : NkVec2f{0.f, 0.f};
		}

		NkVec2i NkRenderWindow::MapCoordsToPixel(NkVec2f point) const {
			return mRenderer ? mRenderer->MapCoordsToPixel(point) : NkVec2i{0, 0};
		}

		// =========================================================================
		// Swapchain recreation (resize + DPI change).
		// Les 5 backends (OpenGL/Vulkan/DX11/DX12/Metal/Software) implementent
		// NkIGraphicsContext::OnResize en faisant la recreation appropriee :
		//   - Vulkan : vkDeviceWaitIdle + destroy/create VkSwapchainKHR
		//   - OpenGL : glViewport(0,0,w,h) + relink des buffers FBO si offscreen
		//   - DX11   : IDXGISwapChain::ResizeBuffers(w, h, …)
		//   - DX12   : IDXGISwapChain3::ResizeBuffers + recreate RTVs
		//   - Metal  : CAMetalLayer.drawableSize = (w, h)
		// =========================================================================

		bool NkRenderWindow::OnResize(uint32 width, uint32 height) noexcept {
			if (!mContext)
				return false;
			// Si une frame est en cours, on la termine avant la recreation
			// (sinon submit sur swapchain detruite -> UB sur Vulkan/DX12).
			if (mFrameOpen && mRenderer) {
				mRenderer->End();
				mFrameOpen = false;
			}
			bool ok = mContext->OnResize(width, height);

#if defined(NKENTSEU_WINDOWING_WAYLAND)
			// ── Wayland : RECREER la surface, pas seulement la redimensionner ──
			//
			// Sur les autres plateformes, redimensionner suffit. Pas ici :
			// eglSwapBuffers attache le tampon DEJA RENDU puis seulement
			// realloue (verifie a la trace : attach(vieux) -> commit ->
			// create_buffer(nouveau)). Apres une maximisation, le compositeur
			// recoit donc un tampon a l'ancienne taille alors qu'il en attend
			// une nouvelle, et il TUE la fenetre :
			//   xdg_wm_base error 4 « buffer (1440 x 900) does not match the
			//   configured maximized state (1920 x 1032) ».
			//
			// wl_egl_window_resize ne suffit pas : il ne vaut que pour la
			// PROCHAINE acquisition, et Mesa detient deja son tampon. Recreer
			// la surface EGL force la liberation de tous les tampons perimes —
			// c'est exactement ce que NKRHI fait deja sous Android quand la
			// fenetre native change (NkOpenGLDevice::RecreateSurface).
			//
			// Le mecanisme existait donc DEJA et gerait Wayland ; il n'etait
			// simplement jamais declenche par le redimensionnement.
			if (ok && mWindow && width > 0 && height > 0) {
				if (!mContext->RecreateSurface(*mWindow)) {
					// Non fatal : on garde l'ancienne surface plutot que de
					// perdre le rendu. La frame suivante retentera.
					ok = false;
				}
			}
#endif

			// Le renderer suit la nouvelle taille (sinon rendu CLIPPE a l'ancienne zone) :
			// sa vue PAR DEFAUT -> ecran, une vue CUSTOM reste intacte, viewport plein-cadre.
			// Toute la logique multi-vues est dans NkBatchRenderer2D::OnResize.
			if (mRenderer && width > 0 && height > 0) {
				mRenderer->OnResize(width, height);
			}
			return ok;
		}

		bool NkRenderWindow::RecreateSurface() noexcept {
			if (!mContext || !mWindow)
				return false;
			if (mFrameOpen && mRenderer) { // ne pas presenter sur une surface morte
				mRenderer->End();
				mFrameOpen = false;
			}
			return mContext->RecreateSurface(*mWindow);
		}

		bool NkRenderWindow::OnDpiChange() noexcept {
			if (!mWindow)
				return false;
			const math::NkVec2u sz = mWindow->GetSize(); // taille physique post-DPI
			return OnResize(sz.x, sz.y);
		}

	} // namespace renderer
} // namespace nkentseu
