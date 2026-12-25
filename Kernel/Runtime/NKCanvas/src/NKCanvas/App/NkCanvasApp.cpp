// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkCanvasApp.cpp — la boucle, et rien d'autre
//
// PROVENANCE : ce fichier n'invente rien. Il est le code eprouve de
// Applications/Gemcrush/src/main.cpp (lignes ~1000 a ~1130), qui tourne sur les
// sept plateformes, ecrit UNE fois au lieu de quatorze. Le patron du cycle de
// vie mobile vient lui-meme de Mou, qui l'avait paye avant.
//
// CE QUI EST DELICAT ICI, ET QUI NE SE DEVINE PAS EN LISANT
//   1. En arriere-plan on continue de VIDER la file d'evenements — c'est elle
//      qui apportera NkWindowShownEvent. Cesser de depiler, c'est ne jamais
//      apprendre qu'on est revenu.
//   2. On recree la surface AVANT de reprendre le rendu. Une trame de plus dans
//      l'ancienne surface part dans le vide, sans la moindre erreur GL.
//   3. Au retour, on force le recalcul de la mise en page : la taille a pu
//      changer pendant l'absence (rotation en arriere-plan) et AUCUN evenement
//      de redimensionnement ne viendra le dire.
// =============================================================================
#include "NKCanvas/App/NkCanvasApp.h"
#include "NKCanvas/Core/NkIGraphicsContext.h" // (nkora-plantage-07) IsValid du contexte : la perte du peripherique

#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKEvent/NkTouchEvent.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKLogger/NkLog.h"
#include "NKPlatform/NkEnv.h"
#include "NKMemory/NKMemory.h"
#include "NKTime/NkChrono.h"
#include "NKTime/NkClock.h"

#if defined(NKENTSEU_PLATFORM_ANDROID) || defined(__ANDROID__)
// Ce que le systeme ne livre pas en touches, il accepte de le faire : voir
// NkAndroidWindow.h. L'include est sous garde -- il n'existe que la.
// ⚠️ PAS `NKWindow/EntryPoints/NkAndroid.h` : cet en-tete DEFINIT
// `android_main`. L'inclure ici en produit un second exemplaire et le
// lien echoue sur « duplicate symbol » -- un en-tete de point d'entree ne
// s'inclut qu'une fois, dans le fichier qui EST le point d'entree.
// On declare donc le seul symbole dont on a besoin.
#include "NKWindow/Platform/Android/NkAndroidWindow.h"
#include <sys/system_properties.h> // (06/12/2026, orientation-mobile-1) la contre-epreuve sur l'appareil
struct android_app;
namespace nkentseu {
	extern android_app *nk_android_global_app;
}
#endif

namespace nkentseu {
	namespace renderer {

		// (06/12/2026, orientation-mobile-1) LA CONTRE-EPREUVE DE LA REPRISE DE SURFACE : « rotation_ancienne » remet
		// l'ancien comportement (la cible n'etait pas redimensionnee au retour de la surface). Sur un ordinateur :
		// NK_CANVAS_MUTATION ; sur Android, ou un jeu ne recoit pas de variable d'environnement : la propriete
		// systeme debug.nk.mutation (`adb shell setprop debug.nk.mutation rotation_ancienne`, puis relancer le jeu).
		static bool NkCanvasMutation(const char *name) noexcept {
#if defined(NKENTSEU_PLATFORM_ANDROID) || defined(__ANDROID__)
			char value[PROP_VALUE_MAX] = {};
			if (__system_property_get("debug.nk.mutation", value) > 0 && NkString(value) == name) {
				return true;
			}
#endif
			const char *m = env::GetEnvVar("NK_CANVAS_MUTATION");
			return m != nullptr && NkString(m) == name;
		}

		// (16/12/2026, nkora-ios-1) --toucher=S,X,Y : UN TOUCHER JOUE PAR L'APPLICATION ELLE-MEME, S secondes apres
		// l'ouverture, en (X, Y) de 0 a 1 dans la fenetre, leve 0,12 s plus tard. Repetable (16 au plus). Il entre par la
		// file d'evenements, comme un vrai doigt. Pour les bancs sans main ni outil exterieur : le simulateur d'iPhone de
		// GitHub, ou aucune commande d'Apple ne touche l'ecran. Contre-epreuve : NK_CANVAS_MUTATION=toucher_ignore.
		namespace {
			struct NkPlayedTouch {
					float32 second = 0.f, x = 0.f, y = 0.f;
					bool pose = false, lifted = false;
			};
			constexpr uint32 kMaxPlayedTouches = 16u;
			NkPlayedTouch gPlayedTouches[kMaxPlayedTouches];
			uint32 gPlayedTouchCount = 0u;

			bool ReadPlayedTouch(const NkString &value) {
				float32 v[3] = {0.f, 0.f, 0.f};
				NkString remains = value;
				uint32 k = 0u;
				while (k < 3u && remains.Size() > 0) {
					const int32 comma = remains.Find(",");
					v[k++] = (comma >= 0 ? NkString(remains.SubStr(0, static_cast<uint32>(comma))) : remains).ToFloat32();
					remains = comma >= 0 ? NkString(remains.SubStr(static_cast<uint32>(comma) + 1u)) : NkString();
				}
				if (k != 3u || v[0] < 0.f || v[1] < 0.f || v[1] > 1.f || v[2] < 0.f || v[2] > 1.f ||
					gPlayedTouchCount >= kMaxPlayedTouches) {
					return false;
				}
				NkPlayedTouch &t = gPlayedTouches[gPlayedTouchCount++];
				t.second = v[0];
				t.x = v[1];
				t.y = v[2];
				return true;
			}

			void PlayTouches(NkWindow &window, float32 time) {
				if (gPlayedTouchCount == 0u || NkCanvasMutation("toucher_ignore")) {
					return;
				}
				const math::NkVec2u size = window.GetSize();
				for (uint32 i = 0; i < gPlayedTouchCount; ++i) {
					NkPlayedTouch &t = gPlayedTouches[i];
					const bool set = !t.pose && time >= t.second;
					const bool lift = t.pose && !t.lifted && time >= t.second + 0.12f;
					if (!set && !lift) {
						continue;
					}
					NkTouchPoint p;
					p.id = 1000u + i; // jamais l'identifiant d'un vrai doigt du meme instant
					p.normalX = t.x;
					p.normalY = t.y;
					p.clientX = p.screenX = t.x * static_cast<float32>(size.x);
					p.clientY = p.screenY = t.y * static_cast<float32>(size.y);
					p.pressure = 1.f;
					if (set) {
						t.pose = true;
						p.phase = NkTouchPhase::NK_TOUCH_PHASE_BEGAN;
						NkTouchBeginEvent e(&p, 1u);
						NkEvents().Enqueue_Public(e, window.GetId());
						logger.Info("[nkcanvasapp] --toucher : pose en ({0}, {1}) a {2} s", p.clientX, p.clientY, time);
					} else {
						t.lifted = true;
						p.phase = NkTouchPhase::NK_TOUCH_PHASE_ENDED;
						NkTouchEndEvent e(&p, 1u);
						NkEvents().Enqueue_Public(e, window.GetId());
					}
				}
			}
		} // namespace

