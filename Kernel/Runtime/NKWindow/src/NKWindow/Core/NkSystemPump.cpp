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
	bool NkAndroidFilDeLaFenetre() noexcept;
	// Lit les événements en attente SANS RIEN REMETTRE AU JEU (commandes notées pour la boucle, touchers consommés ;
	// `directe` : la contre-épreuve, les gestionnaires de NKWindow) et rend la fenêtre native vivante et sa taille.
	void NkAndroidPomperFile(bool directe, void **fenetreNative, int32 *width, int32 *height) noexcept;
	// Les compteurs de la pompe (touchers consommés, touches rendues, commandes notées) et les événements remis au jeu.
	void NkAndroidBilanAttente(uint32 *touchers, uint32 *touches, uint32 *commandes, uint64 *livres,
							   uint32 *touchersRemis) noexcept;

	namespace {
		struct NkPumpState {
				NkLoadingFrameCallback callback = nullptr;
				void *utilisateur = nullptr;
				float64 dernierePompeMs = -1.0;
				float64 derniereImageMs = -1.0;
				void *fenetreImage = nullptr; // la fenêtre et la taille de la dernière image de chargement
				int32 largeurImage = 0;
				int32 hauteurImage = 0;
				// le bilan du chargement
				float64 debutMs = 0.0;
				float64 pireTrouMs = 0.0;
				const char *pireAvant = nullptr;
				const char *pireApres = nullptr;
				const char *dernierLieu = nullptr;
				uint32 pompes = 0;
				uint32 images = 0;
				// les compteurs au début du chargement, et les événements remis au jeu à la dernière pompe
				uint32 touchers0 = 0;
				uint32 touches0 = 0;
				uint32 commandes0 = 0;
				uint64 livres0 = 0;
				uint64 livresDernierePompe = 0;
				uint32 touchersRemis0 = 0; // les touchers remis à NKWindow (donc au jeu)
				uint32 touchersRemisDernierePompe = 0;
				uint32 trousNotes = 0;			  // les trous de plus d'une seconde écrits au journal (40 au plus)
				float64 imageLaPlusLenteMs = 0.0; // (26/12/2026) pompe + rappel de l'image de chargement, le plus long
				uint32 trous2s = 0;
				uint32 trous4s = 0;
				int32 mutation = -1; // -1 pas encore lue, 0 aucune, 1 sanspompe, 2 sansreprise, 3 pompedirecte
		};

		// Lu et écrit par le seul fil de la fenêtre (chaque entrée le vérifie d'abord).
		NkPumpState &Etat() noexcept {
			static NkPumpState etat;
			return etat;
		}

		bool Egal(const char *a, const char *b) noexcept {
			while (*a != '\0' && *a == *b) {
				++a;
				++b;
			}
			return *a == *b;
		}

		int32 Mutation() noexcept {
			NkPumpState &e = Etat();
			if (e.mutation < 0) {
				e.mutation = 0;
				char valeur[PROP_VALUE_MAX] = {0};
				if (__system_property_get("debug.nkwindow.mutation", valeur) > 0) {
					if (Egal(valeur, "sanspompe")) {
						e.mutation = 1;
					} else if (Egal(valeur, "sansreprise")) {
						e.mutation = 2;
					} else if (Egal(valeur, "pompedirecte")) {
						e.mutation = 3;
					}
				}
				if (e.mutation != 0) {
					__android_log_print(ANDROID_LOG_INFO, "NkChargement", "contre-epreuve active : %s", valeur);
				}
			}
			return e.mutation;
		}

		float64 MaintenantMs() noexcept {
			return NkChrono::Now().ToMilliseconds();
		}

		const char *Nom(const char *lieu) noexcept {
			return lieu != nullptr ? lieu : "?";
		}

		// Le crochet de NkThreadPool::Join pendant le chargement.
		void PomperDepuisAttente() {
			NkPumpSystemEvents("attente du pool de fils");
		}
	} // namespace

	void NkPumpSystemEvents(const char *lieu) noexcept {
		if (!NkAndroidFilDeLaFenetre()) {
			return;
		}
		NkPumpState &e = Etat();
		if (Mutation() == 1) {
			return;
		}
		const float64 t = MaintenantMs();
		if (e.dernierePompeMs >= 0.0 && t - e.dernierePompeMs < 15.0) {
			return;
		}
		// le bilan : le trou depuis la pompe précédente du chargement
		if (e.callback != nullptr) {
			const float64 depuis = e.pompes == 0 ? e.debutMs : e.dernierePompeMs;
			if (t - depuis > e.pireTrouMs) {
				e.pireTrouMs = t - depuis;
				e.pireAvant = e.pompes == 0 ? "debut du chargement" : Nom(e.dernierLieu);
				e.pireApres = Nom(lieu);
			}
			// chaque trou de plus d'une seconde : où le chargement travaille sans pompe (Android déclare l'ANR à 5 s)
			// (26/12/2026) et le compte des trous de plus de 2 s et de plus de 4 s, au bilan (le journal s'arrête à 40)
			if (t - depuis > 2000.0) {
				++e.trous2s;
			}
			if (t - depuis > 4000.0) {
				++e.trous4s;
			}
			if (t - depuis > 1000.0 && e.trousNotes < 40) {
				++e.trousNotes;
				__android_log_print(ANDROID_LOG_INFO, "NkChargement", "trou de %.0f ms entre '%s' et '%s'", t - depuis,
									e.pompes == 0 ? "debut du chargement" : Nom(e.dernierLieu), Nom(lieu));
			}
			++e.pompes;
			e.dernierLieu = lieu;
		}
		e.dernierePompeMs = t;

		void *fenetre = nullptr;
		int32 width = 0;
		int32 height = 0;
		NkAndroidPomperFile(Mutation() == 3, &fenetre, &width, &height);
		if (e.callback != nullptr) {
			uint32 a = 0, b = 0, c = 0;
			NkAndroidBilanAttente(&a, &b, &c, &e.livresDernierePompe, &e.touchersRemisDernierePompe);
		}

		// l'image de chargement : la fenêtre a changé (taille, ou une autre fenêtre), ou 1 s a passé.
		// (26/12/2026) AVANT : toutes les 250 ms ; sur l'émulateur saturé, chaque échange bloquait le fil (2,5 à 5 s
		// mesurés entre deux pompes de créations de tampons) et le jeu finissait en ANR à cause de l'image elle-même.
		// Désormais 1 s, et le dorsal échange sans attendre l'écran pendant le chargement (intervalle 0).
		// Ligne d'avant : if (changee || t - e.derniereImageMs >= 250.0) {
		if (e.callback != nullptr && fenetre != nullptr && width > 0 && height > 0 && Mutation() != 2) {
			const bool changee = fenetre != e.fenetreImage || width != e.largeurImage || height != e.hauteurImage;
			if (changee || t - e.derniereImageMs >= 1000.0) {
				if (changee && e.images < 16) {
					__android_log_print(ANDROID_LOG_INFO, "NkChargement", "image de chargement reposee : %dx%d (%s)",
										(int)width, (int)height, Nom(lieu));
				}
				e.callback(e.utilisateur, fenetre, width, height);
				e.fenetreImage = fenetre;
				e.largeurImage = width;
				e.hauteurImage = height;
				e.derniereImageMs = MaintenantMs();
				// (26/12/2026) le temps d'une image de chargement : le bilan dit la plus lente
				if (e.derniereImageMs - t > e.imageLaPlusLenteMs) {
					e.imageLaPlusLenteMs = e.derniereImageMs - t;
				}
				++e.images;
			}
		}
	}

	void NkSetLoadingFrameCallback(NkLoadingFrameCallback callback, void *utilisateur) noexcept {
		if (!NkAndroidFilDeLaFenetre()) {
			return;
		}
		NkPumpState &e = Etat();
		const float64 t = MaintenantMs();
		if (callback != nullptr) {
			e.callback = callback;
			e.utilisateur = utilisateur;
			e.debutMs = t;
			e.derniereImageMs = t; // l'appelant vient de poser sa première image
			e.fenetreImage = nullptr;
			e.largeurImage = 0;
			e.hauteurImage = 0;
			e.pireTrouMs = 0.0;
			e.pireAvant = nullptr;
			e.pireApres = nullptr;
			e.dernierLieu = nullptr;
			e.pompes = 0;
			e.images = 0;
			NkAndroidBilanAttente(&e.touchers0, &e.touches0, &e.commandes0, &e.livres0, &e.touchersRemis0);
			e.livresDernierePompe = e.livres0;
			e.touchersRemisDernierePompe = e.touchersRemis0;
			e.trousNotes = 0;
			e.imageLaPlusLenteMs = 0.0;
			e.trous2s = 0;
			e.trous4s = 0;
			threading::NkSetWaitHook(Mutation() == 1 ? nullptr : &PomperDepuisAttente);
			__android_log_print(ANDROID_LOG_INFO, "NkChargement", "debut du chargement : la pompe veille");
			return;
		}
		if (e.callback == nullptr) {
			return;
		}
		threading::NkSetWaitHook(nullptr);
		// le dernier trou : de la dernière pompe à la fin du chargement
		const float64 depuis = e.pompes == 0 ? e.debutMs : e.dernierePompeMs;
		if (t - depuis > e.pireTrouMs) {
			e.pireTrouMs = t - depuis;
			e.pireAvant = e.pompes == 0 ? "debut du chargement" : Nom(e.dernierLieu);
			e.pireApres = "fin du chargement";
		}
		__android_log_print(
			ANDROID_LOG_INFO, "NkChargement",
			"fin du chargement : %.0f ms, %u pompes, %u images de chargement (la plus lente %.0f ms), plus "
			"long trou %.0f ms (de '%s' a '%s'), trous de plus de 2 s : %u, de plus de 4 s : %u",
			t - e.debutMs, (unsigned)e.pompes, (unsigned)e.images, e.imageLaPlusLenteMs, e.pireTrouMs, Nom(e.pireAvant),
			Nom(e.pireApres), (unsigned)e.trous2s, (unsigned)e.trous4s);
		// ce que la pompe a gardé loin du jeu, et ce qui lui est arrivé quand même entre la première image et la
		// dernière pompe du chargement (la boucle n'a pas encore tourné : tout événement compté là a touché le jeu en
		// chantier)
		uint32 touchers = 0, touches = 0, commandes = 0, touchersRemis = 0;
		uint64 livres = 0;
		NkAndroidBilanAttente(&touchers, &touches, &commandes, &livres, &touchersRemis);
		// « touchers remis au jeu avant sa boucle » : la preuve qu'un toucher du chargement n'a pas agi avant la fin ;
		// « autres evenements » : ce que d'autres codes mettent en file pendant le chargement (pas la pompe)
		__android_log_print(
			ANDROID_LOG_INFO, "NkChargement",
			"pendant le chargement : %u touchers consommes, %u touches rendues au systeme, %u commandes "
			"notees ; touchers remis au jeu avant sa boucle : %u ; evenements remis au jeu avant la "
			"boucle : %u",
			(unsigned)(touchers - e.touchers0), (unsigned)(touches - e.touches0), (unsigned)(commandes - e.commandes0),
			(unsigned)(e.touchersRemisDernierePompe - e.touchersRemis0), (unsigned)(e.livresDernierePompe - e.livres0));
		e.callback = nullptr;
		e.utilisateur = nullptr;
	}

	bool NkChargementEnCours() noexcept {
		return NkAndroidFilDeLaFenetre() && Etat().callback != nullptr;
	}
#else
	void NkPumpSystemEvents(const char * /*lieu*/) noexcept {
	}

	void NkSetLoadingFrameCallback(NkLoadingFrameCallback /*rappel*/, void * /*utilisateur*/) noexcept {
	}

	bool NkChargementEnCours() noexcept {
		return false;
	}
#endif
} // namespace nkentseu
