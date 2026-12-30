/**
 * @file NkConverseJson.h
 * @brief Un document JSON à pool : lire, parcourir, modifier, copier, fusionner et réécrire.
 * @details UN ARBRE JSON PETIT ET COMPLET : lire une reponse de modele, la
 *                   parcourir, la modifier, la reecrire.
 *
 *          POURQUOI UN ARBRE ICI (2026-10-01, panneau IA d'Unkeny)
 *            Les dorsaux d'avant n'avaient besoin que d'UN champ d'un objet plat
 *            (`ExtractField` d'Ollama, `"response"`). Les fournisseurs a outils parlent
 *            en objets IMBRIQUES : `message.tool_calls[0].function.arguments` (Ollama),
 *            `choices[0].delta.tool_calls[i].function.arguments` (OpenAI), des
 *            evenements `content_block_delta` (Anthropic). Chercher une sous-chaine dans
 *            ces corps, c'est confondre le texte d'un message avec une cle -- un modele
 *            qui ECRIT `"name":` dans sa reponse ferait appeler un outil.
 *
 *            ⚠️ LE DEPOT EN AVAIT DEJA DEUX, ET AUCUN NE CONVENAIT A UN MODULE PARTAGE :
 *              - `NKSerialization/JSON` lit dans une NkArchive (des cles typees, pas un
 *                arbre qu'on parcourt) ;
 *              - `NKCode/Project/NkLsp.h` (NkJsonDoc) est un arbre a pool -- le bon
 *                patron, repris ici -- mais il vit dans une APPLICATION : NKCraft et
 *                Unkeny ne peuvent pas inclure NKCode. Il ne decode pas \uXXXX (les
 *                accents d'un modele qui echappe), et ne sait pas reecrire.
 *              Le jour ou NkLsp.h le veut, il inclut celui-ci : c'est la direction qui
 *              ne casse personne (un module ne monte jamais vers une application).
 *
 *          CE QU'IL FAIT
 *            - Un POOL d'indices (pas de recursion de types, pas d'allocation par noeud).
 *            - Les NOMBRES gardent leur LEXEME : un objet relu puis reecrit sans
 *              modification ressort a l'octet pres (un uid 64 bits, un 0.1f d'une scene
 *              ne passent pas par un double qui les arrondirait).
 *            - \uXXXX decode en UTF-8, paires de substitution comprises.
 *            - Reecriture compacte, fusion profonde d'un objet dans un autre (le
 *              « patch » qu'un modele envoie pour changer trois champs d'une entite).
 *            - Profondeur bornee (128) : un corps malveillant ne fait pas deborder la pile.
 * @ingroup ConverseModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCONVERSE_NKCONVERSEJSON_H__
#define __NKENTSEU_NKCONVERSE_NKCONVERSEJSON_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace nkentseu::converse {

	/**
	 * @fn NkJsonEscape
	 * @brief Ajoute un texte à une chaîne JSON, échappé, sans les guillemets qui l'entourent.
	 * @param s le texte (rien n'est ajouté s'il est nul).
	 * @param out reçoit le texte échappé, à la suite de son contenu.
	 */
	inline void NkJsonEscape(const char *s, NkString &out) {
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
	 * @fn NkJsonEscape
	 * @brief Ajoute un texte à une chaîne JSON, échappé, sans les guillemets qui l'entourent.
	 * @param s le texte.
	 * @param out reçoit le texte échappé, à la suite de son contenu.
	 */
	inline void NkJsonEscape(const NkString &s, NkString &out) {
		NkJsonEscape(s.CStr(), out);
	}

	/**
	 * @fn NkJsonString
	 * @brief Ajoute une chaîne JSON complète, guillemets compris : « "..." ».
	 * @param s le texte.
	 * @param out reçoit la chaîne, à la suite de son contenu.
	 */
	inline void NkJsonString(const char *s, NkString &out) {
		out.Append('"');
		NkJsonEscape(s, out);
		out.Append('"');
	}

	/**
	 * @fn NkJsonString
	 * @brief Ajoute une chaîne JSON complète, guillemets compris : « "..." ».
	 * @param s le texte.
	 * @param out reçoit la chaîne, à la suite de son contenu.
	 */
	inline void NkJsonString(const NkString &s, NkString &out) {
		NkJsonString(s.CStr(), out);
	}

	/**
	 * @class NkJsonDoc
	 * @brief Un document JSON en mémoire, ses nœuds rangés dans un pool et désignés par leur indice.
	 * On peut le lire, le parcourir (Membre, Chemin), le modifier, le copier, le fusionner et le réécrire compact. Un
	 * indice négatif veut dire « absent » ; toutes les lectures l'acceptent.
	 * @ingroup ConverseModule
	 * @note Exemple compilé : Docs/exemples/System/NKConverse/json.cpp.
	 */
	class NkJsonDoc {
		public:
			/**
			 * @enum Kind
			 * @brief Le genre d'un nœud : nul, booléen, nombre, texte, tableau ou objet.
			 */
			enum Kind : uint8 {
				NK_JsonDoc_Null = 0, ///< null
				NK_JsonDoc_Boolean,	 ///< true ou false (dans b)
				NK_JsonDoc_Number,	 ///< un nombre (son lexème dans text)
				NK_JsonDoc_String,	 ///< un texte (décodé dans text)
				NK_JsonDoc_Array,	 ///< un tableau (ses éléments dans children)
				NK_JsonDoc_Object	 ///< un objet (ses clés dans keys, ses valeurs dans children)
			};

			/**
			 * @struct Node
			 * @brief Un nœud du pool : son genre, sa valeur (booléen, texte ou lexème du nombre), ses clés et ses
			 *        enfants.
			 */
			struct Node {
					uint8 kind = NK_JsonDoc_Null; ///< le genre du nœud (une valeur de Kind)
					bool b = false;				  ///< NK_JsonDoc_Boolean : la valeur
					NkString text;			  ///< NK_JsonDoc_String : la chaîne décodée ; NK_JsonDoc_Number : le lexème
					NkVector<NkString> keys;  ///< NK_JsonDoc_Object : la clé de chaque enfant
					NkVector<int32> children; ///< NK_JsonDoc_Object / NK_JsonDoc_Array : indices dans le pool
			};

			// ── LIRE ────────────────────────────────────────────────────────
			/**
			 * @fn Read
			 * @brief Lit un texte JSON complet ; le document est d'abord vidé.
			 * @param t le début du texte.
			 * @param n sa longueur en octets.
			 * @param error s'il n'est pas nul, reçoit la raison d'un refus, avec la position de l'octet.
			 * @return true si le texte est un JSON complet ; sinon le document reste vide (on ne lit pas à moitié).
			 */
			bool Read(const char *t, usize n, NkString *error = nullptr) {
				mPool.Clear();
				mRoot = -1;
				mT = t ? t : "";
				mN = t ? n : 0u;
				mI = 0u;
				mError = NkString();
				SkipBlanks();
				const int32 r = Value(0);
				SkipBlanks();
				if (r >= 0 && mI != mN && mError.Empty())
					Fail("du texte apres la valeur");
				if (r < 0 || !mError.Empty()) {
					if (error)
						*error = mError;
					mPool.Clear();
					return false;
				}
				mRoot = r;
				return true;
			}

			/**
			 * @fn Read
			 * @brief Lit un texte JSON complet ; le document est d'abord vidé.
			 * @param s le texte.
			 * @param error s'il n'est pas nul, reçoit la raison d'un refus.
			 * @return true si le texte est un JSON complet.
			 */
			bool Read(const NkString &s, NkString *error = nullptr) {
				return Read(s.CStr(), static_cast<usize>(s.Length()), error);
			}

			/**
			 * @fn Root
			 * @brief L'indice du nœud racine.
			 * @return l'indice, ou -1 si le document est vide.
			 */
			int32 Root() const {
				return mRoot;
			}

			/**
			 * @fn IsValid
			 * @brief Dit si un indice désigne un nœud du document.
			 * @param i l'indice.
			 * @return true s'il est dans le pool.
			 */
			bool IsValid(int32 i) const {
				return i >= 0 && i < static_cast<int32>(mPool.Size());
			}

			/**
			 * @fn KindOf
			 * @brief Le genre d'un nœud.
			 * @param i l'indice du nœud.
			 * @return son genre, ou NK_JsonDoc_Null si l'indice n'est pas valide.
			 */
			uint8 KindOf(int32 i) const {
				return IsValid(i) ? mPool[static_cast<usize>(i)].kind : static_cast<uint8>(NK_JsonDoc_Null);
			}

			/**
			 * @fn IsObject
			 * @brief Dit si un nœud est un objet.
			 * @param i l'indice du nœud.
			 * @return true pour un objet valide.
			 */
			bool IsObject(int32 i) const {
				return KindOf(i) == NK_JsonDoc_Object && IsValid(i);
			}

			/**
			 * @fn IsArray
			 * @brief Dit si un nœud est un tableau.
			 * @param i l'indice du nœud.
			 * @return true pour un tableau valide.
			 */
			bool IsArray(int32 i) const {
				return KindOf(i) == NK_JsonDoc_Array && IsValid(i);
			}

			/**
			 * @fn IsString
			 * @brief Dit si un nœud est un texte.
			 * @param i l'indice du nœud.
			 * @return true pour un texte valide.
			 */
			bool IsString(int32 i) const {
				return KindOf(i) == NK_JsonDoc_String && IsValid(i);
			}

			/**
			 * @fn N
			 * @brief Accès direct à un nœud.
			 * @param i l'indice du nœud.
			 * @return le nœud, ou nullptr si l'indice n'est pas valide.
			 * @note Le pointeur ne vaut que jusqu'à la prochaine création de nœud (le pool peut grandir).
			 */
			const Node *N(int32 i) const {
				return IsValid(i) ? &mPool[static_cast<usize>(i)] : nullptr;
			}

			/**
			 * @fn Size
			 * @brief Le nombre d'enfants d'un objet ou d'un tableau.
			 * @param i l'indice du nœud.
			 * @return le nombre d'enfants, 0 pour les autres genres.
			 */
			uint32 Size(int32 i) const {
				return IsValid(i) ? static_cast<uint32>(mPool[static_cast<usize>(i)].children.Size()) : 0u;
			}

			/**
			 * @fn Element
			 * @brief Le k-ième enfant d'un tableau (ou d'un objet).
			 * @param tab l'indice du tableau.
			 * @param k le rang de l'enfant.
			 * @return l'indice de l'enfant, ou -1 hors limites.
			 */
			int32 Element(int32 tab, uint32 k) const {
				if (!IsValid(tab) || k >= Size(tab))
					return -1;
				return mPool[static_cast<usize>(tab)].children[k];
			}

			/**
			 * @fn Key
			 * @brief La clé du k-ième membre d'un objet.
			 * @param obj l'indice de l'objet.
			 * @param k le rang du membre.
			 * @return la clé, ou une chaîne vide hors limites (le pointeur vit tant que l'objet n'est pas modifié).
			 */
			const char *Key(int32 obj, uint32 k) const {
				if (!IsObject(obj) || k >= Size(obj))
					return "";
				return mPool[static_cast<usize>(obj)].keys[k].CStr();
			}

			/**
			 * @fn Member
			 * @brief Le membre d'un objet, par sa clé.
			 * @param obj l'indice de l'objet.
			 * @param key la clé.
			 * @return l'indice du membre (le dernier si la clé est répétée), ou -1 s'il manque.
			 */
			int32 Member(int32 obj, const char *key) const {
				if (!IsObject(obj) || !key)
					return -1;
				const Node &o = mPool[static_cast<usize>(obj)];
				for (usize k = o.keys.Size(); k > 0; --k)
					if (o.keys[k - 1] == key)
						return o.children[k - 1];
				return -1;
			}

			/**
			 * @fn Path
			 * @brief Suit un chemin pointé depuis un nœud, par exemple « message.tool_calls.0.function.name ».
			 * Un segment tout en chiffres indexe un tableau ; les autres désignent un membre.
			 * @param i le nœud de départ.
			 * @param path le chemin.
			 * @return l'indice du nœud atteint, ou -1 au premier pas qui manque.
			 */
			int32 Path(int32 i, const char *path) const {
				const char *p = path;
				while (p && *p && i >= 0) {
					const char *f = p;
					while (*f && *f != '.')
						++f;
					NkString seg(p, static_cast<NkString::SizeType>(f - p));
					bool digits = seg.Length() > 0;
					for (NkString::SizeType k = 0; k < seg.Length(); ++k)
						digits = digits && seg[k] >= '0' && seg[k] <= '9';
					if (IsArray(i) && digits)
						i = Element(i, static_cast<uint32>(std::atoi(seg.CStr())));
					else
						i = Member(i, seg.CStr());
					p = *f ? f + 1 : f;
				}
				return i;
			}

			/**
			 * @fn Text
			 * @brief Le texte d'un nœud : la chaîne décodée, ou le lexème d'un nombre.
			 * @param i l'indice du nœud.
			 * @param fallback le texte rendu pour un autre genre ou un nœud absent.
			 * @return le texte, ou defaut.
			 */
			NkString Text(int32 i, const char *fallback = "") const {
				if (IsValid(i) && (KindOf(i) == NK_JsonDoc_String || KindOf(i) == NK_JsonDoc_Number))
					return mPool[static_cast<usize>(i)].text;
				return NkString(fallback ? fallback : "");
			}

			/**
			 * @fn TextOf
			 * @brief Le texte du nœud atteint par un chemin (voir Chemin et Texte).
			 * @param obj le nœud de départ.
			 * @param path le chemin pointé.
			 * @param fallback le texte rendu si le nœud manque ou n'est pas un texte.
			 * @return le texte, ou defaut.
			 */
			NkString TextOf(int32 obj, const char *path, const char *fallback = "") const {
				return Text(Path(obj, path), fallback);
			}

			/**
			 * @fn Number
			 * @brief La valeur d'un nombre ; un texte qui contient un nombre (« "2.5" ») est accepté.
			 * @param i l'indice du nœud.
			 * @param fallback la valeur rendue sinon.
			 * @return la valeur, ou defaut.
			 */
			double Number(int32 i, double fallback = 0.0) const {
				if (IsValid(i) && KindOf(i) == NK_JsonDoc_Number)
					return std::atof(mPool[static_cast<usize>(i)].text.CStr());
				if (IsValid(i) && KindOf(i) == NK_JsonDoc_String) {
					// Un modele local ecrit souvent « "x": "2.5" » : on l'accepte, c'est
					// une valeur, pas une faute de forme qui vaille un refus.
					const char *s = mPool[static_cast<usize>(i)].text.CStr();
					char *end = nullptr;
					const double v = std::strtod(s, &end);
					if (end && end != s)
						return v;
				}
				return fallback;
			}

			/**
			 * @fn Boolean
			 * @brief La valeur d'un booléen ; les textes « true », « vrai », « oui » et « false », « faux », « non »
			 *        sont acceptés.
			 * @param i l'indice du nœud.
			 * @param fallback la valeur rendue sinon.
			 * @return la valeur, ou defaut.
			 */
			bool Boolean(int32 i, bool fallback = false) const {
				if (IsValid(i) && KindOf(i) == NK_JsonDoc_Boolean)
					return mPool[static_cast<usize>(i)].b;
				if (IsValid(i) && KindOf(i) == NK_JsonDoc_String) {
					const NkString &s = mPool[static_cast<usize>(i)].text;
					if (s == "true" || s == "vrai" || s == "oui")
						return true;
					if (s == "false" || s == "faux" || s == "non")
						return false;
				}
				return fallback;
			}

			// ── ECRIRE ──────────────────────────────────────────────────────
			/**
			 * @fn Write
			 * @brief Écrit un nœud en JSON compact (Root() pour le document entier).
			 * @param i l'indice du nœud (« null » s'il n'est pas valide).
			 * @param out reçoit le JSON, à la suite de son contenu.
			 */
			void Write(int32 i, NkString &out) const {
				if (!IsValid(i)) {
					out.Append("null");
					return;
				}
				const Node &n = mPool[static_cast<usize>(i)];
				switch (n.kind) {
					case NK_JsonDoc_Null:
						out.Append("null");
						break;
					case NK_JsonDoc_Boolean:
						out.Append(n.b ? "true" : "false");
						break;
					case NK_JsonDoc_Number:
						out.Append(n.text);
						break;
					case NK_JsonDoc_String:
						NkJsonString(n.text, out);
						break;
					case NK_JsonDoc_Array:
						out.Append('[');
						for (usize k = 0; k < n.children.Size(); ++k) {
							if (k)
								out.Append(',');
							Write(n.children[k], out);
						}
						out.Append(']');
						break;
					case NK_JsonDoc_Object:
						out.Append('{');
						for (usize k = 0; k < n.children.Size(); ++k) {
							if (k)
								out.Append(',');
							NkJsonString(n.keys[k], out);
							out.Append(':');
							Write(n.children[k], out);
						}
						out.Append('}');
						break;
					default:
						out.Append("null");
				}
			}

			/**
			 * @fn Write
			 * @brief Écrit un nœud en JSON compact.
			 * @param i l'indice du nœud.
			 * @return le JSON.
			 */
			NkString Write(int32 i) const {
				NkString s;
				Write(i, s);
				return s;
			}

			// ── MODIFIER ────────────────────────────────────────────────────
			/**
			 * @fn NewObject
			 * @brief Crée un objet vide dans le pool (non rattaché).
			 * @return son indice.
			 */
			int32 NewObject() {
				return New(NK_JsonDoc_Object);
			}

			/**
			 * @fn NewArray
			 * @brief Crée un tableau vide dans le pool (non rattaché).
			 * @return son indice.
			 */
			int32 NewArray() {
				return New(NK_JsonDoc_Array);
			}

			/**
			 * @fn NewString
			 * @brief Crée un nœud texte dans le pool (non rattaché).
			 * @param t le texte (vide si nul).
			 * @return son indice.
			 */
			int32 NewString(const char *t) {
				const int32 i = New(NK_JsonDoc_String);
				mPool[static_cast<usize>(i)].text = NkString(t ? t : "");
				return i;
			}

			/**
			 * @fn NewNumber
			 * @brief Crée un nœud nombre dans le pool (non rattaché), écrit avec 9 chiffres significatifs.
			 * @param v la valeur.
			 * @return son indice.
			 */
			int32 NewNumber(double v) {
				char b[48];
				std::snprintf(b, sizeof(b), "%.9g", v);
				const int32 i = New(NK_JsonDoc_Number);
				mPool[static_cast<usize>(i)].text = NkString(b);
				return i;
			}

			/**
			 * @fn NewBoolean
			 * @brief Crée un nœud booléen dans le pool (non rattaché).
			 * @param v la valeur.
			 * @return son indice.
			 */
			int32 NewBoolean(bool v) {
				const int32 i = New(NK_JsonDoc_Boolean);
				mPool[static_cast<usize>(i)].b = v;
				return i;
			}

			/**
			 * @fn Set
			 * @brief Pose ou remplace le membre d'un objet.
			 * @param obj l'indice de l'objet.
			 * @param key la clé.
			 * @param val l'indice du nœud à poser.
			 * @note Rien ne se passe si obj n'est pas un objet ou si val n'est pas valide.
			 */
			void Set(int32 obj, const char *key, int32 val) {
				if (!IsObject(obj) || !IsValid(val))
					return;
				Node &o = mPool[static_cast<usize>(obj)];
				for (usize k = 0; k < o.keys.Size(); ++k)
					if (o.keys[k] == key) {
						o.children[k] = val;
						return;
					}
				o.keys.PushBack(NkString(key ? key : ""));
				o.children.PushBack(val);
			}

			/**
			 * @fn Add
			 * @brief Ajoute un élément à la fin d'un tableau.
			 * @param tab l'indice du tableau.
			 * @param val l'indice du nœud à ajouter.
			 */
			void Add(int32 tab, int32 val) {
				if (IsArray(tab) && IsValid(val))
					mPool[static_cast<usize>(tab)].children.PushBack(val);
			}

			/**
			 * @fn Copy
			 * @brief Copie en profondeur un nœud d'un autre document dans celui-ci.
			 * @param src le document source.
			 * @param i l'indice du nœud dans src.
			 * @param depth le niveau courant (0 à l'appel) ; au-delà de 128, un nœud nul est créé.
			 * @return l'indice de la copie dans ce document.
			 */
			int32 Copy(const NkJsonDoc &src, int32 i, uint32 depth = 0u) {
				if (!src.IsValid(i) || depth > 128u)
					return New(NK_JsonDoc_Null);
				const Node n = src.mPool[static_cast<usize>(i)]; // copie : le pool peut grandir
				const int32 d = New(n.kind);
				mPool[static_cast<usize>(d)].b = n.b;
				mPool[static_cast<usize>(d)].text = n.text;
				for (usize k = 0; k < n.children.Size(); ++k) {
					const int32 e = Copy(src, n.children[k], depth + 1u);
					mPool[static_cast<usize>(d)].children.PushBack(e);
					if (n.kind == NK_JsonDoc_Object)
						mPool[static_cast<usize>(d)].keys.PushBack(n.keys[k]);
				}
				return d;
			}

			/**
			 * @fn Merge
			 * @brief Fusion profonde : chaque membre d'un objet patch entre dans l'objet cible.
			 * Deux objets se fusionnent ; tout le reste remplace. C'est « change ces trois champs, garde le reste ».
			 * @param target l'objet de ce document qui reçoit.
			 * @param src le document qui porte le patch.
			 * @param patch l'objet patch dans src.
			 * @param depth le niveau courant (0 à l'appel), 128 au plus.
			 */
			void Merge(int32 target, const NkJsonDoc &src, int32 patch, uint32 depth = 0u) {
				if (!IsObject(target) || !src.IsObject(patch) || depth > 128u)
					return;
				for (uint32 k = 0; k < src.Size(patch); ++k) {
					const char *key = src.Key(patch, k);
					const int32 v = src.Element(patch, k);
					const int32 here = Member(target, key);
					if (IsObject(here) && src.IsObject(v))
						Merge(here, src, v, depth + 1u);
					else {
						const NkString keyCopy(key);
						const int32 c = Copy(src, v, depth + 1u);
						Set(target, keyCopy.CStr(), c);
					}
				}
			}

		private:
			NkVector<Node> mPool;
			int32 mRoot = -1;
			const char *mT = "";
			usize mN = 0u;
			usize mI = 0u;
			NkString mError;

			int32 New(uint8 g) {
				Node n;
				n.kind = g;
				mPool.PushBack(n);
				return static_cast<int32>(mPool.Size()) - 1;
			}

			void Fail(const char *what) {
				if (!mError.Empty())
					return;
				char b[160];
				std::snprintf(b, sizeof(b), "JSON illisible a l'octet %u : %s", static_cast<unsigned>(mI), what);
				mError = NkString(b);
			}

			void SkipBlanks() {
				while (mI < mN && (mT[mI] == ' ' || mT[mI] == '\t' || mT[mI] == '\n' || mT[mI] == '\r'))
					++mI;
			}

			bool Word(const char *m) {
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

			bool String(NkString &out) {
				// mT[mI] == '"'
				++mI;
				usize start = mI;
				while (mI < mN) {
					const char c = mT[mI];
					if (c == '"') {
						out.Append(mT + start, static_cast<NkString::SizeType>(mI - start));
						++mI;
						return true;
					}
					if (c != '\\') {
						++mI;
						continue;
					}
					out.Append(mT + start, static_cast<NkString::SizeType>(mI - start));
					++mI;
					if (mI >= mN)
						break;
					const char e = mT[mI++];
					switch (e) {
						case 'n':
							out.Append('\n');
							break;
						case 't':
							out.Append('\t');
							break;
						case 'r':
							out.Append('\r');
							break;
						case 'b':
							out.Append('\b');
							break;
						case 'f':
							out.Append('\f');
							break;
						case 'u': {
							uint32 cp = 0u;
							if (!Hex4(cp)) {
								Fail("\\u sans quatre chiffres hexadecimaux");
								return false;
							}
							if (cp >= 0xD800u && cp <= 0xDBFFu && mI + 6u <= mN && mT[mI] == '\\' &&
								mT[mI + 1] == 'u') {
								mI += 2u;
								uint32 low = 0u;
								if (Hex4(low) && low >= 0xDC00u && low <= 0xDFFFu)
									cp = 0x10000u + ((cp - 0xD800u) << 10) + (low - 0xDC00u);
								else
									cp = 0xFFFDu;
							}
							Utf8(cp, out);
							break;
						}
						default:
							out.Append(e);
							break; // \" \\ \/
					}
					start = mI;
				}
				Fail("chaine jamais fermee");
				return false;
			}

			int32 Value(uint32 depth) {
				if (depth > 128u) {
					Fail("imbrication trop profonde");
					return -1;
				}
				SkipBlanks();
				if (mI >= mN) {
					Fail("valeur attendue, fin du texte");
					return -1;
				}
				const char c = mT[mI];
				if (c == '{') {
					++mI;
					const int32 o = New(NK_JsonDoc_Object);
					SkipBlanks();
					if (mI < mN && mT[mI] == '}') {
						++mI;
						return o;
					}
					for (;;) {
						SkipBlanks();
						if (mI >= mN || mT[mI] != '"') {
							Fail("cle d'objet attendue");
							return -1;
						}
						NkString key;
						if (!String(key))
							return -1;
						SkipBlanks();
						if (mI >= mN || mT[mI] != ':') {
							Fail("« : » attendu apres une cle");
							return -1;
						}
						++mI;
						const int32 v = Value(depth + 1u);
						if (v < 0)
							return -1;
						mPool[static_cast<usize>(o)].keys.PushBack(key);
						mPool[static_cast<usize>(o)].children.PushBack(v);
						SkipBlanks();
						if (mI < mN && mT[mI] == ',') {
							++mI;
							continue;
						}
						if (mI < mN && mT[mI] == '}') {
							++mI;
							return o;
						}
						Fail("« , » ou « } » attendu dans un objet");
						return -1;
					}
				}
				if (c == '[') {
					++mI;
					const int32 t = New(NK_JsonDoc_Array);
					SkipBlanks();
					if (mI < mN && mT[mI] == ']') {
						++mI;
						return t;
					}
					for (;;) {
						const int32 v = Value(depth + 1u);
						if (v < 0)
							return -1;
						mPool[static_cast<usize>(t)].children.PushBack(v);
						SkipBlanks();
						if (mI < mN && mT[mI] == ',') {
							++mI;
							continue;
						}
						if (mI < mN && mT[mI] == ']') {
							++mI;
							return t;
						}
						Fail("« , » ou « ] » attendu dans un tableau");
						return -1;
					}
				}
				if (c == '"') {
					const int32 s = New(NK_JsonDoc_String);
					NkString v;
					if (!String(v))
						return -1;
					mPool[static_cast<usize>(s)].text = v;
					return s;
				}
				if (Word("true")) {
					const int32 b = New(NK_JsonDoc_Boolean);
					mPool[static_cast<usize>(b)].b = true;
					return b;
				}
				if (Word("false"))
					return New(NK_JsonDoc_Boolean);
				if (Word("null"))
					return New(NK_JsonDoc_Null);
				if (c == '-' || (c >= '0' && c <= '9')) {
					const usize start = mI;
					++mI;
					while (mI < mN) {
						const char d = mT[mI];
						if ((d >= '0' && d <= '9') || d == '.' || d == 'e' || d == 'E' || d == '+' || d == '-')
							++mI;
						else
							break;
					}
					const int32 n = New(NK_JsonDoc_Number);
					mPool[static_cast<usize>(n)].text =
						NkString(mT + start, static_cast<NkString::SizeType>(mI - start));
					return n;
				}
				Fail("caractere inattendu");
				return -1;
			}
	};

} // namespace nkentseu::converse

#endif // __NKENTSEU_NKCONVERSE_NKCONVERSEJSON_H__
