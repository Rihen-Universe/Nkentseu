#pragma once
// -----------------------------------------------------------------------------
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Kernel/System/NKConverse/src/NKConverse/NkConverseAnt.h
// @Brief   LA CONSOLE D'ANTHROPIC PAR SON OUTIL OFFICIEL « ant » (22/12/2026, nkagency-27).
// @License Proprietary - All Rights Reserved (see LICENSE)
//
// Rodolf (22/12, 13:22) : « on peux se connecter que ce soit avec la cles ou avec un sign in un peu comme le fais claude ».
// CE QUI EST PERMIS (documentation d'Anthropic, lue par le coordinateur le 22/12 : code.claude.com/docs/en/legal-and-compliance) :
// la connexion au compte de la CONSOLE (facturé au compte de l'utilisateur) par l'outil officiel « ant ». JAMAIS la connexion
// d'un abonnement : aucun jeton de session n'est recueilli, gardé ni relayé ici.
//
// LE CHEMIN :
//   - l'utilisateur lance « ant auth login » lui-même, ou sur SON clic (NkAntConnexion) : « ant » ouvre le navigateur, il valide ;
//   - l'application demande, à chaque envoi, un jeton court : « ant auth print-credentials --access-token » (NkAntJeton ;
//     « ant » le rafraîchit lui-même s'il le faut) et l'envoie en « Authorization: Bearer » (jamais en « x-api-key ») ;
//   - le jeton passe par un TUYAU (le lanceur posé par l'application : NKEditorKit/Services/NkProcessusAvecEntree, sans
//     fenêtre) : jamais par un fichier, jamais dans un journal ; qui le reçoit l'efface (octets à zéro) après usage.
// L'EXÉCUTABLE : « ant.exe » trouvé dans le PATH (Windows) ; un « ant.bat » ou « ant.cmd » seul est Apache Ant, l'outil Java
// du même nom (Anthropic le signale lui-même) : il n'est JAMAIS lancé. Ailleurs, « ant » dans le PATH ; une sortie d'Apache Ant
// (« Buildfile », « build.xml ») est reconnue et dite. Banc : NK_ANT désigne un FAUX « ant » (un script du banc), jamais le vrai.
// Rien n'est installé : absent, la fenêtre le dit et montre sa page d'installation officielle (NkAiConnexionPageAnt du kit).
// Rien n'est lancé au démarrage : chaque fonction part d'un geste (le clic dans la fenêtre, l'envoi d'un message).
// -----------------------------------------------------------------------------

#include "NKConverse/NkConverseMcp.h" // NkConverseLanceurApp : le lanceur posé par l'application
#include "NKCore/NkAtomic.h"
#include "NKFileSystem/NkFile.h"
#include "NKPlatform/NkEnv.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"
#include "NKThreading/NkThread.h"

namespace nkentseu::converse {

	namespace antdetail {
		/// Efface un secret de la mémoire : les octets d'abord, la longueur ensuite.
		inline void Effacer(NkString &s) {
			char *d = const_cast<char *>(s.CStr());
			for (usize i = 0; i < s.Length(); ++i)
				d[i] = 0;
			s.Clear();
		}
		inline bool Blanc(char c) {
			return c == ' ' || c == '\t' || c == '\r' || c == '\n';
		}
		/// La première ligne non vide, sans ses blancs (au plus 200 caractères).
		inline NkString PremiereLigne(const NkString &s) {
			usize a = 0;
			while (a < s.Length() && Blanc(s.CStr()[a]))
				++a;
			usize b = a;
			while (b < s.Length() && s.CStr()[b] != '\n' && s.CStr()[b] != '\r')
				++b;
			NkString l = s.SubStr(a, b - a);
			return l.Length() > 200u ? l.SubStr(0, 200) : l;
		}
		/// Un jeton : une seule ligne, sans blanc, caractères imprimables, assez long.
		inline bool CommeUnJeton(const NkString &s) {
			if (s.Length() < 16u)
				return false;
			for (usize i = 0; i < s.Length(); ++i) {
				const uint8 c = static_cast<uint8>(s.CStr()[i]);
				if (c <= 32u || c >= 127u)
					return false;
			}
			return true;
		}
		/// Un message montrable : jamais une ligne qui ressemble à un jeton (un message a des espaces).
		inline NkString Montrable(const NkString &sortie) {
			const NkString l = PremiereLigne(sortie);
			return l.Contains(" ") ? l : NkString();
		}
		inline bool ApacheAnt(const NkString &s) {
			return s.Contains("Buildfile") || s.Contains("build.xml") || s.Contains("Apache Ant");
		}

