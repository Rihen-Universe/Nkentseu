// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// Banc des oreilles d'emprunt (26/12/2026) : NkConverseTranscription.h, le client qui envoie un WAV à un service LOCAL
// de transcription et rend le texte brut. Chantier « parler à nos agents à la voix », lot 1 (VOIX_POUR_NOS_AGENTS.md).
//
// AUCUN MODÈLE ICI : le service est joué par un FAUX service local (127.0.0.1) qui parle le protocole du serveur de
// whisper.cpp et RETIENT ce qu'il reçoit ; le banc lit ce qui est réellement parti (les octets du WAV, la langue).
// Le lancement détaché est éprouvé sur CE banc relancé (NK_TRANSCRIPTION_FAKE_CHILD=<port>), qui joue le service.
// La mesure sur un vrai modèle (taux d'erreur, latence, mémoire) passe par le cas MeasureSet, conduit de dehors.
//
// CONTRE-ÉPREUVES (NK_TRANSCRIPTION_MUTATION) : entete-wav, champ-fichier, cle-texte, sans-verification,
// distant-ouvert : chacune doit faire rougir ce banc.
// -----------------------------------------------------------------------------
// Unitest AVANT tout en-tête qui tire windows.h (sa macro ERROR casse l'énumération SeverityLevel de Unitest) ; puis
// l'en-tête du module en premier des nôtres : il doit tirer lui-même tout ce qu'il utilise.
#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>
#include "NKConverse/NkConverseTranscription.h"
#include "NKConverse/NkConverseSpeech.h"
#include "NKCore/NkAtomic.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkPath.h"
#include "NKNetwork/Transport/NkSocket.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"
#include "NKThreading/NkThread.h"

using namespace nkentseu;
using namespace nkentseu::converse;

namespace {

	uint32 ParseU32(const NkString &s) {
		uint32 v = 0u;
		for (NkString::SizeType i = 0; i < s.Length() && s[i] >= '0' && s[i] <= '9'; ++i)
			v = v * 10u + static_cast<uint32>(s[i] - '0');
		return v;
	}

	bool SameText(const NkString &a, const NkString &b) {
		if (a.Length() != b.Length())
			return false;
		for (NkString::SizeType i = 0; i < a.Length(); ++i)
			if (a[i] != b[i])
				return false;
		return true;
	}

	/// La valeur d'un en-tête HTTP (insensible à la casse du nom), « \r\nnom: valeur » cherché dans `head`.
	NkString Header(const NkString &head, const char *name) {
		NkString low = head;
		low.ToLower();
		NkString key = NkString("\r\n") + name + ":";
		key.ToLower();
		const NkString::SizeType p = low.Find(key.CStr());
		if (p == NkString::npos)
			return NkString();
		const NkString::SizeType a = p + key.Length();
		const NkString::SizeType f = head.Find("\r\n", a);
		NkString v = head.SubStr(a, (f == NkString::npos ? head.Length() : f) - a);
		v.Trim();
		return v;
	}

	/// Un WAV PCM 16 bits mono : `seconds` d'un son en dents de scie (le contenu importe peu : le faux service ne
	/// transcrit pas, il compare des octets).
	NkVector<nk_uint8> MakeWav(uint32 rate, float64 seconds) {
		const uint32 samples = static_cast<uint32>(static_cast<float64>(rate) * seconds);
		const uint32 data = samples * 2u;
		NkVector<nk_uint8> w;
		auto put = [&](uint32 v, uint32 bytes) {
			for (uint32 i = 0; i < bytes; ++i)
				w.PushBack(static_cast<nk_uint8>((v >> (8u * i)) & 0xFFu));
		};
		auto tag = [&](const char *t) {
			for (uint32 i = 0; i < 4u; ++i)
				w.PushBack(static_cast<nk_uint8>(t[i]));
		};
		tag("RIFF");
		put(36u + data, 4u);
		tag("WAVE");
		tag("fmt ");
		put(16u, 4u);
		put(1u, 2u);
		put(1u, 2u);
		put(rate, 4u);
		put(rate * 2u, 4u);
		put(2u, 2u);
		put(16u, 2u);
		tag("data");
		put(data, 4u);
		for (uint32 i = 0; i < samples; ++i)
			put(static_cast<uint32>(static_cast<uint16>((i * 37u) % 4000u)), 2u); // des zéros aussi, souvent
		return w;
	}

	NkString Join(const NkString &a, const char *b) {
		return (NkPath(a.CStr()) / b).ToString();
	}

	NkString WorkDir() {
		const NkString r = Join(NkDirectory::GetTempDirectory().ToString(), "nkconverse_transcription");
		NkDirectory::CreateRecursive(r.CStr());
		return r;
	}

	/// LE FAUX SERVICE : /health, /inference (multipart), /stop. Il refuse comme le vrai : un fichier qui ne commence
	/// pas par RIFF....WAVE (400, « failed to read audio data »), un formulaire sans champ « file » (400).
	class NkFakeEars {
		public:
			/// Deux segments, comme le vrai service les rend (un par ligne, chacun précédé d'une espace).
			NkString reply = NkString(" Bonjour Ilyana,\n lance la construction.\n");
			uint32 forcedStatus = 0u; ///< non nul : /inference et /v1/audio/speech répondent ce statut et `forcedBody`
			NkString forcedBody;
			NkString forcedType = NkString("application/json");
			NkString speechWav; ///< (lot 2) les octets que /v1/audio/speech rend
			NkString
				speechHeaders; ///< (voix française) en-têtes ajoutés à la réponse, « X-Voix: nina\r\n » par exemple

			~NkFakeEars() {
				Stop();
			}

			bool Listen(uint16 first) {
				(void)net::NkSocket::PlatformInit();
				for (uint16 p = first; p < first + 60u; ++p) {
					if (mListen.Create(net::NkAddress::Loopback(p), net::NkSocket::Type::NK_Socket_TCP) !=
						net::NkNetResult::NK_NetResult_OK)
						continue;
					if (mListen.Listen(8u) != net::NkNetResult::NK_NetResult_OK) {
						mListen.Close();
						continue;
					}
					(void)mListen.SetNonBlocking(true);
					mPort = p;
					return true;
				}
				return false;
			}

			bool Start(uint16 first) {
				if (!Listen(first))
					return false;
				mStop.Store(false);
				mThread = new threading::NkThread([this](void *) {
					// Le fil du faux service tourne sur sa boucle.
					Loop(0.0);
				});
				return true;
			}

			void Stop() {
				if (mThread) {
					mStop.Store(true);
					mThread->Join();
					delete mThread;
					mThread = nullptr;
				}
				mListen.Close();
				mPort = 0u;
			}

			uint16 Port() const {
				return mPort;
			}

			NkString Address() const {
				return NkString::Format("http://127.0.0.1:%u", static_cast<unsigned>(mPort));
			}

			uint32 Posts() {
				threading::NkLockGuard g(mLock);
				return mPosts;
			}

			NkString LastFile() {
				threading::NkLockGuard g(mLock);
				return mFile;
			}

			NkString LastLanguage() {
				threading::NkLockGuard g(mLock);
				return mLanguage;
			}

			NkString LastContentType() {
				threading::NkLockGuard g(mLock);
				return mContentType;
			}

			uint32 SpeechPosts() {
				threading::NkLockGuard g(mLock);
				return mSpeechPosts;
			}

			NkString LastSpeechBody() {
				threading::NkLockGuard g(mLock);
				return mSpeechBody;
			}

			/// Sert jusqu'à l'arrêt, ou `deadlineSeconds` (> 0) au plus.
			void Loop(float64 deadlineSeconds) {
				NkChrono clock;
				while (!mStop.Load()) {
					if (deadlineSeconds > 0.0 && clock.Elapsed().ToSeconds() > deadlineSeconds)
						return;
					net::NkSocket client;
					net::NkAddress from;
					if (mListen.Accept(client, from) == net::NkNetResult::NK_NetResult_OK && client.IsValid()) {
						(void)client.SetNonBlocking(false);
						Serve(client);
						client.Close();
						continue;
					}
					NkChrono::Sleep(static_cast<int64>(2));
				}
			}

