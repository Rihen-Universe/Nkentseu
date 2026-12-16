// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// test_websocket_hote.cpp
//
// NkWebSocketHost (le serveur à plusieurs clients) et NkWebSocketClient (le client natif), 16/12/2026, lot E1 de
// NKORA_SERVEUR_PLAN_S0.md. De vraies connexions TCP, sur 127.0.0.1 seulement, sur un port choisi par le système.
//
// DEUX RÈGLES :
//   - Les trames des clients « bruts » sont fabriquées et relues ICI, sans le code du produit : une faute commune au
//     serveur et au client natif ne peut pas se cacher.
//   - L'heure est VIRTUELLE (PollAt) : un délai de 5 s s'éprouve sans attendre, et une machine chargée ne change rien.
//
// Les témoins : (H1) port réel relu, port pris dit ; (H2) 64 clients, le 65e refusé, sa place rendue ; (H3) trames coupées à
// chaque octet ; (H4) trames collées ; (H5) trame trop longue coupée à l'annonce ; (H6) trames mal formées ; (H7) texte
// invalide ; (H8) fragments et ping ; (H9) client lent ; (H10) coupure au milieu d'une trame ; (H11) ouverture trop lente ;
// (H12) client muet ; (H13) messages par seconde ; (H14) octets par seconde ; (H15) fermetures propres ; (H16) origine et
// jeton ; (H17) mauvaises ouvertures ; (H18) le journal ne répète rien ; (H19) réglages refusés ; (H20) le client natif se
// méfie aussi.
// CONTRE-ÉPREUVES : tests/outils/contre_epreuves_websocket.py retire chaque borne dans une copie du produit ; son témoin rougit.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKNetwork/Transport/NkWebSocketClient.h"
#include "NKNetwork/Transport/NkWebSocketHost.h"

#include "NKCore/Text/NkSortie.h"
#include "NKLogger/NkLog.h"
#include "NKLogger/NkSink.h"
#include "NKMemory/NKMemory.h"
#include "NKMemory/NkSharedPtr.h"
#include "NKTime/NkChrono.h"

using namespace nkentseu;
using namespace nkentseu::net;

namespace {
	using Genre = NkWebSocketEventKind;
	using Refus = NkWebSocketRefusal;

	constexpr uint8 kTexte = 0x81u;
	constexpr uint8 kPing = 0x89u;
	constexpr uint8 kPong = 0x8Au;
	constexpr uint8 kAdieu = 0x88u;

	/// Des débits hors d'atteinte : chaque témoin n'éprouve que SA borne.
	NkWebSocketLimits Larges() {
		NkWebSocketLimits b;
		b.messagesPerSecond = 1000000u;
		b.bytesPerSecond = 1000000000u;
		return b;
	}

	/// Le serveur, son heure, et ce qu'il a dit.
	struct Banc {
			NkWebSocketHost hote;
			uint64 heure = 100000u;
			NkVector<NkWebSocketEvent> recus;

			void Tour() {
				hote.PollAt(heure);
				NkWebSocketEvent e;
				while (hote.NextEvent(e)) {
					recus.PushBack(e);
				}
			}
			/// Fait tourner le serveur jusqu'à ce que `fini` soit vrai ; 8 s d'horloge réelle au plus.
			template <typename F> bool Jusqua(F fini) {
				const NkChrono chrono;
				for (int32 tours = 0; !fini(); ++tours) {
					if (chrono.Elapsed().ToMilliseconds() > 8000.0) {
						return false;
					}
					Tour();
					if (tours > 50) {
						NkChrono::SleepMilliseconds(1);
					}
				}
				return true;
			}
			/// Laisse passer un peu de temps réel : ce qui doit arriver arrive, ce qui ne doit pas a eu sa chance.
			void Laisser(int32 tours = 20) {
				for (int32 i = 0; i < tours; ++i) {
					Tour();
					NkChrono::SleepMilliseconds(1);
				}
			}
			uint32 Combien(Genre genre, uint32 client = 0u) const {
				uint32 n = 0u;
				for (usize i = 0u; i < recus.Size(); ++i) {
					n += recus[i].kind == genre && (client == 0u || recus[i].client == client) ? 1u : 0u;
				}
				return n;
			}
			uint32 Messages() const {
				return Combien(Genre::NK_WebSocketEventKind_Message);
			}
			const NkWebSocketEvent *Dernier(Genre genre) const {
				for (usize i = recus.Size(); i > 0u; --i) {
					if (recus[i - 1u].kind == genre) {
						return &recus[i - 1u];
					}
				}
				return nullptr;
			}
	};

	/// Une trame fabriquée ici. `forme` : 0 la plus courte ; 126 ou 127 force une longueur écrite trop long.
	void Trame(NkVector<uint8> &v, uint8 b0, const NkString &charge, bool masquee = true, uint32 forme = 0u) {
		const usize n = charge.Length();
		const uint8 bit = masquee ? 0x80u : 0u;
		const uint8 masque[4] = {0x37u, 0xFAu, 0x21u, 0x3Du};
		v.PushBack(b0);
		if (forme == 127u || (forme == 0u && n > 0xFFFFu)) {
			v.PushBack(static_cast<uint8>(bit | 127u));
			for (int32 i = 7; i >= 0; --i) {
				v.PushBack(static_cast<uint8>(static_cast<uint64>(n) >> (8 * i)));
			}
		} else if (forme == 126u || n > 125u) {
			v.PushBack(static_cast<uint8>(bit | 126u));
			v.PushBack(static_cast<uint8>(n >> 8));
			v.PushBack(static_cast<uint8>(n));
		} else {
			v.PushBack(static_cast<uint8>(bit | n));
		}
		for (usize i = 0u; masquee && i < 4u; ++i) {
			v.PushBack(masque[i]);
		}
		for (usize i = 0u; i < n; ++i) {
			v.PushBack(static_cast<uint8>(static_cast<uint8>(charge[i]) ^ (masquee ? masque[i % 4u] : 0u)));
		}
	}

	NkString Repeter(char c, usize n) {
		NkString s;
		s.Append(n, c);
		return s;
	}

	/// Un client qui n'obéit à personne : une prise TCP et des octets.
	struct Brut {
			NkSocket prise;
			NkVector<uint8> recu;
			usize lu = 0u;
			bool parti = false;