		// =====================================================================
		// Execute — l'ordre des etapes est le livrable, pas un detail
		// =====================================================================
		int NkCanvasApp::Execute(const NkEntryState &state) {

			// -- 0. AVANT TOUTE FENETRE ----------------------------------
			// Un banc, une aide, une conversion de fichier : tout ce qui peut
			// repondre sans ecran repond ici, et le programme s'arrete. C'est
			// ce qui rend une application testable sur une machine sans GPU.
			{
				NkOptional<int> early = OnCommandLine(state.args);
				if (early.HasValue()) {
					return early.Value();
				}
			}

			// Le backend se resout AVANT la fenetre, et se journalise.
			mResolvedBackend = ResolveBackend(state.args);

			// --capture / --capture-frame : offerts a TOUTE application de la
			// coquille, sans qu'elle ait une ligne a ecrire.
			for (uint32 i = 0; i < state.args.Size(); ++i) {
				const NkString &a = state.args[i];
				if (a.StartsWith("--capture=")) {
					mCapturePath = a.SubStr(10);
				} else if (a.StartsWith("--capture-frame=")) {
					mCaptureFrame = NkString(a.SubStr(16)).ToInt32();
				} else if (a.StartsWith("--toucher=")) {
					if (!ReadPlayedTouch(NkString(a.SubStr(10)))) {
						logger.Warnf("[nkcanvasapp] %s ignoree : forme attendue SECONDES,X,Y (X et Y de 0 a 1 ; 16 au plus)\n", a.CStr());
					}
				} else if (a.StartsWith("--lissage=")) {
					// (03/12/2026, antialiasing-1) --lissage=N : 0 coupe, 2/4/8 echantillons (Config().lissage)
					mSmoothingLine = NkString(a.SubStr(10)).ToInt32();
				} else if (a == "--texte-coupe" || a == "--texte-coupe=1") {
					// (03/12/2026, antialiasing-2) le texte sans lissage (Config().textSmoothingOff)
					mTextSmoothingOffLine = 1;
				} else if (a == "--texte-coupe=0") {
					mTextSmoothingOffLine = 0;
				} else if (a.StartsWith("--densite=")) {
					// --densite=D : les pixels par point que l'application recoit (NkLayoutInfo::density).
					const float32 d = NkString(a.SubStr(10)).ToFloat32();
					if (d > 0.f && d <= 8.f) {
						mForcedDensity = d;
					} else {
						logger.Warnf("[nkcanvasapp] %s ignoree : densite attendue dans ]0, 8]\n", a.CStr());
					}
				} else if (a.StartsWith("--zone-sure=")) {
					// --zone-sure=H,B[,G,D] : la zone sure en pixels (encoche, barre d'etat, indicateur de geste).
					float32 v[4] = {0.f, 0.f, 0.f, 0.f};
					NkString remains = a.SubStr(12);
					int32 k = 0;
					while (k < 4 && remains.Size() > 0) {
						const int32 comma = remains.Find(",");
						const NkString piece = comma >= 0 ? NkString(remains.SubStr(0, static_cast<uint32>(comma))) : remains;
						v[k++] = piece.ToFloat32();
						remains = comma >= 0 ? NkString(remains.SubStr(static_cast<uint32>(comma) + 1)) : NkString();
					}
					if (k >= 2) {
						mForcedSafeZone = true;
						mZoneSure = NkSafeAreaInsets(v[0], v[1], v[2], v[3]);
					} else {
						logger.Warnf("[nkcanvasapp] %s ignoree : forme attendue H,B[,G,D] (pixels)\n", a.CStr());
					}
				} else if (a.StartsWith("--taille=")) {
					// --taille=LxH : impose la taille de la fenetre.
					//
					// ⚠️ SANS ELLE, ON NE PEUT PAS REGARDER UNE MISE EN PAGE EN
					// PAYSAGE SUR UN BUREAU. Le 2026-09-03, Rodolf a signale
					// qu'apres rotation « ce n'est pas proportionnel et ca laisse
					// du vide » : le banc pouvait chiffrer les rectangles, mais
					// aucune capture ne pouvait MONTRER l'ecran tourne, faute de
					// pouvoir donner a la fenetre la forme d'un telephone couche.
					//
					// 📌 `--capture` sans `--taille` ne prouve que la mise en page
					// PAR DEFAUT. Les deux vont ensemble.
					const NkString v = a.SubStr(9);
					const int32 x = v.Find("x");
					if (x > 0) {
						const int32 l = NkString(v.SubStr(0, static_cast<uint32>(x))).ToInt32();
						const int32 h = NkString(v.SubStr(static_cast<uint32>(x) + 1)).ToInt32();
						if (l > 0 && h > 0) {
							mConfig.width = static_cast<uint32>(l);
							mConfig.height = static_cast<uint32>(h);
						} else {
							logger.Warnf("[nkcanvasapp] --taille=%s ignoree : L et H doivent etre > 0\n", v.CStr());
						}
					} else {
						logger.Warnf("[nkcanvasapp] --taille=%s ignoree : forme attendue LxH (ex. 2400x1080)\n",
									 v.CStr());
					}
				}
			}

			if (!CreateWindowAndTarget()) {
				return -1;
			}
			// --capture : le dorsal s'y prepare des maintenant (Metal garde alors
			// une copie de chaque image presentee ; ailleurs, sans effet).
			if (mCapturePath.Size() > 0 && mTarget != nullptr) {
				mTarget->PrepareCapture();
			}

			// La mise en page est calculee AVANT OnInit : une application ne
			// doit jamais avoir a tester "ai-je deja recu ma taille ?".
			RefreshLayout(true);

			int exitCode = 0; // 2 : la capture demandee n'a pas pu etre prise
			if (!OnInit()) {
				logger.Error("[nkcanvasapp] OnInit a refuse de demarrer");
				if (mTarget != nullptr) {
					memory::NkGetDefaultAllocator().Delete(mTarget);
					mTarget = nullptr;
				}
				mWindow.Close();
				return -2;
			}

			// -- Cycle de vie : abonnements ------------------------------
			// Ils sont poses APRES OnInit pour que l'application puisse poser
			// les siens en premier — l'ordre d'appel des callbacks suit
			// l'ordre d'abonnement.
			auto &events = NkEvents();
			// ⚠️ PAS de callback sur NkWindowCloseEvent ici. Il en existait un,
			// et il creait DEUX chemins pour la meme demande : le callback part
			// a l'empilement, donc il fermait AVANT que HandleLifecycle ait pu
			// consulter l'application. Une application qui refuse la fermeture
			// aurait vu sa fenetre disparaitre quand meme.
			// La fermeture passe donc par HandleLifecycle, et par lui seul.

			// ARRIERE-PLAN — Android, iOS et HarmonyOS partagent le MEME cycle
			// de vie de surface : la fenetre native appartient au systeme, elle
			// est DETRUITE au depart en arriere-plan et RECREEE au retour.
			//
			// ⚠️ Sans ce bloc, l'application revient sur un ECRAN NOIR : elle
			// rend a pleine vitesse dans une surface que le compositeur
			// n'affiche plus, et pas une seule erreur n'est emise. C'est le
			// defaut que la moitie des applications du depot portent encore.
#if defined(NKENTSEU_PLATFORM_ANDROID) || defined(__ANDROID__) || defined(NKENTSEU_PLATFORM_HARMONYOS) || \
	defined(NKENTSEU_PLATFORM_IOS)
			events.AddEventCallback<NkWindowHiddenEvent>([this](NkWindowHiddenEvent *) {
				mSurfaceAlive = false;
				if (!mPaused) {
					mPaused = true;
					MeasurePauseReason();
					OnPause();
				}
				logger.Info("[nkcanvasapp] arriere-plan : rendu suspendu");
			});
			events.AddEventCallback<NkWindowShownEvent>([this](NkWindowShownEvent *) {
				// Recreer la surface AVANT de reprendre le rendu.
				const bool recreated = (mTarget != nullptr) ? mTarget->RecreateSurface() : false;
				mSurfaceAlive = true;
				// (06/12/2026, orientation-mobile-1) LA CIBLE SUIT LA NOUVELLE SURFACE. Photos de Rodolf : un
				// telephone tourne pendant que la surface est detruite puis recreee (arriere-plan, ou la rotation
				// elle-meme selon l'appareil) : en paysage, ecran tout noir ; en portrait, le haut de l'image dans
				// un carre en bas de l'ecran. La cause : la remise a zero ci-dessous fait passer la mesure
				// suivante pour la « premiere » (RefreshLayout), qui ne redimensionne PAS la cible ; le jeu se
				// mettait en page a la nouvelle taille (OnLayout) pendant que le rendu gardait l'ancienne (vue par
				// defaut, glViewport decale hors du cadre). Reproduit dans l'emulateur : accueil, rotation, retour
				// -> paysage 100 % sombre (banc rotation.sh, R6a, orientation-mobile-1). La cible est maintenant
				// redimensionnee ICI, a la taille de la fenetre, des qu'elle differe de la derniere connue.
				if (mTarget != nullptr && !NkCanvasMutation("rotation_ancienne")) {
					const math::NkVec2u t = mWindow.GetSize();
					if (t.x > 0 && t.y > 0 && (t.x != mLastWidth || t.y != mLastHeight)) {
						(void)mTarget->OnResize(t.x, t.y);
						logger.Info("[nkcanvasapp] surface revenue a {0}x{1} (avant {2}x{3}) : cible redimensionnee", t.x,
									t.y, mLastWidth, mLastHeight);
					}
				}
				// La taille a pu changer pendant l'absence : on force le
				// recalcul plutot que d'attendre un evenement qui ne viendra pas.
				mLastWidth = 0;
				mLastHeight = 0;
				if (mPaused) {
					mPaused = false;
					OnResume();
				}
				logger.Info("[nkcanvasapp] retour au premier plan : surface recreee = {0}", recreated);
			});
#endif

			// PERTE DE FOCUS — toutes plateformes. La fenetre reste visible mais
			// l'application n'a plus la main. Sur mobile c'est ce qui arrive
			// quand une notification ou un appel passe devant.
			events.AddEventCallback<NkWindowFocusLostEvent>([this](NkWindowFocusLostEvent *) {
				mHasFocus = false;
				if (!mPaused) {
					mPaused = true;
					MeasurePauseReason();
					OnPause();
				}
			});
			events.AddEventCallback<NkWindowFocusGainedEvent>([this](NkWindowFocusGainedEvent *) {
				mHasFocus = true;
				if (mPaused && mSurfaceAlive) {
					mPaused = false;
					OnResume();
				}
			});

			// -- Boucle ---------------------------------------------------
			NkClock clock;
			NkChrono chronoFrame;
			while (mRunning && mWindow.IsOpen()) {
				(void)chronoFrame.Reset(); // depart de la trame, pour la cadence

				float32 deltaTime = clock.Tick().delta;
				if (deltaTime > mConfig.maxDeltaTime) {
					deltaTime = 1.f / 60.f; // reprise apres veille : on ne rattrape pas
				}

				// ARRIERE-PLAN : aucun rendu, mais on continue de depiler —
				// c'est la file qui apportera NkWindowShownEvent.
				if (!mSurfaceAlive) {
					PumpEvents();
					NkChrono::Sleep(static_cast<int64>(32));
					continue;
				}

				RefreshLayout(false);
				PlayTouches(mWindow, mTime); // (16/12/2026, nkora-ios-1) --toucher= ; rien sans l'option
				PumpEvents();
				if (!mRunning) {
					break;
				}

				mTime += deltaTime;
				OnUpdate(deltaTime);

				mTarget->Clear(mConfig.clearColor);
				OnRender(*mTarget);
				mTarget->Display();

				// (28/11/2026, nkora-plantage-07) LE PERIPHERIQUE PERDU (DXGI_ERROR_DEVICE_REMOVED...) : le contexte
				// s'est marque invalide. Avant, rien ne le regardait : l'ecran restait fige, la logique continuait, et
				// chaque texture echouait a chaque image (NKORA 0.7 chez Rodolf, 28/11, 17 h 30).
				if (mTarget->GetContext() != nullptr && !mTarget->GetContext()->IsValid()) {
					ResumeAfterLoss();
					if (!mRunning) {
						break;
					}
					continue;
				}

				PaceFrame(chronoFrame);

				// La capture se prend APRES Display() : avant, le tampon n'a pas
				// encore ete presente et l'image serait celle de la trame
				// precedente — un decalage d'une trame qui ne se voit pas sur une
				// image fixe et fausse tout ce qui bouge.
				++mFrameIndex;
				// Une image peut ne pas avoir ete presentee (Metal : pas de drawable
				// tant que la fenetre n'est pas a l'ecran, CI du 2026-10-01) : on
				// reessaie a chaque image, 300 au plus, avant de declarer l'echec.
				if (mCapturePath.Size() > 0 && mFrameIndex >= mCaptureFrame) {
					const bool ok = mTarget->Capture(mCapturePath.Data());
					if (ok || mFrameIndex >= mCaptureFrame + 300) {
						logger.Info("[nkcanvasapp] capture vers {0} (image {1}) : {2}", mCapturePath.Data(),
									mFrameIndex, ok ? "ok" : "ECHEC");
						// (09/12/2026) Une capture ratee ne rend plus 0 : un script qui lance --capture
						// doit pouvoir voir l'echec par le code de sortie, pas seulement dans le journal.
						if (!ok) {
							logger.Error("[nkcanvasapp] la capture n'a pas ete ecrite : {0}", mCapturePath.Data());
							exitCode = 2;
						}
						mRunning = false;
					}
				}
			}

			OnShutdown();
			if (mTarget != nullptr) {
				memory::NkGetDefaultAllocator().Delete(mTarget);
				mTarget = nullptr;
			}
			mWindow.Close();
#if defined(NKENTSEU_PLATFORM_ANDROID) || defined(__ANDROID__)
			// (07/11, 1.5.8) la boucle est finie : l'activite doit l'etre aussi, sinon elle reste au premier plan, figee (retour sans effet).
			(void)NkAndroidFinishActivity(nk_android_global_app);
#endif
			return exitCode;
		}

