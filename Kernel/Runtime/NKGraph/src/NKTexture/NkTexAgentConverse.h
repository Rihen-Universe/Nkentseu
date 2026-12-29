#pragma once

#ifndef __NKENTSEU_NKGRAPH_NKTEXAGENTCONVERSE_H__
#define __NKENTSEU_NKGRAPH_NKTEXAGENTCONVERSE_H__
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexAgentConverse.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// L'ASSISTANT DES TEXTURES BRANCHE SUR UN MODELE (16/12/2026) : NkTexAgent d'un cote, les fournisseurs
// de NKConverse de l'autre (Ollama, OpenAI et compatibles, Anthropic, Claude Code, un processus). Le
// format des outils est celui de CHACUN : natif quand le modele sait, sinon des blocs <outil> dans le
// texte, et un refus des outils natifs fait repasser en texte sans perdre la demande.
//
// L'envoi est hors du fil (NkAIChatSend) : Advance se lit a chaque image et ne bloque jamais.
// Un en-tete seul, pour les hotes qui ont deja NKConverse (NKCraft, le banc) ; NkTexAgent n'en depend pas.

#include "NKConverse/NkConverseChatStream.h"
#include "NKTexture/NkTexAgent.h"

namespace nkentseu {
	namespace textures {

		/**
		 * @fn NkTexSmallModel
		 * @brief Dit si un modele est petit (moins de 5 milliards de parametres) : il se perd dans vingt outils, on lui
		 * en donne moins.
		 * @param parameters La taille annoncee par le service, par exemple « 3.8B » ou « 500M ».
		 * @return Vrai pour moins de 5 B, ou une taille en M ; faux si le service ne dit pas sa taille.
		 * @ingroup NKTexture
		 */
		inline bool NkTexSmallModel(const NkString &parameters) {
			float32 v = 0.f;
			const usize n = parameters.Length();
			const char u = n ? parameters.CStr()[n - 1] : 0;
			if (u != 'B' && u != 'b' && u != 'M' && u != 'm')
				return false; // le service ne dit pas sa taille
			return NkTexReadNumber(NkString(parameters.CStr(), n - 1).CStr(), v) && (u == 'M' || u == 'm' || v < 5.f);
		}

		/**
		 * @class NkTexAgentThread
		 * @brief L'assistant des textures branche sur un modele de NKConverse, sans jamais bloquer l'image.
		 * @note L'envoi est hors du fil (NkEnvoiChatIA) : appelle Advance a chaque image. Les outils partent en natif
		 *       quand le modele sait, sinon decrits dans la consigne ; un refus des outils natifs repasse en texte.
		 * @ingroup NKTexture
		 */
		class NkTexAgentThread {
			public:
				NkTexAgent agent;					   ///< l'assistant lui-meme (la boucle de messages et d'outils)
				converse::NkProviderSettings settings; ///< le fournisseur et le modele choisis
				NkString key;						   ///< en memoire seulement
				int32 toolsModel = -1; ///< ce que le service dit du modele : 1 il appelle des outils, 0 non, -1 inconnu
				int32 windowMax = 16384; ///< la plus grande fenetre qu'on demande a Ollama : elle coute de la memoire

				/**
				 * @brief Branche l'assistant sur un atelier.
				 * @param a L'atelier que l'assistant modifie ; il doit vivre plus longtemps que le fil.
				 */
				explicit NkTexAgentThread(NkTexWorkshop &a) : agent(a) {
				}

				/**
				 * @fn Busy
				 * @brief Dit si une demande est en cours.
				 * @return Vrai tant que l'assistant n'est pas au repos.
				 */
				bool Busy() const {
					return agent.State() != NkTexAgentState::NK_TexAgentState_Rest;
				}

				/**
				 * @fn Ask
				 * @brief Lance une demande ; une requete en cours est annulee.
				 * @param sentence La demande, en langue naturelle.
				 * @note Un autre modele que celui qui a refuse les outils natifs retente le natif.
				 */
				void Ask(const char *sentence) {
					mSend.Cancel();
					if (mText && !(mModelText == settings.model)) // un autre modele : il aura sa chance en natif
						mText = false;
					agent.Ask(sentence);
				}

				/**
				 * @fn Stop
				 * @brief Arrete la demande en cours : la requete est coupee au paquet suivant, sans attendre.
				 */
				void Stop() {
					mSend.Cancel(); // coupe la requete au paquet suivant, sans attendre
					agent.Stop();
				}

				/**
				 * @fn Advance
				 * @brief Fait avancer la demande ; a appeler a chaque image, ne bloque jamais.
				 * @return Vrai si quelque chose s'est passe (une reponse, une etape, la fin).
				 */
				bool Advance() {
					if (!Busy())
						return false;
					if (agent.State() == NkTexAgentState::NK_TexAgentState_Tools)
						return agent.Advance();
					if (!mSend.InProgress()) {
						Run();
						return false;
					}
					converse::NkAIResponse r;
					if (!mSend.Harvest(r))
						return false;
					if (!r.ok) {
						if (r.diag == converse::NkAIDiagnosis::NK_AIDiagnosis_Tools_Refused && mNative) {
							mText = true; // le meme tour repart, les outils decrits dans la consigne
							mModelText = settings.model;
							return false;
						}
						diagnostic = r.diag;
						agent.Fail(r.error);
						return true;
					}
					NkVector<NkTexCall> calls;
					for (usize i = 0; i < r.calls.Size(); ++i) {
						NkTexCall a;
						a.id = r.calls[i].id;
						a.name = r.calls[i].name;
						a.arguments = r.calls[i].arguments;
						calls.PushBack(a);
					}
					tokensInput += r.inputTokens;
					tokensOutput += r.outputTokens;
					seconds += mSend.Seconds();
					agent.Receive(r.text, calls);
					return true;
				}

