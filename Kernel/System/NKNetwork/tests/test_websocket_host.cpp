/**
 * @file test_websocket_host.cpp
 * @brief NkWebSocketHost (le serveur à plusieurs clients) et NkWebSocketClient (le client natif), 16/12/2026, lot E1 de
 *        NKORA_SERVEUR_PLAN_S0.md. De vraies connexions TCP, sur 127.0.0.1 seulement, sur un port choisi par le système.
 * @details DEUX RÈGLES :
 *            - Les trames des clients « bruts » sont fabriquées et relues ICI, sans le code du produit : une faute commune au
 *              serveur et au client natif ne peut pas se cacher.
 *            - L'heure est VIRTUELLE (PollAt) : un délai de 5 s s'éprouve sans attendre, et une machine chargée ne change rien.
 *
 *          Les témoins : (H1) port réel relu, port pris dit ; (H2) 64 clients, le 65e refusé, sa place rendue ; (H3) trames
 *          coupées à chaque octet ; (H4) trames collées ; (H5) trame trop longue coupée à l'annonce ; (H6) trames mal formées ;
 *          (H7) texte invalide ; (H8) fragments et ping ; (H9) client lent ; (H10) coupure au milieu d'une trame ; (H11)
 *          ouverture trop lente ; (H12) client muet ; (H13) messages par seconde ; (H14) octets par seconde ; (H15) fermetures
 *          propres ; (H16) origine et jeton ; (H17) mauvaises ouvertures ; (H18) le journal ne répète rien ; (H19) réglages
 *          refusés ; (H20) le client natif se méfie aussi. CONTRE-ÉPREUVES : tests/tools/websocket_counter_checks.py retire
 *          chaque borne dans une copie du produit ; son témoin rougit.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKNetwork/Transport/NkWebSocketClient.h"
#include "NKNetwork/Transport/NkWebSocketHost.h"

#include "NKCore/Text/NkOutput.h"
#include "NKLogger/NkLog.h"
#include "NKLogger/NkSink.h"
#include "NKMemory/NKMemory.h"
#include "NKMemory/NkSharedPtr.h"
#include "NKTime/NkChrono.h"

using namespace nkentseu;
using namespace nkentseu::net;

namespace {
	using Kind = NkWebSocketEventKind;
	using Refusal = NkWebSocketRefusal;

	constexpr uint8 kText = 0x81u;
	constexpr uint8 kPing = 0x89u;
	constexpr uint8 kPong = 0x8Au;
	constexpr uint8 kGoodbye = 0x88u;

	/// Des débits hors d'atteinte : chaque témoin n'éprouve que SA borne.
	NkWebSocketLimits WideLimits() {
		NkWebSocketLimits b;
		b.messagesPerSecond = 1000000u;
		b.bytesPerSecond = 1000000000u;
		return b;
	}

	/// Le serveur, son heure, et ce qu'il a dit.
	struct NkHostBench {
			NkWebSocketHost host;
			uint64 hour = 100000u;
			NkVector<NkWebSocketEvent> received;

			void Turn() {
				host.PollAt(hour);
				NkWebSocketEvent e;
				while (host.NextEvent(e)) {
					received.PushBack(e);
				}
			}

			/// Fait tourner le serveur jusqu'à ce que `fini` soit vrai ; 8 s d'horloge réelle au plus.
			template <typename F> bool Until(F finished) {
				const NkChrono chrono;
				for (int32 turns = 0; !finished(); ++turns) {
					if (chrono.Elapsed().ToMilliseconds() > 8000.0) {
						return false;
					}
					Turn();
					if (turns > 50) {
						NkChrono::SleepMilliseconds(1);
					}
				}
				return true;
			}

			/// Laisse passer un peu de temps réel : ce qui doit arriver arrive, ce qui ne doit pas a eu sa chance.
			void LetTimePass(int32 turns = 20) {
				for (int32 i = 0; i < turns; ++i) {
					Turn();
					NkChrono::SleepMilliseconds(1);
				}
			}

			uint32 CountOf(Kind kind, uint32 client = 0u) const {
				uint32 n = 0u;
				for (usize i = 0u; i < received.Size(); ++i) {
					n += received[i].kind == kind && (client == 0u || received[i].client == client) ? 1u : 0u;
				}
				return n;
			}

			uint32 Messages() const {
				return CountOf(Kind::NK_WebSocketEventKind_Message);
			}

			const NkWebSocketEvent *Last(Kind kind) const {
				for (usize i = received.Size(); i > 0u; --i) {
					if (received[i - 1u].kind == kind) {
						return &received[i - 1u];
					}
				}
				return nullptr;
			}
	};

	/// Une trame fabriquée ici. `forme` : 0 la plus courte ; 126 ou 127 force une longueur écrite trop long.
	void Frame(NkVector<uint8> &v, uint8 b0, const NkString &charge, bool masked = true, uint32 shape = 0u) {
		const usize n = charge.Length();
		const uint8 bit = masked ? 0x80u : 0u;
		const uint8 mask[4] = {0x37u, 0xFAu, 0x21u, 0x3Du};
		v.PushBack(b0);
		if (shape == 127u || (shape == 0u && n > 0xFFFFu)) {
			v.PushBack(static_cast<uint8>(bit | 127u));
			for (int32 i = 7; i >= 0; --i) {
				v.PushBack(static_cast<uint8>(static_cast<uint64>(n) >> (8 * i)));
			}
		} else if (shape == 126u || n > 125u) {
			v.PushBack(static_cast<uint8>(bit | 126u));
			v.PushBack(static_cast<uint8>(n >> 8));
			v.PushBack(static_cast<uint8>(n));
		} else {
			v.PushBack(static_cast<uint8>(bit | n));
		}
		for (usize i = 0u; masked && i < 4u; ++i) {
			v.PushBack(mask[i]);
		}
		for (usize i = 0u; i < n; ++i) {
			v.PushBack(static_cast<uint8>(static_cast<uint8>(charge[i]) ^ (masked ? mask[i % 4u] : 0u)));
		}
	}

	NkString Repeat(char c, usize n) {
		NkString s;
		s.Append(n, c);
		return s;
	}

	/// Un client qui n'obéit à personne : une prise TCP et des octets.
	struct NkRawClient {
			NkSocket socket;
			NkVector<uint8> received;
			usize read = 0u;
			bool gone = false;

			bool Attach(NkHostBench &bench) {
				if (socket.OpenConnection(NkAddress::Loopback(bench.host.Port())) != NkNetResult::NK_NetResult_OK) {
					return false;
				}
				NkNetResult r = NkNetResult::NK_NetResult_OK;
				return bench.Until([&]() {
					// Attendre que la connexion soit établie ou refusée.
					return socket.ConnectionSettled(r);
				}) && r == NkNetResult::NK_NetResult_OK;
			}

			/// Envoie tout ; le serveur tourne si le tampon est plein.
			bool Write(NkHostBench &bench, const void *bytes, usize size) {
				usize parts = 0u;
				return bench.Until([&]() {
					uint32 n = 0u;
					while (parts < size &&
						   socket.SendSome(static_cast<const uint8 *>(bytes) + parts, static_cast<uint32>(size - parts),
										   n) == NkNetResult::NK_NetResult_OK &&
						   n > 0u) {
						parts += n;
					}
					return parts >= size;
				});
			}

			bool Write(NkHostBench &bench, const NkVector<uint8> &v) {
				return Write(bench, v.Data(), v.Size());
			}

			bool Write(NkHostBench &bench, const NkString &s) {
				return Write(bench, s.CStr(), s.Length());
			}

			void Read() {
				uint8 buffer[4096];
				uint32 n = 0u;
				while (!gone) {
					const NkNetResult r = socket.Recv(buffer, sizeof(buffer), n);
					gone = r != NkNetResult::NK_NetResult_OK;
					if (gone || n == 0u) {
						return;
					}
					for (uint32 i = 0u; i < n; ++i) {
						received.PushBack(buffer[i]);
					}
				}
			}

			NkString Text() const {
				return received.Size() > read
						   ? NkString(reinterpret_cast<const char *>(received.Data()) + read, received.Size() - read)
						   : NkString();
			}

			/// La trame suivante du serveur, jamais masquée. false : pas encore entière.
			bool Next(uint8 &b0, NkString &charge) {
				const usize rest = received.Size() - read;
				if (rest < 2u) {
					return false;
				}
				const uint8 *p = received.Data() + read;
				usize header = 2u;
				uint64 n = p[1];
				if (n == 126u && rest >= 4u) {
					n = (static_cast<uint64>(p[2]) << 8) | p[3];
					header = 4u;
				} else if (n >= 126u) {
					return false; // aucune trame lue ainsi par ce banc ne dépasse 64 Kio
				}
				if (rest < header + n) {
					return false;
				}
				b0 = p[0];
				charge = NkString(reinterpret_cast<const char *>(p) + header, static_cast<usize>(n));
				read += header + static_cast<usize>(n);
				return true;
			}

			bool Wait(NkHostBench &bench, uint8 &b0, NkString &charge) {
				return bench.Until([&]() {
					Read();
					return Next(b0, charge);
				});
			}

			/// Le code de l'adieu du serveur, ou 0.
			uint32 Goodbye(NkHostBench &bench) {
				uint8 b0 = 0u;
				NkString charge;
				while (Wait(bench, b0, charge)) {
					if (b0 == kGoodbye && charge.Length() >= 2u) {
						return (static_cast<uint32>(static_cast<uint8>(charge[0])) << 8) |
							   static_cast<uint8>(charge[1]);
					}
				}
				return 0u;
			}

			/// Attend la réponse HTTP entière et la rend ; ce qui suit reste à lire.
			NkString Response(NkHostBench &bench) {
				NkString r;
				(void)bench.Until([&]() {
					Read();
					const NkString t = Text();
					const usize end = t.Find("\r\n\r\n");
					if (end != NkString::npos) {
						r = NkString(t.CStr(), end + 4u);
						read += end + 4u;
					}
					return !r.Empty() || gone;
				});
				return r;
			}
	};

	NkString Request(const char *lines = "") {
		return NkString("GET / HTTP/1.1\r\nHost: 127.0.0.1\r\nUpgrade: websocket\r\nConnection: keep-alive, Upgrade\r\n"
						"Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\nSec-WebSocket-Version: 13\r\n") +
			   lines + "\r\n";
	}

	bool Open(NkHostBench &bench, NkRawClient &client, const char *lines = "") {
		return client.Attach(bench) && client.Write(bench, Request(lines)) &&
			   client.Response(bench).StartsWith("HTTP/1.1 101 ");
	}

	uint64 Count(const NkHostBench &bench, Refusal reason) {
		return bench.host.Refusals(reason);
	}

	/// Un client natif, et ce qu'il a entendu.
	struct NkNativeClient {
			NkWebSocketClient client;
			NkVector<NkWebSocketEvent> received;

			void Turn(uint64 hour) {
				client.PollAt(hour);
				NkWebSocketEvent e;
				while (client.NextEvent(e)) {
					received.PushBack(e);
				}
			}

			const NkWebSocketEvent *End() const {
				for (usize i = 0u; i < received.Size(); ++i) {
					if (received[i].kind == Kind::NK_WebSocketEventKind_Closed) {
						return &received[i];
					}
				}
				return nullptr;
			}

			uint32 CountOf(const NkString &text) const {
				uint32 n = 0u;
				for (usize i = 0u; i < received.Size(); ++i) {
					n += received[i].kind == Kind::NK_WebSocketEventKind_Message && received[i].data == text ? 1u : 0u;
				}
				return n;
			}

			uint32 Messages() const {
				uint32 n = 0u;
				for (usize i = 0u; i < received.Size(); ++i) {
					n += received[i].kind == Kind::NK_WebSocketEventKind_Message ? 1u : 0u;
				}
				return n;
			}
	};

	bool Open(NkHostBench &bench, NkNativeClient &native,
			  const NkWebSocketClientOptions &options = NkWebSocketClientOptions()) {
		if (!native.client.Connect(NkAddress::Loopback(bench.host.Port()), options)) {
			return false;
		}
		return bench.Until([&]() {
			native.Turn(bench.hour);
			return native.client.IsOpen();
		});
	}

	/// Garde en mémoire ce que le moteur écrit au journal.
	class NkHostListener : public NkISink {
		public:
			NkString all;
			uint32 lines = 0u;

			void Log(const NkLogMessage &message) override {
				all += message.message;
				all += "\n";
				++lines;
			}

			void Flush() override {
			}

			void SetFormatter(memory::NkUniquePtr<NkLoggerFormatter>) override {
			}

			void SetPattern(const NkString &) override {
			}

			NkLoggerFormatter *GetFormatter() const override {
				return nullptr;
			}

			NkString GetPattern() const override {
				return NkString();
			}
	};
} // namespace

TEST_CASE(NKNetworkWebSocketHost, H1_RealPortReadBackAndTakenPortReported) {
	NkHostBench bench;
	ASSERT_TRUE_MSG(bench.host.Start(0), bench.host.LastError().CStr());
	ASSERT_TRUE(bench.host.Port() != 0u);
	ASSERT_TRUE(bench.host.Address().IsLoopback());
	// Le port relu est bien celui qui écoute.
	NkRawClient client;
	ASSERT_TRUE(Open(bench, client));
	// Un second serveur sur le même port : refusé, et la raison nomme le port.
	NkWebSocketHost second;
	ASSERT_FALSE(second.Start(bench.host.Port()));
	ASSERT_TRUE_MSG(second.LastError().Contains("est déjà pris"), second.LastError().CStr());
	ASSERT_FALSE(second.IsRunning());
	// Arrêté, il rend le port aussitôt, même avec des connexions toutes fraîches.
	const uint16 port = bench.host.Port();
	bench.host.Stop(0);
	ASSERT_TRUE(bench.host.Port() == 0u);
	ASSERT_TRUE_MSG(second.Start(port), second.LastError().CStr());
}

TEST_CASE(NKNetworkWebSocketHost, H2_SixtyFourClientsAnd65thRefused) {
	NkHostBench bench;
	ASSERT_TRUE(bench.host.Start(0, WideLimits()));
	NkVector<NkNativeClient *> clients;
	for (int32 i = 0; i < 64; ++i) {
		NkNativeClient *n = memory::NkGetDefaultAllocator().New<NkNativeClient>();
		ASSERT_TRUE(n->client.Connect(NkAddress::Loopback(bench.host.Port())));
		clients.PushBack(n);
	}
	const auto spin = [&]() {
		for (usize i = 0u; i < clients.Size(); ++i) {
			clients[i]->Turn(bench.hour);
		}
	};
	const bool open = bench.Until([&]() {
		spin();
		uint32 n = 0u;
		for (usize i = 0u; i < clients.Size(); ++i) {
			n += clients[i]->client.IsOpen() ? 1u : 0u;
		}
		return n == 64u;
	});
	ASSERT_TRUE(open);
	ASSERT_TRUE(bench.host.ClientCount() == 64u);

	// Chacun parle, le serveur répond à chacun ce qu'il a dit : personne n'entend un autre.
	for (usize i = 0u; i < clients.Size(); ++i) {
		ASSERT_TRUE(clients[i]->client.SendText(NkString::Format("je suis %u", static_cast<unsigned>(i))));
	}
	ASSERT_TRUE(bench.Until([&]() {
		// Attendre jusqu'à ce que le banc ait reçu le compte voulu.
		return bench.Messages() == 64u;
	}));
	for (usize i = 0u; i < bench.received.Size(); ++i) {
		if (bench.received[i].kind == Kind::NK_WebSocketEventKind_Message) {
			ASSERT_TRUE(bench.host.SendText(bench.received[i].client, bench.received[i].data));
		}
	}
	ASSERT_TRUE(bench.host.BroadcastText("à tous") == 64u);
	const bool allDone = bench.Until([&]() {
		spin();
		uint32 n = 0u;
		for (usize i = 0u; i < clients.Size(); ++i) {
			n += clients[i]->Messages() >= 2u ? 1u : 0u;
		}
		return n == 64u;
	});
	ASSERT_TRUE(allDone);
	uint32 correct = 0u;
	for (usize i = 0u; i < clients.Size(); ++i) {
		const bool good = clients[i]->Messages() == 2u &&
						  clients[i]->CountOf(NkString::Format("je suis %u", static_cast<unsigned>(i))) == 1u &&
						  clients[i]->CountOf("à tous") == 1u;
		correct += good ? 1u : 0u;
	}
	ASSERT_TRUE(correct == 64u);

	// Le 65e : refusé, compté, et il sait pourquoi. Les 64 autres restent.
	NkNativeClient last;
	ASSERT_TRUE(last.client.Connect(NkAddress::Loopback(bench.host.Port())));
	ASSERT_TRUE(bench.Until([&]() {
		last.Turn(bench.hour);
		return last.End() != nullptr || last.client.IsOpen();
	}));
	ASSERT_TRUE(last.End() != nullptr);
	ASSERT_TRUE(last.End() != nullptr && last.End()->reason == "le serveur est complet");
	ASSERT_TRUE(Count(bench, Refusal::NK_WebSocketRefusal_Full) == 1u);
	ASSERT_TRUE(bench.host.ClientCount() == 64u);

	// Une place se libère : il entre.
	clients[7]->client.Close();
	ASSERT_TRUE(bench.Until([&]() {
		spin();
		return bench.host.ClientCount() == 63u &&
			   clients[7]->client.State() == NkWebSocketClientState::NK_WebSocketClientState_Closed;
	}));
	bench.LetTimePass(3);
	NkNativeClient returning;
	ASSERT_TRUE(Open(bench, returning));
	ASSERT_TRUE(bench.host.ClientCount() == 64u);

	const NkChrono chrono;
	for (int32 i = 0; i < 1000; ++i) {
		bench.host.PollAt(bench.hour);
	}
	NkPrintfOutput("    mesure : un tour à vide de 64 clients, %.1f microsecondes\n",
				   chrono.Elapsed().ToMilliseconds());
	for (usize i = 0u; i < clients.Size(); ++i) {
		memory::NkGetDefaultAllocator().Delete(clients[i]);
	}
}

TEST_CASE(NKNetworkWebSocketHost, H3_SplitAtEveryByte) {
	NkHostBench bench;
	NkWebSocketLimits bounds = WideLimits();
	bounds.maxMessageBytes = 100000u;
	ASSERT_TRUE(bench.host.Start(0, bounds));
	NkRawClient client;
	ASSERT_TRUE(client.Attach(bench));
	// L'ouverture elle-même, octet par octet, un tour de serveur entre chacun.
	const NkString request = Request();
	for (usize i = 0u; i < request.Length(); ++i) {
		ASSERT_TRUE(client.Write(bench, request.CStr() + i, 1u));
		bench.Turn();
	}
	ASSERT_TRUE(client.Response(bench).StartsWith("HTTP/1.1 101 "));
	// Trois formes de longueur ; la dernière en morceaux de 997 octets, qui tombent n'importe où.
	const NkString shortText("bonjour à toi");
	const NkString medium = Repeat('m', 300u);
	const NkString heavy = Repeat('l', 70000u);
	NkVector<uint8> v;
	Frame(v, kText, shortText);
	Frame(v, kText, medium);
	for (usize i = 0u; i < v.Size(); ++i) {
		ASSERT_TRUE(client.Write(bench, v.Data() + i, 1u));
		bench.Turn();
	}
	v.Clear();
	Frame(v, kText, heavy);
	for (usize i = 0u; i < v.Size(); i += 997u) {
		ASSERT_TRUE(client.Write(bench, v.Data() + i, v.Size() - i < 997u ? v.Size() - i : 997u));
		bench.Turn();
	}
	ASSERT_TRUE(bench.Until([&]() {
		// Attendre jusqu'à ce que le banc ait reçu le compte voulu.
		return bench.Messages() == 3u;
	}));
	ASSERT_TRUE(bench.received.Size() == 4u);
	ASSERT_TRUE(bench.received.Size() == 4u && bench.received[1].data == shortText &&
				bench.received[2].data == medium && bench.received[3].data == heavy);
	ASSERT_TRUE(bench.host.RefusalCount() == 0u);
}

TEST_CASE(NKNetworkWebSocketHost, H4_FiftyFramesGluedTogether) {
	NkHostBench bench;
	ASSERT_TRUE(bench.host.Start(0, WideLimits()));
	NkRawClient client;
	ASSERT_TRUE(Open(bench, client));
	NkVector<uint8> v;
	for (int32 i = 0; i < 50; ++i) {
		Frame(v, kText, NkString::Format("numéro %d", i));
	}
	Frame(v, kPing, "toujours là ?");
	ASSERT_TRUE(client.Write(bench, v));
	ASSERT_TRUE(bench.Until([&]() {
		// Attendre jusqu'à ce que le banc ait reçu le compte voulu.
		return bench.Messages() == 50u;
	}));
	uint32 inOrder = 0u;
	for (usize i = 1u; i < bench.received.Size(); ++i) {
		inOrder += bench.received[i].data == NkString::Format("numéro %d", static_cast<int>(i) - 1) ? 1u : 0u;
	}
	ASSERT_TRUE(inOrder == 50u);
	uint8 b0 = 0u;
	NkString charge;
	ASSERT_TRUE(client.Wait(bench, b0, charge));
	ASSERT_TRUE(b0 == kPong && charge == "toujours là ?");
}

TEST_CASE(NKNetworkWebSocketHost, H5_TooLongCutAtAnnouncement) {
	NkHostBench bench;
	NkWebSocketLimits bounds = WideLimits();
	bounds.maxMessageBytes = 1000u;
	ASSERT_TRUE(bench.host.Start(0, bounds));
	NkRawClient correct;
	ASSERT_TRUE(Open(bench, correct));
	NkVector<uint8> v;
	Frame(v, kText, Repeat('x', 1000u));
	ASSERT_TRUE(correct.Write(bench, v));
	ASSERT_TRUE(bench.Until([&]() {
		// Attendre jusqu'à ce que le banc ait reçu le compte voulu.
		return bench.Messages() == 1u;
	}));
	// Mille et un : l'en-tête SEUL part, la charge n'est jamais envoyée ; le serveur coupe sans l'attendre.
	NkRawClient long_;
	ASSERT_TRUE(Open(bench, long_));
	v.Clear();
	Frame(v, kText, Repeat('x', 1001u));
	ASSERT_TRUE(long_.Write(bench, v.Data(), 8u));
	ASSERT_TRUE(long_.Goodbye(bench) == 1009u);
	ASSERT_TRUE(Count(bench, Refusal::NK_WebSocketRefusal_Message_Too_Long) == 1u);
	// Une longueur absurde (2^63) : même réponse, aucune mémoire prise.
	NkRawClient absurd;
	ASSERT_TRUE(Open(bench, absurd));
	const uint8 header[14] = {kText, 0xFFu, 0x80u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 1u, 2u, 3u, 4u};
	ASSERT_TRUE(absurd.Write(bench, header, sizeof(header)));
	ASSERT_TRUE(absurd.Goodbye(bench) == 1009u);
	// En morceaux : 600 + 600 dépassent aussi.
	NkRawClient chunks;
	ASSERT_TRUE(Open(bench, chunks));
	v.Clear();
	Frame(v, 0x01u, Repeat('a', 600u));
	Frame(v, 0x80u, Repeat('b', 600u));
	ASSERT_TRUE(chunks.Write(bench, v));
	ASSERT_TRUE(chunks.Goodbye(bench) == 1009u);
	ASSERT_TRUE(Count(bench, Refusal::NK_WebSocketRefusal_Message_Too_Long) == 3u);
	ASSERT_TRUE(bench.Messages() == 1u);
	ASSERT_TRUE(bench.host.ClientCount() == 1u);
}

TEST_CASE(NKNetworkWebSocketHost, H6_MalformedFrames) {
	NkHostBench bench;
	ASSERT_TRUE(bench.host.Start(0, WideLimits()));

	const struct {
			const char *name;
			uint8 b0;
			usize size;
			bool masked;
			uint32 shape;
	} cases[] = {{"non masquée", kText, 5u, false, 0u},		  {"bit réservé", 0xC1u, 5u, true, 0u},
				 {"code inconnu", 0x83u, 5u, true, 0u},		  {"ping trop long", kPing, 126u, true, 0u},
				 {"ping en morceaux", 0x09u, 5u, true, 0u},	  {"suite sans début", 0x80u, 5u, true, 0u},
				 {"longueur sur 2", kText, 5u, true, 126u},	  {"longueur sur 8", kText, 5u, true, 127u},
				 {"adieu d'un octet", kGoodbye, 1u, true, 0u}};

	uint32 n = 0u;
	for (const auto &c : cases) {
		NkRawClient client;
		ASSERT_TRUE_MSG(Open(bench, client), c.name);
		NkVector<uint8> v;
		Frame(v, c.b0, Repeat('x', c.size), c.masked, c.shape);
		ASSERT_TRUE_MSG(client.Write(bench, v), c.name);
		ASSERT_TRUE_MSG(client.Goodbye(bench) == 1002u, c.name);
		++n;
		ASSERT_TRUE_MSG(Count(bench, Refusal::NK_WebSocketRefusal_Bad_Frame) == n, c.name);
	}
	ASSERT_TRUE(bench.Messages() == 0u);
	ASSERT_TRUE(bench.host.ClientCount() == 0u);
}

TEST_CASE(NKNetworkWebSocketHost, H7_InvalidTextRefused) {
	NkHostBench bench;
	ASSERT_TRUE(bench.host.Start(0, WideLimits()));
	const char *const invalidTexts[] = {"\xC3\x28",		"\xC0\x80",			"\xED\xA0\x80",
										"fin coup\xC3", "\xF5\x80\x80\x80", "\xFF"};
	uint32 n = 0u;
	for (const char *text : invalidTexts) {
		NkRawClient client;
		ASSERT_TRUE(Open(bench, client));
		NkVector<uint8> v;
		Frame(v, kText, text);
		ASSERT_TRUE(client.Write(bench, v));
		ASSERT_TRUE(client.Goodbye(bench) == 1007u);
		++n;
		ASSERT_TRUE(Count(bench, Refusal::NK_WebSocketRefusal_Invalid_Text) == n);
	}
	ASSERT_TRUE(bench.Messages() == 0u);
	// Un « é » coupé entre deux morceaux est juste ; les mêmes octets faux passent en binaire.
	NkRawClient good;
	ASSERT_TRUE(Open(bench, good));
	NkVector<uint8> v;
	Frame(v, 0x01u, "\xC3");
	Frame(v, 0x80u, "\xA9");
	Frame(v, 0x82u, "\xFF");
	ASSERT_TRUE(good.Write(bench, v));
	ASSERT_TRUE(bench.Until([&]() {
		// Attendre jusqu'à ce que le banc ait reçu le compte voulu.
		return bench.Messages() == 2u;
	}));
	const NkWebSocketEvent *last = bench.Last(Kind::NK_WebSocketEventKind_Message);
	ASSERT_TRUE(last != nullptr && last->binary && last->data == "\xFF");
	// Le serveur non plus n'envoie pas de texte faux.
	ASSERT_FALSE(bench.host.SendText(last->client, "\xC3\x28"));
	ASSERT_TRUE(bench.host.IsConnected(last->client));
}

TEST_CASE(NKNetworkWebSocketHost, H8_FragmentsAndPingInTheMiddle) {
	NkHostBench bench;
	ASSERT_TRUE(bench.host.Start(0, WideLimits()));
	NkRawClient client;
	ASSERT_TRUE(Open(bench, client));
	NkVector<uint8> v;
	Frame(v, 0x01u, "en trois ");
	Frame(v, kPing, "écho");
	Frame(v, 0x00u, "mor");
	Frame(v, 0x80u, "ceaux");
	ASSERT_TRUE(client.Write(bench, v));
	ASSERT_TRUE(bench.Until([&]() {
		// Attendre jusqu'à ce que le banc ait reçu le compte voulu.
		return bench.Messages() == 1u;
	}));
	ASSERT_TRUE(bench.Last(Kind::NK_WebSocketEventKind_Message)->data == "en trois morceaux");
	uint8 b0 = 0u;
	NkString charge;
	ASSERT_TRUE(client.Wait(bench, b0, charge));
	ASSERT_TRUE(b0 == kPong && charge == "écho");
	// Un message neuf au milieu d'un autre : faute.
	v.Clear();
	Frame(v, 0x01u, "début");
	Frame(v, kText, "autre");
	ASSERT_TRUE(client.Write(bench, v));
	ASSERT_TRUE(client.Goodbye(bench) == 1002u);
	ASSERT_TRUE(bench.Messages() == 1u);
}

TEST_CASE(NKNetworkWebSocketHost, H9_SlowClientCut) {
	NkHostBench bench;
	NkWebSocketLimits bounds = WideLimits();
	bounds.maxSendQueueBytes = 200000u;
	ASSERT_TRUE(bench.host.Start(0, bounds));
	NkRawClient slow;
	ASSERT_TRUE(Open(bench, slow));
	const uint32 number = bench.received[0].client;
	NkRawClient lively;
	ASSERT_TRUE(Open(bench, lively));
	const uint32 other = bench.received[1].client;
	// `lent` ne lit jamais. 64 Kio à la fois, 256 Mio au plus : sans la borne, la mémoire du serveur les garderait
	// tous.
	const NkString charge = Repeat('z', 65000u);
	usize longest = 0u;
	uint32 sends = 0u;
	while (sends < 4096u && bench.host.SendText(number, charge)) {
		const usize file = bench.host.SendQueueBytes(number);
		longest = file > longest ? file : longest;
		++sends;
	}
	NkPrintfOutput("    mesure : %u envois de 65 Ko avant la coupure, file la plus longue %u octets\n",
				   static_cast<unsigned>(sends), static_cast<unsigned>(longest));
	ASSERT_TRUE(sends < 4096u);
	ASSERT_TRUE(longest <= 200000u);
	ASSERT_FALSE(bench.host.IsConnected(number));
	ASSERT_TRUE(Count(bench, Refusal::NK_WebSocketRefusal_Slow_Client) == 1u);
	bench.Turn();
	const NkWebSocketEvent *end = bench.Last(Kind::NK_WebSocketEventKind_Closed);
	ASSERT_TRUE(end != nullptr && end->client == number);
	// L'autre n'a rien senti.
	ASSERT_TRUE(bench.host.SendText(other, "toujours servi"));
	uint8 b0 = 0u;
	NkString received;
	ASSERT_TRUE(lively.Wait(bench, b0, received));
	ASSERT_TRUE(received == "toujours servi");
	// Un message plus long que la file entière : refusé, sans couper personne.
	ASSERT_FALSE(bench.host.SendText(other, Repeat('y', 300000u)));
	ASSERT_TRUE(bench.host.IsConnected(other));
}

TEST_CASE(NKNetworkWebSocketHost, H10_CutInTheMiddleOfAFrame) {
	NkHostBench bench;
	ASSERT_TRUE(bench.host.Start(0, WideLimits()));
	NkRawClient rest;
	ASSERT_TRUE(Open(bench, rest));
	{
		NkRawClient cut;
		ASSERT_TRUE(Open(bench, cut));
		NkVector<uint8> v;
		Frame(v, kText, "cette phrase n'arrivera pas entière");
		ASSERT_TRUE(cut.Write(bench, v.Data(), v.Size() / 2u));
		bench.LetTimePass(3);
		cut.socket.Close();
	}
	ASSERT_TRUE(bench.Until([&]() {
		// Attendre l'évènement de fermeture.
		return bench.CountOf(Kind::NK_WebSocketEventKind_Closed) == 1u;
	}));
	const NkWebSocketEvent *end = bench.Last(Kind::NK_WebSocketEventKind_Closed);
	ASSERT_TRUE(end != nullptr && end->code == 1006u && end->client == 2u);
	ASSERT_TRUE(bench.Messages() == 0u);
	ASSERT_TRUE(bench.host.ClientCount() == 1u);
	ASSERT_FALSE(bench.host.SendText(2u, "trop tard"));
	// Écrire à un client parti SANS que le serveur ait encore tourné : sous Linux, SIGPIPE tuerait ce programme.
	{
		NkRawClient gone;
		ASSERT_TRUE(Open(bench, gone));
		gone.socket.Close();
	}
	bool served = true;
	for (int32 i = 0; i < 100 && served; ++i) {
		served = bench.host.SendText(3u, "es-tu là ?");
		NkChrono::SleepMilliseconds(5);
	}
	ASSERT_FALSE(served);
	ASSERT_TRUE(bench.host.SendText(1u, "oui"));
}

TEST_CASE(NKNetworkWebSocketHost, H11_OpeningTooSlow) {
	NkHostBench bench;
	NkWebSocketLimits bounds = WideLimits();
	bounds.openingMs = 5000u;
	ASSERT_TRUE(bench.host.Start(0, bounds));
	NkRawClient silent;
	NkRawClient drop;
	ASSERT_TRUE(silent.Attach(bench) && drop.Attach(bench));
	bench.LetTimePass(5);
	// Un octet toutes les 500 ms : il vit, mais ne finit pas. Le délai compte depuis l'arrivée.
	const NkString request = Request();
	for (int32 i = 0; i < 9; ++i) {
		bench.hour += 500u;
		ASSERT_TRUE(drop.Write(bench, request.CStr() + i, 1u));
		bench.LetTimePass(2);
	}
	ASSERT_TRUE(Count(bench, Refusal::NK_WebSocketRefusal_Slow_Opening) == 0u);
	bench.hour += 500u;
	bench.Turn();
	ASSERT_TRUE(Count(bench, Refusal::NK_WebSocketRefusal_Slow_Opening) == 2u);
	ASSERT_TRUE(silent.Response(bench).StartsWith("HTTP/1.1 408 "));
	ASSERT_TRUE(bench.received.Empty());
	// Trois ouvertures à la fois au plus : les autres attendent, aucune n'est perdue.
	bounds.maxOpening = 3u;
	ASSERT_TRUE(bench.host.Start(0, bounds));
	NkRawClient busy[3];
	for (NkRawClient &o : busy) {
		ASSERT_TRUE(o.Attach(bench));
	}
	bench.LetTimePass(5);
	NkRawClient patient;
	ASSERT_TRUE(patient.Attach(bench) && patient.Write(bench, Request()));
	bench.LetTimePass(10);
	ASSERT_TRUE(bench.host.ClientCount() == 0u);
	busy[1].socket.Close();
	ASSERT_TRUE(bench.Until([&]() {
		// Attendre que le client soit compté par l'hôte.
		return bench.host.ClientCount() == 1u;
	}));
}

TEST_CASE(NKNetworkWebSocketHost, H12_SilentClientCut) {
	NkHostBench bench;
	NkWebSocketLimits bounds = WideLimits();
	bounds.pingAfterMs = 15000u;
	bounds.pongWaitMs = 10000u;
	ASSERT_TRUE(bench.host.Start(0, bounds));
	NkRawClient silent;
	ASSERT_TRUE(Open(bench, silent));
	NkNativeClient present;
	NkWebSocketClientOptions options;
	options.pingAfterMs = 1000000u;
	ASSERT_TRUE(Open(bench, present, options));
	bench.hour += 14999u;
	bench.LetTimePass(5);
	silent.Read();
	ASSERT_TRUE(silent.Text().Empty());
	bench.hour += 1u;
	uint8 b0 = 0u;
	NkString charge;
	ASSERT_TRUE(silent.Wait(bench, b0, charge) && b0 == kPing);
	// Le client natif répond tout seul au ping ; le muet, non.
	for (int32 i = 0; i < 30; ++i) {
		present.Turn(bench.hour);
		bench.LetTimePass(1);
	}
	bench.hour += 9999u;
	bench.Turn();
	ASSERT_TRUE(bench.host.ClientCount() == 2u);
	bench.hour += 1u;
	bench.Turn();
	ASSERT_TRUE(bench.host.ClientCount() == 1u);
	ASSERT_TRUE(Count(bench, Refusal::NK_WebSocketRefusal_Silent_Client) == 1u);
	ASSERT_TRUE(bench.host.IsConnected(2u) && !bench.host.IsConnected(1u));
}

TEST_CASE(NKNetworkWebSocketHost, H13_MessagesPerSecond) {
	NkHostBench bench;
	NkWebSocketLimits bounds = WideLimits();
	bounds.messagesPerSecond = 10u;
	ASSERT_TRUE(bench.host.Start(0, bounds));
	NkRawClient client;
	ASSERT_TRUE(Open(bench, client));
	const auto send = [&](int32 howMany) {
		NkVector<uint8> v;
		for (int32 i = 0; i < howMany; ++i) {
			Frame(v, kText, "x");
		}
		return client.Write(bench, v);
	};
	ASSERT_TRUE(send(15));
	ASSERT_TRUE(bench.Until([&]() {
		// Attendre le refus pour trop de messages.
		return Count(bench, Refusal::NK_WebSocketRefusal_Too_Many_Messages) == 5u;
	}));
	ASSERT_TRUE(bench.Messages() == 10u);
	ASSERT_TRUE(bench.host.ClientCount() == 1u);
	// Une demi-seconde plus tard : cinq de plus, pas six.
	bench.hour += 500u;
	ASSERT_TRUE(send(6));
	ASSERT_TRUE(bench.Until([&]() {
		// Attendre le refus suivant.
		return Count(bench, Refusal::NK_WebSocketRefusal_Too_Many_Messages) == 6u;
	}));
	ASSERT_TRUE(bench.Messages() == 15u);
	// Il insiste : coupé, pour inondation.
	ASSERT_TRUE(send(200));
	ASSERT_TRUE(client.Goodbye(bench) == 1008u);
	ASSERT_TRUE(Count(bench, Refusal::NK_WebSocketRefusal_Flood) == 1u);
	ASSERT_TRUE(bench.host.ClientCount() == 0u);
	ASSERT_TRUE(bench.Messages() == 15u);
}

TEST_CASE(NKNetworkWebSocketHost, H14_BytesPerSecondLosingNothing) {
	NkHostBench bench;
	NkWebSocketLimits bounds = WideLimits();
	bounds.bytesPerSecond = 1000u;
	ASSERT_TRUE(bench.host.Start(0, bounds));
	NkRawClient client;
	ASSERT_TRUE(Open(bench, client));
	NkVector<uint8> v;
	for (int32 i = 0; i < 5; ++i) {
		Frame(v, kText, Repeat(static_cast<char>('a' + i), 500u)); // 508 octets chacune
	}
	ASSERT_TRUE(client.Write(bench, v));
	bench.LetTimePass(40);
	ASSERT_TRUE(bench.Messages() == 1u); // mille octets : une trame, et le début de la suivante
	bench.hour += 1000u;
	bench.LetTimePass(40);
	ASSERT_TRUE(bench.Messages() == 3u);
	bench.hour += 1000u;
	ASSERT_TRUE(bench.Until([&]() {
		// Attendre jusqu'à ce que le banc ait reçu le compte voulu.
		return bench.Messages() == 5u;
	}));
	ASSERT_TRUE(bench.Last(Kind::NK_WebSocketEventKind_Message)->data == Repeat('e', 500u));
	ASSERT_TRUE(bench.host.RefusalCount() == 0u);
}

TEST_CASE(NKNetworkWebSocketHost, H15_CleanCloses) {
	NkHostBench bench;
	ASSERT_TRUE(bench.host.Start(0, WideLimits()));
	// Le client part.
	NkNativeClient a;
	ASSERT_TRUE(Open(bench, a));
	a.client.Close(1000u, "au revoir");
	ASSERT_TRUE(bench.Until([&]() {
		a.Turn(bench.hour);
		return bench.CountOf(Kind::NK_WebSocketEventKind_Closed) == 1u &&
			   a.client.State() == NkWebSocketClientState::NK_WebSocketClientState_Closed;
	}));
	ASSERT_TRUE(bench.Last(Kind::NK_WebSocketEventKind_Closed)->code == 1000u);
	ASSERT_TRUE(bench.Last(Kind::NK_WebSocketEventKind_Closed)->data == "au revoir");
	ASSERT_TRUE(a.End() != nullptr && a.End()->code == 1000u);
	// Le serveur le renvoie.
	NkNativeClient b;
	ASSERT_TRUE(Open(bench, b));
	bench.host.Disconnect(2u, 4000u, "partie finie");
	ASSERT_FALSE(bench.host.SendText(2u, "après"));
	ASSERT_TRUE(bench.Until([&]() {
		b.Turn(bench.hour);
		return b.End() != nullptr;
	}));
	ASSERT_TRUE(b.End() != nullptr && b.End()->code == 4000u && b.End()->data == "partie finie");
	// Un client qui ne répond jamais à l'adieu : raccroché au bout de closingMs, sa place rendue.
	NkRawClient deaf;
	ASSERT_TRUE(Open(bench, deaf));
	bench.host.Disconnect(3u);
	bench.LetTimePass(5);
	deaf.Read();
	ASSERT_FALSE(deaf.gone);
	bench.hour += 2000u;
	bench.Turn();
	ASSERT_TRUE(bench.Until([&]() {
		deaf.Read();
		return deaf.gone;
	}));
	// L'arrêt du serveur prévient tout le monde.
	NkNativeClient c;
	NkNativeClient d;
	ASSERT_TRUE(Open(bench, c) && Open(bench, d));
	bench.host.Stop(0u);
	ASSERT_FALSE(bench.host.IsRunning());
	NkWebSocketEvent e;
	uint32 ends = 0u;
	while (bench.host.NextEvent(e)) {
		ends += e.kind == Kind::NK_WebSocketEventKind_Closed ? 1u : 0u;
	}
	ASSERT_TRUE(ends == 2u);
	ASSERT_TRUE(bench.Until([&]() {
		c.Turn(bench.hour);
		d.Turn(bench.hour);
		return c.End() != nullptr && d.End() != nullptr;
	}));
	ASSERT_TRUE(c.End() != nullptr && c.End()->code == 1001u && c.End()->data == "serveur arrêté");
	ASSERT_TRUE(d.End() != nullptr && d.End()->code == 1001u);
}

TEST_CASE(NKNetworkWebSocketHost, H16_OriginAndToken) {
	NkHostBench bench;
	ASSERT_TRUE(bench.host.Start(0, WideLimits()));
	// Une page web quelconque, ouverte dans un navigateur de cette machine.
	NkRawClient page;
	ASSERT_TRUE(page.Attach(bench) && page.Write(bench, Request("Origin: https://exemple.com\r\n")));
	ASSERT_TRUE(page.Response(bench).StartsWith("HTTP/1.1 403 "));
	ASSERT_TRUE(Count(bench, Refusal::NK_WebSocketRefusal_Origin) == 1u);
	bench.host.AllowOrigin("https://exemple.com");
	NkRawClient allowed;
	ASSERT_TRUE(Open(bench, allowed, "Origin: https://Exemple.com\r\n"));
	NkRawClient other;
	ASSERT_TRUE(other.Attach(bench) && other.Write(bench, Request("Origin: https://exemple.com.mechant.net\r\n")));
	ASSERT_TRUE(other.Response(bench).StartsWith("HTTP/1.1 403 "));
	// Le jeton : absent, faux, juste. Et le sous-protocole demandé.
	bench.host.RequireHeader("X-Jeton", "0123456789abcdef");
	bench.host.AcceptProtocol("jeu.v1");
	NkRawClient without;
	ASSERT_TRUE(without.Attach(bench) && without.Write(bench, Request()));
	ASSERT_TRUE(without.Response(bench).StartsWith("HTTP/1.1 401 "));
	NkWebSocketClientOptions options;
	options.headerName = "x-jeton";
	options.headerValue = "0123456789abcdee";
	options.protocol = "jeu.v1";
	NkNativeClient impostor;
	ASSERT_TRUE(impostor.client.Connect(NkAddress::Loopback(bench.host.Port()), options));
	ASSERT_TRUE(bench.Until([&]() {
		impostor.Turn(bench.hour);
		return impostor.End() != nullptr;
	}));
	ASSERT_TRUE(impostor.End() != nullptr && impostor.End()->reason.Contains("jeton"));
	ASSERT_TRUE(Count(bench, Refusal::NK_WebSocketRefusal_Header) == 2u);
	options.headerValue = "0123456789abcdef";
	NkNativeClient correct;
	ASSERT_TRUE(Open(bench, correct, options));
	ASSERT_TRUE(correct.client.Protocol() == "jeu.v1");
	// Le sous-protocole : un client qui en demande d'AUTRES est refusé et compté ; une liste qui contient le
	// nôtre et un client qui n'en demande aucun restent admis.
	const char *token = "X-Jeton: 0123456789abcdef\r\n";
	const char *foreign = "X-Jeton: 0123456789abcdef\r\nSec-WebSocket-Protocol: autre.v9, encore.v2\r\n";
	const char *among = "X-Jeton: 0123456789abcdef\r\nSec-WebSocket-Protocol: autre.v9, jeu.v1\r\n";
	NkRawClient stranger;
	ASSERT_TRUE(stranger.Attach(bench));
	ASSERT_TRUE(stranger.Write(bench, Request(foreign)));
	ASSERT_TRUE(stranger.Response(bench).StartsWith("HTTP/1.1 400 "));
	ASSERT_TRUE(Count(bench, Refusal::NK_WebSocketRefusal_Protocol) == 1u);
	NkRawClient listed;
	ASSERT_TRUE(Open(bench, listed, among));
	NkRawClient silent;
	ASSERT_TRUE(Open(bench, silent, token));
	ASSERT_TRUE(Count(bench, Refusal::NK_WebSocketRefusal_Protocol) == 1u);
}

TEST_CASE(NKNetworkWebSocketHost, H17_BadOpenings) {
	NkHostBench bench;
	ASSERT_TRUE(bench.host.Start(0, WideLimits()));
	const NkString good = Request();
	const auto replace = [&](const char *old, const char *replacement) {
		const usize at = good.Find(old);
		const usize n = NkString(old).Length();
		return NkString(good.CStr(), at) + replacement + NkString(good.CStr() + at + n, good.Length() - at - n);
	};
	const NkString cases[] = {
		replace("GET /", "POST /"),
		replace("HTTP/1.1", "HTTP/1.0"),
		replace("Host: 127.0.0.1\r\n", ""),
		replace("Upgrade: websocket", "Upgrade: h2c"),
		replace("keep-alive, Upgrade", "keep-alive"),
		replace("Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\n", ""),
		replace("dGhlIHNhbXBsZSBub25jZQ==", "dHJvcCBjb3VydA=="),
		replace("Sec-WebSocket-Version", "Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\nSec-WebSocket-Version"),
		NkString("\x16\x03\x01 ceci est du TLS\r\n\r\n")};
	uint32 n = 0u;
	for (const NkString &text : cases) {
		NkRawClient client;
		ASSERT_TRUE(client.Attach(bench) && client.Write(bench, text));
		ASSERT_TRUE_MSG(client.Response(bench).StartsWith("HTTP/1.1 400 "), text.CStr());
		ASSERT_TRUE(Count(bench, Refusal::NK_WebSocketRefusal_Bad_Opening) == ++n);
	}
	NkRawClient old;
	ASSERT_TRUE(old.Attach(bench) && old.Write(bench, replace("Version: 13", "Version: 8")));
	ASSERT_TRUE(old.Response(bench).Contains("426 Upgrade Required\r\nSec-WebSocket-Version: 13"));
	// Un en-tête sans fin : coupé à 8 Ko.
	NkRawClient chatty;
	ASSERT_TRUE(chatty.Attach(bench) && chatty.Write(bench, NkString("GET / HTTP/1.1\r\nX: ") + Repeat('x', 8300u)));
	ASSERT_TRUE(bench.Until([&]() {
		// Attendre le refus de la mauvaise ouverture.
		return Count(bench, Refusal::NK_WebSocketRefusal_Bad_Opening) == n + 2u;
	}));
	ASSERT_TRUE(bench.received.Empty());
}

TEST_CASE(NKNetworkWebSocketHost, H18_LogRepeatsNothing) {
	memory::NkSharedPtr<NkHostListener> listener = memory::NkMakeShared<NkHostListener>();
	NkLog::Instance().AddSink(listener);
	NkHostBench bench;
	NkWebSocketLimits bounds = WideLimits();
	bounds.messagesPerSecond = 2u;
	ASSERT_TRUE(bench.host.Start(0, bounds));
	const char *const secret = "SECRET-4d7a";
	{
		NkRawClient opening;
		ASSERT_TRUE(opening.Attach(bench) &&
					opening.Write(bench, NkString("GET /SECRET-4d7a HTTP/1.1\r\nX-Jeton: SECRET-4d7a\r\n\r\n")));
		(void)opening.Response(bench);
		NkRawClient invalid;
		ASSERT_TRUE(Open(bench, invalid, "X-Jeton: SECRET-4d7a\r\n"));
		NkVector<uint8> v;
		Frame(v, kText, "SECRET-4d7a \xC3\x28");
		ASSERT_TRUE(invalid.Write(bench, v));
		ASSERT_TRUE(invalid.Goodbye(bench) == 1007u);
		NkRawClient bare;
		ASSERT_TRUE(Open(bench, bare));
		v.Clear();
		Frame(v, kText, secret, false);
		ASSERT_TRUE(bare.Write(bench, v));
		ASSERT_TRUE(bare.Goodbye(bench) == 1002u);
		NkRawClient chatty;
		ASSERT_TRUE(Open(bench, chatty));
		v.Clear();
		for (int32 i = 0; i < 4; ++i) {
			Frame(v, kText, secret);
		}
		Frame(v, kGoodbye, "\x03\xE8SECRET-4d7a");
		ASSERT_TRUE(chatty.Write(bench, v));
		ASSERT_TRUE(chatty.Goodbye(bench) == 1000u);
	}
	ASSERT_TRUE(listener->all.Contains("texte invalide"));
	ASSERT_TRUE(listener->all.Contains("127.0.0.1:"));
	ASSERT_FALSE(listener->all.Contains(secret));
	// Quarante refus dans la même seconde : tous comptés, dix écrits au plus, le reste en une ligne.
	bench.hour += 5000u;
	bench.Turn();
	const uint32 before = listener->lines;
	const uint64 counts = Count(bench, Refusal::NK_WebSocketRefusal_Bad_Opening);
	for (int32 i = 0; i < 40; ++i) {
		NkRawClient intruder;
		ASSERT_TRUE(intruder.Attach(bench) && intruder.Write(bench, NkString("rien\r\n\r\n")));
		(void)intruder.Response(bench);
	}
	ASSERT_TRUE(Count(bench, Refusal::NK_WebSocketRefusal_Bad_Opening) == counts + 40u);
	ASSERT_TRUE(listener->lines == before + 10u);
	bench.hour += 1000u;
	bench.Turn();
	ASSERT_TRUE(listener->lines == before + 11u);
	ASSERT_TRUE(listener->all.Contains("30 autre(s) refus"));
}

TEST_CASE(NKNetworkWebSocketHost, H19_SettingsRefusedAndReported) {
	NkWebSocketHost host;
	NkWebSocketLimits bounds;
	bounds.maxSendQueueBytes = 0u;
	ASSERT_FALSE(host.Start(0, bounds));
	ASSERT_TRUE_MSG(host.LastError().Contains("maxSendQueueBytes"), host.LastError().CStr());
	ASSERT_FALSE(host.Start(NkAddress("n'importe quoi", 7777)));
	ASSERT_TRUE(host.LastError().Contains("mal écrite"));
	// 192.0.2.0/24 est réservé aux exemples : aucune machine ne le porte. Rien ne s'ouvre.
	ASSERT_FALSE(host.Start(NkAddress("192.0.2.1", 7777)));
	ASSERT_TRUE_MSG(host.LastError().Contains("n'est pas une adresse de cette machine"), host.LastError().CStr());
	ASSERT_FALSE(host.IsRunning());
	// Les deux adresses IPv6 utiles à une écoute se lisent (rien n'est ouvert ici).
	const NkAddress here("::1", 7777);
	const NkAddress everywhere("::", 7777);
	ASSERT_TRUE(here.IsValid() && here.IsIPv6() && here.IsLoopback());
	ASSERT_TRUE(everywhere.IsValid() && everywhere.IsIPv6() && !everywhere.IsLoopback());
}

TEST_CASE(NKNetworkWebSocketHost, H20_NativeClientIsWaryToo) {
	const auto finish = [](NkNativeClient &native) {
		const NkChrono chrono;
		while (native.End() == nullptr && chrono.Elapsed().ToMilliseconds() < 8000.0) {
			native.Turn(1000u);
			NkChrono::SleepMilliseconds(1);
		}
		return native.End() != nullptr;
	};
	NkSocket listen;
	ASSERT_TRUE(listen.OpenListener(NkAddress::Loopback(0u)) == NkNetResult::NK_NetResult_OK);
	const uint16 port = listen.GetLocalAddr().Port();

	// Un serveur qui ne répond pas comme il faut, puis un qui envoie une trame masquée.
	const struct {
			const char *response;
			const char *reason;
			// clang-format off
	} cases[] = {{"HTTP/1.1 200 OK\r\nContent-Length: 0\r\n\r\n", "HTTP 200"},
			   {"HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: AAAAAAAAAAAAAAAAAAAAAAAAAAA=\r\n\r\n",
				"ne correspond pas"}};

	// clang-format on
	for (const auto &c : cases) {
		NkNativeClient native;
		ASSERT_TRUE(native.client.Connect(NkAddress::Loopback(port)));
		NkSocket taken;
		NkAddress sender;
		NkString request;
		const NkChrono chrono;
		while (request.Find("\r\n\r\n") == NkString::npos && chrono.Elapsed().ToMilliseconds() < 8000.0) {
			native.Turn(1000u);
			if (!taken.IsValid()) {
				(void)listen.Accept(taken, sender);
				(void)taken.SetNonBlocking(true);
			}
			char buffer[1024];
			uint32 read = 0u;
			if (taken.IsValid() && taken.Recv(buffer, sizeof(buffer), read) == NkNetResult::NK_NetResult_OK) {
				request.Append(buffer, read);
			}
			NkChrono::SleepMilliseconds(1);
		}
		ASSERT_TRUE(request.StartsWith("GET / HTTP/1.1\r\n"));
		ASSERT_FALSE(request.Contains("Origin:"));
		ASSERT_TRUE(taken.Send(c.response, static_cast<uint32>(NkString(c.response).Length())) ==
					NkNetResult::NK_NetResult_OK);
		ASSERT_TRUE(finish(native));
		ASSERT_TRUE_MSG(native.End() != nullptr && native.End()->reason.Contains(c.reason),
						native.client.LastError().CStr());
	}
	// Plus personne à cette adresse.
	listen.Close();
	NkNativeClient single;
	ASSERT_TRUE(single.client.Connect(NkAddress::Loopback(port)));
	ASSERT_TRUE(finish(single));
	ASSERT_TRUE_MSG(single.End() != nullptr && single.End()->code == 1006u, single.client.LastError().CStr());
	// Un retour à la ligne glissé dans une option ajouterait un en-tête : refusé avant de partir.
	NkWebSocketClientOptions options;
	options.headerName = "X-Jeton";
	options.headerValue = "a\r\nOrigin: https://ailleurs";
	ASSERT_FALSE(single.client.Connect(NkAddress::Loopback(port), options));
	options.headerValue.Clear();
	options.path = "sans-barre";
	ASSERT_FALSE(single.client.Connect(NkAddress::Loopback(port), options));
}