		// =====================================================================
		// ResolveBackend — la directive du 2026-08-18, appliquee UNE fois
		//
		// "Pour toutes nos applications, on doit pouvoir choisir le backend
		//  graphique entre ceux disponibles."
		//
		// Quatre sources, de la plus locale a la plus durable :
		//   1. --backend=<nom>  ce lancement
		//   2. NK_GFX_BACKEND   cette session
		//   3. Config().backend le defaut de l'application
		//   4. defaut de plateforme
		//
		// ⚠️ ET LE JOURNAL DIT LEQUEL DES QUATRE A DECIDE. Sans cette ligne, un
		// utilisateur qui regle une valeur et en voit une autre se lancer n'a
		// aucun moyen de comprendre — et un agent passe des heures a croire
		// qu'il mesure Vulkan alors qu'il mesure OpenGL. C'est arrive.
		// =====================================================================
		NkGraphicsApi NkCanvasApp::ResolveBackend(const NkVector<NkString> &args) const {

			auto fromText = [](const char *t) -> NkGraphicsApi {
				if (t == nullptr) {
					return NkGraphicsApi::NK_GFX_API_NONE;
				}
				const NkString v(t);
				if (v == "opengl" || v == "gl") {
					return NkGraphicsApi::NK_GFX_API_OPENGL;
				}
				if (v == "vulkan" || v == "vk") {
					return NkGraphicsApi::NK_GFX_API_VULKAN;
				}
				if (v == "dx11" || v == "d3d11") {
					return NkGraphicsApi::NK_GFX_API_DX11;
				}
				if (v == "dx12" || v == "d3d12") {
					return NkGraphicsApi::NK_GFX_API_DX12;
				}
				if (v == "metal") {
					return NkGraphicsApi::NK_GFX_API_METAL;
				}
				if (v == "software" || v == "sw") {
					return NkGraphicsApi::NK_GFX_API_SOFTWARE;
				}
				return NkGraphicsApi::NK_GFX_API_NONE;
			};

			// -- 1. Ligne de commande ------------------------------------
			for (uint32 i = 0; i < args.Size(); ++i) {
				const NkString &a = args[i];
				if (a.StartsWith("--backend=")) {
					const NkString name = a.SubStr(10);
					const NkGraphicsApi api = fromText(name.Data());
					if (api != NkGraphicsApi::NK_GFX_API_NONE) {
						logger.Info("[nkcanvasapp] backend demande par --backend={0}", name.Data());
						return api;
					}
					// ⚠️ Un nom inconnu se DIT. Le remplacer en silence par le
					// defaut ferait mesurer autre chose que ce qui est demande.
					logger.Warn("[nkcanvasapp] backend inconnu dans --backend={0} : on poursuit avec le defaut",
								name.Data());
				}
			}

			// -- 2. Environnement ----------------------------------------
			// ⚠️ GetEnvVar rend un const char* qui vaut nullptr quand la
			// variable est absente. On le teste AVANT de le convertir : une
			// NkString construite depuis nullptr donne une chaine vide, et
			// "absente" deviendrait indistinguable de "definie a vide".
			{
				const char *raw = env::GetEnvVar("NK_GFX_BACKEND");
				if (raw != nullptr && raw[0] != '\0') {
					const NkGraphicsApi api = fromText(raw);
					if (api != NkGraphicsApi::NK_GFX_API_NONE) {
						logger.Info("[nkcanvasapp] backend demande par NK_GFX_BACKEND={0}", raw);
						return api;
					}
					logger.Warn("[nkcanvasapp] NK_GFX_BACKEND={0} inconnu : on poursuit avec le defaut", raw);
				}
			}

			// -- 3. Defaut de l'application ------------------------------
			if (mConfig.backend != NkGraphicsApi::NK_GFX_API_NONE) {
				logger.Info("[nkcanvasapp] backend impose par l'application = {0}",
							NkGraphicsApiName(mConfig.backend));
				return mConfig.backend;
			}

			// -- 4. Defaut de plateforme ---------------------------------
			// Ce ne sont pas des preferences : ce sont les backends reellement
			// cables et eprouves sur chaque plateforme.
#if defined(NKENTSEU_PLATFORM_WINDOWS)
			const NkGraphicsApi defaultValue = NkGraphicsApi::NK_GFX_API_DX11;
#elif defined(NKENTSEU_PLATFORM_IOS)
			// (16/12/2026, nkora-ios-1) iOS = METAL, et lui seul : NKCanvas.jenga y exclut OpenGL et Vulkan. Le defaut
			// etait OPENGLES, comme Android : un dorsal qui n'est pas dans le binaire, donc aucune fenetre.
			const NkGraphicsApi defaultValue = NkGraphicsApi::NK_GFX_API_METAL;
#elif defined(NKENTSEU_PLATFORM_ANDROID) || defined(__ANDROID__) || defined(NKENTSEU_PLATFORM_HARMONYOS) || \
	defined(NKENTSEU_ENABLE_EMSCRIPTEN)
			const NkGraphicsApi defaultValue = NkGraphicsApi::NK_GFX_API_OPENGLES;
#elif defined(NKENTSEU_PLATFORM_MACOS)
			// macOS (decision de Rihen, 2026-10-01) : Vulkan si disponible, puis
			// Metal, OpenGL, logiciel. Le premier de l'ordre est rendu ici ;
			// CreateWindowAndTarget passe au suivant si l'un echoue.
			mDefaultBackend = true;
			const NkGraphicsApi defaultValue = OrdreMacOS()[0];
#else
			const NkGraphicsApi defaultValue = NkGraphicsApi::NK_GFX_API_OPENGL;
#endif
			logger.Info("[nkcanvasapp] backend par defaut de la plateforme = {0}", NkGraphicsApiName(defaultValue));
			return defaultValue;
		}

#if defined(NKENTSEU_PLATFORM_MACOS)
		// L'ordre des dorsaux de NKCanvas sur macOS. Vulkan n'y figure que s'il a
		// ete COMPILE (SDK Vulkan / MoltenVK present au build : WANT_VULKAN) ;
		// qu'il ait un pilote utilisable se sait a l'execution (son contexte
		// s'initialise ou non).
		NkVector<NkGraphicsApi> NkCanvasApp::OrdreMacOS() {
			NkVector<NkGraphicsApi> ordre;
#if defined(NKENTSEU_ENABLE_VULKAN_BACKEND) && NKENTSEU_ENABLE_VULKAN_BACKEND
			ordre.PushBack(NkGraphicsApi::NK_GFX_API_VULKAN);
#endif
			ordre.PushBack(NkGraphicsApi::NK_GFX_API_METAL);
			ordre.PushBack(NkGraphicsApi::NK_GFX_API_OPENGL);
			ordre.PushBack(NkGraphicsApi::NK_GFX_API_SOFTWARE);
			return ordre;
		}
#endif

