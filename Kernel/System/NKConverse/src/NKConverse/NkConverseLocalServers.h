#pragma once

#ifndef __NKENTSEU_NKCONVERSE_NKCONVERSELOCALSERVERS_H__
#define __NKENTSEU_NKCONVERSE_NKCONVERSELOCALSERVERS_H__
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkConverseLocalServers.h — CHERCHER LES SERVEURS DE MODÈLES DE CETTE MACHINE (11/12/2026).
//
// Rodolf (11/12) : « le modèle local reste le défaut ». Ollama (11434), LM Studio (1234), llama.cpp (8080) et vLLM
// (8000) écoutent sur 127.0.0.1 ; on les cherche à LEUR adresse connue, par la question qui liste leurs modèles
// (/api/tags, /v1/models). SEULEMENT SUR UN GESTE (« Chercher les serveurs locaux ») : jamais au démarrage.
// Rien ne quitte la machine : chaque adresse sondée est vérifiée 127.0.0.1 avant l'envoi.
// Un serveur n'est « trouvé » que s'il RÉPOND 200 avec un JSON lisible : un port ouvert par un autre logiciel ne
// passe pas pour un serveur de modèles. Contre-épreuve du banc : NK_CONVERSE_MUTATION=locaux-faux-positif.
// =============================================================================

/**
 * @file NkConverseLocalServers.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Chercher les serveurs de modèles de cette machine (Ollama, LM Studio, llama.cpp, vLLM), sur un geste.
 * @ingroup ConverseModule
 */
#include "NKConverse/NkConverseTransport.h"
#include "NKConverse/NkConverseJson.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu::converse {

	/**
	 * @struct NkAILocalCandidate
	 * @brief Un serveur local candidat : où il écoute, et comment il liste ses modèles.
	 * @ingroup ConverseModule
	 */
	struct NkAILocalCandidate {
			const char *id;		  ///< « ollama », « lmstudio », « llamacpp », « vllm »
			const char *name;	  ///< ce qui s'affiche
			const char *address;  ///< l'adresse de base, TOUJOURS http://127.0.0.1:<port>
			const char *path;	  ///< la question qui liste les modèles
			const char *protocol; ///< « ollama » ou « openai » (ce que le client parlera ensuite)
	};

	/**
	 * @fn NkAILocalCandidates
	 * @brief Les quatre serveurs de modèles locaux connus : Ollama, LM Studio, llama.cpp et vLLM, à leur adresse
	 *        habituelle.
	 * @param n reçoit le nombre de candidats.
	 * @return un tableau statique de n candidats (ne pas libérer).
	 */
	inline const NkAILocalCandidate *NkAILocalCandidates(int32 &n) {
		static const NkAILocalCandidate k[] = {
			{"ollama", "Ollama", "http://127.0.0.1:11434", "/api/tags", "ollama"},
			{"lmstudio", "LM Studio", "http://127.0.0.1:1234/v1", "/models", "openai"},
			{"llamacpp", "llama.cpp (serveur)", "http://127.0.0.1:8080/v1", "/models", "openai"},
			{"vllm", "vLLM", "http://127.0.0.1:8000/v1", "/models", "openai"},
		};
		n = static_cast<int32>(sizeof(k) / sizeof(k[0]));
		return k;
	}

	namespace localdetail {
		/**
		 * @fn IsLocal
		 * @brief Dit si une adresse vise cette machine (« http://127.0.0.1: » en tête).
		 * @param a l'adresse à tester (peut être nulle).
		 * @return true pour une adresse locale, false sinon ou si a est nulle.
		 */
		inline bool IsLocal(const char *a) {
			return a && NkString(a).StartsWith("http://127.0.0.1:");
		}

		/**
		 * @fn Number
		 * @brief Écrit un entier non signé en décimal, sans bibliothèque standard.
		 * @param v la valeur à écrire.
		 * @return le texte décimal de v.
		 */
		inline NkString Number(uint32 v) {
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
	} // namespace localdetail

	/**
	 * @fn NkAIDetectAmong
	 * @brief Sonde des candidats locaux et note ceux qui répondent par une liste de modèles.
	 * Une adresse qui n'est pas 127.0.0.1 est sautée : la recherche ne sort jamais de la machine.
	 * @param k le tableau des candidats.
	 * @param n le nombre de candidats.
	 * @param report vidé, puis reçoit une ligne par serveur trouvé : « id|nom|adresse|protocole|nombre de modèles ».
	 * @param timeoutMs délai par candidat, en millisecondes (un port fermé répond tout de suite, un port muet coûte ce
	 *                délai).
	 * @return le nombre de serveurs trouvés.
	 */
	inline int32 NkAIDetectAmong(const NkAILocalCandidate *k, int32 n, NkString &report, uint32 timeoutMs = 800u) {
		report.Clear();
		int32 found = 0;
		const char *mut = env::GetEnvVar("NK_CONVERSE_MUTATION");
		const bool falsePositive = mut && NkString(mut) == "locaux-faux-positif";
		for (int32 i = 0; i < n; ++i) {
			if (!localdetail::IsLocal(k[i].address))
				continue; // jamais une adresse du réseau : cette recherche ne sort pas de la machine
			NkAIHttpRequest rq;
			rq.post = false;
			rq.url = NkString(k[i].address) + k[i].path;
			rq.timeoutMs = timeoutMs;
			NkAIHttpResult res;
			const bool joined = NkAIHttp(rq, res);
			uint32 models = 0u;
			bool ok = false;
			if (joined && res.status == 200u) {
				NkJsonDoc d;
				if (d.Read(res.body)) {
					const int32 list = d.Member(d.Root(), NkString(k[i].protocol) == "ollama" ? "models" : "data");
					ok = d.IsArray(list);
					models = ok ? d.Size(list) : 0u;
				}
			}
			if (!ok && !falsePositive) // CONTRE-EPREUVE : tout candidat compté, même muet
				continue;
			report += NkString(k[i].id) + "|" + k[i].name + "|" + k[i].address + "|" + k[i].protocol + "|" +
					  localdetail::Number(models) + "\n";
			++found;
		}
		return found;
	}

	/**
	 * @fn NkAIDetectLocal
	 * @brief Cherche les quatre serveurs locaux connus, sous la forme qu'attend le kit
	 *        (NkAiConnexionServices::detecter).
	 * @param report reçoit une ligne par serveur trouvé (voir NkAIDetectAmong).
	 * @return true si au moins un serveur a répondu.
	 */
	inline bool NkAIDetectLocal(NkString &report) {
		int32 n = 0;
		const NkAILocalCandidate *k = NkAILocalCandidates(n);
		return NkAIDetectAmong(k, n, report) > 0;
	}

} // namespace nkentseu::converse

#endif // __NKENTSEU_NKCONVERSE_NKCONVERSELOCALSERVERS_H__
