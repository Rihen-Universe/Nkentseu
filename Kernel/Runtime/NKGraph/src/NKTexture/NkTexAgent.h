#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexAgent.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//
// =============================================================================
//  L'ASSISTANT DES TEXTURES : UNE CONVERSATION LIBRE, DES OUTILS, UNE BOUCLE (16/12/2026)
// =============================================================================
//  La phrase de l'utilisateur part TELLE QUELLE au modele. Le modele repond, ou appelle des
//  outils ; chaque appel est execute, son resultat lui revient, et il continue, jusqu'a sa
//  reponse en francais. Le lexique (NkTexIA) n'y touche pas : il reste le secours quand
//  aucun modele n'est la.
//
//  LA BOUCLE SEULE : ni reseau, ni fenetre. L'hote transporte (NkTexAgentConverse.h le fait
//  avec NKConverse) et appelle Avancer a chaque image :
//
//      agent.Demander("pourquoi c'est si brillant ?");
//      while (agent.Etat() != NkTexAgentEtat::NK_REPOS)
//          if (agent.Etat() == NkTexAgentEtat::NK_MODELE) agent.Recevoir(texte, appels);
//          else agent.Avancer();
//
//  Un outil par appel d'Avancer, et les images se calculent sur un autre fil : la fenetre
//  ne gele pas. UN Ctrl+Z defait toute la demande (NkTexDocument::OuvrirChantier).
// =============================================================================

#include "NKTexture/NkTexOutils.h"

#include "NKCore/NkAtomic.h"

namespace nkentseu {
	namespace textures {

		/**
		 * @brief Qui parle dans la conversation : la consigne, l'utilisateur, le modele, ou le resultat d'un outil.
		 * @ingroup NKTexture
		 */
		enum class NkTexAgentRole : uint8 { NK_SYSTEME = 0, NK_UTILISATEUR, NK_ASSISTANT, NK_OUTIL };
		/**
		 * @brief Un message de la conversation envoyee au modele.
		 * @ingroup NKTexture
		 */
		struct NkTexAgentMessage {
				NkTexAgentRole role = NkTexAgentRole::NK_UTILISATEUR; ///< qui parle
				NkString texte; ///< ce qui est dit
				NkVector<NkTexAppel> appels; ///< assistant : ses appels natifs
				NkString idAppel, nomOutil;	 ///< outil : l'appel auquel ce resultat repond
				NkString image;				 ///< un PNG en base64, joint a un message d'utilisateur
		};

		/**
		 * @brief Ce que l'utilisateur voit passer : une action, ou une phrase dite en chemin.
		 * @ingroup NKTexture
		 */
		struct NkTexEtape {
				NkString outil; ///< vide : une phrase du modele, dans `ligne`
				NkString ligne; ///< « Couche « mousse » posée »
				NkString arguments, resultat; ///< les arguments de l'appel, et ce qui est revenu au modele
				bool refus = false, change = false; ///< l'appel a ete refuse ; la matiere a change
		};

		/**
		 * @brief Ou en est l'assistant : au repos, en attente du modele, ou en train d'executer des outils.
		 * @ingroup NKTexture
		 */
		enum class NkTexAgentEtat : uint8 { NK_REPOS = 0, NK_MODELE, NK_OUTILS };
		/**
		 * @brief Comment la derniere demande a fini : rien encore, finie, plafond de tours, arretee, echec du service.
		 * @ingroup NKTexture
		 */
		enum class NkTexAgentIssue : uint8 { NK_RIEN = 0, NK_FINI, NK_PLAFOND, NK_ARRETE, NK_ECHEC };

		/**
		 * @brief L'assistant des textures : une conversation libre, des outils, une boucle (sans reseau ni fenetre).
		 * @note La phrase part TELLE QUELLE au modele ; il repond ou appelle des outils, jusqu'a sa reponse. L'hote
		 *       transporte (NkTexAgentFil le fait avec NKConverse) et appelle Avancer a chaque image. UN Ctrl+Z
		 *       defait toute la demande.
		 * @ingroup NKTexture
		 */
		class NkTexAgent {
			public:
				uint32 toursMax = 20;	///< les reponses du modele dans une demande
				uint32 budget = 24000u; ///< les caracteres envoyes (hors images et outils) : l'ancien se resume
				bool reduit = false;	///< les outils essentiels seulement, pour un petit modele
				bool surPlace = false;	///< calcule sans autre fil (un banc, un serveur)
				NkString contexte;		///< ce que l'application sait et que la matiere ne dit pas : l'objet choisi
				NkTexOutillage outils; ///< la table des outils appliquee a l'atelier

				/**
				 * @brief Cree l'assistant d'un atelier.
				 * @param a L'atelier ; il doit vivre plus longtemps que l'assistant.
				 */
				explicit NkTexAgent(NkTexAtelier &a) : outils(a), mA(a) {
				}
				/**
				 * @brief Attend la fin d'un calcul en cours sur l'autre fil.
				 */
				~NkTexAgent() {
					Attendre();
				}
				NkTexAgent(const NkTexAgent &) = delete;
				NkTexAgent &operator=(const NkTexAgent &) = delete;