		// =====================================================================
		// PaceFrame — plafonner la cadence ET CEDER LA MAIN
		//
		// ⚠️ LES DEUX BRANCHES CEDENT, ET C'EST LE POINT.
		//   en avance -> Sleep(reste)   -> emscripten_sleep(ms) sur le Web
		//   en retard  -> YieldThread() -> emscripten_sleep(0)  sur le Web
		// Une version « ne dormir que si on est en avance » gele l'onglet des la
		// premiere trame lente — c'est-a-dire tout le temps sur le Web, ou une
		// trame depasse presque toujours le budget. Le `else` n'est pas une
		// optimisation : c'est lui qui rend la main.
		//
		// Hors du Web, l'effet est celui qu'on attend d'un plafond : on rend le
		// processeur au systeme au lieu de bruler une trame a vide.
		// =====================================================================
		void NkCanvasApp::PaceFrame(NkChrono &chrono) {
			if (mConfig.framesPerSecond <= 0) {
				// Sans plafond : on cede quand meme. Sur le Web c'est
				// obligatoire ; ailleurs c'est gratuit et poli.
				NkChrono::YieldThread();
				return;
			}
			const float64 budgetMs = 1000.0 / static_cast<float64>(mConfig.framesPerSecond);
			const float64 elapsedMs = chrono.Elapsed().milliseconds;
			if (elapsedMs < budgetMs) {
				NkChrono::Sleep(budgetMs - elapsedMs);
			} else {
				NkChrono::YieldThread();
			}
		}