			bool Brancher(Banc &banc) {
				if (prise.OpenConnection(NkAddress::Loopback(banc.hote.Port())) != NkNetResult::NK_NET_OK) {
					return false;
				}
				NkNetResult r = NkNetResult::NK_NET_OK;
				return banc.Jusqua([&]() { return prise.ConnectionSettled(r); }) && r == NkNetResult::NK_NET_OK;
			}
			/// Envoie tout ; le serveur tourne si le tampon est plein.
			bool Ecrire(Banc &banc, const void *octets, usize taille) {
				usize parties = 0u;
				return banc.Jusqua([&]() {
					uint32 n = 0u;
					while (parties < taille &&
						   prise.SendSome(static_cast<const uint8 *>(octets) + parties, static_cast<uint32>(taille - parties), n) == NkNetResult::NK_NET_OK && n > 0u) {
						parties += n;
					}
					return parties >= taille;
				});
			}
			bool Ecrire(Banc &banc, const NkVector<uint8> &v) {
				return Ecrire(banc, v.Data(), v.Size());
			}
			bool Ecrire(Banc &banc, const NkString &s) {
				return Ecrire(banc, s.CStr(), s.Length());
			}
			void Lire() {
				uint8 tampon[4096];
				uint32 n = 0u;
				while (!parti) {
					const NkNetResult r = prise.Recv(tampon, sizeof(tampon), n);
					parti = r != NkNetResult::NK_NET_OK;
					if (parti || n == 0u) {
						return;
					}
					for (uint32 i = 0u; i < n; ++i) {
						recu.PushBack(tampon[i]);
					}
				}
			}
			NkString Texte() const {
				return recu.Size() > lu ? NkString(reinterpret_cast<const char *>(recu.Data()) + lu, recu.Size() - lu) : NkString();
			}
			/// La trame suivante du serveur, jamais masquée. false : pas encore entière.
			bool Suivante(uint8 &b0, NkString &charge) {
				const usize reste = recu.Size() - lu;
				if (reste < 2u) {
					return false;
				}
				const uint8 *p = recu.Data() + lu;
				usize entete = 2u;
				uint64 n = p[1];
				if (n == 126u && reste >= 4u) {
					n = (static_cast<uint64>(p[2]) << 8) | p[3];
					entete = 4u;
				} else if (n >= 126u) {
					return false; // aucune trame lue ainsi par ce banc ne dépasse 64 Kio
				}
				if (reste < entete + n) {
					return false;
				}
				b0 = p[0];
				charge = NkString(reinterpret_cast<const char *>(p) + entete, static_cast<usize>(n));
				lu += entete + static_cast<usize>(n);
				return true;
			}
			bool Attendre(Banc &banc, uint8 &b0, NkString &charge) {
				return banc.Jusqua([&]() {
					Lire();
					return Suivante(b0, charge);
				});
			}
			/// Le code de l'adieu du serveur, ou 0.
			uint32 Adieu(Banc &banc) {
				uint8 b0 = 0u;
				NkString charge;
				while (Attendre(banc, b0, charge)) {
					if (b0 == kAdieu && charge.Length() >= 2u) {
						return (static_cast<uint32>(static_cast<uint8>(charge[0])) << 8) | static_cast<uint8>(charge[1]);
					}
				}
				return 0u;
			}
			/// Attend la réponse HTTP entière et la rend ; ce qui suit reste à lire.
			NkString Reponse(Banc &banc) {
				NkString r;
				(void)banc.Jusqua([&]() {
					Lire();
					const NkString t = Texte();
					const usize fin = t.Find("\r\n\r\n");
					if (fin != NkString::npos) {
						r = NkString(t.CStr(), fin + 4u);
						lu += fin + 4u;
					}
					return !r.Empty() || parti;
				});
				return r;
			}
	};

	NkString Demande(const char *lignes = "") {
		return NkString("GET / HTTP/1.1\r\nHost: 127.0.0.1\r\nUpgrade: websocket\r\nConnection: keep-alive, Upgrade\r\n"
						"Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\nSec-WebSocket-Version: 13\r\n") +
			   lignes + "\r\n";
	}

	bool Ouvrir(Banc &banc, Brut &client, const char *lignes = "") {
		return client.Brancher(banc) && client.Ecrire(banc, Demande(lignes)) && client.Reponse(banc).StartsWith("HTTP/1.1 101 ");
	}

	uint64 Compte(const Banc &banc, Refus raison) {
		return banc.hote.Refusals(raison);
	}

	/// Un client natif, et ce qu'il a entendu.
	struct Natif {
			NkWebSocketClient client;
			NkVector<NkWebSocketEvent> recus;

			void Tour(uint64 heure) {
				client.PollAt(heure);
				NkWebSocketEvent e;
				while (client.NextEvent(e)) {
					recus.PushBack(e);
				}
			}
			const NkWebSocketEvent *Fin() const {
				for (usize i = 0u; i < recus.Size(); ++i) {
					if (recus[i].kind == Genre::NK_WebSocketEventKind_Closed) {
						return &recus[i];
					}
				}
				return nullptr;
			}
			uint32 Combien(const NkString &texte) const {
				uint32 n = 0u;
				for (usize i = 0u; i < recus.Size(); ++i) {
					n += recus[i].kind == Genre::NK_WebSocketEventKind_Message && recus[i].data == texte ? 1u : 0u;
				}
				return n;
			}
			uint32 Messages() const {
				uint32 n = 0u;
				for (usize i = 0u; i < recus.Size(); ++i) {
					n += recus[i].kind == Genre::NK_WebSocketEventKind_Message ? 1u : 0u;
				}
				return n;
			}
	};

	bool Ouvrir(Banc &banc, Natif &natif, const NkWebSocketClientOptions &options = NkWebSocketClientOptions()) {
		if (!natif.client.Connect(NkAddress::Loopback(banc.hote.Port()), options)) {
			return false;
		}
		return banc.Jusqua([&]() {
			natif.Tour(banc.heure);
			return natif.client.IsOpen();
		});
	}

	/// Garde en mémoire ce que le moteur écrit au journal.
	class Oreille : public NkISink {
		public:
			NkString tout;
			uint32 lignes = 0u;

