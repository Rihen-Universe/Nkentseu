/**
 * @file NkSVGParser.inl
 * @brief L'analyseur du codec SVG (SECTION 8) : le XML lu en flux, la pile des <g>, les définitions (dégradés,
 *        motifs, chemins de découpe, filtres) et la construction des NkShape.
 * @note Morceau de NkSVGCodec.cpp, inclus DANS son espace de noms anonyme, après NkSVGUse.inl : il ne se
 *       compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

		// ─────────────────────────────────────────────────────────────────────────────
		// SECTION 8 : Parser XML stream-based avec stack <g>
		// ─────────────────────────────────────────────────────────────────────────────

		/// @brief Parse les attributs d'une balise jusqu'a '>'. Les noms et valeurs sont
		/// stockes dans des buffers fournis par le caller (nameBuf + attrPool partage).
		int32 ParseTagAttrs(const char *&p, const char *end, NkAttrPair *attrs, char *nameBuf, usize &nameOff,
							usize nameBufSize, char *attrPool, usize &poolOff, usize attrPoolSize) noexcept {
			int32 num = 0;
			while (p < end && *p != '>' && *p != '/') {
				while (p < end && IsSpace(*p))
					++p;
				if (p >= end || *p == '>' || *p == '/')
					break;
				// Nom de l'attribut.
				const usize nameStart = nameOff;
				while (p < end && *p != '=' && !IsSpace(*p) && *p != '>' && *p != '/' && nameOff + 1 < nameBufSize) {
					nameBuf[nameOff++] = *p++;
				}
				if (nameOff < nameBufSize)
					nameBuf[nameOff++] = 0;
				while (p < end && IsSpace(*p))
					++p;
				// Valeur.
				const char *valPtr = "";
				if (p < end && *p == '=') {
					++p;
					while (p < end && IsSpace(*p))
						++p;
					const char q = (*p == '"' || *p == '\'') ? *p++ : ' ';
					valPtr = (const char *)(attrPool + poolOff);
					usize vi = 0;
					while (p < end && *p != q && *p != '>' && poolOff + vi + 1 < attrPoolSize) {
						attrPool[poolOff + vi++] = *p++;
					}
					// Si pool sature, skip le reste pour avancer correctement.
					while (p < end && *p != q && *p != '>')
						++p;
					attrPool[poolOff + vi] = 0;
					poolOff += vi + 1;
					if (*p == q)
						++p;
				}
				if (num < 64) {
					attrs[num].name = nameBuf + nameStart;
					attrs[num].value = valPtr;
					++num;
				}
			}
			return num;
		}

		/// @brief Lit le prochain tag dans le flux XML.
		/// @return 0 = fin, 1 = balise ouvrante, 2 = balise self-close, 3 = balise fermante.
		int32 ReadNextTag(const char *&p, const char *end, char *tagBuf, usize tagBufSize, NkAttrPair *attrs,
						  int32 &outNumAttrs, char *nameBuf, usize &nameOff, usize nameBufSize, char *attrPool,
						  usize &poolOff, usize attrPoolSize) noexcept {
			while (p < end) {
				// Skip texte / espace entre tags.
				while (p < end && *p != '<')
					++p;
				if (p >= end)
					return 0;
				++p;
				// Commentaire <!-- ... -->
				if (p + 2 < end && p[0] == '!' && p[1] == '-' && p[2] == '-') {
					p += 3;
					while (p + 2 < end && !(p[0] == '-' && p[1] == '-' && p[2] == '>'))
						++p;
					if (p + 2 < end)
						p += 3;
					continue;
				}
				// PI <?...?> ou DOCTYPE <!...>
				if (p < end && (*p == '?' || *p == '!')) {
					while (p < end && *p != '>')
						++p;
					if (p < end)
						++p;
					continue;
				}
				// Closing tag </tag>
				if (p < end && *p == '/') {
					++p;
					usize ti = 0;
					while (p < end && *p != '>' && !IsSpace(*p) && ti + 1 < tagBufSize) {
						tagBuf[ti++] = *p++;
					}
					tagBuf[ti] = 0;
					while (p < end && *p != '>')
						++p;
					if (p < end)
						++p;
					outNumAttrs = 0;
					return 3;
				}
				// Opening tag <tag attr=...>
				usize ti = 0;
				while (p < end && *p != '>' && *p != '/' && !IsSpace(*p) && ti + 1 < tagBufSize) {
					tagBuf[ti++] = *p++;
				}
				tagBuf[ti] = 0;
				// On reset les offsets de pool a chaque tag (les valeurs precedentes
				// ne sont plus utilisees apres traitement du tag).
				nameOff = 0;
				poolOff = 0;
				outNumAttrs =
					ParseTagAttrs(p, end, attrs, nameBuf, nameOff, nameBufSize, attrPool, poolOff, attrPoolSize);
				const bool self = (p < end && *p == '/');
				while (p < end && *p != '>')
					++p;
				if (p < end)
					++p;
				return self ? 2 : 1;
			}
			return 0;
		}

		/// @brief Parse l'ensemble du document SVG -> liste de shapes + gradients + viewBox + dim.
		/// @param useCtx    index des id + buffers partages (instanciation par <use>)
		/// @param initialState  nullptr a la racine ; sinon l'etat herite du <use> qui
		///                  instancie ce fragment (sa matrice, son style).
		void ParseSVGDocument(const char *xml, usize xmlLen, NkVector<NkShape> &shapes, NkVector<NkGradient> &gradients,
							  NkVector<NkFilter> &filters, NkVector<NkClipPath> &clips, NkVector<NkPattern> &patterns,
							  float32 &vbX, float32 &vbY, float32 &vbW, float32 &vbH, float32 &svgW, float32 &svgH,
							  NkSkipList &skips, const char *baseDir, NkIGlyphSource *glyphs, NkUseCtx &useCtx,
							  const NkParseState *initialState = nullptr) noexcept {
			const bool root = (initialState == nullptr);
			if (root) {
				vbX = vbY = 0.f;
				vbW = 0.f;
				vbH = 0.f;
				svgW = 0.f;
				svgH = 0.f;
			}

			constexpr usize kAttrPoolSize = 1024 * 1024; // 1 MB par tag
			constexpr usize kNameBufSize = 64 * 1024;	 // 64 KB noms d'attrs
			// LES BUFFERS SONT PARTAGES par tous les niveaux d'instanciation : en
			// reallouer 1 Mo a chaque <use> couterait plus cher que tout le reste du
			// decodage (824 <use> mesures dans Resources/). C'est sur parce que les
			// valeurs d'attributs sont COPIEES avant toute recursion.
			const bool ownsBufs = (useCtx.nameBuf == nullptr);
			if (ownsBufs) {
				useCtx.nameBuf = (char *)NkAlloc(kNameBufSize);
				useCtx.attrPool = (char *)NkAlloc(kAttrPoolSize);
			}
			char *nameBuf = useCtx.nameBuf;
			char *attrPool = useCtx.attrPool;
			if (!nameBuf || !attrPool) {
				if (ownsBufs) {
					if (nameBuf)
						NkFree(nameBuf);
					if (attrPool)
						NkFree(attrPool);
					useCtx.nameBuf = nullptr;
					useCtx.attrPool = nullptr;
				}
				return;
			}
			// L'INDEX, une seule fois pour tout le document.
			if (!useCtx.indexed) {
				useCtx.indexed = true;
				IndexIds(xml, xml + xmlLen, useCtx.index);
				// LE CSS AUSSI EST UNE PRE-PASSE : une regle peut etre ecrite APRES
				// les elements qu'elle habille, et un <style> peut vivre n'importe ou.
				CollectCSS(xml, xml + xmlLen, useCtx.rules, skips);
			}
			usize nameOff = 0, poolOff = 0;

			char tagBuf[64];
			NkAttrPair attrs[64];

			// Stack <g> avec depth max raisonnable.
			constexpr int32 kMaxDepth = 64;
			NkParseState stack[kMaxDepth];
			int32 depth = 0;
			stack[0] = initialState ? *initialState : NkParseState{};

			int32 numAttrs = 0;
			bool gotSvg = false;
			NkTextState text;
			NkFilter curFilter;
			bool inFilter = false;
			NkClipPath curClip;
			bool inClip = false;
			int32 defsBeforeClip = 0;
			uint32 shapesBeforeClip = 0;
			NkPattern curPattern;
			bool inPattern = false;
			int32 defsBeforePattern = 0;
			uint32 shapesBeforePattern = 0;
			int32 nextInstance = 0;
			int32 defsDepth = 0; // > 0 = on est dans <defs> : shapes non rendues
			bool buildingGrad = false;
			NkGradient curGrad; // gradient en cours de construction (stops)
			// BUG FIX : end est calcule UNE seule fois. xml est passe par reference et
			// est avance par le parser ; si on recalcule "xml + xmlLen" a chaque tour,
			// end se decale avec xml et finit par sortir du buffer (SEGV sur memoire
			// non mappee lors du parsing de longs SVG).
			const char *const xmlEnd = xml + xmlLen;
			while (true) {
				const int32 kind =
					ReadNextTag(reinterpret_cast<const char *&>(xml), xmlEnd, tagBuf, sizeof(tagBuf), attrs, numAttrs,
								nameBuf, nameOff, kNameBufSize, attrPool, poolOff, kAttrPoolSize);
				if (kind == 0)
					break;

				if (kind == 3) {
					// Closing tag : depile la stack / la profondeur defs / finalise un gradient.
					if (SvgStrCmp(tagBuf, "text") == 0) {
						// LE CHEMIN D'UN <textPath> est relu ICI, depuis l'element
						// reference : on a l'index des id, et le `d` d'un <path> se
						// reparse avec le meme NkPathBuilder que partout ailleurs.
						NkTextPath path;
						bool hasPath = false;
						if (text.pathRef[0]) {
							const NkIdRange *target = FindId(useCtx, text.pathRef);
							if (target) {
								char dbuf[4096];
								dbuf[0] = 0;
								// ⚠️ « d= » SE TROUVE AUSSI DANS « id= ». Chercher la
								// sous-chaine rendait « arc » (la valeur de l'id) comme
								// trace, et <textPath> ne peignait rien -- sans erreur,
								// sans message. Un attribut se cherche sur sa FRONTIERE :
								// precede d'un blanc ou du nom du tag.
								const char *q = target->fullStart;
								while (q + 1 < target->innerStart &&
									   !(q[0] == 'd' && q[1] == '=' && q > target->fullStart && IsSpace(q[-1])))
									++q;
								if (q + 2 < target->innerStart) {
									q += 2;
									if (*q == '"' || *q == '\'') {
										const char quote = *q++;
										usize k = 0;
										while (q < target->innerStart && *q != quote && k + 1 < sizeof(dbuf))
											dbuf[k++] = *q++;
										dbuf[k] = 0;
									}
								}
								if (dbuf[0]) {
									NkShape tmpSh;
									NkPathBuilder pbc(tmpSh);
									ParsePathD(dbuf, pbc);
									for (uint32 c0 = 0; c0 < tmpSh.contourStart.Size(); ++c0) {
										const int32 st0 = tmpSh.contourStart[c0];
										const int32 ln0 = tmpSh.contourLen[c0];
										for (int32 k = 0; k < ln0; ++k) {
											path.xs.PushBack(tmpSh.xs[(uint32)(st0 + k)]);
											path.ys.PushBack(tmpSh.ys[(uint32)(st0 + k)]);
										}
									}
									path.cumulative.PushBack(0.f);
									for (uint32 k = 1; k < path.xs.Size(); ++k) {
										const float32 ddx = path.xs[k] - path.xs[k - 1u];
										const float32 ddy = path.ys[k] - path.ys[k - 1u];
										path.total += math::NkSqrt(ddx * ddx + ddy * ddy);
										path.cumulative.PushBack(path.total);
									}
									hasPath = (path.xs.Size() >= 2u && path.total > 1e-4f);
								}
							}
							if (!hasPath && skips.Record("textPath-cible"))
								logger.Warn("[SVG] <textPath href=\"{0}\"> : chemin introuvable ou vide -- le "
											"texte est pose en ligne droite.",
											text.pathRef);
						}
						FinishText(shapes, text, glyphs, skips, hasPath ? &path : nullptr);
						continue;
					}
					if (SvgStrCmp(tagBuf, "tspan") == 0 || SvgStrCmp(tagBuf, "textPath") == 0)
						continue;
					if (SvgStrCmp(tagBuf, "filter") == 0) {
						if (inFilter) {
							filters.PushBack(traits::NkMove(curFilter));
							curFilter.Clear();
							inFilter = false;
						}
						continue;
					}
					if (SvgStrCmp(tagBuf, "pattern") == 0) {
						if (inPattern) {
							for (uint32 k = shapesBeforePattern; k < shapes.Size(); ++k)
								curPattern.shapes.PushBack(traits::NkMove(shapes[k]));
							while (shapes.Size() > shapesBeforePattern)
								shapes.PopBack();
							patterns.PushBack(traits::NkMove(curPattern));
							curPattern.Clear();
							inPattern = false;
							defsDepth = defsBeforePattern;
						}
						continue;
					}
					if (SvgStrCmp(tagBuf, "clipPath") == 0 || SvgStrCmp(tagBuf, "mask") == 0) {
						if (inClip) {
							// LES FORMES DU CLIP SORTENT DE LA LISTE A PEINDRE : elles
							// decrivent une decoupe, elles ne se dessinent pas.
							for (uint32 k = shapesBeforeClip; k < shapes.Size(); ++k)
								curClip.shapes.PushBack(traits::NkMove(shapes[k]));
							while (shapes.Size() > shapesBeforeClip)
								shapes.PopBack();
							clips.PushBack(traits::NkMove(curClip));
							curClip.Clear();
							inClip = false;
							defsDepth = defsBeforeClip;
						}
						continue;
					}
					if (SvgStrCmp(tagBuf, "g") == 0 && depth > 0) {
						--depth;
					} else if ((SvgStrCmp(tagBuf, "defs") == 0 || SvgStrCmp(tagBuf, "symbol") == 0) && defsDepth > 0) {
						--defsDepth;
					} else if ((SvgStrCmp(tagBuf, "linearGradient") == 0 || SvgStrCmp(tagBuf, "radialGradient") == 0) &&
							   buildingGrad) {
						gradients.PushBack(traits::NkMove(curGrad));
						curGrad = NkGradient();
						buildingGrad = false;
					}
					continue;
				}

				NkParseState &cur = stack[depth];

				if (SvgStrCmp(tagBuf, "svg") == 0 && !gotSvg) {
					const char *vb = FindAttr(attrs, numAttrs, "viewBox");
					if (vb) {
						const char *pp = vb;
						vbX = ParseFloat(pp, &pp);
						pp = SkipWSComma(pp);
						vbY = ParseFloat(pp, &pp);
						pp = SkipWSComma(pp);
						vbW = ParseFloat(pp, &pp);
						pp = SkipWSComma(pp);
						vbH = ParseFloat(pp, &pp);
					}
					const char *w = FindAttr(attrs, numAttrs, "width");
					const char *h = FindAttr(attrs, numAttrs, "height");
					if (w)
						svgW = ParseFloat(w);
					if (h)
						svgH = ParseFloat(h);
					// <svg> peut aussi porter fill/stroke par defaut + transform.
					cur.style = MergeStyle(cur.style, attrs, numAttrs, &useCtx.rules, "svg");
					UpdateRefs(cur.fillRef, cur.strokeRef, attrs, numAttrs);
					const char *tr = FindAttr(attrs, numAttrs, "transform");
					if (tr)
						cur.xform = cur.xform * NkSVGTransform::Parse(tr);
					gotSvg = true;
					continue;
				}

				if (SvgStrCmp(tagBuf, "g") == 0) {
					// Ouverture <g> : push un nouveau state derive de cur.
					// BUG FIX : on ne pop QU'A la fermeture </g>, pas a la sortie du
					// tag courant. Les <path> enfants heritent ainsi du transform/style.
					if (kind == 1 && depth + 1 < kMaxDepth) {
						NkParseState next = cur;
						next.style = MergeStyle(cur.style, attrs, numAttrs, &useCtx.rules, "g");
						UpdateRefs(next.fillRef, next.strokeRef, attrs, numAttrs);
						const char *tr = FindAttr(attrs, numAttrs, "transform");
						if (tr)
							next.xform = cur.xform * NkSVGTransform::Parse(tr);
						// clip-path ET mask se cumulent dans la MEME liste : tous deux
						// sont des masques qui se multiplient, seule leur fabrication
						// differe.
						for (int32 q = 0; q < 2; ++q) {
							const char *clp = FindAttr(attrs, numAttrs, q == 0 ? "clip-path" : "mask");
							char refClip[64];
							if (clp && ParseUrlRef(clp, refClip, sizeof(refClip)) &&
								next.nClips < (int32)(sizeof(next.clipRefs) / sizeof(next.clipRefs[0]))) {
								SvgStrNCpy(next.clipRefs[next.nClips], refClip, 63);
								next.clipRefs[next.nClips][63] = 0;
								++next.nClips;
							}
						}
						const char *flt = FindAttr(attrs, numAttrs, "filter");
						char refFilter[64];
						if (flt && ParseUrlRef(flt, refFilter, sizeof(refFilter))) {
							SvgStrNCpy(next.filterRef, refFilter, 63);
							next.filterRef[63] = 0;
							next.filterInst = ++nextInstance;
						}
						stack[++depth] = next;
					}
					// <g/> self-closed = groupe vide, on ignore.
					continue;
				}

				// ── <pattern> : ses formes sont CAPTEES pour devenir une tuile ───
				if (SvgStrCmp(tagBuf, "pattern") == 0) {
					curPattern.Clear();
					const char *pid = FindAttr(attrs, numAttrs, "id");
					if (pid) {
						SvgStrNCpy(curPattern.id, pid, 63);
						curPattern.id[63] = 0;
					}
					const char *ph = FindAttr(attrs, numAttrs, "href");
					if (!ph)
						ph = FindAttr(attrs, numAttrs, "xlink:href");
					if (ph) {
						SvgStrNCpy(curPattern.href, (*ph == '#') ? ph + 1 : ph, 63);
						curPattern.href[63] = 0;
					}
					curPattern.x = ParsePct(FindAttr(attrs, numAttrs, "x"), 0.f);
					curPattern.y = ParsePct(FindAttr(attrs, numAttrs, "y"), 0.f);
					curPattern.w = ParsePct(FindAttr(attrs, numAttrs, "width"), 0.f);
					curPattern.h = ParsePct(FindAttr(attrs, numAttrs, "height"), 0.f);
					const char *pu = FindAttr(attrs, numAttrs, "patternUnits");
					curPattern.userSpace = (pu && SvgStrCmp(pu, "userSpaceOnUse") == 0);
					const char *pcu = FindAttr(attrs, numAttrs, "patternContentUnits");
					curPattern.contentUserSpace = !(pcu && SvgStrCmp(pcu, "objectBoundingBox") == 0);
					const char *pt = FindAttr(attrs, numAttrs, "patternTransform");
					if (pt)
						curPattern.xform = NkSVGTransform::Parse(pt);
					const char *pvb = FindAttr(attrs, numAttrs, "viewBox");
					if (pvb) {
						const char *pp = pvb;
						curPattern.vbX = ParseFloat(pp, &pp);
						pp = SkipWSComma(pp);
						curPattern.vbY = ParseFloat(pp, &pp);
						pp = SkipWSComma(pp);
						curPattern.vbW = ParseFloat(pp, &pp);
						pp = SkipWSComma(pp);
						curPattern.vbH = ParseFloat(pp, &pp);
						curPattern.aViewBox = (curPattern.vbW > 0.f && curPattern.vbH > 0.f);
					}
					inPattern = true;
					shapesBeforePattern = shapes.Size();
					defsBeforePattern = defsDepth;
					defsDepth = 0; // ses formes doivent EXISTER pour devenir la tuile
					if (kind == 2) {
						patterns.PushBack(traits::NkMove(curPattern));
						curPattern.Clear();
						inPattern = false;
						defsDepth = defsBeforePattern;
					}
					continue;
				}

				// ── <clipPath> et <mask> : leurs formes sont CAPTEES, pas peintes ─
				if (SvgStrCmp(tagBuf, "clipPath") == 0 || SvgStrCmp(tagBuf, "mask") == 0) {
					curClip.Clear();
					curClip.mask = (tagBuf[0] == 'm');
					const char *cid = FindAttr(attrs, numAttrs, "id");
					if (cid) {
						SvgStrNCpy(curClip.id, cid, 63);
						curClip.id[63] = 0;
					}
					const char *cu = FindAttr(attrs, numAttrs, curClip.mask ? "maskContentUnits" : "clipPathUnits");
					curClip.userSpace = !(cu && SvgStrCmp(cu, "objectBoundingBox") == 0);
					if (curClip.mask) {
						// mask-type, en attribut ou en propriete de style
						const char *mt = FindAttr(attrs, numAttrs, "mask-type");
						char buf[32];
						const char *css = FindAttr(attrs, numAttrs, "style");
						if (!mt && css && GetCSSProp(css, "mask-type", buf, sizeof(buf)))
							mt = buf;
						curClip.typeAlpha = (mt && SvgStrCmp(mt, "alpha") == 0);
					}
					inClip = true;
					shapesBeforeClip = shapes.Size();
					// un <clipPath> vit presque toujours dans <defs>, qui bloque la
					// creation des formes : ici on la REACTIVE, puis on les recupere.
					defsBeforeClip = defsDepth;
					defsDepth = 0;
					if (kind == 2) {
						clips.PushBack(traits::NkMove(curClip));
						curClip.Clear();
						inClip = false;
						defsDepth = defsBeforeClip;
					}
					continue;
				}

				// ── <filter> et ses primitives ───────────────────────────────────
				if (SvgStrCmp(tagBuf, "filter") == 0) {
					curFilter.Clear();
					const char *fid = FindAttr(attrs, numAttrs, "id");
					if (fid) {
						SvgStrNCpy(curFilter.id, fid, 63);
						curFilter.id[63] = 0;
					}
					inFilter = true;
					if (kind == 2) { // <filter/> vide
						filters.PushBack(traits::NkMove(curFilter));
						curFilter.Clear();
						inFilter = false;
					}
					continue;
				}
				if (SvgStrNCmp(tagBuf, "fe", 2) == 0) {
					if (!inFilter)
						continue;
					// feMergeNode n'est pas une primitive : c'est une ENTREE de la
					// derniere feMerge ouverte.
					if (SvgStrCmp(tagBuf, "feMergeNode") == 0) {
						if (!curFilter.prims.IsEmpty()) {
							NkPrimitive &p = curFilter.prims[curFilter.prims.Size() - 1];
							const char *mi = FindAttr(attrs, numAttrs, "in");
							if (p.type == NkPrimType::NK_PrimType_Merge && p.nMerges < 8) {
								if (mi) {
									SvgStrNCpy(p.merges[p.nMerges], mi, 31);
									p.merges[p.nMerges][31] = 0;
								} else {
									p.merges[p.nMerges][0] = 0;
								}
								++p.nMerges;
							}
						}
						continue;
					}
					NkPrimitive p;
					if (SvgStrCmp(tagBuf, "feGaussianBlur") == 0)
						p.type = NkPrimType::NK_PrimType_Blur;
					else if (SvgStrCmp(tagBuf, "feOffset") == 0)
						p.type = NkPrimType::NK_PrimType_Offset;
					else if (SvgStrCmp(tagBuf, "feFlood") == 0)
						p.type = NkPrimType::NK_PrimType_Flood;
					else if (SvgStrCmp(tagBuf, "feComposite") == 0)
						p.type = NkPrimType::NK_PrimType_Composite;
					else if (SvgStrCmp(tagBuf, "feColorMatrix") == 0)
						p.type = NkPrimType::NK_PrimType_Color_Matrix;
					else if (SvgStrCmp(tagBuf, "feBlend") == 0)
						p.type = NkPrimType::NK_PrimType_Blend;
					else if (SvgStrCmp(tagBuf, "feMerge") == 0)
						p.type = NkPrimType::NK_PrimType_Merge;
					else if (SvgStrCmp(tagBuf, "feDropShadow") == 0)
						p.type = NkPrimType::NK_PrimType_Drop_Shadow;
					else {
						if (skips.Record(tagBuf))
							logger.Warn("[SVG] primitive de filtre non geree, sautee : <{0}> -- le graphe "
										"continue SANS elle (son entree passe telle quelle).",
										tagBuf);
						// on l'ajoute quand meme en « inconnue » : elle laisse passer
						// son entree, ce qui garde le CHAINAGE des `result` intact.
						p.type = NkPrimType::NK_PrimType_Unknown;
					}
					const char *ai = FindAttr(attrs, numAttrs, "in");
					if (ai) {
						SvgStrNCpy(p.in, ai, 31);
						p.in[31] = 0;
					}
					const char *ai2 = FindAttr(attrs, numAttrs, "in2");
					if (ai2) {
						SvgStrNCpy(p.in2, ai2, 31);
						p.in2[31] = 0;
					}
					const char *ar = FindAttr(attrs, numAttrs, "result");
					if (ar) {
						SvgStrNCpy(p.result, ar, 31);
						p.result[31] = 0;
					}
					// stdDeviation accepte « x » ou « x y »
					const char *sd = FindAttr(attrs, numAttrs, "stdDeviation");
					if (sd) {
						const char *pp = sd;
						p.gapX = ParseFloat(pp, &pp);
						pp = SkipWSComma(pp);
						p.gapY = (*pp) ? ParseFloat(pp, &pp) : p.gapX;
					} else if (p.type == NkPrimType::NK_PrimType_Drop_Shadow) {
						p.gapX = p.gapY = 2.f;
					}
					p.dx = ParseFloat(FindAttr(attrs, numAttrs, "dx"));
					p.dy = ParseFloat(FindAttr(attrs, numAttrs, "dy"));
					const char *fc = FindAttr(attrs, numAttrs, "flood-color");
					p.color = fc ? NkSVGColor::Parse(fc) : NkSVGColor::Black();
					const char *fo = FindAttr(attrs, numAttrs, "flood-opacity");
					if (fo) {
						float32 o = ParseFloat(fo);
						if (o < 0.f)
							o = 0.f;
						if (o > 1.f)
							o = 1.f;
						p.color.a = (uint8)((float32)p.color.a * o);
					}
					p.color.none = false;
					const char *op = FindAttr(attrs, numAttrs, "operator");
					if (op) {
						if (SvgStrCmp(op, "in") == 0)
							p.op = NkOpComposite::NK_OpComposite_In;
						else if (SvgStrCmp(op, "out") == 0)
							p.op = NkOpComposite::NK_OpComposite_Out;
						else if (SvgStrCmp(op, "atop") == 0)
							p.op = NkOpComposite::NK_OpComposite_Atop;
						else if (SvgStrCmp(op, "xor") == 0)
							p.op = NkOpComposite::NK_OpComposite_Xor;
						else if (SvgStrCmp(op, "arithmetic") == 0)
							p.op = NkOpComposite::NK_OpComposite_Arithmetic;
					}
					const char *mo = FindAttr(attrs, numAttrs, "mode");
					if (mo) {
						if (SvgStrCmp(mo, "multiply") == 0)
							p.fusion = NkOpBlend::NK_OpBlend_Multiply;
						else if (SvgStrCmp(mo, "screen") == 0)
							p.fusion = NkOpBlend::NK_OpBlend_Screen;
						else if (SvgStrCmp(mo, "darken") == 0)
							p.fusion = NkOpBlend::NK_OpBlend_Darken;
						else if (SvgStrCmp(mo, "lighten") == 0)
							p.fusion = NkOpBlend::NK_OpBlend_Lighten;
					}
					p.k1 = ParseFloat(FindAttr(attrs, numAttrs, "k1"));
					p.k2 = ParseFloat(FindAttr(attrs, numAttrs, "k2"));
					p.k3 = ParseFloat(FindAttr(attrs, numAttrs, "k3"));
					p.k4 = ParseFloat(FindAttr(attrs, numAttrs, "k4"));
					// feColorMatrix : type matrix / saturate / hueRotate / luminanceToAlpha
					if (p.type == NkPrimType::NK_PrimType_Color_Matrix) {
						const char *ty = FindAttr(attrs, numAttrs, "type");
						const char *va = FindAttr(attrs, numAttrs, "values");
						for (int32 i = 0; i < 20; ++i)
							p.mat[i] = 0.f;
						p.mat[0] = p.mat[6] = p.mat[12] = p.mat[18] = 1.f; // identite
						p.hasMatrix = true;
						if (!ty || SvgStrCmp(ty, "matrix") == 0) {
							if (va) {
								const char *pp = va;
								for (int32 i = 0; i < 20 && *pp; ++i) {
									pp = SkipWSComma(pp);
									if (!*pp)
										break;
									p.mat[i] = ParseFloat(pp, &pp);
								}
							}
						} else if (SvgStrCmp(ty, "saturate") == 0) {
							const float32 sv = va ? ParseFloat(va) : 1.f;
							p.mat[0] = 0.213f + 0.787f * sv;
							p.mat[1] = 0.715f - 0.715f * sv;
							p.mat[2] = 0.072f - 0.072f * sv;
							p.mat[5] = 0.213f - 0.213f * sv;
							p.mat[6] = 0.715f + 0.285f * sv;
							p.mat[7] = 0.072f - 0.072f * sv;
							p.mat[10] = 0.213f - 0.213f * sv;
							p.mat[11] = 0.715f - 0.715f * sv;
							p.mat[12] = 0.072f + 0.928f * sv;
							p.mat[3] = p.mat[4] = p.mat[8] = p.mat[9] = p.mat[13] = p.mat[14] = 0.f;
							p.mat[18] = 1.f;
						} else if (SvgStrCmp(ty, "luminanceToAlpha") == 0) {
							for (int32 i = 0; i < 20; ++i)
								p.mat[i] = 0.f;
							p.mat[15] = 0.2125f;
							p.mat[16] = 0.7154f;
							p.mat[17] = 0.0721f;
						} else if (skips.Record("feColorMatrix-type")) {
							logger.Warn("[SVG] feColorMatrix type=\"{0}\" non gere -- identite appliquee.", ty);
						}
					}
					curFilter.prims.PushBack(p);
					continue;
				}

				// <defs> : on N'ignore PLUS le bloc -> on entre dedans pour capter les
				// gradients ; un compteur empeche le rendu des shapes qu'il contient.
				if (SvgStrCmp(tagBuf, "defs") == 0) {
					if (kind == 1)
						++defsDepth;
					continue;
				}
				// <symbol> NE SE REND PAS LA OU IL EST DEFINI -- seulement instancie
				// par <use>, et <use> lui passe alors son INTERIEUR : cette balise
				// n'apparait donc jamais dans un fragment instancie. Une seule regle,
				// sans exception a verifier.
				if (SvgStrCmp(tagBuf, "symbol") == 0) {
					if (kind == 1)
						++defsDepth;
					continue;
				}

				// Gradients : <linearGradient> / <radialGradient> (+ <stop> enfants).
				if (SvgStrCmp(tagBuf, "linearGradient") == 0 || SvgStrCmp(tagBuf, "radialGradient") == 0) {
					curGrad = NkGradient();
					curGrad.kind = (tagBuf[0] == 'l') ? NkGradKind::NK_GradKind_Linear : NkGradKind::NK_GradKind_Radial;
					const char *id = FindAttr(attrs, numAttrs, "id");
					if (id) {
						SvgStrNCpy(curGrad.id, id, 63);
						curGrad.id[63] = 0;
					}
					const char *href = FindAttr(attrs, numAttrs, "xlink:href");
					if (!href)
						href = FindAttr(attrs, numAttrs, "href");
					if (href) {
						const char *hp = (*href == '#') ? href + 1 : href;
						SvgStrNCpy(curGrad.href, hp, 63);
						curGrad.href[63] = 0;
					}
					const char *gu = FindAttr(attrs, numAttrs, "gradientUnits");
					curGrad.userSpace = (gu && SvgStrCmp(gu, "userSpaceOnUse") == 0);
					curGrad.hasUnits = (gu != nullptr);
					const char *gt = FindAttr(attrs, numAttrs, "gradientTransform");
					if (gt) {
						curGrad.xform = NkSVGTransform::Parse(gt);
						curGrad.hasXform = true;
					}
					const char *sp = FindAttr(attrs, numAttrs, "spreadMethod");
					curGrad.hasSpread = (sp != nullptr);
					if (sp) {
						if (SvgStrCmp(sp, "reflect") == 0)
							curGrad.spread = NkGradSpread::NK_GradSpread_Reflect;
						else if (SvgStrCmp(sp, "repeat") == 0)
							curGrad.spread = NkGradSpread::NK_GradSpread_Repeat;
					}
					if (curGrad.kind == NkGradKind::NK_GradKind_Linear) {
						const char *a1 = FindAttr(attrs, numAttrs, "x1");
						const char *b1 = FindAttr(attrs, numAttrs, "y1");
						const char *a2 = FindAttr(attrs, numAttrs, "x2");
						const char *b2 = FindAttr(attrs, numAttrs, "y2");
						curGrad.x1 = ParsePct(a1, 0.f);
						curGrad.y1 = ParsePct(b1, 0.f);
						curGrad.x2 = ParsePct(a2, 1.f);
						curGrad.y2 = ParsePct(b2, 0.f);
						curGrad.hasX1 = (a1 != nullptr);
						curGrad.hasY1 = (b1 != nullptr);
						curGrad.hasX2 = (a2 != nullptr);
						curGrad.hasY2 = (b2 != nullptr);
					} else {
						const char *ac = FindAttr(attrs, numAttrs, "cx");
						const char *bc = FindAttr(attrs, numAttrs, "cy");
						const char *rr = FindAttr(attrs, numAttrs, "r");
						curGrad.cx = ParsePct(ac, 0.5f);
						curGrad.cy = ParsePct(bc, 0.5f);
						curGrad.r = ParsePct(rr, 0.5f);
						curGrad.hasCx = (ac != nullptr);
						curGrad.hasCy = (bc != nullptr);
						curGrad.hasR = (rr != nullptr);
						// LE FOYER : par defaut il est AU CENTRE (le degrade est alors
						// concentrique) ; fx/fy le deplacent, et la lumiere se decale.
						const char *sfx = FindAttr(attrs, numAttrs, "fx");
						const char *sfy = FindAttr(attrs, numAttrs, "fy");
						curGrad.fx = sfx ? ParsePct(sfx, curGrad.cx) : curGrad.cx;
						curGrad.fy = sfy ? ParsePct(sfy, curGrad.cy) : curGrad.cy;
						curGrad.hasFocal = (sfx != nullptr || sfy != nullptr);
					}
					buildingGrad = true;
					if (kind == 2) { // self-close (ex. gradient referencant un href, sans stops)
						gradients.PushBack(traits::NkMove(curGrad));
						curGrad = NkGradient();
						buildingGrad = false;
					}
					continue;
				}
				if (SvgStrCmp(tagBuf, "stop") == 0) {
					if (buildingGrad)
						curGrad.stops.PushBack(ReadStop(attrs, numAttrs));
					continue;
				}

				// Tags structurels ignores (contenu sans shape direct). <style> est
				// SAUTE, pas applique : les classes CSS ne sont pas resolues -> on le dit.
				if (SvgStrCmp(tagBuf, "title") == 0 || SvgStrCmp(tagBuf, "desc") == 0 ||
					SvgStrCmp(tagBuf, "metadata") == 0 || SvgStrCmp(tagBuf, "style") == 0) {
					// (le contenu de <style> a ete lu par la PRE-PASSE CollectCSS :
					//  ici on ne fait que sauter le bloc dans le flux)
					// Skip jusqu'au closing equivalent.
					if (kind == 1) {
						int32 nested = 1;
						while (nested > 0) {
							const int32 k2 = ReadNextTag(reinterpret_cast<const char *&>(xml), xml + xmlLen, tagBuf,
														 sizeof(tagBuf), attrs, numAttrs, nameBuf, nameOff,
														 kNameBufSize, attrPool, poolOff, kAttrPoolSize);
							if (k2 == 0)
								break;
							if (k2 == 1)
								++nested;
							else if (k2 == 3)
								--nested;
						}
					}
					continue;
				}

				// Contenu de <defs> : definitions seulement, pas de rendu de shape.
				// ⚠️ MAIS ON DIT QUAND MEME CE QU'ON NE SAIT PAS. Ce `continue` etait
				// place AVANT la branche « element inconnu » : tout ce qui vit dans un
				// <defs> -- et <mask>, <pattern>, <marker> y vivent presque toujours --
				// etait donc saute EN SILENCE. Un decodeur muet sur la moitie du
				// document ou se rangent les definitions est un decodeur qui ment par
				// omission ; le banc l'a attrape en cherchant « mask » dans le registre.
				if (defsDepth > 0) {
					if (!KnownTag(tagBuf) && skips.Record(tagBuf))
						logger.Warn("[SVG] element non gere dans <defs>, saute : <{0}>", tagBuf);
					continue;
				}

				// ── <use> : INSTANCIER UN ELEMENT DEJA DECRIT AILLEURS ───────────
				if (SvgStrCmp(tagBuf, "use") == 0) {
					// TOUT CE QU'ON LIT DU <use> EST COPIE MAINTENANT : la recursion
					// reutilise les memes buffers d'attributs et les ecrasera.
					const char *hrefAttr = FindAttr(attrs, numAttrs, "href");
					if (!hrefAttr)
						hrefAttr = FindAttr(attrs, numAttrs, "xlink:href");
					char href[128];
					href[0] = 0;
					if (hrefAttr) {
						SvgStrNCpy(href, hrefAttr, sizeof(href) - 1);
						href[sizeof(href) - 1] = 0;
					}
					const float32 ux = ParseFloat(FindAttr(attrs, numAttrs, "x"));
					const float32 uy = ParseFloat(FindAttr(attrs, numAttrs, "y"));
					const char *wAttr = FindAttr(attrs, numAttrs, "width");
					const char *hAttr = FindAttr(attrs, numAttrs, "height");
					const float32 uw = wAttr ? ParseFloat(wAttr) : 0.f;
					const float32 uh = hAttr ? ParseFloat(hAttr) : 0.f;

					NkParseState inst = cur;
					inst.style = MergeStyle(cur.style, attrs, numAttrs, &useCtx.rules, "use");
					UpdateRefs(inst.fillRef, inst.strokeRef, attrs, numAttrs);
					const char *trU = FindAttr(attrs, numAttrs, "transform");
					if (trU)
						inst.xform = cur.xform * NkSVGTransform::Parse(trU);
					// x / y d'un <use> valent une TRANSLATION, appliquee APRES son
					// propre transform (SVG 1.1 §5.6).
					if (ux != 0.f || uy != 0.f)
						inst.xform = inst.xform * NkSVGTransform::Translate(ux, uy);

					const NkIdRange *target = FindId(useCtx, href);
					if (!target) {
						if (skips.Record("use-cible-absente"))
							logger.Warn("[SVG] <use href=\"{0}\"> : cible introuvable -- rien n'est instancie.", href);
						continue;
					}
					// LA GARDE DE RECURSION. Un <use> peut se referencer lui-meme, ou
					// deux <use> se referencer mutuellement. Une pile qui explose ne
					// laisse aucun message ; un compteur, si.
					if (useCtx.depth >= kMaxUseDepth) {
						if (skips.Record("use-recursion"))
							logger.Warn("[SVG] <use> : profondeur d'instanciation {0} atteinte (reference "
										"circulaire ?) -- on s'arrete la.",
										kMaxUseDepth);
						continue;
					}

					// <symbol> et <svg> : on instancie leur INTERIEUR (leur propre
					// balise ne se rend pas), et leur viewBox devient une echelle si
					// le <use> donne une taille.
					const bool container =
						(SvgStrCmp(target->tag, "symbol") == 0 || SvgStrCmp(target->tag, "svg") == 0);
					const char *fragStart = container ? target->innerStart : target->fullStart;
					const char *fragEnd = container ? target->endInner : target->endFull;
					if (!fragStart || !fragEnd || fragEnd <= fragStart)
						continue;
					if (container && uw > 0.f && uh > 0.f) {
						// la viewBox du symbole, relue a la main dans son tag ouvrant
						float32 sx = 1.f, sy = 1.f;
						const char *vbp = target->fullStart;
						while (vbp < target->innerStart && SvgStrNCmp(vbp, "viewBox", 7) != 0)
							++vbp;
						if (vbp < target->innerStart) {
							vbp += 7;
							while (vbp < target->innerStart &&
								   (*vbp == '=' || *vbp == '"' || *vbp == '\'' || IsSpace(*vbp)))
								++vbp;
							const float32 bx = ParseFloat(vbp, &vbp);
							vbp = SkipWSComma(vbp);
							const float32 by = ParseFloat(vbp, &vbp);
							vbp = SkipWSComma(vbp);
							const float32 bw = ParseFloat(vbp, &vbp);
							vbp = SkipWSComma(vbp);
							const float32 bh = ParseFloat(vbp, &vbp);
							if (bw > 0.f && bh > 0.f) {
								sx = uw / bw;
								sy = uh / bh;
								inst.xform =
									inst.xform * NkSVGTransform::Scale(sx, sy) * NkSVGTransform::Translate(-bx, -by);
							}
						}
					} else if (!container && (wAttr || hAttr) && skips.Record("use-taille")) {
						logger.Warn("[SVG] <use width/height> n'a d'effet que sur un <symbol> ou un <svg> : "
									"ignore ici (norme SVG 1.1 §5.6).");
					}

					++useCtx.depth;
					float32 iw = 0.f, ih = 0.f, jw = 0.f, jh = 0.f, kw = 0.f, kh = 0.f;
					ParseSVGDocument(fragStart, (usize)(fragEnd - fragStart), shapes, gradients, filters, clips,
									 patterns, iw, ih, jw, jh, kw, kh, skips, baseDir, glyphs, useCtx, &inst);
					--useCtx.depth;
					continue;
				}

				// ── <text> / <tspan> : le contenu VIT ENTRE LES BALISES ──────────
				//    Le lecteur de tags saute le texte ; ici on le prend a la source,
				//    depuis la position juste apres le « > » de la balise ouvrante.
				if (SvgStrCmp(tagBuf, "text") == 0 || SvgStrCmp(tagBuf, "tspan") == 0 ||
					SvgStrCmp(tagBuf, "textPath") == 0) {
					const bool isText = (SvgStrCmp(tagBuf, "text") == 0);
					if (SvgStrCmp(tagBuf, "textPath") == 0 && text.active) {
						const char *hp = FindAttr(attrs, numAttrs, "href");
						if (!hp)
							hp = FindAttr(attrs, numAttrs, "xlink:href");
						if (hp) {
							SvgStrNCpy(text.pathRef, (*hp == '#') ? hp + 1 : hp, 63);
							text.pathRef[63] = 0;
						}
					}
					NkParseState loc = cur;
					loc.style = MergeStyle(cur.style, attrs, numAttrs, &useCtx.rules, tagBuf);
					UpdateRefs(loc.fillRef, loc.strokeRef, attrs, numAttrs);
					const char *tr2 = FindAttr(attrs, numAttrs, "transform");
					if (tr2)
						loc.xform = cur.xform * NkSVGTransform::Parse(tr2);

					if (isText) {
						FinishText(shapes, text, glyphs, skips); // un <text> non ferme
						text = NkTextState();
						text.active = true;
						text.x = ParseFloat(FindAttr(attrs, numAttrs, "x"));
						text.y = ParseFloat(FindAttr(attrs, numAttrs, "y"));
						text.xform = loc.xform;
						const char *anc = FindAttr(attrs, numAttrs, "text-anchor");
						if (anc && SvgStrCmp(anc, "middle") == 0)
							text.anchor = 1;
						else if (anc && (SvgStrCmp(anc, "end") == 0))
							text.anchor = 2;
						const char *xmlSpace = FindAttr(attrs, numAttrs, "xml:space");
						text.preserve = (xmlSpace && SvgStrCmp(xmlSpace, "preserve") == 0);
						const char *db = FindAttr(attrs, numAttrs, "dominant-baseline");
						if (db) {
							if (SvgStrCmp(db, "middle") == 0 || SvgStrCmp(db, "central") == 0)
								text.line = NkBaseline::NK_Baseline_Middle;
							else if (SvgStrCmp(db, "hanging") == 0 || SvgStrCmp(db, "text-before-edge") == 0)
								text.line = NkBaseline::NK_Baseline_Hanging;
							else if (SvgStrCmp(db, "text-after-edge") == 0 || SvgStrCmp(db, "ideographic") == 0)
								text.line = NkBaseline::NK_Baseline_Bottom;
							else if (SvgStrCmp(db, "auto") != 0 && SvgStrCmp(db, "alphabetic") != 0 &&
									 skips.Record("dominant-baseline-valeur"))
								logger.Warn("[SVG] dominant-baseline=\"{0}\" inconnu -- `y` reste la ligne de "
											"base.",
											db);
						}
						const char *tl = FindAttr(attrs, numAttrs, "textLength");
						if (tl)
							text.wantedLength = ParseFloat(tl);
						const char *la = FindAttr(attrs, numAttrs, "lengthAdjust");
						text.adjustGlyphs = (la && SvgStrCmp(la, "spacingAndGlyphs") == 0);
					}
					if (!text.active) {
						// un <tspan> hors de tout <text> : rien a poser
						continue;
					}

					NkTextFragment fr;
					fr.style = loc.style;
					SvgStrNCpy(fr.fillRef, loc.fillRef, 63);
					const char *fs = FindAttr(attrs, numAttrs, "font-size");
					if (!fs && isText)
						fs = nullptr;
					fr.fontSize = fs ? ParseFloat(fs)
									 : (text.frags.IsEmpty() ? 16.f : text.frags[text.frags.Size() - 1].fontSize);
					const char *ff = FindAttr(attrs, numAttrs, "font-family");
					if (!ff && !text.frags.IsEmpty())
						ff = text.frags[text.frags.Size() - 1].family;
					if (ff) {
						SvgStrNCpy(fr.family, ff, sizeof(fr.family) - 1);
						fr.family[sizeof(fr.family) - 1] = 0;
					}
					const char *fw = FindAttr(attrs, numAttrs, "font-weight");
					if (fw) {
						if (StrCaseCmp(fw, "bold") == 0)
							fr.weight = 700;
						else if (StrCaseCmp(fw, "normal") == 0)
							fr.weight = 400;
						else
							fr.weight = (int32)ParseFloat(fw);
					} else if (!text.frags.IsEmpty()) {
						fr.weight = text.frags[text.frags.Size() - 1].weight;
					}
					if (!isText) { // un <tspan> peut repositionner le curseur
						const char *tx = FindAttr(attrs, numAttrs, "x");
						const char *ty = FindAttr(attrs, numAttrs, "y");
						if (tx) {
							fr.posX = true;
							fr.x = ParseFloat(tx);
						}
						if (ty) {
							fr.posY = true;
							fr.y = ParseFloat(ty);
						}
					}
					if (kind == 1) { // le contenu court jusqu'au prochain '<'
						const char *start = xml;
						const char *end = start;
						while (end < xmlEnd && *end != '<')
							++end;
						if (end > start)
							CleanText(start, (usize)(end - start), text.preserve, fr.txt, sizeof(fr.txt));
					}
					if (fr.txt[0])
						text.frags.PushBack(fr);
					continue;
				}

				// Element shape : compose le state local = cur + attrs propres.
				NkParseState local = cur;
				local.style = MergeStyle(cur.style, attrs, numAttrs, &useCtx.rules, tagBuf);
				UpdateRefs(local.fillRef, local.strokeRef, attrs, numAttrs);
				const char *tr = FindAttr(attrs, numAttrs, "transform");
				if (tr)
					local.xform = cur.xform * NkSVGTransform::Parse(tr);
				for (int32 q = 0; q < 2; ++q) { // clip-path / mask poses sur la forme
					const char *clp = FindAttr(attrs, numAttrs, q == 0 ? "clip-path" : "mask");
					char refClip[64];
					if (clp && ParseUrlRef(clp, refClip, sizeof(refClip)) &&
						local.nClips < (int32)(sizeof(local.clipRefs) / sizeof(local.clipRefs[0]))) {
						SvgStrNCpy(local.clipRefs[local.nClips], refClip, 63);
						local.clipRefs[local.nClips][63] = 0;
						++local.nClips;
					}
				}

				const uint32 shapeBefore = shapes.Size();
				if (SvgStrCmp(tagBuf, "rect") == 0)
					ShapeFromRect(shapes, attrs, numAttrs, local);
				else if (SvgStrCmp(tagBuf, "circle") == 0)
					ShapeFromCircle(shapes, attrs, numAttrs, local);
				else if (SvgStrCmp(tagBuf, "ellipse") == 0)
					ShapeFromEllipse(shapes, attrs, numAttrs, local);
				else if (SvgStrCmp(tagBuf, "line") == 0)
					ShapeFromLine(shapes, attrs, numAttrs, local);
				else if (SvgStrCmp(tagBuf, "polyline") == 0)
					ShapeFromPolygon(shapes, attrs, numAttrs, local, false);
				else if (SvgStrCmp(tagBuf, "polygon") == 0)
					ShapeFromPolygon(shapes, attrs, numAttrs, local, true);
				else if (SvgStrCmp(tagBuf, "path") == 0)
					ShapeFromPath(shapes, attrs, numAttrs, local);
				else if (SvgStrCmp(tagBuf, "image") == 0)
					ShapeFromImage(shapes, attrs, numAttrs, local, baseDir, skips);
				else if (skips.Record(tagBuf)) {
					// L'ELEMENT QU'ON NE SAIT PAS SE DIT, une fois par nom. Le silence
					// d'un decodeur est ce qui fait croire qu'un fichier est rendu.
					logger.Warn("[SVG] element non gere, saute : <{0}>", tagBuf);
				}

				// Propage le CTM + les refs de gradient aux shapes nouvellement creees.
				for (uint32 si = shapeBefore; si < shapes.Size(); ++si) {
					shapes[si].ctm = local.xform;
					SvgStrNCpy(shapes[si].filterRef, local.filterRef, 63);
					shapes[si].filterRef[63] = 0;
					shapes[si].filterInst = local.filterInst;
					shapes[si].nClips = local.nClips;
					for (int32 c = 0; c < local.nClips; ++c) {
						SvgStrNCpy(shapes[si].clipRefs[c], local.clipRefs[c], 63);
						shapes[si].clipRefs[c][63] = 0;
					}
					SvgStrNCpy(shapes[si].fillRef, local.fillRef, 63);
					shapes[si].fillRef[63] = 0;
					SvgStrNCpy(shapes[si].strokeRef, local.strokeRef, 63);
					shapes[si].strokeRef[63] = 0;
				}
			}

			if (inFilter)
				filters.PushBack(traits::NkMove(curFilter)); // un <filter> jamais ferme
			if (inClip) {
				for (uint32 k = shapesBeforeClip; k < shapes.Size(); ++k)
					curClip.shapes.PushBack(traits::NkMove(shapes[k]));
				while (shapes.Size() > shapesBeforeClip)
					shapes.PopBack();
				clips.PushBack(traits::NkMove(curClip));
			}
			if (inPattern) {
				for (uint32 k = shapesBeforePattern; k < shapes.Size(); ++k)
					curPattern.shapes.PushBack(traits::NkMove(shapes[k]));
				while (shapes.Size() > shapesBeforePattern)
					shapes.PopBack();
				patterns.PushBack(traits::NkMove(curPattern));
			}
			FinishText(shapes, text, glyphs, skips); // un <text> jamais ferme se pose quand meme
			if (ownsBufs) {
				NkFree(nameBuf);
				NkFree(attrPool);
				useCtx.nameBuf = nullptr;
				useCtx.attrPool = nullptr;
			}
		}

