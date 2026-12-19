// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKIa — LA COMMANDE DE NOS MODÈLES, comme `ollama` (19/12/2026, ilyana-partout-1).
//
//   NKIa liste                     les modèles trouvés, leur état et OÙ ils sont ; puis le défaut et pourquoi
//   NKIa ou                        les dossiers du magasin, dans l'ordre de recherche
//   NKIa montrer <nom>             le manifeste d'un modèle et ses fichiers résolus
//   NKIa declarer <nom[:etiquette]> --fichier=<role>=<chemin> [--fichier=...] [--format=gguf|adaptateur|points]
//        [--base=nom:etiquette] [--architecture=] [--licence=] [--capacites=] [--moteur=ollama|nkinfer]
//        [--priorite=N] [--contexte=N] [--description=] [--magasin=<dossier>]
//                                  écrit le manifeste ; LIT les fichiers pour leur empreinte, ne les copie JAMAIS
//   NKIa defaut [<nom>]            dit le défaut ; avec un nom, l'écrit dans reglages.txt
//   NKIa verifier [<nom>]          relit chaque fichier et compare son empreinte au manifeste
//
// (19/12/2026, ilyana-partout-2) LE SERVICE ET LE REPLI :
//   NKIa servir [--port=N] [--moteur=essai] [--duree=S]
//                                  le service sur 127.0.0.1:11488 (NK_IA_SERVICE_PORT), protocole d'Ollama ; écrit
//                                  service.txt, l'efface à l'arrêt (Ctrl+C, NKIa arreter, --duree)
//   NKIa arreter                   demande l'arrêt au service (service.stop) et attend qu'il ait effacé service.txt
//   NKIa lancer                    lance `NKIa servir` détaché s'il ne tourne pas (ce que fait une application)
//   NKIa executer --invite F --sortie F [--modele=X] [--tokens=N] [--contexte=N] [--moteur=essai] [--lancer]
//   NKIa --invite F --sortie F --modele=X ...      (la même chose : le contrat NK_PROCESSUS de nos applications)
//                                  la réponse dans F : par le service s'il tourne, sinon le magasin est lu ICI et le
//                                  moteur appelé ici (le repli). --moteur=essai ou NK_IA_MOTEUR=essai : le moteur
//                                  d'essai, aucun modèle chargé (les bancs).
// Codes : 0 bien ; 1 commande mal formée ; 2 introuvable, incomplet ou empreinte fausse.
// La logique vit dans NKConverse/NkConverseMagasin.h et NkConverseService.h (la même pour toutes nos applications) :
// ici, seulement la commande.
// =============================================================================
#include "NKConverse/NkConverseMagasin.h"
#include "NKConverse/NkConverseService.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#if defined(_WIN32)
#include <windows.h> // SetConsoleOutputCP : les accents s'affichent dans la console
#else
#include <signal.h> // (ilyana-partout-2) Ctrl+C arrête proprement NKIa servir
#endif

using namespace nkentseu;
using namespace nkentseu::converse;

namespace {
	const char *Option(int argc, char **argv, const char *cle) {
		const usize n = strlen(cle);
		for (int i = 2; i < argc; ++i)
			if (strncmp(argv[i], cle, n) == 0 && argv[i][n] == '=')
				return argv[i] + n + 1;
		return nullptr;
	}
	const char *Argument(int argc, char **argv) {
		for (int i = 2; i < argc; ++i)
			if (strncmp(argv[i], "--", 2) != 0)
				return argv[i];
		return nullptr;
	}
	NkString Taille(int64 o) {
		if (o <= 0)
			return NkString("?");
		const char *u = "o";
		int64 d = 1;
		if (o >= 1024LL * 1024 * 1024) {
			u = "Gio";
			d = 1024LL * 1024 * 1024;
		} else if (o >= 1024LL * 1024) {
			u = "Mio";
			d = 1024LL * 1024;
		} else if (o >= 1024) {
			u = "Kio";
			d = 1024;
		}
		char t[48];
		const int64 dixiemes = (o * 10) / d;
		snprintf(t, sizeof(t), "%lld,%lld %s", static_cast<long long>(dixiemes / 10), static_cast<long long>(dixiemes % 10), u);
		return NkString(t);
	}
	int64 TailleTotale(const NkIaModele &m) {
		int64 s = 0;
		for (usize i = 0; i < m.fichiers.Size(); ++i)
			s += m.fichiers[i].taille;
		return s;
	}
	/// Le fichier principal (poids, sinon adaptateur, sinon le premier) : c'est lui que « OÙ » montre.
	const NkIaFichierModele *Principal(const NkIaModele &m) {
		const NkIaFichierModele *f = m.Fichier("poids");
		if (!f)
			f = m.Fichier("adaptateur");
		if (!f && !m.fichiers.Empty())
			f = &m.fichiers[0];
		return f;
	}

