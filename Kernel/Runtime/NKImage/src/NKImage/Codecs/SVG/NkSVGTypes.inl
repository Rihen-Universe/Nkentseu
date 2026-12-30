/**
 * @file NkSVGTypes.inl
 * @brief Les structures internes du codec SVG (SECTION 4) : dégradés, motifs, filtres, NkShape, NkPathBuilder et
 *        NkParseState.
 * @note Morceau de NkSVGCodec.cpp, inclus DANS son espace de noms anonyme, après NkSVGParsingHelpers.inl : il ne
 *       se compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

		// ── Gradients (linear / radial) ───────────────────────────────────────────────
		enum class NkGradKind : uint8 { NK_GradKind_Linear = 0, NK_GradKind_Radial };
		enum class NkGradSpread : uint8 { NK_GradSpread_Pad = 0, NK_GradSpread_Reflect, NK_GradSpread_Repeat };

		struct NkGradStop {
				float32 offset = 0.f; // 0..1
				NkSVGColor color;	  // color.a inclut deja stop-opacity
		};

		struct NkGradient {
				char id[64] = {0};
				char href[64] = {0}; // gradient reference (stops herites)
				NkGradKind kind = NkGradKind::NK_GradKind_Linear;
				NkGradSpread spread = NkGradSpread::NK_GradSpread_Pad;
				bool userSpace = false;							   // false = objectBoundingBox (defaut)
				NkSVGTransform xform = NkSVGTransform::Identity(); // gradientTransform
				float32 x1 = 0.f, y1 = 0.f, x2 = 1.f, y2 = 0.f;	   // linear (defaut bbox 0..1)
				float32 cx = 0.5f, cy = 0.5f, r = 0.5f;			   // radial
				float32 fx = 0.5f, fy = 0.5f;					   // radial : le FOYER (defaut = centre)
				bool hasFocal = false;							   // fx/fy ecrits par l'auteur ?
				// CE QUI A ETE ECRIT, attribut par attribut. Un gradient qui en
				// reference un autre (href) n'herite QUE ce qu'il n'a pas dit lui-meme :
				// sans ces drapeaux on ne peut pas distinguer « absent » de « pose a la
				// valeur par defaut », et l'heritage devient faux dans un cas sur deux.
				bool hasX1 = false, hasY1 = false, hasX2 = false, hasY2 = false;
				bool hasCx = false, hasCy = false, hasR = false;
				bool hasUnits = false, hasSpread = false, hasXform = false;
				NkVector<NkGradStop> stops;

				NkGradient() = default;
				NkGradient(NkGradient &&) noexcept = default;
				NkGradient &operator=(NkGradient &&) noexcept = default;
				NkGradient(const NkGradient &) = delete;
				NkGradient &operator=(const NkGradient &) = delete;
		};

		// ── L'AJUSTEMENT D'UNE IMAGE DANS SA BOITE (preserveAspectRatio) ──────
		enum class NkFitKind : uint8 {
			NK_FitKind_Meet = 0, ///< tient EN ENTIER dans la boite, des bandes vides restent
			NK_FitKind_Slice,	 ///< COUVRE la boite, ce qui depasse est coupe
			NK_FitKind_None		 ///< etire aux deux dimensions, le rapport est perdu
		};

		/// @brief L'ALIGNEMENT de preserveAspectRatio : `xMinYMax`, `xMidYMid`... Neuf
		/// combinaisons, et elles comptent -- une icone calee en haut a gauche et la
		/// meme centree ne sont pas au meme endroit. Ne gerer que « Mid » revenait a
		/// recentrer silencieusement ce que le fichier voulait caler dans un coin.
		enum class NkAlign : uint8 { NK_Align_Min = 0, NK_Align_Mid, NK_Align_Max };

		// ═════════════════════════════════════════════════════════════════════════════
		// <filter> : UN GRAPHE, PAS UNE LISTE DE CAS PARTICULIERS
		// -----------------------------------------------------------------------------
		// Un filtre SVG est un petit graphe de flots : chaque primitive lit une ou
		// deux images (`in`, `in2` -- nommees, ou implicitement la sortie de la
		// precedente), en produit une, et peut la nommer (`result`) pour qu'une autre
		// la reprenne. `feDropShadow` n'est qu'un raccourci pour flou + decalage +
		// teinte + composition.
		//
		// ECRIRE LE GRAPHE PLUTOT QUE DES CAS : une implementation « si c'est une
		// ombre, faire ceci » traite le cas frequent et laisse les autres muets pour
		// toujours -- et le jour ou deux primitives se suivent, elle n'a rien a dire.
		// Avec le graphe, chaque primitive ajoutee vaut pour toutes les combinaisons.
		// ═════════════════════════════════════════════════════════════════════════════
		enum class NkPrimType : uint8 {
			NK_PrimType_Unknown = 0,
			NK_PrimType_Blur,		  ///< feGaussianBlur
			NK_PrimType_Offset,		  ///< feOffset
			NK_PrimType_Flood,		  ///< feFlood
			NK_PrimType_Composite,	  ///< feComposite
			NK_PrimType_Color_Matrix, ///< feColorMatrix
			NK_PrimType_Blend,		  ///< feBlend
			NK_PrimType_Merge,		  ///< feMerge (+ feMergeNode)
			NK_PrimType_Drop_Shadow	  ///< feDropShadow (raccourci)
		};

		/// @brief L'operateur de feComposite (Porter-Duff) ou de feBlend.
		enum class NkOpComposite : uint8 {
			NK_OpComposite_Over = 0,
			NK_OpComposite_In,
			NK_OpComposite_Out,
			NK_OpComposite_Atop,
			NK_OpComposite_Xor,
			NK_OpComposite_Arithmetic
		};
		enum class NkOpBlend : uint8 {
			NK_OpBlend_Normal = 0,
			NK_OpBlend_Multiply,
			NK_OpBlend_Screen,
			NK_OpBlend_Darken,
			NK_OpBlend_Lighten
		};

		struct NkPrimitive {
				NkPrimType type = NkPrimType::NK_PrimType_Unknown;
				char in[32] = {0}; ///< vide = la sortie de la primitive precedente
				char in2[32] = {0};
				char result[32] = {0}; ///< vide = anonyme (seule la suivante la lit)
				float32 gapX = 0.f, gapY = 0.f;
				float32 dx = 0.f, dy = 0.f;
				NkSVGColor color = NkSVGColor::Black();
				NkOpComposite op = NkOpComposite::NK_OpComposite_Over;
				NkOpBlend fusion = NkOpBlend::NK_OpBlend_Normal;
				float32 k1 = 0.f, k2 = 0.f, k3 = 0.f, k4 = 0.f;
				float32 mat[20] = {};
				bool hasMatrix = false;
				char merges[8][32] = {};
				int32 nMerges = 0;
		};

		struct NkFilter {
				char id[64] = {0};
				NkVector<NkPrimitive> prims;

				NkFilter() = default;
				NkFilter(NkFilter &&) noexcept = default;
				NkFilter &operator=(NkFilter &&) noexcept = default;
				NkFilter(const NkFilter &) = delete;
				NkFilter &operator=(const NkFilter &) = delete;

				void Clear() noexcept {
					id[0] = 0;
					while (!prims.IsEmpty())
						prims.PopBack();
				}
		};

		/// @brief NkShape interne = un path flatten en polyligne(s), + style cumule + CTM applique.
		/// Les xs/ys sont en COORDONNEES DESTINATION (apres ctm + view->out scaling).
		/// Une shape peut aussi porter une IMAGE (<image>) : ses quatre coins sont
		/// alors le contour, et `img` les pixels a poser dedans. Les deux vivent dans
		/// LE MEME vecteur, dans l'ordre du document -- c'est ce qui garde l'ordre de
		/// peinture entre formes et images (deux listes l'auraient perdu).
		struct NkShape {
				NkSVGStyle style;
				NkVector<float32> xs;
				NkVector<float32> ys;
				NkVector<int32> contourStart; // index dans xs/ys
				NkVector<int32> contourLen;
				NkSVGTransform ctm = NkSVGTransform::Identity(); // CTM applique (gradients userSpace)
				char fillRef[64] = {0};							 // id de gradient si fill="url(#id)"
				char strokeRef[64] = {0};						 // id de gradient si stroke="url(#id)"

				// ── <image> ──────────────────────────────────────────────────
				NkImage img;							///< pixels decodes ; invalide = ce n'est pas une image
				float32 ix = 0, iy = 0, iw = 0, ih = 0; ///< la boite, en espace UTILISATEUR (avant ctm)
				NkFitKind fit = NkFitKind::NK_FitKind_Meet;
				NkAlign alignX = NkAlign::NK_Align_Mid, alignY = NkAlign::NK_Align_Mid;

				// ── le filtre du groupe qui porte cette forme ────────────────
				char filterRef[64] = {0};
				int32 filterInst = 0; ///< numero D'INSTANCE du groupe filtre (0 = aucun)

				// ── les decoupages herites, du plus exterieur au plus interieur ──
				//    Plusieurs, parce qu'ils s'INTERSECTENT : un <g clip-path> dans un
				//    autre <g clip-path> ne garde que ce que les deux gardent.
				static constexpr int32 kMaxClips = 4;
				char clipRefs[kMaxClips][64] = {};
				int32 nClips = 0;

				bool IsImage() const noexcept {
					return img.IsValid();
				}

				NkShape() = default;
				// Move uniquement (les NkVector peuvent etre couteux a copier).
				NkShape(NkShape &&) noexcept = default;
				NkShape &operator=(NkShape &&) noexcept = default;
				NkShape(const NkShape &) = delete;
				NkShape &operator=(const NkShape &) = delete;
		};

		// ─────────────────────────────────────────────────────────────────────────────
		// <clipPath> : UN DECOUPAGE EST UNE MULTIPLICATION D'ALPHA, PAS UN CALQUE
		// -----------------------------------------------------------------------------
		// Contrairement a une ombre (qui a besoin de voir le GROUPE entier avant de
		// pouvoir etre calculee), un decoupage se decide PIXEL PAR PIXEL et il est
		// idempotent. Il n'a donc besoin d'aucun calque intermediaire : on multiplie
		// la couverture de chaque forme par un masque, au moment ou on la peint.
		// Consequence agreable : les clips IMBRIQUES se composent tout seuls (leur
		// intersection est le produit des masques), sans pile de calques a tenir.
		// ─────────────────────────────────────────────────────────────────────────────
		// ─────────────────────────────────────────────────────────────────────────────
		// <pattern> : UNE TUILE, RASTERISEE UNE FOIS, ECHANTILLONNEE EN MODULO
		// -----------------------------------------------------------------------------
		// Un motif se peint comme un degrade : on ne transporte pas la geometrie vers
		// les pixels, on ramene CHAQUE PIXEL dans l'espace du motif (matrice inverse),
		// puis on prend le reste de la division par la periode. Une seule tuile est
		// rasterisee, quelle que soit la surface a couvrir -- carreler en repetant le
		// rendu des formes couterait le nombre de repetitions.
		// ─────────────────────────────────────────────────────────────────────────────
		struct NkPattern {
				char id[64] = {0};
				char href[64] = {0}; ///< un pattern peut heriter d'un autre
				float32 x = 0.f, y = 0.f, w = 0.f, h = 0.f;
				bool userSpace = false;		  ///< patternUnits (defaut objectBoundingBox)
				bool contentUserSpace = true; ///< patternContentUnits (defaut userSpaceOnUse)
				bool aViewBox = false;
				float32 vbX = 0.f, vbY = 0.f, vbW = 0.f, vbH = 0.f;
				NkSVGTransform xform = NkSVGTransform::Identity(); ///< patternTransform
				NkVector<NkShape> shapes;

				NkPattern() = default;
				NkPattern(NkPattern &&) noexcept = default;
				NkPattern &operator=(NkPattern &&) noexcept = default;
				NkPattern(const NkPattern &) = delete;
				NkPattern &operator=(const NkPattern &) = delete;

				void Clear() noexcept {
					id[0] = 0;
					href[0] = 0;
					x = y = w = h = 0.f;
					userSpace = false;
					contentUserSpace = true;
					aViewBox = false;
					xform = NkSVGTransform::Identity();
					while (!shapes.IsEmpty())
						shapes.PopBack();
				}
		};

		// <mask> EST LE MEME MECANISME, a une chose pres : un decoupage ne connait
		// que DEDANS ou DEHORS (la couverture des formes), tandis qu'un masque prend
		// une valeur CONTINUE -- la LUMINANCE de ce qu'on y peint (SVG 1.1) ou son
		// alpha (mask-type="alpha"). Un degrade du noir au blanc dans un <mask> fait
		// donc un fondu, ce qu'un <clipPath> ne peut pas exprimer. Les deux se
		// multiplient de la meme facon, et se cumulent : une seule liste les porte.
		struct NkClipPath {
				char id[64] = {0};
				bool userSpace = true;	///< clipPathUnits ; objectBoundingBox = false
				bool mask = false;		///< <mask> plutot que <clipPath>
				bool typeAlpha = false; ///< mask-type="alpha" (defaut : luminance)
				NkVector<NkShape> shapes;

				NkClipPath() = default;
				NkClipPath(NkClipPath &&) noexcept = default;
				NkClipPath &operator=(NkClipPath &&) noexcept = default;
				NkClipPath(const NkClipPath &) = delete;
				NkClipPath &operator=(const NkClipPath &) = delete;

				/// @brief Remise a zero SANS affectation par deplacement : `NkVector<NkShape>`
				/// porte des elements move-only et n'expose pas `operator=(&&)`.
				void Clear() noexcept {
					id[0] = 0;
					userSpace = true;
					mask = false;
					typeAlpha = false;
					while (!shapes.IsEmpty())
						shapes.PopBack();
				}
		};

		// ─────────────────────────────────────────────────────────────────────────────
		// CE QUE LE CODEC SAUTE SE DIT : UNE FOIS PAR NOM, JAMAIS EN SILENCE.
		// Un decodeur qui ignore sans le dire fait croire que le fichier est rendu.
		// Le nom est garde ici (relisible par NkSVGImage::SkippedAt) ET journalise :
		// le test lit la liste, l'humain lit le journal.
		// ─────────────────────────────────────────────────────────────────────────────
		struct NkSkipList {
				static constexpr int32 kMax = 32;
				char names[kMax][40] = {};
				int32 nb = 0;

				bool Known(const char *name) const noexcept {
					for (int32 i = 0; i < nb; ++i)
						if (SvgStrCmp(names[i], name) == 0)
							return true;
					return false;
				}

				/// @return true si c'est la PREMIERE fois qu'on voit ce nom.
				bool Record(const char *name) noexcept {
					if (!name || !*name || Known(name))
						return false;
					if (nb >= kMax)
						return false;
					SvgStrNCpy(names[nb], name, 39);
					names[nb][39] = 0;
					++nb;
					return true;
				}
		};

		/// @brief State courant pendant le parsing (push/pop sur <g>).
		struct NkParseState {
				NkSVGStyle style = {};
				NkSVGTransform xform = NkSVGTransform::Identity();
				char fillRef[64] = {0}; // herite via cascade <g>
				char strokeRef[64] = {0};
				// Le filtre s'herite comme le reste, MAIS avec un numero d'instance :
				// deux groupes freres qui portent le MEME filtre sont deux ombres
				// distinctes, pas une ombre sur leur union.
				char filterRef[64] = {0};
				int32 filterInst = 0;
				char clipRefs[4][64] = {};
				int32 nClips = 0;
		};

		/// @brief Paire (nom, valeur) d'attribut XML. value pointe dans le pool partage.
		struct NkAttrPair {
				const char *name;
				const char *value;
		};

		/// @brief Trouve l'attribut par nom dans la liste (case sensitive).
		const char *FindAttr(const NkAttrPair *attrs, int32 n, const char *name) noexcept {
			for (int32 i = 0; i < n; ++i) {
				if (SvgStrCmp(attrs[i].name, name) == 0)
					return attrs[i].value;
			}
			return nullptr;
		}

