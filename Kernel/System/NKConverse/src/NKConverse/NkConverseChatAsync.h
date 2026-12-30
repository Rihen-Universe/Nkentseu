/**
 * @file NkConverseChatAsync.h
 * @brief Une génération sur un autre fil, qui ne gèle pas la fenêtre : la tâche partagée et sa poignée.
 * @details L'APPEL QUI NE GELE PAS L'INTERFACE.
 *
 *          ⚠️ REGLE 2 DU MODULE, ET ELLE S'APPLIQUE ICI EN PREMIER : ce fichier utilise
 *             NKThreading et NKTime, donc il les INCLUT lui-meme et `NKConverse.jenga`
 *             les DECLARE. Un en-tete qui compte sur un autre pour tirer ses
 *             dependances compile par chance chez ses consommateurs actuels, et casse
 *             chez le premier qui ne l'a pas — 20 erreurs dans NKPA, la semaine
 *             derniere, pour un chronometre sans son include.
 * @ingroup ConverseModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCONVERSE_NKCONVERSECHATASYNC_H__
#define __NKENTSEU_NKCONVERSE_NKCONVERSECHATASYNC_H__

#include "NKConverse/NkConverseChat.h"
#include "NKCore/NkAtomic.h"
#include "NKThreading/NkThread.h"
#include "NKTime/NkChrono.h"

namespace nkentseu::converse {

	/**
	 * @enum NkTaskState
	 * @brief L'état d'une génération lancée sur un autre fil : en cours, finie, échouée ou annulée.
	 * @ingroup ConverseModule
	 */
	enum class NkTaskState : nkentseu::uint8 {
		NK_TaskState_In_Progress = 0, ///< le travailleur génère encore
		NK_TaskState_Finished,		  ///< la réponse est dans output
		NK_TaskState_Failed,		  ///< l'échec est nommé dans error
		NK_TaskState_Cancelled		  ///< l'interface a annulé ; le résultat est jeté
	};

	/**
	 * @fn NkTaskStateName
	 * @brief Le nom lisible d'un état de tâche, pour le journal.
	 * @param e l'état.
	 * @return une chaîne constante (« en cours », « finie », « echouee », « annulee »).
	 */
	inline const char *NkTaskStateName(NkTaskState e) {
		switch (e) {
			case NkTaskState::NK_TaskState_In_Progress:
				return "en cours";
			case NkTaskState::NK_TaskState_Finished:
				return "finie";
			case NkTaskState::NK_TaskState_Failed:
				return "echouee";
			default:
				return "annulee";
		}
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  L'OBJET PARTAGE — le SEUL. Voir la regle en tete de fichier.
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @struct NkAITask
	 * @brief L'objet que partagent l'interface et le fil de travail, et le seul : la requête à l'aller, le résultat
	 *        au retour.
	 * L'interface pose le dorsal et l'invite avant le lancement ; le fil écrit la sortie puis l'état. Chacun lâche sa
	 * part, et le dernier qui lâche libère l'objet.
	 * @ingroup ConverseModule
	 */
	struct NkAITask {
			// ── posés par l'INTERFACE, AVANT le lancement, jamais retouchés ──
			NkIConverseBackend *backend = nullptr; ///< le dorsal qui génère
			NkString prompt;					   ///< l'invite envoyée

			// ── écrits par le TRAVAILLEUR seul ──────────────────────────────
			NkString output; ///< la réponse, lisible quand l'état est NK_TaskState_Finished
			NkString error;	 ///< la raison d'un échec, lisible quand l'état est NK_TaskState_Failed

			// ── les deux atomiques, un écrivain chacun ──────────────────────
			nkentseu::NkAtomic<nkentseu::uint8> state{
				(nkentseu::uint8)NkTaskState::NK_TaskState_In_Progress}; ///< travailleur -> interface
			nkentseu::NkAtomicBool cancelled{false};					 ///< interface -> travailleur

			/** @brief Le compteur de propriétaires : 2 à la création (un par fil). */
			nkentseu::NkAtomic<nkentseu::uint32> parts{2u};

			/**
			 * @fn State
			 * @brief L'état de la tâche, lu avec l'ordre mémoire « acquire » (la sortie écrite avant est alors
			 *        visible).
			 * @return l'état courant.
			 */
			NkTaskState State() const {
				return (NkTaskState)state.Load(nkentseu::NkMemoryOrder::NK_MemoryOrder_Acquire);
			}

			/**
			 * @fn Release
			 * @brief Rend sa part de l'objet ; le dernier des deux (interface, fil) qui lâche le libère.
			 * @note Lâcher, c'est oublier : après cet appel, l'appelant ne touche plus l'objet, ni en écriture ni en
			 *       lecture. C'est la seule façon de détruire sans se demander « l'autre a-t-il fini ? ».
			 */
			void Release() {
				if (parts.FetchSub(1u) == 1u)
					delete this;
			}
	};

	/**
	 * @fn NkAIWork
	 * @brief Le travail du second fil : appelle le dorsal avec l'invite de la tâche, range la réponse, publie l'état,
	 *        puis lâche.
	 * Une fonction libre, pas une lambda : le fil ne voit que sa tâche, jamais le panneau.
	 * @param t la tâche (rien ne se passe si elle est nulle).
	 */
	inline void NkAIWork(NkAITask *t) {
		if (!t)
			return;
		NkConverseRequest req;
		req.prompt = t->prompt;
		NkConverseReply resp;
		const bool ok = t->backend && t->backend->Complete(req, resp) && resp.text.Length() > 0;

		// ⚠️ L'ORDRE EST LA MOITIE DU CORRECTIF : on ecrit la donnee, PUIS on
		//    publie l'etat en RELEASE. L'inverse laisserait voir un etat « finie »
		//    devant une sortie a moitie ecrite.
		NkTaskState end;
		if (t->cancelled.Load(nkentseu::NkMemoryOrder::NK_MemoryOrder_Acquire)) {
			// ANNULEE : on ne publie RIEN. L'interface a deja lache sa part et ne
			// lira jamais ces champs ; les remplir serait du travail pour personne,
			// et surtout ce serait laisser croire qu'une reponse annulee existe
			// quelque part.
			end = NkTaskState::NK_TaskState_Cancelled;
		} else if (ok) {
			t->output = resp.text;
			end = NkTaskState::NK_TaskState_Finished;
		} else {
			t->error = resp.error.Length() > 0 ? resp.error : NkString("le dorsal n'a rien rendu");
			end = NkTaskState::NK_TaskState_Failed;
		}
		t->state.Store((nkentseu::uint8)end, nkentseu::NkMemoryOrder::NK_MemoryOrder_Release);
		t->Release();
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  LA POIGNEE, COTE INTERFACE
	// ═══════════════════════════════════════════════════════════════════════
	//  Elle ne sait rien du contenu : elle lance, elle compte les images, elle
	//  recolte une fois, elle annule. Tout ce qui juge la reponse reste dans la
	//  conversation.
	/**
	 * @class NkAsyncSend
	 * @brief La poignée côté interface d'une génération qui ne gèle pas la fenêtre : lancer, récolter à chaque image,
	 *        annuler.
	 * Elle ne juge pas la réponse ; la conversation s'en charge. Le destructeur annule sans attendre.
	 * @ingroup ConverseModule
	 */
	class NkAsyncSend {
		public:
			/// @brief Annule la tâche en cours sans l'attendre (voir Cancel).
			~NkAsyncSend() {
				// ⚠️ LE DESTRUCTEUR ANNULE, il n'attend pas. Attendre ici ferait
				//    d'une fermeture de fenetre une attente de sept minutes.
				Cancel();
			}

			/**
			 * @fn InProgress
			 * @brief Dit si une génération est en vol.
			 * @return true entre Lancer et la récolte (ou l'annulation).
			 */
			bool InProgress() const {
				return mTask != nullptr;
			}

			/**
			 * @fn Launch
			 * @brief Lance une génération sur un fil détaché.
			 * @param backend le dorsal à appeler ; il doit vivre jusqu'à la fin de la tâche.
			 * @param prompt l'invite à envoyer.
			 * @param why vidé, puis reçoit la raison d'un refus.
			 * @return false si une génération est déjà en vol ou s'il n'y a pas de dorsal : jamais deux générations à
			 *         la fois.
			 */
			bool Launch(NkIConverseBackend *backend, const NkString &prompt, NkString &why) {
				why = NkString("");
				if (mTask) {
					why = NkString("une generation est deja en cours");
					return false;
				}
				if (!backend) {
					why = NkString("aucun dorsal branche");
					return false;
				}
				NkAITask *t = new NkAITask();
				t->backend = backend;
				t->prompt = prompt;
				mTask = t;
				mImages = 0;
				mClock = nkentseu::NkChrono();
				// Le fil est DETACHE : on ne le rejoindra jamais. La propriete
				// partagee est ce qui rend ce detachement sur.
				// ⚠️ LA SIGNATURE DU FIL EST `void(void*)`, PAS `void()`. Une lambda
				//    sans parametre compile jusqu'a l'appel, puis echoue dans
				//    NkFunction -- une erreur qui ne nomme pas son site.
				nkentseu::threading::NkThread thread([t](void *) {
					// Le travail de la demande, sur son propre fil.
					NkAIWork(t);
				});
				thread.Detach();
				return true;
			}

			/**
			 * @fn Harvest
			 * @brief À appeler à chaque image : rend true une seule fois, quand la tâche s'achève, et libère la
			 *        poignée.
			 * Chaque appel pendant l'attente compte une image (voir Images) : c'est la preuve que la fenêtre a vécu.
			 * @param text reçoit la réponse si la tâche a réussi, sinon une chaîne vide.
			 * @param error reçoit l'erreur si la tâche a échoué, sinon une chaîne vide.
			 * @param succeeded reçoit true si la tâche a fini avec une réponse.
			 * @return true quand le résultat vient d'être récolté ; false tant que la tâche tourne ou s'il n'y a pas
			 *         de tâche.
			 */
			bool Harvest(NkString &text, NkString &error, bool &succeeded) {
				if (!mTask)
					return false;
				const NkTaskState e = mTask->State();
				if (e == NkTaskState::NK_TaskState_In_Progress) {
					++mImages;
					return false;
				}
				succeeded = (e == NkTaskState::NK_TaskState_Finished);
				text = succeeded ? mTask->output : NkString("");
				error = succeeded ? NkString("") : mTask->error;
				mSeconds = mClock.Elapsed().ToSeconds();
				mTask->Release();
				mTask = nullptr;
				return true;
			}

			/**
			 * @fn Cancel
			 * @brief Annuler. Ne tue rien : voir la règle en tête de fichier.
			 */
			void Cancel() {
				if (!mTask)
					return;
				mTask->cancelled.Store(true, nkentseu::NkMemoryOrder::NK_MemoryOrder_Release);
				mTask->Release(); // on LACHE : on ne lira plus jamais cet objet
				mTask = nullptr;
				mSeconds = mClock.Elapsed().ToSeconds();
			}

			/**
			 * @fn Images
			 * @brief Le nombre d'images passées pendant l'attente : la preuve que la fenêtre n'a pas gelé.
			 * @return le compte de Recolter appelés pendant que la tâche tournait.
			 */
			nkentseu::uint32 Images() const {
				return mImages;
			}

			/**
			 * @fn Seconds
			 * @brief Le temps écoulé : pendant l'attente, la mesure en direct ; après, la durée de la dernière
			 *        génération.
			 * @return des secondes.
			 */
			nkentseu::float64 Seconds() const {
				return mTask ? mClock.Elapsed().ToSeconds() : mSeconds;
			}

		private:
			NkAITask *mTask = nullptr;
			nkentseu::NkChrono mClock;
			nkentseu::uint32 mImages = 0;
			nkentseu::float64 mSeconds = 0.0;
	};

	// ═══════════════════════════════════════════════════════════════════════
	//  UN DORSAL QUI PREND DU TEMPS, POUR LE BANC
	// ═══════════════════════════════════════════════════════════════════════
	//  ⚠️ CE N'EST PAS UN BOUCHON DE CONFORT : c'est l'instrument qui permet de
	//     mesurer le non-blocage SANS occuper la carte graphique pendant sept
	//     minutes, et SANS dependre de ce qu'un modele repond. Il dort — donc il
	//     reproduit exactement ce que fait le fil pendant un appel bloquant :
	//     rien, longtemps.
	//  ⚠️ Et il rend la mesure REPRODUCTIBLE : un banc cale sur le vrai modele
	//     dependrait de la VRAM libre, du pilote et de la longueur de l'invite.
	/**
	 * @class NkSlowBackend
	 * @brief Dorsal de banc qui dort un temps réglé puis rend une réponse fixe, pour mesurer le non-blocage sans
	 *        modèle.
	 * La mesure est reproductible : elle ne dépend ni de la carte graphique ni de ce qu'un modèle répond.
	 * @ingroup ConverseModule
	 */
	class NkSlowBackend final : public NkIConverseBackend {
		public:
			nkentseu::int64 milliseconds = 1000;		 ///< le temps de sommeil avant de répondre
			NkString response = NkString("nkuidoc 1\n"); ///< la réponse fixe

			/// @brief Dort `milliseconds`, puis rend `response` (refus si elle est vide).
			bool Complete(const NkConverseRequest &, NkConverseReply &out) override {
				nkentseu::NkChrono::Sleep((nkentseu::int64)milliseconds);
				out.text = response;
				out.success = out.text.Length() > 0;
				if (!out.success)
					out.error = NkString("dorsal lent : rien a rendre");
				return out.success;
			}

			/// @brief Toujours disponible.
			bool IsAvailable() const override {
				return true;
			}

			/// @brief Le nom du dorsal : « lent (banc) ».
			const char *Name() const override {
				return "lent (banc)";
			}
	};

} // namespace nkentseu::converse

#endif // __NKENTSEU_NKCONVERSE_NKCONVERSECHATASYNC_H__
