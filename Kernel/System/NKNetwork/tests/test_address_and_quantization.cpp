/**
 * @file test_address_and_quantization.cpp
 * @brief Deux retours d'apprenants du 21/10/2026 sur NKNetwork.
 * @details (1) NkAddress::ToString() rendait « 172.172.172.172:172 » : la cause est dans
 *              NkFormat (chaque « {} » relisait l'argument 0), voir
 *              NKContainers/tests/test_format_braces.cpp. Ici, le temoin cote reseau :
 *              l'adresse 172.16.0.1:8080 que l'enonce fait afficher.
 *
 *          (2) WriteF32Q bornait le code a steps - 1 : la derniere marche n'etait jamais
 *              codee (500 m revenait 499,99 ; 360 degres revenait 359,5 au pas de 0,5).
 *
 *          PRE-ENREGISTREMENT (ecrit avant la correction) :
 *            (n1) NkAddress(172,16,0,1,8080) : ToString() == "172.16.0.1:8080",
 *                 HostString() == "172.16.0.1"
 *            (q1) le minimum et le maximum reviennent EXACTS (egalite de float32) pour
 *                 (-500, 500, 0,01), (0, 360, 0,1), (0, 360, 0,5), (-0,7072, 0,7072, 1e-4)
 *            (q2) balayage de 4 001 valeurs par plage (et les 50 dernieres marches
 *                 avant le maximum) : |lu - ecrit| <= demi-pas + bruit du float32
 *                 (bruit = 1e-6 x (|min| + |max|), bien plus petit qu'un demi-pas)
 *            (q3) le FORMAT SUR LE FIL ne change pas : meme nombre de bits
 *                 (BitsRequired(steps), 17 pour (-500, 500, 0,01)) et le code k vaut
 *                 toujours min + k x (max - min) / steps ; seul le code « steps » (le
 *                 maximum), jamais emis avant, est maintenant emis
 *            (q4) hors plage : ecreté au minimum et au maximum exacts
 *            (q5) code corrompu (> steps) : la lecture rend le maximum, pas au-dela
 *            (q6) parametres invalides (plage nulle) : ecriture et lecture consomment
 *                 le MEME bit ; la valeur suivante se relit intacte
 *            (q7) plage plus petite qu'un demi-pas (steps arrondi a 0) : plus de
 *                 division par zero ; minimum et maximum exacts
 *          Contre-epreuve : remettre « if (quant >= steps) quant = steps - 1; » rend
 *          (q1), (q2) et (q3) rouges.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKNetwork/Protocol/NkBitStream.h"
#include "NKNetwork/Transport/NkSocket.h"
#include "NKContainers/Views/NkSpan.h"
#include "NKContainers/Sequential/NkVector.h"

using namespace nkentseu;
using namespace nkentseu::net;

namespace {

	bool Equal(const NkString &actual, const char *expected) {
		usize n = 0;
		while (expected[n] != '\0') {
			++n;
		}
		if (static_cast<usize>(actual.Length()) != n) {
			return false;
		}
		const char *o = actual.CStr();
		for (usize i = 0; i < n; ++i) {
			if (o[i] != expected[i]) {
				return false;
			}
		}
		return true;
	}

	float32 Abs(float32 x) {
		return x < 0.f ? -x : x;
	}

	struct NkQuantRange {
			float32 minV;
			float32 maxV;
			float32 prec;
	};

	const NkQuantRange kRanges[] = {
		{-500.f, 500.f, 0.01f},		  {0.f, 360.f, 0.1f},		{0.f, 360.f, 0.5f},
		{-0.7072f, 0.7072f, 0.0001f}, {-1000.f, 1000.f, 0.01f}, {0.f, 1.f, 0.3f},
	};

	// Meme calcul que l'ecriture : le nombre de marches, arrondi.
	uint32 Walks(const NkQuantRange &p) {
		return static_cast<uint32>(((p.maxV - p.minV) / p.prec) + 0.5f);
	}

	float32 RoundTrip(float32 v, const NkQuantRange &p) {
		uint8 buffer[16] = {};
		NkBitWriter w(buffer, sizeof(buffer));
		w.WriteF32Q(v, p.minV, p.maxV, p.prec);
		NkBitReader r(buffer, sizeof(buffer));
		return r.ReadF32Q(p.minV, p.maxV, p.prec);
	}

} // namespace

TEST_CASE(NKNetworkReturns, N1_AddressIPv4AsText) {
	const NkAddress a(172, 16, 0, 1, 8080);
	const NkString s = a.ToString();
	ASSERT_TRUE_MSG(Equal(s, "172.16.0.1:8080"), s.CStr());
	const NkString h = a.HostString();
	ASSERT_TRUE_MSG(Equal(h, "172.16.0.1"), h.CStr());
}

TEST_CASE(NKNetworkReturns, Q1_ExactMinimumAndMaximum) {
	for (const NkQuantRange &p : kRanges) {
		const float32 lmin = RoundTrip(p.minV, p);
		const float32 lmax = RoundTrip(p.maxV, p);
		ASSERT_TRUE_MSG(lmin == p.minV, NkFormat("min {} relu {}", p.minV, lmin).CStr());
		ASSERT_TRUE_MSG(lmax == p.maxV, NkFormat("max {} relu {}", p.maxV, lmax).CStr());
	}
}

TEST_CASE(NKNetworkReturns, Q2_ErrorAtMostHalfStep) {
	for (const NkQuantRange &p : kRanges) {
		const uint32 steps = Walks(p);
		const float32 range = p.maxV - p.minV;
		const float32 step = range / static_cast<float32>(steps);
		const float32 tol = 0.5f * step + 1e-6f * (Abs(p.minV) + Abs(p.maxV));
		float32 worst = 0.f;
		float32 worstV = 0.f;
		for (uint32 i = 0; i <= 4000u; ++i) {
			const float32 v = p.minV + range * (static_cast<float32>(i) / 4000.f);
			const float32 e = Abs(RoundTrip(v, p) - v);
			if (e > worst) {
				worst = e;
				worstV = v;
			}
		}
		for (uint32 k = 0; k < 50u; ++k) {
			const float32 v = p.maxV - step * (static_cast<float32>(k) * 0.37f);
			if (v < p.minV) {
				break; // peu de marches (0..1 au pas de 0,3) : on sortirait de la plage, ecretee
			}
			const float32 e = Abs(RoundTrip(v, p) - v);
			if (e > worst) {
				worst = e;
				worstV = v;
			}
		}
		ASSERT_TRUE_MSG(worst <= tol, NkFormat("plage [{}, {}] pas {} : erreur {} a v = {} (tolerance {})", p.minV,
											   p.maxV, p.prec, worst, worstV, tol)
										  .CStr());
	}
}

TEST_CASE(NKNetworkReturns, Q3_WireFormatUnchanged) {
	const NkQuantRange p = {-500.f, 500.f, 0.01f};
	const uint32 steps = Walks(p);
	ASSERT_EQUAL(100000u, steps);

	// 17 bits : BitsRequired(100 000).
	uint8 buffer[16] = {};
	NkBitWriter w(buffer, sizeof(buffer));
	w.WriteF32Q(p.maxV, p.minV, p.maxV, p.prec);
	w.WriteF32Q(p.minV, p.minV, p.maxV, p.prec);
	w.WriteF32Q(0.f, p.minV, p.maxV, p.prec);
	w.WriteF32Q(125.f, p.minV, p.maxV, p.prec);
	ASSERT_EQUAL(9u, w.BytesWritten()); // 4 x 17 = 68 bits -> 9 octets

	NkBitReader r(buffer, sizeof(buffer));
	const uint32 cMax = r.ReadBits(17);
	const uint32 cMin = r.ReadBits(17);
	const uint32 cZero = r.ReadBits(17);
	const uint32 cVal = r.ReadBits(17);
	ASSERT_TRUE_MSG(cMax == steps, NkFormat("code du maximum {}", cMax).CStr());
	ASSERT_EQUAL(0u, cMin);
	ASSERT_EQUAL(50000u, cZero);
	ASSERT_EQUAL(62500u, cVal);
}

TEST_CASE(NKNetworkReturns, Q4_OutOfRangeClamped) {
	const NkQuantRange p = {-500.f, 500.f, 0.01f};
	ASSERT_TRUE(RoundTrip(600.f, p) == 500.f);
	ASSERT_TRUE(RoundTrip(-600.f, p) == -500.f);
}

TEST_CASE(NKNetworkReturns, Q5_CorruptCodeBoundedToMaximum) {
	uint8 buffer[16] = {};
	NkBitWriter w(buffer, sizeof(buffer));
	w.WriteBits(0x1FFFFu, 17); // 131 071 > 100 000 marches
	NkBitReader r(buffer, sizeof(buffer));
	const float32 v = r.ReadF32Q(-500.f, 500.f, 0.01f);
	ASSERT_TRUE_MSG(v == 500.f, NkFormat("code corrompu relu {}", v).CStr());
}

TEST_CASE(NKNetworkReturns, Q6_InvalidParametersStayAligned) {
	uint8 buffer[16] = {};
	NkBitWriter w(buffer, sizeof(buffer));
	w.WriteF32Q(1.f, 5.f, 5.f, 0.1f); // plage nulle
	w.WriteU8(0xA5u);
	w.WriteF32Q(1.f, 0.f, 10.f, 0.f); // precision nulle
	w.WriteU8(0x3Cu);
	NkBitReader r(buffer, sizeof(buffer));
	ASSERT_TRUE(r.ReadF32Q(5.f, 5.f, 0.1f) == 5.f);
	ASSERT_EQUAL(0xA5u, static_cast<uint32>(r.ReadU8()));
	ASSERT_TRUE(r.ReadF32Q(0.f, 10.f, 0.f) == 0.f);
	ASSERT_EQUAL(0x3Cu, static_cast<uint32>(r.ReadU8()));
}

// (s1) SendSome (21/10/2026) : sur un socket NON BLOQUANT dont le pair ne lit pas, les envois finissent par
// rendre NK_NetResult_Buffer_Full sans bloquer ; chaque NK_NetResult_OK dit combien d'octets sont partis ; le pair,
// quand il lit, recoit EXACTEMENT ces octets, dans l'ordre (aucun perdu, aucun en trop). Tout sur 127.0.0.1.
TEST_CASE(NKNetworkReturns, S1_SendSomeReportsWhatWasSent) {
	(void)NkSocket::PlatformInit();
	const uint16 port = 47911;
	NkSocket listen, client, server;
	ASSERT_TRUE(listen.Create(NkAddress(127, 0, 0, 1, port), NkSocket::Type::NK_Socket_TCP) ==
				NkNetResult::NK_NetResult_OK);
	ASSERT_TRUE(listen.Listen(1) == NkNetResult::NK_NetResult_OK);
	ASSERT_TRUE(client.Create(NkAddress::Any(0), NkSocket::Type::NK_Socket_TCP) == NkNetResult::NK_NetResult_OK);
	ASSERT_TRUE(client.Connect(NkAddress(127, 0, 0, 1, port)) == NkNetResult::NK_NetResult_OK);
	NkAddress from;
	ASSERT_TRUE(listen.Accept(server, from) == NkNetResult::NK_NetResult_OK);
	ASSERT_TRUE(client.SetNonBlocking(true) == NkNetResult::NK_NetResult_OK);

	// Remplir : des blocs de 64 Ko numerotes octet par octet (octet k = k % 251), jusqu'au refus.
	static uint8 block[65536];
	uint64 sent = 0;
	uint32 partial = 0, full = 0;
	for (uint32 probe = 0; probe < 4096u && full < 3u; ++probe) {
		for (uint32 i = 0; i < sizeof(block); ++i)
			block[i] = static_cast<uint8>((sent + i) % 251u);
		uint32 gone = 0;
		const NkNetResult r = client.SendSome(block, sizeof(block), gone);
		if (r == NkNetResult::NK_NetResult_Buffer_Full) {
			ASSERT_EQUAL(0u, gone);
			++full;
			continue;
		}
		ASSERT_TRUE(r == NkNetResult::NK_NetResult_OK);
		ASSERT_TRUE(gone > 0u && gone <= sizeof(block));
		if (gone < sizeof(block))
			++partial;
		sent += gone;
	}
	ASSERT_TRUE_MSG(full >= 1u, "le tampon ne s'est jamais rempli : SendSome a-t-il bloque ?");
	ASSERT_TRUE(sent > 0u);

	// Lire tout ce qui est parti, et verifier la suite des octets. Lecture non bloquante : si l'envoi a
	// annonce plus qu'il n'a envoye, la lecture s'arrete (500 ms sans rien) au lieu d'attendre toujours.
	ASSERT_TRUE(server.SetNonBlocking(true) == NkNetResult::NK_NetResult_OK);
	static uint8 read[65536];
	uint64 received = 0;
	bool validSuite = true;
	for (uint32 turn = 0; turn < 1000000u && received < sent; ++turn) {
		uint32 n = 0;
		if (server.Recv(read, sizeof(read), n) != NkNetResult::NK_NetResult_OK)
			break;
		if (n == 0u) {
			NkSocket *tab[1] = {&server};
			NkVector<uint32> ready;
			if (NkSocket::Select(NkSpan<NkSocket *>(tab, 1), 500u, ready) != NkNetResult::NK_NetResult_OK ||
				ready.Empty())
				break; // plus rien ne vient
			continue;
		}
		for (uint32 i = 0; i < n; ++i)
			validSuite = validSuite && read[i] == static_cast<uint8>((received + i) % 251u);
		received += n;
	}
	ASSERT_TRUE_MSG(received == sent, NkFormat("envoyes {} octets, recus {}", sent, received).CStr());
	ASSERT_TRUE(validSuite);
	// Un envoi partiel n'est pas exige : MESURE du 21/10, Windows n'en rend jamais sur 127.0.0.1 (tout ou
	// rien, quel que soit SO_SNDBUF) ; Linux et macOS en rendent. Le compte reste juste dans les deux cas.
	(void)partial;
	client.Close();
	server.Close();
	listen.Close();
}

TEST_CASE(NKNetworkReturns, Q7_RangeSmallerThanHalfStep) {
	const NkQuantRange p = {0.f, 0.1f, 1.f}; // (0,1 / 1) arrondi = 0 marche
	const float32 lmin = RoundTrip(0.f, p);
	const float32 lmax = RoundTrip(0.1f, p);
	ASSERT_TRUE_MSG(lmin == 0.f, NkFormat("min relu {}", lmin).CStr());
	ASSERT_TRUE_MSG(lmax == 0.1f, NkFormat("max relu {}", lmax).CStr());
}
