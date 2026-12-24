#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexAgentConverse.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// L'ASSISTANT DES TEXTURES BRANCHE SUR UN MODELE (16/12/2026) : NkTexAgent d'un cote, les fournisseurs
// de NKConverse de l'autre (Ollama, OpenAI et compatibles, Anthropic, Claude Code, un processus). Le
// format des outils est celui de CHACUN : natif quand le modele sait, sinon des blocs <outil> dans le
// texte, et un refus des outils natifs fait repasser en texte sans perdre la demande.
//
// L'envoi est hors du fil (NkAIChatSend) : Avancer se lit a chaque image et ne bloque jamais.
// Un en-tete seul, pour les hotes qui ont deja NKConverse (NKCraft, le banc) ; NkTexAgent n'en depend pas.

#include "NKConverse/NkConverseChatStream.h"
#include "NKTexture/NkTexAgent.h"

namespace nkentseu {
	namespace textures {

		/// Un petit modele (moins de 5 milliards de parametres) : il se perd dans vingt outils, on lui en donne moins.
		inline bool NkTexPetitModele(const NkString &parametres) {
			float32 v = 0.f;
			const usize n = parametres.Length();
			const char u = n ? parametres.CStr()[n - 1] : 0;
			if (u != 'B' && u != 'b' && u != 'M' && u != 'm')
				return false; // le service ne dit pas sa taille
			return NkTexLireNombre(NkString(parametres.CStr(), n - 1).CStr(), v) && (u == 'M' || u == 'm' || v < 5.f);
		}

		class NkTexAgentFil {
			public:
				NkTexAgent agent;
				converse::NkProviderSettings reglages;
				NkString cle;		   ///< en memoire seulement
				int32 outilsModele = -1; ///< ce que le service dit du modele : 1 il appelle des outils, 0 non, -1 inconnu
				int32 fenetreMax = 16384; ///< la plus grande fenetre qu'on demande a Ollama : elle coute de la memoire

				explicit NkTexAgentFil(NkTexAtelier &a) : agent(a) {
				}
				bool Occupe() const {
					return agent.Etat() != NkTexAgentEtat::NK_REPOS;
				}
				void Demander(const char *phrase) {
					mEnvoi.Cancel();
					if (mTexte && !(mModeleTexte == reglages.model)) // un autre modele : il aura sa chance en natif
						mTexte = false;
					agent.Demander(phrase);
				}
				void Arreter() {
					mEnvoi.Cancel(); // coupe la requete au paquet suivant, sans attendre
					agent.Arreter();
				}
				/// A chaque image. Vrai : quelque chose s'est passe (une reponse, une etape, la fin).
				bool Avancer() {
					if (!Occupe())
						return false;
					if (agent.Etat() == NkTexAgentEtat::NK_OUTILS)
						return agent.Avancer();
					if (!mEnvoi.InProgress()) {
						Lancer();
						return false;
					}
					converse::NkAIResponse r;
					if (!mEnvoi.Harvest(r))
						return false;
					if (!r.ok) {
						if (r.diag == converse::NkAIDiagnosis::NK_AIDiagnosis_Tools_Refused && mNatifs) {
							mTexte = true; // le meme tour repart, les outils decrits dans la consigne
							mModeleTexte = reglages.model;
							return false;
						}
						diagnostic = r.diag;
						agent.Echouer(r.error);
						return true;
					}
					NkVector<NkTexAppel> appels;
					for (usize i = 0; i < r.calls.Size(); ++i) {
						NkTexAppel a;
						a.id = r.calls[i].id;
						a.nom = r.calls[i].name;
						a.arguments = r.calls[i].arguments;
						appels.PushBack(a);
					}
					jetonsEntree += r.inputTokens;
					jetonsSortie += r.outputTokens;
					secondes += mEnvoi.Seconds();
					agent.Recevoir(r.text, appels);
					return true;
				}
				/// Ce que le modele est en train d'ecrire, sans ses blocs d'outils.
				NkString TexteEnCours() {
					return mEnvoi.InProgress() ? converse::NkAITextWithoutTools(mEnvoi.TextInProgress()) : NkString();
				}
				/// Les outils partent-ils par l'interface du service (vrai), ou dans la consigne ?
				bool Natifs() const {
					return mNatifs;
				}

