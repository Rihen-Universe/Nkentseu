/**
 * @file NkConverseChatStream.h
 * @brief La conversation en flux avec un fournisseur sur un fil de travail, et la sonde (lister, tester) sans geler.
 * @details LA CONVERSATION QUI NE GELE PAS L'INTERFACE, LUE EN FLUX ; et la
 *                   SONDE (lister les modeles, tester la connexion) qui ne la gele pas
 *                   non plus.
 *
 *          MEME PATRON QUE NkConverseChatAsync.h (NkAITask / NkAsyncSend), ET C'EST
 *          VOULU : un objet partage, DEUX proprietaires comptes, l'interface qui LACHE
 *          sa part au lieu d'attendre (« LACHER, C'EST OUBLIER »), le travailleur qui
 *          ecrit puis PUBLIE l'etat en RELEASE. Ce qui s'ajoute :
 *            - le TEXTE EN COURS, ecrit morceau par morceau par le fil de travail et lu
 *              a chaque image par l'interface -- sous un verrou, parce que c'est une
 *              chaine qui grandit (une lecture pendant une reallocation lirait de la
 *              memoire rendue) ;
 *            - l'ANNULATION LUE PENDANT LE FLUX : la requete est coupee au paquet
 *              suivant, pas a la fin d'une generation de deux minutes.
 * @ingroup ConverseModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCONVERSE_NKCONVERSECHATSTREAM_H__
#define __NKENTSEU_NKCONVERSE_NKCONVERSECHATSTREAM_H__

#include "NKConverse/NkConverseProviders.h"
#include "NKConverse/NkConverseCliToolChat.h" // (29/12/2026) un tour par l'outil officiel déjà connecté
#include "NKCore/NkAtomic.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"
#include "NKThreading/NkThread.h"
#include "NKTime/NkChrono.h"

namespace nkentseu::converse {

	/**
	 * @enum NkAIChatState
	 * @brief L'état d'un tour de conversation en flux : en cours, fini ou annulé.
	 * @ingroup ConverseModule
	 */
	enum class NkAIChatState : nkentseu::uint8 {
		NK_AIChatState_In_Progress = 0, ///< le fil reçoit encore
		NK_AIChatState_Finished,		///< le tour est fini : la réponse se lit
		NK_AIChatState_Cancelled		///< l'interface a annulé le tour
	};

	/**
	 * @struct NkAIChatTask
	 * @brief L'objet que partagent l'interface et le fil d'un tour en flux : réglages, clé et requête à l'aller ;
	 *        texte reçu, morceaux et réponse au retour.
	 * Le texte et le compte de morceaux se lisent sous le verrou ; la réponse se lit après la publication de l'état.
	 * @ingroup ConverseModule
	 * @note La clé ne vit qu'en mémoire, le temps de la requête : le fil l'efface dès la fin.
	 */
	struct NkAIChatTask {
			// ── posés par l'INTERFACE avant le lancement, jamais retouchés ──
			NkProviderSettings settings; ///< le fournisseur et ses réglages
			NkString key; ///< ⚠️ en mémoire seulement, le temps de la requête
			NkAIRequest request; ///< les messages et les outils du tour
			/// @brief (29/12/2026) non vide : le tour passe par l'outil officiel `toolId` (NkAICliToolChat), sans clé
			NkString toolId;
			// ── écrits par le TRAVAILLEUR ──
			threading::NkMutex lock;	  ///< garde text et chunks
			NkString text;				  ///< le texte reçu jusqu'ici (sous `lock`)
			nkentseu::uint32 chunks = 0u; ///< combien de morceaux (sous `lock`)
			NkAIResponse response;		  ///< lu APRÈS l'état publié
			NkCliToolChatUsage toolUsage; ///< (29/12/2026) le tour par l'outil : jetons mesurés ou estimés, sa fin
			// ── les atomiques ──
			nkentseu::NkAtomic<nkentseu::uint8> state{
				static_cast<nkentseu::uint8>(NkAIChatState::NK_AIChatState_In_Progress)}; ///< travailleur -> interface
			nkentseu::NkAtomicBool cancelled{false};		///< interface -> travailleur
			nkentseu::NkAtomic<nkentseu::uint32> parts{2u}; ///< les parts encore tenues (interface, fil)

			/**
			 * @fn State
			 * @brief L'état du tour, lu avec l'ordre mémoire « acquire ».
			 * @return l'état courant.
			 */
			NkAIChatState State() const {
				return static_cast<NkAIChatState>(state.Load(nkentseu::NkMemoryOrder::NK_MemoryOrder_Acquire));
			}

			/**
			 * @fn Release
			 * @brief Rend sa part de l'objet ; le dernier des deux (interface, fil) qui lâche le libère.
			 * @note Après cet appel, l'appelant ne touche plus l'objet, ni en lecture ni en écriture.
			 */
			void Release() {
				if (parts.FetchSub(1u) == 1u)
					delete this;
			}
	};

	/**
	 * @fn NkAIChatWork
	 * @brief Le travail du fil : discute avec le fournisseur, ajoute chaque morceau reçu au texte, puis publie la fin
	 *        et lâche.
	 * @param t la tâche (rien ne se passe si elle est nulle).
	 */
	inline void NkAIChatWork(NkAIChatTask *t) {
		if (!t)
			return;
		NkAIResponse resp;
		const nkentseu::NkFunction<void(const NkString &)> onChunk = [t](const NkString &m) {
			threading::NkLockGuard g(t->lock);
			t->text.Append(m);
			++t->chunks;
		};
		// (29/12/2026) l'outil officiel rend sa réponse ENTIÈRE ; « Arrêter » tue l'outil lancé. Avant : NkAIChat seul.
		if (!t->toolId.Empty())
			(void)NkAICliToolChat(t->toolId, t->request, resp, t->toolUsage, &t->cancelled);
		else
			NkAIChat(t->settings, t->key, t->request, resp, onChunk, &t->cancelled);
		t->key = NkString(); // la cle ne survit pas a la requete
		t->response = resp;
		const NkAIChatState end = t->cancelled.Load(nkentseu::NkMemoryOrder::NK_MemoryOrder_Acquire)
									  ? NkAIChatState::NK_AIChatState_Cancelled
									  : NkAIChatState::NK_AIChatState_Finished;
		t->state.Store(static_cast<nkentseu::uint8>(end), nkentseu::NkMemoryOrder::NK_MemoryOrder_Release);
		t->Release();
	}

	/**
	 * @class NkAIChatSend
	 * @brief La poignée côté interface d'un tour en flux : Lancer, lire le texte qui arrive, Recolter, Annuler.
	 * @ingroup ConverseModule
	 */
	class NkAIChatSend {
		public:
			/// @brief Annule le tour en cours sans l'attendre (voir Cancel).
			~NkAIChatSend() {
				Cancel(); // ⚠️ le destructeur annule, il n'attend pas
			}

			/**
			 * @fn InProgress
			 * @brief Dit si un tour est en vol.
			 * @return true entre Lancer et la récolte (ou l'annulation).
			 */
			bool InProgress() const {
				return mTask != nullptr;
			}

			/**
			 * @fn Launch
			 * @brief Lance un tour de conversation en flux sur un fil détaché.
			 * @param r les réglages du fournisseur.
			 * @param key la clé du fournisseur (copiée dans la tâche, effacée à la fin du tour).
			 * @param q la requête (messages, outils).
			 * @param why vidé, puis reçoit la raison d'un refus.
			 * @return false si un tour est déjà en vol : jamais deux générations à la fois.
			 */
			bool Launch(const NkProviderSettings &r, const NkString &key, const NkAIRequest &q, NkString &why) {
				why = NkString();
				if (mTask) {
					why = NkString("une reponse est deja attendue");
					return false;
				}
				NkAIChatTask *t = new NkAIChatTask();
				t->settings = r;
				t->key = key;
				t->request = q;
				mTask = t;
				mClock = nkentseu::NkChrono();
				mImages = 0u;
				nkentseu::threading::NkThread thread([t](void *) {
					// Le travail de la conversation, sur son propre fil.
					NkAIChatWork(t);
				});
				thread.Detach();
				return true;
			}

			/**
			 * @fn LaunchTool
			 * @brief (29/12/2026) Lance un tour par l'outil officiel `toolId`, déjà accordé, sur un fil détaché. Aucune
			 *        clé : l'outil garde SA connexion. Même récolte et même annulation que Launch.
			 * @param r les réglages (le nom affiché ; l'adresse et le modèle ne servent pas).
			 * @param toolId l'identifiant de l'outil (NkCliTools).
			 * @param q la requête (messages, outils décrits au format texte par l'hôte).
			 * @param why vidé, puis reçoit la raison d'un refus.
			 * @return false si un tour est déjà en vol.
			 */
			bool LaunchTool(const NkProviderSettings &r, const NkString &toolId, const NkAIRequest &q, NkString &why) {
				why = NkString();
				if (mTask) {
					why = NkString("une reponse est deja attendue");
					return false;
				}
				NkAIChatTask *t = new NkAIChatTask();
				t->settings = r;
				t->toolId = toolId;
				t->request = q;
				mTask = t;
				mClock = nkentseu::NkChrono();
				mImages = 0u;
				mToolUsage = NkCliToolChatUsage();
				nkentseu::threading::NkThread thread([t](void *) {
					// Le tour par l'outil officiel, sur son propre fil.
					NkAIChatWork(t);
				});
				thread.Detach();
				return true;
			}

			/**
			 * @fn LastToolUsage
			 * @brief (29/12/2026) Les jetons et la fin du dernier tour récolté par l'outil officiel.
			 * @return l'usage ; `measured` faux : une estimation, à écrire « estimé ».
			 */
			const NkCliToolChatUsage &LastToolUsage() const {
				return mToolUsage;
			}

			/**
			 * @fn TextInProgress
			 * @brief Le texte reçu jusqu'ici, copié sous le verrou, pour l'afficher pendant le flux.
			 * @param chunks s'il n'est pas nul, reçoit le nombre de morceaux reçus.
			 * @return une copie du texte, ou une chaîne vide si aucun tour n'est en vol.
			 */
			NkString TextInProgress(nkentseu::uint32 *chunks = nullptr) {
				if (!mTask)
					return NkString();
				threading::NkLockGuard g(mTask->lock);
				if (chunks)
					*chunks = mTask->chunks;
				return mTask->text;
			}

			/**
			 * @fn Harvest
			 * @brief À appeler à chaque image : rend true une seule fois, quand le tour s'achève, et libère la
			 *        poignée.
			 * @param out reçoit la réponse du tour.
			 * @return true quand la réponse vient d'être récoltée.
			 */
			bool Harvest(NkAIResponse &out) {
				if (!mTask)
					return false;
				const NkAIChatState e = mTask->State();
				if (e == NkAIChatState::NK_AIChatState_In_Progress) {
					++mImages;
					return false;
				}
				out = mTask->response;
				mToolUsage = mTask->toolUsage; // (29/12/2026) vide hors de l'outil officiel
				mSeconds = mClock.Elapsed().ToSeconds();
				mTask->Release();
				mTask = nullptr;
				return true;
			}

			/**
			 * @fn Cancel
			 * @brief Arrêter : le travailleur coupe la requête au paquet suivant.
			 */
			void Cancel() {
				if (!mTask)
					return;
				mTask->cancelled.Store(true, nkentseu::NkMemoryOrder::NK_MemoryOrder_Release);
				mTask->Release();
				mTask = nullptr;
				mSeconds = mClock.Elapsed().ToSeconds();
			}

			/**
			 * @fn Images
			 * @brief Le nombre d'images passées pendant l'attente : la preuve que la fenêtre n'a pas gelé.
			 * @return le compte des Recolter appelés pendant que le tour tournait.
			 */
			nkentseu::uint32 Images() const {
				return mImages;
			}

			/**
			 * @fn Seconds
			 * @brief Le temps écoulé : pendant l'attente, la mesure en direct ; après, la durée du dernier tour.
			 * @return des secondes.
			 */
			nkentseu::float64 Seconds() const {
				return mTask ? mClock.Elapsed().ToSeconds() : mSeconds;
			}

		private:
			NkAIChatTask *mTask = nullptr;
			nkentseu::NkChrono mClock;
			nkentseu::uint32 mImages = 0u;
			nkentseu::float64 mSeconds = 0.0;
			NkCliToolChatUsage mToolUsage; ///< (29/12/2026) le dernier tour récolté par l'outil officiel
	};

	// ═══════════════════════════════════════════════════════════════════════
	//  LA SONDE : lister les modeles / tester la connexion, sans geler
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @struct NkAIProbeTask
	 * @brief L'objet partagé d'une sonde (lister les modèles ou tester la connexion) qui tourne sur un autre fil.
	 * @ingroup ConverseModule
	 */
	struct NkAIProbeTask {
			NkProviderSettings settings; ///< le fournisseur sondé
			NkString key;				 ///< la clé, effacée dès la fin de la sonde
			bool test = false; ///< faux : lister seulement
			NkAIDiagnosis diag = NkAIDiagnosis::NK_AIDiagnosis_Error; ///< le diagnostic du test ou de la liste
			NkString message;									   ///< le message lisible qui l'accompagne
			nkentseu::NkVector<NkConverseModelInfo> models;		   ///< les modèles trouvés
			nkentseu::NkAtomicBool finished{false};				   ///< vrai quand le fil a publié le résultat
			nkentseu::NkAtomic<nkentseu::uint32> parts{2u}; ///< les parts encore tenues (interface, fil)

			/**
			 * @fn Release
			 * @brief Rend sa part de l'objet ; le dernier des deux (interface, fil) qui lâche le libère.
			 */
			void Release() {
				if (parts.FetchSub(1u) == 1u)
					delete this;
			}
	};

	/**
	 * @class NkAIProbe
	 * @brief La poignée côté interface d'une sonde de fournisseur : lister les modèles ou tester la connexion, sans
	 *        geler.
	 * @ingroup ConverseModule
	 */
	class NkAIProbe {
		public:
			/// @brief Abandonne la sonde en cours sans l'attendre (voir Forget).
			~NkAIProbe() {
				Forget();
			}

			/**
			 * @fn InProgress
			 * @brief Dit si une sonde est en vol.
			 * @return true entre Lancer et la récolte (ou l'oubli).
			 */
			bool InProgress() const {
				return mTask != nullptr;
			}

			/**
			 * @fn Launch
			 * @brief Lance une sonde sur un fil détaché ; une sonde précédente est d'abord oubliée.
			 * @param r les réglages du fournisseur.
			 * @param key la clé du fournisseur (effacée dès la fin de la sonde).
			 * @param test true pour tester la connexion, false pour lister les modèles seulement.
			 */
			void Launch(const NkProviderSettings &r, const NkString &key, bool test) {
				Forget();
				NkAIProbeTask *t = new NkAIProbeTask();
				t->settings = r;
				t->key = key;
				t->test = test;
				mTask = t;
				nkentseu::threading::NkThread thread([t](void *) {
					if (t->test)
						t->diag = NkAITestConnection(t->settings, t->key, t->message, &t->models);
					else
						t->diag = NkAIListModels(t->settings, t->key, t->models, t->message);
					t->key = NkString();
					t->finished.Store(true, nkentseu::NkMemoryOrder::NK_MemoryOrder_Release);
					t->Release();
				});
				thread.Detach();
			}

			/**
			 * @fn Harvest
			 * @brief Rend true une seule fois, quand la sonde a fini ; les sorties sont alors remplies.
			 * @param diag reçoit le diagnostic.
			 * @param message reçoit le message lisible.
			 * @param models reçoit les modèles trouvés.
			 * @param wasTest reçoit true si c'était un test de connexion.
			 * @return true quand le résultat vient d'être récolté.
			 */
			bool Harvest(NkAIDiagnosis &diag, NkString &message, nkentseu::NkVector<NkConverseModelInfo> &models,
						 bool &wasTest) {
				if (!mTask || !mTask->finished.Load(nkentseu::NkMemoryOrder::NK_MemoryOrder_Acquire))
					return false;
				diag = mTask->diag;
				message = mTask->message;
				models = mTask->models;
				wasTest = mTask->test;
				mTask->Release();
				mTask = nullptr;
				return true;
			}

			/**
			 * @fn Forget
			 * @brief Abandonne la sonde en cours sans l'attendre : son résultat ne sera jamais lu.
			 */
			void Forget() {
				if (!mTask)
					return;
				mTask->Release();
				mTask = nullptr;
			}

		private:
			NkAIProbeTask *mTask = nullptr;
	};

} // namespace nkentseu::converse

#endif // __NKENTSEU_NKCONVERSE_NKCONVERSECHATSTREAM_H__
