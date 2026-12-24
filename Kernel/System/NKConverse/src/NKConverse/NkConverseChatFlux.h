#pragma once
// -----------------------------------------------------------------------------
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Kernel/System/NKConverse/src/NKConverse/NkConverseChatFlux.h
// @Brief   LA CONVERSATION QUI NE GELE PAS L'INTERFACE, LUE EN FLUX ; et la
//          SONDE (lister les modeles, tester la connexion) qui ne la gele pas
//          non plus.
// @License Proprietary - All Rights Reserved (see LICENSE)
//
// MEME PATRON QUE NkConverseChatAsync.h (NkTacheIA / NkEnvoiAsync), ET C'EST
// VOULU : un objet partage, DEUX proprietaires comptes, l'interface qui LACHE
// sa part au lieu d'attendre (« LACHER, C'EST OUBLIER »), le travailleur qui
// ecrit puis PUBLIE l'etat en RELEASE. Ce qui s'ajoute :
//   - le TEXTE EN COURS, ecrit morceau par morceau par le fil de travail et lu
//     a chaque image par l'interface -- sous un verrou, parce que c'est une
//     chaine qui grandit (une lecture pendant une reallocation lirait de la
//     memoire rendue) ;
//   - l'ANNULATION LUE PENDANT LE FLUX : la requete est coupee au paquet
//     suivant, pas a la fin d'une generation de deux minutes.
// -----------------------------------------------------------------------------

/**
 * @file NkConverseChatFlux.h
 * @brief La conversation en flux avec un fournisseur sur un fil de travail, et la sonde (lister, tester) sans geler.
 * @ingroup ConverseModule
 */

#include "NKConverse/NkConverseFournisseurs.h"
#include "NKCore/NkAtomic.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"
#include "NKThreading/NkThread.h"
#include "NKTime/NkChrono.h"

namespace nkentseu::converse {

	/**
	 * @brief L'état d'un tour de conversation en flux : en cours, fini ou annulé.
	 * @ingroup ConverseModule
	 */
	enum class NkEtatChatIA : nkentseu::uint8 { NK_EN_COURS = 0, NK_FINI, NK_ANNULE };

	/**
	 * @brief L'objet que partagent l'interface et le fil d'un tour en flux : réglages, clé et requête à l'aller ;
	 *        texte reçu, morceaux et réponse au retour.
	 * Le texte et le compte de morceaux se lisent sous le verrou ; la réponse se lit après la publication de l'état.
	 * @ingroup ConverseModule
	 * @note La clé ne vit qu'en mémoire, le temps de la requête : le fil l'efface dès la fin.
	 */
	struct NkTacheChatIA {
			// ── poses par l'INTERFACE avant le lancement, jamais retouches ──
			NkReglagesFournisseur reglages;
			NkString cle; ///< ⚠️ en memoire seulement, le temps de la requete
			NkRequeteIA requete;
			// ── ecrits par le TRAVAILLEUR ──
			threading::NkMutex verrou;
			NkString texte;					 ///< le texte recu jusqu'ici (sous `verrou`)
			nkentseu::uint32 morceaux = 0u;	 ///< combien de morceaux (sous `verrou`)
			NkReponseIA reponse;			 ///< lu APRES l'etat publie
			// ── les atomiques ──
			nkentseu::NkAtomic<nkentseu::uint8> etat{static_cast<nkentseu::uint8>(NkEtatChatIA::NK_EN_COURS)};
			nkentseu::NkAtomicBool annule{false};
			nkentseu::NkAtomic<nkentseu::uint32> parts{2u};

			/**
			 * @brief L'état du tour, lu avec l'ordre mémoire « acquire ».
			 * @return l'état courant.
			 */
			NkEtatChatIA Etat() const {
				return static_cast<NkEtatChatIA>(etat.Load(nkentseu::NkMemoryOrder::NK_ACQUIRE));
			}
			/**
			 * @brief Rend sa part de l'objet ; le dernier des deux (interface, fil) qui lâche le libère.
			 * @note Après cet appel, l'appelant ne touche plus l'objet, ni en lecture ni en écriture.
			 */
			void Lacher() {
				if (parts.FetchSub(1u) == 1u)
					delete this;
			}
	};