	int Liste() {
		NkVector<NkIaModele> ms;
		NkIaChercherModeles(ms);
		printf("%-34s %-11s %-8s %-12s %-10s %s\n", "NOM", "FORMAT", "MOTEUR", "SOURCE", "TAILLE", "ÉTAT ET OÙ");
		for (usize i = 0; i < ms.Size(); ++i) {
			const NkIaModele &m = ms[i];
			const NkIaFichierModele *f = Principal(m);
			printf("%-34s %-11s %-8s %-12s %-10s %s%s\n", m.NomComplet().CStr(), m.format.CStr(),
				   m.moteur.Empty() ? "-" : m.moteur.CStr(), NkIaSourceMagasinNom(m.source), Taille(TailleTotale(m)).CStr(),
				   m.complet ? "complet : " : "INCOMPLET : ",
				   m.complet ? (f ? f->resolu.CStr() : "") : m.motif.CStr());
		}
		NkString pourquoi;
		const NkString d = NkIaModeleParDefaut(ms, &pourquoi);
		printf("\n%d modèle(s). Défaut : %s (%s)\n", static_cast<int>(ms.Size()), d.Empty() ? "aucun" : d.CStr(), pourquoi.CStr());
		return 0;
	}

	int Ou() {
		NkVector<NkIaDossierMagasin> ds;
		NkIaMagasinDossiers(ds);
		for (usize i = 0; i < ds.Size(); ++i)
			printf("%d. %-12s %-8s %s\n", static_cast<int>(i + 1), NkIaSourceMagasinNom(ds[i].source),
				   ds[i].existe ? "présent" : "absent", ds[i].chemin.CStr());
		printf("\nVariables : NK_IA_MODELES (le magasin de l'utilisateur), NK_IA_MODELES_PLUS (dossiers en plus, séparés par ;),\n"
			   "OLLAMA_MODELS, NK_IA_MODELE (le défaut). Fichiers : dossiers.txt et reglages.txt dans le magasin de l'utilisateur.\n");
		// (19/12/2026, ilyana-partout-2) le service, et la commande du repli
		const NkString s = NkIaServiceAdresse();
		printf("\nService : %s\nCommande NKIa (repli des applications) : %s\n", s.Empty() ? "aucun (NKIa servir)" : s.CStr(),
			   NkIaCommandeNKIa().Empty() ? "introuvable" : NkIaCommandeNKIa().CStr());
		return 0;
	}

	int Montrer(const char *nom) {
		NkVector<NkIaModele> ms;
		NkIaChercherModeles(ms);
		const int32 i = NkIaTrouverModele(ms, nom);
		if (i < 0) {
			fprintf(stderr, "REFUS : « %s » introuvable (NKIa liste)\n", nom);
			return 2;
		}
		const NkIaModele &m = ms[static_cast<usize>(i)];
		printf("%s\nmanifeste : %s\nsource : %s\nétat : %s%s\n\n", m.NomComplet().CStr(), m.manifeste.CStr(),
			   NkIaSourceMagasinNom(m.source), m.complet ? "complet" : "INCOMPLET : ", m.complet ? "" : m.motif.CStr());
		printf("%s\n", NkIaEcrireManifeste(m).CStr());
		for (usize k = 0; k < m.fichiers.Size(); ++k)
			printf("%-12s %s %s\n", m.fichiers[k].role.CStr(), m.fichiers[k].present ? "trouvé :" : "ABSENT ",
				   m.fichiers[k].resolu.Empty() ? m.fichiers[k].chemin.CStr() : m.fichiers[k].resolu.CStr());
		return m.complet ? 0 : 2;
	}

