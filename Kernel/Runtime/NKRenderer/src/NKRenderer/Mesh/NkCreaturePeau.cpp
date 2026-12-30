// -----------------------------------------------------------------------------
// FICHIER: Kernel\Runtime\NKRenderer\src\NKRenderer\Mesh\NkCreaturePeau.cpp
// DESCRIPTION: Implementation de la peau G1 (voir NkCreaturePeau.h).
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// DATE: 2026-09-29
// VERSION: 0.1.0
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------

// ============================================================
// INCLUDES
// ============================================================

// Header correspondant (TOUJOURS EN PREMIER)
#include "NKRenderer/Mesh/NkCreaturePeau.h"

// Les variables d'environnement maison (la mutation NK_G2A_MUTE, G2a)
#include "NKPlatform/NkEnv.h"
// (lot 6) la racine carree en double du raccord fondu
#include "NKMath/NkFunctions.h"

// Standard library
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>

// ============================================================
// ANONYMOUS NAMESPACE (helpers internes)
// ============================================================

namespace nkentseu {
	namespace renderer {
		namespace {

			void Dire(char *out, uint32 cap, const char *fmt, ...) {
				if (!out || cap == 0u) {
					return;
				}
				va_list args;
				va_start(args, fmt);
				std::vsnprintf(out, cap, fmt, args);
				va_end(args);
			}

			bool Equal(const char *a, const char *b) {
				return a && b && std::strcmp(a, b) == 0;
			}

			// MUTATIONS VIVANTES de G2a (23/12) : le banc NKCreatureHarness doit rougir
			// sous CHACUNE (la contre-epreuve, dans le meme binaire) :
			//   NK_G2A_MUTE=1  le premier pont de la premiere jonction n'est pas pose ;
			//   NK_G2A_MUTE=2  le bord d'une face n'est ni remis dans le sens de
			//                  l'anneau ni decale (pont vrille) ;
			//   NK_G2A_MUTE=3  le capuchon reprend le sens du 29/09 (a l'envers du tube) ;
			//   NK_G2A_MUTE=4  l'anneau ponte a un cube se dit boucle de pli (poles du
			//                  cube a 1 arete d'un pli) ;
			//   NK_G2A_MUTE=5  (lot 3) le cube d'une jonction mediane n'est pas tourne de
			//                  45 degres (ponts chiraux, symetrie des liaisons rouge) ;
			//   NK_G2A_MUTE=6  (lot 3) les jonctions restent brutes : ni le bord des faces
			//                  d'enfant tourne vers l'enfant, ni le lissage (facettes).
			//   NK_G2A_MUTE=7  (lot 4) le premier anneau d'un enfant sort a un demi-pas
			//                  (l'ancien ecart : virage de l'aisselle en moins d'un pas).
			//   NK_G2A_MUTE=8  (lot 4) le pont garde une seule bande (pas d'anneau
			//                  intermediaire : 3 sommets pour tourner de 90 degres).
			//   NK_G2A_MUTE=9  (lot 8) l'ANCIEN cube (celui du lot 7) quels que soient les
			//                  leviers de mesure du lot 8 : la reference du banc.
			// (lot 5) LE LEVIER DES 75 % (essai, ETEINT par defaut) : NK_G2A_SORTIE_75=1. Un
			// MEMBRE (branche a plus de 45 deg de l'axe du parent) peut sortir de sa jonction
			// jusqu'a 75 % de son os (au lieu de 60 %), son premier anneau a 1,5 pas (au lieu
			// d'un). MESURE (17:14), criteres non tenus, le defaut ne change pas : pli
			// quadrupede 54,0 (52,1 sans levier), lezard 42,6 (49,6), muscle 82,3 (77,4),
			// oreilles 71,7 (63,9) ; a 2 pas et plus, l'epaule ou la hanche (0,34) est
			// refusee (arcs des joints, ou 75 %). Sur TOUS les enfants a 1,5 pas : la survie
			// R32 du ventre rougit (0,021).
			bool OutputLever75() {
				const char *e = env::GetEnvVar("NK_G2A_SORTIE_75");
				return e && e[0] == '1';
			}

			// (lot 12, 24/12) LE CUBE PAR SON NOM : NK_G2A_CUBE=1 rend la jonction en cube du lot 7
			// (le defaut jusqu'au lot 11), quels que soient NK_G2A_RACCORD et NK_G2A_RACCORD_VOLUME.
			bool JonctionCube() {
				const char *e = env::GetEnvVar("NK_G2A_CUBE");
				return e && e[0] == '1';
			}

			// Le facteur du raccord par defaut (lot 12) : le raccord compense f = 1,5 est devenu
			// le defaut quand le banc complet est passe a 0 rouge sur 275, gardes vertes, planches
			// regardees (accord du coordinateur a quatre conditions, 24/12).
			constexpr float32 kDefaultBlend = 1.5f;

			uint32 MutationG2a();

			// (lot 6) LE RACCORD FONDU : NK_G2A_RACCORD=<f>, le rayon de raccord k = f x le rayon
			// du plus fin des enfants de la jonction. 0 : rien ne bouge (le cube du lot 7 au bit
			// pres). Lu en decimal simple.
			// (lot 12) ABSENT : le defaut kDefaultBlend (1,5), sauf NK_G2A_MUTE=9 (l'ancien cube)
			// et NK_G2A_CUBE=1. Avant le lot 12, absent valait 0 :
			//   if (!e) { return 0.f; }
			float32 BlendFactor() {
				if (JonctionCube()) {
					return 0.f;
				}
				const char *e = env::GetEnvVar("NK_G2A_RACCORD");
				if (!e) {
					return MutationG2a() == 9u ? 0.f : kDefaultBlend;
				}
				float32 v = 0.f;
				float32 scale = 0.f;
				for (const char *c = e; *c; ++c) {
					if (*c == '.' || *c == ',') {
						scale = 1.f;
						continue;
					}
					if (*c < '0' || *c > '9') {
						break;
					}
					if (scale > 0.f) {
						scale *= 0.1f;
						v += scale * (float32)(*c - '0');
					} else {
						v = v * 10.f + (float32)(*c - '0');
					}
				}
				return v;
			}

			uint32 MutationG2a() {
				const char *e = env::GetEnvVar("NK_G2A_MUTE");
				if (!e || e[0] < '1' || e[0] > '9') {
					return 0u;
				}
				return (uint32)(e[0] - '0');
			}

			NkVec3f V3(float32 x, float32 y, float32 z) {
				NkVec3f v;
				v.x = x;
				v.y = y;
				v.z = z;
				return v;
			}

			NkVec3f Plus(const NkVec3f &a, const NkVec3f &b) {
				return V3(a.x + b.x, a.y + b.y, a.z + b.z);
			}

			NkVec3f Moins(const NkVec3f &a, const NkVec3f &b) {
				return V3(a.x - b.x, a.y - b.y, a.z - b.z);
			}

			NkVec3f Times(const NkVec3f &a, float32 k) {
				return V3(a.x * k, a.y * k, a.z * k);
			}

			float32 Scal(const NkVec3f &a, const NkVec3f &b) {
				return a.x * b.x + a.y * b.y + a.z * b.z;
			}

			NkVec3f Vect(const NkVec3f &a, const NkVec3f &b) {
				return V3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
			}

			float32 Norme(const NkVec3f &a) {
				return std::sqrt(Scal(a, a));
			}

			NkVec3f Unitaire(const NkVec3f &a) {
				const float32 n = Norme(a);
				if (n < 1e-12f) {
					return V3(0.f, 0.f, 0.f);
				}
				return Times(a, 1.f / n);
			}

			// (lot 6) Le raccord fondu, calcule en DOUBLE : en float32, le gradient par
			// differences centrees portait un bruit de 1e-4 qui, sur un pas de Newton de
			// 0,02, cassait la symetrie G/D (1,4e-5 a 6e-5 mesures, cible 1e-6).
			struct D3 {
					float64 x = 0.0;
					float64 y = 0.0;
					float64 z = 0.0;
			};

			D3 Dd(float64 x, float64 y, float64 z) {
				D3 v;
				v.x = x;
				v.y = y;
				v.z = z;
				return v;
			}

			D3 Dd(const NkVec3f &a) {
				return Dd((float64)a.x, (float64)a.y, (float64)a.z);
			}

			D3 DPlus(const D3 &a, const D3 &b) {
				return Dd(a.x + b.x, a.y + b.y, a.z + b.z);
			}

			D3 DMoins(const D3 &a, const D3 &b) {
				return Dd(a.x - b.x, a.y - b.y, a.z - b.z);
			}

			D3 DTimes(const D3 &a, float64 k) {
				return Dd(a.x * k, a.y * k, a.z * k);
			}

			float64 DScal(const D3 &a, const D3 &b) {
				return a.x * b.x + a.y * b.y + a.z * b.z;
			}

			float64 DNorme(const D3 &a) {
				return math::NkSqrt(DScal(a, a));
			}

			// La distance signee (approchee) au TUBE d'un os : section elliptique de
			// NkR32Section au point le plus proche de l'axe, bouts arrondis ; le rayon dans
			// la direction (u, v) est celui de l'ellipse.
			float64 DistanceTubeRaccord(const NkR32Document &doc, const NkVector<NkR32Frame> &reps, uint32 b,
										const D3 &p) {
				const NkR32Frame &r = reps[b];
				const D3 axe = Dd(Unitaire(r.axe));
				const D3 root = Dd(r.root);
				const float64 L = (float64)r.length;
				float64 t = DScal(DMoins(p, root), axe);
				t = t < 0.0 ? 0.0 : (t > L ? L : t);
				const D3 q = DMoins(p, DPlus(root, DTimes(axe, t)));
				float32 A = 0.f;
				float32 B = 0.f;
				NkR32Section(doc.os[b], L > 0.0 ? (float32)(t / L) : 0.f, A, B);
				const float64 a = A > 1e-6f ? (float64)A : 1e-6;
				const float64 bb = B > 1e-6f ? (float64)B : 1e-6;
				const float64 u = DScal(q, Dd(r.e1));
				const float64 v = DScal(q, Dd(r.e2));
				const float64 rho = math::NkSqrt(u * u + v * v);
				float64 rEff = a < bb ? a : bb;
				if (rho > 1e-12) {
					const float64 cu = u / (rho * a);
					const float64 cv = v / (rho * bb);
					rEff = 1.0 / math::NkSqrt(cu * cu + cv * cv);
				}
				return DNorme(q) - rEff;
			}

			/** @brief Une jonction pour le raccord : l'os porteur, ses enfants, la boule du cube. */
			struct SeamJunction {
					uint32 os[8] = {0u};
					uint32 n = 0u;
					D3 centre;
					float64 R = 0.0;
					float64 k = 0.0;
			};

			/**
			 * @brief Le champ de la jonction : union LISSE (smin polynomial, rayon k) de la
			 *        boule du cube et des tubes de l'os porteur et de ses enfants. Les
			 *        distances sont TRIEES avant le pli (l'union lisse n'est pas
			 *        associative : la symetrie G/D en depend, voir NkCreatureVolumes).
			 *        `melange` rend le facteur h des deux plus petites distances (1 au
			 *        creux, 0 la ou l'union lisse egale l'union dure).
			 */
			float64 BlendField(const NkR32Document &doc, const NkVector<NkR32Frame> &reps, const SeamJunction &j,
							   const D3 &p, float64 *blend) {
				float64 d[9];
				uint32 n = 0u;
				// ESSAYE ET RETIRE (lot 7, 23/12) : sans la boule (les tubes seuls, union ronde) ; pli
				// quadrupede / lezard / muscle / oreilles et volume du quadrupede : f = 1 ->
				// 46,2 / 33,6 / 68,5 / 61,9, x 1,043 ; f = 2 -> 38,0 / 42,6 / 41,4 / 44,6, x 1,197.
				d[n++] = DNorme(DMoins(p, j.centre)) - j.R;
				for (uint32 i = 0u; i < j.n; ++i) {
					d[n++] = DistanceTubeRaccord(doc, reps, j.os[i], p);
				}
				for (uint32 i = 1u; i < n; ++i) {
					const float64 x = d[i];
					uint32 m = i;
					while (m > 0u && d[m - 1u] > x) {
						d[m] = d[m - 1u];
						--m;
					}
					d[m] = x;
				}
				// (lot 7, 23/12) LE VOLUME (critere `raccord-volume`, cible x 0,98 a 1,02) :
				// a f = 2, x 1,354 (quadrupede), x 1,215 (lezard), x 1,257 (muscle), x 1,368
				// (oreilles) ; a f = 0,1 deja x 1,077 : le cube projete sur la boule de 1,25 h
				// regonfle ce que le lissage de Taubin avait resserre, puis le conge ajoute.
				// ESSAYE ET RETIRE : l'UNION RONDE (conge de rayon k dans les creux seulement,
				// min(a, b) des qu'une distance depasse k) a la place de l'union lisse :
				// volume x 1,161 a f = 1, x 1,402 a f = 2 (le conge de rayon k entre la boule
				// et un tube fin ajoute plus encore) ; plis f = 2 : 33,1 / 27,2 / 40,7 / 46,7,
				// tubes du muscle 58,2. Le code : melange h = (k - max(d0+, d1+)) / k et
				//   u0 = max(k - acc, 0) ; u1 = max(k - d[i], 0) ;
				//   acc = max(min(acc, d[i]), k) - racine(u0 * u0 + u1 * u1).
				if (blend) {
					const float64 h = j.k > 0.0 ? (j.k - (d[1] - d[0])) / j.k : 0.0;
					*blend = h > 0.0 ? h : 0.0;
				}
				float64 acc = d[0];
				for (uint32 i = 1u; i < n; ++i) {
					const float64 deviation = acc > d[i] ? acc - d[i] : d[i] - acc;
					const float64 h = j.k > deviation ? (j.k - deviation) / j.k : 0.0;
					acc = (acc < d[i] ? acc : d[i]) - h * h * j.k * 0.25;
				}
				return acc;
			}

			// Un anneau de la chaine : l'os qui le porte, son s, et sa nature.
			struct NkCreatureRing {
					uint32 os = 0u;
					float32 s = 0.f;
					/** Anneau du joint (au milieu de l'arc de conge) : l'os est le PARENT, s = 1. */
					bool isJoint = false;
					/** Boucle d'articulation : les deux bouts de l'arc et son milieu. */
					bool isLoop = false;
					/** Anneau pose sur l'arc de conge du joint dont `arc` est l'os ENFANT (-1 : tube droit). */
					int32 arc = -1;
					/** Position le long de l'arc : 0 au debut (cote parent), 0,5 au joint, 1 a la fin. */
					float32 u = 0.f;
					uint32 premier = 0u; // indice du sommet j = 0
			};

			// L'ARC DE CONGE d'un joint (04 §5.1, la reponse du tuyau cintre). La ligne
			// centrale quitte l'os parent a une distance t avant le joint J, tourne sur
			// un arc de cercle de rayon R tangent aux deux os, et rejoint l'enfant a t
			// apres J : t = R tan(theta/2). Les anneaux de l'arc sont PERPENDICULAIRES a
			// la ligne centrale -- le trapeze entre une boucle droite et l'anneau
			// bissecteur (rapport de cotes 4,05 sur la cheville de la patte de
			// validation) n'existe plus.
			struct NkCreatureFillet {
					bool existe = false;
					/** Joint deja droit (theta ~ 0) : le troncon est un segment. */
					bool right = true;
					uint32 p = 0u;
					uint32 c = 0u;
					float32 theta = 0.f;
					float32 R = 0.f;
					float32 t = 0.f;
					/** Le R minimal accepte si l'os est trop court pour 2 r_max (voir plus bas). */
					float32 tMin = 0.f;
					float32 sStart = 1.f; // sur le parent
					float32 sEnd = 0.f;	  // sur l'enfant
					uint32 nHalf = 1u;	  // segments par demi-arc
					NkVec3f aP{};
					NkVec3f aC{};
					NkVec3f nP{};
					NkVec3f axe{};
					NkVec3f S{};
					NkVec3f E{};
					NkVec3f O{};
			};

			// Le pas le long d'un os : celui de la densite si elle est donnee, sinon le
			// pas AUTOUR de l'os au milieu (perimetre approche / M) -- des quads carres.
			float32 PasDe(const NkR32Document &doc, const NkR32Bone &o) {
				if (doc.densite > 0.f) {
					return 1.f / doc.densite;
				}
				float32 a = 0.f;
				float32 b = 0.f;
				NkR32Section(o, 0.5f, a, b);
				const float32 perimetre = 3.14159265f * (a + b);
				return perimetre / (float32)doc.anneaux;
			}

			void PushVertex(NkVector<NkVertex3D> &sommets, NkVector<NkR32VertexAddress> &adresses, const NkVec3f &p,
							const NkVec3f &n, const NkVec3f &t, float32 u, float32 v,
							const NkR32VertexAddress &address) {
				NkVertex3D x{};
				x.pos = p;
				x.normal = n;
				x.tangent = t;
				x.uv = NkVec2f{u, v};
				x.uv2 = NkVec2f{u, v};
				x.color = 0xFFFFFFFFu;
				sommets.PushBack(x);
				adresses.PushBack(address);
			}

			// (lot 3) Poids du champ de rotation des jonctions G2a, en fonction du
			// cosinus entre la direction et la normale d'une face : 1 sur toute la face
			// (arc <= 54.74 deg, le coin du cube), puis lineaire en arc jusqu'a 0 a 120 deg.
			// (lot 8, voie b) La forme du champ : la fin de la decroissance (a1, 120 deg
			// jusqu'au lot 7) et son profil (lineaire jusqu'au lot 7, ou lisse : sans
			// cassure de pente a 54,74 deg ni a a1). Leviers de mesure : NK_G2A_ARC1=<deg>,
			// NK_G2A_ARC_LISSE=1. MESURE (lot 8, 23/12), plis garrot quadrupede / lezard /
			// muscle / nuque, cibles 35,3 / 27,6 / 52,6 / 35,3 ; lot 7 : 52,1 / 49,6 / 77,4 /
			// 63,9. Arc 150 : 45,7 / 49,6 / 74,3 / 63,2 ; 165 : 42,1 / 49,6 / 73,6 / 63,0 ;
			// 180 : 39,5 / 49,6 / 73,5 / 62,9 (volume x 0,998 a 1,010 ; hanches 39,9 et 48,2
			// au lieu de 38,8 et 43,9) ; lisse : 51,9 / 49,7 / 77,3 / 65,3 ; 180 lisse : 41,0 /
			// 49,5 / 73,9 / 62,0. La meilleure des deux voies, mais AUCUNE cible tenue : le
			// defaut reste celui du lot 7 (120 deg, lineaire).
			struct ArcG2a {
					float32 a1;
					bool lisse;
			};