	/**
	 * @brief Le travail du fil : discute avec le fournisseur, ajoute chaque morceau reçu au texte, puis publie la fin
	 *        et lâche.
	 * @param t la tâche (rien ne se passe si elle est nulle).
	 */
	inline void NkTravailChatIA(NkTacheChatIA *t) {
		if (!t)
			return;
		NkReponseIA rep;
		const nkentseu::NkFunction<void(const NkString &)> sur = [t](const NkString &m) {
			threading::NkLockGuard g(t->verrou);
			t->texte.Append(m);
			++t->morceaux;
		};
		NkIaDiscuter(t->reglages, t->cle, t->requete, rep, sur, &t->annule);
		t->cle = NkString(); // la cle ne survit pas a la requete
		t->reponse = rep;
		const NkEtatChatIA fin = t->annule.Load(nkentseu::NkMemoryOrder::NK_ACQUIRE) ? NkEtatChatIA::NK_ANNULE
																					  : NkEtatChatIA::NK_FINI;
		t->etat.Store(static_cast<nkentseu::uint8>(fin), nkentseu::NkMemoryOrder::NK_RELEASE);
		t->Lacher();
	}

	/**
	 * @brief La poignée côté interface d'un tour en flux : Lancer, lire le texte qui arrive, Recolter, Annuler.
	 * @ingroup ConverseModule
	 */
	class NkEnvoiChatIA {
		public:
			~NkEnvoiChatIA() {
				Annuler(); // ⚠️ le destructeur annule, il n'attend pas
			}
			/**
			 * @brief Dit si un tour est en vol.
			 * @return true entre Lancer et la récolte (ou l'annulation).
			 */
			bool EnCours() const {
				return mTache != nullptr;
			}
			/**
			 * @brief Lance un tour de conversation en flux sur un fil détaché.
			 * @param r les réglages du fournisseur.
			 * @param cle la clé du fournisseur (copiée dans la tâche, effacée à la fin du tour).
			 * @param q la requête (messages, outils).
			 * @param pourquoi vidé, puis reçoit la raison d'un refus.
			 * @return false si un tour est déjà en vol : jamais deux générations à la fois.
			 */
			bool Lancer(const NkReglagesFournisseur &r, const NkString &cle, const NkRequeteIA &q, NkString &pourquoi) {
				pourquoi = NkString();
				if (mTache) {
					pourquoi = NkString("une reponse est deja attendue");
					return false;
				}
				NkTacheChatIA *t = new NkTacheChatIA();
				t->reglages = r;
				t->cle = cle;
				t->requete = q;
				mTache = t;
				mHorloge = nkentseu::NkChrono();
				mImages = 0u;
				nkentseu::threading::NkThread fil([t](void *) { NkTravailChatIA(t); });
				fil.Detach();
				return true;
			}
			/**
			 * @brief Le texte reçu jusqu'ici, copié sous le verrou, pour l'afficher pendant le flux.
			 * @param morceaux s'il n'est pas nul, reçoit le nombre de morceaux reçus.
			 * @return une copie du texte, ou une chaîne vide si aucun tour n'est en vol.
			 */
			NkString TexteEnCours(nkentseu::uint32 *morceaux = nullptr) {
				if (!mTache)
					return NkString();
				threading::NkLockGuard g(mTache->verrou);
				if (morceaux)
					*morceaux = mTache->morceaux;
				return mTache->texte;
			}
			/**
			 * @brief À appeler à chaque image : rend true une seule fois, quand le tour s'achève, et libère la
			 *        poignée.
			 * @param out reçoit la réponse du tour.
			 * @return true quand la réponse vient d'être récoltée.
			 */
			bool Recolter(NkReponseIA &out) {
				if (!mTache)
					return false;
				const NkEtatChatIA e = mTache->Etat();
				if (e == NkEtatChatIA::NK_EN_COURS) {
					++mImages;
					return false;
				}
				out = mTache->reponse;
				mSecondes = mHorloge.Elapsed().ToSeconds();
				mTache->Lacher();
				mTache = nullptr;
				return true;
			}
			/**
			 * @brief Arrêter : le travailleur coupe la requête au paquet suivant.
			 */
			void Annuler() {
				if (!mTache)
					return;
				mTache->annule.Store(true, nkentseu::NkMemoryOrder::NK_RELEASE);
				mTache->Lacher();
				mTache = nullptr;
				mSecondes = mHorloge.Elapsed().ToSeconds();
			}
			/**
			 * @brief Le nombre d'images passées pendant l'attente : la preuve que la fenêtre n'a pas gelé.
			 * @return le compte des Recolter appelés pendant que le tour tournait.
			 */
			nkentseu::uint32 Images() const {
				return mImages;
			}
			/**
			 * @brief Le temps écoulé : pendant l'attente, la mesure en direct ; après, la durée du dernier tour.
			 * @return des secondes.
			 */
			nkentseu::float64 Secondes() const {
				return mTache ? mHorloge.Elapsed().ToSeconds() : mSecondes;
			}

