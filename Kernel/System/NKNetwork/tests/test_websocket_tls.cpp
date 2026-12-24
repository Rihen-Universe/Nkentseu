// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// test_websocket_tls.cpp
//
// wss:// (nkora-enligne-16, 23/12/2026) : NkWebSocketClient avec `options.tls`, par NkTlsClient (Schannel sous
// Windows ; mbed-TLS sous Linux et Android, NKNetwork construit avec NK_ENABLE_TLS=1). Le montage est celui que NKORA
// aura par Internet (voie A) : un RELAIS TLS devant un hôte WebSocket ordinaire. Ici tout est sur 127.0.0.1 : le relais
// (Tests/agents_14-10/nkora-enligne-16/relais_tls.py, lancé par le banc) écoute en TLS avec un certificat FAIT SUR
// PLACE (openssl, jamais mis dans un magasin de confiance), déchiffre, et passe les octets à l'hôte de ce test.
// Le banc donne NK_BANC_TLS = « <port TLS>:<port clair>:<certificat DER> ». Sans elle, chaque témoin le dit et passe :
// le banc lit les lignes « [tls] Tn VU » pour savoir qu'ils ont vraiment couru.
//
// PRE-ENREGISTREMENT :
//   (T1) l'épingle JUSTE : ouverture, l'hôte (derrière le relais) reçoit le texte du client à l'octet, le client
//        reçoit la réponse de l'hôte, adieu 1000 ;
//   (T2) l'épingle FAUSSE (un octet changé) : refus, la raison nomme le certificat, l'hôte ne voit AUCUNE ouverture
//        (rien de clair n'a passé le relais) ;
//   (T3) ws:// en clair sur le port TLS : pas d'ouverture, l'hôte ne voit rien (le port exige le TLS) ;
//   (T4) SANS épingle : le certificat fait sur place n'est d'aucune autorité du système : refus nommé, l'hôte ne
//        voit rien (la vérification par défaut est réelle).
// Contre-épreuve du banc : le relais sert un AUTRE certificat que l'épingle : (T1) ROUGIT.
//
// (nkora-enligne-18, 23/12/2026) LA POIGNÉE DE MAIN SANS GEL. Le banc place aussi un RETARD devant le relais (un
// mandataire TCP qui retient chaque morceau `retard` ms dans chaque sens : un réseau lointain, sur 127.0.0.1) et donne
// NK_BANC_TLS_LENT = « <port du mandataire>:<retard ms> ».
//   (T5) épingle juste à travers le retard : ouverture ; l'ouverture a duré au moins 2 × retard (le retard était bien
//        sur le chemin : sans lui, ce témoin ne prouverait rien) ; AUCUN Poll n'a duré plus de retard / 3 (Poll
//        n'attend jamais le serveur : l'image du jeu continue). Le plus long Poll est écrit (« poll_max »).
//   Contre-épreuve : NK_BANC_TLS_MUTATION=un-seul-tenant (la poignée de main d'avant, d'un seul tenant) : T5 ROUGIT.
//   (T1, T2, T4) TlsCertificateRejected : faux en T1, vrai en T2 et T4 (le jeu le dit au joueur sans réessayer).
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKCore/Text/NkSortie.h"
#include "NKFileSystem/NkDirectory.h" // (nkora-enligne-19) T6 : le dossier d'autorités fait sur place
#include "NKFileSystem/NkFile.h"
#include "NKNetwork/Transport/NkTlsAutorites.h" // (nkora-enligne-19) T6
#include "NKNetwork/Transport/NkWebSocketClient.h"
#include "NKNetwork/Transport/NkWebSocketHost.h"
#include "NKPlatform/NkEnv.h"
#include "NKTime/NkChrono.h"

using namespace nkentseu;
using namespace nkentseu::net;

namespace {

	using GenreTls = NkWebSocketEventKind;

	struct BancTls {
			bool present = false;
			uint16 portTls = 0;
			uint16 portClair = 0;
			NkVector<uint8> epingle;
			uint16 portLent = 0;  ///< (nkora-enligne-18) le mandataire à retard devant le relais (NK_BANC_TLS_LENT)
			uint32 retardMs = 0u; ///< son retard, dans chaque sens
	};

