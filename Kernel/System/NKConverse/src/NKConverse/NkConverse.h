/**
 * @file NkConverse.h
 * @brief La requête, la réponse, l'interface d'un dorsal de conversation, et trois dorsaux (fichier, processus,
 *        conserve).
 * @details NKConverse — PARLER A UN MODELE, ET RIEN D'AUTRE
 *
 *          Ce module ne sait pas ce qu'est un document, un maillage ni une scene. Il
 *          transporte une INVITE vers un modele et en rapporte une REPONSE, ou un
 *          REFUS NOMME. C'est tout son contrat, et sa pauvrete est le point : chaque
 *          capacite propre a UN moteur (jetons, streaming, fenetre de contexte,
 *          temperature, outils) deviendrait la porte par laquelle le remplacement
 *          serait impossible.
 *
 *          POURQUOI IL EXISTE : le meme patron etait ecrit TROIS FOIS dans la maison
 *          — PV3DE (`NkIConvBackend`, le patron d'origine), NKUIDesign
 *          (`NkIDesignBackend`, dont ce module est extrait) et NKCode (`NkAiPanel`).
 *          Deux listes ecrites separement finissent toujours par diverger, et
 *          celles-ci avaient deja commence.
 *
 *          LES TROIS REGLES DE CE MODULE
 *
 *          1. IL NE DEPEND JAMAIS DE Kernel/AI NI DE Runtime. Le jour ou quelqu'un a
 *             besoin de l'inverse, c'est le CONSOMMATEUR qui compose, pas le module
 *             qui monte d'une couche. Mesure qui l'impose : `Kernel/AI/NKAgent`
 *             declare NKTensor, NKRL et NKInfer — y loger la conversation aurait
 *             fait tirer tout le moteur d'inference dans NKCraft, qui n'a
 *             besoin que de lire un fichier.
 *          2. NKThreading ET NKTime SONT DECLARES dans `NKConverse.jenga`, et un
 *             en-tete inclut ce qu'il utilise. C'est la faute exacte qui a casse
 *             NKPA avec 20 erreurs : un chronometre sans son include compilait chez
 *             deux consommateurs par chance, et par chance seulement.
 *          3. LE CONTRAT RESTE PAUVRE : une invite, une reponse, un refus nomme.
 *             Tout ce qui sait ce qu'est un document, un maillage ou une scene reste
 *             chez le consommateur.
 *
 *          ⚠️ OU PASSE LA COUPE, ET POURQUOI PAS LA OU ON CROYAIT. La coupe annoncee
 *             etait la ligne 429 de `DesignAI.h` (le debut de l'orchestrateur). La
 *             lecture la remonte a 383 : `NkAIVerdict` a UN seul membre neutre
 *             (`BackendMuet`) sur six — les autres disent « pas de document lisible »,
 *             « composant que le REGISTRE ignore », « ne se rejoue pas », « cible de
 *             GREFFE invalide » — et `NkAIResult` porte `graftedRoot`, `nodesAdded`,
 *             `unknownComponents`, `replayDiffs`. Ces types COMPILENT sans document,
 *             mais ils en parlent : les descendre aurait fait entrer le vocabulaire
 *             du design dans un module qui doit l'ignorer. Ils restent chez leur
 *             proprietaire.
 * @ingroup ConverseModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCONVERSE_NKCONVERSE_H__
#define __NKENTSEU_NKCONVERSE_NKCONVERSE_H__

/**
 * @defgroup ConverseModule Module NKConverse
 * @brief Parler à un modèle : requête, réponse ou refus nommé, fournisseurs, flux, outils et magasin.
 * @ingroup FrameworkModules
 * @note Le long : Docs/site/fr/nkentseu/manuel/system/nkconverse.md. Exemples compilés :
 *       Docs/exemples/System/NKConverse/.
 */

#include "NKContainers/String/NkString.h"
#include "NKFileSystem/NkFile.h"
#include "NKCore/NkTypes.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#if defined(_WIN32)
// (2026-10-01) WINSOCK2 AVANT WINDOWS.H : le transport des fournisseurs
// (NkConverseTransport.h) et le faux serveur des bancs tirent NKNetwork, qui
// inclut winsock2.h. Apres un windows.h deja lu, mingw avertit, et sans
// WIN32_LEAN_AND_MEAN les deux versions de winsock se redefinissent l'une
// l'autre. L'ordre se tient ici, une fois.
#include <winsock2.h>
#include <windows.h>
#endif

