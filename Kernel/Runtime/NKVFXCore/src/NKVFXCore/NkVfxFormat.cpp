// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkVfxFormat.cpp
// =============================================================================
// Le texte .nkvfx v1 : une seule table des champs (section, clé, genre, décalage) sert à l'ÉCRITURE et à la LECTURE,
// pour que les deux ne divergent jamais (un champ ajouté à la table est écrit ET lu). Voir NkVfxFormat.h.
// (11/12/2026, vfx-7) Version 2 : chaque section et chaque champ porte la version qui l'a introduit (`depuis`) ; la
// lecture d'un texte « nkvfx 1 » refuse ce qui vient après la 1 ; l'écriture rend « nkvfx 2 ».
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

			/// Vrai si la contre-épreuve `nom` est demandée (NK_WS_MUTATION, la variable de tous les bancs). Deux vivent
			/// ici : `vfx-format-six-chiffres` (6 chiffres au plus et pas de repli sur les bits : F1 et F3 doivent
			/// rougir) et `vfx-format-laxiste` (une clé inconnue est ignorée au lieu d'être refusée : F5 doit rougir).
			/// (vfx-7) Une troisième : `vfx-format-version-ignoree` (une section ou une clé de la v2 passe dans un texte
			/// v1 : F7 doit rougir).
			bool MutationDemandee(const char *nom) noexcept {
				const char *m = env::GetEnvVar("NK_WS_MUTATION");
				if (m == nullptr || nom == nullptr) {
					return false;
				}
				while (*m != '\0' && *m == *nom) {
					++m;
					++nom;
				}
				return *m == '\0' && *nom == '\0';
			}

			// -----------------------------------------------------------------
			// La table des champs
			// -----------------------------------------------------------------

			/// (vfx-7, v2) INTERPOLATION : palier, lineaire, lisse ; CLES : « t:v,t:v » (NkVfxCourbe entière au
			/// décalage) ; CLES_COULEUR : « t:RRGGBBAA,... » (NkVfxDegrade entier au décalage).
			enum class Genre : uint8 {
				REEL,
				ENTIER,
				BOOLEEN,
				COULEUR,
				NOM,
				ESPACE,
				DIMENSION,
				ZONE,
				FORME,
				INTERPOLATION,
				CLES,
				CLES_COULEUR
			};
			/// Ce que la section décrit : le système, ou l'émetteur en cours.
			enum class Porteur : uint8 { SYSTEME, EMETTEUR };

			struct Champ {
					const char *cle;
					Genre genre;
					uint32 decalage; ///< dans le porteur
					uint8 depuis;	 ///< (vfx-7) la version du format qui a introduit ce champ
			};

			/// Pas de module « présent » pour une section qui n'est pas facultative.
			constexpr uint32 SANS_DRAPEAU = 0xFFFFFFFFu;

			struct Section {
					const char *mot;
					Porteur porteur;
					uint32 drapeau; ///< décalage du booléen `present` dans l'émetteur, ou SANS_DRAPEAU
					const Champ *champs;
					uint32 nb;
					uint8 depuis; ///< (vfx-7) la version du format qui a introduit cette section
					/// (vfx-7) La cohérence du module entier, une fois sa ligne lue (et avant de l'écrire) : nul si
					/// valide, sinon la raison. Nul : aucune vérification au-delà des champs.
					const char *(*verifier)(const uint8 *base);
			};

#define NK_VFX_CHAMP_S(cle, genre, membre)                                                                             \
	{cle, Genre::genre, static_cast<uint32>(__builtin_offsetof(NkVfxSysteme, membre)), 1}
#define NK_VFX_CHAMP_E(cle, genre, membre)                                                                             \
	{cle, Genre::genre, static_cast<uint32>(__builtin_offsetof(NkVfxEmetteur, membre)), 1}