		// =====================================================================
		// ChooseCard — NK_GPU et NK_SANS_VSYNC (27/11/2026, budget de NKORA)
		//
		// « Le budget se MESURE sur l'API graphique du systeme, sur la carte
		// INTEGREE » (Rodolf, 27/11). Sans reglage, DX11 et DX12 prennent la carte
		// la plus performante (DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE) : sur un
		// portable a deux cartes, la NVIDIA, jamais la machine modeste.
		//   NK_GPU=integree (ou economie)    la carte la plus econome (l'integree)
		//   NK_GPU=performance (ou dediee)   la plus performante (le defaut DX)
		//   NK_GPU=<n>                       l'adaptateur n de DXGI
		//   NK_SANS_VSYNC=1                  sans synchro verticale : une mesure
		//                                    voit le vrai temps d'une image
		// ⚠️ Une valeur inconnue SE DIT (comme --backend) ; la carte RETENUE est
		// ecrite par le dorsal (« Using adapter », DX11).
		// Une fonction libre du fichier, pas un membre : l'en-tete (et la taille
		// de NkCanvasApp chez ses utilisateurs) ne change pas.
		// =====================================================================
		static void ChooseCard(NkContextDesc &desc) {
			const char *card = env::GetEnvVar("NK_GPU");
			if (card != nullptr && card[0] != '\0') {
				const NkString v(card);
				if (v == "integree" || v == "economie") {
					desc.gpu.preference = NkGpuPreference::NK_GpuPreference_Low_Power;
				} else if (v == "performance" || v == "dediee") {
					desc.gpu.preference = NkGpuPreference::NK_GpuPreference_High_Performance;
				} else if (card[0] >= '0' && card[0] <= '9') {
					desc.gpu.adapterIndex = v.ToInt32();
				} else {
					logger.Warn("[nkcanvasapp] NK_GPU={0} inconnu (integree, performance ou un numero) : carte par defaut",
								card);
					return;
				}
				logger.Info("[nkcanvasapp] carte demandee par NK_GPU={0}", card);
			}
			const char *noVsync = env::GetEnvVar("NK_SANS_VSYNC");
			if (noVsync != nullptr && noVsync[0] == '1') {
				desc.dx11.vsync = false;
				desc.dx12.vsync = false;
				desc.vulkan.vsync = false;
				desc.metal.vsync = false;
				desc.opengl.swapInterval = NkGLSwapInterval::NK_GLSwapInterval_Immediate;
				logger.Info("[nkcanvasapp] NK_SANS_VSYNC=1 : sans synchro verticale");
			}
		}

