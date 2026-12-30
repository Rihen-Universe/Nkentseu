// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// test_websocket_required_header.cpp
//
// NkWebSocketServer::RequireHeader (22/10/2026) : le pont IDE de NKCode exige le jeton de Claude Code dans
// l'en-tete « x-claude-code-ide-authorization » ; un client sans lui doit etre REFUSE (401 puis fermeture), sans
// prendre la place du vrai client. Les clients de ce banc sont de vraies sockets TCP sur 127.0.0.1.
//
// PRE-ENREGISTREMENT :
//   (w1) SANS exigence (tout autre utilisateur du serveur) : un client sans jeton est ACCEPTE (101) -- rien ne
//        change pour qui n'appelle pas RequireHeader ;
//   (w2) avec exigence, le BON jeton : 101, HasClient() vrai, aucun refus compte ;
//   (w3) un MAUVAIS jeton : 401, HasClient() faux, un refus compte ; puis un client au bon jeton entre (la
//        place est restee libre) ;
//   (w4) le jeton ABSENT : 401, HasClient() faux ;
//   (w5) le NOM de l'en-tete sans tenir compte de la casse (comme HTTP) : « X-Claude-Code-Ide-Authorization »
//        au bon jeton est accepte.
//   (w6) (22/10) AcceptSubprotocol("mcp") : un client qui demande « mcp » (seul, ou dans une liste) le recoit
//        dans « Sec-WebSocket-Protocol » -- le CLI de Claude Code (Bun, `protocols:["mcp"]`) refuse sinon ;
//   (w7) sans AcceptSubprotocol : la reponse ne porte AUCUN sous-protocole (rien ne change pour les autres).
// Contre-epreuve (w6) : sans la reponse du sous-protocole dans TryHandshake, (w6) ROUGIT.
// Contre-epreuve (faite a la main le 22/10, voir Tests/agents_14-10/ETAT_nkcode-analyse.md) : sans le test de
// l'en-tete dans TryHandshake, (w3) et (w4) ROUGISSENT ; (w1), (w2), (w5) restent verts.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKNetwork/Transport/NkWebSocketServer.h"
#include "NKNetwork/Transport/NkSocket.h"
#include "NKContainers/String/NkString.h"
#include "NKTime/NkChrono.h"

using namespace nkentseu;
using namespace nkentseu::net;

namespace {

	const char *const kHeader = "x-claude-code-ide-authorization";
	const char *const kToken = "0123456789abcdef0123456789abcdef";

	/// Ce qu'un client recoit en reponse a son ouverture : « 101 », « 401 », ou vide (rien en 2 s).
	struct NkHeaderResponse {
			NkString text;
			bool connected = false;
	};

	bool Contains(const NkString &s, const char *pattern) {
		const char *p = s.CStr();
		usize m = 0;
		while (pattern[m])
			++m;
		for (usize i = 0; i + m <= s.Length(); ++i) {
			usize k = 0;
			while (k < m && p[i + k] == pattern[k])
				++k;
			if (k == m)
				return true;
		}
		return false;
	}

	/// Ouvre une connexion WebSocket au serveur avec `headerLine` (« Nom: valeur », ou nullptr), fait avancer le
	/// serveur jusqu'a la reponse, et rend ce que le client a lu. `client` reste ouvert (l'appelant le ferme).
	NkHeaderResponse Open(NkWebSocketServer &srv, NkSocket &client, const char *headerLine) {
		NkHeaderResponse r;
		if (client.Create(NkAddress(127, 0, 0, 1, 0), NkSocket::Type::NK_Socket_TCP) != NkNetResult::NK_NetResult_OK)
			return r;
		if (client.Connect(NkAddress(127, 0, 0, 1, srv.Port())) != NkNetResult::NK_NetResult_OK)
			return r;
		r.connected = true;
		(void)client.SetNonBlocking(true);
		NkString req = "GET / HTTP/1.1\r\nHost: 127.0.0.1\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
					   "Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\nSec-WebSocket-Version: 13\r\n";
		if (headerLine) {
			req += headerLine;
			req += "\r\n";
		}
		req += "\r\n";
		(void)client.Send(req.CStr(), static_cast<uint32>(req.Length()));
		for (int32 turn = 0; turn < 200 && !Contains(r.text, "\r\n\r\n"); ++turn) {
			srv.Poll();
			char buf[512];
			uint32 read = 0;
			if (client.Recv(buf, static_cast<uint32>(sizeof(buf)), read) == NkNetResult::NK_NetResult_OK && read > 0)
				for (uint32 i = 0; i < read; ++i)
					r.text += buf[i];
			NkChrono::SleepMilliseconds(10);
		}
		srv.Poll();
		return r;
	}

	bool Accepted(const NkHeaderResponse &r) {
		return Contains(r.text, "101 Switching Protocols");
	}

	bool Refuse(const NkHeaderResponse &r) {
		return Contains(r.text, "401 Unauthorized");
	}

} // namespace

TEST_CASE(NKNetworkWebSocketHeader, W1_NoRequirementNothingChanges) {
	NkWebSocketServer srv;
	ASSERT_TRUE(srv.Start(0));
	NkSocket c;
	const NkHeaderResponse r = Open(srv, c, nullptr);
	ASSERT_TRUE_MSG(r.connected, "connexion TCP impossible");
	ASSERT_TRUE_MSG(Accepted(r), r.text.CStr());
	ASSERT_TRUE(srv.HasClient());
	ASSERT_TRUE(srv.AuthenticationRefusal() == 0u);
	c.Close();
	srv.Stop();
}

