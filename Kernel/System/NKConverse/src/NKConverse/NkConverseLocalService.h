#pragma once
// -----------------------------------------------------------------------------
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Kernel/System/NKConverse/src/NKConverse/NkConverseLocalService.h
// @Brief   UN SERVICE LOCAL LANCÉ À LA DEMANDE : l'adresse (locale seulement), /health, le lancement DÉTACHÉ, et le
//          choix CARTE ou PROCESSEUR. Partagé par les oreilles (NkConverseTranscription.h) et la voix
//          (NkConverseSpeech.h) : un seul chemin, deux clients.
// @License Proprietary - All Rights Reserved (see LICENSE)
//
// (26/12/2026) Extrait de NkConverseTranscription.h (lot 1 des oreilles) quand la voix (lot 2) en a eu besoin : deux
// copies du lancement auraient fini par diverger.
//
// LA CARTE, AVEC REPLI (décision du 26/12 : « les oreilles tournent sur la carte, À CÔTÉ des autres et non en exclusif
// [...] Si la mémoire libre de la carte ne suffit pas, repli automatique sur le processeur, sans erreur pour
// l'utilisateur »). Quand le service ne répond pas, EnsureRunning :
//   1. lit la mémoire libre de la carte (nvidia-smi ; NK_CARD_FREE_MB la SIMULE pour les bancs ; inconnue = 0) ;
//   2. si une commande « carte » est réglée ET que la mémoire libre atteint son besoin (`cardNeedMb`), il la lance ;
//      si ce service meurt avant d'être prêt (la carte s'est remplie entre-temps), il passe à la commande processeur ;
//   3. sinon, la commande processeur. Aucune erreur pour l'utilisateur tant qu'une des deux voies répond.
//   `LaunchNote()` dit ce qui a été choisi et pourquoi (les bancs le lisent ; l'interface peut l'afficher).
//
// AUCUNE VOIX NE QUITTE LA MACHINE : l'adresse doit être 127.0.0.1, localhost ou [::1], sauf autorisation explicite
// (`remote`, réglée par chaque client).
//
// Contre-épreuves (variable de mutation du client) : distant-ouvert (la garde de l'adresse laisse tout passer),
// repli-ignore (la commande carte est lancée même quand la mémoire manque), repli-mort (le service de la carte mort
// n'est pas remplacé par celui du processeur) : chacune doit faire rougir tests/test_transcription.cpp.
// -----------------------------------------------------------------------------

// NkConverseTransport.h D'ABORD : il tire NkConverse.h, qui tient l'ordre winsock2.h puis windows.h pour tout le module.
#include "NKConverse/NkConverseTransport.h"
#include "NKConverse/NkConverseMagasin.h"
#include "NKContainers/String/NkString.h"
#include "NKPlatform/NkEnv.h"
#include "NKTime/NkChrono.h"

namespace nkentseu::converse {

	namespace localservicedetail {
		/// Le réglage : la variable d'environnement, sinon la clé de `<magasin>/reglages.txt`.
		inline NkString Setting(const char *envName, const char *key) {
			const NkString e = magasindetail::Env(envName);
			return e.Empty() ? NkIaReglageMagasin(key) : e;
		}
		inline bool Yes(const NkString &v) {
			return v == "1" || v == "oui" || v == "yes";
		}
		inline uint32 Digits(const NkString &s) {
			uint32 v = 0u;
			for (NkString::SizeType i = 0; i < s.Length() && s[i] >= '0' && s[i] <= '9'; ++i)
				v = v * 10u + static_cast<uint32>(s[i] - '0');
			return v;
		}
		/// L'hôte de l'adresse (« http://127.0.0.1:11489/x » -> « 127.0.0.1 », « http://[::1]:5/ » -> « ::1 »).
		inline NkString Host(const NkString &url) {
			NkString::SizeType p = url.Find("://");
			p = (p == NkString::npos) ? 0u : p + 3u;
			if (p < url.Length() && url[p] == '[') {
				const NkString::SizeType f = url.Find("]", p);
				return f == NkString::npos ? NkString() : url.SubStr(p + 1u, f - p - 1u);
			}
			NkString::SizeType e = p;
			while (e < url.Length() && url[e] != ':' && url[e] != '/')
				++e;
			NkString h = url.SubStr(p, e - p);
			h.ToLower();
			return h;
		}
		inline bool IsLoopback(const NkString &url) {
			const NkString h = Host(url);
			return h == "127.0.0.1" || h == "localhost" || h == "::1";
		}
	} // namespace localservicedetail