namespace nkentseu::converse {

	// ── LA REQUETE ET LA REPONSE ────────────────────────────────────────────
	/**
	 * @struct NkConverseRequest
	 * @brief Ce qu'on envoie au modèle : l'invite, le catalogue des composants, le document courant et la demande.
	 * Le dorsal assemble ces morceaux dans cet ordre, la demande en dernier (voir WriteRequest).
	 * @ingroup ConverseModule
	 */
	struct NkConverseRequest {
			NkString prompt;	 ///< le format, les regles, l'exemple
			NkString catalog;	 ///< les composants DECLARES, engendres depuis le registre
			NkString currentDoc; ///< le document courant, pour qu'elle puisse le CONTINUER
			/**
			 * @brief La demande de l'utilisateur, placée en dernier dans l'invite, après le document (le modèle
			 *        répond à ce qui est le plus près du point de génération). Vide : rien n'est ajouté.
			 * @note Explication longue : Docs/reference/fr/NKConverse/NkConverseRequest.md.
			 */
			NkString request;
	};

	/**
	 * @struct NkConverseReply
	 * @brief Ce que le modèle rend : le texte brut, un drapeau de succès et, en cas d'échec, l'erreur nommée.
	 * @ingroup ConverseModule
	 */
	struct NkConverseReply {
			NkString text; ///< la réponse brute du dorsal
			bool success = false; ///< vrai si le dorsal a rendu une réponse
			NkString error;		  ///< la raison nommée d'un échec (vide en cas de succès)
	};

	// ── L'INTERFACE DE BACKEND ──────────────────────────────────────────────
	// Meme forme que `NkIConvBackend` de PV3DE, volontairement : c'est le patron
	// qui a deja servi, et un second patron pour la meme chose serait une
	// divergence gratuite.
	/**
	 * @class NkIConverseBackend
	 * @brief Interface d'un dorsal de conversation : il reçoit une requête et rend une réponse ou un refus nommé.
	 * Même forme que NkIConvBackend de PV3DE. Dorsaux fournis : fichier, processus, conserve (ici) et Ollama.
	 * @ingroup ConverseModule
	 * @note Exemple compilé : Docs/exemples/System/NKConverse/conversation.cpp (écrire son propre dorsal).
	 */
	class NkIConverseBackend {
		public:
			/// @brief Le destructeur virtuel : un dorsal se détruit par son interface.
			virtual ~NkIConverseBackend() = default;
			/**
			 * @fn Complete
			 * @brief Envoie la requête au modèle et attend sa réponse.
			 * @param req la requête à envoyer.
			 * @param out reçoit le texte de la réponse, ou l'erreur quand l'appel échoue.
			 * @return true si le modèle a répondu, false sinon (out.error dit pourquoi).
			 */
			virtual bool Complete(const NkConverseRequest &req, NkConverseReply &out) = 0;
			/**
			 * @fn IsAvailable
			 * @brief Dit si le dorsal peut être appelé maintenant (outil configuré, service joignable...).
			 * @return true si un appel à Complete a une chance d'aboutir.
			 */
			virtual bool IsAvailable() const = 0;
			/**
			 * @fn Name
			 * @brief Nom court du dorsal, celui qu'affiche le panneau.
			 * @return une chaîne constante, possédée par le dorsal.
			 */
			virtual const char *Name() const = 0;

			/**
			 * @fn LastPrompt
			 * @brief Les octets réellement envoyés au modèle lors du dernier appel.
			 * Vide tant qu'aucun appel n'a eu lieu, ou quand le dorsal ne bâtit pas d'invite (le dorsal en conserve).
			 * @return l'invite complète du dernier appel, ou une chaîne vide.
			 * @note Un banc qui veut garder l'invite écrit CE texte, jamais une invite reconstituée de son côté.
			 * @note Explication longue : Docs/reference/fr/NKConverse/NkIConverseBackend.md.
			 */
			const NkString &LastPrompt() const {
				return mLastPrompt;
			}

		protected:
			NkString mLastPrompt;
	};