				/**
				 * @brief Une demande. La phrase entre telle quelle dans la conversation.
				 * @param sentence La demande de l'utilisateur.
				 */
				void Demander(const char *phrase);
				/**
				 * @brief Ou en est l'assistant.
				 * @return NK_REPOS, NK_MODELE (l'hote doit envoyer Messages puis appeler Recevoir) ou NK_OUTILS.
				 */
				NkTexAgentEtat Etat() const {
					return mEtat;
				}
				/**
				 * @brief Comment la derniere demande a fini.
				 * @return L'issue de la derniere demande.
				 */
				NkTexAgentIssue Issue() const { ///< comment la derniere demande a fini
					return mIssue;
				}
				/**
				 * @brief La conversation a envoyer, dans l'ordre, la consigne d'abord.
				 * @param out Recoit les messages.
				 */
				void Messages(NkVector<NkTexAgentMessage> &out) const;
				/**
				 * @brief Donne a l'assistant la reponse du modele.
				 * @param text Le texte du modele.
				 * @param calls Ses appels natifs ; vide : ils se lisent dans le texte.
				 */
				void Recevoir(const NkString &texte, const NkVector<NkTexAppel> &appels);
				/**
				 * @brief Le service n'a pas repondu : la demande s'arrete, ce qui est fait reste.
				 * @param error Ce que le service a dit.
				 */
				void Echouer(const NkString &erreur);
				/**
				 * @brief Arrete la demande en cours ; ce qui est fait reste, un calcul en cours est jete.
				 */
				void Arreter();
				/**
				 * @brief Execute un outil en attente ; a appeler a chaque image.
				 * @return Vrai si une etape vient de se faire.
				 */
				bool Avancer();
				/**
				 * @brief Une conversation neuve ; la matiere ne bouge pas.
				 */
				void Oublier();
				/**
				 * @brief Remet dans la conversation une demande d'avant, retrouvee dans une conversation rouverte.
				 * @param sentence La demande d'alors.
				 * @param answer La reponse d'alors.
				 */
				void Reprendre(const NkString &phrase, const NkString &reponse);

				/**
				 * @brief Les etapes de la demande en cours, ou de la derniere.
				 * @return Les etapes, dans l'ordre.
				 */
				const NkVector<NkTexEtape> &Etapes() const { ///< celles de la demande en cours, ou de la derniere
					return mEtapes;
				}
				/**
				 * @brief Ce que le modele a dit a la fin, ou pourquoi la demande s'est arretee.
				 * @return Le texte de la reponse.
				 */
				const NkString &Reponse() const { ///< ce que le modele a dit a la fin, ou pourquoi la demande s'est arretee
					return mReponse;
				}
				/**
				 * @brief La phrase de la demande en cours, ou de la derniere.
				 * @return La phrase.
				 */
				const NkString &Phrase() const {
					return mPhrase;
				}
				/**
				 * @brief Le nombre de reponses du modele recues dans cette demande.
				 * @return Le nombre de tours.
				 */
				uint32 Tours() const { ///< les reponses recues dans cette demande
					return mTours;
				}
				/**
				 * @brief Le nombre d'etapes de la demande qui ont change la matiere.
				 * @return Le nombre de changements.
				 */
				uint32 Changements() const;
				/**
				 * @brief Le nombre d'etapes de la demande qui ont ete refusees.
				 * @return Le nombre de refus.
				 */
				uint32 Refus() const;
				/**
				 * @brief Le nombre de demandes finies dans la conversation.
				 * @return Le nombre de demandes.
				 */
				uint32 Demandes() const {
					return (uint32)mPasses.Size();
				}

			private:
				struct Tour {
						NkString phrase, reponse;
				};
				struct Fait {
						NkString cle;
						uint32 version = 0, fois = 0;
				};
				void Attendre();
				void Executer(const NkTexAppel &ap);
				void Finir(const NkTexAppel &ap, const NkTexEffet &e);
				void Terminer(NkTexAgentIssue issue, const NkString &reponse);
				void Ranger(); ///< un graphe construit de rien se lit de gauche a droite
				void Dire(NkTexAgentRole role, const NkString &texte);
				void DecrireEtat(NkString &o) const;

				NkTexAtelier &mA;
				NkTexAgentEtat mEtat = NkTexAgentEtat::NK_REPOS;
				NkTexAgentIssue mIssue = NkTexAgentIssue::NK_RIEN;
				NkString mPhrase, mReponse;
				NkVector<Tour> mPasses;				 ///< les demandes finies
				NkString mBilan;					 ///< ce que les outils ont fait a la demande d'avant
				NkVector<NkTexAgentMessage> mCourant; ///< la demande en cours, en entier
				NkVector<NkTexEtape> mEtapes;
				NkVector<NkTexAppel> mFile;
				NkVector<Fait> mFaits; ///< pour voir un modele qui tourne en rond
				usize mRang = 0;
				bool mNatifs = false; ///< les appels en file sont natifs
				bool mRelance = false, mTourneEnRond = false;
				bool mDeRien = false; ///< cette demande a ouvert une matiere grise pour y construire
				uint32 mTours = 0, mVersionSienne = 0;

				threading::NkThread *mFil = nullptr; ///< le calcul d'un regard
				NkAtomicBool mFini{false};
				NkTexAppel mEnCalcul;
				bool mPerime = false; ///< ce calcul etait pour une demande arretee : son resultat se jette
				NkTexEffet mEffet;
				NkString mImage; ///< l'image du tour, envoyee apres tous ses resultats
		};

		/**
		 * @brief La consigne : constante, donc gardee en memoire par le service d'un appel a l'autre.
		 * @param out Recoit le texte de la consigne.
		 * @ingroup NKTexture
		 */
		void NkTexAgentConsigne(NkString &out);

		/**
		 * @brief CONTRE-EPREUVE des bancs : une demande ne s'arrete plus a `toursMax`.
		 * @param active Vrai pour casser volontairement, faux pour le comportement normal.
		 * @ingroup NKTexture
		 */
		void NkTexMutationSansPlafond(bool actif);

	} // namespace textures
} // namespace nkentseu
