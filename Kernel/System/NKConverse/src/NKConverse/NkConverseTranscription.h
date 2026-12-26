#pragma once
// -----------------------------------------------------------------------------
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Kernel/System/NKConverse/src/NKConverse/NkConverseTranscription.h
// @Brief   LES OREILLES D'EMPRUNT : un WAV part vers un service LOCAL de transcription (127.0.0.1), le texte revient.
// @License Proprietary - All Rights Reserved (see LICENSE)
//
// (26/12/2026) Chantier « parler à nos agents à la voix », lot 1 (VOIX_POUR_NOS_AGENTS.md, « oui » de Rodolf le 26/12).
//
// LE PRINCIPE (Rodolf, 26/12 : « si ce que je dis est directement transcrit sans passer par un modèle IA, alors on
// pourrait économiser en tokens ») : la parole transcrite en local entre TELLE QUELLE chez l'agent, comme si elle était
// tapée. Aucun assistant vocal, aucun modèle de langue entre les deux. Le texte rendu est donc la sortie BRUTE du
// service, rognée de ses blancs : rien n'est réécrit, rien n'est résumé, rien n'est « corrigé ».
//
// LE SERVICE : tout programme qui parle le protocole du serveur d'exemple de whisper.cpp (licence MIT) :
//   GET  /health     {"status":"ok"} quand le modèle est chargé (503 pendant le chargement)
//   POST /inference  formulaire multipart : file (le WAV), language (fr, en, auto), temperature, response_format=json,
//                    prompt (facultatif : des mots attendus) ; il rend {"text":"..."}, ou 400 et {"error":"..."}
// Port 11489 par défaut (NKIa servir : 11488). Ce module n'embarque AUCUN modèle : le jour où nos propres oreilles
// existent (TAIM), elles prennent ce protocole et rien ne change chez les applications.
//
// AUCUNE VOIX NE QUITTE LA MACHINE (VOIX_POUR_NOS_AGENTS.md, « tout en local ») : l'adresse doit être 127.0.0.1,
// localhost ou [::1]. Une autre machine (le second ordinateur de la maison) exige NK_TRANSCRIPTION_REMOTE=1 ou
// `transcription.distant = 1` ; sinon l'envoi est refusé, NOMMÉ, et rien ne part.
//
// LES RÉGLAGES (l'environnement d'abord, puis `<magasin de l'utilisateur>/reglages.txt`, hors du dépôt) :
//   NK_TRANSCRIPTION_URL     | transcription.adresse    l'adresse du service (http://127.0.0.1:11489 par défaut)
//   NK_TRANSCRIPTION_COMMAND | transcription.commande   la ligne qui le lance quand il ne répond pas (rien par défaut).
//     EnsureRunning() la lance DÉTACHÉE, sans console : le service survit à l'application et sert les suivantes,
//     comme `NKIa servir` (NkConverseService.h). Le modèle reste chargé tant qu'il vit.
//
// LE WAV est vérifié AVANT l'envoi (RIFF, WAVE, un bloc fmt PCM ou flottant, un bloc data non vide) : un fichier qui
// n'en est pas un rend une erreur NOMMÉE et ne part pas. Le service ramène lui-même tout WAV à 16 kHz mono.
//
// Contre-épreuves (NK_TRANSCRIPTION_MUTATION) : entete-wav (les 12 premiers octets envoyés sont mis à zéro),
// champ-fichier (le WAV part sous le nom « audio »), cle-texte (la réponse est lue sous la clé « texte »),
// sans-verification (le WAV n'est pas vérifié avant l'envoi), distant-ouvert (la garde de l'adresse laisse tout
// passer) ; chacune doit faire rougir tests/test_transcription.cpp ou le banc de mesure.
// -----------------------------------------------------------------------------

// NkConverseTransport.h D'ABORD : il tire NkConverse.h, qui tient l'ordre winsock2.h puis windows.h pour tout le module.
#include "NKConverse/NkConverseTransport.h"
#include "NKConverse/NkConverseJson.h"
#include "NKConverse/NkConverseMagasin.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKFileSystem/NkFile.h"
#include "NKPlatform/NkEnv.h"
#include "NKTime/NkChrono.h"

namespace nkentseu::converse {

	/// Le port de nos oreilles (NKIa servir : 11488).
	constexpr uint16 NK_TRANSCRIPTION_PORT = 11489u;