/// (vfx-7) Un champ de la version 2 ajouté à une section de la version 1 (une section v2 entière porte sa version).
#define NK_VFX_CHAMP_E2(cle, genre, membre)                                                                            \
	{cle, Genre::genre, static_cast<uint32>(__builtin_offsetof(NkVfxEmetteur, membre)), 2}

			const Champ kSysteme[] = {
				NK_VFX_CHAMP_S("graine", ENTIER, graine), NK_VFX_CHAMP_S("plafond", ENTIER, plafond),
				NK_VFX_CHAMP_S("espace", ESPACE, espace), NK_VFX_CHAMP_S("dimension", DIMENSION, dimension)};
			const Champ kEmetteur[] = {NK_VFX_CHAMP_E("nom", NOM, nom), NK_VFX_CHAMP_E("graine", ENTIER, graine),
									   NK_VFX_CHAMP_E("max", ENTIER, maxParticules)};
			const Champ kApparition[] = {
				NK_VFX_CHAMP_E("debit", REEL, debit),	 NK_VFX_CHAMP_E("duree", REEL, duree),
				NK_VFX_CHAMP_E("rafale", ENTIER, rafale), NK_VFX_CHAMP_E("boucle", BOOLEEN, boucle),
				NK_VFX_CHAMP_E("zone", ZONE, zone),		 NK_VFX_CHAMP_E("rayon", REEL, rayonZone),
				NK_VFX_CHAMP_E("largeur", REEL, largeurZone), NK_VFX_CHAMP_E2("decalageX", REEL, decalageX),
				NK_VFX_CHAMP_E2("decalageY", REEL, decalageY)};
			const Champ kVie[] = {NK_VFX_CHAMP_E("min", REEL, vieMin), NK_VFX_CHAMP_E("max", REEL, vieMax)};
			const Champ kMouvement[] = {
				NK_VFX_CHAMP_E("vitesseMin", REEL, vitesseMin), NK_VFX_CHAMP_E("vitesseMax", REEL, vitesseMax),
				NK_VFX_CHAMP_E("direction", REEL, direction),	 NK_VFX_CHAMP_E("dispersion", REEL, dispersion),
				NK_VFX_CHAMP_E("gravite", REEL, gravite),		 NK_VFX_CHAMP_E("frein", REEL, frein),
				NK_VFX_CHAMP_E2("graviteX", REEL, graviteX)};
			const Champ kTaille[] = {NK_VFX_CHAMP_E("debut", REEL, tailleDebut), NK_VFX_CHAMP_E("fin", REEL, tailleFin)};
			const Champ kCouleur[] = {NK_VFX_CHAMP_E("debut", COULEUR, couleurDebut),
									  NK_VFX_CHAMP_E("milieu", COULEUR, couleurMilieu),
									  NK_VFX_CHAMP_E("fin", COULEUR, couleurFin)};
			const Champ kForme[] = {NK_VFX_CHAMP_E("type", FORME, forme), NK_VFX_CHAMP_E("additif", BOOLEEN, additif)};
			const Champ kTrainee[] = {
				NK_VFX_CHAMP_E("points", ENTIER, trainee.points), NK_VFX_CHAMP_E("intervalle", REEL, trainee.intervalle),
				NK_VFX_CHAMP_E("largeur", REEL, trainee.largeur), NK_VFX_CHAMP_E("opacite", REEL, trainee.opacite)};
			const Champ kLumiere[] = {
				NK_VFX_CHAMP_E("intensite", REEL, lumiere.intensite),	NK_VFX_CHAMP_E("portee", REEL, lumiere.portee),
				NK_VFX_CHAMP_E("attenuation", REEL, lumiere.attenuation), NK_VFX_CHAMP_E("cellule", REEL, lumiere.cellule),
				NK_VFX_CHAMP_E("groupes", ENTIER, lumiere.groupesMax),	NK_VFX_CHAMP_E("couleur", COULEUR, lumiere.couleur),
				NK_VFX_CHAMP_E("chaleur", REEL, lumiere.chaleur),		NK_VFX_CHAMP_E("halo", REEL, lumiere.halo)};
			const Champ kDistorsion[] = {
				NK_VFX_CHAMP_E("force", REEL, distorsion.force),	 NK_VFX_CHAMP_E("longueur", REEL, distorsion.longueur),
				NK_VFX_CHAMP_E("vitesse", REEL, distorsion.vitesse), NK_VFX_CHAMP_E("bord", REEL, distorsion.bord),
				NK_VFX_CHAMP_E("pas", REEL, distorsion.pas),		 NK_VFX_CHAMP_E("graine", ENTIER, distorsion.graine),
				NK_VFX_CHAMP_E("suit", BOOLEEN, distorsion.suitEmetteur)};
			// (vfx-7, v2) Les courbes sur la vie : le mode, puis les clés (la courbe entière au décalage de « cles »).
			const Champ kCourbeVitesse[] = {NK_VFX_CHAMP_E("mode", INTERPOLATION, courbeVitesse.mode),
											NK_VFX_CHAMP_E("cles", CLES, courbeVitesse)};
			const Champ kCourbeRotation[] = {NK_VFX_CHAMP_E("mode", INTERPOLATION, courbeRotation.mode),
											 NK_VFX_CHAMP_E("cles", CLES, courbeRotation)};
			const Champ kCourbeTaille[] = {NK_VFX_CHAMP_E("mode", INTERPOLATION, courbeTaille.mode),
										   NK_VFX_CHAMP_E("cles", CLES, courbeTaille)};
			const Champ kDegrade[] = {NK_VFX_CHAMP_E("mode", INTERPOLATION, degrade.mode),
									  NK_VFX_CHAMP_E("cles", CLES_COULEUR, degrade)};
			// (vfx-7, v2) Les images animées.
			const Champ kImages[] = {
				NK_VFX_CHAMP_E("colonnes", ENTIER, images.colonnes), NK_VFX_CHAMP_E("lignes", ENTIER, images.lignes),
				NK_VFX_CHAMP_E("nombre", ENTIER, images.nombre),	 NK_VFX_CHAMP_E("cadence", REEL, images.cadence),
				NK_VFX_CHAMP_E("hasard", BOOLEEN, images.hasard),	 NK_VFX_CHAMP_E("boucle", BOOLEEN, images.boucle)};
			// (vfx-7, v2) Les sous-émetteurs.
			const Champ kSousNaissance[] = {
				NK_VFX_CHAMP_E("cible", NOM, sousNaissance.cible), NK_VFX_CHAMP_E("nombre", ENTIER, sousNaissance.nombre),
				NK_VFX_CHAMP_E("chance", REEL, sousNaissance.chance),
				NK_VFX_CHAMP_E("heritage", REEL, sousNaissance.heritage)};
			const Champ kSousMort[] = {
				NK_VFX_CHAMP_E("cible", NOM, sousMort.cible), NK_VFX_CHAMP_E("nombre", ENTIER, sousMort.nombre),
				NK_VFX_CHAMP_E("chance", REEL, sousMort.chance), NK_VFX_CHAMP_E("heritage", REEL, sousMort.heritage)};
			// (vfx-7, v2) Le vent de l'hôte et la lumière liée (les presets d'Unkeny, sans perte).
			const Champ kVent[] = {NK_VFX_CHAMP_E("prise", REEL, vent.prise), NK_VFX_CHAMP_E("souffle", REEL, vent.souffle)};
			const Champ kEclairage[] = {
				NK_VFX_CHAMP_E("couleur", COULEUR, eclairage.couleur), NK_VFX_CHAMP_E("intensite", REEL, eclairage.intensite),
				NK_VFX_CHAMP_E("portee", REEL, eclairage.portee),
				NK_VFX_CHAMP_E("scintillement", REEL, eclairage.scintillement),
				NK_VFX_CHAMP_E("ombres", BOOLEEN, eclairage.ombres)};

			// (vfx-7) Les vérifications des modules entiers (Section::verifier).
			const NkVfxEmetteur &EmetteurDe(const uint8 *base) noexcept {
				return *reinterpret_cast<const NkVfxEmetteur *>(base);
			}
			const char *VerifierCourbeVitesse(const uint8 *base) noexcept {
				return NkVfxCourbeValide(EmetteurDe(base).courbeVitesse) ? nullptr : "courbe sans cle ou desordonnee";
			}
			const char *VerifierCourbeRotation(const uint8 *base) noexcept {
				return NkVfxCourbeValide(EmetteurDe(base).courbeRotation) ? nullptr : "courbe sans cle ou desordonnee";
			}
			const char *VerifierCourbeTaille(const uint8 *base) noexcept {
				return NkVfxCourbeValide(EmetteurDe(base).courbeTaille) ? nullptr : "courbe sans cle ou desordonnee";
			}
			const char *VerifierDegrade(const uint8 *base) noexcept {
				return NkVfxDegradeValide(EmetteurDe(base).degrade) ? nullptr : "degrade sans cle ou desordonne";
			}
			const char *VerifierImages(const uint8 *base) noexcept {
				return NkVfxImagesValide(EmetteurDe(base).images) ? nullptr
																  : "planche hors bornes (1 a 64 cases par cote)";
			}
			const char *VerifierSous(const NkVfxModuleSous &s) noexcept {
				if (s.cible[0] == '\0') {
					return "sous-emetteur sans cible";
				}
				if (s.nombre == 0u || s.nombre > NK_VFX_SOUS_NOMBRE_MAX) {
					return "sous-emetteur : nombre hors de [1, 64]";
				}
				if (!(s.chance >= 0.f && s.chance <= 1.f)) {
					return "sous-emetteur : chance hors de [0, 1]";
				}
				if (!(s.heritage >= -3.4e38f && s.heritage <= 3.4e38f)) {
					return "sous-emetteur : heritage non fini";
				}
				return nullptr;
			}
			const char *VerifierSousNaissance(const uint8 *base) noexcept {
				return VerifierSous(EmetteurDe(base).sousNaissance);
			}
			const char *VerifierSousMort(const uint8 *base) noexcept {
				return VerifierSous(EmetteurDe(base).sousMort);
			}

			bool MemeNom(const char *a, const char *b) noexcept {
				for (uint32 i = 0u; i < NK_VFX_NOM_MAX; ++i) {
					if (a[i] != b[i]) {
						return false;
					}
					if (a[i] == '\0') {
						return true;
					}
				}
				return true;
			}

			/// (vfx-7) Les liens des sous-émetteurs d'un système entier : chaque cible existe, n'est pas l'émetteur
			/// lui-même, et aucun CYCLE (une chaîne d'événements se termine toujours). Nul si tout va bien.
			const char *VerifierLiens(const NkVfxSysteme &s) noexcept {
				const uint32 n = s.nbEmetteurs < NK_VFX_EMETTEURS_MAX ? s.nbEmetteurs : NK_VFX_EMETTEURS_MAX;
				int32 vers[NK_VFX_EMETTEURS_MAX][2] = {};
				for (uint32 e = 0u; e < n; ++e) {
					const NkVfxModuleSous *liens[2] = {&s.emetteurs[e].sousNaissance, &s.emetteurs[e].sousMort};
					for (uint32 k = 0u; k < 2u; ++k) {
						vers[e][k] = -1;
						if (!liens[k]->present) {
							continue;
						}
						for (uint32 c = 0u; c < n; ++c) {
							if (MemeNom(s.emetteurs[c].nom, liens[k]->cible)) {
								vers[e][k] = static_cast<int32>(c);
								break;
							}
						}
						if (vers[e][k] < 0) {
							return "sous-emetteur : cible inconnue";
						}
						if (vers[e][k] == static_cast<int32>(e)) {
							return "sous-emetteur : il se vise lui-meme";
						}
					}
				}
				// Un cycle : en partant de chaque émetteur, une chaîne de plus de n liens repasse forcément par un
				// émetteur déjà vu. On suit toutes les chaînes jusqu'à n + 1 liens (n <= 8, deux liens chacun).
				for (uint32 e = 0u; e < n; ++e) {
					uint32 front = 1u << e; // les émetteurs atteints en exactement `pas` liens
					for (uint32 pas = 0u; pas <= n && front != 0u; ++pas) {
						uint32 suivant = 0u;
						for (uint32 a = 0u; a < n; ++a) {
							if ((front & (1u << a)) == 0u) {
								continue;
							}
							for (uint32 k = 0u; k < 2u; ++k) {
								if (vers[a][k] >= 0) {
									suivant |= 1u << static_cast<uint32>(vers[a][k]);
								}
							}
						}
						front = suivant;
					}
					if (front != 0u) {
						return "sous-emetteurs en cycle";
					}
				}
				return nullptr;
			}