		private:
			net::NkSocket mListen;
			uint16 mPort = 0u;
			threading::NkThread *mThread = nullptr;
			NkAtomicBool mStop{false};
			threading::NkMutex mLock;
			uint32 mPosts = 0u;
			NkString mFile;
			NkString mLanguage;
			NkString mContentType;
			uint32 mSpeechPosts = 0u;
			NkString mSpeechBody;

			static void Send(net::NkSocket &s, const NkString &t) {
				if (!t.Empty())
					(void)s.Send(t.CStr(), static_cast<uint32>(t.Length()));
			}

			static void Answer(net::NkSocket &s, uint32 status, const NkString &body,
							   const char *type = "application/json", const char *extra = "") {
				Send(s, NkString::Format("HTTP/1.1 %u %s\r\nContent-Type: %s\r\nContent-Length: %u\r\n"
										 "%sConnection: close\r\n\r\n",
										 static_cast<unsigned>(status), status == 200u ? "OK" : "Error", type,
										 static_cast<unsigned>(body.Length()), extra));
				Send(s, body);
			}

			void Serve(net::NkSocket &s) {
				NkString raw;
				char buf[8192];
				NkString::SizeType headEnd = NkString::npos;
				uint32 length = 0u;
				NkChrono clock;
				for (;;) {
					uint32 n = 0u;
					if (s.Recv(buf, sizeof(buf), n) != net::NkNetResult::NK_NetResult_OK || n == 0u)
						break;
					raw.Append(buf, static_cast<NkString::SizeType>(n));
					if (headEnd == NkString::npos) {
						const NkString::SizeType p = raw.Find("\r\n\r\n");
						if (p != NkString::npos) {
							headEnd = p + 4u;
							length = ParseU32(Header(NkString("\r\n") + raw.SubStr(0, p + 2u), "content-length"));
						}
					}
					if (headEnd != NkString::npos && raw.Length() - headEnd >= length)
						break;
					if (clock.Elapsed().ToSeconds() > 10.0)
						break;
				}
				if (headEnd == NkString::npos)
					return;
				const NkString head = NkString("\r\n") + raw.SubStr(0, headEnd - 2u);
				const NkString body = raw.SubStr(headEnd);
				const NkString::SizeType sp1 = raw.Find(' ');
				const NkString::SizeType sp2 = raw.Find(' ', sp1 + 1u);
				const NkString method = raw.SubStr(0, sp1);
				const NkString path = raw.SubStr(sp1 + 1u, sp2 - sp1 - 1u);
				if (method == "GET" && path == "/health") {
					Answer(s, 200u, NkString("{\"status\":\"ok\"}"));
					return;
				}
				if (method == "GET" && path == "/stop") {
					Answer(s, 200u, NkString("{\"status\":\"stopped\"}"));
					mStop.Store(true);
					return;
				}
				// (26/12/2026, lot 2) LA VOIX : POST /v1/audio/speech (JSON) -> un WAV, comme le vrai service.
				if (method == "POST" && path == "/v1/audio/speech") {
					NkJsonDoc d;
					const bool json = d.Read(body);
					const NkString input = json ? d.TextOf(d.Root(), "input") : NkString();
					{
						threading::NkLockGuard g(mLock);
						++mSpeechPosts;
						mSpeechBody = body;
					}
					if (forcedStatus != 0u) {
						Answer(s, forcedStatus, forcedBody, forcedType.CStr());
						return;
					}
					if (input.Empty()) {
						Answer(s, 400u, NkString("{\"error\":{\"message\":\"input is required\"}}"));
						return;
					}
					Answer(s, 200u, speechWav, "audio/wav", speechHeaders.CStr());
					return;
				}
				if (!(method == "POST" && path == "/inference")) {
					Answer(s, 404u, NkString("{\"error\":\"not found\"}"));
					return;
				}
				const NkString type = Header(head, "content-type");
				NkString file, language;
				bool hasFile = false;
				const NkString::SizeType b = type.Find("boundary=");
				if (b != NkString::npos) {
					const NkString delim = NkString("--") + type.SubStr(b + 9u);
					NkString::SizeType pos = body.Find(delim.CStr());
					while (pos != NkString::npos) {
						NkString::SizeType start = pos + delim.Length();
						if (body.SubStr(start, 2u) == "--")
							break;
						start += 2u;
						const NkString::SizeType next = body.Find((NkString("\r\n") + delim).CStr(), start);
						if (next == NkString::npos)
							break;
						const NkString part = body.SubStr(start, next - start);
						const NkString::SizeType h = part.Find("\r\n\r\n");
						if (h != NkString::npos) {
							const NkString ph = part.SubStr(0, h);
							const NkString content = part.SubStr(h + 4u);
							if (ph.Find("name=\"file\"") != NkString::npos) {
								file = content;
								hasFile = true;
							} else if (ph.Find("name=\"language\"") != NkString::npos)
								language = content;
						}
						pos = next + 2u;
					}
				}
				{
					threading::NkLockGuard g(mLock);
					++mPosts;
					mFile = file;
					mLanguage = language;
					mContentType = type;
				}
				if (forcedStatus != 0u) {
					Answer(s, forcedStatus, forcedBody);
					return;
				}
				if (!hasFile) {
					Answer(s, 400u, NkString("{\"error\":\"no 'file' field in the request\"}"));
					return;
				}
				if (file.Length() < 12u || file.SubStr(0, 4u) != "RIFF" || file.SubStr(8u, 4u) != "WAVE") {
					Answer(s, 400u, NkString("{\"error\":\"failed to read audio data\"}"));
					return;
				}
				NkString j("{\"text\":");
				NkJsonString(reply, j);
				j.Append("}");
				Answer(s, 200u, j);
			}
	};

#if defined(_WIN32)
	/// L'ENFANT : ce banc relancé avec NK_TRANSCRIPTION_FAKE_CHILD=<port> joue le service AVANT tout le reste
	/// (initialisation statique) et ne rend jamais la main au banc : /health, /inference (« enfant <pid> »), /stop
	/// (il sort, code 0) ; 30 s au plus (code 3) ; « bad » : il meurt aussitôt (code 4).
	/// ⚠️ POURQUOI PAS UN CAS « --filter= » : l'entrée de Unitest (Jenga/Unitest/Entry/Entry.cpp, UNIT_TEST_SIMPLE_MAIN)
	/// appelle RunUnitTests(0, nullptr) : les arguments sont IGNORÉS. Le 26/12 à 11 h 29, l'enfant ainsi relancé a
	/// rejoué TOUT le banc, y compris le cas qui le lance : des dizaines d'enfants (tous arrêtés, par leur chemin, le
	/// mien). Ici : Win32 et Winsock seuls, sans allocation (l'ordre des initialisations statiques n'est pas garanti),
	/// comme le faux moteur résident de test_service.cpp.
	struct NkFakeChildRaw {
			static unsigned Digits(const char *s) {
				unsigned v = 0u;
				for (; *s >= '0' && *s <= '9'; ++s)
					v = v * 10u + static_cast<unsigned>(*s - '0');
				return v;
			}

			static int Put(char *d, int at, const char *s) {
				while (*s)
					d[at++] = *s++;
				return at;
			}

			static int PutU(char *d, int at, unsigned v) {
				char t[16];
				int k = 0;
				do {
					t[k++] = static_cast<char>('0' + v % 10u);
					v /= 10u;
				} while (v);
				while (k)
					d[at++] = t[--k];
				return at;
			}

			static bool Starts(const char *a, const char *b) {
				while (*b)
					if (*a++ != *b++)
						return false;
				return true;
			}

			/// « content-length: » sans égard à la casse, dans les `n` premiers octets ; 0 s'il manque.
			static unsigned ContentLength(const char *h, int n) {
				const char *k = "content-length:";
				for (int i = 0; i + 15 < n; ++i) {
					int j = 0;
					while (j < 15) {
						char c = h[i + j];
						if (c >= 'A' && c <= 'Z')
							c = static_cast<char>(c - 'A' + 'a');
						if (c != k[j])
							break;
						++j;
					}
					if (j == 15) {
						int p = i + 15;
						while (p < n && h[p] == ' ')
							++p;
						return Digits(h + p);
					}
				}
				return 0u;
			}

