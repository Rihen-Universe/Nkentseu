#pragma once
// -----------------------------------------------------------------------------
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Kernel/System/NKConverse/src/NKConverse/NkConverseJson.h
// @Brief   UN ARBRE JSON PETIT ET COMPLET : lire une reponse de modele, la
//          parcourir, la modifier, la reecrire.
// @License Proprietary - All Rights Reserved (see LICENSE)
//
// POURQUOI UN ARBRE ICI (2026-10-01, panneau IA d'Unkeny)
//   Les dorsaux d'avant n'avaient besoin que d'UN champ d'un objet plat
//   (`ExtraireChamp` d'Ollama, `"response"`). Les fournisseurs a outils parlent
//   en objets IMBRIQUES : `message.tool_calls[0].function.arguments` (Ollama),
//   `choices[0].delta.tool_calls[i].function.arguments` (OpenAI), des
//   evenements `content_block_delta` (Anthropic). Chercher une sous-chaine dans
//   ces corps, c'est confondre le texte d'un message avec une cle -- un modele
//   qui ECRIT `"name":` dans sa reponse ferait appeler un outil.
//
//   ⚠️ LE DEPOT EN AVAIT DEJA DEUX, ET AUCUN NE CONVENAIT A UN MODULE PARTAGE :
//     - `NKSerialization/JSON` lit dans une NkArchive (des cles typees, pas un
//       arbre qu'on parcourt) ;
//     - `NKCode/Project/NkLsp.h` (NkJsonDoc) est un arbre a pool -- le bon
//       patron, repris ici -- mais il vit dans une APPLICATION : NKCraft et
//       Unkeny ne peuvent pas inclure NKCode. Il ne decode pas \uXXXX (les
//       accents d'un modele qui echappe), et ne sait pas reecrire.
//     Le jour ou NkLsp.h le veut, il inclut celui-ci : c'est la direction qui
//     ne casse personne (un module ne monte jamais vers une application).
//
// CE QU'IL FAIT
//   - Un POOL d'indices (pas de recursion de types, pas d'allocation par noeud).
//   - Les NOMBRES gardent leur LEXEME : un objet relu puis reecrit sans
//     modification ressort a l'octet pres (un uid 64 bits, un 0.1f d'une scene
//     ne passent pas par un double qui les arrondirait).
//   - \uXXXX decode en UTF-8, paires de substitution comprises.
//   - Reecriture compacte, fusion profonde d'un objet dans un autre (le
//     « patch » qu'un modele envoie pour changer trois champs d'une entite).
//   - Profondeur bornee (128) : un corps malveillant ne fait pas deborder la pile.
// -----------------------------------------------------------------------------