		/// La commande de « ant », entre guillemets. `etat` : 2 introuvable, 3 un autre outil porte ce nom.
		inline bool Resoudre(NkString &cmd, uint8 &etat, NkString &pourquoi) {
			const char *faux = env::GetEnvVar("NK_ANT");
			if (faux != nullptr && faux[0] != 0) {
				if (!NkFile::Exists(faux)) {
					etat = 2u;
					pourquoi = NkString("NK_ANT ne désigne aucun fichier : ") + faux;
					return false;
				}
				cmd = NkString("\"") + faux + "\"";
				return true;
			}
			const char *path = env::GetEnvVar("PATH");
			const NkString p(path ? path : "");
#if defined(_WIN32)
			const char sep = ';';
			const char *noms[3] = {"ant.exe", "ant.bat", "ant.cmd"};
			const int32 nNoms = 3;
#else
			const char sep = ':';
			const char *noms[1] = {"ant"};
			const int32 nNoms = 1;
#endif
			bool apache = false;
			usize a = 0;
			while (a <= p.Length() && !p.Empty()) {
				usize f = p.Find(sep, a);
				if (f == NkString::npos)
					f = p.Length();
				NkString d = p.SubStr(a, f - a);
				a = f + 1;
				if (d.Length() >= 2u && d.CStr()[0] == '"' && d.CStr()[d.Length() - 1] == '"')
					d = d.SubStr(1, d.Length() - 2);
				if (d.Empty())
					continue;
				for (int32 k = 0; k < nNoms; ++k) {
					const NkString c = d + "/" + noms[k];
					if (!NkFile::Exists(c.CStr()))
						continue;
					if (k == 0) {
						cmd = NkString("\"") + c + "\"";
						return true;
					}
					apache = true; // un script « ant » sous Windows : l'outil Java, jamais lancé
				}
			}
			etat = apache ? 3u : 2u;
			pourquoi = apache ? NkString("seul Apache Ant (« ant.bat ») est dans le PATH") : NkString("« ant » est introuvable dans le PATH");
			return false;
		}

		/// L'état de « ant auth login » lancé sur un clic : 0 en cours, 1 fini, 2 échec, 3 rien.
		struct Connexion {
				NkAtomicInt32 etat{3};
				threading::NkMutex verrou;
				NkString commande, message;
				threading::NkThread *fil = nullptr;
		};
		inline Connexion &C() {
			static Connexion c;
			return c;
		}
	} // namespace antdetail

