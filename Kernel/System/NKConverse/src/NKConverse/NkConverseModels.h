#pragma once

#ifndef __NKENTSEU_NKCONVERSE_NKCONVERSEMODELS_H__
#define __NKENTSEU_NKCONVERSE_NKCONVERSEMODELS_H__
// -----------------------------------------------------------------------------
// @File    Kernel/System/NKConverse/src/NKConverse/NkConverseModels.h
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// @Brief   LES MODELES REELS D'UN FOURNISSEUR, et ce que chacun SAIT faire --
//          pour que le panneau IA n'en ecrive aucun en dur.
// @License Proprietary - All Rights Reserved (see LICENSE)
//
// POURQUOI (Rodolf, 21/09 a 06h52) : « etant donne une IA donnee, on doit pouvoir
// choisir le modele a utiliser et si possible avoir des proprietes ». La liste
// du panneau vient d'ICI -- jamais d'un tableau ecrit en dur : un modele
// telecharge demain apparait sans une ligne de code, un modele efface disparait.
//
//   - OLLAMA : /api/tags (ce que rend `ollama list`), puis /api/show par modele
//     pour ses CAPACITES (thinking, vision, tools). Deux requetes au service de
//     la machine, quelques millisecondes.
//   - CLAUDE (le CLI) : ce que `claude --help` DOCUMENTE pour `--model` (les
//     alias et l'exemple de nom complet). ⚠️ RIEN N'EST FACTURE : l'aide est
//     locale. On n'envoie PAS `/model` au CLI -- NKCode le fait, mais c'est une
//     session ; ici la regle est « aucun appel facture », et l'aide suffit a ne
//     rien ecrire en dur.
//
// ⚠️ LES CAPACITES DECIDENT DES PROPRIETES. « Thinking » n'a de sens que pour un
//    modele qui l'annonce (deepseek-r1) ; le panneau GRISE l'interrupteur pour
//    les autres AVEC ce motif, plutot que d'ecrire `think` dans une requete que
//    le service refuserait (400) ou ignorerait.
//
// ⚠️ SYNCHRONE ET PONCTUEL : appele a l'ouverture du panneau ou sur demande,
//    jamais par image.
// -----------------------------------------------------------------------------

/**
 * @file NkConverseModels.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Lister les modèles (Ollama, CLI Claude), les décrire, et traduire l'effort en budget de réponse.
 * @ingroup ConverseModule
 */

#include "NKConverse/NkConverseClaude.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKNetwork/HTTP/NkHTTPClient.h"
#include "NKPlatform/NkEnv.h" // (06/12/2026) la contre-epreuve de Compacter
#include <cstdio>

namespace nkentseu::converse {

	/**
	 * @struct NkConverseModelInfo
	 * @brief Ce qu'on sait d'un modèle : nom, taille en paramètres, quantification, famille, octets et capacités.
	 * Capacités : pensée (« thinking »), vision, outils ; alias dit qu'un nom Claude est un alias du CLI (« opus »).
	 * @ingroup ConverseModule
	 */
	struct NkConverseModelInfo {
			NkString name;		 ///< « qwen2.5:7b-instruct »
			NkString parameters; ///< « 7.6B »
			NkString quant;		 ///< « Q4_K_M »
			NkString family;	 ///< « qwen2 »
			nkentseu::uint64 bytes = 0;
			bool thought = false; ///< capacite « thinking »
			bool vision = false;  ///< capacite « vision »
			bool tools = false;	  ///< capacite « tools »
			bool alias = false;	  ///< Claude : un alias du CLI (« opus »), pas un nom complet
	};

	// ═══════════════════════════════════════════════════════════════════════
	//  L'EFFORT -> LE BUDGET DE REPONSE
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @fn NkConverseBudgetEffort
	 * @brief Traduit un cran d'effort du panneau en budget de réponse, en jetons.
	 * Une seule table pour tous les hôtes : 512, 2048, 8192, puis aucun plafond au cran le plus haut.
	 * @param step le cran choisi, de 0 à crans - 1.
	 * @param steps le nombre de crans du réglage.
	 * @return le budget en jetons, ou -1 pour « aucun plafond écrit » (dernier cran, ou moins de deux crans).
	 * @note Les crans bas restent assez larges pour un document entier : un budget qui tronque un .nkuidoc ferait un
	 *       refus de format.
	 */
	inline nkentseu::int32 NkConverseBudgetEffort(nkentseu::int32 step, nkentseu::int32 steps) {
		if (steps < 2 || step >= steps - 1)
			return -1;
		static const nkentseu::int32 kBudget[] = {512, 2048, 8192};
		if (step < 0)
			step = 0;
		return step < 3 ? kBudget[step] : -1;
	}

