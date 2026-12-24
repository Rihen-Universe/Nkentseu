#pragma once
// -----------------------------------------------------------------------------
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Kernel/System/NKConverse/src/NKConverse/NkConverseChatAsync.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//
// L'APPEL QUI NE GELE PAS L'INTERFACE.
//
// ⚠️ REGLE 2 DU MODULE, ET ELLE S'APPLIQUE ICI EN PREMIER : ce fichier utilise
//    NKThreading et NKTime, donc il les INCLUT lui-meme et `NKConverse.jenga`
//    les DECLARE. Un en-tete qui compte sur un autre pour tirer ses
//    dependances compile par chance chez ses consommateurs actuels, et casse
//    chez le premier qui ne l'a pas — 20 erreurs dans NKPA, la semaine
//    derniere, pour un chronometre sans son include.
// -----------------------------------------------------------------------------

/**
 * @file NkConverseChatAsync.h
 * @brief Une génération sur un autre fil, qui ne gèle pas la fenêtre : la tâche partagée et sa poignée.
 * @ingroup ConverseModule
 */

#include "NKConverse/NkConverseChat.h"
#include "NKCore/NkAtomic.h"
#include "NKThreading/NkThread.h"
#include "NKTime/NkChrono.h"

namespace nkentseu::converse {


	/**
	 * @brief L'état d'une génération lancée sur un autre fil : en cours, finie, échouée ou annulée.
	 * @ingroup ConverseModule
	 */
	enum class NkEtatTache : nkentseu::uint8 {
		EnCours = 0,
		Finie,
		Echouee,
		Annulee
	};