#define NK_VFX_NB(t) static_cast<uint32>(sizeof(t) / sizeof(t[0]))
#define NK_VFX_DRAPEAU(module) static_cast<uint32>(__builtin_offsetof(NkVfxEmetteur, module.present))

			/// L'ordre de cette table EST l'ordre canonique du texte. « emetteur » ouvre un émetteur, « fin » le clôt
			/// (mot sans champs, traité à part). (vfx-7) Les sections de la v2 se rangent près de ce qu'elles règlent.
			const Section kSections[] = {
				{"systeme", Porteur::SYSTEME, SANS_DRAPEAU, kSysteme, NK_VFX_NB(kSysteme), 1, nullptr},
				{"emetteur", Porteur::EMETTEUR, SANS_DRAPEAU, kEmetteur, NK_VFX_NB(kEmetteur), 1, nullptr},
				{"apparition", Porteur::EMETTEUR, SANS_DRAPEAU, kApparition, NK_VFX_NB(kApparition), 1, nullptr},
				{"vie", Porteur::EMETTEUR, SANS_DRAPEAU, kVie, NK_VFX_NB(kVie), 1, nullptr},
				{"mouvement", Porteur::EMETTEUR, SANS_DRAPEAU, kMouvement, NK_VFX_NB(kMouvement), 1, nullptr},
				{"courbeVitesse", Porteur::EMETTEUR, NK_VFX_DRAPEAU(courbeVitesse), kCourbeVitesse,
				 NK_VFX_NB(kCourbeVitesse), 2, VerifierCourbeVitesse},
				{"courbeRotation", Porteur::EMETTEUR, NK_VFX_DRAPEAU(courbeRotation), kCourbeRotation,
				 NK_VFX_NB(kCourbeRotation), 2, VerifierCourbeRotation},
				{"taille", Porteur::EMETTEUR, SANS_DRAPEAU, kTaille, NK_VFX_NB(kTaille), 1, nullptr},
				{"courbeTaille", Porteur::EMETTEUR, NK_VFX_DRAPEAU(courbeTaille), kCourbeTaille, NK_VFX_NB(kCourbeTaille),
				 2, VerifierCourbeTaille},
				{"couleur", Porteur::EMETTEUR, SANS_DRAPEAU, kCouleur, NK_VFX_NB(kCouleur), 1, nullptr},
				{"degrade", Porteur::EMETTEUR, NK_VFX_DRAPEAU(degrade), kDegrade, NK_VFX_NB(kDegrade), 2, VerifierDegrade},
				{"forme", Porteur::EMETTEUR, SANS_DRAPEAU, kForme, NK_VFX_NB(kForme), 1, nullptr},
				{"images", Porteur::EMETTEUR, NK_VFX_DRAPEAU(images), kImages, NK_VFX_NB(kImages), 2, VerifierImages},
				{"vent", Porteur::EMETTEUR, NK_VFX_DRAPEAU(vent), kVent, NK_VFX_NB(kVent), 2, nullptr},
				{"trainee", Porteur::EMETTEUR, NK_VFX_DRAPEAU(trainee), kTrainee, NK_VFX_NB(kTrainee), 1, nullptr},
				{"lumiere", Porteur::EMETTEUR, NK_VFX_DRAPEAU(lumiere), kLumiere, NK_VFX_NB(kLumiere), 1, nullptr},
				{"eclairage", Porteur::EMETTEUR, NK_VFX_DRAPEAU(eclairage), kEclairage, NK_VFX_NB(kEclairage), 2, nullptr},
				{"distorsion", Porteur::EMETTEUR, NK_VFX_DRAPEAU(distorsion), kDistorsion, NK_VFX_NB(kDistorsion), 1,
				 nullptr},
				{"sousNaissance", Porteur::EMETTEUR, NK_VFX_DRAPEAU(sousNaissance), kSousNaissance,
				 NK_VFX_NB(kSousNaissance), 2, VerifierSousNaissance},
				{"sousMort", Porteur::EMETTEUR, NK_VFX_DRAPEAU(sousMort), kSousMort, NK_VFX_NB(kSousMort), 2,
				 VerifierSousMort}};
			constexpr uint32 kNbSections = NK_VFX_NB(kSections);