	/// La mémoire LIBRE de la carte, en Mo (la plus grande si plusieurs) ; 0 si on ne sait pas (pas de nvidia-smi).
	/// NK_CARD_FREE_MB la remplace (bancs : la carte « pleine » ou « libre », simulée).
	inline uint32 NkCardFreeMb() {
		const NkString sim = magasindetail::Env("NK_CARD_FREE_MB");
		if (!sim.Empty())
			return localservicedetail::Digits(sim);
		NkString out;
		int32 code = -1;
		bool cut = false;
		const nkentseu::NkFunction<bool(const char *, uint32)> read = [&](const char *p, uint32 n) {
			out.Append(p, static_cast<NkString::SizeType>(n));
			return out.Length() < 4096u;
		};
		if (!transportdetail::LancerEnFlux(NkString("nvidia-smi --query-gpu=memory.free --format=csv,noheader,nounits"), read,
										   code, cut) ||
			code != 0)
			return 0u;
		uint32 best = 0u;
		NkString::SizeType i = 0;
		while (i < out.Length()) {
			while (i < out.Length() && (out[i] < '0' || out[i] > '9'))
				++i;
			uint32 v = 0u;
			bool any = false;
			for (; i < out.Length() && out[i] >= '0' && out[i] <= '9'; ++i) {
				v = v * 10u + static_cast<uint32>(out[i] - '0');
				any = true;
			}
			if (any && v > best)
				best = v;
			while (i < out.Length() && out[i] != '\n')
				++i;
		}
		return best;
	}

	/// Les noms qu'un client donne à son service (ils entrent dans les messages d'erreur, pour qu'ils disent quoi régler).
	struct NkLocalServiceNames {
			const char *what = "le service";			   ///< « le service de transcription »
			const char *commandEnv = "";				   ///< « NK_TRANSCRIPTION_COMMAND »
			const char *commandKey = "";				   ///< « transcription.commande »
			const char *remoteEnv = "";					   ///< « NK_TRANSCRIPTION_REMOTE »
			const char *remoteKey = "";					   ///< « transcription.distant »
			const char *mutationEnv = "NK_SERVICE_MUTATION"; ///< la variable des contre-épreuves du client
	};

	/// UN SERVICE LOCAL : son adresse, ses commandes (carte, processeur), son lancement. Il ne garde aucun état entre deux
	/// demandes, sauf le pid du service qu'IL a lancé.
	class NkLocalService {
		public:
			explicit NkLocalService(const NkLocalServiceNames &names = NkLocalServiceNames()) : mNames(names) {}

			bool Mutation(const char *name) const {
				const char *v = env::GetEnvVar(mNames.mutationEnv);
				return v && NkString(v) == name;
			}

			void SetAddress(const NkString &url) {
				mAddress = url;
				while (mAddress.Length() && mAddress[mAddress.Length() - 1] == '/')
					mAddress.PopBack();
			}
			const NkString &Address() const {
				return mAddress;
			}
			/// La commande du PROCESSEUR (toujours la voie de repli).
			void SetLaunchCommand(const NkString &command) {
				mCommand = command;
			}
			const NkString &LaunchCommand() const {
				return mCommand;
			}
			/// La commande de la CARTE et la mémoire libre qu'il lui faut (Mo). Vide : jamais la carte.
			void SetCardCommand(const NkString &command, uint32 needMb) {
				mCardCommand = command;
				mCardNeedMb = needMb;
			}
			const NkString &CardCommand() const {
				return mCardCommand;
			}
			uint32 CardNeedMb() const {
				return mCardNeedMb;
			}
			void AllowRemote(bool yes) {
				mRemote = yes;
			}
			/// Le pid du service que CET objet a lancé (0 : aucun). Seul ce pid peut être arrêté par celui qui l'a lancé.
			uint32 LaunchedProcessId() const {
				return mPid;
			}
			/// Vrai si le service lancé par cet objet tourne sur la carte.
			bool LaunchedOnCard() const {
				return mOnCard;
			}
			/// Ce qui a été lancé et pourquoi (« carte : 6200 Mo libres pour 1800 », « processeur : ... »).
			const NkString &LaunchNote() const {
				return mNote;
			}

