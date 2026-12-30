// =============================================================================
// NKWindow/Core/NkSystemPump.cpp
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// (25/12/2026) La pompe des événements pendant un long chargement et le rappel de l'image de chargement : voir
// NkSystemPump.h. Android seulement ; ailleurs, les trois fonctions ne font rien.
#include "NKPlatform/NkPlatformDetect.h"
#include "NKWindow/Core/NkSystemPump.h"

#if defined(NKENTSEU_PLATFORM_ANDROID)
#include "NKThreading/NkWaitHook.h"
#include "NKTime/NkChrono.h"
#include <android/log.h>
#include <sys/system_properties.h>
#endif

namespace nkentseu {
#if defined(NKENTSEU_PLATFORM_ANDROID)
	// Définies dans Platform/Android/NkAndroidEventSystem.cpp.
	// Vrai si le fil appelant est celui de la colle Android (son ALooper), le seul qui puisse servir la file.
	bool NkAndroidWindowThread() noexcept;
	// Lit les événements en attente SANS RIEN REMETTRE AU JEU (commandes notées pour la boucle, touchers consommés ;
	// `directe` : la contre-épreuve, les gestionnaires de NKWindow) et rend la fenêtre native vivante et sa taille.
	void NkAndroidPomperFile(bool directe, void **fenetreNative, int32 *width, int32 *height) noexcept;
	// Les compteurs de la pompe (touchers consommés, touches rendues, commandes notées) et les événements remis au jeu.
	void NkAndroidWaitReport(uint32 *touchCount, uint32 *keyCount, uint32 *commands, uint64 *delivered,
							   uint32 *touchesDelivered) noexcept;

	namespace {
		struct NkPumpState {
				NkLoadingFrameCallback callback = nullptr;
				void *utilisateur = nullptr;
				float64 lastPumpMs = -1.0;
				float64 lastFrameMs = -1.0;
				void *frameWindow = nullptr; // la fenêtre et la taille de la dernière image de chargement
				int32 frameWidth = 0;
				int32 frameHeight = 0;
				// le bilan du chargement
				float64 startMs = 0.0;
				float64 worstGapMs = 0.0;
				const char *worstBefore = nullptr;
				const char *worstAfter = nullptr;
				const char *lastPlace = nullptr;
				uint32 pompes = 0;
				uint32 images = 0;
				// les compteurs au début du chargement, et les événements remis au jeu à la dernière pompe
				uint32 touchers0 = 0;
				uint32 keyCount0 = 0;
				uint32 commandCount0 = 0;
				uint64 livres0 = 0;
				uint64 deliveredLastPump = 0;
				uint32 touchersRemis0 = 0; // les touchers remis à NKWindow (donc au jeu)
				uint32 touchesDeliveredLastPump = 0;
				uint32 trousNotes = 0;			  // les trous de plus d'une seconde écrits au journal (40 au plus)
				float64 imageLaPlusLenteMs = 0.0; // (26/12/2026) pompe + rappel de l'image de chargement, le plus long
				uint32 trous2s = 0;
				uint32 trous4s = 0;
				int32 mutation = -1; // -1 pas encore lue, 0 aucune, 1 sanspompe, 2 sansreprise, 3 pompedirecte
		};

		// Lu et écrit par le seul fil de la fenêtre (chaque entrée le vérifie d'abord).
		NkPumpState &State() noexcept {
			static NkPumpState state;
			return state;
		}

		bool Equals(const char *a, const char *b) noexcept {
			while (*a != '\0' && *a == *b) {
				++a;
				++b;
			}
			return *a == *b;
		}

		int32 Mutation() noexcept {
			NkPumpState &e = State();
			if (e.mutation < 0) {
				e.mutation = 0;
				char value[PROP_VALUE_MAX] = {0};
				if (__system_property_get("debug.nkwindow.mutation", value) > 0) {
					if (Equals(value, "sanspompe")) {
						e.mutation = 1;
					} else if (Equals(value, "sansreprise")) {
						e.mutation = 2;
					} else if (Equals(value, "pompedirecte")) {
						e.mutation = 3;
					}
				}
				if (e.mutation != 0) {
					__android_log_print(ANDROID_LOG_INFO, "NkChargement", "contre-epreuve active : %s", value);
				}
			}
			return e.mutation;
		}