	int Declarer(int argc, char **argv) {
		const char *nom = Argument(argc, argv);
		if (!nom) {
			fprintf(stderr, "REFUS : NKIa declarer <nom[:etiquette]> --fichier=<role>=<chemin> ...\n");
			return 1;
		}
		NkIaModele m;
		NkIaNomEtiquette(nom, m.nom, m.etiquette);
		const char *v = nullptr;
		m.format = NkString((v = Option(argc, argv, "--format")) ? v : "gguf");
		if ((v = Option(argc, argv, "--base")))
			m.base = NkString(v);
		if ((v = Option(argc, argv, "--architecture")))
			m.architecture = NkString(v);
		if ((v = Option(argc, argv, "--licence")))
			m.licence = NkString(v);
		if ((v = Option(argc, argv, "--capacites")))
			m.capacites = NkString(v);
		if ((v = Option(argc, argv, "--moteur")))
			m.moteur = NkString(v);
		if ((v = Option(argc, argv, "--description")))
			m.description = NkString(v);
		if ((v = Option(argc, argv, "--priorite")))
			m.priorite = atoi(v);
		if ((v = Option(argc, argv, "--contexte")))
			m.contexte = atoi(v);
		for (int i = 2; i < argc; ++i) {
			if (strncmp(argv[i], "--fichier=", 10) != 0)
				continue;
			const char *r = argv[i] + 10;
			const char *eg = strchr(r, '=');
			if (!eg || eg == r) {
				fprintf(stderr, "REFUS : --fichier=<role>=<chemin> attendu, reçu « %s »\n", argv[i]);
				return 1;
			}
			NkIaFichierModele f;
			f.role = NkString(r).SubStr(0, static_cast<NkString::SizeType>(eg - r));
			f.chemin = NkString(eg + 1);
			m.fichiers.PushBack(f);
		}
		const NkString magasin = (v = Option(argc, argv, "--magasin")) ? NkString(v) : NkIaMagasinUtilisateur();
		printf("Lecture des fichiers pour leur empreinte (rien n'est copié)...\n");
		NkString err;
		if (!NkIaDeclarerModele(m, magasin, err)) {
			fprintf(stderr, "REFUS : %s\n", err.CStr());
			return 2;
		}
		printf("Déclaré : %s -> %s\n", m.NomComplet().CStr(), m.manifeste.CStr());
		for (usize k = 0; k < m.fichiers.Size(); ++k)
			printf("  %-12s sha256:%s %s\n", m.fichiers[k].role.CStr(), m.fichiers[k].empreinte.CStr(), Taille(m.fichiers[k].taille).CStr());
		return 0;
	}

	int Defaut(const char *nom) {
		if (nom) {
			NkVector<NkIaModele> ms;
			NkIaChercherModeles(ms);
			const int32 i = NkIaTrouverModele(ms, nom);
			if (i < 0 || !ms[static_cast<usize>(i)].complet) {
				fprintf(stderr, "REFUS : « %s » est %s : le défaut ne change pas\n", nom, i < 0 ? "introuvable" : "incomplet");
				return 2;
			}
			if (!NkIaEcrireDefaut(ms[static_cast<usize>(i)].NomComplet())) {
				fprintf(stderr, "REFUS : reglages.txt non écrit\n");
				return 2;
			}
		}
		NkString pourquoi;
		const NkString d = NkIaModeleParDefautDuMagasin(&pourquoi);
		printf("%s\n(%s)\n", d.Empty() ? "aucun" : d.CStr(), pourquoi.CStr());
		return 0;
	}