	/// (nkora-enligne-18) « <entier>:<entier> » ; faux si mal écrit.
	bool DeuxNombres(const char *v, uint32 &a, uint32 &b) {
		a = b = 0u;
		usize i = 0;
		if (v == nullptr || v[0] < '0' || v[0] > '9') {
			return false;
		}
		while (v[i] >= '0' && v[i] <= '9') {
			a = a * 10u + static_cast<uint32>(v[i++] - '0');
		}
		if (v[i++] != ':' || v[i] < '0' || v[i] > '9') {
			return false;
		}
		while (v[i] >= '0' && v[i] <= '9') {
			b = b * 10u + static_cast<uint32>(v[i++] - '0');
		}
		return v[i] == '\0';
	}

	/// NK_BANC_TLS = « <port TLS>:<port clair>:<certificat DER> » (le chemin peut contenir « : » : « C:/... »).
	BancTls LireBanc() {
		BancTls b;
		const char *v = env::GetEnvVar("NK_BANC_TLS");
		if (v == nullptr || v[0] == '\0') {
			return b;
		}
		uint32 nombres[2] = {0u, 0u};
		usize i = 0;
		for (int32 k = 0; k < 2; ++k) {
			while (v[i] >= '0' && v[i] <= '9') {
				nombres[k] = nombres[k] * 10u + static_cast<uint32>(v[i] - '0');
				++i;
			}
			if (v[i] != ':') {
				return b;
			}
			++i;
		}
		const NkVector<nk_uint8> der = NkFile::ReadAllBytes(v + i);
		for (usize k = 0; k < der.Size(); ++k) {
			b.epingle.PushBack(static_cast<uint8>(der[k]));
		}
		b.portTls = static_cast<uint16>(nombres[0]);
		b.portClair = static_cast<uint16>(nombres[1]);
		b.present = b.portTls != 0u && b.portClair != 0u && !b.epingle.Empty();
		uint32 port = 0u, retard = 0u;
		if (DeuxNombres(env::GetEnvVar("NK_BANC_TLS_LENT"), port, retard) && port > 0u && port < 65536u && retard > 0u) {
			b.portLent = static_cast<uint16>(port);
			b.retardMs = retard;
		}
		return b;
	}

	struct Issue {
			bool ouvert = false;	  ///< le client a vu son ouverture WebSocket
			bool hoteOuvert = false; ///< l'hôte, derrière le relais, a vu une ouverture
			bool ferme = false;
			uint16 code = 0u;
			NkString raison;
			NkString recuHote;
			NkString recuClient;
			bool certRefuse = false;  ///< (nkora-enligne-18) client.TlsCertificateRejected() à la fin
			float64 pollMaxMs = 0.0;  ///< (nkora-enligne-18) le plus long Poll du client AVANT l'ouverture
			float64 ouvertureMs = 0.0; ///< (nkora-enligne-18) de Connect à l'événement Opened
			int32 pollsOuverture = 0;  ///< (nkora-enligne-18) nombre de Poll avant l'ouverture
	};

	const char *const kTexte = "bonjour par wss, é à ç";

