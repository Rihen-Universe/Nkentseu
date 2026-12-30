#pragma once

#ifndef __NKENTSEU_NKCONVERSE_NKCONVERSEANT_H__
#define __NKENTSEU_NKCONVERSE_NKCONVERSEANT_H__
// -----------------------------------------------------------------------------
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// @File    Kernel/System/NKConverse/src/NKConverse/NkConverseAnt.h
// @Brief   LA CONSOLE D'ANTHROPIC PAR SON OUTIL OFFICIEL « ant » (22/12/2026).
// @License Proprietary - All Rights Reserved (see LICENSE)
//
// Rodolf (22/12, 13:22) : « on peux se connecter que ce soit avec la cles ou avec un sign in un peu comme le fais
// claude ». CE QUI EST PERMIS (documentation d'Anthropic, lue par le coordinateur le 22/12 :
// code.claude.com/docs/en/legal-and-compliance) : la connexion au compte de la CONSOLE (facturé au compte de
// l'utilisateur) par l'outil officiel « ant ». JAMAIS la connexion d'un abonnement : aucun jeton de session n'est
// recueilli, gardé ni relayé ici.
//
// LE CHEMIN :
//   - l'utilisateur lance « ant auth login » lui-même, ou sur SON clic (NkAntConnection) : « ant » ouvre le navigateur,
//   il valide ;
//   - l'application demande, à chaque envoi, un jeton court : « ant auth print-credentials --access-token » (NkAntToken
//   ;
//     « ant » le rafraîchit lui-même s'il le faut) et l'envoie en « Authorization: Bearer » (jamais en « x-api-key ») ;
//   - le jeton passe par un TUYAU (le lanceur posé par l'application : NKEditorKit/Services/NkProcessusAvecEntree, sans
//     fenêtre) : jamais par un fichier, jamais dans un journal ; qui le reçoit l'efface (octets à zéro) après usage.
// L'EXÉCUTABLE : « ant.exe » trouvé dans le PATH (Windows) ; un « ant.bat » ou « ant.cmd » seul est Apache Ant, l'outil
// Java du même nom (Anthropic le signale lui-même) : il n'est JAMAIS lancé. Ailleurs, « ant » dans le PATH ; une sortie
// d'Apache Ant (« Buildfile », « build.xml ») est reconnue et dite. Banc : NK_ANT désigne un FAUX « ant » (un script du
// banc), jamais le vrai. Rien n'est installé : absent, la fenêtre le dit et montre sa page d'installation officielle
// (NkAiConnexionPageAnt du kit). Rien n'est lancé au démarrage : chaque fonction part d'un geste (le clic dans la
// fenêtre, l'envoi d'un message).
// -----------------------------------------------------------------------------

/**
 * @file NkConverseAnt.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La console d'Anthropic par son outil officiel « ant » : jeton court et connexion, après un geste de
 * l'utilisateur.
 * @ingroup ConverseModule
 */

#include "NKConverse/NkConverseMcp.h" // NkConverseAppLauncher : le lanceur posé par l'application
#include "NKCore/NkAtomic.h"
#include "NKFileSystem/NkFile.h"
#include "NKPlatform/NkEnv.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"
#include "NKThreading/NkThread.h"

namespace nkentseu::converse {

	namespace antdetail {
		/**
		 * @fn Clear
		 * @brief Efface un secret de la mémoire : les octets d'abord (mis à zéro), la longueur ensuite.
		 * @param s la chaîne à effacer.
		 */
		inline void Clear(NkString &s) {
			char *d = const_cast<char *>(s.CStr());
			for (usize i = 0; i < s.Length(); ++i)
				d[i] = 0;
			s.Clear();
		}

		/**
		 * @fn IsBlank
		 * @brief Dit si un caractère est un blanc (espace, tabulation, retour chariot, saut de ligne).
		 * @param c le caractère.
		 * @return true pour un blanc.
		 */
		inline bool IsBlank(char c) {
			return c == ' ' || c == '\t' || c == '\r' || c == '\n';
		}

		/**
		 * @fn FirstLine
		 * @brief La première ligne non vide d'un texte, sans ses blancs de tête, coupée à 200 caractères.
		 * @param s le texte.
		 * @return la ligne.
		 */
		inline NkString FirstLine(const NkString &s) {
			usize a = 0;
			while (a < s.Length() && IsBlank(s.CStr()[a]))
				++a;
			usize b = a;
			while (b < s.Length() && s.CStr()[b] != '\n' && s.CStr()[b] != '\r')
				++b;
			NkString l = s.SubStr(a, b - a);
			return l.Length() > 200u ? l.SubStr(0, 200) : l;
		}

