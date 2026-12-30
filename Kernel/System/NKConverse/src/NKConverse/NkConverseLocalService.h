/**
 * @file NkConverseLocalService.h
 * @brief UN SERVICE LOCAL LANCÉ À LA DEMANDE : l'adresse (locale seulement), /health, le lancement DÉTACHÉ, et le
 *        choix CARTE ou PROCESSEUR. Partagé par les oreilles (NkConverseTranscription.h) et la voix
 *        (NkConverseSpeech.h) : un seul chemin, deux clients.
 * @details (26/12/2026) Extrait de NkConverseTranscription.h (lot 1 des oreilles) quand la voix (lot 2) en a eu besoin : deux
 *          copies du lancement auraient fini par diverger.
 *
 *          LA CARTE, AVEC REPLI (décision du 26/12 : « les oreilles tournent sur la carte, À CÔTÉ des autres et non en exclusif
 *          [...] Si la mémoire libre de la carte ne suffit pas, repli automatique sur le processeur, sans erreur pour
 *          l'utilisateur »). Quand le service ne répond pas, EnsureRunning :
 *            1. lit la mémoire libre et totale de la carte (nvidia-smi ; NK_CARD_FREE_MB et NK_CARD_TOTAL_MB la SIMULENT pour
 *               les bancs ; inconnue = 0) ;
 *            2. compte la PLACE (26/12, après l'incident de 13:45, où la mémoire de l'instant a fait partir le service sur une
 *               carte qu'un autre travail déclarait entière) :
 *                 - un dossier de partage réglé et présent (NK_CARD_SHARE_DIR | carte.partage : notre machine) : place = totale
 *                   - réserve (NK_CARD_RESERVE_MB, 600) - pics DÉCLARÉS par les autres ; la déclaration de ce service s'écrit
 *                   AVANT le lancement, reçoit son pid ensuite, part s'il ne tient pas, à StopLaunchedService(), ou quand un
 *                   client suivant la trouve morte ;
 *                 - sinon : il faut le besoin PLUS une marge (NK_CARD_MARGIN_MB | carte.marge.mo, 1000 Mo) ;
 *               si une commande « carte » est réglée et que la place suffit, il la lance ;
 *               si ce service meurt avant d'être prêt (la carte s'est remplie entre-temps), il passe à la commande processeur ;
 *            3. sinon, la commande processeur. Aucune erreur pour l'utilisateur tant qu'une des deux voies répond.
 *            `LaunchNote()` dit ce qui a été choisi et pourquoi (les bancs le lisent ; l'interface peut l'afficher).
 *
 *          AUCUNE VOIX NE QUITTE LA MACHINE : l'adresse doit être 127.0.0.1, localhost ou [::1], sauf autorisation explicite
 *          (`remote`, réglée par chaque client).
 *
 *          Contre-épreuves (variable de mutation du client) : distant-ouvert (la garde de l'adresse laisse tout passer),
 *          repli-ignore (la commande carte est lancée même quand la mémoire manque), repli-mort (le service de la carte mort
 *          n'est pas remplacé par celui du processeur), partage-ignore (la mémoire de l'instant seule, sans déclarations ni
 *          marge : le geste de 13:45) : chacune doit faire rougir tests/test_transcription.cpp.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCONVERSE_NKCONVERSELOCALSERVICE_H__
#define __NKENTSEU_NKCONVERSE_NKCONVERSELOCALSERVICE_H__

// NkConverseTransport.h D'ABORD : il tire NkConverse.h, qui tient l'ordre winsock2.h puis windows.h pour tout le
// module.
#include "NKConverse/NkConverseTransport.h"
#include "NKConverse/NkConverseStore.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkPath.h"
#include "NKPlatform/NkEnv.h"
#include "NKTime/NkChrono.h"
#include "NKTime/NkSystemClock.h"

namespace nkentseu::converse {

	namespace localservicedetail {
		/// @brief Le réglage : la variable d'environnement, sinon la clé de `<magasin>/reglages.txt`.
		inline NkString Setting(const char *envName, const char *key) {
			const NkString e = storedetail::Env(envName);
			return e.Empty() ? NkAIStoreSetting(key) : e;
		}

		/// @brief Vrai si le réglage dit oui (« 1 », « oui » ou « yes »).
		inline bool Yes(const NkString &v) {
			return v == "1" || v == "oui" || v == "yes";
		}

		/// @brief Le nombre écrit par les chiffres du début de `s` (0 sans chiffre).
		inline uint32 Digits(const NkString &s) {
			uint32 v = 0u;
			for (NkString::SizeType i = 0; i < s.Length() && s[i] >= '0' && s[i] <= '9'; ++i)
				v = v * 10u + static_cast<uint32>(s[i] - '0');
			return v;
		}

		/// @brief L'hôte de l'adresse (« http://127.0.0.1:11489/x » -> « 127.0.0.1 », « http://[::1]:5/ » -> « ::1 »).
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

		/// @brief Vrai si l'hôte de l'adresse est cette machine (127.0.0.1, localhost ou ::1).
		inline bool IsLoopback(const NkString &url) {
			const NkString h = Host(url);
			return h == "127.0.0.1" || h == "localhost" || h == "::1";
		}
	} // namespace localservicedetail

	/// @brief La mémoire de la carte, en Mo : LIBRE et TOTALE (la carte qui a le plus de mémoire libre) ; 0 et 0 si on ne sait
	/// pas (pas de nvidia-smi). NK_CARD_FREE_MB et NK_CARD_TOTAL_MB les remplacent (bancs : carte simulée).
	inline void NkCardMemory(uint32 &freeMb, uint32 &totalMb) {
		freeMb = 0u;
		totalMb = 0u;
		const NkString simFree = storedetail::Env("NK_CARD_FREE_MB");
		const NkString simTotal = storedetail::Env("NK_CARD_TOTAL_MB");
		if (!simFree.Empty()) {
			freeMb = localservicedetail::Digits(simFree);
			totalMb = simTotal.Empty() ? 8192u : localservicedetail::Digits(simTotal);
			return;
		}
		NkString out;
		int32 code = -1;
		bool cut = false;
		const nkentseu::NkFunction<bool(const char *, uint32)> read = [&](const char *p, uint32 n) {
			out.Append(p, static_cast<NkString::SizeType>(n));
			return out.Length() < 4096u;
		};
		if (!transportdetail::LaunchStreaming(
				NkString("nvidia-smi --query-gpu=memory.free,memory.total --format=csv,noheader,nounits"), read, code,
				cut) ||
			code != 0)
			return;
		// Une ligne par carte : « libre, totale ».
		NkString::SizeType i = 0;
		while (i < out.Length()) {
			uint32 v[2] = {0u, 0u};
			uint32 k = 0u;
			while (i < out.Length() && out[i] != '\n' && k < 2u) {
				while (i < out.Length() && out[i] != '\n' && (out[i] < '0' || out[i] > '9'))
					++i;
				bool any = false;
				for (; i < out.Length() && out[i] >= '0' && out[i] <= '9'; ++i) {
					v[k] = v[k] * 10u + static_cast<uint32>(out[i] - '0');
					any = true;
				}
				if (any)
					++k;
			}
			if (k == 2u && v[0] > freeMb) {
				freeMb = v[0];
				totalMb = v[1];
			}
			while (i < out.Length() && out[i] != '\n')
				++i;
			if (i < out.Length())
				++i;
		}
	}

	/// @brief La mémoire LIBRE de la carte, en Mo ; 0 si on ne sait pas.
	inline uint32 NkCardFreeMb() {
		uint32 f = 0u, t = 0u;
		NkCardMemory(f, t);
		return f;
	}

	/// @brief Les noms qu'un client donne à son service (ils entrent dans les messages d'erreur, pour qu'ils disent quoi
	/// régler).
	struct NkLocalServiceNames {
			const char *what = "le service";				 ///< « le service de transcription »
			const char *commandEnv = "";					 ///< « NK_TRANSCRIPTION_COMMAND »
			const char *commandKey = "";					 ///< « transcription.commande »
			const char *remoteEnv = "";						 ///< « NK_TRANSCRIPTION_REMOTE »
			const char *remoteKey = "";						 ///< « transcription.distant »
			const char *mutationEnv = "NK_SERVICE_MUTATION"; ///< la variable des contre-épreuves du client
			const char *declarationName = "service";		 ///< la déclaration sur la carte : `<partage>/<nom>.txt`
	};

	/// @brief UN SERVICE LOCAL : son adresse, ses commandes (carte, processeur), son lancement. Il ne garde aucun état entre
	/// deux demandes, sauf le pid du service qu'IL a lancé.
	class NkLocalService {
		public:
			/// @brief Lit le partage de la carte, commun à nos services : NK_CARD_SHARE_DIR | carte.partage (le dossier des
			/// pics déclarés), NK_CARD_RESERVE_MB | carte.reserve.mo (600), NK_CARD_MARGIN_MB | carte.marge.mo (1000,
			/// sans partage).
			explicit NkLocalService(const NkLocalServiceNames &names = NkLocalServiceNames()) : mNames(names) {
				using localservicedetail::Setting;
				mShareDir = Setting("NK_CARD_SHARE_DIR", "carte.partage");
				mDeclName = NkString(names.declarationName);
				const NkString r = Setting("NK_CARD_RESERVE_MB", "carte.reserve.mo");
				if (!r.Empty())
					mReserveMb = localservicedetail::Digits(r);
				const NkString m = Setting("NK_CARD_MARGIN_MB", "carte.marge.mo");
				if (!m.Empty())
					mMarginMb = localservicedetail::Digits(m);
			}

			/// @brief Vrai si la variable de mutation du client vaut `name` (les contre-épreuves des bancs).
			bool Mutation(const char *name) const {
				const char *v = env::GetEnvVar(mNames.mutationEnv);
				return v && NkString(v) == name;
			}

			/// @brief Change l'adresse du service ; les « / » de la fin sont retirés.
			void SetAddress(const NkString &url) {
				mAddress = url;
				while (mAddress.Length() && mAddress[mAddress.Length() - 1] == '/')
					mAddress.PopBack();
			}

			/// @brief L'adresse du service, sans « / » final.
			const NkString &Address() const {
				return mAddress;
			}

			/// @brief La commande du PROCESSEUR (toujours la voie de repli).
			void SetLaunchCommand(const NkString &command) {
				mCommand = command;
			}

			/// @brief La commande du processeur (vide : aucune).
			const NkString &LaunchCommand() const {
				return mCommand;
			}

			/// @brief La commande de la CARTE et la mémoire libre qu'il lui faut (Mo). Vide : jamais la carte.
			void SetCardCommand(const NkString &command, uint32 needMb) {
				mCardCommand = command;
				mCardNeedMb = needMb;
			}

			/// @brief La commande de la carte (vide : jamais la carte).
			const NkString &CardCommand() const {
				return mCardCommand;
			}

			/// @brief La mémoire libre qu'il faut à la carte pour ce service, en Mo.
			uint32 CardNeedMb() const {
				return mCardNeedMb;
			}

			/// @brief Vrai : une adresse qui n'est pas cette machine est permise (voir AddressAllowed).
			void AllowRemote(bool yes) {
				mRemote = yes;
			}

			/// @brief (26/12/2026) LE PARTAGE DE LA CARTE : `dir` = le dossier où chaque travail déclare son pic (vide :
			/// aucun) ; `name` = le nom de la déclaration de CE service (`<dir>/<name>.txt`) ; `reserveMb` = ce que le
			/// système garde.
			void SetCardSharing(const NkString &dir, const NkString &name, uint32 reserveMb = 600u) {
				mShareDir = dir;
				mDeclName = name;
				mReserveMb = reserveMb;
			}

			/// @brief Sans dossier de partage : la marge exigée en plus du besoin (Mo).
			void SetCardMargin(uint32 marginMb) {
				mMarginMb = marginMb;
			}

			/// @brief Le chemin de la déclaration de ce service (vide sans partage).
			NkString DeclarationPath() const {
				if (mShareDir.Empty() || mDeclName.Empty())
					return NkString();
				return (NkPath(mShareDir.CStr()) / (mDeclName + ".txt").CStr()).ToString();
			}

			/// @brief Arrête le service que CET objet a lancé (son pid, et lui seul) et retire sa déclaration de la carte.
			bool StopLaunchedService(uint32 waitMs = 10000u) {
				bool ok = mPid == 0u;
#if defined(_WIN32)
				if (mPid != 0u) {
					HANDLE h = OpenProcess(PROCESS_TERMINATE | SYNCHRONIZE, FALSE, static_cast<DWORD>(mPid));
					if (h) {
						(void)TerminateProcess(h, 0u);
						ok = WaitForSingleObject(h, waitMs) == WAIT_OBJECT_0;
						CloseHandle(h);
					} else {
						ok = true; // déjà sorti
					}
				}
#else
				(void)waitMs;
#endif
				if (ok) {
					mPid = 0u;
					mOnCard = false;
					RemoveDeclaration();
				}
				return ok;
			}

			/// @brief Le pid du service que CET objet a lancé (0 : aucun). Seul ce pid peut être arrêté par celui qui l'a
			/// lancé.
			uint32 LaunchedProcessId() const {
				return mPid;
			}

			/// @brief Vrai si le service lancé par cet objet tourne sur la carte.
			bool LaunchedOnCard() const {
				return mOnCard;
			}

			/// @brief Ce qui a été lancé et pourquoi (« carte : 6200 Mo libres pour 1800 », « processeur : ... »).
			const NkString &LaunchNote() const {
				return mNote;
			}

			/// @brief (26/12/2026 soir, la voix française sur la carte) LE JOURNAL : chaque lancement s'y écrit, une ligne
			/// datée (le service, la voie choisie et pourquoi, le résultat) ; un REPLI sur le processeur n'est donc
			/// jamais silencieux. Chemin : SetServiceLog, sinon NK_SERVICES_JOURNAL | services.journal, sinon
			/// ~/.nkentseu/journal_services.txt. Contre-épreuve : mutation « journal-muet » (rien n'est écrit).
			void SetServiceLog(const NkString &path) {
				mServiceLog = path;
				mServiceLogSet = true;
			}

			/// @brief Le chemin du journal : celui de SetServiceLog, sinon le réglage, sinon ~/.nkentseu/journal_services.txt.
			NkString ServiceLogPath() const {
				if (mServiceLogSet)
					return mServiceLog;
				const NkString s = localservicedetail::Setting("NK_SERVICES_JOURNAL", "services.journal");
				if (!s.Empty())
					return s;
				return (NkDirectory::GetHomeDirectory() / ".nkentseu" / "journal_services.txt").ToString();
			}

			/// @brief Vrai si l'adresse est cette machine ou si le distant est permis ; sinon `error` nomme le refus.
			bool AddressAllowed(NkString &error) const {
				if (mRemote || localservicedetail::IsLoopback(mAddress) || Mutation("distant-ouvert"))
					return true;
				error = NkString("adresse refusée : la voix ne quitte pas la machine (") + mAddress +
						") ; une autre machine exige " + mNames.remoteEnv + "=1 ou " + mNames.remoteKey + " = 1";
				return false;
			}

			/// @brief Le service répond-il, modèle chargé ? `status` reçoit le statut HTTP (503 : il charge encore ; 0 :
			/// personne).
			bool IsReady(NkString *error = nullptr, uint32 *status = nullptr) const {
				NkString why;
				if (!AddressAllowed(why)) {
					if (error)
						*error = why;
					if (status)
						*status = 0u;
					return false;
				}
				NkAIHttpRequest rq;
				rq.post = false;
				rq.url = mAddress + "/health";
				rq.timeoutMs = 3000u;
				NkAIHttpResult res;
				(void)NkAIHttp(rq, res);
				if (status)
					*status = res.status;
				if (res.status == 200u && res.body.Find("ok") != NkString::npos)
					return true;
				if (error)
					*error = res.status == 0u
								 ? NkString(mNames.what) + " ne répond pas sur " + mAddress
								 : NkString(mNames.what) +
									   NkString::Format(" répond %u sur /health", static_cast<unsigned>(res.status));
				return false;
			}

			/// @brief Le service répond, ou il est lancé (carte si elle a la place, sinon processeur) puis attendu `waitMs` au
			/// plus. Rend false, NOMMÉ, s'il ne répond pas et qu'aucune commande ne le lance, ou si aucune des voies ne
			/// répond.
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
					error = NkString(mNames.what) + " ne répond pas sur " + mAddress +
							" et aucune commande ne le lance (" + mNames.commandEnv + ", ou " + mNames.commandKey +
							" dans reglages.txt)";
					return false;
				}
				// LA CARTE D'ABORD, si elle a la place.
				// (26/12/2026, après l'incident de 13:45) LA PLACE NE SE LIT PLUS SEULEMENT DANS LA MÉMOIRE DE
				// L'INSTANT :
				//   - un dossier de partage réglé et présent (notre machine : celui où chaque travail déclare son pic)
				//   :
				//     place = totale - réserve - pics DÉCLARÉS par les autres ; il faut place >= besoin ET libre >=
				//     besoin ; la déclaration de ce service s'écrit AVANT le lancement et part s'il ne tient pas (ou à
				//     l'arrêt) ;
				//   - sinon : libre >= besoin + marge (réglable).
				//   Un travail qui démarre n'a pas encore atteint son pic : la mémoire libre de l'instant ment (13:45).
				if (!mCardCommand.Empty()) {
					uint32 freeMb = 0u, totalMb = 0u;
					NkCardMemory(freeMb, totalMb);
					bool fits = false;
					const bool sharing =
						!mShareDir.Empty() && NkDirectory::Exists(mShareDir.CStr()) && !Mutation("partage-ignore");
					NkString detail, extra;
					if (sharing) {
						CleanStaleDeclaration();
						const uint32 declared = DeclaredByOthersMb();
						const int64 place =
							static_cast<int64>(totalMb) - static_cast<int64>(mReserveMb) - static_cast<int64>(declared);
						fits = freeMb > 0u && place >= static_cast<int64>(mCardNeedMb) && freeMb >= mCardNeedMb;
						detail = NkString::Format("place déclarée %lld Mo, %u Mo libres pour %u",
												  static_cast<long long>(place), static_cast<unsigned>(freeMb),
												  static_cast<unsigned>(mCardNeedMb));
						extra = NkString::Format(" ; %u Mo déclarés par les autres", static_cast<unsigned>(declared));
					} else if (Mutation("partage-ignore")) {
						fits = freeMb > 0u &&
							   freeMb >= mCardNeedMb; // contre-épreuve : la mémoire de l'instant SEULE (13:45)
						detail = NkString::Format("%u Mo libres pour %u", static_cast<unsigned>(freeMb),
												  static_cast<unsigned>(mCardNeedMb));
					} else {
						fits = freeMb > 0u && freeMb >= mCardNeedMb + mMarginMb;
						detail = NkString::Format("%u Mo libres pour %u", static_cast<unsigned>(freeMb),
												  static_cast<unsigned>(mCardNeedMb));
						extra = NkString::Format(" ; marge %u Mo", static_cast<unsigned>(mMarginMb));
					}
					if (fits || Mutation("repli-ignore")) {
						mNote = NkString("carte : ") + detail + extra;
						if (sharing)
							WriteDeclaration(0u); // AVANT le lancement : un autre qui compte la place nous voit déjà
						NkString cardError;
						// killIfNotReady : un service de la carte resté muet est arrêté (son pid, le nôtre) avant le
						// repli, sinon il prendrait le port plus tard sous le service du processeur.
						if (LaunchAndWait(mCardCommand, waitMs, cardError, true)) {
							mOnCard = true;
							if (sharing)
								WriteDeclaration(mPid); // le pid connu : une déclaration morte se reconnaîtra
							WriteServiceLog(mNote + " -> lancé sur la CARTE");
							return true;
						}
						RemoveDeclaration(); // il n'a pas tenu : sa place est rendue
						// Le service de la carte n'a pas tenu (la carte s'est remplie, le pilote a refusé) : le
						// processeur.
						if (mCommand.Empty() || Mutation("repli-mort")) {
							error = cardError;
							WriteServiceLog(mNote + " -> ÉCHEC sur la carte, aucun repli : " + cardError);
							return false;
						}
						mNote = NkString("processeur : le service de la carte n'a pas tenu (") + cardError + ")";
					} else {
						mNote = NkString("processeur : carte pleine (") + detail + ")" + extra;
					}
				} else {
					mNote = NkString("processeur : aucune commande carte");
				}
				if (mCommand.Empty()) {
					error = NkString(mNames.what) +
							" : la carte n'a pas la place et aucune commande processeur n'est réglée (" +
							mNames.commandEnv + ")";
					WriteServiceLog(mNote + " -> ÉCHEC : " + error);
					return false;
				}
				mOnCard = false;
				const bool launched = LaunchAndWait(mCommand, waitMs, error, false);
				// Une commande carte existait et c'est le processeur qui part : c'est un REPLI, il se dit.
				WriteServiceLog(
					NkString(mCardCommand.Empty() ? "" : "REPLI ") + mNote +
					(launched ? NkString(" -> lancé sur le PROCESSEUR") : NkString(" -> ÉCHEC : ") + error));
				return launched;
			}

		private:
			/// Une ligne datée au journal : « 2026-12-26 20:41:07 le service de voix : <ligne> ». Le dossier est créé.
			void WriteServiceLog(const NkString &line) const {
				if (Mutation("journal-muet"))
					return;
				const NkString path = ServiceLogPath();
				if (path.Empty())
					return;
				NkString::SizeType cut = NkString::npos;
				for (NkString::SizeType i = 0; i < path.Length(); ++i)
					if (path[i] == '/' || path[i] == '\\')
						cut = i;
				if (cut != NkString::npos && cut > 0u)
					NkDirectory::CreateRecursive(path.SubStr(0, cut).CStr());
				const NkSystemDateTime t = NkSystemClock::LocalNow();
				NkString out =
					NkString::Format("%04d-%02d-%02d %02d:%02d:%02d ", static_cast<int>(t.year),
									 static_cast<int>(t.month), static_cast<int>(t.day), static_cast<int>(t.hour),
									 static_cast<int>(t.minute), static_cast<int>(t.second));
				out.Append(mNames.what);
				out.Append(" : ");
				out.Append(line);
				out.Append("\n");
				(void)NkFile::AppendAllText(path.CStr(), out.CStr());
			}

			NkLocalServiceNames mNames;
			NkString mAddress;
			NkString mCommand;
			NkString mCardCommand;
			uint32 mCardNeedMb = 0u;
			bool mRemote = false;
			uint32 mPid = 0u;
			bool mOnCard = false;
			NkString mNote;
			NkString mServiceLog; ///< le journal réglé par SetServiceLog (sinon : ServiceLogPath)
			bool mServiceLogSet = false;
			NkString mShareDir;		  ///< le dossier de partage de la carte (vide : aucun)
			NkString mDeclName;		  ///< le nom de la déclaration de ce service
			uint32 mReserveMb = 600u; ///< ce que le système garde sur la carte (PROTOCOLE : Windows et marge)
			uint32 mMarginMb = 1000u; ///< sans partage : la marge exigée en plus du besoin

			/// La somme des pics DÉCLARÉS par les autres (premier nombre de la première ligne de chaque `*.txt`).
			uint32 DeclaredByOthersMb() const {
				uint32 sum = 0u;
				const NkString mine = DeclarationPath();
				const NkVector<NkString> files = NkDirectory::GetFiles(mShareDir.CStr(), "*.txt");
				for (usize i = 0; i < files.Size(); ++i) {
					if (!mine.Empty() && NkPath(files[i].CStr()).GetFileName() == NkPath(mine.CStr()).GetFileName())
						continue;
					const NkString t = NkFile::ReadAllText(files[i].CStr());
					NkString::SizeType k = 0;
					while (k < t.Length() &&
						   (t[k] == ' ' || t[k] == '\t' || t[k] == '\xEF' || t[k] == '\xBB' || t[k] == '\xBF'))
						++k;
					uint32 v = 0u;
					for (; k < t.Length() && t[k] >= '0' && t[k] <= '9'; ++k)
						v = v * 10u + static_cast<uint32>(t[k] - '0');
					sum += v;
				}
				return sum;
			}

			void WriteDeclaration(uint32 pid) const {
				const NkString p = DeclarationPath();
				if (p.Empty())
					return;
				NkString line = NkString::Format("%u Mo, ", static_cast<unsigned>(mCardNeedMb));
#if defined(_WIN32)
				SYSTEMTIME st{};
				GetLocalTime(&st);
				line.Append(NkString::Format("%04u-%02u-%02u %02u:%02u, ", static_cast<unsigned>(st.wYear),
											 static_cast<unsigned>(st.wMonth), static_cast<unsigned>(st.wDay),
											 static_cast<unsigned>(st.wHour), static_cast<unsigned>(st.wMinute)));
#endif
				line.Append(mNames.what);
				line.Append(NkString::Format(" sur la carte, à côté (pid %u)\n", static_cast<unsigned>(pid)));
				(void)NkFile::WriteAllText(p.CStr(), line.CStr());
			}

			void RemoveDeclaration() const {
				const NkString p = DeclarationPath();
				if (!p.Empty() && NkFile::Exists(p.CStr()))
					(void)NkFile::Delete(p.CStr());
			}

			/// Une déclaration de CE service laissée par un service mort (ou jamais lancé : pid 0) est retirée.
			void CleanStaleDeclaration() const {
				const NkString p = DeclarationPath();
				if (p.Empty() || !NkFile::Exists(p.CStr()))
					return;
				const NkString t = NkFile::ReadAllText(p.CStr());
				const NkString::SizeType at = t.Find("pid ");
				uint32 pid = 0u;
				for (NkString::SizeType k = at == NkString::npos ? t.Length() : at + 4u;
					 k < t.Length() && t[k] >= '0' && t[k] <= '9'; ++k)
					pid = pid * 10u + static_cast<uint32>(t[k] - '0');
				bool alive = false;
#if defined(_WIN32)
				if (pid != 0u) {
					HANDLE h = OpenProcess(SYNCHRONIZE, FALSE, static_cast<DWORD>(pid));
					if (h) {
						alive = WaitForSingleObject(h, 0) == WAIT_TIMEOUT;
						CloseHandle(h);
					}
				}
#endif
				if (!alive)
					(void)NkFile::Delete(p.CStr());
			}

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
						NkString::Format(" ne répond toujours pas après %u ms : ", static_cast<unsigned>(waitMs)) +
						last;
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
				const BOOL ok = CreateProcessW(nullptr, w, nullptr, nullptr, FALSE,
											   CREATE_NO_WINDOW | CREATE_NEW_PROCESS_GROUP, nullptr, nullptr, &si, &pi);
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
				error = NkString(mNames.what) +
						" : lancement automatique sous Windows seulement pour l'instant (lancez-le à la main)";
				return false;
#endif
			}
	};

} // namespace nkentseu::converse

#endif // __NKENTSEU_NKCONVERSE_NKCONVERSELOCALSERVICE_H__
