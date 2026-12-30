/**
 * @file NkGuiPlacement.inl
 * @brief Le monteur, le placement et l'apparence : placement absolu, taille relative, drapeaux, hachures,
 *        couleur d'un lexème et apparence au repos.
 * @note Morceau de NkGuiBuilder.h (découpé le 30/12/2026), inclus à sa place dans l'espace de noms nkentseu::nkgui ;
 *       il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

		/**
		 * @struct NkGuiPlacement
		 * @brief Le placement ECRIT par un widget, exprime dans la region `reg` qui le
		 * contient. Rend faux quand il n'y a pas de `pos` -- c'est-a-dire dans
		 * l'immense majorite des cas, et c'est le defaut.
		 *
		 * ⚠️ LA TAILLE PAR DEFAUT N'EST PAS INVENTEE : c'est celle que le flux
		 *    aurait donnee (la largeur restante, `ItemHeight()` en hauteur). `pos`
		 *    seul deplace donc un widget SANS le redimensionner, ce qui est
		 *    exactement ce qu'on attend de « pose au point (x, y) ».
		 */
		struct NkGuiPlacement {
				bool placed = false;
				bool aSize = false;
				NkRect rect{0.f, 0.f, 0.f, 0.f};
		};

		// =====================================================================
		//  LES TAILLES RELATIVES -- « cette colonne fait 16 % de son parent,
		//  au minimum 180 px »
		// =====================================================================
		//  ⚠️ POURQUOI ELLES EXISTENT, ET CE QUE MESURE L'INVENTAIRE DU 17/09 :
		//     `pos` et `size` sont en PIXELS ABSOLUS. Un document qui decrirait
		//     l'interface de NKCraft avec eux la FIGERAIT a une seule taille de
		//     fenetre -- alors que sa disposition reelle est ecrite en fractions
		//     (`NkLayout::Compute(W, H, fLeft = 0.16f, fRight = 0.29f)`). C'est ce
		//     qui separe un ecran de demonstration d'une fenetre d'editeur.
		//
		//  ⚠️ ET C'EST STRICTEMENT ADDITIF. `size` garde exactement son sens : il
		//     n'agit qu'avec `pos`. Les 226 noeuds absolus du depot ne changent pas
		//     d'un pixel -- c'est mesure par la non-regression du banc, pas espere.
		//
		//  Une composante <= 0 veut dire « cet axe n'est pas contraint » : on peut
		//  ne dire que la largeur, `sizeRel = (0.16, 0)`.
		/**
		 * @struct NkGuiRelSize
		 * @brief Taille d'un bloc tirée de `sizeRel`, déjà convertie en pixels ; `aW` ou `aH` faux veut dire
		 * que cet axe n'est pas contraint.
		 */
		struct NkGuiRelSize {
				bool aW = false, aH = false;
				float32 w = 0.f, h = 0.f;
		};

		/**
		 * @fn NkGuiFlowSizeIgnored
		 * @brief MUTATION DE BANC, `NK_TAILLE_MUTATION=flux` : `size` redevient illisible
		 * pour un conteneur EN FLUX, c'est-a-dire le defaut du 27/09 remis a la
		 * demande. Elle existe pour qu'un temoin puisse ROUGIR -- un critere qui ne
		 * peut pas echouer ne prouve rien.
		 *
		 * ⚠️ ELLE NE MET RIEN EN CACHE, ET C'EST LA DIFFERENCE AVEC CELLE DE
		 *    `sizeRel`. Un `static const bool` initialise une fois par PROCESSUS
		 *    obligerait le banc a se relancer pour comparer les deux mondes ; ici il
		 *    pose la variable entre deux montages et lit les deux images dans le meme
		 *    processus, ce qui rend la comparaison pixel a pixel possible. Le cout est
		 *    un `getenv` par conteneur au montage, pas par image.
		 * @return Vrai sous la mutation de banc NK_TAILLE_MUTATION=flux.
		 */
		inline bool NkGuiFlowSizeIgnored() noexcept {
			const char *v = getenv("NK_TAILLE_MUTATION");
			return v && v[0] == 'f';
		}

		/**
		 * @fn NkGuiReadRelativeSize
		 * @brief Lit la taille relative (`sizeRel`) d'un bloc dans une région.
		 * @param b Le bloc.
		 * @param region La région du parent, en pixels.
		 * @return La taille en pixels (fraction × taille de `region`, bornée par `minSize` et `maxSize`) ;
		 * axes non contraints si `sizeRel` manque ou n'a pas deux nombres.
		 */
		inline NkGuiRelSize NkGuiReadRelativeSize(const NkArchive &b, const NkRect &region) noexcept {
			NkGuiRelSize t;
			// MUTATION DE BANC, NK_TAILLE_MUTATION=absolu : `sizeRel` est ignore, et la
			// disposition redevient celle du flux. Elle sert a prouver que le critere des
			// deux fenetres teste quelque chose ; sans la variable, rien ne change.
			static const bool kIgnore = []() {
				const char *v = getenv("NK_TAILLE_MUTATION");
				return v && v[0] == 'a';
			}();
			if (kIgnore)
				return t;
			const NkArchiveNode *nr = b.FindNode(NkStringView("sizeRel"));
			if (!nr)
				return t;
			float32 v[4];
			if (NkGNumbersInLexeme(nr->Lexeme(), v, 4u) < 2u)
				return t; // `sizeRel = 0.16` n'est pas un vecteur : la validation le dit
			float32 mn[4] = {0.f, 0.f, 0.f, 0.f};
			float32 mx[4] = {0.f, 0.f, 0.f, 0.f};
			const NkArchiveNode *nmn = b.FindNode(NkStringView("minSize"));
			const NkArchiveNode *nmx = b.FindNode(NkStringView("maxSize"));
			if (nmn)
				(void)NkGNumbersInLexeme(nmn->Lexeme(), mn, 4u);
			if (nmx)
				(void)NkGNumbersInLexeme(nmx->Lexeme(), mx, 4u);
			if (v[0] > 0.f) {
				t.aW = true;
				t.w = region.w * v[0];
				if (mn[0] > 0.f && t.w < mn[0])
					t.w = mn[0];
				if (mx[0] > 0.f && t.w > mx[0])
					t.w = mx[0];
			}
			if (v[1] > 0.f) {
				t.aH = true;
				t.h = region.h * v[1];
				if (mn[1] > 0.f && t.h < mn[1])
					t.h = mn[1];
				if (mx[1] > 0.f && t.h > mx[1])
					t.h = mx[1];
			}
			return t;
		}

		/**
		 * @fn NkGuiReadPlacement
		 * @brief Lit le placement absolu (`pos`, `size`) d'un bloc dans une région.
		 * @param w Le bloc du widget.
		 * @param reg La région du parent, en pixels ; `pos` s'y ajoute.
		 * @param heightRow Hauteur par défaut d'un widget non conteneur, en pixels.
		 * @param container Vrai : sans `size`, le bloc remplit le reste de la région.
		 * @return Le placement ; `pose` faux sans `pos` à deux nombres, `aSize` vrai si `size` est lu.
		 */
		inline NkGuiPlacement NkGuiReadPlacement(const NkArchive &w, const NkRect &reg, float32 heightRow,
												 bool container) noexcept {
			NkGuiPlacement pl;
			const NkArchiveNode *np = w.FindNode(NkStringView("pos"));
			if (!np)
				return pl;
			float32 v[4];
			if (NkGNumbersInLexeme(np->Lexeme(), v, 4u) < 2u)
				return pl; // `pos = 3` n'est pas un point : la validation le dit deja
			pl.placed = true;
			pl.rect.x = reg.x + v[0];
			pl.rect.y = reg.y + v[1];
			pl.rect.w = container ? (reg.w - v[0]) : 0.f;
			pl.rect.h = container ? (reg.h - v[1]) : heightRow;
			const NkArchiveNode *ns = w.FindNode(NkStringView("size"));
			if (ns && NkGNumbersInLexeme(ns->Lexeme(), v, 4u) >= 2u) {
				pl.aSize = true;
				pl.rect.w = v[0];
				pl.rect.h = v[1];
			}
			return pl;
		}

		/**
		 * @fn PutTwoDigits
		 * @brief Deux chiffres, zero devant, sans passer par la bibliotheque C.
		 *
		 * ⚠️ ELLE EXISTE PARCE QU'UN FORMATAGE PEUT DEPENDRE DE LA CULTURE. Ce
		 *    depot a deja vu un `%.2f` rendre « 0,9 » en fr-FR la ou un point
		 *    etait attendu. Des chiffres poses un par un ne dependent de rien.
		 * @param out Le tampon.
		 * @param pos La position d'écriture, avancée de 2.
		 * @param v La valeur, bornée à [0, 99].
		 */
		inline void PutTwoDigits(char *out, int32 &pos, int32 v) noexcept {
			if (v < 0)
				v = 0;
			if (v > 99)
				v = 99;
			out[pos++] = (char)('0' + (v / 10));
			out[pos++] = (char)('0' + (v % 10));
		}

		/**
		 * @fn NkGuiFlag
		 * @brief Vrai si le lexeme de `flags` contient CE drapeau. On travaille sur le
		 * TEXTE : `flags = NoTitleBar | NoMove` est un JETON NU, le lecteur ne
		 * construit aucune liste (il le dit lui-meme), donc c'est au CONSOMMATEUR
		 * de l'analyser -- exactement comme `items` et `values` plus haut.
		 * @param b Le bloc.
		 * @param name Le drapeau cherché.
		 * @return Vrai si le lexème `flags` contient ce drapeau.
		 */
		inline bool NkGuiFlag(const NkArchive &b, const char *name) noexcept {
			const NkArchiveNode *n = b.FindNode(NkStringView("flags"));
			if (!n)
				return false;
			const NkStringView lex = n->Lexeme();
			uint32 l = 0;
			while (name[l])
				++l;
			if (l == 0u || (uint32)lex.Size() < l)
				return false;
			for (uint32 i = 0; i + l <= (uint32)lex.Size(); ++i) {
				uint32 k = 0;
				while (k < l && lex.Data()[i + k] == name[k])
					++k;
				if (k != l)
					continue;
				// ⚠️ ET IL FAUT VERIFIER LA FRONTIERE : sans elle, `NoMove` serait
				//    trouve dans un hypothetique `NoMoveX`. Un drapeau est un
				//    identifiant ENTIER, pas une sous-chaine.
				const char c = (i + l < (uint32)lex.Size()) ? lex.Data()[i + l] : ' ';
				const bool next =
					(c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
				if (!next)
					return true;
			}
			return false;
		}

		/// Une couleur `#RRGGBB` / `#RRGGBBAA` du format, en `NkColor`.
		/// ⚠️ PAS DE PARSEUR MAISON : `NkColorF::FromHex` existe dans NKMath et
		///    traite les deux longueurs. En reecrire un ici aurait donne deux
		///    lectures d'une meme couleur, qui finissent par diverger.
		// ─────────────────────────────────────────────────────────────────────
		//  LES HACHURES — P11, et la marque d'une zone non servie
		// ─────────────────────────────────────────────────────────────────────
		//  🔴 ELLES ETAIENT ECRITES DANS LE `case Host`, ET P11 EN DEMANDAIT UNE
		//     SECONDE COPIE. « Une proposition non appliquee doit se voir au
		//     premier coup d'oeil, partout » (doc 09 §1 P11) -- donc sur une
		//     surface quelconque, pas seulement sur une zone vide. Recopier la
		//     boucle aurait donne deux motifs qui se seraient mis a differer :
		//     ce depot a deja paye « deux compteurs sans code commun ».
		//
		//  ⚠️ LE MOTIF DIT « RIEN N'EST MONTE ICI » **ET** « PAS ENCORE A VOUS ».
		//     Les deux sens se rejoignent : une surface hachuree n'est pas une
		//     surface ordinaire. C'est aussi pour ca qu'aucun contenu
		//     d'application ne doit lui ressembler.
		/**
		 * @fn NkGuiHatch
		 * @brief Hachure une zone : le motif qui dit « rien n'est monté ici » ou « pas encore à vous ».
		 * @param dl La liste de dessin.
		 * @param zone La zone, en pixels ; vide : rien.
		 * @param line La couleur des hachures.
		 * @param step L'écart entre deux hachures, en pixels ; 0 ou moins : rien.
		 */
		inline void NkGuiHatch(NkGuiDrawList &dl, const NkRect &zone, const NkColor &line,
							   float32 step = 12.f) noexcept {
			if (zone.w <= 0.f || zone.h <= 0.f || step <= 0.f)
				return;
			for (float32 d = 0.f; d < zone.w + zone.h; d += step) {
				float32 x0 = zone.x + d, y0 = zone.y;
				float32 x1 = zone.x, y1 = zone.y + d;
				if (x0 > zone.x + zone.w) {
					y0 += x0 - (zone.x + zone.w);
					x0 = zone.x + zone.w;
				}
				if (y1 > zone.y + zone.h) {
					x1 += y1 - (zone.y + zone.h);
					y1 = zone.y + zone.h;
				}
				if (y0 <= zone.y + zone.h && x1 <= zone.x + zone.w)
					dl.AddLine({x0, y0}, {x1, y1}, line, 1.f);
			}
		}

		// ─────────────────────────────────────────────────────────────────────
		//  LA SEULE PORTE QUI LIT UNE COULEUR — hexadécimal OU jeton `@nom`
		// ─────────────────────────────────────────────────────────────────────
		//  🔴 IL Y EN AVAIT DEUX (mesure du 27/09). Celle-ci, et
		//     `NkGuiColorFromLexeme` dans `NkGuiInteraction.h` : deux
		//     implémentations indépendantes de la même syntaxe, l'une par
		//     `NkColorF::FromHex`, l'autre par `NkParseHex` et des décalages à la
		//     main. Elles s'accordaient ; rien ne les y obligeait. La seconde est
		//     devenue un renvoi vers celle-ci. *Deux analyseurs du même texte
		//     finissent par ne plus être d'accord sur ce qu'il dit.*
		//
		//  ⚠️ `@nom` EST RÉSOLU ICI, PAS DANS UNE PASSE SUR L'ARCHIVE (P1). Une
		//     passe aurait remplacé le jeton par sa valeur dans le document, qui
		//     aurait donc perdu son thème à la première sauvegarde — et changer
		//     de thème aurait exigé de tout relire. Voir l'en-tête de
		//     `NkGuiTokens.h`.
		//
		//  ⚠️ UN JETON INCONNU REND FAUX, il ne rend pas NOIR. Une couleur
		//     absente se compte (`unpaintedAppearances`) et se voit ; un noir
		//     inventé se confondrait avec un choix.
		inline bool NkGuiColor(NkStringView lex, NkColor &out) noexcept {
			const uint32 n = (uint32)lex.Size();
			if (n == 0u)
				return false;
			if (lex.Data()[0] == '@') {
				const NkGuiTokenTable *t = NkGuiTokensSet();
				return t && t->Resolve(lex, out);
			}
			if ((n != 7u && n != 9u) || lex.Data()[0] != '#')
				return false;
			char buf[10];
			for (uint32 i = 0; i < n; ++i)
				buf[i] = lex.Data()[i];
			buf[n] = '\0';
			out = math::NkColorF::FromHex(buf).ToColor();
			return true;
		}

		/**
		 * @struct NkGuiRestAppearance
		 * @brief ── L'APPARENCE AU REPOS, LUE UNE FOIS ────────────────────────────────────
		 * Ce que le document ecrit dans `appearance { ... }` SANS parenthese d'etat.
		 *
		 * ⚠️ LE REPOS SEUL, ET C'EST UNE LIMITE ASSUMEE. `appearance(Hover)` decrit
		 *    un etat que ce monteur ne peut pas atteindre -- il monte l'etat au repos,
		 *    il n'a ni souris ni focus. Il les compte deja (`unappliedStates`) ; les
		 *    peindre serait mentir sur ce qu'on voit.
		 */
		struct NkGuiRestAppearance {
				NkColor background{0, 0, 0, 0};
				NkColor ink{0, 0, 0, 0};
				float32 radius = -1.f;
				bool aBackground = false;
				bool hasInk = false;
				/// P11 — `appearance { pattern = Hatch }`. « Une proposition non
				/// appliquee doit se voir au premier coup d'oeil, PARTOUT. La
				/// couleur seule ne suffit pas (daltonisme), et la hachure est
				/// deja le langage du monteur pour "zone non servie" — ici, pour
				/// "pas encore a vous". » (doc 09 §1 P11)
				bool aHatches = false;
				/// Les proprietes ECRITES que ce monteur ne rend pas. Comptees, jamais tues.
				uint32 notRendered = 0;
		};

		/**
		 * @fn NkGuiStateIsRest
		 * @brief Le lexeme d'etat d'un bloc dit-il LE REPOS ? `$state` porte la parenthese
		 * entiere telle qu'ecrite : `(Normal)`, `(  Normal  )`, `(Hover)`.
		 * @param lexeme Le lexème d'état, parenthèse comprise.
		 * @return Vrai s'il désigne le repos (Normal).
		 */
		inline bool NkGuiStateIsRest(NkStringView lexeme) noexcept {
			// `$state` porte la parenthese entiere telle qu'ecrite :
			// `(Normal)`, `(  Normal  )`, `(Hover)`.
			for (uint32 i = 0; i + 5u < (uint32)lexeme.Size() + 1u; ++i) {
				if (lexeme.Data()[i] == 'N' && i + 6u <= (uint32)lexeme.Size()) {
					bool ok = true;
					const char *m = "Normal";
					for (uint32 j = 0; j < 6u; ++j)
						if (lexeme.Data()[i + j] != m[j])
							ok = false;
					if (ok)
						return true;
				}
			}
			return false;
		}

		/**
		 * @fn NkGuiReadRestAppearance
		 * @brief Lit l'apparence au repos d'un widget (fond, encre, rayon), la seule que ce monteur peint.
		 * @param w Le bloc du widget.
		 * @return L'apparence ; rien de déclaré sans corps.
		 */
		inline NkGuiRestAppearance NkGuiReadRestAppearance(const NkArchive &w) noexcept {
			NkGuiRestAppearance a;
			const NkArchiveNode *body = NkGMountBody(w);
			if (!body)
				return a;
			for (uint32 k = 0; k < (uint32)body->array.Size(); ++k) {
				if (!body->array[k].IsObject() || !body->array[k].object)
					continue;
				const NkArchive &ap = *body->array[k].object;
				if (!NkGWordEqual(NkGuiArchive::TypeOf(ap), "appearance"))
					continue;
				// ⚠️ LA PARENTHESE D'ETAT EST LE FILTRE, et elle se lit par la MEME porte
				//    que le compteur `unappliedStates` juste au-dessus. Deux lectures de
				//    l'etat finiraient par ne plus etre d'accord sur ce qu'est « le repos ».
				const NkStringView st = NkGuiArchive::StateOf(ap);
				if (st.Size() > 0 && !NkGuiStateIsRest(st))
					continue;
				if (NkGA(ap, "radius"))
					a.radius = NkGCount(ap, "radius", -1.f);
				// P11 : `pattern = Hatch`. Un motif que ce monteur ne connait pas
				// se COMPTE au lieu d'en peindre un autre -- une surface pointillee
				// la ou le document demandait des hachures dirait faux.
				if (NkGA(ap, "pattern")) {
					if (NkGWordEqual(NkStringView(NkGText(ap, "pattern", "").CStr()), "Hatch"))
						a.aHatches = true;
					else
						++a.notRendered;
				}
				if (NkGA(ap, "font"))
					++a.notRendered; // la chasse : le monteur n'a qu'une fonte
				const NkArchiveNode *c2 = NkGMountBody(ap);
				if (!c2)
					continue;
				for (uint32 j = 0; j < (uint32)c2->array.Size(); ++j) {
					if (!c2->array[j].IsObject() || !c2->array[j].object)
						continue;
					const NkArchive &sub = *c2->array[j].object;
					const NkStringView ts = NkGuiArchive::TypeOf(sub);
					const NkArchiveNode *nc = sub.FindNode(NkStringView("color"));
					// 🔴 UNE COULEUR ILLISIBLE DISPARAISSAIT SANS TRACE (27/09). Ces
					//    deux lignes rendaient `false` et personne ne comptait : un
					//    `fill` dont la couleur est mal écrite — ou, depuis P1, un
					//    jeton `@nom` que le thème ne connaît pas — laissait le
					//    widget EXACTEMENT comme s'il n'avait rien demandé. C'est
					//    la faute que tout ce fichier sert à rendre impossible :
					//    *un document rendu autrement que demandé n'a pas l'air
					//    cassé, il a l'air normal.*
					//
					//    Trouvé par le témoin de P1, qui exigeait le compteur avant
					//    d'avoir regardé s'il existait.
					if (NkGWordEqual(ts, "fill") && nc) {
						a.aBackground = NkGuiColor(nc->Lexeme(), a.background);
						if (!a.aBackground)
							++a.notRendered;
					} else if (NkGWordEqual(ts, "text") && nc) {
						a.hasInk = NkGuiColor(nc->Lexeme(), a.ink);
						if (!a.hasInk)
							++a.notRendered;
					} else if (NkGWordEqual(ts, "shadow") || NkGWordEqual(ts, "stroke"))
						++a.notRendered;
				}
			}
			return a;
		}

