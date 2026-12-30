/**
 * @file NkSVGStyle.inl
 * @brief Le style du codec SVG (SECTION 6) : l'application des attributs CSS et des attributs individuels,
 *        les feuilles <style>, les références url(#...).
 * @note Morceau de NkSVGCodec.cpp, inclus DANS son espace de noms anonyme, après NkSVGPath.inl : il ne se
 *       compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

		// ─────────────────────────────────────────────────────────────────────────────
		// SECTION 6 : Style : application des attributs CSS / individuels
		// ─────────────────────────────────────────────────────────────────────────────

		void ApplyAttrToStyle(NkSVGStyle &s, const char *name, const char *value) noexcept {
			if (!name || !value)
				return;
			if (SvgStrCmp(name, "fill") == 0)
				s.fill = NkSVGColor::Parse(value);
			else if (SvgStrCmp(name, "stroke") == 0)
				s.stroke = NkSVGColor::Parse(value);
			else if (SvgStrCmp(name, "stroke-width") == 0)
				s.strokeWidth = ParseFloat(value);
			else if (SvgStrCmp(name, "opacity") == 0)
				s.opacity = ParseFloat(value);
			else if (SvgStrCmp(name, "fill-opacity") == 0)
				s.fillOpacity = ParseFloat(value);
			else if (SvgStrCmp(name, "stroke-opacity") == 0)
				s.strokeOpacity = ParseFloat(value);
			else if (SvgStrCmp(name, "fill-rule") == 0)
				s.fillEvenOdd = (SvgStrCmp(value, "evenodd") == 0);
			else if (SvgStrCmp(name, "display") == 0)
				s.visible = SvgStrCmp(value, "none") != 0;
			else if (SvgStrCmp(name, "visibility") == 0)
				s.visible = SvgStrCmp(value, "hidden") != 0;
			else if (SvgStrCmp(name, "stroke-linecap") == 0) {
				if (SvgStrCmp(value, "round") == 0)
					s.strokeLineCap = NkSVGLineCap::NK_SVGLineCap_Round;
				else if (SvgStrCmp(value, "square") == 0)
					s.strokeLineCap = NkSVGLineCap::NK_SVGLineCap_Square;
				else
					s.strokeLineCap = NkSVGLineCap::NK_SVGLineCap_Butt;
			} else if (SvgStrCmp(name, "stroke-linejoin") == 0) {
				if (SvgStrCmp(value, "round") == 0)
					s.strokeLineJoin = NkSVGLineJoin::NK_SVGLineJoin_Round;
				else if (SvgStrCmp(value, "bevel") == 0)
					s.strokeLineJoin = NkSVGLineJoin::NK_SVGLineJoin_Bevel;
				else
					s.strokeLineJoin = NkSVGLineJoin::NK_SVGLineJoin_Miter;
			} else if (SvgStrCmp(name, "stroke-dasharray") == 0) {
				s.nDashes = 0;
				if (StrCaseCmp(value, "none") != 0) {
					const char *p = value;
					float32 sum = 0.f;
					while (*p && s.nDashes < NkSVGStyle::kMaxDashes) {
						p = SkipWSComma(p);
						if (!*p)
							break;
						const char *e = nullptr;
						float32 v = ParseFloat(p, &e);
						if (e == p)
							break;
						p = e;
						if (v < 0.f)
							v = 0.f; // une longueur negative invalide le motif (norme)
						s.dashes[s.nDashes++] = v;
						sum += v;
					}
					// UN MOTIF DE SOMME NULLE EST UN TRAIT CONTINU, pas un trait
					// invisible : la norme le dit, et l'oubli ferait disparaitre le
					// trait au lieu de le laisser plein.
					if (sum <= 0.f)
						s.nDashes = 0;
				}
			} else if (SvgStrCmp(name, "stroke-dashoffset") == 0) {
				s.dashOffset = ParseFloat(value);
			} else if (SvgStrCmp(name, "mix-blend-mode") == 0) {
				// PEINTS parce qu'ils ne coutent rien : le rasteriseur lit deja la
				// destination pour composer. Les autres modes demanderaient un calque
				// isole par groupe -- ils sont nommes au decodage, pas devines.
				if (SvgStrCmp(value, "multiply") == 0)
					s.blend = NkSVGBlend::NK_SVGBlend_Multiply;
				else if (SvgStrCmp(value, "screen") == 0)
					s.blend = NkSVGBlend::NK_SVGBlend_Screen;
				else
					s.blend = NkSVGBlend::NK_SVGBlend_Normal;
			} else if (SvgStrCmp(name, "stroke-miterlimit") == 0) {
				const float32 ml = ParseFloat(value);
				s.strokeMiterLimit = (ml >= 1.f) ? ml : 1.f;
			}
		}

		/// @brief Parse un bloc de declarations « key:value;key:value ».
		/// @param important  false : n'applique QUE les declarations ordinaires ;
		///                   true  : n'applique QUE celles marquees `!important`.
		///                   Deux passes, parce que `!important` ne se contente pas
		///                   de gagner contre ses voisines : il gagne contre TOUT ce
		///                   qui vient apres, y compris le style inline.
		void ApplyCSSStyle(NkSVGStyle &s, const char *css, bool important = false) noexcept {
			if (!css)
				return;
			const char *p = css;
			while (*p) {
				// Lit le nom de la propriete.
				char name[64];
				int32 ni = 0;
				while (*p && *p != ':' && *p != ';' && ni + 1 < (int32)sizeof(name)) {
					if (!IsSpace(*p))
						name[ni++] = *p;
					++p;
				}
				name[ni] = 0;
				if (*p != ':') {
					while (*p && *p != ';')
						++p;
					if (*p)
						++p;
					continue;
				}
				++p;
				while (IsSpace(*p))
					++p;
				// Lit la valeur (peut etre longue : rgb(...) etc., on prend 255 chars).
				char val[256];
				int32 vi = 0;
				while (*p && *p != ';' && vi + 1 < (int32)sizeof(val))
					val[vi++] = *p++;
				val[vi] = 0;
				// Trim trailing whitespace.
				while (vi > 0 && IsSpace(val[vi - 1]))
					val[--vi] = 0;
				// « !important » : on le RETIRE de la valeur et on note son rang.
				bool isImportant = false;
				{
					// « !important » fait DIX caracteres : son debut est a k-9. Le
					// decalage d'un seul caractere ne provoque aucune erreur -- la
					// declaration passe simplement pour ordinaire, et le style inline
					// la bat. C'est le genre de defaut qu'aucun compilateur ne voit
					// et qu'un banc attrape en une ligne.
					int32 k = vi - 1;
					while (k >= 0 && IsSpace(val[k]))
						--k;
					if (k >= 9) {
						char *start = val + (k - 9);
						if (StrCaseCmp(start, "!important") == 0) {
							isImportant = true;
							*start = 0;
							int32 j = (k - 9) - 1;
							while (j >= 0 && IsSpace(val[j]))
								val[j--] = 0;
						}
					}
				}
				if (isImportant == important)
					ApplyAttrToStyle(s, name, val);
				if (*p == ';')
					++p;
			}
		}

		// ═════════════════════════════════════════════════════════════════════════════
		// LE CSS DE <style> : CE QUI REND LISIBLES LES SVG DES AUTRES OUTILS
		// -----------------------------------------------------------------------------
		// Illustrator, Figma et Inkscape factorisent les styles dans un <style> et ne
		// laissent sur les elements qu'un `class="st0"`. Sauter ce bloc -- ce que le
		// codec faisait -- revient a rendre ces fichiers SANS AUCUNE COULEUR : tout
		// retombe sur le noir par defaut. C'est le palier qui ouvre le plus de
		// fichiers d'un coup, apres <use>.
		//
		// L'ORDRE DE PRIORITE EST CELUI DE LA NORME, et il n'est pas intuitif :
		//   attributs de presentation  <  regles CSS  <  style="" inline  <  !important
		// Autrement dit une regle CSS ECRASE un `fill="red"` ecrit sur l'element. Le
		// codec faisait l'inverse pour le couple attribut / style inline (les attributs
		// gagnaient) : corrige ici, et le banc le fige.
		//
		// CE QUI N'EST PAS FAIT, et qui est dit : les combinateurs (`a b`, `a > b`),
		// les pseudo-classes, les media queries. Un selecteur qu'on ne sait pas lire
		// est IGNORE ET NOMME plutot qu'apparie de travers -- appliquer une regle au
		// mauvais element est pire que ne pas l'appliquer.
		// ═════════════════════════════════════════════════════════════════════════════
		struct NkCssRule {
				char type[32] = {0}; ///< « rect » ; vide = `*`
				char cls[64] = {0};	 ///< « st0 » sans le point ; vide = aucune
				char id[64] = {0};	 ///< sans le dièse ; vide = aucun
				char decl[512] = {0};
				int32 spec = 0;	 ///< 100 par id, 10 par classe, 1 par type
				int32 order = 0; ///< depart l'egalite : la derniere ecrite gagne
		};

		/// @brief Decompose UN selecteur simple (« rect.st0#a ») en ses trois parties.
		/// @return false si on y voit autre chose (combinateur, pseudo-classe...).
		bool ReadSelector(const char *start, const char *end, NkCssRule &r) noexcept {
			int32 n = 0;
			char current = 't'; // t=type, c=classe, i=id
			char *target = r.type;
			usize cap = sizeof(r.type);
			for (const char *p = start; p < end; ++p) {
				const char c = *p;
				if (IsSpace(c)) {
					// un espace SEPARE deux selecteurs : c'est un combinateur
					const char *q = p;
					while (q < end && IsSpace(*q))
						++q;
					if (q < end)
						return false;
					break;
				}
				if (c == '>' || c == '+' || c == '~' || c == ':' || c == '[')
					return false;
				if (c == '.' || c == '#') {
					current = (c == '.') ? 'c' : 'i';
					target = (c == '.') ? r.cls : r.id;
					cap = (c == '.') ? sizeof(r.cls) : sizeof(r.id);
					n = 0;
					continue;
				}
				if (c == '*') {
					if (current == 't')
						continue; // `*` = pas de contrainte de type
					return false;
				}
				if ((usize)n + 1 < cap)
					target[n++] = c;
				target[n] = 0;
			}
			r.spec = (r.id[0] ? 100 : 0) + (r.cls[0] ? 10 : 0) + (r.type[0] ? 1 : 0);
			return true;
		}

		/// @brief Collecte toutes les regles de tous les blocs <style> du document. Une
		/// PRE-PASSE, comme l'index des id : une regle peut etre ecrite APRES les
		/// elements qu'elle habille.
		void CollectCSS(const char *start, const char *end, NkVector<NkCssRule> &out, NkSkipList &skips) noexcept {
			int32 order = 0;
			const char *p = start;
			while (p < end) {
				// trouver « <style »
				while (p < end && !(p[0] == '<' && (p + 6) < end && SvgStrNCmp(p + 1, "style", 5) == 0 &&
									(IsSpace(p[6]) || p[6] == '>')))
					++p;
				if (p >= end)
					break;
				while (p < end && *p != '>')
					++p;
				if (p < end)
					++p;
				const char *bodyStart = p;
				while (p + 7 < end && !(p[0] == '<' && p[1] == '/' && SvgStrNCmp(p + 2, "style", 5) == 0))
					++p;
				const char *bodyEnd = p;

				// le corps, sans le CDATA ni les commentaires
				const char *c = bodyStart;
				while (c < bodyEnd) {
					if (SvgStrNCmp(c, "<![CDATA[", 9) == 0) {
						c += 9;
						continue;
					}
					if (SvgStrNCmp(c, "]]>", 3) == 0) {
						c += 3;
						continue;
					}
					if (SvgStrNCmp(c, "/*", 2) == 0) {
						c += 2;
						while (c + 1 < bodyEnd && !(c[0] == '*' && c[1] == '/'))
							++c;
						c = (c + 1 < bodyEnd) ? c + 2 : bodyEnd;
						continue;
					}
					if (IsSpace(*c)) {
						++c;
						continue;
					}
					// « selecteurs { declarations } »
					const char *selStart = c;
					while (c < bodyEnd && *c != '{')
						++c;
					if (c >= bodyEnd)
						break;
					const char *selEnd = c;
					++c;
					const char *declStart = c;
					while (c < bodyEnd && *c != '}')
						++c;
					const char *declEnd = c;
					if (c < bodyEnd)
						++c;
					if (selStart >= selEnd)
						continue;
					// une @-regle (@media, @font-face...) : dite, pas devinee
					if (*selStart == '@') {
						if (skips.Record("css-at-rule"))
							logger.Warn("[SVG] regle CSS « @ » (media, font-face...) non appliquee.");
						continue;
					}
					// les selecteurs sont separes par des virgules
					const char *a = selStart;
					while (a < selEnd) {
						const char *b = a;
						while (b < selEnd && *b != ',')
							++b;
						const char *start2 = a, *end2 = b;
						while (start2 < end2 && IsSpace(*start2))
							++start2;
						while (end2 > start2 && IsSpace(end2[-1]))
							--end2;
						if (start2 < end2 && out.Size() < 512u) {
							NkCssRule r;
							if (ReadSelector(start2, end2, r)) {
								usize k = 0;
								for (const char *d = declStart; d < declEnd && k + 1 < sizeof(r.decl); ++d)
									r.decl[k++] = *d;
								r.decl[k] = 0;
								r.order = order++;
								out.PushBack(r);
							} else if (skips.Record("css-selecteur")) {
								logger.Warn("[SVG] selecteur CSS non gere (combinateur, pseudo-classe, "
											"attribut) -- la regle est IGNOREE plutot qu'appliquee de travers.");
							}
						}
						a = (b < selEnd) ? b + 1 : selEnd;
					}
				}
				p = bodyEnd;
			}
		}

		/// @brief La regle s'applique-t-elle a cet element ?
		bool CorrespondCSS(const NkCssRule &r, const char *tag, const char *classes, const char *id) noexcept {
			if (r.type[0] && (!tag || SvgStrCmp(r.type, tag) != 0))
				return false;
			if (r.id[0] && (!id || SvgStrCmp(r.id, id) != 0))
				return false;
			if (r.cls[0]) {
				if (!classes)
					return false;
				// `class` porte une LISTE de noms separes par des blancs
				const usize n = SvgStrLen(r.cls);
				const char *p = classes;
				while (*p) {
					while (*p && IsSpace(*p))
						++p;
					const char *start = p;
					while (*p && !IsSpace(*p))
						++p;
					if ((usize)(p - start) == n && SvgStrNCmp(start, r.cls, n) == 0)
						return true;
				}
				return false;
			}
			return true;
		}

		/// @brief Fusionne les attributs d'un element sur un style herite.
		/// Ordre : (1) parent, (2) attribut "style" inline, (3) attributs individuels.
		/// LA CASCADE, dans l'ordre de la norme -- et il n'est pas intuitif :
		///   parent  <  attributs de presentation  <  regles CSS  <  style=""  <  !important
		/// Le codec appliquait `style=""` AVANT les attributs, donc un `fill="red"`
		/// ecrase par un `style="fill:blue"` gagnait quand meme. Corrige ici.
		/// @param regles  les regles du document, ou nullptr (aucun <style>)
		NkSVGStyle MergeStyle(const NkSVGStyle &parent, const NkAttrPair *attrs, int32 n,
							  const NkVector<NkCssRule> *rules = nullptr, const char *tag = nullptr) noexcept {
			NkSVGStyle s = parent;
			const char *css = FindAttr(attrs, n, "style");

			// 1. les attributs de presentation (le plus faible)
			for (int32 i = 0; i < n; ++i) {
				if (SvgStrCmp(attrs[i].name, "style") == 0)
					continue;
				ApplyAttrToStyle(s, attrs[i].name, attrs[i].value);
			}

			// 2. les regles CSS, par SPECIFICITE croissante ; a egalite, la derniere
			//    ecrite gagne (l'ordre du fichier, comme dans un navigateur).
			if (rules && !rules->IsEmpty()) {
				const char *cls = FindAttr(attrs, n, "class");
				const char *id = FindAttr(attrs, n, "id");
				for (int32 pass = 0; pass < 2; ++pass) { // 0 = ordinaires, 1 = !important
					// tri par insertion a la volee : on cherche, a chaque tour, la
					// regle applicable de rang immediatement superieur au precedent.
					int32 lastSpec = -1, lastOrder = -1;
					for (;;) {
						const NkCssRule *chosen = nullptr;
						for (uint32 i = 0; i < rules->Size(); ++i) {
							const NkCssRule &r = (*rules)[i];
							const int32 rank = r.spec;
							if (rank < lastSpec || (rank == lastSpec && r.order <= lastOrder))
								continue;
							if (!CorrespondCSS(r, tag, cls, id))
								continue;
							if (!chosen || rank < chosen->spec || (rank == chosen->spec && r.order < chosen->order))
								chosen = &r;
						}
						if (!chosen)
							break;
						ApplyCSSStyle(s, chosen->decl, pass == 1);
						lastSpec = chosen->spec;
						lastOrder = chosen->order;
					}
					// 3. le style inline, plus fort que toute regle -- mais dans la
					//    MEME passe, pour que `!important` d'une regle batte un inline
					//    ordinaire, comme la norme le demande.
					if (css)
						ApplyCSSStyle(s, css, pass == 1);
				}
			} else if (css) {
				ApplyCSSStyle(s, css, false);
				ApplyCSSStyle(s, css, true);
			}
			return s;
		}

		// ─────────────────────────────────────────────────────────────────────────────
		// Helpers gradients : url(#id), props CSS, refs fill/stroke, lecture de <stop>
		// ─────────────────────────────────────────────────────────────────────────────

		/// @brief Extrait l'id d'une valeur "url(#id)" -> out. @return true si match.
		bool ParseUrlRef(const char *v, char *out, usize outSz) noexcept {
			if (!v)
				return false;
			const char *p = SkipWS(v);
			if (SvgStrNCmp(p, "url(", 4) != 0)
				return false;
			p += 4;
			p = SkipWS(p);
			if (*p == '#')
				++p;
			usize i = 0;
			while (*p && *p != ')' && i + 1 < outSz) {
				if (!IsSpace(*p))
					out[i++] = *p;
				++p;
			}
			out[i] = 0;
			return i > 0;
		}

		/// @brief Recupere une propriete d'un attribut style="a:b;c:d". @return true si trouvee.
		bool GetCSSProp(const char *css, const char *prop, char *out, usize outSz) noexcept {
			if (!css)
				return false;
			const usize plen = SvgStrLen(prop);
			const char *p = css;
			while (*p) {
				const char *ns = p;
				while (*p && *p != ':' && *p != ';')
					++p;
				const char *n0 = ns;
				const char *nend = p;
				while (n0 < nend && IsSpace(*n0))
					++n0;
				while (nend > n0 && IsSpace(nend[-1]))
					--nend;
				const bool match = ((usize)(nend - n0) == plen) && SvgStrNCmp(n0, prop, plen) == 0;
				if (*p == ':') {
					++p;
					while (*p && IsSpace(*p))
						++p;
					const char *vs = p;
					while (*p && *p != ';')
						++p;
					const char *ve = p;
					while (ve > vs && IsSpace(ve[-1]))
						--ve;
					if (match) {
						usize i = 0;
						for (const char *q = vs; q < ve && i + 1 < outSz; ++q)
							out[i++] = *q;
						out[i] = 0;
						return true;
					}
				}
				if (*p == ';')
					++p;
			}
			return false;
		}

		/// @brief Met a jour un ref (fill/stroke) selon une valeur : url() -> set, sinon clear.
		void UpdateRefFromValue(char *ref, const char *value) noexcept {
			char tmp[64];
			if (value && ParseUrlRef(value, tmp, sizeof(tmp))) {
				SvgStrNCpy(ref, tmp, 63);
				ref[63] = 0;
			} else if (value) {
				ref[0] = 0; // couleur solide ou "none" : annule un gradient herite
			}
		}

		/// @brief Met a jour fillRef/strokeRef (deja herites) selon style="" puis attrs individuels.
		void UpdateRefs(char *fillRef, char *strokeRef, const NkAttrPair *attrs, int32 n) noexcept {
			const char *css = FindAttr(attrs, n, "style");
			if (css) {
				char buf[80];
				if (GetCSSProp(css, "fill", buf, sizeof(buf)))
					UpdateRefFromValue(fillRef, buf);
				if (GetCSSProp(css, "stroke", buf, sizeof(buf)))
					UpdateRefFromValue(strokeRef, buf);
			}
			for (int32 i = 0; i < n; ++i) {
				if (SvgStrCmp(attrs[i].name, "fill") == 0)
					UpdateRefFromValue(fillRef, attrs[i].value);
				else if (SvgStrCmp(attrs[i].name, "stroke") == 0)
					UpdateRefFromValue(strokeRef, attrs[i].value);
			}
		}

		/// @brief Parse un nombre pouvant finir par '%' (=> /100). @p def si str nul.
		float32 ParsePct(const char *s, float32 def) noexcept {
			if (!s)
				return def;
			const char *e = nullptr;
			float32 v = ParseFloat(s, &e);
			if (e) {
				while (*e && IsSpace(*e))
					++e;
				if (*e == '%')
					v *= 0.01f;
			}
			return v;
		}

		/// @brief Lit un <stop> -> NkGradStop (offset + stop-color * stop-opacity).
		NkGradStop ReadStop(const NkAttrPair *a, int32 n) noexcept {
			NkGradStop st;
			const char *css = FindAttr(a, n, "style");
			char cbuf[80], obuf[32];

			const char *sc = FindAttr(a, n, "stop-color");
			if (!sc && css && GetCSSProp(css, "stop-color", cbuf, sizeof(cbuf)))
				sc = cbuf;
			NkSVGColor col = sc ? NkSVGColor::Parse(sc) : NkSVGColor::Black();

			const char *so = FindAttr(a, n, "stop-opacity");
			if (!so && css && GetCSSProp(css, "stop-opacity", obuf, sizeof(obuf)))
				so = obuf;
			if (so) {
				float32 op = ParseFloat(so);
				if (op < 0.f)
					op = 0.f;
				if (op > 1.f)
					op = 1.f;
				col.a = (uint8)((float32)col.a * op);
			}
			col.none = false;
			st.color = col;
			st.offset = ParsePct(FindAttr(a, n, "offset"), 0.f);
			if (st.offset < 0.f)
				st.offset = 0.f;
			if (st.offset > 1.f)
				st.offset = 1.f;
			return st;
		}

		/// @brief Applique une matrice a tous les points d'une NkShape (in-place).
		void ApplyTransform(NkShape &sh, const NkSVGTransform &m) noexcept {
			for (uint32 i = 0; i < sh.xs.Size(); ++i) {
				float32 x = sh.xs[i], y = sh.ys[i];
				m.Apply(x, y);
				sh.xs[i] = x;
				sh.ys[i] = y;
			}
		}