	int Verifier(const char *nom) {
		NkVector<NkIaModele> ms;
		NkIaChercherModeles(ms);
		int faux = 0, vus = 0;
		for (usize i = 0; i < ms.Size(); ++i) {
			const NkIaModele &m = ms[i];
			if (nom && NkIaTrouverModele(ms, nom) != static_cast<int32>(i))
				continue;
			for (usize k = 0; k < m.fichiers.Size(); ++k) {
				const NkIaFichierModele &f = m.fichiers[k];
				++vus;
				if (!f.present) {
					printf("ABSENT  %s %s\n", m.NomComplet().CStr(), f.role.CStr());
					++faux;
					continue;
				}
				NkString hex;
				int64 n = 0;
				const bool lu = NkSha256Fichier(f.resolu.CStr(), hex, n);
				const bool ok = lu && (f.empreinte.Empty() || hex == f.empreinte);
				printf("%s %s %s %s\n", ok ? "BON    " : "FAUX   ", m.NomComplet().CStr(), f.role.CStr(), f.resolu.CStr());
				if (!ok)
					++faux;
			}
		}
		if (nom && vus == 0) {
			fprintf(stderr, "REFUS : « %s » introuvable\n", nom);
			return 2;
		}
		printf("%d fichier(s), %d faux ou absent(s)\n", vus, faux);
		return faux == 0 ? 0 : 2;
	}

	// ═══ (19/12/2026, ilyana-partout-2) LE SERVICE ET LE REPLI ═══
	/// `--cle=valeur` ou `--cle valeur` (le gabarit NK_PROCESSUS écrit `--invite "F"`), à partir du premier argument.
	const char *Valeur(int argc, char **argv, const char *cle) {
		const usize n = strlen(cle);
		for (int i = 1; i < argc; ++i) {
			if (strncmp(argv[i], cle, n) != 0)
				continue;
			if (argv[i][n] == '=')
				return argv[i] + n + 1;
			if (argv[i][n] == '\0' && i + 1 < argc)
				return argv[i + 1];
		}
		return nullptr;
	}
	bool Present(int argc, char **argv, const char *cle) {
		for (int i = 1; i < argc; ++i)
			if (strcmp(argv[i], cle) == 0)
				return true;
		return false;
	}
	/// Le moteur d'essai est demandé (les bancs) : --moteur=essai ou NK_IA_MOTEUR=essai.
	bool EssaiDemande(int argc, char **argv) {
		const char *m = Valeur(argc, argv, "--moteur");
		const char *e = getenv("NK_IA_MOTEUR");
		return (m && strcmp(m, "essai") == 0) || (e && strcmp(e, "essai") == 0);
	}
	/// Les moteurs de cette commande : l'essai SEUL (bancs), ou le relais d'Ollama puis la commande de nkinfer.
	struct Moteurs {
			NkIaMoteurEssai essai;
			NkIaMoteurOllama ollama;
			NkIaMoteurCommande commande;
			void Poser(NkVector<NkIaMoteur *> &out, bool essaiSeul) {
				out.Clear();
				if (essaiSeul) {
					out.PushBack(&essai);
					return;
				}
				out.PushBack(&ollama);
				out.PushBack(&commande);
			}
	};

	NkAtomicBool gArret{false};
#if defined(_WIN32)
	BOOL WINAPI SurCtrl(DWORD) {
		gArret.Store(true);
		return TRUE;
	}
#else
	void SurSignal(int) {
		gArret.Store(true);
	}
#endif