		/**
		 * @fn LooksLikeToken
		 * @brief Dit si un texte a l'allure d'un jeton : 16 caractères au moins, tous imprimables, sans blanc.
		 * @param s le texte à tester.
		 * @return true s'il ressemble à un jeton.
		 */
		inline bool LooksLikeToken(const NkString &s) {
			if (s.Length() < 16u)
				return false;
			for (usize i = 0; i < s.Length(); ++i) {
				const uint8 c = static_cast<uint8>(s.CStr()[i]);
				if (c <= 32u || c >= 127u)
					return false;
			}
			return true;
		}

		/**
		 * @fn Showable
		 * @brief La première ligne d'une sortie si elle peut s'afficher : jamais une ligne qui ressemble à un jeton.
		 * @param output la sortie de l'outil.
		 * @return la ligne si elle contient un espace (un message), sinon une chaîne vide.
		 */
		inline NkString Showable(const NkString &output) {
			const NkString l = FirstLine(output);
			return l.Contains(" ") ? l : NkString();
		}

		/**
		 * @fn ApacheAnt
		 * @brief Dit si une sortie vient d'Apache Ant, l'outil de construction Java qui porte le même nom.
		 * @param s la sortie à examiner.
		 * @return true si elle cite « Buildfile », « build.xml » ou « Apache Ant ».
		 */
		inline bool ApacheAnt(const NkString &s) {
			return s.Contains("Buildfile") || s.Contains("build.xml") || s.Contains("Apache Ant");
		}

		/**
		 * @fn Resolve
		 * @brief Trouve la commande « ant » : NK_ANT d'abord, sinon le PATH.
		 * @param cmd reçoit le chemin de l'outil, entre guillemets.
		 * @param state en cas d'échec, reçoit 2 (introuvable) ou 3 (un autre outil porte ce nom).
		 * @param why en cas d'échec, la raison.
		 * @return true si l'outil est trouvé.
		 */
		inline bool Resolve(NkString &cmd, uint8 &state, NkString &why) {
			const char *fake = env::GetEnvVar("NK_ANT");
			if (fake != nullptr && fake[0] != 0) {
				if (!NkFile::Exists(fake)) {
					state = 2u;
					why = NkString("NK_ANT ne désigne aucun fichier : ") + fake;
					return false;
				}
				cmd = NkString("\"") + fake + "\"";
				return true;
			}
			const char *path = env::GetEnvVar("PATH");
			const NkString p(path ? path : "");
#if defined(_WIN32)
			const char sep = ';';
			const char *names[3] = {"ant.exe", "ant.bat", "ant.cmd"};
			const int32 nNames = 3;
#else
			const char sep = ':';
			const char *names[1] = {"ant"};
			const int32 nNames = 1;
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
				for (int32 k = 0; k < nNames; ++k) {
					const NkString c = d + "/" + names[k];
					if (!NkFile::Exists(c.CStr()))
						continue;
					if (k == 0) {
						cmd = NkString("\"") + c + "\"";
						return true;
					}
					apache = true; // un script « ant » sous Windows : l'outil Java, jamais lancé
				}
			}
			state = apache ? 3u : 2u;
			why = apache ? NkString("seul Apache Ant (« ant.bat ») est dans le PATH")
						 : NkString("« ant » est introuvable dans le PATH");
			return false;
		}

		/**
		 * @struct Connection
		 * @brief L'état de « ant auth login » lancé sur un clic : 0 en cours, 1 fini, 2 échec, 3 rien.
		 */
		struct NkAntConnectionState {
				NkAtomicInt32 state{3};
				threading::NkMutex lock;
				NkString command, message;
				threading::NkThread *thread = nullptr;
		};

