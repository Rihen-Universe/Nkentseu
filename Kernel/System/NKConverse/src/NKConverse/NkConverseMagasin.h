#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkConverseMagasin.h — LE MAGASIN DE MODÈLES, CONNU DE TOUTES NOS APPLICATIONS (19/12/2026, ilyana-partout-1).
//
// LA DEMANDE (Rodolf, 19/12/2026 02:48) : « [Ilyana] integrer par defaut dans tout nos applications. et nos
// applications doivent avoir un moyent a eux de trouver nos agent soit depuis un dossier partager ou pas. » puis
// « un peu comme l;e fait ollama ».
//
// CE QUE CE FICHIER DONNE (sans réseau, sans la carte graphique)
//   1. OÙ CHERCHER, dans cet ordre (le premier `nom:etiquette` trouvé gagne) :
//      a. le magasin de l'utilisateur, le seul où l'on écrit : `NK_IA_MODELES`, sinon `<home>/.nkentseu/modeles`
//         (Windows, Linux et macOS : le même chemin sous le dossier personnel, comme `~/.ollama/models`) ;
//      b. les dossiers EN PLUS, en lecture : `NK_IA_MODELES_PLUS` (séparés par `;`) puis `<a>/dossiers.txt` (une
//         ligne par dossier) : un dossier PARTAGÉ, sur le réseau compris (`\\PC\partage\modeles`, `/Volumes/...`) ;
//      c. le kit portable : `<dossier de l'exécutable>/modeles` ;
//      d. Ollama, en lecture seule : `OLLAMA_MODELS`, sinon `<home>/.ollama/models` (ses manifestes JSON lus tels quels).
//   2. LE MANIFESTE, `<magasin>/manifestes/<nom>/<etiquette>`, au format texte de la maison (`cle = valeur`) : nom,
//      etiquette, format (gguf | adaptateur | points), architecture, base (le `nom:etiquette` du modèle de base d'un
//      adaptateur), licence, capacites, contexte, priorite, moteur, description, et une ligne par fichier :
//          fichier = <role> sha256:<hex> <taille> [<chemin externe>]
//   3. LES FICHIERS RANGÉS PAR EMPREINTE, comme Ollama : un fichier se cherche d'abord dans `blobs/sha256-<hex>` de
//      TOUS les magasins (les blobs d'Ollama compris : jamais deux copies des mêmes poids), sinon au chemin déclaré
//      (F:\Rihen_Modeles, un point d'entraînement) qui n'est jamais copié ni modifié. Absent ou de mauvaise taille :
//      le modèle est « incomplet », il se liste avec son motif et n'est jamais choisi.
//   4. LE DÉFAUT : `NK_IA_MODELE` > `defaut = ` de `<a>/reglages.txt` > le modèle complet de plus haute `priorite`
//      (> 0 ; Ilyana porte 100) > RIEN : l'application garde son modèle d'avant (qwen2.5...), rien ne casse.
//      (25/12/2026, ilyana-outils-1) UNE DEMANDE EXPLICITE ABSENTE N'EST JAMAIS REMPLACÉE EN SILENCE. Si la PREMIÈRE
//      demande écrite (NK_IA_MODELE, sinon `defaut = `) nomme un modèle introuvable ou incomplet (« ilyana:v3 » et le
//      disque E: débranché), le défaut rendu est CE NOM, et `pourquoi` commence par « REFUS » : l'application le
//      demande à son service, qui le refuse EN LE NOMMANT (404 « model "ilyana:v3" not found », NK_MODELE_ABSENT ;
//      NKIa : « REFUS : « ilyana:v3 » est introuvable »). Avant, on retombait sur le suivant (ilyana:latest, ou le
//      qwen2.5 de l'application) sans le dire. Le défaut IMPLICITE (la priorité) ne change pas : un modèle incomplet
//      y est sauté, car personne ne l'a demandé. Contre-épreuve : NK_IA_MAGASIN_MUTATION=demande-absente-repli.
//
// LE CONTRAT RESTE PAUVRE (le-contrat-pauvre-rend-le-modele-remplacable) : le magasin dit QUEL modèle et OÙ sont ses
// fichiers ; il ne sait pas les exécuter. Le moteur (`moteur = ollama | nkinfer`) est une donnée lue par qui exécute.
//
// Banc : tests/test_magasin.cpp. Contre-épreuves (NK_IA_MAGASIN_MUTATION) : sha-faux, sans-blobs, taille-ignoree,
// priorite-ignoree, dernier-gagne, sans-plus ; chacune doit rougir le banc.
// =============================================================================
#include "NKConverse/NkConverseEmpreinte.h"
#include "NKConverse/NkConverseJson.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkPath.h"
#include "NKPlatform/NkEnv.h"
// (19/12/2026, ilyana-partout-2) Le pid du service (service.txt) : windows.h passe par NkConverse.h, qui tient l'ordre
// winsock2.h puis windows.h une seule fois pour tout le module.
#include "NKConverse/NkConverse.h"
#if !defined(_WIN32)
	#include <errno.h>
	#include <signal.h>
	#include <sys/types.h>
	#include <unistd.h>
#endif

namespace nkentseu::converse {