			float32 DecimalEnv(const char *name, float32 byDefault) {
				const char *e = env::GetEnvVar(name);
				if (!e || e[0] < '0' || e[0] > '9') {
					return byDefault;
				}
				float32 v = 0.f;
				for (const char *c = e; *c >= '0' && *c <= '9'; ++c) {
					v = v * 10.f + (float32)(*c - '0');
				}
				return v;
			}

			ArcG2a ReadArcG2a(uint32 mute) {
				ArcG2a a;
				a.a1 = 2.0943951f; // 120 deg
				a.lisse = false;
				if (mute == 9u) {
					return a;
				}
				a.a1 = DecimalEnv("NK_G2A_ARC1", 120.f) * 0.017453293f;
				const char *l = env::GetEnvVar("NK_G2A_ARC_LISSE");
				a.lisse = l && l[0] == '1';
				return a;
			}

			// (lot 8, voie a) Le nombre de bandes du pont entre l'anneau 0 d'un enfant et
			// le bord de sa face : 2 au lot 4 (NK_G2A_MUTE=8 : 1). Levier de mesure :
			// NK_G2A_BANDES=<1..9>. MESURE (lot 8, 23/12), memes plis que l'arc : K = 3 :
			// 58,5 / 39,8 / 72,5 / 85,8 (volume x 0,997 a 0,999, +1 rouge regularite) ; K = 4 :
			// 61,9 / 42,0 / 61,5 / 97,6 (+11 rouges regularite) ; K = 6 : auto-intersections.
			// K = 3 avec l'arc 180 : 46,2 / 41,8 / 66,1 / 87,2. Aucune cible tenue : 2 bandes.
			uint32 BridgeBandsG2a(uint32 mute) {
				if (mute == 8u) {
					return 1u;
				}
				if (mute == 9u) {
					return 2u;
				}
				const char *e = env::GetEnvVar("NK_G2A_BANDES");
				if (e && e[0] >= '1' && e[0] <= '9') {
					return (uint32)(e[0] - '0');
				}
				return 2u;
			}

			// (lot 9, cause 2) LE PONT DE HERMITE : les anneaux intermediaires du pont sur une
			// Bezier CUBIQUE dont la tangente en A est celle du tube et la tangente en B celle
			// de la sphere du cube (et non plus une quadratique qui arrive en B en radial).
			// Levier de mesure NK_G2A_PONT_HERMITE=1 (NK_G2A_MUTE=9 l'eteint). MESURE (lot 9) :
			// anneau 0 du lezard 49,6 -> 58,0 (K = 2) et 48,2 (K = 3, volume x 1,03, 3 rouges
			// regularite) : le pont n'est pas la cause, le levier reste ETEINT.
			bool PontHermite(uint32 mute) {
				if (mute == 9u) {
					return false;
				}
				const char *e = env::GetEnvVar("NK_G2A_PONT_HERMITE");
				return e && e[0] == '1';
			}

			// (lot 10) LA GREFFE : un petit enfant pousse depuis les faces du parent au lieu
			// d'avoir sa face de cube. NK_G2A_GREFFE=1 : les LAMES (oreille) ; =2 : les lames et
			// les membres. NK_G2A_MUTE=9 : l'ancienne jonction en cube.
			// MESURE (lot 10, cibles : nuque 35,3, garrot 35,3, lezard 27,6 ; defaut 63,9 / 52,1 /
			// 49,6, 4 rouges sur 275) : greffe 1, rectangle 4 x 2 : nuque 91,8, 5 rouges (poles
			// pres des plis), planche : des faces en lame sur le crane, un pli net au pied de
			// l'oreille ; carre 3 x 3 : 82,6 mais 9 rouges (les deux pieces se recouvrent) ; 5 x 1 :
			// 157,2, 6 rouges ; 1 bande : le pli passe dans les tubes (122,3) ; 5 bandes : 101,6.
			// Greffe 2 (membres) : 24 rouges, lezard 126,2, volume x 0,95. Aucune cible atteinte :
			// le levier reste ETEINT, le defaut reste le cube du lot 7.
			uint32 NiveauGreffe(uint32 mute) {
				if (mute == 9u) {
					return 0u;
				}
				const char *e = env::GetEnvVar("NK_G2A_GREFFE");
				if (!e || e[0] < '1' || e[0] > '2') {
					return 0u;
				}
				return (uint32)(e[0] - '0');
			}

			// (lot 11) LE LISSAGE C1 : NK_G2A_LISSE_C1=<passes> (0 ou absent : eteint ; NK_G2A_MUTE=9
			// l'eteint). Voir le bloc 5c-bis. MESURE (lot 11) : 200 passes : garrot 52,1 -> 43,3, lezard
			// 49,6 -> 46,3, muscle 77,4 -> 74,4, MAIS hanches 38,8 -> 58,8 et nuque 63,9 -> 83,6, volume
			// x 0,94 (la boule du cube est aplatie), 7 rouges ; 1000 passes : idem. Levier ETEINT.
			uint32 PassesLisseC1(uint32 mute) {
				if (mute == 9u) {
					return 0u;
				}
				const float32 p = DecimalEnv("NK_G2A_LISSE_C1", 0.f);
				return p > 0.f ? (uint32)p : 0u;
			}

			// (lot 11) LE RACCORD COMPENSE EN VOLUME : NK_G2A_RACCORD_VOLUME=1 (avec NK_G2A_RACCORD) :
			// le poids w de la projection ; =2 : les seuls sommets de poids 1 (cube et ponts) ; =3 :
			// le poids w². 0 : eteint ; NK_G2A_MUTE=9 l'eteint. Voir le bloc 5d.
			// MESURE (lot 11, 24/12 ; garrot / lezard / muscle / nuque, buts 35,3 / 27,6 / 52,6 / 35,3,
			// defaut 52,1 / 49,6 / 77,4 / 63,9) : raccord seul f = 1,5 : 33,8 / 27,5 / 47,8 / 50,9 mais
			// volume x 1,13 a 1,25 et 11 rouges. Avec =1 : volume x 1,000, f = 1,25 : 43,5 / 27,6 / 69,8 /
			// 46,5 ; f = 1,5 : 40,6 / 27,5 / 70,7 / 42,6 (hanches 31,7, les 4 gardes vertes) ; f = 1,75 :
			// 39,5 / 27,5 / 70,0 / 43,4 ; f = 2 : 41,2 / 27,4 / 68,3 / 44,4 (+ regularite des oreilles).
			// Chaque fois UN rouge de survie R32 (ventre ou cou : l'anneau le plus pousse saute pres de la
			// jonction, la peau de base n'y etant plus un tube regulier). =2 : 4 gardes rouges (une marche
			// entre le cube resserre et le tube) ; =3 : 38,5 / 31,7 / 62,5 / 45,2, survie du cou rouge.
			// Planches de rendu du raccord L11, gardees hors du depot (bulles des jonctions
			// reduites, encoche du poitrail adoucie). Pas tout vert : le levier reste ETEINT.
			// (lot 12) Le rouge de survie venait de l'INSTRUMENT (un sommet pris au bord
			// d'un profil de 3 a 6 anneaux) ; mesure corrigee : f = 1,5 avec =1 donne 0 rouge sur 275,
			// gardes vertes. =1 devient le DEFAUT : absent = 1 ; =0 : le raccord seul. Avant :
			//   if (!e || e[0] < '1' || e[0] > '3') { return 0u; }
			uint32 RaccordVolume(uint32 mute) {
				if (mute == 9u) {
					return 0u;
				}
				const char *e = env::GetEnvVar("NK_G2A_RACCORD_VOLUME");
				if (!e) {
					return 1u;
				}
				// (lot 13) =4 : la compensation par DECALAGE le long de la normale du raccord (voir
				// le bloc 5d). Avant : `if (e[0] < '1' || e[0] > '3')`.
				if (e[0] < '1' || e[0] > '4') {
					return 0u;
				}
				return (uint32)(e[0] - '0');
			}

			// (lot 13) L'ETALEMENT DU POIDS DE LA COMPENSATION : NK_G2A_RACCORD_ETALE=<passes>
			// (0 ou absent : eteint ; NK_G2A_MUTE=9 l'eteint). Le poids w de l'homothetie (=1 a =3) est
			// diffuse sur le graphe des sommets, w <- w / 2 + moyenne des voisins / 2, <passes> fois : la
			// frontiere du poids, ou l'homothetie plie la peau, s'etale sur plus d'anneaux. Le poids de la
			// PROJECTION ne change pas. Voir le bloc 5d.
			// MESURE (24/12 11 h, garrot / lezard / muscle / nuque, buts 35,3 / 27,6 / 52,6 / 35,3, defaut
			// 40,6 / 27,5 / 70,7 / 42,6) : 2 passes : 38,0 / 27,5 / 60,2 / 52,4 ; 4 passes : 38,3 / 27,4 /
			// 57,1 / 54,9 ; 8 passes : 37,6 / 27,3 / 57,1 / 54,8. Le muscle gagne 13,6 degres et le garrot 3,
			// MAIS la nuque perd 12 (garde des oreilles rouge, `tete` 54,9 > 43,5) : levier ETEINT. Piste
			// suivante : un nombre de passes par jonction (la tete aux oreilles n'en veut pas).
			uint32 PassesEtaleRaccord(uint32 mute) {
				if (mute == 9u) {
					return 0u;
				}
				// (25/12/2026, lot 13 essai 5, oui du coordinateur) LE DEFAUT DEVIENT 8 PASSES, avec
				// l'etalement par jonction (NK_G2A_RACCORD_ETALE_LAME, defaut 2,5, voir le bloc 5d).
				// Garrot / lezard / muscle / nuque, 0 rouge sur 275 dans les deux cas :
				//   ancien defaut (0 passe)              : 40,6 / 27,5 / 70,7 / 42,6 ;
				//   nouveau defaut (8 passes, lame 2,5)  : 37,6 / 27,3 / 57,1 / 42,6.
				// NK_G2A_RACCORD_ETALE=0 rend l'ancien defaut. L'ancienne ligne, gardee :
				// const float32 p = DecimalEnv("NK_G2A_RACCORD_ETALE", 0.f);
				const float32 p = DecimalEnv("NK_G2A_RACCORD_ETALE", 8.f);
				return p > 0.f ? (uint32)p : 0u;
			}

			// (lot 13, 25/12) L'ETALEMENT PAR JONCTION : NK_G2A_RACCORD_ETALE_LAME=<rapport>
			// (0 ou absent : eteint, toutes les jonctions s'etalent comme avant). Une jonction dont un
			// enfant est une LAME (demi-largeur / demi-hauteur, ou l'inverse, >= <rapport> en un des
			// points s = 0 ; 0,25 ; 0,5 ; 0,75 ; 1) ne s'etale pas : l'oreille plate fait reculer la
			// nuque de 12 degres sous l'etalement, quand le garrot y gagne 3 et le muscle 13,6.
			// Regle geometrique, sans nom d'os. Criteres ecrits AVANT (ETAT_creature-2.md, essai 5).
			// MESURE (25/12 04 h 10, garrot / lezard / muscle / nuque, buts 35,3 / 27,6 / 52,6 / 35,3,
			// defaut 40,6 / 27,5 / 70,7 / 42,6, journal du defaut identique a celui du lot 13) :
			// ETALE=4, LAME=2 : 38,3 / 27,4 / 57,1 / 42,6, 0 rouge sur 275, volumes x 1,000 (muscle x 1,001) ;
			// ETALE=2 : 38,0 / 27,5 / 60,2 / 42,6 ; ETALE=8 : 37,6 / 27,3 / 57,1 / 42,6, 0 rouge (muscle x 1,003) ;
			// ETALE=16 : 36,4 / 27,2 / 58,7 / 42,7, 3 rouges (`colonne.2` 32,5 > 32,3).
			// Seuil : LAME=1,5 arrete tout (un enfant du garrot a un rapport entre 1,5 et 2 : 40,6 / 70,7
			// inchanges) ; LAME=2, 2,5 et 3 donnent la meme chose ; 2,5 est le seuil du harnais pour
			// une oreille « aplatie ». Contre-epreuves : ETALE=4 sans LAME, ou LAME=100, redonnent le rouge
			// des oreilles (`tete` 54,9 > 43,5) ; NK_G3_MUTE=5 : 12 rouges. Levier ETEINT par defaut :
			// le passage au defaut (ETALE=8, LAME=2,5) est propose au coordinateur, pas decide ici.
			// (25/12/2026, plus tard) PASSAGE AU DEFAUT accepte par le coordinateur : absent vaut
			// maintenant 2,5 (et 8 passes) ; NK_G2A_RACCORD_ETALE_LAME=0 rend l'etalement a toutes les
			// jonctions, NK_G2A_RACCORD_ETALE=0 l'ancien defaut sans etalement.
			bool JunctionCarriesBlade(const NkR32Document &doc, const SeamJunction &j, float32 rapport) {
				if (rapport <= 0.f) {
					return false;
				}
				// j.os[0] est l'os porteur ; ses enfants suivent.
				for (uint32 i = 1u; i < j.n; ++i) {
					for (uint32 k = 0u; k <= 4u; ++k) {
						float32 a = 0.f;
						float32 b = 0.f;
						NkR32Section(doc.os[j.os[i]], 0.25f * (float32)k, a, b);
						const float32 small = a < b ? a : b;
						const float32 grand = a < b ? b : a;
						if (small > 1e-9f && grand >= rapport * small) {
							return true;
						}
					}
				}
				return false;
			}

			// Le volume signe d'un maillage de polygones (eventail depuis le premier sommet).
			float64 VolumePolygones(const NkVector<NkVec3f> &p, const NkVector<uint32> &boucles,
									const NkVector<uint32> &begin) {
				float64 v = 0.0;
				for (uint32 f = 0u; f + 1u < (uint32)begin.Size(); ++f) {
					const uint32 d0 = begin[f];
					const uint32 n = begin[f + 1u] - d0;
					const NkVec3f &a = p[boucles[d0]];
					for (uint32 k = 1u; k + 1u < n; ++k) {
						const NkVec3f &b = p[boucles[d0 + k]];
						const NkVec3f &c = p[boucles[d0 + k + 1u]];
						v += ((float64)a.x * ((float64)b.y * c.z - (float64)b.z * c.y) +
							  (float64)a.y * ((float64)b.z * c.x - (float64)b.x * c.z) +
							  (float64)a.z * ((float64)b.x * c.y - (float64)b.y * c.x)) /
							 6.0;
					}
				}
				return v;
			}

			// Une LAME : une section plus de deux fois plus large que haute quelque part sur l'os.
			bool IsBlade(const NkR32Bone &o) {
				for (uint32 i = 0u; i <= 4u; ++i) {
					float32 a = 0.f;
					float32 b = 0.f;
					NkR32Section(o, 0.25f * (float32)i, a, b);
					const float32 g = a > b ? a : b;
					const float32 pe = a > b ? b : a;
					if (pe > 0.f && g > 2.f * pe) {
						return true;
					}
				}
				return false;
			}

			bool RoundZeroRing(uint32 mute) {
				if (mute == 9u) {
					return false;
				}
				const char *e = env::GetEnvVar("NK_G2A_ANNEAU0_ROND");
				return e && e[0] >= '1' && e[0] <= '9';
			}

			float32 RoundZeroRingShare() {
				const char *e = env::GetEnvVar("NK_G2A_ANNEAU0_ROND");
				if (!e || e[0] < '2' || e[0] > '9') {
					return 1.f;
				}
				return 0.1f * (float32)(e[0] - '0');
			}

			bool LimbBands(uint32 mute) {
				if (mute == 9u) {
					return false;
				}
				const char *e = env::GetEnvVar("NK_G2A_BANDES_MEMBRES");
				return e && e[0] == '1';
			}

			float32 ArcWeightsG2a(float32 cosinus, const ArcG2a &shape) {
				const float32 c = cosinus > 1.f ? 1.f : (cosinus < -1.f ? -1.f : cosinus);
				const float32 arc = math::NkAcos(c);
				const float32 a0 = 0.9553166f; // 54.74 deg
				const float32 a1 = shape.a1;   // 120 deg jusqu'au lot 7
				if (arc <= a0) {
					return 1.f;
				}
				if (arc >= a1) {
					return 0.f;
				}
				const float32 t = (a1 - arc) / (a1 - a0);
				// Ancien (lot 3 a 7) : return t; (lineaire).
				return shape.lisse ? t * t * (3.f - 2.f * t) : t;
			}

			// Rotation de v autour de l'axe UNITAIRE `axe` (Rodrigues).
			NkVec3f Tourner(const NkVec3f &v, const NkVec3f &axe, float32 angle) {
				const float32 c = std::cos(angle);
				const float32 sn = std::sin(angle);
				return Plus(Plus(Times(v, c), Times(Vect(axe, v), sn)), Times(axe, Scal(axe, v) * (1.f - c)));
			}

			// Centre, tangente et rotation de l'arc de conge au parametre u (0..1).
			NkVec3f CentreConge(const NkCreatureFillet &cg, float32 u, NkVec3f &tangente) {
				if (cg.right) {
					tangente = cg.aP;
					return Plus(cg.S, Times(Moins(cg.E, cg.S), u));
				}
				const float32 phi = cg.theta * u;
				tangente = Plus(Times(cg.aP, std::cos(phi)), Times(cg.nP, std::sin(phi)));
				return Plus(cg.O, Times(Moins(Times(cg.aP, std::sin(phi)), Times(cg.nP, std::cos(phi))), cg.R));
			}

