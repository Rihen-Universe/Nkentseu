#pragma once
// -----------------------------------------------------------------------------
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Kernel/System/NKConverse/src/NKConverse/NkConverseFournisseurs.h
// @Brief   LES FOURNISSEURS DE MODELES, UNE SEULE COUCHE : Ollama, tout serveur
//          compatible OpenAI, l'API d'Anthropic, le CLI Claude, un modele local
//          lance comme un processus. Reglages, cles, liste des modeles, test de
//          connexion, conversation EN FLUX avec OUTILS.
// @License Proprietary - All Rights Reserved (see LICENSE)
//
// LA DEMANDE (Rihen, 01/10/2026, R18 de la feuille de route d'Unkeny)
//   « Ne pas oublier le panneau IA dans Unkeny, et trouver comment brancher des
//     modeles comme Ollama, etc. ; sur mon autre PC je vais installer Qwen juste
//     pour les tests en local. »
//
// POURQUOI ICI, ET PAS DANS UNE APPLICATION
//   Trois applications parlaient deja a des modeles, chacune a sa facon :
//   NKCode (curl + cle EN LIGNE DE COMMANDE, Ollama en dur sur `llama3.2`),
//   NKCraft (NKConverse, mais l'onglet Ollama « n'est pas cable au modeleur »),
//   NKUIDesign (NKConverse, sans outils). Une quatrieme ecriture pour Unkeny
//   aurait ete la divergence de trop. Tout ce qui sait PARLER a un fournisseur
//   vit donc ici ; ce qui sait ce qu'est une SCENE reste chez Unkeny (regle 3
//   du module : le contrat reste pauvre, le vocabulaire du metier n'entre pas).
//
// CE QUE CE FICHIER DONNE
//   1. NkReglagesFournisseur : adresse, modele, temperature, contexte, outils.
//      Ecrits dans le dossier de l'UTILISATEUR (hors de tout depot), partages
//      par toutes les applications : un Ollama declare dans Unkeny l'est aussi
//      pour NKCraft.
//   2. LES CLES : saisies par l'utilisateur, rangees dans
//      `<AppData>/Nkentseu/IA/cles/<id>.cle` -- JAMAIS dans un depot, jamais en
//      ligne de commande (NkConverseTransport.h), jamais dans un journal. Une
//      variable d'environnement passe AVANT le fichier (ANTHROPIC_API_KEY...).
//   3. NkIaListerModeles : ce que le SERVEUR dit avoir (/api/tags, /v1/models),
//      jamais une liste en dur -- un modele tire demain apparait sans une ligne.
//   4. NkIaTesterConnexion : UN diagnostic qui dit LEQUEL des cas, avec le
//      geste qui repare EN TETE (une ligne d'etat tronque, et ce qui survit
//      doit etre ce qu'on peut FAIRE) : serveur absent, modele absent, cle
//      absente, cle refusee, HTTPS et curl absents.
//   5. NkIaDiscuter : des messages (systeme, utilisateur, assistant, resultat
//      d'outil) et des OUTILS ; la reponse arrive EN FLUX ; les appels d'outils
//      sont rendus, NON executes -- c'est l'hote qui sait agir, annuler et
//      demander confirmation.
//   6. LE FORMAT TEXTE des outils, pour les modeles locaux sans appel d'outils
//      natif : un bloc `<outil nom="...">{...}</outil>` que l'hote analyse
//      (NkIaOutilsDuTexte). Le format Hermes `<tool_call>{...}</tool_call>`,
//      qu'ecrit Qwen quand son gabarit d'outils n'est pas branche, est lu aussi.
// -----------------------------------------------------------------------------

/**
 * @file NkConverseFournisseurs.h
 * @brief Les fournisseurs de modèles : réglages, clés et coffre, liste des modèles, test, conversation en flux avec outils.
 * @ingroup ConverseModule
 */