	// ═══════════════════════════════════════════════════════════════════════
	//  LES DOSSIERS DU MAGASIN
	// ═══════════════════════════════════════════════════════════════════════
	enum class NkIaSourceMagasin : uint8 {
		NK_UTILISATEUR = 0, ///< le magasin de l'utilisateur (on y écrit)
		NK_PLUS,			///< un dossier en plus : partagé, réseau (lecture)
		NK_PORTABLE,		///< à côté de l'exécutable (kit portable, lecture)
		NK_OLLAMA			///< le magasin d'Ollama (lecture seule, ses manifestes JSON)
	};

	inline const char *NkIaSourceMagasinNom(NkIaSourceMagasin s) {
		switch (s) {
			case NkIaSourceMagasin::NK_UTILISATEUR: return "utilisateur";
			case NkIaSourceMagasin::NK_PLUS: return "partagé";
			case NkIaSourceMagasin::NK_PORTABLE: return "portable";
			case NkIaSourceMagasin::NK_OLLAMA: return "ollama";
		}
		return "?";
	}

	struct NkIaDossierMagasin {
			NkString chemin;
			NkIaSourceMagasin source = NkIaSourceMagasin::NK_UTILISATEUR;
			bool existe = false;
	};

	namespace magasindetail {
		inline NkString Env(const char *nom) {
			const char *v = env::GetEnvVar(nom);
			return (v && *v) ? NkString(v) : NkString();
		}
		inline bool Mutation(const char *nom) {
			const char *v = env::GetEnvVar("NK_IA_MAGASIN_MUTATION");
			return v && NkString(v) == nom;
		}
		inline bool Blanc(char c) {
			return c == ' ' || c == '\t' || c == '\r' || c == '\n';
		}
		inline NkString Rogner(const NkString &s) {
			const char *p = s.CStr();
			usize n = static_cast<usize>(s.Length());
			usize d = 0;
			while (d < n && Blanc(p[d]))
				++d;
			while (n > d && Blanc(p[n - 1]))
				--n;
			return s.SubStr(static_cast<NkString::SizeType>(d), static_cast<NkString::SizeType>(n - d));
		}
		inline NkString Joindre(const NkString &a, const char *b) {
			return (NkPath(a.CStr()) / b).ToString();
		}
		/// Pour comparer deux chemins : `/`, sans `/` final, minuscules (Windows ne distingue pas la casse).
		inline NkString Cle(const NkString &chemin) {
			NkString o;
			const char *p = chemin.CStr();
			for (usize i = 0; p[i]; ++i) {
				char c = p[i] == '\\' ? '/' : p[i];
				if (c >= 'A' && c <= 'Z')
					c = static_cast<char>(c - 'A' + 'a');
				o.Append(c);
			}
			while (o.Length() > 1 && o.EndsWith('/'))
				o.PopBack();
			return o;
		}
		inline NkString DernierMorceau(const NkString &chemin) {
			const char *p = chemin.CStr();
			usize n = static_cast<usize>(chemin.Length());
			while (n > 0 && (p[n - 1] == '/' || p[n - 1] == '\\'))
				--n;
			usize d = n;
			while (d > 0 && p[d - 1] != '/' && p[d - 1] != '\\')
				--d;
			return chemin.SubStr(static_cast<NkString::SizeType>(d), static_cast<NkString::SizeType>(n - d));
		}
		inline bool LireEntier(const NkString &s, int64 &v) {
			const char *p = s.CStr();
			if (!*p)
				return false;
			bool moins = false;
			if (*p == '-') {
				moins = true;
				++p;
			}
			int64 r = 0;
			for (; *p; ++p) {
				if (*p < '0' || *p > '9')
					return false;
				r = r * 10 + static_cast<int64>(*p - '0');
			}
			v = moins ? -r : r;
			return true;
		}
		inline NkString Entier(int64 v) {
			char t[24];
			int32 i = 23;
			t[i] = '\0';
			const bool moins = v < 0;
			uint64 u = moins ? static_cast<uint64>(-v) : static_cast<uint64>(v);
			do {
				t[--i] = static_cast<char>('0' + static_cast<int32>(u % 10u));
				u /= 10u;
			} while (u != 0 && i > 1);
			if (moins)
				t[--i] = '-';
			return NkString(t + i);
		}
		/// Un nom ou une étiquette : [a-z0-9._-], non vide, sans `..`.
		inline bool NomSur(const NkString &s) {
			const char *p = s.CStr();
			if (!*p || s.Contains(".."))
				return false;
			for (; *p; ++p) {
				const char c = *p;
				if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-'))
					return false;
			}
			return true;
		}
		/// Les lignes d'un texte, rognées, sans les vides ni les commentaires `#`.
		inline void Lignes(const NkString &t, NkVector<NkString> &out) {
			out.Clear();
			NkString cur;
			const char *p = t.CStr();
			for (usize i = 0;; ++i) {
				const char c = p[i];
				if (c == '\n' || c == '\0') {
					const NkString l = Rogner(cur);
					if (!l.Empty() && !l.StartsWith('#'))
						out.PushBack(l);
					cur.Clear();
					if (c == '\0')
						break;
				} else {
					cur.Append(c);
				}
			}
		}
		inline void Ajouter(NkVector<NkIaDossierMagasin> &out, const NkString &chemin, NkIaSourceMagasin s) {
			const NkString c = Rogner(chemin);
			if (c.Empty())
				return;
			const NkString k = Cle(c);
			for (usize i = 0; i < out.Size(); ++i)
				if (Cle(out[i].chemin) == k)
					return;
			NkIaDossierMagasin d;
			d.chemin = c;
			d.source = s;
			d.existe = NkDirectory::Exists(c.CStr());
			out.PushBack(d);
		}
	} // namespace magasindetail