		float64 MaintenantMs() noexcept {
			return NkChrono::Now().ToMilliseconds();
		}

		const char *Name(const char *lieu) noexcept {
			return lieu != nullptr ? lieu : "?";
		}

		// Le crochet de NkThreadPool::Join pendant le chargement.
		void PumpFromWait() {
			NkPumpSystemEvents("attente du pool de fils");
		}
	} // namespace

	void NkPumpSystemEvents(const char *lieu) noexcept {
		if (!NkAndroidWindowThread()) {
			return;
		}
		NkPumpState &e = State();
		if (Mutation() == 1) {
			return;
		}
		const float64 t = MaintenantMs();
		if (e.lastPumpMs >= 0.0 && t - e.lastPumpMs < 15.0) {
			return;
		}
		// le bilan : le trou depuis la pompe précédente du chargement
		if (e.callback != nullptr) {
			const float64 since = e.pompes == 0 ? e.startMs : e.lastPumpMs;
			if (t - since > e.worstGapMs) {
				e.worstGapMs = t - since;
				e.worstBefore = e.pompes == 0 ? "debut du chargement" : Name(e.lastPlace);
				e.worstAfter = Name(lieu);
			}
			// chaque trou de plus d'une seconde : où le chargement travaille sans pompe (Android déclare l'ANR à 5 s)
			// (26/12/2026) et le compte des trous de plus de 2 s et de plus de 4 s, au bilan (le journal s'arrête à 40)
			if (t - since > 2000.0) {
				++e.trous2s;
			}
			if (t - since > 4000.0) {
				++e.trous4s;
			}
			if (t - since > 1000.0 && e.trousNotes < 40) {
				++e.trousNotes;
				__android_log_print(ANDROID_LOG_INFO, "NkChargement", "trou de %.0f ms entre '%s' et '%s'", t - since,
									e.pompes == 0 ? "debut du chargement" : Name(e.lastPlace), Name(lieu));
			}
			++e.pompes;
			e.lastPlace = lieu;
		}
		e.lastPumpMs = t;

		void *window = nullptr;
		int32 width = 0;
		int32 height = 0;
		NkAndroidPomperFile(Mutation() == 3, &window, &width, &height);
		if (e.callback != nullptr) {
			uint32 a = 0, b = 0, c = 0;
			NkAndroidWaitReport(&a, &b, &c, &e.deliveredLastPump, &e.touchesDeliveredLastPump);
		}

		// l'image de chargement : la fenêtre a changé (taille, ou une autre fenêtre), ou 1 s a passé.
		// (26/12/2026) AVANT : toutes les 250 ms ; sur l'émulateur saturé, chaque échange bloquait le fil (2,5 à 5 s
		// mesurés entre deux pompes de créations de tampons) et le jeu finissait en ANR à cause de l'image elle-même.
		// Désormais 1 s, et le dorsal échange sans attendre l'écran pendant le chargement (intervalle 0).
		// Ligne d'avant : if (changee || t - e.lastFrameMs >= 250.0) {
		if (e.callback != nullptr && window != nullptr && width > 0 && height > 0 && Mutation() != 2) {
			const bool changed = window != e.frameWindow || width != e.frameWidth || height != e.frameHeight;
			if (changed || t - e.lastFrameMs >= 1000.0) {
				if (changed && e.images < 16) {
					__android_log_print(ANDROID_LOG_INFO, "NkChargement", "image de chargement reposee : %dx%d (%s)",
										(int)width, (int)height, Name(lieu));
				}
				e.callback(e.utilisateur, window, width, height);
				e.frameWindow = window;
				e.frameWidth = width;
				e.frameHeight = height;
				e.lastFrameMs = MaintenantMs();
				// (26/12/2026) le temps d'une image de chargement : le bilan dit la plus lente
				if (e.lastFrameMs - t > e.imageLaPlusLenteMs) {
					e.imageLaPlusLenteMs = e.lastFrameMs - t;
				}
				++e.images;
			}
		}
	}

