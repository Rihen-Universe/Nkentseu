/**
 * @file NkConverseProviders.h
 * @brief Les fournisseurs de modèles : réglages, clés et coffre, liste des modèles, test, conversation en flux avec
 *        outils.
 * @details LES FOURNISSEURS DE MODELES, UNE SEULE COUCHE : Ollama, tout serveur
 *                   compatible OpenAI, l'API d'Anthropic, le CLI Claude, un modele local
 *                   lance comme un processus. Reglages, cles, liste des modeles, test de
 *                   connexion, conversation EN FLUX avec OUTILS.
 *
 *          LA DEMANDE (Rihen, 01/10/2026, R18 de la feuille de route d'Unkeny)
 *            « Ne pas oublier le panneau IA dans Unkeny, et trouver comment brancher des
 *              modeles comme Ollama, etc. ; sur mon autre PC je vais installer Qwen juste
 *              pour les tests en local. »
 *
 *          POURQUOI ICI, ET PAS DANS UNE APPLICATION
 *            Trois applications parlaient deja a des modeles, chacune a sa facon :
 *            NKCode (curl + cle EN LIGNE DE COMMANDE, Ollama en dur sur `llama3.2`),
 *            NKCraft (NKConverse, mais l'onglet Ollama « n'est pas cable au modeleur »),
 *            NKUIDesign (NKConverse, sans outils). Une quatrieme ecriture pour Unkeny
 *            aurait ete la divergence de trop. Tout ce qui sait PARLER a un fournisseur
 *            vit donc ici ; ce qui sait ce qu'est une SCENE reste chez Unkeny (regle 3
 *            du module : le contrat reste pauvre, le vocabulaire du metier n'entre pas).
 *
 *          CE QUE CE FICHIER DONNE
 *            1. NkProviderSettings : adresse, modele, temperature, contexte, outils.
 *               Ecrits dans le dossier de l'UTILISATEUR (hors de tout depot), partages
 *               par toutes les applications : un Ollama declare dans Unkeny l'est aussi
 *               pour NKCraft.
 *            2. LES CLES : saisies par l'utilisateur, rangees dans
 *               `<AppData>/Nkentseu/IA/cles/<id>.cle` -- JAMAIS dans un depot, jamais en
 *               ligne de commande (NkConverseTransport.h), jamais dans un journal. Une
 *               variable d'environnement passe AVANT le fichier (ANTHROPIC_API_KEY...).
 *            3. NkAIListModels : ce que le SERVEUR dit avoir (/api/tags, /v1/models),
 *               jamais une liste en dur -- un modele tire demain apparait sans une ligne.
 *            4. NkAITestConnection : UN diagnostic qui dit LEQUEL des cas, avec le
 *               geste qui repare EN TETE (une ligne d'etat tronque, et ce qui survit
 *               doit etre ce qu'on peut FAIRE) : serveur absent, modele absent, cle
 *               absente, cle refusee, HTTPS et curl absents.
 *            5. NkAIChat : des messages (systeme, utilisateur, assistant, resultat
 *               d'outil) et des OUTILS ; la reponse arrive EN FLUX ; les appels d'outils
 *               sont rendus, NON executes -- c'est l'hote qui sait agir, annuler et
 *               demander confirmation.
 *            6. LE FORMAT TEXTE des outils, pour les modeles locaux sans appel d'outils
 *               natif : un bloc `<outil nom="...">{...}</outil>` que l'hote analyse
 *               (NkAIToolsFromText). Le format Hermes `<tool_call>{...}</tool_call>`,
 *               qu'ecrit Qwen quand son gabarit d'outils n'est pas branche, est lu aussi.
 * @ingroup ConverseModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCONVERSE_NKCONVERSEPROVIDERS_H__
#define __NKENTSEU_NKCONVERSE_NKCONVERSEPROVIDERS_H__

#include "NKConverse/NkConverseCloudTool.h" // (30/12/2026) les nuages sans clé : le jeton court de « az », « gcloud »
#include "NKConverse/NkConverseJson.h"
#include "NKConverse/NkConverseStore.h" // (19/12/2026) le magasin de modeles et son defaut
#include "NKConverse/NkConverseModels.h"
#include "NKConverse/NkConverseTransport.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkPath.h"
#include "NKPlatform/NkEnv.h" // (06/12/2026) env::GetEnvVar : la coherence du coffre et du dossier

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace nkentseu::converse {

	// ═══════════════════════════════════════════════════════════════════════
	//  LES GENRES DE FOURNISSEUR
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @enum NkProviderKind
	 * @brief Le genre d'un fournisseur. Les valeurs s'AJOUTENT À LA FIN : le fichier de réglages porte la CLÉ
	 * (« ollama »), pas la valeur, mais une valeur insérée au milieu fausserait une table.
	 * @ingroup ConverseModule
	 */
	enum class NkProviderKind : nkentseu::uint8 {
		NK_ProviderKind_Ollama = 0, ///< http://127.0.0.1:11434, /api/tags, /api/chat en NDJSON
		NK_ProviderKind_OpenAI,		///< /v1/models, /v1/chat/completions en SSE (LM Studio, llama.cpp, vLLM...)
		NK_ProviderKind_Anthropic,	///< https://api.anthropic.com/v1/messages en SSE, cle x-api-key
		NK_ProviderKind_Claude_Cli, ///< le CLI de Claude Code (NkConverseClaude.h), sans cle a saisir
		NK_ProviderKind_Process,	///< un modele local lance comme un processus (NKDesignLLM, GGUF)
		NK_ProviderKind_Count		///< le nombre de genres (pas un genre)
	};

	/**
	 * @fn NkProviderKindKey
	 * @brief La clé stable d'un genre de fournisseur, celle qu'on écrit dans les réglages (« ollama »,
	 *        « openai »...).
	 * @param g le genre.
	 * @return la clé, ou une chaîne vide pour un genre inconnu.
	 */
	inline const char *NkProviderKindKey(NkProviderKind g) {
		switch (g) {
			case NkProviderKind::NK_ProviderKind_Ollama:
				return "ollama";
			case NkProviderKind::NK_ProviderKind_OpenAI:
				return "openai";
			case NkProviderKind::NK_ProviderKind_Anthropic:
				return "anthropic";
			case NkProviderKind::NK_ProviderKind_Claude_Cli:
				return "claude-cli";
			case NkProviderKind::NK_ProviderKind_Process:
				return "processus";
			default:
				return "";
		}
	}

	/**
	 * @fn NkProviderKindName
	 * @brief Le nom affiché d'un genre de fournisseur (« Ollama », « Claude (API Anthropic) »...).
	 * @param g le genre.
	 * @return le nom, ou « ? » pour un genre inconnu.
	 */
	inline const char *NkProviderKindName(NkProviderKind g) {
		switch (g) {
			case NkProviderKind::NK_ProviderKind_Ollama:
				return "Ollama";
			case NkProviderKind::NK_ProviderKind_OpenAI:
				return "Serveur compatible OpenAI";
			case NkProviderKind::NK_ProviderKind_Anthropic:
				return "Claude (API Anthropic)";
			case NkProviderKind::NK_ProviderKind_Claude_Cli:
				return "Claude (CLI Claude Code)";
			case NkProviderKind::NK_ProviderKind_Process:
				return "Modèle local (processus GGUF)";
			default:
				return "?";
		}
	}

	/**
	 * @fn NkProviderKindHelp
	 * @brief Ce que l'utilisateur doit savoir d'un genre de fournisseur, en une ligne (adresses habituelles, clé,
	 *        geste).
	 * @param g le genre.
	 * @return la ligne d'aide, ou une chaîne vide.
	 */
	inline const char *NkProviderKindHelp(NkProviderKind g) {
		switch (g) {
				// clang-format off
			case NkProviderKind::NK_ProviderKind_Ollama:
				return "Ollama sur ce PC ou un PC du réseau (http://IP:11434) ; « ollama pull qwen2.5:7b » installe un modèle.";
			case NkProviderKind::NK_ProviderKind_OpenAI:
				return "LM Studio (http://127.0.0.1:1234/v1), llama.cpp server (:8080/v1), vLLM (:8000/v1), ou un service en ligne.";
			// clang-format on
			case NkProviderKind::NK_ProviderKind_Anthropic:
				// (27/12/2026, aucune marque tierce dans nos phrases) avant : « ... ; l'invite part chez Anthropic. »
				return "La clé se saisit ici et se range HORS du dépôt ; l'invite part chez ce service en ligne.";
			case NkProviderKind::NK_ProviderKind_Claude_Cli:
				return "Le CLI « claude » déjà connecté (NKCode > Comptes) : aucune clé à saisir.";
			case NkProviderKind::NK_ProviderKind_Process:
				return "L'exécutable (NKDesignLLM.exe) et le modèle (.gguf ou nom Ollama) ; sans serveur.";
			default:
				return "";
		}
	}

	/**
	 * @fn NkProviderKindFromKey
	 * @brief Relit un genre de fournisseur depuis sa clé.
	 * @param c la clé (peut être nulle).
	 * @return le genre ; Ollama si la clé est nulle ou inconnue.
	 */
	inline NkProviderKind NkProviderKindFromKey(const char *c) {
		for (nkentseu::uint8 i = 0; i < static_cast<nkentseu::uint8>(NkProviderKind::NK_ProviderKind_Count); ++i)
			if (c && std::strcmp(c, NkProviderKindKey(static_cast<NkProviderKind>(i))) == 0)
				return static_cast<NkProviderKind>(i);
		return NkProviderKind::NK_ProviderKind_Ollama;
	}

	/**
	 * @fn NkDefaultAddress
	 * @brief L'adresse habituelle d'un genre de fournisseur (Ollama local, LM Studio, API Anthropic).
	 * @param g le genre.
	 * @return l'adresse, ou une chaîne vide quand il n'y en a pas (CLI, processus).
	 */
	inline const char *NkDefaultAddress(NkProviderKind g) {
		switch (g) {
			case NkProviderKind::NK_ProviderKind_Ollama:
				return "http://127.0.0.1:11434";
			case NkProviderKind::NK_ProviderKind_OpenAI:
				return "http://127.0.0.1:1234/v1";
			case NkProviderKind::NK_ProviderKind_Anthropic:
				return "https://api.anthropic.com";
			default:
				return "";
		}
	}

	/**
	 * @enum NkToolMode
	 * @brief Comment parler d'outils à CE modèle.
	 * @ingroup ConverseModule
	 */
	enum class NkToolMode : nkentseu::uint8 {
		NK_ToolMode_Auto = 0, ///< natifs si le fournisseur et le modele les annoncent, texte sinon
		NK_ToolMode_Native,	  ///< le champ `tools` de l'API
		NK_ToolMode_Text	  ///< des blocs <outil> dans le texte (tout modele qui suit une consigne)
	};

	/**
	 * @fn NkToolModeKey
	 * @brief La clé d'un mode d'outils : « natifs », « texte » ou « auto ».
	 * @param m le mode.
	 * @return la clé.
	 */
	inline const char *NkToolModeKey(NkToolMode m) {
		return m == NkToolMode::NK_ToolMode_Native ? "natifs" : (m == NkToolMode::NK_ToolMode_Text ? "texte" : "auto");
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  LES REGLAGES D'UN FOURNISSEUR
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @struct NkProviderSettings
	 * @brief Les réglages d'un fournisseur : identifiant, genre, nom, adresse, modèle et options de génération.
	 * Ils se rangent hors de tout dépôt ; la clé, elle, va au coffre (ou dans cles/<id>.cle).
	 * @ingroup ConverseModule
	 */
	struct NkProviderSettings {
			NkString id; ///< STABLE et sur pour un nom de fichier (« ollama-local ») : la cle s'y range
			NkProviderKind kind = NkProviderKind::NK_ProviderKind_Ollama; ///< le genre de fournisseur (protocole)
			NkString name;	  ///< ce qui s'affiche (« Ollama (autre PC) »)
			NkString address; ///< l'URL du service ; NK_ProviderKind_Process : l'executable
			NkString model;	  ///< vide = le premier que le serveur liste
			/** @brief La température ; < 0 : non envoyée (le modèle garde la sienne). Anthropic la borne à 1. */
			float32 temperature = 0.7f;
			/**
			 * @brief La fenêtre de contexte (Ollama : options.num_ctx ; processus : --contexte). 0 : non envoyée. Les
			 *        serveurs OpenAI la fixent au chargement du modèle et l'ignorent.
			 */
			nkentseu::int32 context = 8192;
			/** @brief Le budget de la RÉPONSE (num_predict, max_tokens). Anthropic l'exige. */
			nkentseu::int32 maxOutput = 4096;
			NkToolMode tools = NkToolMode::NK_ToolMode_Auto; ///< le mode d'outils : natifs, texte ou auto
			NkString account; ///< NK_ProviderKind_Claude_Cli : le compte de NKCode (vide = celui du CLI)
			/**
			 * @brief Ollama : combien de couches du modèle vont sur la carte
			 *        (options.num_gpu). < 0 : non envoyé, le service décide ; 0 : tout au processeur (la carte est
			 *        prise par un rendu). Il ne s'enregistre pas.
			 */
			nkentseu::int32 gpuLayers = -1;
			/**
			 * @brief Anthropic seulement : true si le secret est un jeton de la console (rendu par « ant »), envoyé
			 *        en « Authorization: Bearer » ; false (le défaut) pour une clé d'API, envoyée en « x-api-key ».
			 */
			bool bearerToken = false;
			/**
			 * @brief (30/12/2026) Non vide (« az », « gcloud ») : un grand nuage SANS CLÉ, par son outil officiel déjà
			 *        connecté par l'utilisateur (NkConverseCloudTool.h). Le transport demande à l'outil un jeton court
			 *        à chaque envoi et l'envoie en « Authorization: Bearer » ; la clé passée est ignorée. Il ne
			 *        s'enregistre pas.
			 */
			NkString cloudTool;

			/**
			 * @fn Remote
			 * @brief Dit si l'invite quitte ce PC : l'API Anthropic, le CLI Claude, ou une adresse qui n'est pas
			 *        locale.
			 * Un Ollama sur un autre PC du réseau compte comme distant ; le panneau l'affiche en orange.
			 * @return true si l'invite part ailleurs que sur 127.*, localhost ou [::1].
			 */
			bool Remote() const {
				if (kind == NkProviderKind::NK_ProviderKind_Anthropic ||
					kind == NkProviderKind::NK_ProviderKind_Claude_Cli)
					return true;
				if (kind == NkProviderKind::NK_ProviderKind_Process)
					return false;
				const char *a = address.CStr();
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
	 * @fn NkAIUserFolder
	 * @brief Le dossier des réglages de l'utilisateur, sans tenir compte de NK_IA_DOSSIER : <AppData>/Nkentseu/IA.
	 * Sans dossier d'application, le dossier personnel le remplace.
	 * @return le chemin du dossier.
	 */
	inline NkString NkAIUserFolder() {
		const nkentseu::NkPath base = nkentseu::NkDirectory::GetAppDataDirectory();
		NkString b = base.ToString();
		if (b.Empty())
			b = nkentseu::NkDirectory::GetHomeDirectory().ToString();
		return (nkentseu::NkPath(b.CStr()) / "Nkentseu" / "IA").ToString();
	}

	/**
	 * @fn NkAIFolder
	 * @brief Le dossier des réglages et des clés : NK_IA_DOSSIER s'il est posé, sinon celui de l'utilisateur.
	 * Les bancs y posent un dossier temporaire et n'écrivent rien chez l'utilisateur.
	 * @return le chemin du dossier.
	 */
	inline NkString NkAIFolder() {
		if (const char *d = std::getenv("NK_IA_DOSSIER"))
			if (*d)
				return NkString(d);
		return NkAIUserFolder();
	}

	/**
	 * @fn NkAIIsolateStore
	 * @brief Isole un banc : avec un dossier de réglages qui n'est pas celui de l'utilisateur, le magasin devient
	 *        <dossier>/modeles.
	 * NK_IA_MODELES est alors posé pour tout le processus, et NK_IA_MODELES_PLUS, NK_IA_MODELE et NK_IA_SERVICE sont
	 * vidés. Un NK_IA_MODELES déjà posé est respecté ; les applications, qui lisent le dossier de l'utilisateur, ne
	 * changent pas.
	 * @param settingsFolder le dossier de réglages employé.
	 * @note NK_IA_MAGASIN_MUTATION=sans-isolement retire l'isolement : c'est la contre-épreuve des bancs.
	 * @note Explication longue : Docs/reference/fr/NKConverse/NkProviderSettings.md.
	 */
	inline void NkAIIsolateStore(const NkString &settingsFolder) {
		if (storedetail::Mutation("sans-isolement") || !storedetail::Env("NK_IA_MODELES").Empty())
			return;
		auto Form = [](const NkString &s) {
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
		if (settingsFolder.Empty() || Form(settingsFolder) == Form(NkAIUserFolder()))
			return;
		const NkString m = (nkentseu::NkPath(settingsFolder.CStr()) / "modeles").ToString();
		nkentseu::env::SetEnvVar("NK_IA_MODELES", m.CStr());
		nkentseu::env::SetEnvVar("NK_IA_MODELES_PLUS", "");
		nkentseu::env::SetEnvVar("NK_IA_MODELE", "");
		nkentseu::env::SetEnvVar("NK_IA_SERVICE", "");
	}

	/**
	 * @fn NkAISafeId
	 * @brief Rend un identifiant sûr pour un nom de fichier : minuscules, [a-z0-9-], espace, « _ » et « . »
	 *        deviennent « - ».
	 * @param s l'identifiant d'origine (peut être nul).
	 * @return l'identifiant sûr, ou « fournisseur » s'il ne reste rien.
	 */
	inline NkString NkAISafeId(const char *s) {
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
	 * @fn NkAIKeyPath
	 * @brief Le chemin du fichier de clé d'un fournisseur : <dossier>/cles/<id>.cle.
	 * @param folder le dossier des réglages.
	 * @param id l'identifiant du fournisseur (rendu sûr).
	 * @return le chemin.
	 */
	inline NkString NkAIKeyPath(const NkString &folder, const NkString &id) {
		return (nkentseu::NkPath(folder.CStr()) / "cles" / (NkAISafeId(id.CStr()) + ".cle").CStr()).ToString();
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  (06/12/2026) LE COFFRE DE L'OS, BRANCHE PAR L'APPLICATION
	// ═══════════════════════════════════════════════════════════════════════
	// La cle allait EN CLAIR dans <dossier>/cles/<id>.cle. NKConverse (Kernel) ne connait aucun coffre :
	// l'application pose ici le sien (NKEditorKit/Services/NkAiVault.h : Gestionnaire d'identification Windows,
	// Trousseau, libsecret), puis migre au demarrage (NkAIMigrateKeysToVault). Rien de pose : l'ancien fichier.
	/**
	 * @struct NkAIVault
	 * @brief Le coffre de secrets du système, posé par l'application : trois fonctions lire, écrire, effacer.
	 * NKConverse ne connaît aucun coffre ; sans coffre posé, la clé va dans son fichier.
	 * @ingroup ConverseModule
	 */
	struct NkAIVault {
			/// @brief Lit le secret `name` dans `value` ; vrai en cas de succès. Nul : pas de coffre.
			bool (*read)(const char *name, NkString &value) = nullptr;
			/// @brief Écrit `value` sous le nom `name` ; vrai en cas de succès.
			bool (*write)(const char *name, const NkString &value) = nullptr;
			/// @brief Efface le secret `name` ; vrai en cas de succès.
			bool (*clear)(const char *name) = nullptr;
	};

	/**
	 * @fn NkAIAppVault
	 * @brief Le coffre unique de l'application (vide tant qu'elle n'en a pas posé).
	 * @return une référence vers l'instance unique.
	 */
	inline NkAIVault &NkAIAppVault() {
		static NkAIVault c;
		return c;
	}

	/**
	 * @fn NkAISetVault
	 * @brief Pose le coffre de secrets de l'application, une fois au démarrage.
	 * @param read lit un secret par son nom.
	 * @param write écrit un secret.
	 * @param clear efface un secret.
	 */
	inline void NkAISetVault(bool (*read)(const char *, NkString &), bool (*write)(const char *, const NkString &),
							 bool (*clear)(const char *)) {
		NkAIVault &c = NkAIAppVault();
		c.read = read;
		c.write = write;
		c.clear = clear;
	}

	/**
	 * @fn NkAIIsVariableSet
	 * @brief Dit si une variable d'environnement est posée et non vide.
	 * @param name le nom de la variable.
	 * @return true si elle a une valeur.
	 */
	inline bool NkAIIsVariableSet(const char *name) {
		const char *v = nkentseu::env::GetEnvVar(name);
		return v != nullptr && *v != '\0';
	}

	/**
	 * @fn NkAIActiveVault
	 * @brief Dit si le coffre sert : les trois fonctions sont posées, et le dossier et le coffre sont déplacés
	 *        ensemble ou pas du tout.
	 * Un banc qui ne déplace que NK_IA_DOSSIER ou que NK_COFFRE_ESPACE garde l'ancien fichier : jamais une fausse clé
	 * dans le vrai coffre, jamais une vraie clé dans un coffre de banc.
	 * @return true si les clés passent par le coffre.
	 */
	inline bool NkAIActiveVault() {
		const NkAIVault &c = NkAIAppVault();
		if (!c.read || !c.write || !c.clear)
			return false;
		return NkAIIsVariableSet("NK_IA_DOSSIER") == NkAIIsVariableSet("NK_COFFRE_ESPACE");
	}

	/**
	 * @fn NkAIVaultName
	 * @brief Le nom d'une clé de fournisseur dans le coffre : « ia/NK_IA_CLE_<ID> » (identifiant en majuscules, « - »
	 *        en « _ »).
	 * @param id l'identifiant du fournisseur.
	 * @return le nom dans le coffre.
	 */
	inline NkString NkAIVaultName(const NkString &id) {
		NkString v("ia/NK_IA_CLE_");
		const NkString s = NkAISafeId(id.CStr());
		for (NkString::SizeType i = 0; i < s.Length(); ++i) {
			char c = s[i];
			if (c >= 'a' && c <= 'z')
				c = static_cast<char>(c - 'a' + 'A');
			v.Append(c == '-' ? '_' : c);
		}
		return v;
	}

	/**
	 * @fn NkAIVaultWriteVerified
	 * @brief Écrit une clé au coffre puis la relit.
	 * @param name le nom dans le coffre.
	 * @param key la clé.
	 * @return true seulement si la relecture rend la même clé.
	 */
	inline bool NkAIVaultWriteVerified(const NkString &name, const NkString &key) {
		const NkAIVault &c = NkAIAppVault();
		if (!c.write(name.CStr(), key))
			return false;
		NkString reread;
		return c.read(name.CStr(), reread) && reread == key;
	}

	/**
	 * @fn NkAIReadKey
	 * @brief Trouve la clé d'un fournisseur, et dit d'où elle vient.
	 * Ordre : la variable NK_IA_CLE_<ID>, les variables d'usage du genre (ANTHROPIC_API_KEY...), le coffre du
	 * système, puis le fichier hors du dépôt.
	 * @param folder le dossier des réglages.
	 * @param r les réglages du fournisseur.
	 * @param key vidé, puis reçoit la clé.
	 * @param source s'il n'est pas nul, reçoit l'origine à afficher (« variable ... »,
	 *               « coffre du systeme (...) »...).
	 * @return false si aucune clé n'est trouvée.
	 */
	inline bool NkAIReadKey(const NkString &folder, const NkProviderSettings &r, NkString &key,
							NkString *source = nullptr) {
		key = NkString();
		// 1. Une variable PROPRE a ce fournisseur : NK_IA_CLE_<ID> (tirets -> _).
		{
			NkString v("NK_IA_CLE_");
			const NkString id = NkAISafeId(r.id.CStr());
			for (NkString::SizeType i = 0; i < id.Length(); ++i) {
				char c = id[i];
				if (c >= 'a' && c <= 'z')
					c = static_cast<char>(c - 'a' + 'A');
				v.Append(c == '-' ? '_' : c);
			}
			if (const char *e = std::getenv(v.CStr()))
				if (*e) {
					key = NkString(e);
					if (source)
						*source = NkString("variable ") + v;
					return true;
				}
		}
		// 2. Les variables d'usage du genre (les memes que NKCode et les SDK).
		const char *vars[3] = {nullptr, nullptr, nullptr};
		if (r.kind == NkProviderKind::NK_ProviderKind_Anthropic) {
			vars[0] = "ANTHROPIC_API_KEY";
			vars[1] = "NKCODE_ANTHROPIC_KEY";
		} else if (r.kind == NkProviderKind::NK_ProviderKind_OpenAI) {
			vars[0] = "OPENAI_API_KEY";
		}
		for (int k = 0; k < 3 && vars[k]; ++k)
			if (const char *e = std::getenv(vars[k]))
				if (*e) {
					key = NkString(e);
					if (source)
						*source = NkString("variable ") + vars[k];
					return true;
				}
		// 2 bis. (06/12/2026) Le coffre de l'OS : la cle propre au fournisseur, puis celle du genre
		// (« ia/ANTHROPIC_API_KEY » : la rangee par la fenetre « Se connecter a une IA »).
		if (NkAIActiveVault()) {
			const NkAIVault &k = NkAIAppVault();
			const NkString own = NkAIVaultName(r.id);
			if (k.read(own.CStr(), key) && !key.Empty()) {
				if (source)
					*source = NkString("coffre du systeme (") + own + ")";
				return true;
			}
			for (int j = 0; j < 3 && vars[j]; ++j) {
				const NkString kindName = NkString("ia/") + vars[j];
				if (k.read(kindName.CStr(), key) && !key.Empty()) {
					if (source)
						*source = NkString("coffre du systeme (") + kindName + ")";
					return true;
				}
			}
			key = NkString();
		}
		// 3. Le fichier, hors du depot (l'ancien rangement ; la migration le vide au demarrage).
		const NkString f = NkAIKeyPath(folder, r.id);
		if (nkentseu::NkFile::Exists(f.CStr())) {
			key = nkentseu::NkFile::ReadAllText(f.CStr());
			key.Trim();
			if (!key.Empty()) {
				if (source)
					*source = NkString("fichier hors du depot (") + f + ")";
				return true;
			}
		}
		return false;
	}

	/**
	 * @fn NkAIWriteKey
	 * @brief Range la clé saisie pour un fournisseur ; une clé vide l'efface.
	 * Avec un coffre actif, la clé n'est jamais écrite en clair, et une ancienne copie en clair n'est effacée
	 * qu'après la relecture vérifiée de la nouvelle.
	 * @param folder le dossier des réglages.
	 * @param id l'identifiant du fournisseur.
	 * @param key la clé, ou vide pour l'effacer.
	 * @param why reçoit la raison d'un échec.
	 * @return true si la clé est rangée (ou effacée).
	 */
	inline bool NkAIWriteKey(const NkString &folder, const NkString &id, const NkString &key, NkString &why) {
		const NkString f = NkAIKeyPath(folder, id);
		// (06/12/2026) LE COFFRE, quand l'application l'a branche : la cle n'est JAMAIS ecrite en
		// clair ; une ancienne copie en clair n'est effacee qu'apres la relecture verifiee de la nouvelle.
		if (NkAIActiveVault()) {
			const NkAIVault &k = NkAIAppVault();
			const NkString name = NkAIVaultName(id);
			if (key.Empty()) {
				if (!k.clear(name.CStr())) {
					why = NkString("le coffre du systeme n'a pas efface ") + name;
					return false;
				}
				if (nkentseu::NkFile::Exists(f.CStr()))
					nkentseu::NkFile::Delete(f.CStr());
				return true;
			}
			NkString own = key;
			own.Trim();
			if (!NkAIVaultWriteVerified(name, own)) {
				why = NkString("le coffre du systeme a refuse la cle (") + name + ") : rien n'a ete ecrit en clair";
				return false;
			}
			if (nkentseu::NkFile::Exists(f.CStr()))
				nkentseu::NkFile::Delete(f.CStr());
			return true;
		}
		if (key.Empty()) {
			if (nkentseu::NkFile::Exists(f.CStr()))
				nkentseu::NkFile::Delete(f.CStr());
			return true;
		}
		nkentseu::NkDirectory::CreateRecursive((nkentseu::NkPath(folder.CStr()) / "cles").ToString().CStr());
		NkString own = key;
		own.Trim();
		if (!nkentseu::NkFile::WriteAllText(f.CStr(), own.CStr())) {
			why = NkString("impossible d'ecrire ") + f;
			return false;
		}
		return true;
	}

	/**
	 * @struct NkAIMigrationReport
	 * @brief Le bilan de la migration : des fournisseurs, JAMAIS une clé.
	 * @ingroup ConverseModule
	 */
	struct NkAIMigrationReport {
			bool refused =
				false;		 ///< rien n'a ete tente (coffre absent, banc sans dossier propre) : `message` dit pourquoi
			int32 found = 0; ///< fichiers <id>.cle non vides
			int32 migrated = 0; ///< copiees, relues identiques, PUIS effacees du disque
			int32 kept = 0;		///< laissees en clair, intactes : la copie ou la relecture a echoue
			NkString message;	///< une phrase pour l'utilisateur (vide : rien a dire)
	};

	/**
	 * @fn NkAIMigrateKeysToVault
	 * @brief Au démarrage, après NkAISetVault : copie chaque cles/<id>.cle au coffre, la relit, et n'efface le
	 *        fichier en clair qu'après une relecture identique.
	 * Une relecture fausse ne touche à rien. Un banc sans dossier propre (NK_FENETRE_CACHEE=1 sans NK_IA_DOSSIER) ne
	 * migre rien.
	 * @param folder le dossier des réglages.
	 * @return le bilan : clés trouvées, migrées, gardées, ou le refus et sa raison.
	 */
	inline NkAIMigrationReport NkAIMigrateKeysToVault(const NkString &folder) {
		NkAIMigrationReport b;
		if (!NkAIActiveVault()) {
			b.refused = true;
			b.message =
				NkString("cles d'IA : coffre non branche (ou dossier et coffre de banc incoherents), rien migre");
			return b;
		}
		const char *hiddenWindow = nkentseu::env::GetEnvVar("NK_FENETRE_CACHEE");
		if (hiddenWindow && NkString(hiddenWindow) == "1" && !NkAIIsVariableSet("NK_IA_DOSSIER")) {
			b.refused = true;
			b.message = NkString("cles d'IA : banc sans dossier propre, les vraies cles ne bougent pas");
			return b;
		}
		const NkString resp = (nkentseu::NkPath(folder.CStr()) / "cles").ToString();
		if (!nkentseu::NkDirectory::Exists(resp.CStr()))
			return b;
		// Contre-epreuve du banc : la migration « oublie » d'effacer le clair (le banc doit rougir).
		const char *mut = nkentseu::env::GetEnvVar("NK_IA_MUTATION");
		const bool keepPlain = mut && NkString(mut) == "garder-clair";
		const nkentseu::NkVector<NkString> files = nkentseu::NkDirectory::GetFiles(resp.CStr(), "*.cle");
		NkString failures;
		for (usize i = 0; i < files.Size(); ++i) {
			const NkString &f = files[i];
			NkString key = nkentseu::NkFile::ReadAllText(f.CStr());
			key.Trim();
			if (key.Empty())
				continue;
			++b.found;
			// L'identifiant : le nom du fichier sans « .key » (deja passe par NkAISafeId a l'ecriture).
			NkString fileName = nkentseu::NkPath(f.CStr()).GetFileName();
			if (fileName.EndsWith(".cle"))
				fileName = NkString(fileName.CStr(), fileName.Length() - 4u);
			const NkString name = NkAIVaultName(fileName);
			if (!NkAIVaultWriteVerified(name, key)) {
				++b.kept;
				failures += failures.Empty() ? fileName : NkString(", ") + fileName;
				continue;
			}
			if (!keepPlain)
				nkentseu::NkFile::Delete(f.CStr());
			if (nkentseu::NkFile::Exists(f.CStr()) && !keepPlain) {
				++b.kept; // copiee et relue, mais le disque refuse l'effacement : on le dit
				failures += failures.Empty() ? fileName : NkString(", ") + fileName;
				continue;
			}
			++b.migrated;
		}
		if (b.kept > 0)
			b.message = NkString("cles d'IA : ") + failures +
						" laissee(s) EN CLAIR, intacte(s) : le coffre n'a pas rendu la meme cle a la relecture";
		else if (b.migrated > 0)
			b.message = NkString("cles d'IA : ") + NkString::Format("%d", (int)b.migrated) +
						" cle(s) passee(s) au coffre du systeme, copie en clair effacee";
		return b;
	}

	/**
	 * @fn NkAIMaskKey
	 * @brief La clé masquée pour l'affichage, par exemple « sk-a…9f2c » : jamais la clé entière.
	 * @param key la clé.
	 * @return les 4 premiers et les 4 derniers caractères ; « •••• » pour une clé de 8 caractères ou moins ; vide si
	 *         elle est vide.
	 */
	inline NkString NkAIMaskKey(const NkString &key) {
		if (key.Length() <= 8u)
			return key.Empty() ? NkString() : NkString("••••");
		NkString m(key.CStr(), 4);
		m.Append("…");
		m.Append(key.CStr() + key.Length() - 4u);
		return m;
	}

	/**
	 * @fn NkAIDefaultProviders
	 * @brief Les fournisseurs proposés quand aucun n'est encore déclaré (Ollama sur ce PC, serveur OpenAI local...).
	 * @param out vidé, puis reçoit les fournisseurs.
	 */
	inline void NkAIDefaultProviders(nkentseu::NkVector<NkProviderSettings> &out) {
		out.Clear();
		NkProviderSettings o;
		o.id = NkString("ollama-local");
		o.kind = NkProviderKind::NK_ProviderKind_Ollama;
		o.name = NkString("Ollama (ce PC)");
		o.address = NkString(NkDefaultAddress(o.kind));
		out.PushBack(o);
		NkProviderSettings l;
		l.id = NkString("openai-local");
		l.kind = NkProviderKind::NK_ProviderKind_OpenAI;
		l.name = NkString("Serveur OpenAI local (LM Studio, llama.cpp)");
		l.address = NkString(NkDefaultAddress(l.kind));
		out.PushBack(l);
		NkProviderSettings a;
		a.id = NkString("claude-api");
		a.kind = NkProviderKind::NK_ProviderKind_Anthropic;
		a.name = NkString("Claude (API, clé)");
		a.address = NkString(NkDefaultAddress(a.kind));
		out.PushBack(a);
		NkProviderSettings c;
		c.id = NkString("claude-cli");
		c.kind = NkProviderKind::NK_ProviderKind_Claude_Cli;
		c.name = NkString("Claude (CLI Claude Code)");
		out.PushBack(c);
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  (19/12/2026) LE MAGASIN DE MODELES DANS TOUTES NOS APPLICATIONS
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @fn NkAIServiceAddress
	 * @brief L'adresse de notre service de modèles (protocole d'Ollama), ou vide s'il ne tourne pas.
	 * NK_IA_SERVICE, sinon la ligne « adresse = » de service.txt, dont le pid est vérifié (un fichier sans pid est
	 * cru).
	 * @return l'adresse, toujours sur 127.0.0.1 ; une autre adresse est ignorée.
	 */
	inline NkString NkAIServiceAddress() {
		NkString a = storedetail::Env("NK_IA_SERVICE");
		if (a.Empty()) {
			uint32 pid = 0u;
			if (NkAIReadServiceFile(a, pid) && pid != 0u && !NkAIProcessAlive(pid))
				a = NkString();
		}
		return a.StartsWith("http://127.0.0.1:") ? a : NkString();
	}

	/**
	 * @fn NkAINKIaCommand
	 * @brief La commande NKIa, pour le repli sans service : NK_IA_COMMANDE, sinon NKIa à côté de l'exécutable, sinon
	 *        ../NKIa/NKIa.
	 * @return le chemin de NKIa, ou une chaîne vide s'il est introuvable (l'application garde alors son modèle
	 *         d'avant).
	 */
	inline NkString NkAINKIaCommand() {
		const NkString e = storedetail::Env("NK_IA_COMMANDE");
		if (!e.Empty())
			return nkentseu::NkFile::Exists(e.CStr()) ? e : NkString();
#if defined(_WIN32)
		const char *exeName = "NKIa.exe";
#else
		const char *exeName = "NKIa";
#endif
		const nkentseu::NkPath here = nkentseu::NkPath::GetExecutableDirectory();
		const NkString candidates[2] = {(here / exeName).ToString(), (here.GetParent() / "NKIa" / exeName).ToString()};
		for (int32 k = 0; k < 2; ++k)
			if (nkentseu::NkFile::Exists(candidates[k].CStr()))
				return candidates[k];
		return NkString();
	}

	/**
	 * @fn NkAIDefaultLocalModel
	 * @brief Le modèle local par défaut d'une application qui écrivait une constante : le défaut du magasin, sinon
	 *        avant.
	 * Un choix de l'utilisateur se lit avant cet appel et n'est jamais remplacé.
	 * @param before le modèle que l'application employait jusqu'ici.
	 * @param forOllama true si le nom part chez Ollama : un défaut de notre moteur, qu'Ollama ne connaît pas, rend
	 *                   alors avant ; false : le nom à afficher, quel que soit son moteur.
	 * @return le nom du modèle.
	 */
	inline NkString NkAIDefaultLocalModel(const char *before, bool forOllama = true) {
		nkentseu::NkVector<NkAIModel> ms;
		NkAISearchModels(ms);
		const NkString d = storedetail::Mutation("sans-defaut-local") ? NkString() : NkAIDefaultModel(ms);
		// (25/12/2026) Une demande INTROUVABLE (NkIaRequestedModelMissing, index -1) est rendue telle
		// quelle : le service de l'application la refusera en la nommant, au lieu de la constante d'avant. Avant :
		//   if (d.Empty() || (forOllama && ms[static_cast<usize>(NkAIFindModel(ms, d.CStr()))].engine != "ollama"))
		// indexait -1 pour un nom absent du magasin.
		int32 i = -1;
		if (NkIaRequestedModelMissing(ms, d, i) && i < 0)
			return d;
		if (d.Empty() || (forOllama && ms[static_cast<usize>(i)].engine != "ollama"))
			return NkString(before ? before : "");
		return d;
	}

	/**
	 * @fn NkAIStoreTemplate
	 * @brief Le gabarit de commande pour une application qui lance un processus « invite -> sortie », quand le défaut
	 *        du magasin est de notre moteur.
	 * Forme : « "<NKIa>" --invite "{invite}" --sortie "{sortie}" [--tokens=N] », sans --modele (NKIa lit
	 * NK_IA_MODELE, puis le défaut du magasin).
	 * @param tokens le budget de réponse ; 0 : non écrit.
	 * @param model s'il n'est pas nul, reçoit le défaut du magasin (vide s'il n'y en a pas).
	 * @return le gabarit, ou une chaîne vide (pas de défaut, défaut servi par Ollama, ou NKIa introuvable) :
	 *         l'application garde alors le sien.
	 */
	inline NkString NkAIStoreTemplate(int32 tokens, NkString *model = nullptr) {
		nkentseu::NkVector<NkAIModel> ms;
		NkAISearchModels(ms);
		const NkString d = storedetail::Mutation("sans-defaut-local") ? NkString() : NkAIDefaultModel(ms);
		if (model)
			*model = d;
		// (25/12/2026) Une demande introuvable (index -1) passe par NKIa, qui la refuse en la nommant.
		// Avant : `ms[static_cast<usize>(NkAIFindModel(ms, d.CStr()))].engine == "ollama"`, indexé sans garde.
		int32 i = -1;
		const bool introuvable = NkIaRequestedModelMissing(ms, d, i) && i < 0;
		if (d.Empty() || (!introuvable && ms[static_cast<usize>(i)].engine == "ollama"))
			return NkString();
		const NkString nkia = NkAINKIaCommand();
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
	 * @fn NkAILocalDefault
	 * @brief Le défaut local pour le panneau IA du kit (service localDefault de NkAiConnectionServices).
	 * Protocole « ollama » (servi par Ollama, adresse vide), « service » (notre service tourne, son adresse)
	 * ou « a-lancer » (NKIa trouvé, le port du service à lancer au premier envoi).
	 * @param model reçoit le modèle par défaut.
	 * @param address reçoit l'adresse à joindre (vide pour « ollama »).
	 * @param protocol reçoit « ollama », « service » ou « a-lancer ».
	 * @return false s'il n'y a pas de défaut, ou si c'est notre moteur sans NKIa : l'application garde son modèle.
	 * @note NK_IA_MAGASIN_MUTATION=sans-defaut-local cache le défaut : c'est la contre-épreuve des bancs.
	 */
	inline bool NkAILocalDefault(NkString &model, NkString &address, NkString &protocol) {
		model = NkString();
		address = NkString();
		protocol = NkString();
		NkAIIsolateStore(NkAIFolder()); // un banc (NK_IA_DOSSIER jetable) ne voit jamais le magasin réel
		nkentseu::NkVector<NkAIModel> ms;
		NkAISearchModels(ms);
		const NkString d = storedetail::Mutation("sans-defaut-local") ? NkString() : NkAIDefaultModel(ms);
		if (d.Empty())
			return false;
		// (25/12/2026) Une demande introuvable (index -1) va à NOTRE service, qui la refuse en la
		// nommant (404, NK_AIDiagnosis_No_Model). Avant : `ms[...NkAIFindModel(ms, d.CStr())].engine`, indexé sans garde.
		int32 i = -1;
		const bool missing = NkIaRequestedModelMissing(ms, d, i);
		const bool introuvable = missing && i < 0;
		if (!introuvable && ms[static_cast<usize>(i)].engine == "ollama") {
			model = d;
			protocol = NkString("ollama");
			return true;
		}
		const NkString service = NkAIServiceAddress();
		if (!service.Empty()) {
			model = d;
			address = service;
			protocol = NkString("service");
			return true;
		}
		// (25/12/2026) une demande absente, même sans NKIa, reste « a-lancer » : le lancement échoue
		// en nommant NKIa introuvable, au lieu de rendre faux (le kit reprenait alors son modèle d'avant, en silence).
		if (NkAINKIaCommand().Empty() && !missing)
			return false;
		model = d;
		address = NkString("http://127.0.0.1:11488");
		protocol = NkString("a-lancer");
		return true;
	}

	/**
	 * @fn NkAIApplyStore
	 * @brief Pose le modèle par défaut du magasin dans les fournisseurs lus, sans jamais remplacer un choix de
	 *        l'utilisateur.
	 * Défaut servi par Ollama : il devient le modèle des fournisseurs Ollama locaux qui n'en avaient pas. Défaut de
	 * notre moteur : le fournisseur « nos-modeles » est ajouté ou mis à jour (service, ou NKIa en processus), et ne
	 * devient actif que si l'actif était local ou vide.
	 * @param out les fournisseurs, modifiés sur place.
	 * @param active l'identifiant du fournisseur actif, modifié s'il le faut.
	 * @note NK_IA_MAGASIN_MUTATION=magasin-ignore désactive cette étape : c'est la contre-épreuve des bancs.
	 * @note Explication longue : Docs/reference/fr/NKConverse/NkProviderSettings.md.
	 */
	inline void NkAIApplyStore(nkentseu::NkVector<NkProviderSettings> &out, NkString &active) {
		if (storedetail::Mutation("magasin-ignore"))
			return;
		nkentseu::NkVector<NkAIModel> ms;
		NkAISearchModels(ms);
		const NkString d = NkAIDefaultModel(ms);
		if (d.Empty())
			return;
		// (25/12/2026) LA DEMANDE ABSENTE (NkConverseStore.h, point 4) : « nos-modeles » la porte sous
		// SON nom, et son libellé le dit (« ABSENT ») ; le service (ou NKIa en processus) la refusera en la nommant.
		// Jamais le défaut suivant à sa place. Une demande introuvable (index -1) suit le chemin de notre moteur.
		// Avant : `const NkAIModel &m = ms[static_cast<usize>(NkAIFindModel(ms, d.CStr()))];` (indexé sans garde).
		int32 im = -1;
		const bool missing = NkIaRequestedModelMissing(ms, d, im);
		const NkAIModel *pm = im >= 0 ? &ms[static_cast<usize>(im)] : nullptr;
		if (pm && pm->engine == "ollama") {
			for (usize i = 0; i < out.Size(); ++i)
				if (out[i].kind == NkProviderKind::NK_ProviderKind_Ollama && !out[i].Remote() && out[i].model.Empty() &&
					out[i].id != "nos-modeles")
					out[i].model = d;
			return;
		}
		const NkString service = NkAIServiceAddress();
		usize k = out.Size();
		for (usize i = 0; i < out.Size(); ++i)
			if (out[i].id == "nos-modeles")
				k = i;
		if (k == out.Size()) {
			NkProviderSettings n;
			n.id = NkString("nos-modeles");
			n.kind = NkProviderKind::NK_ProviderKind_Ollama;
			out.PushBack(n);
		}
		NkProviderSettings &n = out[k];
		n.name = NkString("Nos modèles (") + d + ")";
		if (missing) // (25/12/2026) le libellé nomme l'absence avant même la première demande
			n.name = NkString("Nos modèles (") + d + " : ABSENT, " +
					 (pm ? NkString("incomplet") : NkString("introuvable")) + ")";
		n.model = d;
		n.kind = NkProviderKind::NK_ProviderKind_Ollama;
		n.address = service.Empty() ? NkString("http://127.0.0.1:11488") : service;
		if (pm && pm->context > 0)
			n.context = pm->context;
		if (service.Empty()) {
			// (19/12/2026) LE REPLI SANS SERVICE : la commande NKIa lit le magasin elle-même et
			// calcule (contrat NK_ProviderKind_Process, `NKIa --invite F --sortie F --modele=X`). Introuvable (ou
			// contre-épreuve NK_IA_MAGASIN_MUTATION=sans-repli) : comme avant, « nos-modeles » est listé, pas actif.
			const NkString nkia = storedetail::Mutation("sans-repli") ? NkString() : NkAINKIaCommand();
			// (25/12/2026) Une demande absente, sans service ni NKIa : « nos-modeles » devient quand même
			// actif (plus bas) ; sa demande échoue en nommant le service absent, au lieu de partir en silence vers
			// « ollama-local ». Avant : `if (nkia.Empty()) { if (actif == "nos-modeles") actif = ...; return; }`.
			if (nkia.Empty() && !missing) {
				if (active == "nos-modeles")
					active = NkString("ollama-local");
				return;
			}
			if (!nkia.Empty()) {
				n.kind = NkProviderKind::NK_ProviderKind_Process;
				n.address = nkia;
				if (!missing) // (25/12/2026) le libellé « ABSENT » posé plus haut n'est pas recouvert
					n.name = NkString("Nos modèles (") + d + ", sans service)";
			}
		}
		bool activeLocal = active.Empty();
		for (usize i = 0; i < out.Size(); ++i)
			if (out[i].id == active && !out[i].Remote() && out[i].kind != NkProviderKind::NK_ProviderKind_Claude_Cli)
				activeLocal = true;
		if (activeLocal)
			active = NkString("nos-modeles");
	}

	/**
	 * @fn NkAIReadSettings
	 * @brief Lit les fournisseurs dans <dossier>/fournisseurs.txt, puis y pose le défaut du magasin.
	 * Sans fichier : les fournisseurs par défaut. Le format est celui de la maison : une ligne d'en-tête, des lignes
	 * « clé = valeur », une section [fournisseur] par fournisseur.
	 * @param folder le dossier des réglages (un dossier de banc isole aussi le magasin, voir NkAIIsolateStore).
	 * @param out vidé, puis reçoit les fournisseurs.
	 * @param active reçoit l'identifiant du fournisseur actif (vide s'il n'y en a pas).
	 */
	inline void NkAIReadSettings(const NkString &folder, nkentseu::NkVector<NkProviderSettings> &out,
								 NkString &active) {
		out.Clear();
		active = NkString();
		NkAIIsolateStore(folder); // (19/12/2026) un banc ne voit jamais le magasin réel
		const NkString f = (nkentseu::NkPath(folder.CStr()) / "fournisseurs.txt").ToString();
		if (!nkentseu::NkFile::Exists(f.CStr())) {
			NkAIDefaultProviders(out);
			NkAIApplyStore(out, active); // (19/12/2026)
			return;
		}
		const NkString t = nkentseu::NkFile::ReadAllText(f.CStr());
		const char *l = t.CStr();
		NkProviderSettings *cur = nullptr;
		while (*l) {
			const char *end = l;
			while (*end && *end != '\n' && *end != '\r')
				++end;
			NkString line(l, static_cast<NkString::SizeType>(end - l));
			line.Trim();
			if (line == "[fournisseur]") {
				out.PushBack(NkProviderSettings());
				cur = &out[out.Size() - 1];
			} else {
				const NkString::SizeType eg = line.Find(" = ");
				if (eg != NkString::npos) {
					const NkString k = line.SubStr(0, eg);
					const NkString v = line.SubStr(eg + 3);
					if (k == "actif")
						active = v;
					else if (cur) {
						if (k == "id")
							cur->id = v;
						else if (k == "genre")
							cur->kind = NkProviderKindFromKey(v.CStr());
						else if (k == "nom")
							cur->name = v;
						else if (k == "adresse")
							cur->address = v;
						else if (k == "modele")
							cur->model = v;
						else if (k == "temperature")
							cur->temperature = static_cast<float32>(std::atof(v.CStr()));
						else if (k == "contexte")
							cur->context = static_cast<nkentseu::int32>(std::atoi(v.CStr()));
						else if (k == "sortie")
							cur->maxOutput = static_cast<nkentseu::int32>(std::atoi(v.CStr()));
						else if (k == "outils")
							cur->tools = v == "natifs" ? NkToolMode::NK_ToolMode_Native
													   : (v == "texte" ? NkToolMode::NK_ToolMode_Text
																	   : NkToolMode::NK_ToolMode_Auto);
						else if (k == "compte")
							cur->account = v;
					}
				}
			}
			l = end;
			while (*l == '\n' || *l == '\r')
				++l;
		}
		if (out.Empty())
			NkAIDefaultProviders(out);
		NkAIApplyStore(out, active); // (19/12/2026)
	}

	/**
	 * @fn NkAIWriteSettings
	 * @brief Écrit <dossier>/fournisseurs.txt (le dossier est créé s'il manque).
	 * @param folder le dossier des réglages.
	 * @param fs les fournisseurs.
	 * @param active l'identifiant du fournisseur actif.
	 * @return true si le fichier est écrit.
	 * @note Aucune clé n'entre dans ce fichier : elles vont au coffre ou dans cles/<id>.cle (NkAIWriteKey).
	 */
	inline bool NkAIWriteSettings(const NkString &folder, const nkentseu::NkVector<NkProviderSettings> &fs,
								  const NkString &active) {
		nkentseu::NkDirectory::CreateRecursive(folder.CStr());
		NkString t("nkfournisseurs 1\n");
		t.Append("# Les fournisseurs de modeles de Nkentseu (Unkeny, NKCraft, NKCode...).\n");
		t.Append("# AUCUNE CLE ICI : elles sont dans cles/<id>.cle, a cote.\n");
		t.Append("actif = ");
		t.Append(active);
		t.Append("\n");
		for (nkentseu::usize i = 0; i < fs.Size(); ++i) {
			const NkProviderSettings &r = fs[i];
			char b[64];
			t.Append("\n[fournisseur]\nid = ");
			t.Append(NkAISafeId(r.id.CStr()));
			t.Append("\ngenre = ");
			t.Append(NkProviderKindKey(r.kind));
			t.Append("\nnom = ");
			t.Append(r.name);
			t.Append("\nadresse = ");
			t.Append(r.address);
			t.Append("\nmodele = ");
			t.Append(r.model);
			std::snprintf(b, sizeof(b), "\ntemperature = %.2f", static_cast<double>(r.temperature));
			t.Append(b);
			std::snprintf(b, sizeof(b), "\ncontexte = %d\nsortie = %d", static_cast<int>(r.context),
						  static_cast<int>(r.maxOutput));
			t.Append(b);
			t.Append("\noutils = ");
			t.Append(NkToolModeKey(r.tools));
			if (!r.account.Empty()) {
				t.Append("\ncompte = ");
				t.Append(r.account);
			}
			t.Append("\n");
		}
		return nkentseu::NkFile::WriteAllText((nkentseu::NkPath(folder.CStr()) / "fournisseurs.txt").ToString().CStr(),
											  t.CStr());
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  MESSAGES, OUTILS, REPONSES
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @enum NkAIRole
	 * @brief Le rôle d'un message : système, utilisateur, assistant ou résultat d'outil.
	 * @ingroup ConverseModule
	 */
	enum class NkAIRole : nkentseu::uint8 { NK_AIRole_System = 0, NK_AIRole_User, NK_AIRole_Assistant, NK_AIRole_Tool };

	/**
	 * @struct NkToolCall
	 * @brief Un appel d'outil fait par le modèle : son identifiant, le nom de l'outil et ses arguments (un objet JSON
	 *        en texte).
	 * @ingroup ConverseModule
	 */
	struct NkToolCall {
			NkString id; ///< celui du fournisseur (« call_1 », « toolu_... ») ; pose s'il manque
			NkString name; ///< le nom de l'outil appelé
			NkString arguments; ///< un OBJET JSON, en texte (« {} » s'il n'y en a pas)
	};

	/**
	 * @struct NkAIMessage
	 * @brief Un message de la conversation : rôle, texte, appels d'outils (assistant), réponse à un appel (outil) et
	 *        images.
	 * Les images sont des PNG en base64, pour un message utilisateur seulement ; sans image, le corps envoyé est le
	 * même qu'avant.
	 * @ingroup ConverseModule
	 */
	struct NkAIMessage {
			NkAIRole role = NkAIRole::NK_AIRole_User; ///< qui parle : système, utilisateur, assistant ou outil
			NkString text;							  ///< le texte du message
			nkentseu::NkVector<NkToolCall> calls; ///< NK_AIRole_Assistant : les outils qu'il a appeles
			NkString callId;					  ///< NK_AIRole_Tool : l'appel auquel ce resultat repond
			NkString toolName;					  ///< NK_AIRole_Tool : son nom (Ollama le veut, le format texte aussi)
			/**
			 * @brief LES IMAGES du message, des PNG en base64 (NK_AIRole_User
			 *        seulement : OpenAI n'en prend pas dans un résultat d'outil). Vide : le corps envoyé est, octet
			 *        pour octet, celui d'avant.
			 */
			nkentseu::NkVector<NkString> images;
	};

	/**
	 * @struct NkAITool
	 * @brief UN OUTIL que l'hôte propose. `schema` est le schéma JSON de ses
	 * PARAMÈTRES (un objet : {"type":"object","properties":{...}}).
	 * @ingroup ConverseModule
	 */
	struct NkAITool {
			NkString name;		  ///< le nom par lequel le modèle l'appelle
			NkString description; ///< ce que fait l'outil, dit au modèle
			NkString schema;	  ///< le schéma JSON de ses paramètres
			/**
			 * @brief Outil irréversible : l'hôte demande confirmation avant de l'exécuter. La description envoyée au
			 *        modèle le dit.
			 */
			bool irreversible = false;
	};

	/**
	 * @struct NkAIRequest
	 * @brief Une requête de conversation : les messages, les outils offerts et le mode des outils (natifs ou texte).
	 * Outils non natifs : ils sont décrits dans le message système et le champ « tools » n'est pas envoyé.
	 * @ingroup ConverseModule
	 */
	struct NkAIRequest {
			nkentseu::NkVector<NkAIMessage> messages; ///< la conversation, dans l'ordre
			nkentseu::NkVector<NkAITool> tools;		  ///< les outils offerts au modèle
			/**
			 * @brief Vrai : les outils partent dans le champ `tools`. Faux : ils sont décrits dans le message système
			 *        (format texte) et le champ `tools` n'est PAS envoyé.
			 */
			bool nativeTools = true;
	};

	/**
	 * @enum NkAIDiagnosis
	 * @brief LE DIAGNOSTIC : lequel des cas, pas « ça n'a pas marché ».
	 * @ingroup ConverseModule
	 */
	enum class NkAIDiagnosis : nkentseu::uint8 {
		NK_AIDiagnosis_OK = 0,		  ///< le service a répondu
		NK_AIDiagnosis_No_Server,	  ///< personne ne repond a l'adresse
		NK_AIDiagnosis_No_Model,	  ///< le serveur repond, le modele n'y est pas
		NK_AIDiagnosis_No_Key,		  ///< aucune cle pour un fournisseur qui en exige une
		NK_AIDiagnosis_Key_Refused,	  ///< 401 / 403
		NK_AIDiagnosis_No_Transport,  ///< https sans TLS compile ni curl ; CLI absent ; executable absent
		NK_AIDiagnosis_Tools_Refused, ///< le modele ne sait pas les outils natifs (l'hote repasse en texte)
		NK_AIDiagnosis_Timeout,		  ///< NOTRE plafond d'attente, pas une panne du modele
		NK_AIDiagnosis_Cancelled,	  ///< l'utilisateur a arrete
		NK_AIDiagnosis_Unreadable,	  ///< 200, mais rien a lire
		NK_AIDiagnosis_Error		  ///< un autre refus du service, avec son message
	};

	/**
	 * @fn NkAIDiagnosisName
	 * @brief Le nom lisible d'un diagnostic, pour le journal.
	 * @param d le diagnostic.
	 * @return « ok », « serveur absent », « cle refusee »..., ou « erreur ».
	 */
	inline const char *NkAIDiagnosisName(NkAIDiagnosis d) {
		switch (d) {
			case NkAIDiagnosis::NK_AIDiagnosis_OK:
				return "ok";
			case NkAIDiagnosis::NK_AIDiagnosis_No_Server:
				return "serveur absent";
			case NkAIDiagnosis::NK_AIDiagnosis_No_Model:
				return "modele absent";
			case NkAIDiagnosis::NK_AIDiagnosis_No_Key:
				return "cle absente";
			case NkAIDiagnosis::NK_AIDiagnosis_Key_Refused:
				return "cle refusee";
			case NkAIDiagnosis::NK_AIDiagnosis_No_Transport:
				return "transport absent";
			case NkAIDiagnosis::NK_AIDiagnosis_Tools_Refused:
				return "outils refuses";
			case NkAIDiagnosis::NK_AIDiagnosis_Timeout:
				return "delai";
			case NkAIDiagnosis::NK_AIDiagnosis_Cancelled:
				return "annule";
			case NkAIDiagnosis::NK_AIDiagnosis_Unreadable:
				return "illisible";
			default:
				return "erreur";
		}
	}

	/**
	 * @struct NkAIResponse
	 * @brief La réponse d'un fournisseur : texte, appels d'outils natifs, diagnostic, erreur, statut, octets envoyés,
	 *        jetons et raison de fin.
	 * L'erreur commence par le geste qui répare. Les octets envoyés n'incluent jamais la clé (elle est dans un
	 * en-tête).
	 * @ingroup ConverseModule
	 */
	struct NkAIResponse {
			bool ok = false;					  ///< vrai si le fournisseur a répondu sans erreur
			NkString text;						  ///< ce que le modele a ECRIT (blocs <outil> compris en mode texte)
			nkentseu::NkVector<NkToolCall> calls; ///< ses appels NATIFS
			NkAIDiagnosis diag = NkAIDiagnosis::NK_AIDiagnosis_Error; ///< lequel des cas, voir NkAIDiagnosis
			NkString error; ///< le motif, le geste qui repare en tete
			nkentseu::uint32 status = 0u; ///< le code HTTP rendu (0 : aucune réponse)
			NkString sentBody; ///< LES OCTETS envoyes (cle exclue : elle est en en-tete)
			/// @brief Les jetons consommés : entrée (invite) et sortie (réponse), tels que le fournisseur les compte.
			nkentseu::uint64 inputTokens = 0u, outputTokens = 0u;
			NkString finishReason; ///< la raison de fin donnée par le fournisseur (« stop », « length »...)
			bool viaCurl = false;  ///< vrai si la requête est passée par curl
	};

	// ═══════════════════════════════════════════════════════════════════════
	//  LE FORMAT TEXTE DES OUTILS
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @fn NkAITextToolsInstruction
	 * @brief La consigne qui enseigne le format texte des outils (« <outil nom="X">{...}</outil> »), à mettre dans le
	 *        message système.
	 * @param tools les outils offerts (les irréversibles sont signalés).
	 * @param out reçoit la consigne, à la suite de son contenu.
	 */
	inline void NkAITextToolsInstruction(const nkentseu::NkVector<NkAITool> &tools, NkString &out) {
		out.Append("\n## Comment agir\n");
		out.Append("Pour agir sur l'éditeur, écris un ou plusieurs blocs, chacun ainsi :\n");
		out.Append("<outil nom=\"NOM_DE_L_OUTIL\">{\"parametre\": valeur}</outil>\n");
		out.Append("Le contenu est un OBJET JSON (des guillemets droits). L'éditeur exécute chaque bloc et te rend "
				   "son résultat dans le message suivant ; attends-le avant de conclure. N'invente pas d'outil.\n");
		out.Append("\n## Outils\n");
		for (nkentseu::usize i = 0; i < tools.Size(); ++i) {
			out.Append("- ");
			out.Append(tools[i].name);
			if (tools[i].irreversible)
				out.Append(" [IRRÉVERSIBLE : l'utilisateur confirme]");
			out.Append(" : ");
			out.Append(tools[i].description);
			out.Append("\n  parametres : ");
			out.Append(tools[i].schema.Empty() ? NkString("{}") : tools[i].schema);
			out.Append("\n");
		}
	}

	/**
	 * @fn NkAIToolsFromText
	 * @brief Relève les appels d'outils écrits dans un texte : « <outil nom="X">{...}</outil> »
	 *        et « <tool_call>...</tool_call> ».
	 * Un bloc dont le JSON ne se lit pas est rendu quand même, arguments = son texte brut : c'est l'hôte qui le
	 * refuse en le nommant, pour que le modèle ne croie pas avoir agi.
	 * @param t le texte du modèle.
	 * @param out vidé, puis reçoit les appels (identifiants « texte_1 », « texte_2 »...).
	 */
	inline void NkAIToolsFromText(const NkString &t, nkentseu::NkVector<NkToolCall> &out) {
		out.Clear();
		NkString::SizeType p = 0;
		nkentseu::uint32 n = 0u;
		for (;;) {
			const NkString::SizeType a = t.Find("<outil", p);
			const NkString::SizeType b = t.Find("<tool_call>", p);
			if (a == NkString::npos && b == NkString::npos)
				break;
			const bool hermes = a == NkString::npos || (b != NkString::npos && b < a);
			NkToolCall ap;
			char id[32];
			std::snprintf(id, sizeof(id), "texte_%u", static_cast<unsigned>(++n));
			ap.id = NkString(id);
			if (!hermes) {
				const NkString::SizeType closed = t.Find(">", a);
				if (closed == NkString::npos)
					break;
				const NkString header = t.SubStr(a, closed - a);
				const NkString::SizeType q = header.Find("nom=\"");
				if (q != NkString::npos) {
					const NkString::SizeType q2 = header.Find("\"", q + 5);
					if (q2 != NkString::npos)
						ap.name = header.SubStr(q + 5, q2 - q - 5);
				}
				const NkString::SizeType end = t.Find("</outil>", closed);
				NkString body = t.SubStr(closed + 1, (end == NkString::npos ? t.Length() : end) - closed - 1);
				body.Trim();
				ap.arguments = body.Empty() ? NkString("{}") : body;
				p = end == NkString::npos ? t.Length() : end + 8;
			} else {
				const NkString::SizeType end = t.Find("</tool_call>", b);
				NkString body = t.SubStr(b + 11, (end == NkString::npos ? t.Length() : end) - b - 11);
				body.Trim();
				NkJsonDoc d;
				if (d.Read(body)) {
					ap.name = d.TextOf(d.Root(), "name");
					const int32 args = d.Member(d.Root(), "arguments");
					ap.arguments = d.IsString(args) ? d.Text(args) : d.Write(args);
				} else
					ap.arguments = body;
				p = end == NkString::npos ? t.Length() : end + 12;
			}
			if (!ap.name.Empty())
				out.PushBack(ap);
		}
	}

	/**
	 * @fn NkAITextWithoutTools
	 * @brief Le texte à montrer : les blocs d'outils retirés (même un bloc encore en cours d'écriture), les bords
	 *        resserrés.
	 * @param t le texte du modèle.
	 * @return le texte sans les blocs.
	 */
	inline NkString NkAITextWithoutTools(const NkString &t) {
		NkString o;
		NkString::SizeType p = 0;
		for (;;) {
			NkString::SizeType a = t.Find("<outil", p);
			NkString::SizeType b = t.Find("<tool_call>", p);
			const NkString::SizeType start = a == NkString::npos ? b : (b == NkString::npos ? a : (a < b ? a : b));
			if (start == NkString::npos) {
				o.Append(t.CStr() + p);
				break;
			}
			o.Append(t.CStr() + p, start - p);
			const bool hermes = start == b;
			const NkString::SizeType end = t.Find(hermes ? "</tool_call>" : "</outil>", start);
			if (end == NkString::npos)
				break; // un bloc en cours : on ne montre pas sa moitie
			p = end + (hermes ? 12 : 8);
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
	namespace protocols {

		/**
		 * @fn BaseOpenAI
		 * @brief L'adresse de base d'un serveur OpenAI : sans « / » final, et « /v1 » ajouté quand l'adresse n'a pas
		 *        de chemin.
		 * @param address l'adresse saisie.
		 * @return l'adresse de base.
		 */
		inline NkString BaseOpenAI(const NkString &address) {
			NkString a = address;
			while (a.EndsWith("/"))
				a.PopBack();
			// « http://h:1234 » -> « http://h:1234/v1 » : un chemin vide est le cas
			// de l'utilisateur qui a recopie l'adresse affichee par LM Studio.
			const NkString::SizeType s = a.Find("://");
			const NkString::SizeType path = a.Find("/", s == NkString::npos ? 0 : s + 3);
			if (path == NkString::npos)
				a.Append("/v1");
			return a;
		}

		/**
		 * @fn BaseSimple
		 * @brief Une adresse de base sans « / » final, ou une adresse par défaut si elle est vide.
		 * @param address l'adresse saisie.
		 * @param fallback l'adresse employée si la saisie est vide.
		 * @return l'adresse de base.
		 */
		inline NkString BaseSimple(const NkString &address, const char *fallback) {
			NkString a = address.Empty() ? NkString(fallback) : address;
			while (a.EndsWith("/"))
				a.PopBack();
			return a;
		}

		/**
		 * @fn ArgumentsObject
		 * @brief Les arguments d'un appel s'ils forment un objet JSON valide, sinon « {} ».
		 * @param a les arguments, en texte.
		 * @return a, ou « {} ».
		 */
		inline NkString ArgumentsObject(const NkString &a) {
			NkJsonDoc d;
			if (d.Read(a) && d.IsObject(d.Root()))
				return a;
			return NkString("{}");
		}

		/**
		 * @fn OpenAITools
		 * @brief Écrit le champ « tools » au format OpenAI (type function, nom, description, schéma des paramètres).
		 * @param tools les outils offerts.
		 * @param j le corps JSON, complété à la suite (« ,"tools":[...] »).
		 */
		inline void OpenAITools(const nkentseu::NkVector<NkAITool> &tools, NkString &j) {
			j.Append(",\"tools\":[");
			for (nkentseu::usize i = 0; i < tools.Size(); ++i) {
				if (i)
					j.Append(',');
				j.Append("{\"type\":\"function\",\"function\":{\"name\":");
				NkJsonString(tools[i].name, j);
				j.Append(",\"description\":");
				NkJsonString(tools[i].description, j);
				j.Append(",\"parameters\":");
				j.Append(tools[i].schema.Empty() ? NkString("{\"type\":\"object\",\"properties\":{}}")
												 : tools[i].schema);
				j.Append("}}");
			}
			j.Append(']');
		}

		/**
		 * @fn ResultAsText
		 * @brief Le message qui porte un résultat d'outil quand les outils sont en texte :
		 *        « [resultat de l'outil X] » puis le texte.
		 * @param m le message de résultat.
		 * @return le texte du message.
		 */
		inline NkString ResultAsText(const NkAIMessage &m) {
			NkString t("[resultat de l'outil ");
			t.Append(m.toolName);
			t.Append("]\n");
			t.Append(m.text);
			return t;
		}

		/**
		 * @fn OllamaBody
		 * @brief Le corps JSON d'une requête /api/chat d'Ollama.
		 * @param r les réglages du fournisseur (modèle, options).
		 * @param q la requête (messages, outils).
		 * @param stream true pour une réponse en flux.
		 * @return le corps JSON.
		 */
		inline NkString OllamaBody(const NkProviderSettings &r, const NkAIRequest &q, bool stream) {
			NkString j("{\"model\":");
			NkJsonString(r.model, j);
			j.Append(",\"messages\":[");
			bool first = true;
			for (nkentseu::usize i = 0; i < q.messages.Size(); ++i) {
				const NkAIMessage &m = q.messages[i];
				if (!first)
					j.Append(',');
				first = false;
				if (m.role == NkAIRole::NK_AIRole_Tool && !q.nativeTools) {
					j.Append("{\"role\":\"user\",\"content\":");
					NkJsonString(ResultAsText(m), j);
					j.Append('}');
					continue;
				}
				j.Append("{\"role\":\"");
				j.Append(m.role == NkAIRole::NK_AIRole_System	   ? "system"
						 : m.role == NkAIRole::NK_AIRole_Assistant ? "assistant"
						 : m.role == NkAIRole::NK_AIRole_Tool	   ? "tool"
																   : "user");
				j.Append("\",\"content\":");
				NkJsonString(m.text, j);
				if (m.role == NkAIRole::NK_AIRole_Assistant && q.nativeTools && m.calls.Size() > 0) {
					j.Append(",\"tool_calls\":[");
					for (nkentseu::usize k = 0; k < m.calls.Size(); ++k) {
						if (k)
							j.Append(',');
						j.Append("{\"function\":{\"name\":");
						NkJsonString(m.calls[k].name, j);
						j.Append(",\"arguments\":");
						j.Append(ArgumentsObject(m.calls[k].arguments));
						j.Append("}}");
					}
					j.Append(']');
				}
				if (m.images.Size() > 0) { // (16/12/2026) le champ d'Ollama : le base64 nu
					j.Append(",\"images\":[");
					for (nkentseu::usize k = 0; k < m.images.Size(); ++k) {
						if (k)
							j.Append(',');
						NkJsonString(m.images[k], j);
					}
					j.Append(']');
				}
				if (m.role == NkAIRole::NK_AIRole_Tool) {
					j.Append(",\"tool_name\":");
					NkJsonString(m.toolName, j);
				}
				j.Append('}');
			}
			j.Append(']');
			j.Append(stream ? ",\"stream\":true" : ",\"stream\":false");
			char b[160];
			j.Append(",\"options\":{");
			bool v = false;
			if (r.temperature >= 0.f) {
				std::snprintf(b, sizeof(b), "\"temperature\":%.3f", static_cast<double>(r.temperature));
				j.Append(b);
				v = true;
			}
			if (r.context > 0) {
				std::snprintf(b, sizeof(b), "%s\"num_ctx\":%d", v ? "," : "", static_cast<int>(r.context));
				j.Append(b);
				v = true;
			}
			if (r.maxOutput > 0) {
				std::snprintf(b, sizeof(b), "%s\"num_predict\":%d", v ? "," : "", static_cast<int>(r.maxOutput));
				j.Append(b);
				v = true;
			}
			if (r.gpuLayers >= 0) {
				std::snprintf(b, sizeof(b), "%s\"num_gpu\":%d", v ? "," : "", static_cast<int>(r.gpuLayers));
				j.Append(b);
			}
			j.Append('}');
			if (q.nativeTools && q.tools.Size() > 0)
				OpenAITools(q.tools, j); // Ollama prend la forme d'OpenAI
			j.Append('}');
			return j;
		}

		/**
		 * @fn OpenAIBody
		 * @brief Le corps JSON d'une requête /chat/completions d'un serveur compatible OpenAI.
		 * @param r les réglages du fournisseur (modèle, options).
		 * @param q la requête (messages, outils).
		 * @param stream true pour une réponse en flux.
		 * @return le corps JSON.
		 */
		inline NkString OpenAIBody(const NkProviderSettings &r, const NkAIRequest &q, bool stream) {
			NkString j("{\"model\":");
			NkJsonString(r.model, j);
			j.Append(",\"messages\":[");
			for (nkentseu::usize i = 0; i < q.messages.Size(); ++i) {
				const NkAIMessage &m = q.messages[i];
				if (i)
					j.Append(',');
				if (m.role == NkAIRole::NK_AIRole_Tool && !q.nativeTools) {
					j.Append("{\"role\":\"user\",\"content\":");
					NkJsonString(ResultAsText(m), j);
					j.Append('}');
					continue;
				}
				j.Append("{\"role\":\"");
				j.Append(m.role == NkAIRole::NK_AIRole_System	   ? "system"
						 : m.role == NkAIRole::NK_AIRole_Assistant ? "assistant"
						 : m.role == NkAIRole::NK_AIRole_Tool	   ? "tool"
																   : "user");
				j.Append("\",\"content\":");
				if (m.images.Size() > 0) { // (16/12/2026) OpenAI : des morceaux, chaque image en « data: »
					j.Append("[{\"type\":\"text\",\"text\":");
					NkJsonString(m.text, j);
					j.Append('}');
					for (nkentseu::usize k = 0; k < m.images.Size(); ++k) {
						j.Append(",{\"type\":\"image_url\",\"image_url\":{\"url\":\"data:image/png;base64,");
						j.Append(m.images[k]);
						j.Append("\"}}");
					}
					j.Append(']');
				} else
					NkJsonString(m.text, j);
				if (m.role == NkAIRole::NK_AIRole_Assistant && q.nativeTools && m.calls.Size() > 0) {
					j.Append(",\"tool_calls\":[");
					for (nkentseu::usize k = 0; k < m.calls.Size(); ++k) {
						if (k)
							j.Append(',');
						j.Append("{\"id\":");
						NkJsonString(m.calls[k].id, j);
						j.Append(",\"type\":\"function\",\"function\":{\"name\":");
						NkJsonString(m.calls[k].name, j);
						j.Append(",\"arguments\":");
						NkJsonString(ArgumentsObject(m.calls[k].arguments), j); // une CHAINE chez OpenAI
						j.Append("}}");
					}
					j.Append(']');
				}
				if (m.role == NkAIRole::NK_AIRole_Tool) {
					j.Append(",\"tool_call_id\":");
					NkJsonString(m.callId, j);
				}
				j.Append('}');
			}
			j.Append(']');
			j.Append(stream ? ",\"stream\":true" : ",\"stream\":false");
			char b[96];
			if (r.temperature >= 0.f) {
				std::snprintf(b, sizeof(b), ",\"temperature\":%.3f", static_cast<double>(r.temperature));
				j.Append(b);
			}
			if (r.maxOutput > 0) {
				std::snprintf(b, sizeof(b), ",\"max_tokens\":%d", static_cast<int>(r.maxOutput));
				j.Append(b);
			}
			if (q.nativeTools && q.tools.Size() > 0)
				OpenAITools(q.tools, j);
			j.Append('}');
			return j;
		}

		/**
		 * @fn AnthropicBody
		 * @brief Le corps JSON d'une requête /v1/messages de l'API Anthropic.
		 * Le système part à part ; les messages alternent utilisateur et assistant, et des résultats d'outils
		 * consécutifs partent dans un seul message utilisateur. max_tokens vaut maxOutput (4096 s'il n'est pas
		 * positif).
		 * @param r les réglages du fournisseur (modèle, options).
		 * @param q la requête (messages, outils).
		 * @param stream true pour une réponse en flux.
		 * @return le corps JSON.
		 */
		inline NkString AnthropicBody(const NkProviderSettings &r, const NkAIRequest &q, bool stream) {
			NkString j("{\"model\":");
			NkJsonString(r.model, j);
			char b[96];
			std::snprintf(b, sizeof(b), ",\"max_tokens\":%d", static_cast<int>(r.maxOutput > 0 ? r.maxOutput : 4096));
			j.Append(b);
			// LE SYSTEME vit a part chez Anthropic ; les messages alternent
			// utilisateur / assistant, et des resultats d'outils consecutifs
			// partent dans UN SEUL message utilisateur.
			NkString system;
			for (nkentseu::usize i = 0; i < q.messages.Size(); ++i)
				if (q.messages[i].role == NkAIRole::NK_AIRole_System) {
					if (!system.Empty())
						system.Append("\n\n");
					system.Append(q.messages[i].text);
				}
			if (!system.Empty()) {
				j.Append(",\"system\":");
				NkJsonString(system, j);
			}
			j.Append(",\"messages\":[");
			bool first = true;
			for (nkentseu::usize i = 0; i < q.messages.Size(); ++i) {
				const NkAIMessage &m = q.messages[i];
				if (m.role == NkAIRole::NK_AIRole_System)
					continue;
				if (!first)
					j.Append(',');
				first = false;
				if (m.role == NkAIRole::NK_AIRole_Tool) {
					j.Append("{\"role\":\"user\",\"content\":[");
					nkentseu::usize k = i;
					for (; k < q.messages.Size() && q.messages[k].role == NkAIRole::NK_AIRole_Tool; ++k) {
						if (k > i)
							j.Append(',');
						if (q.nativeTools) {
							j.Append("{\"type\":\"tool_result\",\"tool_use_id\":");
							NkJsonString(q.messages[k].callId, j);
							j.Append(",\"content\":");
							NkJsonString(q.messages[k].text, j);
							j.Append('}');
						} else {
							j.Append("{\"type\":\"text\",\"text\":");
							NkJsonString(ResultAsText(q.messages[k]), j);
							j.Append('}');
						}
					}
					j.Append("]}");
					i = k - 1;
					continue;
				}
				if (m.role == NkAIRole::NK_AIRole_Assistant) {
					j.Append("{\"role\":\"assistant\",\"content\":[");
					bool v = false;
					if (!m.text.Empty()) {
						j.Append("{\"type\":\"text\",\"text\":");
						NkJsonString(m.text, j);
						j.Append('}');
						v = true;
					}
					if (q.nativeTools)
						for (nkentseu::usize k = 0; k < m.calls.Size(); ++k) {
							if (v)
								j.Append(',');
							v = true;
							j.Append("{\"type\":\"tool_use\",\"id\":");
							NkJsonString(m.calls[k].id, j);
							j.Append(",\"name\":");
							NkJsonString(m.calls[k].name, j);
							j.Append(",\"input\":");
							j.Append(ArgumentsObject(m.calls[k].arguments));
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
						// clang-format off
						j.Append("{\"type\":\"image\",\"source\":{\"type\":\"base64\",\"media_type\":\"image/png\",\"data\":\"");
						// clang-format on
						j.Append(m.images[k]);
						j.Append("\"}},");
					}
					j.Append("{\"type\":\"text\",\"text\":");
					NkJsonString(m.text, j);
					j.Append("}]");
				} else
					NkJsonString(m.text, j);
				j.Append('}');
			}
			j.Append(']');
			j.Append(stream ? ",\"stream\":true" : ",\"stream\":false");
			if (r.temperature >= 0.f) {
				std::snprintf(b, sizeof(b), ",\"temperature\":%.3f",
							  static_cast<double>(r.temperature > 1.f ? 1.f : r.temperature));
				j.Append(b);
			}
			if (q.nativeTools && q.tools.Size() > 0) {
				j.Append(",\"tools\":[");
				for (nkentseu::usize i = 0; i < q.tools.Size(); ++i) {
					if (i)
						j.Append(',');
					j.Append("{\"name\":");
					NkJsonString(q.tools[i].name, j);
					j.Append(",\"description\":");
					NkJsonString(q.tools[i].description, j);
					j.Append(",\"input_schema\":");
					j.Append(q.tools[i].schema.Empty() ? NkString("{\"type\":\"object\",\"properties\":{}}")
													   : q.tools[i].schema);
					j.Append('}');
				}
				j.Append(']');
			}
			j.Append('}');
			return j;
		}

		/**
		 * @struct Decoder
		 * @brief LE LECTEUR DE FLUX : des octets entrent, du texte et des appels
		 * sortent. Une ligne à la fois (NDJSON d'Ollama, SSE d'OpenAI et
		 * d'Anthropic) ; une ligne coupée entre deux paquets attend la suite.
		 */
		struct NkProtocolDecoder {
				NkProviderKind kind = NkProviderKind::NK_ProviderKind_Ollama; ///< le protocole lu (NDJSON ou SSE)
				NkString remaining; ///< la ligne commencée, qui attend la suite dans le paquet suivant
				NkString text;		///< le texte lu jusqu'ici
				nkentseu::NkVector<NkToolCall> calls; ///< les appels d'outils lus jusqu'ici
				nkentseu::NkVector<nkentseu::int32> indices; ///< OpenAI/Anthropic : l'indice de chaque appel
				NkString error;		   ///< l'erreur annoncée par le flux, vide sinon
				NkString finishReason; ///< la raison de fin annoncée par le flux
				/// @brief Les jetons d'entrée et de sortie annoncés par le flux.
				nkentseu::uint64 inputTokens = 0u, outputTokens = 0u;
				bool finished = false;	///< vrai quand le flux a annoncé sa fin
				nkentseu::uint32 lines = 0u; ///< le nombre de lignes non vides lues
				/** @brief Appelé à chaque morceau de TEXTE lisible (ce que le flux montre). */
				nkentseu::NkFunction<void(const NkString &)> onText;

				/**
				 * @fn Push
				 * @brief Reçoit un morceau de réponse et décode chaque ligne complète ; la fin incomplète attend le
				 *        morceau suivant.
				 * @param d le début du morceau.
				 * @param n sa longueur en octets.
				 */
				void Push(const char *d, nkentseu::uint32 n) {
					remaining.Append(d, static_cast<NkString::SizeType>(n));
					for (;;) {
						const NkString::SizeType nl = remaining.Find('\n');
						if (nl == NkString::npos)
							break;
						NkString l = remaining.SubStr(0, nl);
						remaining = remaining.SubStr(nl + 1);
						Line(l);
					}
				}

				/**
				 * @fn Terminate
				 * @brief Décode la dernière ligne restée sans saut de ligne, à la fin de la réponse.
				 */
				void Terminate() {
					if (!remaining.Empty()) {
						NkString l = remaining;
						remaining = NkString();
						Line(l);
					}
				}

				/**
				 * @fn CallForIndex
				 * @brief Le rang de l'appel d'outil qui porte un indice du flux (OpenAI, Anthropic), créé s'il
				 *        n'existe pas.
				 * @param idx l'indice donné par le fournisseur.
				 * @return le rang de l'appel dans appels.
				 */
				nkentseu::int32 CallForIndex(nkentseu::int32 idx) {
					for (nkentseu::usize k = 0; k < indices.Size(); ++k)
						if (indices[k] == idx)
							return static_cast<nkentseu::int32>(k);
					calls.PushBack(NkToolCall());
					indices.PushBack(idx);
					return static_cast<nkentseu::int32>(calls.Size()) - 1;
				}

				/**
				 * @fn AddText
				 * @brief Ajoute un morceau de texte lisible à la réponse et le passe à onText s'il est posé.
				 * @param t le morceau (rien ne se passe s'il est vide).
				 */
				void AddText(const NkString &t) {
					if (t.Empty())
						return;
					text.Append(t);
					if (onText != nullptr)
						onText(t);
				}

				/**
				 * @fn Line
				 * @brief Décode une ligne de réponse selon le genre du fournisseur (NDJSON d'Ollama, événements SSE
				 *        d'OpenAI et d'Anthropic).
				 * @param l la ligne (rognée ; une ligne vide est ignorée).
				 */
				void Line(NkString l) {
					l.Trim();
					if (l.Empty())
						return;
					++lines;
					if (kind == NkProviderKind::NK_ProviderKind_Ollama) {
						NkJsonDoc d;
						if (!d.Read(l))
							return;
						const int32 r = d.Root();
						const int32 e = d.Member(r, "error");
						if (e >= 0) {
							error = d.Text(e);
							return;
						}
						AddText(d.TextOf(r, "message.content"));
						const int32 tc = d.Path(r, "message.tool_calls");
						for (uint32 k = 0; k < d.Size(tc); ++k) {
							const int32 c = d.Element(tc, k);
							NkToolCall a;
							a.name = d.TextOf(c, "function.name");
							const int32 args = d.Path(c, "function.arguments");
							a.arguments = d.IsString(args) ? d.Text(args) : d.Write(args);
							char id[32];
							std::snprintf(id, sizeof(id), "appel_%u", static_cast<unsigned>(calls.Size() + 1u));
							a.id = NkString(id);
							if (!a.name.Empty())
								calls.PushBack(a);
						}
						if (d.Boolean(d.Member(r, "done"))) {
							finished = true;
							finishReason = d.TextOf(r, "done_reason");
							inputTokens = static_cast<nkentseu::uint64>(d.Number(d.Member(r, "prompt_eval_count")));
							outputTokens = static_cast<nkentseu::uint64>(d.Number(d.Member(r, "eval_count")));
						}
						return;
					}
					// SSE : seules les lignes « data: » portent quelque chose.
					if (!l.StartsWith("data:"))
						return;
					NkString p = l.SubStr(5);
					p.Trim();
					if (p == "[DONE]") {
						finished = true;
						return;
					}
					NkJsonDoc d;
					if (!d.Read(p))
						return;
					const int32 r = d.Root();
					if (kind == NkProviderKind::NK_ProviderKind_OpenAI) {
						const int32 e = d.Member(r, "error");
						if (e >= 0) {
							error = d.IsObject(e) ? d.TextOf(e, "message") : d.Text(e);
							return;
						}
						const int32 ch = d.Path(r, "choices.0");
						AddText(d.TextOf(ch, "delta.content"));
						if (d.Member(ch, "message") >= 0)
							AddText(d.TextOf(ch, "message.content")); // un serveur qui ne fait pas de delta
						const int32 tc = d.Path(ch, "delta.tool_calls");
						for (uint32 k = 0; k < d.Size(tc); ++k) {
							const int32 c = d.Element(tc, k);
							const int32 idxN = d.Member(c, "index");
							const nkentseu::int32 idx = idxN >= 0 ? static_cast<nkentseu::int32>(d.Number(idxN))
																  : static_cast<nkentseu::int32>(k);
							NkToolCall &a = calls[static_cast<nkentseu::usize>(CallForIndex(idx))];
							const NkString id = d.TextOf(c, "id");
							if (!id.Empty())
								a.id = id;
							a.name.Append(d.TextOf(c, "function.name"));
							a.arguments.Append(d.TextOf(c, "function.arguments"));
						}
						const NkString fr = d.TextOf(ch, "finish_reason");
						if (!fr.Empty())
							finishReason = fr;
						const int32 u = d.Member(r, "usage");
						if (u >= 0) {
							inputTokens = static_cast<nkentseu::uint64>(d.Number(d.Member(u, "prompt_tokens")));
							outputTokens = static_cast<nkentseu::uint64>(d.Number(d.Member(u, "completion_tokens")));
						}
						return;
					}
					// ANTHROPIC
					const NkString type = d.TextOf(r, "type");
					if (type == "error") {
						error = d.TextOf(r, "error.message");
						return;
					}
					if (type == "message_start") {
						inputTokens = static_cast<nkentseu::uint64>(d.Number(d.Path(r, "message.usage.input_tokens")));
						return;
					}
					if (type == "content_block_start") {
						const int32 cb = d.Member(r, "content_block");
						if (d.TextOf(cb, "type") == "tool_use") {
							NkToolCall &a = calls[static_cast<nkentseu::usize>(
								CallForIndex(static_cast<nkentseu::int32>(d.Number(d.Member(r, "index")))))];
							a.id = d.TextOf(cb, "id");
							a.name = d.TextOf(cb, "name");
						} else
							AddText(d.TextOf(cb, "text"));
						return;
					}
					if (type == "content_block_delta") {
						const int32 dl = d.Member(r, "delta");
						const NkString dt = d.TextOf(dl, "type");
						if (dt == "text_delta")
							AddText(d.TextOf(dl, "text"));
						else if (dt == "input_json_delta") {
							NkToolCall &a = calls[static_cast<nkentseu::usize>(
								CallForIndex(static_cast<nkentseu::int32>(d.Number(d.Member(r, "index")))))];
							a.arguments.Append(d.TextOf(dl, "partial_json"));
						}
						return;
					}
					if (type == "message_delta") {
						const NkString sr = d.TextOf(r, "delta.stop_reason");
						if (!sr.Empty())
							finishReason = sr;
						outputTokens = static_cast<nkentseu::uint64>(d.Number(d.Path(r, "usage.output_tokens")));
						return;
					}
					if (type == "message_stop")
						finished = true;
				}

				/**
				 * @fn Finalize
				 * @brief Après la fin : des arguments vides deviennent « {} », un appel
				 * sans nom est retiré (un fragment, pas un appel).
				 */
				void Finalize() {
					Terminate();
					for (nkentseu::usize k = calls.Size(); k > 0; --k) {
						NkToolCall &a = calls[k - 1];
						a.arguments.Trim();
						if (a.arguments.Empty())
							a.arguments = NkString("{}");
						if (a.id.Empty()) {
							char id[32];
							std::snprintf(id, sizeof(id), "appel_%u", static_cast<unsigned>(k));
							a.id = NkString(id);
						}
						if (a.name.Empty())
							calls.Erase(calls.Begin() + (k - 1));
					}
				}
		};

		/**
		 * @fn RefusalMessage
		 * @brief Le message d'erreur d'un corps de refus, quel que soit le fournisseur.
		 * @param body le corps de la réponse.
		 * @return error (texte), error.message ou message ; à défaut le JSON entier, ou les 240 premiers caractères
		 *         d'un corps illisible.
		 */
		inline NkString RefusalMessage(const NkString &body) {
			NkJsonDoc d;
			if (!d.Read(body))
				return body.Length() > 240u ? body.SubStr(0, 240) : body;
			const int32 r = d.Root();
			const int32 e = d.Member(r, "error");
			if (d.IsString(e))
				return d.Text(e);
			if (d.IsObject(e))
				return d.TextOf(e, "message");
			const NkString m = d.TextOf(r, "message");
			return m.Empty() ? d.Write(r) : m;
		}

	} // namespace protocols

	// ═══════════════════════════════════════════════════════════════════════
	//  LE DIAGNOSTIC D'UNE REPONSE HTTP
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @fn NkAIDiagnose
	 * @brief Traduit le résultat HTTP d'un fournisseur en diagnostic, avec un motif qui commence par le geste qui
	 *        répare.
	 * @param r les réglages du fournisseur.
	 * @param h le résultat HTTP.
	 * @param pattern reçoit la phrase à afficher.
	 * @return le diagnostic (annulé, délai, serveur absent, clé refusée, modèle absent...).
	 */
	inline NkAIDiagnosis NkAIDiagnose(const NkProviderSettings &r, const NkAIHttpResult &h, NkString &pattern) {
		if (h.cancelled) {
			pattern = NkString("Arrêté : la réponse a été interrompue à votre demande.");
			return NkAIDiagnosis::NK_AIDiagnosis_Cancelled;
		}
		if (h.status == 0u) {
			const NkString &e = h.error;
			if (e.Find("timeout") != NkString::npos || e.Find("Timeout") != NkString::npos ||
				e.Find("timed out") != NkString::npos) {
				pattern = NkString("Réessayez : pas de réponse dans le délai. C'est NOTRE plafond d'attente, pas une "
								   "panne du modèle (le premier appel le charge depuis le disque).");
				return NkAIDiagnosis::NK_AIDiagnosis_Timeout;
			}
			if (e.Find("ne s'est pas lance") != NkString::npos) {
				pattern =
					NkString("Construisez avec NK_ENABLE_TLS=1, ou installez curl : ce dépôt n'a pas HTTPS et curl "
							 "est introuvable (") +
					e + ")";
				return NkAIDiagnosis::NK_AIDiagnosis_No_Transport;
			}
			if (r.kind == NkProviderKind::NK_ProviderKind_Ollama)
				pattern =
					NkString("Lancez Ollama (« ollama serve », ou l'application) ou corrigez l'adresse : personne "
							 "ne répond à ") +
					r.address;
			else if (r.kind == NkProviderKind::NK_ProviderKind_OpenAI)
				pattern =
					NkString("Lancez le serveur (LM Studio : Developer > Start Server ; llama.cpp : llama-server) "
							 "ou corrigez l'adresse : personne ne répond à ") +
					r.address;
			else
				pattern = NkString("Vérifiez la connexion internet ou l'adresse : personne ne répond à ") + r.address;
			if (!e.Empty()) {
				pattern.Append(" (");
				pattern.Append(e);
				pattern.Append(")");
			}
			return NkAIDiagnosis::NK_AIDiagnosis_No_Server;
		}
		if (h.status == 401u || h.status == 403u) {
			char b[96];
			std::snprintf(b, sizeof(b), "Vérifiez la clé dans Réglages : le service la refuse (%u : ",
						  static_cast<unsigned>(h.status));
			pattern = NkString(b) + protocols::RefusalMessage(h.body) + ")";
			return NkAIDiagnosis::NK_AIDiagnosis_Key_Refused;
		}
		const NkString msg = protocols::RefusalMessage(h.body);
		if (h.status == 400u && (msg.Find("does not support tools") != NkString::npos ||
								 msg.Find("tools is not supported") != NkString::npos ||
								 (msg.Find("tool") != NkString::npos && msg.Find("support") != NkString::npos))) {
			pattern = NkString("Le modèle ne sait pas les outils natifs : les outils passent en texte (") + msg + ")";
			return NkAIDiagnosis::NK_AIDiagnosis_Tools_Refused;
		}
		if (h.status == 404u && (msg.Find("model") != NkString::npos || msg.Find("modele") != NkString::npos)) {
			// (25/12/2026) NOTRE service (« nos-modeles ») : « ollama pull » serait un faux conseil (Ollama
			// refuse les adaptateurs d'Ilyana, constaté le 25/12) ; on nomme le magasin et NKIa.
			if (r.id == "nos-modeles")
				pattern = NkString("« ") + r.model +
						  " » est absent du magasin de nos modèles (NKIa liste ; un adaptateur se " +
						  "déclare par NKIa declarer) -- le service répond, mais ce modèle n'y est pas (" + msg + ")";
			else if (r.kind == NkProviderKind::NK_ProviderKind_Ollama)
				pattern = NkString("Installez le modèle : « ollama pull ") + r.model +
						  " » -- le serveur répond, mais ce modèle n'y est pas (" + msg + ")";
			else
				pattern = NkString("Choisissez un modèle de la liste (Réglages > Actualiser) : « ") + r.model +
						  " » est inconnu du serveur (" + msg + ")";
			return NkAIDiagnosis::NK_AIDiagnosis_No_Model;
		}
		char b[64];
		std::snprintf(b, sizeof(b), "Le service refuse (%u) : ", static_cast<unsigned>(h.status));
		pattern = NkString(b) + msg;
		return NkAIDiagnosis::NK_AIDiagnosis_Error;
	}

	namespace protocols {
		/**
		 * @fn KeyHeaders
		 * @brief Ajoute les en-têtes d'authentification d'un fournisseur.
		 * Anthropic : « x-api-key », ou « Authorization: Bearer » pour un jeton de la console, plus
		 * « anthropic-version » ; les autres : « Authorization: Bearer » si une clé est donnée.
		 * @param r les réglages du fournisseur.
		 * @param key la clé ou le jeton.
		 * @param rq la requête qui reçoit les en-têtes.
		 */
		inline void KeyHeaders(const NkProviderSettings &r, const NkString &key, NkAIHttpRequest &rq) {
			if (r.kind == NkProviderKind::NK_ProviderKind_Anthropic) {
				NkAIHeader k;
				// (22/12/2026) un jeton de la console (« ant ») part en Bearer ; une clé d'API, en x-api-key. Avant :
				// k.key = NkString("x-api-key");
				// k.value = cle;
				k.key = NkString(r.bearerToken ? "Authorization" : "x-api-key");
				k.value = r.bearerToken ? NkString("Bearer ") + key : key;
				rq.headers.PushBack(k);
				NkAIHeader v;
				v.key = NkString("anthropic-version");
				v.value = NkString("2023-06-01");
				rq.headers.PushBack(v);
			} else if (!key.Empty()) {
				NkAIHeader k;
				k.key = NkString("Authorization");
				k.value = NkString("Bearer ") + key;
				rq.headers.PushBack(k);
			}
		}
		/**
		 * @fn CloudToken
		 * @brief (30/12/2026) Un nuage sans clé (r.cloudTool) : le jeton court de son outil officiel, et les réglages
		 *        qui l'envoient en « Authorization: Bearer » (sans outil : le transport ne redemande rien).
		 * @details CONTRE-ÉPREUVE (NK_BANC_NUAGE_MUTATION=jeton-non-demande) : l'outil n'est pas interrogé, la clé
		 *          passée (vide) part telle quelle : le faux service du banc doit refuser.
		 * @param r les réglages, dont `cloudTool` n'est pas vide.
		 * @param sent reçoit les réglages à employer : sans outil, en Bearer.
		 * @param token reçoit le jeton ; l'appelant l'efface dès qu'il a servi.
		 * @param why en cas d'échec, la raison (la commande de connexion à taper, ou l'outil à installer).
		 * @return true si un jeton est là.
		 */
		inline bool CloudToken(const NkProviderSettings &r, NkProviderSettings &sent, NkString &token, NkString &why) {
			sent = r;
			sent.cloudTool.Clear();
			sent.bearerToken = true;
			const char *m = env::GetEnvVar("NK_BANC_NUAGE_MUTATION");
			if (m != nullptr && NkString(m) == "jeton-non-demande") {
				token.Clear();
				return true;
			}
			return NkCloudToolToken(r.cloudTool, token, why) == 0u;
		}
	} // namespace protocols

	// ═══════════════════════════════════════════════════════════════════════
	//  LISTER LES MODELES
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @fn NkAIListModels
	 * @brief Liste les modèles que le serveur du fournisseur dit avoir.
	 * @param r les réglages du fournisseur.
	 * @param key la clé, si le fournisseur en demande une.
	 * @param out vidé, puis reçoit les modèles.
	 * @param pattern vidé, puis reçoit la phrase qui explique le diagnostic.
	 * @return le diagnostic (NK_AIDiagnosis_OK si la liste a été lue).
	 */
	inline NkAIDiagnosis NkAIListModels(const NkProviderSettings &r, const NkString &key,
										nkentseu::NkVector<NkConverseModelInfo> &out, NkString &pattern) {
		out.Clear();
		pattern = NkString();
		// (30/12/2026) un nuage sans clé : le jeton court de son outil officiel, puis la liste comme avec une clé
		if (!r.cloudTool.Empty()) {
			NkProviderSettings sent;
			NkString token;
			if (!protocols::CloudToken(r, sent, token, pattern))
				return NkAIDiagnosis::NK_AIDiagnosis_No_Key;
			const NkAIDiagnosis d = NkAIListModels(sent, token, out, pattern);
			antdetail::Clear(token);
			return d;
		}
		switch (r.kind) {
			case NkProviderKind::NK_ProviderKind_Ollama: {
				const NkString base = protocols::BaseSimple(r.address, NkDefaultAddress(r.kind));
				// D'abord la question courte : NkConverseOllamaModels nomme mal un
				// serveur absent (« Lancez ollama serve » pour une adresse fausse).
				NkAIHttpRequest rq;
				rq.post = false;
				rq.url = base + "/api/tags";
				rq.timeoutMs = 4000u;
				NkAIHttpResult h;
				NkAIHttp(rq, h);
				if (h.status != 200u)
					return NkAIDiagnose(r, h, pattern);
				NkString m2;
				if (!NkConverseOllamaModels(base.CStr(), out, m2)) {
					pattern = m2.Empty()
								  ? NkString("Aucun modèle installé : « ollama pull qwen2.5:7b » en installe un.")
								  : m2;
					return NkAIDiagnosis::NK_AIDiagnosis_No_Model;
				}
				return NkAIDiagnosis::NK_AIDiagnosis_OK;
			}
			case NkProviderKind::NK_ProviderKind_OpenAI:
			case NkProviderKind::NK_ProviderKind_Anthropic: {
				if (r.kind == NkProviderKind::NK_ProviderKind_Anthropic && key.Empty()) {
					pattern = NkString("Saisissez la clé dans Réglages (ou la variable ANTHROPIC_API_KEY) : aucune clé "
									   "pour ce fournisseur.");
					return NkAIDiagnosis::NK_AIDiagnosis_No_Key;
				}
				NkAIHttpRequest rq;
				rq.post = false;
				rq.url = (r.kind == NkProviderKind::NK_ProviderKind_OpenAI
							  ? protocols::BaseOpenAI(r.address)
							  : protocols::BaseSimple(r.address, NkDefaultAddress(r.kind)) + "/v1") +
						 "/models";
				rq.timeoutMs = 8000u;
				protocols::KeyHeaders(r, key, rq);
				NkAIHttpResult h;
				NkAIHttp(rq, h);
				if (h.status != 200u)
					return NkAIDiagnose(r, h, pattern);
				NkJsonDoc d;
				if (!d.Read(h.body)) {
					pattern = NkString("Le serveur a répondu, mais pas une liste de modèles lisible.");
					return NkAIDiagnosis::NK_AIDiagnosis_Unreadable;
				}
				const int32 data = d.Member(d.Root(), "data");
				for (uint32 k = 0; k < d.Size(data); ++k) {
					NkConverseModelInfo m;
					m.name = d.TextOf(d.Element(data, k), "id");
					m.family = d.TextOf(d.Element(data, k), "display_name");
					m.tools = true; // ces API annoncent les outils pour tous leurs modeles de conversation
					if (!m.name.Empty())
						out.PushBack(m);
				}
				if (out.Empty()) {
					pattern = NkString("Chargez un modèle dans le serveur : il n'en liste aucun.");
					return NkAIDiagnosis::NK_AIDiagnosis_No_Model;
				}
				return NkAIDiagnosis::NK_AIDiagnosis_OK;
			}
			case NkProviderKind::NK_ProviderKind_Claude_Cli: {
				if (!NkConverseClaudeModels(out, pattern))
					return NkAIDiagnosis::NK_AIDiagnosis_No_Transport;
				return NkAIDiagnosis::NK_AIDiagnosis_OK;
			}
			case NkProviderKind::NK_ProviderKind_Process: {
				// Un modele local se DESIGNE (chemin .gguf ou nom Ollama) : on ne
				// fouille pas le disque de l'utilisateur pour en deviner.
				if (!r.model.Empty()) {
					NkConverseModelInfo m;
					m.name = r.model;
					out.PushBack(m);
				}
				pattern = NkString("Saisissez le modèle : le chemin d'un .gguf, ou un nom Ollama installé.");
				return out.Empty() ? NkAIDiagnosis::NK_AIDiagnosis_No_Model : NkAIDiagnosis::NK_AIDiagnosis_OK;
			}
			default:
				break;
		}
		pattern = NkString("genre de fournisseur inconnu");
		return NkAIDiagnosis::NK_AIDiagnosis_Error;
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  TESTER LA CONNEXION
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @fn NkAITestConnection
	 * @brief Le bouton « Tester la connexion » : vérifie l'adresse, la clé et le modèle sans rien générer (rien n'est
	 *        facturé).
	 * @param r les réglages du fournisseur.
	 * @param key la clé, si le fournisseur en demande une.
	 * @param message reçoit la phrase à afficher.
	 * @param models s'il n'est pas nul, reçoit les modèles listés.
	 * @return le diagnostic (NK_AIDiagnosis_OK si la connexion est bonne).
	 */
	inline NkAIDiagnosis NkAITestConnection(const NkProviderSettings &r, const NkString &key, NkString &message,
											nkentseu::NkVector<NkConverseModelInfo> *models = nullptr) {
		nkentseu::NkVector<NkConverseModelInfo> list;
		if (r.kind == NkProviderKind::NK_ProviderKind_Process) {
			if (r.address.Empty() || !nkentseu::NkFile::Exists(r.address.CStr())) {
				message = NkString("Indiquez l'exécutable du modèle local (NKDesignLLM.exe) : « ") + r.address +
						  " » n'existe pas.";
				return NkAIDiagnosis::NK_AIDiagnosis_No_Transport;
			}
		}
		const NkAIDiagnosis d = NkAIListModels(r, key, list, message);
		if (models)
			*models = list;
		if (d != NkAIDiagnosis::NK_AIDiagnosis_OK)
			return d;
		if (!r.model.Empty() && r.kind != NkProviderKind::NK_ProviderKind_Process) {
			bool found = false;
			for (nkentseu::usize i = 0; i < list.Size(); ++i)
				found = found || list[i].name == r.model ||
						(r.kind == NkProviderKind::NK_ProviderKind_Ollama && list[i].name == r.model + ":latest");
			if (!found) {
				NkString installed;
				for (nkentseu::usize i = 0; i < list.Size() && i < 6u; ++i) {
					if (i)
						installed.Append(", ");
					installed.Append(list[i].name);
				}
				if (r.kind == NkProviderKind::NK_ProviderKind_Ollama)
					message = NkString("Installez le modèle : « ollama pull ") + r.model +
							  " » -- le serveur répond, mais il ne l'a pas (installés : " + installed + ")";
				else
					message = NkString("Choisissez un modèle de la liste : « ") + r.model +
							  " » est inconnu du serveur (il propose : " + installed + ")";
				return NkAIDiagnosis::NK_AIDiagnosis_No_Model;
			}
		}
		char b[160];
		std::snprintf(b, sizeof(b), "Connecté : %u modèle(s) disponible(s)", static_cast<unsigned>(list.Size()));
		message = NkString(b);
		if (!r.model.Empty()) {
			message.Append(", « ");
			message.Append(r.model);
			message.Append(" » prêt");
		}
		message.Append(r.Remote() ? " -- l'invite QUITTE ce PC." : " -- rien ne quitte ce PC.");
		return NkAIDiagnosis::NK_AIDiagnosis_OK;
	}

	/**
	 * @fn NkAINativeTools
	 * @brief Dit si les outils natifs conviennent à ce fournisseur et à ce modèle (sinon, format texte).
	 * @param r les réglages du fournisseur (mode d'outils, genre).
	 * @param modelTools ce que le serveur a dit du modèle (capacité « tools » d'Ollama) : 1 oui, 0 non, -1 inconnu.
	 * @return true pour les outils natifs ; jamais pour le CLI Claude ni le processus.
	 */
	inline bool NkAINativeTools(const NkProviderSettings &r, nkentseu::int32 modelTools) {
		if (r.tools == NkToolMode::NK_ToolMode_Native)
			return r.kind != NkProviderKind::NK_ProviderKind_Claude_Cli &&
				   r.kind != NkProviderKind::NK_ProviderKind_Process;
		if (r.tools == NkToolMode::NK_ToolMode_Text)
			return false;
		switch (r.kind) {
			case NkProviderKind::NK_ProviderKind_Ollama:
				return modelTools != 0; // inconnu : on essaie (refus -> texte)
			case NkProviderKind::NK_ProviderKind_OpenAI:
			case NkProviderKind::NK_ProviderKind_Anthropic:
				return true;
			default:
				return false;
		}
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  DISCUTER
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @fn NkAITranscription
	 * @brief Une transcription pour les dorsaux sans messages (CLI, processus) : le système, l'échange, puis la
	 *        consigne de répondre au dernier message.
	 * @param q la requête.
	 * @return le texte de la transcription.
	 */
	inline NkString NkAITranscription(const NkAIRequest &q) {
		NkString t;
		for (nkentseu::usize i = 0; i < q.messages.Size(); ++i) {
			const NkAIMessage &m = q.messages[i];
			if (m.role == NkAIRole::NK_AIRole_System) {
				t.Append(m.text);
				t.Append("\n\n## Echange\n");
				continue;
			}
			if (m.role == NkAIRole::NK_AIRole_Tool) {
				t.Append("resultat> ");
				t.Append(protocols::ResultAsText(m));
			} else {
				t.Append(m.role == NkAIRole::NK_AIRole_Assistant ? "assistant> " : "utilisateur> ");
				t.Append(m.text);
			}
			t.Append("\n");
		}
		t.Append("\nReponds au dernier message, en francais. Pour agir, ecris les blocs <outil> decrits plus haut.\n");
		return t;
	}

	/**
	 * @fn NkAIChat
	 * @brief La conversation avec un fournisseur, en flux ; bloquante, elle s'appelle sur un fil de travail
	 *        (NkConverseChatStream.h).
	 * @param r les réglages du fournisseur.
	 * @param key la clé, si le fournisseur en demande une.
	 * @param q la requête (messages, outils).
	 * @param resp reçoit la réponse (texte, appels, diagnostic, erreur, jetons).
	 * @param onText reçoit chaque morceau de texte au fil de l'eau.
	 * @param cancel s'il n'est pas nul, lu entre deux paquets : true arrête la lecture.
	 * @return true si le fournisseur a répondu (rep.ok) ; false sinon, rep.error dit pourquoi.
	 */
	inline bool NkAIChat(const NkProviderSettings &r, const NkString &key, const NkAIRequest &q, NkAIResponse &resp,
						 const nkentseu::NkFunction<void(const NkString &)> &onText,
						 const nkentseu::NkAtomicBool *cancel = nullptr) {
		resp = NkAIResponse();
		// (30/12/2026) un nuage sans clé : le jeton court de son outil officiel, demandé à CHAQUE envoi (l'outil le
		// renouvelle lui-même), envoyé en Bearer puis effacé
		if (!r.cloudTool.Empty()) {
			NkProviderSettings sent;
			NkString token, why;
			if (!protocols::CloudToken(r, sent, token, why)) {
				resp.diag = NkAIDiagnosis::NK_AIDiagnosis_No_Key;
				resp.error = why;
				return false;
			}
			const bool ok = NkAIChat(sent, token, q, resp, onText, cancel);
			antdetail::Clear(token);
			return ok;
		}
		if (r.model.Empty() && r.kind != NkProviderKind::NK_ProviderKind_Claude_Cli) {
			resp.diag = NkAIDiagnosis::NK_AIDiagnosis_No_Model;
			resp.error = NkString("Choisissez un modèle (Réglages > Actualiser la liste) : aucun n'est choisi.");
			return false;
		}
		if (r.kind == NkProviderKind::NK_ProviderKind_Claude_Cli || r.kind == NkProviderKind::NK_ProviderKind_Process) {
			// Ces dorsaux rendent la reponse ENTIERE : le flux la recoit d'un coup.
			NkConverseRequest req;
			req.prompt = NkAITranscription(q);
			NkConverseReply out;
			bool ok = false;
			if (r.kind == NkProviderKind::NK_ProviderKind_Claude_Cli) {
				NkConverseBackendClaude c;
				c.account = r.account;
				if (!r.model.Empty())
					c.model = r.model;
				ok = c.Complete(req, out);
				resp.sentBody = c.LastPrompt();
			} else {
				NkConverseBackendProcess p;
				p.name = NkString("local");
				NkString g("\"");
				g.Append(r.address);
				g.Append("\" --invite \"{invite}\" --sortie \"{sortie}\" --modele=\"");
				g.Append(r.model);
				g.Append("\"");
				char b[64];
				if (r.context > 0) {
					std::snprintf(b, sizeof(b), " --contexte=%d", static_cast<int>(r.context));
					g.Append(b);
				}
				if (r.maxOutput > 0) {
					std::snprintf(b, sizeof(b), " --tokens=%d", static_cast<int>(r.maxOutput));
					g.Append(b);
				}
				p.commandTemplate = g;
				p.promptPath = transportdetail::TemporaryFile("invite.txt");
				p.outputPath = transportdetail::TemporaryFile("sortie.txt");
				ok = p.Complete(req, out);
				resp.sentBody = p.LastPrompt();
				nkentseu::NkFile::Delete(p.promptPath.CStr());
				nkentseu::NkFile::Delete(p.outputPath.CStr());
			}
			if (!ok) {
				resp.diag = NkAIDiagnosis::NK_AIDiagnosis_No_Transport;
				resp.error = out.error;
				return false;
			}
			resp.text = out.text;
			if (onText != nullptr)
				onText(out.text);
			resp.ok = true;
			resp.diag = NkAIDiagnosis::NK_AIDiagnosis_OK;
			return true;
		}
		if (r.kind == NkProviderKind::NK_ProviderKind_Anthropic && key.Empty()) {
			resp.diag = NkAIDiagnosis::NK_AIDiagnosis_No_Key;
			resp.error = NkString("Saisissez la clé dans Réglages (ou la variable ANTHROPIC_API_KEY) : aucune clé pour "
								  "ce fournisseur.");
			return false;
		}
		NkAIHttpRequest rq;
		rq.post = true;
		switch (r.kind) {
			case NkProviderKind::NK_ProviderKind_Ollama:
				rq.url = protocols::BaseSimple(r.address, NkDefaultAddress(r.kind)) + "/api/chat";
				rq.body = protocols::OllamaBody(r, q, true);
				break;
			case NkProviderKind::NK_ProviderKind_OpenAI:
				rq.url = protocols::BaseOpenAI(r.address) + "/chat/completions";
				rq.body = protocols::OpenAIBody(r, q, true);
				break;
			default:
				rq.url = protocols::BaseSimple(r.address, NkDefaultAddress(r.kind)) + "/v1/messages";
				rq.body = protocols::AnthropicBody(r, q, true);
				break;
		}
		protocols::KeyHeaders(r, key, rq);
		resp.sentBody = rq.body;
		protocols::NkProtocolDecoder dec;
		dec.kind = r.kind;
		dec.onText = onText;
		nkentseu::uint32 seenStatus = 0u;
		NkString refusalBody;
		const NkAIHttpStream stream = [&](nkentseu::uint32 st, const char *d, nkentseu::uint32 n) {
			seenStatus = st;
			if (cancel && cancel->Load())
				return false;
			if (st != 200u) {
				refusalBody.Append(d, static_cast<NkString::SizeType>(n));
				return true;
			}
			dec.Push(d, n);
			return true;
		};
		NkAIHttpResult h;
		NkAIHttp(rq, h, &stream);
		resp.status = h.status;
		resp.viaCurl = h.viaCurl;
		if (h.status != 200u || h.cancelled) {
			if (h.status != 0u && h.body.Empty())
				h.body = refusalBody;
			resp.diag = NkAIDiagnose(r, h, resp.error);
			resp.text = dec.text; // ce qui a ete lu avant l'arret reste a l'ecran
			return false;
		}
		// Un serveur qui n'a pas fait de flux (corps entier d'un coup, sans
		// decoupe en lignes) : le decodeur le lit quand meme a la fin.
		if (dec.lines == 0u && !h.body.Empty())
			dec.Push(h.body.CStr(), static_cast<nkentseu::uint32>(h.body.Length()));
		dec.Finalize();
		resp.text = dec.text;
		resp.calls = dec.calls;
		resp.finishReason = dec.finishReason;
		resp.inputTokens = dec.inputTokens;
		resp.outputTokens = dec.outputTokens;
		if (!dec.error.Empty()) {
			NkAIHttpResult fake = h;
			fake.status = 400u;
			fake.body = NkString("{\"error\":");
			NkJsonString(dec.error, fake.body);
			fake.body.Append("}");
			resp.diag = NkAIDiagnose(r, fake, resp.error);
			if (resp.diag == NkAIDiagnosis::NK_AIDiagnosis_Error && dec.error.Find("not found") != NkString::npos) {
				resp.diag = NkAIDiagnosis::NK_AIDiagnosis_No_Model;
				resp.error = NkString("Installez le modèle : « ollama pull ") + r.model + " » (" + dec.error + ")";
				if (r.id == "nos-modeles") // (25/12/2026) notre service : le magasin, pas « ollama pull »
					resp.error = NkString("« ") + r.model + " » est absent du magasin de nos modèles (NKIa liste) (" +
								 dec.error + ")";
			}
			return false;
		}
		if (resp.text.Empty() && resp.calls.Empty()) {
			resp.diag = NkAIDiagnosis::NK_AIDiagnosis_Unreadable;
			resp.error = NkString("Le modèle a répondu 200 sans texte ni outil -- ce n'est pas un succès.");
			return false;
		}
		(void)seenStatus;
		resp.ok = true;
		resp.diag = NkAIDiagnosis::NK_AIDiagnosis_OK;
		return true;
	}

} // namespace nkentseu::converse

#endif // __NKENTSEU_NKCONVERSE_NKCONVERSEPROVIDERS_H__
