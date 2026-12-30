// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkVfxFormat.cpp : l'écriture et la lecture du texte .nkvfx, par une seule table des champs (voir NkVfxFormat.h).
// =============================================================================
// Une seule table des champs (section, clé, genre, décalage) sert à l'ÉCRITURE et à la LECTURE, pour que les deux ne
// divergent jamais (un champ ajouté à la table est écrit ET lu).
// (11/12/2026) Version 2 : chaque section et chaque champ porte la version qui l'a introduit (`sinceVersion`) ;
// la lecture d'un texte « nkvfx 1 » refuse ce qui vient après la 1 ; l'écriture rend « nkvfx 2 ».
//
// Pourquoi 9 chiffres suffisent toujours (à l'écriture, on vérifie quand même, par la lecture elle-même) : un
// flottant x écrit avec 9 chiffres significatifs donne un décimal v = m x 10^e, m < 10^9, à moins de 5e-9 x |x| de x,
// alors que le milieu le plus proche entre x et son voisin est à 2^-25 x |x| (3e-8) au moins. La lecture calcule
// m x 10^e en double en UNE opération exacte puis arrondie (m < 2^53, 10^|e| exact pour |e| <= 22), soit une erreur de
// 2^-53 : elle ne peut pas franchir ce milieu, et l'arrondi en float32 rend x. Hors de |e| <= 22 (nombres
// minuscules ou immenses), plusieurs opérations : la vérification à l'écriture se replie alors sur les bits.
// =============================================================================

#include "NKVFXCore/NkVfxFormat.h"

