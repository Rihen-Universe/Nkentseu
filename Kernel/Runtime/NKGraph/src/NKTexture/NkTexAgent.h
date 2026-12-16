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

		enum class NkTexAgentRole : uint8 { NK_SYSTEME = 0, NK_UTILISATEUR, NK_ASSISTANT, NK_OUTIL };
		struct NkTexAgentMessage {
				NkTexAgentRole role = NkTexAgentRole::NK_UTILISATEUR;
				NkString texte;
				NkVector<NkTexAppel> appels; ///< assistant : ses appels natifs
				NkString idAppel, nomOutil;	 ///< outil : l'appel auquel ce resultat repond
				NkString image;				 ///< un PNG en base64, joint a un message d'utilisateur
		};

		/// Ce que l'utilisateur voit passer : une action, ou une phrase dite en chemin.
		struct NkTexEtape {
				NkString outil; ///< vide : une phrase du modele, dans `ligne`
				NkString ligne; ///< « Couche « mousse » posée »
				NkString arguments, resultat;
				bool refus = false, change = false;
		};

		enum class NkTexAgentEtat : uint8 { NK_REPOS = 0, NK_MODELE, NK_OUTILS };
		enum class NkTexAgentIssue : uint8 { NK_RIEN = 0, NK_FINI, NK_PLAFOND, NK_ARRETE, NK_ECHEC };

		class NkTexAgent {
			public:
				uint32 toursMax = 20;	///< les reponses du modele dans une demande
				uint32 budget = 24000u; ///< les caracteres envoyes (hors images et outils) : l'ancien se resume
				bool reduit = false;	///< les outils essentiels seulement, pour un petit modele
				bool surPlace = false;	///< calcule sans autre fil (un banc, un serveur)
				NkString contexte;		///< ce que l'application sait et que la matiere ne dit pas : l'objet choisi
				NkTexOutillage outils;

				explicit NkTexAgent(NkTexAtelier &a) : outils(a), mA(a) {
				}
				~NkTexAgent() {
					Attendre();
				}
				NkTexAgent(const NkTexAgent &) = delete;
				NkTexAgent &operator=(const NkTexAgent &) = delete;

				/// Une demande. La phrase entre telle quelle dans la conversation.
				void Demander(const char *phrase);
				NkTexAgentEtat Etat() const {
					return mEtat;
				}
				NkTexAgentIssue Issue() const { ///< comment la derniere demande a fini
					return mIssue;
				}
				/// La conversation a envoyer, dans l'ordre, la consigne d'abord.
				void Messages(NkVector<NkTexAgentMessage> &out) const;
				/// La reponse du modele : son texte, et ses appels natifs (sinon ils se lisent dans le texte).
				void Recevoir(const NkString &texte, const NkVector<NkTexAppel> &appels);
				/// Le service n'a pas repondu : la demande s'arrete, ce qui est fait reste.
				void Echouer(const NkString &erreur);
				void Arreter();
				/// A chaque image. Vrai : une etape vient de se faire.
				bool Avancer();
				/// Une conversation neuve ; la matiere ne bouge pas.
				void Oublier();
				/// Une demande d'avant, retrouvee dans une conversation rouverte.
				void Reprendre(const NkString &phrase, const NkString &reponse);

				const NkVector<NkTexEtape> &Etapes() const { ///< celles de la demande en cours, ou de la derniere
					return mEtapes;
				}
				const NkString &Reponse() const { ///< ce que le modele a dit a la fin, ou pourquoi la demande s'est arretee
					return mReponse;
				}
				const NkString &Phrase() const {
					return mPhrase;
				}
				uint32 Tours() const { ///< les reponses recues dans cette demande
					return mTours;
				}
				uint32 Changements() const;
				uint32 Refus() const;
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

		/// La consigne : constante, donc gardee en memoire par le service d'un appel a l'autre.
		void NkTexAgentConsigne(NkString &out);

		/// CONTRE-EPREUVE des bancs : vrai, une demande ne s'arrete plus a `toursMax`.
		void NkTexMutationSansPlafond(bool actif);

	} // namespace textures
} // namespace nkentseu
