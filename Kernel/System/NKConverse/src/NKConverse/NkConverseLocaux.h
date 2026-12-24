#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkConverseLocaux.h — CHERCHER LES SERVEURS DE MODÈLES DE CETTE MACHINE (11/12/2026, connexion-ia-3).
//
// Rodolf (11/12) : « le modèle local reste le défaut ». Ollama (11434), LM Studio (1234), llama.cpp (8080) et vLLM
// (8000) écoutent sur 127.0.0.1 ; on les cherche à LEUR adresse connue, par la question qui liste leurs modèles
// (/api/tags, /v1/models). SEULEMENT SUR UN GESTE (« Chercher les serveurs locaux ») : jamais au démarrage.
// Rien ne quitte la machine : chaque adresse sondée est vérifiée 127.0.0.1 avant l'envoi.
// Un serveur n'est « trouvé » que s'il RÉPOND 200 avec un JSON lisible : un port ouvert par un autre logiciel ne
// passe pas pour un serveur de modèles. Contre-épreuve du banc : NK_CONVERSE_MUTATION=locaux-faux-positif.
// =============================================================================

/**
 * @file NkConverseLocaux.h
 * @brief Chercher les serveurs de modèles de cette machine (Ollama, LM Studio, llama.cpp, vLLM), sur un geste.
 * @ingroup ConverseModule
 */
#include "NKConverse/NkConverseTransport.h"
#include "NKConverse/NkConverseJson.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu::converse {

	/**
	 * @brief Un serveur local candidat : où il écoute, et comment il liste ses modèles.
	 * @ingroup ConverseModule
	 */
	struct NkIaCandidatLocal {
			const char *id;		  ///< « ollama », « lmstudio », « llamacpp », « vllm »
			const char *nom;	  ///< ce qui s'affiche
			const char *adresse;  ///< l'adresse de base, TOUJOURS http://127.0.0.1:<port>
			const char *chemin;	  ///< la question qui liste les modèles
			const char *protocole; ///< « ollama » ou « openai » (ce que le client parlera ensuite)
	};

	/**
	 * @brief Les quatre serveurs de modèles locaux connus : Ollama, LM Studio, llama.cpp et vLLM, à leur adresse
	 *        habituelle.
	 * @param n reçoit le nombre de candidats.
	 * @return un tableau statique de n candidats (ne pas libérer).
	 */
	inline const NkIaCandidatLocal *NkIaCandidatsLocaux(int32 &n) {
		static const NkIaCandidatLocal k[] = {
			{"ollama", "Ollama", "http://127.0.0.1:11434", "/api/tags", "ollama"},
			{"lmstudio", "LM Studio", "http://127.0.0.1:1234/v1", "/models", "openai"},
			{"llamacpp", "llama.cpp (serveur)", "http://127.0.0.1:8080/v1", "/models", "openai"},
			{"vllm", "vLLM", "http://127.0.0.1:8000/v1", "/models", "openai"},
		};
		n = static_cast<int32>(sizeof(k) / sizeof(k[0]));
		return k;
	}

	namespace locauxdetail {
		/**
		 * @brief Dit si une adresse vise cette machine (« http://127.0.0.1: » en tête).
		 * @param a l'adresse à tester (peut être nulle).
		 * @return true pour une adresse locale, false sinon ou si a est nulle.
		 */
		inline bool EstLocale(const char *a) {
			return a && NkString(a).StartsWith("http://127.0.0.1:");
		}
		/**
		 * @brief Écrit un entier non signé en décimal, sans bibliothèque standard.
		 * @param v la valeur à écrire.
		 * @return le texte décimal de v.
		 */
		inline NkString Nombre(uint32 v) {
			char r[12] = {};
			char b[12] = {};
			uint32 n = 0;
			do {
				r[n++] = static_cast<char>('0' + v % 10u);
				v /= 10u;
			} while (v && n < 11u);
			for (uint32 i = 0; i < n; ++i)
				b[i] = r[n - 1u - i];
			return NkString(b);
		}
	} // namespace locauxdetail

	/**
	 * @brief Sonde des candidats locaux et note ceux qui répondent par une liste de modèles.
	 * Une adresse qui n'est pas 127.0.0.1 est sautée : la recherche ne sort jamais de la machine.
	 * @param k le tableau des candidats.
	 * @param n le nombre de candidats.
	 * @param rapport vidé, puis reçoit une ligne par serveur trouvé : « id|nom|adresse|protocole|nombre de modèles ».
	 * @param delaiMs délai par candidat, en millisecondes (un port fermé répond tout de suite, un port muet coûte ce
	 *                délai).
	 * @return le nombre de serveurs trouvés.
	 */
	inline int32 NkIaDetecterParmi(const NkIaCandidatLocal *k, int32 n, NkString &rapport, uint32 delaiMs = 800u) {
		rapport.Clear();
		int32 trouves = 0;
		const char *mut = env::GetEnvVar("NK_CONVERSE_MUTATION");
		const bool fauxPositif = mut && NkString(mut) == "locaux-faux-positif";
		for (int32 i = 0; i < n; ++i) {
			if (!locauxdetail::EstLocale(k[i].adresse))
				continue; // jamais une adresse du réseau : cette recherche ne sort pas de la machine
			NkRequeteHttpIA rq;
			rq.post = false;
			rq.url = NkString(k[i].adresse) + k[i].chemin;
			rq.delaiMs = delaiMs;
			NkResultatHttpIA res;
			const bool joint = NkHttpIA(rq, res);
			uint32 modeles = 0u;
			bool ok = false;
			if (joint && res.statut == 200u) {
				NkJsonDoc d;
				if (d.Lire(res.corps)) {
					const int32 liste = d.Membre(d.Racine(), NkString(k[i].protocole) == "ollama" ? "models" : "data");
					ok = d.EstTableau(liste);
					modeles = ok ? d.Taille(liste) : 0u;
				}
			}
			if (!ok && !fauxPositif) // CONTRE-EPREUVE : tout candidat compté, même muet
				continue;
			rapport += NkString(k[i].id) + "|" + k[i].nom + "|" + k[i].adresse + "|" + k[i].protocole + "|" + locauxdetail::Nombre(modeles) +
					   "\n";
			++trouves;
		}
		return trouves;
	}

	/**
	 * @brief Cherche les quatre serveurs locaux connus, sous la forme qu'attend le kit
	 *        (NkAiConnexionServices::detecter).
	 * @param rapport reçoit une ligne par serveur trouvé (voir NkIaDetecterParmi).
	 * @return true si au moins un serveur a répondu.
	 */
	inline bool NkIaDetecterLocaux(NkString &rapport) {
		int32 n = 0;
		const NkIaCandidatLocal *k = NkIaCandidatsLocaux(n);
		return NkIaDetecterParmi(k, n, rapport) > 0;
	}

} // namespace nkentseu::converse