	int Servir(int argc, char **argv) {
		Moteurs mo;
		NkIaService svc;
		const bool essai = EssaiDemande(argc, argv);
		mo.Poser(svc.moteurs, essai);
		const char *p = Valeur(argc, argv, "--port");
		if (!p)
			p = getenv("NK_IA_SERVICE_PORT");
		const int port = (p && *p) ? atoi(p) : static_cast<int>(NK_IA_SERVICE_PORT);
		if (port <= 0 || port > 65535) {
			fprintf(stderr, "REFUS : port « %s » hors de 1..65535\n", p ? p : "");
			return 1;
		}
		NkString err;
		if (!svc.Demarrer(static_cast<uint16>(port), err)) {
			fprintf(stderr, "REFUS : %s\n", err.CStr());
			return 2;
		}
		printf("NKIa sert sur %s (%s) ; service.txt : %s\n", svc.Adresse().CStr(),
			   essai ? "moteur d'essai, aucun modèle chargé" : "moteurs : ollama, commande", NkIaFichierService().CStr());
		NkVector<NkIaModele> ms;
		NkIaChercherModeles(ms);
		for (usize i = 0; i < ms.Size(); ++i) {
			const NkIaMoteur *m = ms[i].complet ? svc.Moteur(ms[i]) : nullptr;
			printf("  %-34s %s\n", ms[i].NomComplet().CStr(),
				   !ms[i].complet ? "INCOMPLET, non servi"
				   : m			  ? m->Nom()
								  : "aucun moteur ne sait le calculer (moteur.<nom> = ... dans reglages.txt)");
		}
		fflush(stdout);
#if defined(_WIN32)
		SetConsoleCtrlHandler(SurCtrl, TRUE);
#else
		signal(SIGINT, SurSignal);
		signal(SIGTERM, SurSignal);
#endif
		const char *du = Valeur(argc, argv, "--duree");
		const double duree = du ? atof(du) : 0.0;
		NkChrono h;
		while (!gArret.Load() && !svc.ArretDemande() && (duree <= 0.0 || h.Elapsed().ToSeconds() < duree))
			NkChrono::Sleep(static_cast<int64>(100));
		svc.Arreter();
		printf("NKIa arrêté (%u conversation(s)) ; service.txt effacé.\n", static_cast<unsigned>(svc.Conversations()));
		return 0;
	}

	int Arreter() {
		NkString a;
		uint32 pid = 0u;
		if (!NkIaLireFichierService(a, pid)) {
			printf("Aucun service ne tourne (pas de service.txt).\n");
			return 0;
		}
		if (pid != 0u && !NkIaProcessusVivant(pid)) {
			NkFile::Delete(NkIaFichierService().CStr());
			printf("Aucun service ne tourne : service.txt laissé par un service tué (pid %u), effacé.\n",
				   static_cast<unsigned>(pid));
			return 0;
		}
		const NkString stop = (NkPath(NkIaMagasinUtilisateur().CStr()) / "service.stop").ToString();
		if (!NkFile::WriteAllText(stop.CStr(), "arret demande par NKIa arreter\n")) {
			fprintf(stderr, "REFUS : %s non écrit\n", stop.CStr());
			return 2;
		}
		NkChrono h;
		// On attend que le fichier disparaisse, ou que le processus soit mort (un service tué en route n'efface rien).
		while (NkFile::Exists(NkIaFichierService().CStr()) && (pid == 0u || NkIaProcessusVivant(pid)) &&
			   h.Elapsed().ToSeconds() < 15.0)
			NkChrono::Sleep(static_cast<int64>(100));
		if (NkFile::Exists(NkIaFichierService().CStr()) && pid != 0u && !NkIaProcessusVivant(pid)) {
			NkFile::Delete(NkIaFichierService().CStr());
			printf("Service %s arrêté (pid %u) ; il avait laissé service.txt, effacé.\n", a.CStr(), static_cast<unsigned>(pid));
			return 0;
		}
		if (NkFile::Exists(NkIaFichierService().CStr())) {
			fprintf(stderr, "REFUS : le service %s (pid %u) ne s'est pas arrêté en 15 s\n", a.CStr(), static_cast<unsigned>(pid));
			return 2;
		}
		printf("Service %s arrêté.\n", a.CStr());
		return 0;
	}