	// ── BACKEND FICHIER ─────────────────────────────────────────────────────
	// Il ecrit le prompt complet dans un fichier et lit la reponse dans un autre.
	//
	// ⚠️ CE N'EST PAS UN BOUCHON. C'est le seul backend qui fonctionne
	//    AUJOURD'HUI, sans reseau, avec n'importe quel modele : on donne le
	//    fichier de prompt a qui on veut, on colle la reponse dans le fichier de
	//    reponse, l'outil la verifie et la pose. Le jour ou un backend reseau
	//    arrive, celui-ci reste utile — c'est lui qui permet de rejouer une
	//    reponse a l'identique pour comprendre un rejet.
	/**
	 * @class NkConverseBackendFile
	 * @brief Dorsal par fichiers : il écrit l'invite complète dans un fichier et lit la réponse dans un autre.
	 * Il marche sans réseau et avec n'importe quel modèle ; il sert aussi à rejouer une réponse à l'identique.
	 * @ingroup ConverseModule
	 */
	class NkConverseBackendFile final : public NkIConverseBackend {
		public:
			NkString promptPath = NkString("nkuidesign_prompt.txt"); ///< le fichier où l'invite complète est écrite
			NkString replyPath = NkString("nkuidesign_reponse.txt"); ///< le fichier où la réponse est lue

			/// @brief Écrit l'invite dans promptPath, puis lit la réponse dans replyPath.
			bool Complete(const NkConverseRequest &req, NkConverseReply &out) override {
				// ⚠️ TROISIEME ECRITURE DE LA MEME REGLE, ET ELLE DIVERGE DEJA.
				//    `WriteRequest` (le constructeur employe par le dorsal
				//    processus et par Ollama) n'ajoute `--- document courant ---`
				//    QUE si le document est non vide ; celui-ci le pose toujours.
				//    Deux invites differentes pour la meme requete, selon le
				//    dorsal -- et personne ne s'en apercevrait, parce que chacun
				//    est vert de son cote.
				//    ⚠️ NON UNIFIE ICI : `WriteRequest` appartient a
				//    `NkConverseBackendProcess`, declare PLUS BAS dans ce
				//    fichier. Unifier demande de deplacer la fonction, ce qui
				//    depasse le correctif autorise. **Le defaut est nomme, date
				//    et mesurable ; il n'est pas corrige.**
				NkString full;
				full.Append(req.prompt);
				full.Append("\n\n--- composants declares ---\n");
				full.Append(req.catalog);
				full.Append("\n--- document courant ---\n");
				full.Append(req.currentDoc);
				// ⚠️ ET LA DEMANDE, SANS QUOI CE DORSAL LA PERDAIT ENTIEREMENT.
				//    Depuis le 20/09 elle ne vit plus en tete de `prompt` : ne pas
				//    l'ajouter ici aurait envoye le format, le catalogue et le
				//    document SANS jamais dire ce qu'on veut. *Un troisieme
				//    ecrivain se paie au premier champ ajoute, et le voici.*
				if (req.request.Length() > 0) {
					full.Append("\n\n--- ce que je te demande maintenant ---\n");
					full.Append(req.request);
					full.Append("\n");
				}
				mLastPrompt = full; // les octets envoyes, meme quand ils divergent
				nkentseu::NkFile::WriteAllText(promptPath.Data(), full.Data());

				if (!nkentseu::NkFile::Exists(replyPath.Data())) {
					out.success = false;
					out.error = NkString("Prompt ecrit dans ");
					out.error.Append(promptPath);
					out.error.Append(" — collez la reponse dans ");
					out.error.Append(replyPath);
					return false;
				}
				out.text = nkentseu::NkFile::ReadAllText(replyPath.Data());
				out.success = out.text.Length() > 0;
				if (!out.success)
					out.error = NkString("Fichier de reponse vide.");
				return out.success;
			}

			/// @brief Toujours disponible : il ne demande ni réseau ni modèle.
			bool IsAvailable() const override {
				return true;
			}

			/// @brief Le nom du dorsal : « fichier ».
			const char *Name() const override {
				return "fichier";
			}
	};

