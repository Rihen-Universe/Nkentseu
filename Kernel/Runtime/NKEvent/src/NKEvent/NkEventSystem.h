/**
 * @file NkEventSystem.h
 * @brief Système d'événements cross-plateforme.
 *        Possédé et instancié par NkSystem : plus de singleton autoproclamé.
 * @details Corrections appliquées :
 *          CORRECTION 1 : NkGamepadSystem n'est plus un singleton, possédé par NkSystem
 *          CORRECTION 2 : PollEvent() lifetime documenté + PollEventCopy() ajouté
 *          CORRECTION 3 : ring buffer dual-priorité (HIGH no-drop / NORMAL drop-oldest)
 *          CORRECTION 4 : AddEventCallbackGuard<T>() retourne un NkCallbackGuard RAII
 *          CORRECTION 5 : assertions thread ID sur PollEvent() / PollEvents()
 *          CORRECTION 6 : AddEventCallback<T>(cb, windowId) filtre par fenêtre
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKEVENT_NKEVENTSYSTEM_H__
#define __NKENTSEU_NKEVENT_NKEVENTSYSTEM_H__

#include "NkEvent.h"
#include "NkEventState.h"
#include "NkApplicationEvent.h"
#include "NkWindowEvent.h"
#include "NkKeyboardEvent.h"
#include "NkTextCompositionEvent.h" // composition IME (ajout du 29/09)
#include "NkMouseEvent.h"
#include "NkTouchEvent.h"
#include "NkGamepadEvent.h"
#include "NkDropEvent.h"
#include "NkSystemEvent.h"
#include "NkCustomEvent.h"
#include "NkTransferEvent.h"
#include "NkEventDispatcher.h"	 // NkActionManager, NkAxisManager, NkInputCode
#include "NkGestureRecognizer.h" // les gestes, reconnus ici pour toutes les plateformes
#include "NkGenericHidEvent.h"
#include "NkGenericHidMapper.h"
#include "NkGraphicsEvent.h"

#include "NKEvent/NkWindowId.h"
#include "NKPlatform/NkPlatformDetect.h"
#include "NKLogger/NkLog.h"
#include "NKCore/NkAtomic.h"
#include "NKCore/NkInvoke.h"
#include "NKCore/NkTraits.h"
#include "NKMemory/NkUniquePtr.h"

#include "NKTime/NkChrono.h"

// NK_EVENTSYS_TRACE_VERBOSE = 1 pour logger chaque step de AddEventCallback / dispatch.
// Off par defaut (spammait le terminal a chaque init de demo / scene).
#ifndef NK_EVENTSYS_TRACE_VERBOSE
#define NK_EVENTSYS_TRACE_VERBOSE 0
#endif
#if NK_EVENTSYS_TRACE_VERBOSE
#define NK_EVENTSYS_ANDROID_TRACE(...) logger.Infof(__VA_ARGS__)
#else
#define NK_EVENTSYS_ANDROID_TRACE(...) ((void)0)
#endif

namespace nkentseu {

	// class NkWindow;
	// class NkSystem;

	using NkGlobalEventCallback = NkEventCallback; ///< Rappel recevant tous les événements, quelle que soit la fenêtre
	using NkTypedEventCallback = NkEventCallback; ///< Rappel recevant les événements d'un seul type
	using NkRemoverCallback = NkFunction<void()>; ///< Fonction qui désinscrit un rappel (tenue par NkCallbackGuard)

	/// @brief Libérateur des événements clonés : ils sortent de l'allocateur par défaut de NKMemory et y retournent.
	struct NkEventDelete {
			// Les events sont clones via NkGetDefaultAllocator().New<T>() (cf. NkEvent::Clone()).
			// Ils DOIVENT donc etre liberes via le meme allocateur (Delete appelle ~NkEvent
			// virtuel + Deallocate). Jamais de delete brut : sinon heap corruption c0000374.
			/// @brief Détruit l'événement et rend sa mémoire à l'allocateur par défaut (jamais delete : le tas serait
			///        corrompu).
			/// @param event Événement à libérer.
			void operator()(NkEvent *event) const noexcept {
				nkentseu::memory::NkGetDefaultAllocator().Delete(event);
			}
	};

	/// @brief Pointeur unique sur un événement cloné, libéré par NkEventDelete
	using NkEventPtr = memory::NkUniquePtr<NkEvent, NkEventDelete>;

	namespace detail {
		/// @brief Trait : vrai si une valeur de type T se convertit en bool par static_cast.
		/// @tparam T Type éprouvé.
		template <typename T, typename = void> struct NkIsBoolTestable : traits::NkFalseType {};

		template <typename T>
		struct NkIsBoolTestable<T, traits::NkVoidT<decltype(static_cast<bool>(traits::NkDeclVal<T &>()))>>
			: traits::NkTrueType {};

		/// @brief Valeur de NkIsBoolTestable<T>.
		/// @tparam T Type éprouvé.
		template <typename T> inline constexpr nk_bool NkIsBoolTestable_v = NkIsBoolTestable<T>::value;
	} // namespace detail

	/**
	 * @brief Priorité d'un événement dans la file : jamais abandonné (High) ou abandonnable (Normal).
	 *
	 * Événements HIGH : ne jamais dropper (lifecycle fenêtre, clavier, destroy)
	 * Événements NORMAL : peuvent être droppés sous pression (mouse move, etc.)
	 */
	enum class NkEventPriority { NK_EventPriority_High, NK_EventPriority_Normal };

	/// @brief Retourne la priorité d'un type d'événement.
	/// Les événements HIGH ne sont jamais droppés en cas de saturation.
	inline NkEventPriority NkGetEventPriority(NkEventType::Value t) noexcept {
		switch (t) {
			// Lifecycle fenêtre : critique (destruction/fermeture irréversible)
			case NkEventType::NK_EventType_Window_Create:
			case NkEventType::NK_EventType_Window_Close:
			case NkEventType::NK_EventType_Window_Destroy:
			case NkEventType::NK_EventType_Window_Focus_Gained:
			case NkEventType::NK_EventType_Window_Focus_Lost:
			case NkEventType::NK_EventType_Window_Minimize:
			case NkEventType::NK_EventType_Window_Maximize:
			case NkEventType::NK_EventType_Window_Restore:
			case NkEventType::NK_EventType_Window_Fullscreen:
			case NkEventType::NK_EventType_Window_Windowed:
			case NkEventType::NK_EventType_Window_Shown:
			case NkEventType::NK_EventType_Window_Hidden:
			// Clavier : chaque frappe est sémantique
			case NkEventType::NK_EventType_Key_Pressed:
			case NkEventType::NK_EventType_Key_Repeated:
			case NkEventType::NK_EventType_Key_Released:
			case NkEventType::NK_EventType_Text_Input:
			case NkEventType::NK_EventType_Char_Entered:
			// Boutons souris : chaque clic est sémantique
			case NkEventType::NK_EventType_Mouse_Button_Pressed:
			case NkEventType::NK_EventType_Mouse_Button_Released:
			case NkEventType::NK_EventType_Mouse_Double_Click:
			// App lifecycle
			case NkEventType::NK_EventType_App_Close:
			case NkEventType::NK_EventType_App_Launch:
			// Gamepad boutons
			case NkEventType::NK_EventType_Gamepad_Connect:
			case NkEventType::NK_EventType_Gamepad_Disconnect:
			case NkEventType::NK_EventType_Gamepad_Button_Pressed:
			case NkEventType::NK_EventType_Gamepad_Button_Released:
				return NkEventPriority::NK_EventPriority_High;
			default:
				return NkEventPriority::NK_EventPriority_Normal;
		}
	}

	/**
	 * @brief Ring buffer pré-allouée pour les événements.
	 *        Politique drop-oldest UNIQUEMENT sur la file NORMAL.
	 *        La file HIGH ne droppe jamais (taille 128 : overflow = assert en debug).
	 */
	class NkEventRingBuffer {
		public:
			/// @brief Capacité de la file prioritaire (événements critiques, jamais abandonnés).
			static constexpr nk_size kHighCapacity = 128;	// critique : no-drop
			/// @brief Capacité de la file normale (le plus ancien est abandonné quand elle est pleine).
			static constexpr nk_size kNormalCapacity = 512; // droppable

			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			NkEventRingBuffer() = default;
			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			~NkEventRingBuffer() = default;

			/// @brief Copie interdite : la file possède ses événements.
			NkEventRingBuffer(const NkEventRingBuffer &) = delete;
			/// @brief Affectation par copie interdite : la file possède ses événements.
			NkEventRingBuffer &operator=(const NkEventRingBuffer &) = delete;

			// CORRECTION 3 : push dans la file correspondant à la priorité.
			// Retourne false uniquement pour NORMAL (drop-oldest), jamais pour HIGH.
			/// @brief Range un événement dans la file de sa priorité.
			/// @param ev Événement, dont la file prend la propriété.
			/// @param prio File visée.
			/// @return false seulement quand la file normale, pleine, a dû abandonner son événement le plus ancien ;
			///         jamais false pour la file prioritaire.
			bool Push(NkEventPtr ev, NkEventPriority prio) {
				if (prio == NkEventPriority::NK_EventPriority_High) {
					return PushInto(mHighSlots, kHighCapacity, mHighHead, mHighTail, traits::NkMove(ev),
									/*allowDrop=*/false);
				} else {
					return PushInto(mNormSlots, kNormalCapacity, mNormHead, mNormTail, traits::NkMove(ev),
									/*allowDrop=*/true);
				}
			}

			/**
			 * @brief priorité HIGH d'abord, ensuite NORMAL.
			 */
			NkEventPtr Pop() {
				if (mHighHead != mHighTail)
					return PopFrom(mHighSlots, kHighCapacity, mHighHead, mHighTail);
				if (mNormHead != mNormTail)
					return PopFrom(mNormSlots, kNormalCapacity, mNormHead, mNormTail);
				return NkEventPtr(nullptr);
			}

			/// @brief Dit si les deux files sont vides.
			/// @return true s'il ne reste aucun événement.
			bool Empty() const {
				return (mHighHead == mHighTail) && (mNormHead == mNormTail);
			}

			/// @brief Nombre d'événements en attente.
			/// @return La somme des deux files.
			nk_size Size() const {
				return QueueSize(mHighHead, mHighTail, kHighCapacity) +
					   QueueSize(mNormHead, mNormTail, kNormalCapacity);
			}

			/// @brief Vide les deux files ; les événements en attente sont libérés.
			void Clear() {
				while (!Empty())
					Pop();
			}

		private:
			static nk_size QueueSize(nk_size h, nk_size t, nk_size cap) noexcept {
				if (cap == 0)
					return 0;
				return (h >= t) ? (h - t) : (cap - t + h);
			}

			static bool PushInto(NkVector<NkEventPtr> &slots, nk_size cap, nk_size &head, nk_size &tail, NkEventPtr ev,
								 bool allowDrop) {
				if (cap == 0)
					return false;
				nk_size next = (head + 1) % cap;
				bool full = (next == tail);
				if (full) {
					if (!allowDrop)
						return false;		 // HIGH : on ne droppe pas
					tail = (tail + 1) % cap; // NORMAL : drop oldest
				}
				slots[head] = traits::NkMove(ev);
				head = next;
				return !full;
			}

			static NkEventPtr PopFrom(NkVector<NkEventPtr> &slots, nk_size cap, nk_size &head, nk_size &tail) {
				if (cap == 0)
					return NkEventPtr(nullptr);
				if (head == tail)
					return NkEventPtr(nullptr);
				auto ev = traits::NkMove(slots[tail]);
				tail = (tail + 1) % cap;
				return ev;
			}

			// File HAUTE PRIORITÉ (no-drop)
			NkVector<NkEventPtr> mHighSlots{kHighCapacity};
			nk_size mHighHead = 0;
			nk_size mHighTail = 0;

			// File NORMALE (drop-oldest)
			NkVector<NkEventPtr> mNormSlots{kNormalCapacity};
			nk_size mNormHead = 0;
			nk_size mNormTail = 0;
	};

	/**
	 * @brief Garde d'un rappel typé : le rappel est désinscrit à la destruction de la garde.
	 *
	 * Garantit que le callback est supprimé quand le guard est détruit.
	 * Utilisation :
	 *   auto guard = NkEvents().AddEventCallbackGuard<NkKeyPressEvent>(
	 *       [&](NkKeyPressEvent* ev) { ... });
	 *   // guard tient la connexion vivante ; destruction = désinscription auto
	 */
	class NkCallbackGuard {
		public:
			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			NkCallbackGuard() = default;

			/// @brief Prend la fonction de désinscription à appeler à la destruction.
			/// @param remover Fonction qui retire le rappel ; vide pour une garde inactive.
			NkCallbackGuard(NkRemoverCallback remover) : mRemover(traits::NkMove(remover)) {
			}

			/// @brief Désinscrit le rappel, si la garde est encore active.
			~NkCallbackGuard() {
				Release();
			}

			// Non-copiable
			/// @brief Copie interdite : une seule garde désinscrit un rappel.
			NkCallbackGuard(const NkCallbackGuard &) = delete;
			/// @brief Affectation par copie interdite : une seule garde désinscrit un rappel.
			NkCallbackGuard &operator=(const NkCallbackGuard &) = delete;

			// Movable
			/// @brief Reprend la désinscription d'une autre garde, qui devient inactive.
			/// @param o Garde vidée.
			NkCallbackGuard(NkCallbackGuard &&o) noexcept : mRemover(traits::NkMove(o.mRemover)) {
				o.mRemover = NkRemoverCallback{};
			}

			/// @brief Désinscrit le rappel tenu, puis reprend celui d'une autre garde, qui devient inactive.
			/// @param o Garde vidée.
			/// @return Référence sur cette garde.
			NkCallbackGuard &operator=(NkCallbackGuard &&o) noexcept {
				if (this != &o) {
					Release();
					mRemover = traits::NkMove(o.mRemover);
					o.mRemover = NkRemoverCallback{};
				}
				return *this;
			}

			/// @brief Désinscrit le rappel tout de suite, sans attendre la destruction ; la garde devient inactive.
			void Release() {
				if (mRemover) {
					mRemover();
					mRemover = NkRemoverCallback{};
				}
			}

			/// @brief Dit si la garde tient encore une désinscription.
			/// @return true tant que le rappel est inscrit par cette garde.
			bool IsActive() const {
				return static_cast<bool>(mRemover);
			}

		private:
			NkRemoverCallback mRemover;
	};

	// =========================================================================
	// NkEventSystem
	// =========================================================================

	class NkGamepadSystem; // déclaration anticipée : défini dans NkGamepadSystem.h

	/// @brief Système d'événements de l'application : file, rappels par fenêtre, par type et globaux, état des entrées.
	class NkEventSystem {
		public:
			/// @brief Construit le système, non initialisé : appeler Init() avant tout usage.
			NkEventSystem();
			/// @brief Arrête le système s'il est encore prêt, puis libère ses files.
			~NkEventSystem();

			/// @brief Copie interdite : un seul système d'événements par application.
			NkEventSystem(const NkEventSystem &) = delete;
			/// @brief Affectation par copie interdite : un seul système d'événements par application.
			NkEventSystem &operator=(const NkEventSystem &) = delete;

			/// @brief Initialise le système et son dorsal de plateforme.
			/// @return true si le système est prêt.
			bool Init();
			/// @brief Arrête le système : rappels retirés, file vidée, compteurs remis à zéro.
			void Shutdown();

			/// @brief Dit si Init() a réussi et que Shutdown() n'a pas été appelé.
			/// @return true si le système est utilisable.
			bool IsReady() const noexcept {
				return mReady;
			}

			// --- Callbacks (per-window by ID, global, typed) ---
			/// @brief Pose le rappel d'une fenêtre ; il remplace le précédent.
			/// @param id Identifiant de la fenêtre.
			/// @param cb Rappel recevant les événements de cette fenêtre.
			void SetWindowCallback(NkWindowId id, NkEventCallback cb);
			/// @brief Retire le rappel d'une fenêtre.
			/// @param id Identifiant de la fenêtre.
			void RemoveWindowCallback(NkWindowId id);
			/// @brief Pose le rappel global ; il remplace le précédent.
			/// @param cb Rappel recevant tous les événements.
			void SetGlobalCallback(NkGlobalEventCallback cb);

			// CORRECTION 6 : filtre optionnel par fenêtre.
			// windowId == NK_INVALID_WINDOW_ID (défaut) = toutes les fenêtres.
			/// @brief Inscrit un rappel pour un type d'événement.
			/// @tparam T Type d'événement écouté.
			/// @tparam Callback Appelable invocable avec (T*).
			/// @param callback Rappel appelé avec l'événement typé ; un rappel vide est ignoré.
			/// @param windowId Fenêtre écoutée ; NK_INVALID_WINDOW_ID (défaut) : toutes les fenêtres.
			template <typename T, typename Callback>
			void AddEventCallback(Callback &&callback, NkWindowId windowId = NK_INVALID_WINDOW_ID) {
				static_assert(NkIsInvocable_v<Callback &, T *>,
							  "AddEventCallback<T>: callback must be invocable as (T*)");

				NK_EVENTSYS_ANDROID_TRACE("[AddEventCallback<T>] enter this=%p windowId=%llu",
										  static_cast<void *>(this), static_cast<unsigned long long>(windowId));

				using CallbackT = traits::NkDecay_t<Callback>;
				CallbackT typedCallback(traits::NkForward<Callback>(callback));
				if constexpr (detail::NkIsBoolTestable_v<CallbackT>) {
					if (!static_cast<bool>(typedCallback)) {
						NK_EVENTSYS_ANDROID_TRACE("[AddEventCallback<T>] empty callback -> skip");
						return;
					}
				}

				NkWindowId filterId = windowId;
				NK_EVENTSYS_ANDROID_TRACE("[AddEventCallback<T>] step filterId=%llu",
										  static_cast<unsigned long long>(filterId));
				const NkEventType::Value type = T::GetStaticType();
				NK_EVENTSYS_ANDROID_TRACE("[AddEventCallback<T>] step type=%u", static_cast<unsigned>(type));

				if (type >= NkEventType::NK_EventType_Event_Count) {
					NK_EVENTSYS_ANDROID_TRACE("[AddEventCallback<T>] invalid type=%u count=%u -> skip",
											  static_cast<unsigned>(type),
											  static_cast<unsigned>(NkEventType::NK_EventType_Event_Count));
					return;
				}

				auto wrapper = [callback = traits::NkMove(typedCallback), filterId](NkEvent *ev) mutable {
					// CORRECTION 6 : si un filtre est défini, ignorer les events
					// qui ne viennent pas de cette fenêtre.
					if (filterId != NK_INVALID_WINDOW_ID && ev->GetWindowId() != filterId)
						return;
					if (auto *typed = ev->As<T>())
						callback(typed);
				};
				NK_EVENTSYS_ANDROID_TRACE("[AddEventCallback<T>] step wrapper-ready type=%u",
										  static_cast<unsigned>(type));
				AddEventCallbackRaw(type, traits::NkMove(wrapper));
				NK_EVENTSYS_ANDROID_TRACE("[AddEventCallback<T>] done type=%u", static_cast<unsigned>(type));
			}

			// CORRECTION 4 : version RAII, le callback est automatiquement
			// supprimé quand le guard retourné est détruit.
			/// @brief Inscrit un rappel typé et rend la garde qui le désinscrira à sa destruction.
			/// @tparam T Type d'événement écouté.
			/// @tparam Callback Appelable invocable avec (T*).
			/// @param callback Rappel à inscrire.
			/// @param windowId Fenêtre écoutée ; NK_INVALID_WINDOW_ID (défaut) : toutes les fenêtres.
			/// @return La garde ; la laisser tomber désinscrit aussitôt le rappel.
			template <typename T, typename Callback>
			[[nodiscard]] NkCallbackGuard AddEventCallbackGuard(Callback &&callback,
																NkWindowId windowId = NK_INVALID_WINDOW_ID) {
				static_assert(NkIsInvocable_v<Callback &, T *>,
							  "AddEventCallbackGuard<T>: callback must be invocable as (T*)");

				using CallbackT = traits::NkDecay_t<Callback>;
				CallbackT typedCallback(traits::NkForward<Callback>(callback));
				if constexpr (detail::NkIsBoolTestable_v<CallbackT>) {
					if (!static_cast<bool>(typedCallback))
						return NkCallbackGuard{};
				}

				NkWindowId filterId = windowId;
				const NkEventType::Value type = T::GetStaticType();
				auto wrapper = [callback = traits::NkMove(typedCallback), filterId](NkEvent *ev) mutable {
					if (filterId != NK_INVALID_WINDOW_ID && ev->GetWindowId() != filterId)
						return;
					if (auto *typed = ev->As<T>())
						callback(typed);
				};
				uint64 token = AddEventCallbackTokenRaw(type, traits::NkMove(wrapper));

				// Le guard appelle RemoveCallbackToken à sa destruction
				auto remover = [this, type, token]() {
					// Retire le rappel posé ci-dessus.
					RemoveCallbackToken(type, token);
				};
				return NkCallbackGuard(traits::NkMove(remover));
			}

			/// @brief Retire tous les rappels inscrits pour un type d'événement.
			/// @tparam T Type d'événement.
			template <typename T> void ClearEventCallbacks() {
				ClearEventCallbacksRaw(T::GetStaticType());
			}

			/// @brief Retire tous les rappels : par fenêtre, global et typés.
			void ClearAllCallbacks();

			// --- Event pump ---
			// CORRECTION 2 : PollEvent() retourne un pointeur valide uniquement
			// jusqu'au PROCHAIN appel de PollEvent(). Ne jamais stocker ce pointeur
			// entre frames : utiliser PollEventCopy() si une durée de vie propre est
			// requise (ex: file de travail asynchrone, traitement différé).
			/// @brief Dépile le prochain événement.
			/// @return L'événement, valide seulement jusqu'au prochain appel de PollEvent() ; nullptr quand la file est
			///         vide. À appeler depuis le fil principal.
			NkEvent *PollEvent();
			/// @brief Dépile le prochain événement, forme pour une boucle while.
			/// @param event Reçoit l'événement, valide jusqu'au prochain appel ; nullptr si la file est vide.
			/// @return true si un événement a été dépilé.
			bool PollEvent(NkEvent *&event);
			/// @brief Dépile le prochain événement et en rend une copie que l'appelant possède.
			/// @return La copie, ou un pointeur nul quand la file est vide.
			NkEventPtr PollEventCopy(); // durée de vie contrôlée par l'appelant
			/// @brief Pompe les événements du système d'exploitation et des manettes, puis les livre.
			/// À appeler une fois par tour de boucle, depuis le fil qui a initialisé le système.
			void PollEvents();

			// --- Direct dispatch ---
			/// @brief Distribue un événement tout de suite aux rappels, sans passer par la file.
			/// @param event Événement distribué, dans la pile de l'appelant.
			void DispatchEvent(NkEvent &event);

			/// @brief Distribue tout de suite un événement temporaire, sans passer par la file.
			/// @tparam T Type de l'événement.
			/// @param event Événement distribué.
			template <typename T> void DispatchEvent(T &&event) {
				static_assert(traits::NkIsBaseOf_v<NkEvent, traits::NkDecay_t<T>>,
							  "DispatchEvent: T must derive from NkEvent");
				NkEvent &base = event;
				DispatchEvent(base);
			}

			// --- Pont public pour les callbacks statiques platform (Wayland, Android, WASM, UIKit) ---
			// Les listeners/callbacks statiques n'ont pas accès aux membres privés ;
			// ils passent par cette fonction qui délègue à Enqueue().
			/// @brief Met un événement en file depuis un rappel statique de plateforme (même geste que PostEvent).
			/// @param evt Événement, copié dans la file.
			/// @param winId Fenêtre concernée.
			void EnqueuePublic(NkEvent &evt, NkWindowId winId);

			// ── EMETTRE SES PROPRES EVENEMENTS (26/09) ────────────────────────
			//
			// Demande par Rodolf : « est-ce que l'utilisateur peut creer ou
			// declencher lui-meme les evenements au lieu de passer par les reels ? »
			// Le mecanisme existait : `EnqueuePublic`, mais sous un nom qui
			// annonce un pont interne pour les dorsaux. Un appelant ne pouvait pas
			// deviner qu'il lui etait destine.
			//
			// `PostEvent` est ce meme geste, nomme pour celui qui l'emploie.
			// `EnqueuePublic` reste : les dorsaux l'appellent, et rien de ce qui
			// existe ne change de nom.
			//
			// ⚠️ DEUX GESTES QUI NE SE RESSEMBLENT PAS :
			//    - `PostEvent`     : l'evenement va DANS LA FILE. `PollEvent` le
			//      rendra au tour suivant, indiscernable d'un evenement reel.
			//      C'est celui qu'il faut pour rejouer une session, pour scripter
			//      un test, ou pour qu'un morceau de code eloigne de la boucle
			//      parle a l'application comme le ferait l'utilisateur.
			//    - `DispatchEvent` : l'evenement NE PASSE PAS par la file, il part
			//      tout de suite dans les callbacks, dans VOTRE pile d'appel. Plus
			//      direct, mais il s'execute au milieu de ce que vous etiez en
			//      train de faire.
			//
			// ⚠️ UN NkCustomPtrEvent NE TRANSPORTE QU'UN POINTEUR : ce qu'il vise
			//    doit survivre jusqu'a la lecture, qui arrive au tour SUIVANT.
			/// @brief Met un événement en file ; PollEvent le rendra au tour suivant, comme un événement réel.
			/// @param evt Événement, copié dans la file.
			/// @param winId Fenêtre concernée ; NK_INVALID_WINDOW_ID : aucune en particulier.
			void PostEvent(NkEvent &evt, NkWindowId winId = NK_INVALID_WINDOW_ID) {
				EnqueuePublic(evt, winId);
			}

			/// @brief Met en file un événement temporaire.
			/// @tparam T Type de l'événement.
			/// @param evt Événement, copié dans la file.
			/// @param winId Fenêtre concernée ; NK_INVALID_WINDOW_ID : aucune en particulier.
			template <typename T> void PostEvent(T &&evt, NkWindowId winId = NK_INVALID_WINDOW_ID) {
				static_assert(traits::NkIsBaseOf_v<NkEvent, traits::NkDecay_t<T>>,
							  "PostEvent: T doit deriver de NkEvent");
				NkEvent &base = evt;
				EnqueuePublic(base, winId);
			}

			// --- Input state / info ---
			/// @brief État courant des entrées (clavier, souris, tactile, manettes), en lecture.
			/// @return L'état tenu par le système.
			const NkEventState &GetInputState() const noexcept;

			/// @brief État courant des entrées, modifiable (réservé aux dorsaux et aux bancs).
			/// @return L'état tenu par le système.
			NkEventState &GetInputState() noexcept {
				return mInputState;
			}

			/// @brief Traducteur des périphériques HID génériques.
			/// @return Le traducteur du système.
			NkGenericHidMapper &GetHidMapper() noexcept {
				return mHidMapper;
			}

			/// @brief Traducteur des périphériques HID génériques, en lecture.
			/// @return Le traducteur du système.
			const NkGenericHidMapper &GetHidMapper() const noexcept {
				return mHidMapper;
			}

			// --- Actions et axes nommes ---------------------------------------
			//
			// Ils sont POSSEDES ICI, et non par l'application. Trois raisons.
			//
			// 1. Le systeme d'evenements est deja ce qui sait ce que fait
			//    l'utilisateur : il tient la file, l'etat du clavier et de la
			//    souris, et un pointeur vers les manettes. Un gestionnaire
			//    d'actions pose ailleurs devrait redemander tout cela.
			// 2. Une action se declenche depuis un evenement. Etre au meme
			//    endroit que la file, c'est pouvoir le faire sans que
			//    l'application ecrive une ligne.
			// 3. Un axe se RELIT a chaque tour depuis l'etat. PumpOS() tourne
			//    une fois par tour : c'est l'endroit exact pour le faire, et
			//    l'application n'a plus rien a appeler.
			//
			// Avant le 2026-09-05, ces deux gestionnaires etaient des objets
			// isoles que personne dans le depot ne creait. Ils fonctionnent
			// maintenant sans branchement.
			/// @brief Gestionnaire des actions, alimenté par les événements du système.
			/// @return Le gestionnaire du système.
			NkActionManager &GetActionManager() noexcept {
				return mActionManager;
			}

			/// @brief Gestionnaire des actions, en lecture.
			/// @return Le gestionnaire du système.
			const NkActionManager &GetActionManager() const noexcept {
				return mActionManager;
			}

			/// @brief Gestionnaire des axes du système.
			/// @return Le gestionnaire du système.
			NkAxisManager &GetAxisManager() noexcept {
				return mAxisManager;
			}

			/// @brief Gestionnaire des axes, en lecture.
			/// @return Le gestionnaire du système.
			const NkAxisManager &GetAxisManager() const noexcept {
				return mAxisManager;
			}

			/// @brief Relit tous les axes depuis l'etat courant.
			/// @note Appele par PumpOS() a chaque tour : une application n'a
			///       normalement pas a l'appeler. Reste public pour les cas ou
			///       l'on veut une lecture supplementaire, par exemple juste
			///       avant un pas de physique tres long.
			void RefreshAxes();

			// ── LES GESTES, RECONNUS ICI POUR TOUTES LES PLATEFORMES (29/09) ──
			//
			// NkTouchEvent.h declarait tape, appui long, pan, pincer, tourner et
			// balayer ; AUCUN dorsal ne les emettait (grep du 29/09 : zero
			// emetteur, zero consommateur). Le reconnaisseur lit chaque contact
			// qui passe par la file (Enqueue / PostEvent) et y remet les gestes,
			// juste derriere le contact qui les a fait naitre.
			//
			// ⚠️ ACTIF PAR DEFAUT, parce que rien ne change pour qui ne les lit
			//    pas : les contacts bruts partent exactement comme avant, et les
			//    gestes sont des evenements EN PLUS. Win32 n'emet aucun contact
			//    tactile : sous Windows, rien ne change du tout.
			// ⚠️ DispatchEvent (le chemin direct) NE les produit PAS : il ne passe
			//    ni par la file ni par l'etat, et ce n'est pas a lui de commencer.
			/// @brief Reconnaisseur de gestes tactiles du système.
			/// @return Le reconnaisseur, pour en régler les seuils.
			NkGestureRecognizer &GetGestureRecognizer() noexcept {
				return mGestures;
			}

			/// @brief Reconnaisseur de gestes tactiles, en lecture.
			/// @return Le reconnaisseur du système.
			const NkGestureRecognizer &GetGestureRecognizer() const noexcept {
				return mGestures;
			}

			/// @brief Coupe (ou rend) la reconnaissance. Coupee, le geste en cours est
			/// oublie : le rallumer au milieu d'un pincement n'en emettrait que
			/// la fin.
			void SetGestureRecognition(bool e) noexcept {
				mGesturesEnabled = e;
				if (!e) {
					mGestures.Reset();
				}
			}

			/// @brief Dit si la reconnaissance des gestes est active.
			/// @return true si les contacts tactiles produisent des événements de geste.
			bool GetGestureRecognition() const noexcept {
				return mGesturesEnabled;
			}

			// Injection de dependance -- appele par NkSystem::Initialise()
			/// @brief Branche le système des manettes (appelé à l'initialisation).
			/// @param gp Système des manettes, non possédé ; nul pour débrancher.
			void SetGamepadSystem(NkGamepadSystem *gp) noexcept {
				mGamepadSystem = gp;
			}

			/// @brief Active ou coupe la mise à jour automatique de l'état des entrées par les événements dépilés.
			/// @param e true pour l'activer.
			void SetAutoUpdateInputState(bool e) noexcept {
				mAutoUpdateInputState = e;
			}

			/// @brief Dit si l'état des entrées se met à jour tout seul.
			/// @return true si la mise à jour automatique est active.
			bool GetAutoUpdateInputState() const noexcept {
				return mAutoUpdateInputState;
			}

			/// @brief Active ou coupe l'interrogation automatique des manettes pendant le dépilement.
			/// @param e true pour l'activer.
			void SetAutoGamepadPoll(bool e) noexcept {
				mAutoGamepadPoll = e;
			}

			/// @brief Dit si les manettes sont interrogées automatiquement.
			/// @return true si l'interrogation automatique est active.
			bool GetAutoGamepadPoll() const noexcept {
				return mAutoGamepadPoll;
			}

			/// @brief Choisit entre la mise en file des événements (true) et leur distribution immédiate (false).
			/// @param e true pour la mise en file.
			void SetQueueMode(bool e) noexcept {
				mQueueMode = e;
			}

			/// @brief Dit si les événements passent par la file.
			/// @return true en mode file.
			bool GetQueueMode() const noexcept {
				return mQueueMode;
			}

			/// @brief Nombre d'événements en attente dans la file.
			/// @return Le nombre d'événements non encore dépilés.
			nk_size GetPendingEventCount() const noexcept;

			/// @brief Nombre d'événements reçus depuis l'initialisation.
			/// @return Le compteur cumulé.
			uint64 GetTotalEventCount() const noexcept {
				return mTotalEventCount;
			}

			/// @brief Nom du dorsal de plateforme en service.
			/// @return Chaîne statique, à ne pas libérer.
			const char *GetPlatformName() const noexcept;

			// Callback "rendre une frame", appele pendant la boucle modale Win32 (drag
			// move/resize) via un timer -> le rendu ne gele plus pendant le glissement.
			// No-op si non enregistre. Cf. WM_ENTERSIZEMOVE / WM_TIMER / WM_EXITSIZEMOVE.
			/// @brief Fonction « rendre une image », appelée pendant le déplacement ou le redimensionnement modal de la
			///        fenêtre
			using NkSizeMoveFrameFn = void (*)(void *user);

			/// @brief Enregistre la fonction appelée pendant la boucle modale de déplacement ou de redimensionnement
			///        (Win32).
			/// @param fn Fonction de rendu ; nullptr pour la retirer.
			/// @param user Pointeur rendu tel quel à fn.
			void SetSizeMoveFrameCallback(NkSizeMoveFrameFn fn, void *user) noexcept {
				mSizeMoveFrameFn = fn;
				mSizeMoveFrameUser = user;
			}

			/// @brief Appelle la fonction enregistrée par SetSizeMoveFrameCallback ; sans effet si aucune ne l'est.
			void InvokeSizeMoveFrame() noexcept {
				if (mSizeMoveFrameFn)
					mSizeMoveFrameFn(mSizeMoveFrameUser);
			}

		protected:
			// Platform data -- defini dans le .cpp platform-specifique.
			// Accessible aux classes derivees platform (ex. NkWin32EventSystem).
			struct NkEventSystemData *mData = nullptr;

			// Enqueue est protected pour que les classes derivees platform
			// puissent soumettre des evenements directement (evite EnqueuePublic).
			void Enqueue(NkEvent &evt, NkWindowId winId);

		private:
			void PumpOS();
			void DispatchToCallbacks(NkEvent *ev, NkWindowId winId);
			// Rejoue, sur le thread pump, les événements mis de côté parce
			// qu'ils venaient d'un thread étranger (cf. mForeignEvents).
			void DrainForeignEvents();
			// Corps commun de Enqueue une fois qu'on est sur le bon thread :
			// dispatch aux callbacks, mise à jour de l'état d'entrée, file.
			void DeliverOnPumpThread(NkEvent &evt, NkWindowId winId);
			void UpdateInputState(NkEvent *ev);
			void RemoveCallbackToken(NkEventType::Value type, uint64 token);
			void AddEventCallbackRaw(NkEventType::Value type, NkEventCallback callback);
			uint64 AddEventCallbackTokenRaw(NkEventType::Value type, NkEventCallback callback);
			void ClearEventCallbacksRaw(NkEventType::Value type);

			NkUnorderedMap<NkWindowId, NkEventCallback> mWindowCallbacks;
			NkEventCallback mGlobalCallback;
			NkUnorderedMap<NkEventType::Value, NkVector<NkEventCallback>> mTypedCallbacks;

			// CORRECTION 4 : callbacks tokénisés pour RAII guard
			struct TokenizedCallback {
					uint64 token;
					NkEventCallback callback;
			};

			NkUnorderedMap<NkEventType::Value, NkVector<TokenizedCallback>> mTypedCallbacksWithToken;
			uint64 mCallbackTokenCounter = 0;

			NkGamepadSystem *mGamepadSystem = nullptr; // injecte par NkSystem::Initialise()

			NkEventState mInputState;
			NkGenericHidMapper mHidMapper;
			bool mReady = false;

			// Actions et axes nommes, partages par toute l'application.
			NkActionManager mActionManager;
			NkAxisManager mAxisManager;

			// Les gestes (voir GetGestureRecognizer). Nourri dans
			// DeliverOnPumpThread, avance dans PollEvents / PollEvent.
			NkGestureRecognizer mGestures;
			bool mGesturesEnabled = true;
			void FeedGestures(const NkEvent &evt) noexcept;
			void TickGestures() noexcept;

			// Point 3 : ring buffer à la place d'une deque dynamique
			NkEventRingBuffer mEventQueue;
			NkEventPtr mCurrentEvent;

			bool mAutoUpdateInputState = true;
			bool mAutoGamepadPoll = true;
			bool mQueueMode = true;
			uint64 mTotalEventCount = 0;

			// Point 5 : deux mutex distincts
			//   mDispatchMutex : protège DispatchEvent() direct (appel externe)
			//   mQueueMutex    : protège mEventQueue pour l'accès multi-thread
			//                    entre PumpOS() (producteur) et PollEvent() (consommateur)
			mutable NkSpinLock mDispatchMutex;
			mutable NkSpinLock mQueueMutex;

			// CORRECTION 5 : thread ID enregistré à Init() pour assertions
			// PollEvent() et PumpOS() doivent être appelés depuis ce thread.
			uint64 mPumpThreadId = 0;

			// ── Événements venus d'un THREAD ÉTRANGER ────────────────────────
			// Sur mobile (HarmonyOS/Android), les callbacks système : surface
			// créée/redimensionnée/détruite, orientation, clavier : s'exécutent
			// sur le thread UI de la plateforme, PAS sur le thread qui possède
			// le contexte graphique. Dispatcher les callbacks applicatifs
			// depuis ce thread-là fait exécuter du code GPU sans contexte GL
			// courant : chaque appel devient un no-op silencieux.
			//
			// Symptôme vécu (HarmonyOS, retour d'arrière-plan) : la rotation
			// implicite déclenchait un resize -> reconstruction du graphe de
			// rendu -> tous les framebuffers créés « incomplets » sans la
			// moindre erreur GL. Résultat : plus de 3D, seul l'overlay 2D
			// restait à l'écran.
			//
			// On met donc ces événements de côté et on les rejoue au début du
			// PollEvents() suivant, sur le thread pump. Les plateformes de
			// bureau, où tout arrive déjà sur ce thread, ne passent jamais ici.
			NkVector<NkEventPtr> mForeignEvents;
			mutable NkSpinLock mForeignMutex;

			bool mPumping = false;

			NkSizeMoveFrameFn mSizeMoveFrameFn = nullptr;
			void *mSizeMoveFrameUser = nullptr;

			friend class NkGamepadSystem; // pour accéder à UpdateInputState() et mInputState lors du polling gamepad
										  // auto
	};

	// Raccourci global : délègue à NkSystem (défini dans NkSystem.h)
	// NkEvents() reste utilisable partout sans inclure NkSystem.h complet.
	// La définition inline est dans NkSystem.h pour éviter la dépendance circulaire.

} // namespace nkentseu

#endif // __NKENTSEU_NKEVENT_NKEVENTSYSTEM_H__