#undef NK_VFX_CHAMP_S
#undef NK_VFX_CHAMP_E
#undef NK_VFX_CHAMP_E2
#undef NK_VFX_DRAPEAU

			/// Les mots des énumérations, rangés par valeur.
			const char *const kEspaces[] = {"monde", "local"};
			const char *const kDimensions[] = {"2d", "2.5d", "3d"};
			const char *const kZones[] = {"point", "disque", "ligne", "boite"};
			const char *const kFormes[] = {"douce", "trait", "pleine", "ruban"};
			const char *const kInterpolations[] = {"palier", "lineaire", "lisse"}; // (vfx-7)

			/// Les mots d'une énumération et leur nombre (nul : le genre n'est pas une énumération).
			const char *const *MotsDe(Genre g, uint32 &nb) noexcept {
				switch (g) {
					case Genre::ESPACE:
						nb = 2u;
						return kEspaces;
					case Genre::DIMENSION:
						nb = 3u;
						return kDimensions;
					case Genre::ZONE:
						nb = 4u;
						return kZones;
					case Genre::FORME:
						nb = 4u;
						return kFormes;
					case Genre::INTERPOLATION:
						nb = 3u;
						return kInterpolations;
					default:
						nb = 0u;
						return nullptr;
				}
			}

			// -----------------------------------------------------------------
			// Petits outils de texte
			// -----------------------------------------------------------------

			bool Egal(const char *a, uint32 na, const char *b) noexcept {
				uint32 i = 0u;
				for (; i < na; ++i) {
					if (b[i] == '\0' || b[i] != a[i]) {
						return false;
					}
				}
				return b[i] == '\0';
			}

			bool EstChiffre(char c) noexcept {
				return c >= '0' && c <= '9';
			}

			int32 ValeurHexa(char c) noexcept {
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
			uint32 BitsDe(float32 x) noexcept {
				union {
						float32 f;
						uint32 u;
				} c;
				c.f = x;
				return c.u;
			}

			float32 DeBits(uint32 u) noexcept {
				union {
						float32 f;
						uint32 u;
				} c;
				c.u = u;
				return c.f;
			}

			/// 8 chiffres hexadécimaux exactement.
			bool LireHexa8(const char *t, uint32 n, uint32 &out) noexcept {
				if (n != 8u) {
					return false;
				}
				uint32 v = 0u;
				for (uint32 i = 0; i < 8u; ++i) {
					const int32 h = ValeurHexa(t[i]);
					if (h < 0) {
						return false;
					}
					v = (v << 4) | static_cast<uint32>(h);
				}
				out = v;
				return true;
			}

			bool LireEntier(const char *t, uint32 n, uint32 &out) noexcept {
				if (n == 0u || n > 10u) {
					return false;
				}
				uint64 v = 0u;
				for (uint32 i = 0; i < n; ++i) {
					if (!EstChiffre(t[i])) {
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
			bool LireReel(const char *t, uint32 n, float32 &out) noexcept {
				if (n == 9u && t[0] == 'b') {
					uint32 u = 0u;
					if (!LireHexa8(t + 1, 8u, u)) {
						return false;
					}
					out = DeBits(u);
					return true;
				}
				static const float64 kPuissances[23] = {1e0,  1e1,	1e2,  1e3,	1e4,  1e5,	1e6,  1e7,	1e8,  1e9,	1e10, 1e11,
														1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22};
				uint32 i = 0u;
				bool negatif = false;
				if (i < n && (t[i] == '-' || t[i] == '+')) {
					negatif = t[i] == '-';
					++i;
				}
				uint64 m = 0u;
				int32 e10 = 0;
				bool unChiffre = false;
				const uint64 kPlein = (0xFFFFFFFFFFFFFFFFull - 9u) / 10u;
				for (; i < n && EstChiffre(t[i]); ++i) {
					unChiffre = true;
					if (m <= kPlein) {
						m = m * 10u + static_cast<uint64>(t[i] - '0');
					} else if (e10 < 100000) {
						++e10; // chiffre au-delà de 19 : seul son rang compte
					}
				}
				if (i < n && t[i] == '.') {
					++i;
					for (; i < n && EstChiffre(t[i]); ++i) {
						unChiffre = true;
						if (m <= kPlein) {
							m = m * 10u + static_cast<uint64>(t[i] - '0');
							--e10;
						}
					}
				}
				if (!unChiffre) {
					return false;
				}
				if (i < n && (t[i] == 'e' || t[i] == 'E')) {
					++i;
					bool eNeg = false;
					if (i < n && (t[i] == '-' || t[i] == '+')) {
						eNeg = t[i] == '-';
						++i;
					}
					int32 e = 0;
					bool eChiffre = false;
					for (; i < n && EstChiffre(t[i]); ++i) {
						eChiffre = true;
						if (e < 100000) {
							e = e * 10 + (t[i] - '0');
						}
					}
					if (!eChiffre) {
						return false;
					}
					e10 += eNeg ? -e : e;
				}
				if (i != n) {
					return false;
				}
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
					v = e >= 0 ? v * kPuissances[e] : v / kPuissances[-e];
				}
				// Au-delà du plus grand float32 (ou infini) : refusé, jamais saturé en silence.
				if (!(v <= 3.4028234663852886e38)) {
					return false;
				}
				const float32 f = static_cast<float32>(v);
				out = negatif ? -f : f;
				return true;
			}

			// -----------------------------------------------------------------
			// L'écriture
			// -----------------------------------------------------------------

			struct Ecrivain {
					char *t = nullptr;
					uint32 cap = 0u;
					uint32 n = 0u;
					bool deborde = false;

					void Car(char c) noexcept {
						if (n + 1u >= cap) { // la place du zéro final est toujours gardée
							deborde = true;
							return;
						}
						t[n++] = c;
					}
					void Texte(const char *s) noexcept {
						while (*s != '\0') {
							Car(*s++);
						}
					}
					void Entier(uint32 v) noexcept {
						char c[10];
						uint32 k = 0u;
						do {
							c[k++] = static_cast<char>('0' + v % 10u);
							v /= 10u;
						} while (v != 0u);
						while (k > 0u) {
							Car(c[--k]);
						}
					}
					void Hexa8(uint32 v) noexcept {
						static const char kHexa[] = "0123456789ABCDEF";
						for (int32 d = 28; d >= 0; d -= 4) {
							Car(kHexa[(v >> static_cast<uint32>(d)) & 0xFu]);
						}
					}
					/// Le décimal le plus court (6 à 9 chiffres) que LireReel rend au bit ; à défaut, les bits.
					void Reel(float32 x, bool sixChiffres) noexcept {
						char d[40];
						const int32 pMax = sixChiffres ? 6 : 9;
						for (int32 p = 6; p <= pMax; ++p) {
							const int32 l = NkSnprintf(d, sizeof(d), "%.*g", p, static_cast<float64>(x));
							if (l <= 0 || l >= static_cast<int32>(sizeof(d))) {
								break;
							}
							float32 relu = 0.f;
							if (sixChiffres || (LireReel(d, static_cast<uint32>(l), relu) && BitsDe(relu) == BitsDe(x))) {
								Texte(d);
								return;
							}
						}
						Car('b');
						Hexa8(BitsDe(x));
					}
			};

			bool NomValide(const char *nom) noexcept {
				uint32 i = 0u;
				for (; i < NK_VFX_NOM_MAX && nom[i] != '\0'; ++i) {
					const uint8 c = static_cast<uint8>(nom[i]);
					if (c <= 0x20u || c == '=' || c == '#' || c == 0x7Fu) {
						return false;
					}
				}
				return i > 0u && i < NK_VFX_NOM_MAX;
			}

			bool EcrireValeur(Ecrivain &w, const Champ &c, const uint8 *base, bool sixChiffres) noexcept {
				const uint8 *p = base + c.decalage;
				switch (c.genre) {
					case Genre::REEL:
						w.Reel(*reinterpret_cast<const float32 *>(p), sixChiffres);
						return true;
					case Genre::ENTIER:
						w.Entier(*reinterpret_cast<const uint32 *>(p));
						return true;
					case Genre::BOOLEEN:
						w.Texte(*reinterpret_cast<const bool *>(p) ? "oui" : "non");
						return true;
					case Genre::COULEUR:
						w.Hexa8(*reinterpret_cast<const uint32 *>(p));
						return true;
					case Genre::NOM: {
						const char *nom = reinterpret_cast<const char *>(p);
						if (!NomValide(nom)) {
							return false;
						}
						w.Texte(nom);
						return true;
					}
					case Genre::ESPACE:
					case Genre::DIMENSION:
					case Genre::ZONE:
					case Genre::FORME:
					case Genre::INTERPOLATION: {
						const uint8 v = *p;
						uint32 nb = 0u;
						const char *const *mots = MotsDe(c.genre, nb);
						if (v >= nb) {
							return false;
						}
						w.Texte(mots[v]);
						return true;
					}
					case Genre::CLES: {
						// (vfx-7) « t:v,t:v » ; une courbe invalide ne s'écrit pas.
						const NkVfxCourbe &k = *reinterpret_cast<const NkVfxCourbe *>(p);
						if (!NkVfxCourbeValide(k)) {
							return false;
						}
						for (uint32 i = 0; i < k.nb; ++i) {
							if (i > 0u) {
								w.Car(',');
							}
							w.Reel(k.cles[i].t, sixChiffres);
							w.Car(':');
							w.Reel(k.cles[i].v, sixChiffres);
						}
						return true;
					}
					case Genre::CLES_COULEUR: {
						const NkVfxDegrade &d = *reinterpret_cast<const NkVfxDegrade *>(p);
						if (!NkVfxDegradeValide(d)) {
							return false;
						}
						for (uint32 i = 0; i < d.nb; ++i) {
							if (i > 0u) {
								w.Car(',');
							}
							w.Reel(d.cles[i].t, sixChiffres);
							w.Car(':');
							w.Hexa8(d.cles[i].couleur);
						}
						return true;
					}
				}
				return false;
			}

			bool EcrireSection(Ecrivain &w, const Section &s, const uint8 *base, bool sixChiffres) noexcept {
				w.Texte(s.mot);
				for (uint32 i = 0; i < s.nb; ++i) {
					w.Car(' ');
					w.Texte(s.champs[i].cle);
					w.Car('=');
					if (!EcrireValeur(w, s.champs[i], base, sixChiffres)) {
						return false;
					}
				}
				w.Car('\n');
				return true;
			}

			// -----------------------------------------------------------------
			// La lecture
			// -----------------------------------------------------------------

			bool LireValeur(const Champ &c, uint8 *base, const char *v, uint32 nv) noexcept {
				uint8 *p = base + c.decalage;
				switch (c.genre) {
					case Genre::REEL:
						return LireReel(v, nv, *reinterpret_cast<float32 *>(p));
					case Genre::ENTIER:
						return LireEntier(v, nv, *reinterpret_cast<uint32 *>(p));
					case Genre::BOOLEEN:
						if (Egal(v, nv, "oui") || Egal(v, nv, "non")) {
							*reinterpret_cast<bool *>(p) = v[0] == 'o';
							return true;
						}
						return false;
					case Genre::COULEUR:
						return LireHexa8(v, nv, *reinterpret_cast<uint32 *>(p));
					case Genre::NOM: {
						if (nv == 0u || nv >= NK_VFX_NOM_MAX) {
							return false;
						}
						char *nom = reinterpret_cast<char *>(p);
						for (uint32 i = 0; i < nv; ++i) {
							nom[i] = v[i];
						}
						for (uint32 i = nv; i < NK_VFX_NOM_MAX; ++i) {
							nom[i] = '\0';
						}
						return NomValide(nom);
					}
					case Genre::ESPACE:
					case Genre::DIMENSION:
					case Genre::ZONE:
					case Genre::FORME:
					case Genre::INTERPOLATION: {
						uint32 nb = 0u;
						const char *const *mots = MotsDe(c.genre, nb);
						for (uint32 k = 0; k < nb; ++k) {
							if (Egal(v, nv, mots[k])) {
								*p = static_cast<uint8>(k);
								return true;
							}
						}
						return false;
					}
					case Genre::CLES:
					case Genre::CLES_COULEUR: {
						// (vfx-7) Une liste « t:v » séparée par des virgules, 1 à NK_VFX_CLES_MAX éléments, instants
						// strictement croissants dans [0, 1] (vérifiés par NkVfxCourbeValide, NkVfxDegradeValide).
						const bool couleur = c.genre == Genre::CLES_COULEUR;
						NkVfxCourbe *courbe = couleur ? nullptr : reinterpret_cast<NkVfxCourbe *>(p);
						NkVfxDegrade *degrade = couleur ? reinterpret_cast<NkVfxDegrade *>(p) : nullptr;
						uint32 nb = 0u;
						uint32 i = 0u;
						while (i < nv) {
							uint32 fin = i;
							while (fin < nv && v[fin] != ',') {
								++fin;
							}
							uint32 deux = i;
							while (deux < fin && v[deux] != ':') {
								++deux;
							}
							if (deux == i || deux >= fin || nb >= NK_VFX_CLES_MAX) {
								return false; // « t:v » attendu, ou trop de clés
							}
							float32 t = 0.f;
							if (!LireReel(v + i, deux - i, t)) {
								return false;
							}
							const char *val = v + deux + 1u;
							const uint32 nval = fin - deux - 1u;
							if (couleur) {
								degrade->cles[nb].t = t;
								if (!LireHexa8(val, nval, degrade->cles[nb].couleur)) {
									return false;
								}
							} else {
								courbe->cles[nb].t = t;
								if (!LireReel(val, nval, courbe->cles[nb].v)) {
									return false;
								}
							}
							++nb;
							if (fin < nv && fin + 1u == nv) {
								return false; // virgule finale
							}
							i = fin + 1u;
						}
						if (couleur) {
							degrade->nb = nb;
							for (uint32 k = nb; k < NK_VFX_CLES_MAX; ++k) {
								degrade->cles[k] = NkVfxCleCouleur();
							}
							return NkVfxDegradeValide(*degrade);
						}
						courbe->nb = nb;
						for (uint32 k = nb; k < NK_VFX_CLES_MAX; ++k) {
							courbe->cles[k] = NkVfxCle();
						}
						return NkVfxCourbeValide(*courbe);
					}
				}
				return false;
			}

			/// Les mots d'une ligne (séparés par espaces ou tabulations), le commentaire et le retour chariot ôtés.
			constexpr uint32 MOTS_MAX = 24u;
			struct Ligne {
					const char *mot[MOTS_MAX];
					uint32 taille[MOTS_MAX];
					uint32 nb = 0u;
					bool tropLongue = false;
			};

			void Decouper(const char *t, uint32 n, Ligne &l) noexcept {
				l.nb = 0u;
				l.tropLongue = false;
				uint32 i = 0u;
				while (i < n) {
					while (i < n && (t[i] == ' ' || t[i] == '\t' || t[i] == '\r')) {
						++i;
					}
					if (i >= n || t[i] == '#') {
						return;
					}
					const uint32 debut = i;
					while (i < n && t[i] != ' ' && t[i] != '\t' && t[i] != '\r' && t[i] != '#') {
						++i;
					}
					if (l.nb >= MOTS_MAX) {
						l.tropLongue = true;
						return;
					}
					l.mot[l.nb] = t + debut;
					l.taille[l.nb] = i - debut;
					++l.nb;
				}
			}

		} // namespace

		uint32 NkVfxEcrireTexte(const NkVfxSysteme &s, char *tampon, uint32 capacite) noexcept {
			if (tampon == nullptr || capacite == 0u) {
				return 0u;
			}
			tampon[0] = '\0';
			if (s.nbEmetteurs > NK_VFX_EMETTEURS_MAX) {
				return 0u;
			}
			if (VerifierLiens(s) != nullptr) {
				return 0u; // (vfx-7) une cible inconnue, soi-même ou un cycle ne s'écrivent pas
			}
			const bool six = MutationDemandee("vfx-format-six-chiffres");
			Ecrivain w;
			w.t = tampon;
			w.cap = capacite;
			w.Texte("nkvfx "); // (vfx-7) la version écrite : NK_VFX_FORMAT_VERSION (2)
			w.Entier(NK_VFX_FORMAT_VERSION);
			w.Car('\n');
			bool ok = EcrireSection(w, kSections[0], reinterpret_cast<const uint8 *>(&s), six);
			for (uint32 e = 0; ok && e < s.nbEmetteurs; ++e) {
				const uint8 *base = reinterpret_cast<const uint8 *>(&s.emetteurs[e]);
				for (uint32 k = 1u; ok && k < kNbSections; ++k) {
					if (kSections[k].drapeau != SANS_DRAPEAU && !*reinterpret_cast<const bool *>(base + kSections[k].drapeau)) {
						continue; // module absent : pas de ligne
					}
					if (kSections[k].verifier != nullptr && kSections[k].verifier(base) != nullptr) {
						ok = false; // (vfx-7) un module incohérent ne s'écrit pas
						break;
					}
					ok = EcrireSection(w, kSections[k], base, six);
				}
				w.Texte("fin\n");
			}
			if (!ok || w.deborde) {
				tampon[0] = '\0';
				return 0u;
			}
			tampon[w.n] = '\0';
			return w.n;
		}

		bool NkVfxLireTexte(const char *texte, uint32 taille, NkVfxSysteme &sortie, NkVfxErreurFormat *erreur) noexcept {
			const bool laxiste = MutationDemandee("vfx-format-laxiste");
			const bool versionIgnoree = MutationDemandee("vfx-format-version-ignoree"); // (vfx-7) contre-épreuve de F7
			sortie = NkVfxSysteme();
			uint32 numero = 0u;
			const char *raison = nullptr;
			bool entete = false;
			uint32 version = 0u; // (vfx-7) celle de l'en-tête : 1 ou 2
			NkVfxEmetteur *courant = nullptr;
			uint32 i = 0u;
			if (texte == nullptr) {
				taille = 0u;
			}
			Ligne l;
			while (raison == nullptr && i < taille) {
				uint32 fin = i;
				while (fin < taille && texte[fin] != '\n') {
					++fin;
				}
				++numero;
				Decouper(texte + i, fin - i, l);
				i = fin + 1u;
				if (l.tropLongue) {
					raison = "ligne trop longue";
					break;
				}
				if (l.nb == 0u) {
					continue;
				}
				if (!entete) {
					if (!Egal(l.mot[0], l.taille[0], "nkvfx")) {
						raison = "en-tete « nkvfx 2 » attendu";
					} else if (l.nb != 2u || !(Egal(l.mot[1], l.taille[1], "1") || Egal(l.mot[1], l.taille[1], "2"))) {
						raison = "version non prise en charge (1 ou 2)";
					} else {
						version = l.mot[1][0] == '1' ? 1u : 2u;
					}
					entete = true;
					continue;
				}
				if (Egal(l.mot[0], l.taille[0], "fin")) {
					if (courant == nullptr || l.nb != 1u) {
						raison = "« fin » hors d'un emetteur";
					}
					courant = nullptr;
					continue;
				}
				const Section *sec = nullptr;
				for (uint32 k = 0; k < kNbSections; ++k) {
					if (Egal(l.mot[0], l.taille[0], kSections[k].mot)) {
						sec = &kSections[k];
						break;
					}
				}
				if (sec == nullptr) {
					raison = "mot de section inconnu";
					break;
				}
				if (sec->depuis > version && !versionIgnoree) {
					raison = "section d'une version posterieure a celle de l'en-tete";
					break;
				}
				uint8 *base = nullptr;
				if (sec->porteur == Porteur::SYSTEME) {
					base = reinterpret_cast<uint8 *>(&sortie);
				} else if (sec == &kSections[1]) { // « emetteur » : en ouvre un neuf
					if (courant != nullptr) {
						raison = "emetteur non clos (« fin » attendu)";
						break;
					}
					if (sortie.nbEmetteurs >= NK_VFX_EMETTEURS_MAX) {
						raison = "trop d'emetteurs";
						break;
					}
					courant = &sortie.emetteurs[sortie.nbEmetteurs++];
					base = reinterpret_cast<uint8 *>(courant);
				} else {
					if (courant == nullptr) {
						raison = "module hors d'un emetteur";
						break;
					}
					base = reinterpret_cast<uint8 *>(courant);
				}
				if (sec->drapeau != SANS_DRAPEAU) {
					*reinterpret_cast<bool *>(base + sec->drapeau) = true;
				}
				for (uint32 m = 1u; raison == nullptr && m < l.nb; ++m) {
					const char *mot = l.mot[m];
					const uint32 n = l.taille[m];
					uint32 egal = 0u;
					while (egal < n && mot[egal] != '=') {
						++egal;
					}
					if (egal == 0u || egal >= n) {
						raison = "paire cle=valeur attendue";
						break;
					}
					const Champ *ch = nullptr;
					for (uint32 c = 0; c < sec->nb; ++c) {
						if (Egal(mot, egal, sec->champs[c].cle)) {
							ch = &sec->champs[c];
							break;
						}
					}
					if (ch == nullptr) {
						if (laxiste) {
							continue; // CONTRE-ÉPREUVE seulement : la faute de frappe passerait en silence
						}
						raison = "cle inconnue";
						break;
					}
					if (ch->depuis > version && !versionIgnoree) {
						raison = "cle d'une version posterieure a celle de l'en-tete";
						break;
					}
					if (!LireValeur(*ch, base, mot + egal + 1u, n - egal - 1u)) {
						raison = "valeur mal formee";
						break;
					}
				}
				if (raison == nullptr && sec == &kSections[1] && courant != nullptr && courant->nom[0] == '\0') {
					raison = "emetteur sans nom";
				}
				// (vfx-7) Le module entier doit être cohérent (une courbe sans clé, une planche hors bornes ne se lisent
				// pas : elles ne s'écriraient pas non plus).
				if (raison == nullptr && sec->verifier != nullptr) {
					raison = sec->verifier(base);
				}
			}
			if (raison == nullptr && !entete) {
				raison = "texte vide (en-tete « nkvfx 2 » attendu)";
			}
			if (raison == nullptr && courant != nullptr) {
				raison = "emetteur non clos (« fin » attendu)";
				++numero; // l'erreur est à la fin du texte
			}
			if (raison == nullptr) {
				raison = VerifierLiens(sortie); // (vfx-7) les cibles se jugent sur le système entier
			}
			if (raison != nullptr) {
				sortie = NkVfxSysteme();
				if (erreur != nullptr) {
					erreur->ligne = numero;
					erreur->raison = raison;
				}
				return false;
			}
			if (erreur != nullptr) {
				erreur->ligne = 0u;
				erreur->raison = nullptr;
			}
			return true;
		}

	} // namespace vfx
} // namespace nkentseu