			void Log(const NkLogMessage &message) override {
				tout += message.message;
				tout += "\n";
				++lignes;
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

TEST_CASE(NKNetworkWebSocketHost, H1_PortReelReluEtPortPrisDit) {
	Banc banc;
	ASSERT_TRUE_MSG(banc.hote.Start(0), banc.hote.LastError().CStr());
	ASSERT_TRUE(banc.hote.Port() != 0u);
	ASSERT_TRUE(banc.hote.Address().IsLoopback());
	// Le port relu est bien celui qui écoute.
	Brut client;
	ASSERT_TRUE(Ouvrir(banc, client));
	// Un second serveur sur le même port : refusé, et la raison nomme le port.
	NkWebSocketHost second;
	ASSERT_FALSE(second.Start(banc.hote.Port()));
	ASSERT_TRUE_MSG(second.LastError().Contains("est déjà pris"), second.LastError().CStr());
	ASSERT_FALSE(second.IsRunning());
	// Arrêté, il rend le port aussitôt, même avec des connexions toutes fraîches.
	const uint16 port = banc.hote.Port();
	banc.hote.Stop(0);
	ASSERT_TRUE(banc.hote.Port() == 0u);
	ASSERT_TRUE_MSG(second.Start(port), second.LastError().CStr());
}

TEST_CASE(NKNetworkWebSocketHost, H2_SoixanteQuatreClientsEtLe65eRefuse) {
	Banc banc;
	ASSERT_TRUE(banc.hote.Start(0, Larges()));
	NkVector<Natif *> clients;
	for (int32 i = 0; i < 64; ++i) {
		Natif *n = memory::NkGetDefaultAllocator().New<Natif>();
		ASSERT_TRUE(n->client.Connect(NkAddress::Loopback(banc.hote.Port())));
		clients.PushBack(n);
	}
	const auto tourner = [&]() {
		for (usize i = 0u; i < clients.Size(); ++i) {
			clients[i]->Tour(banc.heure);
		}
	};
	const bool ouverts = banc.Jusqua([&]() {
		tourner();
		uint32 n = 0u;
		for (usize i = 0u; i < clients.Size(); ++i) {
			n += clients[i]->client.IsOpen() ? 1u : 0u;
		}
		return n == 64u;
	});
	ASSERT_TRUE(ouverts);
	ASSERT_TRUE(banc.hote.ClientCount() == 64u);

	// Chacun parle, le serveur répond à chacun ce qu'il a dit : personne n'entend un autre.
	for (usize i = 0u; i < clients.Size(); ++i) {
		ASSERT_TRUE(clients[i]->client.SendText(NkString::Format("je suis %u", static_cast<unsigned>(i))));
	}
	ASSERT_TRUE(banc.Jusqua([&]() { return banc.Messages() == 64u; }));
	for (usize i = 0u; i < banc.recus.Size(); ++i) {
		if (banc.recus[i].kind == Genre::NK_WebSocketEventKind_Message) {
			ASSERT_TRUE(banc.hote.SendText(banc.recus[i].client, banc.recus[i].data));
		}
	}
	ASSERT_TRUE(banc.hote.BroadcastText("à tous") == 64u);
	const bool tous = banc.Jusqua([&]() {
		tourner();
		uint32 n = 0u;
		for (usize i = 0u; i < clients.Size(); ++i) {
			n += clients[i]->Messages() >= 2u ? 1u : 0u;
		}
		return n == 64u;
	});
	ASSERT_TRUE(tous);
	uint32 justes = 0u;
	for (usize i = 0u; i < clients.Size(); ++i) {
		const bool bon = clients[i]->Messages() == 2u && clients[i]->Combien(NkString::Format("je suis %u", static_cast<unsigned>(i))) == 1u &&
						 clients[i]->Combien("à tous") == 1u;
		justes += bon ? 1u : 0u;
	}
	ASSERT_TRUE(justes == 64u);

	// Le 65e : refusé, compté, et il sait pourquoi. Les 64 autres restent.
	Natif dernier;
	ASSERT_TRUE(dernier.client.Connect(NkAddress::Loopback(banc.hote.Port())));
	ASSERT_TRUE(banc.Jusqua([&]() {
		dernier.Tour(banc.heure);
		return dernier.Fin() != nullptr || dernier.client.IsOpen();
	}));
	ASSERT_TRUE(dernier.Fin() != nullptr);
	ASSERT_TRUE(dernier.Fin() != nullptr && dernier.Fin()->reason == "le serveur est complet");
	ASSERT_TRUE(Compte(banc, Refus::NK_WebSocketRefusal_Full) == 1u);
	ASSERT_TRUE(banc.hote.ClientCount() == 64u);

	// Une place se libère : il entre.
	clients[7]->client.Close();
	ASSERT_TRUE(banc.Jusqua([&]() {
		tourner();
		return banc.hote.ClientCount() == 63u && clients[7]->client.State() == NkWebSocketClientState::NK_WebSocketClientState_Closed;
	}));
	banc.Laisser(3);
	Natif retour;
	ASSERT_TRUE(Ouvrir(banc, retour));
	ASSERT_TRUE(banc.hote.ClientCount() == 64u);

	const NkChrono chrono;
	for (int32 i = 0; i < 1000; ++i) {
		banc.hote.PollAt(banc.heure);
	}
	NkPrintfSortie("    mesure : un tour à vide de 64 clients, %.1f microsecondes\n", chrono.Elapsed().ToMilliseconds());
	for (usize i = 0u; i < clients.Size(); ++i) {
		memory::NkGetDefaultAllocator().Delete(clients[i]);
	}
}

TEST_CASE(NKNetworkWebSocketHost, H3_CoupeesAChaqueOctet) {
	Banc banc;
	NkWebSocketLimits bornes = Larges();
	bornes.maxMessageBytes = 100000u;
	ASSERT_TRUE(banc.hote.Start(0, bornes));
	Brut client;
	ASSERT_TRUE(client.Brancher(banc));
	// L'ouverture elle-même, octet par octet, un tour de serveur entre chacun.
	const NkString demande = Demande();
	for (usize i = 0u; i < demande.Length(); ++i) {
		ASSERT_TRUE(client.Ecrire(banc, demande.CStr() + i, 1u));
		banc.Tour();
	}
	ASSERT_TRUE(client.Reponse(banc).StartsWith("HTTP/1.1 101 "));
	// Trois formes de longueur ; la dernière en morceaux de 997 octets, qui tombent n'importe où.
	const NkString court("bonjour à toi");
	const NkString moyen = Repeter('m', 300u);
	const NkString lourd = Repeter('l', 70000u);
	NkVector<uint8> v;
	Trame(v, kTexte, court);
	Trame(v, kTexte, moyen);
	for (usize i = 0u; i < v.Size(); ++i) {
		ASSERT_TRUE(client.Ecrire(banc, v.Data() + i, 1u));
		banc.Tour();
	}
	v.Clear();
	Trame(v, kTexte, lourd);
	for (usize i = 0u; i < v.Size(); i += 997u) {
		ASSERT_TRUE(client.Ecrire(banc, v.Data() + i, v.Size() - i < 997u ? v.Size() - i : 997u));
		banc.Tour();
	}
	ASSERT_TRUE(banc.Jusqua([&]() { return banc.Messages() == 3u; }));
	ASSERT_TRUE(banc.recus.Size() == 4u);
	ASSERT_TRUE(banc.recus.Size() == 4u && banc.recus[1].data == court && banc.recus[2].data == moyen && banc.recus[3].data == lourd);
	ASSERT_TRUE(banc.hote.RefusalCount() == 0u);
}

TEST_CASE(NKNetworkWebSocketHost, H4_CinquanteTramesCollees) {
	Banc banc;
	ASSERT_TRUE(banc.hote.Start(0, Larges()));
	Brut client;
	ASSERT_TRUE(Ouvrir(banc, client));
	NkVector<uint8> v;
	for (int32 i = 0; i < 50; ++i) {
		Trame(v, kTexte, NkString::Format("numéro %d", i));
	}
	Trame(v, kPing, "toujours là ?");
	ASSERT_TRUE(client.Ecrire(banc, v));
	ASSERT_TRUE(banc.Jusqua([&]() { return banc.Messages() == 50u; }));
	uint32 enOrdre = 0u;
	for (usize i = 1u; i < banc.recus.Size(); ++i) {
		enOrdre += banc.recus[i].data == NkString::Format("numéro %d", static_cast<int>(i) - 1) ? 1u : 0u;
	}
	ASSERT_TRUE(enOrdre == 50u);
	uint8 b0 = 0u;
	NkString charge;
	ASSERT_TRUE(client.Attendre(banc, b0, charge));
	ASSERT_TRUE(b0 == kPong && charge == "toujours là ?");
}

TEST_CASE(NKNetworkWebSocketHost, H5_TropLongueCoupeeALAnnonce) {
	Banc banc;
	NkWebSocketLimits bornes = Larges();
	bornes.maxMessageBytes = 1000u;
	ASSERT_TRUE(banc.hote.Start(0, bornes));
	Brut juste;
	ASSERT_TRUE(Ouvrir(banc, juste));
	NkVector<uint8> v;
	Trame(v, kTexte, Repeter('x', 1000u));
	ASSERT_TRUE(juste.Ecrire(banc, v));
	ASSERT_TRUE(banc.Jusqua([&]() { return banc.Messages() == 1u; }));
	// Mille et un : l'en-tête SEUL part, la charge n'est jamais envoyée ; le serveur coupe sans l'attendre.
	Brut long_;
	ASSERT_TRUE(Ouvrir(banc, long_));
	v.Clear();
	Trame(v, kTexte, Repeter('x', 1001u));
	ASSERT_TRUE(long_.Ecrire(banc, v.Data(), 8u));
	ASSERT_TRUE(long_.Adieu(banc) == 1009u);
	ASSERT_TRUE(Compte(banc, Refus::NK_WebSocketRefusal_Message_Too_Long) == 1u);
	// Une longueur absurde (2^63) : même réponse, aucune mémoire prise.
	Brut absurde;
	ASSERT_TRUE(Ouvrir(banc, absurde));
	const uint8 entete[14] = {kTexte, 0xFFu, 0x80u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 1u, 2u, 3u, 4u};
	ASSERT_TRUE(absurde.Ecrire(banc, entete, sizeof(entete)));
	ASSERT_TRUE(absurde.Adieu(banc) == 1009u);
	// En morceaux : 600 + 600 dépassent aussi.
	Brut morceaux;
	ASSERT_TRUE(Ouvrir(banc, morceaux));
	v.Clear();
	Trame(v, 0x01u, Repeter('a', 600u));
	Trame(v, 0x80u, Repeter('b', 600u));
	ASSERT_TRUE(morceaux.Ecrire(banc, v));
	ASSERT_TRUE(morceaux.Adieu(banc) == 1009u);
	ASSERT_TRUE(Compte(banc, Refus::NK_WebSocketRefusal_Message_Too_Long) == 3u);
	ASSERT_TRUE(banc.Messages() == 1u);
	ASSERT_TRUE(banc.hote.ClientCount() == 1u);
}

TEST_CASE(NKNetworkWebSocketHost, H6_TramesMalFormees) {
	Banc banc;
	ASSERT_TRUE(banc.hote.Start(0, Larges()));
	const struct {
			const char *nom;
			uint8 b0;
			usize taille;
			bool masquee;
			uint32 forme;
	} cas[] = {{"non masquée", kTexte, 5u, false, 0u},	  {"bit réservé", 0xC1u, 5u, true, 0u},			 {"code inconnu", 0x83u, 5u, true, 0u},
			   {"ping trop long", kPing, 126u, true, 0u}, {"ping en morceaux", 0x09u, 5u, true, 0u},	 {"suite sans début", 0x80u, 5u, true, 0u},
			   {"longueur sur 2", kTexte, 5u, true, 126u}, {"longueur sur 8", kTexte, 5u, true, 127u}, {"adieu d'un octet", kAdieu, 1u, true, 0u}};
	uint32 n = 0u;
	for (const auto &c : cas) {
		Brut client;
		ASSERT_TRUE_MSG(Ouvrir(banc, client), c.nom);
		NkVector<uint8> v;
		Trame(v, c.b0, Repeter('x', c.taille), c.masquee, c.forme);
		ASSERT_TRUE_MSG(client.Ecrire(banc, v), c.nom);
		ASSERT_TRUE_MSG(client.Adieu(banc) == 1002u, c.nom);
		++n;
		ASSERT_TRUE_MSG(Compte(banc, Refus::NK_WebSocketRefusal_Bad_Frame) == n, c.nom);
	}
	ASSERT_TRUE(banc.Messages() == 0u);
	ASSERT_TRUE(banc.hote.ClientCount() == 0u);
}

TEST_CASE(NKNetworkWebSocketHost, H7_TexteInvalideRefuse) {
	Banc banc;
	ASSERT_TRUE(banc.hote.Start(0, Larges()));
	const char *const faux[] = {"\xC3\x28", "\xC0\x80", "\xED\xA0\x80", "fin coup\xC3", "\xF5\x80\x80\x80", "\xFF"};
	uint32 n = 0u;
	for (const char *texte : faux) {
		Brut client;
		ASSERT_TRUE(Ouvrir(banc, client));
		NkVector<uint8> v;
		Trame(v, kTexte, texte);
		ASSERT_TRUE(client.Ecrire(banc, v));
		ASSERT_TRUE(client.Adieu(banc) == 1007u);
		++n;
		ASSERT_TRUE(Compte(banc, Refus::NK_WebSocketRefusal_Invalid_Text) == n);
	}
	ASSERT_TRUE(banc.Messages() == 0u);
	// Un « é » coupé entre deux morceaux est juste ; les mêmes octets faux passent en binaire.
	Brut bon;
	ASSERT_TRUE(Ouvrir(banc, bon));
	NkVector<uint8> v;
	Trame(v, 0x01u, "\xC3");
	Trame(v, 0x80u, "\xA9");
	Trame(v, 0x82u, "\xFF");
	ASSERT_TRUE(bon.Ecrire(banc, v));
	ASSERT_TRUE(banc.Jusqua([&]() { return banc.Messages() == 2u; }));
	const NkWebSocketEvent *dernier = banc.Dernier(Genre::NK_WebSocketEventKind_Message);
	ASSERT_TRUE(dernier != nullptr && dernier->binary && dernier->data == "\xFF");
	// Le serveur non plus n'envoie pas de texte faux.
	ASSERT_FALSE(banc.hote.SendText(dernier->client, "\xC3\x28"));
	ASSERT_TRUE(banc.hote.IsConnected(dernier->client));
}

TEST_CASE(NKNetworkWebSocketHost, H8_FragmentsEtPingAuMilieu) {
	Banc banc;
	ASSERT_TRUE(banc.hote.Start(0, Larges()));
	Brut client;
	ASSERT_TRUE(Ouvrir(banc, client));
	NkVector<uint8> v;
	Trame(v, 0x01u, "en trois ");
	Trame(v, kPing, "écho");
	Trame(v, 0x00u, "mor");
	Trame(v, 0x80u, "ceaux");
	ASSERT_TRUE(client.Ecrire(banc, v));
	ASSERT_TRUE(banc.Jusqua([&]() { return banc.Messages() == 1u; }));
	ASSERT_TRUE(banc.Dernier(Genre::NK_WebSocketEventKind_Message)->data == "en trois morceaux");
	uint8 b0 = 0u;
	NkString charge;
	ASSERT_TRUE(client.Attendre(banc, b0, charge));
	ASSERT_TRUE(b0 == kPong && charge == "écho");
	// Un message neuf au milieu d'un autre : faute.
	v.Clear();
	Trame(v, 0x01u, "début");
	Trame(v, kTexte, "autre");
	ASSERT_TRUE(client.Ecrire(banc, v));
	ASSERT_TRUE(client.Adieu(banc) == 1002u);
	ASSERT_TRUE(banc.Messages() == 1u);
}

TEST_CASE(NKNetworkWebSocketHost, H9_ClientLentCoupe) {
	Banc banc;
	NkWebSocketLimits bornes = Larges();
	bornes.maxSendQueueBytes = 200000u;
	ASSERT_TRUE(banc.hote.Start(0, bornes));
	Brut lent;
	ASSERT_TRUE(Ouvrir(banc, lent));
	const uint32 numero = banc.recus[0].client;
	Brut vif;
	ASSERT_TRUE(Ouvrir(banc, vif));
	const uint32 autre = banc.recus[1].client;
	// `lent` ne lit jamais. 64 Kio à la fois, 256 Mio au plus : sans la borne, la mémoire du serveur les garderait tous.
	const NkString charge = Repeter('z', 65000u);
	usize plusLongue = 0u;
	uint32 envois = 0u;
	while (envois < 4096u && banc.hote.SendText(numero, charge)) {
		const usize file = banc.hote.SendQueueBytes(numero);
		plusLongue = file > plusLongue ? file : plusLongue;
		++envois;
	}
	NkPrintfSortie("    mesure : %u envois de 65 Ko avant la coupure, file la plus longue %u octets\n", static_cast<unsigned>(envois),
				   static_cast<unsigned>(plusLongue));
	ASSERT_TRUE(envois < 4096u);
	ASSERT_TRUE(plusLongue <= 200000u);
	ASSERT_FALSE(banc.hote.IsConnected(numero));
	ASSERT_TRUE(Compte(banc, Refus::NK_WebSocketRefusal_Slow_Client) == 1u);
	banc.Tour();
	const NkWebSocketEvent *fin = banc.Dernier(Genre::NK_WebSocketEventKind_Closed);
	ASSERT_TRUE(fin != nullptr && fin->client == numero);
	// L'autre n'a rien senti.
	ASSERT_TRUE(banc.hote.SendText(autre, "toujours servi"));
	uint8 b0 = 0u;
	NkString recu;
	ASSERT_TRUE(vif.Attendre(banc, b0, recu));
	ASSERT_TRUE(recu == "toujours servi");
	// Un message plus long que la file entière : refusé, sans couper personne.
	ASSERT_FALSE(banc.hote.SendText(autre, Repeter('y', 300000u)));
	ASSERT_TRUE(banc.hote.IsConnected(autre));
}

TEST_CASE(NKNetworkWebSocketHost, H10_CoupureAuMilieuDUneTrame) {
	Banc banc;
	ASSERT_TRUE(banc.hote.Start(0, Larges()));
	Brut reste;
	ASSERT_TRUE(Ouvrir(banc, reste));
	{
		Brut coupe;
		ASSERT_TRUE(Ouvrir(banc, coupe));
		NkVector<uint8> v;
		Trame(v, kTexte, "cette phrase n'arrivera pas entière");
		ASSERT_TRUE(coupe.Ecrire(banc, v.Data(), v.Size() / 2u));
		banc.Laisser(3);
		coupe.prise.Close();
	}
	ASSERT_TRUE(banc.Jusqua([&]() { return banc.Combien(Genre::NK_WebSocketEventKind_Closed) == 1u; }));
	const NkWebSocketEvent *fin = banc.Dernier(Genre::NK_WebSocketEventKind_Closed);
	ASSERT_TRUE(fin != nullptr && fin->code == 1006u && fin->client == 2u);
	ASSERT_TRUE(banc.Messages() == 0u);
	ASSERT_TRUE(banc.hote.ClientCount() == 1u);
	ASSERT_FALSE(banc.hote.SendText(2u, "trop tard"));
	// Écrire à un client parti SANS que le serveur ait encore tourné : sous Linux, SIGPIPE tuerait ce programme.
	{
		Brut parti;
		ASSERT_TRUE(Ouvrir(banc, parti));
		parti.prise.Close();
	}
	bool servi = true;
	for (int32 i = 0; i < 100 && servi; ++i) {
		servi = banc.hote.SendText(3u, "es-tu là ?");
		NkChrono::SleepMilliseconds(5);
	}
	ASSERT_FALSE(servi);
	ASSERT_TRUE(banc.hote.SendText(1u, "oui"));
}

TEST_CASE(NKNetworkWebSocketHost, H11_OuvertureTropLente) {
	Banc banc;
	NkWebSocketLimits bornes = Larges();
	bornes.openingMs = 5000u;
	ASSERT_TRUE(banc.hote.Start(0, bornes));
	Brut muet;
	Brut goutte;
	ASSERT_TRUE(muet.Brancher(banc) && goutte.Brancher(banc));
	banc.Laisser(5);
	// Un octet toutes les 500 ms : il vit, mais ne finit pas. Le délai compte depuis l'arrivée.
	const NkString demande = Demande();
	for (int32 i = 0; i < 9; ++i) {
		banc.heure += 500u;
		ASSERT_TRUE(goutte.Ecrire(banc, demande.CStr() + i, 1u));
		banc.Laisser(2);
	}
	ASSERT_TRUE(Compte(banc, Refus::NK_WebSocketRefusal_Slow_Opening) == 0u);
	banc.heure += 500u;
	banc.Tour();
	ASSERT_TRUE(Compte(banc, Refus::NK_WebSocketRefusal_Slow_Opening) == 2u);
	ASSERT_TRUE(muet.Reponse(banc).StartsWith("HTTP/1.1 408 "));
	ASSERT_TRUE(banc.recus.Empty());
	// Trois ouvertures à la fois au plus : les autres attendent, aucune n'est perdue.
	bornes.maxOpening = 3u;
	ASSERT_TRUE(banc.hote.Start(0, bornes));
	Brut occupe[3];
	for (Brut &o : occupe) {
		ASSERT_TRUE(o.Brancher(banc));
	}
	banc.Laisser(5);
	Brut patient;
	ASSERT_TRUE(patient.Brancher(banc) && patient.Ecrire(banc, Demande()));
	banc.Laisser(10);
	ASSERT_TRUE(banc.hote.ClientCount() == 0u);
	occupe[1].prise.Close();
	ASSERT_TRUE(banc.Jusqua([&]() { return banc.hote.ClientCount() == 1u; }));
}

TEST_CASE(NKNetworkWebSocketHost, H12_ClientMuetCoupe) {
	Banc banc;
	NkWebSocketLimits bornes = Larges();
	bornes.pingAfterMs = 15000u;
	bornes.pongWaitMs = 10000u;
	ASSERT_TRUE(banc.hote.Start(0, bornes));
	Brut muet;
	ASSERT_TRUE(Ouvrir(banc, muet));
	Natif present;
	NkWebSocketClientOptions options;
	options.pingAfterMs = 1000000u;
	ASSERT_TRUE(Ouvrir(banc, present, options));
	banc.heure += 14999u;
	banc.Laisser(5);
	muet.Lire();
	ASSERT_TRUE(muet.Texte().Empty());
	banc.heure += 1u;
	uint8 b0 = 0u;
	NkString charge;
	ASSERT_TRUE(muet.Attendre(banc, b0, charge) && b0 == kPing);
	// Le client natif répond tout seul au ping ; le muet, non.
	for (int32 i = 0; i < 30; ++i) {
		present.Tour(banc.heure);
		banc.Laisser(1);
	}
	banc.heure += 9999u;
	banc.Tour();
	ASSERT_TRUE(banc.hote.ClientCount() == 2u);
	banc.heure += 1u;
	banc.Tour();
	ASSERT_TRUE(banc.hote.ClientCount() == 1u);
	ASSERT_TRUE(Compte(banc, Refus::NK_WebSocketRefusal_Silent_Client) == 1u);
	ASSERT_TRUE(banc.hote.IsConnected(2u) && !banc.hote.IsConnected(1u));
}

TEST_CASE(NKNetworkWebSocketHost, H13_MessagesParSeconde) {
	Banc banc;
	NkWebSocketLimits bornes = Larges();
	bornes.messagesPerSecond = 10u;
	ASSERT_TRUE(banc.hote.Start(0, bornes));
	Brut client;
	ASSERT_TRUE(Ouvrir(banc, client));
	const auto envoyer = [&](int32 combien) {
		NkVector<uint8> v;
		for (int32 i = 0; i < combien; ++i) {
			Trame(v, kTexte, "x");
		}
		return client.Ecrire(banc, v);
	};
	ASSERT_TRUE(envoyer(15));
	ASSERT_TRUE(banc.Jusqua([&]() { return Compte(banc, Refus::NK_WebSocketRefusal_Too_Many_Messages) == 5u; }));
	ASSERT_TRUE(banc.Messages() == 10u);
	ASSERT_TRUE(banc.hote.ClientCount() == 1u);
	// Une demi-seconde plus tard : cinq de plus, pas six.
	banc.heure += 500u;
	ASSERT_TRUE(envoyer(6));
	ASSERT_TRUE(banc.Jusqua([&]() { return Compte(banc, Refus::NK_WebSocketRefusal_Too_Many_Messages) == 6u; }));
	ASSERT_TRUE(banc.Messages() == 15u);
	// Il insiste : coupé, pour inondation.
	ASSERT_TRUE(envoyer(200));
	ASSERT_TRUE(client.Adieu(banc) == 1008u);
	ASSERT_TRUE(Compte(banc, Refus::NK_WebSocketRefusal_Flood) == 1u);
	ASSERT_TRUE(banc.hote.ClientCount() == 0u);
	ASSERT_TRUE(banc.Messages() == 15u);
}

TEST_CASE(NKNetworkWebSocketHost, H14_OctetsParSecondeSansRienPerdre) {
	Banc banc;
	NkWebSocketLimits bornes = Larges();
	bornes.bytesPerSecond = 1000u;
	ASSERT_TRUE(banc.hote.Start(0, bornes));
	Brut client;
	ASSERT_TRUE(Ouvrir(banc, client));
	NkVector<uint8> v;
	for (int32 i = 0; i < 5; ++i) {
		Trame(v, kTexte, Repeter(static_cast<char>('a' + i), 500u)); // 508 octets chacune
	}
	ASSERT_TRUE(client.Ecrire(banc, v));
	banc.Laisser(40);
	ASSERT_TRUE(banc.Messages() == 1u); // mille octets : une trame, et le début de la suivante
	banc.heure += 1000u;
	banc.Laisser(40);
	ASSERT_TRUE(banc.Messages() == 3u);
	banc.heure += 1000u;
	ASSERT_TRUE(banc.Jusqua([&]() { return banc.Messages() == 5u; }));
	ASSERT_TRUE(banc.Dernier(Genre::NK_WebSocketEventKind_Message)->data == Repeter('e', 500u));
	ASSERT_TRUE(banc.hote.RefusalCount() == 0u);
}

TEST_CASE(NKNetworkWebSocketHost, H15_FermeturesPropres) {
	Banc banc;
	ASSERT_TRUE(banc.hote.Start(0, Larges()));
	// Le client part.
	Natif a;
	ASSERT_TRUE(Ouvrir(banc, a));
	a.client.Close(1000u, "au revoir");
	ASSERT_TRUE(banc.Jusqua([&]() {
		a.Tour(banc.heure);
		return banc.Combien(Genre::NK_WebSocketEventKind_Closed) == 1u && a.client.State() == NkWebSocketClientState::NK_WebSocketClientState_Closed;
	}));
	ASSERT_TRUE(banc.Dernier(Genre::NK_WebSocketEventKind_Closed)->code == 1000u);
	ASSERT_TRUE(banc.Dernier(Genre::NK_WebSocketEventKind_Closed)->data == "au revoir");
	ASSERT_TRUE(a.Fin() != nullptr && a.Fin()->code == 1000u);
	// Le serveur le renvoie.
	Natif b;
	ASSERT_TRUE(Ouvrir(banc, b));
	banc.hote.Disconnect(2u, 4000u, "partie finie");
	ASSERT_FALSE(banc.hote.SendText(2u, "après"));
	ASSERT_TRUE(banc.Jusqua([&]() {
		b.Tour(banc.heure);
		return b.Fin() != nullptr;
	}));
	ASSERT_TRUE(b.Fin() != nullptr && b.Fin()->code == 4000u && b.Fin()->data == "partie finie");
	// Un client qui ne répond jamais à l'adieu : raccroché au bout de closingMs, sa place rendue.
	Brut sourd;
	ASSERT_TRUE(Ouvrir(banc, sourd));
	banc.hote.Disconnect(3u);
	banc.Laisser(5);
	sourd.Lire();
	ASSERT_FALSE(sourd.parti);
	banc.heure += 2000u;
	banc.Tour();
	ASSERT_TRUE(banc.Jusqua([&]() {
		sourd.Lire();
		return sourd.parti;
	}));
	// L'arrêt du serveur prévient tout le monde.
	Natif c;
	Natif d;
	ASSERT_TRUE(Ouvrir(banc, c) && Ouvrir(banc, d));
	banc.hote.Stop(0u);
	ASSERT_FALSE(banc.hote.IsRunning());
	NkWebSocketEvent e;
	uint32 fins = 0u;
	while (banc.hote.NextEvent(e)) {
		fins += e.kind == Genre::NK_WebSocketEventKind_Closed ? 1u : 0u;
	}
	ASSERT_TRUE(fins == 2u);
	ASSERT_TRUE(banc.Jusqua([&]() {
		c.Tour(banc.heure);
		d.Tour(banc.heure);
		return c.Fin() != nullptr && d.Fin() != nullptr;
	}));
	ASSERT_TRUE(c.Fin() != nullptr && c.Fin()->code == 1001u && c.Fin()->data == "serveur arrêté");
	ASSERT_TRUE(d.Fin() != nullptr && d.Fin()->code == 1001u);
}

TEST_CASE(NKNetworkWebSocketHost, H16_OrigineEtJeton) {
	Banc banc;
	ASSERT_TRUE(banc.hote.Start(0, Larges()));
	// Une page web quelconque, ouverte dans un navigateur de cette machine.
	Brut page;
	ASSERT_TRUE(page.Brancher(banc) && page.Ecrire(banc, Demande("Origin: https://exemple.com\r\n")));
	ASSERT_TRUE(page.Reponse(banc).StartsWith("HTTP/1.1 403 "));
	ASSERT_TRUE(Compte(banc, Refus::NK_WebSocketRefusal_Origin) == 1u);
	banc.hote.AllowOrigin("https://exemple.com");
	Brut admise;
	ASSERT_TRUE(Ouvrir(banc, admise, "Origin: https://Exemple.com\r\n"));
	Brut autre;
	ASSERT_TRUE(autre.Brancher(banc) && autre.Ecrire(banc, Demande("Origin: https://exemple.com.mechant.net\r\n")));
	ASSERT_TRUE(autre.Reponse(banc).StartsWith("HTTP/1.1 403 "));
	// Le jeton : absent, faux, juste. Et le sous-protocole demandé.
	banc.hote.RequireHeader("X-Jeton", "0123456789abcdef");
	banc.hote.AcceptProtocol("jeu.v1");
	Brut sans;
	ASSERT_TRUE(sans.Brancher(banc) && sans.Ecrire(banc, Demande()));
	ASSERT_TRUE(sans.Reponse(banc).StartsWith("HTTP/1.1 401 "));
	NkWebSocketClientOptions options;
	options.headerName = "x-jeton";
	options.headerValue = "0123456789abcdee";
	options.protocol = "jeu.v1";
	Natif faux;
	ASSERT_TRUE(faux.client.Connect(NkAddress::Loopback(banc.hote.Port()), options));
	ASSERT_TRUE(banc.Jusqua([&]() {
		faux.Tour(banc.heure);
		return faux.Fin() != nullptr;
	}));
	ASSERT_TRUE(faux.Fin() != nullptr && faux.Fin()->reason.Contains("jeton"));
	ASSERT_TRUE(Compte(banc, Refus::NK_WebSocketRefusal_Header) == 2u);
	options.headerValue = "0123456789abcdef";
	Natif juste;
	ASSERT_TRUE(Ouvrir(banc, juste, options));
	ASSERT_TRUE(juste.client.Protocol() == "jeu.v1");
}

TEST_CASE(NKNetworkWebSocketHost, H17_MauvaisesOuvertures) {
	Banc banc;
	ASSERT_TRUE(banc.hote.Start(0, Larges()));
	const NkString bonne = Demande();
	const auto remplacer = [&](const char *ancien, const char *neuf) {
		const usize ou = bonne.Find(ancien);
		const usize n = NkString(ancien).Length();
		return NkString(bonne.CStr(), ou) + neuf + NkString(bonne.CStr() + ou + n, bonne.Length() - ou - n);
	};
	const NkString cas[] = {remplacer("GET /", "POST /"),
							remplacer("HTTP/1.1", "HTTP/1.0"),
							remplacer("Host: 127.0.0.1\r\n", ""),
							remplacer("Upgrade: websocket", "Upgrade: h2c"),
							remplacer("keep-alive, Upgrade", "keep-alive"),
							remplacer("Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\n", ""),
							remplacer("dGhlIHNhbXBsZSBub25jZQ==", "dHJvcCBjb3VydA=="),
							remplacer("Sec-WebSocket-Version", "Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\nSec-WebSocket-Version"),
							NkString("\x16\x03\x01 ceci est du TLS\r\n\r\n")};
	uint32 n = 0u;
	for (const NkString &texte : cas) {
		Brut client;
		ASSERT_TRUE(client.Brancher(banc) && client.Ecrire(banc, texte));
		ASSERT_TRUE_MSG(client.Reponse(banc).StartsWith("HTTP/1.1 400 "), texte.CStr());
		ASSERT_TRUE(Compte(banc, Refus::NK_WebSocketRefusal_Bad_Opening) == ++n);
	}
	Brut vieux;
	ASSERT_TRUE(vieux.Brancher(banc) && vieux.Ecrire(banc, remplacer("Version: 13", "Version: 8")));
	ASSERT_TRUE(vieux.Reponse(banc).Contains("426 Upgrade Required\r\nSec-WebSocket-Version: 13"));
	// Un en-tête sans fin : coupé à 8 Ko.
	Brut bavard;
	ASSERT_TRUE(bavard.Brancher(banc) && bavard.Ecrire(banc, NkString("GET / HTTP/1.1\r\nX: ") + Repeter('x', 8300u)));
	ASSERT_TRUE(banc.Jusqua([&]() { return Compte(banc, Refus::NK_WebSocketRefusal_Bad_Opening) == n + 2u; }));
	ASSERT_TRUE(banc.recus.Empty());
}

TEST_CASE(NKNetworkWebSocketHost, H18_LeJournalNeRepeteRien) {
	memory::NkSharedPtr<Oreille> oreille = memory::NkMakeShared<Oreille>();
	NkLog::Instance().AddSink(oreille);
	Banc banc;
	NkWebSocketLimits bornes = Larges();
	bornes.messagesPerSecond = 2u;
	ASSERT_TRUE(banc.hote.Start(0, bornes));
	const char *const secret = "SECRET-4d7a";
	{
		Brut ouverture;
		ASSERT_TRUE(ouverture.Brancher(banc) && ouverture.Ecrire(banc, NkString("GET /SECRET-4d7a HTTP/1.1\r\nX-Jeton: SECRET-4d7a\r\n\r\n")));
		(void)ouverture.Reponse(banc);
		Brut invalide;
		ASSERT_TRUE(Ouvrir(banc, invalide, "X-Jeton: SECRET-4d7a\r\n"));
		NkVector<uint8> v;
		Trame(v, kTexte, "SECRET-4d7a \xC3\x28");
		ASSERT_TRUE(invalide.Ecrire(banc, v));
		ASSERT_TRUE(invalide.Adieu(banc) == 1007u);
		Brut nue;
		ASSERT_TRUE(Ouvrir(banc, nue));
		v.Clear();
		Trame(v, kTexte, secret, false);
		ASSERT_TRUE(nue.Ecrire(banc, v));
		ASSERT_TRUE(nue.Adieu(banc) == 1002u);
		Brut bavard;
		ASSERT_TRUE(Ouvrir(banc, bavard));
		v.Clear();
		for (int32 i = 0; i < 4; ++i) {
			Trame(v, kTexte, secret);
		}
		Trame(v, kAdieu, "\x03\xE8SECRET-4d7a");
		ASSERT_TRUE(bavard.Ecrire(banc, v));
		ASSERT_TRUE(bavard.Adieu(banc) == 1000u);
	}
	ASSERT_TRUE(oreille->tout.Contains("texte invalide"));
	ASSERT_TRUE(oreille->tout.Contains("127.0.0.1:"));
	ASSERT_FALSE(oreille->tout.Contains(secret));
	// Quarante refus dans la même seconde : tous comptés, dix écrits au plus, le reste en une ligne.
	banc.heure += 5000u;
	banc.Tour();
	const uint32 avant = oreille->lignes;
	const uint64 comptes = Compte(banc, Refus::NK_WebSocketRefusal_Bad_Opening);
	for (int32 i = 0; i < 40; ++i) {
		Brut intrus;
		ASSERT_TRUE(intrus.Brancher(banc) && intrus.Ecrire(banc, NkString("rien\r\n\r\n")));
		(void)intrus.Reponse(banc);
	}
	ASSERT_TRUE(Compte(banc, Refus::NK_WebSocketRefusal_Bad_Opening) == comptes + 40u);
	ASSERT_TRUE(oreille->lignes == avant + 10u);
	banc.heure += 1000u;
	banc.Tour();
	ASSERT_TRUE(oreille->lignes == avant + 11u);
	ASSERT_TRUE(oreille->tout.Contains("30 autre(s) refus"));
}

TEST_CASE(NKNetworkWebSocketHost, H19_ReglagesRefusesEtDits) {
	NkWebSocketHost hote;
	NkWebSocketLimits bornes;
	bornes.maxSendQueueBytes = 0u;
	ASSERT_FALSE(hote.Start(0, bornes));
	ASSERT_TRUE_MSG(hote.LastError().Contains("maxSendQueueBytes"), hote.LastError().CStr());
	ASSERT_FALSE(hote.Start(NkAddress("n'importe quoi", 7777)));
	ASSERT_TRUE(hote.LastError().Contains("mal écrite"));
	// 192.0.2.0/24 est réservé aux exemples : aucune machine ne le porte. Rien ne s'ouvre.
	ASSERT_FALSE(hote.Start(NkAddress("192.0.2.1", 7777)));
	ASSERT_TRUE_MSG(hote.LastError().Contains("n'est pas une adresse de cette machine"), hote.LastError().CStr());
	ASSERT_FALSE(hote.IsRunning());
	// Les deux adresses IPv6 utiles à une écoute se lisent (rien n'est ouvert ici).
	const NkAddress ici("::1", 7777);
	const NkAddress partout("::", 7777);
	ASSERT_TRUE(ici.IsValid() && ici.IsIPv6() && ici.IsLoopback());
	ASSERT_TRUE(partout.IsValid() && partout.IsIPv6() && !partout.IsLoopback());
}

TEST_CASE(NKNetworkWebSocketHost, H20_LeClientNatifSeMefieAussi) {
	const auto finir = [](Natif &natif) {
		const NkChrono chrono;
		while (natif.Fin() == nullptr && chrono.Elapsed().ToMilliseconds() < 8000.0) {
			natif.Tour(1000u);
			NkChrono::SleepMilliseconds(1);
		}
		return natif.Fin() != nullptr;
	};
	NkSocket ecoute;
	ASSERT_TRUE(ecoute.OpenListener(NkAddress::Loopback(0u)) == NkNetResult::NK_NET_OK);
	const uint16 port = ecoute.GetLocalAddr().Port();
	// Un serveur qui ne répond pas comme il faut, puis un qui envoie une trame masquée.
	const struct {
			const char *reponse;
			const char *raison;
	} cas[] = {{"HTTP/1.1 200 OK\r\nContent-Length: 0\r\n\r\n", "HTTP 200"},
			   {"HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: AAAAAAAAAAAAAAAAAAAAAAAAAAA=\r\n\r\n",
				"ne correspond pas"}};
	for (const auto &c : cas) {
		Natif natif;
		ASSERT_TRUE(natif.client.Connect(NkAddress::Loopback(port)));
		NkSocket pris;
		NkAddress qui;
		NkString demande;
		const NkChrono chrono;
		while (demande.Find("\r\n\r\n") == NkString::npos && chrono.Elapsed().ToMilliseconds() < 8000.0) {
			natif.Tour(1000u);
			if (!pris.IsValid()) {
				(void)ecoute.Accept(pris, qui);
				(void)pris.SetNonBlocking(true);
			}
			char tampon[1024];
			uint32 lus = 0u;
			if (pris.IsValid() && pris.Recv(tampon, sizeof(tampon), lus) == NkNetResult::NK_NET_OK) {
				demande.Append(tampon, lus);
			}
			NkChrono::SleepMilliseconds(1);
		}
		ASSERT_TRUE(demande.StartsWith("GET / HTTP/1.1\r\n"));
		ASSERT_FALSE(demande.Contains("Origin:"));
		ASSERT_TRUE(pris.Send(c.reponse, static_cast<uint32>(NkString(c.reponse).Length())) == NkNetResult::NK_NET_OK);
		ASSERT_TRUE(finir(natif));
		ASSERT_TRUE_MSG(natif.Fin() != nullptr && natif.Fin()->reason.Contains(c.raison), natif.client.LastError().CStr());
	}
	// Plus personne à cette adresse.
	ecoute.Close();
	Natif seul;
	ASSERT_TRUE(seul.client.Connect(NkAddress::Loopback(port)));
	ASSERT_TRUE(finir(seul));
	ASSERT_TRUE_MSG(seul.Fin() != nullptr && seul.Fin()->code == 1006u, seul.client.LastError().CStr());
	// Un retour à la ligne glissé dans une option ajouterait un en-tête : refusé avant de partir.
	NkWebSocketClientOptions options;
	options.headerName = "X-Jeton";
	options.headerValue = "a\r\nOrigin: https://ailleurs";
	ASSERT_FALSE(seul.client.Connect(NkAddress::Loopback(port), options));
	options.headerValue.Clear();
	options.path = "sans-barre";
	ASSERT_FALSE(seul.client.Connect(NkAddress::Loopback(port), options));
}