	/// Ce que dit l'en-tête d'un WAV.
	struct NkWavInfo {
			uint16 format = 0u; ///< 1 = PCM entier, 3 = flottant, 0xFFFE = extensible
			uint16 channels = 0u;
			uint32 sampleRate = 0u;
			uint16 bitsPerSample = 0u;
			uint32 dataBytes = 0u; ///< la taille du bloc data, bornée à ce que le fichier contient vraiment
			float64 seconds = 0.0;
	};

	struct NkTranscriptionRequest {
			NkString language = NkString("auto"); ///< fr, en... ; auto : le service la reconnaît
			NkString prompt;					  ///< facultatif : des mots attendus (NKCode, Ilyana...)
			uint32 timeoutMs = 300000u;
	};

	struct NkTranscriptionResult {
			bool ok = false;
			NkString text;	 ///< la sortie BRUTE du service, rognée de ses blancs
			uint32 status = 0u; ///< le statut HTTP ; 0 = personne n'a répondu
			NkString error;	 ///< ce qui a manqué, NOMMÉ ; vide quand `ok`
			float64 audioSeconds = 0.0;
			float64 elapsedSeconds = 0.0; ///< l'aller-retour entier, vu du client
	};

	namespace transcriptiondetail {
		inline bool Mutation(const char *name) {
			const char *v = env::GetEnvVar("NK_TRANSCRIPTION_MUTATION");
			return v && NkString(v) == name;
		}
		inline uint16 Le16(const uint8 *p) {
			return static_cast<uint16>(static_cast<uint16>(p[0]) | static_cast<uint16>(static_cast<uint16>(p[1]) << 8u));
		}
		inline uint32 Le32(const uint8 *p) {
			return static_cast<uint32>(p[0]) | (static_cast<uint32>(p[1]) << 8u) | (static_cast<uint32>(p[2]) << 16u) |
				   (static_cast<uint32>(p[3]) << 24u);
		}
		inline bool SameBytes(const uint8 *p, const char *text) {
			for (usize i = 0; text[i]; ++i)
				if (p[i] != static_cast<uint8>(text[i]))
					return false;
			return true;
		}
		/// `needle` paraît-il dans les octets ? (la frontière du formulaire ne doit pas paraître dans le WAV)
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
		inline void AppendField(NkString &body, const NkString &boundary, const char *name, const NkString &value) {
			body.Append("--");
			body.Append(boundary);
			body.Append("\r\nContent-Disposition: form-data; name=\"");
			body.Append(name);
			body.Append("\"\r\n\r\n");
			body.Append(value);
			body.Append("\r\n");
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
		/// Le réglage : la variable d'environnement, sinon la clé de reglages.txt.
		inline NkString Setting(const char *envName, const char *key) {
			const NkString e = magasindetail::Env(envName);
			return e.Empty() ? NkIaReglageMagasin(key) : e;
		}
	} // namespace transcriptiondetail