	namespace modelsdetail {
		/**
		 * @fn Compact
		 * @brief Retire d'un JSON les blancs hors des chaînes, pour que les lecteurs à la lettre (« "cle":" ») le
		 *        lisent.
		 * Les blancs dans les chaînes et les guillemets échappés restent.
		 * @param j le texte JSON.
		 * @return le JSON compact (rendu tel quel sous NK_CONVERSE_MUTATION=json-blancs, la contre-épreuve du banc).
		 */
		inline NkString Compact(const NkString &j) {
			const char *mut = nkentseu::env::GetEnvVar("NK_CONVERSE_MUTATION");
			if (mut && NkString(mut) == "json-blancs")
				return j;
			NkString o;
			o.Reserve(j.Length());
			bool string = false, escaped = false;
			for (NkString::SizeType i = 0; i < j.Length(); ++i) {
				const char c = j[i];
				if (string) {
					o.Append(c);
					if (escaped)
						escaped = false;
					else if (c == '\\')
						escaped = true;
					else if (c == '"')
						string = false;
					continue;
				}
				if (c == ' ' || c == '\t' || c == '\n' || c == '\r')
					continue;
				if (c == '"')
					string = true;
				o.Append(c);
			}
			return o;
		}

		/**
		 * @fn Field
		 * @brief Lit la chaîne qui suit « "cle":" » jusqu'au guillemet fermant, dans une plage du texte.
		 * @param j le texte JSON compact.
		 * @param from la position où commencer la recherche.
		 * @param bounded la position à ne pas dépasser pour trouver la clé.
		 * @param key le nom du champ.
		 * @param out reçoit la valeur.
		 * @return true si le champ est trouvé avant la borne.
		 * @note Rien n'est déséchappé : suffisant pour des noms de modèles.
		 */
		inline bool Field(const NkString &j, NkString::SizeType from, NkString::SizeType bounded, const char *key,
						  NkString &out) {
			NkString pattern("\"");
			pattern.Append(key);
			pattern.Append("\":\"");
			const NkString::SizeType i = j.Find(pattern.Data(), from);
			if (i == NkString::npos || i >= bounded)
				return false;
			const NkString::SizeType a = i + pattern.Length();
			NkString::SizeType b = a;
			while (b < j.Length() && j[b] != '"')
				++b;
			out = NkString(j.Data() + a, b - a);
			return true;
		}

		/**
		 * @fn Number
		 * @brief Lit l'entier qui suit « "cle": », dans une plage du texte.
		 * @param j le texte JSON compact.
		 * @param from la position où commencer la recherche.
		 * @param bounded la position à ne pas dépasser pour trouver la clé.
		 * @param key le nom du champ.
		 * @return la valeur, ou 0 si le champ manque.
		 */
		inline nkentseu::uint64 Number(const NkString &j, NkString::SizeType from, NkString::SizeType bounded,
									   const char *key) {
			NkString pattern("\"");
			pattern.Append(key);
			pattern.Append("\":");
			const NkString::SizeType i = j.Find(pattern.Data(), from);
			if (i == NkString::npos || i >= bounded)
				return 0u;
			nkentseu::uint64 v = 0u;
			for (NkString::SizeType k = i + pattern.Length(); k < j.Length() && j[k] >= '0' && j[k] <= '9'; ++k)
				v = v * 10u + (nkentseu::uint64)(j[k] - '0');
			return v;
		}