		// =====================================================================
		// CreateWindowAndTarget
		// =====================================================================
		bool NkCanvasApp::CreateWindowAndTarget() {
			// ⚠️ ON PART DE LA CONFIGURATION COMPLETE, PAS D'UN STRUCT VIDE.
			//    Jusqu'au 25/09/2026 cette fonction construisait un
			//    `NkWindowConfig` neuf et y recopiait SIX champs sur vingt-cinq.
			//    Tout le reste — `movable`, `closable`, `minimizable`,
			//    `maximizable`, `modal`, `canFullscreen`, `minWidth`/`maxWidth`,
			//    `bgColor`, `alwaysOnTop`, `clickThrough`, `opacity`,
			//    `noActivate`, `transparent`, `hasShadow`, `dropEnabled`,
			//    `iconPath`, `native` — etait perdu ICI, avant meme d'atteindre
			//    NKWindow. Corriger le dorsal ne pouvait donc rien changer pour
			//    un utilisateur de NKCanvas, c'est-a-dire pour la plupart.
			NkWindowConfig cfg = mConfig.window;
			// Les six raccourcis historiques gagnent sur la base : le code qui
			// ne remplit que `title`/`width`/... garde exactement son
			// comportement d'avant, a la ligne pres.
			cfg.title = mConfig.title;
			cfg.width = mConfig.width;
			cfg.height = mConfig.height;
			cfg.centered = mConfig.centered;
			cfg.resizable = mConfig.resizable;
			cfg.frame = mConfig.frame;

			// (04/11/2026) Banc et captures : NK_FENETRE_CACHEE=1 rend la fenetre invisible
			// (regle de la machine : aucune fenetre visible pendant les mesures). Meme
			// variable que NkDialogs, lue par env::GetEnvVar.
			{
				const char *hidden = env::GetEnvVar("NK_FENETRE_CACHEE");
				if (hidden != nullptr && hidden[0] == '1') {
					cfg.visible = false;
					// (19/11/2026) Une fenetre cachee de capture peut etre PLUS GRANDE que le bureau : un telephone
					// 3x (--taille=1170x2532) sur un ecran de 1440 lignes. Sans plafond declare, Windows ramene la
					// fenetre a la taille de l'ecran (la capture sortait en 1170x1421, une autre mise en page) ; le
					// plafond, pose a la taille demandee, remplace celui de l'ecran (WM_GETMINMAXINFO de NKWindow).
					if (cfg.maxWidth >= 0xFFFFu && cfg.width > 0u)
						cfg.maxWidth = cfg.width;
					if (cfg.maxHeight >= 0xFFFFu && cfg.height > 0u)
						cfg.maxHeight = cfg.height;
				}
			}

			if (!mWindow.Create(cfg)) {
				logger.Error("[nkcanvasapp] creation de fenetre impossible");
				return false;
			}

			NkContextDesc desc;
			desc.api = mResolvedBackend;
			ChooseCard(desc);
			// (03/12/2026, antialiasing-1) LE LISSAGE DE LA FENETRE, sur chaque dorsal qui sait le faire. Avant : DX11
			// a 4 (son defaut), OpenGL a 0, Vulkan a 1 ; les formes pleines et les images tournees sortaient en
			// escalier partout sauf sur DX11. Contre-epreuve des bancs : --lissage=0.
			{
				int32 l = mConfig.smoothing;
				if (mSmoothingLine != -2) {
					l = mSmoothingLine;
				} else if (const char *e = env::GetEnvVar("NK_LISSAGE")) {
					if (e[0] >= '0' && e[0] <= '9')
						l = NkString(e).ToInt32();
				}
				if (l < 0)
					l = DefaultSmoothing();
				if (l == 1)
					l = 0; // un echantillon, c'est sans lissage
				if (l > 8)
					l = 8;
				mSmoothing = l;
				SetSmoothing(desc, l);
			}
			// (03/12/2026, antialiasing-2) LE TEXTE COUPE, resolu avant les polices (NkCanvasGuiApp le lit a leur
			// televersement) : la ligne de commande, puis l'environnement, puis la configuration.
			{
				bool t = mConfig.textSmoothingOff;
				if (mTextSmoothingOffLine >= 0) {
					t = mTextSmoothingOffLine == 1;
				} else if (const char *e = env::GetEnvVar("NK_TEXTE_COUPE")) {
					if (e[0] == '0' || e[0] == '1')
						t = e[0] == '1';
				}
				mTextSmoothingOff = t;
			}

			// Les dorsaux a essayer, dans l'ordre. Un seul, sauf sur macOS quand
			// le dorsal vient du defaut de la plateforme : l'ordre complet
			// Vulkan -> Metal -> OpenGL -> logiciel, et le journal dit pourquoi
			// chaque dorsal ecarte l'a ete. --backend / NK_GFX_BACKEND gardent la
			// main : demande explicite = ce dorsal-la, sans substitution.
			NkVector<NkGraphicsApi> attempts;
			attempts.PushBack(mResolvedBackend);
			mRequestedBackend = mResolvedBackend;
#if defined(NKENTSEU_PLATFORM_WINDOWS)
			// (04/12/2026, unkeny-precompile-4) LE REPLI D'UN JEU LIVRE (Config().backendFallback, pose par le joueur
			// d'Unkeny) : apres le dorsal demande, DX11, OpenGL puis le logiciel. Le premier qui s'initialise est retenu ;
			// chaque dorsal ecarte l'est dans le journal (boucle ci-dessous), et le repli lui-meme aussi, plus bas.
			if (mConfig.backendFallback) {
				const NkGraphicsApi fallback[3] = {NkGraphicsApi::NK_GFX_API_DX11, NkGraphicsApi::NK_GFX_API_OPENGL,
												NkGraphicsApi::NK_GFX_API_SOFTWARE};
				for (uint32 k = 0; k < 3u; ++k) {
					if (fallback[k] != mResolvedBackend)
						attempts.PushBack(fallback[k]);
				}
			}
#endif
#if defined(NKENTSEU_PLATFORM_MACOS)
			NkString ecartes;
			if (mDefaultBackend) {
				attempts = OrdreMacOS();
#if !(defined(NKENTSEU_ENABLE_VULKAN_BACKEND) && NKENTSEU_ENABLE_VULKAN_BACKEND)
				ecartes = "Vulkan (non compile : pas de SDK Vulkan / MoltenVK au build)";
				logger.Info("[nkcanvasapp] dorsal Vulkan ecarte : non compile (pas de SDK Vulkan / MoltenVK au build)");
#endif
			}
#endif

			for (uint32 i = 0; i < attempts.Size(); ++i) {
				desc.api = attempts[i];
				// ⚠️ Alloue par NKMemory, jamais par new : melanger l'allocateur
				// maison et le tas CRT corrompt le tas sous Windows (c0000374).
				mTarget = memory::NkGetDefaultAllocator().New<NkRenderWindow>(mWindow, desc);
				if (mTarget != nullptr && mTarget->IsValid())
					break;
				if (mTarget != nullptr) {
					memory::NkGetDefaultAllocator().Delete(mTarget);
					mTarget = nullptr;
				}
				if (i + 1 < attempts.Size()) {
					logger.Info("[nkcanvasapp] dorsal {0} ecarte : initialisation refusee (pas de pilote utilisable) "
								"-- essai suivant : {1}",
								NkGraphicsApiName(attempts[i]), NkGraphicsApiName(attempts[i + 1]));
#if defined(NKENTSEU_PLATFORM_MACOS)
					if (ecartes.Size() > 0)
						ecartes += ", ";
					ecartes += NkGraphicsApiName(attempts[i]);
					ecartes += " (initialisation refusee)";
#endif
				}
			}
			if (mTarget == nullptr) {
				logger.Error("[nkcanvasapp] initialisation de NkRenderWindow ECHOUEE");
				mWindow.Close();
				return false;
			}
#if defined(NKENTSEU_PLATFORM_WINDOWS)
			if (mConfig.backendFallback && desc.api != mResolvedBackend)
				logger.Warn("[nkcanvasapp] REPLI DE DORSAL : {0} demande, refuse sur cette machine (voir la ligne du dorsal "
							"ci-dessus) ; {1} retenu a sa place",
							NkGraphicsApiName(mResolvedBackend), NkGraphicsApiName(desc.api));
#endif
			mResolvedBackend = desc.api;
#if defined(NKENTSEU_PLATFORM_MACOS)
			if (mDefaultBackend)
				logger.Info("[nkcanvasapp] ordre macOS Vulkan -> Metal -> OpenGL -> logiciel : {0} retenu ; ecartes : {1}",
							NkGraphicsApiName(desc.api), ecartes.Size() > 0 ? ecartes.CStr() : "aucun");
#endif

			// Le backend RETENU, pas celui demande : quand les deux different,
			// c'est la seule ligne qui permet de le savoir.
			logger.Info("[nkcanvasapp] {0} — backend graphique retenu = {1}", mConfig.title, NkGraphicsApiName(desc.api));
			// (03/12/2026, antialiasing-1) Ce que la fenetre a VRAIMENT obtenu (le meme nombre : DX11 rend sa cible
			// telle quelle, OpenGL lit GL_SAMPLES ; -1 : un dorsal sans MSAA dans NKCanvas).
			{
				NkIGraphicsContext *ctx = mTarget->GetContext();
				const int32 r = ctx != nullptr ? ctx->ChangeSamples(mSmoothing >= 2 ? static_cast<uint32>(mSmoothing) : 1u) : -1;
				mSamples = r >= 1 ? r : 1;
				logger.Info("[nkcanvasapp] lissage {0} : MSAA x{1} obtenu sur {2}{3}", mSmoothing, mSamples,
							NkGraphicsApiName(desc.api),
							(mSmoothing >= 2 && mSamples < 2) ? " (ce dorsal n'en a pas : seule la frange des traits lisse)" : "");
			}
			return true;
		}