		/**
		 * @fn C
		 * @brief L'état unique de la connexion en cours par « ant auth login ».
		 * @return une référence vers l'instance unique.
		 */
		inline NkAntConnectionState &C() {
			static NkAntConnectionState c;
			return c;
		}
	} // namespace antdetail

	/**
	 * @fn NkAntToken
	 * @brief Demande à « ant » un jeton court de la console Anthropic (service NkAiConnexionServices::antJeton du
	 *        kit).
	 * @param token vidé, puis reçoit le jeton quand tout va bien ; l'appelant l'efface dès qu'il a servi.
	 * @param why en cas d'échec, la raison.
	 * @return 0 prêt, 1 pas connecté (ou plus connecté), 2 « ant » introuvable, 3 un autre outil porte ce nom, 4
	 *         aucun lanceur.
	 * @note Le jeton ne passe par aucun fichier.
	 */
	inline uint8 NkAntToken(NkString &token, NkString &why) {
		antdetail::Clear(token);
		NkString cmd;
		uint8 state = 2u;
		if (!antdetail::Resolve(cmd, state, why))
			return state;
		NkLauncherEntry f = NkConverseAppLauncher();
		if (!f) {
			why = "cette application ne sait pas lancer un outil (aucun lanceur posé)";
			return 4u;
		}
		NkString output;
		int32 code = -1;
		if (!f(cmd + " auth print-credentials --access-token", "", 0u, output, code)) {
			why = "« ant » n'a pas pu être lancé";
			return 2u;
		}
		NkString t = output;
		while (!t.Empty() && antdetail::IsBlank(t.CStr()[t.Length() - 1]))
			t.PopBack();
		usize a = 0;
		while (a < t.Length() && antdetail::IsBlank(t.CStr()[a]))
			++a;
		NkString s = t.SubStr(a);
		antdetail::Clear(t);
		uint8 r = 1u;
		if (antdetail::ApacheAnt(s)) {
			r = 3u;
			why = "ce « ant » est Apache Ant, l'outil Java du même nom";
		} else if (code == 9009 || code == 127) {
			r = 2u;
			why = "« ant » est introuvable";
		} else if (code == 0 && antdetail::LooksLikeToken(s)) {
			token = s;
			r = 0u;
		} else {
			const NkString m = antdetail::Showable(s);
			why = m.Empty() ? NkString::Format("« ant » n'a rendu aucun jeton (code %d)", code) : m;
		}
		antdetail::Clear(s);
		antdetail::Clear(output);
		return r;
	}

	/**
	 * @fn NkAntConnection
	 * @brief Lance « ant auth login » sans l'attendre, après un clic de l'utilisateur (service antConnexion du kit).
	 * « ant » ouvre le navigateur et l'utilisateur valide ; une seule connexion à la fois.
	 * @param why en cas d'échec, la raison.
	 * @return true si la connexion est partie ou déjà en cours ; false si elle ne part pas.
	 */
	inline bool NkAntConnection(NkString &why) {
		antdetail::NkAntConnectionState &c = antdetail::C();
		if (c.state.Load() == 0)
			return true; // déjà en cours : la même page attend
		NkString cmd;
		uint8 state = 2u;
		if (!antdetail::Resolve(cmd, state, why))
			return false;
		if (!NkConverseAppLauncher()) {
			why = "cette application ne sait pas lancer un outil (aucun lanceur posé)";
			return false;
		}
		if (c.thread != nullptr) { // la tentative d'avant est finie (son état n'est plus 0)
			c.thread->Join();
			delete c.thread;
			c.thread = nullptr;
		}
		c.command = cmd + " auth login";
		c.state.Store(0);
		c.thread = new threading::NkThread([](void *) {
			antdetail::NkAntConnectionState &k = antdetail::C();
			NkString output;
			int32 code = -1;
			NkLauncherEntry f = NkConverseAppLauncher();
			const bool gone = f != nullptr && f(k.command, "", 0u, output, code);
			{
				threading::NkLockGuard g(k.lock);
				k.message = !gone
								? NkString("« ant » n'a pas pu être lancé")
								: (code == 0 ? NkString()
											 : (antdetail::Showable(output).Empty() ? NkString::Format("code %d", code)
																					: antdetail::Showable(output)));
			}
			antdetail::Clear(output);
			k.state.Store(gone && code == 0 ? 1 : 2);
		});
		return true;
	}

	/**
	 * @fn NkAntProbeConnection
	 * @brief Où en est la connexion lancée par NkAntConnection (service antConnexionSonder du kit).
	 * @param why reçoit le message de fin quand la connexion vient de finir ou d'échouer.
	 * @return 0 en cours, 1 finie, 2 échec, 3 rien en cours. Une fin n'est rendue qu'une fois.
	 */
	inline uint8 NkAntProbeConnection(NkString &why) {
		antdetail::NkAntConnectionState &c = antdetail::C();
		const int32 s = c.state.Load();
		if (s == 1 || s == 2) {
			{
				threading::NkLockGuard g(c.lock);
				why = c.message;
			}
			c.state.Store(3);
			return static_cast<uint8>(s);
		}
		return s == 0 ? 0u : 3u;
	}

} // namespace nkentseu::converse

#endif // __NKENTSEU_NKCONVERSE_NKCONVERSEANT_H__