			static void Reply(SOCKET c, unsigned status, const char *body) {
				int len = 0;
				while (body[len])
					++len;
				char h[256];
				int n = Put(h, 0, "HTTP/1.1 ");
				n = PutU(h, n, status);
				n = Put(h, n, status == 200u ? " OK" : " Error");
				n = Put(h, n, "\r\nContent-Type: application/json\r\nContent-Length: ");
				n = PutU(h, n, static_cast<unsigned>(len));
				n = Put(h, n, "\r\nConnection: close\r\n\r\n");
				(void)send(c, h, n, 0);
				(void)send(c, body, len, 0);
			}

			NkFakeChildRaw() {
				char v[32] = {};
				if (GetEnvironmentVariableA("NK_TRANSCRIPTION_FAKE_CHILD", v, sizeof(v)) == 0 || v[0] == 0)
					return;
				if (v[0] == 'b')
					ExitProcess(4u);
				// (26/12/2026, la carte avec repli) Le RÔLE vient de la ligne de commande (deux commandes, un même
				// banc) : « --role=carte » répond « carte <pid> » ; « --role=meurt » meurt au « chargement » (code 6),
				// comme un service de la carte que le pilote refuse.
				const char *line = GetCommandLineA();
				bool card = false;
				for (const char *p = line; p && *p; ++p) {
					if (Starts(p, "--role=meurt"))
						ExitProcess(6u);
					if (Starts(p, "--role=carte"))
						card = true;
				}
				const unsigned port = Digits(v);
				WSADATA wd;
				if (port == 0u || port > 65535u || WSAStartup(MAKEWORD(2, 2), &wd) != 0)
					ExitProcess(5u);
				SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
				sockaddr_in a{};
				a.sin_family = AF_INET;
				a.sin_port = htons(static_cast<u_short>(port));
				a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
				u_long nonBlocking = 1u;
				// Le port vient d'être rendu par l'enfant d'avant : Windows peut le tenir quelques instants (connexions
				// fermées) ; on réessaie 5 s au plus avant d'abandonner (code 5).
				bool bound = false;
				for (int t = 0; s != INVALID_SOCKET && t < 50 && !bound; ++t) {
					bound = bind(s, reinterpret_cast<sockaddr *>(&a), sizeof(a)) == 0;
					if (!bound)
						Sleep(100);
				}
				if (s == INVALID_SOCKET || !bound || listen(s, 8) != 0 || ioctlsocket(s, FIONBIO, &nonBlocking) != 0)
					ExitProcess(5u);
				static char buf[65536];
				char body[96];
				int bn = Put(body, 0, card ? "{\"text\":\" carte " : "{\"text\":\" enfant ");
				bn = PutU(body, bn, static_cast<unsigned>(GetCurrentProcessId()));
				bn = Put(body, bn, "\\n\"}");
				body[bn] = 0;
				const ULONGLONG start = GetTickCount64();
				while (GetTickCount64() - start < 30000u) { // jamais plus de 30 s, même si le banc oublie de l'arrêter
					SOCKET c = accept(s, nullptr, nullptr);
					if (c == INVALID_SOCKET) {
						Sleep(5);
						continue;
					}
					u_long blocking = 0u;
					(void)ioctlsocket(c, FIONBIO, &blocking);
					const DWORD wait = 5000;
					(void)setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char *>(&wait), sizeof(wait));
					// Les en-têtes, puis le corps (Content-Length octets) lu et jeté.
					int n = 0, headEnd = -1;
					while (headEnd < 0 && n < static_cast<int>(sizeof(buf)) - 1) {
						const int k = recv(c, buf + n, static_cast<int>(sizeof(buf)) - 1 - n, 0);
						if (k <= 0)
							break;
						n += k;
						for (int i = 0; i + 3 < n; ++i)
							if (buf[i] == '\r' && buf[i + 1] == '\n' && buf[i + 2] == '\r' && buf[i + 3] == '\n') {
								headEnd = i + 4;
								break;
							}
					}
					if (headEnd >= 0) {
						unsigned got = static_cast<unsigned>(n - headEnd);
						const unsigned length = ContentLength(buf, headEnd);
						char sink[4096];
						while (got < length) {
							const int k = recv(c, sink, static_cast<int>(sizeof(sink)), 0);
							if (k <= 0)
								break;
							got += static_cast<unsigned>(k);
						}
						if (Starts(buf, "GET /health"))
							Reply(c, 200u, "{\"status\":\"ok\"}");
						else if (Starts(buf, "GET /stop")) {
							Reply(c, 200u, "{\"status\":\"stopped\"}");
							closesocket(c);
							ExitProcess(0u);
						} else if (Starts(buf, "POST /inference"))
							Reply(c, 200u, body);
						else
							Reply(c, 404u, "{\"error\":\"not found\"}");
					}
					closesocket(c);
				}
				ExitProcess(3u);
			}
	};

	NkFakeChildRaw sFakeChild;
#endif

	/// (26/12/2026, 14 h) UN CLIENT DE BANC EST HERMÉTIQUE : ni commande de la carte, ni dossier de partage venus de
	/// l'environnement. Le banc entier tourne aussi pendant une mesure (« --filter= » est ignoré) qui, elle, règle
	/// NK_TRANSCRIPTION_COMMAND_CARD : sans cela, un cas d'erreur pouvait LANCER le vrai service de la carte.
	/// (voix française) Le journal des lancements d'un client de banc : dans le dossier du banc.
	NkString BenchServiceLog() {
		return Join(WorkDir(), "journal_services.txt");
	}

	template <class Client> void Hermetic(Client &c) {
		c.SetCardCommand(NkString(), 0u);
		c.SetCardSharing(NkString());
		c.SetCardMargin(1000u);
		c.SetServiceLog(BenchServiceLog()); // jamais le journal de la machine
	}

	NkTranscriptionClient ClientFor(const NkFakeEars &ears) {
		NkTranscriptionClient c;
		Hermetic(c);
		c.SetAddress(ears.Address());
		c.SetLaunchCommand(NkString());
		return c;
	}
} // namespace

// ── L'en-tête d'un WAV ───────────────────────────────────────────────────────
TEST_CASE(NKConverseTranscription, WavInspect) {
	const NkVector<nk_uint8> w = MakeWav(16000u, 0.5);
	NkWavInfo info;
	NkString err;
	ASSERT_TRUE(NkWavInspect(w.Data(), w.Size(), info, err));
	ASSERT_EQUAL(1u, static_cast<uint32>(info.format));
	ASSERT_EQUAL(1u, static_cast<uint32>(info.channels));
	ASSERT_EQUAL(16000u, info.sampleRate);
	ASSERT_EQUAL(16u, static_cast<uint32>(info.bitsPerSample));
	ASSERT_EQUAL(16000u, info.dataBytes);
	ASSERT_NEAR(0.5, info.seconds, 1e-9);

	const char text[] = "bonjour, ceci n'est pas un son";
	err = NkString();
	ASSERT_FALSE(NkWavInspect(reinterpret_cast<const uint8 *>(text), sizeof(text) - 1u, info, err));
	ASSERT_TRUE(err.Find("RIFF") != NkString::npos);

	err = NkString();
	ASSERT_FALSE(NkWavInspect(w.Data(), 20u, info, err)); // l'en-tête coupé au milieu du bloc fmt
	ASSERT_TRUE(err.Find("tronqué") != NkString::npos);

	NkVector<nk_uint8> empty = MakeWav(16000u, 0.0);
	err = NkString();
	ASSERT_FALSE(NkWavInspect(empty.Data(), empty.Size(), info, err));
	ASSERT_TRUE(err.Find("sans échantillon") != NkString::npos);

	NkVector<nk_uint8> bits = MakeWav(16000u, 0.1);
	bits[34] = 12u; // 12 bits par échantillon : aucun service ne lit ça
	err = NkString();
	ASSERT_FALSE(NkWavInspect(bits.Data(), bits.Size(), info, err));
	ASSERT_TRUE(err.Find("invraisemblable") != NkString::npos);
}