			bool AddressAllowed(NkString &error) const {
				if (mRemote || localservicedetail::IsLoopback(mAddress) || Mutation("distant-ouvert"))
					return true;
				error = NkString("adresse refusée : la voix ne quitte pas la machine (") + mAddress + ") ; une autre machine exige " +
						mNames.remoteEnv + "=1 ou " + mNames.remoteKey + " = 1";
				return false;
			}

			/// Le service répond-il, modèle chargé ? `status` reçoit le statut HTTP (503 : il charge encore ; 0 : personne).
			bool IsReady(NkString *error = nullptr, uint32 *status = nullptr) const {
				NkString why;
				if (!AddressAllowed(why)) {
					if (error)
						*error = why;
					if (status)
						*status = 0u;
					return false;
				}
				NkRequeteHttpIA rq;
				rq.post = false;
				rq.url = mAddress + "/health";
				rq.delaiMs = 3000u;
				NkResultatHttpIA res;
				(void)NkHttpIA(rq, res);
				if (status)
					*status = res.statut;
				if (res.statut == 200u && res.corps.Find("ok") != NkString::npos)
					return true;
				if (error)
					*error = res.statut == 0u ? NkString(mNames.what) + " ne répond pas sur " + mAddress
											  : NkString(mNames.what) +
													NkString::Format(" répond %u sur /health", static_cast<unsigned>(res.statut));
				return false;
			}

			/// Le service répond, ou il est lancé (carte si elle a la place, sinon processeur) puis attendu `waitMs` au plus.
			/// Rend false, NOMMÉ, s'il ne répond pas et qu'aucune commande ne le lance, ou si aucune des voies ne répond.
			bool EnsureRunning(NkString &error, uint32 waitMs = 120000u) {
				uint32 status = 0u;
				if (IsReady(&error, &status))
					return true;
				NkString why;
				if (!AddressAllowed(why)) {
					error = why;
					return false;
				}
				if (status != 0u) // il répond déjà, mais charge encore son modèle : on ne lance rien, on attend
					return Wait(nullptr, waitMs, error);
				if (mCommand.Empty() && mCardCommand.Empty()) {
					error = NkString(mNames.what) + " ne répond pas sur " + mAddress + " et aucune commande ne le lance (" +
							mNames.commandEnv + ", ou " + mNames.commandKey + " dans reglages.txt)";
					return false;
				}
				// LA CARTE D'ABORD, si elle a la place.
				if (!mCardCommand.Empty()) {
					const uint32 freeMb = NkCardFreeMb();
					const bool fits = freeMb >= mCardNeedMb && freeMb > 0u;
					if (fits || Mutation("repli-ignore")) {
						mNote = NkString::Format("carte : %u Mo libres pour %u", static_cast<unsigned>(freeMb),
												 static_cast<unsigned>(mCardNeedMb));
						NkString cardError;
						// killIfNotReady : un service de la carte resté muet est arrêté (son pid, le nôtre) avant le repli, sinon
						// il prendrait le port plus tard sous le service du processeur.
						if (LaunchAndWait(mCardCommand, waitMs, cardError, true)) {
							mOnCard = true;
							return true;
						}
						// Le service de la carte n'a pas tenu (la carte s'est remplie, le pilote a refusé) : le processeur.
						if (mCommand.Empty() || Mutation("repli-mort")) {
							error = cardError;
							return false;
						}
						mNote = NkString("processeur : le service de la carte n'a pas tenu (") + cardError + ")";
					} else {
						mNote = NkString::Format("processeur : carte pleine (%u Mo libres pour %u)", static_cast<unsigned>(freeMb),
												 static_cast<unsigned>(mCardNeedMb));
					}
				} else {
					mNote = NkString("processeur : aucune commande carte");
				}
				if (mCommand.Empty()) {
					error = NkString(mNames.what) + " : la carte n'a pas la place et aucune commande processeur n'est réglée (" +
							mNames.commandEnv + ")";
					return false;
				}
				mOnCard = false;
				return LaunchAndWait(mCommand, waitMs, error, false);
			}