	// -- BACKEND PAR PROCESSUS EXTERNE ---------------------------------------
	// ATTENTION : C'EST LA MEME FORME QUE LE PONT 3D DU MODELEUR, ET C'EST VOULU.
	//    `NKCraft/Genia/NkGenerator.h` ne connait ni TripoSR ni PyTorch :
	//    il connait un GABARIT de ligne de commande a deux trous, `{image}` et
	//    `{out}`, et une regle -- « code 0 et le fichier existe, ou un refus
	//    nomme ». Le jour ou un modele entraine chez Rihen remplace TripoSR,
	//    pas une ligne du modeleur ne bouge.
	//
	//    La meme propriete a ete demandee EXPLICITEMENT pour le design :
	//    « et ca doit etre pareil pour le design UI ». Ce dorsal-ci ne connait
	//    donc ni Qwen, ni Ollama, ni GGUF, ni HTTP : deux trous, `{invite}` et
	//    `{sortie}`, et la meme regle.
	//
	// ET IL Y A UNE SECONDE RAISON, MESUREE CELLE-LA (14/09) : le moteur local
	//    occupe **4 444 Mo de VRAM sur une carte de 8 Go**. L'en-tete de
	//    `Kernel/AI/Applications/NKQwen2Chat` porte la mesure du 9 aout : deux
	//    instances sur cette carte, « le pilote Vulkan ACCEPTE quand meme
	//    l'allocation en debordant sur la memoire systeme. Aucun appel n'echoue
	//    [...] mais le calcul lit n'importe quoi, et la generation sort
	//    !!!!!!! ». NkUIDesign est elle-meme une application GPU : charger le
	//    modele DANS son processus, ce serait signer cet echec-qui-se-presente-
	//    en-vert. Le processus externe le charge, repond, et meurt.
	//
	//    DETTE DECLAREE, la meme que le pont 3D : l'attente est SYNCHRONE. Le
	//    chargement du modele mesure 12,6 s, la generation 597 ms par token.
	//    Une conversation (quelques dizaines de tokens) se compte en secondes ;
	//    un document complet se compterait en minutes, et ce fichier ne le cache
	//    pas.
	/**
	 * @class NkConverseBackendProcess
	 * @brief Dorsal par processus externe : il écrit l'invite dans un fichier, lance une commande et lit le fichier
	 *        de sortie.
	 * La commande est un gabarit à deux trous, {invite} et {sortie}. Le modèle vit dans l'autre processus, pas dans
	 * l'application qui appelle ; l'attente est synchrone.
	 * @ingroup ConverseModule
	 */
	class NkConverseBackendProcess final : public NkIConverseBackend {
		public:
			/**
			 * @brief Le gabarit, deux trous : `{invite}` (le fichier qu'on écrit) et `{sortie}` (le fichier qu'on
			 *        attend).
			 */
			NkString commandTemplate;
			NkString name = NkString("processus");					 ///< le nom que rend Name()
			NkString promptPath = NkString("nkuidesign_invite.txt"); ///< le fichier du trou `{invite}`
			NkString outputPath = NkString("nkuidesign_sortie.txt"); ///< le fichier du trou `{sortie}`
			int32 lastCode = -1; ///< code de sortie du dernier lancement

			/// @brief Écrit l'invite, lance la commande du gabarit, attend sa fin et lit le fichier de sortie.
			bool Complete(const NkConverseRequest &req, NkConverseReply &out) override {
				out.success = false;
				out.text = NkString("");
				if (commandTemplate.Length() == 0) {
					out.error = NkString("REFUS : aucune commande de generation (NK_DESIGN_CMD vide)");
					return false;
				}
				// L'invite COMPLETE, assemblee par la MEME fonction que le dorsal
				// fichier : deux assemblages auraient diverge au premier champ
				// ajoute a NkConverseRequest, et une reponse rejouee a la main
				// n'aurait plus correspondu a celle du processus.
				NkString full;
				WriteRequest(req, full);
				mLastPrompt = full; // les octets envoyes, seule verite
				if (!nkentseu::NkFile::WriteAllText(promptPath.Data(), full.Data())) {
					out.error = NkString("REFUS : impossible d'ecrire l'invite dans ");
					out.error.Append(promptPath);
					return false;
				}
				// EFFACER LA SORTIE AVANT. Sans ca, un fichier laisse par un
				// lancement precedent ferait passer un echec pour une reussite --
				// et rendrait la MEME reponse indefiniment. C'est la garde du pont
				// 3D, reprise telle quelle.
				if (nkentseu::NkFile::Exists(outputPath.Data()))
					nkentseu::NkFile::Delete(outputPath.Data());

				NkString cmd = commandTemplate;
				Fill(cmd, "{invite}", promptPath.Data());
				Fill(cmd, "{sortie}", outputPath.Data());
				lastCode = -1;
				if (!Launch(cmd.Data(), lastCode)) {
					out.error = NkString("REFUS : le processus n'a pas pu etre lance : ");
					out.error.Append(cmd);
					return false;
				}
				if (!nkentseu::NkFile::Exists(outputPath.Data())) {
					char b[112];
					snprintf(b, sizeof(b), "REFUS : le generateur a rendu %d et n'a pas ecrit ", (int)lastCode);
					out.error = NkString(b);
					out.error.Append(outputPath);
					return false;
				}
				out.text = nkentseu::NkFile::ReadAllText(outputPath.Data());
				out.success = out.text.Length() > 0;
				if (!out.success)
					out.error = NkString("REFUS : le fichier de sortie est vide");
				return out.success;
			}