	/// Le magasin de l'utilisateur, le seul où l'on écrit.
	inline NkString NkIaMagasinUtilisateur() {
		const NkString e = magasindetail::Env("NK_IA_MODELES");
		if (!e.Empty())
			return e;
		return (NkDirectory::GetHomeDirectory() / ".nkentseu" / "modeles").ToString();
	}

	/// Le magasin d'Ollama (lecture seule).
	inline NkString NkIaMagasinOllama() {
		const NkString e = magasindetail::Env("OLLAMA_MODELS");
		if (!e.Empty())
			return e;
		return (NkDirectory::GetHomeDirectory() / ".ollama" / "models").ToString();
	}

	/// TOUS les dossiers, dans l'ordre de recherche, sans doublon (même chemin écrit deux fois = une fois).
	inline void NkIaMagasinDossiers(NkVector<NkIaDossierMagasin> &out) {
		using namespace magasindetail;
		out.Clear();
		const NkString u = NkIaMagasinUtilisateur();
		Ajouter(out, u, NkIaSourceMagasin::NK_UTILISATEUR);
		if (!Mutation("sans-plus")) {
			NkVector<NkString> plus;
			NkString e = Env("NK_IA_MODELES_PLUS");
			for (usize i = 0; i < static_cast<usize>(e.Length()); ++i)
				if (e[static_cast<NkString::SizeType>(i)] == ';')
					e[static_cast<NkString::SizeType>(i)] = '\n';
			Lignes(e, plus);
			for (usize i = 0; i < plus.Size(); ++i)
				Ajouter(out, plus[i], NkIaSourceMagasin::NK_PLUS);
			const NkString f = Joindre(u, "dossiers.txt");
			if (NkFile::Exists(f.CStr())) {
				Lignes(NkFile::ReadAllText(f.CStr()), plus);
				for (usize i = 0; i < plus.Size(); ++i)
					Ajouter(out, plus[i], NkIaSourceMagasin::NK_PLUS);
			}
		}
		Ajouter(out, Joindre(NkPath::GetExecutableDirectory().ToString(), "modeles"), NkIaSourceMagasin::NK_PORTABLE);
		Ajouter(out, NkIaMagasinOllama(), NkIaSourceMagasin::NK_OLLAMA);
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  LE MANIFESTE
	// ═══════════════════════════════════════════════════════════════════════
	struct NkIaFichierModele {
			NkString role;		///< « poids », « adaptateur », « vision », « licence »...
			NkString empreinte; ///< 64 chiffres hexadécimaux (SHA-256), vide = non calculée
			int64 taille = 0;	///< octets ; 0 = non vérifiée
			NkString chemin;	///< le chemin DÉCLARÉ (externe, lu seulement) ; vide = seulement dans les blobs
			NkString resolu;	///< où il a été TROUVÉ (blob ou chemin déclaré) ; vide = absent
			bool present = false;
	};

	struct NkIaModele {
			NkString nom;
			NkString etiquette = NkString("latest");
			NkString format;	   ///< gguf | adaptateur | points
			NkString architecture; ///< gemma4, qwen2...
			NkString base;		   ///< adaptateur : le `nom:etiquette` de sa base
			NkString licence;
			NkString capacites; ///< « discuter, outils, raisonner, francais »
			NkString moteur;	///< ollama | nkinfer : qui sait l'exécuter
			NkString description;
			int32 contexte = 0;
			int32 priorite = 0; ///< > 0 : candidat au défaut ; la plus haute gagne
			NkVector<NkIaFichierModele> fichiers;
			// Rempli par la recherche :
			NkString manifeste; ///< le fichier du manifeste
			NkString magasin;	///< le dossier du magasin où il a été trouvé
			NkIaSourceMagasin source = NkIaSourceMagasin::NK_UTILISATEUR;
			bool complet = false;
			NkString motif; ///< pourquoi il est incomplet

			NkString NomComplet() const {
				return nom + ":" + etiquette;
			}
			const NkIaFichierModele *Fichier(const char *role) const {
				for (usize i = 0; i < fichiers.Size(); ++i)
					if (fichiers[i].role == role)
						return &fichiers[i];
				return nullptr;
			}
	};

	/// « ilyana » -> (ilyana, latest) ; « ilyana:bolt-e4b » -> (ilyana, bolt-e4b). Minuscules.
	inline void NkIaNomEtiquette(const char *s, NkString &nom, NkString &etiquette) {
		NkString t;
		for (const char *p = s ? s : ""; *p; ++p) {
			char c = *p;
			if (c >= 'A' && c <= 'Z')
				c = static_cast<char>(c - 'A' + 'a');
			t.Append(c);
		}
		t = magasindetail::Rogner(t);
		const NkString::SizeType d = t.RFind(NkStringView(":"));
		// Un `:` dans un chemin Windows (« C:/x ») n'est pas une étiquette : on ne coupe qu'après un nom sans `/`.
		if (d != NkString::npos && t.Find('/', d) == NkString::npos) {
			nom = t.SubStr(0, d);
			etiquette = t.SubStr(d + 1);
		} else {
			nom = t;
			etiquette = NkString("latest");
		}
		if (etiquette.Empty())
			etiquette = NkString("latest");
	}

	/// Lit un manifeste (le texte). Faux, avec l'erreur, s'il manque le nom ou si une ligne `fichier` est fausse.
	inline bool NkIaLireManifeste(const NkString &texte, NkIaModele &m, NkString &erreur) {
		using namespace magasindetail;
		m = NkIaModele();
		erreur = NkString();
		NkVector<NkString> lignes;
		Lignes(texte, lignes);
		for (usize i = 0; i < lignes.Size(); ++i) {
			const NkString &l = lignes[i];
			const NkString::SizeType eg = l.Find('=');
			if (eg == NkString::npos)
				continue;
			const NkString cle = Rogner(l.SubStr(0, eg));
			const NkString val = Rogner(l.SubStr(eg + 1));
			int64 n = 0;
			if (cle == "nom")
				m.nom = val;
			else if (cle == "etiquette")
				m.etiquette = val;
			else if (cle == "format")
				m.format = val;
			else if (cle == "architecture")
				m.architecture = val;
			else if (cle == "base")
				m.base = val;
			else if (cle == "licence")
				m.licence = val;
			else if (cle == "capacites")
				m.capacites = val;
			else if (cle == "moteur")
				m.moteur = val;
			else if (cle == "description")
				m.description = val;
			else if (cle == "contexte" && LireEntier(val, n))
				m.contexte = static_cast<int32>(n);
			else if (cle == "priorite" && LireEntier(val, n))
				m.priorite = static_cast<int32>(n);
			else if (cle == "fichier") {
				// <role> sha256:<hex> <taille> [<chemin, espaces permis>]
				NkIaFichierModele f;
				NkString morceaux[3];
				NkString::SizeType p = 0;
				for (int32 k = 0; k < 3; ++k) {
					while (p < val.Length() && Blanc(val[p]))
						++p;
					const NkString::SizeType d = p;
					while (p < val.Length() && !Blanc(val[p]))
						++p;
					morceaux[k] = val.SubStr(d, p - d);
				}
				f.role = morceaux[0];
				if (!morceaux[1].StartsWith("sha256:") || !LireEntier(morceaux[2], f.taille) || f.role.Empty()) {
					erreur = NkString("ligne fichier illisible : « ") + val + " »";
					return false;
				}
				f.empreinte = morceaux[1].SubStr(7);
				if (f.empreinte == "-")
					f.empreinte = NkString();
				f.chemin = Rogner(val.SubStr(p));
				m.fichiers.PushBack(f);
			}
		}
		if (m.nom.Empty() || !NomSur(m.nom) || !NomSur(m.etiquette)) {
			erreur = NkString("nom ou étiquette absent ou non sûr ([a-z0-9._-])");
			return false;
		}
		return true;
	}

	/// Écrit un manifeste (le texte).
	inline NkString NkIaEcrireManifeste(const NkIaModele &m) {
		using namespace magasindetail;
		NkString t("# Manifeste de modèle Nkentseu, version 1 (NkConverseMagasin.h)\n");
		auto ligne = [&t](const char *cle, const NkString &v) {
			if (v.Empty())
				return;
			t.Append(cle);
			t.Append(" = ");
			t.Append(v);
			t.Append("\n");
		};
		ligne("nom", m.nom);
		ligne("etiquette", m.etiquette);
		ligne("format", m.format);
		ligne("architecture", m.architecture);
		ligne("base", m.base);
		ligne("licence", m.licence);
		ligne("capacites", m.capacites);
		ligne("moteur", m.moteur);
		ligne("description", m.description);
		if (m.contexte > 0)
			ligne("contexte", Entier(m.contexte));
		if (m.priorite != 0)
			ligne("priorite", Entier(m.priorite));
		for (usize i = 0; i < m.fichiers.Size(); ++i) {
			const NkIaFichierModele &f = m.fichiers[i];
			NkString v = f.role + " sha256:" + (f.empreinte.Empty() ? NkString("-") : f.empreinte) + " " + Entier(f.taille);
			if (!f.chemin.Empty())
				v = v + " " + f.chemin;
			ligne("fichier", v);
		}
		return t;
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  LA RECHERCHE
	// ═══════════════════════════════════════════════════════════════════════
	namespace magasindetail {
		inline bool Deja(const NkVector<NkIaModele> &ms, const NkIaModele &m, usize &ou) {
			for (usize i = 0; i < ms.Size(); ++i)
				if (ms[i].nom == m.nom && ms[i].etiquette == m.etiquette) {
					ou = i;
					return true;
				}
			return false;
		}
		/// Range un modèle trouvé : le premier gagne (contre-épreuve dernier-gagne : le dernier remplace).
		inline void Ranger(NkVector<NkIaModele> &ms, const NkIaModele &m) {
			usize ou = 0;
			if (!Deja(ms, m, ou))
				ms.PushBack(m);
			else if (Mutation("dernier-gagne"))
				ms[ou] = m;
		}
		inline void LireNosManifestes(const NkIaDossierMagasin &d, NkVector<NkIaModele> &ms) {
			const NkString racine = Joindre(d.chemin, "manifestes");
			if (!NkDirectory::Exists(racine.CStr()))
				return;
			const NkVector<NkString> noms = NkDirectory::GetDirectories(racine.CStr());
			for (usize i = 0; i < noms.Size(); ++i) {
				const NkVector<NkString> etiquettes = NkDirectory::GetFiles(noms[i].CStr());
				for (usize j = 0; j < etiquettes.Size(); ++j) {
					if (DernierMorceau(etiquettes[j]).StartsWith('.'))
						continue;
					NkIaModele m;
					NkString err;
					if (!NkIaLireManifeste(NkFile::ReadAllText(etiquettes[j].CStr()), m, err))
						continue;
					m.manifeste = etiquettes[j];
					m.magasin = d.chemin;
					m.source = d.source;
					Ranger(ms, m);
				}
			}
		}
		inline const char *RoleOllama(const NkString &type) {
			if (type == "application/vnd.ollama.image.model")
				return "poids";
			if (type == "application/vnd.ollama.image.projector")
				return "vision";
			if (type == "application/vnd.ollama.image.adapter")
				return "adaptateur";
			if (type == "application/vnd.ollama.image.license")
				return "licence";
			return nullptr;
		}
		/// Les manifestes JSON d'Ollama : manifests/<hôte>/<espace>/<modèle>/<étiquette>. Lus, jamais écrits.
		inline void LireOllama(const NkIaDossierMagasin &d, NkVector<NkIaModele> &ms) {
			const NkString racine = Joindre(d.chemin, "manifests");
			if (!NkDirectory::Exists(racine.CStr()))
				return;
			const NkVector<NkString> hotes = NkDirectory::GetDirectories(racine.CStr());
			for (usize h = 0; h < hotes.Size(); ++h) {
				const NkString hote = DernierMorceau(hotes[h]);
				const NkVector<NkString> espaces = NkDirectory::GetDirectories(hotes[h].CStr());
				for (usize e = 0; e < espaces.Size(); ++e) {
					const NkString espace = DernierMorceau(espaces[e]);
					const NkVector<NkString> modeles = NkDirectory::GetDirectories(espaces[e].CStr());
					for (usize k = 0; k < modeles.Size(); ++k) {
						const NkVector<NkString> etiquettes = NkDirectory::GetFiles(modeles[k].CStr());
						for (usize t = 0; t < etiquettes.Size(); ++t) {
							NkJsonDoc j;
							if (!j.Lire(NkFile::ReadAllText(etiquettes[t].CStr())))
								continue;
							const int32 couches = j.Membre(j.Racine(), "layers");
							if (!j.EstTableau(couches))
								continue;
							NkIaModele m;
							NkString prefixe;
							if (hote != "registry.ollama.ai")
								prefixe = hote + "/" + espace + "/";
							else if (espace != "library")
								prefixe = espace + "/";
							m.nom = prefixe + DernierMorceau(modeles[k]);
							m.etiquette = DernierMorceau(etiquettes[t]);
							m.format = NkString("gguf");
							m.moteur = NkString("ollama");
							m.capacites = NkString("discuter");
							for (uint32 c = 0; c < j.Taille(couches); ++c) {
								const int32 couche = j.Element(couches, c);
								const char *role = RoleOllama(j.Texte(j.Membre(couche, "mediaType")));
								if (!role)
									continue;
								NkIaFichierModele f;
								f.role = NkString(role);
								const NkString dg = j.Texte(j.Membre(couche, "digest"));
								f.empreinte = dg.StartsWith("sha256:") ? dg.SubStr(7) : NkString();
								f.taille = static_cast<int64>(j.Nombre(j.Membre(couche, "size")));
								m.fichiers.PushBack(f);
								if (f.role == "vision")
									m.capacites = NkString("discuter, vision");
							}
							m.manifeste = etiquettes[t];
							m.magasin = d.chemin;
							m.source = d.source;
							Ranger(ms, m);
						}
					}
				}
			}
		}
		/// Où est ce fichier ? D'abord dans les blobs de TOUS les magasins (par empreinte), puis au chemin déclaré.
		inline void Resoudre(NkIaFichierModele &f, const NkVector<NkIaDossierMagasin> &ds) {
			f.resolu = NkString();
			f.present = false;
			if (!f.empreinte.Empty() && !Mutation("sans-blobs"))
				for (usize i = 0; i < ds.Size() && f.resolu.Empty(); ++i) {
					if (!ds[i].existe)
						continue;
					const NkString b = Joindre(Joindre(ds[i].chemin, "blobs"), (NkString("sha256-") + f.empreinte).CStr());
					if (NkFile::Exists(b.CStr()))
						f.resolu = b;
				}
			if (f.resolu.Empty() && !f.chemin.Empty() && NkFile::Exists(f.chemin.CStr()))
				f.resolu = f.chemin;
			if (f.resolu.Empty())
				return;
			if (f.taille > 0 && !Mutation("taille-ignoree") && NkFile::GetFileSize(f.resolu.CStr()) != f.taille)
				return;
			f.present = true;
		}
	} // namespace magasindetail

	/// Dit si ce modèle est utilisable : tous ses fichiers présents, à la bonne taille ; un adaptateur a sa base.
	inline void NkIaResoudreModeles(NkVector<NkIaModele> &ms, const NkVector<NkIaDossierMagasin> &ds) {
		using namespace magasindetail;
		for (usize i = 0; i < ms.Size(); ++i) {
			NkIaModele &m = ms[i];
			m.complet = !m.fichiers.Empty();
			m.motif = m.fichiers.Empty() ? NkString("aucun fichier déclaré") : NkString();
			for (usize k = 0; k < m.fichiers.Size(); ++k) {
				NkIaFichierModele &f = m.fichiers[k];
				Resoudre(f, ds);
				if (!f.present && m.complet) {
					m.complet = false;
					m.motif = f.resolu.Empty() ? NkString("fichier « ") + f.role + " » introuvable"
											   : NkString("fichier « ") + f.role + " » de mauvaise taille (" + f.resolu + ")";
				}
			}
		}
		// Un adaptateur sans sa base complète n'est pas utilisable.
		for (usize i = 0; i < ms.Size(); ++i) {
			NkIaModele &m = ms[i];
			if (!m.complet || m.format != "adaptateur")
				continue;
			NkString bn, be;
			NkIaNomEtiquette(m.base.CStr(), bn, be);
			bool ok = false;
			for (usize k = 0; k < ms.Size(); ++k)
				if (k != i && ms[k].nom == bn && ms[k].etiquette == be && ms[k].complet)
					ok = true;
			if (!ok) {
				m.complet = false;
				m.motif = NkString("sa base « ") + m.base + " » est absente ou incomplète";
			}
		}
	}

	/// TOUS les modèles trouvés, dans l'ordre des dossiers (le premier `nom:etiquette` gagne), résolus.
	inline void NkIaChercherModeles(NkVector<NkIaModele> &out, NkVector<NkIaDossierMagasin> *dossiers = nullptr) {
		using namespace magasindetail;
		out.Clear();
		NkVector<NkIaDossierMagasin> ds;
		NkIaMagasinDossiers(ds);
		for (usize i = 0; i < ds.Size(); ++i) {
			if (!ds[i].existe)
				continue;
			if (ds[i].source == NkIaSourceMagasin::NK_OLLAMA)
				LireOllama(ds[i], out);
			else
				LireNosManifestes(ds[i], out);
		}
		NkIaResoudreModeles(out, ds);
		if (dossiers)
			*dossiers = ds;
	}

	/// L'indice du modèle `nom[:etiquette]`, ou -1.
	inline int32 NkIaTrouverModele(const NkVector<NkIaModele> &ms, const char *nom) {
		NkString n, e;
		NkIaNomEtiquette(nom, n, e);
		for (usize i = 0; i < ms.Size(); ++i)
			if (ms[i].nom == n && ms[i].etiquette == e)
				return static_cast<int32>(i);
		return -1;
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  LE DÉFAUT
	// ═══════════════════════════════════════════════════════════════════════
	/// (19/12/2026, ilyana-partout-2) La valeur de `<cle> = ` dans `<fichier>` (texte maison `cle = valeur`, `#` en tête
	/// de ligne = commentaire), vide si le fichier ou la clé manque. La PREMIÈRE occurrence gagne.
	inline NkString NkIaLireValeur(const NkString &fichier, const char *cle) {
		using namespace magasindetail;
		if (!NkFile::Exists(fichier.CStr()))
			return NkString();
		NkVector<NkString> lignes;
		Lignes(NkFile::ReadAllText(fichier.CStr()), lignes);
		for (usize i = 0; i < lignes.Size(); ++i) {
			const NkString::SizeType eg = lignes[i].Find('=');
			if (eg != NkString::npos && Rogner(lignes[i].SubStr(0, eg)) == cle)
				return Rogner(lignes[i].SubStr(eg + 1));
		}
		return NkString();
	}

	/// (19/12/2026, ilyana-partout-2) Un réglage du magasin : `<cle> = ` de `<magasin utilisateur>/reglages.txt`
	/// (« defaut », « moteur.nkinfer », « moteur.nkinfer.format »...).
	inline NkString NkIaReglageMagasin(const char *cle) {
		return NkIaLireValeur(magasindetail::Joindre(NkIaMagasinUtilisateur(), "reglages.txt"), cle);
	}

	/// Le `defaut = ` de `<magasin utilisateur>/reglages.txt`, vide s'il n'y en a pas.
	/// (19/12/2026, ilyana-partout-2) Par NkIaReglageMagasin : la même lecture, partagée (rien ne change pour « defaut »).
	inline NkString NkIaDefautReglage() {
		return NkIaReglageMagasin("defaut");
	}

	/// Le modèle par défaut (`nom:etiquette`), ou VIDE : l'application garde alors le sien. `pourquoi` dit d'où il vient.
	inline NkString NkIaModeleParDefaut(const NkVector<NkIaModele> &ms, NkString *pourquoi = nullptr) {
		using namespace magasindetail;
		NkString note;
		const NkString demandes[2] = {Env("NK_IA_MODELE"), NkIaDefautReglage()};
		const char *origines[2] = {"NK_IA_MODELE", "reglages.txt"};
		for (int32 k = 0; k < 2; ++k) {
			if (demandes[k].Empty())
				continue;
			const int32 i = NkIaTrouverModele(ms, demandes[k].CStr());
			if (i >= 0 && ms[static_cast<usize>(i)].complet) {
				if (pourquoi)
					*pourquoi = NkString("choisi par ") + origines[k] + note;
				return ms[static_cast<usize>(i)].NomComplet();
			}
			// (25/12/2026, ilyana-outils-1) LA DEMANDE ABSENTE EST RENDUE, NOMMÉE, jamais remplacée par la suivante
			// (voir l'en-tête, point 4). L'ancien chemin (on notait, puis on retombait sur la demande suivante ou la
			// priorité) reste ci-dessous, seulement sous la contre-épreuve « demande-absente-repli ».
			if (!Mutation("demande-absente-repli")) {
				if (pourquoi) {
					*pourquoi = NkString("REFUS : « ") + demandes[k] + " », demandé par " + origines[k] + ", est " +
								(i < 0 ? NkString("introuvable dans le magasin")
									   : NkString("incomplet (") + ms[static_cast<usize>(i)].motif + ")") +
								" ; aucun autre modèle n'est pris à sa place";
				}
				return i >= 0 ? ms[static_cast<usize>(i)].NomComplet() : demandes[k];
			}
			note = note + " (" + origines[k] + " demande « " + demandes[k] + " », " +
				   (i < 0 ? "introuvable" : "incomplet") + ")";
		}
		int32 meilleur = -1;
		for (usize i = 0; i < ms.Size(); ++i) {
			if (!ms[i].complet)
				continue;
			if (Mutation("priorite-ignoree")) {
				meilleur = static_cast<int32>(i);
				break;
			}
			if (ms[i].priorite > 0 && (meilleur < 0 || ms[i].priorite > ms[static_cast<usize>(meilleur)].priorite))
				meilleur = static_cast<int32>(i);
		}
		if (meilleur >= 0) {
			if (pourquoi)
				*pourquoi = NkString("la plus haute priorité du magasin") + note;
			return ms[static_cast<usize>(meilleur)].NomComplet();
		}
		if (pourquoi)
			*pourquoi = NkString("aucun modèle du magasin n'est désigné : l'application garde le sien") + note;
		return NkString();
	}

	/// Raccourci pour une application : cherche, puis rend le défaut (vide = garder le sien).
	inline NkString NkIaModeleParDefautDuMagasin(NkString *pourquoi = nullptr) {
		NkVector<NkIaModele> ms;
		NkIaChercherModeles(ms);
		return NkIaModeleParDefaut(ms, pourquoi);
	}

	/// (25/12/2026, ilyana-outils-1) Le défaut rendu par NkIaModeleParDefaut est-il une DEMANDE ABSENTE (introuvable,
	/// ou incomplet) ? Ses lecteurs ne l'indexent alors pas comme un modèle du magasin : ils le demandent tel quel à
	/// un service, qui le refuse en le nommant. `index` reçoit sa place (-1 : introuvable).
	inline bool NkIaRequestedModelMissing(const NkVector<NkIaModele> &ms, const NkString &name, int32 &index) {
		index = name.Empty() ? -1 : NkIaTrouverModele(ms, name.CStr());
		return !name.Empty() && (index < 0 || !ms[static_cast<usize>(index)].complet);
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  DÉCLARER, CHOISIR (les seules écritures : dans le magasin de l'utilisateur)
	// ═══════════════════════════════════════════════════════════════════════
	/// Écrit le manifeste de `m` dans `magasin`. Chaque fichier qui a un chemin et pas d'empreinte est LU (jamais
	/// copié, jamais modifié) pour son empreinte et sa taille. Un manifeste qui existait est rangé, pas écrasé :
	/// `manifestes_anciens/<nom>/<etiquette>.<n>`.
	inline bool NkIaDeclarerModele(NkIaModele &m, const NkString &magasin, NkString &erreur) {
		using namespace magasindetail;
		erreur = NkString();
		if (!NomSur(m.nom) || !NomSur(m.etiquette)) {
			erreur = NkString("nom ou étiquette non sûr ([a-z0-9._-]) : « ") + m.NomComplet() + " »";
			return false;
		}
		if (m.fichiers.Empty()) {
			erreur = NkString("aucun fichier");
			return false;
		}
		for (usize i = 0; i < m.fichiers.Size(); ++i) {
			NkIaFichierModele &f = m.fichiers[i];
			if (f.chemin.Empty())
				continue;
			if (!NkFile::Exists(f.chemin.CStr())) {
				erreur = NkString("introuvable : ") + f.chemin;
				return false;
			}
			if (f.empreinte.Empty()) {
				int64 lus = 0;
				if (!NkSha256Fichier(f.chemin.CStr(), f.empreinte, lus)) {
					erreur = NkString("illisible : ") + f.chemin;
					return false;
				}
				f.taille = lus;
			} else if (f.taille == 0) {
				f.taille = NkFile::GetFileSize(f.chemin.CStr());
			}
		}
		const NkString dossier = Joindre(Joindre(magasin, "manifestes"), m.nom.CStr());
		if (!NkDirectory::Exists(dossier.CStr()) && !NkDirectory::CreateRecursive(dossier.CStr())) {
			erreur = NkString("dossier non créé : ") + dossier;
			return false;
		}
		const NkString f = Joindre(dossier, m.etiquette.CStr());
		if (NkFile::Exists(f.CStr())) {
			const NkString anciens = Joindre(Joindre(magasin, "manifestes_anciens"), m.nom.CStr());
			(void)NkDirectory::CreateRecursive(anciens.CStr());
			int32 n = 1;
			NkString dest;
			do {
				dest = Joindre(anciens, (m.etiquette + "." + Entier(n)).CStr());
				++n;
			} while (NkFile::Exists(dest.CStr()) && n < 100000);
			if (!NkFile::Move(f.CStr(), dest.CStr())) {
				erreur = NkString("l'ancien manifeste n'a pas pu être rangé : ") + f;
				return false;
			}
		}
		if (!NkFile::WriteAllText(f.CStr(), NkIaEcrireManifeste(m).CStr())) {
			erreur = NkString("manifeste non écrit : ") + f;
			return false;
		}
		m.manifeste = f;
		m.magasin = magasin;
		return true;
	}

	/// Écrit `defaut = <nom>` dans `<magasin utilisateur>/reglages.txt` (les autres lignes sont gardées).
	inline bool NkIaEcrireDefaut(const NkString &nom) {
		using namespace magasindetail;
		const NkString u = NkIaMagasinUtilisateur();
		if (!NkDirectory::Exists(u.CStr()) && !NkDirectory::CreateRecursive(u.CStr()))
			return false;
		const NkString f = Joindre(u, "reglages.txt");
		NkString t;
		if (NkFile::Exists(f.CStr())) {
			const NkString avant = NkFile::ReadAllText(f.CStr());
			NkString cur;
			const char *p = avant.CStr();
			for (usize i = 0;; ++i) {
				const char c = p[i];
				if (c == '\n' || c == '\0') {
					const NkString l = Rogner(cur);
					const NkString::SizeType eg = l.Find('=');
					const bool ancienDefaut = eg != NkString::npos && Rogner(l.SubStr(0, eg)) == "defaut";
					if (!l.Empty() && !ancienDefaut)
						t = t + l + "\n";
					cur.Clear();
					if (c == '\0')
						break;
				} else {
					cur.Append(c);
				}
			}
		} else {
			t = NkString("# Réglages du magasin de modèles Nkentseu (NkConverseMagasin.h)\n");
		}
		t = t + "defaut = " + nom + "\n";
		return NkFile::WriteAllText(f.CStr(), t.CStr());
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  (19/12/2026, ilyana-partout-2) LE FICHIER DU SERVICE : service.txt
	// ═══════════════════════════════════════════════════════════════════════
	/// Le numéro du processus courant (NKIa servir l'écrit dans service.txt).
	inline uint32 NkIaPidCourant() {
#if defined(_WIN32)
		return static_cast<uint32>(GetCurrentProcessId());
#else
		return static_cast<uint32>(getpid());
#endif
	}

	/// Vrai si le processus `pid` tourne encore. Un service.txt laissé par un service TUÉ (qui n'a pas pu l'effacer)
	/// porte un pid mort : les applications l'ignorent, au lieu d'activer « nos-modeles » sur un service absent.
	/// Contre-épreuve : NK_IA_MAGASIN_MUTATION=pid-ignore (tout pid passe pour vivant).
	inline bool NkIaProcessusVivant(uint32 pid) {
		if (magasindetail::Mutation("pid-ignore"))
			return true;
		if (pid == 0u)
			return false;
#if defined(_WIN32)
		HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, static_cast<DWORD>(pid));
		if (!h)
			return GetLastError() == ERROR_ACCESS_DENIED; // il existe, mais appartient à un autre compte
		DWORD code = 0;
		const BOOL lu = GetExitCodeProcess(h, &code);
		CloseHandle(h);
		return lu && code == STILL_ACTIVE;
#else
		return kill(static_cast<pid_t>(pid), 0) == 0 || errno == EPERM;
#endif
	}

	/// Le chemin de `<magasin utilisateur>/service.txt`.
	inline NkString NkIaFichierService() {
		return magasindetail::Joindre(NkIaMagasinUtilisateur(), "service.txt");
	}

	/// Lit service.txt : `adresse = http://127.0.0.1:<port>` et `pid = <n>` (0 si la ligne manque). Faux sans fichier.
	inline bool NkIaLireFichierService(NkString &adresse, uint32 &pid) {
		const NkString f = NkIaFichierService();
		adresse = NkString();
		pid = 0u;
		if (!NkFile::Exists(f.CStr()))
			return false;
		adresse = NkIaLireValeur(f, "adresse");
		int64 p = 0;
		if (magasindetail::LireEntier(NkIaLireValeur(f, "pid"), p) && p > 0)
			pid = static_cast<uint32>(p);
		return true;
	}

} // namespace nkentseu::converse