	int Lancer() {
		NkString err;
		const NkString a = NkIaLancerService(err, 10000u);
		if (a.Empty()) {
			fprintf(stderr, "REFUS : %s\n", err.CStr());
			return 2;
		}
		printf("Service : %s\n", a.CStr());
		return 0;
	}

	int Executer(int argc, char **argv) {
		const char *invite = Valeur(argc, argv, "--invite"), *sortie = Valeur(argc, argv, "--sortie");
		if (!invite || !sortie) {
			fprintf(stderr, "REFUS : NKIa executer --invite <fichier> --sortie <fichier> [--modele=X]\n");
			return 1;
		}
		if (!NkFile::Exists(invite)) {
			fprintf(stderr, "REFUS : l'invite %s n'existe pas\n", invite);
			return 2;
		}
		const NkString texte = NkFile::ReadAllText(invite);
		if (NkFile::Exists(sortie))
			NkFile::Delete(sortie);
		const char *v = Valeur(argc, argv, "--modele");
		NkString nom = (v && *v) ? NkString(v) : NkString();
		if (nom.Empty())
			nom = NkIaModeleParDefautDuMagasin();
		if (nom.Empty()) {
			fprintf(stderr, "REFUS : aucun modèle demandé (--modele) et aucun défaut dans le magasin (NKIa defaut)\n");
			return 2;
		}
		NkIaDemandeService d;
		d.modele = nom;
		NkIaMessageService u;
		u.role = NkString("user");
		u.contenu = texte;
		d.messages.PushBack(u);
		if ((v = Valeur(argc, argv, "--tokens")))
			d.tokens = atoi(v);
		if ((v = Valeur(argc, argv, "--contexte")))
			d.contexte = atoi(v);
		// Température 0 par défaut, comme ia_verbe.py que NKIa remplace : une mesure ne mesure pas le hasard.
		v = Valeur(argc, argv, "--temperature");
		d.temperature = v ? static_cast<float32>(atof(v)) : 0.f;
		const bool essai = EssaiDemande(argc, argv);
		NkString rep, par;
		bool fait = false;
		// 1. Le service, s'il tourne (jamais pour le moteur d'essai : un banc ne touche pas un vrai service).
		NkString service = essai ? NkString() : NkIaServiceAdresse();
		if (service.Empty() && !essai && Present(argc, argv, "--lancer")) {
			NkString err;
			service = NkIaLancerService(err, 10000u);
			if (service.Empty())
				fprintf(stderr, "(service non lancé : %s ; repli)\n", err.CStr());
		}
		if (!service.Empty()) {
			NkReglagesFournisseur r;
			r.id = NkString("nos-modeles");
			r.genre = NkGenreFournisseur::NK_OLLAMA;
			r.adresse = service;
			r.modele = nom;
			if (d.contexte > 0)
				r.contexte = d.contexte;
			if (d.tokens > 0)
				r.sortieMax = d.tokens;
			r.temperature = d.temperature;
			NkRequeteIA q;
			NkMessageIA m;
			m.role = NkRoleIA::NK_UTILISATEUR;
			m.texte = texte;
			q.messages.PushBack(m);
			q.outilsNatifs = false;
			NkReponseIA rr;
			if (NkIaDiscuter(r, NkString(), q, rr, [](const NkString &) {})) {
				rep = rr.texte;
				par = NkString("par le service ") + service;
				fait = true;
			} else if (rr.diag != NkDiagIA::NK_SERVEUR_ABSENT) {
				fprintf(stderr, "REFUS : %s\n", rr.erreur.CStr());
				return 2;
			}
		}
		// 2. LE REPLI : le magasin lu ici, le moteur appelé ici.
		if (!fait) {
			Moteurs mo;
			NkVector<NkIaMoteur *> ls;
			mo.Poser(ls, essai);
			NkVector<NkIaModele> ms;
			NkIaChercherModeles(ms);
			const int32 i = NkIaTrouverModele(ms, nom.CStr());
			if (i < 0 || !ms[static_cast<usize>(i)].complet) {
				fprintf(stderr, "REFUS : « %s » est %s (NKIa liste)\n", nom.CStr(), i < 0 ? "introuvable" : "incomplet");
				return 2;
			}
			const NkIaModele &m = ms[static_cast<usize>(i)];
			NkIaMoteur *moteur = nullptr;
			for (usize k = 0; k < ls.Size() && !moteur; ++k)
				if (ls[k]->Sait(m))
					moteur = ls[k];
			if (!moteur) {
				fprintf(stderr, "REFUS : aucun moteur ne sait calculer « %s » (moteur = %s ; moteur.%s = ... dans reglages.txt)\n",
						nom.CStr(), m.moteur.CStr(), m.moteur.CStr());
				return 2;
			}
			NkString err;
			if (!moteur->Generer(m, d, [&](const NkString &t) { rep.Append(t); return true; }, err)) {
				fprintf(stderr, "REFUS : %s\n", err.CStr());
				return 2;
			}
			par = NkString("sans service, magasin lu par NKIa, moteur ") + moteur->Nom();
		}
		if (!NkFile::WriteAllText(sortie, rep.CStr())) {
			fprintf(stderr, "REFUS : la sortie %s n'a pas pu être écrite\n", sortie);
			return 2;
		}
		printf("%s -> %s (%s)\n", nom.CStr(), sortie, par.CStr());
		return 0;
	}
} // namespace

