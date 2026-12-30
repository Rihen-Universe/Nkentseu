/**
 * @file NkTexAgent.h
 * @brief L'ASSISTANT DES TEXTURES : UNE CONVERSATION LIBRE, DES OUTILS, UNE BOUCLE (16/12/2026)
 * @details La phrase de l'utilisateur part TELLE QUELLE au modele. Le modele repond, ou appelle des
 *          outils ; chaque appel est execute, son resultat lui revient, et il continue, jusqu'a sa
 *          reponse en francais. Le lexique (NkTexIA) n'y touche pas : il reste le secours quand
 *          aucun modele n'est la.
 *
 *          LA BOUCLE SEULE : ni reseau, ni fenetre. L'hote transporte (NkTexAgentConverse.h le fait
 *          avec NKConverse) et appelle Advance a chaque image :
 *
 *              agent.Ask("pourquoi c'est si brillant ?");
 *              while (agent.State() != NkTexAgentState::NK_TexAgentState_Rest)
 *                  if (agent.State() == NkTexAgentState::NK_TexAgentState_Model) agent.Receive(texte, appels);
 *                  else agent.Advance();
 *
 *          Un outil par appel de Advance, et les images se calculent sur un autre fil : la fenetre
 *          ne gele pas. UN Ctrl+Z defait toute la demande (NkTexDocument::OpenJob).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKGRAPH_NKTEXAGENT_H__
#define __NKENTSEU_NKGRAPH_NKTEXAGENT_H__

#include "NKTexture/NkTexTools.h"

#include "NKCore/NkAtomic.h"

namespace nkentseu {
	namespace textures {

		/**
		 * @enum NkTexAgentRole
		 * @brief Qui parle dans la conversation : la consigne, l'utilisateur, le modele, ou le resultat d'un outil.
		 * @ingroup NKTexture
		 */
		enum class NkTexAgentRole : uint8 {
			NK_TexAgentRole_System = 0, ///< la consigne
			NK_TexAgentRole_User, ///< l'utilisateur
			NK_TexAgentRole_Assistant, ///< le modele
			NK_TexAgentRole_Tool ///< le resultat d'un outil
		};

		/**
		 * @struct NkTexAgentMessage
		 * @brief Un message de la conversation envoyee au modele.
		 * @ingroup NKTexture
		 */
		struct NkTexAgentMessage {
				NkTexAgentRole role = NkTexAgentRole::NK_TexAgentRole_User; ///< qui parle
				NkString text;												///< ce qui est dit
				NkVector<NkTexCall> calls;									///< assistant : ses appels natifs
				NkString idCall, nameTool; ///< outil : l'appel auquel ce resultat repond
				NkString image;			   ///< un PNG en base64, joint a un message d'utilisateur
		};

		/**
		 * @struct NkTexStep
		 * @brief Ce que l'utilisateur voit passer : une action, ou une phrase dite en chemin.
		 * @ingroup NKTexture
		 */
		struct NkTexStep {
				NkString tool;						  ///< vide : une phrase du modele, dans `line`
				NkString line;						  ///< « Couche « mousse » posée »
				NkString arguments, result;			  ///< les arguments de l'appel, et ce qui est revenu au modele
				bool refusal = false, change = false; ///< l'appel a ete refuse ; la matiere a change
		};

		/**
		 * @enum NkTexAgentState
		 * @brief Ou en est l'assistant : au repos, en attente du modele, ou en train d'executer des outils.
		 * @ingroup NKTexture
		 */
		enum class NkTexAgentState : uint8 {
			NK_TexAgentState_Rest = 0, ///< rien en cours
			NK_TexAgentState_Model, ///< en attente de la reponse du modele
			NK_TexAgentState_Tools ///< des outils s'executent
		};
		/**
		 * @enum NkTexAgentIssue
		 * @brief Comment la derniere demande a fini : rien encore, finie, plafond de tours, arretee, echec du service.
		 * @ingroup NKTexture
		 */
		enum class NkTexAgentIssue : uint8 {
			NK_TexAgentIssue_Nothing = 0, ///< aucune demande finie
			NK_TexAgentIssue_Finished, ///< le modele a repondu
			NK_TexAgentIssue_Cap, ///< le plafond de tours est atteint
			NK_TexAgentIssue_Stop, ///< arretee par l'utilisateur
			NK_TexAgentIssue_Failure ///< le service a echoue
		};

		/**
		 * @class NkTexAgent
		 * @brief L'assistant des textures : une conversation libre, des outils, une boucle (sans reseau ni fenetre).
		 * @note La phrase part TELLE QUELLE au modele ; il repond ou appelle des outils, jusqu'a sa reponse. L'hote
		 *       transporte (NkTexAgentThread le fait avec NKConverse) et appelle Advance a chaque image. UN Ctrl+Z
		 *       defait toute la demande.
		 * @ingroup NKTexture
		 */
		class NkTexAgent {
			public:
				uint32 turnsMax = 20;	///< les reponses du modele dans une demande
				uint32 budget = 24000u; ///< les caracteres envoyes (hors images et outils) : l'ancien se resume
				bool reduced = false;	///< les outils essentiels seulement, pour un petit modele
				bool inPlace = false;	///< calcule sans autre fil (un banc, un serveur)
				NkString context;		///< ce que l'application sait et que la matiere ne dit pas : l'objet choisi
				NkTexTooling tools;		///< la table des outils appliquee a l'atelier

				/**
				 * @brief Cree l'assistant d'un atelier.
				 * @param a L'atelier ; il doit vivre plus longtemps que l'assistant.
				 */
				explicit NkTexAgent(NkTexWorkshop &a) : tools(a), mA(a) {
				}

				/**
				 * @brief Attend la fin d'un calcul en cours sur l'autre fil.
				 */
				~NkTexAgent() {
					Wait();
				}

				/// @brief Pas de copie : l'assistant tient son atelier et son fil.
				NkTexAgent(const NkTexAgent &) = delete;
				/// @brief Pas d'affectation par copie.
				NkTexAgent &operator=(const NkTexAgent &) = delete;

				/**
				 * @fn Ask
				 * @brief Une demande. La phrase entre telle quelle dans la conversation.
				 * @param sentence La demande de l'utilisateur.
				 */
				void Ask(const char *sentence);

				/**
				 * @fn State
				 * @brief Ou en est l'assistant.
				 * @return NK_TexAgentState_Rest, NK_TexAgentState_Model (l'hote doit envoyer Messages puis appeler
				 * Receive) ou NK_TexAgentState_Tools.
				 */
				NkTexAgentState State() const {
					return mState;
				}

				/**
				 * @fn Issue
				 * @brief Comment la derniere demande a fini.
				 * @return L'issue de la derniere demande.
				 */
				NkTexAgentIssue Issue() const { ///< comment la derniere demande a fini
					return mIssue;
				}

				/**
				 * @fn Messages
				 * @brief La conversation a envoyer, dans l'ordre, la consigne d'abord.
				 * @param out Recoit les messages.
				 */
				void Messages(NkVector<NkTexAgentMessage> &out) const;
				/**
				 * @fn Receive
				 * @brief Donne a l'assistant la reponse du modele.
				 * @param text Le texte du modele.
				 * @param calls Ses appels natifs ; vide : ils se lisent dans le texte.
				 */
				void Receive(const NkString &text, const NkVector<NkTexCall> &calls);
				/**
				 * @fn Fail
				 * @brief Le service n'a pas repondu : la demande s'arrete, ce qui est fait reste.
				 * @param error Ce que le service a dit.
				 */
				void Fail(const NkString &error);
				/**
				 * @fn Stop
				 * @brief Arrete la demande en cours ; ce qui est fait reste, un calcul en cours est jete.
				 */
				void Stop();
				/**
				 * @fn Advance
				 * @brief Execute un outil en attente ; a appeler a chaque image.
				 * @return Vrai si une etape vient de se faire.
				 */
				bool Advance();
				/**
				 * @fn Forget
				 * @brief Une conversation neuve ; la matiere ne bouge pas.
				 */
				void Forget();
				/**
				 * @fn Resume
				 * @brief Remet dans la conversation une demande d'avant, retrouvee dans une conversation rouverte.
				 * @param sentence La demande d'alors.
				 * @param answer La reponse d'alors.
				 */
				void Resume(const NkString &sentence, const NkString &answer);

				/**
				 * @fn Steps
				 * @brief Les etapes de la demande en cours, ou de la derniere.
				 * @return Les etapes, dans l'ordre.
				 */
				const NkVector<NkTexStep> &Steps() const { ///< celles de la demande en cours, ou de la derniere
					return mSteps;
				}

				/**
				 * @fn Answer
				 * @brief Ce que le modele a dit a la fin, ou pourquoi la demande s'est arretee.
				 * @return Le texte de la reponse.
				 */
				const NkString &
				Answer() const { ///< ce que le modele a dit a la fin, ou pourquoi la demande s'est arretee
					return mAnswer;
				}

				/**
				 * @fn Sentence
				 * @brief La phrase de la demande en cours, ou de la derniere.
				 * @return La phrase.
				 */
				const NkString &Sentence() const {
					return mSentence;
				}

				/**
				 * @fn Turns
				 * @brief Le nombre de reponses du modele recues dans cette demande.
				 * @return Le nombre de tours.
				 */
				uint32 Turns() const { ///< les reponses recues dans cette demande
					return mTurns;
				}

				/**
				 * @fn Changes
				 * @brief Le nombre d'etapes de la demande qui ont change la matiere.
				 * @return Le nombre de changements.
				 */
				uint32 Changes() const;
				/**
				 * @fn Refusal
				 * @brief Le nombre d'etapes de la demande qui ont ete refusees.
				 * @return Le nombre de refus.
				 */
				uint32 Refusal() const;

				/**
				 * @fn Requests
				 * @brief Le nombre de demandes finies dans la conversation.
				 * @return Le nombre de demandes.
				 */
				uint32 Requests() const {
					return (uint32)mPasses.Size();
				}

			private:
				struct Turn {
						NkString sentence, answer;
				};

				struct Done {
						NkString key;
						uint32 version = 0, times = 0;
				};

				void Wait();
				void Execute(const NkTexCall &ap);
				void Finish(const NkTexCall &ap, const NkTexEffect &e);
				void Terminate(NkTexAgentIssue issue, const NkString &answer);
				void Arrange(); ///< un graphe construit de rien se lit de gauche a droite
				void Say(NkTexAgentRole role, const NkString &text);
				void DescribeState(NkString &o) const;

				NkTexWorkshop &mA;
				NkTexAgentState mState = NkTexAgentState::NK_TexAgentState_Rest;
				NkTexAgentIssue mIssue = NkTexAgentIssue::NK_TexAgentIssue_Nothing;
				NkString mSentence, mAnswer;
				NkVector<Turn> mPasses;				  ///< les demandes finies
				NkString mReport;					  ///< ce que les outils ont fait a la demande d'avant
				NkVector<NkTexAgentMessage> mCurrent; ///< la demande en cours, en entier
				NkVector<NkTexStep> mSteps;
				NkVector<NkTexCall> mFile;
				NkVector<Done> mDone; ///< pour voir un modele qui tourne en rond
				usize mRank = 0;
				bool mNative = false; ///< les appels en file sont natifs
				bool mRelaunch = false, mRotateInRound = false;
				bool mOfNothing = false; ///< cette demande a ouvert une matiere grise pour y construire
				uint32 mTurns = 0, mVersionOwn = 0;

				threading::NkThread *mThread = nullptr; ///< le calcul d'un regard
				NkAtomicBool mFinished{false};
				NkTexCall mInCalc;
				bool mStale = false; ///< ce calcul etait pour une demande arretee : son resultat se jette
				NkTexEffect mEffect;
				NkString mImage; ///< l'image du tour, envoyee apres tous ses resultats
		};

		/**
		 * @fn NkTexAgentInstruction
		 * @brief La consigne : constante, donc gardee en memoire par le service d'un appel a l'autre.
		 * @param out Recoit le texte de la consigne.
		 * @ingroup NKTexture
		 */
		void NkTexAgentInstruction(NkString &out);

		/**
		 * @fn NkTexMutationNoCap
		 * @brief CONTRE-EPREUVE des bancs : une demande ne s'arrete plus a `turnsMax`.
		 * @param active Vrai pour casser volontairement, faux pour le comportement normal.
		 * @ingroup NKTexture
		 */
		void NkTexMutationNoCap(bool active);

	} // namespace textures
} // namespace nkentseu

#endif // __NKENTSEU_NKGRAPH_NKTEXAGENT_H__