		// (03/12/2026, antialiasing-1) Le lissage dans la description du contexte. `l` : 0 coupe, sinon les echantillons.
		void NkCanvasApp::SetSmoothing(NkContextDesc &desc, int32 l) noexcept {
			const uint32 n = l >= 2 ? static_cast<uint32>(l) : 0u;
			desc.dx11.msaaSamples = n >= 2u ? n : 1u;
			desc.opengl.msaaSamples = static_cast<int32>(n);
			// Vulkan de NKCanvas ne lit pas encore ce champ (pas de MSAA) : il est pose pour le jour ou il le lira.
			// Metal n'est PAS touche : son MSAA n'est pas eprouve, et ce poste ne peut pas l'essayer.
			desc.vulkan.msaaSamples = n >= 2u ? static_cast<int32>(n) : 1;
		}

		int32 NkCanvasApp::DefaultSmoothing() noexcept {
#if defined(NKENTSEU_PLATFORM_ANDROID) || defined(__ANDROID__) || defined(NKENTSEU_PLATFORM_IOS) ||                    \
	defined(NKENTSEU_PLATFORM_HARMONYOS)
			return 2;
#else
			return 4;
#endif
		}

		// (03/12/2026, antialiasing-2) Le texte coupe que le dorsal d'interface applique. La contre-epreuve des bancs
		// (NK_LISSAGE_MUTATION=texte-ignore) le lit sans le transmettre : un banc qui reste vert sous elle ne prouve rien.
		bool NkCanvasApp::TextSmoothingOffForBackend() const noexcept {
			if (!mTextSmoothingOff)
				return false;
			const char *m = env::GetEnvVar("NK_LISSAGE_MUTATION");
			if (m != nullptr && NkString(m) == "texte-ignore")
				return false;
			return true;
		}

		bool NkCanvasApp::ChangeSmoothing(int32 smoothing) {
			int32 l = smoothing < 0 ? DefaultSmoothing() : smoothing;
			if (l == 1)
				l = 0;
			if (l > 8)
				l = 8;
			mSmoothing = l;
			NkIGraphicsContext *ctx = mTarget != nullptr ? mTarget->GetContext() : nullptr;
			const int32 r = ctx != nullptr ? ctx->ChangeSamples(l >= 2 ? static_cast<uint32>(l) : 1u) : -1;
			// coupe sans MSAA a couper (Vulkan, DX12, logiciel de NKCanvas) : deja fait
			const bool immediately = (l < 2) ? (r == 1 || (r < 0 && mSamples <= 1)) : (r >= 2);
			if (r >= 1)
				mSamples = r;
			logger.Info("[nkcanvasapp] lissage change en {0} : MSAA x{1}{2}", l, mSamples,
						immediately ? "" : " (le MSAA de ce dorsal ne change qu'au prochain demarrage ; la frange suit)");
			return immediately;
		}

		// =====================================================================
		// ResumeAfterLoss — (28/11/2026, nkora-plantage-07)
		// =====================================================================
		//  UNE reprise par perte : l'application lache ses identifiants de dorsal
		//  et sauve ce qui doit l'etre (OnDeviceLost), la cible (contexte +
		//  dorsal 2D) est detruite puis RECREEE avec le meme dorsal et la meme
		//  carte, la mise en page est refaite, puis l'application refait ses
		//  textures (OnDeviceRecreated). Si la cible ne se recree pas, ou si
		//  le peripherique se perd plus de LOSSES_MAX fois, l'application le dit
		//  (OnDeviceUnrecoverable) et la boucle s'arrete proprement, au
		//  lieu d'echouer a chaque image.
		void NkCanvasApp::ResumeAfterLoss() {
			static constexpr int32 LOSSES_MAX = 3;
			++mDeviceLosses;
			logger.Error("[nkcanvasapp] peripherique graphique perdu (perte {0} sur {1} admises) : recreation de la cible",
						 mDeviceLosses, LOSSES_MAX);
			OnDeviceLost();
			auto &alloc = memory::NkGetDefaultAllocator();
			if (mTarget != nullptr) {
				alloc.Delete(mTarget);
				mTarget = nullptr;
			}
			if (mDeviceLosses <= LOSSES_MAX) {
				NkContextDesc desc;
				desc.api = mResolvedBackend;
				ChooseCard(desc);
				SetSmoothing(desc, mSmoothing); // (03/12/2026, antialiasing-1) la cible refaite garde son lissage
				mTarget = alloc.New<NkRenderWindow>(mWindow, desc);
				if (mTarget != nullptr && !mTarget->IsValid()) {
					alloc.Delete(mTarget);
					mTarget = nullptr;
				}
			}
			if (mTarget == nullptr) {
				logger.Error("[nkcanvasapp] reprise IMPOSSIBLE apres la perte {0} : l'application s'arrete proprement",
							 mDeviceLosses);
				OnDeviceUnrecoverable();
				mRunning = false;
				return;
			}
			RefreshLayout(true);
			OnDeviceRecreated();
			logger.Info("[nkcanvasapp] reprise apres la perte {0} : cible recreee ({1}), la partie continue",
						mDeviceLosses, NkGraphicsApiName(mResolvedBackend));
		}

		// =====================================================================
		// RefreshLayout — appele a chaque trame, ne fait rien si rien n'a bouge
		// =====================================================================
		void NkCanvasApp::RefreshLayout(bool force) {
			if (mTarget == nullptr) {
				return;
			}
			const math::NkVec2u size = mTarget->GetSize();
			// La densite et la zone sure se relisent a chaque trame : un changement de DPI (fenetre passee sur un
			// autre ecran, echelle de Windows a 150 %) ou de zone sure SANS changement de taille doit lui aussi
			// rappeler OnLayout (19/11/2026 : seule la taille etait comparee).
			float32 density = mForcedDensity > 0.f ? mForcedDensity : mWindow.GetDpiScale();
			if (density <= 0.f) {
				density = 1.f;
			}
			const NkSafeAreaInsets zone = mForcedSafeZone ? mZoneSure : mWindow.GetSafeAreaInsets();
			const bool sameZone = zone.top == mLayout.safeArea.top && zone.bottom == mLayout.safeArea.bottom &&
								  zone.left == mLayout.safeArea.left && zone.right == mLayout.safeArea.right;
			if (!force && size.x == mLastWidth && size.y == mLastHeight && density == mLayout.density && sameZone) {
				return;
			}

			// mLastWidth == 0 signifie "premiere mesure" : la cible est deja a
			// la bonne taille, la redimensionner serait un aller-retour inutile
			// qui detruit et recree les ressources de swapchain.
			if (!force && mLastWidth != 0 && size.x > 0 && size.y > 0) {
				mTarget->OnResize(size.x, size.y);
			}
			mLastWidth = size.x;
			mLastHeight = size.y;

			mLayout.width = size.x;
			mLayout.height = size.y;
			mLayout.density = density;
			mLayout.safeArea = zone;
			OnLayout(mLayout);
		}