int main(int argc, char **argv) {
#if defined(_WIN32)
	SetConsoleOutputCP(65001u);
#endif
	const char *c = argc > 1 ? argv[1] : "";
	if (strcmp(c, "liste") == 0 || strcmp(c, "list") == 0)
		return Liste();
	if (strcmp(c, "ou") == 0)
		return Ou();
	if (strcmp(c, "montrer") == 0 || strcmp(c, "show") == 0) {
		const char *n = Argument(argc, argv);
		return n ? Montrer(n) : 1;
	}
	if (strcmp(c, "declarer") == 0)
		return Declarer(argc, argv);
	if (strcmp(c, "defaut") == 0)
		return Defaut(Argument(argc, argv));
	if (strcmp(c, "verifier") == 0)
		return Verifier(Argument(argc, argv));
	// (19/12/2026, ilyana-partout-2) le service et le repli
	if (strcmp(c, "servir") == 0 || strcmp(c, "serve") == 0)
		return Servir(argc, argv);
	if (strcmp(c, "arreter") == 0 || strcmp(c, "stop") == 0)
		return Arreter();
	if (strcmp(c, "lancer") == 0)
		return Lancer();
	if (strcmp(c, "gabarit") == 0) {
		// Ce que lancera une application à gabarit (NKCraft) : NkIaGabaritDuMagasin, tel quel. Vide : elle garde le sien.
		const char *t = Valeur(argc, argv, "--tokens");
		NkString m;
		const NkString g = NkIaGabaritDuMagasin(t ? atoi(t) : 0, &m);
		printf("%s\n", g.CStr());
		fprintf(stderr, "(défaut du magasin : %s)\n", m.Empty() ? "aucun" : m.CStr());
		return 0;
	}
	if (strcmp(c, "executer") == 0 || strcmp(c, "run") == 0 || (strncmp(c, "--", 2) == 0 && Valeur(argc, argv, "--invite")))
		return Executer(argc, argv);
	printf("NKIa : nos modèles, trouvés comme Ollama trouve les siens.\n"
		   "  NKIa liste | ou | montrer <nom> | declarer <nom> --fichier=<role>=<chemin> ... | defaut [<nom>] | verifier [<nom>]\n"
		   "  NKIa servir [--port=N] [--moteur=essai] | arreter | lancer | executer --invite F --sortie F [--modele=X]\n");
	return argc > 1 ? 1 : 0;
}