		private:
			NkLocalServiceNames mNames;
			NkString mAddress;
			NkString mCommand;
			NkString mCardCommand;
			uint32 mCardNeedMb = 0u;
			bool mRemote = false;
			uint32 mPid = 0u;
			bool mOnCard = false;
			NkString mNote;

			/// Attend /health ; `child` non nul : si ce processus meurt avant, erreur nommée (avec son code).
			bool Wait(void *child, uint32 waitMs, NkString &error) {
				NkChrono clock;
				NkString last;
				while (clock.Elapsed().ToSeconds() * 1000.0 < static_cast<float64>(waitMs)) {
					if (IsReady(&last))
						return true;
#if defined(_WIN32)
					if (child && WaitForSingleObject(static_cast<HANDLE>(child), 0) == WAIT_OBJECT_0) {
						DWORD code = 0;
						(void)GetExitCodeProcess(static_cast<HANDLE>(child), &code);
						error = NkString(mNames.what) +
								NkString::Format(" lancé s'est arrêté seul (code %u)", static_cast<unsigned>(code));
						return false;
					}
#else
					(void)child;
#endif
					NkChrono::Sleep(static_cast<int64>(200));
				}
				error = NkString(mNames.what) +
						NkString::Format(" ne répond toujours pas après %u ms : ", static_cast<unsigned>(waitMs)) + last;
				return false;
			}

			bool LaunchAndWait(const NkString &command, uint32 waitMs, NkString &error, bool killIfNotReady) {
#if defined(_WIN32)
				const int n = MultiByteToWideChar(CP_UTF8, 0, command.CStr(), -1, nullptr, 0);
				if (n <= 0) {
					error = NkString("commande illisible : ") + command;
					return false;
				}
				wchar_t *w = new wchar_t[static_cast<usize>(n)];
				(void)MultiByteToWideChar(CP_UTF8, 0, command.CStr(), -1, w, n);
				STARTUPINFOW si{};
				si.cb = sizeof(si);
				PROCESS_INFORMATION pi{};
				// DÉTACHÉ et sans console : le service survit à l'application, comme NKIa servir.
				const BOOL ok = CreateProcessW(nullptr, w, nullptr, nullptr, FALSE, CREATE_NO_WINDOW | CREATE_NEW_PROCESS_GROUP,
											   nullptr, nullptr, &si, &pi);
				delete[] w;
				if (!ok) {
					error = NkString(mNames.what) + " n'a pas pu être lancé : " + command;
					return false;
				}
				CloseHandle(pi.hThread);
				mPid = static_cast<uint32>(pi.dwProcessId);
				const bool ready = Wait(pi.hProcess, waitMs, error);
				if (!ready && killIfNotReady && WaitForSingleObject(pi.hProcess, 0) != WAIT_OBJECT_0) {
					(void)TerminateProcess(pi.hProcess, 1u); // le pid que CET objet vient de lancer
					(void)WaitForSingleObject(pi.hProcess, 5000u);
				}
				if (!ready && WaitForSingleObject(pi.hProcess, 0) == WAIT_OBJECT_0)
					mPid = 0u; // il est mort : plus rien à arrêter
				if (!ready && error.Find("arrêté seul") != NkString::npos)
					error.Append(NkString(" : ") + command);
				CloseHandle(pi.hProcess);
				return ready;
#else
				(void)command;
				(void)waitMs;
				(void)killIfNotReady;
				error = NkString(mNames.what) + " : lancement automatique sous Windows seulement pour l'instant (lancez-le à la main)";
				return false;
#endif
			}
	};

} // namespace nkentseu::converse