/**
 * @file NkConverseJson.h
 * @brief Un document JSON à pool : lire, parcourir, modifier, copier, fusionner et réécrire.
 * @ingroup ConverseModule
 */

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace nkentseu::converse {

	/**
	 * @brief Ajoute un texte à une chaîne JSON, échappé, sans les guillemets qui l'entourent.
	 * @param s le texte (rien n'est ajouté s'il est nul).
	 * @param out reçoit le texte échappé, à la suite de son contenu.
	 */
	inline void NkJsonEchapper(const char *s, NkString &out) {
		if (!s)
			return;
		char b[8];
		for (const unsigned char *p = reinterpret_cast<const unsigned char *>(s); *p; ++p) {
			const unsigned char c = *p;
			if (c == '"')
				out.Append("\\\"");
			else if (c == '\\')
				out.Append("\\\\");
			else if (c == '\n')
				out.Append("\\n");
			else if (c == '\r')
				out.Append("\\r");
			else if (c == '\t')
				out.Append("\\t");
			else if (c < 0x20u) {
				std::snprintf(b, sizeof(b), "\\u%04X", static_cast<unsigned>(c));
				out.Append(b);
			} else
				out.Append(static_cast<char>(c));
		}
	}
	/**
	 * @brief Ajoute un texte à une chaîne JSON, échappé, sans les guillemets qui l'entourent.
	 * @param s le texte.
	 * @param out reçoit le texte échappé, à la suite de son contenu.
	 */
	inline void NkJsonEchapper(const NkString &s, NkString &out) {
		NkJsonEchapper(s.CStr(), out);
	}
	/**
	 * @brief Ajoute une chaîne JSON complète, guillemets compris : « "..." ».
	 * @param s le texte.
	 * @param out reçoit la chaîne, à la suite de son contenu.
	 */
	inline void NkJsonChaine(const char *s, NkString &out) {
		out.Append('"');
		NkJsonEchapper(s, out);
		out.Append('"');
	}
	/**
	 * @brief Ajoute une chaîne JSON complète, guillemets compris : « "..." ».
	 * @param s le texte.
	 * @param out reçoit la chaîne, à la suite de son contenu.
	 */
	inline void NkJsonChaine(const NkString &s, NkString &out) {
		NkJsonChaine(s.CStr(), out);
	}

	/**
	 * @brief Un document JSON en mémoire, ses nœuds rangés dans un pool et désignés par leur indice.
	 * On peut le lire, le parcourir (Membre, Chemin), le modifier, le copier, le fusionner et le réécrire compact. Un
	 * indice négatif veut dire « absent » ; toutes les lectures l'acceptent.
	 * @ingroup ConverseModule
	 * @note Exemple compilé : Docs/exemples/System/NKConverse/json.cpp.
	 */
	class NkJsonDoc {
		public:
			/**
			 * @brief Le genre d'un nœud : nul, booléen, nombre, texte, tableau ou objet.
			 */
			enum Genre : uint8 { NUL = 0, BOOLEEN, NOMBRE, TEXTE, TABLEAU, OBJET };
			/**
			 * @brief Un nœud du pool : son genre, sa valeur (booléen, texte ou lexème du nombre), ses clés et ses
			 *        enfants.
			 */
			struct Noeud {
					uint8 genre = NUL;
					bool b = false;
					NkString texte;			   ///< TEXTE : la chaine decodee ; NOMBRE : le lexeme
					NkVector<NkString> cles;   ///< OBJET : la cle de chaque enfant
					NkVector<int32> enfants;   ///< OBJET / TABLEAU : indices dans le pool
			};

			// ── LIRE ────────────────────────────────────────────────────────
			/**
			 * @brief Lit un texte JSON complet ; le document est d'abord vidé.
			 * @param t le début du texte.
			 * @param n sa longueur en octets.
			 * @param erreur s'il n'est pas nul, reçoit la raison d'un refus, avec la position de l'octet.
			 * @return true si le texte est un JSON complet ; sinon le document reste vide (on ne lit pas à moitié).
			 */
			bool Lire(const char *t, usize n, NkString *erreur = nullptr) {
				mPool.Clear();
				mRacine = -1;
				mT = t ? t : "";
				mN = t ? n : 0u;
				mI = 0u;
				mErreur = NkString();
				Blancs();
				const int32 r = Valeur(0);
				Blancs();
				if (r >= 0 && mI != mN && mErreur.Empty())
					Echouer("du texte apres la valeur");
				if (r < 0 || !mErreur.Empty()) {
					if (erreur)
						*erreur = mErreur;
					mPool.Clear();
					return false;
				}
				mRacine = r;
				return true;
			}
			/**
			 * @brief Lit un texte JSON complet ; le document est d'abord vidé.
			 * @param s le texte.
			 * @param erreur s'il n'est pas nul, reçoit la raison d'un refus.
			 * @return true si le texte est un JSON complet.
			 */
			bool Lire(const NkString &s, NkString *erreur = nullptr) {
				return Lire(s.CStr(), static_cast<usize>(s.Length()), erreur);
			}

			/**
			 * @brief L'indice du nœud racine.
			 * @return l'indice, ou -1 si le document est vide.
			 */
			int32 Racine() const {
				return mRacine;
			}
			/**
			 * @brief Dit si un indice désigne un nœud du document.
			 * @param i l'indice.
			 * @return true s'il est dans le pool.
			 */
			bool Valide(int32 i) const {
				return i >= 0 && i < static_cast<int32>(mPool.Size());
			}
			/**
			 * @brief Le genre d'un nœud.
			 * @param i l'indice du nœud.
			 * @return son genre, ou NUL si l'indice n'est pas valide.
			 */
			uint8 GenreDe(int32 i) const {
				return Valide(i) ? mPool[static_cast<usize>(i)].genre : static_cast<uint8>(NUL);
			}
			/**
			 * @brief Dit si un nœud est un objet.
			 * @param i l'indice du nœud.
			 * @return true pour un objet valide.
			 */
			bool EstObjet(int32 i) const {
				return GenreDe(i) == OBJET && Valide(i);
			}
			/**
			 * @brief Dit si un nœud est un tableau.
			 * @param i l'indice du nœud.
			 * @return true pour un tableau valide.
			 */
			bool EstTableau(int32 i) const {
				return GenreDe(i) == TABLEAU && Valide(i);
			}
			/**
			 * @brief Dit si un nœud est un texte.
			 * @param i l'indice du nœud.
			 * @return true pour un texte valide.
			 */
			bool EstTexte(int32 i) const {
				return GenreDe(i) == TEXTE && Valide(i);
			}
			/**
			 * @brief Accès direct à un nœud.
			 * @param i l'indice du nœud.
			 * @return le nœud, ou nullptr si l'indice n'est pas valide.
			 * @note Le pointeur ne vaut que jusqu'à la prochaine création de nœud (le pool peut grandir).
			 */
			const Noeud *N(int32 i) const {
				return Valide(i) ? &mPool[static_cast<usize>(i)] : nullptr;
			}
			/**
			 * @brief Le nombre d'enfants d'un objet ou d'un tableau.
			 * @param i l'indice du nœud.
			 * @return le nombre d'enfants, 0 pour les autres genres.
			 */
			uint32 Taille(int32 i) const {
				return Valide(i) ? static_cast<uint32>(mPool[static_cast<usize>(i)].enfants.Size()) : 0u;
			}
			/**
			 * @brief Le k-ième enfant d'un tableau (ou d'un objet).
			 * @param tab l'indice du tableau.
			 * @param k le rang de l'enfant.
			 * @return l'indice de l'enfant, ou -1 hors limites.
			 */
			int32 Element(int32 tab, uint32 k) const {
				if (!Valide(tab) || k >= Taille(tab))
					return -1;
				return mPool[static_cast<usize>(tab)].enfants[k];
			}
			/**
			 * @brief La clé du k-ième membre d'un objet.
			 * @param obj l'indice de l'objet.
			 * @param k le rang du membre.
			 * @return la clé, ou une chaîne vide hors limites (le pointeur vit tant que l'objet n'est pas modifié).
			 */
			const char *Cle(int32 obj, uint32 k) const {
				if (!EstObjet(obj) || k >= Taille(obj))
					return "";
				return mPool[static_cast<usize>(obj)].cles[k].CStr();
			}
			/**
			 * @brief Le membre d'un objet, par sa clé.
			 * @param obj l'indice de l'objet.
			 * @param cle la clé.
			 * @return l'indice du membre (le dernier si la clé est répétée), ou -1 s'il manque.
			 */
			int32 Membre(int32 obj, const char *cle) const {
				if (!EstObjet(obj) || !cle)
					return -1;
				const Noeud &o = mPool[static_cast<usize>(obj)];
				for (usize k = o.cles.Size(); k > 0; --k)
					if (o.cles[k - 1] == cle)
						return o.enfants[k - 1];
				return -1;
			}
			/**
			 * @brief Suit un chemin pointé depuis un nœud, par exemple « message.tool_calls.0.function.name ».
			 * Un segment tout en chiffres indexe un tableau ; les autres désignent un membre.
			 * @param i le nœud de départ.
			 * @param chemin le chemin.
			 * @return l'indice du nœud atteint, ou -1 au premier pas qui manque.
			 */
			int32 Chemin(int32 i, const char *chemin) const {
				const char *p = chemin;
				while (p && *p && i >= 0) {
					const char *f = p;
					while (*f && *f != '.')
						++f;
					NkString seg(p, static_cast<NkString::SizeType>(f - p));
					bool chiffres = seg.Length() > 0;
					for (NkString::SizeType k = 0; k < seg.Length(); ++k)
						chiffres = chiffres && seg[k] >= '0' && seg[k] <= '9';
					if (EstTableau(i) && chiffres)
						i = Element(i, static_cast<uint32>(std::atoi(seg.CStr())));
					else
						i = Membre(i, seg.CStr());
					p = *f ? f + 1 : f;
				}
				return i;
			}
			/**
			 * @brief Le texte d'un nœud : la chaîne décodée, ou le lexème d'un nombre.
			 * @param i l'indice du nœud.
			 * @param defaut le texte rendu pour un autre genre ou un nœud absent.
			 * @return le texte, ou defaut.
			 */
			NkString Texte(int32 i, const char *defaut = "") const {
				if (Valide(i) && (GenreDe(i) == TEXTE || GenreDe(i) == NOMBRE))
					return mPool[static_cast<usize>(i)].texte;
				return NkString(defaut ? defaut : "");
			}
			/**
			 * @brief Le texte du nœud atteint par un chemin (voir Chemin et Texte).
			 * @param obj le nœud de départ.
			 * @param chemin le chemin pointé.
			 * @param defaut le texte rendu si le nœud manque ou n'est pas un texte.
			 * @return le texte, ou defaut.
			 */
			NkString TexteDe(int32 obj, const char *chemin, const char *defaut = "") const {
				return Texte(Chemin(obj, chemin), defaut);
			}
			/**
			 * @brief La valeur d'un nombre ; un texte qui contient un nombre (« "2.5" ») est accepté.
			 * @param i l'indice du nœud.
			 * @param defaut la valeur rendue sinon.
			 * @return la valeur, ou defaut.
			 */
			double Nombre(int32 i, double defaut = 0.0) const {
				if (Valide(i) && GenreDe(i) == NOMBRE)
					return std::atof(mPool[static_cast<usize>(i)].texte.CStr());
				if (Valide(i) && GenreDe(i) == TEXTE) {
					// Un modele local ecrit souvent « "x": "2.5" » : on l'accepte, c'est
					// une valeur, pas une faute de forme qui vaille un refus.
					const char *s = mPool[static_cast<usize>(i)].texte.CStr();
					char *fin = nullptr;
					const double v = std::strtod(s, &fin);
					if (fin && fin != s)
						return v;
				}
				return defaut;
			}
			/**
			 * @brief La valeur d'un booléen ; les textes « true », « vrai », « oui » et « false », « faux », « non »
			 *        sont acceptés.
			 * @param i l'indice du nœud.
			 * @param defaut la valeur rendue sinon.
			 * @return la valeur, ou defaut.
			 */
			bool Booleen(int32 i, bool defaut = false) const {
				if (Valide(i) && GenreDe(i) == BOOLEEN)
					return mPool[static_cast<usize>(i)].b;
				if (Valide(i) && GenreDe(i) == TEXTE) {
					const NkString &s = mPool[static_cast<usize>(i)].texte;
					if (s == "true" || s == "vrai" || s == "oui")
						return true;
					if (s == "false" || s == "faux" || s == "non")
						return false;
				}
				return defaut;
			}

			// ── ECRIRE ──────────────────────────────────────────────────────
			/**
			 * @brief Écrit un nœud en JSON compact (Racine() pour le document entier).
			 * @param i l'indice du nœud (« null » s'il n'est pas valide).
			 * @param out reçoit le JSON, à la suite de son contenu.
			 */
			void Ecrire(int32 i, NkString &out) const {
				if (!Valide(i)) {
					out.Append("null");
					return;
				}
				const Noeud &n = mPool[static_cast<usize>(i)];
				switch (n.genre) {
					case NUL:
						out.Append("null");
						break;
					case BOOLEEN:
						out.Append(n.b ? "true" : "false");
						break;
					case NOMBRE:
						out.Append(n.texte);
						break;
					case TEXTE:
						NkJsonChaine(n.texte, out);
						break;
					case TABLEAU:
						out.Append('[');
						for (usize k = 0; k < n.enfants.Size(); ++k) {
							if (k)
								out.Append(',');
							Ecrire(n.enfants[k], out);
						}
						out.Append(']');
						break;
					case OBJET:
						out.Append('{');
						for (usize k = 0; k < n.enfants.Size(); ++k) {
							if (k)
								out.Append(',');
							NkJsonChaine(n.cles[k], out);
							out.Append(':');
							Ecrire(n.enfants[k], out);
						}
						out.Append('}');
						break;
					default:
						out.Append("null");
				}
			}
			/**
			 * @brief Écrit un nœud en JSON compact.
			 * @param i l'indice du nœud.
			 * @return le JSON.
			 */
			NkString Ecrire(int32 i) const {
				NkString s;
				Ecrire(i, s);
				return s;
			}

			// ── MODIFIER ────────────────────────────────────────────────────
			/**
			 * @brief Crée un objet vide dans le pool (non rattaché).
			 * @return son indice.
			 */
			int32 NouvelObjet() {
				return Nouveau(OBJET);
			}
			/**
			 * @brief Crée un tableau vide dans le pool (non rattaché).
			 * @return son indice.
			 */
			int32 NouveauTableau() {
				return Nouveau(TABLEAU);
			}
			/**
			 * @brief Crée un nœud texte dans le pool (non rattaché).
			 * @param t le texte (vide si nul).
			 * @return son indice.
			 */
			int32 NouveauTexte(const char *t) {
				const int32 i = Nouveau(TEXTE);
				mPool[static_cast<usize>(i)].texte = NkString(t ? t : "");
				return i;
			}
			/**
			 * @brief Crée un nœud nombre dans le pool (non rattaché), écrit avec 9 chiffres significatifs.
			 * @param v la valeur.
			 * @return son indice.
			 */
			int32 NouveauNombre(double v) {
				char b[48];
				std::snprintf(b, sizeof(b), "%.9g", v);
				const int32 i = Nouveau(NOMBRE);
				mPool[static_cast<usize>(i)].texte = NkString(b);
				return i;
			}
			/**
			 * @brief Crée un nœud booléen dans le pool (non rattaché).
			 * @param v la valeur.
			 * @return son indice.
			 */
			int32 NouveauBooleen(bool v) {
				const int32 i = Nouveau(BOOLEEN);
				mPool[static_cast<usize>(i)].b = v;
				return i;
			}
			/**
			 * @brief Pose ou remplace le membre d'un objet.
			 * @param obj l'indice de l'objet.
			 * @param cle la clé.
			 * @param val l'indice du nœud à poser.
			 * @note Rien ne se passe si obj n'est pas un objet ou si val n'est pas valide.
			 */
			void Poser(int32 obj, const char *cle, int32 val) {
				if (!EstObjet(obj) || !Valide(val))
					return;
				Noeud &o = mPool[static_cast<usize>(obj)];
				for (usize k = 0; k < o.cles.Size(); ++k)
					if (o.cles[k] == cle) {
						o.enfants[k] = val;
						return;
					}
				o.cles.PushBack(NkString(cle ? cle : ""));
				o.enfants.PushBack(val);
			}
			/**
			 * @brief Ajoute un élément à la fin d'un tableau.
			 * @param tab l'indice du tableau.
			 * @param val l'indice du nœud à ajouter.
			 */
			void Ajouter(int32 tab, int32 val) {
				if (EstTableau(tab) && Valide(val))
					mPool[static_cast<usize>(tab)].enfants.PushBack(val);
			}
			/**
			 * @brief Copie en profondeur un nœud d'un autre document dans celui-ci.
			 * @param src le document source.
			 * @param i l'indice du nœud dans src.
			 * @param profondeur le niveau courant (0 à l'appel) ; au-delà de 128, un nœud nul est créé.
			 * @return l'indice de la copie dans ce document.
			 */
			int32 Copier(const NkJsonDoc &src, int32 i, uint32 profondeur = 0u) {
				if (!src.Valide(i) || profondeur > 128u)
					return Nouveau(NUL);
				const Noeud n = src.mPool[static_cast<usize>(i)]; // copie : le pool peut grandir
				const int32 d = Nouveau(n.genre);
				mPool[static_cast<usize>(d)].b = n.b;
				mPool[static_cast<usize>(d)].texte = n.texte;
				for (usize k = 0; k < n.enfants.Size(); ++k) {
					const int32 e = Copier(src, n.enfants[k], profondeur + 1u);
					mPool[static_cast<usize>(d)].enfants.PushBack(e);
					if (n.genre == OBJET)
						mPool[static_cast<usize>(d)].cles.PushBack(n.cles[k]);
				}
				return d;
			}
			/**
			 * @brief Fusion profonde : chaque membre d'un objet patch entre dans l'objet cible.
			 * Deux objets se fusionnent ; tout le reste remplace. C'est « change ces trois champs, garde le reste ».
			 * @param cible l'objet de ce document qui reçoit.
			 * @param src le document qui porte le patch.
			 * @param patch l'objet patch dans src.
			 * @param profondeur le niveau courant (0 à l'appel), 128 au plus.
			 */
			void Fusionner(int32 cible, const NkJsonDoc &src, int32 patch, uint32 profondeur = 0u) {
				if (!EstObjet(cible) || !src.EstObjet(patch) || profondeur > 128u)
					return;
				for (uint32 k = 0; k < src.Taille(patch); ++k) {
					const char *cle = src.Cle(patch, k);
					const int32 v = src.Element(patch, k);
					const int32 ici = Membre(cible, cle);
					if (EstObjet(ici) && src.EstObjet(v))
						Fusionner(ici, src, v, profondeur + 1u);
					else {
						const NkString cleCopie(cle);
						const int32 c = Copier(src, v, profondeur + 1u);
						Poser(cible, cleCopie.CStr(), c);
					}
				}
			}

		private:
			NkVector<Noeud> mPool;
			int32 mRacine = -1;
			const char *mT = "";
			usize mN = 0u;
			usize mI = 0u;
			NkString mErreur;

			int32 Nouveau(uint8 g) {
				Noeud n;
				n.genre = g;
				mPool.PushBack(n);
				return static_cast<int32>(mPool.Size()) - 1;
			}
			void Echouer(const char *quoi) {
				if (!mErreur.Empty())
					return;
				char b[160];
				std::snprintf(b, sizeof(b), "JSON illisible a l'octet %u : %s", static_cast<unsigned>(mI), quoi);
				mErreur = NkString(b);
			}
			void Blancs() {
				while (mI < mN && (mT[mI] == ' ' || mT[mI] == '\t' || mT[mI] == '\n' || mT[mI] == '\r'))
					++mI;
			}
			bool Mot(const char *m) {
				usize k = 0;
				while (m[k]) {
					if (mI + k >= mN || mT[mI + k] != m[k])
						return false;
					++k;
				}
				mI += k;
				return true;
			}
			static void Utf8(uint32 cp, NkString &out) {
				if (cp < 0x80u)
					out.Append(static_cast<char>(cp));
				else if (cp < 0x800u) {
					out.Append(static_cast<char>(0xC0u | (cp >> 6)));
					out.Append(static_cast<char>(0x80u | (cp & 0x3Fu)));
				} else if (cp < 0x10000u) {
					out.Append(static_cast<char>(0xE0u | (cp >> 12)));
					out.Append(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
					out.Append(static_cast<char>(0x80u | (cp & 0x3Fu)));
				} else {
					out.Append(static_cast<char>(0xF0u | (cp >> 18)));
					out.Append(static_cast<char>(0x80u | ((cp >> 12) & 0x3Fu)));
					out.Append(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
					out.Append(static_cast<char>(0x80u | (cp & 0x3Fu)));
				}
			}
			bool Hex4(uint32 &v) {
				v = 0u;
				for (int k = 0; k < 4; ++k) {
					if (mI >= mN)
						return false;
					const char c = mT[mI++];
					v <<= 4;
					if (c >= '0' && c <= '9')
						v |= static_cast<uint32>(c - '0');
					else if (c >= 'a' && c <= 'f')
						v |= static_cast<uint32>(c - 'a' + 10);
					else if (c >= 'A' && c <= 'F')
						v |= static_cast<uint32>(c - 'A' + 10);
					else
						return false;
				}
				return true;
			}
			bool Chaine(NkString &out) {
				// mT[mI] == '"'
				++mI;
				usize debut = mI;
				while (mI < mN) {
					const char c = mT[mI];
					if (c == '"') {
						out.Append(mT + debut, static_cast<NkString::SizeType>(mI - debut));
						++mI;
						return true;
					}
					if (c != '\\') {
						++mI;
						continue;
					}
					out.Append(mT + debut, static_cast<NkString::SizeType>(mI - debut));
					++mI;
					if (mI >= mN)
						break;
					const char e = mT[mI++];
					switch (e) {
						case 'n': out.Append('\n'); break;
						case 't': out.Append('\t'); break;
						case 'r': out.Append('\r'); break;
						case 'b': out.Append('\b'); break;
						case 'f': out.Append('\f'); break;
						case 'u': {
							uint32 cp = 0u;
							if (!Hex4(cp)) {
								Echouer("\\u sans quatre chiffres hexadecimaux");
								return false;
							}
							if (cp >= 0xD800u && cp <= 0xDBFFu && mI + 6u <= mN && mT[mI] == '\\' && mT[mI + 1] == 'u') {
								mI += 2u;
								uint32 bas = 0u;
								if (Hex4(bas) && bas >= 0xDC00u && bas <= 0xDFFFu)
									cp = 0x10000u + ((cp - 0xD800u) << 10) + (bas - 0xDC00u);
								else
									cp = 0xFFFDu;
							}
							Utf8(cp, out);
							break;
						}
						default: out.Append(e); break; // \" \\ \/
					}
					debut = mI;
				}
				Echouer("chaine jamais fermee");
				return false;
			}
			int32 Valeur(uint32 profondeur) {
				if (profondeur > 128u) {
					Echouer("imbrication trop profonde");
					return -1;
				}
				Blancs();
				if (mI >= mN) {
					Echouer("valeur attendue, fin du texte");
					return -1;
				}
				const char c = mT[mI];
				if (c == '{') {
					++mI;
					const int32 o = Nouveau(OBJET);
					Blancs();
					if (mI < mN && mT[mI] == '}') {
						++mI;
						return o;
					}
					for (;;) {
						Blancs();
						if (mI >= mN || mT[mI] != '"') {
							Echouer("cle d'objet attendue");
							return -1;
						}
						NkString cle;
						if (!Chaine(cle))
							return -1;
						Blancs();
						if (mI >= mN || mT[mI] != ':') {
							Echouer("« : » attendu apres une cle");
							return -1;
						}
						++mI;
						const int32 v = Valeur(profondeur + 1u);
						if (v < 0)
							return -1;
						mPool[static_cast<usize>(o)].cles.PushBack(cle);
						mPool[static_cast<usize>(o)].enfants.PushBack(v);
						Blancs();
						if (mI < mN && mT[mI] == ',') {
							++mI;
							continue;
						}
						if (mI < mN && mT[mI] == '}') {
							++mI;
							return o;
						}
						Echouer("« , » ou « } » attendu dans un objet");
						return -1;
					}
				}
				if (c == '[') {
					++mI;
					const int32 t = Nouveau(TABLEAU);
					Blancs();
					if (mI < mN && mT[mI] == ']') {
						++mI;
						return t;
					}
					for (;;) {
						const int32 v = Valeur(profondeur + 1u);
						if (v < 0)
							return -1;
						mPool[static_cast<usize>(t)].enfants.PushBack(v);
						Blancs();
						if (mI < mN && mT[mI] == ',') {
							++mI;
							continue;
						}
						if (mI < mN && mT[mI] == ']') {
							++mI;
							return t;
						}
						Echouer("« , » ou « ] » attendu dans un tableau");
						return -1;
					}
				}
				if (c == '"') {
					const int32 s = Nouveau(TEXTE);
					NkString v;
					if (!Chaine(v))
						return -1;
					mPool[static_cast<usize>(s)].texte = v;
					return s;
				}
				if (Mot("true")) {
					const int32 b = Nouveau(BOOLEEN);
					mPool[static_cast<usize>(b)].b = true;
					return b;
				}
				if (Mot("false"))
					return Nouveau(BOOLEEN);
				if (Mot("null"))
					return Nouveau(NUL);
				if (c == '-' || (c >= '0' && c <= '9')) {
					const usize debut = mI;
					++mI;
					while (mI < mN) {
						const char d = mT[mI];
						if ((d >= '0' && d <= '9') || d == '.' || d == 'e' || d == 'E' || d == '+' || d == '-')
							++mI;
						else
							break;
					}
					const int32 n = Nouveau(NOMBRE);
					mPool[static_cast<usize>(n)].texte = NkString(mT + debut, static_cast<NkString::SizeType>(mI - debut));
					return n;
				}
				Echouer("caractere inattendu");
				return -1;
			}
	};

} // namespace nkentseu::converse
