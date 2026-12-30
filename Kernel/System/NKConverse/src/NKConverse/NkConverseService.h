/**
 * @file NkConverseService.h
 * @brief Le service de nos modèles (« NKIa servir »), au protocole d'Ollama, avec des moteurs remplaçables.
 * @details Demande (19/12/2026 02:48) : « nos applications doivent avoir un moyent a eux de trouver nos agent [...] » ; « un peu
 *          comme l;e fait ollama ».
 *
 *          CE QU'IL FAIT
 *            - Il écoute sur 127.0.0.1 SEULEMENT (port 11488 par défaut) et parle le protocole d'Ollama :
 *                GET  /                 « NKIa is running »
 *                GET  /api/version      {"version":"..."}
 *                GET  /api/tags         les modèles COMPLETS du magasin qu'un moteur sait calculer
 *                GET  /api/ps           rien de gardé en mémoire aujourd'hui (la liste est vide)
 *                POST /api/show         le manifeste et les capacités d'un modèle
 *                POST /api/generate     {model, prompt, system, stream, options} : NDJSON, « response » morceau par morceau
 *                POST /api/chat         {model, messages, stream, options}       : NDJSON, « message.content »
 *              Toute application qui parle déjà à Ollama parle à nos modèles en changeant seulement l'adresse (NkAIChat,
 *              le panneau IA du kit, NKCode, un script Python).
 *            - En démarrant, il ÉCRIT `<magasin de l'utilisateur>/service.txt` (adresse, pid) ; en s'arrêtant, il l'EFFACE.
 *              NkAIServiceAddress le lit et vérifie le pid : un service tué ne passe pas pour vivant.
 *            - Il s'arrête à la demande : Stop(), ou le fichier `<magasin>/service.stop` (`NKIa arreter`) qu'il guette.
 *            - LE CALCUL PASSE PAR UN MOTEUR REMPLAÇABLE (NkAIEngine) : pour chaque modèle, le premier moteur qui le « sait ».
 *                NkAITestEngine    une réponse FIXE, en morceaux : les bancs (aucun modèle chargé, aucune carte graphique) ;
 *                NkAIOllamaEngine   les modèles du magasin d'Ollama (moteur = ollama), relayés à Ollama par NkAIChat ;
 *                NkAICommandEngine nos modèles (moteur = nkinfer) : une commande réglée (`moteur.nkinfer = ` dans
 *                                   reglages.txt, ou NK_IA_MOTEUR_NKINFER), lancée à chaque demande (NKBoltTrain --repondre) ;
 *                                   (19/12/2026) OU RÉSIDENTE (`moteur.nkinfer.resident = `, NKBoltTrain
 *                                   --servir) : lancée une fois, elle GARDE le modèle chargé tant que le service vit.
 *              Un seul calcul à la fois (une carte graphique) ; les listes répondent pendant un calcul.
 *
 *          Contre-épreuves (NK_IA_MAGASIN_MUTATION) : service-garde-fichier (le fichier reste à l'arrêt), flux-entier (la
 *          réponse d'essai en un seul morceau), pid-ignore (un pid mort passe pour vivant), sans-repli (pas de repli NKIa sans
 *          service), resident-relance (le moteur résident relancé à chaque demande), resident-sans-reprise (un moteur résident
 *          mort sans répondre n'est pas relancé), resident-debut-de-ligne (« NKR » cherché en tête de ligne seulement) ; chacune
 *          doit faire rougir tests/test_service.cpp. (25/12/2026) resident-tue-relance (un moteur TUÉ entre deux
 *          demandes est relancé en silence au lieu d'une erreur nommée) : doit faire rougir tests/test_resident_killed.cpp.
 * @ingroup ConverseModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCONVERSE_NKCONVERSESERVICE_H__
#define __NKENTSEU_NKCONVERSE_NKCONVERSESERVICE_H__

#include "NKConverse/NkConverseProviders.h"
#include "NKContainers/Functional/NkFunction.h"
#include "NKCore/NkAtomic.h"
#include "NKNetwork/Transport/NkSocket.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"
#include "NKThreading/NkThread.h"
#include "NKTime/NkChrono.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

namespace nkentseu::converse {

	/** @brief Le port de notre service (Ollama : 11434 ; nous : 11488). */
	constexpr uint16 NK_AI_SERVICE_PORT = 11488u;

	// ═══════════════════════════════════════════════════════════════════════
	//  LA DEMANDE, telle que le service la passe au moteur
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @struct NkAIServiceMessage
	 * @brief Un message d'une demande au service : son rôle (system, user, assistant ou tool) et son contenu.
	 * @ingroup ConverseModule
	 */
	struct NkAIServiceMessage {
			NkString role; ///< system | user | assistant | tool
			NkString content; ///< le texte du message
	};

	/**
	 * @struct NkAIServiceRequest
	 * @brief Une demande telle que le service la passe au moteur : le modèle demandé, les messages et les options de
	 *        calcul.
	 * Options à 0 (jetons, contexte) ou négative (température) : la valeur du moteur ou du modèle s'applique.
	 * @ingroup ConverseModule
	 */
	struct NkAIServiceRequest {
			NkString model; ///< le nom DEMANDÉ (« ilyana », « ilyana:latest »)
			NkVector<NkAIServiceMessage> messages; ///< la conversation, dans l'ordre
			int32 tokens = 0;			///< options.num_predict ; 0 = celui du moteur
			int32 context = 0;			///< options.num_ctx ; 0 = celui du modèle
			float32 temperature = -1.f; ///< options.temperature ; < 0 = celle du moteur
	};

	/**
	 * @typedef NkAIOnChunk
	 * @brief Reçoit chaque morceau de la réponse ; rend FAUX pour arrêter (le client est parti, le service s'arrête).
	 */
	using NkAIOnChunk = nkentseu::NkFunction<bool(const NkString &)>;

	/**
	 * @class NkAIEngine
	 * @brief LE MOTEUR : qui calcule. Le service ne sait rien de la carte, des poids ni des gabarits.
	 * @ingroup ConverseModule
	 */
	class NkAIEngine {
		public:
			/// @brief Le destructeur virtuel : un moteur se détruit par son interface.
			virtual ~NkAIEngine() = default;
			/**
			 * @fn Name
			 * @brief Le nom court du moteur (« essai », « ollama », « commande »).
			 * @return une chaîne constante.
			 */
			virtual const char *Name() const = 0;
			/**
			 * @fn Knows
			 * @brief Dit si ce moteur sait calculer un modèle (d'après son champ « moteur = », un réglage
			 *        présent...).
			 * @param m le modèle du magasin.
			 * @return true si le moteur peut le calculer.
			 */
			virtual bool Knows(const NkAIModel &m) const = 0;
			/**
			 * @fn Generate
			 * @brief Calcule la réponse d'une demande, morceau par morceau.
			 * @param m le modèle à calculer.
			 * @param d la demande (messages et options).
			 * @param onChunk reçoit chaque morceau de texte ; rend false pour arrêter.
			 * @param error reçoit la raison d'un échec.
			 * @return false si rien n'a pu être calculé.
			 */
			virtual bool Generate(const NkAIModel &m, const NkAIServiceRequest &d, const NkAIOnChunk &onChunk,
								  NkString &error) = 0;
	};

	namespace servicedetail {
		/**
		 * @fn IsMutated
		 * @brief Dit si une contre-épreuve est demandée, par la même variable que le magasin
		 *        (NK_IA_MAGASIN_MUTATION).
		 * @param name le nom de la contre-épreuve.
		 * @return true si la variable vaut ce nom.
		 */
		inline bool IsMutated(const char *name) {
			return storedetail::Mutation(name);
		}

		/**
		 * @fn Last
		 * @brief Le contenu du dernier message d'un rôle donné.
		 * @param d la demande.
		 * @param role le rôle cherché.
		 * @return le contenu, ou une chaîne vide s'il n'y en a pas.
		 */
		inline NkString Last(const NkAIServiceRequest &d, const char *role) {
			for (usize i = d.messages.Size(); i > 0; --i)
				if (d.messages[i - 1].role == role)
					return d.messages[i - 1].content;
			return NkString();
		}

		/**
		 * @fn FormatInteger
		 * @brief Écrit un entier signé en décimal.
		 * @param v la valeur.
		 * @return le texte décimal de v.
		 */
		inline NkString FormatInteger(int64 v) {
			char b[32];
			snprintf(b, sizeof(b), "%lld", static_cast<long long>(v));
			return NkString(b);
		}

		/**
		 * @fn Fill
		 * @brief Remplace chaque occurrence d'un trou par une valeur.
		 * @param s le texte à modifier sur place.
		 * @param hole le motif à remplacer.
		 * @param val le texte mis à sa place.
		 */
		inline void Fill(NkString &s, const char *hole, const NkString &val) {
			const NkString::SizeType lt = static_cast<NkString::SizeType>(strlen(hole));
			NkString::SizeType pos = 0;
			for (;;) {
				const NkString::SizeType i = s.Find(hole, pos);
				if (i == NkString::npos)
					break;
				s.Replace(i, lt, val.CStr());
				pos = i + val.Length();
			}
		}

		/**
		 * @fn SingleLine
		 * @brief Met un texte sur une ligne : les sauts de ligne deviennent des espaces, « | » devient « / », les
		 *        bords sont nettoyés.
		 * La barre est le séparateur de NKBoltTrain.
		 * @param t le texte.
		 * @return le texte sur une ligne.
		 */
		inline NkString SingleLine(const NkString &t) {
			NkString o;
			for (NkString::SizeType i = 0; i < t.Length(); ++i) {
				const char c = t[i];
				if (c == '\r')
					continue;
				o.Append(c == '\n' ? ' ' : (c == '|' ? '/' : c));
			}
			o.Trim();
			return o;
		}

		/**
		 * @fn Now
		 * @brief L'heure UTC au format d'Ollama (« created_at », par exemple « 2026-12-24T14:05:00Z »).
		 * @return l'heure écrite.
		 */
		inline NkString Now() {
			const time_t t = ::time(nullptr); // « time » seul désigne l'espace nkentseu::time
			struct tm g;
			memset(&g, 0, sizeof(g));
#if defined(_WIN32)
			(void)gmtime_s(&g, &t);
#else
			(void)gmtime_r(&t, &g);
#endif
			char b[40];
			snprintf(b, sizeof(b), "%04d-%02d-%02dT%02d:%02d:%02dZ", g.tm_year + 1900, g.tm_mon + 1, g.tm_mday,
					 g.tm_hour, g.tm_min, g.tm_sec);
			return NkString(b);
		}
	} // namespace servicedetail

	// ═══════════════════════════════════════════════════════════════════════
	//  LES MOTEURS
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @class NkAITestEngine
	 * @brief LE MOTEUR D'ESSAI : une réponse FIXE (« Réponse d'essai de <modèle>, sans modèle chargé. »), un morceau
	 * par mot, pour que le flux se voie. Aucun poids lu, aucune carte. C'est un INSTRUMENT de banc, pas un bouchon de
	 * confort : il prouve toute la chaîne (service, protocole, flux, repli) de façon reproductible. Condition de
	 * retrait : aucune.
	 * @ingroup ConverseModule
	 */
	class NkAITestEngine final : public NkAIEngine {
		public:
			NkAtomicUInt32 calls{0u}; ///< combien de fois Generate a été appelé (les bancs le lisent)

			/**
			 * @fn Text
			 * @brief La réponse fixe du moteur d'essai pour un modèle.
			 * @param m le modèle.
			 * @return « Réponse d'essai de <nom complet>, sans modèle chargé. »
			 */
			static NkString Text(const NkAIModel &m) {
				return NkString("Réponse d'essai de ") + m.FullName() + ", sans modèle chargé.";
			}

			/// @brief Le nom court du moteur : « essai ».
			const char *Name() const override {
				return "essai";
			}

			/// @brief Le moteur d'essai répond pour tout modèle : rend toujours vrai.
			bool Knows(const NkAIModel &) const override {
				return true;
			}

			/// @brief Envoie la réponse fixe (Text), un morceau par mot ; s'arrête si onChunk rend faux.
			bool Generate(const NkAIModel &m, const NkAIServiceRequest &, const NkAIOnChunk &onChunk,
						  NkString &) override {
				(void)calls.FetchAdd(1u);
				const NkString t = Text(m);
				if (servicedetail::IsMutated("flux-entier")) {
					(void)onChunk(t);
					return true;
				}
				NkString::SizeType a = 0;
				for (NkString::SizeType i = 1; i <= t.Length(); ++i)
					if (i == t.Length() || t[i] == ' ') {
						if (!onChunk(t.SubStr(a, i - a)))
							return true;
						a = i;
					}
				return true;
			}
	};

	/**
	 * @class NkAIOllamaEngine
	 * @brief LE RELAIS VERS OLLAMA : un modèle du magasin d'Ollama (moteur = ollama) est calculé par Ollama lui-même,
	 * par le client de production (NkAIChat). Adresse : `address`, sinon NK_IA_OLLAMA, sinon http://127.0.0.1:11434.
	 * @ingroup ConverseModule
	 */
	class NkAIOllamaEngine final : public NkAIEngine {
		public:
			NkString address; ///< l'adresse d'Ollama ; vide = NK_IA_OLLAMA ou l'adresse locale

			/**
			 * @fn Address
			 * @brief L'adresse du service Ollama qui calcule : le champ adresse, sinon NK_IA_OLLAMA, sinon
			 *        http://127.0.0.1:11434.
			 * @return l'adresse.
			 */
			NkString Address() const {
				if (!address.Empty())
					return address;
				const char *e = env::GetEnvVar("NK_IA_OLLAMA");
				return (e && *e) ? NkString(e) : NkString("http://127.0.0.1:11434");
			}

			/// @brief Le nom court du moteur : « ollama ».
			const char *Name() const override {
				return "ollama";
			}

			/// @brief Vrai pour un modèle dont le moteur déclaré est « ollama ».
			bool Knows(const NkAIModel &m) const override {
				return m.engine == "ollama";
			}

			/// @brief Relaie la demande à Ollama par NkAIChat et rend sa réponse morceau par morceau.
			bool Generate(const NkAIModel &m, const NkAIServiceRequest &d, const NkAIOnChunk &onChunk,
						  NkString &error) override {
				NkProviderSettings r;
				r.id = NkString("ollama-relais");
				r.kind = NkProviderKind::NK_ProviderKind_Ollama;
				r.address = Address();
				r.model = m.FullName();
				if (d.context > 0)
					r.context = d.context;
				if (d.tokens > 0)
					r.maxOutput = d.tokens;
				if (d.temperature >= 0.f)
					r.temperature = d.temperature;
				NkAIRequest q;
				q.nativeTools = false;
				for (usize i = 0; i < d.messages.Size(); ++i) {
					NkAIMessage x;
					const NkString &ro = d.messages[i].role;
					x.role = ro == "system"		 ? NkAIRole::NK_AIRole_System
							 : ro == "assistant" ? NkAIRole::NK_AIRole_Assistant
							 : ro == "tool"		 ? NkAIRole::NK_AIRole_Tool
												 : NkAIRole::NK_AIRole_User;
					x.text = d.messages[i].content;
					q.messages.PushBack(x);
				}
				NkAIResponse resp;
				bool keepGoing = true;
				NkAtomicBool cancel{false};
				const bool ok = NkAIChat(
					r, NkString(), q, resp,
					[&](const NkString &t) {
						if (keepGoing && !onChunk(t)) {
							keepGoing = false;
							cancel.Store(true);
						}
					},
					&cancel);
				if (!ok && keepGoing) {
					error = NkString("Ollama (") + r.address + ") : " + resp.error;
					return false;
				}
				return true;
			}
	};

	/// @brief (19/12/2026) LE PROCESSUS RÉSIDENT : une commande lancée UNE fois, reliée par deux tuyaux (son
	/// entrée et sa sortie standard), gardée tant que son propriétaire vit. Le propriétaire meurt (ou Stop) :
	/// l'entrée du moteur se ferme et il s'arrête de lui-même ; l'objet job « tuer à la fermeture » le garantit même si
	/// le service est tué. Seuls les deux bouts de tuyau passent à l'enfant (jamais les sockets du service). Windows
	/// seulement : ailleurs Start refuse, et la commande d'une demande sert comme avant.
	class NkAIResidentProcess {
		public:
			/// @brief Un processus résident vide : rien n'est lancé avant Start.
			NkAIResidentProcess() = default;

			/// @brief Arrête le processus s'il tourne (voir Stop).
			~NkAIResidentProcess() {
				Stop();
			}

			/// @brief Non copiable : un seul propriétaire par processus.
			NkAIResidentProcess(const NkAIResidentProcess &) = delete;
			/// @brief Non copiable : un seul propriétaire par processus.
			NkAIResidentProcess &operator=(const NkAIResidentProcess &) = delete;

			/// @brief La ligne de commande du processus en marche (vide s'il n'y en a pas).
			const NkString &Line() const {
				return mLine;
			}

			/// @brief Combien de fois un processus a été lancé (les bancs : une seule fois pour plusieurs demandes).
			uint32 Lancements() const {
				return mLancements;
			}

			/// @brief Vrai si le processus tourne encore (toujours faux hors Windows).
			bool IsAlive() const {
#if defined(_WIN32)
				return mProcess && WaitForSingleObject(mProcess, 0) == WAIT_TIMEOUT;
#else
				return false;
#endif
			}

			/// @brief (25/12/2026) Vrai si le processus lancé par Start s'est arrêté SEUL depuis (tué, planté,
			/// ou --inactif), sans que Stop l'ait demandé ; `code` reçoit son code de sortie (0 : arrêt voulu,
			/// --inactif). `waitMs` : combien attendre sa fin (un processus qui tenait la carte finit lentement après
			/// sa mort).
			bool ExitedOnItsOwn(uint32 &code, uint32 waitMs = 0u) const {
				code = 0u;
#if defined(_WIN32)
				DWORD c = 0;
				if (!mProcess || WaitForSingleObject(mProcess, waitMs) != WAIT_OBJECT_0 ||
					!GetExitCodeProcess(mProcess, &c))
					return false;
				code = static_cast<uint32>(c);
				return true;
#else
				return false;
#endif
			}

			/// @brief Lance la commande `line` (après avoir arrêté l'ancien processus), reliée par deux tuyaux.
			/// @param line la ligne de commande.
			/// @param error reçoit la raison d'un refus.
			/// @return vrai si le processus est lancé ; faux hors Windows ou si le système refuse.
			bool Start(const NkString &line, NkString &error) {
				Stop();
#if defined(_WIN32)
				SECURITY_ATTRIBUTES sa;
				memset(&sa, 0, sizeof(sa));
				sa.nLength = sizeof(sa);
				sa.bInheritHandle = TRUE;
				HANDLE childInput = nullptr, input = nullptr, output = nullptr, childOutput = nullptr;
				if (!CreatePipe(&childInput, &input, &sa, 0) || !CreatePipe(&output, &childOutput, &sa, 0)) {
					Close(childInput);
					Close(input);
					error = NkString("tuyaux du moteur résident refusés par le système");
					return false;
				}
				(void)SetHandleInformation(input, HANDLE_FLAG_INHERIT, 0); // nos bouts restent à nous
				(void)SetHandleInformation(output, HANDLE_FLAG_INHERIT, 0);
				// Seuls les deux bouts de l'enfant passent : la liste d'héritage (sinon toute poignée héritable du
				// service, ses sockets compris, vivrait aussi dans l'enfant).
				HANDLE herites[2] = {childInput, childOutput};
				SIZE_T size = 0;
				(void)InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
				uint8 *attributes = new uint8[size > 0 ? size : 1];
				LPPROC_THREAD_ATTRIBUTE_LIST list = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(attributes);
				bool ok = InitializeProcThreadAttributeList(list, 1, 0, &size) != 0;
				ok = ok && UpdateProcThreadAttribute(list, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, herites,
													 sizeof(herites), nullptr, nullptr) != 0;
				const int n = MultiByteToWideChar(CP_UTF8, 0, line.CStr(), -1, nullptr, 0);
				wchar_t *w = new wchar_t[static_cast<usize>(n > 0 ? n : 1)];
				w[0] = 0;
				if (n > 0)
					(void)MultiByteToWideChar(CP_UTF8, 0, line.CStr(), -1, w, n);
				STARTUPINFOEXW si;
				PROCESS_INFORMATION pi;
				memset(&si, 0, sizeof(si));
				memset(&pi, 0, sizeof(pi));
				si.StartupInfo.cb = sizeof(si);
				si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
				si.StartupInfo.hStdInput = childInput;
				si.StartupInfo.hStdOutput = childOutput;
				si.StartupInfo.hStdError = childOutput;
				si.lpAttributeList = list;
				// Suspendu le temps d'entrer dans le job : aucun instant où il pourrait survivre au service.
				ok = ok && n > 0 &&
					 CreateProcessW(nullptr, w, nullptr, nullptr, TRUE,
									CREATE_NO_WINDOW | CREATE_SUSPENDED | EXTENDED_STARTUPINFO_PRESENT, nullptr,
									nullptr, &si.StartupInfo, &pi) != 0;
				DeleteProcThreadAttributeList(list);
				delete[] attributes;
				delete[] w;
				Close(childInput);
				Close(childOutput);
				if (!ok) {
					Close(input);
					Close(output);
					error = NkString("le moteur résident n'a pas pu être lancé : ") + line;
					return false;
				}
				mJob = CreateJobObjectW(nullptr, nullptr);
				if (mJob) {
					JOBOBJECT_EXTENDED_LIMIT_INFORMATION li;
					memset(&li, 0, sizeof(li));
					li.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
					(void)SetInformationJobObject(mJob, JobObjectExtendedLimitInformation, &li, sizeof(li));
					(void)AssignProcessToJobObject(mJob, pi.hProcess);
				}
				(void)ResumeThread(pi.hThread);
				CloseHandle(pi.hThread);
				mProcess = pi.hProcess;
				mInput = input;
				mOutput = output;
				mLine = line;
				mStart = mEnd = 0;
				++mLancements;
				return true;
#else
				(void)line;
				error = NkString("moteur résident : Windows seulement pour l'instant");
				return false;
#endif
			}

			/// @brief Écrit `text` sur l'entrée du processus ; faux s'il ne la lit plus.
			bool Write(const NkString &text) {
#if defined(_WIN32)
				const char *p = text.CStr();
				DWORD rest = static_cast<DWORD>(text.Length());
				while (mInput && rest > 0) {
					DWORD written = 0;
					if (!WriteFile(mInput, p, rest, &written, nullptr) || written == 0)
						return false;
					p += written;
					rest -= written;
				}
				return mInput != nullptr;
#else
				(void)text;
				return false;
#endif
			}

			/// @brief Une ligne de sa sortie, sans son retour ; faux s'il s'est arrêté.
			bool ReadLine(NkString &line) {
				line = NkString();
#if defined(_WIN32)
				for (;;) {
					if (mStart >= mEnd) {
						DWORD read = 0;
						if (!mOutput ||
							!ReadFile(mOutput, mBuffer, static_cast<DWORD>(sizeof(mBuffer)), &read, nullptr) ||
							read == 0)
							return false;
						mStart = 0;
						mEnd = static_cast<int32>(read);
					}
					const char c = mBuffer[mStart++];
					if (c == '\n')
						return true;
					if (c != '\r')
						line.Append(c);
				}
#else
				return false;
#endif
			}

			/// @brief Ferme son entrée (il s'arrête de lui-même), l'attend dix secondes, sinon l'arrête ; le job ferme le
			/// reste.
			void Stop() {
#if defined(_WIN32)
				Close(mInput);
				if (mProcess) {
					if (WaitForSingleObject(mProcess, 10000) == WAIT_TIMEOUT)
						(void)TerminateProcess(mProcess, 1); // c'est NOTRE enfant : lancé par Start
					Close(mProcess);
				}
				Close(mOutput);
				Close(mJob);
#endif
				mLine = NkString();
				mStart = mEnd = 0;
			}

		private:
#if defined(_WIN32)
			static void Close(HANDLE &h) {
				if (h)
					CloseHandle(h);
				h = nullptr;
			}

			HANDLE mProcess = nullptr, mJob = nullptr, mInput = nullptr, mOutput = nullptr;
#endif
			NkString mLine;
			char mBuffer[4096] = {};
			int32 mStart = 0, mEnd = 0;
			uint32 mLancements = 0;
	};

	/**
	 * @class NkAICommandEngine
	 * @brief Moteur par commande : nos modèles (moteur = nkinfer aujourd'hui) calculés par un programme lancé à chaque
	 *        demande, d'après un gabarit à trous ({invite}, {sortie}, {poids}, {modele}...).
	 * @ingroup ConverseModule
	 * @note Explication longue (gabarit, trous, formats « texte » et « questions ») :
	 *       Docs/reference/fr/NKConverse/NkAICommandEngine.md.
	 */
	/// @note (19/12/2026) LE MODE RÉSIDENT (format « questions » seulement) : `resident`, sinon
	///   NK_IA_MOTEUR_<MOTEUR>_RESIDENT, sinon `moteur.<moteur>.resident = ` : une commande (trous {poids},
	///   {adaptateur}, {modele}, {contexte}) lancée UNE fois (NKBoltTrain --servir), qui garde le modèle chargé tant
	///   que le service vit. Chaque demande lui part en une ligne « @<tokens> 1 | fr | discuter | ... » ; elle rend «
	///   NKR 1| <réponse> » ou « NKE <raison> ». Un autre modèle demandé : l'ancien moteur s'arrête, le nouveau
	///   démarre.
	class NkAICommandEngine final : public NkAIEngine {
		public:
			NkString engine = NkString("nkinfer"); ///< le moteur déclaré des modèles que ce moteur calcule
			NkString commandTemplate;			   ///< le gabarit à trous ; vide = le réglage du moteur
			NkString format;					   ///< « texte » ou « questions » ; vide = le réglage du moteur
			NkString resident;					   ///< la commande résidente ; vide = le réglage du moteur

			/**
			 * @fn Setting
			 * @brief Lit un réglage du moteur : la variable NK_IA_MOTEUR_<MOTEUR>[_<SUFFIXE>], sinon
			 *        « moteur.<moteur>[.<suffixe>] » du magasin.
			 * @param suffix le suffixe du réglage (vide pour le gabarit lui-même).
			 * @return la valeur, ou une chaîne vide.
			 */
			NkString Setting(const char *suffix) const {
				NkString e("NK_IA_MOTEUR_");
				for (NkString::SizeType i = 0; i < engine.Length(); ++i) {
					const char c = engine[i];
					e.Append((c >= 'a' && c <= 'z') ? static_cast<char>(c - 'a' + 'A') : c);
				}
				NkString r("moteur.");
				r.Append(engine);
				if (*suffix) {
					e.Append("_");
					e.Append(suffix);
					r.Append(".");
					// (19/12/2026) La clé de reglages.txt en minuscules (« moteur.nkinfer.format = », comme
					// le dit la documentation) : « FORMAT » tel quel ne trouvait jamais la ligne, et le format
					// retombait sur « texte ».
					for (const char *s = suffix; *s; ++s)
						r.Append((*s >= 'A' && *s <= 'Z') ? static_cast<char>(*s - 'A' + 'a') : *s);
				}
				const char *v = env::GetEnvVar(e.CStr());
				if (v && *v)
					return NkString(v);
				return NkAIStoreSetting(r.CStr());
			}

			/**
			 * @fn Template
			 * @brief Le gabarit de la commande : le champ gabarit, sinon le réglage du moteur.
			 * @return le gabarit, ou une chaîne vide.
			 */
			NkString Template() const {
				return commandTemplate.Empty() ? Setting("") : commandTemplate;
			}

			/**
			 * @fn Format
			 * @brief Le format d'échange avec la commande : « texte » (par défaut) ou « questions » (NKBoltTrain
			 *        --repondre).
			 * @return le format.
			 */
			NkString Format() const {
				if (!format.Empty())
					return format;
				const NkString f = Setting("FORMAT");
				return f.Empty() ? NkString("texte") : f;
			}

			/// @brief La commande du moteur résident, vide sans mode résident (ou hors du format « questions »).
			NkString Resident() const {
				if (Format() != "questions")
					return NkString();
				return resident.Empty() ? Setting("RESIDENT") : resident;
			}

			/// @brief Le processus résident (les bancs : combien de lancements, est-il vivant).
			const NkAIResidentProcess &Process() const {
				return mResident;
			}

			/// @brief Le nom court du moteur : « commande ».
			const char *Name() const override {
				return "commande";
			}

			/// @brief Vrai pour un modèle de ce moteur, si un gabarit ou une commande résidente est réglé.
			bool Knows(const NkAIModel &m) const override {
				return m.engine == engine && (!Template().Empty() || !Resident().Empty());
			}

			/**
			 * @fn Questions
			 * @brief L'invite au format de NKBoltTrain --repondre, sur une ligne.
			 * L'échange d'avant (question, réponse) précède la dernière question, séparé par « => ».
			 * @param d la demande.
			 * @return la ligne à envoyer.
			 */
			static NkString Questions(const NkAIServiceRequest &d) {
				using namespace servicedetail;
				NkString q;
				// L'échange d'avant (question, réponse) s'il existe : « q => r => q ».
				usize u = d.messages.Size();
				while (u > 0 && d.messages[u - 1].role != "user")
					--u;
				if (u >= 3 && d.messages[u - 2].role == "assistant" && d.messages[u - 3].role == "user") {
					q.Append(SingleLine(d.messages[u - 3].content));
					q.Append(" => ");
					q.Append(SingleLine(d.messages[u - 2].content));
					q.Append(" => ");
				}
				q.Append(SingleLine(Last(d, "user")));
				return NkString("1 | fr | discuter | ") + q + "\n";
			}

			/**
			 * @fn ReadQuestions
			 * @brief Lit la réponse de NKBoltTrain (« 1 | <réponse> », sauts de ligne échappés en « \n ») ; seule la
			 *        première ligne compte.
			 * @param output la sortie de la commande.
			 * @return la réponse, ou une chaîne vide si la sortie n'a pas cette forme.
			 */
			static NkString ReadQuestions(const NkString &output) {
				const NkString::SizeType b = output.Find("| ");
				if (b == NkString::npos)
					return NkString();
				NkString o;
				for (NkString::SizeType i = b + 2; i < output.Length(); ++i) {
					const char c = output[i];
					if (c == '\\' && i + 1 < output.Length() && output[i + 1] == 'n') {
						o.Append('\n');
						++i;
					} else if (c == '\n' || c == '\r') {
						break; // une seule réponse demandée : la première ligne
					} else {
						o.Append(c);
					}
				}
				o.Trim();
				return o;
			}

			/**
			 * @fn Transcription
			 * @brief La conversation en texte (format « texte ») : le message seul s'il n'y en a qu'un, sinon « rôle
			 *        : contenu » par message.
			 * @param d la demande.
			 * @return le texte à envoyer.
			 */
			static NkString Transcription(const NkAIServiceRequest &d) {
				if (d.messages.Size() == 1)
					return d.messages[0].content;
				NkString t;
				for (usize i = 0; i < d.messages.Size(); ++i) {
					t.Append(d.messages[i].role);
					t.Append(" : ");
					t.Append(d.messages[i].content);
					t.Append("\n\n");
				}
				return t;
			}

			/// @brief Calcule la réponse par la commande du gabarit, ou par le moteur résident s'il est réglé.
			bool Generate(const NkAIModel &m, const NkAIServiceRequest &d, const NkAIOnChunk &onChunk,
						  NkString &error) override {
				using namespace servicedetail;
				NkString weights, adapter;
				if (const NkAIModelFile *f = m.File("poids"))
					weights = f->resolved;
				if (m.format == "adaptateur") {
					if (const NkAIModelFile *a = m.File("adaptateur"))
						adapter = a->resolved;
					NkVector<NkAIModel> ms;
					NkAISearchModels(ms);
					const int32 b = NkAIFindModel(ms, m.base.CStr());
					if (b < 0 || !ms[static_cast<usize>(b)].full) {
						error =
							NkString("la base « ") + m.base + " » de " + m.FullName() + " est absente ou incomplète";
						return false;
					}
					if (const NkAIModelFile *bp = ms[static_cast<usize>(b)].File("poids"))
						weights = bp->resolved;
				}
				const NkString context = FormatInteger(d.context > 0 ? d.context : (m.context > 0 ? m.context : 4096));
				NkString r = Resident();
				if (!r.Empty()) {
					Fill(r, "{poids}", weights);
					Fill(r, "{adaptateur}", adapter);
					Fill(r, "{modele}", m.FullName());
					Fill(r, "{contexte}", context);
					return GenerateResident(r, d, onChunk, error);
				}
				NkString g = Template();
				if (g.Empty()) {
					error = NkString("aucune commande pour le moteur « ") + engine + " » (moteur." + engine +
							" = ... dans reglages.txt)";
					return false;
				}
				Fill(g, "{poids}", weights);
				Fill(g, "{adaptateur}", adapter);
				Fill(g, "{modele}", m.FullName());
				Fill(g, "{tokens}", FormatInteger(d.tokens > 0 ? d.tokens : 256));
				Fill(g, "{contexte}", context);
				const bool questions = Format() == "questions";
				NkConverseRequest req;
				req.prompt = questions ? Questions(d) : Transcription(d);
				NkConverseBackendProcess p;
				p.name = NkString("nkia-") + engine;
				p.commandTemplate = g;
				p.promptPath = transportdetail::TemporaryFile("nkia_invite.txt");
				p.outputPath = transportdetail::TemporaryFile("nkia_sortie.txt");
				NkConverseReply out;
				const bool ok = p.Complete(req, out);
				NkFile::Delete(p.promptPath.CStr());
				NkFile::Delete(p.outputPath.CStr());
				if (!ok) {
					error = out.error;
					return false;
				}
				const NkString text = questions ? ReadQuestions(out.text) : out.text;
				if (text.Empty()) {
					error = NkString("le moteur « ") + engine + " » a rendu une réponse vide";
					return false;
				}
				(void)onChunk(text);
				return true;
			}

		private:
			NkAIResidentProcess mResident;

			/// @brief Une demande au moteur résident `line` (lancé s'il ne vit pas, relancé si la commande a changé). Le
			/// moteur peut s'être arrêté de lui-même (--inactif : il rend la carte) juste avant la demande : s'il meurt
			/// sans rien répondre, il est relancé UNE fois et la demande lui est redonnée.
			bool GenerateResident(const NkString &line, const NkAIServiceRequest &d, const NkAIOnChunk &onChunk,
								  NkString &error) {
				using namespace servicedetail;
				if (IsMutated("resident-relance")) // contre-épreuve : un lancement par demande, comme avant
					mResident.Stop();
				const NkString request =
					NkString("@") + FormatInteger(d.tokens > 0 ? d.tokens : 256) + " " + Questions(d);
				const int32 essais = IsMutated("resident-sans-reprise") ? 1 : 2; // contre-épreuve : aucune reprise
				// (25/12/2026) LE MOTEUR TUÉ ENTRE DEUX DEMANDES. Arrêté seul avec un code NON NUL (tué,
				// planté), il n'est plus relancé en silence : CETTE demande reçoit une erreur nommée, tout de suite, et
				// la suivante le relance. Le code 0 (--inactif : il a rendu la carte) garde la relance silencieuse
				// d'avant. Contre-épreuve : resident-tue-relance (la relance silencieuse, aussi pour un moteur tué).
				uint32 code = 0u;
				if (line == mResident.Line() && mResident.ExitedOnItsOwn(code) && code != 0u &&
					!IsMutated("resident-tue-relance")) {
					mResident.Stop();
					error = NkString("le moteur résident « ") + engine + " » s'est arrêté (code " +
							FormatInteger(static_cast<int64>(code)) +
							") depuis la demande précédente : tué ou planté ; il sera relancé à la prochaine demande";
					return false;
				}
				for (int32 attempt = 0; attempt < essais; ++attempt) {
					if ((!mResident.IsAlive() || mResident.Line() != line) && !mResident.Start(line, error))
						return false;
					NkString l;
					const bool written = mResident.Write(request);
					while (written && mResident.ReadLine(l)) {
						// Cherchées DANS la ligne : le journal du moteur passe par un autre tampon et peut laisser un
						// début de ligne devant (vu le 19/12 : « [INF] [defréponse : ... »).
						NkString::SizeType r = l.Find("NKR "), e = l.Find("NKE ");
						if (IsMutated("resident-debut-de-ligne")) { // contre-épreuve : en tête de ligne seulement
							r = l.StartsWith("NKR ") ? 0 : NkString::npos;
							e = l.StartsWith("NKE ") ? 0 : NkString::npos;
						}
						if (r != NkString::npos) {
							const NkString text = ReadQuestions(l.SubStr(r + 4));
							if (text.Empty()) {
								error = NkString("le moteur « ") + engine + " » a rendu une réponse vide";
								return false;
							}
							(void)onChunk(text);
							return true;
						}
						if (e != NkString::npos) {
							error = NkString("le moteur résident « ") + engine + " » : " + l.SubStr(e + 4);
							if (!mResident.IsAlive())
								mResident.Stop();
							return false;
						}
						// toute autre ligne est son journal (chargement, temps) : ignorée
					}
					// (25/12/2026) MORT PENDANT LA DEMANDE. Un moteur tué juste avant (il tenait la carte et
					// finissait encore) meurt ici, sans répondre : avec un code non nul, c'est la même erreur nommée
					// qu'en tête ; la relance silencieuse reste pour le code 0 (--inactif). Mesuré au banc réel du
					// 25/12 05:02 : tué 1 s avant la question, il avait été relancé en silence.
					uint32 exitCode = 0u;
					if (mResident.ExitedOnItsOwn(exitCode, 3000u) && exitCode != 0u &&
						!IsMutated("resident-tue-relance")) {
						mResident.Stop();
						error = NkString("le moteur résident « ") + engine + " » s'est arrêté (code " +
								FormatInteger(static_cast<int64>(exitCode)) +
								") pendant la demande : tué ou planté ; il sera relancé à la prochaine demande";
						return false;
					}
					mResident.Stop(); // mort sans répondre : relancé au tour suivant
				}
				error = NkString("le moteur résident « ") + engine + " » s'est arrêté avant de répondre : " + line;
				return false;
			}
	};

	// ═══════════════════════════════════════════════════════════════════════
	//  LE SERVICE
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @class NkAIService
	 * @brief Le service local de nos modèles (« NKIa servir ») : il parle le protocole d'Ollama sur 127.0.0.1.
	 * Chaque modèle complet du magasin est calculé par le premier moteur qui le sait. Le service écrit service.txt
	 * (adresse, pid) au démarrage et guette service.stop.
	 * @ingroup ConverseModule
	 */
	class NkAIService {
		public:
			/** @brief Les moteurs, dans l'ordre, NON possédés : le premier qui sait un modèle le calcule. */
			NkVector<NkAIEngine *> engines;
			/** @brief Vrai : service.txt est écrit dans le magasin de l'utilisateur, et service.stop y est guetté. */
			bool writeFile = true;
			/** @brief La version que rend GET /api/version. */
			NkString version = NkString("0.1.0");

			/// @brief Un service arrêté : rien n'écoute avant Start.
			NkAIService() = default;
			/// @brief Non copiable : le service possède son écoute et son fil.
			NkAIService(const NkAIService &) = delete;
			/// @brief Non copiable : le service possède son écoute et son fil.
			NkAIService &operator=(const NkAIService &) = delete;

			/// @brief Arrête le service s'il tourne (voir Stop).
			~NkAIService() {
				Stop();
			}

			/**
			 * @fn Start
			 * @brief Démarre l'écoute et le fil du service.
			 * @param port le port d'écoute ; 0 : le premier libre de 39480 à 39520 (pour les bancs).
			 * @param error reçoit la raison d'un refus.
			 * @return false si un autre service vivant a écrit service.txt, ou si le port est pris.
			 */
			bool Start(uint16 port, NkString &error) {
				Stop();
				if (writeFile) {
					NkString a;
					uint32 pid = 0u;
					if (NkAIReadServiceFile(a, pid) && pid != 0u && pid != NkAICurrentPid() && NkAIProcessAlive(pid)) {
						error = NkString("un service tourne déjà : ") + a + " (pid " +
								servicedetail::FormatInteger(pid) + ") ; « NKIa arreter » l'arrête";
						return false;
					}
				}
				(void)net::NkSocket::PlatformInit();
				const uint32 first = port ? port : 39480u;
				const uint32 last = port ? port : 39520u;
				for (uint32 p = first; p <= last; ++p) {
					if (mListener.Create(net::NkAddress::Loopback(static_cast<uint16>(p)),
										 net::NkSocket::Type::NK_Socket_TCP) != net::NkNetResult::NK_NetResult_OK)
						continue;
					if (mListener.Listen(16u) != net::NkNetResult::NK_NetResult_OK) {
						mListener.Close();
						continue;
					}
					(void)mListener.SetNonBlocking(true);
					mPort = static_cast<uint16>(p);
					break;
				}
				if (mPort == 0u) {
					error = port ? NkString("le port ") + servicedetail::FormatInteger(port) + " de 127.0.0.1 est pris"
								 : NkString("aucun port libre sur 127.0.0.1");
					return false;
				}
				if (writeFile) {
					const NkString u = NkAIUserStore();
					if (!NkDirectory::Exists(u.CStr()))
						(void)NkDirectory::CreateRecursive(u.CStr());
					const NkString stop = storedetail::Join(u, "service.stop");
					if (NkFile::Exists(stop.CStr()))
						NkFile::Delete(stop.CStr());
					const NkString t =
						NkString("# Écrit par NKIa servir à son démarrage, effacé à son arrêt.\nadresse = ") +
						Address() + "\npid = " + servicedetail::FormatInteger(NkAICurrentPid()) + "\n";
					if (!NkFile::WriteAllText(NkAIServiceFile().CStr(), t.CStr())) {
						error = NkString("service.txt non écrit dans ") + u;
						mListener.Close();
						mPort = 0u;
						return false;
					}
				}
				mStop.Store(false);
				mStopRequested.Store(false);
				mThread = new threading::NkThread([this](void *) {
					// Le fil du service tourne sur sa boucle.
					Loop();
				});
				return true;
			}

			/**
			 * @fn Stop
			 * @brief Arrête l'écoute, attend les demandes en cours (elles s'arrêtent au morceau suivant), efface
			 * service.txt (s'il est le sien) et service.stop.
			 */
			void Stop() {
				mStop.Store(true);
				if (mThread) {
					mThread->Join();
					delete mThread;
					mThread = nullptr;
				}
				Collect(true);
				mListener.Close();
				if (mPort != 0u && writeFile && !servicedetail::IsMutated("service-garde-fichier")) {
					NkString a;
					uint32 pid = 0u;
					if (NkAIReadServiceFile(a, pid) && pid == NkAICurrentPid() && a == Address())
						NkFile::Delete(NkAIServiceFile().CStr());
					const NkString stop = storedetail::Join(NkAIUserStore(), "service.stop");
					if (NkFile::Exists(stop.CStr()))
						NkFile::Delete(stop.CStr());
				}
				mPort = 0u;
			}

			/**
			 * @fn IsRunning
			 * @brief Dit si le service tourne.
			 * @return true entre Demarrer et Arreter.
			 */
			bool IsRunning() const {
				return mThread != nullptr;
			}

			/**
			 * @fn Port
			 * @brief Le port d'écoute.
			 * @return le port, ou 0 si le service est arrêté.
			 */
			uint16 Port() const {
				return mPort;
			}

			/**
			 * @fn Address
			 * @brief L'adresse du service : « http://127.0.0.1:<port> ».
			 * @return l'adresse.
			 */
			NkString Address() const {
				return NkString("http://127.0.0.1:") + servicedetail::FormatInteger(mPort);
			}

			/**
			 * @fn StopRequested
			 * @brief Dit si le fichier service.stop a été vu (« NKIa arreter ») ; le propriétaire appelle alors
			 *        Stop().
			 * @return true si l'arrêt est demandé.
			 */
			bool StopRequested() const {
				return mStopRequested.Load();
			}

			/**
			 * @fn Conversations
			 * @brief Le nombre de conversations calculées (generate et chat).
			 * @return le compte.
			 */
			uint32 Conversations() const {
				return mConversations.Load();
			}

			/**
			 * @fn Models
			 * @brief Les modèles que ce service sait calculer : complets dans le magasin, et sus par un moteur.
			 * @param out vidé, puis reçoit les modèles.
			 */
			void Models(NkVector<NkAIModel> &out) const {
				out.Clear();
				NkVector<NkAIModel> ms;
				NkAISearchModels(ms);
				for (usize i = 0; i < ms.Size(); ++i)
					if (ms[i].full && Engine(ms[i]))
						out.PushBack(ms[i]);
			}

			/**
			 * @fn Engine
			 * @brief Le moteur qui calcule un modèle : le premier de la liste qui le sait.
			 * @param m le modèle.
			 * @return le moteur, ou nullptr si aucun ne le sait.
			 */
			NkAIEngine *Engine(const NkAIModel &m) const {
				for (usize i = 0; i < engines.Size(); ++i)
					if (engines[i] && engines[i]->Knows(m))
						return engines[i];
				return nullptr;
			}

		private:
			struct Connection {
					net::NkSocket s;
					threading::NkThread *thread = nullptr;
					NkAtomicBool finished{false};
			};

			net::NkSocket mListener;
			uint16 mPort = 0u;
			threading::NkThread *mThread = nullptr;
			NkAtomicBool mStop{false};
			NkAtomicBool mStopRequested{false};
			NkAtomicUInt32 mConversations{0u};
			threading::NkMutex mComputeLock; ///< un seul calcul à la fois (une carte graphique)
			NkVector<Connection *> mConnections;

			void Collect(bool all) {
				for (usize i = mConnections.Size(); i > 0; --i) {
					Connection *c = mConnections[i - 1];
					if (!all && !c->finished.Load())
						continue;
					if (c->thread) {
						c->thread->Join();
						delete c->thread;
					}
					delete c;
					mConnections.Erase(mConnections.Begin() + (i - 1));
				}
			}

			void Loop() {
				Connection *c = new Connection();
				uint32 turns = 0u;
				while (!mStop.Load()) {
					net::NkAddress from;
					if (mListener.Accept(c->s, from) == net::NkNetResult::NK_NetResult_OK && c->s.IsValid()) {
						(void)c->s.SetNonBlocking(false);
						Connection *x = c;
						x->thread = new threading::NkThread([this, x](void *) {
							Serve(x->s);
							x->s.Close();
							x->finished.Store(true);
						});
						mConnections.PushBack(x);
						c = new Connection();
						continue;
					}
					Collect(false);
					if (writeFile && (++turns % 50u) == 0u) {
						const NkString stop = storedetail::Join(NkAIUserStore(), "service.stop");
						if (NkFile::Exists(stop.CStr()))
							mStopRequested.Store(true);
					}
					NkChrono::Sleep(static_cast<int64>(5));
				}
				delete c;
			}

			// ── HTTP ──
			static bool Send(net::NkSocket &s, const NkString &t) {
				return t.Empty() ||
					   s.Send(t.CStr(), static_cast<uint32>(t.Length())) == net::NkNetResult::NK_NetResult_OK;
			}

			static void Reply(net::NkSocket &s, uint32 status, const char *type, const NkString &body) {
				char b[256];
				snprintf(b, sizeof(b),
						 "HTTP/1.1 %u %s\r\nContent-Type: %s\r\nContent-Length: %u\r\nConnection: close\r\n\r\n",
						 static_cast<unsigned>(status),
						 status == 200u ? "OK"
										: (status == 404u ? "Not Found" : (status == 400u ? "Bad Request" : "Error")),
						 type, static_cast<unsigned>(body.Length()));
				(void)Send(s, NkString(b));
				(void)Send(s, body);
			}

			static void Error(net::NkSocket &s, uint32 status, const NkString &message) {
				NkString j("{\"error\":");
				NkJsonString(message, j);
				j.Append("}");
				Reply(s, status, "application/json; charset=utf-8", j);
			}

			static bool StreamStart(net::NkSocket &s) {
				return Send(s, NkString("HTTP/1.1 200 OK\r\nContent-Type: application/x-ndjson\r\nTransfer-Encoding: "
										"chunked\r\nConnection: close\r\n\r\n"));
			}

			static bool Chunk(net::NkSocket &s, const NkString &d) {
				char b[24];
				snprintf(b, sizeof(b), "%X\r\n", static_cast<unsigned>(d.Length()));
				NkString m(b);
				m.Append(d);
				m.Append("\r\n");
				return Send(s, m);
			}

			static void StreamEnd(net::NkSocket &s) {
				(void)Send(s, NkString("0\r\n\r\n"));
			}

			static NkString Header(const NkString &headers, const char *name) {
				NkString low = headers;
				low.ToLower();
				NkString key("\r\n");
				key.Append(name);
				key.Append(":");
				const NkString::SizeType i = low.Find(key.CStr());
				if (i == NkString::npos)
					return NkString();
				const NkString::SizeType a = i + key.Length();
				const NkString::SizeType f = headers.Find("\r\n", a);
				NkString v = headers.SubStr(a, (f == NkString::npos ? headers.Length() : f) - a);
				v.Trim();
				return v;
			}

			// ── LE JSON D'OLLAMA ──
			static void Details(const NkAIModel &m, NkString &j) {
				j.Append("{\"parent_model\":");
				NkJsonString(m.base, j);
				j.Append(",\"format\":");
				NkJsonString(m.format == "adaptateur" ? NkString("gguf") : m.format, j);
				j.Append(",\"family\":");
				NkJsonString(m.architecture, j);
				j.Append(",\"families\":[");
				NkJsonString(m.architecture, j);
				j.Append("],\"parameter_size\":\"\",\"quantization_level\":\"\"}");
			}

			static int64 Size(const NkAIModel &m) {
				int64 s = 0;
				for (usize i = 0; i < m.files.Size(); ++i)
					s += m.files[i].size;
				return s;
			}

			/** @brief Une ligne du flux, ou la réponse entière (`fin`). */
			static NkString Line(bool chat, const NkString &model, const NkString &content, bool end, uint32 chunks,
								 int64 ns) {
				NkString l("{\"model\":");
				NkJsonString(model, l);
				l.Append(",\"created_at\":");
				NkJsonString(servicedetail::Now(), l);
				if (chat) {
					l.Append(",\"message\":{\"role\":\"assistant\",\"content\":");
					NkJsonString(content, l);
					l.Append("}");
				} else {
					l.Append(",\"response\":");
					NkJsonString(content, l);
				}
				if (!end) {
					l.Append(",\"done\":false}");
					return l;
				}
				l.Append(",\"done\":true,\"done_reason\":\"stop\",\"total_duration\":");
				l.Append(servicedetail::FormatInteger(ns));
				l.Append(",\"prompt_eval_count\":0,\"eval_count\":");
				l.Append(servicedetail::FormatInteger(chunks));
				l.Append("}");
				return l;
			}

			void Tags(net::NkSocket &s) const {
				NkVector<NkAIModel> ms;
				Models(ms);
				NkString j("{\"models\":[");
				const NkString when = servicedetail::Now();
				for (usize i = 0; i < ms.Size(); ++i) {
					const NkAIModel &m = ms[i];
					if (i)
						j.Append(',');
					j.Append("{\"name\":");
					NkJsonString(m.FullName(), j);
					j.Append(",\"model\":");
					NkJsonString(m.FullName(), j);
					j.Append(",\"modified_at\":");
					NkJsonString(when, j);
					j.Append(",\"size\":");
					j.Append(servicedetail::FormatInteger(Size(m)));
					j.Append(",\"digest\":");
					const NkAIModelFile *f = m.File(m.format == "adaptateur" ? "adaptateur" : "poids");
					NkJsonString(f ? f->hash : NkString(), j);
					j.Append(",\"details\":");
					Details(m, j);
					j.Append("}");
				}
				j.Append("]}");
				Reply(s, 200u, "application/json; charset=utf-8", j);
			}

			/**
			 * @brief Le modèle demandé : -1 et la réponse 404 (le texte d'Ollama, que NkAIChat reconnaît) s'il
			 *        manque.
			 */
			int32 Find(net::NkSocket &s, const NkString &name, NkVector<NkAIModel> &ms) const {
				NkAISearchModels(ms);
				const int32 i = NkAIFindModel(ms, name.CStr());
				if (i >= 0 && ms[static_cast<usize>(i)].full && Engine(ms[static_cast<usize>(i)]))
					return i;
				NkString e = NkString("model \"") + name + "\" not found, try pulling it first";
				if (i >= 0 && !ms[static_cast<usize>(i)].full)
					e = e + " (NKIa : incomplet, " + ms[static_cast<usize>(i)].pattern + ")";
				else if (i >= 0)
					e = e + " (NKIa : aucun moteur ne sait le calculer ; moteur = " + ms[static_cast<usize>(i)].engine +
						")";
				Error(s, 404u, e);
				return -1;
			}

			void Show(net::NkSocket &s, const NkJsonDoc &d) const {
				NkString name = d.TextOf(d.Root(), "model");
				if (name.Empty())
					name = d.TextOf(d.Root(), "name");
				NkVector<NkAIModel> ms;
				const int32 i = Find(s, name, ms);
				if (i < 0)
					return;
				const NkAIModel &m = ms[static_cast<usize>(i)];
				NkString j("{\"license\":");
				NkJsonString(m.licence, j);
				j.Append(",\"modelfile\":");
				NkJsonString(NkAIWriteManifest(m), j);
				j.Append(",\"parameters\":\"\",\"template\":\"\",\"details\":");
				Details(m, j);
				j.Append(",\"model_info\":{\"general.architecture\":");
				NkJsonString(m.architecture, j);
				j.Append("},\"capabilities\":[\"completion\"]}");
				Reply(s, 200u, "application/json; charset=utf-8", j);
			}

			void Compute(net::NkSocket &s, const NkJsonDoc &doc, bool chat) {
				const int32 r = doc.Root();
				NkAIServiceRequest d;
				d.model = doc.TextOf(r, "model");
				NkVector<NkAIModel> ms;
				const int32 i = Find(s, d.model, ms);
				if (i < 0)
					return;
				const NkAIModel &m = ms[static_cast<usize>(i)];
				if (chat) {
					const int32 tools = doc.Member(r, "tools");
					if (doc.IsArray(tools) && doc.Size(tools) > 0u) {
						// Le texte exact d'Ollama : l'hôte repasse alors aux outils décrits en texte.
						Error(s, 400u, NkString("registry.ollama.ai/library/") + d.model + " does not support tools");
						return;
					}
					const int32 msgs = doc.Member(r, "messages");
					for (uint32 k = 0; k < doc.Size(msgs); ++k) {
						const int32 x = doc.Element(msgs, k);
						NkAIServiceMessage e;
						e.role = doc.TextOf(x, "role", "user");
						e.content = doc.TextOf(x, "content");
						d.messages.PushBack(e);
					}
				} else {
					const NkString sys = doc.TextOf(r, "system"), prompt = doc.TextOf(r, "prompt");
					if (!sys.Empty()) {
						NkAIServiceMessage e;
						e.role = NkString("system");
						e.content = sys;
						d.messages.PushBack(e);
					}
					if (!prompt.Empty()) {
						NkAIServiceMessage e;
						e.role = NkString("user");
						e.content = prompt;
						d.messages.PushBack(e);
					}
				}
				const int32 opt = doc.Member(r, "options");
				d.tokens = static_cast<int32>(doc.Number(doc.Member(opt, "num_predict"), 0.0));
				d.context = static_cast<int32>(doc.Number(doc.Member(opt, "num_ctx"), 0.0));
				d.temperature = static_cast<float32>(doc.Number(doc.Member(opt, "temperature"), -1.0));
				const bool stream = doc.Boolean(doc.Member(r, "stream"), true);
				if (servicedetail::Last(d, "user").Empty()) {
					// Ollama : une demande vide CHARGE le modèle et rend « done » (done_reason « load »).
					NkString l = Line(chat, d.model, NkString(), true, 0u, 0);
					const NkString::SizeType p = l.Find("\"stop\"");
					if (p != NkString::npos)
						l.Replace(p, 6, "\"load\"");
					if (stream) {
						(void)StreamStart(s);
						(void)Chunk(s, l + "\n");
						StreamEnd(s);
					} else {
						Reply(s, 200u, "application/json; charset=utf-8", l);
					}
					return;
				}
				NkAIEngine *mo = Engine(m);
				NkString all, err;
				uint32 n = 0u;
				bool begun = false, cut = false;
				threading::NkLockGuard lock(mComputeLock);
				NkChrono h;
				const bool ok = mo->Generate(
					m, d,
					[&](const NkString &t) -> bool {
						if (mStop.Load())
							return false;
						++n;
						all.Append(t);
						if (!stream)
							return true;
						if (!begun)
							begun = StreamStart(s);
						if (!Chunk(s, Line(chat, d.model, t, false, 0u, 0) + "\n")) {
							cut = true;
							return false;
						}
						return true;
					},
					err);
				(void)mConversations.FetchAdd(1u);
				const int64 ns = static_cast<int64>(h.Elapsed().ToSeconds() * 1.0e9);
				if (!ok) {
					if (!begun) {
						Error(s, 500u, NkString("NKIa (moteur ") + mo->Name() + ") : " + err);
						return;
					}
					NkString e("{\"error\":");
					NkJsonString(err, e);
					e.Append("}\n");
					(void)Chunk(s, e);
					StreamEnd(s);
					return;
				}
				if (cut)
					return;
				if (stream) {
					if (!begun)
						(void)StreamStart(s);
					(void)Chunk(s, Line(chat, d.model, NkString(), true, n, ns) + "\n");
					StreamEnd(s);
				} else {
					Reply(s, 200u, "application/json; charset=utf-8", Line(chat, d.model, all, true, n, ns));
				}
			}

			void Serve(net::NkSocket &s) {
				// ── LIRE la requête : les en-têtes, puis Content-Length octets (64 Mio au plus) ──
				NkString raw;
				char buf[8192];
				NkString::SizeType headersEnd = NkString::npos;
				uint32 length = 0u;
				NkChrono clock;
				for (;;) {
					uint32 n = 0u;
					if (s.Recv(buf, sizeof(buf), n) != net::NkNetResult::NK_NetResult_OK || n == 0u)
						break;
					raw.Append(buf, static_cast<NkString::SizeType>(n));
					if (headersEnd == NkString::npos) {
						const NkString::SizeType p = raw.Find("\r\n\r\n");
						if (p != NkString::npos) {
							headersEnd = p + 4u;
							length = static_cast<uint32>(
								atoi(Header(NkString("\r\n") + raw.SubStr(0, p + 2), "content-length").CStr()));
						}
					}
					if (headersEnd != NkString::npos && raw.Length() - headersEnd >= length)
						break;
					if (clock.Elapsed().ToSeconds() > 10.0 || raw.Length() > 64u * 1024u * 1024u)
						break;
				}
				if (headersEnd == NkString::npos)
					return;
				const NkString body = raw.SubStr(headersEnd);
				const NkString::SizeType sp1 = raw.Find(' ');
				const NkString::SizeType sp2 = raw.Find(' ', sp1 + 1);
				if (sp1 == NkString::npos || sp2 == NkString::npos)
					return;
				const NkString method = raw.SubStr(0, sp1);
				NkString path = raw.SubStr(sp1 + 1, sp2 - sp1 - 1);
				const NkString::SizeType q = path.Find('?');
				if (q != NkString::npos)
					path = path.SubStr(0, q);

				if ((method == "GET" || method == "HEAD") && path == "/") {
					Reply(s, 200u, "text/plain; charset=utf-8", NkString("NKIa is running"));
					return;
				}
				if (method == "GET" && path == "/api/version") {
					NkString j("{\"version\":");
					NkJsonString(version, j);
					j.Append(",\"service\":\"NKIa\"}");
					Reply(s, 200u, "application/json; charset=utf-8", j);
					return;
				}
				if (method == "GET" && path == "/api/tags") {
					Tags(s);
					return;
				}
				if (method == "GET" && path == "/api/ps") {
					Reply(s, 200u, "application/json; charset=utf-8", NkString("{\"models\":[]}"));
					return;
				}
				const bool show = method == "POST" && path == "/api/show";
				const bool chat = method == "POST" && path == "/api/chat";
				const bool generate = method == "POST" && path == "/api/generate";
				if (!show && !chat && !generate) {
					Reply(s, 404u, "text/plain; charset=utf-8", NkString("404 page not found"));
					return;
				}
				NkJsonDoc d;
				NkString err;
				if (!d.Read(body, &err) || !d.IsObject(d.Root())) {
					Error(s, 400u, NkString("invalid JSON body: ") + err);
					return;
				}
				if (show)
					Show(s, d);
				else
					Compute(s, d, chat);
			}
	};

	// ═══════════════════════════════════════════════════════════════════════
	//  LANCER LE SERVICE (la première application qui en a besoin)
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @fn NkAILaunchService
	 * @brief Lance « NKIa servir » détaché (sans console, il survit à l'application) s'il ne tourne pas, puis attend
	 *        son adresse.
	 * @param error reçoit la raison d'un échec.
	 * @param pendingMs l'attente maximale de service.txt, en millisecondes.
	 * @return l'adresse du service, ou une chaîne vide si NKIa est introuvable ou muet.
	 */
	inline NkString NkAILaunchService(NkString &error, uint32 pendingMs = 5000u) {
		NkString a = NkAIServiceAddress();
		if (!a.Empty())
			return a;
		const NkString nkia = NkAINKIaCommand();
		if (nkia.Empty()) {
			error = NkString("la commande NKIa est introuvable (NK_IA_COMMANDE, ou NKIa à côté de l'application)");
			return NkString();
		}
#if defined(_WIN32)
		const NkString line = NkString("\"") + nkia + "\" servir";
		const int n = MultiByteToWideChar(CP_UTF8, 0, line.CStr(), -1, nullptr, 0);
		if (n <= 0) {
			error = NkString("ligne de commande illisible");
			return NkString();
		}
		wchar_t *w = new wchar_t[static_cast<usize>(n)];
		(void)MultiByteToWideChar(CP_UTF8, 0, line.CStr(), -1, w, n);
		STARTUPINFOW si;
		PROCESS_INFORMATION pi;
		memset(&si, 0, sizeof(si));
		si.cb = sizeof(si);
		memset(&pi, 0, sizeof(pi));
		const BOOL ok = CreateProcessW(nullptr, w, nullptr, nullptr, FALSE, CREATE_NO_WINDOW | CREATE_NEW_PROCESS_GROUP,
									   nullptr, nullptr, &si, &pi);
		delete[] w;
		if (!ok) {
			error = NkString("NKIa servir n'a pas pu être lancé : ") + line;
			return NkString();
		}
		CloseHandle(pi.hThread);
		CloseHandle(pi.hProcess);
#else
		const NkString line = NkString("\"") + nkia + "\" servir > /dev/null 2>&1 &";
		if (system(line.CStr()) != 0) {
			error = NkString("NKIa servir n'a pas pu être lancé : ") + line;
			return NkString();
		}
#endif
		NkChrono h;
		while (h.Elapsed().ToSeconds() * 1000.0 < static_cast<double>(pendingMs)) {
			a = NkAIServiceAddress();
			if (!a.Empty())
				return a;
			NkChrono::Sleep(static_cast<int64>(50));
		}
		error = NkString("NKIa servir lancé, mais service.txt n'est pas apparu");
		return NkString();
	}

} // namespace nkentseu::converse

#endif // __NKENTSEU_NKCONVERSE_NKCONVERSESERVICE_H__
