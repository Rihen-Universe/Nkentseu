/**
 * @file NkConverseStore.h
 * @brief Le magasin de modèles connu de toutes nos applications : dossiers, manifestes, modèle par défaut, service.txt.
 * @details LA DEMANDE (19/12/2026 02:48) : « [Ilyana] integrer par defaut dans tout nos applications. et nos
 *          applications doivent avoir un moyent a eux de trouver nos agent soit depuis un dossier partager ou pas. » puis
 *          « un peu comme l;e fait ollama ».
 *
 *          CE QUE CE FICHIER DONNE (sans réseau, sans la carte graphique)
 *            1. OÙ CHERCHER, dans cet ordre (le premier `nom:etiquette` trouvé gagne) :
 *               a. le magasin de l'utilisateur, le seul où l'on écrit : `NK_IA_MODELES`, sinon `<home>/.nkentseu/modeles`
 *                  (Windows, Linux et macOS : le même chemin sous le dossier personnel, comme `~/.ollama/models`) ;
 *               b. les dossiers EN PLUS, en lecture : `NK_IA_MODELES_PLUS` (séparés par `;`) puis `<a>/dossiers.txt` (une
 *                  ligne par dossier) : un dossier PARTAGÉ, sur le réseau compris (`\\PC\partage\modeles`, `/Volumes/...`) ;
 *               c. le kit portable : `<dossier de l'exécutable>/modeles` ;
 *               d. Ollama, en lecture seule : `OLLAMA_MODELS`, sinon `<home>/.ollama/models` (ses manifestes JSON lus tels
 *               quels).
 *            2. LE MANIFESTE, `<magasin>/manifestes/<nom>/<etiquette>`, au format texte de la maison (`cle = valeur`) : nom,
 *               etiquette, format (gguf | adaptateur | points), architecture, base (le `nom:etiquette` du modèle de base d'un
 *               adaptateur), licence, capacites, contexte, priorite, moteur, description, et une ligne par fichier :
 *                   fichier = <role> sha256:<hex> <taille> [<chemin externe>]
 *            3. LES FICHIERS RANGÉS PAR EMPREINTE, comme Ollama : un fichier se cherche d'abord dans `blobs/sha256-<hex>` de
 *               TOUS les magasins (les blobs d'Ollama compris : jamais deux copies des mêmes poids), sinon au chemin déclaré
 *               (un dossier de modèles sur un autre disque, un point d'entraînement) qui n'est jamais copié ni modifié. Absent ou de mauvaise taille :
 *               le modèle est « incomplet », il se liste avec son motif et n'est jamais choisi.
 *            4. LE DÉFAUT : `NK_IA_MODELE` > `defaut = ` de `<a>/reglages.txt` > le modèle complet de plus haute `priorite`
 *               (> 0 ; Ilyana porte 100) > RIEN : l'application garde son modèle d'avant (qwen2.5...), rien ne casse.
 *               (25/12/2026) UNE DEMANDE EXPLICITE ABSENTE N'EST JAMAIS REMPLACÉE EN SILENCE. Si la PREMIÈRE
 *               demande écrite (NK_IA_MODELE, sinon `defaut = `) nomme un modèle introuvable ou incomplet (« ilyana:v3 » et son
 *               disque débranché), le défaut rendu est CE NOM, et `why` commence par « REFUS » : l'application le
 *               demande à son service, qui le refuse EN LE NOMMANT (404 « model "ilyana:v3" not found », NK_AIDiagnosis_No_Model ;
 *               NKIa : « REFUS : « ilyana:v3 » est introuvable »). Avant, on retombait sur le suivant (ilyana:latest, ou le
 *               qwen2.5 de l'application) sans le dire. Le défaut IMPLICITE (la priorité) ne change pas : un modèle incomplet
 *               y est sauté, car personne ne l'a demandé. Contre-épreuve : NK_IA_MAGASIN_MUTATION=demande-absente-repli.
 *
 *          LE CONTRAT RESTE PAUVRE (le-contrat-pauvre-rend-le-modele-remplacable) : le magasin dit QUEL modèle et OÙ sont ses
 *          fichiers ; il ne sait pas les exécuter. Le moteur (`moteur = ollama | nkinfer`) est une donnée lue par qui exécute.
 *
 *          Banc : tests/test_store.cpp. Contre-épreuves (NK_IA_MAGASIN_MUTATION) : sha-faux, sans-blobs, taille-ignoree,
 *          priorite-ignoree, dernier-gagne, sans-plus ; chacune doit rougir le banc.
 * @ingroup ConverseModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCONVERSE_NKCONVERSESTORE_H__
#define __NKENTSEU_NKCONVERSE_NKCONVERSESTORE_H__

#include "NKConverse/NkConverseFingerprint.h"
#include "NKConverse/NkConverseJson.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkPath.h"
#include "NKPlatform/NkEnv.h"
// (19/12/2026) Le pid du service (service.txt) : windows.h passe par NkConverse.h, qui tient l'ordre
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
	 * @enum NkAIStoreSource
	 * @brief D'où vient un dossier du magasin de modèles : l'utilisateur (on y écrit), un dossier en plus, le kit
	 *        portable ou Ollama (lecture seule).
	 * @ingroup ConverseModule
	 */
	enum class NkAIStoreSource : uint8 {
		NK_AIStoreSource_User = 0, ///< le magasin de l'utilisateur (on y écrit)
		NK_AIStoreSource_Extra,	   ///< un dossier en plus : partagé, réseau (lecture)
		NK_AIStoreSource_Portable, ///< à côté de l'exécutable (kit portable, lecture)
		NK_AIStoreSource_Ollama	   ///< le magasin d'Ollama (lecture seule, ses manifestes JSON)
	};

	/**
	 * @fn NkAIStoreSourceName
	 * @brief Le nom lisible d'une source du magasin.
	 * @param s la source.
	 * @return « utilisateur », « partagé », « portable », « ollama », ou « ? ».
	 */
	inline const char *NkAIStoreSourceName(NkAIStoreSource s) {
		switch (s) {
			case NkAIStoreSource::NK_AIStoreSource_User:
				return "utilisateur";
			case NkAIStoreSource::NK_AIStoreSource_Extra:
				return "partagé";
			case NkAIStoreSource::NK_AIStoreSource_Portable:
				return "portable";
			case NkAIStoreSource::NK_AIStoreSource_Ollama:
				return "ollama";
		}
		return "?";
	}

	/**
	 * @struct NkAIStoreFolder
	 * @brief Un dossier du magasin : son chemin, sa source, et s'il existe sur le disque.
	 * @ingroup ConverseModule
	 */
	struct NkAIStoreFolder {
			NkString path;													 ///< le chemin du dossier
			NkAIStoreSource source = NkAIStoreSource::NK_AIStoreSource_User; ///< d'où vient ce dossier
			bool exists = false;											 ///< vrai s'il existe sur le disque
	};

	namespace storedetail {
		/**
		 * @fn Env
		 * @brief La valeur d'une variable d'environnement.
		 * @param name le nom de la variable.
		 * @return sa valeur, ou une chaîne vide si elle est absente ou vide.
		 */
		inline NkString Env(const char *name) {
			const char *v = env::GetEnvVar(name);
			return (v && *v) ? NkString(v) : NkString();
		}

		/**
		 * @fn Mutation
		 * @brief Dit si une contre-épreuve du magasin est demandée (NK_IA_MAGASIN_MUTATION).
		 * @param name le nom de la contre-épreuve.
		 * @return true si la variable vaut ce nom.
		 */
		inline bool Mutation(const char *name) {
			const char *v = env::GetEnvVar("NK_IA_MAGASIN_MUTATION");
			return v && NkString(v) == name;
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
		 * @fn Trim
		 * @brief Retire les blancs au début et à la fin d'un texte.
		 * @param s le texte.
		 * @return le texte rogné.
		 */
		inline NkString Trim(const NkString &s) {
			const char *p = s.CStr();
			usize n = static_cast<usize>(s.Length());
			usize d = 0;
			while (d < n && IsBlank(p[d]))
				++d;
			while (n > d && IsBlank(p[n - 1]))
				--n;
			return s.SubStr(static_cast<NkString::SizeType>(d), static_cast<NkString::SizeType>(n - d));
		}

		/**
		 * @fn Join
		 * @brief Joint un chemin et un nom (NkPath).
		 * @param a le chemin.
		 * @param b le nom à ajouter.
		 * @return le chemin joint.
		 */
		inline NkString Join(const NkString &a, const char *b) {
			return (NkPath(a.CStr()) / b).ToString();
		}

		/**
		 * @fn Key
		 * @brief La forme d'un chemin qui sert à comparer : « / » partout, sans « / » final, en minuscules.
		 * @param path le chemin.
		 * @return la clé de comparaison (Windows ne distingue pas la casse).
		 */
		inline NkString Key(const NkString &path) {
			NkString o;
			const char *p = path.CStr();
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
		 * @fn LastChunk
		 * @brief Le dernier élément d'un chemin, sans les séparateurs de fin.
		 * @param path le chemin.
		 * @return le dernier élément.
		 */
		inline NkString LastChunk(const NkString &path) {
			const char *p = path.CStr();
			usize n = static_cast<usize>(path.Length());
			while (n > 0 && (p[n - 1] == '/' || p[n - 1] == '\\'))
				--n;
			usize d = n;
			while (d > 0 && p[d - 1] != '/' && p[d - 1] != '\\')
				--d;
			return path.SubStr(static_cast<NkString::SizeType>(d), static_cast<NkString::SizeType>(n - d));
		}

		/**
		 * @fn ParseInteger
		 * @brief Lit un entier décimal, éventuellement négatif, sans aucun autre caractère.
		 * @param s le texte.
		 * @param v reçoit la valeur.
		 * @return false si le texte est vide ou contient autre chose que des chiffres.
		 */
		inline bool ParseInteger(const NkString &s, int64 &v) {
			const char *p = s.CStr();
			if (!*p)
				return false;
			bool less = false;
			if (*p == '-') {
				less = true;
				++p;
			}
			int64 r = 0;
			for (; *p; ++p) {
				if (*p < '0' || *p > '9')
					return false;
				r = r * 10 + static_cast<int64>(*p - '0');
			}
			v = less ? -r : r;
			return true;
		}

		/**
		 * @fn FormatInteger
		 * @brief Écrit un entier signé en décimal.
		 * @param v la valeur.
		 * @return le texte décimal de v.
		 */
		inline NkString FormatInteger(int64 v) {
			char t[24];
			int32 i = 23;
			t[i] = '\0';
			const bool less = v < 0;
			uint64 u = less ? static_cast<uint64>(-v) : static_cast<uint64>(v);
			do {
				t[--i] = static_cast<char>('0' + static_cast<int32>(u % 10u));
				u /= 10u;
			} while (u != 0 && i > 1);
			if (less)
				t[--i] = '-';
			return NkString(t + i);
		}

		/**
		 * @fn IsSafeName
		 * @brief Dit si un nom ou une étiquette est sûr : non vide, fait de [a-z0-9._-], sans « .. ».
		 * @param s le nom.
		 * @return true s'il est sûr.
		 */
		inline bool IsSafeName(const NkString &s) {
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
		 * @fn Lines
		 * @brief Les lignes d'un texte, rognées, sans les lignes vides ni les commentaires « # ».
		 * @param t le texte.
		 * @param out vidé, puis reçoit les lignes.
		 */
		inline void Lines(const NkString &t, NkVector<NkString> &out) {
			out.Clear();
			NkString cur;
			const char *p = t.CStr();
			for (usize i = 0;; ++i) {
				const char c = p[i];
				if (c == '\n' || c == '\0') {
					const NkString l = Trim(cur);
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
		 * @fn Add
		 * @brief Ajoute un dossier à la liste, sauf s'il y est déjà (même chemin, comparé par Cle).
		 * @param out la liste des dossiers.
		 * @param path le chemin du dossier (ignoré s'il est vide).
		 * @param s sa source.
		 */
		inline void Add(NkVector<NkAIStoreFolder> &out, const NkString &path, NkAIStoreSource s) {
			const NkString c = Trim(path);
			if (c.Empty())
				return;
			const NkString k = Key(c);
			for (usize i = 0; i < out.Size(); ++i)
				if (Key(out[i].path) == k)
					return;
			NkAIStoreFolder d;
			d.path = c;
			d.source = s;
			d.exists = NkDirectory::Exists(c.CStr());
			out.PushBack(d);
		}
	} // namespace storedetail

	/**
	 * @fn NkAIUserStore
	 * @brief Le magasin de l'utilisateur, le seul où l'on écrit : NK_IA_MODELES, sinon ~/.nkentseu/modeles.
	 * @return le chemin du dossier (il peut ne pas exister).
	 */
	inline NkString NkAIUserStore() {
		const NkString e = storedetail::Env("NK_IA_MODELES");
		if (!e.Empty())
			return e;
		return (NkDirectory::GetHomeDirectory() / ".nkentseu" / "modeles").ToString();
	}

	/**
	 * @fn NkAIOllamaStore
	 * @brief Le magasin d'Ollama, lu seulement : OLLAMA_MODELS, sinon ~/.ollama/models.
	 * @return le chemin du dossier.
	 */
	inline NkString NkAIOllamaStore() {
		const NkString e = storedetail::Env("OLLAMA_MODELS");
		if (!e.Empty())
			return e;
		return (NkDirectory::GetHomeDirectory() / ".ollama" / "models").ToString();
	}

	/**
	 * @fn NkAIStoreFolders
	 * @brief Tous les dossiers du magasin, dans l'ordre de recherche et sans doublon.
	 * L'utilisateur ; les dossiers en plus (NK_IA_MODELES_PLUS séparés par « ; », puis dossiers.txt du magasin de
	 * l'utilisateur) ; « modeles » à côté de l'exécutable ; Ollama.
	 * @param out vidé, puis reçoit les dossiers.
	 */
	inline void NkAIStoreFolders(NkVector<NkAIStoreFolder> &out) {
		using namespace storedetail;
		out.Clear();
		const NkString u = NkAIUserStore();
		Add(out, u, NkAIStoreSource::NK_AIStoreSource_User);
		if (!Mutation("sans-plus")) {
			NkVector<NkString> plus;
			NkString e = Env("NK_IA_MODELES_PLUS");
			for (usize i = 0; i < static_cast<usize>(e.Length()); ++i)
				if (e[static_cast<NkString::SizeType>(i)] == ';')
					e[static_cast<NkString::SizeType>(i)] = '\n';
			Lines(e, plus);
			for (usize i = 0; i < plus.Size(); ++i)
				Add(out, plus[i], NkAIStoreSource::NK_AIStoreSource_Extra);
			const NkString f = Join(u, "dossiers.txt");
			if (NkFile::Exists(f.CStr())) {
				Lines(NkFile::ReadAllText(f.CStr()), plus);
				for (usize i = 0; i < plus.Size(); ++i)
					Add(out, plus[i], NkAIStoreSource::NK_AIStoreSource_Extra);
			}
		}
		Add(out, Join(NkPath::GetExecutableDirectory().ToString(), "modeles"),
			NkAIStoreSource::NK_AIStoreSource_Portable);
		Add(out, NkAIOllamaStore(), NkAIStoreSource::NK_AIStoreSource_Ollama);
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  LE MANIFESTE
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @struct NkAIModelFile
	 * @brief Un fichier d'un modèle : son rôle (poids, adaptateur, vision, licence...), son empreinte, sa taille et
	 *        où il a été trouvé.
	 * @ingroup ConverseModule
	 */
	struct NkAIModelFile {
			NkString role;	   ///< « poids », « adaptateur », « vision », « licence »...
			NkString hash;	   ///< 64 chiffres hexadécimaux (SHA-256), vide = non calculée
			int64 size = 0;	   ///< octets ; 0 = non vérifiée
			NkString path;	   ///< le chemin DÉCLARÉ (externe, lu seulement) ; vide = seulement dans les blobs
			NkString resolved; ///< où il a été TROUVÉ (blob ou chemin déclaré) ; vide = absent
			bool present = false; ///< vrai si le fichier a été trouvé
	};

	/**
	 * @struct NkAIModel
	 * @brief Un modèle du magasin, tel que le décrit son manifeste, complété par la recherche (complet, motif,
	 *        dossier).
	 * @ingroup ConverseModule
	 */
	struct NkAIModel {
			NkString name;						  ///< le nom du modèle
			NkString label = NkString("latest"); ///< son étiquette (`nom:etiquette`)
			NkString format;	   ///< gguf | adaptateur | points
			NkString architecture; ///< gemma4, qwen2...
			NkString base;		   ///< adaptateur : le `nom:etiquette` de sa base
			NkString licence;	   ///< la licence déclarée par le manifeste
			NkString capabilities; ///< « discuter, outils, raisonner, francais »
			NkString engine;	   ///< ollama | nkinfer : qui sait l'exécuter
			NkString description;  ///< la description lisible du manifeste
			int32 context = 0;	   ///< la fenêtre de contexte déclarée (0 : non dite)
			int32 priority = 0; ///< > 0 : candidat au défaut ; la plus haute gagne
			NkVector<NkAIModelFile> files; ///< les fichiers du modèle (poids, adaptateur...)
			// Rempli par la recherche :
			NkString manifest; ///< le fichier du manifeste
			NkString store;	   ///< le dossier du magasin où il a été trouvé
			NkAIStoreSource source = NkAIStoreSource::NK_AIStoreSource_User; ///< la source du magasin trouvé
			bool full = false; ///< vrai si tous ses fichiers sont présents
			NkString pattern; ///< pourquoi il est incomplet

			/**
			 * @fn FullName
			 * @brief Le nom complet du modèle : « nom:étiquette ».
			 * @return le nom complet.
			 */
			NkString FullName() const {
				return name + ":" + label;
			}

			/**
			 * @fn File
			 * @brief Le fichier du modèle qui a un rôle donné.
			 * @param role le rôle cherché (« poids », « adaptateur »...).
			 * @return le fichier, ou nullptr s'il n'y en a pas.
			 */
			const NkAIModelFile *File(const char *role) const {
				for (usize i = 0; i < files.Size(); ++i)
					if (files[i].role == role)
						return &files[i];
				return nullptr;
			}
	};

	/**
	 * @fn NkAILabelName
	 * @brief Coupe un nom de modèle en nom et étiquette, en minuscules : « ilyana » donne (ilyana, latest).
	 * @param s le nom demandé (peut être nul).
	 * @param name reçoit le nom.
	 * @param label reçoit l'étiquette (« latest » s'il n'y en a pas).
	 * @note Un « : » suivi d'un « / » (un chemin Windows) n'est pas une étiquette.
	 */
	inline void NkAILabelName(const char *s, NkString &name, NkString &label) {
		NkString t;
		for (const char *p = s ? s : ""; *p; ++p) {
			char c = *p;
			if (c >= 'A' && c <= 'Z')
				c = static_cast<char>(c - 'A' + 'a');
			t.Append(c);
		}
		t = storedetail::Trim(t);
		const NkString::SizeType d = t.RFind(NkStringView(":"));
		// Un `:` dans un chemin Windows (« C:/x ») n'est pas une étiquette : on ne coupe qu'après un nom sans `/`.
		if (d != NkString::npos && t.Find('/', d) == NkString::npos) {
			name = t.SubStr(0, d);
			label = t.SubStr(d + 1);
		} else {
			name = t;
			label = NkString("latest");
		}
		if (label.Empty())
			label = NkString("latest");
	}

	/**
	 * @fn NkAIReadManifest
	 * @brief Lit le texte d'un manifeste de modèle (lignes « clé = valeur »).
	 * @param text le texte du manifeste.
	 * @param m reçoit le modèle (son contenu précédent est remplacé).
	 * @param error vidé, puis reçoit la raison d'un refus.
	 * @return false s'il manque le nom ou si une ligne « fichier » est fausse.
	 */
	inline bool NkAIReadManifest(const NkString &text, NkAIModel &m, NkString &error) {
		using namespace storedetail;
		m = NkAIModel();
		error = NkString();
		NkVector<NkString> lines;
		Lines(text, lines);
		for (usize i = 0; i < lines.Size(); ++i) {
			const NkString &l = lines[i];
			const NkString::SizeType eg = l.Find('=');
			if (eg == NkString::npos)
				continue;
			const NkString key = Trim(l.SubStr(0, eg));
			const NkString val = Trim(l.SubStr(eg + 1));
			int64 n = 0;
			if (key == "nom")
				m.name = val;
			else if (key == "etiquette")
				m.label = val;
			else if (key == "format")
				m.format = val;
			else if (key == "architecture")
				m.architecture = val;
			else if (key == "base")
				m.base = val;
			else if (key == "licence")
				m.licence = val;
			else if (key == "capacites")
				m.capabilities = val;
			else if (key == "moteur")
				m.engine = val;
			else if (key == "description")
				m.description = val;
			else if (key == "contexte" && ParseInteger(val, n))
				m.context = static_cast<int32>(n);
			else if (key == "priorite" && ParseInteger(val, n))
				m.priority = static_cast<int32>(n);
			else if (key == "fichier") {
				// <role> sha256:<hex> <taille> [<chemin, espaces permis>]
				NkAIModelFile f;
				NkString chunks[3];
				NkString::SizeType p = 0;
				for (int32 k = 0; k < 3; ++k) {
					while (p < val.Length() && IsBlank(val[p]))
						++p;
					const NkString::SizeType d = p;
					while (p < val.Length() && !IsBlank(val[p]))
						++p;
					chunks[k] = val.SubStr(d, p - d);
				}
				f.role = chunks[0];
				if (!chunks[1].StartsWith("sha256:") || !ParseInteger(chunks[2], f.size) || f.role.Empty()) {
					error = NkString("ligne fichier illisible : « ") + val + " »";
					return false;
				}
				f.hash = chunks[1].SubStr(7);
				if (f.hash == "-")
					f.hash = NkString();
				f.path = Trim(val.SubStr(p));
				m.files.PushBack(f);
			}
		}
		if (m.name.Empty() || !IsSafeName(m.name) || !IsSafeName(m.label)) {
			error = NkString("nom ou étiquette absent ou non sûr ([a-z0-9._-])");
			return false;
		}
		return true;
	}

	/**
	 * @fn NkAIWriteManifest
	 * @brief Écrit le texte du manifeste d'un modèle ; les champs vides ne sont pas écrits.
	 * @param m le modèle.
	 * @return le texte du manifeste.
	 */
	inline NkString NkAIWriteManifest(const NkAIModel &m) {
		using namespace storedetail;
		NkString t("# Manifeste de modèle Nkentseu, version 1 (NkConverseStore.h)\n");
		auto line = [&t](const char *key, const NkString &v) {
			if (v.Empty())
				return;
			t.Append(key);
			t.Append(" = ");
			t.Append(v);
			t.Append("\n");
		};
		line("nom", m.name);
		line("etiquette", m.label);
		line("format", m.format);
		line("architecture", m.architecture);
		line("base", m.base);
		line("licence", m.licence);
		line("capacites", m.capabilities);
		line("moteur", m.engine);
		line("description", m.description);
		if (m.context > 0)
			line("contexte", FormatInteger(m.context));
		if (m.priority != 0)
			line("priorite", FormatInteger(m.priority));
		for (usize i = 0; i < m.files.Size(); ++i) {
			const NkAIModelFile &f = m.files[i];
			NkString v = f.role + " sha256:" + (f.hash.Empty() ? NkString("-") : f.hash) + " " + FormatInteger(f.size);
			if (!f.path.Empty())
				v = v + " " + f.path;
			line("fichier", v);
		}
		return t;
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  LA RECHERCHE
	// ═══════════════════════════════════════════════════════════════════════
	namespace storedetail {
		/**
		 * @fn AlreadyListed
		 * @brief Cherche un modèle de même nom et même étiquette dans une liste.
		 * @param ms la liste.
		 * @param m le modèle.
		 * @param at reçoit son rang s'il y est.
		 * @return true s'il y est déjà.
		 */
		inline bool AlreadyListed(const NkVector<NkAIModel> &ms, const NkAIModel &m, usize &at) {
			for (usize i = 0; i < ms.Size(); ++i)
				if (ms[i].name == m.name && ms[i].label == m.label) {
					at = i;
					return true;
				}
			return false;
		}

		/**
		 * @fn Ranger
		 * @brief Range un modèle trouvé : s'il y est déjà, le premier trouvé gagne.
		 * @param ms la liste des modèles.
		 * @param m le modèle trouvé.
		 * @note NK_IA_MAGASIN_MUTATION=dernier-gagne inverse la règle : c'est la contre-épreuve des bancs.
		 */
		inline void Store(NkVector<NkAIModel> &ms, const NkAIModel &m) {
			usize at = 0;
			if (!AlreadyListed(ms, m, at))
				ms.PushBack(m);
			else if (Mutation("dernier-gagne"))
				ms[at] = m;
		}

		/**
		 * @fn ReadOurManifests
		 * @brief Lit les manifestes d'un dossier du magasin (manifestes/<nom>/<étiquette>) et range les modèles.
		 * @param d le dossier du magasin.
		 * @param ms reçoit les modèles, à la suite.
		 */
		inline void ReadOurManifests(const NkAIStoreFolder &d, NkVector<NkAIModel> &ms) {
			const NkString root = Join(d.path, "manifestes");
			if (!NkDirectory::Exists(root.CStr()))
				return;
			const NkVector<NkString> names = NkDirectory::GetDirectories(root.CStr());
			for (usize i = 0; i < names.Size(); ++i) {
				const NkVector<NkString> labels = NkDirectory::GetFiles(names[i].CStr());
				for (usize j = 0; j < labels.Size(); ++j) {
					if (LastChunk(labels[j]).StartsWith('.'))
						continue;
					NkAIModel m;
					NkString err;
					if (!NkAIReadManifest(NkFile::ReadAllText(labels[j].CStr()), m, err))
						continue;
					m.manifest = labels[j];
					m.store = d.path;
					m.source = d.source;
					Store(ms, m);
				}
			}
		}

		/**
		 * @fn RoleOllama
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
		 * @fn ReadOllama
		 * @brief Lit les manifestes JSON d'Ollama (manifests/<hôte>/<espace>/<modèle>/<étiquette>), sans jamais les
		 *        écrire.
		 * @param d le dossier du magasin d'Ollama.
		 * @param ms reçoit les modèles, à la suite.
		 */
		inline void ReadOllama(const NkAIStoreFolder &d, NkVector<NkAIModel> &ms) {
			const NkString root = Join(d.path, "manifests");
			if (!NkDirectory::Exists(root.CStr()))
				return;
			const NkVector<NkString> hosts = NkDirectory::GetDirectories(root.CStr());
			for (usize h = 0; h < hosts.Size(); ++h) {
				const NkString host = LastChunk(hosts[h]);
				const NkVector<NkString> spaces = NkDirectory::GetDirectories(hosts[h].CStr());
				for (usize e = 0; e < spaces.Size(); ++e) {
					const NkString space = LastChunk(spaces[e]);
					const NkVector<NkString> models = NkDirectory::GetDirectories(spaces[e].CStr());
					for (usize k = 0; k < models.Size(); ++k) {
						const NkVector<NkString> labels = NkDirectory::GetFiles(models[k].CStr());
						for (usize t = 0; t < labels.Size(); ++t) {
							NkJsonDoc j;
							if (!j.Read(NkFile::ReadAllText(labels[t].CStr())))
								continue;
							const int32 layers = j.Member(j.Root(), "layers");
							if (!j.IsArray(layers))
								continue;
							NkAIModel m;
							NkString prefix;
							if (host != "registry.ollama.ai")
								prefix = host + "/" + space + "/";
							else if (space != "library")
								prefix = space + "/";
							m.name = prefix + LastChunk(models[k]);
							m.label = LastChunk(labels[t]);
							m.format = NkString("gguf");
							m.engine = NkString("ollama");
							m.capabilities = NkString("discuter");
							for (uint32 c = 0; c < j.Size(layers); ++c) {
								const int32 layer = j.Element(layers, c);
								const char *role = RoleOllama(j.Text(j.Member(layer, "mediaType")));
								if (!role)
									continue;
								NkAIModelFile f;
								f.role = NkString(role);
								const NkString dg = j.Text(j.Member(layer, "digest"));
								f.hash = dg.StartsWith("sha256:") ? dg.SubStr(7) : NkString();
								f.size = static_cast<int64>(j.Number(j.Member(layer, "size")));
								m.files.PushBack(f);
								if (f.role == "vision")
									m.capabilities = NkString("discuter, vision");
							}
							m.manifest = labels[t];
							m.store = d.path;
							m.source = d.source;
							Store(ms, m);
						}
					}
				}
			}
		}

		/**
		 * @fn Resolve
		 * @brief Trouve un fichier de modèle : d'abord dans les blobs de tous les magasins (par empreinte), puis au
		 *        chemin déclaré.
		 * @param f le fichier ; resolu et present sont remplis.
		 * @param ds les dossiers du magasin.
		 */
		inline void Resolve(NkAIModelFile &f, const NkVector<NkAIStoreFolder> &ds) {
			f.resolved = NkString();
			f.present = false;
			if (!f.hash.Empty() && !Mutation("sans-blobs"))
				for (usize i = 0; i < ds.Size() && f.resolved.Empty(); ++i) {
					if (!ds[i].exists)
						continue;
					const NkString b = Join(Join(ds[i].path, "blobs"), (NkString("sha256-") + f.hash).CStr());
					if (NkFile::Exists(b.CStr()))
						f.resolved = b;
				}
			if (f.resolved.Empty() && !f.path.Empty() && NkFile::Exists(f.path.CStr()))
				f.resolved = f.path;
			if (f.resolved.Empty())
				return;
			if (f.size > 0 && !Mutation("taille-ignoree") && NkFile::GetFileSize(f.resolved.CStr()) != f.size)
				return;
			f.present = true;
		}
	} // namespace storedetail

	/**
	 * @fn NkAIResolveModels
	 * @brief Dit si chaque modèle est utilisable : tous ses fichiers présents, à la bonne taille, et la base d'un
	 *        adaptateur trouvée.
	 * @param ms les modèles ; complet et motif sont remplis.
	 * @param ds les dossiers du magasin.
	 */
	inline void NkAIResolveModels(NkVector<NkAIModel> &ms, const NkVector<NkAIStoreFolder> &ds) {
		using namespace storedetail;
		for (usize i = 0; i < ms.Size(); ++i) {
			NkAIModel &m = ms[i];
			m.full = !m.files.Empty();
			m.pattern = m.files.Empty() ? NkString("aucun fichier déclaré") : NkString();
			for (usize k = 0; k < m.files.Size(); ++k) {
				NkAIModelFile &f = m.files[k];
				Resolve(f, ds);
				if (!f.present && m.full) {
					m.full = false;
					m.pattern = f.resolved.Empty()
									? NkString("fichier « ") + f.role + " » introuvable"
									: NkString("fichier « ") + f.role + " » de mauvaise taille (" + f.resolved + ")";
				}
			}
		}
		// Un adaptateur sans sa base complète n'est pas utilisable.
		for (usize i = 0; i < ms.Size(); ++i) {
			NkAIModel &m = ms[i];
			if (!m.full || m.format != "adaptateur")
				continue;
			NkString bn, be;
			NkAILabelName(m.base.CStr(), bn, be);
			bool ok = false;
			for (usize k = 0; k < ms.Size(); ++k)
				if (k != i && ms[k].name == bn && ms[k].label == be && ms[k].full)
					ok = true;
			if (!ok) {
				m.full = false;
				m.pattern = NkString("sa base « ") + m.base + " » est absente ou incomplète";
			}
		}
	}

	/**
	 * @fn NkAISearchModels
	 * @brief Tous les modèles du magasin, dans l'ordre des dossiers (le premier « nom:étiquette » gagne), résolus.
	 * @param out vidé, puis reçoit les modèles.
	 * @param folders s'il n'est pas nul, reçoit les dossiers parcourus.
	 */
	inline void NkAISearchModels(NkVector<NkAIModel> &out, NkVector<NkAIStoreFolder> *folders = nullptr) {
		using namespace storedetail;
		out.Clear();
		NkVector<NkAIStoreFolder> ds;
		NkAIStoreFolders(ds);
		for (usize i = 0; i < ds.Size(); ++i) {
			if (!ds[i].exists)
				continue;
			if (ds[i].source == NkAIStoreSource::NK_AIStoreSource_Ollama)
				ReadOllama(ds[i], out);
			else
				ReadOurManifests(ds[i], out);
		}
		NkAIResolveModels(out, ds);
		if (folders)
			*folders = ds;
	}

	/**
	 * @fn NkAIFindModel
	 * @brief Cherche un modèle par son nom, avec ou sans étiquette.
	 * @param ms les modèles.
	 * @param name « nom » ou « nom:étiquette ».
	 * @return son rang, ou -1.
	 */
	inline int32 NkAIFindModel(const NkVector<NkAIModel> &ms, const char *name) {
		NkString n, e;
		NkAILabelName(name, n, e);
		for (usize i = 0; i < ms.Size(); ++i)
			if (ms[i].name == n && ms[i].label == e)
				return static_cast<int32>(i);
		return -1;
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  LE DÉFAUT
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @fn NkAIReadValue
	 * @brief Lit la valeur d'une clé dans un fichier « clé = valeur » (« # » en tête de ligne : commentaire).
	 * @param file le chemin du fichier.
	 * @param key la clé.
	 * @return la valeur de la première occurrence, ou une chaîne vide si le fichier ou la clé manque.
	 */
	inline NkString NkAIReadValue(const NkString &file, const char *key) {
		using namespace storedetail;
		if (!NkFile::Exists(file.CStr()))
			return NkString();
		NkVector<NkString> lines;
		Lines(NkFile::ReadAllText(file.CStr()), lines);
		for (usize i = 0; i < lines.Size(); ++i) {
			const NkString::SizeType eg = lines[i].Find('=');
			if (eg != NkString::npos && Trim(lines[i].SubStr(0, eg)) == key)
				return Trim(lines[i].SubStr(eg + 1));
		}
		return NkString();
	}

	/**
	 * @fn NkAIStoreSetting
	 * @brief Un réglage du magasin, lu dans reglages.txt du magasin de l'utilisateur (« defaut »,
	 *        « moteur.nkinfer »...).
	 * @param key la clé du réglage.
	 * @return sa valeur, ou une chaîne vide.
	 */
	inline NkString NkAIStoreSetting(const char *key) {
		return NkAIReadValue(storedetail::Join(NkAIUserStore(), "reglages.txt"), key);
	}

	/**
	 * @fn NkAIDefaultSetting
	 * @brief Le réglage « defaut » de reglages.txt.
	 * @return le nom du modèle par défaut écrit, ou une chaîne vide.
	 */
	inline NkString NkAIDefaultSetting() {
		return NkAIStoreSetting("defaut");
	}

	/**
	 * @fn NkAIDefaultModel
	 * @brief Le modèle par défaut : NK_IA_MODELE, puis le réglage « defaut », puis la plus haute priorité du magasin.
	 * Un modèle demandé mais incomplet est sauté, et pourquoi le dit.
	 * @param ms les modèles du magasin.
	 * @param why s'il n'est pas nul, reçoit d'où vient le choix.
	 * @return « nom:étiquette », ou une chaîne vide : l'application garde alors le sien.
	 */
	inline NkString NkAIDefaultModel(const NkVector<NkAIModel> &ms, NkString *why = nullptr) {
		using namespace storedetail;
		NkString note;
		const NkString requests[2] = {Env("NK_IA_MODELE"), NkAIDefaultSetting()};
		const char *origins[2] = {"NK_IA_MODELE", "reglages.txt"};
		for (int32 k = 0; k < 2; ++k) {
			if (requests[k].Empty())
				continue;
			const int32 i = NkAIFindModel(ms, requests[k].CStr());
			if (i >= 0 && ms[static_cast<usize>(i)].full) {
				if (why)
					*why = NkString("choisi par ") + origins[k] + note;
				return ms[static_cast<usize>(i)].FullName();
			}
			// (25/12/2026) LA DEMANDE ABSENTE EST RENDUE, NOMMÉE, jamais remplacée par la suivante
			// (voir l'en-tête, point 4). L'ancien chemin (on notait, puis on retombait sur la demande suivante ou la
			// priorité) reste ci-dessous, seulement sous la contre-épreuve « demande-absente-repli ».
			if (!Mutation("demande-absente-repli")) {
				if (why) {
					*why = NkString("REFUS : « ") + requests[k] + " », demandé par " + origins[k] + ", est " +
						   (i < 0 ? NkString("introuvable dans le magasin")
								  : NkString("incomplet (") + ms[static_cast<usize>(i)].pattern + ")") +
						   " ; aucun autre modèle n'est pris à sa place";
				}
				return i >= 0 ? ms[static_cast<usize>(i)].FullName() : requests[k];
			}
			note = note + " (" + origins[k] + " demande « " + requests[k] + " », " +
				   (i < 0 ? "introuvable" : "incomplet") + ")";
		}
		int32 best = -1;
		for (usize i = 0; i < ms.Size(); ++i) {
			if (!ms[i].full)
				continue;
			if (Mutation("priorite-ignoree")) {
				best = static_cast<int32>(i);
				break;
			}
			if (ms[i].priority > 0 && (best < 0 || ms[i].priority > ms[static_cast<usize>(best)].priority))
				best = static_cast<int32>(i);
		}
		if (best >= 0) {
			if (why)
				*why = NkString("la plus haute priorité du magasin") + note;
			return ms[static_cast<usize>(best)].FullName();
		}
		if (why)
			*why = NkString("aucun modèle du magasin n'est désigné : l'application garde le sien") + note;
		return NkString();
	}

	/**
	 * @fn NkAIStoreDefaultModel
	 * @brief Raccourci pour une application : cherche les modèles, puis rend le défaut.
	 * @param why s'il n'est pas nul, reçoit d'où vient le choix.
	 * @return « nom:étiquette », ou une chaîne vide (l'application garde le sien).
	 */
	inline NkString NkAIStoreDefaultModel(NkString *why = nullptr) {
		NkVector<NkAIModel> ms;
		NkAISearchModels(ms);
		return NkAIDefaultModel(ms, why);
	}

	/// @brief (25/12/2026) Le défaut rendu par NkAIDefaultModel est-il une DEMANDE ABSENTE (introuvable,
	/// ou incomplet) ? Ses lecteurs ne l'indexent alors pas comme un modèle du magasin : ils le demandent tel quel à
	/// un service, qui le refuse en le nommant. `index` reçoit sa place (-1 : introuvable).
	inline bool NkIaRequestedModelMissing(const NkVector<NkAIModel> &ms, const NkString &name, int32 &index) {
		index = name.Empty() ? -1 : NkAIFindModel(ms, name.CStr());
		return !name.Empty() && (index < 0 || !ms[static_cast<usize>(index)].full);
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  DÉCLARER, CHOISIR (les seules écritures : dans le magasin de l'utilisateur)
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @fn NkAIDeclareModel
	 * @brief Déclare un modèle : écrit son manifeste dans un magasin.
	 * Un fichier qui a un chemin et pas d'empreinte est lu (jamais copié ni modifié) pour son empreinte et sa taille.
	 * Un manifeste qui existait est rangé dans manifestes_anciens/<nom>/<étiquette>.<n>, pas écrasé.
	 * @param m le modèle ; empreintes et tailles calculées y sont écrites.
	 * @param store le dossier du magasin où écrire.
	 * @param error vidé, puis reçoit la raison d'un refus (nom non sûr, aucun fichier, fichier illisible...).
	 * @return true si le manifeste est écrit.
	 */
	inline bool NkAIDeclareModel(NkAIModel &m, const NkString &store, NkString &error) {
		using namespace storedetail;
		error = NkString();
		if (!IsSafeName(m.name) || !IsSafeName(m.label)) {
			error = NkString("nom ou étiquette non sûr ([a-z0-9._-]) : « ") + m.FullName() + " »";
			return false;
		}
		if (m.files.Empty()) {
			error = NkString("aucun fichier");
			return false;
		}
		for (usize i = 0; i < m.files.Size(); ++i) {
			NkAIModelFile &f = m.files[i];
			if (f.path.Empty())
				continue;
			if (!NkFile::Exists(f.path.CStr())) {
				error = NkString("introuvable : ") + f.path;
				return false;
			}
			if (f.hash.Empty()) {
				int64 read = 0;
				if (!NkSha256File(f.path.CStr(), f.hash, read)) {
					error = NkString("illisible : ") + f.path;
					return false;
				}
				f.size = read;
			} else if (f.size == 0) {
				f.size = NkFile::GetFileSize(f.path.CStr());
			}
		}
		const NkString folder = Join(Join(store, "manifestes"), m.name.CStr());
		if (!NkDirectory::Exists(folder.CStr()) && !NkDirectory::CreateRecursive(folder.CStr())) {
			error = NkString("dossier non créé : ") + folder;
			return false;
		}
		const NkString f = Join(folder, m.label.CStr());
		if (NkFile::Exists(f.CStr())) {
			const NkString old = Join(Join(store, "manifestes_anciens"), m.name.CStr());
			(void)NkDirectory::CreateRecursive(old.CStr());
			int32 n = 1;
			NkString dest;
			do {
				dest = Join(old, (m.label + "." + FormatInteger(n)).CStr());
				++n;
			} while (NkFile::Exists(dest.CStr()) && n < 100000);
			if (!NkFile::Move(f.CStr(), dest.CStr())) {
				error = NkString("l'ancien manifeste n'a pas pu être rangé : ") + f;
				return false;
			}
		}
		if (!NkFile::WriteAllText(f.CStr(), NkAIWriteManifest(m).CStr())) {
			error = NkString("manifeste non écrit : ") + f;
			return false;
		}
		m.manifest = f;
		m.store = store;
		return true;
	}

	/**
	 * @fn NkAIWriteDefault
	 * @brief Écrit « defaut = <nom> » dans reglages.txt du magasin de l'utilisateur ; les autres lignes sont gardées.
	 * @param name le nom du modèle par défaut.
	 * @return false si le dossier ou le fichier ne peut pas être écrit.
	 */
	inline bool NkAIWriteDefault(const NkString &name) {
		using namespace storedetail;
		const NkString u = NkAIUserStore();
		if (!NkDirectory::Exists(u.CStr()) && !NkDirectory::CreateRecursive(u.CStr()))
			return false;
		const NkString f = Join(u, "reglages.txt");
		NkString t;
		if (NkFile::Exists(f.CStr())) {
			const NkString before = NkFile::ReadAllText(f.CStr());
			NkString cur;
			const char *p = before.CStr();
			for (usize i = 0;; ++i) {
				const char c = p[i];
				if (c == '\n' || c == '\0') {
					const NkString l = Trim(cur);
					const NkString::SizeType eg = l.Find('=');
					const bool oldDefault = eg != NkString::npos && Trim(l.SubStr(0, eg)) == "defaut";
					if (!l.Empty() && !oldDefault)
						t = t + l + "\n";
					cur.Clear();
					if (c == '\0')
						break;
				} else {
					cur.Append(c);
				}
			}
		} else {
			t = NkString("# Réglages du magasin de modèles Nkentseu (NkConverseStore.h)\n");
		}
		t = t + "defaut = " + name + "\n";
		return NkFile::WriteAllText(f.CStr(), t.CStr());
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  (19/12/2026) LE FICHIER DU SERVICE : service.txt
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @fn NkAICurrentPid
	 * @brief Le numéro du processus courant (NKIa servir l'écrit dans service.txt).
	 * @return le pid.
	 */
	inline uint32 NkAICurrentPid() {
#if defined(_WIN32)
		return static_cast<uint32>(GetCurrentProcessId());
#else
		return static_cast<uint32>(getpid());
#endif
	}

	/**
	 * @fn NkAIProcessAlive
	 * @brief Dit si un processus tourne encore.
	 * Un service.txt laissé par un service tué porte un pid mort : les applications l'ignorent.
	 * @param pid le numéro du processus.
	 * @return true s'il tourne (ou s'il existe sous un autre compte) ; false pour 0.
	 * @note NK_IA_MAGASIN_MUTATION=pid-ignore fait passer tout pid pour vivant : c'est la contre-épreuve des bancs.
	 */
	inline bool NkAIProcessAlive(uint32 pid) {
		if (storedetail::Mutation("pid-ignore"))
			return true;
		if (pid == 0u)
			return false;
#if defined(_WIN32)
		HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, static_cast<DWORD>(pid));
		if (!h)
			return GetLastError() == ERROR_ACCESS_DENIED; // il existe, mais appartient à un autre compte
		DWORD code = 0;
		const BOOL read = GetExitCodeProcess(h, &code);
		CloseHandle(h);
		return read && code == STILL_ACTIVE;
#else
		return kill(static_cast<pid_t>(pid), 0) == 0 || errno == EPERM;
#endif
	}

	/**
	 * @fn NkAIServiceFile
	 * @brief Le chemin de service.txt, dans le magasin de l'utilisateur.
	 * @return le chemin.
	 */
	inline NkString NkAIServiceFile() {
		return storedetail::Join(NkAIUserStore(), "service.txt");
	}

	/**
	 * @fn NkAIReadServiceFile
	 * @brief Lit service.txt : l'adresse du service et son pid.
	 * @param address reçoit l'adresse (« http://127.0.0.1:<port> »).
	 * @param pid reçoit le pid, 0 si la ligne manque.
	 * @return false si le fichier n'existe pas.
	 */
	inline bool NkAIReadServiceFile(NkString &address, uint32 &pid) {
		const NkString f = NkAIServiceFile();
		address = NkString();
		pid = 0u;
		if (!NkFile::Exists(f.CStr()))
			return false;
		address = NkAIReadValue(f, "adresse");
		int64 p = 0;
		if (storedetail::ParseInteger(NkAIReadValue(f, "pid"), p) && p > 0)
			pid = static_cast<uint32>(p);
		return true;
	}

} // namespace nkentseu::converse

#endif // __NKENTSEU_NKCONVERSE_NKCONVERSESTORE_H__
