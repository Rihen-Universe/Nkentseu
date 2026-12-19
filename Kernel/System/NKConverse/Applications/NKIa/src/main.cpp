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
// Codes : 0 bien ; 1 commande mal formée ; 2 introuvable, incomplet ou empreinte fausse.
// La logique vit dans NKConverse/NkConverseMagasin.h (la même pour toutes nos applications) : ici, seulement la
// commande. Plus tard : `servir` (le service sur 127.0.0.1) et `executer` (le contrat NK_PROCESSUS).
// =============================================================================
#include "NKConverse/NkConverseMagasin.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#if defined(_WIN32)
#include <windows.h> // SetConsoleOutputCP : les accents s'affichent dans la console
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
	printf("NKIa : nos modèles, trouvés comme Ollama trouve les siens.\n"
		   "  NKIa liste | ou | montrer <nom> | declarer <nom> --fichier=<role>=<chemin> ... | defaut [<nom>] | verifier [<nom>]\n");
	return argc > 1 ? 1 : 0;
}