			/// @brief Disponible dès qu'un gabarit de commande est posé.
			bool IsAvailable() const override {
				return commandTemplate.Length() > 0;
			}

			/// @brief Le nom du dorsal : le champ name, sinon « processus ».
			const char *Name() const override {
				return name.Data() ? name.Data() : "processus";
			}

			/**
			 * @fn WriteRequest
			 * @brief Assemble l'invite complète d'une requête : invite, composants déclarés, document courant, puis
			 *        la demande.
			 * Partagée avec le dorsal par fichiers, pour qu'il n'y ait qu'une seule règle de format.
			 * @param req la requête à assembler.
			 * @param full reçoit le texte assemblé (son contenu précédent est remplacé).
			 */
			static void WriteRequest(const NkConverseRequest &req, NkString &full) {
				full = NkString("");
				full.Append(req.prompt);
				if (req.catalog.Length() > 0) {
					full.Append("\n\n--- composants declares ---\n");
					full.Append(req.catalog);
				}
				if (req.currentDoc.Length() > 0) {
					full.Append("\n--- document courant ---\n");
					full.Append(req.currentDoc);
				}
				// ⚠️ EN DERNIER, APRES LE DOCUMENT, ET C'EST TOUT L'OBJET.
				//    Le modele repond a ce qui est le plus pres du point de
				//    generation : quand le document occupait 84 % de l'invite et
				//    que la demande etait en tete, il analysait le document.
				if (req.request.Length() > 0) {
					full.Append("\n\n--- ce que je te demande maintenant ---\n");
					full.Append(req.request);
					full.Append("\nReponds a CETTE demande, au format ci-dessus. "
								"Ne decris pas le document courant.\n");
				}
			}

			/**
			 * @fn Fill
			 * @brief Remplace chaque occurrence d'un trou du gabarit par une valeur.
			 * @param s le texte à modifier sur place.
			 * @param hole le motif à remplacer, par exemple « {invite} ».
			 * @param val le texte mis à sa place.
			 */
			static void Fill(NkString &s, const char *hole, const char *val) {
				const NkString::SizeType lt = (NkString::SizeType)StrLen(hole);
				NkString::SizeType pos = 0;
				for (;;) {
					NkString::SizeType i = s.Find(hole, pos);
					if (i == NkString::npos)
						break;
					s.Replace(i, lt, val ? val : "");
					pos = i + (NkString::SizeType)StrLen(val);
				}
			}

			/**
			 * @fn Default
			 * @brief Le dorsal processus partagé, réglé une seule fois depuis l'environnement.
			 * NK_DESIGN_CMD donne le gabarit entier ; sinon NK_DESIGN_EXE donne l'exécutable (appelé avec --invite et
			 * --sortie) ; NK_DESIGN_NOM donne son nom affiché.
			 * @return une référence vers l'instance unique.
			 * @note C'est le seul endroit qui sait quel générateur tourne ; le panneau, lui, n'affiche que Name().
			 */
			static NkConverseBackendProcess &Default() {
				static NkConverseBackendProcess g;
				static bool init = false;
				if (!init) {
					init = true;
					if (const char *c = getenv("NK_DESIGN_CMD")) {
						g.commandTemplate = NkString(c);
					} else if (const char *e = getenv("NK_DESIGN_EXE")) {
						g.commandTemplate = NkString("\"");
						g.commandTemplate.Append(e);
						g.commandTemplate.Append("\" --invite \"{invite}\" --sortie \"{sortie}\"");
					}
					if (const char *n = getenv("NK_DESIGN_NOM"))
						g.name = NkString(n);
				}
				return g;
			}

