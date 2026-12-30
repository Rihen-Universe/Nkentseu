/**
 * @file NkGuiBlockReaders.inl
 * @brief Le monteur, la lecture d'un bloc du document : corps, nombres, booléens, textes, libellés, listes de
 *        nombres et de chaînes.
 * @note Morceau de NkGuiBuilder.h (découpé le 30/12/2026), inclus à sa place dans l'espace de noms nkentseu::nkgui ;
 *       il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

		// =====================================================================
		//  LIRE LES VALEURS -- le lecteur type ce qui tient en un jeton, pas plus
		// =====================================================================
		/**
		 * @fn NkGMountBody
		 * @brief Le `$body` d'un bloc, ou nullptr. (Meme forme que `NkGCorps` de la
		 * validation : la structure de l'archive est la, elle ne se redecouvre pas.)
		 * @param block Le bloc, une archive.
		 * @return Le tableau `$body`, possédé par l'archive, ou nul.
		 */
		inline const NkArchiveNode *NkGMountBody(const NkArchive &block) noexcept {
			const NkArchiveNode *b = block.FindNode(NkStringView(NkGuiArchive::KeyBody()));
			return (b && b->IsArray()) ? b : nullptr;
		}

		/**
		 * @fn NkGCount
		 * @brief Lit un nombre d'une propriété.
		 * @param b Le bloc.
		 * @param key Le nom de la propriété.
		 * @param fallback La valeur rendue si la propriété manque ou n'est pas un nombre.
		 * @return Le nombre lu, ou `defaut`.
		 */
		inline float32 NkGCount(const NkArchive &b, const char *key, float32 fallback) noexcept {
			float32 v = fallback;
			if (b.GetFloat32(NkStringView(key), v))
				return v;
			return fallback;
		}

		/**
		 * @fn NkGBoolean
		 * @brief Lit un booléen d'une propriété.
		 * @param b Le bloc.
		 * @param key Le nom de la propriété.
		 * @param fallback La valeur rendue si la propriété manque ou n'est pas un booléen.
		 * @return Le booléen lu, ou `defaut`.
		 */
		inline bool NkGBoolean(const NkArchive &b, const char *key, bool fallback) noexcept {
			bool v = fallback;
			if (b.GetBool(NkStringView(key), v))
				return v;
			return fallback;
		}

		/**
		 * @fn NkGLabel
		 * @brief Le texte d'une propriete. Une CHAINE rend son contenu ; un JETON NU rend
		 * son lexeme (`Start`, `ui.filtre`) -- c'est ce que le consommateur veut
		 * dans les deux cas.
		 * LE LIBELLE D'UN WIDGET : celui du document, ou — a defaut — la traduction
		 * de son IDENTIFIANT.
		 *
		 * 🔴 LA CLE EST DEJA L'IDENTIFIANT, ET L'ECRIRE DEUX FOIS EST UNE DETTE.
		 *    Apres le passage de NKUIDesign au multilingue, vingt-deux lignes du
		 *    document disaient litteralement deux fois la meme chose :
		 *
		 *        MenuItem "design.enregistrer" { label = "@t:design.enregistrer" }
		 *
		 *    Rodolf, 27/09 : « suis d'accord ». Un widget SANS `label` cherche
		 *    desormais `@t:<son id>`.
		 *
		 * ⚠️ ET C'EST RETRO-COMPATIBLE, ce qui est la raison pour laquelle on peut
		 *    le faire sans rien casser. Sans entree dans la table, la recherche
		 *    rend LA CLE -- c'est-a-dire l'identifiant -- exactement ce que ces
		 *    sites affichaient avant en passant `id.CStr()` en defaut. Aucun
		 *    document existant ne change d'apparence.
		 *
		 * ⚠️ UN `label` EXPLICITE GAGNE TOUJOURS, et il reste indispensable : deux
		 *    widgets peuvent porter le MEME identifiant d'action avec des libelles
		 *    differents (`design.grouper` s'ecrit « Grouper la selection » dans le
		 *    menu et « Grouper » dans la barre d'outils). Le repli sert le cas
		 *    courant ; il ne supprime pas le cas particulier.
		 * @param w Le bloc du widget.
		 * @param id L'identifiant du widget, rendu en dernier repli.
		 * @return Le texte du libellé.
		 */
		inline NkString NkGLabel(const NkArchive &w, const NkString &id) noexcept;

		/**
		 * @fn NkGStableText
		 * @brief LA FORME STABLE d'un texte du document : sa cle s'il est traduit, sa valeur
		 * brute sinon. A employer PARTOUT ou un texte sert d'identite.
		 *
		 * 🔴 ELLE EXISTE PARCE QUE SIX SITES FABRIQUAIENT UNE IDENTITE A PARTIR D'UN
		 *    LIBELLE, et que la bascule de langue est A CHAUD : l'identite changeait
		 *    donc en pleine session, et les sections repliees se rouvraient au moment
		 *    meme ou l'utilisateur changeait de langue. Voir `NkGuiStableShape`.
		 * @param b Le bloc.
		 * @param key Le nom de la propriété.
		 * @param fallback Le texte rendu si la propriété manque.
		 * @return La forme stable du texte (sa clé s'il est traduit).
		 */
		inline NkString NkGStableText(const NkArchive &b, const char *key, const char *fallback) noexcept {
			NkString out;
			if (!b.GetString(NkStringView(key), out))
				out = NkString(fallback);
			return NkGuiStableShape(out);
		}

		/**
		 * @fn NkGText
		 * @brief Un texte du document, TRADUIT quand il se donne comme une cle.
		 *
		 * 🔴 `@t:` EST EXPLICITE, ET C'EST TOUT L'INTERET. Deux facons plus courtes
		 *    ont ete ecartees :
		 *
		 *    - traduire TOUT texte en le cherchant dans la table (le repli rend la
		 *      cle, donc rien ne casserait). Non : un libelle qui ressemble par
		 *      hasard a une cle se ferait traduire, et le defaut serait invisible
		 *      dans la langue ou les deux coincident ;
		 *    - le prefixe `@` seul, comme les jetons de theme. Non : `@` sert deja
		 *      aux couleurs, et un document qui ecrit `text = "@rihenuniverse"` --
		 *      ce qui arrive -- verrait son arobase mangee.
		 *
		 *    `@t:design.enregistrer` ne peut se confondre avec rien, et se cherche
		 *    d'un `grep` le jour ou on voudra recenser ce qui est traduit.
		 *
		 * ⚠️ ET LE REPLI RESTE LA CLE. `@t:` sur une cle absente affiche
		 *    `design.enregistrer` : laid, visible, corrigeable. Voir `NkGuiLanguages.h`.
		 * @param b Le bloc.
		 * @param key Le nom de la propriété.
		 * @param fallback Le texte rendu si la propriété manque.
		 * @return Le texte, traduit dans la langue courante s'il se donne comme une clé.
		 */
		inline NkString NkGText(const NkArchive &b, const char *key, const char *fallback) noexcept {
			NkString out;
			if (!b.GetString(NkStringView(key), out))
				out = NkString(fallback);
			const char *s = out.CStr();
			if (s && s[0] == '@' && s[1] == 't' && s[2] == ':' && s[3] != '\0')
				return NkString(NkGuiLanguageText(s + 3));
			return out;
		}

		/// Definie APRES `NkGText`, qu'elle appelle. Sa documentation est au-dessus,
		/// a sa declaration -- c'est la que le lecteur la cherche.
		inline NkString NkGLabel(const NkArchive &w, const NkString &id) noexcept {
			NkString parDefault("@t:");
			parDefault.Append(id);
			return NkGText(w, "label", parDefault.CStr());
		}

		/**
		 * @fn NkGA
		 * @brief Indique si un bloc porte une propriété.
		 * @param b Le bloc.
		 * @param key Le nom de la propriété.
		 * @return Vrai si elle est présente.
		 */
		inline bool NkGA(const NkArchive &b, const char *key) noexcept {
			return b.FindNode(NkStringView(key)) != nullptr;
		}

		/**
		 * @fn NkGNumbersInLexeme
		 * @brief Les nombres presents dans un lexeme, dans l'ordre d'ecriture. Les
		 * delimiteurs ne l'interessent pas : `[1, 2, 3]` et `(120, 80)` se lisent
		 * par la meme porte. Rend le nombre d'elements ECRITS (qui peut depasser
		 * `max` -- l'appelant sait alors qu'il en a perdu).
		 * @param lex Le lexème.
		 * @param out Reçoit les nombres.
		 * @param max Capacité de `out`.
		 * @return Le nombre de nombres lus, au plus `max`.
		 */
		inline uint32 NkGNumbersInLexeme(NkStringView lex, float32 *out, uint32 max) noexcept {
			const char *p = lex.Data();
			const uint32 len = (uint32)lex.Size();
			uint32 count = 0, i = 0;
			while (i < len) {
				const char c = p[i];
				const bool start =
					(c >= '0' && c <= '9') || (c == '-' && i + 1 < len && p[i + 1] >= '0' && p[i + 1] <= '9');
				if (!start) {
					++i;
					continue;
				}
				float32 sign = 1.f;
				if (c == '-') {
					sign = -1.f;
					++i;
				}
				float32 ent = 0.f;
				while (i < len && p[i] >= '0' && p[i] <= '9') {
					ent = ent * 10.f + (float32)(p[i] - '0');
					++i;
				}
				if (i < len && p[i] == '.') {
					++i;
					float32 d = 0.1f;
					while (i < len && p[i] >= '0' && p[i] <= '9') {
						ent += (float32)(p[i] - '0') * d;
						d *= 0.1f;
						++i;
					}
				}
				if (count < max)
					out[count] = sign * ent;
				++count;
			}
			return count;
		}

		/**
		 * @fn NkGNumberList
		 * @brief Les nombres d'une liste ecrite en JETON NU (`values = [1, 2, 3, 5, 8]`).
		 * Le lecteur ne construit pas de tableau -- il le dit -- donc le
		 * consommateur analyse le lexeme.
		 * @param b Le bloc.
		 * @param key Le nom de la propriété.
		 * @param out Reçoit les nombres.
		 * @param max Capacité de `out`.
		 * @return Le nombre de nombres lus ; 0 si la propriété manque.
		 */
		inline uint32 NkGNumberList(const NkArchive &b, const char *key, float32 *out, uint32 max) noexcept {
			const NkArchiveNode *n = b.FindNode(NkStringView(key));
			if (!n)
				return 0u;
			return NkGNumbersInLexeme(n->Lexeme(), out, max);
		}

		/**
		 * @fn NkGListCount
		 * @brief Le nombre d'elements d'une liste en jeton nu (`items = ["un","deux"]`).
		 * Compte les VIRGULES DE PREMIER NIVEAU plus une, crochets vides exceptes.
		 * @param b Le bloc.
		 * @param key Le nom de la propriété.
		 * @return Le nombre d'éléments ; 0 si la propriété manque.
		 */
		inline uint32 NkGListCount(const NkArchive &b, const char *key) noexcept {
			const NkArchiveNode *n = b.FindNode(NkStringView(key));
			if (!n)
				return 0u;
			const NkString lex(n->Lexeme());
			const char *p = lex.Data();
			const uint32 len = (uint32)lex.Size();
			uint32 depth = 0, commas = 0, content = 0;
			bool string = false;
			for (uint32 i = 0; i < len; ++i) {
				const char c = p[i];
				if (string) {
					if (c == '\\') {
						++i;
						continue;
					}
					if (c == '"')
						string = false;
					continue;
				}
				if (c == '"') {
					string = true;
					++content;
					continue;
				}
				if (c == '[' || c == '(' || c == '{') {
					++depth;
					continue;
				}
				if (c == ']' || c == ')' || c == '}') {
					if (depth > 0)
						--depth;
					continue;
				}
				if (c == ',' && depth == 1) {
					++commas;
					continue;
				}
				if (c != ' ' && c != '\t' && depth == 1)
					++content;
			}
			if (content == 0)
				return 0u;
			return commas + 1u;
		}

		/**
		 * @fn NkGCut
		 * @brief Retire les espaces de bord d'un element de liste (`[ Scene , Rendu ]`).
		 * @param s L'élément.
		 * @return Une copie sans espaces ni tabulations de bord.
		 */
		inline NkString NkGCut(const NkString &s) noexcept {
			uint32 a = 0, b = (uint32)s.Size();
			while (a < b && (s.Data()[a] == ' ' || s.Data()[a] == '\t'))
				++a;
			while (b > a && (s.Data()[b - 1u] == ' ' || s.Data()[b - 1u] == '\t'))
				--b;
			NkString r;
			for (uint32 i = a; i < b; ++i)
				r += s.Data()[i];
			return r;
		}

		/**
		 * @fn NkGStringList
		 * @brief LES LIBELLES d'une liste en jeton nu : `tabs = [Scene, "Materiaux", Rendu]`.
		 *
		 * ⚠️ DU COTE DU CONSOMMATEUR, ET C'EST LA REGLE DE CE FICHIER. Le lecteur le dit
		 *    lui-meme : « un outil qui veut iterer dessus doit encore l'analyser lui-meme ».
		 *    `NkGListCount` rend un NOMBRE -- ce dont `Dropdown` se contente. Pour appeler
		 *    `TabBar(ctx, id, labels, count)` il faut les CHAINES. **Le format n'est pas
		 *    touche** : ses listes restent des jetons nus, c'est ici qu'on les lit.
		 *
		 * Accepte les elements nus (`Scene`) et les chaines (`"Materiaux"`). Les
		 * espaces de bord sont retires ; une liste vide rend zero element.
		 * @param b Le bloc.
		 * @param key Le nom de la propriété.
		 * @param out Reçoit les libellés (vidé d'abord).
		 * @return Le nombre de libellés lus ; 0 si la propriété manque.
		 */
		inline uint32 NkGStringList(const NkArchive &b, const char *key, NkVector<NkString> &out) noexcept {
			out.Clear();
			const NkArchiveNode *n = b.FindNode(NkStringView(key));
			if (!n)
				return 0u;
			const NkString lex(n->Lexeme());
			const char *p = lex.Data();
			const uint32 len = (uint32)lex.Size();
			uint32 depth = 0;
			bool string = false;
			NkString current;
			bool aOfContent = false;
			for (uint32 i = 0; i < len; ++i) {
				const char c = p[i];
				if (string) {
					if (c == '\\' && i + 1u < len) {
						++i;
						current += p[i];
						continue;
					}
					if (c == '"') {
						string = false;
						continue;
					}
					current += c;
					aOfContent = true;
					continue;
				}
				if (c == '"') {
					string = true;
					aOfContent = true;
					continue;
				}
				if (c == '[' || c == '(' || c == '{') {
					++depth;
					continue;
				}
				if (c == ']' || c == ')' || c == '}') {
					if (depth > 0)
						--depth;
					if (depth == 0 && aOfContent) {
						out.PushBack(NkGCut(current));
						current = NkString();
						aOfContent = false;
					}
					continue;
				}
				if (c == ',' && depth == 1) {
					out.PushBack(NkGCut(current));
					current = NkString();
					aOfContent = false;
					continue;
				}
				if (depth >= 1) {
					current += c;
					if (c != ' ' && c != '\t')
						aOfContent = true;
				}
			}
			return (uint32)out.Size();
		}

		// =====================================================================
		//  LE PLACEMENT EST UNE PROPRIETE DU CONTENEUR -- tranche le 2026-09-14
		// =====================================================================
		//
		//  Rodolf : « on dois pouvoir avoir du placement absolut comme non absolut
		//  ca va dependre de l'utilisateur », puis « au vu de son parent, un
		//  conteneur ne pourra jamais porter les deux. »
		//
		//  D'ou la regle, et elle tient en une ligne : **un conteneur declare
		//  `placement = absolute`, et alors SES enfants directs portent `pos`.**
		//  Sans cette declaration, le conteneur est en FLUX -- le defaut, inchange.
		//
		//  ⚠️ LE MECANISME EXISTAIT DEJA, ET IL N'A PAS ETE ECRIT POUR CECI.
		//     `NkGuiContext::SetNextItemRect` est la depuis le 2026-08-18, pour
		//     NKCraft : « un rectangle POSE pour le PROCHAIN widget seulement,
		//     consomme par NextItemRect ». Le FORMAT n'avait pas le mot ; NKGui
		//     avait deja la porte. On ne construit donc pas un second placement.
		//
		//  ⚠️ LES COORDONNEES SONT RELATIVES A LA REGION DU CONTENEUR. C'est ce
		//     qui fait qu'un dialogue pose EMPORTE son contenu quand on le deplace.
		//     A la racine, la region est la vue : les coordonnees y sont donc celles
		//     de l'ecran, et `03_virgule_vecteur_couleur` ne bouge pas d'un pixel.

		/**
		 * @fn NkGuiIsAbsolute
		 * @brief Vrai si ce bloc declare `placement = absolute`. Le defaut est le FLUX.
		 * @param b Le bloc.
		 * @return Vrai si le bloc déclare `placement = absolute`.
		 */
		inline bool NkGuiIsAbsolute(const NkArchive &b) noexcept {
			const NkArchiveNode *n = b.FindNode(NkStringView("placement"));
			if (!n)
				return false;
			NkStringView v = n->Lexeme();
			// L'etiquette peut s'ecrire nue ou entre guillemets : le schema dit 'e'.
			if (v.Size() >= 2u && v.Data()[0] == '\"')
				return NkGWordEqual(NkStringView(v.Data() + 1, (uint32)v.Size() - 2u), "absolute");
			return NkGWordEqual(v, "absolute");
		}