// ── Ce qui part, ce qui revient ─────────────────────────────────────────────
TEST_CASE(NKConverseTranscription, SendsExactBytesAndReturnsRawText) {
	NkFakeEars ears;
	ASSERT_TRUE(ears.Start(39480u));
	const NkTranscriptionClient c = ClientFor(ears);
	const NkVector<nk_uint8> w = MakeWav(16000u, 1.25);
	NkTranscriptionRequest rq;
	rq.language = NkString("fr");
	NkTranscriptionResult r;
	const bool ok = c.TranscribeWav(w.Data(), w.Size(), rq, r);
	ASSERT_TRUE_MSG(ok, r.error.CStr());
	ASSERT_TRUE(r.ok);
	ASSERT_EQUAL(200u, r.status);
	// Le texte BRUT, rogné de ses blancs : ni réécrit, ni « corrigé ».
	ASSERT_TRUE(SameText(r.text, NkString("Bonjour Ilyana, lance la construction.")));
	ASSERT_NEAR(1.25, r.audioSeconds, 1e-9);
	ASSERT_EQUAL(1u, ears.Posts());
	// Les octets reçus SONT ceux du WAV (des zéros dedans : un transport qui couperait au premier zéro rougit ici).
	const NkString sent(reinterpret_cast<const char *>(w.Data()), static_cast<NkString::SizeType>(w.Size()));
	ASSERT_TRUE(SameText(ears.LastFile(), sent));
	ASSERT_TRUE(SameText(ears.LastLanguage(), NkString("fr")));
	ASSERT_TRUE(ears.LastContentType().Find("multipart/form-data; boundary=") != NkString::npos);

	// Un fichier du disque : le même chemin.
	const NkString f = Join(WorkDir(), "phrase.wav");
	ASSERT_TRUE(NkFile::WriteAllBytes(f.CStr(), w));
	NkTranscriptionResult r2;
	ASSERT_TRUE(c.TranscribeFile(f.CStr(), rq, r2));
	ASSERT_TRUE(SameText(r2.text, r.text));
	ASSERT_EQUAL(2u, ears.Posts());
	ears.Stop();
}

// ── Les refus, NOMMÉS, jamais un texte ──────────────────────────────────────
TEST_CASE(NKConverseTranscription, NamedErrorsNeverText) {
	NkFakeEars ears;
	ASSERT_TRUE(ears.Start(39480u));
	const NkTranscriptionClient c = ClientFor(ears);
	NkTranscriptionRequest rq;
	rq.language = NkString("fr");

	// Un fichier qui n'est pas un WAV ne part PAS.
	const NkString notWav = Join(WorkDir(), "pas_un_son.wav");
	ASSERT_TRUE(NkFile::WriteAllText(notWav.CStr(), "ceci est du texte, pas un son"));
	NkTranscriptionResult r;
	ASSERT_FALSE(c.TranscribeFile(notWav.CStr(), rq, r));
	ASSERT_FALSE(r.ok);
	ASSERT_TRUE(r.text.Empty());
	ASSERT_TRUE(r.error.Find("pas un WAV") != NkString::npos);
	ASSERT_EQUAL(0u, ears.Posts());

	// Un fichier absent.
	NkTranscriptionResult r2;
	ASSERT_FALSE(c.TranscribeFile(Join(WorkDir(), "absent.wav").CStr(), rq, r2));
	ASSERT_TRUE(r2.error.Find("introuvable") != NkString::npos);

	// Le service refuse (400) : son message est rendu, pas de texte.
	ears.forcedStatus = 400u;
	ears.forcedBody = NkString("{\"error\":\"model busy\"}");
	const NkVector<nk_uint8> w = MakeWav(16000u, 0.2);
	NkTranscriptionResult r3;
	ASSERT_FALSE(c.TranscribeWav(w.Data(), w.Size(), rq, r3));
	ASSERT_EQUAL(400u, r3.status);
	ASSERT_TRUE(r3.text.Empty());
	ASSERT_TRUE(r3.error.Find("400") != NkString::npos && r3.error.Find("model busy") != NkString::npos);

	// Une réponse 200 sans « text ».
	ears.forcedStatus = 200u;
	ears.forcedBody = NkString("{\"segments\":[]}");
	NkTranscriptionResult r4;
	ASSERT_FALSE(c.TranscribeWav(w.Data(), w.Size(), rq, r4));
	ASSERT_TRUE(r4.error.Find("sans texte") != NkString::npos);
	ears.forcedStatus = 0u;

	// Personne n'écoute : le port du faux service, une fois arrêté.
	const NkString address = ears.Address();
	ears.Stop();
	NkTranscriptionClient gone;
	Hermetic(gone);
	gone.SetAddress(address);
	gone.SetLaunchCommand(NkString());
	NkTranscriptionResult r5;
	ASSERT_FALSE(gone.TranscribeWav(w.Data(), w.Size(), rq, r5));
	ASSERT_EQUAL(0u, r5.status);
	ASSERT_TRUE(r5.error.Find("ne répond pas") != NkString::npos);
	ASSERT_FALSE(gone.IsReady());
	NkString e;
	ASSERT_FALSE(gone.EnsureRunning(e, 2000u));
	ASSERT_TRUE(e.Find("NK_TRANSCRIPTION_COMMAND") != NkString::npos);
}

// ── La voix ne quitte pas la machine ────────────────────────────────────────
TEST_CASE(NKConverseTranscription, RefusesNonLocalAddress) {
	NkTranscriptionClient c;
	Hermetic(c);
	c.AllowRemote(false);
	// 0.0.0.0 : pas une adresse locale au sens de la garde, et un connect() n'y fait sortir aucun paquet.
	c.SetAddress(NkString("http://0.0.0.0:11489"));
	const NkVector<nk_uint8> w = MakeWav(16000u, 0.2);
	NkTranscriptionRequest rq;
	NkTranscriptionResult r;
	ASSERT_FALSE(c.TranscribeWav(w.Data(), w.Size(), rq, r));
	ASSERT_TRUE(r.error.Find("adresse refusée") != NkString::npos);
	NkString e;
	ASSERT_FALSE(c.IsReady(&e));
	ASSERT_TRUE(e.Find("adresse refusée") != NkString::npos);
	ASSERT_TRUE(transcriptiondetail::IsLoopback(NkString("http://127.0.0.1:11489")));
	ASSERT_TRUE(transcriptiondetail::IsLoopback(NkString("http://LocalHost:5/x")));
	ASSERT_TRUE(transcriptiondetail::IsLoopback(NkString("http://[::1]:11489")));
	ASSERT_FALSE(transcriptiondetail::IsLoopback(NkString("http://127.0.0.10:11489")));
	ASSERT_FALSE(transcriptiondetail::IsLoopback(NkString("http://192.168.1.20:11489")));
}