	/// Un hôte clair au port du relais, un client vers le port TLS : un texte, sa réponse, l'adieu. 10 s au plus.
	/// (nkora-enligne-18) `port` : 0 = le port TLS du relais, sinon un autre (le mandataire à retard) ; `unSeulTenant` :
	/// la poignée de main d'avant le 23/12 (contre-épreuve). Chaque Poll du client est chronométré jusqu'à l'ouverture.
	Issue Echanger(const BancTls &b, const NkVector<uint8> &epingle, bool tls, uint16 port = 0u, bool unSeulTenant = false) {
		Issue r;
		NkWebSocketHost hote;
		if (!hote.Start(NkAddress("127.0.0.1", b.portClair))) {
			r.raison = NkString("hôte : ") + hote.LastError();
			return r;
		}
		NkWebSocketClient client;
		NkWebSocketClientOptions options;
		options.tls = tls;
		options.host = "localhost";
		options.tlsPinnedDer = epingle;
		options.tlsMutationOneShot = unSeulTenant;
		if (!client.Connect(NkAddress("127.0.0.1", port != 0u ? port : b.portTls), options)) {
			r.raison = client.LastError();
			hote.Stop();
			return r;
		}
		const NkChrono depuis;
		while (!r.ferme && depuis.Elapsed().seconds < 10.0) {
			if (!r.ouvert) {
				const NkChrono unPoll;
				client.Poll();
				const float64 ms = unPoll.Elapsed().ToMilliseconds();
				r.pollMaxMs = ms > r.pollMaxMs ? ms : r.pollMaxMs;
				++r.pollsOuverture;
			} else {
				client.Poll();
			}
			hote.Poll();
			NkWebSocketEvent e;
			while (hote.NextEvent(e)) {
				if (e.kind == GenreTls::NK_WebSocketEventKind_Opened) {
					r.hoteOuvert = true;
				} else if (e.kind == GenreTls::NK_WebSocketEventKind_Message) {
					r.recuHote = e.data;
					(void)hote.SendText(e.client, NkString("réponse de l'hôte : ") + e.data);
				}
			}
			while (client.NextEvent(e)) {
				if (e.kind == GenreTls::NK_WebSocketEventKind_Opened) {
					r.ouvert = true;
					r.ouvertureMs = depuis.Elapsed().ToMilliseconds();
					(void)client.SendText(NkString(kTexte));
				} else if (e.kind == GenreTls::NK_WebSocketEventKind_Message) {
					r.recuClient = e.data;
					client.Close(1000u, "fini");
				} else if (e.kind == GenreTls::NK_WebSocketEventKind_Closed) {
					r.ferme = true;
					r.code = e.code;
					r.raison = e.reason;
				}
			}
			NkChrono::SleepMilliseconds(1);
		}
		r.certRefuse = client.TlsCertificateRejected(); // (nkora-enligne-18)
		// L'hôte reçoit encore l'adieu : quelques tours de plus, pour qu'il voie tout ce qui a passé.
		for (int32 k = 0; k < 50; ++k) {
			hote.Poll();
			NkWebSocketEvent e;
			while (hote.NextEvent(e)) {
				if (e.kind == GenreTls::NK_WebSocketEventKind_Opened) {
					r.hoteOuvert = true;
				}
			}
			NkChrono::SleepMilliseconds(2);
		}
		hote.Stop();
		return r;
	}

	bool Saute(const BancTls &b, const char *temoin) {
		if (!b.present) {
			NkPrintfOutput("[tls] %s saute : NK_BANC_TLS absent (le banc wss le donne)\n", temoin);
		}
		return !b.present;
	}

	void Dire(const char *temoin, const Issue &r) {
		NkPrintfOutput("[tls] %s VU : ouvert=%d hote_ouvert=%d code=%u raison=« %s » recu_hote=« %s » recu_client=« %s »\n", temoin,
					   r.ouvert ? 1 : 0, r.hoteOuvert ? 1 : 0, static_cast<unsigned>(r.code), r.raison.CStr(), r.recuHote.CStr(),
					   r.recuClient.CStr());
		// (nkora-enligne-18) le refus du certificat, et le temps de l'ouverture (millisecondes entières)
		NkPrintfOutput("[tls] %s MESURE : cert_refuse=%d poll_max_ms=%u ouverture_ms=%u polls=%d\n", temoin, r.certRefuse ? 1 : 0,
					   static_cast<unsigned>(r.pollMaxMs), static_cast<unsigned>(r.ouvertureMs), static_cast<int>(r.pollsOuverture));
	}

} // namespace