			/**
			 * (23/12, lot 3) LE REPERE DU CUBE D'UNE JONCTION. Une jonction MEDIANE (l'os
			 * parent dans le plan x = 0, son repere aligne sur ce plan) dont la face fait
			 * n = M/4 IMPAIR est tournee de 45 degres autour de l'axe du parent.
			 * POURQUOI : un anneau de M = 12 a un SOMMET sur le plan median ; le bord d'une
			 * face n x n (n impair), lui, n'en a aucun (le plan coupe deux cotes en leur
			 * milieu). Un pont de quads entre deux boucles de meme taille garde ce type :
			 * il ne peut pas etre symetrique, et la meilleure rotation le decale d'un
			 * demi-pas, d'un cote ou de l'autre (liaisons CHIRALES sur des positions
			 * symetriques : 48 aretes sans miroir sur le quadrupede, critere
			 * `symetrie-des-liaisons`). Tourne de 45 degres, le plan median passe par les
			 * DIAGONALES des faces +-axe : leurs coins y sont, le type concorde. n pair
			 * (M = 16) : le milieu des cotes porte deja un sommet, rien ne change.
			 * Contre-epreuve : NK_G2A_MUTE=5 (pas de rotation).
			 */
			void RepereCube(const NkR32Frame &rp, uint32 nG, NkVec3f &e1, NkVec3f &e2) {
				e1 = rp.e1;
				e2 = rp.e2;
				if ((nG & 1u) == 0u || MutationG2a() == 5u) {
					return;
				}
				const float32 eps = 1e-6f;
				const bool axeMedian = (rp.root.x < eps && rp.root.x > -eps) && (rp.axe.x < eps && rp.axe.x > -eps);
				const bool repereMedian = (rp.e1.x < eps && rp.e1.x > -eps) || (rp.e2.x < eps && rp.e2.x > -eps);
				if (!axeMedian || !repereMedian) {
					return;
				}
				const float32 c = 0.70710678f;
				e1 = Plus(Times(rp.e1, c), Times(rp.e2, c));
				e2 = Moins(Times(rp.e2, c), Times(rp.e1, c));
			}

			/**
			 * (lot 8, essai C, ETEINT par defaut) LA DEMI-SECTION QUI DIMENSIONNE LA SPHERE
			 * D'UNE JONCTION (R = 1,25 h). Jusqu'au lot 7 : h = la section de l'os porteur a
			 * son bout. Levier de mesure NK_G2A_R_MAX=1 : h = la plus grande section du
			 * porteur et de ses enfants (a leur racine), pour un enfant plus gros que le
			 * porteur (le tronc du quadrupede contre son cou). MESURE (lot 8) : refuse, les
			 * epaules (0,340) deviennent trop courtes pour sortir de la jonction `cou`, le
			 * lezard passe de 49,6 a 56,1 deg. Et le cube PLUS FIN ne suffit pas : le
			 * quadrupede a M = 24 (face 6 x 6) garde 50,8 deg au garrot (52,1 a M = 12) quand
			 * ses tubes tombent a 15,0 : le pli est une forme, pas un echantillonnage.
			 */
			float32 JunctionHalfSection(const NkR32Document &doc, const NkVector<int32> &parent, uint32 nOs, uint32 p) {
				float32 a = 0.f;
				float32 b = 0.f;
				NkR32Section(doc.os[p], 1.f, a, b);
				float32 h = 0.5f * (a + b);
				const char *e = env::GetEnvVar("NK_G2A_R_MAX");
				if (!e || e[0] != '1' || MutationG2a() == 9u) {
					return h;
				}
				for (uint32 c = 0u; c < nOs; ++c) {
					if (parent[c] != (int32)p) {
						continue;
					}
					float32 ac = 0.f;
					float32 bc = 0.f;
					NkR32Section(doc.os[c], 0.f, ac, bc);
					const float32 hc = 0.5f * (ac + bc);
					h = hc > h ? hc : h;
				}
				return h;
			}

		} // namespace

		// ============================================================
		// IMPLEMENTATIONS
		// ============================================================