#if defined(_WIN32)
// ── Le service lancé DÉTACHÉ, comme NKIa servir ─────────────────────────────
TEST_CASE(NKConverseTranscription, EnsureRunningLaunchesDetachedService) {
	// Un port libre : celui qu'un faux service vient de rendre.
	uint16 port = 0u;
	{
		NkFakeEars probe;
		ASSERT_TRUE(probe.Listen(39540u));
		port = probe.Port();
	}
	char exe[MAX_PATH] = {0};
	ASSERT_TRUE(GetModuleFileNameA(nullptr, exe, MAX_PATH) > 0);
	const NkString command = NkString("\"") + exe + "\""; // l'enfant : voir NkFakeChildRaw (initialisation statique)

	// Un service qui meurt aussitôt : erreur nommée, sans attendre le délai entier.
	env::SetEnvVar("NK_TRANSCRIPTION_FAKE_CHILD", "bad");
	NkTranscriptionClient dying;
	Hermetic(dying);
	dying.SetAddress(NkString::Format("http://127.0.0.1:%u", static_cast<unsigned>(port)));
	dying.SetLaunchCommand(command);
	NkString e1;
	NkChrono clock;
	ASSERT_FALSE(dying.EnsureRunning(e1, 20000u));
	ASSERT_TRUE(e1.Find("arrêté seul (code 4)") != NkString::npos);
	ASSERT_TRUE(clock.Elapsed().ToSeconds() < 10.0);

	// Le vrai lancement : l'enfant (ce banc relancé) répond, et c'est LUI qui répond (son pid dans le texte).
	env::SetEnvVar("NK_TRANSCRIPTION_FAKE_CHILD", NkString::Format("%u", static_cast<unsigned>(port)).CStr());
	NkTranscriptionClient c;
	Hermetic(c);
	c.SetAddress(NkString::Format("http://127.0.0.1:%u", static_cast<unsigned>(port)));
	c.SetLaunchCommand(command);
	NkString e2;
	const bool up = c.EnsureRunning(e2, 20000u);
	env::SetEnvVar("NK_TRANSCRIPTION_FAKE_CHILD", "");
	ASSERT_TRUE_MSG(up, e2.CStr());
	const uint32 pid = c.LaunchedProcessId();
	ASSERT_TRUE(pid != 0u && pid != static_cast<uint32>(GetCurrentProcessId()));
	const NkVector<nk_uint8> w = MakeWav(16000u, 0.3);
	NkTranscriptionRequest rq;
	NkTranscriptionResult r;
	ASSERT_TRUE(c.TranscribeWav(w.Data(), w.Size(), rq, r));
	ASSERT_TRUE(SameText(r.text, NkString::Format("enfant %u", static_cast<unsigned>(pid))));

	// Déjà vivant : un second client ne lance rien.
	NkTranscriptionClient second;
	Hermetic(second);
	second.SetAddress(c.Address());
	second.SetLaunchCommand(command);
	NkString e3;
	ASSERT_TRUE(second.EnsureRunning(e3, 5000u));
	ASSERT_EQUAL(0u, second.LaunchedProcessId());

	// L'arrêt : le service que CE banc a lancé (son pid), par /stop, et on attend qu'il soit sorti.
	HANDLE h = OpenProcess(SYNCHRONIZE, FALSE, static_cast<DWORD>(pid));
	NkAIHttpRequest stop;
	stop.post = false;
	stop.url = c.Address() + "/stop";
	stop.timeoutMs = 3000u;
	NkAIHttpResult sr;
	(void)NkAIHttp(stop, sr);
	const bool ended = h && WaitForSingleObject(h, 10000u) == WAIT_OBJECT_0;
	if (h)
		CloseHandle(h);
	ASSERT_TRUE(ended);
	ASSERT_FALSE(c.IsReady());
}
#endif

#if defined(_WIN32)
namespace {
	/// Arrête, par /stop, l'enfant que CE banc a lancé (son pid), et attend qu'il soit sorti (le port redevient libre).
	bool StopChild(const NkString &address, uint32 pid) {
		HANDLE h = pid ? OpenProcess(SYNCHRONIZE, FALSE, static_cast<DWORD>(pid)) : nullptr;
		NkAIHttpRequest stop;
		stop.post = false;
		stop.url = address + "/stop";
		stop.timeoutMs = 3000u;
		NkAIHttpResult sr;
		(void)NkAIHttp(stop, sr);
		const bool ended = h && WaitForSingleObject(h, 10000u) == WAIT_OBJECT_0;
		if (h)
			CloseHandle(h);
		return ended;
	}
} // namespace

// ── LA CARTE D'ABORD, LE PROCESSEUR EN REPLI (26/12/2026, décision du coordinateur) ─────────────────────────────
// La mémoire libre de la carte est SIMULÉE (NK_CARD_FREE_MB) ; les deux « services » sont ce banc relancé, son rôle
// dans la ligne de commande (« --role=carte » répond « carte <pid> », « --role=meurt » meurt au chargement).
TEST_CASE(NKConverseTranscription, CardFirstThenProcessorFallback) {
	uint16 port = 0u;
	{
		NkFakeEars probe;
		ASSERT_TRUE(probe.Listen(39600u));
		port = probe.Port();
	}
	char exe[MAX_PATH] = {0};
	ASSERT_TRUE(GetModuleFileNameA(nullptr, exe, MAX_PATH) > 0);
	const NkString cpu = NkString("\"") + exe + "\"";
	const NkString card = NkString("\"") + exe + "\" --role=carte";
	const NkString dying = NkString("\"") + exe + "\" --role=meurt";
	const NkString address = NkString::Format("http://127.0.0.1:%u", static_cast<unsigned>(port));
	env::SetEnvVar("NK_TRANSCRIPTION_FAKE_CHILD", NkString::Format("%u", static_cast<unsigned>(port)).CStr());
	const NkVector<nk_uint8> w = MakeWav(16000u, 0.3);
	NkTranscriptionRequest rq;
	if (NkFile::Exists(BenchServiceLog().CStr()))
		(void)NkFile::Delete(BenchServiceLog().CStr()); // le journal de CE cas seul

	// 1. La carte a la place : le service part sur la carte.
	env::SetEnvVar("NK_CARD_FREE_MB", "6000");
	NkTranscriptionClient a;
	Hermetic(a);
	a.SetAddress(address);
	a.SetLaunchCommand(cpu);
	a.SetCardCommand(card, 1800u);
	NkString e;
	const bool upA = a.EnsureRunning(e, 20000u);
	NkTranscriptionResult ra;
	const bool okA = upA && a.TranscribeWav(w.Data(), w.Size(), rq, ra);
	const uint32 pidA = a.LaunchedProcessId();
	const bool stopA = StopChild(address, pidA);

	// 2. La carte est PLEINE (500 Mo pour 1800) : le processeur, sans erreur.
	env::SetEnvVar("NK_CARD_FREE_MB", "500");
	NkTranscriptionClient b;
	Hermetic(b);
	b.SetAddress(address);
	b.SetLaunchCommand(cpu);
	b.SetCardCommand(card, 1800u);
	NkString eb;
	const bool upB = b.EnsureRunning(eb, 20000u);
	NkTranscriptionResult rb;
	const bool okB = upB && b.TranscribeWav(w.Data(), w.Size(), rq, rb);
	const uint32 pidB = b.LaunchedProcessId();
	const bool stopB = StopChild(address, pidB);

	// 3. La carte a la place, mais son service MEURT au chargement : le processeur, sans erreur.
	env::SetEnvVar("NK_CARD_FREE_MB", "6000");
	NkTranscriptionClient c;
	Hermetic(c);
	c.SetAddress(address);
	c.SetLaunchCommand(cpu);
	c.SetCardCommand(dying, 1800u);
	NkString ec;
	const bool upC = c.EnsureRunning(ec, 20000u);
	NkTranscriptionResult rcx;
	const bool okC = upC && c.TranscribeWav(w.Data(), w.Size(), rq, rcx);
	const uint32 pidC = c.LaunchedProcessId();
	const bool stopC = StopChild(address, pidC);

	// 4. Carte pleine et AUCUNE commande processeur : une erreur nommée (rien à lancer).
	env::SetEnvVar("NK_CARD_FREE_MB", "500");
	NkTranscriptionClient d;
	Hermetic(d);
	d.SetAddress(address);
	d.SetLaunchCommand(NkString());
	d.SetCardCommand(card, 1800u);
	NkString ed;
	const bool upD = d.EnsureRunning(ed, 5000u);
	env::SetEnvVar("NK_CARD_FREE_MB", "");
	env::SetEnvVar("NK_TRANSCRIPTION_FAKE_CHILD", "");

	ASSERT_TRUE_MSG(okA, e.CStr());
	ASSERT_TRUE(a.LaunchedOnCard());
	ASSERT_TRUE(SameText(ra.text, NkString::Format("carte %u", static_cast<unsigned>(pidA))));
	ASSERT_TRUE(a.LaunchNote().StartsWith("carte : 6000 Mo libres pour 1800"));
	ASSERT_TRUE(stopA);
	ASSERT_TRUE_MSG(okB, eb.CStr());
	ASSERT_FALSE(b.LaunchedOnCard());
	ASSERT_TRUE(SameText(rb.text, NkString::Format("enfant %u", static_cast<unsigned>(pidB))));
	ASSERT_TRUE(b.LaunchNote().Find("carte pleine (500 Mo libres pour 1800)") != NkString::npos);
	ASSERT_TRUE(stopB);
	ASSERT_TRUE_MSG(okC, ec.CStr());
	ASSERT_FALSE(c.LaunchedOnCard());
	ASSERT_TRUE(SameText(rcx.text, NkString::Format("enfant %u", static_cast<unsigned>(pidC))));
	ASSERT_TRUE(c.LaunchNote().Find("n'a pas tenu") != NkString::npos &&
				c.LaunchNote().Find("code 6") != NkString::npos);
	ASSERT_TRUE(stopC);
	ASSERT_FALSE(upD);
	ASSERT_TRUE(ed.Find("aucune commande processeur") != NkString::npos);
	ASSERT_EQUAL(0u, d.LaunchedProcessId());

	// (voix française) LE REPLI N'EST JAMAIS SILENCIEUX : chaque lancement laisse sa ligne au journal ; les deux replis
	// (carte pleine, carte morte) commencent par « REPLI », le lancement sur la carte et l'échec n'en sont pas.
	ASSERT_TRUE(a.ServiceLogPath() == BenchServiceLog());
	const NkString serviceLog =
		NkFile::Exists(BenchServiceLog().CStr()) ? NkFile::ReadAllText(BenchServiceLog().CStr()) : NkString();
	uint32 fallbacks = 0u, lines = 0u;
	for (NkString::SizeType p = serviceLog.Find("REPLI "); p != NkString::npos; p = serviceLog.Find("REPLI ", p + 1u))
		++fallbacks;
	for (NkString::SizeType i = 0; i < serviceLog.Length(); ++i)
		if (serviceLog[i] == '\n')
			++lines;
	ASSERT_EQUAL(4u, lines);
	ASSERT_EQUAL(2u, fallbacks);
	ASSERT_TRUE(serviceLog.Find("REPLI processeur : carte pleine (500 Mo libres pour 1800)") != NkString::npos);
	ASSERT_TRUE(serviceLog.Find("REPLI processeur : le service de la carte n'a pas tenu") != NkString::npos);
	ASSERT_TRUE(serviceLog.Find("-> lancé sur la CARTE") != NkString::npos);
	ASSERT_TRUE(serviceLog.Find("aucune commande processeur") != NkString::npos);
}