TEST_CASE(NKNetworkWebSocketTls, T1_EpingleJuste) {
	const BancTls b = LireBanc();
	if (Saute(b, "T1")) {
		return;
	}
	const Issue r = Echanger(b, b.epingle, true);
	Dire("T1", r);
	ASSERT_TRUE_MSG(r.ouvert, r.raison.CStr());
	ASSERT_TRUE(r.hoteOuvert);
	ASSERT_TRUE(r.recuHote == NkString(kTexte));
	ASSERT_TRUE(r.recuClient == NkString("réponse de l'hôte : ") + kTexte);
	ASSERT_TRUE(r.ferme && r.code == 1000u);
	ASSERT_FALSE(r.certRefuse); // (nkora-enligne-18)
}

TEST_CASE(NKNetworkWebSocketTls, T2_EpingleFausse) {
	const BancTls b = LireBanc();
	if (Saute(b, "T2")) {
		return;
	}
	NkVector<uint8> fausse = b.epingle;
	fausse[fausse.Size() / 2u] = static_cast<uint8>(fausse[fausse.Size() / 2u] ^ 0x5Au);
	const Issue r = Echanger(b, fausse, true);
	Dire("T2", r);
	ASSERT_FALSE(r.ouvert);
	ASSERT_FALSE(r.hoteOuvert);
	ASSERT_TRUE_MSG(r.ferme && r.raison.Contains("certificat"), r.raison.CStr());
	ASSERT_TRUE(r.certRefuse); // (nkora-enligne-18)
}

TEST_CASE(NKNetworkWebSocketTls, T3_ClairSurLePortTls) {
	const BancTls b = LireBanc();
	if (Saute(b, "T3")) {
		return;
	}
	const Issue r = Echanger(b, b.epingle, false);
	Dire("T3", r);
	ASSERT_FALSE(r.ouvert);
	ASSERT_FALSE(r.hoteOuvert);
}

TEST_CASE(NKNetworkWebSocketTls, T4_SansEpingleAutoriteInconnue) {
	const BancTls b = LireBanc();
	if (Saute(b, "T4")) {
		return;
	}
	const Issue r = Echanger(b, NkVector<uint8>(), true);
	Dire("T4", r);
	ASSERT_FALSE(r.ouvert);
	ASSERT_FALSE(r.hoteOuvert);
	ASSERT_TRUE_MSG(r.ferme && r.raison.Contains("certificat"), r.raison.CStr());
	ASSERT_TRUE(r.certRefuse); // (nkora-enligne-18)
}

// (nkora-enligne-18, 23/12/2026) La poignée de main à travers un réseau lent : Poll n'attend jamais le serveur.
TEST_CASE(NKNetworkWebSocketTls, T5_PoigneeDeMainSansGel) {
	const BancTls b = LireBanc();
	if (Saute(b, "T5")) {
		return;
	}
	if (b.portLent == 0u) {
		NkPrintfOutput("[tls] T5 saute : NK_BANC_TLS_LENT absent (le banc wss le donne)\n");
		return;
	}
	const char *m = env::GetEnvVar("NK_BANC_TLS_MUTATION");
	const bool unSeulTenant = m != nullptr && NkString(m) == NkString("un-seul-tenant");
	const Issue r = Echanger(b, b.epingle, true, b.portLent, unSeulTenant);
	Dire("T5", r);
	NkPrintfOutput("[tls] T5 BORNE : retard=%u ms ; il faut ouverture_ms >= %u et poll_max_ms < %u%s\n",
				   static_cast<unsigned>(b.retardMs), static_cast<unsigned>(2u * b.retardMs), static_cast<unsigned>(b.retardMs / 3u),
				   unSeulTenant ? " (MUTATION un-seul-tenant)" : "");
	ASSERT_TRUE_MSG(r.ouvert, r.raison.CStr());
	ASSERT_TRUE(r.recuClient == NkString("réponse de l'hôte : ") + kTexte);
	ASSERT_FALSE(r.certRefuse);
	ASSERT_TRUE(r.ouvertureMs >= static_cast<float64>(2u * b.retardMs)); // le retard était sur le chemin
	ASSERT_TRUE(r.pollMaxMs < static_cast<float64>(b.retardMs / 3u));	  // aucun Poll ne l'a attendu
}

