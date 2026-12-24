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
// L'envoi est hors du fil (NkEnvoiChatIA) : Avancer se lit a chaque image et ne bloque jamais.
// Un en-tete seul, pour les hotes qui ont deja NKConverse (NKCraft, le banc) ; NkTexAgent n'en depend pas.

#include "NKConverse/NkConverseChatFlux.h"
#include "NKTexture/NkTexAgent.h"

namespace nkentseu {
	namespace textures {

		/**
		 * @brief Dit si un modele est petit (moins de 5 milliards de parametres) : il se perd dans vingt outils, on lui en donne moins.
		 * @param parameters La taille annoncee par le service, par exemple « 3.8B » ou « 500M ».
		 * @return Vrai pour moins de 5 B, ou une taille en M ; faux si le service ne dit pas sa taille.
		 * @ingroup NKTexture
		 */
		inline bool NkTexPetitModele(const NkString &parametres) {
			float32 v = 0.f;
			const usize n = parametres.Length();
			const char u = n ? parametres.CStr()[n - 1] : 0;
			if (u != 'B' && u != 'b' && u != 'M' && u != 'm')
				return false; // le service ne dit pas sa taille
			return NkTexLireNombre(NkString(parametres.CStr(), n - 1).CStr(), v) && (u == 'M' || u == 'm' || v < 5.f);
		}

		/**
		 * @brief L'assistant des textures branche sur un modele de NKConverse, sans jamais bloquer l'image.
		 * @note L'envoi est hors du fil (NkEnvoiChatIA) : appelle Avancer a chaque image. Les outils partent en natif
		 *       quand le modele sait, sinon decrits dans la consigne ; un refus des outils natifs repasse en texte.
		 * @ingroup NKTexture
		 */
		class NkTexAgentFil {
			public:
				NkTexAgent agent; ///< l'assistant lui-meme (la boucle de messages et d'outils)
				converse::NkReglagesFournisseur reglages; ///< le fournisseur et le modele choisis
				NkString cle;		   ///< en memoire seulement
				int32 outilsModele = -1; ///< ce que le service dit du modele : 1 il appelle des outils, 0 non, -1 inconnu
				int32 fenetreMax = 16384; ///< la plus grande fenetre qu'on demande a Ollama : elle coute de la memoire

				/**
				 * @brief Branche l'assistant sur un atelier.
				 * @param a L'atelier que l'assistant modifie ; il doit vivre plus longtemps que le fil.
				 */
				explicit NkTexAgentFil(NkTexAtelier &a) : agent(a) {
				}
				/**
				 * @brief Dit si une demande est en cours.
				 * @return Vrai tant que l'assistant n'est pas au repos.
				 */
				bool Occupe() const {
					return agent.Etat() != NkTexAgentEtat::NK_REPOS;
				}
				/**
				 * @brief Lance une demande ; une requete en cours est annulee.
				 * @param sentence La demande, en langue naturelle.
				 * @note Un autre modele que celui qui a refuse les outils natifs retente le natif.
				 */
				void Demander(const char *phrase) {
					mEnvoi.Annuler();
					if (mTexte && !(mModeleTexte == reglages.modele)) // un autre modele : il aura sa chance en natif
						mTexte = false;
					agent.Demander(phrase);
				}
				/**
				 * @brief Arrete la demande en cours : la requete est coupee au paquet suivant, sans attendre.
				 */
				void Arreter() {
					mEnvoi.Annuler(); // coupe la requete au paquet suivant, sans attendre
					agent.Arreter();
				}
				/**
				 * @brief Fait avancer la demande ; a appeler a chaque image, ne bloque jamais.
				 * @return Vrai si quelque chose s'est passe (une reponse, une etape, la fin).
				 */
				bool Avancer() {
					if (!Occupe())
						return false;
					if (agent.Etat() == NkTexAgentEtat::NK_OUTILS)
						return agent.Avancer();
					if (!mEnvoi.EnCours()) {
						Lancer();
						return false;
					}
					converse::NkReponseIA r;
					if (!mEnvoi.Recolter(r))
						return false;
					if (!r.ok) {
						if (r.diag == converse::NkDiagIA::NK_OUTILS_REFUSES && mNatifs) {
							mTexte = true; // le meme tour repart, les outils decrits dans la consigne
							mModeleTexte = reglages.modele;
							return false;
						}
						diagnostic = r.diag;
						agent.Echouer(r.erreur);
						return true;
					}
					NkVector<NkTexAppel> appels;
					for (usize i = 0; i < r.appels.Size(); ++i) {
						NkTexAppel a;
						a.id = r.appels[i].id;
						a.nom = r.appels[i].nom;
						a.arguments = r.appels[i].arguments;
						appels.PushBack(a);
					}
					jetonsEntree += r.jetonsEntree;
					jetonsSortie += r.jetonsSortie;
					secondes += mEnvoi.Secondes();
					agent.Recevoir(r.texte, appels);
					return true;
				}
				/**
				 * @brief Ce que le modele est en train d'ecrire, sans ses blocs d'outils.
				 * @return Le texte recu jusqu'ici ; vide si rien n'est en cours.
				 */
				NkString TexteEnCours() {
					return mEnvoi.EnCours() ? converse::NkIaTexteSansOutils(mEnvoi.TexteEnCours()) : NkString();
				}
				/**
				 * @brief Dit comment partent les outils.
				 * @return Vrai : par l'interface du service ; faux : decrits dans la consigne.
				 */
				bool Natifs() const {
					return mNatifs;
				}