// ── LA PLACE SE COMPTE SUR LES PICS DÉCLARÉS (26/12/2026, après l'incident de 13:45) ──────────────────────────
// Un dossier de partage À SOI (dossier temporaire du banc, jamais celui de la machine) ; carte simulée 8192 Mo dont
// 6000 libres « à l'instant » : la mémoire de l'instant dit oui, les déclarations des autres disent non.
TEST_CASE(NKConverseTranscription, CardSharingCountsDeclaredPeaks) {
	uint16 port = 0u;
	{
		NkFakeEars probe;
		ASSERT_TRUE(probe.Listen(39700u));
		port = probe.Port();
	}
	char exe[MAX_PATH] = {0};
	ASSERT_TRUE(GetModuleFileNameA(nullptr, exe, MAX_PATH) > 0);
	const NkString cpu = NkString("\"") + exe + "\"";
	const NkString card = NkString("\"") + exe + "\" --role=carte";
	const NkString address = NkString::Format("http://127.0.0.1:%u", static_cast<unsigned>(port));
	const NkString share = Join(WorkDir(), "partage_carte");
	if (NkDirectory::Exists(share.CStr()))
		NkDirectory::Delete(share.CStr(), true);
	NkDirectory::CreateRecursive(share.CStr());
	const NkString other = Join(share, "un-autre-travail.txt");
	env::SetEnvVar("NK_TRANSCRIPTION_FAKE_CHILD", NkString::Format("%u", static_cast<unsigned>(port)).CStr());
	env::SetEnvVar("NK_CARD_FREE_MB", "6000");
	env::SetEnvVar("NK_CARD_TOTAL_MB", "8192");
	const NkVector<nk_uint8> w = MakeWav(16000u, 0.3);
	NkTranscriptionRequest rq;
	auto client = [&](NkTranscriptionClient &c) {
		Hermetic(c);
		c.SetAddress(address);
		c.SetLaunchCommand(cpu);
		c.SetCardCommand(card, 1800u);
		c.SetCardSharing(share, 600u);
	};

	// 1. Un autre DÉCLARE la carte entière (8000 Mo) : place 8192 - 600 - 8000 < 1800 -> le processeur, rien déclaré.
	ASSERT_TRUE(NkFile::WriteAllText(other.CStr(), "8000 Mo, 2026-12-26 12:50, un autre travail, carte entière\n"));
	NkTranscriptionClient a;
	client(a);
	NkString ea;
	const bool upA = a.EnsureRunning(ea, 20000u);
	NkTranscriptionResult ra;
	const bool okA = upA && a.TranscribeWav(w.Data(), w.Size(), rq, ra);
	const bool declaredA = NkFile::Exists(a.CardDeclarationPath().CStr());
	const uint32 pidA = a.LaunchedProcessId();
	const bool stopA = StopChild(address, pidA);

	// 2. L'autre déclare 1000 Mo : place 6592 >= 1800 -> la carte ; la déclaration existe PENDANT, avec le pid ; à
	//    l'arrêt (StopLaunchedService), elle part.
	ASSERT_TRUE(NkFile::WriteAllText(other.CStr(), "1000 Mo, 2026-12-26 12:50, un autre travail\n"));
	NkTranscriptionClient b;
	client(b);
	NkString eb;
	const bool upB = b.EnsureRunning(eb, 20000u);
	NkTranscriptionResult rb;
	const bool okB = upB && b.TranscribeWav(w.Data(), w.Size(), rq, rb);
	const NkString declB = NkFile::ReadAllText(b.CardDeclarationPath().CStr());
	const uint32 pidB = b.LaunchedProcessId();
	const bool onCardB = b.LaunchedOnCard(); // AVANT l'arrêt (StopLaunchedService le remet à faux)
	const NkString noteB = b.LaunchNote();
	const bool stoppedB = b.StopLaunchedService(10000u);
	const bool goneB = !NkFile::Exists(b.CardDeclarationPath().CStr());

	// 3. Une déclaration de CE service laissée par un mort (pid inexistant) est retirée au lancement suivant.
	ASSERT_TRUE(
		NkFile::WriteAllText(b.CardDeclarationPath().CStr(), "1800 Mo, 2026-12-26 09:00, mort (pid 4294967)\n"));
	NkTranscriptionClient c;
	client(c);
	NkString ec;
	const bool upC = c.EnsureRunning(ec, 20000u);
	const NkString declC = NkFile::ReadAllText(c.CardDeclarationPath().CStr());
	const uint32 pidC = c.LaunchedProcessId();
	const bool onCardC = c.LaunchedOnCard();
	const bool stoppedC = c.StopLaunchedService(10000u);

	// 4. SANS dossier de partage : le besoin PLUS la marge (2500 libres < 1800 + 1000 -> le processeur).
	env::SetEnvVar("NK_CARD_FREE_MB", "2500");
	NkTranscriptionClient d;
	client(d);
	d.SetCardSharing(NkString());
	NkString ed;
	const bool upD = d.EnsureRunning(ed, 20000u);
	const bool cardD = d.LaunchedOnCard();
	const NkString noteD = d.LaunchNote();
	const bool stoppedD = d.StopLaunchedService(10000u);
	env::SetEnvVar("NK_CARD_FREE_MB", "");
	env::SetEnvVar("NK_CARD_TOTAL_MB", "");
	env::SetEnvVar("NK_TRANSCRIPTION_FAKE_CHILD", "");

	ASSERT_TRUE_MSG(okA, ea.CStr());
	ASSERT_FALSE(a.LaunchedOnCard());
	ASSERT_TRUE(SameText(ra.text, NkString::Format("enfant %u", static_cast<unsigned>(pidA))));
	ASSERT_TRUE(a.LaunchNote().Find("carte pleine (place déclarée -408 Mo") != NkString::npos);
	ASSERT_FALSE(declaredA);
	ASSERT_TRUE(stopA);
	ASSERT_TRUE_MSG(okB, eb.CStr());
	ASSERT_TRUE_MSG(onCardB, noteB.CStr());
	ASSERT_TRUE(SameText(rb.text, NkString::Format("carte %u", static_cast<unsigned>(pidB))));
	ASSERT_TRUE(declB.StartsWith("1800 Mo, "));
	ASSERT_TRUE(declB.Find(NkString::Format("(pid %u)", static_cast<unsigned>(pidB)).CStr()) != NkString::npos);
	ASSERT_TRUE(stoppedB && goneB);
	ASSERT_TRUE_MSG(upC && onCardC, ec.CStr());
	ASSERT_TRUE(declC.Find("mort") == NkString::npos);
	ASSERT_TRUE(declC.Find(NkString::Format("(pid %u)", static_cast<unsigned>(pidC)).CStr()) != NkString::npos);
	ASSERT_TRUE(stoppedC);
	ASSERT_TRUE(upD);
	ASSERT_FALSE(cardD);
	ASSERT_TRUE(noteD.Find("carte pleine (2500 Mo libres pour 1800) ; marge 1000 Mo") != NkString::npos);
	ASSERT_TRUE(stoppedD);
}
#endif