	void NkSetLoadingFrameCallback(NkLoadingFrameCallback callback, void *utilisateur) noexcept {
		if (!NkAndroidWindowThread()) {
			return;
		}
		NkPumpState &e = State();
		const float64 t = MaintenantMs();
		if (callback != nullptr) {
			e.callback = callback;
			e.utilisateur = utilisateur;
			e.startMs = t;
			e.lastFrameMs = t; // l'appelant vient de poser sa première image
			e.frameWindow = nullptr;
			e.frameWidth = 0;
			e.frameHeight = 0;
			e.worstGapMs = 0.0;
			e.worstBefore = nullptr;
			e.worstAfter = nullptr;
			e.lastPlace = nullptr;
			e.pompes = 0;
			e.images = 0;
			NkAndroidWaitReport(&e.touchers0, &e.keyCount0, &e.commandCount0, &e.livres0, &e.touchersRemis0);
			e.deliveredLastPump = e.livres0;
			e.touchesDeliveredLastPump = e.touchersRemis0;
			e.trousNotes = 0;
			e.imageLaPlusLenteMs = 0.0;
			e.trous2s = 0;
			e.trous4s = 0;
			threading::NkSetWaitHook(Mutation() == 1 ? nullptr : &PumpFromWait);
			__android_log_print(ANDROID_LOG_INFO, "NkChargement", "debut du chargement : la pompe veille");
			return;
		}
		if (e.callback == nullptr) {
			return;
		}
		threading::NkSetWaitHook(nullptr);
		// le dernier trou : de la dernière pompe à la fin du chargement
		const float64 since = e.pompes == 0 ? e.startMs : e.lastPumpMs;
		if (t - since > e.worstGapMs) {
			e.worstGapMs = t - since;
			e.worstBefore = e.pompes == 0 ? "debut du chargement" : Name(e.lastPlace);
			e.worstAfter = "fin du chargement";
		}
		__android_log_print(
			ANDROID_LOG_INFO, "NkChargement",
			"fin du chargement : %.0f ms, %u pompes, %u images de chargement (la plus lente %.0f ms), plus "
			"long trou %.0f ms (de '%s' a '%s'), trous de plus de 2 s : %u, de plus de 4 s : %u",
			t - e.startMs, (unsigned)e.pompes, (unsigned)e.images, e.imageLaPlusLenteMs, e.worstGapMs, Name(e.worstBefore),
			Name(e.worstAfter), (unsigned)e.trous2s, (unsigned)e.trous4s);
		// ce que la pompe a gardé loin du jeu, et ce qui lui est arrivé quand même entre la première image et la
		// dernière pompe du chargement (la boucle n'a pas encore tourné : tout événement compté là a touché le jeu en
		// chantier)
		uint32 touchCount = 0, keyCount = 0, commands = 0, touchesDelivered = 0;
		uint64 delivered = 0;
		NkAndroidWaitReport(&touchCount, &keyCount, &commands, &delivered, &touchesDelivered);
		// « touchers remis au jeu avant sa boucle » : la preuve qu'un toucher du chargement n'a pas agi avant la fin ;
		// « autres evenements » : ce que d'autres codes mettent en file pendant le chargement (pas la pompe)
		__android_log_print(
			ANDROID_LOG_INFO, "NkChargement",
			"pendant le chargement : %u touchers consommes, %u touches rendues au systeme, %u commandes "
			"notees ; touchers remis au jeu avant sa boucle : %u ; evenements remis au jeu avant la "
			"boucle : %u",
			(unsigned)(touchCount - e.touchers0), (unsigned)(keyCount - e.keyCount0), (unsigned)(commands - e.commandCount0),
			(unsigned)(e.touchesDeliveredLastPump - e.touchersRemis0), (unsigned)(e.deliveredLastPump - e.livres0));
		e.callback = nullptr;
		e.utilisateur = nullptr;
	}

	bool NkLoadingInProgress() noexcept {
		return NkAndroidWindowThread() && State().callback != nullptr;
	}
#else
	void NkPumpSystemEvents(const char * /*lieu*/) noexcept {
	}

	void NkSetLoadingFrameCallback(NkLoadingFrameCallback /*rappel*/, void * /*utilisateur*/) noexcept {
	}

	bool NkLoadingInProgress() noexcept {
		return false;
	}
#endif
} // namespace nkentseu