#include "NKCore/Text/NkSnprintf.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace vfx {

		namespace {

			/// Vrai si la contre-épreuve `name` est demandée (NK_WS_MUTATION, la variable de tous les bancs). Deux
			/// vivent ici : `vfx-format-six-chiffres` (6 chiffres au plus et pas de repli sur les bits : F1 et F3
			/// doivent rougir) et `vfx-format-laxiste` (une clé inconnue est ignorée au lieu d'être refusée : F5 doit
			/// rougir). Une troisième : `vfx-format-version-ignoree` (une section ou une clé de la v2 passe
			/// dans un texte v1 : F7 doit rougir).
			bool MutationRequested(const char *name) noexcept {
				const char *m = env::GetEnvVar("NK_WS_MUTATION");
				if (m == nullptr || name == nullptr) {
					return false;
				}
				while (*m != '\0' && *m == *name) {
					++m;
					++name;
				}
				return *m == '\0' && *name == '\0';
			}

			// -----------------------------------------------------------------
			// La table des champs
			// -----------------------------------------------------------------

			/// (v2) NK_FieldKind_Interpolation : palier, lineaire, lisse ; NK_FieldKind_Keys : « t:v,t:v »
			/// (NkVfxCurve entière au décalage) ; NK_FieldKind_Color_Keys : « t:RRGGBBAA,... » (NkVfxGradient entier au
			/// décalage).
			enum class NkFieldKind : uint8 {
				NK_FieldKind_Real,
				NK_FieldKind_Integer,
				NK_FieldKind_Boolean,
				NK_FieldKind_Color,
				NK_FieldKind_Name,
				NK_FieldKind_Space,
				NK_FieldKind_Dimension,
				NK_FieldKind_Zone,
				NK_FieldKind_Shape,
				NK_FieldKind_Interpolation,
				NK_FieldKind_Keys,
				NK_FieldKind_Color_Keys
			};
			/// Ce que la section décrit : le système, ou l'émetteur en cours.
			enum class NkFieldOwner : uint8 { NK_FieldOwner_System, NK_FieldOwner_Emitter };

			/// Un champ du texte : sa clé, son genre et où il vit dans le système ou l'émetteur.
			struct NkVfxField {
					const char *key;
					NkFieldKind kind;
					uint32 offset;		///< dans le porteur
					uint8 sinceVersion; ///< la version du format qui a introduit ce champ
			};

			/// Pas de module « présent » pour une section qui n'est pas facultative.
			constexpr uint32 NO_FLAG = 0xFFFFFFFFu;

			/// Une section du texte : son mot, son porteur, son drapeau « présent » et ses champs.
			struct NkVfxSection {
					const char *keyword;
					NkFieldOwner owner;
					uint32 flag; ///< décalage du booléen `present` dans l'émetteur, ou NO_FLAG
					const NkVfxField *fields;
					uint32 count;
					uint8 sinceVersion; ///< la version du format qui a introduit cette section
					/// La cohérence du module entier, une fois sa ligne lue (et avant de l'écrire) : nul si
					/// valide, sinon la raison. Nul : aucune vérification au-delà des champs.
					const char *(*check)(const uint8 *base);
			};

/// Un champ du système, puis un champ de l'émetteur, tous deux de la version 1.
#define NK_VFX_FIELD_S(key, kind, member)                                                                              \
	{key, NkFieldKind::kind, static_cast<uint32>(__builtin_offsetof(NkVfxSystem, member)), 1}
#define NK_VFX_FIELD_E(key, kind, member)                                                                              \
	{key, NkFieldKind::kind, static_cast<uint32>(__builtin_offsetof(NkVfxEmitter, member)), 1}
/// Un champ de la version 2 ajouté à une section de la version 1 (une section v2 entière porte sa version).
#define NK_VFX_FIELD_E2(key, kind, member)                                                                             \
	{key, NkFieldKind::kind, static_cast<uint32>(__builtin_offsetof(NkVfxEmitter, member)), 2}

			// Les champs de chaque section, dans l'ordre d'écriture ; les clés sont les mots français du texte.
			const NkVfxField kSystem[] = {NK_VFX_FIELD_S("graine", NK_FieldKind_Integer, seed),
										  NK_VFX_FIELD_S("plafond", NK_FieldKind_Integer, cap),
										  NK_VFX_FIELD_S("espace", NK_FieldKind_Space, space),
										  NK_VFX_FIELD_S("dimension", NK_FieldKind_Dimension, dimension)};
			const NkVfxField kEmitter[] = {NK_VFX_FIELD_E("nom", NK_FieldKind_Name, name),
										   NK_VFX_FIELD_E("graine", NK_FieldKind_Integer, seed),
										   NK_VFX_FIELD_E("max", NK_FieldKind_Integer, maxParticles)};
			const NkVfxField kSpawn[] = {NK_VFX_FIELD_E("debit", NK_FieldKind_Real, spawnRate),
										 NK_VFX_FIELD_E("duree", NK_FieldKind_Real, duration),
										 NK_VFX_FIELD_E("rafale", NK_FieldKind_Integer, burst),
										 NK_VFX_FIELD_E("boucle", NK_FieldKind_Boolean, loop),
										 NK_VFX_FIELD_E("zone", NK_FieldKind_Zone, zone),
										 NK_VFX_FIELD_E("rayon", NK_FieldKind_Real, zoneRadius),
										 NK_VFX_FIELD_E("largeur", NK_FieldKind_Real, zoneWidth),
										 NK_VFX_FIELD_E2("decalageX", NK_FieldKind_Real, offsetX),
										 NK_VFX_FIELD_E2("decalageY", NK_FieldKind_Real, offsetY)};
			const NkVfxField kLife[] = {NK_VFX_FIELD_E("min", NK_FieldKind_Real, minLife),
										NK_VFX_FIELD_E("max", NK_FieldKind_Real, maxLife)};
			const NkVfxField kMotion[] = {NK_VFX_FIELD_E("vitesseMin", NK_FieldKind_Real, minSpeed),
										  NK_VFX_FIELD_E("vitesseMax", NK_FieldKind_Real, maxSpeed),
										  NK_VFX_FIELD_E("direction", NK_FieldKind_Real, direction),
										  NK_VFX_FIELD_E("dispersion", NK_FieldKind_Real, spread),
										  NK_VFX_FIELD_E("gravite", NK_FieldKind_Real, gravity),
										  NK_VFX_FIELD_E("frein", NK_FieldKind_Real, drag),
										  NK_VFX_FIELD_E2("graviteX", NK_FieldKind_Real, gravityX)};
			const NkVfxField kSize[] = {NK_VFX_FIELD_E("debut", NK_FieldKind_Real, startSize),
										NK_VFX_FIELD_E("fin", NK_FieldKind_Real, endSize)};
			const NkVfxField kColor[] = {NK_VFX_FIELD_E("debut", NK_FieldKind_Color, startColor),
										 NK_VFX_FIELD_E("milieu", NK_FieldKind_Color, midColor),
										 NK_VFX_FIELD_E("fin", NK_FieldKind_Color, endColor)};
			const NkVfxField kShape[] = {NK_VFX_FIELD_E("type", NK_FieldKind_Shape, shape),
										 NK_VFX_FIELD_E("additif", NK_FieldKind_Boolean, additive)};
			const NkVfxField kTrail[] = {NK_VFX_FIELD_E("points", NK_FieldKind_Integer, trail.points),
										 NK_VFX_FIELD_E("intervalle", NK_FieldKind_Real, trail.interval),
										 NK_VFX_FIELD_E("largeur", NK_FieldKind_Real, trail.width),
										 NK_VFX_FIELD_E("opacite", NK_FieldKind_Real, trail.opacity)};
			const NkVfxField kLight[] = {NK_VFX_FIELD_E("intensite", NK_FieldKind_Real, light.intensity),
										 NK_VFX_FIELD_E("portee", NK_FieldKind_Real, light.range),
										 NK_VFX_FIELD_E("attenuation", NK_FieldKind_Real, light.attenuation),
										 NK_VFX_FIELD_E("cellule", NK_FieldKind_Real, light.cell),
										 NK_VFX_FIELD_E("groupes", NK_FieldKind_Integer, light.maxGroups),
										 NK_VFX_FIELD_E("couleur", NK_FieldKind_Color, light.color),
										 NK_VFX_FIELD_E("chaleur", NK_FieldKind_Real, light.heat),
										 NK_VFX_FIELD_E("halo", NK_FieldKind_Real, light.halo)};
			const NkVfxField kDistortion[] = {NK_VFX_FIELD_E("force", NK_FieldKind_Real, distortion.strength),
											  NK_VFX_FIELD_E("longueur", NK_FieldKind_Real, distortion.length),
											  NK_VFX_FIELD_E("vitesse", NK_FieldKind_Real, distortion.speed),
											  NK_VFX_FIELD_E("bord", NK_FieldKind_Real, distortion.edge),
											  NK_VFX_FIELD_E("pas", NK_FieldKind_Real, distortion.step),
											  NK_VFX_FIELD_E("graine", NK_FieldKind_Integer, distortion.seed),
											  NK_VFX_FIELD_E("suit", NK_FieldKind_Boolean, distortion.followsEmitter)};
			// (v2) Les courbes sur la vie : le mode, puis les clés (la courbe entière au décalage de « cles »).
			const NkVfxField kSpeedCurve[] = {NK_VFX_FIELD_E("mode", NK_FieldKind_Interpolation, speedCurve.mode),
											  NK_VFX_FIELD_E("cles", NK_FieldKind_Keys, speedCurve)};
			const NkVfxField kRotationCurve[] = {NK_VFX_FIELD_E("mode", NK_FieldKind_Interpolation, rotationCurve.mode),
												 NK_VFX_FIELD_E("cles", NK_FieldKind_Keys, rotationCurve)};
			const NkVfxField kSizeCurve[] = {NK_VFX_FIELD_E("mode", NK_FieldKind_Interpolation, sizeCurve.mode),
											 NK_VFX_FIELD_E("cles", NK_FieldKind_Keys, sizeCurve)};
			const NkVfxField kGradient[] = {NK_VFX_FIELD_E("mode", NK_FieldKind_Interpolation, gradient.mode),
											NK_VFX_FIELD_E("cles", NK_FieldKind_Color_Keys, gradient)};
			// (v2) Les images animées.
			const NkVfxField kFlipbook[] = {NK_VFX_FIELD_E("colonnes", NK_FieldKind_Integer, flipbook.columns),
											NK_VFX_FIELD_E("lignes", NK_FieldKind_Integer, flipbook.rows),
											NK_VFX_FIELD_E("nombre", NK_FieldKind_Integer, flipbook.count),
											NK_VFX_FIELD_E("cadence", NK_FieldKind_Real, flipbook.frameRate),
											NK_VFX_FIELD_E("hasard", NK_FieldKind_Boolean, flipbook.randomStart),
											NK_VFX_FIELD_E("boucle", NK_FieldKind_Boolean, flipbook.loop)};
			// (v2) Les sous-émetteurs.
			const NkVfxField kSubOnBirth[] = {
				NK_VFX_FIELD_E("cible", NK_FieldKind_Name, subOnBirth.target),
				NK_VFX_FIELD_E("nombre", NK_FieldKind_Integer, subOnBirth.count),
				NK_VFX_FIELD_E("chance", NK_FieldKind_Real, subOnBirth.chance),
				NK_VFX_FIELD_E("heritage", NK_FieldKind_Real, subOnBirth.inheritVelocity)};
			const NkVfxField kSubOnDeath[] = {
				NK_VFX_FIELD_E("cible", NK_FieldKind_Name, subOnDeath.target),
				NK_VFX_FIELD_E("nombre", NK_FieldKind_Integer, subOnDeath.count),
				NK_VFX_FIELD_E("chance", NK_FieldKind_Real, subOnDeath.chance),
				NK_VFX_FIELD_E("heritage", NK_FieldKind_Real, subOnDeath.inheritVelocity)};
			// (v2) Le vent de l'hôte et la lumière liée (les presets d'Unkeny, sans perte).
			const NkVfxField kWind[] = {NK_VFX_FIELD_E("prise", NK_FieldKind_Real, wind.influence),
										NK_VFX_FIELD_E("souffle", NK_FieldKind_Real, wind.gust)};
			const NkVfxField kLighting[] = {NK_VFX_FIELD_E("couleur", NK_FieldKind_Color, lighting.color),
											NK_VFX_FIELD_E("intensite", NK_FieldKind_Real, lighting.intensity),
											NK_VFX_FIELD_E("portee", NK_FieldKind_Real, lighting.range),
											NK_VFX_FIELD_E("scintillement", NK_FieldKind_Real, lighting.flicker),
											NK_VFX_FIELD_E("ombres", NK_FieldKind_Boolean, lighting.shadows)};

			// Les vérifications des modules entiers (Section::check) : nul si valide, sinon la raison.
			const NkVfxEmitter &EmitterOf(const uint8 *base) noexcept {
				return *reinterpret_cast<const NkVfxEmitter *>(base);
			}

			// Les trois courbes et le dégradé : des clés aux instants croissants dans [0, 1].
			const char *CheckSpeedCurve(const uint8 *base) noexcept {
				return NkVfxCurveValid(EmitterOf(base).speedCurve) ? nullptr : "courbe sans cle ou desordonnee";
			}

			const char *CheckRotationCurve(const uint8 *base) noexcept {
				return NkVfxCurveValid(EmitterOf(base).rotationCurve) ? nullptr : "courbe sans cle ou desordonnee";
			}

			const char *CheckSizeCurve(const uint8 *base) noexcept {
				return NkVfxCurveValid(EmitterOf(base).sizeCurve) ? nullptr : "courbe sans cle ou desordonnee";
			}

			const char *CheckGradient(const uint8 *base) noexcept {
				return NkVfxGradientValid(EmitterOf(base).gradient) ? nullptr : "degrade sans cle ou desordonne";
			}

			// La planche : des côtés dans leurs bornes et une cadence finie.
			const char *CheckFlipbook(const uint8 *base) noexcept {
				return NkVfxFlipbookValid(EmitterOf(base).flipbook) ? nullptr
																	: "planche hors bornes (1 a 64 cases par cote)";
			}

			// Un sous-émetteur : une cible nommée, un nombre dans [1, 64], une chance dans [0, 1], un héritage fini.
			const char *CheckSubEmitter(const NkVfxModuleSubEmitter &s) noexcept {
				if (s.target[0] == '\0') {
					return "sous-emetteur sans cible";
				}
				if (s.count == 0u || s.count > NK_VFX_SUB_COUNT_MAX) {
					return "sous-emetteur : nombre hors de [1, 64]";
				}
				if (!(s.chance >= 0.f && s.chance <= 1.f)) {
					return "sous-emetteur : chance hors de [0, 1]";
				}
				if (!(s.inheritVelocity >= -3.4e38f && s.inheritVelocity <= 3.4e38f)) {
					return "sous-emetteur : heritage non fini";
				}
				return nullptr;
			}

			// Les deux sous-émetteurs d'un émetteur passent par la même règle.
			const char *CheckSubOnBirth(const uint8 *base) noexcept {
				return CheckSubEmitter(EmitterOf(base).subOnBirth);
			}

			const char *CheckSubOnDeath(const uint8 *base) noexcept {
				return CheckSubEmitter(EmitterOf(base).subOnDeath);
			}

			/// Vrai si deux noms d'émetteur sont égaux (au plus NK_VFX_NAME_MAX octets comparés).
			bool SameName(const char *a, const char *b) noexcept {
				for (uint32 i = 0u; i < NK_VFX_NAME_MAX; ++i) {
					if (a[i] != b[i]) {
						return false;
					}
					if (a[i] == '\0') {
						return true;
					}
				}
				return true;
			}

			/// Les liens des sous-émetteurs d'un système entier : chaque cible existe, n'est pas l'émetteur
			/// lui-même, et aucun CYCLE (une chaîne d'événements se termine toujours). Nul si tout va bien.
			const char *CheckLinks(const NkVfxSystem &s) noexcept {
				const uint32 n = s.emitterCount < NK_VFX_EMITTERS_MAX ? s.emitterCount : NK_VFX_EMITTERS_MAX;
				int32 to[NK_VFX_EMITTERS_MAX][2] = {};

				// Chaque lien se résout en indice d'émetteur : une cible inconnue ou soi-même est refusée.
				for (uint32 e = 0u; e < n; ++e) {
					const NkVfxModuleSubEmitter *links[2] = {&s.emitters[e].subOnBirth, &s.emitters[e].subOnDeath};
					for (uint32 k = 0u; k < 2u; ++k) {
						to[e][k] = -1;
						if (!links[k]->present) {
							continue;
						}
						for (uint32 c = 0u; c < n; ++c) {
							if (SameName(s.emitters[c].name, links[k]->target)) {
								to[e][k] = static_cast<int32>(c);
								break;
							}
						}
						if (to[e][k] < 0) {
							return "sous-emetteur : cible inconnue";
						}
						if (to[e][k] == static_cast<int32>(e)) {
							return "sous-emetteur : il se vise lui-meme";
						}
					}
				}

				// Un cycle : en partant de chaque émetteur, une chaîne de plus de n liens repasse forcément par un
				// émetteur déjà vu. On suit toutes les chaînes jusqu'à n + 1 liens (n <= 8, deux liens chacun).
				for (uint32 e = 0u; e < n; ++e) {
					uint32 front = 1u << e; // les émetteurs atteints en exactement `step` liens
					for (uint32 step = 0u; step <= n && front != 0u; ++step) {
						uint32 next = 0u;
						for (uint32 a = 0u; a < n; ++a) {
							if ((front & (1u << a)) == 0u) {
								continue;
							}
							for (uint32 k = 0u; k < 2u; ++k) {
								if (to[a][k] >= 0) {
									next |= 1u << static_cast<uint32>(to[a][k]);
								}
							}
						}
						front = next;
					}
					if (front != 0u) {
						return "sous-emetteurs en cycle";
					}
				}
				return nullptr;
			}

/// Le nombre d'éléments d'un tableau, et le décalage du drapeau « présent » d'un module de l'émetteur.
#define NK_VFX_COUNT(t) static_cast<uint32>(sizeof(t) / sizeof(t[0]))
#define NK_VFX_FLAG(module) static_cast<uint32>(__builtin_offsetof(NkVfxEmitter, module.present))

			/// L'ordre de cette table EST l'ordre canonique du texte. « emetteur » ouvre un émetteur, « fin » le clôt
			/// (mot sans champs, traité à part). Les sections de la v2 se rangent près de ce qu'elles règlent.
			const NkVfxSection kSections[] = {
				{"systeme", NkFieldOwner::NK_FieldOwner_System, NO_FLAG, kSystem, NK_VFX_COUNT(kSystem), 1, nullptr},
				{"emetteur", NkFieldOwner::NK_FieldOwner_Emitter, NO_FLAG, kEmitter, NK_VFX_COUNT(kEmitter), 1,
				 nullptr},
				{"apparition", NkFieldOwner::NK_FieldOwner_Emitter, NO_FLAG, kSpawn, NK_VFX_COUNT(kSpawn), 1, nullptr},
				{"vie", NkFieldOwner::NK_FieldOwner_Emitter, NO_FLAG, kLife, NK_VFX_COUNT(kLife), 1, nullptr},
				{"mouvement", NkFieldOwner::NK_FieldOwner_Emitter, NO_FLAG, kMotion, NK_VFX_COUNT(kMotion), 1, nullptr},
				{"courbeVitesse", NkFieldOwner::NK_FieldOwner_Emitter, NK_VFX_FLAG(speedCurve), kSpeedCurve,
				 NK_VFX_COUNT(kSpeedCurve), 2, CheckSpeedCurve},
				{"courbeRotation", NkFieldOwner::NK_FieldOwner_Emitter, NK_VFX_FLAG(rotationCurve), kRotationCurve,
				 NK_VFX_COUNT(kRotationCurve), 2, CheckRotationCurve},
				{"taille", NkFieldOwner::NK_FieldOwner_Emitter, NO_FLAG, kSize, NK_VFX_COUNT(kSize), 1, nullptr},
				{"courbeTaille", NkFieldOwner::NK_FieldOwner_Emitter, NK_VFX_FLAG(sizeCurve), kSizeCurve,
				 NK_VFX_COUNT(kSizeCurve), 2, CheckSizeCurve},
				{"couleur", NkFieldOwner::NK_FieldOwner_Emitter, NO_FLAG, kColor, NK_VFX_COUNT(kColor), 1, nullptr},
				{"degrade", NkFieldOwner::NK_FieldOwner_Emitter, NK_VFX_FLAG(gradient), kGradient,
				 NK_VFX_COUNT(kGradient), 2, CheckGradient},
				{"forme", NkFieldOwner::NK_FieldOwner_Emitter, NO_FLAG, kShape, NK_VFX_COUNT(kShape), 1, nullptr},
				{"images", NkFieldOwner::NK_FieldOwner_Emitter, NK_VFX_FLAG(flipbook), kFlipbook,
				 NK_VFX_COUNT(kFlipbook), 2, CheckFlipbook},
				{"vent", NkFieldOwner::NK_FieldOwner_Emitter, NK_VFX_FLAG(wind), kWind, NK_VFX_COUNT(kWind), 2,
				 nullptr},
				{"trainee", NkFieldOwner::NK_FieldOwner_Emitter, NK_VFX_FLAG(trail), kTrail, NK_VFX_COUNT(kTrail), 1,
				 nullptr},
				{"lumiere", NkFieldOwner::NK_FieldOwner_Emitter, NK_VFX_FLAG(light), kLight, NK_VFX_COUNT(kLight), 1,
				 nullptr},
				{"eclairage", NkFieldOwner::NK_FieldOwner_Emitter, NK_VFX_FLAG(lighting), kLighting,
				 NK_VFX_COUNT(kLighting), 2, nullptr},
				{"distorsion", NkFieldOwner::NK_FieldOwner_Emitter, NK_VFX_FLAG(distortion), kDistortion,
				 NK_VFX_COUNT(kDistortion), 1, nullptr},
				{"sousNaissance", NkFieldOwner::NK_FieldOwner_Emitter, NK_VFX_FLAG(subOnBirth), kSubOnBirth,
				 NK_VFX_COUNT(kSubOnBirth), 2, CheckSubOnBirth},
				{"sousMort", NkFieldOwner::NK_FieldOwner_Emitter, NK_VFX_FLAG(subOnDeath), kSubOnDeath,
				 NK_VFX_COUNT(kSubOnDeath), 2, CheckSubOnDeath}};
			constexpr uint32 kSectionCount = NK_VFX_COUNT(kSections);

#undef NK_VFX_FIELD_S
#undef NK_VFX_FIELD_E
#undef NK_VFX_FIELD_E2
#undef NK_VFX_FLAG

			/// Les mots des énumérations, rangés par valeur.
			const char *const kSpaces[] = {"monde", "local"};
			const char *const kDimensions[] = {"2d", "2.5d", "3d"};
			const char *const kZones[] = {"point", "disque", "ligne", "boite"};
			const char *const kShapes[] = {"douce", "trait", "pleine", "ruban"};
			const char *const kInterpolations[] = {"palier", "lineaire", "lisse"}; //

			/// Les mots d'une énumération et leur nombre (nul : le genre n'est pas une énumération).
			const char *const *EnumWords(NkFieldKind g, uint32 &count) noexcept {
				switch (g) {
					case NkFieldKind::NK_FieldKind_Space:
						count = 2u;
						return kSpaces;
					case NkFieldKind::NK_FieldKind_Dimension:
						count = 3u;
						return kDimensions;
					case NkFieldKind::NK_FieldKind_Zone:
						count = 4u;
						return kZones;
					case NkFieldKind::NK_FieldKind_Shape:
						count = 4u;
						return kShapes;
					case NkFieldKind::NK_FieldKind_Interpolation:
						count = 3u;
						return kInterpolations;
					default:
						count = 0u;
						return nullptr;
				}
			}

			// -----------------------------------------------------------------
			// Petits outils de texte
			// -----------------------------------------------------------------

			/// Vrai si les `na` octets de `a` forment exactement le texte `b` (terminé par un zéro).
			bool Equal(const char *a, uint32 na, const char *b) noexcept {
				uint32 i = 0u;
				for (; i < na; ++i) {
					if (b[i] == '\0' || b[i] != a[i]) {
						return false;
					}
				}
				return b[i] == '\0';
			}

			/// Vrai pour un chiffre décimal.
			bool IsDigit(char c) noexcept {
				return c >= '0' && c <= '9';
			}

			/// La valeur d'un chiffre hexadécimal (majuscule ou minuscule), ou -1.
			int32 HexValue(char c) noexcept {
				if (c >= '0' && c <= '9') {
					return c - '0';
				}
				if (c >= 'A' && c <= 'F') {
					return c - 'A' + 10;
				}
				if (c >= 'a' && c <= 'f') {
					return c - 'a' + 10;
				}
				return -1;
			}

			/// Les bits d'un flottant, et l'inverse (sans bibliothèque standard).
			uint32 FloatToBits(float32 x) noexcept {
				union {
						float32 f;
						uint32 u;
				} c;

				c.f = x;
				return c.u;
			}

			/// Le flottant dont les bits sont `u`.
			float32 BitsToFloat(uint32 u) noexcept {
				union {
						float32 f;
						uint32 u;
				} c;

				c.u = u;
				return c.f;
			}

			/// 8 chiffres hexadécimaux exactement.
			bool ReadHex8(const char *t, uint32 n, uint32 &out) noexcept {
				if (n != 8u) {
					return false;
				}
				uint32 v = 0u;
				for (uint32 i = 0; i < 8u; ++i) {
					const int32 h = HexValue(t[i]);
					if (h < 0) {
						return false;
					}
					v = (v << 4) | static_cast<uint32>(h);
				}
				out = v;
				return true;
			}

			/// Un entier non signé de 1 à 10 chiffres décimaux, qui tient sur 32 bits.
			bool ReadInteger(const char *t, uint32 n, uint32 &out) noexcept {
				if (n == 0u || n > 10u) {
					return false;
				}
				uint64 v = 0u;
				for (uint32 i = 0; i < n; ++i) {
					if (!IsDigit(t[i])) {
						return false;
					}
					v = v * 10u + static_cast<uint64>(t[i] - '0');
				}
				if (v > 0xFFFFFFFFull) {
					return false;
				}
				out = static_cast<uint32>(v);
				return true;
			}

			/// Un réel : décimal ([-+]chiffres[.chiffres][e[-+]chiffres]) ou bits (« b » + 8 chiffres hexadécimaux).
			bool ReadReal(const char *t, uint32 n, float32 &out) noexcept {
				if (n == 9u && t[0] == 'b') {
					uint32 u = 0u;
					if (!ReadHex8(t + 1, 8u, u)) {
						return false;
					}
					out = BitsToFloat(u);
					return true;
				}

				// Le décimal : le signe, puis la mantisse entière `m` et l'exposant décimal `e10`.
				static const float64 kPowers[23] = {1e0,  1e1,	1e2,  1e3,	1e4,  1e5,	1e6,  1e7,
													1e8,  1e9,	1e10, 1e11, 1e12, 1e13, 1e14, 1e15,
													1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22};
				uint32 i = 0u;
				bool negative = false;
				if (i < n && (t[i] == '-' || t[i] == '+')) {
					negative = t[i] == '-';
					++i;
				}
				uint64 m = 0u;
				int32 e10 = 0;
				bool anyDigit = false;
				const uint64 kFullDigits = (0xFFFFFFFFFFFFFFFFull - 9u) / 10u;
				for (; i < n && IsDigit(t[i]); ++i) {
					anyDigit = true;
					if (m <= kFullDigits) {
						m = m * 10u + static_cast<uint64>(t[i] - '0');
					} else if (e10 < 100000) {
						++e10; // chiffre au-delà de 19 : seul son rang compte
					}
				}
				if (i < n && t[i] == '.') {
					++i;
					for (; i < n && IsDigit(t[i]); ++i) {
						anyDigit = true;
						if (m <= kFullDigits) {
							m = m * 10u + static_cast<uint64>(t[i] - '0');
							--e10;
						}
					}
				}
				if (!anyDigit) {
					return false;
				}

				// L'exposant facultatif, puis plus rien : un caractère de trop refuse le nombre.
				if (i < n && (t[i] == 'e' || t[i] == 'E')) {
					++i;
					bool eNeg = false;
					if (i < n && (t[i] == '-' || t[i] == '+')) {
						eNeg = t[i] == '-';
						++i;
					}
					int32 e = 0;
					bool exponentDigit = false;
					for (; i < n && IsDigit(t[i]); ++i) {
						exponentDigit = true;
						if (e < 100000) {
							e = e * 10 + (t[i] - '0');
						}
					}
					if (!exponentDigit) {
						return false;
					}
					e10 += eNeg ? -e : e;
				}
				if (i != n) {
					return false;
				}

				// m x 10^e10 en double : une seule opération exacte puis arrondie tant que |e10| <= 22.
				float64 v = static_cast<float64>(m);
				if (m != 0u) {
					int32 e = e10;
					while (e > 22) {
						v *= 1e22;
						e -= 22;
					}
					while (e < -22) {
						v /= 1e22;
						e += 22;
					}
					v = e >= 0 ? v * kPowers[e] : v / kPowers[-e];
				}
				// Au-delà du plus grand float32 (ou infini) : refusé, jamais saturé en silence.
				if (!(v <= 3.4028234663852886e38)) {
					return false;
				}
				const float32 f = static_cast<float32>(v);
				out = negative ? -f : f;
				return true;
			}

			// -----------------------------------------------------------------
			// L'écriture
			// -----------------------------------------------------------------

			/// Le texte en cours d'écriture : un tampon, sa capacité, la longueur écrite et le débordement.
			struct NkVfxWriter {
					char *t = nullptr;
					uint32 cap = 0u;
					uint32 n = 0u;
					bool overflowed = false;

					/// Un caractère ; un tampon plein marque le débordement au lieu d'écrire.
					void AppendChar(char c) noexcept {
						if (n + 1u >= cap) { // la place du zéro final est toujours gardée
							overflowed = true;
							return;
						}
						t[n++] = c;
					}

					/// Un texte terminé par un zéro.
					void AppendText(const char *s) noexcept {
						while (*s != '\0') {
							AppendChar(*s++);
						}
					}

					/// Un entier en décimal (les chiffres sont tirés à l'envers, puis écrits dans l'ordre).
					void AppendInteger(uint32 v) noexcept {
						char c[10];
						uint32 k = 0u;
						do {
							c[k++] = static_cast<char>('0' + v % 10u);
							v /= 10u;
						} while (v != 0u);
						while (k > 0u) {
							AppendChar(c[--k]);
						}
					}

					/// Huit chiffres hexadécimaux majuscules (une couleur RRGGBBAA, ou les bits d'un flottant).
					void AppendHex8(uint32 v) noexcept {
						static const char kHexDigits[] = "0123456789ABCDEF";
						for (int32 d = 28; d >= 0; d -= 4) {
							AppendChar(kHexDigits[(v >> static_cast<uint32>(d)) & 0xFu]);
						}
					}

					/// Le décimal le plus court (6 à 9 chiffres) que ReadReal rend au bit ; à défaut, les bits.
					void AppendReal(float32 x, bool sixDigits) noexcept {
						char d[40];
						const int32 pMax = sixDigits ? 6 : 9;
						for (int32 p = 6; p <= pMax; ++p) {
							const int32 l = NkSnprintf(d, sizeof(d), "%.*g", p, static_cast<float64>(x));
							if (l <= 0 || l >= static_cast<int32>(sizeof(d))) {
								break;
							}
							float32 reread = 0.f;
							if (sixDigits || (ReadReal(d, static_cast<uint32>(l), reread) &&
											  FloatToBits(reread) == FloatToBits(x))) {
								AppendText(d);
								return;
							}
						}
						AppendChar('b');
						AppendHex8(FloatToBits(x));
					}
			};

			/// Un nom d'émetteur : 1 à NK_VFX_NAME_MAX - 1 octets, sans espace, contrôle, « = » ni « # ».
			bool IsValidName(const char *name) noexcept {
				uint32 i = 0u;
				for (; i < NK_VFX_NAME_MAX && name[i] != '\0'; ++i) {
					const uint8 c = static_cast<uint8>(name[i]);
					if (c <= 0x20u || c == '=' || c == '#' || c == 0x7Fu) {
						return false;
					}
				}
				return i > 0u && i < NK_VFX_NAME_MAX;
			}

			/// Écrit la valeur d'un champ selon son genre ; faux si elle ne peut pas s'écrire (nom invalide, courbe
			/// vide).
			bool WriteValue(NkVfxWriter &w, const NkVfxField &c, const uint8 *base, bool sixDigits) noexcept {
				const uint8 *p = base + c.offset;
				switch (c.kind) {
					case NkFieldKind::NK_FieldKind_Real:
						w.AppendReal(*reinterpret_cast<const float32 *>(p), sixDigits);
						return true;
					case NkFieldKind::NK_FieldKind_Integer:
						w.AppendInteger(*reinterpret_cast<const uint32 *>(p));
						return true;
					case NkFieldKind::NK_FieldKind_Boolean:
						w.AppendText(*reinterpret_cast<const bool *>(p) ? "oui" : "non");
						return true;
					case NkFieldKind::NK_FieldKind_Color:
						w.AppendHex8(*reinterpret_cast<const uint32 *>(p));
						return true;
					case NkFieldKind::NK_FieldKind_Name: {
						const char *name = reinterpret_cast<const char *>(p);
						if (!IsValidName(name)) {
							return false;
						}
						w.AppendText(name);
						return true;
					}
					case NkFieldKind::NK_FieldKind_Space:
					case NkFieldKind::NK_FieldKind_Dimension:
					case NkFieldKind::NK_FieldKind_Zone:
					case NkFieldKind::NK_FieldKind_Shape:
					case NkFieldKind::NK_FieldKind_Interpolation: {
						const uint8 v = *p;
						uint32 count = 0u;
						const char *const *words = EnumWords(c.kind, count);
						if (v >= count) {
							return false;
						}
						w.AppendText(words[v]);
						return true;
					}
					case NkFieldKind::NK_FieldKind_Keys: {
						// « t:v,t:v » ; une courbe invalide ne s'écrit pas.
						const NkVfxCurve &k = *reinterpret_cast<const NkVfxCurve *>(p);
						if (!NkVfxCurveValid(k)) {
							return false;
						}
						for (uint32 i = 0; i < k.count; ++i) {
							if (i > 0u) {
								w.AppendChar(',');
							}
							w.AppendReal(k.keys[i].t, sixDigits);
							w.AppendChar(':');
							w.AppendReal(k.keys[i].v, sixDigits);
						}
						return true;
					}
					case NkFieldKind::NK_FieldKind_Color_Keys: {
						const NkVfxGradient &d = *reinterpret_cast<const NkVfxGradient *>(p);
						if (!NkVfxGradientValid(d)) {
							return false;
						}
						for (uint32 i = 0; i < d.count; ++i) {
							if (i > 0u) {
								w.AppendChar(',');
							}
							w.AppendReal(d.keys[i].t, sixDigits);
							w.AppendChar(':');
							w.AppendHex8(d.keys[i].color);
						}
						return true;
					}
				}
				return false;
			}

			/// Écrit une ligne : le mot de la section, puis chaque « clé=valeur » de la table, dans l'ordre.
			bool WriteSection(NkVfxWriter &w, const NkVfxSection &s, const uint8 *base, bool sixDigits) noexcept {
				w.AppendText(s.keyword);
				for (uint32 i = 0; i < s.count; ++i) {
					w.AppendChar(' ');
					w.AppendText(s.fields[i].key);
					w.AppendChar('=');
					if (!WriteValue(w, s.fields[i], base, sixDigits)) {
						return false;
					}
				}
				w.AppendChar('\n');
				return true;
			}

			// -----------------------------------------------------------------
			// La lecture
			// -----------------------------------------------------------------

			/// Lit la valeur d'un champ selon son genre et la range à son décalage ; faux si elle est mal formée.
			bool ReadValue(const NkVfxField &c, uint8 *base, const char *v, uint32 nv) noexcept {
				uint8 *p = base + c.offset;
				switch (c.kind) {
					case NkFieldKind::NK_FieldKind_Real:
						return ReadReal(v, nv, *reinterpret_cast<float32 *>(p));
					case NkFieldKind::NK_FieldKind_Integer:
						return ReadInteger(v, nv, *reinterpret_cast<uint32 *>(p));
					case NkFieldKind::NK_FieldKind_Boolean:
						if (Equal(v, nv, "oui") || Equal(v, nv, "non")) {
							*reinterpret_cast<bool *>(p) = v[0] == 'o';
							return true;
						}
						return false;
					case NkFieldKind::NK_FieldKind_Color:
						return ReadHex8(v, nv, *reinterpret_cast<uint32 *>(p));
					case NkFieldKind::NK_FieldKind_Name: {
						if (nv == 0u || nv >= NK_VFX_NAME_MAX) {
							return false;
						}
						char *name = reinterpret_cast<char *>(p);
						for (uint32 i = 0; i < nv; ++i) {
							name[i] = v[i];
						}
						for (uint32 i = nv; i < NK_VFX_NAME_MAX; ++i) {
							name[i] = '\0';
						}
						return IsValidName(name);
					}
					case NkFieldKind::NK_FieldKind_Space:
					case NkFieldKind::NK_FieldKind_Dimension:
					case NkFieldKind::NK_FieldKind_Zone:
					case NkFieldKind::NK_FieldKind_Shape:
					case NkFieldKind::NK_FieldKind_Interpolation: {
						uint32 count = 0u;
						const char *const *words = EnumWords(c.kind, count);
						for (uint32 k = 0; k < count; ++k) {
							if (Equal(v, nv, words[k])) {
								*p = static_cast<uint8>(k);
								return true;
							}
						}
						return false;
					}
					case NkFieldKind::NK_FieldKind_Keys:
					case NkFieldKind::NK_FieldKind_Color_Keys: {
						// Une liste « t:v » séparée par des virgules, 1 à NK_VFX_KEYS_MAX éléments, instants
						// strictement croissants dans [0, 1] (vérifiés par NkVfxCurveValid, NkVfxGradientValid).
						const bool color = c.kind == NkFieldKind::NK_FieldKind_Color_Keys;
						NkVfxCurve *curve = color ? nullptr : reinterpret_cast<NkVfxCurve *>(p);
						NkVfxGradient *gradient = color ? reinterpret_cast<NkVfxGradient *>(p) : nullptr;
						uint32 count = 0u;
						uint32 i = 0u;

						// Chaque élément « t:v » jusqu'à la virgule suivante : l'instant, puis la valeur ou la couleur.
						while (i < nv) {
							uint32 end = i;
							while (end < nv && v[end] != ',') {
								++end;
							}
							uint32 colon = i;
							while (colon < end && v[colon] != ':') {
								++colon;
							}
							if (colon == i || colon >= end || count >= NK_VFX_KEYS_MAX) {
								return false; // « t:v » attendu, ou trop de clés
							}
							float32 t = 0.f;
							if (!ReadReal(v + i, colon - i, t)) {
								return false;
							}
							const char *val = v + colon + 1u;
							const uint32 nval = end - colon - 1u;
							if (color) {
								gradient->keys[count].t = t;
								if (!ReadHex8(val, nval, gradient->keys[count].color)) {
									return false;
								}
							} else {
								curve->keys[count].t = t;
								if (!ReadReal(val, nval, curve->keys[count].v)) {
									return false;
								}
							}
							++count;
							if (end < nv && end + 1u == nv) {
								return false; // virgule finale
							}
							i = end + 1u;
						}

						// Les clés au-delà de `count` sont remises à zéro, puis le module entier est vérifié.
						if (color) {
							gradient->count = count;
							for (uint32 k = count; k < NK_VFX_KEYS_MAX; ++k) {
								gradient->keys[k] = NkVfxColorKey();
							}
							return NkVfxGradientValid(*gradient);
						}
						curve->count = count;
						for (uint32 k = count; k < NK_VFX_KEYS_MAX; ++k) {
							curve->keys[k] = NkVfxKey();
						}
						return NkVfxCurveValid(*curve);
					}
				}
				return false;
			}

			/// Les mots d'une ligne (séparés par espaces ou tabulations), le commentaire et le retour chariot ôtés.
			constexpr uint32 WORDS_MAX = 24u;

			struct NkVfxLine {
					const char *words[WORDS_MAX];
					uint32 sizes[WORDS_MAX];
					uint32 count = 0u;
					bool tooLong = false;
			};

			/// Découpe une ligne en mots jusqu'au premier « # » ; plus de WORDS_MAX mots marquent la ligne trop longue.
			void SplitWords(const char *t, uint32 n, NkVfxLine &l) noexcept {
				l.count = 0u;
				l.tooLong = false;
				uint32 i = 0u;
				while (i < n) {
					while (i < n && (t[i] == ' ' || t[i] == '\t' || t[i] == '\r')) {
						++i;
					}
					if (i >= n || t[i] == '#') {
						return;
					}
					const uint32 start = i;
					while (i < n && t[i] != ' ' && t[i] != '\t' && t[i] != '\r' && t[i] != '#') {
						++i;
					}
					if (l.count >= WORDS_MAX) {
						l.tooLong = true;
						return;
					}
					l.words[l.count] = t + start;
					l.sizes[l.count] = i - start;
					++l.count;
				}
			}

		} // namespace

		// L'écriture : refusée d'emblée si le système est incohérent, puis tout le texte ou rien.
		uint32 NkVfxWriteText(const NkVfxSystem &s, char *buffer, uint32 capacity) noexcept {
			if (buffer == nullptr || capacity == 0u) {
				return 0u;
			}
			buffer[0] = '\0';
			if (s.emitterCount > NK_VFX_EMITTERS_MAX) {
				return 0u;
			}
			if (CheckLinks(s) != nullptr) {
				return 0u; // une cible inconnue, soi-même ou un cycle ne s'écrivent pas
			}

			// L'en-tête et la ligne du système, puis chaque émetteur : ses sections présentes et « fin ».
			const bool six = MutationRequested("vfx-format-six-chiffres");
			NkVfxWriter w;
			w.t = buffer;
			w.cap = capacity;
			w.AppendText("nkvfx "); // la version écrite : NK_VFX_FORMAT_VERSION (2)
			w.AppendInteger(NK_VFX_FORMAT_VERSION);
			w.AppendChar('\n');
			bool ok = WriteSection(w, kSections[0], reinterpret_cast<const uint8 *>(&s), six);
			for (uint32 e = 0; ok && e < s.emitterCount; ++e) {
				const uint8 *base = reinterpret_cast<const uint8 *>(&s.emitters[e]);
				for (uint32 k = 1u; ok && k < kSectionCount; ++k) {
					if (kSections[k].flag != NO_FLAG && !*reinterpret_cast<const bool *>(base + kSections[k].flag)) {
						continue; // module absent : pas de ligne
					}
					if (kSections[k].check != nullptr && kSections[k].check(base) != nullptr) {
						ok = false; // un module incohérent ne s'écrit pas
						break;
					}
					ok = WriteSection(w, kSections[k], base, six);
				}
				w.AppendText("fin\n");
			}

			// Un texte incomplet n'est jamais rendu : le tampon reçoit une chaîne vide.
			if (!ok || w.overflowed) {
				buffer[0] = '\0';
				return 0u;
			}
			buffer[w.n] = '\0';
			return w.n;
		}

		// La lecture : ligne par ligne, la première faute arrête tout et rend le système par défaut.
		bool NkVfxReadText(const char *text, uint32 size, NkVfxSystem &output, NkVfxFormatError *error) noexcept {
			const bool lax = MutationRequested("vfx-format-laxiste");
			const bool versionIgnored = MutationRequested("vfx-format-version-ignoree"); // contre-épreuve de F7
			output = NkVfxSystem();
			uint32 number = 0u;
			const char *reason = nullptr;
			bool header = false;
			uint32 version = 0u; // celle de l'en-tête : 1 ou 2
			NkVfxEmitter *current = nullptr;
			uint32 i = 0u;
			if (text == nullptr) {
				size = 0u;
			}
			NkVfxLine l;

			// Chaque ligne : ses mots, puis l'en-tête, « fin », ou une section et ses paires clé=valeur.
			while (reason == nullptr && i < size) {
				uint32 end = i;
				while (end < size && text[end] != '\n') {
					++end;
				}
				++number;
				SplitWords(text + i, end - i, l);
				i = end + 1u;
				if (l.tooLong) {
					reason = "ligne trop longue";
					break;
				}
				if (l.count == 0u) {
					continue;
				}
				if (!header) {
					if (!Equal(l.words[0], l.sizes[0], "nkvfx")) {
						reason = "en-tete « nkvfx 2 » attendu";
					} else if (l.count != 2u ||
							   !(Equal(l.words[1], l.sizes[1], "1") || Equal(l.words[1], l.sizes[1], "2"))) {
						reason = "version non prise en charge (1 ou 2)";
					} else {
						version = l.words[1][0] == '1' ? 1u : 2u;
					}
					header = true;
					continue;
				}
				if (Equal(l.words[0], l.sizes[0], "fin")) {
					if (current == nullptr || l.count != 1u) {
						reason = "« fin » hors d'un emetteur";
					}
					current = nullptr;
					continue;
				}

				// La section : son mot, sa version, puis son porteur (le système, un émetteur neuf ou l'émetteur en
				// cours).
				const NkVfxSection *sec = nullptr;
				for (uint32 k = 0; k < kSectionCount; ++k) {
					if (Equal(l.words[0], l.sizes[0], kSections[k].keyword)) {
						sec = &kSections[k];
						break;
					}
				}
				if (sec == nullptr) {
					reason = "mot de section inconnu";
					break;
				}
				if (sec->sinceVersion > version && !versionIgnored) {
					reason = "section d'une version posterieure a celle de l'en-tete";
					break;
				}
				uint8 *base = nullptr;
				if (sec->owner == NkFieldOwner::NK_FieldOwner_System) {
					base = reinterpret_cast<uint8 *>(&output);
				} else if (sec == &kSections[1]) { // « emetteur » : en ouvre un neuf
					if (current != nullptr) {
						reason = "emetteur non clos (« fin » attendu)";
						break;
					}
					if (output.emitterCount >= NK_VFX_EMITTERS_MAX) {
						reason = "trop d'emetteurs";
						break;
					}
					current = &output.emitters[output.emitterCount++];
					base = reinterpret_cast<uint8 *>(current);
				} else {
					if (current == nullptr) {
						reason = "module hors d'un emetteur";
						break;
					}
					base = reinterpret_cast<uint8 *>(current);
				}
				if (sec->flag != NO_FLAG) {
					*reinterpret_cast<bool *>(base + sec->flag) = true;
				}

				// Chaque paire clé=valeur : la clé doit exister dans la section et dans la version de l'en-tête.
				for (uint32 m = 1u; reason == nullptr && m < l.count; ++m) {
					const char *word = l.words[m];
					const uint32 n = l.sizes[m];
					uint32 equal = 0u;
					while (equal < n && word[equal] != '=') {
						++equal;
					}
					if (equal == 0u || equal >= n) {
						reason = "paire cle=valeur attendue";
						break;
					}
					const NkVfxField *field = nullptr;
					for (uint32 c = 0; c < sec->count; ++c) {
						if (Equal(word, equal, sec->fields[c].key)) {
							field = &sec->fields[c];
							break;
						}
					}
					if (field == nullptr) {
						if (lax) {
							continue; // CONTRE-ÉPREUVE seulement : la faute de frappe passerait en silence
						}
						reason = "cle inconnue";
						break;
					}
					if (field->sinceVersion > version && !versionIgnored) {
						reason = "cle d'une version posterieure a celle de l'en-tete";
						break;
					}
					if (!ReadValue(*field, base, word + equal + 1u, n - equal - 1u)) {
						reason = "valeur mal formee";
						break;
					}
				}
				if (reason == nullptr && sec == &kSections[1] && current != nullptr && current->name[0] == '\0') {
					reason = "emetteur sans nom";
				}
				// Le module entier doit être cohérent (une courbe sans clé, une planche hors bornes ne se
				// lisent pas : elles ne s'écriraient pas non plus).
				if (reason == nullptr && sec->check != nullptr) {
					reason = sec->check(base);
				}
			}

			// Les fautes qui ne se voient qu'à la fin : pas d'en-tête, un émetteur non clos, des liens incohérents.
			if (reason == nullptr && !header) {
				reason = "texte vide (en-tete « nkvfx 2 » attendu)";
			}
			if (reason == nullptr && current != nullptr) {
				reason = "emetteur non clos (« fin » attendu)";
				++number; // l'erreur est à la fin du texte
			}
			if (reason == nullptr) {
				reason = CheckLinks(output); // les cibles se jugent sur le système entier
			}

			// Un échec ne laisse rien de partiel : le système par défaut, et la ligne et la raison si on les veut.
			if (reason != nullptr) {
				output = NkVfxSystem();
				if (error != nullptr) {
					error->line = number;
					error->reason = reason;
				}
				return false;
			}
			if (error != nullptr) {
				error->line = 0u;
				error->reason = nullptr;
			}
			return true;
		}

	} // namespace vfx
} // namespace nkentseu