	/**
	 * @brief Le nom lisible d'un état de tâche, pour le journal.
	 * @param e l'état.
	 * @return une chaîne constante (« en cours », « finie », « echouee », « annulee »).
	 */
	inline const char *NkEtatTacheNom(NkEtatTache e) {
		switch (e) {
			case NkEtatTache::EnCours:
				return "en cours";
			case NkEtatTache::Finie:
				return "finie";
			case NkEtatTache::Echouee:
				return "echouee";
			default:
				return "annulee";
		}
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  L'OBJET PARTAGE — le SEUL. Voir la regle en tete de fichier.
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @brief L'objet que partagent l'interface et le fil de travail, et le seul : la requête à l'aller, le résultat
	 *        au retour.
	 * L'interface pose le dorsal et l'invite avant le lancement ; le fil écrit la sortie puis l'état. Chacun lâche sa
	 * part, et le dernier qui lâche libère l'objet.
	 * @ingroup ConverseModule
	 */
	struct NkTacheIA {
			// ── poses par l'INTERFACE, AVANT le lancement, jamais retouches ──
			NkIConverseBackend *dorsal = nullptr;
			NkString invite;

			// ── ecrits par le TRAVAILLEUR seul ──────────────────────────────
			NkString sortie;
			NkString erreur;

			// ── les deux atomiques, un ecrivain chacun ──────────────────────
			nkentseu::NkAtomic<nkentseu::uint8> etat{
				(nkentseu::uint8)NkEtatTache::EnCours}; ///< travailleur -> interface
			nkentseu::NkAtomicBool annule{false};	   ///< interface -> travailleur

			/** @brief Le compteur de propriétaires : 2 à la création (un par fil). */
			nkentseu::NkAtomic<nkentseu::uint32> parts{2u};

			/**
			 * @brief L'état de la tâche, lu avec l'ordre mémoire « acquire » (la sortie écrite avant est alors
			 *        visible).
			 * @return l'état courant.
			 */
			NkEtatTache Etat() const {
				return (NkEtatTache)etat.Load(nkentseu::NkMemoryOrder::NK_ACQUIRE);
			}

			/**
			 * @brief Rend sa part de l'objet ; le dernier des deux (interface, fil) qui lâche le libère.
			 * @note Lâcher, c'est oublier : après cet appel, l'appelant ne touche plus l'objet, ni en écriture ni en
			 *       lecture. C'est la seule façon de détruire sans se demander « l'autre a-t-il fini ? ».
			 */
			void Lacher() {
				if (parts.FetchSub(1u) == 1u)
					delete this;
			}
	};

	/**
	 * @brief Le travail du second fil : appelle le dorsal avec l'invite de la tâche, range la réponse, publie l'état,
	 *        puis lâche.
	 * Une fonction libre, pas une lambda : le fil ne voit que sa tâche, jamais le panneau.
	 * @param t la tâche (rien ne se passe si elle est nulle).
	 */
	inline void NkTravailIA(NkTacheIA *t) {
		if (!t)
			return;
		NkConverseRequest req;
		req.prompt = t->invite;
		NkConverseReply rep;
		const bool ok = t->dorsal && t->dorsal->Complete(req, rep) && rep.text.Length() > 0;

		// ⚠️ L'ORDRE EST LA MOITIE DU CORRECTIF : on ecrit la donnee, PUIS on
		//    publie l'etat en RELEASE. L'inverse laisserait voir un etat « finie »
		//    devant une sortie a moitie ecrite.
		NkEtatTache fin;
		if (t->annule.Load(nkentseu::NkMemoryOrder::NK_ACQUIRE)) {
			// ANNULEE : on ne publie RIEN. L'interface a deja lache sa part et ne
			// lira jamais ces champs ; les remplir serait du travail pour personne,
			// et surtout ce serait laisser croire qu'une reponse annulee existe
			// quelque part.
			fin = NkEtatTache::Annulee;
		} else if (ok) {
			t->sortie = rep.text;
			fin = NkEtatTache::Finie;
		} else {
			t->erreur = rep.error.Length() > 0 ? rep.error
											   : NkString("le dorsal n'a rien rendu");
			fin = NkEtatTache::Echouee;
		}
		t->etat.Store((nkentseu::uint8)fin, nkentseu::NkMemoryOrder::NK_RELEASE);
		t->Lacher();
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  LA POIGNEE, COTE INTERFACE
	// ═══════════════════════════════════════════════════════════════════════
	//  Elle ne sait rien du contenu : elle lance, elle compte les images, elle
	//  recolte une fois, elle annule. Tout ce qui juge la reponse reste dans la
	//  conversation.
	/**
	 * @brief La poignée côté interface d'une génération qui ne gèle pas la fenêtre : lancer, récolter à chaque image,
	 *        annuler.
	 * Elle ne juge pas la réponse ; la conversation s'en charge. Le destructeur annule sans attendre.
	 * @ingroup ConverseModule
	 */
	class NkEnvoiAsync {
		public:
			~NkEnvoiAsync() {
				// ⚠️ LE DESTRUCTEUR ANNULE, il n'attend pas. Attendre ici ferait
				//    d'une fermeture de fenetre une attente de sept minutes.
				Annuler();
			}

			/**
			 * @brief Dit si une génération est en vol.
			 * @return true entre Lancer et la récolte (ou l'annulation).
			 */
			bool EnCours() const {
				return mTache != nullptr;
			}

			/**
			 * @brief Lance une génération sur un fil détaché.
			 * @param dorsal le dorsal à appeler ; il doit vivre jusqu'à la fin de la tâche.
			 * @param invite l'invite à envoyer.
			 * @param pourquoi vidé, puis reçoit la raison d'un refus.
			 * @return false si une génération est déjà en vol ou s'il n'y a pas de dorsal : jamais deux générations à
			 *         la fois.
			 */
			bool Lancer(NkIConverseBackend *dorsal, const NkString &invite, NkString &pourquoi) {
				pourquoi = NkString("");
				if (mTache) {
					pourquoi = NkString("une generation est deja en cours");
					return false;
				}
				if (!dorsal) {
					pourquoi = NkString("aucun dorsal branche");
					return false;
				}
				NkTacheIA *t = new NkTacheIA();
				t->dorsal = dorsal;
				t->invite = invite;
				mTache = t;
				mImages = 0;
				mHorloge = nkentseu::NkChrono();
				// Le fil est DETACHE : on ne le rejoindra jamais. La propriete
				// partagee est ce qui rend ce detachement sur.
				// ⚠️ LA SIGNATURE DU FIL EST `void(void*)`, PAS `void()`. Une lambda
				//    sans parametre compile jusqu'a l'appel, puis echoue dans
				//    NkFunction -- une erreur qui ne nomme pas son site.
				nkentseu::threading::NkThread fil([t](void *) { NkTravailIA(t); });
				fil.Detach();
				return true;
			}

			/**
			 * @brief À appeler à chaque image : rend true une seule fois, quand la tâche s'achève, et libère la
			 *        poignée.
			 * Chaque appel pendant l'attente compte une image (voir Images) : c'est la preuve que la fenêtre a vécu.
			 * @param texte reçoit la réponse si la tâche a réussi, sinon une chaîne vide.
			 * @param erreur reçoit l'erreur si la tâche a échoué, sinon une chaîne vide.
			 * @param reussi reçoit true si la tâche a fini avec une réponse.
			 * @return true quand le résultat vient d'être récolté ; false tant que la tâche tourne ou s'il n'y a pas
			 *         de tâche.
			 */
			bool Recolter(NkString &texte, NkString &erreur, bool &reussi) {
				if (!mTache)
					return false;
				const NkEtatTache e = mTache->Etat();
				if (e == NkEtatTache::EnCours) {
					++mImages;
					return false;
				}
				reussi = (e == NkEtatTache::Finie);
				texte = reussi ? mTache->sortie : NkString("");
				erreur = reussi ? NkString("") : mTache->erreur;
				mSecondes = mHorloge.Elapsed().ToSeconds();
				mTache->Lacher();
				mTache = nullptr;
				return true;
			}

			/**
			 * @brief Annuler. Ne tue rien : voir la règle en tête de fichier.
			 */
			void Annuler() {
				if (!mTache)
					return;
				mTache->annule.Store(true, nkentseu::NkMemoryOrder::NK_RELEASE);
				mTache->Lacher(); // on LACHE : on ne lira plus jamais cet objet
				mTache = nullptr;
				mSecondes = mHorloge.Elapsed().ToSeconds();
			}

			/**
			 * @brief Le nombre d'images passées pendant l'attente : la preuve que la fenêtre n'a pas gelé.
			 * @return le compte de Recolter appelés pendant que la tâche tournait.
			 */
			nkentseu::uint32 Images() const {
				return mImages;
			}
			/**
			 * @brief Le temps écoulé : pendant l'attente, la mesure en direct ; après, la durée de la dernière
			 *        génération.
			 * @return des secondes.
			 */
			nkentseu::float64 Secondes() const {
				return mTache ? mHorloge.Elapsed().ToSeconds() : mSecondes;
			}

		private:
			NkTacheIA *mTache = nullptr;
			nkentseu::NkChrono mHorloge;
			nkentseu::uint32 mImages = 0;
			nkentseu::float64 mSecondes = 0.0;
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
	 * @brief Dorsal de banc qui dort un temps réglé puis rend une réponse fixe, pour mesurer le non-blocage sans
	 *        modèle.
	 * La mesure est reproductible : elle ne dépend ni de la carte graphique ni de ce qu'un modèle répond.
	 * @ingroup ConverseModule
	 */
	class NkDorsalLent final : public NkIConverseBackend {
		public:
			nkentseu::int64 millisecondes = 1000;
			NkString reponse = NkString("nkuidoc 1\n");

			bool Complete(const NkConverseRequest &, NkConverseReply &out) override {
				nkentseu::NkChrono::Sleep((nkentseu::int64)millisecondes);
				out.text = reponse;
				out.success = out.text.Length() > 0;
				if (!out.success)
					out.error = NkString("dorsal lent : rien a rendre");
				return out.success;
			}
			bool IsAvailable() const override {
				return true;
			}
			const char *Name() const override {
				return "lent (banc)";
			}
	};

} // namespace nkentseu::converse