		/**
		 * @fn Capture
		 * @brief Lance une ligne de commande et récupère sa sortie (sortie standard et erreurs mêlées).
		 * @param line la ligne de commande complète.
		 * @param output reçoit la sortie.
		 * @param timeoutMs le délai d'attente, en millisecondes.
		 * @return false si le lancement lui-même échoue.
		 */
		inline bool Capture(const char *line, NkString &output, nkentseu::uint32 timeoutMs) {
			output = NkString();
#if defined(_WIN32)
			SECURITY_ATTRIBUTES sa;
			memset(&sa, 0, sizeof(sa));
			sa.nLength = sizeof(sa);
			sa.bInheritHandle = TRUE;
			HANDLE readEnd = nullptr, writeEnd = nullptr;
			if (!CreatePipe(&readEnd, &writeEnd, &sa, 0))
				return false;
			SetHandleInformation(readEnd, HANDLE_FLAG_INHERIT, 0);
			const int n = MultiByteToWideChar(CP_UTF8, 0, line, -1, nullptr, 0);
			if (n <= 0) {
				CloseHandle(readEnd);
				CloseHandle(writeEnd);
				return false;
			}
			wchar_t *w = new wchar_t[(nkentseu::usize)n];
			MultiByteToWideChar(CP_UTF8, 0, line, -1, w, n);
			STARTUPINFOW si;
			PROCESS_INFORMATION pi;
			memset(&si, 0, sizeof(si));
			memset(&pi, 0, sizeof(pi));
			si.cb = sizeof(si);
			si.dwFlags = STARTF_USESTDHANDLES;
			si.hStdOutput = writeEnd;
			si.hStdError = writeEnd;
			si.hStdInput = nullptr;
			const BOOL ok =
				CreateProcessW(nullptr, w, nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);
			delete[] w;
			CloseHandle(writeEnd);
			if (!ok) {
				CloseHandle(readEnd);
				return false;
			}
			char buf[4096];
			DWORD bytesRead = 0;
			while (ReadFile(readEnd, buf, sizeof(buf), &bytesRead, nullptr) && bytesRead > 0)
				output.Append(buf, (NkString::SizeType)bytesRead);
			// ⚠️ ON N'ATTEND QUE LE PROCESSUS QU'ON A LANCE, et on ne le tue pas :
			//    une aide qui ne rend pas en `timeoutMs` est abandonnee, pas abattue.
			WaitForSingleObject(pi.hProcess, timeoutMs);
			CloseHandle(pi.hThread);
			CloseHandle(pi.hProcess);
			CloseHandle(readEnd);
			return true;
#else
			(void)timeoutMs;
			std::FILE *f = popen(line, "r");
			if (!f)
				return false;
			char buf[4096];
			nkentseu::usize bytesRead;
			while ((bytesRead = std::fread(buf, 1, sizeof(buf), f)) > 0)
				output.Append(buf, (NkString::SizeType)bytesRead);
			pclose(f);
			return true;
#endif
		}
	} // namespace modelsdetail

	// ═══════════════════════════════════════════════════════════════════════
	//  OLLAMA
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @fn NkConverseOllamaModels
	 * @brief Liste les modèles d'un service Ollama (/api/tags).
	 * @param host l'adresse du service (« http://127.0.0.1:11434 » si nulle).
	 * @param out vidé, puis reçoit les modèles.
	 * @param pattern en cas d'échec, la raison, qui commence par le geste qui répare.
	 * @return true si la liste a été lue.
	 */
	inline bool NkConverseOllamaModels(const char *host, nkentseu::NkVector<NkConverseModelInfo> &out,
									   NkString &pattern) {
		out.Clear();
		nkentseu::net::NkHTTPClient http;
		nkentseu::net::NkHTTPClient::Config cfg;
		cfg.defaultTimeoutMs = 3000u;
		http.Configure(cfg);
		NkString url(host ? host : "http://127.0.0.1:11434");
		url.Append("/api/tags");
		const nkentseu::net::NkHTTPResponse r = http.Get(url.Data());
		if (r.statusCode != 200u) {
			pattern = NkString("Lancez « ollama serve » : le service de modeles ne repond pas (");
			pattern.Append(r.error.Length() ? r.error.Data() : "aucune reponse");
			pattern.Append(")");
			return false;
		}
		const NkString j = modelsdetail::Compact(r.body); // (06/12) un JSON aere se lit aussi
		// Chaque modele commence par `{"name":` ; on borne la lecture de ses
		// champs au debut du suivant -- un champ absent ne se vole pas au voisin.
		nkentseu::NkVector<NkString::SizeType> starts;
		for (NkString::SizeType i = j.Find("{\"name\":\"", 0); i != NkString::npos; i = j.Find("{\"name\":\"", i + 1))
			starts.PushBack(i);
		for (nkentseu::usize k = 0; k < starts.Size(); ++k) {
			const NkString::SizeType a = starts[k];
			const NkString::SizeType b = (k + 1 < starts.Size()) ? starts[k + 1] : j.Length();
			NkConverseModelInfo m;
			modelsdetail::Field(j, a, b, "name", m.name);
			modelsdetail::Field(j, a, b, "parameter_size", m.parameters);
			modelsdetail::Field(j, a, b, "quantization_level", m.quant);
			modelsdetail::Field(j, a, b, "family", m.family);
			m.bytes = modelsdetail::Number(j, a, b, "size");
			// LES CAPACITES, demandees au service -- pas devinees sur le nom.
			NkString urlShow(host ? host : "http://127.0.0.1:11434");
			urlShow.Append("/api/show");
			NkString body("{\"model\":\"");
			body.Append(m.name.Data());
			body.Append("\"}");
			const nkentseu::net::NkHTTPResponse s = http.Post(urlShow.Data(), body.Data());
			if (s.statusCode == 200u) {
				const NkString showBody = modelsdetail::Compact(s.body); // (06/12) aere ou non
				const NkString::SizeType c = showBody.Find("\"capabilities\":[", 0);
				if (c != NkString::npos) {
					NkString::SizeType f = c;
					while (f < showBody.Length() && showBody[f] != ']')
						++f;
					const NkString caps(showBody.Data() + c, f - c);
					m.thought = caps.Find("\"thinking\"", 0) != NkString::npos;
					m.vision = caps.Find("\"vision\"", 0) != NkString::npos;
					m.tools = caps.Find("\"tools\"", 0) != NkString::npos;
				}
			}
			if (m.name.Length())
				out.PushBack(m);
		}
		if (out.Size() == 0) {
			pattern = NkString("Aucun modele installe : « ollama pull <modele> » en installe un.");
			return false;
		}
		return true;
	}