	/// Lit l'en-tête d'un WAV. Rend false ET NOMME la raison si ce n'est pas un WAV que le service sait lire.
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
				const usize reste = n - body;
				info.dataBytes = static_cast<uint32>(static_cast<usize>(size) < reste ? static_cast<usize>(size) : reste);
				dat = true;
			}
			const usize pas = static_cast<usize>(size) + (size & 1u); // un bloc impair est bourré d'un octet
			if (pas > n - body)
				break;
			p = body + pas;
		}
		if (!fmt) {
			error = NkString("WAV sans bloc fmt (tronqué ou abîmé)");
			return false;
		}
		if (info.format != 1u && info.format != 3u && info.format != 0xFFFEu) {
			error = NkString::Format("WAV d'un codage que le service ne lit pas (format %u)", static_cast<unsigned>(info.format));
			return false;
		}
		if (info.channels < 1u || info.channels > 8u || info.sampleRate < 8000u || info.sampleRate > 192000u ||
			(info.bitsPerSample != 8u && info.bitsPerSample != 16u && info.bitsPerSample != 24u && info.bitsPerSample != 32u)) {
			error = NkString::Format("WAV invraisemblable : %u canaux, %u Hz, %u bits", static_cast<unsigned>(info.channels),
									 static_cast<unsigned>(info.sampleRate), static_cast<unsigned>(info.bitsPerSample));
			return false;
		}
		if (!dat || info.dataBytes == 0u) {
			error = NkString("WAV sans échantillon : pas de bloc data, ou un bloc vide");
			return false;
		}
		const float64 parSeconde = static_cast<float64>(info.sampleRate) * static_cast<float64>(info.channels) *
								   static_cast<float64>(info.bitsPerSample / 8u);
		info.seconds = static_cast<float64>(info.dataBytes) / parSeconde;
		return true;
	}

	/// LE CLIENT : vérifie le WAV, l'envoie, rend le texte. Un objet par application suffit ; il ne garde aucun état
	/// entre deux transcriptions (le service, lui, garde le modèle chargé).
	class NkTranscriptionClient {
		public:
			NkTranscriptionClient() {
				const NkString a = transcriptiondetail::Setting("NK_TRANSCRIPTION_URL", "transcription.adresse");
				mAddress = a.Empty() ? DefaultAddress() : a;
				mCommand = transcriptiondetail::Setting("NK_TRANSCRIPTION_COMMAND", "transcription.commande");
				const NkString d = transcriptiondetail::Setting("NK_TRANSCRIPTION_REMOTE", "transcription.distant");
				mRemote = d == "1" || d == "oui" || d == "yes";
			}

			static NkString DefaultAddress() {
				return NkString::Format("http://127.0.0.1:%u", static_cast<unsigned>(NK_TRANSCRIPTION_PORT));
			}
			void SetAddress(const NkString &url) {
				mAddress = url;
				while (mAddress.Length() && mAddress[mAddress.Length() - 1] == '/')
					mAddress.PopBack();
			}
			const NkString &Address() const {
				return mAddress;
			}
			void SetLaunchCommand(const NkString &command) {
				mCommand = command;
			}
			const NkString &LaunchCommand() const {
				return mCommand;
			}
			void AllowRemote(bool yes) {
				mRemote = yes;
			}
			/// Le pid du service que CE client a lancé (0 : aucun). Seul ce pid peut être arrêté par celui qui l'a lancé.
			uint32 LaunchedProcessId() const {
				return mPid;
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
					*error = res.statut == 0u ? NkString("le service de transcription ne répond pas sur ") + mAddress
											  : NkString::Format("le service de transcription répond %u sur /health",
																 static_cast<unsigned>(res.statut));
				return false;
			}

			/// Le service répond, ou il est lancé (la commande réglée) puis attendu `waitMs` au plus. Rend false, NOMMÉ,
			/// s'il ne répond pas et qu'aucune commande ne le lance, si la commande échoue ou si le service lancé meurt.
			bool EnsureRunning(NkString &error, uint32 waitMs = 120000u) {
				uint32 status = 0u;
				if (IsReady(&error, &status))
					return true;
				NkString why;
				if (!AddressAllowed(why)) {
					error = why;
					return false;
				}
				const bool alive = status != 0u; // il répond déjà, mais charge encore son modèle : on ne lance rien
				if (!alive && mCommand.Empty()) {
					error = NkString("le service de transcription ne répond pas sur ") + mAddress +
							" et aucune commande ne le lance (NK_TRANSCRIPTION_COMMAND, ou transcription.commande dans reglages.txt)";
					return false;
				}
#if defined(_WIN32)
				HANDLE child = nullptr;
				if (!alive) {
					const int n = MultiByteToWideChar(CP_UTF8, 0, mCommand.CStr(), -1, nullptr, 0);
					if (n <= 0) {
						error = NkString("commande du service illisible");
						return false;
					}
					wchar_t *w = new wchar_t[static_cast<usize>(n)];
					(void)MultiByteToWideChar(CP_UTF8, 0, mCommand.CStr(), -1, w, n);
					STARTUPINFOW si{};
					si.cb = sizeof(si);
					PROCESS_INFORMATION pi{};
					// DÉTACHÉ et sans console : le service survit à l'application, comme NKIa servir.
					const BOOL ok = CreateProcessW(nullptr, w, nullptr, nullptr, FALSE,
												   CREATE_NO_WINDOW | CREATE_NEW_PROCESS_GROUP, nullptr, nullptr, &si, &pi);
					delete[] w;
					if (!ok) {
						error = NkString("le service de transcription n'a pas pu être lancé : ") + mCommand;
						return false;
					}
					CloseHandle(pi.hThread);
					child = pi.hProcess;
					mPid = static_cast<uint32>(pi.dwProcessId);
				}
				NkChrono clock;
				bool ready = false;
				NkString last;
				while (clock.Elapsed().ToSeconds() * 1000.0 < static_cast<float64>(waitMs)) {
					if (IsReady(&last)) {
						ready = true;
						break;
					}
					if (child && WaitForSingleObject(child, 0) == WAIT_OBJECT_0) {
						DWORD code = 0;
						(void)GetExitCodeProcess(child, &code);
						error = NkString::Format("le service de transcription lancé s'est arrêté seul (code %u) : ",
												 static_cast<unsigned>(code)) + mCommand;
						CloseHandle(child);
						mPid = 0u;
						return false;
					}
					NkChrono::Sleep(static_cast<int64>(200));
				}
				if (child)
					CloseHandle(child);
				if (!ready)
					error = NkString::Format("le service de transcription ne répond toujours pas après %u ms : ",
											 static_cast<unsigned>(waitMs)) + last;
				return ready;
#else
				error = NkString("lancement du service de transcription : Windows seulement pour l'instant (lancez-le à la main)");
				return false;
#endif
			}

			/// Transcrit les octets d'un fichier WAV. `out.ok` dit si un texte est revenu (il peut être VIDE : le service
			/// n'a entendu aucune parole). Rien ne part si le WAV ne se lit pas ou si l'adresse n'est pas locale.
			bool TranscribeWav(const uint8 *data, usize n, const NkTranscriptionRequest &rq, NkTranscriptionResult &out) const {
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

				// LA FRONTIÈRE du formulaire, absente des octets du WAV (sinon le service couperait le fichier en deux).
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

				NkRequeteHttpIA http;
				http.post = true;
				http.url = mAddress + "/inference";
				http.corps = body;
				http.delaiMs = rq.timeoutMs;
				http.entetes.PushBack({NkString("Content-Type"), NkString("multipart/form-data; boundary=") + boundary});
				NkResultatHttpIA res;
				(void)NkHttpIA(http, res);
				out.status = res.statut;
				out.elapsedSeconds = clock.Elapsed().ToSeconds();
				if (res.statut == 0u) {
					out.error = NkString("le service de transcription ne répond pas sur ") + mAddress +
								(res.erreur.Empty() ? NkString() : NkString(" : ") + res.erreur);
					return false;
				}
				NkJsonDoc doc;
				const bool json = doc.Lire(res.corps);
				if (res.statut != 200u) {
					const NkString said = json ? doc.TexteDe(doc.Racine(), "error") : NkString();
					out.error = NkString::Format("le service de transcription a refusé (%u) : ", static_cast<unsigned>(res.statut)) +
								(said.Empty() ? res.corps.SubStr(0, 200) : said);
					return false;
				}
				const int32 t = json ? doc.Membre(doc.Racine(), Mutation("cle-texte") ? "texte" : "text") : -1;
				if (!json || !doc.EstTexte(t)) {
					out.error = NkString("réponse du service sans texte : ") + res.corps.SubStr(0, 200);
					return false;
				}
				// Le service rend un segment par ligne (« texte\n texte\n ») : les retours deviennent des espaces, les
				// espaces doublées une seule. SEULS LES BLANCS sont touchés ; chaque mot reste celui du service.
				const NkString raw = doc.Texte(t);
				NkString flat;
				for (NkString::SizeType k = 0; k < raw.Length(); ++k) {
					const char ch = (raw[k] == '\n' || raw[k] == '\r' || raw[k] == '\t') ? ' ' : raw[k];
					if (ch == ' ' && flat.Length() && flat[flat.Length() - 1] == ' ')
						continue;
					flat.Append(ch);
				}
				out.text = magasindetail::Rogner(flat);
				out.ok = true;
				return true;
			}

			/// Transcrit un fichier WAV du disque.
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
				return TranscribeWav(reinterpret_cast<const uint8 *>(bytes.Data()), static_cast<usize>(bytes.Size()), rq, out);
			}

		private:
			NkString mAddress;
			NkString mCommand;
			bool mRemote = false;
			uint32 mPid = 0u;

			bool AddressAllowed(NkString &error) const {
				if (mRemote || transcriptiondetail::IsLoopback(mAddress) || transcriptiondetail::Mutation("distant-ouvert"))
					return true;
				error = NkString("adresse refusée : la voix ne quitte pas la machine (") + mAddress +
						") ; une autre machine exige NK_TRANSCRIPTION_REMOTE=1 ou transcription.distant = 1";
				return false;
			}
	};

} // namespace nkentseu::converse