				/**
				 * @fn TextInProgress
				 * @brief Ce que le modele est en train d'ecrire, sans ses blocs d'outils.
				 * @return Le texte recu jusqu'ici ; vide si rien n'est en cours.
				 */
				NkString TextInProgress() {
					return mSend.InProgress() ? converse::NkAITextWithoutTools(mSend.TextInProgress()) : NkString();
				}

				/**
				 * @fn Native
				 * @brief Dit comment partent les outils.
				 * @return Vrai : par l'interface du service ; faux : decrits dans la consigne.
				 */
				bool Native() const {
					return mNative;
				}

				converse::NkAIDiagnosis diagnostic =
					converse::NkAIDiagnosis::NK_AIDiagnosis_OK; ///< pourquoi la derniere demande a echoue
				uint64 tokensInput = 0, tokensOutput = 0;		///< les jetons comptes par le service, cumules
				float64 seconds = 0.0;							///< passees a attendre le modele

				/**
				 * @fn Query
				 * @brief Construit la requete telle qu'elle partira (le banc la lit).
				 * @param q Recoit la requete : outils (reduits pour un petit modele), messages, images.
				 */
				void Query(converse::NkAIRequest &q) {
					mNative = !mText && converse::NkAINativeTools(settings, toolsModel);
					q = converse::NkAIRequest();
					q.nativeTools = mNative;
					for (uint32 i = 0; i < NkTexToolCount(); ++i) {
						const NkTexTool &o = NkTexToolAt(i);
						if (agent.reduced && !o.essential)
							continue;
						converse::NkAITool d;
						d.name = NkString(o.name);
						d.description = NkString(o.description);
						d.schema = NkString(o.schema);
						q.tools.PushBack(d);
					}
					NkVector<NkTexAgentMessage> m;
					agent.Messages(m);
					for (usize i = 0; i < m.Size(); ++i) {
						converse::NkAIMessage c;
						c.role =
							m[i].role == NkTexAgentRole::NK_TexAgentRole_System ? converse::NkAIRole::NK_AIRole_System
							: m[i].role == NkTexAgentRole::NK_TexAgentRole_Assistant
								? converse::NkAIRole::NK_AIRole_Assistant
							: m[i].role == NkTexAgentRole::NK_TexAgentRole_Tool ? converse::NkAIRole::NK_AIRole_Tool
																				: converse::NkAIRole::NK_AIRole_User;
						c.text = m[i].text;
						if (i == 0 && !mNative)
							converse::NkAITextToolsInstruction(q.tools, c.text);
						for (usize k = 0; k < m[i].calls.Size(); ++k) {
							converse::NkToolCall a;
							a.id = m[i].calls[k].id;
							a.name = m[i].calls[k].name;
							a.arguments = m[i].calls[k].arguments;
							c.calls.PushBack(a);
						}
						c.callId = m[i].idCall;
						c.toolName = m[i].nameTool;
						if (!m[i].image.Empty())
							c.images.PushBack(m[i].image);
						q.messages.PushBack(c);
					}
				}

			private:
				void Run() {
					converse::NkAIRequest q;
					Query(q);
					converse::NkProviderSettings r = settings;
					if (r.kind == converse::NkProviderKind::NK_ProviderKind_Ollama && r.context > 0) {
						// la fenetre suit l'invite : trop courte, Ollama jette le DEBUT, donc la consigne (mesure
						// d'Unkeny, 06/12)
						usize n = 0;
						for (usize i = 0; i < q.messages.Size(); ++i)
							n += q.messages[i].text.Length() + 64u + q.messages[i].images.Size() * 3000u;
						for (usize i = 0; mNative && i < q.tools.Size(); ++i)
							n +=
								q.tools[i].name.Length() + q.tools[i].description.Length() + q.tools[i].schema.Length();
						const int32 need = (int32)(n / 3u) + 1536;
						while (r.context < need && r.context < windowMax)
							r.context += 4096;
						r.maxOutput = r.maxOutput > 0 && r.maxOutput < 1536 ? r.maxOutput
																			: 1536; // un modele qui boucle s'arrete la
					}
					NkString pq;
					if (!mSend.Launch(r, key, q, pq))
						agent.Fail(pq);
				}

				converse::NkAIChatSend mSend;
				bool mNative = true;
				bool mText = false; ///< ce modele a refuse les outils natifs
				NkString mModelText;
		};

	} // namespace textures
} // namespace nkentseu

#endif // __NKENTSEU_NKGRAPH_NKTEXAGENTCONVERSE_H__