TEST_CASE(NKNetworkWebSocketHeader, W2_GoodTokenAccepted) {
	NkWebSocketServer srv;
	ASSERT_TRUE(srv.Start(0));
	srv.RequireHeader(kHeader, NkString(kToken));
	NkSocket c;
	const NkString line = NkString(kHeader) + ": " + kToken;
	const NkHeaderResponse r = Open(srv, c, line.CStr());
	ASSERT_TRUE_MSG(Accepted(r), r.text.CStr());
	ASSERT_TRUE(srv.HasClient());
	ASSERT_TRUE(srv.AuthenticationRefusal() == 0u);
	c.Close();
	srv.Stop();
}

TEST_CASE(NKNetworkWebSocketHeader, W3_BadTokenRefusedThenSlotFree) {
	NkWebSocketServer srv;
	ASSERT_TRUE(srv.Start(0));
	srv.RequireHeader(kHeader, NkString(kToken));
	NkSocket intruder;
	const NkString wrongHeader = NkString(kHeader) + ": ffffffffffffffffffffffffffffffff";
	const NkHeaderResponse r = Open(srv, intruder, wrongHeader.CStr());
	ASSERT_TRUE_MSG(Refuse(r), r.text.CStr());
	ASSERT_FALSE(srv.HasClient());
	ASSERT_TRUE(srv.AuthenticationRefusal() == 1u);
	intruder.Close();
	NkSocket genuine;
	const NkString good = NkString(kHeader) + ": " + kToken;
	const NkHeaderResponse r2 = Open(srv, genuine, good.CStr());
	ASSERT_TRUE_MSG(Accepted(r2), r2.text.CStr());
	ASSERT_TRUE(srv.HasClient());
	genuine.Close();
	srv.Stop();
}

TEST_CASE(NKNetworkWebSocketHeader, W4_MissingTokenRefused) {
	NkWebSocketServer srv;
	ASSERT_TRUE(srv.Start(0));
	srv.RequireHeader(kHeader, NkString(kToken));
	NkSocket c;
	const NkHeaderResponse r = Open(srv, c, nullptr);
	ASSERT_TRUE_MSG(Refuse(r), r.text.CStr());
	ASSERT_FALSE(srv.HasClient());
	ASSERT_TRUE(srv.AuthenticationRefusal() == 1u);
	c.Close();
	srv.Stop();
}

TEST_CASE(NKNetworkWebSocketHeader, W5_NameCaseInsensitive) {
	NkWebSocketServer srv;
	ASSERT_TRUE(srv.Start(0));
	srv.RequireHeader(kHeader, NkString(kToken));
	NkSocket c;
	const NkString line = NkString("X-Claude-Code-Ide-Authorization: ") + kToken;
	const NkHeaderResponse r = Open(srv, c, line.CStr());
	ASSERT_TRUE_MSG(Accepted(r), r.text.CStr());
	ASSERT_TRUE(srv.HasClient());
	c.Close();
	srv.Stop();
}

TEST_CASE(NKNetworkWebSocketHeader, W6_McpSubprotocolReturned) {
	NkWebSocketServer srv;
	ASSERT_TRUE(srv.Start(0));
	srv.RequireHeader(kHeader, NkString(kToken));
	srv.AcceptSubprotocol("mcp");
	// comme le CLI : le jeton (casse du CLI) ET le sous-protocole demande
	NkSocket c;
	const NkString lines = NkString("X-Claude-Code-Ide-Authorization: ") + kToken + "\r\nSec-WebSocket-Protocol: mcp";
	const NkHeaderResponse r = Open(srv, c, lines.CStr());
	ASSERT_TRUE_MSG(Accepted(r), r.text.CStr());
	ASSERT_TRUE_MSG(Contains(r.text, "Sec-WebSocket-Protocol: mcp\r\n"), r.text.CStr());
	ASSERT_TRUE(srv.Subprotocol() == NkString("mcp"));
	c.Close();
	// dans une liste
	NkSocket c2;
	const NkString list =
		NkString("X-Claude-Code-Ide-Authorization: ") + kToken + "\r\nSec-WebSocket-Protocol: chat, mcp";
	const NkHeaderResponse r2 = Open(srv, c2, list.CStr());
	ASSERT_TRUE_MSG(Contains(r2.text, "Sec-WebSocket-Protocol: mcp\r\n"), r2.text.CStr());
	c2.Close();
	srv.Stop();
}

TEST_CASE(NKNetworkWebSocketHeader, W7_NoAcceptanceNoSubprotocol) {
	NkWebSocketServer srv;
	ASSERT_TRUE(srv.Start(0));
	NkSocket c;
	const NkHeaderResponse r = Open(srv, c, "Sec-WebSocket-Protocol: mcp");
	ASSERT_TRUE_MSG(Accepted(r), r.text.CStr());
	ASSERT_FALSE(Contains(r.text, "Sec-WebSocket-Protocol"));
	ASSERT_TRUE(srv.Subprotocol().Empty());
	c.Close();
	srv.Stop();
}