	/// Service du kit (NkAiConnexionServices::antJeton) : un jeton court de la console, par « ant ». Rend 0 prêt (`jeton`),
	/// 1 pas connecté (ou plus connecté), 2 « ant » introuvable, 3 un autre outil porte ce nom (Apache Ant), 4 aucun lanceur.
	/// `jeton` est à effacer par l'appelant dès qu'il a servi ; il ne passe par aucun fichier.
	inline uint8 NkAntJeton(NkString &jeton, NkString &pourquoi) {
		antdetail::Effacer(jeton);
		NkString cmd;
		uint8 etat = 2u;
		if (!antdetail::Resoudre(cmd, etat, pourquoi))
			return etat;
		NkLanceurEntree f = NkConverseLanceurApp();
		if (!f) {
			pourquoi = "cette application ne sait pas lancer un outil (aucun lanceur posé)";
			return 4u;
		}
		NkString sortie;
		int32 code = -1;
		if (!f(cmd + " auth print-credentials --access-token", "", 0u, sortie, code)) {
			pourquoi = "« ant » n'a pas pu être lancé";
			return 2u;
		}
		NkString t = sortie;
		while (!t.Empty() && antdetail::Blanc(t.CStr()[t.Length() - 1]))
			t.PopBack();
		usize a = 0;
		while (a < t.Length() && antdetail::Blanc(t.CStr()[a]))
			++a;
		NkString s = t.SubStr(a);
		antdetail::Effacer(t);
		uint8 r = 1u;
		if (antdetail::ApacheAnt(s)) {
			r = 3u;
			pourquoi = "ce « ant » est Apache Ant, l'outil Java du même nom";
		} else if (code == 9009 || code == 127) {
			r = 2u;
			pourquoi = "« ant » est introuvable";
		} else if (code == 0 && antdetail::CommeUnJeton(s)) {
			jeton = s;
			r = 0u;
		} else {
			const NkString m = antdetail::Montrable(s);
			pourquoi = m.Empty() ? NkString::Format("« ant » n'a rendu aucun jeton (code %d)", code) : m;
		}
		antdetail::Effacer(s);
		antdetail::Effacer(sortie);
		return r;
	}

	/// Service du kit (NkAiConnexionServices::antConnexion) : APRÈS le clic, « ant auth login » est lancé sans être attendu
	/// (« ant » ouvre le navigateur ; l'utilisateur valide). Une seule fois à la fois. Faux, avec la raison, s'il ne part pas.
	inline bool NkAntConnexion(NkString &pourquoi) {
		antdetail::Connexion &c = antdetail::C();
		if (c.etat.Load() == 0)
			return true; // déjà en cours : la même page attend
		NkString cmd;
		uint8 etat = 2u;
		if (!antdetail::Resoudre(cmd, etat, pourquoi))
			return false;
		if (!NkConverseLanceurApp()) {
			pourquoi = "cette application ne sait pas lancer un outil (aucun lanceur posé)";
			return false;
		}
		if (c.fil != nullptr) { // la tentative d'avant est finie (son état n'est plus 0)
			c.fil->Join();
			delete c.fil;
			c.fil = nullptr;
		}
		c.commande = cmd + " auth login";
		c.etat.Store(0);
		c.fil = new threading::NkThread([](void *) {
			antdetail::Connexion &k = antdetail::C();
			NkString sortie;
			int32 code = -1;
			NkLanceurEntree f = NkConverseLanceurApp();
			const bool parti = f != nullptr && f(k.commande, "", 0u, sortie, code);
			{
				threading::NkLockGuard g(k.verrou);
				k.message = !parti ? NkString("« ant » n'a pas pu être lancé")
								   : (code == 0 ? NkString() : (antdetail::Montrable(sortie).Empty() ? NkString::Format("code %d", code)
																									  : antdetail::Montrable(sortie)));
			}
			antdetail::Effacer(sortie);
			k.etat.Store(parti && code == 0 ? 1 : 2);
		});
		return true;
	}

	/// Service du kit (NkAiConnexionServices::antConnexionSonder) : 0 en cours, 1 fini, 2 échec (`pourquoi`), 3 rien en cours.
	/// Une fin n'est rendue qu'une fois.
	inline uint8 NkAntConnexionSonder(NkString &pourquoi) {
		antdetail::Connexion &c = antdetail::C();
		const int32 s = c.etat.Load();
		if (s == 1 || s == 2) {
			{
				threading::NkLockGuard g(c.verrou);
				pourquoi = c.message;
			}
			c.etat.Store(3);
			return static_cast<uint8>(s);
		}
		return s == 0 ? 0u : 3u;
	}

} // namespace nkentseu::converse