// (nkora-enligne-19, 23/12/2026) LES AUTORITÉS D'ANDROID 14 ET PLUS, sans réseau ni téléphone (aucun relais : T6 court
// toujours). Écrit AVANT la mesure :
//   (T6a) l'ordre que NkTlsClient (mbed-TLS) lit : l'APEX de Conscrypt D'ABORD, /system ensuite ;
//   (T6b) mbed-TLS (là où il est compilé : Linux, Android) lit un dossier AU FORMAT D'ANDROID fait ici (« 5ed36f99.0 » : le
//         texte d'openssl puis le PEM du premier certificat de /etc/ssl/certs/ca-certificates.crt) : UNE autorité ; le même
//         fichier sans son PEM : ZÉRO ; un dossier absent : ZÉRO. Sous Windows (Schannel) : « T6b sauté ».
// Contre-épreuve : NK_WS_MUTATION=tls-sans-apex (l'ordre d'avant, /system seul) : T6a ROUGIT.
TEST_CASE(NKNetworkWebSocketTls, T6_AutoritesAndroidApexDabord) {
	usize n = 0u;
	const char *const *d = NkTlsDossiersAutoritesAndroid(n);
	NkPrintfOutput("[tls] T6 VU : %u dossier(s) ; le premier : %s\n", static_cast<unsigned>(n), n > 0u ? d[0] : "(aucun)");
	// Une seule condition : un ASSERT raté ne sort pas du test, et d[1] n'existe pas quand n vaut 1 (vu à 12:23 : la
	// contre-épreuve lisait hors du tableau).
	const bool ordre = n == 2u && NkString(d[0]) == NkString("/apex/com.android.conscrypt/cacerts") &&
					   NkString(d[1]) == NkString("/system/etc/security/cacerts");
	ASSERT_TRUE_MSG(ordre, "T6a : l'APEX de Conscrypt d'abord, /system ensuite");
	const int32 absent = NkTlsAutoritesDansDossier("/nk_tls_t6_dossier_absent");
	if (absent < 0) {
		NkPrintfOutput("[tls] T6b saute : le moteur mbed-TLS n'est pas compile ici (Windows : Schannel)\n");
		return;
	}
	const NkString magasin = NkFile::ReadAllText("/etc/ssl/certs/ca-certificates.crt");
	const usize debut = magasin.Find("-----BEGIN CERTIFICATE-----");
	const char *kFin = "-----END CERTIFICATE-----";
	const usize fin = debut != NkString::npos ? magasin.Find(kFin, debut) : NkString::npos;
	ASSERT_TRUE_MSG(fin != NkString::npos, "T6b : aucun certificat dans /etc/ssl/certs/ca-certificates.crt");
	const NkString pem = magasin.SubStr(debut, fin + NkStringView(kFin).Size() - debut);
	const NkString texte("Certificate:\n    Data:\n        Version: 3 (0x2)\n        Signature Algorithm: sha256WithRSAEncryption\n");
	const NkString base("/tmp/nk_tls_t6/");
	(void)NkDirectory::Delete(base.CStr(), true);
	(void)NkDirectory::CreateRecursive((base + "android").CStr());
	(void)NkDirectory::CreateRecursive((base + "texte").CStr());
	(void)NkFile::WriteAllText((base + "android/5ed36f99.0").CStr(), (texte + pem + "\n").CStr());
	(void)NkFile::WriteAllText((base + "texte/5ed36f99.0").CStr(), texte.CStr());
	const int32 lues = NkTlsAutoritesDansDossier((base + "android").CStr());
	const int32 sansPem = NkTlsAutoritesDansDossier((base + "texte").CStr());
	NkPrintfOutput("[tls] T6b VU : format Android %d autorite(s), sans PEM %d, dossier absent %d\n", static_cast<int>(lues),
				   static_cast<int>(sansPem), static_cast<int>(absent));
	(void)NkDirectory::Delete(base.CStr(), true);
	ASSERT_TRUE(lues == 1);
	ASSERT_TRUE(sansPem == 0);
	ASSERT_TRUE(absent == 0);
}