		bool NkCreatureBuildSkin(const NkR32Document &doc, NkR32Skin &out, char *pourquoi, uint32 cap) {
			out.maillage.Clear();
			out.adresses.Clear();
			out.sommets.Clear();
			out.os = doc.os;
			const uint32 M = doc.anneaux;
			if (M < 4u || (M % 2u) != 0u) {
				Dire(pourquoi, cap, "anneaux = %u : il faut un nombre PAIR et au moins 4 (04 §5.4)", M);
				return false;
			}
			if (doc.boucles != 3u) {
				Dire(pourquoi, cap, "boucles_articulation = %u : G1 ne construit que 3 boucles par articulation",
					 doc.boucles);
				return false;
			}
			if (doc.os.Empty()) {
				Dire(pourquoi, cap, "aucun os : pas de peau");
				return false;
			}
			NkVector<NkR32Frame> reps;
			if (!NkR32CalculerReperes(doc, reps, pourquoi, cap)) {
				return false;
			}
			const uint32 nOs = (uint32)doc.os.Size();

			// ── 1. LES CHAINES : un os ne porte qu'un os (sinon : jonction, G2) ──
			NkVector<int32> enfant;
			NkVector<int32> parent;
			enfant.Resize(nOs);
			parent.Resize(nOs);
			for (uint32 i = 0u; i < nOs; ++i) {
				enfant[i] = -1;
				parent[i] = doc.Find(doc.os[i].parent);
			}
			// G1 (29/09) refusait tout embranchement, nomme :
			//   « `%s` porte `%s` ET `%s` : un embranchement est une JONCTION (04 §5.2),
			//     construite en G2 ».
			// G2a (23/12) le construit : un os qui porte PLUSIEURS os finit sur une
			// JONCTION EN CUBE (voir « 5b »), et chaque enfant commence une chaine neuve.
			// `enfant[p]` ne vaut donc que pour un enfant UNIQUE (la chaine continue).
			NkVector<uint32> nEnfants;
			nEnfants.Resize(nOs);
			for (uint32 i = 0u; i < nOs; ++i) {
				nEnfants[i] = 0u;
			}
			for (uint32 i = 0u; i < nOs; ++i) {
				if (parent[i] >= 0) {
					++nEnfants[(uint32)parent[i]];
				}
			}
			// (lot 10) LES GREFFES : choisies sur le compte d'origine, puis retirees du compte
			// (le porteur qui garde un seul enfant redevient une chaine qui continue).
			NkVector<uint8> greffe;
			greffe.Resize(nOs);
			for (uint32 i = 0u; i < nOs; ++i) {
				greffe[i] = 0u;
			}
			const uint32 niveauGreffe = NiveauGreffe(MutationG2a());
			if (niveauGreffe > 0u) {
				for (uint32 i = 0u; i < nOs; ++i) {
					if (parent[i] < 0 || nEnfants[(uint32)parent[i]] < 2u) {
						continue;
					}
					const uint32 p = (uint32)parent[i];
					const bool membre = Scal(Unitaire(reps[i].axe), Unitaire(reps[p].axe)) < 0.7071f;
					if (IsBlade(doc.os[i]) || (niveauGreffe >= 2u && membre)) {
						greffe[i] = 1u;
					}
				}
				for (uint32 i = 0u; i < nOs; ++i) {
					if (greffe[i]) {
						--nEnfants[(uint32)parent[i]];
					}
				}
			}
			bool aJonction = false;
			for (uint32 i = 0u; i < nOs; ++i) {
				if (parent[i] < 0 || greffe[i]) {
					continue;
				}
				const uint32 p = (uint32)parent[i];
				if (nEnfants[p] >= 2u) {
					aJonction = true;
					continue;
				}
				enfant[p] = (int32)i;
			}
			for (uint32 i = 0u; i < nOs; ++i) {
				aJonction = aJonction || greffe[i] != 0u;
			}
			if (aJonction && (M % 4u) != 0u) {
				Dire(pourquoi, cap,
					 "anneaux = %u : la jonction en cube (G2a) exige un multiple de 4 (le bord d'une face du cube, "
					 "une grille n x n, fait 4 n sommets, comme l'anneau) ; FEQ (G2) levera cette limite",
					 M);
				return false;
			}
			// La jonction en cube : chaque branche a SA face. Centre J (bout du parent),
			// repere du parent (e1, e2, axe), demi-cote h (section du parent a s = 1).
			// Le parent occupe la face -axe ; chaque enfant prend la face dont la
			// normale est la plus proche de son axe. Deux branches sur la meme face :
			// REFUS NOMME (FEQ, G2, les departagera).
			// Un os peut SORTIR d'une jonction et en porter une autre : deux tableaux.
			// L'entree d'un noeud (le parent) occupe toujours la face 5 (-axe).
			NkVector<int32> outputFace; // par os enfant de jonction : sa face du cube (-1 : aucune)
			NkVector<float32> sOutput;	// par os enfant de jonction : s de son premier anneau
			NkVector<float32> sEntry;	// par os parent de jonction : s de son dernier anneau
			outputFace.Resize(nOs);
			sOutput.Resize(nOs);
			sEntry.Resize(nOs);
			for (uint32 i = 0u; i < nOs; ++i) {
				outputFace[i] = -1;
				sOutput[i] = 0.f;
				sEntry[i] = 1.f;
			}
			for (uint32 p = 0u; p < nOs; ++p) {
				if (nEnfants[p] < 2u) {
					continue;
				}
				if (nEnfants[p] > 5u) {
					Dire(pourquoi, cap, "la jonction `%s` porte %u os : le cube n'a que 5 faces libres (FEQ, G2)",
						 doc.os[p].name, nEnfants[p]);
					return false;
				}
				const NkR32Frame &rp = reps[p];
				// (lot 3) le repere du cube (tourne de 45 degres pour une jonction mediane, n impair).
				// Ancienne ligne : {rp.e1, -rp.e1, rp.e2, -rp.e2, rp.axe, -rp.axe}.
				NkVec3f c1;
				NkVec3f c2;
				RepereCube(rp, doc.anneaux / 4u, c1, c2);
				const NkVec3f normales[6] = {c1, Times(c1, -1.f), c2, Times(c2, -1.f), rp.axe, Times(rp.axe, -1.f)};
				bool socket[6] = {false, false, false, false, false, true}; // 5 = -axe : le parent
				float32 a1 = 0.f;
				float32 b1 = 0.f;
				NkR32Section(doc.os[p], 1.f, a1, b1);
				// Le cube est gonfle en sphere de rayon R = 1,25 h : le bord d'une face
				// est a 0,58 R (coins) a 0,71 R (milieux) le long de sa normale, et a
				// 0,71 R a 0,82 R de rayon, soit 0,88 h a 1,02 h : l'anneau du parent
				// (rayon ~ h) le prolonge sans etranglement. Les anneaux sont poses a
				// 0,75 R le long de la normale, plus un demi-pas.
				// Ancien (lot 3 a 7) : const float32 h = 0.5f * (a1 + b1);
				const float32 h = JunctionHalfSection(doc, parent, nOs, p);
				const float32 R = 1.25f * h;
				const float32 pasP = PasDe(doc, doc.os[p]);
				const float32 dP = 0.75f * R + 0.5f * pasP;
				if (dP > 0.6f * doc.os[p].length) {
					Dire(pourquoi, cap,
						 "l'os `%s` (longueur %.3f) est trop court pour sa jonction (%.3f, au plus 60 %%)",
						 doc.os[p].name, (double)doc.os[p].length, (double)dP);
					return false;
				}
				sEntry[p] = 1.f - dP / doc.os[p].length;
				for (uint32 c = 0u; c < nOs; ++c) {
					if (parent[c] != (int32)p || greffe[c]) {
						continue;
					}
					int32 bestOne = -1;
					float32 bestCos = -2.f;
					for (int32 f = 0; f < 6; ++f) {
						const float32 d = Scal(normales[f], reps[c].axe);
						if (d > bestCos) {
							bestCos = d;
							bestOne = f;
						}
					}
					if (socket[bestOne]) {
						Dire(pourquoi, cap,
							 "la jonction `%s` : `%s` vise une face du cube deja prise (le parent ou un frere) ; "
							 "FEQ (G2) departagera les branches voisines",
							 doc.os[p].name, doc.os[c].name);
						return false;
					}
					socket[bestOne] = true;
					outputFace[c] = bestOne;
					// Le premier anneau de l'enfant sort du cube : 0,75 R / cos, plus un demi-pas.
					const float32 cosF = bestCos > 0.5f ? bestCos : 0.5f;
					// (lot 4) UN PAS ENTIER au lieu d'un demi-pas. Mesure : le premier anneau
					// d'une epaule est au ras du cou (0,158 contre un cou de 0,15 au
					// quadrupede, 0,113 contre 0,12 au lezard) : le virage de 90 deg entre la
					// surface du cou et celle de l'epaule tient en moins d'un pas. Un demi-pas
					// de plus : pli 59,5 -> 52,1 deg (quadrupede), 72,0 -> 49,6 (lezard) ; un
					// pas de plus : l'epaule du quadrupede (0,34) est refusee (60 % de l'os).
					// Ancien : 0,75 R / cos + 0,5 pas. Contre-epreuve : NK_G2A_MUTE=7.
					// Un MEMBRE : une branche qui part de cote (plus de 45 deg de l'axe du parent).
					const bool membre = Scal(Unitaire(reps[c].axe), Unitaire(rp.axe)) < 0.7071f;
					const bool levier75 = OutputLever75() && membre;
					const float32 outputStep = levier75 ? 1.5f : (MutationG2a() == 7u ? 0.5f : 1.0f);
					const float32 dC = 0.75f * R / cosF + outputStep * PasDe(doc, doc.os[c]);
					const float32 partMax = levier75 ? 0.75f : 0.6f;
					if (dC > partMax * doc.os[c].length) {
						Dire(pourquoi, cap,
							 "l'os `%s` (longueur %.3f) est trop court pour sortir de la jonction `%s` (%.3f, au plus "
							 "%.0f %%)",
							 doc.os[c].name, (double)doc.os[c].length, doc.os[p].name, (double)dC,
							 (double)(100.f * partMax));
						return false;
					}
					sOutput[c] = dC / doc.os[c].length;
				}
			}

			// (lot 10) LA SORTIE D'UNE GREFFE : outputFace = 6 (« greffe », pas une face de
			// cube) ; l'anneau 0 sort de la peau du parent (le rayon de sa section dans la
			// direction de l'enfant, divise par le sinus de l'angle) plus un pas.
			for (uint32 c = 0u; c < nOs; ++c) {
				if (!greffe[c]) {
					continue;
				}
				const uint32 p = (uint32)parent[c];
				const NkR32Frame &rp = reps[p];
				float32 sa = 0.f;
				float32 sb = 0.f;
				NkR32Section(doc.os[p], 1.f, sa, sb);
				const NkVec3f dc = Unitaire(reps[c].axe);
				const float32 x = Scal(dc, Unitaire(rp.e1));
				const float32 y = Scal(dc, Unitaire(rp.e2));
				const float32 rho = math::NkSqrt(x * x + y * y);
				float32 rDir = sa > sb ? sa : sb;
				if (rho > 1e-6f && sa > 0.f && sb > 0.f) {
					const float32 ux = x / rho / sa;
					const float32 uy = y / rho / sb;
					rDir = 1.f / math::NkSqrt(ux * ux + uy * uy);
				}
				const float32 dC = rDir / (rho > 0.5f ? rho : 0.5f) + PasDe(doc, doc.os[c]);
				if (dC > 0.75f * doc.os[c].length) {
					Dire(pourquoi, cap,
						 "la greffe `%s` (longueur %.3f) ne sort pas de la peau de `%s` (%.3f, au plus 75 %%)",
						 doc.os[c].name, (double)doc.os[c].length, doc.os[p].name, (double)dC);
					return false;
				}
				outputFace[c] = 6;
				sOutput[c] = dC / doc.os[c].length;
			}

			// ── 1b. LES ARCS DE CONGE, un par joint (indexe par l'os ENFANT) ──
			// t = max(bande de pose, arc) :
			//   - la bande de pose : foldWidth rayons moyens (1,1 par defaut), pas plus
			//     de 0,3 os -- le poids doit passer d'un os a l'autre sur une distance
			//     comparable a l'epaisseur du membre ;
			//   - l'arc : R >= 2 r_max, r_max = plus grand demi-axe des deux sections
			//     au joint. Sur l'arc, le cote interieur vaut (R - r) dphi et
			//     l'exterieur (R + r) dphi : R = 2 r borne leur rapport a 3, le seuil
			//     de regularite du §6. R = r ferait un point de rebroussement.
			// Un os trop court pour ses deux arcs les resserre jusqu'a R = 1,25 r_max,
			// puis la peau est REFUSEE (nommee) plutot que de se replier.
			NkVector<NkCreatureFillet> conges;
			conges.Resize(nOs);
			for (uint32 c = 0u; c < nOs; ++c) {
				if (parent[c] < 0 || outputFace[c] >= 0) {
					continue; // racine, ou enfant de jonction (G2a) : pas d'arc de conge
				}
				NkCreatureFillet &cg = conges[c];
				cg.existe = true;
				cg.p = (uint32)parent[c];
				cg.c = c;
				cg.aP = reps[cg.p].axe;
				cg.aC = reps[c].axe;
				float32 cosT = Scal(cg.aP, cg.aC);
				cosT = cosT > 1.f ? 1.f : (cosT < -1.f ? -1.f : cosT);
				cg.theta = std::acos(cosT);
				if (cg.theta > 3.0f) {
					Dire(pourquoi, cap,
						 "le joint `%s` -> `%s` est replie sur lui-meme (%.0f degres) : pas de tube possible",
						 doc.os[cg.p].name, doc.os[c].name, (double)(cg.theta * 180.f / 3.14159265f));
					return false;
				}
				float32 ap = 0.f;
				float32 bp = 0.f;
				float32 ac = 0.f;
				float32 bc = 0.f;
				NkR32Section(doc.os[cg.p], 1.f, ap, bp);
				NkR32Section(doc.os[c], 0.f, ac, bc);
				float32 rmax = ap;
				rmax = bp > rmax ? bp : rmax;
				rmax = ac > rmax ? ac : rmax;
				rmax = bc > rmax ? bc : rmax;
				const float32 lMin = doc.os[cg.p].length < doc.os[c].length ? doc.os[cg.p].length : doc.os[c].length;
				const float32 meanStep = 0.5f * (PasDe(doc, doc.os[cg.p]) + PasDe(doc, doc.os[c]));
				float32 tBand = 0.5f * meanStep;
				if (doc.creaseWidth > 0.f) {
					tBand = doc.creaseWidth * 0.25f * (ap + bp + ac + bc);
				}
				tBand = tBand < 0.3f * lMin ? tBand : 0.3f * lMin;
				const float32 tanHalf = std::tan(0.5f * cg.theta);
				const float32 tArc = 2.f * rmax * tanHalf;
				cg.tMin = 1.25f * rmax * tanHalf;
				cg.t = tBand > tArc ? tBand : tArc;
			}
			// Le budget de chaque os : ses deux arcs dans 90 % de sa longueur.
			for (uint32 i = 0u; i < nOs; ++i) {
				const float32 tD = conges[i].existe ? conges[i].t : 0.f;
				const float32 tF = (enfant[i] >= 0) ? conges[(uint32)enfant[i]].t : 0.f;
				const float32 budget = 0.9f * doc.os[i].length;
				if (tD + tF <= budget) {
					continue;
				}
				const float32 f = budget / (tD + tF);
				if (conges[i].existe) {
					const float32 t = conges[i].t * f;
					conges[i].t = t > conges[i].tMin ? t : conges[i].tMin;
				}
				if (enfant[i] >= 0) {
					NkCreatureFillet &cg = conges[(uint32)enfant[i]];
					const float32 t = cg.t * f;
					cg.t = t > cg.tMin ? t : cg.tMin;
				}
			}
			for (uint32 i = 0u; i < nOs; ++i) {
				float32 tD = conges[i].existe ? conges[i].t : 0.f;
				float32 tF = (enfant[i] >= 0) ? conges[(uint32)enfant[i]].t : 0.f;
				// G2a : la sortie d'une jonction (enfant) ou l'entree (parent) compte aussi.
				if (outputFace[i] >= 0) {
					tD += sOutput[i] * doc.os[i].length;
				}
				if (nEnfants[i] >= 2u) {
					tF += (1.f - sEntry[i]) * doc.os[i].length;
				}
				if (tD + tF > 0.9f * doc.os[i].length + 1e-6f) {
					Dire(pourquoi, cap,
						 "l'os `%s` (longueur %.3f) est trop court pour les arcs de ses joints (%.3f + %.3f, au plus "
						 "90 %%)",
						 doc.os[i].name, (double)doc.os[i].length, (double)tD, (double)tF);
					return false;
				}
			}
			for (uint32 c = 0u; c < nOs; ++c) {
				NkCreatureFillet &cg = conges[c];
				if (!cg.existe) {
					continue;
				}
				const NkR32Frame &rp = reps[cg.p];
				const NkVec3f J = Plus(rp.root, Times(rp.axe, rp.length));
				cg.S = Moins(J, Times(cg.aP, cg.t));
				cg.E = Plus(J, Times(cg.aC, cg.t));
				cg.sStart = 1.f - cg.t / doc.os[cg.p].length;
				cg.sEnd = cg.t / doc.os[c].length;
				cg.right = cg.theta < 1e-3f;
				float32 half = cg.t;
				if (!cg.right) {
					cg.R = cg.t / std::tan(0.5f * cg.theta);
					cg.nP = Unitaire(Moins(cg.aC, Times(cg.aP, Scal(cg.aP, cg.aC))));
					cg.axe = Unitaire(Vect(cg.aP, cg.aC));
					cg.O = Plus(cg.S, Times(cg.nP, cg.R));
					half = 0.5f * cg.R * cg.theta;
				}
				const float32 meanStep = 0.5f * (PasDe(doc, doc.os[cg.p]) + PasDe(doc, doc.os[c]));
				uint32 nd = (uint32)(half / meanStep + 0.5f);
				cg.nHalf = nd < 1u ? 1u : nd;
			}

			NkVector<NkVertex3D> sommets;
			NkVector<NkR32VertexAddress> verticesAddress;
			NkVector<uint32> begin;
			NkVector<uint32> boucles;
			begin.PushBack(0u);
			uint16 chainNum = 0u;

			// G2a : les bouts de chaine qui s'ouvrent sur une jonction (au lieu d'un
			// capuchon) ; le cube les pontera en « 5b ».
			struct NkCreatureAttachment {
					uint32 noeud = 0u;	 // l'os parent de la jonction
					uint32 os = 0u;		 // l'os dont l'anneau s'ouvre
					int32 face = -1;	 // 0..5 : +e1 -e1 +e2 -e2 +axe -axe (repere du noeud)
					uint32 premier = 0u; // sommet j = 0 de l'anneau
					int32 ring = 0;		 // son indice dans la chaine
					uint16 chain = 0u;
			};

			NkVector<NkCreatureAttachment> attaches;

			for (uint32 root = 0u; root < nOs; ++root) {
				// Une chaine commence a une racine OU a la sortie d'une jonction (G2a).
				if (parent[root] >= 0 && outputFace[root] < 0) {
					continue;
				}
				// ── 2. LES ANNEAUX DE LA CHAINE, dans l'ordre ───────────────
				// Un os : [arc d'arrivee, cote enfant] tube droit [arc de depart, cote
				// parent, jusqu'au joint]. Les boucles d'articulation sont les deux bouts
				// de l'arc (s = 1 - t/L_parent, s = t/L_enfant) et son milieu (le joint).
				NkVector<NkCreatureRing> anneaux;
				for (int32 b = (int32)root; b >= 0; b = enfant[(uint32)b]) {
					const NkR32Bone &o = doc.os[(uint32)b];
					const float32 pas = PasDe(doc, o);
					// G1 : `jointStart = parent[b] >= 0`. G2a : un enfant de jonction a un
					// parent mais PAS d'arc de conge ; il commence a sOutput[b].
					const bool jointStart = conges[(uint32)b].existe;
					const bool jointEnd = enfant[(uint32)b] >= 0;
					const NkCreatureFillet *cgStart = jointStart ? &conges[(uint32)b] : nullptr;
					const NkCreatureFillet *cgEnd = jointEnd ? &conges[(uint32)enfant[(uint32)b]] : nullptr;
					// sOutput vaut 0 et sEntry 1 hors jonction : le cas G1 est inchange.
					const float32 a0 = cgStart ? cgStart->sEnd : sOutput[(uint32)b];
					const float32 b0 = cgEnd ? cgEnd->sStart : sEntry[(uint32)b];
					NkCreatureRing an;
					an.os = (uint32)b;
					if (cgStart) {
						// Seconde moitie de l'arc du joint (parent -> b) : elle appartient a b.
						for (uint32 i = 1u; i <= cgStart->nHalf; ++i) {
							const float32 f = (float32)i / (float32)cgStart->nHalf;
							an.arc = b;
							an.u = 0.5f + 0.5f * f;
							an.s = cgStart->sEnd * f;
							an.isLoop = (i == cgStart->nHalf);
							anneaux.PushBack(an);
						}
					} else {
						an.arc = -1;
						an.s = a0; // G1 : 0 ; G2a : la sortie de la jonction
						an.isLoop = false;
						anneaux.PushBack(an);
					}
					uint32 n = (uint32)((b0 - a0) * o.length / pas + 0.5f);
					if (n < 1u) {
						n = 1u;
					}
					an.arc = -1;
					an.isLoop = false;
					for (uint32 i = 1u; i < n; ++i) {
						an.s = a0 + (b0 - a0) * (float32)i / (float32)n;
						anneaux.PushBack(an);
					}
					if (cgEnd) {
						// Premiere moitie de l'arc du joint (b -> enfant), jusqu'au joint.
						for (uint32 i = 0u; i <= cgEnd->nHalf; ++i) {
							const float32 f = (float32)i / (float32)cgEnd->nHalf;
							an.arc = enfant[(uint32)b];
							an.u = 0.5f * f;
							an.s = (i == cgEnd->nHalf) ? 1.f : cgEnd->sStart + (1.f - cgEnd->sStart) * f;
							an.isLoop = (i == 0u || i == cgEnd->nHalf);
							an.isJoint = (i == cgEnd->nHalf);
							anneaux.PushBack(an);
						}
						an.isJoint = false;
					} else {
						an.arc = -1;
						an.s = b0; // G1 : 1 ; G2a : l'entree de la jonction
						an.isLoop = false;
						anneaux.PushBack(an);
					}
				}

				// ── 3. LES SOMMETS DES ANNEAUX ───────────────────────────────
				const uint32 nA = (uint32)anneaux.Size();
				for (uint32 k = 0u; k < nA; ++k) {
					NkCreatureRing &an = anneaux[k];
					an.premier = (uint32)sommets.Size();
					const NkR32Bone &o = doc.os[an.os];
					const NkR32Frame &r = reps[an.os];
					for (uint32 j = 0u; j < M; ++j) {
						const float32 a = (float32)j / (float32)M;
						NkR32VertexAddress address;
						address.os = (uint16)an.os;
						address.lieu = NkR32Place::NK_R32Place_Tube;
						address.s = an.s;
						address.a = a;
						address.ring = (int32)k;
						address.chain = chainNum;
						address.isLoop = an.isLoop ? 1u : 0u;
						if (an.arc < 0) {
							NkVec3f n;
							NkVec3f p = NkR32PointSection(r, o, an.s, a, &n);
							PushVertex(sommets, verticesAddress, p, n, r.axe, a, an.s, address);
							continue;
						}
						// SUR L'ARC : la section du parent (a son bout d'arc) et celle de
						// l'enfant (a son bout d'arc, ramenee dans le plan du parent par la
						// rotation -theta) sont melangees en u, puis tournees de theta u.
						const NkCreatureFillet &cg = conges[(uint32)an.arc];
						const NkR32Frame &rp = reps[cg.p];
						const NkR32Frame &rc = reps[cg.c];
						NkVec3f nP;
						NkVec3f nC;
						const NkVec3f cP = Plus(rp.root, Times(rp.axe, cg.sStart * rp.length));
						const NkVec3f cC = Plus(rc.root, Times(rc.axe, cg.sEnd * rc.length));
						NkVec3f vP = Moins(NkR32PointSection(rp, doc.os[cg.p], cg.sStart, a, &nP), cP);
						NkVec3f vC = Moins(NkR32PointSection(rc, doc.os[cg.c], cg.sEnd, a, &nC), cC);
						NkVec3f tangente;
						const NkVec3f centre = CentreConge(cg, an.u, tangente);
						NkVec3f v;
						NkVec3f n;
						if (cg.right) {
							v = Plus(Times(vP, 1.f - an.u), Times(vC, an.u));
							n = Unitaire(Plus(Times(nP, 1.f - an.u), Times(nC, an.u)));
						} else {
							vC = Tourner(vC, cg.axe, -cg.theta);
							nC = Tourner(nC, cg.axe, -cg.theta);
							v = Tourner(Plus(Times(vP, 1.f - an.u), Times(vC, an.u)), cg.axe, cg.theta * an.u);
							n = Unitaire(
								Tourner(Plus(Times(nP, 1.f - an.u), Times(nC, an.u)), cg.axe, cg.theta * an.u));
						}
						PushVertex(sommets, verticesAddress, Plus(centre, v), n, tangente, a, an.s, address);
					}
				}

				// ── 4. LES QUADS DU TUBE ─────────────────────────────────────
				// Ordre (k,j) (k+1,j) (k+1,j+1) (k,j+1) : normale SORTANTE dans la
				// convention de NkEditMesh (mesure par le banc, comme en G0).
				for (uint32 k = 0u; k + 1u < nA; ++k) {
					const NkCreatureRing &a0 = anneaux[k];
					const NkCreatureRing &a1 = anneaux[k + 1u];
					// Le segment appartient a l'os de l'anneau d'ARRIVEE ; s'il part du
					// joint de son parent, il commence a s = 0.
					const uint32 os = a1.os;
					const float32 s0 = (a0.os == os) ? a0.s : 0.f;
					const float32 s1 = a1.s;
					for (uint32 j = 0u; j < M; ++j) {
						const uint32 j1 = (j + 1u) % M;
						boucles.PushBack(a0.premier + j);
						boucles.PushBack(a1.premier + j);
						boucles.PushBack(a1.premier + j1);
						boucles.PushBack(a0.premier + j1);
						begin.PushBack((uint32)boucles.Size());
						NkR32FaceAddress address;
						address.os = (uint16)os;
						address.lieu = NkR32Place::NK_R32Place_Tube;
						address.s0 = s0;
						address.s1 = s1;
						address.a0 = (float32)j / (float32)M;
						address.a1 = (float32)(j + 1u) / (float32)M;
						out.adresses.PushBack(address);
					}
				}

				// ── 5. LES CAPUCHONS : une grille n1 x n2, 2(n1 + n2) = M ────
				const uint32 n1 = M / 4u;
				const uint32 n2 = M / 2u - n1;
				for (uint32 bout = 0u; bout < 2u; ++bout) {
					const NkCreatureRing &an = (bout == 0u) ? anneaux[0] : anneaux[nA - 1u];
					// G2a : un bout qui s'ouvre sur une jonction n'a pas de capuchon ;
					// son anneau sera ponte a une face du cube (« 5b »).
					const bool onJunction = (bout == 0u) ? (outputFace[an.os] >= 0) : (nEnfants[an.os] >= 2u);
					if (onJunction) {
						NkCreatureAttachment at;
						at.noeud = (bout == 0u) ? (uint32)parent[an.os] : an.os;
						at.os = an.os;
						at.face = (bout == 0u) ? outputFace[an.os] : 5;
						at.premier = an.premier;
						at.ring = (bout == 0u) ? 0 : (int32)(nA - 1u);
						at.chain = chainNum;
						attaches.PushBack(at);
						// MUTATION 4 : l'anneau ponte se dit boucle de pli ; les poles du
						// cube sont alors a 1 arete d'un pli (le banc doit rougir).
						if (MutationG2a() == 4u) {
							for (uint32 j = 0u; j < M; ++j) {
								verticesAddress[an.premier + j].isLoop = 1u;
							}
						}
						continue;
					}
					const NkR32Frame &r = reps[an.os];
					const NkVec3f outsideIt = (bout == 0u) ? Times(r.axe, -1.f) : r.axe;
					float32 halfA = 0.f;
					float32 halfB = 0.f;
					NkR32Section(doc.os[an.os], an.s, halfA, halfB);
					const float32 height = 0.6f * 0.5f * (halfA + halfB);
					// Indice de sommet de chaque point (x, y) de la grille : le bord EST
					// l'anneau, parcouru dans l'ordre de ses j ; l'interieur est neuf.
					NkVector<uint32> grille;
					grille.Resize((n1 + 1u) * (n2 + 1u));
					auto idx = [&](uint32 x, uint32 y) -> uint32 & {
						// Case de la grille.
						return grille[y * (n1 + 1u) + x];
					};
					// LE DEPART DU PARCOURS, choisi pour que le MIROIR soit une symetrie
					// de la grille. Le miroir envoie le sommet j de l'anneau `_g` sur le
					// sommet (M - j) mod M de l'anneau `_d` (e2 = axe x e1 change de
					// signe). En partant de j = o, le parcours k devient (-2o - k) : une
					// symetrie de la grille n1 x n2 exige -2o = n1 (retournement x) ou
					// -2o = 2 n1 + n2 (retournement y), modulo M ; la grille carree a en
					// plus sa diagonale (o = 0). Mesure : avec M = 14 (grille 3 x 4) et
					// o = 0, 6 sommets du capuchon de `cuisse_g` n'avaient pas de miroir.
					uint32 start = 0u;
					if (n1 != n2) {
						start = (n1 % 2u == 0u) ? (M - n1) / 2u : n2 / 2u;
					}
					for (uint32 k = 0u; k < M; ++k) {
						uint32 x = 0u;
						uint32 y = 0u;
						if (k < n1) {
							x = k;
							y = 0u;
						} else if (k < n1 + n2) {
							x = n1;
							y = k - n1;
						} else if (k < 2u * n1 + n2) {
							x = n1 - (k - n1 - n2);
							y = n2;
						} else {
							x = 0u;
							y = n2 - (k - 2u * n1 - n2);
						}
						idx(x, y) = an.premier + (k + start) % M;
					}
					// L'interieur : patch de Coons tendu sur le bord, puis bombe vers dehors.
					for (uint32 y = 1u; y < n2; ++y) {
						for (uint32 x = 1u; x < n1; ++x) {
							const float32 u = (float32)x / (float32)n1;
							const float32 v = (float32)y / (float32)n2;
							const NkVec3f bas = sommets[idx(x, 0u)].pos;
							const NkVec3f top = sommets[idx(x, n2)].pos;
							const NkVec3f left = sommets[idx(0u, y)].pos;
							const NkVec3f rightSide = sommets[idx(n1, y)].pos;
							const NkVec3f p00 = sommets[idx(0u, 0u)].pos;
							const NkVec3f p10 = sommets[idx(n1, 0u)].pos;
							const NkVec3f p01 = sommets[idx(0u, n2)].pos;
							const NkVec3f p11 = sommets[idx(n1, n2)].pos;
							NkVec3f p = Plus(Plus(Times(bas, 1.f - v), Times(top, v)),
											 Plus(Times(left, 1.f - u), Times(rightSide, u)));
							p = Moins(p, Plus(Plus(Times(p00, (1.f - u) * (1.f - v)), Times(p10, u * (1.f - v))),
											  Plus(Times(p01, (1.f - u) * v), Times(p11, u * v))));
							const float32 du = std::fabs(2.f * u - 1.f);
							const float32 dv = std::fabs(2.f * v - 1.f);
							const float32 d = du > dv ? du : dv;
							p = Plus(p, Times(outsideIt, height * (1.f - d * d)));
							uint32 hasEdge = x;
							if (n1 - x < hasEdge) {
								hasEdge = n1 - x;
							}
							if (y < hasEdge) {
								hasEdge = y;
							}
							if (n2 - y < hasEdge) {
								hasEdge = n2 - y;
							}
							NkR32VertexAddress address;
							address.os = (uint16)an.os;
							address.lieu =
								(bout == 0u) ? NkR32Place::NK_R32Place_Start_End : NkR32Place::NK_R32Place_Far_End;
							address.s = an.s;
							address.ring = (bout == 0u) ? -(int32)hasEdge : (int32)(nA - 1u + hasEdge);
							address.chain = chainNum;
							idx(x, y) = (uint32)sommets.Size();
							PushVertex(sommets, verticesAddress, p, outsideIt, r.axe, 0.5f, an.s, address);
						}
					}
					// LE SENS DES FACES EST MESURE, PAS DEDUIT (lecon de G0) : on regarde
					// la normale du quad central, et on retourne tout s'il rentre.
					const uint32 cx = n1 / 2u;
					const uint32 cy = n2 / 2u;
					const uint32 xc = (cx + 1u <= n1) ? cx : n1 - 1u;
					const uint32 yc = (cy + 1u <= n2) ? cy : n2 - 1u;
					const NkVec3f q0 = sommets[idx(xc, yc)].pos;
					const NkVec3f q1 = sommets[idx(xc + 1u, yc)].pos;
					const NkVec3f q2 = sommets[idx(xc + 1u, yc + 1u)].pos;
					const NkVec3f q3 = sommets[idx(xc, yc + 1u)].pos;
					const NkVec3f nq = Plus(Vect(Moins(q1, q0), Moins(q2, q0)), Vect(Moins(q2, q0), Moins(q3, q0)));
					// (23/12) CORRIGE : la convention est celle du TUBE, dont la normale
					// « main droite » (q1 - q0) x (q2 - q0) pointe vers l'INTERIEUR (la
					// sortante de NkEditMesh, mesuree en G0). Le 29/09, le capuchon etait
					// tourne main droite vers l'exterieur, donc a l'envers de son tube :
					// mesure le 23/12, chaque arete de l'anneau de bord parcourue deux fois
					// dans le meme sens (critere `orientation-coherente`). Ancienne ligne :
					//   const bool inverse = Scal(nq, dehors) < 0.f;
					// NK_G2A_MUTE=3 remet l'ancienne regle (la contre-epreuve).
					const bool inverse =
						(MutationG2a() == 3u) ? (Scal(nq, outsideIt) < 0.f) : (Scal(nq, outsideIt) > 0.f);
					for (uint32 y = 0u; y < n2; ++y) {
						for (uint32 x = 0u; x < n1; ++x) {
							const uint32 a = idx(x, y);
							const uint32 b = idx(x + 1u, y);
							const uint32 c = idx(x + 1u, y + 1u);
							const uint32 d = idx(x, y + 1u);
							if (!inverse) {
								boucles.PushBack(a);
								boucles.PushBack(b);
								boucles.PushBack(c);
								boucles.PushBack(d);
							} else {
								boucles.PushBack(a);
								boucles.PushBack(d);
								boucles.PushBack(c);
								boucles.PushBack(b);
							}
							begin.PushBack((uint32)boucles.Size());
							NkR32FaceAddress address;
							address.os = (uint16)an.os;
							address.lieu =
								(bout == 0u) ? NkR32Place::NK_R32Place_Start_End : NkR32Place::NK_R32Place_Far_End;
							address.s0 = an.s;
							address.s1 = an.s;
							address.a0 = 0.f;
							address.a1 = 1.f;
							out.adresses.PushBack(address);
						}
					}
				}
				++chainNum;
			}

			// (lot 3) Les sommets crees a partir d'ici sont ceux des cubes : le lissage
			// des jonctions (fin de 5b) ne deplace qu'eux.
			const uint32 premierSommetCube = (uint32)sommets.Size();
			// ── 5b. LES JONCTIONS EN CUBE (G2a, 23/12) ───────────────────────
			// Le principe de B-Mesh et du Skin Modifier, REECRIT : au noeud J (bout du
			// parent), un cube en grille n x n par face (n = M / 4 : le bord d'une face
			// fait M sommets, comme un anneau), gonfle en sphere de rayon R = 1,25 h,
			// dans le repere du parent. Chaque branche a SA face : l'interieur de la
			// face est retire et son bord est ponte, sommet a sommet, au dernier anneau
			// (parent) ou au premier (enfant) de la branche. Les faces libres restent des
			// grilles. Resultat : 100 % quads, aucune arete de bord, et comme la surface
			// reste fermee de genre 0, Σ(4 - val) = 8 par composante (Euler).
			const uint32 nG = M / 4u;
			const uint32 side = nG + 1u;
			const uint32 mute = MutationG2a();
			// (lot 8) Les leviers de mesure du cube (voies a et b), lus une fois.
			const uint32 nBands = BridgeBandsG2a(mute);
			const ArcG2a arcG2a = ReadArcG2a(mute);
			const bool pontHermite = PontHermite(mute);
			bool premierPont = true;
			for (uint32 p = 0u; p < nOs; ++p) {
				if (nEnfants[p] < 2u) {
					continue;
				}
				const NkR32Frame &rp = reps[p];
				NkVec3f c1; // (lot 3) le repere du cube, voir RepereCube
				NkVec3f c2;
				RepereCube(rp, nG, c1, c2);
				const NkVec3f J = Plus(rp.root, Times(rp.axe, rp.length));
				float32 a1 = 0.f;
				float32 b1 = 0.f;
				NkR32Section(doc.os[p], 1.f, a1, b1);
				// Ancien (lot 3 a 7) : const float32 R = 1.25f * 0.5f * (a1 + b1);
				const float32 R = 1.25f * JunctionHalfSection(doc, parent, nOs, p);
				(void)a1;
				(void)b1;
				bool occupee[6] = {false, false, false, false, false, false};
				for (uint32 t = 0u; t < (uint32)attaches.Size(); ++t) {
					if (attaches[t].noeud == p && attaches[t].face < 6) { // (lot 10) 6 : une greffe
						occupee[attaches[t].face] = true;
					}
				}
				// Les points du treillis (i, j, k) dans [0, n]^3, le long de (e1, e2, axe).
				NkVector<int32> treillis;
				treillis.Resize(side * side * side);
				for (uint32 t = 0u; t < side * side * side; ++t) {
					treillis[t] = -1;
				}
				// Le point (u, v) de la face f : f / 2 est l'axe fixe, f pair = cote n.
				auto PointFace = [&](uint32 f, uint32 u, uint32 v, uint32 &i, uint32 &j, uint32 &k) {
					uint32 c3[3] = {0u, 0u, 0u};
					const uint32 A = f / 2u;
					c3[A] = (f % 2u == 0u) ? nG : 0u;
					c3[(A + 1u) % 3u] = u;
					c3[(A + 2u) % 3u] = v;
					i = c3[0];
					j = c3[1];
					k = c3[2];
				};
				// (lot 3) LE BORD D'UNE FACE D'ENFANT TOURNE VERS L'AXE DE L'ENFANT. La face
				// suit le repere du PARENT ; l'enfant part de biais (colonne.1 : 31 degres),
				// le pont aussi, et le pli reste sur l'anneau ponte (68,9 degres apres le
				// lissage seul). Chaque sommet du bord d'une face occupee par un enfant
				// tourne, autour de J, de la rotation qui amene la normale de la face sur
				// l'axe de l'enfant ; un sommet commun a plusieurs faces occupees prend la
				// moyenne (la face du parent compte pour une rotation nulle).
				// Contre-epreuve : NK_G2A_MUTE=6 (ni rotation du bord, ni lissage).
				bool faceEnfant[6] = {false, false, false, false, false, false};
				NkVec3f axeEnfant[6] = {rp.axe, rp.axe, rp.axe, rp.axe, rp.axe, rp.axe};
				for (uint32 t = 0u; t < (uint32)attaches.Size(); ++t) {
					if (attaches[t].noeud == p && attaches[t].os != p && attaches[t].face < 6) {
						faceEnfant[attaches[t].face] = true;
						axeEnfant[attaches[t].face] = Unitaire(reps[attaches[t].os].axe);
					}
				}
				const NkVec3f faceNormal[6] = {c1, Times(c1, -1.f), c2, Times(c2, -1.f), rp.axe, Times(rp.axe, -1.f)};
				// (lot 4) ESSAYE ET RETIRE : LE RETRAIT DES FACES D'ENFANTS MINCES (rayon
				// R x rho sur la face d'un enfant mince, rho = 1,35 r_anneau / 0,75 R borne
				// a [0,6 ; 1], retour a R en demi-cosinus jusqu'a 150 deg). Le pont de
				// l'epaule devenait bon, mais le pli passait sur l'arete commune des faces
				// du parent et de l'epaule (89 deg au lezard) ; avec ou sans protection de
				// la face du parent, quadrupede 67 a 79 deg, lezard 72 a 89 deg. Retire.
				// ESSAYE ET RETIRE aussi : l'anneau de l'enfant tourne vers le plan du bord
				// (toute la rotation : les tubes passent a 88 deg).
				for (uint32 k = 0u; k <= nG; ++k) {
					for (uint32 j = 0u; j <= nG; ++j) {
						for (uint32 i = 0u; i <= nG; ++i) {
							const uint32 c3[3] = {i, j, k};
							const bool surface = i == 0u || i == nG || j == 0u || j == nG || k == 0u || k == nG;
							if (!surface) {
								continue;
							}
							// Strictement a l'interieur d'une face occupee : retire.
							bool retire = false;
							for (uint32 f = 0u; f < 6u; ++f) {
								const uint32 A = f / 2u;
								const uint32 val = (f % 2u == 0u) ? nG : 0u;
								const uint32 u = c3[(A + 1u) % 3u];
								const uint32 v = c3[(A + 2u) % 3u];
								if (occupee[f] && c3[A] == val && u > 0u && u < nG && v > 0u && v < nG) {
									retire = true;
								}
							}
							if (retire) {
								continue;
							}
							// (2i - n) / n : des coordonnees EXACTEMENT opposees de part et
							// d'autre du centre (le miroir l'exige ; 2i/n - 1 ne l'est pas).
							const float32 x = (float32)((int32)(2u * i) - (int32)nG) / (float32)nG;
							const float32 y = (float32)((int32)(2u * j) - (int32)nG) / (float32)nG;
							const float32 z = (float32)((int32)(2u * k) - (int32)nG) / (float32)nG;
							// (lot 3) ancienne ligne : Fois(rp.e1, x) + Fois(rp.e2, y) + Fois(rp.axe, z).
							const NkVec3f q = Plus(Plus(Times(c1, x), Times(c2, y)), Times(rp.axe, z));
							NkVec3f dir = Unitaire(q);
							// (lot 3, 1er essai, RETIRE) : seuls les sommets du bord d'une face
							// d'enfant tournaient (rotation entiere, moyenne aux aretes), les
							// faces voisines restaient fixes. Mesure : pli 167.6 deg au cou et
							// 6 aretes orientees parcourues deux fois (le bord passait par-dessus
							// la rangee voisine). Remplace par le champ doux ci-dessous.
							// (lot 3, 2e essai) Champ de rotation DOUX sur toute la sphere : la
							// face d'enfant (bord compris) tourne entierement vers l'axe de
							// l'enfant, puis le poids decroit LINEAIREMENT avec l'arc jusqu'a
							// 120 deg ; la pente (1 / 65 deg) reste sous 1 / angle, donc aucune
							// rangee ne passe par-dessus sa voisine. La face du parent est
							// protegee par le meme poids (1 - g_parent).
							if (mute != 6u) {
								const NkVec3f d0 = dir;
								float32 gPar = 0.f;
								for (uint32 f = 0u; f < 6u; ++f) {
									if (occupee[f] && !faceEnfant[f]) {
										const float32 g = ArcWeightsG2a(Scal(d0, faceNormal[f]), arcG2a);
										gPar = g > gPar ? g : gPar;
									}
								}
								NkVec3f depl = V3(0.f, 0.f, 0.f);
								bool rotated = false;
								for (uint32 f = 0u; f < 6u; ++f) {
									if (!faceEnfant[f]) {
										continue;
									}
									const NkVec3f nf = faceNormal[f];
									const NkVec3f ac = axeEnfant[f];
									float32 co = Scal(nf, ac);
									co = co > 1.f ? 1.f : (co < -1.f ? -1.f : co);
									const NkVec3f kx = Vect(nf, ac);
									const float32 si = Norme(kx);
									const float32 w = ArcWeightsG2a(Scal(d0, nf), arcG2a) * (1.f - gPar);
									if (si < 1e-6f || w <= 0.f) {
										continue;
									}
									const NkVec3f ku = Times(kx, 1.f / si);
									const float32 ang = w * math::NkAcos(co);
									const float32 cw = math::NkCos(ang);
									const float32 sw = math::NkSin(ang);
									const NkVec3f r = Plus(Plus(Times(d0, cw), Times(Vect(ku, d0), sw)),
														   Times(ku, Scal(ku, d0) * (1.f - cw)));
									depl = Plus(depl, Moins(r, d0));
									rotated = true;
								}
								if (rotated) {
									dir = Unitaire(Plus(d0, depl));
								}
							}
							NkR32VertexAddress address;
							address.os = (uint16)p;
							address.lieu = NkR32Place::NK_R32Place_Far_End;
							address.s = 1.f;
							address.a = 0.f;
							address.ring = 0;
							address.chain = chainNum;
							address.isLoop = 0u;
							treillis[(k * side + j) * side + i] = (int32)sommets.Size();
							PushVertex(sommets, verticesAddress, Plus(J, Times(dir, R)), dir, rp.axe, 0.5f, 1.f,
									   address);
						}
					}
				}
				auto Sommet = [&](uint32 f, uint32 u, uint32 v) -> uint32 {
					uint32 i = 0u;
					uint32 j = 0u;
					uint32 k = 0u;
					PointFace(f, u, v, i, j, k);
					return (uint32)treillis[(k * side + j) * side + i];
				};
				auto PushQuad = [&](uint32 q0, uint32 q1, uint32 q2, uint32 q3, uint32 os, NkR32Place lieu, float32 s) {
					boucles.PushBack(q0);
					boucles.PushBack(q1);
					boucles.PushBack(q2);
					boucles.PushBack(q3);
					begin.PushBack((uint32)boucles.Size());
					NkR32FaceAddress address;
					address.os = (uint16)os;
					address.lieu = lieu;
					address.s0 = s;
					address.s1 = s;
					address.a0 = 0.f;
					address.a1 = 1.f;
					out.adresses.PushBack(address);
				};
				// Les faces LIBRES : n x n quads ; le sens est MESURE (normale du quad
				// contre la direction sortante depuis J), pas deduit.
				for (uint32 f = 0u; f < 6u; ++f) {
					if (occupee[f]) {
						continue;
					}
					for (uint32 v = 0u; v < nG; ++v) {
						for (uint32 u = 0u; u < nG; ++u) {
							const uint32 q0 = Sommet(f, u, v);
							const uint32 q1 = Sommet(f, u + 1u, v);
							const uint32 q2 = Sommet(f, u + 1u, v + 1u);
							const uint32 q3 = Sommet(f, u, v + 1u);
							const NkVec3f p0 = sommets[q0].pos;
							const NkVec3f nq = Plus(Vect(Moins(sommets[q1].pos, p0), Moins(sommets[q2].pos, p0)),
													Vect(Moins(sommets[q2].pos, p0), Moins(sommets[q3].pos, p0)));
							const NkVec3f centre =
								Times(Plus(Plus(p0, sommets[q1].pos), Plus(sommets[q2].pos, sommets[q3].pos)), 0.25f);
							// Convention du tube : la normale main droite rentre (voir les capuchons).
							if (Scal(nq, Moins(centre, J)) <= 0.f) {
								PushQuad(q0, q1, q2, q3, p, NkR32Place::NK_R32Place_Far_End, 1.f);
							} else {
								PushQuad(q0, q3, q2, q1, p, NkR32Place::NK_R32Place_Far_End, 1.f);
							}
						}
					}
				}
				// Les PONTS : le bord de la face (M sommets) contre l'anneau de la branche.
				for (uint32 t = 0u; t < (uint32)attaches.Size(); ++t) {
					const NkCreatureAttachment &at = attaches[t];
					if (at.noeud != p || at.face >= 6) {
						continue; // (lot 10) une greffe se ponte en 5e
					}
					if (mute == 1u && premierPont) {
						premierPont = false;
						continue; // MUTATION 1 : un trou
					}
					premierPont = false;
					const uint32 f = (uint32)at.face;
					NkVector<uint32> edge;
					edge.Resize(M);
					for (uint32 q = 0u; q < M; ++q) {
						uint32 u = 0u;
						uint32 v = 0u;
						if (q < nG) {
							u = q;
						} else if (q < 2u * nG) {
							u = nG;
							v = q - nG;
						} else if (q < 3u * nG) {
							u = nG - (q - 2u * nG);
							v = nG;
						} else {
							v = nG - (q - 3u * nG);
						}
						edge[q] = Sommet(f, u, v);
					}
					// L'anneau tourne dans le sens direct autour de l'axe de SON os
					// (e2 = axe x e1) ; le bord est remis dans le meme sens (normale de
					// Newell), puis decale pour que chaque sommet de l'anneau ait le sommet
					// du bord le plus proche (la somme des carres la plus petite).
					const NkVec3f d = reps[at.os].axe;
					NkVec3f newell = V3(0.f, 0.f, 0.f);
					for (uint32 q = 0u; q < M; ++q) {
						newell = Plus(newell,
									  Vect(Moins(sommets[edge[q]].pos, J), Moins(sommets[edge[(q + 1u) % M]].pos, J)));
					}
					if (Scal(newell, d) < 0.f && mute != 2u) {
						for (uint32 q = 0u; q < M / 2u; ++q) {
							const uint32 tmp = edge[q];
							edge[q] = edge[M - 1u - q];
							edge[M - 1u - q] = tmp;
						}
					}
					// (lot 9, cause 3) L'ANNEAU 0 D'UN ENFANT PLAT (section de rapport > 2,
					// l'oreille : 4,1) pose sur un CERCLE de son rayon moyen, autour de son
					// centre et dans son plan : le pont part d'un rond, pas d'une ellipse
					// plate pincee contre un bord carre. Levier NK_G2A_ANNEAU0_ROND=1 (=2..9 : une
					// part 0,2 a 0,9 du rond). MESURE (lot 9) : nuque 63,9 -> 94,9 (tout rond : le pli
					// passe entre l'anneau 0 rond et l'anneau 1 plat), 69,3 (moitie), 62,2 (0,3) ;
					// cible 35,3 non tenue : ETEINT.
					if (at.face != 5 && RoundZeroRing(mute)) {
						float32 sa = 0.f;
						float32 sb = 0.f;
						NkR32Section(doc.os[at.os], verticesAddress[at.premier].s, sa, sb);
						const float32 grand = sa > sb ? sa : sb;
						const float32 small = sa > sb ? sb : sa;
						if (small > 0.f && grand > 2.f * small) {
							const NkVec3f dn = Unitaire(d);
							NkVec3f c0 = V3(0.f, 0.f, 0.f);
							for (uint32 q = 0u; q < M; ++q) {
								c0 = Plus(c0, sommets[at.premier + q].pos);
							}
							c0 = Times(c0, 1.f / (float32)M);
							float32 rMoy = 0.f;
							for (uint32 q = 0u; q < M; ++q) {
								const NkVec3f w = Moins(sommets[at.premier + q].pos, c0);
								rMoy += Norme(Moins(w, Times(dn, Scal(w, dn))));
							}
							rMoy /= (float32)M;
							for (uint32 q = 0u; q < M; ++q) {
								const NkVec3f w = Moins(sommets[at.premier + q].pos, c0);
								const NkVec3f ax = Times(dn, Scal(w, dn));
								const NkVec3f ra = Moins(w, ax);
								const float32 nr = Norme(ra);
								if (nr > 1e-9f) {
									// alpha : la part du rond (NK_G2A_ANNEAU0_ROND=1 : tout ; =2..9 : 0,2 a 0,9).
									const float32 alpha = RoundZeroRingShare();
									sommets[at.premier + q].pos =
										Plus(Plus(c0, ax), Times(ra, (1.f - alpha) + alpha * rMoy / nr));
								}
							}
						}
					}
					uint32 offset = 0u;
					float32 best = 1e30f;
					for (uint32 o = 0u; o < M && mute != 2u; ++o) {
						float32 sum = 0.f;
						for (uint32 q = 0u; q < M; ++q) {
							const NkVec3f e = Moins(sommets[at.premier + q].pos, sommets[edge[(q + o) % M]].pos);
							sum += Scal(e, e);
						}
						if (sum < best) {
							best = sum;
							offset = o;
						}
					}
					const bool isParent = (at.face == 5);
					const float32 sRing = verticesAddress[at.premier].s;
					// Le sens du pont, MESURE sur le premier quad : sa normale contre la
					// direction radiale (depuis la droite J + l d) ; tout le pont suit.
					const uint32 r0 = at.premier;
					const uint32 r1 = at.premier + 1u;
					const uint32 c0 = edge[offset % M];
					const uint32 c1 = edge[(1u + offset) % M];
					const uint32 e0 = isParent ? r0 : c0;
					const uint32 e1 = isParent ? c0 : r0;
					const uint32 e2 = isParent ? c1 : r1;
					const uint32 e3 = isParent ? r1 : c1;
					const NkVec3f p0 = sommets[e0].pos;
					const NkVec3f nq = Plus(Vect(Moins(sommets[e1].pos, p0), Moins(sommets[e2].pos, p0)),
											Vect(Moins(sommets[e2].pos, p0), Moins(sommets[e3].pos, p0)));
					const NkVec3f centre =
						Times(Plus(Plus(p0, sommets[e1].pos), Plus(sommets[e2].pos, sommets[e3].pos)), 0.25f);
					const NkVec3f rel = Moins(centre, J);
					const NkVec3f radial = Moins(rel, Times(d, Scal(rel, d)));
					// Convention du tube : la normale main droite rentre (vers la droite J + l d).
					const bool inverse = Scal(nq, radial) > 0.f;
					// (lot 4) UN ANNEAU INTERMEDIAIRE DANS LE PONT. Mesure : entre deux faces
					// occupees VOISINES (le parent et une epaule), le chemin de surface d'un
					// anneau a l'autre n'a que 3 sommets (anneau, bord commun, anneau) pour
					// tourner d'environ 90 degres : 30 degres au mieux, au-dessus de la cible
					// du lezard (22,6 + 5). Le pont a deux bandes : anneau -> milieu -> bord,
					// le milieu est un sommet de JONCTION (os porteur, lieu fin, lisse avec
					// le cube) pose a mi-chemin. Contre-epreuve : NK_G2A_MUTE=8 (une bande).
					// Ancien pont : une bande, quad (anneau q, bord q, bord q+1, anneau q+1).
					// (lot 8, voie a) K bandes (nBands) : les K - 1 anneaux intermediaires
					// sur la courbe (A, C, B) a t = i / K. Ancien (lot 4) : 2 bandes, le seul
					// milieu a t = 1/2 :
					//   const bool twoBands = (mute != 8u);
					// (lot 9, cause 2) Un MEMBRE (a plus de 45 deg de l'axe du porteur) peut avoir
					// 3 bandes : NK_G2A_BANDES_MEMBRES=1 (levier de mesure ; NK_G2A_MUTE=9 l'eteint).
					// MESURE (lot 9) : anneau 0 du lezard 41,9, garrot quadrupede 56,9, nuque 86,3.
					// Seul K = 3 PARTOUT avec la sortie a 75 % tient l'anneau 0 du lezard (25,5 <=
					// 27,6), mais le garrot passe a 58,5 et la nuque a 90,4 : ETEINT.
					const bool membrePont = !isParent && Scal(Unitaire(d), Unitaire(rp.axe)) < 0.7071f;
					const uint32 kPont = (membrePont && LimbBands(mute)) ? 3u : nBands;
					const bool twoBands = (kPont >= 2u);
					uint32 firstMiddle = 0u;
					if (twoBands) {
						firstMiddle = (uint32)sommets.Size();
						for (uint32 i = 1u; i < kPont; ++i) {
							for (uint32 q = 0u; q < M; ++q) {
								const NkVec3f pa = sommets[at.premier + q].pos;
								const NkVec3f pb = sommets[edge[(q + offset) % M]].pos;
								// Le milieu d'une courbe de Bezier (A, C, B) : C prolonge le TUBE
								// depuis l'anneau A vers J jusqu'au niveau du bord B, pour que la
								// bande anneau -> milieu continue le tube (le milieu de la corde,
								// essaye d'abord, laissait le pli sur l'anneau : 82,1 deg au lezard ;
								// un lissage de Laplace garde une corde droite).
								const NkVec3f u = isParent ? d : Times(d, -1.f);
								const float32 g = Scal(Moins(pb, pa), u);
								const NkVec3f pc = Plus(pa, Times(u, g > 0.f ? g : 0.f));
								// Ancien : const NkVec3f pm = Fois(Plus(pa, pb), 0.5f);
								// Ancien (lot 4, t = 1/2) :
								//   pm = Plus(Plus(Fois(pa, 0.25f), Fois(pc, 0.5f)), Fois(pb, 0.25f));
								const float32 tb = (float32)i / (float32)kPont;
								NkVec3f pm =
									Plus(Plus(Times(pa, (1.f - tb) * (1.f - tb)), Times(pc, 2.f * tb * (1.f - tb))),
										 Times(pb, tb * tb));
								if (pontHermite) {
									const float32 L = Norme(Moins(pb, pa));
									const NkVec3f nB = Unitaire(Moins(pb, J));
									NkVec3f tB = Moins(pa, pb);
									tB = Moins(tB, Times(nB, Scal(tB, nB)));
									const float32 ntB = Norme(tB);
									tB = ntB > 1e-9f ? Times(tB, 1.f / ntB) : V3(0.f, 0.f, 0.f);
									const NkVec3f h1 = Plus(pa, Times(u, L / 3.f));
									const NkVec3f h2 = Plus(pb, Times(tB, L / 3.f));
									const float32 s0 = 1.f - tb;
									pm = Plus(Plus(Times(pa, s0 * s0 * s0), Times(h1, 3.f * s0 * s0 * tb)),
											  Plus(Times(h2, 3.f * s0 * tb * tb), Times(pb, tb * tb * tb)));
								}
								NkR32VertexAddress addressM;
								addressM.os = (uint16)p;
								addressM.lieu = NkR32Place::NK_R32Place_Far_End;
								addressM.s = 1.f;
								addressM.a = 0.f;
								addressM.ring = 0;
								addressM.chain = chainNum;
								addressM.isLoop = 0u;
								PushVertex(sommets, verticesAddress, pm, Unitaire(Moins(pm, J)), d, 0.5f, 1.f,
										   addressM);
							}
						}
					}
					for (uint32 q = 0u; q < M; ++q) {
						const uint32 a0 = at.premier + q;
						const uint32 a1q = at.premier + (q + 1u) % M;
						const uint32 b0 = edge[(q + offset) % M];
						const uint32 b1q = edge[(q + 1u + offset) % M];
						if (twoBands) {
							// Bande 1 : anneau -> milieu ; bande 2 : milieu -> bord (meme
							// convention que la bande unique, le milieu jouant le bord puis
							// l'anneau). (lot 8) Bande b : niveau b -> niveau b + 1, le
							// niveau 0 est l'anneau, le niveau K le bord.
							for (uint32 band = 0u; band < kPont; ++band) {
								const uint32 m0 = firstMiddle + (band == 0u ? 0u : (band - 1u) * M) + q;
								const uint32 m1 = firstMiddle + (band == 0u ? 0u : (band - 1u) * M) + (q + 1u) % M;
								const uint32 n0 = firstMiddle + band * M + q;
								const uint32 n1 = firstMiddle + band * M + (q + 1u) % M;
								const bool last = (band + 1u == kPont);
								const uint32 x0 = band == 0u ? a0 : m0;
								const uint32 x1 = band == 0u ? a1q : m1;
								const uint32 y0 = last ? b0 : n0;
								const uint32 y1 = last ? b1q : n1;
								uint32 v0 = isParent ? x0 : y0;
								uint32 v1 = isParent ? y0 : x0;
								uint32 v2 = isParent ? y1 : x1;
								uint32 v3 = isParent ? x1 : y1;
								if (inverse) {
									const uint32 tmp = v1;
									v1 = v3;
									v3 = tmp;
								}
								PushQuad(v0, v1, v2, v3, at.os, NkR32Place::NK_R32Place_Tube, sRing);
							}
							continue;
						}
						// Convention du tube : (k, j) (k+1, j) (k+1, j+1) (k, j+1), k avant k+1
						// le long de la chaine : le parent finit sur le bord, l'enfant en part.
						uint32 w0 = isParent ? a0 : b0;
						uint32 w1 = isParent ? b0 : a0;
						uint32 w2 = isParent ? b1q : a1q;
						uint32 w3 = isParent ? a1q : b1q;
						if (inverse) {
							const uint32 tmp = w1;
							w1 = w3;
							w3 = tmp;
						}
						PushQuad(w0, w1, w2, w3, at.os, NkR32Place::NK_R32Place_Tube, sRing);
					}
				}
				++chainNum;
			}

			// ── 5e. LES GREFFES (lot 10, levier NK_G2A_GREFFE, ETEINT par defaut) ──────
			// Un petit enfant pousse depuis la peau de son parent : on retire un carre de
			// n x n quads (n = M/4 : son bord a M sommets, comme l'anneau) du tube du
			// parent, centre la ou l'axe de l'enfant sort, puis on ponte ce bord a l'anneau 0
			// de l'enfant en K bandes (NK_G2A_GREFFE_BANDES, 3 par defaut) sur une Bezier
			// cubique : tangente de la surface au bord, tangente de l'os a l'anneau. Les
			// sommets du pont sont adresses au PARENT (lieu fin) : l'instrument les juge
			// comme une jonction, nommee par le parent.
			{
				uint32 kGreffe = 3u;
				if (const char *eb = env::GetEnvVar("NK_G2A_GREFFE_BANDES")) {
					if (eb[0] >= '1' && eb[0] <= '9') {
						kGreffe = (uint32)(eb[0] - '0');
					}
				}
				// Le carre devient un RECTANGLE nR x nJ (nR anneaux, nJ pas d'angle, 2 (nR + nJ) = M) :
				// mesure, deux oreilles a 60 deg l'une de l'autre se chevauchent avec un carre 3 x 3
				// (90 deg chacun) au quadrupede (M = 12). NK_G2A_GREFFE_LARGEUR=<nJ> (2 par defaut).
				uint32 nJ = 2u;
				if (const char *el = env::GetEnvVar("NK_G2A_GREFFE_LARGEUR")) {
					if (el[0] >= '1' && el[0] <= '9') {
						nJ = (uint32)(el[0] - '0');
					}
				}
				if (nJ >= M / 2u) {
					nJ = M / 2u - 1u;
				}
				const uint32 nR = M / 2u - nJ;
				const uint32 nP = nR; // la parite (nR et nJ ont la meme, M / 2 pair ou non)
				NkVector<uint8> faceRetiree;
				faceRetiree.Resize((uint32)begin.Size() - 1u);
				for (uint32 f = 0u; f + 1u < (uint32)begin.Size(); ++f) {
					faceRetiree[f] = 0u;
				}
				bool aGreffe = false;
				for (uint32 t = 0u; t < (uint32)attaches.Size(); ++t) {
					const NkCreatureAttachment at = attaches[t];
					if (at.face != 6) {
						continue;
					}
					aGreffe = true;
					const uint32 c = at.os;
					const uint32 p = at.noeud;
					const NkR32Frame &rp = reps[p];
					const NkVec3f Jg = Plus(rp.root, Times(rp.axe, rp.length));
					const NkVec3f dg = Unitaire(reps[c].axe);
					float32 sa = 0.f;
					float32 sb = 0.f;
					NkR32Section(doc.os[p], 1.f, sa, sb);
					const float32 portee = 1.5f * (sa > sb ? sa : sb);
					// La chaine du parent (celle de ses anneaux de tube).
					int32 chainP = -1;
					for (uint32 v = 0u; v < (uint32)verticesAddress.Size() && chainP < 0; ++v) {
						if (verticesAddress[v].os == p && verticesAddress[v].lieu == NkR32Place::NK_R32Place_Tube) {
							chainP = (int32)verticesAddress[v].chain;
						}
					}
					// Le centre du carre : n impair, la FACE du tube la mieux alignee sur l'axe
					// de l'enfant (depuis J) ; n pair, le SOMMET le mieux aligne.
					int32 kC = -1;
					int32 jC = -1;
					uint32 premierC = 0u;
					float32 bestAlign = -2.f;
					const uint32 nFacesBefore = (uint32)begin.Size() - 1u;
					if ((nP & 1u) == 1u) {
						for (uint32 f = 0u; f < nFacesBefore; ++f) {
							const uint32 d0 = begin[f];
							if (begin[f + 1u] - d0 != 4u) {
								continue;
							}
							bool tube = true;
							NkVec3f ctr = V3(0.f, 0.f, 0.f);
							int32 kMin = 1 << 30;
							for (uint32 k = 0u; k < 4u; ++k) {
								const NkR32VertexAddress &a = verticesAddress[boucles[d0 + k]];
								tube = tube && a.lieu == NkR32Place::NK_R32Place_Tube && (int32)a.chain == chainP;
								ctr = Plus(ctr, sommets[boucles[d0 + k]].pos);
								kMin = a.ring < kMin ? a.ring : kMin;
							}
							if (!tube) {
								continue;
							}
							ctr = Times(ctr, 0.25f);
							const NkVec3f rel = Moins(ctr, Jg);
							const float32 l = Norme(rel);
							if (l < 1e-6f || l > portee) {
								continue;
							}
							const float32 al = Scal(rel, dg) / l;
							if (al > bestAlign) {
								bestAlign = al;
								// j : le plus petit des deux indices d'angle du quad (avec le tour).
								uint32 js[4];
								uint32 vk = 0u;
								for (uint32 k = 0u; k < 4u; ++k) {
									const uint32 v = boucles[d0 + k];
									js[k] = (uint32)(verticesAddress[v].a * (float32)M + 0.5f) % M;
									if (verticesAddress[v].ring == kMin) {
										vk = v;
									}
								}
								uint32 jMin = js[0];
								for (uint32 k = 1u; k < 4u; ++k) {
									const uint32 j = js[k];
									// j est le debut si j + 1 (mod M) est aussi un indice du quad.
									bool next = false;
									for (uint32 m2 = 0u; m2 < 4u; ++m2) {
										next = next || js[m2] == (j + 1u) % M;
									}
									bool nextMin = false;
									for (uint32 m2 = 0u; m2 < 4u; ++m2) {
										nextMin = nextMin || js[m2] == (jMin + 1u) % M;
									}
									if (next && (!nextMin || j == jMin)) {
										jMin = j;
									}
								}
								kC = kMin;
								jC = (int32)jMin;
								premierC = vk - (uint32)(verticesAddress[vk].a * (float32)M + 0.5f) % M;
							}
						}
					} else {
						for (uint32 v = 0u; v < (uint32)verticesAddress.Size(); ++v) {
							const NkR32VertexAddress &a = verticesAddress[v];
							if (a.lieu != NkR32Place::NK_R32Place_Tube || (int32)a.chain != chainP) {
								continue;
							}
							const NkVec3f rel = Moins(sommets[v].pos, Jg);
							const float32 l = Norme(rel);
							if (l < 1e-6f || l > portee) {
								continue;
							}
							const float32 al = Scal(rel, dg) / l;
							if (al > bestAlign) {
								bestAlign = al;
								kC = a.ring;
								jC = (int32)((uint32)(a.a * (float32)M + 0.5f) % M);
								premierC = v - (uint32)jC;
							}
						}
					}
					if (kC < 0) {
						Dire(pourquoi, cap, "la greffe `%s` ne trouve pas la peau de `%s` sous son axe", doc.os[c].name,
							 doc.os[p].name);
						return false;
					}
					const int32 k0 = kC - (int32)((nR & 1u) == 1u ? (nR - 1u) / 2u : nR / 2u);
					const int32 j0 = jC - (int32)((nJ & 1u) == 1u ? (nJ - 1u) / 2u : nJ / 2u);
					auto Sommet = [&](int32 k, int32 j) -> uint32 {
						const int32 jj = ((j % (int32)M) + (int32)M) % (int32)M;
						return (uint32)((int32)premierC + (k - kC) * (int32)M + jj);
					};
					for (int32 k = k0; k <= k0 + (int32)nR; ++k) {
						const int32 v = (int32)premierC + (k - kC) * (int32)M;
						if (v < 0 || v >= (int32)verticesAddress.Size() || verticesAddress[(uint32)v].ring != k ||
							(int32)verticesAddress[(uint32)v].chain != chainP ||
							verticesAddress[(uint32)v].lieu != NkR32Place::NK_R32Place_Tube) {
							Dire(pourquoi, cap, "la greffe `%s` : le rectangle de %u x %u quads sort du tube de `%s`",
								 doc.os[c].name, nR, nJ, doc.os[p].name);
							return false;
						}
					}
					// Les sommets du carre, puis ses faces retirees (toutes leurs aretes dedans).
					NkVector<uint8> inSquare;
					inSquare.Resize((uint32)sommets.Size());
					for (uint32 v = 0u; v < (uint32)sommets.Size(); ++v) {
						inSquare[v] = 0u;
					}
					for (int32 k = k0; k <= k0 + (int32)nR; ++k) {
						for (int32 j = j0; j <= j0 + (int32)nJ; ++j) {
							inSquare[Sommet(k, j)] = 1u;
						}
					}
					for (uint32 f = 0u; f < nFacesBefore; ++f) {
						const uint32 d0 = begin[f];
						const uint32 nf = begin[f + 1u] - d0;
						bool all = nf == 4u;
						for (uint32 k = 0u; k < nf && all; ++k) {
							all = inSquare[boucles[d0 + k]] != 0u;
						}
						if (all) {
							faceRetiree[f] = 1u;
						}
					}
					// Le bord : M sommets, dans l'ordre du tour.
					NkVector<uint32> edge;
					for (int32 j = j0; j < j0 + (int32)nJ; ++j) {
						edge.PushBack(Sommet(k0, j));
					}
					for (int32 k = k0; k < k0 + (int32)nR; ++k) {
						edge.PushBack(Sommet(k, j0 + (int32)nJ));
					}
					for (int32 j = j0 + (int32)nJ; j > j0; --j) {
						edge.PushBack(Sommet(k0 + (int32)nR, j));
					}
					for (int32 k = k0 + (int32)nR; k > k0; --k) {
						edge.PushBack(Sommet(k, j0));
					}
					// Meme sens que l'anneau (Newell autour de J contre l'axe de l'enfant), puis
					// le decalage de la plus petite somme des carres (comme un pont de cube).
					NkVec3f newell = V3(0.f, 0.f, 0.f);
					for (uint32 q = 0u; q < M; ++q) {
						newell = Plus(
							newell, Vect(Moins(sommets[edge[q]].pos, Jg), Moins(sommets[edge[(q + 1u) % M]].pos, Jg)));
					}
					if (Scal(newell, dg) < 0.f) {
						for (uint32 q = 0u; q < M / 2u; ++q) {
							const uint32 tmp = edge[q];
							edge[q] = edge[M - 1u - q];
							edge[M - 1u - q] = tmp;
						}
					}
					uint32 offset = 0u;
					float32 best = 1e30f;
					for (uint32 o = 0u; o < M; ++o) {
						float32 sum = 0.f;
						for (uint32 q = 0u; q < M; ++q) {
							const NkVec3f e = Moins(sommets[at.premier + q].pos, sommets[edge[(q + o) % M]].pos);
							sum += Scal(e, e);
						}
						if (sum < best) {
							best = sum;
							offset = o;
						}
					}
					const float32 sRing = verticesAddress[at.premier].s;
					// Les K - 1 anneaux du pont.
					const uint32 firstMiddle = (uint32)sommets.Size();
					for (uint32 i = 1u; i < kGreffe; ++i) {
						const float32 tb = (float32)i / (float32)kGreffe;
						for (uint32 q = 0u; q < M; ++q) {
							const NkVec3f pa = sommets[at.premier + q].pos;
							const uint32 vb = edge[(q + offset) % M];
							const NkVec3f pb = sommets[vb].pos;
							const NkVec3f u = Times(dg, -1.f);
							const float32 L = Norme(Moins(pb, pa));
							NkVec3f nB = Unitaire(sommets[vb].normal);
							if (Scal(nB, Moins(pb, Jg)) < 0.f) {
								nB = Times(nB, -1.f);
							}
							NkVec3f tB = Moins(pa, pb);
							tB = Moins(tB, Times(nB, Scal(tB, nB)));
							const float32 ntB = Norme(tB);
							tB = ntB > 1e-9f ? Times(tB, 1.f / ntB) : V3(0.f, 0.f, 0.f);
							const NkVec3f h1 = Plus(pa, Times(u, L / 3.f));
							const NkVec3f h2 = Plus(pb, Times(tB, L / 3.f));
							const float32 s0 = 1.f - tb;
							const NkVec3f pm = Plus(Plus(Times(pa, s0 * s0 * s0), Times(h1, 3.f * s0 * s0 * tb)),
													Plus(Times(h2, 3.f * s0 * tb * tb), Times(pb, tb * tb * tb)));
							NkR32VertexAddress addressM;
							addressM.os = (uint16)p;
							addressM.lieu = NkR32Place::NK_R32Place_Far_End;
							addressM.s = 1.f;
							addressM.a = 0.f;
							addressM.ring = 0;
							addressM.chain = at.chain;
							addressM.isLoop = 0u;
							PushVertex(sommets, verticesAddress, pm, Unitaire(Moins(pm, Jg)), dg, 0.5f, 1.f, addressM);
						}
					}
					// Le sens du pont, MESURE sur le premier quad (comme un pont de cube, enfant).
					const NkVec3f p0 = sommets[edge[offset % M]].pos;
					const NkVec3f q1 = sommets[at.premier].pos;
					const NkVec3f q2 = sommets[at.premier + 1u].pos;
					const NkVec3f q3 = sommets[edge[(1u + offset) % M]].pos;
					const NkVec3f nq = Plus(Vect(Moins(q1, p0), Moins(q2, p0)), Vect(Moins(q2, p0), Moins(q3, p0)));
					const NkVec3f ctrQ = Times(Plus(Plus(p0, q1), Plus(q2, q3)), 0.25f);
					const NkVec3f relQ = Moins(ctrQ, Jg);
					const NkVec3f radQ = Moins(relQ, Times(dg, Scal(relQ, dg)));
					const bool inverse = Scal(nq, radQ) > 0.f;
					for (uint32 q = 0u; q < M; ++q) {
						for (uint32 band = 0u; band < kGreffe; ++band) {
							const uint32 x0 = band == 0u ? at.premier + q : firstMiddle + (band - 1u) * M + q;
							const uint32 x1 =
								band == 0u ? at.premier + (q + 1u) % M : firstMiddle + (band - 1u) * M + (q + 1u) % M;
							const bool last = (band + 1u == kGreffe);
							const uint32 y0 = last ? edge[(q + offset) % M] : firstMiddle + band * M + q;
							const uint32 y1 =
								last ? edge[(q + 1u + offset) % M] : firstMiddle + band * M + (q + 1u) % M;
							uint32 v0 = y0;
							uint32 v1 = x0;
							uint32 v2 = x1;
							uint32 v3 = y1;
							if (inverse) {
								const uint32 tmp = v1;
								v1 = v3;
								v3 = tmp;
							}
							boucles.PushBack(v0);
							boucles.PushBack(v1);
							boucles.PushBack(v2);
							boucles.PushBack(v3);
							begin.PushBack((uint32)boucles.Size());
							NkR32FaceAddress addressF;
							addressF.os = (uint16)c;
							addressF.lieu = NkR32Place::NK_R32Place_Tube;
							addressF.s0 = sRing;
							addressF.s1 = sRing;
							addressF.a0 = 0.f;
							addressF.a1 = 1.f;
							out.adresses.PushBack(addressF);
							faceRetiree.PushBack(0u);
						}
					}
				}
				// Les faces des carres retirees (les trois tableaux paralleles, dans l'ordre).
				if (aGreffe) {
					NkVector<uint32> boucles2;
					NkVector<uint32> begin2;
					NkVector<NkR32FaceAddress> adresses2;
					begin2.PushBack(0u);
					for (uint32 f = 0u; f + 1u < (uint32)begin.Size(); ++f) {
						if (faceRetiree[f]) {
							continue;
						}
						for (uint32 k = begin[f]; k < begin[f + 1u]; ++k) {
							boucles2.PushBack(boucles[k]);
						}
						begin2.PushBack((uint32)boucles2.Size());
						adresses2.PushBack(out.adresses[f]);
					}
					boucles = boucles2;
					begin = begin2;
					out.adresses = adresses2;
				}
			}

			// ── 5c. LE LISSAGE DES JONCTIONS (lot 3, 23/12) ──────────────────
			// La sphere du cube et le dernier anneau des branches font des facettes et,
			// de profil, une encoche entre le cou et le corps (pli mesure : 125,7 degres
			// entre deux faces voisines d'une jonction, contre 30,3 dans les tubes).
			// Lissage de TAUBIN (lambda 0,5 puis mu -0,53, 20 fois) des SEULS sommets des
			// cubes ; les anneaux des branches restent FIXES (ils portent les adresses,
			// les boucles de pli et les muscles). Taubin plutot que Laplace : Laplace seul
			// retrecit la jonction (le mu negatif rend le volume). Jacobi (on calcule
			// toutes les moyennes, puis on deplace) : l'ordre des sommets ne compte pas,
			// la symetrie est gardee. Contre-epreuve : NK_G2A_MUTE=6 (pas de lissage).
			if (premierSommetCube < (uint32)sommets.Size() && mute != 6u) {
				const uint32 nCube = (uint32)sommets.Size() - premierSommetCube;
				// (15:47) Les cubes seuls : 125,7 -> 68,9 degres ; le pli restant est SUR
				// l'anneau ponte (fixe), entre le pont et le tube : la face +axe suit l'axe
				// du PARENT, l'enfant part a 31 degres (colonne.1), le pont est de biais.
				// ESSAYE ET RETIRE (15:48) : lisser AUSSI l'anneau ponte (tout sommet d'une
				// face qui touche un cube). Mesure : jonctions 63,0 degres, mais le pli des
				// TUBES passe de 30,3 a 38,1 (le coude glisse d'un anneau) et la survie R32
				// du cou et du ventre rougit (les anneaux pontes bougent avec l'os). Le pli
				// se deplace, il ne disparait pas : la vraie cause est la face du cube qui
				// ne suit pas l'axe de l'enfant (a traiter dans le pont, pas au lissage).
				// Le code essaye : mobile[v] = 1 pour tout sommet d'une face dont un sommet
				// est >= premierSommetCube.
				NkVector<uint8> mobile;
				mobile.Resize((uint32)sommets.Size());
				for (uint32 v = 0u; v < (uint32)sommets.Size(); ++v) {
					mobile[v] = v >= premierSommetCube ? (uint8)1u : (uint8)0u;
				}
				// (lot 4) les anneaux intermediaires des ponts sont lisses avec le cube.
				// ESSAYE ET RETIRE : les garder fixes sur leur courbe de Bezier (quadrupede
				// 67,8 deg, lezard 66,8, muscle 98,9, contre 59,5 / 72,0 / 64,2 lisses).
				// Les voisins de chaque sommet de cube (aretes des faces), sans doublon.
				(void)nCube;
				const uint32 nAll = (uint32)sommets.Size();
				NkVector<uint32> neighbors;
				NkVector<uint32> nNeighbors;
				const uint32 VMAX = 8u;
				neighbors.Resize(nAll * VMAX);
				nNeighbors.Resize(nAll);
				for (uint32 i = 0u; i < nAll; ++i) {
					nNeighbors[i] = 0u;
				}
				const uint32 nPoly = (uint32)begin.Size() - 1u;
				for (uint32 f = 0u; f < nPoly; ++f) {
					const uint32 d0 = begin[f];
					const uint32 n = begin[f + 1u] - d0;
					for (uint32 k = 0u; k < n; ++k) {
						const uint32 a = boucles[d0 + k];
						const uint32 b = boucles[d0 + (k + 1u) % n];
						for (uint32 sens = 0u; sens < 2u; ++sens) {
							const uint32 x = sens == 0u ? a : b;
							const uint32 y = sens == 0u ? b : a;
							if (!mobile[x]) {
								continue;
							}
							const uint32 ix = x;
							bool already = false;
							for (uint32 t = 0u; t < nNeighbors[ix]; ++t) {
								already = already || neighbors[ix * VMAX + t] == y;
							}
							if (!already && nNeighbors[ix] < VMAX) {
								neighbors[ix * VMAX + nNeighbors[ix]] = y;
								++nNeighbors[ix];
							}
						}
					}
				}
				NkVector<NkVec3f> fresh;
				fresh.Resize(nAll);
				for (uint32 it = 0u; it < 40u; ++it) {
					const float32 f = (it & 1u) == 0u ? 0.5f : -0.53f;
					for (uint32 i = 0u; i < nAll; ++i) {
						const NkVec3f p = sommets[i].pos;
						fresh[i] = p;
						if (!mobile[i] || nNeighbors[i] == 0u) {
							continue;
						}
						NkVec3f moy = V3(0.f, 0.f, 0.f);
						for (uint32 t = 0u; t < nNeighbors[i]; ++t) {
							moy = Plus(moy, sommets[neighbors[i * VMAX + t]].pos);
						}
						moy = Times(moy, 1.f / (float32)nNeighbors[i]);
						fresh[i] = Plus(p, Times(Moins(moy, p), f));
					}
					for (uint32 i = 0u; i < nAll; ++i) {
						sommets[i].pos = fresh[i];
					}
				}
			}

			// ── 5c-bis. LE LISSAGE C1 (lot 11, levier NK_G2A_LISSE_C1=<passes>, ETEINT) ──
			// Le Taubin de 5c est une membrane : la tangente au bord (l'anneau 0, fixe) est
			// libre, d'ou le pli SUR l'anneau 0 (lots 3 et 9). Ici le lissage BI-LAPLACIEN de
			// Kobbelt : U(x) = moyenne des voisins - x, et l'on annule U(U(x)) aux sommets
			// mobiles (cube et ponts, ceux du Taubin). U a l'anneau 0 fait intervenir l'anneau 1 :
			// le pont part dans la tangente du tube. Jacobi amorti (0,5), mise a jour
			// x -= 0,5 U²(x) / nu, nu = 1 + (1/n) somme 1/n_j : l'ordre ne compte pas, la
			// symetrie est gardee. Contre-epreuve : levier eteint, ou NK_G2A_MUTE=9.
			const uint32 passesC1 = PassesLisseC1(mute);
			if (premierSommetCube < (uint32)sommets.Size() && passesC1 > 0u) {
				const uint32 nAll = (uint32)sommets.Size();
				const uint32 VMAX = 8u;
				NkVector<uint32> neighbors;
				NkVector<uint32> nNeighbors;
				neighbors.Resize(nAll * VMAX);
				nNeighbors.Resize(nAll);
				for (uint32 i = 0u; i < nAll; ++i) {
					nNeighbors[i] = 0u;
				}
				const uint32 nPoly = (uint32)begin.Size() - 1u;
				for (uint32 f = 0u; f < nPoly; ++f) {
					const uint32 d0 = begin[f];
					const uint32 n = begin[f + 1u] - d0;
					for (uint32 k = 0u; k < n; ++k) {
						const uint32 a = boucles[d0 + k];
						const uint32 b = boucles[d0 + (k + 1u) % n];
						for (uint32 sens = 0u; sens < 2u; ++sens) {
							const uint32 x = sens == 0u ? a : b;
							const uint32 y = sens == 0u ? b : a;
							bool already = false;
							for (uint32 t = 0u; t < nNeighbors[x]; ++t) {
								already = already || neighbors[x * VMAX + t] == y;
							}
							if (!already && nNeighbors[x] < VMAX) {
								neighbors[x * VMAX + nNeighbors[x]] = y;
								++nNeighbors[x];
							}
						}
					}
				}
				NkVector<NkVec3f> u;
				NkVector<NkVec3f> fresh;
				u.Resize(nAll);
				fresh.Resize(nAll);
				for (uint32 it = 0u; it < passesC1; ++it) {
					for (uint32 i = 0u; i < nAll; ++i) {
						u[i] = V3(0.f, 0.f, 0.f);
						if (nNeighbors[i] == 0u) {
							continue;
						}
						NkVec3f moy = V3(0.f, 0.f, 0.f);
						for (uint32 t = 0u; t < nNeighbors[i]; ++t) {
							moy = Plus(moy, sommets[neighbors[i * VMAX + t]].pos);
						}
						u[i] = Moins(Times(moy, 1.f / (float32)nNeighbors[i]), sommets[i].pos);
					}
					for (uint32 i = 0u; i < nAll; ++i) {
						fresh[i] = sommets[i].pos;
						if (i < premierSommetCube || nNeighbors[i] == 0u) {
							continue;
						}
						NkVec3f moyU = V3(0.f, 0.f, 0.f);
						float32 sInv = 0.f;
						for (uint32 t = 0u; t < nNeighbors[i]; ++t) {
							const uint32 j = neighbors[i * VMAX + t];
							moyU = Plus(moyU, u[j]);
							sInv += nNeighbors[j] > 0u ? 1.f / (float32)nNeighbors[j] : 0.f;
						}
						const float32 inv = 1.f / (float32)nNeighbors[i];
						const NkVec3f u2 = Moins(Times(moyU, inv), u[i]);
						const float32 nu = 1.f + inv * sInv;
						fresh[i] = Moins(sommets[i].pos, Times(u2, 0.5f / nu));
					}
					for (uint32 i = 0u; i < nAll; ++i) {
						sommets[i].pos = fresh[i];
					}
				}
			}

			// ── 5d. LE RACCORD FONDU (lot 6, 23/12), levier NK_G2A_RACCORD=<f> ──
			// (lot 12, 24/12) C'EST LE DEFAUT : f = 1,5 compense en volume (voir BlendFactor et
			// RaccordVolume) ; NK_G2A_CUBE=1 rend la jonction en cube du lot 7. Ancien titre :
			// « levier NK_G2A_RACCORD=<f>, ETEINT ».
			// Criteres ecrits AVANT la mesure : levier allume, `jonction-sans-facettes`
			// VERT pour les 4 creatures (donc chaque jonction sous sa cible), la regularite
			// du § 6 tenue, aucun autre critere rouge. Contre-epreuve : f = 0 rend le lot 5
			// au bit pres (le bloc ne s'execute pas). Tout vert -> le levier devient le defaut.
			// Methode : les sommets de la jonction sont projetes, par Newton le long du
			// gradient (en double), sur la surface nulle de BlendField (union LISSE de la
			// boule du cube et des tubes du porteur et de ses enfants, rayon k = f x le rayon
			// du plus fin des enfants). Le cube et les ponts (bout fin du porteur) le sont
			// ENTIEREMENT ; les anneaux des tubes, ponderes par smoothstep(h), h le melange
			// des deux plus petites distances (1 au creux, 0 des que l'union lisse egale
			// l'union dure) : le raccord s'etale sur les anneaux a moins de k du creux.
			// Jacobi par jonction, puis les paires miroirs moyennees (voir plus bas).
			// MESURE (18:45, cibles fixes du lot 5 : 35,3 / 27,6 / 52,6 / 35,3), pli des
			// jonctions quadrupede / lezard / muscle / oreilles (nuque) :
			//   f = 1   : 39,1 / 27,7 / 62,2 / 68,9 ;
			//   f = 1,5 : 33,8 / 27,5 / 47,8 / 50,9 ; survie R32 epaule et cou rouges (0,028, 0,039) ;
			//   f = 2   : 33,6 / 27,4 / 40,4 / 45,1 ; survie R32 rouge (0,050, 0,051),
			//             regularite des oreilles rouge (94,2 %) ;
			//   f = 2,5 : 33,9 / 27,2 / 40,3 / 44,8 ; + regularite des muscles rouge.
			// Trois creatures passent sous la cible, la NUQUE (oreille plate sur une face
			// carree) reste au-dessus, et le raccord deplace le pic des muscles du cou et de
			// l'epaule (survie R32). Le pli des TUBES monte aussi (lezard 22,6 -> 32,0 a
			// f = 1,5 ; quadrupede 30,3 -> 35,1 a f = 2). Criteres non tenus : le levier
			// reste ETEINT par defaut.
			const float32 fRaccord = BlendFactor();
			if (aJonction && fRaccord > 0.f) {
				const uint32 nAll = (uint32)sommets.Size();
				NkVector<NkVec3f> target;
				target.Resize(nAll);
				// (lot 11) le poids de la projection de chaque sommet (0 : non projete), pour le
				// raccord compense en volume (NK_G2A_RACCORD_VOLUME).
				NkVector<float32> weightR;
				weightR.Resize(nAll);
				// (lot 13) la normale SORTANTE de la surface du raccord au point projete (gradient
				// de BlendField), pour la compensation par decalage (NK_G2A_RACCORD_VOLUME=4).
				NkVector<NkVec3f> normR;
				normR.Resize(nAll);
				for (uint32 p = 0u; p < nOs; ++p) {
					if (nEnfants[p] < 2u) {
						continue;
					}
					SeamJunction j;
					j.os[j.n++] = p;
					float32 rMin = 1e30f;
					for (uint32 c = 0u; c < nOs && j.n < 8u; ++c) {
						if (parent[c] != (int32)p) {
							continue;
						}
						j.os[j.n++] = c;
						float32 ac = 0.f;
						float32 bc = 0.f;
						NkR32Section(doc.os[c], 0.f, ac, bc);
						const float32 rc = 0.5f * (ac + bc);
						rMin = rc < rMin ? rc : rMin;
					}
					const NkR32Frame &rj = reps[p];
					j.centre = Dd(Plus(rj.root, Times(rj.axe, rj.length)));
					float32 aj = 0.f;
					float32 bj = 0.f;
					NkR32Section(doc.os[p], 1.f, aj, bj);
					// La boule a le rayon du cube, 1,25 h. Elle GONFLE le garrot (planche du lot 6 :
					// une bulle entre cou, colonne et epaules). ESSAYE ET RETIRE (18:55) : une boule
					// plus petite ; pli quadrupede / lezard / muscle / oreilles a f = 2 :
					// 1,0 h -> 37,4 / 43,2 / 45,4 / 49,3 ; 1,1 h -> 35,9 / 41,2 / 43,1 / 39,7
					// (le cube tire dans les tubes : le lezard se plie, la survie R32 reste rouge).
					j.R = 1.25 * 0.5 * ((float64)aj + (float64)bj);
					j.k = (float64)fRaccord * (float64)rMin;
					const float64 eps = 1e-4 * j.R;
					NkVector<uint32> liste;
					for (uint32 v = 0u; v < nAll; ++v) {
						const NkVec3f p0f = sommets[v].pos;
						target[v] = p0f;
						weightR[v] = 0.f;
						normR[v] = V3(0.f, 0.f, 0.f);
						bool inside = false;
						for (uint32 i = 0u; i < j.n; ++i) {
							inside = inside || (uint32)verticesAddress[v].os == j.os[i];
						}
						if (!inside) {
							continue;
						}
						liste.PushBack(v);
						const D3 p0 = Dd(p0f);
						float64 h = 0.0;
						(void)BlendField(doc, reps, j, p0, &h);
						// Le cube et les ponts de CETTE jonction (bout fin du porteur) : projetes
						// entierement (w = 1) ; les anneaux des tubes : ponderes par h.
						const bool duCube = (uint32)verticesAddress[v].os == p &&
											verticesAddress[v].lieu == NkR32Place::NK_R32Place_Far_End;
						// ESSAYE ET RETIRE (18:35) : le cube pondere par h comme les tubes. Mesure,
						// pli quadrupede / lezard / muscle / oreilles : f = 1 -> 55,7 / 37,5 / 60,2 /
						// 77,9 ; f = 2 -> 63,0 / 27,1 / 46,5 / 69,8 (le quadrupede EMPIRE : un cube a
						// moitie projete se plie a la frontiere du melange). Code : la condition
						// etait `if (h <= 0.0)` et w = smoothstep(h) pour tous.
						if (h <= 0.0 && !duCube) {
							continue;
						}
						D3 q = p0;
						for (uint32 it = 0u; it < 12u; ++it) {
							const float64 F = BlendField(doc, reps, j, q, nullptr);
							if (F < 1e-10 && F > -1e-10) {
								break;
							}
							const D3 g = Dd((BlendField(doc, reps, j, DPlus(q, Dd(eps, 0.0, 0.0)), nullptr) -
											 BlendField(doc, reps, j, DMoins(q, Dd(eps, 0.0, 0.0)), nullptr)) /
												(2.0 * eps),
											(BlendField(doc, reps, j, DPlus(q, Dd(0.0, eps, 0.0)), nullptr) -
											 BlendField(doc, reps, j, DMoins(q, Dd(0.0, eps, 0.0)), nullptr)) /
												(2.0 * eps),
											(BlendField(doc, reps, j, DPlus(q, Dd(0.0, 0.0, eps)), nullptr) -
											 BlendField(doc, reps, j, DMoins(q, Dd(0.0, 0.0, eps)), nullptr)) /
												(2.0 * eps));
							const float64 g2 = DScal(g, g);
							if (g2 < 1e-20) {
								break;
							}
							q = DMoins(q, DTimes(g, F / g2));
						}
						const float64 w = duCube ? 1.0 : h * h * (3.0 - 2.0 * h);
						weightR[v] = (float32)w;
						{
							// (lot 13) la normale au point projete, par differences centrees.
							const D3 gq = Dd((BlendField(doc, reps, j, DPlus(q, Dd(eps, 0.0, 0.0)), nullptr) -
											  BlendField(doc, reps, j, DMoins(q, Dd(eps, 0.0, 0.0)), nullptr)),
											 (BlendField(doc, reps, j, DPlus(q, Dd(0.0, eps, 0.0)), nullptr) -
											  BlendField(doc, reps, j, DMoins(q, Dd(0.0, eps, 0.0)), nullptr)),
											 (BlendField(doc, reps, j, DPlus(q, Dd(0.0, 0.0, eps)), nullptr) -
											  BlendField(doc, reps, j, DMoins(q, Dd(0.0, 0.0, eps)), nullptr)));
							const float64 lq = math::NkSqrt(DScal(gq, gq));
							if (lq > 1e-20) {
								normR[v] = V3((float32)(gq.x / lq), (float32)(gq.y / lq), (float32)(gq.z / lq));
							}
						}
						target[v] = V3((float32)(p0.x + (q.x - p0.x) * w), (float32)(p0.y + (q.y - p0.y) * w),
									   (float32)(p0.z + (q.z - p0.z) * w));
					}
					// LA SYMETRIE G/D. Mesure (18:40) : la projection amplifie l'ecart d'entree
					// (4,2e-7) jusqu'a 4e-6 .. 1,5e-5 (cible 1e-6), meme en double : un point loin
					// de la surface, dans un creux, en est un point focal. Chaque sommet dont
					// l'image (x -> -x) a un sommet de la jonction a moins de 1e-5 (avant
					// projection) prend la moyenne de sa cible et de l'image de celle de son
					// miroir : les deux deviennent miroirs au bit pres. Une creature sans
					// symetrie n'a pas de telles paires (rien ne change).
					const uint32 nL = (uint32)liste.Size();
					NkVector<NkVec3f> sym;
					sym.Resize(nL);
					NkVector<NkVec3f> symN;
					symN.Resize(nL);
					for (uint32 i = 0u; i < nL; ++i) {
						const uint32 v = liste[i];
						const NkVec3f image = V3(-sommets[v].pos.x, sommets[v].pos.y, sommets[v].pos.z);
						float32 best = 1e-5f;
						uint32 miroir = 0xFFFFFFFFu;
						for (uint32 t = 0u; t < nL; ++t) {
							const float32 d = Norme(Moins(sommets[liste[t]].pos, image));
							if (d < best) {
								best = d;
								miroir = liste[t];
							}
						}
						sym[i] = target[v];
						symN[i] = normR[v];
						if (miroir != 0xFFFFFFFFu) {
							const NkVec3f m = target[miroir];
							sym[i] =
								V3((target[v].x - m.x) * 0.5f, (target[v].y + m.y) * 0.5f, (target[v].z + m.z) * 0.5f);
							// (lot 13) la normale du raccord, miroir de la meme facon.
							const NkVec3f mn = normR[miroir];
							symN[i] =
								V3((normR[v].x - mn.x) * 0.5f, (normR[v].y + mn.y) * 0.5f, (normR[v].z + mn.z) * 0.5f);
						}
					}
					for (uint32 i = 0u; i < nL; ++i) {
						target[liste[i]] = sym[i];
						normR[liste[i]] = symN[i];
					}
					// (lot 11) LE RACCORD COMPENSE EN VOLUME (NK_G2A_RACCORD_VOLUME=1, ETEINT) : les
					// sommets projetes sont ramenes vers le centre de la jonction, p = c + (1 + (s - 1) w)
					// (p - c), w le poids de la projection, s cherche par dichotomie (30 pas, 0,5 a 1,5)
					// pour que le volume du maillage revienne a sa valeur d'avant la projection.
					// Une homothetie garde les angles la ou w = 1 ; le cout est a la frontiere du poids.
					const uint32 modeVolume = RaccordVolume(mute);
					// (lot 13) =4 : LA COMPENSATION PAR DECALAGE. Chaque sommet projete
					// recule de lambda x w le long de la normale du raccord (normR), lambda cherche par
					// dichotomie (30 pas) pour rendre le volume d'avant la projection. L'homothetie
					// (=1 a =3) deplace un sommet en proportion de sa distance au centre, la plus
					// grande a la FRONTIERE du poids, ou le pli se forme ; le decalage est uniforme.
					// MESURE (09:35, garrot / lezard / muscle / nuque, buts 35,3 / 27,6 / 52,6 / 35,3,
					// defaut 40,6 / 27,5 / 70,7 / 42,6) : f = 1,5 : 49,9 / 29,0 / 67,9 / 47,3, tubes des
					// oreilles 144,2, 3 gardes rouges ; f = 1,25 : 49,6 / 31,8 / 68,3 / 47,6 ; f = 2 :
					// 51,0 / 27,4 / 65,1 / 47,9. REFUTE (le decalage creuse tout le cube) : ETEINT.
					if (modeVolume == 4u) {
						NkVector<NkVec3f> attempt;
						attempt.Resize(nAll);
						for (uint32 v = 0u; v < nAll; ++v) {
							attempt[v] = sommets[v].pos;
						}
						float64 v0 = VolumePolygones(attempt, boucles, begin);
						v0 = v0 < 0.0 ? -v0 : v0;
						float32 lBas = -0.5f * (float32)j.R;
						float32 lTop = (float32)j.R;
						for (uint32 it = 0u; it < 30u; ++it) {
							const float32 l = 0.5f * (lBas + lTop);
							for (uint32 v = 0u; v < nAll; ++v) {
								attempt[v] = Moins(target[v], Times(normR[v], l * weightR[v]));
							}
							float64 v1 = VolumePolygones(attempt, boucles, begin);
							v1 = v1 < 0.0 ? -v1 : v1;
							if (v1 > v0) {
								lBas = l;
							} else {
								lTop = l;
							}
						}
						const float32 l = 0.5f * (lBas + lTop);
						for (uint32 v = 0u; v < nAll; ++v) {
							target[v] = Moins(target[v], Times(normR[v], l * weightR[v]));
						}
					}
					if (modeVolume > 0u && modeVolume < 4u) {
						for (uint32 v = 0u; v < nAll; ++v) {
							if (modeVolume == 2u) {
								weightR[v] = weightR[v] >= 1.f ? 1.f : 0.f;
							} else if (modeVolume == 3u) {
								weightR[v] = weightR[v] * weightR[v];
							}
						}
						// (lot 13) L'ETALEMENT (NK_G2A_RACCORD_ETALE=<passes>, ETEINT) : le
						// poids de l'homothetie diffuse sur les voisins par les aretes des faces (chaque
						// arete vue par ses deux faces : la moyenne reste uniforme sur une peau fermee).
						// (25/12) ancienne ligne, avant l'etalement par jonction (levier
						// NK_G2A_RACCORD_ETALE_LAME, eteint par defaut) :
						// const uint32 passesEtale = PassesEtaleRaccord(mute);
						// (25/12/2026) le seuil de lame par defaut devient 2,5 (le seuil « aplatie » du
						// harnais), avec 8 passes par defaut : 40,6 / 27,5 / 70,7 / 42,6 -> 37,6 / 27,3 /
						// 57,1 / 42,6 (garrot / lezard / muscle / nuque), 0 rouge. Ancien defaut, garde :
						// JunctionCarriesBlade(doc, j, DecimalEnv("NK_G2A_RACCORD_ETALE_LAME", 0.f)) ? 0u
						const uint32 passesEtale =
							JunctionCarriesBlade(doc, j, DecimalEnv("NK_G2A_RACCORD_ETALE_LAME", 2.5f))
								? 0u
								: PassesEtaleRaccord(mute);
						if (passesEtale > 0u) {
							NkVector<float32> sum;
							NkVector<float32> nb;
							sum.Resize(nAll);
							nb.Resize(nAll);
							for (uint32 pas = 0u; pas < passesEtale; ++pas) {
								for (uint32 v = 0u; v < nAll; ++v) {
									sum[v] = 0.f;
									nb[v] = 0.f;
								}
								for (uint32 fEt = 0u; fEt + 1u < (uint32)begin.Size(); ++fEt) {
									const uint32 dEt = begin[fEt];
									const uint32 nEt = begin[fEt + 1u] - dEt;
									for (uint32 kEt = 0u; kEt < nEt; ++kEt) {
										const uint32 sa = boucles[dEt + kEt];
										const uint32 sb = boucles[dEt + (kEt + 1u) % nEt];
										sum[sa] += weightR[sb];
										nb[sa] += 1.f;
										sum[sb] += weightR[sa];
										nb[sb] += 1.f;
									}
								}
								for (uint32 v = 0u; v < nAll; ++v) {
									if (nb[v] > 0.f) {
										sum[v] = 0.5f * weightR[v] + 0.5f * sum[v] / nb[v];
									} else {
										sum[v] = weightR[v];
									}
								}
								for (uint32 v = 0u; v < nAll; ++v) {
									weightR[v] = sum[v];
								}
							}
						}
						NkVector<NkVec3f> attempt;
						attempt.Resize(nAll);
						for (uint32 v = 0u; v < nAll; ++v) {
							attempt[v] = sommets[v].pos;
						}
						float64 v0 = VolumePolygones(attempt, boucles, begin);
						v0 = v0 < 0.0 ? -v0 : v0;
						const NkVec3f c = V3((float32)j.centre.x, (float32)j.centre.y, (float32)j.centre.z);
						float32 sBas = 0.5f;
						float32 sTop = 1.5f;
						for (uint32 it = 0u; it < 30u; ++it) {
							const float32 s = 0.5f * (sBas + sTop);
							for (uint32 v = 0u; v < nAll; ++v) {
								attempt[v] = Plus(c, Times(Moins(target[v], c), 1.f + (s - 1.f) * weightR[v]));
							}
							float64 v1 = VolumePolygones(attempt, boucles, begin);
							v1 = v1 < 0.0 ? -v1 : v1;
							if (v1 > v0) {
								sTop = s;
							} else {
								sBas = s;
							}
						}
						const float32 s = 0.5f * (sBas + sTop);
						for (uint32 v = 0u; v < nAll; ++v) {
							target[v] = Plus(c, Times(Moins(target[v], c), 1.f + (s - 1.f) * weightR[v]));
						}
					}
					for (uint32 v = 0u; v < nAll; ++v) {
						sommets[v].pos = target[v];
					}
				}
			}

			// (lot 10) LE COMPACTAGE : les sommets interieurs des carres des greffes ne portent
			// plus aucune face ; ils sont retires (les indices des faces suivent).
			{
				const uint32 nS = (uint32)sommets.Size();
				NkVector<uint32> nouvelIndice;
				nouvelIndice.Resize(nS);
				NkVector<uint8> utilise;
				utilise.Resize(nS);
				for (uint32 v = 0u; v < nS; ++v) {
					utilise[v] = 0u;
				}
				for (uint32 k = 0u; k < (uint32)boucles.Size(); ++k) {
					utilise[boucles[k]] = 1u;
				}
				uint32 nUseful = 0u;
				for (uint32 v = 0u; v < nS; ++v) {
					nouvelIndice[v] = nUseful;
					nUseful += utilise[v];
				}
				if (nUseful < nS) {
					NkVector<NkVertex3D> sommets2;
					NkVector<NkR32VertexAddress> address2;
					for (uint32 v = 0u; v < nS; ++v) {
						if (utilise[v]) {
							sommets2.PushBack(sommets[v]);
							address2.PushBack(verticesAddress[v]);
						}
					}
					for (uint32 k = 0u; k < (uint32)boucles.Size(); ++k) {
						boucles[k] = nouvelIndice[boucles[k]];
					}
					sommets = sommets2;
					verticesAddress = address2;
				}
			}

			// ── 6. LE MAILLAGE, et l'adresse de chaque face (origine = f + 1) ──
			const uint32 nFaces = (uint32)begin.Size() - 1u;
			NkVector<NkEditMesh::FaceAttrib> attribs;
			attribs.Resize(nFaces);
			for (uint32 f = 0u; f < nFaces; ++f) {
				attribs[f] = NkEditMesh::FaceAttrib{};
				attribs[f].origine = f + 1u;
			}
			out.maillage.BuildFromPolygons(sommets.Data(), (uint32)sommets.Size(), begin.Data(), nFaces, boucles.Data(),
										   attribs.Data());
			out.maillage.RecomputeNormals();
			out.sommets = verticesAddress;
			if (out.maillage.FaceCount() != nFaces || out.maillage.VertCount() != (uint32)sommets.Size()) {
				Dire(pourquoi, cap, "BuildFromPolygons a rendu %u faces / %u sommets pour %u / %u",
					 out.maillage.FaceCount(), out.maillage.VertCount(), nFaces, (uint32)sommets.Size());
				return false;
			}
			for (uint32 f = 0u; f < nFaces; ++f) {
				if (out.maillage.faces[f].origine != f + 1u) {
					Dire(pourquoi, cap, "la face %u ne porte pas son origine : l'ordre des faces a change", f);
					return false;
				}
			}
			return true;
		}

	} // namespace renderer
} // namespace nkentseu

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// Proprietary License - Free to use and modify
//
// Creation Date: 2026-09-29
// ============================================================