// ── LA VOIX (lot 2) : le texte part tel quel, le WAV revient vérifié ──────────────────────────────────────────
TEST_CASE(NKConverseTranscription, SpeechReturnsCheckedWav) {
	NkFakeEars fake;
	const NkVector<nk_uint8> w = MakeWav(24000u, 0.75);
	fake.speechWav = NkString(reinterpret_cast<const char *>(w.Data()), static_cast<NkString::SizeType>(w.Size()));
	ASSERT_TRUE(fake.Start(39660u));
	NkSpeechClient c;
	Hermetic(c);
	c.SetAddress(fake.Address());
	c.SetLaunchCommand(NkString());
	NkSpeechRequest rq;
	rq.text = NkString("Bonjour, je suis Ilyana. « Prête » ?");
	rq.voice = NkString("ff_siwis");
	rq.language = NkString("fr");
	NkSpeechResult r;
	const bool ok = c.Synthesize(rq, r);
	ASSERT_TRUE_MSG(ok, r.error.CStr());
	ASSERT_EQUAL(200u, r.status);
	ASSERT_EQUAL(static_cast<uint32>(w.Size()), static_cast<uint32>(r.wav.Size()));
	bool same = r.wav.Size() == w.Size();
	for (usize i = 0; same && i < w.Size(); ++i)
		same = r.wav[i] == w[i];
	ASSERT_TRUE(same); // les octets du WAV, zéros compris
	ASSERT_EQUAL(24000u, r.info.sampleRate);
	ASSERT_NEAR(0.75, r.info.seconds, 1e-9);
	// Ce qui est parti : le texte TEL QUEL (guillemets et accents), sous « input », la voix, la langue.
	NkJsonDoc d;
	ASSERT_TRUE(d.Read(fake.LastSpeechBody()));
	ASSERT_TRUE(SameText(d.TextOf(d.Root(), "input"), rq.text));
	ASSERT_TRUE(SameText(d.TextOf(d.Root(), "voice"), NkString("ff_siwis")));
	ASSERT_TRUE(SameText(d.TextOf(d.Root(), "language"), NkString("fr")));
	ASSERT_TRUE(SameText(d.TextOf(d.Root(), "response_format"), NkString("wav")));
	// Vers un fichier : les mêmes octets.
	const NkString f = Join(WorkDir(), "voix.wav");
	NkSpeechResult r2;
	ASSERT_TRUE(c.SynthesizeToFile(rq, f.CStr(), r2));
	const NkVector<nk_uint8> back = NkFile::ReadAllBytes(f.CStr());
	ASSERT_EQUAL(static_cast<uint32>(w.Size()), static_cast<uint32>(back.Size()));
	ASSERT_EQUAL(2u, fake.SpeechPosts());
	fake.Stop();
}

// ── LA RÉPONSE DIT QUELLE VOIX A PARLÉ (voix française, 26/12/2026) ─────────────────────────────────────────────
// Le service rend « X-Voix » et « X-Moteur » : le client les rapporte tels quels, sans les deviner. Un service qui ne
// les rend pas (l'ancien) laisse les deux vides, jamais « nina » par défaut. Contre-épreuve :
// NK_SPEECH_MUTATION=voix-ignoree.
TEST_CASE(NKConverseTranscription, SpeechReportsVoiceAndEngine) {
	NkFakeEars fake;
	const NkVector<nk_uint8> w = MakeWav(24000u, 0.5);
	fake.speechWav = NkString(reinterpret_cast<const char *>(w.Data()), static_cast<NkString::SizeType>(w.Size()));
	fake.speechHeaders = NkString("x-VOIX: nina\r\nX-Moteur: libra\r\n");
	ASSERT_TRUE(fake.Start(39720u));
	NkSpeechClient c;
	Hermetic(c);
	c.SetAddress(fake.Address());
	c.SetLaunchCommand(NkString());
	NkSpeechRequest rq;
	rq.text = NkString("Je suis Ilyana, et je te réponds en français.");
	rq.language = NkString("fr");
	NkSpeechResult r;
	ASSERT_TRUE_MSG(c.Synthesize(rq, r), r.error.CStr());
	ASSERT_TRUE(SameText(r.voice, NkString("nina")));
	ASSERT_TRUE(SameText(r.engine, NkString("libra")));
	// Le même service sans ces en-têtes : rien n'est inventé.
	fake.speechHeaders = NkString();
	NkSpeechResult r2;
	ASSERT_TRUE_MSG(c.Synthesize(rq, r2), r2.error.CStr());
	ASSERT_TRUE(r2.voice.Empty());
	ASSERT_TRUE(r2.engine.Empty());
	ASSERT_EQUAL(2u, fake.SpeechPosts());
	fake.Stop();
}

TEST_CASE(NKConverseTranscription, SpeechNamedErrorsNeverSound) {
	NkFakeEars fake;
	const NkVector<nk_uint8> w = MakeWav(24000u, 0.2);
	fake.speechWav = NkString(reinterpret_cast<const char *>(w.Data()), static_cast<NkString::SizeType>(w.Size()));
	ASSERT_TRUE(fake.Start(39660u));
	NkSpeechClient c;
	Hermetic(c);
	c.SetAddress(fake.Address());
	c.SetLaunchCommand(NkString());
	NkSpeechRequest rq;

	// Un texte vide (ou de blancs) ne part pas.
	rq.text = NkString("   \n ");
	NkSpeechResult r1;
	ASSERT_FALSE(c.Synthesize(rq, r1));
	ASSERT_TRUE(r1.error.Find("texte vide") != NkString::npos);
	ASSERT_EQUAL(0u, fake.SpeechPosts());

	// Une réponse 200 qui n'est pas un WAV : erreur nommée, aucun son, aucun fichier.
	rq.text = NkString("Bonjour.");
	fake.forcedStatus = 200u;
	fake.forcedType = NkString("audio/wav");
	fake.forcedBody = NkString("ceci n'est pas un son");
	NkSpeechResult r2;
	const NkString f = Join(WorkDir(), "jamais.wav");
	(void)NkFile::Delete(f.CStr());
	ASSERT_FALSE(c.SynthesizeToFile(rq, f.CStr(), r2));
	ASSERT_TRUE(r2.error.Find("pas un WAV") != NkString::npos);
	ASSERT_EQUAL(0u, static_cast<uint32>(r2.wav.Size()));
	ASSERT_FALSE(NkFile::Exists(f.CStr()));

	// Le service refuse (400, format d'OpenAI) : son message est rendu.
	fake.forcedStatus = 400u;
	fake.forcedType = NkString("application/json");
	fake.forcedBody = NkString("{\"error\":{\"message\":\"voice not found\"}}");
	NkSpeechResult r3;
	ASSERT_FALSE(c.Synthesize(rq, r3));
	ASSERT_EQUAL(400u, r3.status);
	ASSERT_TRUE(r3.error.Find("voice not found") != NkString::npos);
	fake.forcedStatus = 0u;

	// Personne n'écoute.
	const NkString address = fake.Address();
	fake.Stop();
	NkSpeechClient gone;
	Hermetic(gone);
	gone.SetAddress(address);
	gone.SetLaunchCommand(NkString());
	NkSpeechResult r4;
	ASSERT_FALSE(gone.Synthesize(rq, r4));
	ASSERT_TRUE(r4.error.Find("ne répond pas") != NkString::npos);
	NkString e;
	ASSERT_FALSE(gone.EnsureRunning(e, 2000u));
	ASSERT_TRUE(e.Find("NK_SPEECH_COMMAND") != NkString::npos);

	// La voix ne part pas vers une autre machine.
	NkSpeechClient remote;
	Hermetic(remote);
	remote.AllowRemote(false);
	remote.SetAddress(NkString("http://0.0.0.0:11490"));
	NkSpeechResult r5;
	ASSERT_FALSE(remote.Synthesize(rq, r5));
	ASSERT_TRUE(r5.error.Find("adresse refusée") != NkString::npos);
}