	/**
	 * @fn NkConverseOllamaLoaded
	 * @brief Dit si un modèle est chargé en mémoire par Ollama, et où (/api/ps, ce que montre « ollama ps »).
	 * @param host l'adresse du service (« http://127.0.0.1:11434 » si nulle).
	 * @param name le nom du modèle.
	 * @param bytes reçoit sa taille en mémoire.
	 * @param vram reçoit la part en mémoire vidéo.
	 * @param pattern vidé, puis reçoit une raison si le service n'a pas répondu.
	 * @return true si le modèle est en mémoire ; false sinon (il sera chargé à la prochaine demande).
	 */
	inline bool NkConverseOllamaLoaded(const char *host, const char *name, nkentseu::uint64 &bytes,
									   nkentseu::uint64 &vram, NkString &pattern) {
		bytes = vram = 0u;
		pattern = NkString();
		nkentseu::net::NkHTTPClient http;
		nkentseu::net::NkHTTPClient::Config cfg;
		cfg.defaultTimeoutMs = 2000u;
		http.Configure(cfg);
		NkString url(host ? host : "http://127.0.0.1:11434");
		url.Append("/api/ps");
		const nkentseu::net::NkHTTPResponse r = http.Get(url.Data());
		if (r.statusCode != 200u) {
			pattern = NkString("le service de modeles ne repond pas");
			return false;
		}
		const NkString body = modelsdetail::Compact(r.body); // (06/12) un JSON aere se lit aussi
		NkString namePattern("{\"name\":\"");
		namePattern.Append(name ? name : "");
		namePattern.Append("\"");
		const NkString::SizeType i = body.Find(namePattern.Data(), 0);
		if (i == NkString::npos)
			return false;
		NkString::SizeType b = body.Find("{\"name\":\"", i + 1);
		if (b == NkString::npos)
			b = body.Length();
		bytes = modelsdetail::Number(body, i, b, "size");
		vram = modelsdetail::Number(body, i, b, "size_vram");
		return true;
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  CLAUDE (le CLI)
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @fn NkConverseClaudeModels
	 * @brief Les noms de modèles que « claude --help » documente pour --model.
	 * @param out vidé, puis reçoit les modèles.
	 * @param pattern en cas d'échec, la raison (CLI absent, aide sans l'option).
	 * @return true si la liste a été lue.
	 */
	inline bool NkConverseClaudeModels(nkentseu::NkVector<NkConverseModelInfo> &out, NkString &pattern) {
		out.Clear();
		const NkString &exe = NkClaudeExe();
		if (exe.Length() == 0) {
			pattern = NkString("CLI « claude » introuvable : npm i -g @anthropic-ai/claude-code");
			return false;
		}
		NkString line("\"");
		line.Append(exe.Data());
		line.Append("\" --help");
		NkString help;
		if (!modelsdetail::Capture(line.Data(), help, 20000u)) {
			pattern = NkString("le CLI « claude » ne s'est pas lance");
			return false;
		}
		// Le bloc de `--model` : de son drapeau a l'option suivante (une ligne
		// qui commence par « -- » ou « -x, » apres l'indentation).
		const NkString::SizeType d = help.Find("--model <", 0);
		if (d == NkString::npos) {
			pattern = NkString("l'aide du CLI ne documente pas --model");
			return false;
		}
		NkString::SizeType f = d + 1;
		for (;;) {
			const NkString::SizeType nl = help.Find("\n", f);
			if (nl == NkString::npos) {
				f = help.Length();
				break;
			}
			NkString::SizeType k = nl + 1;
			while (k < help.Length() && help[k] == ' ')
				++k;
			if (k < help.Length() && help[k] == '-' && k - (nl + 1) < 8u) {
				f = nl;
				break;
			}
			f = nl + 1;
		}
		// Les mots entre apostrophes : « 'fable', 'opus', or 'sonnet' » et
		// « 'claude-fable-5' ».
		for (NkString::SizeType i = d; i < f; ++i) {
			if (help[i] != '\'')
				continue;
			NkString::SizeType j = i + 1;
			while (j < f && help[j] != '\'' && help[j] != ' ' && help[j] != '\n')
				++j;
			if (j < f && help[j] == '\'' && j > i + 1) {
				NkConverseModelInfo m;
				m.name = NkString(help.Data() + i + 1, j - i - 1);
				m.alias = m.name.Find("-", 0) == NkString::npos;
				bool already = false;
				for (nkentseu::usize q = 0; q < out.Size(); ++q)
					already = already || out[q].name == m.name;
				if (!already)
					out.PushBack(m);
				i = j;
			}
		}
		if (out.Size() == 0) {
			pattern = NkString("l'aide du CLI ne cite aucun modele pour --model");
			return false;
		}
		return true;
	}