				converse::NkAIDiagnosis diagnostic = converse::NkAIDiagnosis::NK_AIDiagnosis_OK; ///< pourquoi la derniere demande a echoue
				uint64 jetonsEntree = 0, jetonsSortie = 0;
				float64 secondes = 0.0; ///< passees a attendre le modele

				/// La requete telle qu'elle partira : le banc la lit.
				void Requete(converse::NkAIRequest &q) {
					mNatifs = !mTexte && converse::NkAINativeTools(reglages, outilsModele);
					q = converse::NkAIRequest();
					q.nativeTools = mNatifs;
					for (uint32 i = 0; i < NkTexOutilCount(); ++i) {
						const NkTexOutil &o = NkTexOutilAt(i);
						if (agent.reduit && !o.essentiel)
							continue;
						converse::NkAITool d;
						d.name = NkString(o.nom);
						d.description = NkString(o.description);
						d.schema = NkString(o.schema);
						q.tools.PushBack(d);
					}
					NkVector<NkTexAgentMessage> m;
					agent.Messages(m);
					for (usize i = 0; i < m.Size(); ++i) {
						converse::NkAIMessage c;
						c.role = m[i].role == NkTexAgentRole::NK_SYSTEME ? converse::NkAIRole::NK_AIRole_System : m[i].role == NkTexAgentRole::NK_ASSISTANT ? converse::NkAIRole::NK_AIRole_Assistant : m[i].role == NkTexAgentRole::NK_OUTIL ? converse::NkAIRole::NK_AIRole_Tool : converse::NkAIRole::NK_AIRole_User;
						c.text = m[i].texte;
						if (i == 0 && !mNatifs)
							converse::NkAITextToolsInstruction(q.tools, c.text);
						for (usize k = 0; k < m[i].appels.Size(); ++k) {
							converse::NkToolCall a;
							a.id = m[i].appels[k].id;
							a.name = m[i].appels[k].nom;
							a.arguments = m[i].appels[k].arguments;
							c.calls.PushBack(a);
						}
						c.callId = m[i].idAppel;
						c.toolName = m[i].nomOutil;
						if (!m[i].image.Empty())
							c.images.PushBack(m[i].image);
						q.messages.PushBack(c);
					}
				}

			private:
				void Lancer() {
					converse::NkAIRequest q;
					Requete(q);
					converse::NkProviderSettings r = reglages;
					if (r.kind == converse::NkProviderKind::NK_ProviderKind_Ollama && r.context > 0) {
						// la fenetre suit l'invite : trop courte, Ollama jette le DEBUT, donc la consigne (mesure d'Unkeny, 06/12)
						usize n = 0;
						for (usize i = 0; i < q.messages.Size(); ++i)
							n += q.messages[i].text.Length() + 64u + q.messages[i].images.Size() * 3000u;
						for (usize i = 0; mNatifs && i < q.tools.Size(); ++i)
							n += q.tools[i].name.Length() + q.tools[i].description.Length() + q.tools[i].schema.Length();
						const int32 besoin = (int32)(n / 3u) + 1536;
						while (r.context < besoin && r.context < fenetreMax)
							r.context += 4096;
						r.maxOutput = r.maxOutput > 0 && r.maxOutput < 1536 ? r.maxOutput : 1536; // un modele qui boucle s'arrete la
					}
					NkString pq;
					if (!mEnvoi.Launch(r, cle, q, pq))
						agent.Echouer(pq);
				}

				converse::NkAIChatSend mEnvoi;
				bool mNatifs = true;
				bool mTexte = false; ///< ce modele a refuse les outils natifs
				NkString mModeleTexte;
		};

	} // namespace textures
} // namespace nkentseu
