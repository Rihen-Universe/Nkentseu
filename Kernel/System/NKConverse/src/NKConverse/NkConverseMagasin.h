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
//
// LE CONTRAT RESTE PAUVRE (le-contrat-pauvre-rend-le-modele-remplacable) : le magasin dit QUEL modèle et OÙ sont ses
// fichiers ; il ne sait pas les exécuter. Le moteur (`moteur = ollama | nkinfer`) est une donnée lue par qui exécute.
//
// Banc : tests/test_magasin.cpp. Contre-épreuves (NK_IA_MAGASIN_MUTATION) : sha-faux, sans-blobs, taille-ignoree,
// priorite-ignoree, dernier-gagne, sans-plus ; chacune doit rougir le banc.
// =============================================================================

/**
 * @file NkConverseMagasin.h
 * @brief Le magasin de modèles connu de toutes nos applications : dossiers, manifestes, modèle par défaut, service.txt.
 * @ingroup ConverseModule
 */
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
	/**
	 * @brief D'où vient un dossier du magasin de modèles : l'utilisateur (on y écrit), un dossier en plus, le kit
	 *        portable ou Ollama (lecture seule).
	 * @ingroup ConverseModule
	 */
	enum class NkIaSourceMagasin : uint8 {
		NK_UTILISATEUR = 0, ///< le magasin de l'utilisateur (on y écrit)
		NK_PLUS,			///< un dossier en plus : partagé, réseau (lecture)
		NK_PORTABLE,		///< à côté de l'exécutable (kit portable, lecture)
		NK_OLLAMA			///< le magasin d'Ollama (lecture seule, ses manifestes JSON)
	};

	/**
	 * @brief Le nom lisible d'une source du magasin.
	 * @param s la source.
	 * @return « utilisateur », « partagé », « portable », « ollama », ou « ? ».
	 */
	inline const char *NkIaSourceMagasinNom(NkIaSourceMagasin s) {
		switch (s) {
			case NkIaSourceMagasin::NK_UTILISATEUR: return "utilisateur";
			case NkIaSourceMagasin::NK_PLUS: return "partagé";
			case NkIaSourceMagasin::NK_PORTABLE: return "portable";
			case NkIaSourceMagasin::NK_OLLAMA: return "ollama";
		}
		return "?";
	}

	/**
	 * @brief Un dossier du magasin : son chemin, sa source, et s'il existe sur le disque.
	 * @ingroup ConverseModule
	 */
	struct NkIaDossierMagasin {
			NkString chemin;
			NkIaSourceMagasin source = NkIaSourceMagasin::NK_UTILISATEUR;
			bool existe = false;
	};

	namespace magasindetail {
		/**
		 * @brief La valeur d'une variable d'environnement.
		 * @param nom le nom de la variable.
		 * @return sa valeur, ou une chaîne vide si elle est absente ou vide.
		 */
		inline NkString Env(const char *nom) {
			const char *v = env::GetEnvVar(nom);
			return (v && *v) ? NkString(v) : NkString();
		}
		/**
		 * @brief Dit si une contre-épreuve du magasin est demandée (NK_IA_MAGASIN_MUTATION).
		 * @param nom le nom de la contre-épreuve.
		 * @return true si la variable vaut ce nom.
		 */
		inline bool Mutation(const char *nom) {
			const char *v = env::GetEnvVar("NK_IA_MAGASIN_MUTATION");
			return v && NkString(v) == nom;
		}
		/**
		 * @brief Dit si un caractère est un blanc (espace, tabulation, retour chariot, saut de ligne).
		 * @param c le caractère.
		 * @return true pour un blanc.
		 */
		inline bool Blanc(char c) {
			return c == ' ' || c == '\t' || c == '\r' || c == '\n';
		}
		/**
		 * @brief Retire les blancs au début et à la fin d'un texte.
		 * @param s le texte.
		 * @return le texte rogné.
		 */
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
		/**
		 * @brief Joint un chemin et un nom (NkPath).
		 * @param a le chemin.
		 * @param b le nom à ajouter.
		 * @return le chemin joint.
		 */
		inline NkString Joindre(const NkString &a, const char *b) {
			return (NkPath(a.CStr()) / b).ToString();
		}
		/**
		 * @brief La forme d'un chemin qui sert à comparer : « / » partout, sans « / » final, en minuscules.
		 * @param chemin le chemin.
		 * @return la clé de comparaison (Windows ne distingue pas la casse).
		 */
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
		/**
		 * @brief Le dernier élément d'un chemin, sans les séparateurs de fin.
		 * @param chemin le chemin.
		 * @return le dernier élément.
		 */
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
		/**
		 * @brief Lit un entier décimal, éventuellement négatif, sans aucun autre caractère.
		 * @param s le texte.
		 * @param v reçoit la valeur.
		 * @return false si le texte est vide ou contient autre chose que des chiffres.
		 */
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
		/**
		 * @brief Écrit un entier signé en décimal.
		 * @param v la valeur.
		 * @return le texte décimal de v.
		 */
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
		/**
		 * @brief Dit si un nom ou une étiquette est sûr : non vide, fait de [a-z0-9._-], sans « .. ».
		 * @param s le nom.
		 * @return true s'il est sûr.
		 */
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
		/**
		 * @brief Les lignes d'un texte, rognées, sans les lignes vides ni les commentaires « # ».
		 * @param t le texte.
		 * @param out vidé, puis reçoit les lignes.
		 */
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
		/**
		 * @brief Ajoute un dossier à la liste, sauf s'il y est déjà (même chemin, comparé par Cle).
		 * @param out la liste des dossiers.
		 * @param chemin le chemin du dossier (ignoré s'il est vide).
		 * @param s sa source.
		 */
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

	/**
	 * @brief Le magasin de l'utilisateur, le seul où l'on écrit : NK_IA_MODELES, sinon ~/.nkentseu/modeles.
	 * @return le chemin du dossier (il peut ne pas exister).
	 */
	inline NkString NkIaMagasinUtilisateur() {
		const NkString e = magasindetail::Env("NK_IA_MODELES");
		if (!e.Empty())
			return e;
		return (NkDirectory::GetHomeDirectory() / ".nkentseu" / "modeles").ToString();
	}

	/**
	 * @brief Le magasin d'Ollama, lu seulement : OLLAMA_MODELS, sinon ~/.ollama/models.
	 * @return le chemin du dossier.
	 */
	inline NkString NkIaMagasinOllama() {
		const NkString e = magasindetail::Env("OLLAMA_MODELS");
		if (!e.Empty())
			return e;
		return (NkDirectory::GetHomeDirectory() / ".ollama" / "models").ToString();
	}

	/**
	 * @brief Tous les dossiers du magasin, dans l'ordre de recherche et sans doublon.
	 * L'utilisateur ; les dossiers en plus (NK_IA_MODELES_PLUS séparés par « ; », puis dossiers.txt du magasin de
	 * l'utilisateur) ; « modeles » à côté de l'exécutable ; Ollama.
	 * @param out vidé, puis reçoit les dossiers.
	 */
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
	/**
	 * @brief Un fichier d'un modèle : son rôle (poids, adaptateur, vision, licence...), son empreinte, sa taille et
	 *        où il a été trouvé.
	 * @ingroup ConverseModule
	 */
	struct NkIaFichierModele {
			NkString role;		///< « poids », « adaptateur », « vision », « licence »...
			NkString empreinte; ///< 64 chiffres hexadécimaux (SHA-256), vide = non calculée
			int64 taille = 0;	///< octets ; 0 = non vérifiée
			NkString chemin;	///< le chemin DÉCLARÉ (externe, lu seulement) ; vide = seulement dans les blobs
			NkString resolu;	///< où il a été TROUVÉ (blob ou chemin déclaré) ; vide = absent
			bool present = false;
	};

	/**
	 * @brief Un modèle du magasin, tel que le décrit son manifeste, complété par la recherche (complet, motif,
	 *        dossier).
	 * @ingroup ConverseModule
	 */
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

			/**
			 * @brief Le nom complet du modèle : « nom:étiquette ».
			 * @return le nom complet.
			 */
			NkString NomComplet() const {
				return nom + ":" + etiquette;
			}
			/**
			 * @brief Le fichier du modèle qui a un rôle donné.
			 * @param role le rôle cherché (« poids », « adaptateur »...).
			 * @return le fichier, ou nullptr s'il n'y en a pas.
			 */
			const NkIaFichierModele *Fichier(const char *role) const {
				for (usize i = 0; i < fichiers.Size(); ++i)
					if (fichiers[i].role == role)
						return &fichiers[i];
				return nullptr;
			}
	};

	/**
	 * @brief Coupe un nom de modèle en nom et étiquette, en minuscules : « ilyana » donne (ilyana, latest).
	 * @param s le nom demandé (peut être nul).
	 * @param nom reçoit le nom.
	 * @param etiquette reçoit l'étiquette (« latest » s'il n'y en a pas).
	 * @note Un « : » suivi d'un « / » (un chemin Windows) n'est pas une étiquette.
	 */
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

	/**
	 * @brief Lit le texte d'un manifeste de modèle (lignes « clé = valeur »).
	 * @param texte le texte du manifeste.
	 * @param m reçoit le modèle (son contenu précédent est remplacé).
	 * @param erreur vidé, puis reçoit la raison d'un refus.
	 * @return false s'il manque le nom ou si une ligne « fichier » est fausse.
	 */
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

	/**
	 * @brief Écrit le texte du manifeste d'un modèle ; les champs vides ne sont pas écrits.
	 * @param m le modèle.
	 * @return le texte du manifeste.
	 */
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
		/**
		 * @brief Cherche un modèle de même nom et même étiquette dans une liste.
		 * @param ms la liste.
		 * @param m le modèle.
		 * @param ou reçoit son rang s'il y est.
		 * @return true s'il y est déjà.
		 */
		inline bool Deja(const NkVector<NkIaModele> &ms, const NkIaModele &m, usize &ou) {
			for (usize i = 0; i < ms.Size(); ++i)
				if (ms[i].nom == m.nom && ms[i].etiquette == m.etiquette) {
					ou = i;
					return true;
				}
			return false;
		}
		/**
		 * @brief Range un modèle trouvé : s'il y est déjà, le premier trouvé gagne.
		 * @param ms la liste des modèles.
		 * @param m le modèle trouvé.
		 * @note NK_IA_MAGASIN_MUTATION=dernier-gagne inverse la règle : c'est la contre-épreuve des bancs.
		 */
		inline void Ranger(NkVector<NkIaModele> &ms, const NkIaModele &m) {
			usize ou = 0;
			if (!Deja(ms, m, ou))
				ms.PushBack(m);
			else if (Mutation("dernier-gagne"))
				ms[ou] = m;
		}
		/**
		 * @brief Lit les manifestes d'un dossier du magasin (manifestes/<nom>/<étiquette>) et range les modèles.
		 * @param d le dossier du magasin.
		 * @param ms reçoit les modèles, à la suite.
		 */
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
		/**
		 * @brief Traduit un type de couche d'Ollama en rôle de fichier.
		 * @param type le type MIME de la couche.
		 * @return « poids », « vision », « adaptateur », « licence », ou nullptr pour un autre type.
		 */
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
		/**
		 * @brief Lit les manifestes JSON d'Ollama (manifests/<hôte>/<espace>/<modèle>/<étiquette>), sans jamais les
		 *        écrire.
		 * @param d le dossier du magasin d'Ollama.
		 * @param ms reçoit les modèles, à la suite.
		 */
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
		/**
		 * @brief Trouve un fichier de modèle : d'abord dans les blobs de tous les magasins (par empreinte), puis au
		 *        chemin déclaré.
		 * @param f le fichier ; resolu et present sont remplis.
		 * @param ds les dossiers du magasin.
		 */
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

	/**
	 * @brief Dit si chaque modèle est utilisable : tous ses fichiers présents, à la bonne taille, et la base d'un
	 *        adaptateur trouvée.
	 * @param ms les modèles ; complet et motif sont remplis.
	 * @param ds les dossiers du magasin.
	 */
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

	/**
	 * @brief Tous les modèles du magasin, dans l'ordre des dossiers (le premier « nom:étiquette » gagne), résolus.
	 * @param out vidé, puis reçoit les modèles.
	 * @param dossiers s'il n'est pas nul, reçoit les dossiers parcourus.
	 */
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

	/**
	 * @brief Cherche un modèle par son nom, avec ou sans étiquette.
	 * @param ms les modèles.
	 * @param nom « nom » ou « nom:étiquette ».
	 * @return son rang, ou -1.
	 */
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
	/**
	 * @brief Lit la valeur d'une clé dans un fichier « clé = valeur » (« # » en tête de ligne : commentaire).
	 * @param fichier le chemin du fichier.
	 * @param cle la clé.
	 * @return la valeur de la première occurrence, ou une chaîne vide si le fichier ou la clé manque.
	 */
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

	/**
	 * @brief Un réglage du magasin, lu dans reglages.txt du magasin de l'utilisateur (« defaut »,
	 *        « moteur.nkinfer »...).
	 * @param cle la clé du réglage.
	 * @return sa valeur, ou une chaîne vide.
	 */
	inline NkString NkIaReglageMagasin(const char *cle) {
		return NkIaLireValeur(magasindetail::Joindre(NkIaMagasinUtilisateur(), "reglages.txt"), cle);
	}

	/**
	 * @brief Le réglage « defaut » de reglages.txt.
	 * @return le nom du modèle par défaut écrit, ou une chaîne vide.
	 */
	inline NkString NkIaDefautReglage() {
		return NkIaReglageMagasin("defaut");
	}

	/**
	 * @brief Le modèle par défaut : NK_IA_MODELE, puis le réglage « defaut », puis la plus haute priorité du magasin.
	 * Un modèle demandé mais incomplet est sauté, et pourquoi le dit.
	 * @param ms les modèles du magasin.
	 * @param pourquoi s'il n'est pas nul, reçoit d'où vient le choix.
	 * @return « nom:étiquette », ou une chaîne vide : l'application garde alors le sien.
	 */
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

	/**
	 * @brief Raccourci pour une application : cherche les modèles, puis rend le défaut.
	 * @param pourquoi s'il n'est pas nul, reçoit d'où vient le choix.
	 * @return « nom:étiquette », ou une chaîne vide (l'application garde le sien).
	 */
	inline NkString NkIaModeleParDefautDuMagasin(NkString *pourquoi = nullptr) {
		NkVector<NkIaModele> ms;
		NkIaChercherModeles(ms);
		return NkIaModeleParDefaut(ms, pourquoi);
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  DÉCLARER, CHOISIR (les seules écritures : dans le magasin de l'utilisateur)
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @brief Déclare un modèle : écrit son manifeste dans un magasin.
	 * Un fichier qui a un chemin et pas d'empreinte est lu (jamais copié ni modifié) pour son empreinte et sa taille.
	 * Un manifeste qui existait est rangé dans manifestes_anciens/<nom>/<étiquette>.<n>, pas écrasé.
	 * @param m le modèle ; empreintes et tailles calculées y sont écrites.
	 * @param magasin le dossier du magasin où écrire.
	 * @param erreur vidé, puis reçoit la raison d'un refus (nom non sûr, aucun fichier, fichier illisible...).
	 * @return true si le manifeste est écrit.
	 */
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

	/**
	 * @brief Écrit « defaut = <nom> » dans reglages.txt du magasin de l'utilisateur ; les autres lignes sont gardées.
	 * @param nom le nom du modèle par défaut.
	 * @return false si le dossier ou le fichier ne peut pas être écrit.
	 */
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
	/**
	 * @brief Le numéro du processus courant (NKIa servir l'écrit dans service.txt).
	 * @return le pid.
	 */
	inline uint32 NkIaPidCourant() {
#if defined(_WIN32)
		return static_cast<uint32>(GetCurrentProcessId());
#else
		return static_cast<uint32>(getpid());
#endif
	}

	/**
	 * @brief Dit si un processus tourne encore.
	 * Un service.txt laissé par un service tué porte un pid mort : les applications l'ignorent.
	 * @param pid le numéro du processus.
	 * @return true s'il tourne (ou s'il existe sous un autre compte) ; false pour 0.
	 * @note NK_IA_MAGASIN_MUTATION=pid-ignore fait passer tout pid pour vivant : c'est la contre-épreuve des bancs.
	 */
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

	/**
	 * @brief Le chemin de service.txt, dans le magasin de l'utilisateur.
	 * @return le chemin.
	 */
	inline NkString NkIaFichierService() {
		return magasindetail::Joindre(NkIaMagasinUtilisateur(), "service.txt");
	}

	/**
	 * @brief Lit service.txt : l'adresse du service et son pid.
	 * @param adresse reçoit l'adresse (« http://127.0.0.1:<port> »).
	 * @param pid reçoit le pid, 0 si la ligne manque.
	 * @return false si le fichier n'existe pas.
	 */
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