	/**
	 * @fn NkConverseBase64File
	 * @brief Le contenu d'un fichier en base64, pour le champ « images » d'Ollama.
	 * @param path le chemin du fichier.
	 * @param out reçoit le texte base64.
	 * @return false si le fichier ne s'ouvre pas.
	 */
	inline bool NkConverseBase64File(const char *path, NkString &out) {
		out = NkString();
		std::FILE *f = path ? std::fopen(path, "rb") : nullptr;
		if (!f)
			return false;
		static const char kT[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
		unsigned char b[3];
		nkentseu::usize n;
		char q[4];
		while ((n = std::fread(b, 1, 3, f)) > 0) {
			const unsigned v =
				((unsigned)b[0] << 16) | ((n > 1 ? (unsigned)b[1] : 0u) << 8) | (n > 2 ? (unsigned)b[2] : 0u);
			q[0] = kT[(v >> 18) & 63];
			q[1] = kT[(v >> 12) & 63];
			q[2] = n > 1 ? kT[(v >> 6) & 63] : '=';
			q[3] = n > 2 ? kT[v & 63] : '=';
			out.Append(q, 4);
			if (n < 3)
				break;
		}
		std::fclose(f);
		return out.Length() > 0;
	}

	/**
	 * @fn NkConverseDescribeModel
	 * @brief Une ligne de description d'un modèle : taille, lieu et usage, tirés de ses capacités et de sa famille.
	 * @param m le modèle.
	 * @param remote true pour un modèle du CLI Claude (distant), false pour un modèle local.
	 * @return la ligne, par exemple « 7.6B Q4_K_M · 4.7 Go · local · texte · outils ».
	 */
	inline NkString NkConverseDescribeModel(const NkConverseModelInfo &m, bool remote = false) {
		char b[192];
		if (remote) {
			snprintf(b, sizeof(b), "%s · distant · selon l'aide du CLI claude",
					 m.alias ? "alias : la derniere version de la famille" : "nom complet d'un modele");
			return NkString(b);
		}
		const double go = (double)m.bytes / 1.0e9;
		const char *usage = m.vision ? "images et texte" : (m.thought ? "raisonne avant de repondre" : "texte");
		if (m.family.Find("bert", 0) != NkString::npos)
			usage = "plongements (pas de conversation)";
		snprintf(b, sizeof(b), "%s%s%s · %.1f Go · local · %s%s", m.parameters.Length() ? m.parameters.Data() : "?",
				 m.quant.Length() ? " " : "", m.quant.Length() ? m.quant.Data() : "", go, usage,
				 m.tools ? " · outils" : "");
		return NkString(b);
	}

} // namespace nkentseu::converse

#endif // __NKENTSEU_NKCONVERSE_NKCONVERSEMODELS_H__