		private:
			static nkentseu::usize StrLen(const char *s) {
				nkentseu::usize n = 0;
				while (s && s[n])
					++n;
				return n;
			}

			/**
			 * @brief Lance la ligne et ATTEND sa fin. Rend faux si le lancement lui-même échoue ; `code` reçoit le
			 *        code de sortie du processus.
			 */
			static bool Launch(const char *line, int32 &code) {
#ifdef _WIN32
				const int n = MultiByteToWideChar(CP_UTF8, 0, line, -1, nullptr, 0);
				if (n <= 0)
					return false;
				wchar_t *w = new wchar_t[(nkentseu::usize)n];
				MultiByteToWideChar(CP_UTF8, 0, line, -1, w, n);
				STARTUPINFOW si;
				PROCESS_INFORMATION pi;
				memset(&si, 0, sizeof(si));
				si.cb = sizeof(si);
				memset(&pi, 0, sizeof(pi));
				// CREATE_NO_WINDOW : pas de console qui surgit devant l'editeur.
				const BOOL ok =
					CreateProcessW(nullptr, w, nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);
				delete[] w;
				if (!ok)
					return false;
				WaitForSingleObject(pi.hProcess, INFINITE);
				DWORD ec = (DWORD)-1;
				GetExitCodeProcess(pi.hProcess, &ec);
				CloseHandle(pi.hThread);
				CloseHandle(pi.hProcess);
				code = (int32)ec;
				return true;
#elif defined(NKENTSEU_PLATFORM_IOS)
				// (05/11) iOS interdit de lancer un autre programme : system() n'y est meme pas declare utilisable.
				(void)line;
				(void)code;
				return false;
#else
				const int r = system(line);
				if (r == -1)
					return false;
				code = (int32)r;
				return true;
#endif
			}
	};

	// ── BACKEND EN CONSERVE ─────────────────────────────────────────────────
	// ⚠️ CELUI-CI EST UN INSTRUMENT DE MESURE, pas un backend de travail : il rend
	//    la reponse qu'on lui a posee. Il existe pour que la sonde puisse exercer
	//    la chaine complete — prompt, porte, verification, provenance, rejet —
	//    sans reseau et sans modele. **Condition de retrait : aucune.** Le jour ou
	//    un vrai backend existe, celui-ci reste, exactement comme un peintre
	//    enregistreur reste a cote d'un vrai peintre : c'est ce qui permet de
	//    tester le rejet sans avoir a provoquer une mauvaise reponse chez un
	//    modele.
	/**
	 * @class NkConverseBackendCanned
	 * @brief Dorsal en conserve : il rend la réponse qu'on lui a posée, sans réseau ni modèle.
	 * C'est un instrument de mesure pour les bancs (exercer toute la chaîne et le rejet), pas un dorsal de travail.
	 * @ingroup ConverseModule
	 */
	class NkConverseBackendCanned final : public NkIConverseBackend {
		public:
			NkString canned;		///< la réponse rendue à chaque appel
			bool available = true;	///< faux : le dorsal se dit indisponible et refuse
			int32 calls = 0;		///< combien de fois Complete a été appelé

			/// @brief Rend `canned` ; refuse s'il est vide ou si le dorsal est indisponible.
			bool Complete(const NkConverseRequest &, NkConverseReply &out) override {
				++calls;
				out.text = canned;
				out.success = available && canned.Length() > 0;
				if (!out.success)
					out.error = NkString("backend en conserve : rien a rendre");
				return out.success;
			}

			/// @brief Le champ available.
			bool IsAvailable() const override {
				return available;
			}

			/// @brief Le nom du dorsal : « conserve ».
			const char *Name() const override {
				return "conserve";
			}
	};

	// ── LE VERDICT ──────────────────────────────────────────────────────────
	// Une proposition n'est pas « acceptee ou refusee » : elle est refusee POUR
	// UNE RAISON, et la raison est ce qui permet d'ameliorer le prompt (ou de
	// constater que le modele n'est pas pret). Un booleen aurait rendu tout ca
	// muet.
} // namespace nkentseu::converse

#endif // __NKENTSEU_NKCONVERSE_NKCONVERSE_H__