// ── LA MESURE, conduite de dehors (un script de mesure, hors du dépôt) ─────────────
// NK_TRANSCRIPTION_SET : un fichier « id<TAB>chemin.wav<TAB>langue » par ligne ; NK_TRANSCRIPTION_OUT : le résultat,
// « id<TAB>ok<TAB>secondes de son<TAB>secondes de calcul<TAB>texte ou erreur ». Sans eux, ce cas ne fait rien : le
// taux d'erreur se juge dehors, sur les textes BRUTS que rend le client (celui des applications, pas une copie).
TEST_CASE(NKConverseTranscription, MeasureSet) {
	const char *set = env::GetEnvVar("NK_TRANSCRIPTION_SET");
	const char *outPath = env::GetEnvVar("NK_TRANSCRIPTION_OUT");
	if (!set || !*set || !outPath || !*outPath)
		return;
	const NkString list = NkFile::ReadAllText(set);
	ASSERT_FALSE(list.Empty());
	NkTranscriptionClient c;
	NkString e;
	ASSERT_TRUE_MSG(c.EnsureRunning(e, 600000u), e.CStr());
	NkString out;
	NkString::SizeType p = 0u;
	uint32 lines = 0u;
	while (p < list.Length()) {
		NkString::SizeType f = list.Find("\n", p);
		if (f == NkString::npos)
			f = list.Length();
		NkString line = list.SubStr(p, f - p);
		p = f + 1u;
		line.Trim();
		const NkString::SizeType t1 = line.Find("\t");
		const NkString::SizeType t2 = t1 == NkString::npos ? NkString::npos : line.Find("\t", t1 + 1u);
		if (line.Empty() || t2 == NkString::npos)
			continue;
		const NkString id = line.SubStr(0, t1);
		const NkString wav = line.SubStr(t1 + 1u, t2 - t1 - 1u);
		NkTranscriptionRequest rq;
		rq.language = line.SubStr(t2 + 1u);
		NkTranscriptionResult r;
		(void)c.TranscribeFile(wav.CStr(), rq, r);
		NkString said = r.ok ? r.text : r.error;
		for (NkString::SizeType k = 0; k < said.Length(); ++k)
			if (said[k] == '\t' || said[k] == '\n' || said[k] == '\r')
				said[k] = ' ';
		out.Append(id);
		out.Append(NkString::Format("\t%d\t%.3f\t%.3f\t", r.ok ? 1 : 0, r.audioSeconds, r.elapsedSeconds));
		out.Append(said);
		out.Append("\n");
		ASSERT_TRUE(NkFile::WriteAllText(outPath, out.CStr())); // à chaque ligne : une coupure garde ce qui est fait
		++lines;
	}
	ASSERT_TRUE(lines > 0u);
}

// ── LA MESURE DE LA VOIX (lot 2), conduite de dehors ────────────────────────────────────────────────────────
// NK_SPEECH_SET : « id<TAB>langue<TAB>voix<TAB>texte » par ligne ; NK_SPEECH_OUT_DIR : un dossier où chaque WAV
// s'écrit (<id>.wav) avec l'index « index.tsv » (id, ok, secondes de son, secondes de calcul, erreur, voix, moteur).
// Sans eux, rien. Le lancement (carte ou repli) se lit dans le journal des services (NK_SERVICES_JOURNAL).
// L'intelligibilité se juge dehors : chaque WAV repasse par les OREILLES (le client d'au-dessus).
TEST_CASE(NKConverseTranscription, SpeechMeasureSet) {
	const char *set = env::GetEnvVar("NK_SPEECH_SET");
	const char *dir = env::GetEnvVar("NK_SPEECH_OUT_DIR");
	if (!set || !*set || !dir || !*dir)
		return;
	const NkString list = NkFile::ReadAllText(set);
	ASSERT_FALSE(list.Empty());
	NkDirectory::CreateRecursive(dir);
	NkSpeechClient c;
	NkString e;
	ASSERT_TRUE_MSG(c.EnsureRunning(e, 600000u), e.CStr());
	// (voix française) Où le service est parti et pourquoi : la mesure le garde à côté de ses WAV.
	ASSERT_TRUE(NkFile::WriteAllText(
		Join(NkString(dir), "lancement.txt").CStr(),
		(NkString(c.LaunchedOnCard() ? "carte\t" : "processeur\t") + c.LaunchNote() + "\n").CStr()));
	NkString index;
	NkString::SizeType p = 0u;
	uint32 lines = 0u;
	while (p < list.Length()) {
		NkString::SizeType f = list.Find("\n", p);
		if (f == NkString::npos)
			f = list.Length();
		NkString line = list.SubStr(p, f - p);
		p = f + 1u;
		while (line.Length() && (line[line.Length() - 1] == '\r' || line[line.Length() - 1] == '\n'))
			line.PopBack();
		const NkString::SizeType t1 = line.Find("\t");
		const NkString::SizeType t2 = t1 == NkString::npos ? NkString::npos : line.Find("\t", t1 + 1u);
		const NkString::SizeType t3 = t2 == NkString::npos ? NkString::npos : line.Find("\t", t2 + 1u);
		if (line.Empty() || t3 == NkString::npos)
			continue;
		NkSpeechRequest rq;
		const NkString id = line.SubStr(0, t1);
		rq.language = line.SubStr(t1 + 1u, t2 - t1 - 1u);
		rq.voice = line.SubStr(t2 + 1u, t3 - t2 - 1u);
		rq.text = line.SubStr(t3 + 1u);
		NkSpeechResult r;
		const NkString wav = Join(NkString(dir), (id + ".wav").CStr());
		(void)c.SynthesizeToFile(rq, wav.CStr(), r);
		NkString why = r.ok ? NkString() : r.error;
		for (NkString::SizeType k = 0; k < why.Length(); ++k)
			if (why[k] == '\t' || why[k] == '\n' || why[k] == '\r')
				why[k] = ' ';
		index.Append(id);
		index.Append(NkString::Format("\t%d\t%.3f\t%.3f\t", r.ok ? 1 : 0, r.info.seconds, r.elapsedSeconds));
		index.Append(why);
		// (voix française) après l'erreur, pour les lecteurs d'avant : la voix et le moteur que le SERVICE dit avoir
		// pris.
		index.Append("\t");
		index.Append(r.voice);
		index.Append("\t");
		index.Append(r.engine);
		index.Append("\n");
		ASSERT_TRUE(NkFile::WriteAllText(Join(NkString(dir), "index.tsv").CStr(), index.CStr()));
		++lines;
	}
	ASSERT_TRUE(lines > 0u);
}