				converse::NkDiagIA diagnostic = converse::NkDiagIA::NK_OK; ///< pourquoi la derniere demande a echoue
				uint64 jetonsEntree = 0, jetonsSortie = 0; ///< les jetons comptes par le service, cumules
				float64 secondes = 0.0; ///< passees a attendre le modele

				/**
				 * @brief Construit la requete telle qu'elle partira (le banc la lit).
				 * @param q Recoit la requete : outils (reduits pour un petit modele), messages, images.
				 */
				void Requete(converse::NkRequeteIA &q) {
					mNatifs = !mTexte && converse::NkIaOutilsNatifs(reglages, outilsModele);
					q = converse::NkRequeteIA();
					q.outilsNatifs = mNatifs;
					for (uint32 i = 0; i < NkTexOutilCount(); ++i) {
						const NkTexOutil &o = NkTexOutilAt(i);
						if (agent.reduit && !o.essentiel)
							continue;
						converse::NkOutilIA d;
						d.nom = NkString(o.nom);
						d.description = NkString(o.description);
						d.schema = NkString(o.schema);
						q.outils.PushBack(d);
					}
					NkVector<NkTexAgentMessage> m;
					agent.Messages(m);
					for (usize i = 0; i < m.Size(); ++i) {
						converse::NkMessageIA c;
						c.role = m[i].role == NkTexAgentRole::NK_SYSTEME ? converse::NkRoleIA::NK_SYSTEME : m[i].role == NkTexAgentRole::NK_ASSISTANT ? converse::NkRoleIA::NK_ASSISTANT : m[i].role == NkTexAgentRole::NK_OUTIL ? converse::NkRoleIA::NK_OUTIL : converse::NkRoleIA::NK_UTILISATEUR;
						c.texte = m[i].texte;
						if (i == 0 && !mNatifs)
							converse::NkIaConsigneOutilsTexte(q.outils, c.texte);
						for (usize k = 0; k < m[i].appels.Size(); ++k) {
							converse::NkAppelOutil a;
							a.id = m[i].appels[k].id;
							a.nom = m[i].appels[k].nom;
							a.arguments = m[i].appels[k].arguments;
							c.appels.PushBack(a);
						}
						c.idAppel = m[i].idAppel;
						c.nomOutil = m[i].nomOutil;
						if (!m[i].image.Empty())
							c.images.PushBack(m[i].image);
						q.messages.PushBack(c);
					}
				}

			private:
				void Lancer() {
					converse::NkRequeteIA q;
					Requete(q);
					converse::NkReglagesFournisseur r = reglages;
					if (r.genre == converse::NkGenreFournisseur::NK_OLLAMA && r.contexte > 0) {
						// la fenetre suit l'invite : trop courte, Ollama jette le DEBUT, donc la consigne (mesure d'Unkeny, 06/12)
						usize n = 0;
						for (usize i = 0; i < q.messages.Size(); ++i)
							n += q.messages[i].texte.Length() + 64u + q.messages[i].images.Size() * 3000u;
						for (usize i = 0; mNatifs && i < q.outils.Size(); ++i)
							n += q.outils[i].nom.Length() + q.outils[i].description.Length() + q.outils[i].schema.Length();
						const int32 besoin = (int32)(n / 3u) + 1536;
						while (r.contexte < besoin && r.contexte < fenetreMax)
							r.contexte += 4096;
						r.sortieMax = r.sortieMax > 0 && r.sortieMax < 1536 ? r.sortieMax : 1536; // un modele qui boucle s'arrete la
					}
					NkString pq;
					if (!mEnvoi.Lancer(r, cle, q, pq))
						agent.Echouer(pq);
				}

				converse::NkEnvoiChatIA mEnvoi;
				bool mNatifs = true;
				bool mTexte = false; ///< ce modele a refuse les outils natifs
				NkString mModeleTexte;
		};

	} // namespace textures
} // namespace nkentseu