		// =====================================================================
		// (17/12/2026, fenetres-natives, W5) OneFrameOutsideLoop — voir l'en-tete
		// Le corps de rendu de Run() (RefreshLayout, Clear, OnRender, Display), sans PumpEvents (on est DANS la boucle
		// modale du systeme, appele depuis la file de messages) ni OnUpdate (la logique de l'application n'avance pas
		// pendant qu'on tire un bord : seule l'image suit la taille). La perte du peripherique reste a Run(), qui la
		// voit a sa prochaine trame (le contexte est marque invalide) : ici, on ne presente plus rien.
		// =====================================================================
		bool NkCanvasApp::OneFrameOutsideLoop() {
			if (!mRunning || !mSurfaceAlive || mTarget == nullptr || !mWindow.IsOpen()) {
				return false;
			}
			if (mTarget->GetContext() != nullptr && !mTarget->GetContext()->IsValid()) {
				return false;
			}
			RefreshLayout(false);
			mTarget->Clear(mConfig.clearColor);
			OnRender(*mTarget);
			mTarget->Display();
			return true;
		}

		// =====================================================================
		// PumpEvents — UN chemin, deux sorties
		// =====================================================================
		void NkCanvasApp::PumpEvents() {
			auto &events = NkEvents();
			while (NkEvent *event = events.PollEvent()) {
				if (event == nullptr || !mRunning) {
					break;
				}
				// 1. Ce que personne ne peut faire a la place de la coquille.
				if (HandleLifecycle(*event)) {
					continue;
				}
				// 2. L'application, en brut. true = consomme.
				if (OnEvent(*event)) {
					continue;
				}
				// 3. Les virtuelles typees, DERIVEES du meme evenement.
				DispatchTyped(*event);
			}
		}

		// =====================================================================
		// HandleLifecycle — la coquille ne consomme QUE ce qui la regarde
		// =====================================================================
		bool NkCanvasApp::HandleLifecycle(const NkEvent &event) {
			if (event.As<NkWindowCloseEvent>() != nullptr) {
				// On DEMANDE, on n'impose pas. Une application peut avoir un
				// travail non enregistre, une partie en cours, une confirmation
				// a poser : rendre false laisse la fenetre ouverte et lui rend
				// la main. Elle fermera quand elle voudra, par Quit().
				if (OnCloseRequested()) {
					mRunning = false;
				}
				// Consomme dans les DEUX cas : la demande a ete traitee, qu'elle
				// soit acceptee ou refusee. La laisser passer ferait croire a un
				// evenement non traite.
				return true;
			}
			// Le redimensionnement n'est PAS consomme : RefreshLayout l'a deja
			// vu par la taille de la cible, et une application peut vouloir
			// reagir a l'evenement lui-meme.
			return false;
		}

		// =====================================================================
		// DispatchTyped — le SEUL endroit ou naissent les virtuelles typees
		//
		// ⚠️ Ajouter un evenement typé se fait ICI, jamais par un
		// AddEventCallback separe. Deux routes vers la meme virtuelle, et plus
		// personne ne peut dire laquelle a repondu.
		// =====================================================================
		void NkCanvasApp::DispatchTyped(const NkEvent &event) {
			NkPointer pointer;
			if (NkReadPointer(event, pointer)) {
				if (OnPointer(pointer)) {
					return;
				}
			}
			if (const auto *key = event.As<NkKeyPressEvent>()) {
				if (OnKeyPress(*key)) {
					return;
				}
#if defined(NKENTSEU_PLATFORM_ANDROID)
				// ── RETOUR NON CONSOMME = ON QUITTE, COMME TOUTE APPLICATION ─
				// Sur Android, AKEYCODE_BACK arrive ici en NK_ESCAPE, et le
				// backend natif a DEJA repondu « traite » au systeme (il ne peut
				// pas attendre : l'evenement est mis en file). Le systeme ne
				// fermera donc jamais l'activite a notre place. Les jeux ecrivaient
				// « au menu, on laisse le systeme fermer » -- et rien ne fermait :
				// la touche retour etait muette au menu. C'est la coquille qui
				// tient le contrat de la plateforme : un retour que personne ne
				// reclame quitte l'application.
				//
				// Bureau exclu volontairement : Echap n'y ferme pas une fenetre,
				// et une coquille qui le ferait surprendrait toutes ses
				// applications d'un coup.
				if (NkIsReturnKey(key->GetKey())) {
					mRunning = false;
				}
#endif
			}
		}

		// =====================================================================
		// LES TROIS CAPACITES, ET CE QU'ELLES DISENT QUAND ELLES NE PEUVENT PAS
		// =====================================================================
		// Aucune plateforme mobile ne livre a une application les touches
		// ACCUEIL, APPLICATIONS RECENTES, POWER, VEILLE. Ces trois methodes
		// obtiennent le RESULTAT qu'on cherchait en les demandant, par une
		// autre porte : empecher la veille, bloquer accueil et recentes,
		// savoir pourquoi on a perdu le premier plan.
		//
		// ⚠️ LE `#if` EST ICI, DANS LE MOTEUR, ET NULLE PART AILLEURS. Une
		// application qui ecrirait `si (android)` aurait deja perdu : la
		// decision aurait fui vers son client et s'y recopierait autant de
		// fois qu'il y a de clients.

		bool NkCanvasApp::KeepScreenOn(bool active) {
#if defined(NKENTSEU_PLATFORM_ANDROID) || defined(__ANDROID__)
			return NkAndroidGarderEcranAllume(nk_android_global_app, active);
#else
			// Pas un silence : un refus qui se voit. Le jour ou quelqu'un
			// cherchera pourquoi son ecran s'eteint sur cette cible, la ligne
			// sera dans le journal. Un `return true` qui ne fait rien serait un
			// parametre non honore -- l'appelant le croirait.
			logger.Warnf("[nkcanvasapp] garder l'ecran allume : non implemente ici (demande : %s)\n",
						 active ? "oui" : "non");
			return false;
#endif
		}

		bool NkCanvasApp::PinScreen(bool active) {
#if defined(NKENTSEU_PLATFORM_ANDROID) || defined(__ANDROID__)
			return NkAndroidEpinglerEcran(nk_android_global_app, active);
#else
			logger.Warnf("[nkcanvasapp] epinglage d'ecran : non implemente ici (demande : %s)\n",
						 active ? "oui" : "non");
			return false;
#endif
		}

		// La raison se mesure AU MOMENT de la pause, pas apres : dix secondes
		// plus tard, l'ecran a pu s'eteindre pour une tout autre raison, et la
		// reponse ne dirait plus pourquoi on est parti.
		void NkCanvasApp::MeasurePauseReason() {
#if defined(NKENTSEU_PLATFORM_ANDROID) || defined(__ANDROID__)
			bool horsService = true;
			const bool allume = NkAndroidEcranAllume(nk_android_global_app, &horsService);
			// ⚠️ « je n'ai pas pu demander » n'est pas « l'ecran est allume ».
			// Les confondre ferait passer un echec de mesure pour un fait.
			mPauseReason = horsService ? Reason::NK_Reason_Unknown
									   : (allume ? Reason::NK_Reason_Foreground_Lost : Reason::NK_Reason_Screen_Off);
#else
			mPauseReason = Reason::NK_Reason_Foreground_Lost;
#endif
		}

	} // namespace renderer
} // namespace nkentseu
