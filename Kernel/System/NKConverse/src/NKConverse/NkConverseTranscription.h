/**
 * @file NkConverseTranscription.h
 * @brief LES OREILLES D'EMPRUNT : un WAV part vers un service LOCAL de transcription (127.0.0.1), le texte revient.
 * @details (26/12/2026) Chantier « parler à nos agents à la voix », lot 1 (VOIX_POUR_NOS_AGENTS.md, accord du 26/12).
 *
 *          LE PRINCIPE (demande du 26/12 : « si ce que je dis est directement transcrit sans passer par un modèle IA, alors on
 *          pourrait économiser en tokens ») : la parole transcrite en local entre TELLE QUELLE chez l'agent, comme si elle était
 *          tapée. Aucun assistant vocal, aucun modèle de langue entre les deux. Le texte rendu est donc la sortie BRUTE du
 *          service, rognée de ses blancs : rien n'est réécrit, rien n'est résumé, rien n'est « corrigé ».
 *
 *          LE SERVICE : tout programme qui parle le protocole du serveur d'exemple de whisper.cpp (licence MIT) :
 *            GET  /health     {"status":"ok"} quand le modèle est chargé (503 pendant le chargement)
 *            POST /inference  formulaire multipart : file (le WAV), language (fr, en, auto), temperature, response_format=json,
 *                             prompt (facultatif : des mots attendus) ; il rend {"text":"..."}, ou 400 et {"error":"..."}
 *          Port 11489 par défaut (NKIa servir : 11488). Ce module n'embarque AUCUN modèle : le jour où nos propres oreilles
 *          existent (TAIM), elles prennent ce protocole et rien ne change chez les applications.
 *
 *          AUCUNE VOIX NE QUITTE LA MACHINE (VOIX_POUR_NOS_AGENTS.md, « tout en local ») : l'adresse doit être 127.0.0.1,
 *          localhost ou [::1]. Une autre machine (le second ordinateur de la maison) exige NK_TRANSCRIPTION_REMOTE=1 ou
 *          `transcription.distant = 1` ; sinon l'envoi est refusé, NOMMÉ, et rien ne part.
 *
 *          LES RÉGLAGES (l'environnement d'abord, puis `<magasin de l'utilisateur>/reglages.txt`, hors du dépôt) :
 *            NK_TRANSCRIPTION_URL     | transcription.adresse    l'adresse du service (http://127.0.0.1:11489 par défaut)
 *            NK_TRANSCRIPTION_COMMAND | transcription.commande   la ligne qui le lance quand il ne répond pas (rien par défaut).
 *              EnsureRunning() la lance DÉTACHÉE, sans console : le service survit à l'application et sert les suivantes,
 *              comme `NKIa servir` (NkConverseService.h). Le modèle reste chargé tant qu'il vit. C'est la voie du PROCESSEUR.
 *            NK_TRANSCRIPTION_COMMAND_CARD | transcription.commande.carte  (26/12/2026) la ligne qui le lance sur la CARTE ;
 *            NK_TRANSCRIPTION_CARD_MB      | transcription.carte.mo        la mémoire libre qu'il lui faut (1800 Mo par défaut).
 *              La carte est essayée d'abord si elle a la place ; sinon, ou si son service meurt au chargement, le processeur,
 *              sans erreur pour l'utilisateur (NkConverseLocalService.h ; LaunchNote() dit pourquoi).
 *
 *          LE WAV est vérifié AVANT l'envoi (RIFF, WAVE, un bloc fmt PCM ou flottant, un bloc data non vide) : un fichier qui
 *          n'en est pas un rend une erreur NOMMÉE et ne part pas. Le service ramène lui-même tout WAV à 16 kHz mono.
 *
 *          Contre-épreuves (NK_TRANSCRIPTION_MUTATION) : entete-wav (les 12 premiers octets envoyés sont mis à zéro),
 *          champ-fichier (le WAV part sous le nom « audio »), cle-texte (la réponse est lue sous la clé « texte »),
 *          sans-verification (le WAV n'est pas vérifié avant l'envoi), distant-ouvert (la garde de l'adresse laisse tout
 *          passer), repli-ignore et repli-mort (voir NkConverseLocalService.h) ; chacune doit faire rougir
 *          tests/test_transcription.cpp ou le banc de mesure.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCONVERSE_NKCONVERSETRANSCRIPTION_H__
#define __NKENTSEU_NKCONVERSE_NKCONVERSETRANSCRIPTION_H__

// NkConverseTransport.h D'ABORD : il tire NkConverse.h, qui tient l'ordre winsock2.h puis windows.h pour tout le
// module.
#include "NKConverse/NkConverseTransport.h"
#include "NKConverse/NkConverseJson.h"
#include "NKConverse/NkConverseLocalService.h"
#include "NKConverse/NkConverseStore.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKFileSystem/NkFile.h"
#include "NKPlatform/NkEnv.h"
#include "NKTime/NkChrono.h"

namespace nkentseu::converse {

	/// @brief Le port de nos oreilles (NKIa servir : 11488).
	constexpr uint16 NK_TRANSCRIPTION_PORT = 11489u;

	/// @brief Ce que dit l'en-tête d'un WAV.
	struct NkWavInfo {
			uint16 format = 0u; ///< 1 = PCM entier, 3 = flottant, 0xFFFE = extensible
			uint16 channels = 0u;	   ///< le nombre de canaux
			uint32 sampleRate = 0u;	   ///< les échantillons par seconde
			uint16 bitsPerSample = 0u; ///< les bits d'un échantillon
			uint32 dataBytes = 0u; ///< la taille du bloc data, bornée à ce que le fichier contient vraiment
			float64 seconds = 0.0; ///< la durée du son, en secondes
	};

	/// @brief Une demande de transcription : la langue, les mots attendus et le délai.
	struct NkTranscriptionRequest {
			NkString language = NkString("auto"); ///< fr, en... ; auto : le service la reconnaît
			NkString prompt;					  ///< facultatif : des mots attendus (NKCode, Ilyana...)
			uint32 timeoutMs = 300000u;			  ///< le délai de la requête, en millisecondes
	};

	/// @brief Le résultat d'une transcription : le texte, le statut, l'erreur nommée et les durées.
	struct NkTranscriptionResult {
			bool ok = false; ///< vrai si un texte est revenu (il peut être vide)
			NkString text;		///< la sortie BRUTE du service, rognée de ses blancs
			uint32 status = 0u; ///< le statut HTTP ; 0 = personne n'a répondu
			NkString error;		///< ce qui a manqué, NOMMÉ ; vide quand `ok`
			float64 audioSeconds = 0.0;	  ///< la durée du son envoyé, en secondes
			float64 elapsedSeconds = 0.0; ///< l'aller-retour entier, vu du client
	};

	namespace transcriptiondetail {
		/// @brief Vrai si NK_TRANSCRIPTION_MUTATION vaut `name` (les contre-épreuves des bancs).
		inline bool Mutation(const char *name) {
			const char *v = env::GetEnvVar("NK_TRANSCRIPTION_MUTATION");
			return v && NkString(v) == name;
		}

		/// @brief Lit un entier de 16 bits petit-boutiste.
		inline uint16 Le16(const uint8 *p) {
			return static_cast<uint16>(static_cast<uint16>(p[0]) |
									   static_cast<uint16>(static_cast<uint16>(p[1]) << 8u));
		}

		/// @brief Lit un entier de 32 bits petit-boutiste.
		inline uint32 Le32(const uint8 *p) {
			return static_cast<uint32>(p[0]) | (static_cast<uint32>(p[1]) << 8u) | (static_cast<uint32>(p[2]) << 16u) |
				   (static_cast<uint32>(p[3]) << 24u);
		}

		/// @brief Vrai si les octets de `p` commencent par `text` (sans son zéro final).
		inline bool SameBytes(const uint8 *p, const char *text) {
			for (usize i = 0; text[i]; ++i)
				if (p[i] != static_cast<uint8>(text[i]))
					return false;
			return true;
		}

		/// @brief `needle` paraît-il dans les octets ? (la frontière du formulaire ne doit pas paraître dans le WAV)
		inline bool HasBytes(const uint8 *data, usize n, const NkString &needle) {
			const usize m = static_cast<usize>(needle.Length());
			if (m == 0u || m > n)
				return false;
			const char *s = needle.CStr();
			for (usize i = 0; i + m <= n; ++i) {
				usize k = 0;
				while (k < m && data[i + k] == static_cast<uint8>(s[k]))
					++k;
				if (k == m)
					return true;
			}
			return false;
		}

		/// @brief Ajoute au corps un champ texte du formulaire multipart (sa frontière, son nom, sa valeur).
		inline void AppendField(NkString &body, const NkString &boundary, const char *name, const NkString &value) {
			body.Append("--");
			body.Append(boundary);
			body.Append("\r\nContent-Disposition: form-data; name=\"");
			body.Append(name);
			body.Append("\"\r\n\r\n");
			body.Append(value);
			body.Append("\r\n");
		}

		// (26/12/2026, lot 2) L'hôte, la garde de l'adresse et le réglage vivent désormais dans
		// NkConverseLocalService.h, partagés avec la voix ; ces deux noms restent pour les appelants d'avant (le banc).
		/// @brief Vrai si l'adresse désigne cette machine (voir localservicedetail::IsLoopback).
		inline bool IsLoopback(const NkString &url) {
			return localservicedetail::IsLoopback(url);
		}

		/// @brief Lit un réglage : la variable, sinon la clé du fichier de réglages (voir localservicedetail::Setting).
		inline NkString Setting(const char *envName, const char *key) {
			return localservicedetail::Setting(envName, key);
		}
	} // namespace transcriptiondetail

	/// @brief Lit l'en-tête d'un WAV. Rend false ET NOMME la raison si ce n'est pas un WAV que le service sait lire.
	inline bool NkWavInspect(const uint8 *data, usize n, NkWavInfo &info, NkString &error) {
		using namespace transcriptiondetail;
		info = NkWavInfo();
		if (!data || n < 12u || !SameBytes(data, "RIFF") || !SameBytes(data + 8, "WAVE")) {
			error = NkString("ce n'est pas un WAV : il ne commence pas par « RIFF....WAVE »");
			return false;
		}
		bool fmt = false, dat = false;
		usize p = 12u;
		while (p + 8u <= n && !(fmt && dat)) {
			const uint32 size = Le32(data + p + 4);
			const usize body = p + 8u;
			if (SameBytes(data + p, "fmt ")) {
				if (size < 16u || body + 16u > n) {
					error = NkString("WAV tronqué : le bloc fmt est incomplet");
					return false;
				}
				info.format = Le16(data + body);
				info.channels = Le16(data + body + 2);
				info.sampleRate = Le32(data + body + 4);
				info.bitsPerSample = Le16(data + body + 14);
				fmt = true;
			} else if (SameBytes(data + p, "data")) {
				const usize rest = n - body;
				info.dataBytes = static_cast<uint32>(static_cast<usize>(size) < rest ? static_cast<usize>(size) : rest);
				dat = true;
			}
			const usize stride = static_cast<usize>(size) + (size & 1u); // un bloc impair est bourré d'un octet
			if (stride > n - body)
				break;
			p = body + stride;
		}
		if (!fmt) {
			error = NkString("WAV sans bloc fmt (tronqué ou abîmé)");
			return false;
		}
		if (info.format != 1u && info.format != 3u && info.format != 0xFFFEu) {
			error = NkString::Format("WAV d'un codage que le service ne lit pas (format %u)",
									 static_cast<unsigned>(info.format));
			return false;
		}
		if (info.channels < 1u || info.channels > 8u || info.sampleRate < 8000u || info.sampleRate > 192000u ||
			(info.bitsPerSample != 8u && info.bitsPerSample != 16u && info.bitsPerSample != 24u &&
			 info.bitsPerSample != 32u)) {
			error = NkString::Format("WAV invraisemblable : %u canaux, %u Hz, %u bits",
									 static_cast<unsigned>(info.channels), static_cast<unsigned>(info.sampleRate),
									 static_cast<unsigned>(info.bitsPerSample));
			return false;
		}
		if (!dat || info.dataBytes == 0u) {
			error = NkString("WAV sans échantillon : pas de bloc data, ou un bloc vide");
			return false;
		}
		const float64 perSecond = static_cast<float64>(info.sampleRate) * static_cast<float64>(info.channels) *
								  static_cast<float64>(info.bitsPerSample / 8u);
		info.seconds = static_cast<float64>(info.dataBytes) / perSecond;
		return true;
	}

	/// @brief LE CLIENT : vérifie le WAV, l'envoie, rend le texte. Un objet par application suffit ; il ne garde aucun état
	/// entre deux transcriptions (le service, lui, garde le modèle chargé).
	class NkTranscriptionClient {
		public:
			/// @brief Les réglages : NK_TRANSCRIPTION_URL | transcription.adresse ; NK_TRANSCRIPTION_COMMAND |
			/// transcription.commande (le PROCESSEUR, toujours la voie de repli) ; NK_TRANSCRIPTION_COMMAND_CARD |
			/// transcription.commande.carte et NK_TRANSCRIPTION_CARD_MB | transcription.carte.mo (la CARTE et la
			/// mémoire libre qu'il lui faut, 1800 Mo par défaut) ; NK_TRANSCRIPTION_REMOTE | transcription.distant.
			NkTranscriptionClient() : mService(Names()) {
				using localservicedetail::Setting;
				const NkString a = Setting("NK_TRANSCRIPTION_URL", "transcription.adresse");
				mService.SetAddress(a.Empty() ? DefaultAddress() : a);
				mService.SetLaunchCommand(Setting("NK_TRANSCRIPTION_COMMAND", "transcription.commande"));
				const NkString mb = Setting("NK_TRANSCRIPTION_CARD_MB", "transcription.carte.mo");
				mService.SetCardCommand(Setting("NK_TRANSCRIPTION_COMMAND_CARD", "transcription.commande.carte"),
										mb.Empty() ? 1800u : localservicedetail::Digits(mb));
				mService.AllowRemote(
					localservicedetail::Yes(Setting("NK_TRANSCRIPTION_REMOTE", "transcription.distant")));
			}

			/// @brief Les noms du service de transcription (variables, clés, déclaration de la carte) pour NkLocalService.
			static NkLocalServiceNames Names() {
				NkLocalServiceNames n;
				n.what = "le service de transcription";
				n.commandEnv = "NK_TRANSCRIPTION_COMMAND";
				n.commandKey = "transcription.commande";
				n.remoteEnv = "NK_TRANSCRIPTION_REMOTE";
				n.remoteKey = "transcription.distant";
				n.mutationEnv = "NK_TRANSCRIPTION_MUTATION";
				n.declarationName = "service-transcription";
				return n;
			}

			/// @brief Le partage de la carte (voir NkLocalService::SetCardSharing) ; un dossier vide : aucun partage.
			void SetCardSharing(const NkString &dir, uint32 reserveMb = 600u) {
				mService.SetCardSharing(dir, NkString(Names().declarationName), reserveMb);
			}

			/// @brief Sans dossier de partage : la marge exigée en plus du besoin, en Mo (voir NkLocalService).
			void SetCardMargin(uint32 marginMb) {
				mService.SetCardMargin(marginMb);
			}

			/// @brief Le journal des lancements (voir NkLocalService::SetServiceLog) : la carte, le repli sur le processeur.
			void SetServiceLog(const NkString &path) {
				mService.SetServiceLog(path);
			}

			/// @brief Le chemin du journal des lancements (le réglé, sinon le réglage, sinon celui par défaut).
			NkString ServiceLogPath() const {
				return mService.ServiceLogPath();
			}

			/// @brief Le chemin de la déclaration de ce service sur la carte (vide sans partage).
			NkString CardDeclarationPath() const {
				return mService.DeclarationPath();
			}

			/// @brief Arrête le service que CE client a lancé (son pid seul) et retire sa déclaration de la carte.
			bool StopLaunchedService(uint32 waitMs = 10000u) {
				return mService.StopLaunchedService(waitMs);
			}

			/// @brief L'adresse par défaut : http://127.0.0.1 au port NK_TRANSCRIPTION_PORT.
			static NkString DefaultAddress() {
				return NkString::Format("http://127.0.0.1:%u", static_cast<unsigned>(NK_TRANSCRIPTION_PORT));
			}

			/// @brief Change l'adresse du service.
			void SetAddress(const NkString &url) {
				mService.SetAddress(url);
			}

			/// @brief L'adresse du service.
			const NkString &Address() const {
				return mService.Address();
			}

			/// @brief La commande du processeur (la voie de repli).
			void SetLaunchCommand(const NkString &command) {
				mService.SetLaunchCommand(command);
			}

			/// @brief La commande du processeur (vide : aucune).
			const NkString &LaunchCommand() const {
				return mService.LaunchCommand();
			}

			/// @brief La commande de la carte et la mémoire libre qu'il lui faut ; vide : jamais la carte.
			void SetCardCommand(const NkString &command, uint32 needMb) {
				mService.SetCardCommand(command, needMb);
			}

			/// @brief Vrai : une adresse qui n'est pas cette machine est permise.
			void AllowRemote(bool yes) {
				mService.AllowRemote(yes);
			}

			/// @brief Le pid du service que CE client a lancé (0 : aucun). Seul ce pid peut être arrêté par celui qui l'a
			/// lancé.
			uint32 LaunchedProcessId() const {
				return mService.LaunchedProcessId();
			}

			/// @brief Vrai si le service lancé par ce client tourne sur la carte.
			bool LaunchedOnCard() const {
				return mService.LaunchedOnCard();
			}

			/// @brief Ce qui a été lancé et pourquoi (carte, ou processeur et la raison).
			const NkString &LaunchNote() const {
				return mService.LaunchNote();
			}

			/// @brief Le service répond-il, modèle chargé ? `status` reçoit le statut HTTP (503 : il charge encore ; 0 :
			/// personne).
			bool IsReady(NkString *error = nullptr, uint32 *status = nullptr) const {
				return mService.IsReady(error, status);
			}

			/// @brief Le service répond, ou il est lancé (la carte si elle a la place, sinon le processeur ; le processeur
			/// aussi si le service de la carte meurt) puis attendu `waitMs` au plus. Rend false, NOMMÉ, si aucune voie
			/// ne répond. (26/12/2026, lot 2) Le lancement d'avant, une seule commande, est DÉPLACÉ dans NkLocalService
			/// (même code, même messages) : la voix s'en sert aussi.
			bool EnsureRunning(NkString &error, uint32 waitMs = 120000u) {
				return mService.EnsureRunning(error, waitMs);
			}

			/// @brief Transcrit les octets d'un fichier WAV. `out.ok` dit si un texte est revenu (il peut être VIDE : le
			/// service n'a entendu aucune parole). Rien ne part si le WAV ne se lit pas ou si l'adresse n'est pas
			/// locale.
			bool TranscribeWav(const uint8 *data, usize n, const NkTranscriptionRequest &rq,
							   NkTranscriptionResult &out) const {
				using namespace transcriptiondetail;
				out = NkTranscriptionResult();
				NkChrono clock;
				if (!AddressAllowed(out.error))
					return false;
				NkWavInfo info;
				NkString why;
				if (!NkWavInspect(data, n, info, why) && !Mutation("sans-verification")) {
					out.error = why;
					return false;
				}
				if (!data || n == 0u) {
					out.error = NkString("WAV vide");
					return false;
				}
				out.audioSeconds = info.seconds;

				// LA FRONTIÈRE du formulaire, absente des octets du WAV (sinon le service couperait le fichier en
				// deux).
				NkString boundary("----NkTranscriptionBoundary7d1f");
				for (uint32 k = 0u; HasBytes(data, n, boundary) && k < 64u; ++k)
					boundary = NkString::Format("----NkTranscriptionBoundary7d1f%u", static_cast<unsigned>(k));

				NkString body;
				body.Append("--");
				body.Append(boundary);
				body.Append("\r\nContent-Disposition: form-data; name=\"");
				body.Append(Mutation("champ-fichier") ? "audio" : "file");
				body.Append("\"; filename=\"audio.wav\"\r\nContent-Type: audio/wav\r\n\r\n");
				if (Mutation("entete-wav") && n > 12u) {
					const char zeros[12] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
					body.Append(zeros, static_cast<NkString::SizeType>(12));
					body.Append(reinterpret_cast<const char *>(data) + 12, static_cast<NkString::SizeType>(n - 12u));
				} else {
					body.Append(reinterpret_cast<const char *>(data), static_cast<NkString::SizeType>(n));
				}
				body.Append("\r\n");
				AppendField(body, boundary, "language", rq.language.Empty() ? NkString("auto") : rq.language);
				AppendField(body, boundary, "temperature", NkString("0.0"));
				AppendField(body, boundary, "response_format", NkString("json"));
				if (!rq.prompt.Empty())
					AppendField(body, boundary, "prompt", rq.prompt);
				body.Append("--");
				body.Append(boundary);
				body.Append("--\r\n");

				NkAIHttpRequest http;
				http.post = true;
				http.url = mService.Address() + "/inference";
				http.body = body;
				http.timeoutMs = rq.timeoutMs;
				http.headers.PushBack(
					{NkString("Content-Type"), NkString("multipart/form-data; boundary=") + boundary});
				NkAIHttpResult res;
				(void)NkAIHttp(http, res);
				out.status = res.status;
				out.elapsedSeconds = clock.Elapsed().ToSeconds();
				if (res.status == 0u) {
					out.error = NkString("le service de transcription ne répond pas sur ") + mService.Address() +
								(res.error.Empty() ? NkString() : NkString(" : ") + res.error);
					return false;
				}
				NkJsonDoc doc;
				const bool json = doc.Read(res.body);
				if (res.status != 200u) {
					const NkString said = json ? doc.TextOf(doc.Root(), "error") : NkString();
					out.error = NkString::Format("le service de transcription a refusé (%u) : ",
												 static_cast<unsigned>(res.status)) +
								(said.Empty() ? res.body.SubStr(0, 200) : said);
					return false;
				}
				const int32 t = json ? doc.Member(doc.Root(), Mutation("cle-texte") ? "texte" : "text") : -1;
				if (!json || !doc.IsString(t)) {
					out.error = NkString("réponse du service sans texte : ") + res.body.SubStr(0, 200);
					return false;
				}
				// Le service rend un segment par ligne (« texte\n texte\n ») : les retours deviennent des espaces, les
				// espaces doublées une seule. SEULS LES BLANCS sont touchés ; chaque mot reste celui du service.
				const NkString raw = doc.Text(t);
				NkString flat;
				for (NkString::SizeType k = 0; k < raw.Length(); ++k) {
					const char ch = (raw[k] == '\n' || raw[k] == '\r' || raw[k] == '\t') ? ' ' : raw[k];
					if (ch == ' ' && flat.Length() && flat[flat.Length() - 1] == ' ')
						continue;
					flat.Append(ch);
				}
				out.text = storedetail::Trim(flat);
				out.ok = true;
				return true;
			}

			/// @brief Transcrit un fichier WAV du disque.
			bool TranscribeFile(const char *path, const NkTranscriptionRequest &rq, NkTranscriptionResult &out) const {
				out = NkTranscriptionResult();
				if (!path || !*path || !NkFile::Exists(path)) {
					out.error = NkString("WAV introuvable : ") + (path ? path : "");
					return false;
				}
				const NkVector<nk_uint8> bytes = NkFile::ReadAllBytes(path);
				if (bytes.Size() == 0u) {
					out.error = NkString("WAV vide ou illisible : ") + path;
					return false;
				}
				return TranscribeWav(reinterpret_cast<const uint8 *>(bytes.Data()), static_cast<usize>(bytes.Size()),
									 rq, out);
			}

		private:
			// (26/12/2026, lot 2) L'adresse, les commandes, la garde de l'adresse et le pid lancé : dans
			// NkLocalService.
			NkLocalService mService;

			bool AddressAllowed(NkString &error) const {
				return mService.AddressAllowed(error);
			}
	};

} // namespace nkentseu::converse

#endif // __NKENTSEU_NKCONVERSE_NKCONVERSETRANSCRIPTION_H__