		private:
			NkTacheChatIA *mTache = nullptr;
			nkentseu::NkChrono mHorloge;
			nkentseu::uint32 mImages = 0u;
			nkentseu::float64 mSecondes = 0.0;
	};

	// ═══════════════════════════════════════════════════════════════════════
	//  LA SONDE : lister les modeles / tester la connexion, sans geler
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @brief L'objet partagé d'une sonde (lister les modèles ou tester la connexion) qui tourne sur un autre fil.
	 * @ingroup ConverseModule
	 */
	struct NkTacheSondeIA {
			NkReglagesFournisseur reglages;
			NkString cle;
			bool tester = false; ///< faux : lister seulement
			NkDiagIA diag = NkDiagIA::NK_ERREUR;
			NkString message;
			nkentseu::NkVector<NkConverseModeleInfo> modeles;
			nkentseu::NkAtomicBool fini{false};
			nkentseu::NkAtomic<nkentseu::uint32> parts{2u};
			/**
			 * @brief Rend sa part de l'objet ; le dernier des deux (interface, fil) qui lâche le libère.
			 */
			void Lacher() {
				if (parts.FetchSub(1u) == 1u)
					delete this;
			}
	};

	/**
	 * @brief La poignée côté interface d'une sonde de fournisseur : lister les modèles ou tester la connexion, sans
	 *        geler.
	 * @ingroup ConverseModule
	 */
	class NkSondeIA {
		public:
			~NkSondeIA() {
				Oublier();
			}
			/**
			 * @brief Dit si une sonde est en vol.
			 * @return true entre Lancer et la récolte (ou l'oubli).
			 */
			bool EnCours() const {
				return mTache != nullptr;
			}
			/**
			 * @brief Lance une sonde sur un fil détaché ; une sonde précédente est d'abord oubliée.
			 * @param r les réglages du fournisseur.
			 * @param cle la clé du fournisseur (effacée dès la fin de la sonde).
			 * @param tester true pour tester la connexion, false pour lister les modèles seulement.
			 */
			void Lancer(const NkReglagesFournisseur &r, const NkString &cle, bool tester) {
				Oublier();
				NkTacheSondeIA *t = new NkTacheSondeIA();
				t->reglages = r;
				t->cle = cle;
				t->tester = tester;
				mTache = t;
				nkentseu::threading::NkThread fil([t](void *) {
					if (t->tester)
						t->diag = NkIaTesterConnexion(t->reglages, t->cle, t->message, &t->modeles);
					else
						t->diag = NkIaListerModeles(t->reglages, t->cle, t->modeles, t->message);
					t->cle = NkString();
					t->fini.Store(true, nkentseu::NkMemoryOrder::NK_RELEASE);
					t->Lacher();
				});
				fil.Detach();
			}
			/**
			 * @brief Rend true une seule fois, quand la sonde a fini ; les sorties sont alors remplies.
			 * @param diag reçoit le diagnostic.
			 * @param message reçoit le message lisible.
			 * @param modeles reçoit les modèles trouvés.
			 * @param etaitTest reçoit true si c'était un test de connexion.
			 * @return true quand le résultat vient d'être récolté.
			 */
			bool Recolter(NkDiagIA &diag, NkString &message, nkentseu::NkVector<NkConverseModeleInfo> &modeles,
						  bool &etaitTest) {
				if (!mTache || !mTache->fini.Load(nkentseu::NkMemoryOrder::NK_ACQUIRE))
					return false;
				diag = mTache->diag;
				message = mTache->message;
				modeles = mTache->modeles;
				etaitTest = mTache->tester;
				mTache->Lacher();
				mTache = nullptr;
				return true;
			}
			/**
			 * @brief Abandonne la sonde en cours sans l'attendre : son résultat ne sera jamais lu.
			 */
			void Oublier() {
				if (!mTache)
					return;
				mTache->Lacher();
				mTache = nullptr;
			}

		private:
			NkTacheSondeIA *mTache = nullptr;
	};

} // namespace nkentseu::converse