#include "NKConverse/NkConverseJson.h"
#include "NKConverse/NkConverseMagasin.h" // (19/12/2026, ilyana-partout-1) le magasin de modeles et son defaut
#include "NKConverse/NkConverseModeles.h"
#include "NKConverse/NkConverseTransport.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkPath.h"
#include "NKPlatform/NkEnv.h" // (06/12/2026, connexion-ia-2) env::GetEnvVar : la coherence du coffre et du dossier

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace nkentseu::converse {

	// ═══════════════════════════════════════════════════════════════════════
	//  LES GENRES DE FOURNISSEUR
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @brief Le genre d'un fournisseur. Les valeurs s'AJOUTENT À LA FIN : le fichier de réglages porte la CLÉ
	 * (« ollama »), pas la valeur, mais une valeur insérée au milieu fausserait une table.
	 * @ingroup ConverseModule
	 */
	enum class NkGenreFournisseur : nkentseu::uint8 {
		NK_OLLAMA = 0,	///< http://127.0.0.1:11434, /api/tags, /api/chat en NDJSON
		NK_OPENAI,		///< /v1/models, /v1/chat/completions en SSE (LM Studio, llama.cpp, vLLM...)
		NK_ANTHROPIC,	///< https://api.anthropic.com/v1/messages en SSE, cle x-api-key
		NK_CLAUDE_CLI,	///< le CLI de Claude Code (NkConverseClaude.h), sans cle a saisir
		NK_PROCESSUS,	///< un modele local lance comme un processus (NKDesignLLM, GGUF)
		NK_COUNT
	};

	/**
	 * @brief La clé stable d'un genre de fournisseur, celle qu'on écrit dans les réglages (« ollama »,
	 *        « openai »...).
	 * @param g le genre.
	 * @return la clé, ou une chaîne vide pour un genre inconnu.
	 */
	inline const char *NkGenreFournisseurCle(NkGenreFournisseur g) {
		switch (g) {
			case NkGenreFournisseur::NK_OLLAMA: return "ollama";
			case NkGenreFournisseur::NK_OPENAI: return "openai";
			case NkGenreFournisseur::NK_ANTHROPIC: return "anthropic";
			case NkGenreFournisseur::NK_CLAUDE_CLI: return "claude-cli";
			case NkGenreFournisseur::NK_PROCESSUS: return "processus";
			default: return "";
		}
	}
	/**
	 * @brief Le nom affiché d'un genre de fournisseur (« Ollama », « Claude (API Anthropic) »...).
	 * @param g le genre.
	 * @return le nom, ou « ? » pour un genre inconnu.
	 */
	inline const char *NkGenreFournisseurNom(NkGenreFournisseur g) {
		switch (g) {
			case NkGenreFournisseur::NK_OLLAMA: return "Ollama";
			case NkGenreFournisseur::NK_OPENAI: return "Serveur compatible OpenAI";
			case NkGenreFournisseur::NK_ANTHROPIC: return "Claude (API Anthropic)";
			case NkGenreFournisseur::NK_CLAUDE_CLI: return "Claude (CLI Claude Code)";
			case NkGenreFournisseur::NK_PROCESSUS: return "Modèle local (processus GGUF)";
			default: return "?";
		}
	}
	/**
	 * @brief Ce que l'utilisateur doit savoir d'un genre de fournisseur, en une ligne (adresses habituelles, clé,
	 *        geste).
	 * @param g le genre.
	 * @return la ligne d'aide, ou une chaîne vide.
	 */
	inline const char *NkGenreFournisseurAide(NkGenreFournisseur g) {
		switch (g) {
			case NkGenreFournisseur::NK_OLLAMA:
				return "Ollama sur ce PC ou un PC du réseau (http://IP:11434) ; « ollama pull qwen2.5:7b » installe un modèle.";
			case NkGenreFournisseur::NK_OPENAI:
				return "LM Studio (http://127.0.0.1:1234/v1), llama.cpp server (:8080/v1), vLLM (:8000/v1), ou un service en ligne.";
			case NkGenreFournisseur::NK_ANTHROPIC:
				return "La clé se saisit ici et se range HORS du dépôt ; l'invite part chez Anthropic.";
			case NkGenreFournisseur::NK_CLAUDE_CLI:
				return "Le CLI « claude » déjà connecté (NKCode > Comptes) : aucune clé à saisir.";
			case NkGenreFournisseur::NK_PROCESSUS:
				return "L'exécutable (NKDesignLLM.exe) et le modèle (.gguf ou nom Ollama) ; sans serveur.";
			default: return "";
		}
	}
	/**
	 * @brief Relit un genre de fournisseur depuis sa clé.
	 * @param c la clé (peut être nulle).
	 * @return le genre ; Ollama si la clé est nulle ou inconnue.
	 */
	inline NkGenreFournisseur NkGenreFournisseurDeCle(const char *c) {
		for (nkentseu::uint8 i = 0; i < static_cast<nkentseu::uint8>(NkGenreFournisseur::NK_COUNT); ++i)
			if (c && std::strcmp(c, NkGenreFournisseurCle(static_cast<NkGenreFournisseur>(i))) == 0)
				return static_cast<NkGenreFournisseur>(i);
		return NkGenreFournisseur::NK_OLLAMA;
	}
	/**
	 * @brief L'adresse habituelle d'un genre de fournisseur (Ollama local, LM Studio, API Anthropic).
	 * @param g le genre.
	 * @return l'adresse, ou une chaîne vide quand il n'y en a pas (CLI, processus).
	 */
	inline const char *NkAdresseParDefaut(NkGenreFournisseur g) {
		switch (g) {
			case NkGenreFournisseur::NK_OLLAMA: return "http://127.0.0.1:11434";
			case NkGenreFournisseur::NK_OPENAI: return "http://127.0.0.1:1234/v1";
			case NkGenreFournisseur::NK_ANTHROPIC: return "https://api.anthropic.com";
			default: return "";
		}
	}

	/**
	 * @brief Comment parler d'outils à CE modèle.
	 * @ingroup ConverseModule
	 */
	enum class NkModeOutils : nkentseu::uint8 {
		NK_AUTO = 0, ///< natifs si le fournisseur et le modele les annoncent, texte sinon
		NK_NATIFS,	 ///< le champ `tools` de l'API
		NK_TEXTE	 ///< des blocs <outil> dans le texte (tout modele qui suit une consigne)
	};
	/**
	 * @brief La clé d'un mode d'outils : « natifs », « texte » ou « auto ».
	 * @param m le mode.
	 * @return la clé.
	 */
	inline const char *NkModeOutilsCle(NkModeOutils m) {
		return m == NkModeOutils::NK_NATIFS ? "natifs" : (m == NkModeOutils::NK_TEXTE ? "texte" : "auto");
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  LES REGLAGES D'UN FOURNISSEUR
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @brief Les réglages d'un fournisseur : identifiant, genre, nom, adresse, modèle et options de génération.
	 * Ils se rangent hors de tout dépôt ; la clé, elle, va au coffre (ou dans cles/<id>.cle).
	 * @ingroup ConverseModule
	 */
	struct NkReglagesFournisseur {
			NkString id; ///< STABLE et sur pour un nom de fichier (« ollama-local ») : la cle s'y range
			NkGenreFournisseur genre = NkGenreFournisseur::NK_OLLAMA;
			NkString nom;	  ///< ce qui s'affiche (« Ollama (autre PC) »)
			NkString adresse; ///< l'URL du service ; NK_PROCESSUS : l'executable
			NkString modele;  ///< vide = le premier que le serveur liste
			/** @brief La température ; < 0 : non envoyée (le modèle garde la sienne). Anthropic la borne à 1. */
			float32 temperature = 0.7f;
			/**
			 * @brief La fenêtre de contexte (Ollama : options.num_ctx ; processus : --contexte). 0 : non envoyée. Les
			 *        serveurs OpenAI la fixent au chargement du modèle et l'ignorent.
			 */
			nkentseu::int32 contexte = 8192;
			/** @brief Le budget de la RÉPONSE (num_predict, max_tokens). Anthropic l'exige. */
			nkentseu::int32 sortieMax = 4096;
			NkModeOutils outils = NkModeOutils::NK_AUTO;
			NkString compte; ///< NK_CLAUDE_CLI : le compte de NKCode (vide = celui du CLI)
			/**
			 * @brief Ollama : combien de couches du modèle vont sur la carte
			 *        (options.num_gpu). < 0 : non envoyé, le service décide ; 0 : tout au processeur (la carte est
			 *        prise par un rendu). Il ne s'enregistre pas.
			 */
			nkentseu::int32 couchesCarte = -1;
			/**
			 * @brief Anthropic seulement : true si le secret est un jeton de la console (rendu par « ant »), envoyé
			 *        en « Authorization: Bearer » ; false (le défaut) pour une clé d'API, envoyée en « x-api-key ».
			 */
			bool jetonBearer = false;

			/**
			 * @brief Dit si l'invite quitte ce PC : l'API Anthropic, le CLI Claude, ou une adresse qui n'est pas
			 *        locale.
			 * Un Ollama sur un autre PC du réseau compte comme distant ; le panneau l'affiche en orange.
			 * @return true si l'invite part ailleurs que sur 127.*, localhost ou [::1].
			 */
			bool Distant() const {
				if (genre == NkGenreFournisseur::NK_ANTHROPIC || genre == NkGenreFournisseur::NK_CLAUDE_CLI)
					return true;
				if (genre == NkGenreFournisseur::NK_PROCESSUS)
					return false;
				const char *a = adresse.CStr();
				const char *h = std::strstr(a, "://");
				h = h ? h + 3 : a;
				return !(std::strncmp(h, "127.", 4) == 0 || std::strncmp(h, "localhost", 9) == 0 ||
						 std::strncmp(h, "[::1]", 5) == 0);
			}
	};

	// ═══════════════════════════════════════════════════════════════════════
	//  OU VIVENT LES REGLAGES ET LES CLES (hors de tout depot)
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @brief Le dossier des réglages de l'utilisateur, sans tenir compte de NK_IA_DOSSIER : <AppData>/Nkentseu/IA.
	 * Sans dossier d'application, le dossier personnel le remplace.
	 * @return le chemin du dossier.
	 */
	inline NkString NkIaDossierUtilisateur() {
		const nkentseu::NkPath base = nkentseu::NkDirectory::GetAppDataDirectory();
		NkString b = base.ToString();
		if (b.Empty())
			b = nkentseu::NkDirectory::GetHomeDirectory().ToString();
		return (nkentseu::NkPath(b.CStr()) / "Nkentseu" / "IA").ToString();
	}
	/**
	 * @brief Le dossier des réglages et des clés : NK_IA_DOSSIER s'il est posé, sinon celui de l'utilisateur.
	 * Les bancs y posent un dossier temporaire et n'écrivent rien chez l'utilisateur.
	 * @return le chemin du dossier.
	 */
	inline NkString NkIaDossier() {
		if (const char *d = std::getenv("NK_IA_DOSSIER"))
			if (*d)
				return NkString(d);
		return NkIaDossierUtilisateur();
	}

	/**
	 * @brief Isole un banc : avec un dossier de réglages qui n'est pas celui de l'utilisateur, le magasin devient
	 *        <dossier>/modeles.
	 * NK_IA_MODELES est alors posé pour tout le processus, et NK_IA_MODELES_PLUS, NK_IA_MODELE et NK_IA_SERVICE sont
	 * vidés. Un NK_IA_MODELES déjà posé est respecté ; les applications, qui lisent le dossier de l'utilisateur, ne
	 * changent pas.
	 * @param dossierReglages le dossier de réglages employé.
	 * @note NK_IA_MAGASIN_MUTATION=sans-isolement retire l'isolement : c'est la contre-épreuve des bancs.
	 * @note Explication longue : Docs/reference/fr/NKConverse/NkReglagesFournisseur.md.
	 */
	inline void NkIaIsolerMagasin(const NkString &dossierReglages) {
		if (magasindetail::Mutation("sans-isolement") || !magasindetail::Env("NK_IA_MODELES").Empty())
			return;
		auto Forme = [](const NkString &s) {
			NkString o;
			for (NkString::SizeType i = 0; i < s.Length(); ++i) {
				char c = s[i] == '\\' ? '/' : s[i];
				if (c >= 'A' && c <= 'Z')
					c = static_cast<char>(c - 'A' + 'a');
				o.Append(c);
			}
			while (o.Length() > 1 && o[o.Length() - 1] == '/')
				o = o.SubStr(0, o.Length() - 1);
			return o;
		};
		if (dossierReglages.Empty() || Forme(dossierReglages) == Forme(NkIaDossierUtilisateur()))
			return;
		const NkString m = (nkentseu::NkPath(dossierReglages.CStr()) / "modeles").ToString();
		nkentseu::env::SetEnvVar("NK_IA_MODELES", m.CStr());
		nkentseu::env::SetEnvVar("NK_IA_MODELES_PLUS", "");
		nkentseu::env::SetEnvVar("NK_IA_MODELE", "");
		nkentseu::env::SetEnvVar("NK_IA_SERVICE", "");
	}

	/**
	 * @brief Rend un identifiant sûr pour un nom de fichier : minuscules, [a-z0-9-], espace, « _ » et « . »
	 *        deviennent « - ».
	 * @param s l'identifiant d'origine (peut être nul).
	 * @return l'identifiant sûr, ou « fournisseur » s'il ne reste rien.
	 */
	inline NkString NkIaIdSur(const char *s) {
		NkString o;
		for (const char *p = s ? s : ""; *p; ++p) {
			char c = *p;
			if (c >= 'A' && c <= 'Z')
				c = static_cast<char>(c - 'A' + 'a');
			if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')
				o.Append(c);
			else if (c == ' ' || c == '_' || c == '.')
				o.Append('-');
		}
		return o.Empty() ? NkString("fournisseur") : o;
	}

	/**
	 * @brief Le chemin du fichier de clé d'un fournisseur : <dossier>/cles/<id>.cle.
	 * @param dossier le dossier des réglages.
	 * @param id l'identifiant du fournisseur (rendu sûr).
	 * @return le chemin.
	 */
	inline NkString NkIaCheminCle(const NkString &dossier, const NkString &id) {
		return (nkentseu::NkPath(dossier.CStr()) / "cles" / (NkIaIdSur(id.CStr()) + ".cle").CStr()).ToString();
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  (06/12/2026, connexion-ia-2) LE COFFRE DE L'OS, BRANCHE PAR L'APPLICATION
	// ═══════════════════════════════════════════════════════════════════════
	// La cle allait EN CLAIR dans <dossier>/cles/<id>.cle. NKConverse (Kernel) ne connait aucun coffre :
	// l'application pose ici le sien (NKEditorKit/Services/NkCoffreIa.h : Gestionnaire d'identification Windows,
	// Trousseau, libsecret), puis migre au demarrage (NkIaMigrerClesAuCoffre). Rien de pose : l'ancien fichier.
	/**
	 * @brief Le coffre de secrets du système, posé par l'application : trois fonctions lire, écrire, effacer.
	 * NKConverse ne connaît aucun coffre ; sans coffre posé, la clé va dans son fichier.
	 * @ingroup ConverseModule
	 */
	struct NkIaCoffre {
			bool (*lire)(const char *nom, NkString &valeur) = nullptr;
			bool (*ecrire)(const char *nom, const NkString &valeur) = nullptr;
			bool (*effacer)(const char *nom) = nullptr;
	};
	/**
	 * @brief Le coffre unique de l'application (vide tant qu'elle n'en a pas posé).
	 * @return une référence vers l'instance unique.
	 */
	inline NkIaCoffre &NkIaCoffreApp() {
		static NkIaCoffre c;
		return c;
	}
	/**
	 * @brief Pose le coffre de secrets de l'application, une fois au démarrage.
	 * @param lire lit un secret par son nom.
	 * @param ecrire écrit un secret.
	 * @param effacer efface un secret.
	 */
	inline void NkIaPoserCoffre(bool (*lire)(const char *, NkString &), bool (*ecrire)(const char *, const NkString &),
								bool (*effacer)(const char *)) {
		NkIaCoffre &c = NkIaCoffreApp();
		c.lire = lire;
		c.ecrire = ecrire;
		c.effacer = effacer;
	}
	/**
	 * @brief Dit si une variable d'environnement est posée et non vide.
	 * @param nom le nom de la variable.
	 * @return true si elle a une valeur.
	 */
	inline bool NkIaVariablePosee(const char *nom) {
		const char *v = nkentseu::env::GetEnvVar(nom);
		return v != nullptr && *v != '\0';
	}
	/**
	 * @brief Dit si le coffre sert : les trois fonctions sont posées, et le dossier et le coffre sont déplacés
	 *        ensemble ou pas du tout.
	 * Un banc qui ne déplace que NK_IA_DOSSIER ou que NK_COFFRE_ESPACE garde l'ancien fichier : jamais une fausse clé
	 * dans le vrai coffre, jamais une vraie clé dans un coffre de banc.
	 * @return true si les clés passent par le coffre.
	 */
	inline bool NkIaCoffreActif() {
		const NkIaCoffre &c = NkIaCoffreApp();
		if (!c.lire || !c.ecrire || !c.effacer)
			return false;
		return NkIaVariablePosee("NK_IA_DOSSIER") == NkIaVariablePosee("NK_COFFRE_ESPACE");
	}
	/**
	 * @brief Le nom d'une clé de fournisseur dans le coffre : « ia/NK_IA_CLE_<ID> » (identifiant en majuscules, « - »
	 *        en « _ »).
	 * @param id l'identifiant du fournisseur.
	 * @return le nom dans le coffre.
	 */
	inline NkString NkIaNomCoffre(const NkString &id) {
		NkString v("ia/NK_IA_CLE_");
		const NkString s = NkIaIdSur(id.CStr());
		for (NkString::SizeType i = 0; i < s.Length(); ++i) {
			char c = s[i];
			if (c >= 'a' && c <= 'z')
				c = static_cast<char>(c - 'a' + 'A');
			v.Append(c == '-' ? '_' : c);
		}
		return v;
	}
	/**
	 * @brief Écrit une clé au coffre puis la relit.
	 * @param nom le nom dans le coffre.
	 * @param cle la clé.
	 * @return true seulement si la relecture rend la même clé.
	 */
	inline bool NkIaCoffreEcrireVerifie(const NkString &nom, const NkString &cle) {
		const NkIaCoffre &c = NkIaCoffreApp();
		if (!c.ecrire(nom.CStr(), cle))
			return false;
		NkString relu;
		return c.lire(nom.CStr(), relu) && relu == cle;
	}

	/**
	 * @brief Trouve la clé d'un fournisseur, et dit d'où elle vient.
	 * Ordre : la variable NK_IA_CLE_<ID>, les variables d'usage du genre (ANTHROPIC_API_KEY...), le coffre du
	 * système, puis le fichier hors du dépôt.
	 * @param dossier le dossier des réglages.
	 * @param r les réglages du fournisseur.
	 * @param cle vidé, puis reçoit la clé.
	 * @param source s'il n'est pas nul, reçoit l'origine à afficher (« variable ... »,
	 *               « coffre du systeme (...) »...).
	 * @return false si aucune clé n'est trouvée.
	 */
	inline bool NkIaLireCle(const NkString &dossier, const NkReglagesFournisseur &r, NkString &cle,
							NkString *source = nullptr) {
		cle = NkString();
		// 1. Une variable PROPRE a ce fournisseur : NK_IA_CLE_<ID> (tirets -> _).
		{
			NkString v("NK_IA_CLE_");
			const NkString id = NkIaIdSur(r.id.CStr());
			for (NkString::SizeType i = 0; i < id.Length(); ++i) {
				char c = id[i];
				if (c >= 'a' && c <= 'z')
					c = static_cast<char>(c - 'a' + 'A');
				v.Append(c == '-' ? '_' : c);
			}
			if (const char *e = std::getenv(v.CStr()))
				if (*e) {
					cle = NkString(e);
					if (source)
						*source = NkString("variable ") + v;
					return true;
				}
		}
		// 2. Les variables d'usage du genre (les memes que NKCode et les SDK).
		const char *vars[3] = {nullptr, nullptr, nullptr};
		if (r.genre == NkGenreFournisseur::NK_ANTHROPIC) {
			vars[0] = "ANTHROPIC_API_KEY";
			vars[1] = "NKCODE_ANTHROPIC_KEY";
		} else if (r.genre == NkGenreFournisseur::NK_OPENAI) {
			vars[0] = "OPENAI_API_KEY";
		}
		for (int k = 0; k < 3 && vars[k]; ++k)
			if (const char *e = std::getenv(vars[k]))
				if (*e) {
					cle = NkString(e);
					if (source)
						*source = NkString("variable ") + vars[k];
					return true;
				}
		// 2 bis. (06/12/2026, connexion-ia-2) Le coffre de l'OS : la cle propre au fournisseur, puis celle du genre
		// (« ia/ANTHROPIC_API_KEY » : la rangee par la fenetre « Se connecter a une IA »).
		if (NkIaCoffreActif()) {
			const NkIaCoffre &k = NkIaCoffreApp();
			const NkString propre = NkIaNomCoffre(r.id);
			if (k.lire(propre.CStr(), cle) && !cle.Empty()) {
				if (source)
					*source = NkString("coffre du systeme (") + propre + ")";
				return true;
			}
			for (int j = 0; j < 3 && vars[j]; ++j) {
				const NkString nomGenre = NkString("ia/") + vars[j];
				if (k.lire(nomGenre.CStr(), cle) && !cle.Empty()) {
					if (source)
						*source = NkString("coffre du systeme (") + nomGenre + ")";
					return true;
				}
			}
			cle = NkString();
		}
		// 3. Le fichier, hors du depot (l'ancien rangement ; la migration le vide au demarrage).
		const NkString f = NkIaCheminCle(dossier, r.id);
		if (nkentseu::NkFile::Exists(f.CStr())) {
			cle = nkentseu::NkFile::ReadAllText(f.CStr());
			cle.Trim();
			if (!cle.Empty()) {
				if (source)
					*source = NkString("fichier hors du depot (") + f + ")";
				return true;
			}
		}
		return false;
	}

	/**
	 * @brief Range la clé saisie pour un fournisseur ; une clé vide l'efface.
	 * Avec un coffre actif, la clé n'est jamais écrite en clair, et une ancienne copie en clair n'est effacée
	 * qu'après la relecture vérifiée de la nouvelle.
	 * @param dossier le dossier des réglages.
	 * @param id l'identifiant du fournisseur.
	 * @param cle la clé, ou vide pour l'effacer.
	 * @param pourquoi reçoit la raison d'un échec.
	 * @return true si la clé est rangée (ou effacée).
	 */
	inline bool NkIaEcrireCle(const NkString &dossier, const NkString &id, const NkString &cle, NkString &pourquoi) {
		const NkString f = NkIaCheminCle(dossier, id);
		// (06/12/2026, connexion-ia-2) LE COFFRE, quand l'application l'a branche : la cle n'est JAMAIS ecrite en
		// clair ; une ancienne copie en clair n'est effacee qu'apres la relecture verifiee de la nouvelle.
		if (NkIaCoffreActif()) {
			const NkIaCoffre &k = NkIaCoffreApp();
			const NkString nom = NkIaNomCoffre(id);
			if (cle.Empty()) {
				if (!k.effacer(nom.CStr())) {
					pourquoi = NkString("le coffre du systeme n'a pas efface ") + nom;
					return false;
				}
				if (nkentseu::NkFile::Exists(f.CStr()))
					nkentseu::NkFile::Delete(f.CStr());
				return true;
			}
			NkString propre = cle;
			propre.Trim();
			if (!NkIaCoffreEcrireVerifie(nom, propre)) {
				pourquoi = NkString("le coffre du systeme a refuse la cle (") + nom + ") : rien n'a ete ecrit en clair";
				return false;
			}
			if (nkentseu::NkFile::Exists(f.CStr()))
				nkentseu::NkFile::Delete(f.CStr());
			return true;
		}
		if (cle.Empty()) {
			if (nkentseu::NkFile::Exists(f.CStr()))
				nkentseu::NkFile::Delete(f.CStr());
			return true;
		}
		nkentseu::NkDirectory::CreateRecursive((nkentseu::NkPath(dossier.CStr()) / "cles").ToString().CStr());
		NkString propre = cle;
		propre.Trim();
		if (!nkentseu::NkFile::WriteAllText(f.CStr(), propre.CStr())) {
			pourquoi = NkString("impossible d'ecrire ") + f;
			return false;
		}
		return true;
	}

	/**
	 * @brief Le bilan de la migration : des fournisseurs, JAMAIS une clé.
	 * @ingroup ConverseModule
	 */
	struct NkIaBilanMigration {
			bool refusee = false; ///< rien n'a ete tente (coffre absent, banc sans dossier propre) : `message` dit pourquoi
			int32 trouvees = 0;	  ///< fichiers <id>.cle non vides
			int32 migrees = 0;	  ///< copiees, relues identiques, PUIS effacees du disque
			int32 gardees = 0;	  ///< laissees en clair, intactes : la copie ou la relecture a echoue
			NkString message;	  ///< une phrase pour l'utilisateur (vide : rien a dire)
	};

	/**
	 * @brief Au démarrage, après NkIaPoserCoffre : copie chaque cles/<id>.cle au coffre, la relit, et n'efface le
	 *        fichier en clair qu'après une relecture identique.
	 * Une relecture fausse ne touche à rien. Un banc sans dossier propre (NK_FENETRE_CACHEE=1 sans NK_IA_DOSSIER) ne
	 * migre rien.
	 * @param dossier le dossier des réglages.
	 * @return le bilan : clés trouvées, migrées, gardées, ou le refus et sa raison.
	 */
	inline NkIaBilanMigration NkIaMigrerClesAuCoffre(const NkString &dossier) {
		NkIaBilanMigration b;
		if (!NkIaCoffreActif()) {
			b.refusee = true;
			b.message = NkString("cles d'IA : coffre non branche (ou dossier et coffre de banc incoherents), rien migre");
			return b;
		}
		const char *cachee = nkentseu::env::GetEnvVar("NK_FENETRE_CACHEE");
		if (cachee && NkString(cachee) == "1" && !NkIaVariablePosee("NK_IA_DOSSIER")) {
			b.refusee = true;
			b.message = NkString("cles d'IA : banc sans dossier propre, les vraies cles ne bougent pas");
			return b;
		}
		const NkString rep = (nkentseu::NkPath(dossier.CStr()) / "cles").ToString();
		if (!nkentseu::NkDirectory::Exists(rep.CStr()))
			return b;
		// Contre-epreuve du banc : la migration « oublie » d'effacer le clair (le banc doit rougir).
		const char *mut = nkentseu::env::GetEnvVar("NK_IA_MUTATION");
		const bool garderClair = mut && NkString(mut) == "garder-clair";
		const nkentseu::NkVector<NkString> fichiers = nkentseu::NkDirectory::GetFiles(rep.CStr(), "*.cle");
		NkString echecs;
		for (usize i = 0; i < fichiers.Size(); ++i) {
			const NkString &f = fichiers[i];
			NkString cle = nkentseu::NkFile::ReadAllText(f.CStr());
			cle.Trim();
			if (cle.Empty())
				continue;
			++b.trouvees;
			// L'identifiant : le nom du fichier sans « .cle » (deja passe par NkIaIdSur a l'ecriture).
			NkString nomFichier = nkentseu::NkPath(f.CStr()).GetFileName();
			if (nomFichier.EndsWith(".cle"))
				nomFichier = NkString(nomFichier.CStr(), nomFichier.Length() - 4u);
			const NkString nom = NkIaNomCoffre(nomFichier);
			if (!NkIaCoffreEcrireVerifie(nom, cle)) {
				++b.gardees;
				echecs += echecs.Empty() ? nomFichier : NkString(", ") + nomFichier;
				continue;
			}
			if (!garderClair)
				nkentseu::NkFile::Delete(f.CStr());
			if (nkentseu::NkFile::Exists(f.CStr()) && !garderClair) {
				++b.gardees; // copiee et relue, mais le disque refuse l'effacement : on le dit
				echecs += echecs.Empty() ? nomFichier : NkString(", ") + nomFichier;
				continue;
			}
			++b.migrees;
		}
		if (b.gardees > 0)
			b.message = NkString("cles d'IA : ") + echecs +
						" laissee(s) EN CLAIR, intacte(s) : le coffre n'a pas rendu la meme cle a la relecture";
		else if (b.migrees > 0)
			b.message = NkString("cles d'IA : ") + NkString::Format("%d", (int)b.migrees) +
						" cle(s) passee(s) au coffre du systeme, copie en clair effacee";
		return b;
	}

	/**
	 * @brief La clé masquée pour l'affichage, par exemple « sk-a…9f2c » : jamais la clé entière.
	 * @param cle la clé.
	 * @return les 4 premiers et les 4 derniers caractères ; « •••• » pour une clé de 8 caractères ou moins ; vide si
	 *         elle est vide.
	 */
	inline NkString NkIaMasquerCle(const NkString &cle) {
		if (cle.Length() <= 8u)
			return cle.Empty() ? NkString() : NkString("••••");
		NkString m(cle.CStr(), 4);
		m.Append("…");
		m.Append(cle.CStr() + cle.Length() - 4u);
		return m;
	}

	/**
	 * @brief Les fournisseurs proposés quand aucun n'est encore déclaré (Ollama sur ce PC, serveur OpenAI local...).
	 * @param out vidé, puis reçoit les fournisseurs.
	 */
	inline void NkIaFournisseursParDefaut(nkentseu::NkVector<NkReglagesFournisseur> &out) {
		out.Clear();
		NkReglagesFournisseur o;
		o.id = NkString("ollama-local");
		o.genre = NkGenreFournisseur::NK_OLLAMA;
		o.nom = NkString("Ollama (ce PC)");
		o.adresse = NkString(NkAdresseParDefaut(o.genre));
		out.PushBack(o);
		NkReglagesFournisseur l;
		l.id = NkString("openai-local");
		l.genre = NkGenreFournisseur::NK_OPENAI;
		l.nom = NkString("Serveur OpenAI local (LM Studio, llama.cpp)");
		l.adresse = NkString(NkAdresseParDefaut(l.genre));
		out.PushBack(l);
		NkReglagesFournisseur a;
		a.id = NkString("claude-api");
		a.genre = NkGenreFournisseur::NK_ANTHROPIC;
		a.nom = NkString("Claude (API, clé)");
		a.adresse = NkString(NkAdresseParDefaut(a.genre));
		out.PushBack(a);
		NkReglagesFournisseur c;
		c.id = NkString("claude-cli");
		c.genre = NkGenreFournisseur::NK_CLAUDE_CLI;
		c.nom = NkString("Claude (CLI Claude Code)");
		out.PushBack(c);
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  (19/12/2026, ilyana-partout-1) LE MAGASIN DE MODELES DANS TOUTES NOS APPLICATIONS
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @brief L'adresse de notre service de modèles (protocole d'Ollama), ou vide s'il ne tourne pas.
	 * NK_IA_SERVICE, sinon la ligne « adresse = » de service.txt, dont le pid est vérifié (un fichier sans pid est
	 * cru).
	 * @return l'adresse, toujours sur 127.0.0.1 ; une autre adresse est ignorée.
	 */
	inline NkString NkIaServiceAdresse() {
		NkString a = magasindetail::Env("NK_IA_SERVICE");
		if (a.Empty()) {
			uint32 pid = 0u;
			if (NkIaLireFichierService(a, pid) && pid != 0u && !NkIaProcessusVivant(pid))
				a = NkString();
		}
		return a.StartsWith("http://127.0.0.1:") ? a : NkString();
	}

	/**
	 * @brief La commande NKIa, pour le repli sans service : NK_IA_COMMANDE, sinon NKIa à côté de l'exécutable, sinon
	 *        ../NKIa/NKIa.
	 * @return le chemin de NKIa, ou une chaîne vide s'il est introuvable (l'application garde alors son modèle
	 *         d'avant).
	 */
	inline NkString NkIaCommandeNKIa() {
		const NkString e = magasindetail::Env("NK_IA_COMMANDE");
		if (!e.Empty())
			return nkentseu::NkFile::Exists(e.CStr()) ? e : NkString();
#if defined(_WIN32)
		const char *nomExe = "NKIa.exe";
#else
		const char *nomExe = "NKIa";
#endif
		const nkentseu::NkPath ici = nkentseu::NkPath::GetExecutableDirectory();
		const NkString candidats[2] = {(ici / nomExe).ToString(), (ici.GetParent() / "NKIa" / nomExe).ToString()};
		for (int32 k = 0; k < 2; ++k)
			if (nkentseu::NkFile::Exists(candidats[k].CStr()))
				return candidats[k];
		return NkString();
	}

	/**
	 * @brief Le modèle local par défaut d'une application qui écrivait une constante : le défaut du magasin, sinon
	 *        avant.
	 * Un choix de l'utilisateur se lit avant cet appel et n'est jamais remplacé.
	 * @param avant le modèle que l'application employait jusqu'ici.
	 * @param pourOllama true si le nom part chez Ollama : un défaut de notre moteur, qu'Ollama ne connaît pas, rend
	 *                   alors avant ; false : le nom à afficher, quel que soit son moteur.
	 * @return le nom du modèle.
	 */
	inline NkString NkIaModeleLocalParDefaut(const char *avant, bool pourOllama = true) {
		nkentseu::NkVector<NkIaModele> ms;
		NkIaChercherModeles(ms);
		const NkString d = magasindetail::Mutation("sans-defaut-local") ? NkString() : NkIaModeleParDefaut(ms);
		if (d.Empty() || (pourOllama && ms[static_cast<usize>(NkIaTrouverModele(ms, d.CStr()))].moteur != "ollama"))
			return NkString(avant ? avant : "");
		return d;
	}

	/**
	 * @brief Le gabarit de commande pour une application qui lance un processus « invite -> sortie », quand le défaut
	 *        du magasin est de notre moteur.
	 * Forme : « "<NKIa>" --invite "{invite}" --sortie "{sortie}" [--tokens=N] », sans --modele (NKIa lit
	 * NK_IA_MODELE, puis le défaut du magasin).
	 * @param tokens le budget de réponse ; 0 : non écrit.
	 * @param modele s'il n'est pas nul, reçoit le défaut du magasin (vide s'il n'y en a pas).
	 * @return le gabarit, ou une chaîne vide (pas de défaut, défaut servi par Ollama, ou NKIa introuvable) :
	 *         l'application garde alors le sien.
	 */
	inline NkString NkIaGabaritDuMagasin(int32 tokens, NkString *modele = nullptr) {
		nkentseu::NkVector<NkIaModele> ms;
		NkIaChercherModeles(ms);
		const NkString d = magasindetail::Mutation("sans-defaut-local") ? NkString() : NkIaModeleParDefaut(ms);
		if (modele)
			*modele = d;
		if (d.Empty() || ms[static_cast<usize>(NkIaTrouverModele(ms, d.CStr()))].moteur == "ollama")
			return NkString();
		const NkString nkia = NkIaCommandeNKIa();
		if (nkia.Empty())
			return NkString();
		NkString g = NkString("\"") + nkia + "\" --invite \"{invite}\" --sortie \"{sortie}\"";
		if (tokens > 0) {
			char b[32];
			std::snprintf(b, sizeof(b), " --tokens=%d", static_cast<int>(tokens));
			g.Append(b);
		}
		return g;
	}

	/**
	 * @brief Le défaut local pour le panneau IA du kit (service defautLocal de NkAiConnexionServices).
	 * Protocole « ollama » (servi par Ollama, adresse vide), « service » (notre service tourne, son adresse)
	 * ou « a-lancer » (NKIa trouvé, le port du service à lancer au premier envoi).
	 * @param modele reçoit le modèle par défaut.
	 * @param adresse reçoit l'adresse à joindre (vide pour « ollama »).
	 * @param protocole reçoit « ollama », « service » ou « a-lancer ».
	 * @return false s'il n'y a pas de défaut, ou si c'est notre moteur sans NKIa : l'application garde son modèle.
	 * @note NK_IA_MAGASIN_MUTATION=sans-defaut-local cache le défaut : c'est la contre-épreuve des bancs.
	 */
	inline bool NkIaDefautLocal(NkString &modele, NkString &adresse, NkString &protocole) {
		modele = NkString();
		adresse = NkString();
		protocole = NkString();
		NkIaIsolerMagasin(NkIaDossier()); // un banc (NK_IA_DOSSIER jetable) ne voit jamais le magasin réel
		nkentseu::NkVector<NkIaModele> ms;
		NkIaChercherModeles(ms);
		const NkString d = magasindetail::Mutation("sans-defaut-local") ? NkString() : NkIaModeleParDefaut(ms);
		if (d.Empty())
			return false;
		if (ms[static_cast<usize>(NkIaTrouverModele(ms, d.CStr()))].moteur == "ollama") {
			modele = d;
			protocole = NkString("ollama");
			return true;
		}
		const NkString service = NkIaServiceAdresse();
		if (!service.Empty()) {
			modele = d;
			adresse = service;
			protocole = NkString("service");
			return true;
		}
		if (NkIaCommandeNKIa().Empty())
			return false;
		modele = d;
		adresse = NkString("http://127.0.0.1:11488");
		protocole = NkString("a-lancer");
		return true;
	}

	/**
	 * @brief Pose le modèle par défaut du magasin dans les fournisseurs lus, sans jamais remplacer un choix de
	 *        l'utilisateur.
	 * Défaut servi par Ollama : il devient le modèle des fournisseurs Ollama locaux qui n'en avaient pas. Défaut de
	 * notre moteur : le fournisseur « nos-modeles » est ajouté ou mis à jour (service, ou NKIa en processus), et ne
	 * devient actif que si l'actif était local ou vide.
	 * @param out les fournisseurs, modifiés sur place.
	 * @param actif l'identifiant du fournisseur actif, modifié s'il le faut.
	 * @note NK_IA_MAGASIN_MUTATION=magasin-ignore désactive cette étape : c'est la contre-épreuve des bancs.
	 * @note Explication longue : Docs/reference/fr/NKConverse/NkReglagesFournisseur.md.
	 */
	inline void NkIaAppliquerMagasin(nkentseu::NkVector<NkReglagesFournisseur> &out, NkString &actif) {
		if (magasindetail::Mutation("magasin-ignore"))
			return;
		nkentseu::NkVector<NkIaModele> ms;
		NkIaChercherModeles(ms);
		const NkString d = NkIaModeleParDefaut(ms);
		if (d.Empty())
			return;
		const NkIaModele &m = ms[static_cast<usize>(NkIaTrouverModele(ms, d.CStr()))];
		if (m.moteur == "ollama") {
			for (usize i = 0; i < out.Size(); ++i)
				if (out[i].genre == NkGenreFournisseur::NK_OLLAMA && !out[i].Distant() && out[i].modele.Empty() &&
					out[i].id != "nos-modeles")
					out[i].modele = d;
			return;
		}
		const NkString service = NkIaServiceAdresse();
		usize k = out.Size();
		for (usize i = 0; i < out.Size(); ++i)
			if (out[i].id == "nos-modeles")
				k = i;
		if (k == out.Size()) {
			NkReglagesFournisseur n;
			n.id = NkString("nos-modeles");
			n.genre = NkGenreFournisseur::NK_OLLAMA;
			out.PushBack(n);
		}
		NkReglagesFournisseur &n = out[k];
		n.nom = NkString("Nos modèles (") + d + ")";
		n.modele = d;
		n.genre = NkGenreFournisseur::NK_OLLAMA;
		n.adresse = service.Empty() ? NkString("http://127.0.0.1:11488") : service;
		if (m.contexte > 0)
			n.contexte = m.contexte;
		if (service.Empty()) {
			// (19/12/2026, ilyana-partout-2) LE REPLI SANS SERVICE : la commande NKIa lit le magasin elle-même et
			// calcule (contrat NK_PROCESSUS, `NKIa --invite F --sortie F --modele=X`). Introuvable (ou contre-épreuve
			// NK_IA_MAGASIN_MUTATION=sans-repli) : comme avant, « nos-modeles » est listé, pas actif.
			const NkString nkia = magasindetail::Mutation("sans-repli") ? NkString() : NkIaCommandeNKIa();
			if (nkia.Empty()) {
				if (actif == "nos-modeles")
					actif = NkString("ollama-local");
				return;
			}
			n.genre = NkGenreFournisseur::NK_PROCESSUS;
			n.adresse = nkia;
			n.nom = NkString("Nos modèles (") + d + ", sans service)";
		}
		bool actifLocal = actif.Empty();
		for (usize i = 0; i < out.Size(); ++i)
			if (out[i].id == actif && !out[i].Distant() && out[i].genre != NkGenreFournisseur::NK_CLAUDE_CLI)
				actifLocal = true;
		if (actifLocal)
			actif = NkString("nos-modeles");
	}

	/**
	 * @brief Lit les fournisseurs dans <dossier>/fournisseurs.txt, puis y pose le défaut du magasin.
	 * Sans fichier : les fournisseurs par défaut. Le format est celui de la maison : une ligne d'en-tête, des lignes
	 * « clé = valeur », une section [fournisseur] par fournisseur.
	 * @param dossier le dossier des réglages (un dossier de banc isole aussi le magasin, voir NkIaIsolerMagasin).
	 * @param out vidé, puis reçoit les fournisseurs.
	 * @param actif reçoit l'identifiant du fournisseur actif (vide s'il n'y en a pas).
	 */
	inline void NkIaLireReglages(const NkString &dossier, nkentseu::NkVector<NkReglagesFournisseur> &out,
								 NkString &actif) {
		out.Clear();
		actif = NkString();
		NkIaIsolerMagasin(dossier); // (19/12/2026, ilyana-partout-2) un banc ne voit jamais le magasin réel
		const NkString f = (nkentseu::NkPath(dossier.CStr()) / "fournisseurs.txt").ToString();
		if (!nkentseu::NkFile::Exists(f.CStr())) {
			NkIaFournisseursParDefaut(out);
			NkIaAppliquerMagasin(out, actif); // (19/12/2026, ilyana-partout-1)
			return;
		}
		const NkString t = nkentseu::NkFile::ReadAllText(f.CStr());
		const char *l = t.CStr();
		NkReglagesFournisseur *cur = nullptr;
		while (*l) {
			const char *fin = l;
			while (*fin && *fin != '\n' && *fin != '\r')
				++fin;
			NkString ligne(l, static_cast<NkString::SizeType>(fin - l));
			ligne.Trim();
			if (ligne == "[fournisseur]") {
				out.PushBack(NkReglagesFournisseur());
				cur = &out[out.Size() - 1];
			} else {
				const NkString::SizeType eg = ligne.Find(" = ");
				if (eg != NkString::npos) {
					const NkString k = ligne.SubStr(0, eg);
					const NkString v = ligne.SubStr(eg + 3);
					if (k == "actif")
						actif = v;
					else if (cur) {
						if (k == "id")
							cur->id = v;
						else if (k == "genre")
							cur->genre = NkGenreFournisseurDeCle(v.CStr());
						else if (k == "nom")
							cur->nom = v;
						else if (k == "adresse")
							cur->adresse = v;
						else if (k == "modele")
							cur->modele = v;
						else if (k == "temperature")
							cur->temperature = static_cast<float32>(std::atof(v.CStr()));
						else if (k == "contexte")
							cur->contexte = static_cast<nkentseu::int32>(std::atoi(v.CStr()));
						else if (k == "sortie")
							cur->sortieMax = static_cast<nkentseu::int32>(std::atoi(v.CStr()));
						else if (k == "outils")
							cur->outils = v == "natifs" ? NkModeOutils::NK_NATIFS
													  : (v == "texte" ? NkModeOutils::NK_TEXTE : NkModeOutils::NK_AUTO);
						else if (k == "compte")
							cur->compte = v;
					}
				}
			}
			l = fin;
			while (*l == '\n' || *l == '\r')
				++l;
		}
		if (out.Empty())
			NkIaFournisseursParDefaut(out);
		NkIaAppliquerMagasin(out, actif); // (19/12/2026, ilyana-partout-1)
	}

	/**
	 * @brief Écrit <dossier>/fournisseurs.txt (le dossier est créé s'il manque).
	 * @param dossier le dossier des réglages.
	 * @param fs les fournisseurs.
	 * @param actif l'identifiant du fournisseur actif.
	 * @return true si le fichier est écrit.
	 * @note Aucune clé n'entre dans ce fichier : elles vont au coffre ou dans cles/<id>.cle (NkIaEcrireCle).
	 */
	inline bool NkIaEcrireReglages(const NkString &dossier, const nkentseu::NkVector<NkReglagesFournisseur> &fs,
								   const NkString &actif) {
		nkentseu::NkDirectory::CreateRecursive(dossier.CStr());
		NkString t("nkfournisseurs 1\n");
		t.Append("# Les fournisseurs de modeles de Nkentseu (Unkeny, NKCraft, NKCode...).\n");
		t.Append("# AUCUNE CLE ICI : elles sont dans cles/<id>.cle, a cote.\n");
		t.Append("actif = ");
		t.Append(actif);
		t.Append("\n");
		for (nkentseu::usize i = 0; i < fs.Size(); ++i) {
			const NkReglagesFournisseur &r = fs[i];
			char b[64];
			t.Append("\n[fournisseur]\nid = ");
			t.Append(NkIaIdSur(r.id.CStr()));
			t.Append("\ngenre = ");
			t.Append(NkGenreFournisseurCle(r.genre));
			t.Append("\nnom = ");
			t.Append(r.nom);
			t.Append("\nadresse = ");
			t.Append(r.adresse);
			t.Append("\nmodele = ");
			t.Append(r.modele);
			std::snprintf(b, sizeof(b), "\ntemperature = %.2f", static_cast<double>(r.temperature));
			t.Append(b);
			std::snprintf(b, sizeof(b), "\ncontexte = %d\nsortie = %d", static_cast<int>(r.contexte), static_cast<int>(r.sortieMax));
			t.Append(b);
			t.Append("\noutils = ");
			t.Append(NkModeOutilsCle(r.outils));
			if (!r.compte.Empty()) {
				t.Append("\ncompte = ");
				t.Append(r.compte);
			}
			t.Append("\n");
		}
		return nkentseu::NkFile::WriteAllText((nkentseu::NkPath(dossier.CStr()) / "fournisseurs.txt").ToString().CStr(),
											  t.CStr());
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  MESSAGES, OUTILS, REPONSES
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @brief Le rôle d'un message : système, utilisateur, assistant ou résultat d'outil.
	 * @ingroup ConverseModule
	 */
	enum class NkRoleIA : nkentseu::uint8 { NK_SYSTEME = 0, NK_UTILISATEUR, NK_ASSISTANT, NK_OUTIL };

	/**
	 * @brief Un appel d'outil fait par le modèle : son identifiant, le nom de l'outil et ses arguments (un objet JSON
	 *        en texte).
	 * @ingroup ConverseModule
	 */
	struct NkAppelOutil {
			NkString id;		///< celui du fournisseur (« call_1 », « toolu_... ») ; pose s'il manque
			NkString nom;
			NkString arguments; ///< un OBJET JSON, en texte (« {} » s'il n'y en a pas)
	};

	/**
	 * @brief Un message de la conversation : rôle, texte, appels d'outils (assistant), réponse à un appel (outil) et
	 *        images.
	 * Les images sont des PNG en base64, pour un message utilisateur seulement ; sans image, le corps envoyé est le
	 * même qu'avant.
	 * @ingroup ConverseModule
	 */
	struct NkMessageIA {
			NkRoleIA role = NkRoleIA::NK_UTILISATEUR;
			NkString texte;
			nkentseu::NkVector<NkAppelOutil> appels; ///< NK_ASSISTANT : les outils qu'il a appeles
			NkString idAppel;	///< NK_OUTIL : l'appel auquel ce resultat repond
			NkString nomOutil;	///< NK_OUTIL : son nom (Ollama le veut, le format texte aussi)
			/**
			 * @brief LES IMAGES du message, des PNG en base64 (NK_UTILISATEUR
			 *        seulement : OpenAI n'en prend pas dans un résultat d'outil). Vide : le corps envoyé est, octet
			 *        pour octet, celui d'avant.
			 */
			nkentseu::NkVector<NkString> images;
	};

	/**
	 * @brief UN OUTIL que l'hôte propose. `schema` est le schéma JSON de ses
	 * PARAMÈTRES (un objet : {"type":"object","properties":{...}}).
	 * @ingroup ConverseModule
	 */
	struct NkOutilIA {
			NkString nom;
			NkString description;
			NkString schema;
			/**
			 * @brief Outil irréversible : l'hôte demande confirmation avant de l'exécuter. La description envoyée au
			 *        modèle le dit.
			 */
			bool irreversible = false;
	};

	/**
	 * @brief Une requête de conversation : les messages, les outils offerts et le mode des outils (natifs ou texte).
	 * Outils non natifs : ils sont décrits dans le message système et le champ « tools » n'est pas envoyé.
	 * @ingroup ConverseModule
	 */
	struct NkRequeteIA {
			nkentseu::NkVector<NkMessageIA> messages;
			nkentseu::NkVector<NkOutilIA> outils;
			/**
			 * @brief Vrai : les outils partent dans le champ `tools`. Faux : ils sont décrits dans le message système
			 *        (format texte) et le champ `tools` n'est PAS envoyé.
			 */
			bool outilsNatifs = true;
	};

	/**
	 * @brief LE DIAGNOSTIC : lequel des cas, pas « ça n'a pas marché ».
	 * @ingroup ConverseModule
	 */
	enum class NkDiagIA : nkentseu::uint8 {
		NK_OK = 0,
		NK_SERVEUR_ABSENT,	 ///< personne ne repond a l'adresse
		NK_MODELE_ABSENT,	 ///< le serveur repond, le modele n'y est pas
		NK_CLE_ABSENTE,		 ///< aucune cle pour un fournisseur qui en exige une
		NK_CLE_REFUSEE,		 ///< 401 / 403
		NK_TRANSPORT_ABSENT, ///< https sans TLS compile ni curl ; CLI absent ; executable absent
		NK_OUTILS_REFUSES,	 ///< le modele ne sait pas les outils natifs (l'hote repasse en texte)
		NK_DELAI,			 ///< NOTRE plafond d'attente, pas une panne du modele
		NK_ANNULE,			 ///< l'utilisateur a arrete
		NK_ILLISIBLE,		 ///< 200, mais rien a lire
		NK_ERREUR			 ///< un autre refus du service, avec son message
	};
	/**
	 * @brief Le nom lisible d'un diagnostic, pour le journal.
	 * @param d le diagnostic.
	 * @return « ok », « serveur absent », « cle refusee »..., ou « erreur ».
	 */
	inline const char *NkDiagIANom(NkDiagIA d) {
		switch (d) {
			case NkDiagIA::NK_OK: return "ok";
			case NkDiagIA::NK_SERVEUR_ABSENT: return "serveur absent";
			case NkDiagIA::NK_MODELE_ABSENT: return "modele absent";
			case NkDiagIA::NK_CLE_ABSENTE: return "cle absente";
			case NkDiagIA::NK_CLE_REFUSEE: return "cle refusee";
			case NkDiagIA::NK_TRANSPORT_ABSENT: return "transport absent";
			case NkDiagIA::NK_OUTILS_REFUSES: return "outils refuses";
			case NkDiagIA::NK_DELAI: return "delai";
			case NkDiagIA::NK_ANNULE: return "annule";
			case NkDiagIA::NK_ILLISIBLE: return "illisible";
			default: return "erreur";
		}
	}

	/**
	 * @brief La réponse d'un fournisseur : texte, appels d'outils natifs, diagnostic, erreur, statut, octets envoyés,
	 *        jetons et raison de fin.
	 * L'erreur commence par le geste qui répare. Les octets envoyés n'incluent jamais la clé (elle est dans un
	 * en-tête).
	 * @ingroup ConverseModule
	 */
	struct NkReponseIA {
			bool ok = false;
			NkString texte; ///< ce que le modele a ECRIT (blocs <outil> compris en mode texte)
			nkentseu::NkVector<NkAppelOutil> appels; ///< ses appels NATIFS
			NkDiagIA diag = NkDiagIA::NK_ERREUR;
			NkString erreur;		 ///< le motif, le geste qui repare en tete
			nkentseu::uint32 statut = 0u;
			NkString corpsEnvoye;	 ///< LES OCTETS envoyes (cle exclue : elle est en en-tete)
			nkentseu::uint64 jetonsEntree = 0u, jetonsSortie = 0u;
			NkString finRaison;
			bool viaCurl = false;
	};

	// ═══════════════════════════════════════════════════════════════════════
	//  LE FORMAT TEXTE DES OUTILS
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @brief La consigne qui enseigne le format texte des outils (« <outil nom="X">{...}</outil> »), à mettre dans le
	 *        message système.
	 * @param outils les outils offerts (les irréversibles sont signalés).
	 * @param out reçoit la consigne, à la suite de son contenu.
	 */
	inline void NkIaConsigneOutilsTexte(const nkentseu::NkVector<NkOutilIA> &outils, NkString &out) {
		out.Append("\n## Comment agir\n");
		out.Append("Pour agir sur l'éditeur, écris un ou plusieurs blocs, chacun ainsi :\n");
		out.Append("<outil nom=\"NOM_DE_L_OUTIL\">{\"parametre\": valeur}</outil>\n");
		out.Append("Le contenu est un OBJET JSON (des guillemets droits). L'éditeur exécute chaque bloc et te rend "
				   "son résultat dans le message suivant ; attends-le avant de conclure. N'invente pas d'outil.\n");
		out.Append("\n## Outils\n");
		for (nkentseu::usize i = 0; i < outils.Size(); ++i) {
			out.Append("- ");
			out.Append(outils[i].nom);
			if (outils[i].irreversible)
				out.Append(" [IRRÉVERSIBLE : l'utilisateur confirme]");
			out.Append(" : ");
			out.Append(outils[i].description);
			out.Append("\n  parametres : ");
			out.Append(outils[i].schema.Empty() ? NkString("{}") : outils[i].schema);
			out.Append("\n");
		}
	}

	/**
	 * @brief Relève les appels d'outils écrits dans un texte : « <outil nom="X">{...}</outil> »
	 *        et « <tool_call>...</tool_call> ».
	 * Un bloc dont le JSON ne se lit pas est rendu quand même, arguments = son texte brut : c'est l'hôte qui le
	 * refuse en le nommant, pour que le modèle ne croie pas avoir agi.
	 * @param t le texte du modèle.
	 * @param out vidé, puis reçoit les appels (identifiants « texte_1 », « texte_2 »...).
	 */
	inline void NkIaOutilsDuTexte(const NkString &t, nkentseu::NkVector<NkAppelOutil> &out) {
		out.Clear();
		NkString::SizeType p = 0;
		nkentseu::uint32 n = 0u;
		for (;;) {
			const NkString::SizeType a = t.Find("<outil", p);
			const NkString::SizeType b = t.Find("<tool_call>", p);
			if (a == NkString::npos && b == NkString::npos)
				break;
			const bool hermes = a == NkString::npos || (b != NkString::npos && b < a);
			NkAppelOutil ap;
			char id[32];
			std::snprintf(id, sizeof(id), "texte_%u", static_cast<unsigned>(++n));
			ap.id = NkString(id);
			if (!hermes) {
				const NkString::SizeType ferme = t.Find(">", a);
				if (ferme == NkString::npos)
					break;
				const NkString entete = t.SubStr(a, ferme - a);
				const NkString::SizeType q = entete.Find("nom=\"");
				if (q != NkString::npos) {
					const NkString::SizeType q2 = entete.Find("\"", q + 5);
					if (q2 != NkString::npos)
						ap.nom = entete.SubStr(q + 5, q2 - q - 5);
				}
				const NkString::SizeType fin = t.Find("</outil>", ferme);
				NkString corps = t.SubStr(ferme + 1, (fin == NkString::npos ? t.Length() : fin) - ferme - 1);
				corps.Trim();
				ap.arguments = corps.Empty() ? NkString("{}") : corps;
				p = fin == NkString::npos ? t.Length() : fin + 8;
			} else {
				const NkString::SizeType fin = t.Find("</tool_call>", b);
				NkString corps = t.SubStr(b + 11, (fin == NkString::npos ? t.Length() : fin) - b - 11);
				corps.Trim();
				NkJsonDoc d;
				if (d.Lire(corps)) {
					ap.nom = d.TexteDe(d.Racine(), "name");
					const int32 args = d.Membre(d.Racine(), "arguments");
					ap.arguments = d.EstTexte(args) ? d.Texte(args) : d.Ecrire(args);
				} else
					ap.arguments = corps;
				p = fin == NkString::npos ? t.Length() : fin + 12;
			}
			if (!ap.nom.Empty())
				out.PushBack(ap);
		}
	}

	/**
	 * @brief Le texte à montrer : les blocs d'outils retirés (même un bloc encore en cours d'écriture), les bords
	 *        resserrés.
	 * @param t le texte du modèle.
	 * @return le texte sans les blocs.
	 */
	inline NkString NkIaTexteSansOutils(const NkString &t) {
		NkString o;
		NkString::SizeType p = 0;
		for (;;) {
			NkString::SizeType a = t.Find("<outil", p);
			NkString::SizeType b = t.Find("<tool_call>", p);
			const NkString::SizeType debut = a == NkString::npos ? b : (b == NkString::npos ? a : (a < b ? a : b));
			if (debut == NkString::npos) {
				o.Append(t.CStr() + p);
				break;
			}
			o.Append(t.CStr() + p, debut - p);
			const bool hermes = debut == b;
			const NkString::SizeType fin = t.Find(hermes ? "</tool_call>" : "</outil>", debut);
			if (fin == NkString::npos)
				break; // un bloc en cours : on ne montre pas sa moitie
			p = fin + (hermes ? 12 : 8);
		}
		// Un fragment « <out » au bout du flux n'est pas encore un bloc : on le tait.
		const NkString::SizeType lt = o.RFind("<");
		if (lt != NkString::npos && o.Find(">", lt) == NkString::npos && o.Length() - lt < 12u)
			o = o.SubStr(0, lt);
		o.Trim();
		return o;
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  LES DETAILS DES PROTOCOLES
	// ═══════════════════════════════════════════════════════════════════════
	namespace protocoles {

		/**
		 * @brief L'adresse de base d'un serveur OpenAI : sans « / » final, et « /v1 » ajouté quand l'adresse n'a pas
		 *        de chemin.
		 * @param adresse l'adresse saisie.
		 * @return l'adresse de base.
		 */
		inline NkString BaseOpenAI(const NkString &adresse) {
			NkString a = adresse;
			while (a.EndsWith("/"))
				a.PopBack();
			// « http://h:1234 » -> « http://h:1234/v1 » : un chemin vide est le cas
			// de l'utilisateur qui a recopie l'adresse affichee par LM Studio.
			const NkString::SizeType s = a.Find("://");
			const NkString::SizeType chemin = a.Find("/", s == NkString::npos ? 0 : s + 3);
			if (chemin == NkString::npos)
				a.Append("/v1");
			return a;
		}
		/**
		 * @brief Une adresse de base sans « / » final, ou une adresse par défaut si elle est vide.
		 * @param adresse l'adresse saisie.
		 * @param defaut l'adresse employée si la saisie est vide.
		 * @return l'adresse de base.
		 */
		inline NkString BaseSimple(const NkString &adresse, const char *defaut) {
			NkString a = adresse.Empty() ? NkString(defaut) : adresse;
			while (a.EndsWith("/"))
				a.PopBack();
			return a;
		}

		/**
		 * @brief Les arguments d'un appel s'ils forment un objet JSON valide, sinon « {} ».
		 * @param a les arguments, en texte.
		 * @return a, ou « {} ».
		 */
		inline NkString ArgumentsObjet(const NkString &a) {
			NkJsonDoc d;
			if (d.Lire(a) && d.EstObjet(d.Racine()))
				return a;
			return NkString("{}");
		}

		/**
		 * @brief Écrit le champ « tools » au format OpenAI (type function, nom, description, schéma des paramètres).
		 * @param outils les outils offerts.
		 * @param j le corps JSON, complété à la suite (« ,"tools":[...] »).
		 */
		inline void OutilsOpenAI(const nkentseu::NkVector<NkOutilIA> &outils, NkString &j) {
			j.Append(",\"tools\":[");
			for (nkentseu::usize i = 0; i < outils.Size(); ++i) {
				if (i)
					j.Append(',');
				j.Append("{\"type\":\"function\",\"function\":{\"name\":");
				NkJsonChaine(outils[i].nom, j);
				j.Append(",\"description\":");
				NkJsonChaine(outils[i].description, j);
				j.Append(",\"parameters\":");
				j.Append(outils[i].schema.Empty() ? NkString("{\"type\":\"object\",\"properties\":{}}") : outils[i].schema);
				j.Append("}}");
			}
			j.Append(']');
		}

		/**
		 * @brief Le message qui porte un résultat d'outil quand les outils sont en texte :
		 *        « [resultat de l'outil X] » puis le texte.
		 * @param m le message de résultat.
		 * @return le texte du message.
		 */
		inline NkString ResultatEnTexte(const NkMessageIA &m) {
			NkString t("[resultat de l'outil ");
			t.Append(m.nomOutil);
			t.Append("]\n");
			t.Append(m.texte);
			return t;
		}

		/**
		 * @brief Le corps JSON d'une requête /api/chat d'Ollama.
		 * @param r les réglages du fournisseur (modèle, options).
		 * @param q la requête (messages, outils).
		 * @param flux true pour une réponse en flux.
		 * @return le corps JSON.
		 */
		inline NkString CorpsOllama(const NkReglagesFournisseur &r, const NkRequeteIA &q, bool flux) {
			NkString j("{\"model\":");
			NkJsonChaine(r.modele, j);
			j.Append(",\"messages\":[");
			bool premier = true;
			for (nkentseu::usize i = 0; i < q.messages.Size(); ++i) {
				const NkMessageIA &m = q.messages[i];
				if (!premier)
					j.Append(',');
				premier = false;
				if (m.role == NkRoleIA::NK_OUTIL && !q.outilsNatifs) {
					j.Append("{\"role\":\"user\",\"content\":");
					NkJsonChaine(ResultatEnTexte(m), j);
					j.Append('}');
					continue;
				}
				j.Append("{\"role\":\"");
				j.Append(m.role == NkRoleIA::NK_SYSTEME	   ? "system"
						 : m.role == NkRoleIA::NK_ASSISTANT ? "assistant"
						 : m.role == NkRoleIA::NK_OUTIL		? "tool"
															: "user");
				j.Append("\",\"content\":");
				NkJsonChaine(m.texte, j);
				if (m.role == NkRoleIA::NK_ASSISTANT && q.outilsNatifs && m.appels.Size() > 0) {
					j.Append(",\"tool_calls\":[");
					for (nkentseu::usize k = 0; k < m.appels.Size(); ++k) {
						if (k)
							j.Append(',');
						j.Append("{\"function\":{\"name\":");
						NkJsonChaine(m.appels[k].nom, j);
						j.Append(",\"arguments\":");
						j.Append(ArgumentsObjet(m.appels[k].arguments));
						j.Append("}}");
					}
					j.Append(']');
				}
				if (m.images.Size() > 0) { // (16/12/2026) le champ d'Ollama : le base64 nu
					j.Append(",\"images\":[");
					for (nkentseu::usize k = 0; k < m.images.Size(); ++k) {
						if (k)
							j.Append(',');
						NkJsonChaine(m.images[k], j);
					}
					j.Append(']');
				}
				if (m.role == NkRoleIA::NK_OUTIL) {
					j.Append(",\"tool_name\":");
					NkJsonChaine(m.nomOutil, j);
				}
				j.Append('}');
			}
			j.Append(']');
			j.Append(flux ? ",\"stream\":true" : ",\"stream\":false");
			char b[160];
			j.Append(",\"options\":{");
			bool v = false;
			if (r.temperature >= 0.f) {
				std::snprintf(b, sizeof(b), "\"temperature\":%.3f", static_cast<double>(r.temperature));
				j.Append(b);
				v = true;
			}
			if (r.contexte > 0) {
				std::snprintf(b, sizeof(b), "%s\"num_ctx\":%d", v ? "," : "", static_cast<int>(r.contexte));
				j.Append(b);
				v = true;
			}
			if (r.sortieMax > 0) {
				std::snprintf(b, sizeof(b), "%s\"num_predict\":%d", v ? "," : "", static_cast<int>(r.sortieMax));
				j.Append(b);
				v = true;
			}
			if (r.couchesCarte >= 0) {
				std::snprintf(b, sizeof(b), "%s\"num_gpu\":%d", v ? "," : "", static_cast<int>(r.couchesCarte));
				j.Append(b);
			}
			j.Append('}');
			if (q.outilsNatifs && q.outils.Size() > 0)
				OutilsOpenAI(q.outils, j); // Ollama prend la forme d'OpenAI
			j.Append('}');
			return j;
		}

		/**
		 * @brief Le corps JSON d'une requête /chat/completions d'un serveur compatible OpenAI.
		 * @param r les réglages du fournisseur (modèle, options).
		 * @param q la requête (messages, outils).
		 * @param flux true pour une réponse en flux.
		 * @return le corps JSON.
		 */
		inline NkString CorpsOpenAI(const NkReglagesFournisseur &r, const NkRequeteIA &q, bool flux) {
			NkString j("{\"model\":");
			NkJsonChaine(r.modele, j);
			j.Append(",\"messages\":[");
			for (nkentseu::usize i = 0; i < q.messages.Size(); ++i) {
				const NkMessageIA &m = q.messages[i];
				if (i)
					j.Append(',');
				if (m.role == NkRoleIA::NK_OUTIL && !q.outilsNatifs) {
					j.Append("{\"role\":\"user\",\"content\":");
					NkJsonChaine(ResultatEnTexte(m), j);
					j.Append('}');
					continue;
				}
				j.Append("{\"role\":\"");
				j.Append(m.role == NkRoleIA::NK_SYSTEME	   ? "system"
						 : m.role == NkRoleIA::NK_ASSISTANT ? "assistant"
						 : m.role == NkRoleIA::NK_OUTIL		? "tool"
															: "user");
				j.Append("\",\"content\":");
				if (m.images.Size() > 0) { // (16/12/2026) OpenAI : des morceaux, chaque image en « data: »
					j.Append("[{\"type\":\"text\",\"text\":");
					NkJsonChaine(m.texte, j);
					j.Append('}');
					for (nkentseu::usize k = 0; k < m.images.Size(); ++k) {
						j.Append(",{\"type\":\"image_url\",\"image_url\":{\"url\":\"data:image/png;base64,");
						j.Append(m.images[k]);
						j.Append("\"}}");
					}
					j.Append(']');
				} else
					NkJsonChaine(m.texte, j);
				if (m.role == NkRoleIA::NK_ASSISTANT && q.outilsNatifs && m.appels.Size() > 0) {
					j.Append(",\"tool_calls\":[");
					for (nkentseu::usize k = 0; k < m.appels.Size(); ++k) {
						if (k)
							j.Append(',');
						j.Append("{\"id\":");
						NkJsonChaine(m.appels[k].id, j);
						j.Append(",\"type\":\"function\",\"function\":{\"name\":");
						NkJsonChaine(m.appels[k].nom, j);
						j.Append(",\"arguments\":");
						NkJsonChaine(ArgumentsObjet(m.appels[k].arguments), j); // une CHAINE chez OpenAI
						j.Append("}}");
					}
					j.Append(']');
				}
				if (m.role == NkRoleIA::NK_OUTIL) {
					j.Append(",\"tool_call_id\":");
					NkJsonChaine(m.idAppel, j);
				}
				j.Append('}');
			}
			j.Append(']');
			j.Append(flux ? ",\"stream\":true" : ",\"stream\":false");
			char b[96];
			if (r.temperature >= 0.f) {
				std::snprintf(b, sizeof(b), ",\"temperature\":%.3f", static_cast<double>(r.temperature));
				j.Append(b);
			}
			if (r.sortieMax > 0) {
				std::snprintf(b, sizeof(b), ",\"max_tokens\":%d", static_cast<int>(r.sortieMax));
				j.Append(b);
			}
			if (q.outilsNatifs && q.outils.Size() > 0)
				OutilsOpenAI(q.outils, j);
			j.Append('}');
			return j;
		}

		/**
		 * @brief Le corps JSON d'une requête /v1/messages de l'API Anthropic.
		 * Le système part à part ; les messages alternent utilisateur et assistant, et des résultats d'outils
		 * consécutifs partent dans un seul message utilisateur. max_tokens vaut sortieMax (4096 s'il n'est pas
		 * positif).
		 * @param r les réglages du fournisseur (modèle, options).
		 * @param q la requête (messages, outils).
		 * @param flux true pour une réponse en flux.
		 * @return le corps JSON.
		 */
		inline NkString CorpsAnthropic(const NkReglagesFournisseur &r, const NkRequeteIA &q, bool flux) {
			NkString j("{\"model\":");
			NkJsonChaine(r.modele, j);
			char b[96];
			std::snprintf(b, sizeof(b), ",\"max_tokens\":%d", static_cast<int>(r.sortieMax > 0 ? r.sortieMax : 4096));
			j.Append(b);
			// LE SYSTEME vit a part chez Anthropic ; les messages alternent
			// utilisateur / assistant, et des resultats d'outils consecutifs
			// partent dans UN SEUL message utilisateur.
			NkString systeme;
			for (nkentseu::usize i = 0; i < q.messages.Size(); ++i)
				if (q.messages[i].role == NkRoleIA::NK_SYSTEME) {
					if (!systeme.Empty())
						systeme.Append("\n\n");
					systeme.Append(q.messages[i].texte);
				}
			if (!systeme.Empty()) {
				j.Append(",\"system\":");
				NkJsonChaine(systeme, j);
			}
			j.Append(",\"messages\":[");
			bool premier = true;
			for (nkentseu::usize i = 0; i < q.messages.Size(); ++i) {
				const NkMessageIA &m = q.messages[i];
				if (m.role == NkRoleIA::NK_SYSTEME)
					continue;
				if (!premier)
					j.Append(',');
				premier = false;
				if (m.role == NkRoleIA::NK_OUTIL) {
					j.Append("{\"role\":\"user\",\"content\":[");
					nkentseu::usize k = i;
					for (; k < q.messages.Size() && q.messages[k].role == NkRoleIA::NK_OUTIL; ++k) {
						if (k > i)
							j.Append(',');
						if (q.outilsNatifs) {
							j.Append("{\"type\":\"tool_result\",\"tool_use_id\":");
							NkJsonChaine(q.messages[k].idAppel, j);
							j.Append(",\"content\":");
							NkJsonChaine(q.messages[k].texte, j);
							j.Append('}');
						} else {
							j.Append("{\"type\":\"text\",\"text\":");
							NkJsonChaine(ResultatEnTexte(q.messages[k]), j);
							j.Append('}');
						}
					}
					j.Append("]}");
					i = k - 1;
					continue;
				}
				if (m.role == NkRoleIA::NK_ASSISTANT) {
					j.Append("{\"role\":\"assistant\",\"content\":[");
					bool v = false;
					if (!m.texte.Empty()) {
						j.Append("{\"type\":\"text\",\"text\":");
						NkJsonChaine(m.texte, j);
						j.Append('}');
						v = true;
					}
					if (q.outilsNatifs)
						for (nkentseu::usize k = 0; k < m.appels.Size(); ++k) {
							if (v)
								j.Append(',');
							v = true;
							j.Append("{\"type\":\"tool_use\",\"id\":");
							NkJsonChaine(m.appels[k].id, j);
							j.Append(",\"name\":");
							NkJsonChaine(m.appels[k].nom, j);
							j.Append(",\"input\":");
							j.Append(ArgumentsObjet(m.appels[k].arguments));
							j.Append('}');
						}
					if (!v)
						j.Append("{\"type\":\"text\",\"text\":\"(rien)\"}");
					j.Append("]}");
					continue;
				}
				j.Append("{\"role\":\"user\",\"content\":");
				if (m.images.Size() > 0) { // (16/12/2026) Anthropic : des blocs, l'image d'abord
					j.Append('[');
					for (nkentseu::usize k = 0; k < m.images.Size(); ++k) {
						j.Append("{\"type\":\"image\",\"source\":{\"type\":\"base64\",\"media_type\":\"image/png\",\"data\":\"");
						j.Append(m.images[k]);
						j.Append("\"}},");
					}
					j.Append("{\"type\":\"text\",\"text\":");
					NkJsonChaine(m.texte, j);
					j.Append("}]");
				} else
					NkJsonChaine(m.texte, j);
				j.Append('}');
			}
			j.Append(']');
			j.Append(flux ? ",\"stream\":true" : ",\"stream\":false");
			if (r.temperature >= 0.f) {
				std::snprintf(b, sizeof(b), ",\"temperature\":%.3f",
							  static_cast<double>(r.temperature > 1.f ? 1.f : r.temperature));
				j.Append(b);
			}
			if (q.outilsNatifs && q.outils.Size() > 0) {
				j.Append(",\"tools\":[");
				for (nkentseu::usize i = 0; i < q.outils.Size(); ++i) {
					if (i)
						j.Append(',');
					j.Append("{\"name\":");
					NkJsonChaine(q.outils[i].nom, j);
					j.Append(",\"description\":");
					NkJsonChaine(q.outils[i].description, j);
					j.Append(",\"input_schema\":");
					j.Append(q.outils[i].schema.Empty() ? NkString("{\"type\":\"object\",\"properties\":{}}")
														: q.outils[i].schema);
					j.Append('}');
				}
				j.Append(']');
			}
			j.Append('}');
			return j;
		}

		/**
		 * @brief LE LECTEUR DE FLUX : des octets entrent, du texte et des appels
		 * sortent. Une ligne à la fois (NDJSON d'Ollama, SSE d'OpenAI et
		 * d'Anthropic) ; une ligne coupée entre deux paquets attend la suite.
		 */
		struct Decodeur {
				NkGenreFournisseur genre = NkGenreFournisseur::NK_OLLAMA;
				NkString reste;
				NkString texte;
				nkentseu::NkVector<NkAppelOutil> appels;
				nkentseu::NkVector<nkentseu::int32> indices; ///< OpenAI/Anthropic : l'indice de chaque appel
				NkString erreur;
				NkString finRaison;
				nkentseu::uint64 jetonsEntree = 0u, jetonsSortie = 0u;
				bool fini = false;
				nkentseu::uint32 lignes = 0u;
				/** @brief Appelé à chaque morceau de TEXTE lisible (ce que le flux montre). */
				nkentseu::NkFunction<void(const NkString &)> surTexte;

				/**
				 * @brief Reçoit un morceau de réponse et décode chaque ligne complète ; la fin incomplète attend le
				 *        morceau suivant.
				 * @param d le début du morceau.
				 * @param n sa longueur en octets.
				 */
				void Pousser(const char *d, nkentseu::uint32 n) {
					reste.Append(d, static_cast<NkString::SizeType>(n));
					for (;;) {
						const NkString::SizeType nl = reste.Find('\n');
						if (nl == NkString::npos)
							break;
						NkString l = reste.SubStr(0, nl);
						reste = reste.SubStr(nl + 1);
						Ligne(l);
					}
				}
				/**
				 * @brief Décode la dernière ligne restée sans saut de ligne, à la fin de la réponse.
				 */
				void Terminer() {
					if (!reste.Empty()) {
						NkString l = reste;
						reste = NkString();
						Ligne(l);
					}
				}

				/**
				 * @brief Le rang de l'appel d'outil qui porte un indice du flux (OpenAI, Anthropic), créé s'il
				 *        n'existe pas.
				 * @param idx l'indice donné par le fournisseur.
				 * @return le rang de l'appel dans appels.
				 */
				nkentseu::int32 AppelPourIndice(nkentseu::int32 idx) {
					for (nkentseu::usize k = 0; k < indices.Size(); ++k)
						if (indices[k] == idx)
							return static_cast<nkentseu::int32>(k);
					appels.PushBack(NkAppelOutil());
					indices.PushBack(idx);
					return static_cast<nkentseu::int32>(appels.Size()) - 1;
				}
				/**
				 * @brief Ajoute un morceau de texte lisible à la réponse et le passe à surTexte s'il est posé.
				 * @param t le morceau (rien ne se passe s'il est vide).
				 */
				void AjouterTexte(const NkString &t) {
					if (t.Empty())
						return;
					texte.Append(t);
					if (surTexte != nullptr)
						surTexte(t);
				}

				/**
				 * @brief Décode une ligne de réponse selon le genre du fournisseur (NDJSON d'Ollama, événements SSE
				 *        d'OpenAI et d'Anthropic).
				 * @param l la ligne (rognée ; une ligne vide est ignorée).
				 */
				void Ligne(NkString l) {
					l.Trim();
					if (l.Empty())
						return;
					++lignes;
					if (genre == NkGenreFournisseur::NK_OLLAMA) {
						NkJsonDoc d;
						if (!d.Lire(l))
							return;
						const int32 r = d.Racine();
						const int32 e = d.Membre(r, "error");
						if (e >= 0) {
							erreur = d.Texte(e);
							return;
						}
						AjouterTexte(d.TexteDe(r, "message.content"));
						const int32 tc = d.Chemin(r, "message.tool_calls");
						for (uint32 k = 0; k < d.Taille(tc); ++k) {
							const int32 c = d.Element(tc, k);
							NkAppelOutil a;
							a.nom = d.TexteDe(c, "function.name");
							const int32 args = d.Chemin(c, "function.arguments");
							a.arguments = d.EstTexte(args) ? d.Texte(args) : d.Ecrire(args);
							char id[32];
							std::snprintf(id, sizeof(id), "appel_%u", static_cast<unsigned>(appels.Size() + 1u));
							a.id = NkString(id);
							if (!a.nom.Empty())
								appels.PushBack(a);
						}
						if (d.Booleen(d.Membre(r, "done"))) {
							fini = true;
							finRaison = d.TexteDe(r, "done_reason");
							jetonsEntree = static_cast<nkentseu::uint64>(d.Nombre(d.Membre(r, "prompt_eval_count")));
							jetonsSortie = static_cast<nkentseu::uint64>(d.Nombre(d.Membre(r, "eval_count")));
						}
						return;
					}
					// SSE : seules les lignes « data: » portent quelque chose.
					if (!l.StartsWith("data:"))
						return;
					NkString p = l.SubStr(5);
					p.Trim();
					if (p == "[DONE]") {
						fini = true;
						return;
					}
					NkJsonDoc d;
					if (!d.Lire(p))
						return;
					const int32 r = d.Racine();
					if (genre == NkGenreFournisseur::NK_OPENAI) {
						const int32 e = d.Membre(r, "error");
						if (e >= 0) {
							erreur = d.EstObjet(e) ? d.TexteDe(e, "message") : d.Texte(e);
							return;
						}
						const int32 ch = d.Chemin(r, "choices.0");
						AjouterTexte(d.TexteDe(ch, "delta.content"));
						if (d.Membre(ch, "message") >= 0)
							AjouterTexte(d.TexteDe(ch, "message.content")); // un serveur qui ne fait pas de delta
						const int32 tc = d.Chemin(ch, "delta.tool_calls");
						for (uint32 k = 0; k < d.Taille(tc); ++k) {
							const int32 c = d.Element(tc, k);
							const int32 idxN = d.Membre(c, "index");
							const nkentseu::int32 idx = idxN >= 0 ? static_cast<nkentseu::int32>(d.Nombre(idxN)) : static_cast<nkentseu::int32>(k);
							NkAppelOutil &a = appels[static_cast<nkentseu::usize>(AppelPourIndice(idx))];
							const NkString id = d.TexteDe(c, "id");
							if (!id.Empty())
								a.id = id;
							a.nom.Append(d.TexteDe(c, "function.name"));
							a.arguments.Append(d.TexteDe(c, "function.arguments"));
						}
						const NkString fr = d.TexteDe(ch, "finish_reason");
						if (!fr.Empty())
							finRaison = fr;
						const int32 u = d.Membre(r, "usage");
						if (u >= 0) {
							jetonsEntree = static_cast<nkentseu::uint64>(d.Nombre(d.Membre(u, "prompt_tokens")));
							jetonsSortie = static_cast<nkentseu::uint64>(d.Nombre(d.Membre(u, "completion_tokens")));
						}
						return;
					}
					// ANTHROPIC
					const NkString type = d.TexteDe(r, "type");
					if (type == "error") {
						erreur = d.TexteDe(r, "error.message");
						return;
					}
					if (type == "message_start") {
						jetonsEntree = static_cast<nkentseu::uint64>(d.Nombre(d.Chemin(r, "message.usage.input_tokens")));
						return;
					}
					if (type == "content_block_start") {
						const int32 cb = d.Membre(r, "content_block");
						if (d.TexteDe(cb, "type") == "tool_use") {
							NkAppelOutil &a = appels[static_cast<nkentseu::usize>(
								AppelPourIndice(static_cast<nkentseu::int32>(d.Nombre(d.Membre(r, "index")))))];
							a.id = d.TexteDe(cb, "id");
							a.nom = d.TexteDe(cb, "name");
						} else
							AjouterTexte(d.TexteDe(cb, "text"));
						return;
					}
					if (type == "content_block_delta") {
						const int32 dl = d.Membre(r, "delta");
						const NkString dt = d.TexteDe(dl, "type");
						if (dt == "text_delta")
							AjouterTexte(d.TexteDe(dl, "text"));
						else if (dt == "input_json_delta") {
							NkAppelOutil &a = appels[static_cast<nkentseu::usize>(
								AppelPourIndice(static_cast<nkentseu::int32>(d.Nombre(d.Membre(r, "index")))))];
							a.arguments.Append(d.TexteDe(dl, "partial_json"));
						}
						return;
					}
					if (type == "message_delta") {
						const NkString sr = d.TexteDe(r, "delta.stop_reason");
						if (!sr.Empty())
							finRaison = sr;
						jetonsSortie = static_cast<nkentseu::uint64>(d.Nombre(d.Chemin(r, "usage.output_tokens")));
						return;
					}
					if (type == "message_stop")
						fini = true;
				}

				/**
				 * @brief Après la fin : des arguments vides deviennent « {} », un appel
				 * sans nom est retiré (un fragment, pas un appel).
				 */
				void Achever() {
					Terminer();
					for (nkentseu::usize k = appels.Size(); k > 0; --k) {
						NkAppelOutil &a = appels[k - 1];
						a.arguments.Trim();
						if (a.arguments.Empty())
							a.arguments = NkString("{}");
						if (a.id.Empty()) {
							char id[32];
							std::snprintf(id, sizeof(id), "appel_%u", static_cast<unsigned>(k));
							a.id = NkString(id);
						}
						if (a.nom.Empty())
							appels.Erase(appels.Begin() + (k - 1));
					}
				}
		};

		/**
		 * @brief Le message d'erreur d'un corps de refus, quel que soit le fournisseur.
		 * @param corps le corps de la réponse.
		 * @return error (texte), error.message ou message ; à défaut le JSON entier, ou les 240 premiers caractères
		 *         d'un corps illisible.
		 */
		inline NkString MessageDeRefus(const NkString &corps) {
			NkJsonDoc d;
			if (!d.Lire(corps))
				return corps.Length() > 240u ? corps.SubStr(0, 240) : corps;
			const int32 r = d.Racine();
			const int32 e = d.Membre(r, "error");
			if (d.EstTexte(e))
				return d.Texte(e);
			if (d.EstObjet(e))
				return d.TexteDe(e, "message");
			const NkString m = d.TexteDe(r, "message");
			return m.Empty() ? d.Ecrire(r) : m;
		}

	} // namespace protocoles

	// ═══════════════════════════════════════════════════════════════════════
	//  LE DIAGNOSTIC D'UNE REPONSE HTTP
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @brief Traduit le résultat HTTP d'un fournisseur en diagnostic, avec un motif qui commence par le geste qui
	 *        répare.
	 * @param r les réglages du fournisseur.
	 * @param h le résultat HTTP.
	 * @param motif reçoit la phrase à afficher.
	 * @return le diagnostic (annulé, délai, serveur absent, clé refusée, modèle absent...).
	 */
	inline NkDiagIA NkIaDiagnostiquer(const NkReglagesFournisseur &r, const NkResultatHttpIA &h, NkString &motif) {
		if (h.annule) {
			motif = NkString("Arrêté : la réponse a été interrompue à votre demande.");
			return NkDiagIA::NK_ANNULE;
		}
		if (h.statut == 0u) {
			const NkString &e = h.erreur;
			if (e.Find("timeout") != NkString::npos || e.Find("Timeout") != NkString::npos ||
				e.Find("timed out") != NkString::npos) {
				motif = NkString("Réessayez : pas de réponse dans le délai. C'est NOTRE plafond d'attente, pas une "
								 "panne du modèle (le premier appel le charge depuis le disque).");
				return NkDiagIA::NK_DELAI;
			}
			if (e.Find("ne s'est pas lance") != NkString::npos) {
				motif = NkString("Construisez avec NK_ENABLE_TLS=1, ou installez curl : ce dépôt n'a pas HTTPS et curl "
								 "est introuvable (") +
						e + ")";
				return NkDiagIA::NK_TRANSPORT_ABSENT;
			}
			if (r.genre == NkGenreFournisseur::NK_OLLAMA)
				motif = NkString("Lancez Ollama (« ollama serve », ou l'application) ou corrigez l'adresse : personne "
								 "ne répond à ") +
						r.adresse;
			else if (r.genre == NkGenreFournisseur::NK_OPENAI)
				motif = NkString("Lancez le serveur (LM Studio : Developer > Start Server ; llama.cpp : llama-server) "
								 "ou corrigez l'adresse : personne ne répond à ") +
						r.adresse;
			else
				motif = NkString("Vérifiez la connexion internet ou l'adresse : personne ne répond à ") + r.adresse;
			if (!e.Empty()) {
				motif.Append(" (");
				motif.Append(e);
				motif.Append(")");
			}
			return NkDiagIA::NK_SERVEUR_ABSENT;
		}
		if (h.statut == 401u || h.statut == 403u) {
			char b[96];
			std::snprintf(b, sizeof(b), "Vérifiez la clé dans Réglages : le service la refuse (%u : ",
						  static_cast<unsigned>(h.statut));
			motif = NkString(b) + protocoles::MessageDeRefus(h.corps) + ")";
			return NkDiagIA::NK_CLE_REFUSEE;
		}
		const NkString msg = protocoles::MessageDeRefus(h.corps);
		if (h.statut == 400u && (msg.Find("does not support tools") != NkString::npos ||
								 msg.Find("tools is not supported") != NkString::npos ||
								 (msg.Find("tool") != NkString::npos && msg.Find("support") != NkString::npos))) {
			motif = NkString("Le modèle ne sait pas les outils natifs : les outils passent en texte (") + msg + ")";
			return NkDiagIA::NK_OUTILS_REFUSES;
		}
		if (h.statut == 404u && (msg.Find("model") != NkString::npos || msg.Find("modele") != NkString::npos)) {
			if (r.genre == NkGenreFournisseur::NK_OLLAMA)
				motif = NkString("Installez le modèle : « ollama pull ") + r.modele +
						" » -- le serveur répond, mais ce modèle n'y est pas (" + msg + ")";
			else
				motif = NkString("Choisissez un modèle de la liste (Réglages > Actualiser) : « ") + r.modele +
						" » est inconnu du serveur (" + msg + ")";
			return NkDiagIA::NK_MODELE_ABSENT;
		}
		char b[64];
		std::snprintf(b, sizeof(b), "Le service refuse (%u) : ", static_cast<unsigned>(h.statut));
		motif = NkString(b) + msg;
		return NkDiagIA::NK_ERREUR;
	}

	namespace protocoles {
		/**
		 * @brief Ajoute les en-têtes d'authentification d'un fournisseur.
		 * Anthropic : « x-api-key », ou « Authorization: Bearer » pour un jeton de la console, plus
		 * « anthropic-version » ; les autres : « Authorization: Bearer » si une clé est donnée.
		 * @param r les réglages du fournisseur.
		 * @param cle la clé ou le jeton.
		 * @param rq la requête qui reçoit les en-têtes.
		 */
		inline void EntetesCle(const NkReglagesFournisseur &r, const NkString &cle, NkRequeteHttpIA &rq) {
			if (r.genre == NkGenreFournisseur::NK_ANTHROPIC) {
				NkEnteteIA k;
				// (22/12/2026, nkagency-27) un jeton de la console (« ant ») part en Bearer ; une clé d'API, en x-api-key. Avant :
				// k.cle = NkString("x-api-key");
				// k.valeur = cle;
				k.cle = NkString(r.jetonBearer ? "Authorization" : "x-api-key");
				k.valeur = r.jetonBearer ? NkString("Bearer ") + cle : cle;
				rq.entetes.PushBack(k);
				NkEnteteIA v;
				v.cle = NkString("anthropic-version");
				v.valeur = NkString("2023-06-01");
				rq.entetes.PushBack(v);
			} else if (!cle.Empty()) {
				NkEnteteIA k;
				k.cle = NkString("Authorization");
				k.valeur = NkString("Bearer ") + cle;
				rq.entetes.PushBack(k);
			}
		}
	} // namespace protocoles

	// ═══════════════════════════════════════════════════════════════════════
	//  LISTER LES MODELES
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @brief Liste les modèles que le serveur du fournisseur dit avoir.
	 * @param r les réglages du fournisseur.
	 * @param cle la clé, si le fournisseur en demande une.
	 * @param out vidé, puis reçoit les modèles.
	 * @param motif vidé, puis reçoit la phrase qui explique le diagnostic.
	 * @return le diagnostic (NK_OK si la liste a été lue).
	 */
	inline NkDiagIA NkIaListerModeles(const NkReglagesFournisseur &r, const NkString &cle,
									  nkentseu::NkVector<NkConverseModeleInfo> &out, NkString &motif) {
		out.Clear();
		motif = NkString();
		switch (r.genre) {
			case NkGenreFournisseur::NK_OLLAMA: {
				const NkString base = protocoles::BaseSimple(r.adresse, NkAdresseParDefaut(r.genre));
				// D'abord la question courte : NkConverseOllamaModeles nomme mal un
				// serveur absent (« Lancez ollama serve » pour une adresse fausse).
				NkRequeteHttpIA rq;
				rq.post = false;
				rq.url = base + "/api/tags";
				rq.delaiMs = 4000u;
				NkResultatHttpIA h;
				NkHttpIA(rq, h);
				if (h.statut != 200u)
					return NkIaDiagnostiquer(r, h, motif);
				NkString m2;
				if (!NkConverseOllamaModeles(base.CStr(), out, m2)) {
					motif = m2.Empty() ? NkString("Aucun modèle installé : « ollama pull qwen2.5:7b » en installe un.") : m2;
					return NkDiagIA::NK_MODELE_ABSENT;
				}
				return NkDiagIA::NK_OK;
			}
			case NkGenreFournisseur::NK_OPENAI:
			case NkGenreFournisseur::NK_ANTHROPIC: {
				if (r.genre == NkGenreFournisseur::NK_ANTHROPIC && cle.Empty()) {
					motif = NkString("Saisissez la clé dans Réglages (ou la variable ANTHROPIC_API_KEY) : aucune clé "
									 "pour ce fournisseur.");
					return NkDiagIA::NK_CLE_ABSENTE;
				}
				NkRequeteHttpIA rq;
				rq.post = false;
				rq.url = (r.genre == NkGenreFournisseur::NK_OPENAI ? protocoles::BaseOpenAI(r.adresse)
																	: protocoles::BaseSimple(r.adresse, NkAdresseParDefaut(r.genre)) + "/v1") +
						 "/models";
				rq.delaiMs = 8000u;
				protocoles::EntetesCle(r, cle, rq);
				NkResultatHttpIA h;
				NkHttpIA(rq, h);
				if (h.statut != 200u)
					return NkIaDiagnostiquer(r, h, motif);
				NkJsonDoc d;
				if (!d.Lire(h.corps)) {
					motif = NkString("Le serveur a répondu, mais pas une liste de modèles lisible.");
					return NkDiagIA::NK_ILLISIBLE;
				}
				const int32 data = d.Membre(d.Racine(), "data");
				for (uint32 k = 0; k < d.Taille(data); ++k) {
					NkConverseModeleInfo m;
					m.nom = d.TexteDe(d.Element(data, k), "id");
					m.famille = d.TexteDe(d.Element(data, k), "display_name");
					m.outils = true; // ces API annoncent les outils pour tous leurs modeles de conversation
					if (!m.nom.Empty())
						out.PushBack(m);
				}
				if (out.Empty()) {
					motif = NkString("Chargez un modèle dans le serveur : il n'en liste aucun.");
					return NkDiagIA::NK_MODELE_ABSENT;
				}
				return NkDiagIA::NK_OK;
			}
			case NkGenreFournisseur::NK_CLAUDE_CLI: {
				if (!NkConverseClaudeModeles(out, motif))
					return NkDiagIA::NK_TRANSPORT_ABSENT;
				return NkDiagIA::NK_OK;
			}
			case NkGenreFournisseur::NK_PROCESSUS: {
				// Un modele local se DESIGNE (chemin .gguf ou nom Ollama) : on ne
				// fouille pas le disque de l'utilisateur pour en deviner.
				if (!r.modele.Empty()) {
					NkConverseModeleInfo m;
					m.nom = r.modele;
					out.PushBack(m);
				}
				motif = NkString("Saisissez le modèle : le chemin d'un .gguf, ou un nom Ollama installé.");
				return out.Empty() ? NkDiagIA::NK_MODELE_ABSENT : NkDiagIA::NK_OK;
			}
			default: break;
		}
		motif = NkString("genre de fournisseur inconnu");
		return NkDiagIA::NK_ERREUR;
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  TESTER LA CONNEXION
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @brief Le bouton « Tester la connexion » : vérifie l'adresse, la clé et le modèle sans rien générer (rien n'est
	 *        facturé).
	 * @param r les réglages du fournisseur.
	 * @param cle la clé, si le fournisseur en demande une.
	 * @param message reçoit la phrase à afficher.
	 * @param modeles s'il n'est pas nul, reçoit les modèles listés.
	 * @return le diagnostic (NK_OK si la connexion est bonne).
	 */
	inline NkDiagIA NkIaTesterConnexion(const NkReglagesFournisseur &r, const NkString &cle, NkString &message,
										nkentseu::NkVector<NkConverseModeleInfo> *modeles = nullptr) {
		nkentseu::NkVector<NkConverseModeleInfo> liste;
		if (r.genre == NkGenreFournisseur::NK_PROCESSUS) {
			if (r.adresse.Empty() || !nkentseu::NkFile::Exists(r.adresse.CStr())) {
				message = NkString("Indiquez l'exécutable du modèle local (NKDesignLLM.exe) : « ") + r.adresse +
						  " » n'existe pas.";
				return NkDiagIA::NK_TRANSPORT_ABSENT;
			}
		}
		const NkDiagIA d = NkIaListerModeles(r, cle, liste, message);
		if (modeles)
			*modeles = liste;
		if (d != NkDiagIA::NK_OK)
			return d;
		if (!r.modele.Empty() && r.genre != NkGenreFournisseur::NK_PROCESSUS) {
			bool trouve = false;
			for (nkentseu::usize i = 0; i < liste.Size(); ++i)
				trouve = trouve || liste[i].nom == r.modele ||
						 (r.genre == NkGenreFournisseur::NK_OLLAMA && liste[i].nom == r.modele + ":latest");
			if (!trouve) {
				NkString installes;
				for (nkentseu::usize i = 0; i < liste.Size() && i < 6u; ++i) {
					if (i)
						installes.Append(", ");
					installes.Append(liste[i].nom);
				}
				if (r.genre == NkGenreFournisseur::NK_OLLAMA)
					message = NkString("Installez le modèle : « ollama pull ") + r.modele +
							  " » -- le serveur répond, mais il ne l'a pas (installés : " + installes + ")";
				else
					message = NkString("Choisissez un modèle de la liste : « ") + r.modele +
							  " » est inconnu du serveur (il propose : " + installes + ")";
				return NkDiagIA::NK_MODELE_ABSENT;
			}
		}
		char b[160];
		std::snprintf(b, sizeof(b), "Connecté : %u modèle(s) disponible(s)", static_cast<unsigned>(liste.Size()));
		message = NkString(b);
		if (!r.modele.Empty()) {
			message.Append(", « ");
			message.Append(r.modele);
			message.Append(" » prêt");
		}
		message.Append(r.Distant() ? " -- l'invite QUITTE ce PC." : " -- rien ne quitte ce PC.");
		return NkDiagIA::NK_OK;
	}

	/**
	 * @brief Dit si les outils natifs conviennent à ce fournisseur et à ce modèle (sinon, format texte).
	 * @param r les réglages du fournisseur (mode d'outils, genre).
	 * @param outilsModele ce que le serveur a dit du modèle (capacité « tools » d'Ollama) : 1 oui, 0 non, -1 inconnu.
	 * @return true pour les outils natifs ; jamais pour le CLI Claude ni le processus.
	 */
	inline bool NkIaOutilsNatifs(const NkReglagesFournisseur &r, nkentseu::int32 outilsModele) {
		if (r.outils == NkModeOutils::NK_NATIFS)
			return r.genre != NkGenreFournisseur::NK_CLAUDE_CLI && r.genre != NkGenreFournisseur::NK_PROCESSUS;
		if (r.outils == NkModeOutils::NK_TEXTE)
			return false;
		switch (r.genre) {
			case NkGenreFournisseur::NK_OLLAMA: return outilsModele != 0; // inconnu : on essaie (refus -> texte)
			case NkGenreFournisseur::NK_OPENAI:
			case NkGenreFournisseur::NK_ANTHROPIC: return true;
			default: return false;
		}
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  DISCUTER
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @brief Une transcription pour les dorsaux sans messages (CLI, processus) : le système, l'échange, puis la
	 *        consigne de répondre au dernier message.
	 * @param q la requête.
	 * @return le texte de la transcription.
	 */
	inline NkString NkIaTranscription(const NkRequeteIA &q) {
		NkString t;
		for (nkentseu::usize i = 0; i < q.messages.Size(); ++i) {
			const NkMessageIA &m = q.messages[i];
			if (m.role == NkRoleIA::NK_SYSTEME) {
				t.Append(m.texte);
				t.Append("\n\n## Echange\n");
				continue;
			}
			if (m.role == NkRoleIA::NK_OUTIL) {
				t.Append("resultat> ");
				t.Append(protocoles::ResultatEnTexte(m));
			} else {
				t.Append(m.role == NkRoleIA::NK_ASSISTANT ? "assistant> " : "utilisateur> ");
				t.Append(m.texte);
			}
			t.Append("\n");
		}
		t.Append("\nReponds au dernier message, en francais. Pour agir, ecris les blocs <outil> decrits plus haut.\n");
		return t;
	}

	/**
	 * @brief La conversation avec un fournisseur, en flux ; bloquante, elle s'appelle sur un fil de travail
	 *        (NkConverseChatFlux.h).
	 * @param r les réglages du fournisseur.
	 * @param cle la clé, si le fournisseur en demande une.
	 * @param q la requête (messages, outils).
	 * @param rep reçoit la réponse (texte, appels, diagnostic, erreur, jetons).
	 * @param surTexte reçoit chaque morceau de texte au fil de l'eau.
	 * @param annuler s'il n'est pas nul, lu entre deux paquets : true arrête la lecture.
	 * @return true si le fournisseur a répondu (rep.ok) ; false sinon, rep.erreur dit pourquoi.
	 */
	inline bool NkIaDiscuter(const NkReglagesFournisseur &r, const NkString &cle, const NkRequeteIA &q, NkReponseIA &rep,
							 const nkentseu::NkFunction<void(const NkString &)> &surTexte,
							 const nkentseu::NkAtomicBool *annuler = nullptr) {
		rep = NkReponseIA();
		if (r.modele.Empty() && r.genre != NkGenreFournisseur::NK_CLAUDE_CLI) {
			rep.diag = NkDiagIA::NK_MODELE_ABSENT;
			rep.erreur = NkString("Choisissez un modèle (Réglages > Actualiser la liste) : aucun n'est choisi.");
			return false;
		}
		if (r.genre == NkGenreFournisseur::NK_CLAUDE_CLI || r.genre == NkGenreFournisseur::NK_PROCESSUS) {
			// Ces dorsaux rendent la reponse ENTIERE : le flux la recoit d'un coup.
			NkConverseRequest req;
			req.prompt = NkIaTranscription(q);
			NkConverseReply out;
			bool ok = false;
			if (r.genre == NkGenreFournisseur::NK_CLAUDE_CLI) {
				NkConverseBackendClaude c;
				c.compte = r.compte;
				if (!r.modele.Empty())
					c.modele = r.modele;
				ok = c.Complete(req, out);
				rep.corpsEnvoye = c.DerniereInvite();
			} else {
				NkConverseBackendProcessus p;
				p.nom = NkString("local");
				NkString g("\"");
				g.Append(r.adresse);
				g.Append("\" --invite \"{invite}\" --sortie \"{sortie}\" --modele=\"");
				g.Append(r.modele);
				g.Append("\"");
				char b[64];
				if (r.contexte > 0) {
					std::snprintf(b, sizeof(b), " --contexte=%d", static_cast<int>(r.contexte));
					g.Append(b);
				}
				if (r.sortieMax > 0) {
					std::snprintf(b, sizeof(b), " --tokens=%d", static_cast<int>(r.sortieMax));
					g.Append(b);
				}
				p.gabarit = g;
				p.invitePath = transportdetail::FichierTemporaire("invite.txt");
				p.sortiePath = transportdetail::FichierTemporaire("sortie.txt");
				ok = p.Complete(req, out);
				rep.corpsEnvoye = p.DerniereInvite();
				nkentseu::NkFile::Delete(p.invitePath.CStr());
				nkentseu::NkFile::Delete(p.sortiePath.CStr());
			}
			if (!ok) {
				rep.diag = NkDiagIA::NK_TRANSPORT_ABSENT;
				rep.erreur = out.error;
				return false;
			}
			rep.texte = out.text;
			if (surTexte != nullptr)
				surTexte(out.text);
			rep.ok = true;
			rep.diag = NkDiagIA::NK_OK;
			return true;
		}
		if (r.genre == NkGenreFournisseur::NK_ANTHROPIC && cle.Empty()) {
			rep.diag = NkDiagIA::NK_CLE_ABSENTE;
			rep.erreur = NkString("Saisissez la clé dans Réglages (ou la variable ANTHROPIC_API_KEY) : aucune clé pour "
								  "ce fournisseur.");
			return false;
		}
		NkRequeteHttpIA rq;
		rq.post = true;
		switch (r.genre) {
			case NkGenreFournisseur::NK_OLLAMA:
				rq.url = protocoles::BaseSimple(r.adresse, NkAdresseParDefaut(r.genre)) + "/api/chat";
				rq.corps = protocoles::CorpsOllama(r, q, true);
				break;
			case NkGenreFournisseur::NK_OPENAI:
				rq.url = protocoles::BaseOpenAI(r.adresse) + "/chat/completions";
				rq.corps = protocoles::CorpsOpenAI(r, q, true);
				break;
			default:
				rq.url = protocoles::BaseSimple(r.adresse, NkAdresseParDefaut(r.genre)) + "/v1/messages";
				rq.corps = protocoles::CorpsAnthropic(r, q, true);
				break;
		}
		protocoles::EntetesCle(r, cle, rq);
		rep.corpsEnvoye = rq.corps;
		protocoles::Decodeur dec;
		dec.genre = r.genre;
		dec.surTexte = surTexte;
		nkentseu::uint32 statutVu = 0u;
		NkString corpsRefus;
		const NkFluxHttpIA flux = [&](nkentseu::uint32 st, const char *d, nkentseu::uint32 n) {
			statutVu = st;
			if (annuler && annuler->Load())
				return false;
			if (st != 200u) {
				corpsRefus.Append(d, static_cast<NkString::SizeType>(n));
				return true;
			}
			dec.Pousser(d, n);
			return true;
		};
		NkResultatHttpIA h;
		NkHttpIA(rq, h, &flux);
		rep.statut = h.statut;
		rep.viaCurl = h.viaCurl;
		if (h.statut != 200u || h.annule) {
			if (h.statut != 0u && h.corps.Empty())
				h.corps = corpsRefus;
			rep.diag = NkIaDiagnostiquer(r, h, rep.erreur);
			rep.texte = dec.texte; // ce qui a ete lu avant l'arret reste a l'ecran
			return false;
		}
		// Un serveur qui n'a pas fait de flux (corps entier d'un coup, sans
		// decoupe en lignes) : le decodeur le lit quand meme a la fin.
		if (dec.lignes == 0u && !h.corps.Empty())
			dec.Pousser(h.corps.CStr(), static_cast<nkentseu::uint32>(h.corps.Length()));
		dec.Achever();
		rep.texte = dec.texte;
		rep.appels = dec.appels;
		rep.finRaison = dec.finRaison;
		rep.jetonsEntree = dec.jetonsEntree;
		rep.jetonsSortie = dec.jetonsSortie;
		if (!dec.erreur.Empty()) {
			NkResultatHttpIA faux = h;
			faux.statut = 400u;
			faux.corps = NkString("{\"error\":");
			NkJsonChaine(dec.erreur, faux.corps);
			faux.corps.Append("}");
			rep.diag = NkIaDiagnostiquer(r, faux, rep.erreur);
			if (rep.diag == NkDiagIA::NK_ERREUR && dec.erreur.Find("not found") != NkString::npos) {
				rep.diag = NkDiagIA::NK_MODELE_ABSENT;
				rep.erreur = NkString("Installez le modèle : « ollama pull ") + r.modele + " » (" + dec.erreur + ")";
			}
			return false;
		}
		if (rep.texte.Empty() && rep.appels.Empty()) {
			rep.diag = NkDiagIA::NK_ILLISIBLE;
			rep.erreur = NkString("Le modèle a répondu 200 sans texte ni outil -- ce n'est pas un succès.");
			return false;
		}
		(void)statutVu;
		rep.ok = true;
		rep.diag = NkDiagIA::NK_OK;
		return true;
	}

} // namespace nkentseu::converse
