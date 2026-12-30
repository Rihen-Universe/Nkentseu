// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkTracerGPU.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// Le traceur de chemins en nuanceur de calcul (voir l'en-tete). Le chemin de
// compilation par dorsal est celui de NkGpuAtomicWitness (NkSL -> GLSL Vulkan ->
// HLSL / SPIR-V / MSL ; GLSL OpenGL). Aucune bibliotheque standard.

#include "NKRenderer/Tools/PathTracer/NkTracerGPU.h"
#include "NKRHI/Core/NkIDevice.h"
#include "NKRHI/Core/NkGraphicsApi.h"
#include "NKRHI/Commands/NkICommandBuffer.h"
#include "NKSL/Compiler/NkSLCompiler.h"
#include "NKSL/Compiler/NkGLSLCompiler.h" // (13/11, plan RTX etape 3) SPIR-V 1.5 pour rayQuery
#include "NKSL/ShaderConvert/NkShaderConvert.h"
#include "NKRHI/Core/NkDeviceFactory.h" // (13/11, plan RTX etape 3) le dispositif Vulkan du lancer de rayons materiel
#include "NKCore/Text/NkOutput.h"
#include "NKFileSystem/NkFile.h"
#include "NKMath/NkFunctions.h"
#include "NKTime/NkChrono.h"
#include "NKPlatform/NkEnv.h" // (15/11/2026) NK_TRACEUR_GARDER : la preparation gardee d'une vue a l'autre
#include "NKMemory/NkUtils.h" // (19/11/2026) NkMemCompare : le temoin des seules lumieres

namespace nkentseu {
	namespace renderer {

		namespace {
			// LE NUANCEUR : la meme physique que NkPathTracerCore.cpp, ligne pour ligne autant que
			// le langage le permet (Surf, EvalBsdf, PdfBsdf, TirerBsdf, Ciel, Directe, Chemin).
			// LE NUANCEUR vit dans Resources (comme tous les nuanceurs du moteur) : lu au lancement, depuis
			// la racine Nkentseu ou demarrent les applications.
			const char *kShaderPath = "Resources/NKRenderer/Shaders/PathTracer/NkSL/traceur_chemins.comp.nksl";

			// (21/12/2026) LA CARTE PARTAGEE (Rodolf : « le rendu et ilyana se partage la carte graphique »).
			// Un entrainement tourne sur la meme carte ; des envois qui se suivent sans repos font attendre les siens,
			// et sa garde (1,5 s par lot) jette son pas : 1 630 ms le 21/12 a 10:54:25 pendant une image de 5 s.
			// NK_CARTE_PARTAGE=<p> (1 a 16) : des envois courts (vises entre 5 et 15 ms, 32 768 rayons pour les
			// sondes), et apres chacun un repos de p fois sa duree. L'image et la cuisson sont LES MEMES AU BIT (la
			// graine tient au pixel et au rayon, jamais au decoupage) ; elles durent plus longtemps. Sans la variable :
			// rien ne change. Le repos total est ecrit au journal. CE QUE LE PARTAGE NE GARANTIT PAS (mesure le
			// 21/12/2026, lu dans le journal de l'entrainement) : trois pas jetes pendant trois cuissons partagees de
			// deux minutes. Il raccourcit nos envois (66 ms au plus), il ne protege pas ceux de l'autre. Une cuisson ou
			// une course au traceur PREND la carte ; cette variable reste un reglage d'essai.
			struct SharedCard {
					int32 part = 0;
					float64 repos = 0.0;
			};

			SharedCard &Partage() {
				static SharedCard p = [] {
					SharedCard q;
					const char *v = env::GetEnvVar("NK_CARTE_PARTAGE");
					for (; v && *v >= '0' && *v <= '9'; ++v)
						q.part = math::NkMin(q.part * 10 + (int32)(*v - '0'), 16);
					return q;
				}();
				return p;
			}

			void Reposer(float64 msSubmit) {
				SharedCard &p = Partage();
				if (p.part <= 0)
					return;
				const int64 ms = (int64)math::NkCeil((float32)(msSubmit * (float64)p.part));
				const NkElapsedTime t = NkChrono::Now();
				NkChrono::SleepMilliseconds(ms > 1 ? (ms < 400 ? ms : 400) : 1);
				p.repos += (NkChrono::Now() - t).ToMilliseconds();
			}

			// la bande suivante d'apres la duree de la derniere : sans partage, les bornes d'avant (150 et 40 ms,
			// `plafond`) ; avec partage, 15 et 5 ms
			int32 NextBand(int32 band, float64 ms, int32 floorValue, int32 plafond) {
				const bool partage = Partage().part > 0;
				if (ms > (partage ? 15.0 : 150.0) && band > floorValue)
					return band / 2 > floorValue ? band / 2 : floorValue;
				if (ms < (partage ? 5.0 : 40.0) && band < plafond)
					return band * 2 < plafond ? band * 2 : plafond;
				return band;
			}

			// les rayons d'un envoi de sondes : un multiple de 2 048 (256 par ligne, groupes de 8 lignes)
			uint32 RaysPerSubmit() {
				return Partage().part > 0 ? 32768u : 262144u;
			}

			struct Params {
					float32 oeil[4], fw[4], rt[4], up[4];
					float32 p0[4], p1[4];
					float32 sol[4], solE[4], zen[4], hor[4];
					float32 drap[4];
					float32 off0[4], off1[4];
					float32 cartes[16][4]; // (10/11) 16 classes (tissu, velours, placage)
			};

			void Pose(float32 *v, float32 a, float32 b, float32 c, float32 d) {
				v[0] = a;
				v[1] = b;
				v[2] = c;
				v[3] = d;
			}

			// Compile le nuanceur pour le dorsal du device (le chemin de NkGpuAtomicWitness).
			// (13/11/2026, plan RTX etape 3) `rtx` : le MEME fichier, NK_RTX defini (la traversee par rayQuery), en
			// SPIR-V 1.5 (rayQuery demande 1.4 ; le dispositif RTX est en Vulkan 1.2)
			// (20/11/2026) `portails` : NK_PORTAILS defini (le ciel tire par les vitres ; la table du
			// paquet, NkTcPacket::nPortails) ; NK_TRACEUR_PORTAILS_MUTATION=1 y ajoute NK_PORTAILS_MUTATION (la
			// contre-epreuve : le ciel du rebond sans son poids, compte deux fois) (03/12/2026) `compte` :
			// NK_COMPTE_RAYONS defini (le nuanceur compte ses rayons dans une cinquieme section de la sortie, O[4N +
			// pix].x) ; NK_TRACEUR_COMPTE_MUTATION=1 y ajoute NK_COMPTE_RAYONS_MUTATION (la contre-epreuve du banc :
			// les rayons d'ombre ne sont plus comptes) (04/12/2026) `grille` : NK_GRILLE_LAMPES defini (la grille des
			// lampes du paquet, NkTcPacket::offGrille, lue par P.cartes[3].w) ; sans elle, le nuanceur d'avant au
			// caractere pres (05/12/2026) `guide` : NK_GUIDAGE defini (le guidage des chemins, NkTcPacket::offGuide, lu
			// par P.cartes[4].w) ; `apprendre` y ajoute NK_GUIDAGE_APPRENDRE (le nuanceur d'apprentissage du guide,
			// ApprendreGuide) ; sans eux, le nuanceur d'avant au caractere pres
			::nkentseu::NkShaderHandle Compiler(NkIDevice *device, bool rtx = false, bool portails = false,
												bool count = false, bool grille = false, bool guide = false,
												bool apprendre = false) {
				const NkString lu = NkFile::ReadAllText(kShaderPath);
				if (lu.Empty()) {
					NkPrintfOutput("[traceur-gpu] nuanceur introuvable : %s (lancer depuis la racine Nkentseu)\n",
								   kShaderPath);
					return ::nkentseu::NkShaderHandle{};
				}
				NkString src = rtx ? NkString("#define NK_RTX 1\n") + lu : lu;
				if (count) {
					src = NkString("#define NK_COMPTE_RAYONS 1\n") + src;
					if (env::GetEnvVar("NK_TRACEUR_COMPTE_MUTATION"))
						src = NkString("#define NK_COMPTE_RAYONS_MUTATION 1\n") + src;
				}
				// (03/12/2026) la contre-epreuve du banc de l'absorption (NK_ABSORPTION_MUTATION=1) : l'entree
				// et la sortie des dielectriques absorbants retournees, comme MutationAbsorption de
				// NkPathTracerCore.cpp
				if (env::GetEnvVar("NK_ABSORPTION_MUTATION"))
					src = NkString("#define NK_ABSORPTION_MUTATION 1\n") + src;
				// (28/12/2026) NK_ENERGIE_AVANT=1 : la loi de la base d'avant la conservation de l'energie
				// (EvalBase et ProbaSpec du nuanceur, comme EnergyBefore de NkPathTracerCore.cpp) ; la contre-epreuve
				if (const char *eb = env::GetEnvVar("NK_ENERGIE_AVANT"))
					if (eb[0] == '1')
						src = NkString("#define NK_ENERGIE_AVANT 1\n") + src;
				// (08/12/2026) INSTRUMENT DE BANC NK_EAU27_RAYON_DROIT=1 : dans un dielectrique epais (l'eau),
				// le rayon transmis va DROIT au lieu d'etre refracte (Chemin, dans le nuanceur) ; rien d'autre ne
				// change. Sans la variable : le nuanceur d'avant apres le preprocesseur.
				if (env::GetEnvVar("NK_EAU27_RAYON_DROIT"))
					src = NkString("#define NK_EAU27_RAYON_DROIT 1\n") + src;
				// (03/12/2026) LA GRAINE ANCREE AU MONDE (option, eteinte par defaut ; contre le scintillement des
				// films) : NK_TRACEUR_GRAINE_MONDE=1, la case du monde vaut la moitie de l'empreinte d'un pixel ; =2,
				// deux empreintes (Chemin, dans le nuanceur)
				const char *gmo = env::GetEnvVar("NK_TRACEUR_GRAINE_MONDE");
				if (gmo && (gmo[0] == '1' || gmo[0] == '2')) {
					src = NkString("#define NK_GRAINE_MONDE 1\n") + src;
					if (gmo[0] == '2')
						src = NkString("#define NK_GRAINE_MONDE_GRANDE 1\n") + src;
				}
				// (03/12/2026) LE RAYON OPAQUE D'ABORD (voie materielle seule ; ALLUME par defaut, mesure au bit
				// sur la cour A et la maison P2a, P8a ; maison -5 a -13 % de temps, cour +5 %) : une requete tout
				// opaque, puis la requete d'avant si la reponse n'est pas sure (Tracer, TransmissionSurfaces).
				// NK_TRACEUR_RAYON_OPAQUE=0 : la voie d'avant. NK_TRACEUR_RAYON_OPAQUE_MUTATION=1 : la contre-epreuve
				// (une vitre trouvee d'abord arrete le rayon).
				const char *ro = env::GetEnvVar("NK_TRACEUR_RAYON_OPAQUE");
				if (rtx && !(ro && ro[0] == '0')) {
					src = NkString("#define NK_RTX_RAYON_OPAQUE 1\n") + src;
					if (env::GetEnvVar("NK_TRACEUR_RAYON_OPAQUE_MUTATION"))
						src = NkString("#define NK_RTX_RAYON_OPAQUE_MUTATION 1\n") + src;
				}
				if (grille)
					src = NkString("#define NK_GRILLE_LAMPES 1\n") + src;
				if (guide) {
					src = NkString("#define NK_GUIDAGE 1\n") + src;
					// (06/12/2026) l'en-tete du guide porte `fin` (les tranches le long de la normale, 1 : la
					// cle d'avant) : GuideCaseBrute le lit sous NK_GUIDAGE_FIN. Un exe d'avant (ou ce mot valait 16, lu
					// par personne) ne definit pas NK_GUIDAGE_FIN : sa cle reste la sienne avec ce nuanceur.
					src = NkString("#define NK_GUIDAGE_FIN 1\n") + src;
					if (apprendre)
						src = NkString("#define NK_GUIDAGE_APPRENDRE 1\n") + src;
				}
				if (portails) {
					src = NkString("#define NK_PORTAILS 1\n") + src;
					if (env::GetEnvVar("NK_TRACEUR_PORTAILS_MUTATION"))
						src = NkString("#define NK_PORTAILS_MUTATION 1\n") + src;
					// (06/12/2026) LE COUT DES PORTAILS (diagnostic, rien sans la variable) :
					// NK_TRACEUR_PORTAILS_DIAG=<mots> ; « sansombre » : le rayon d'ombre du portail n'est pas tire
					// (transmission 1, BIAISE : le temps seul) ; « candidats » : dans le compte des rayons
					// (NK_COMPTE_RAYONS, une image ecrite), chaque candidat que la boucle d'un rayon d'ombre du portail
					// examine compte en plus ; « candsurf » : de meme pour les rayons d'ombre du soleil et des lampes
					// (TransmissionSurfaces) ; le travail de ces rayons-la, lu contre le compte sans le mot.
					if (const char *pd = env::GetEnvVar("NK_TRACEUR_PORTAILS_DIAG")) {
						const NkString words(pd);
						if (words.Find("sansombre") != NkString::npos)
							src = NkString("#define NK_PORTAILS_SANS_OMBRE 1\n") + src;
						if (words.Find("candidats") != NkString::npos)
							src = NkString("#define NK_PORTAILS_CANDIDATS 1\n") + src;
						if (words.Find("candsurf") != NkString::npos)
							src = NkString("#define NK_SURFACES_CANDIDATS 1\n") + src;
						// (06/12/2026) LES TIRAGES PERDUS, lus contre le compte sans le mot (meme graine) :
						// « pbloques » : chaque rayon d'ombre du portail arrete compte un de plus ; « ptous » (la
						// contre-epreuve) : chaque rayon d'ombre du portail, au meme endroit ; « tbloques » / « ttous »
						// : de meme pour les taches.
						if (words.Find("pbloques") != NkString::npos)
							src = NkString("#define NK_PORTAILS_BLOQUES 1\n") + src;
						if (words.Find("ptous") != NkString::npos)
							src = NkString("#define NK_PORTAILS_TOUS 1\n") + src;
						if (words.Find("tbloques") != NkString::npos)
							src = NkString("#define NK_TACHES_BLOQUES 1\n") + src;
						if (words.Find("ttous") != NkString::npos)
							src = NkString("#define NK_TACHES_TOUS 1\n") + src;
						NkPrintfOutput("[traceur-gpu] DIAGNOSTIC DES PORTAILS (NK_TRACEUR_PORTAILS_DIAG) : %s\n", pd);
					}
					// (06/12/2026) LE COUT DES PORTAILS, les remedes (options, rien sans les variables) :
					// NK_TRACEUR_PORTAILS_RAPIDE=1 : NK_PORTAILS_RAPIDE (la somme des poids calculee une fois par
					// sommet, la densite ne pese que les portails traverses : la meme densite) ;
					// NK_TRACEUR_OMBRE_SEGMENTS=1 : NK_OMBRE_SEGMENTS (le rayon d'ombre du portail par segments, la
					// requete opaque d'abord ; voie materielle avec le rayon opaque d'abord seulement) ;
					// NK_TRACEUR_OMBRE_SEGMENTS_MUTATION=1 : sa contre-epreuve (une vitre arrete le rayon).
					const char *pr = env::GetEnvVar("NK_TRACEUR_PORTAILS_RAPIDE");
					if (pr && pr[0] == '1')
						src = NkString("#define NK_PORTAILS_RAPIDE 1\n") + src;
					const char *os = env::GetEnvVar("NK_TRACEUR_OMBRE_SEGMENTS");
					if (os && os[0] == '1' && rtx && !(ro && ro[0] == '0')) {
						src = NkString("#define NK_OMBRE_SEGMENTS 1\n") + src;
						if (env::GetEnvVar("NK_TRACEUR_OMBRE_SEGMENTS_MUTATION"))
							src = NkString("#define NK_OMBRE_SEGMENTS_MUTATION 1\n") + src;
					}
					// (06/12/2026) LES TACHES DE SOLEIL (NK_TRACEUR_TACHES=1 ; la table suit les portails, la meme
					// condition que NkTcEmpaqueter) : NK_TACHES ; NK_TRACEUR_TACHES_MUTATION=1 y ajoute
					// NK_TACHES_MUTATION (la contre-epreuve : le tirage du BSDF garde le poids 1, la part du soleil au
					// sommet suivant comptee deux fois)
					const char *ta = env::GetEnvVar("NK_TRACEUR_TACHES");
					if (ta && ta[0] == '1') {
						src = NkString("#define NK_TACHES 1\n") + src;
						if (env::GetEnvVar("NK_TRACEUR_TACHES_MUTATION"))
							src = NkString("#define NK_TACHES_MUTATION 1\n") + src;
					}
					// (06/12/2026) LA GRILLE DES PORTAILS VISIBLES (NK_TRACEUR_GRILLE_PORTAILS=<cote d'une case, m> ;
					// la table suit les taches, la meme condition que NkTcEmpaqueter) : NK_GRILLE_PORTAILS ;
					// NK_TRACEUR_GRILLE_PORTAILS_MUTATION=1 y ajoute NK_GRILLE_PORTAILS_MUTATION (la contre-epreuve :
					// le rebond ne voit pas la densite de la grille, le ciel compte deux fois). Sans la variable : le
					// nuanceur d'avant.
					const char *gpv = env::GetEnvVar("NK_TRACEUR_GRILLE_PORTAILS");
					if (gpv && gpv[0] && !(gpv[0] == '0' && gpv[1] == 0)) {
						src = NkString("#define NK_GRILLE_PORTAILS 1\n") + src;
						if (env::GetEnvVar("NK_TRACEUR_GRILLE_PORTAILS_MUTATION"))
							src = NkString("#define NK_GRILLE_PORTAILS_MUTATION 1\n") + src;
					}
				}
				// (05/12/2026) LA REGLE DU COMPTE DE L'EMISSION (NkTcSpecVitre, NkPathTracerCore.h) : une
				// matiere que les rayons d'ombre traversent en ligne droite ne rearme pas `spec` quand un chemin la
				// traverse (le soleil vu par une vitre apres un rebond diffus etait compte deux fois) ; NK_SPEC_VITRE
				// dans le nuanceur
				if (NkTcSpecVitre())
					src = NkString("#define NK_SPEC_VITRE 1\n") + src;
				// (05/12/2026) LA VITRE MINCE (NkTcVitreMince, option) : NK_VITRE_MINCE dans le nuanceur ;
				// NK_TRACEUR_VITRE_MINCE_MUTATION=1 y ajoute la contre-epreuve (le chemin traverse la vitre mince sans
				// sa teinte : le seul rebond ne suit plus la lumiere directe, biais attendu de l'ordre de 1 / teinte^4
				// sur le soleil vu par une fenetre double)
				if (NkTcVitreMince()) {
					src = NkString("#define NK_VITRE_MINCE 1\n") + src;
					if (env::GetEnvVar("NK_TRACEUR_VITRE_MINCE_MUTATION"))
						src = NkString("#define NK_VITRE_MINCE_MUTATION 1\n") + src;
				}
				// (05/12/2026) LES DIAGNOSTICS DES VITRES (banc de l'« aquarelle » des murs) :
				// NK_TRACEUR_VITRE_DIAG=<mots> ; « libre » : une face de vitre ne compte pas de rebond ; « garde » : le
				// disque solaire vu apres une refraction garde le drapeau d'avant la vitre ; « disque » : le soleil
				// compte par le seul rebond (sans rayon d'ombre) ; « ombre » : l'image est le compte des rayons d'ombre
				// du soleil (voie materielle). Sans la variable, le nuanceur d'avant au caractere pres.
				if (const char *vd = env::GetEnvVar("NK_TRACEUR_VITRE_DIAG")) {
					const NkString words(vd);
					if (words.Find("libre") != NkString::npos)
						src = NkString("#define NK_VITRE_LIBRE 1\n") + src;
					if (words.Find("garde") != NkString::npos)
						src = NkString("#define NK_VITRE_SPEC_GARDE 1\n") + src;
					if (words.Find("disque") != NkString::npos)
						src = NkString("#define NK_VITRE_DISQUE_SEUL 1\n") + src;
					if (words.Find("ombre") != NkString::npos)
						src = NkString("#define NK_VITRE_COMPTE_OMBRE 1\n") + src;
					NkPrintfOutput("[traceur-gpu] DIAGNOSTIC DES VITRES (NK_TRACEUR_VITRE_DIAG) : %s\n", vd);
				}
				// (05/12/2026) LE DIAGNOSTIC DES SOURCES : NK_TRACEUR_DIAG_SOURCE=k (1 soleil direct, 2 soleil
				// indirect, 3 ciel direct, 4 ciel indirect, 5 lampes, 6 autre) ; l'image ne garde que la part de la
				// classe k, le chemin et ses ecretages inchanges (la somme des six images rend l'image). Sans la
				// variable, rien ne change.
				if (const char *ds = env::GetEnvVar("NK_TRACEUR_DIAG_SOURCE")) {
					if (ds[0] >= '1' && ds[0] <= '6' && ds[1] == '\0') {
						char def[] = "#define NK_DIAG_SOURCE 1\n#define NK_DIAG_S0 1\n";
						for (char *q = def; *q != '\0'; ++q) {
							if (*q == '0') { // le seul « 0 » : celui de NK_DIAG_S0
								*q = ds[0];
								break;
							}
						}
						src = NkString(def) + src;
						// la contre-epreuve de la fermeture : le soleil compte deux fois dans sa classe
						if (const char *dm = env::GetEnvVar("NK_TRACEUR_DIAG_SOURCE_MUTATION"))
							if (dm[0] == '1')
								src = NkString("#define NK_DIAG_MUTATION 1\n") + src;
						NkPrintfOutput("[traceur-gpu] DIAGNOSTIC DES SOURCES (NK_TRACEUR_DIAG_SOURCE) : classe %c\n",
									   ds[0]);
					}
				}
				// (05/12/2026) LE RENDU HEMISPHERIQUE (NK_TRACEUR_HEMI=1, banc de la qualite du guide) : l'oeil
				// de la vue est un point du mur, sa visee la normale ; chaque pixel couvre une direction d'aire egale
				// (les cases du guide) et rend la radiance qui arrive au point depuis elle. Sans la variable, rien ne
				// change.
				if (const char *hm = env::GetEnvVar("NK_TRACEUR_HEMI")) {
					if (hm[0] == '1') {
						src = NkString("#define NK_HEMI 1\n") + src;
						NkPrintfOutput("[traceur-gpu] RENDU HEMISPHERIQUE (NK_TRACEUR_HEMI) : les directions d'aire "
									   "egale depuis l'oeil\n");
					}
				}
				NkSLCompiler slc;
				if (rtx) {
					const NkSLCompileResult glr =
						slc.Compile(src, NkSLStage::NK_SLStage_Compute, NkSLTarget::NK_SLTarget_GLSL_Vulkan);
					if (!glr.success) {
						for (uint32 i = 0; i < glr.errors.Size() && i < 5; ++i)
							NkPrintfOutput("[traceur-rtx] NkSL, ligne %u : %s\n", (unsigned)glr.errors[i].line,
										   glr.errors[i].message.CStr());
						// (09/12/2026) un refus sans erreur listee se dit aussi (avant : « nuanceur refuse » seul)
						if (glr.errors.Empty())
							NkPrintfOutput("[traceur-rtx] NkSL refuse, sans erreur listee\n");
						return ::nkentseu::NkShaderHandle{};
					}
					// (09/12/2026) INSTRUMENT NK_TRACEUR_ECRIRE_GLSL (voir la voie du calcul, plus bas)
					if (const char *eg = env::GetEnvVar("NK_TRACEUR_ECRIRE_GLSL"))
						if (eg[0] != '\0')
							NkPrintfOutput("[traceur-rtx] GLSL ecrit : %s (%s)\n", eg,
										   NkFile::WriteAllText(eg, glr.source.CStr()) ? "ok" : "ECHEC");
					const NkGLSLCompileResult spv =
						NkGLSLToSPIRV(NkSLStage::NK_SLStage_Compute, glr.source.CStr(), "main", 105u);
					if (!spv.success) {
						NkPrintfOutput("[traceur-rtx] GLSL -> SPIR-V refuse : %s\n", spv.errorLog ? spv.errorLog : "?");
						return ::nkentseu::NkShaderHandle{};
					}
					NkShaderDesc sdr;
					sdr.debugName = "traceur_chemins_rtx";
					sdr.AddSPIRV(NkShaderStage::NK_SLStage_Compute, spv.spirv.Data(), (uint64)spv.spirv.Size() * 4u);
					// return device->CreateShader(sdr);
					// (09/12/2026) le refus du dispositif se dit (le journal du RHI ne va pas sur la sortie)
					const ::nkentseu::NkShaderHandle hr = device->CreateShader(sdr);
					if (!hr.IsValid())
						NkPrintfOutput("[traceur-rtx] CreateShader refuse (SPIR-V de %u mots)\n",
									   (unsigned)spv.spirv.Size());
					return hr;
				}
				NkSLCompileResult gl =
					slc.Compile(src, NkSLStage::NK_SLStage_Compute, NkSLTarget::NK_SLTarget_GLSL_Vulkan);
				if (!gl.success) {
					for (uint32 i = 0; i < gl.errors.Size() && i < 5; ++i)
						NkPrintfOutput("[traceur-gpu] NkSL, ligne %u : %s\n", (unsigned)gl.errors[i].line,
									   gl.errors[i].message.CStr());
					if (gl.errors.Empty()) // (09/12/2026)
						NkPrintfOutput("[traceur-gpu] NkSL refuse, sans erreur listee\n");
					return ::nkentseu::NkShaderHandle{};
				}
				// (09/12/2026) INSTRUMENT : NK_TRACEUR_ECRIRE_GLSL=<fichier> y ecrit le GLSL que NkSL produit
				// (accepte ou non ensuite ; les numeros de ligne d'un refus de glslang sont les siens). Sans la
				// variable : rien.
				if (const char *eg = env::GetEnvVar("NK_TRACEUR_ECRIRE_GLSL"))
					if (eg[0] != '\0')
						NkPrintfOutput("[traceur-gpu] GLSL ecrit : %s (%s)\n", eg,
									   NkFile::WriteAllText(eg, gl.source.CStr()) ? "ok" : "ECHEC");
				NkShaderDesc sd;
				sd.debugName = "traceur_chemins";
				NkShaderConvertResult hl, sp, ms;
				NkSLCompileResult glo;
				const NkGraphicsApi api = device->GetApi();
				if (api == NkGraphicsApi::NK_GraphicsApi_DX11 || api == NkGraphicsApi::NK_GraphicsApi_DX12) {
					hl =
						NkShaderConverter::GlslToHlsl(gl.source, NkSLStage::NK_SLStage_Compute, 50u, "traceur_chemins");
					if (!hl.success) {
						NkPrintfOutput("[traceur-gpu] GLSL -> HLSL refuse : %s\n", hl.errors.CStr());
						return ::nkentseu::NkShaderHandle{};
					}
					sd.AddHLSL(NkShaderStage::NK_SLStage_Compute, hl.source.CStr(), "main");
				} else if (api == NkGraphicsApi::NK_GraphicsApi_Vulkan) {
					sp = NkShaderConverter::GlslToSpirv(gl.source, NkSLStage::NK_SLStage_Compute, "traceur_chemins");
					if (!sp.success) {
						// (09/12/2026) le refus se dit (avant : « nuanceur refuse » seul) ; le GLSL refuse :
						// NK_TRACEUR_ECRIRE_GLSL (plus haut)
						NkPrintfOutput("[traceur-gpu] GLSL -> SPIR-V refuse : %s\n", sp.errors.CStr());
						return ::nkentseu::NkShaderHandle{};
					}
					sd.AddSPIRV(NkShaderStage::NK_SLStage_Compute, sp.binary.Data(), (uint64)sp.binary.Size());
				} else if (api == NkGraphicsApi::NK_GraphicsApi_Metal) {
					ms = NkShaderConverter::GlslToMsl(gl.source, NkSLStage::NK_SLStage_Compute, "traceur_chemins");
					if (!ms.success)
						return ::nkentseu::NkShaderHandle{};
					sd.AddMSL(NkShaderStage::NK_SLStage_Compute, ms.source.CStr(), "main");
				} else if (api == NkGraphicsApi::NK_GraphicsApi_OpenGL) {
					glo = slc.Compile(src, NkSLStage::NK_SLStage_Compute, NkSLTarget::NK_SLTarget_GLSL);
					if (!glo.success)
						return ::nkentseu::NkShaderHandle{};
					sd.AddGLSL(NkShaderStage::NK_SLStage_Compute, glo.source.CStr(), "main");
				} else
					return ::nkentseu::NkShaderHandle{};
				// return device->CreateShader(sd);
				// (09/12/2026) le refus du dispositif se dit (le journal du RHI ne va pas sur la sortie)
				const ::nkentseu::NkShaderHandle hs = device->CreateShader(sd);
				if (!hs.IsValid())
					NkPrintfOutput("[traceur-gpu] CreateShader refuse (API %d)\n", (int)api);
				return hs;
			}

			// (13/11/2026, plan RTX etape 3) le dispositif du lancer de rayons materiel : Vulkan SANS fenetre,
			// structures d'acceleration demandees ; nullptr (et la raison au journal) si la machine ne les a pas
			NkIDevice *DispositifRTX() {
				NkDeviceInitInfo init;
				init.api = NkGraphicsApi::NK_GraphicsApi_Vulkan;
				init.context.api = NkGraphicsApi::NK_GraphicsApi_Vulkan;
				init.context.vulkan.rayTracing = true;
				init.width = 64;
				init.height = 64;
				NkIDevice *d = NkDeviceFactory::CreateForApi(NkGraphicsApi::NK_GraphicsApi_Vulkan, init);
				if (!d || !d->IsValid()) {
					NkPrintfOutput("[traceur-rtx] REPLI SUR LE CALCUL : pas de dispositif Vulkan sans fenetre\n");
					if (d)
						NkDeviceFactory::Destroy(d);
					return nullptr;
				}
				if (!d->GetCaps().rayQuery) {
					NkPrintfOutput(
						"[traceur-rtx] REPLI SUR LE CALCUL : la carte n'a ni structures d'acceleration ni rayQuery\n");
					NkDeviceFactory::Destroy(d);
					return nullptr;
				}
				return d;
			}

			// le dispositif RTX se detruit a la sortie de NkTcRendreGPU, quel que soit le chemin (ses ressources avec
			// lui)
			struct RTXEnd {
					NkIDevice *d = nullptr;

					~RTXEnd() {
						if (d)
							NkDeviceFactory::Destroy(d);
					}
			};

			// (15/11/2026, archviz, film v3) LA PREPARATION GARDEE D'UNE VUE A L'AUTRE. Avec NK_TRACEUR_GARDER=1, deux
			// appels de suite sur la MEME scene preparee, a la meme taille et sur le meme dispositif, gardent le
			// nuanceur compile, la chaine de calcul, les tampons (scene, cartes, sortie, parametres), le dispositif RTX
			// et ses structures d'acceleration. Mesure du 15/11 (sejour, 1920 x 1080, 7,3 millions de triangles) : 8 a
			// 10 s de preparation a CHAQUE vue en materiel pour 0,7 s de rendu a 16 ech./pixel ; une visite de milliers
			// d'images les payait toutes. Sans la variable : le chemin d'avant, tout se detruit a la fin de l'appel. Le
			// cache tombe par NkTcReleaseGPU (fin de liste, nouvelle scene : l'appelant le dit), ou des que la taille,
			// le dispositif, le materiel ou le milieu participant change (le milieu s'ajoute a la scene televersee :
			// jamais garde).
			struct CacheGPU {
					bool valid = false;
					NkIDevice *device = nullptr; // le dispositif des ressources ; le RTX est POSSEDE par le cache
					bool rtx = false, rtxRequested = false;
					bool count = false; // (03/12/2026) le nuanceur compte ses rayons (la sortie a 5 sections)
					int32 L = 0, H = 0;
					NkTcPacket pq; // les decalages, le ciel, les cartes : scene et cartes videes apres le televersement
					::nkentseu::NkShaderHandle sh;
					NkDescSetHandle layout, set;
					NkPipelineHandle pipe;
					NkBufferHandle bScene, bCartes, bOutput, bUbo;
					NkAccelStructHandle blas, tlas;
					NkAccelStructHandle blas2; // (03/12/2026) la BLAS non opaque, quand la BLAS opaque est en deux
					uint32 images = 0;
			};

			CacheGPU &Cache() {
				static CacheGPU c;
				return c;
			}

			void Release(CacheGPU &c) {
				if (!c.valid)
					return;
				NkIDevice *d = c.device;
				d->FreeDescriptorSet(c.set);
				d->DestroyBuffer(c.bScene);
				d->DestroyBuffer(c.bCartes);
				d->DestroyBuffer(c.bOutput);
				d->DestroyBuffer(c.bUbo);
				d->DestroyPipeline(c.pipe);
				d->DestroyShader(c.sh);
				d->DestroyDescriptorSetLayout(c.layout);
				if (c.rtx) {
					d->DestroyAccelStruct(c.tlas); // la TLAS d'abord : elle reference la BLAS
					d->DestroyAccelStruct(c.blas);
					d->DestroyAccelStruct(c.blas2); // invalide sans la BLAS en deux : rien a faire
					NkDeviceFactory::Destroy(d);
				}
				NkPrintfOutput("[traceur-gpu] PREPARATION GARDEE LIBEREE apres %u image(s)\n", (unsigned)c.images);
				c.valid = false;
				c.device = nullptr;
				c.rtx = c.rtxRequested = false;
				c.L = c.H = 0;
				c.images = 0;
			}

			// (05/12/2026) L'APPRENTISSAGE DU GUIDE (NK_TRACEUR_GUIDAGE ; NkTcPacket::offGuide), une fois par
			// preparation : le nuanceur compile avec NK_GUIDAGE_APPRENDRE (meme disposition, meme jeu de descripteurs)
			// ecrit, pour chaque case et chaque direction, la radiance apprise a la place de ses cumuls (GuApprendre) ;
			// envois par bandes de cases (sous 150 ms, comme les bandes de l'image : le pilote coupe vers 2 s). Puis le
			// processeur relit et normalise, dans un ordre fixe : par case, p_b = (1 - eps) v_b / somme + eps / 512
			// (eps = 0,05 : le plancher, aucune direction a zero), cumul croissant, le dernier a 1 exactement ; une
			// case sans lumiere (somme nulle) garde des zeros (pas de guide : GuideCase). Aucun atomique : deux courses
			// donnent le meme guide au bit (son empreinte au journal). Faux si un pas echoue : les cumuls restent a
			// zero, aucune case n'a de guide (l'image d'un rendu sans guide). (05/12/2026) un reel positif d'une
			// variable (chiffres, point decimal ; « 1e9 » compris)
			bool GuReal(const char *s, float32 &v) {
				float32 a = 0.f;
				float32 fr = 1.f;
				bool pt = false;
				bool chiffre = false;
				for (; *s && ((*s >= '0' && *s <= '9') || (*s == '.' && !pt)); ++s) {
					if (*s == '.')
						pt = true;
					else {
						chiffre = true;
						if (pt) {
							fr *= 0.1f;
							a += (float32)(*s - '0') * fr;
						} else
							a = a * 10.f + (float32)(*s - '0');
					}
				}
				if (chiffre && (*s == 'e' || *s == 'E')) {
					int32 ex = 0;
					for (++s; *s >= '0' && *s <= '9'; ++s)
						ex = ex * 10 + (int32)(*s - '0');
					for (int32 k = 0; k < ex && k < 38; ++k)
						a *= 10.f;
				}
				v = a;
				return chiffre;
			}

			int32 GuEntier(float32 f) {
				union {
						float32 f;
						int32 i;
				} u;

				u.f = f;
				return u.i;
			}

			// NK_TRACEUR_GUIDAGE_RAYON="ox oy oz dx dy dz" (DIAGNOSTIC) : le premier impact de ce rayon (NkTcProbeRays,
			// le processeur) et, pour chacune des six orientations de sa case, la carte du guide appris `cum` (les
			// cumuls) : 16 lignes (bandes en y, de y = -1 a +1) x 32 secteurs ; « . » sous la part uniforme (1/512),
			// puis 1 a 9 selon log2(p x 512) ; et les points representatifs de la case
			void GuideClear(const char *ry, const NkTcPacket &pq, const NkTcSettings &r, const NkVector<float32> &cum) {
				float32 x[6] = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f};
				int32 k = 0;
				const char *s = ry;
				while (k < 6 && *s) {
					while (*s && !((*s >= '0' && *s <= '9') || *s == '-' || *s == '.'))
						++s;
					if (!*s)
						break;
					float32 sg = 1.f;
					if (*s == '-') {
						sg = -1.f;
						++s;
					}
					float32 a = 0.f;
					float32 fr = 1.f;
					bool pt = false;
					for (; *s && ((*s >= '0' && *s <= '9') || (*s == '.' && !pt)); ++s) {
						if (*s == '.')
							pt = true;
						else if (pt) {
							fr *= 0.1f;
							a += (float32)(*s - '0') * fr;
						} else
							a = a * 10.f + (float32)(*s - '0');
					}
					x[k] = sg * a;
					++k;
				}
				if (k < 6)
					return;
				const float32 dl = math::NkSqrt(x[3] * x[3] + x[4] * x[4] + x[5] * x[5]);
				const float32 d[3] = {x[3] / dl, x[4] / dl, x[5] / dl};
				float32 rad[3], dist = 0.f;
				uint8 dos = 0;
				uint64 nr = 0;
				if (!NkTcProbeRays(x, d, 1, 1u, 1e4f, r, rad, &dist, &dos, &nr))
					return;
				const float32 p[3] = {x[0] + d[0] * dist, x[1] + d[1] * dist, x[2] + d[2] * dist};
				const float32 *h = &pq.scene[(usize)pq.offGuide * 4u];
				const int32 cap = GuEntier(h[8]);
				const int32 offPts = GuEntier(h[10]);
				int32 ix = (int32)((p[0] - h[0]) / h[3]);
				int32 iy = (int32)((p[1] - h[1]) / h[3]);
				int32 iz = (int32)((p[2] - h[2]) / h[3]);
				NkPrintfOutput(
					"[traceur-gpu] GUIDE VIDE : impact a %.3f m, point %.3f %.3f %.3f, case %d %d %d (dos %d)\n",
					(double)dist, (double)p[0], (double)p[1], (double)p[2], (int)ix, (int)iy, (int)iz, (int)dos);
				// (06/12/2026) l'en-tete porte `fin` (1 : la cle d'avant) : le long de l'axe de l'orientation,
				// l'indice fin (GuideCases::fin de NkPathTracerCore.cpp, GuideCaseBrute du nuanceur)
				const int32 end = GuEntier(h[12]) > 1 ? GuEntier(h[12]) : 1;
				for (int32 cl = 0; cl < 6; ++cl) {
					const int32 ax = cl >> 1;
					const int32 jf = (int32)((p[ax] - h[ax]) / h[3] * (float32)end);
					const int32 jx = (end > 1 && ax == 0) ? jf : ix;
					const int32 jy = (end > 1 && ax == 1) ? jf : iy;
					const int32 jz = (end > 1 && ax == 2) ? jf : iz;
					const uint32 hh = ((uint32)jx * 73856093u) ^ ((uint32)jy * 19349663u) ^ ((uint32)jz * 83492791u) ^
									  ((uint32)cl * 2654435761u);
					int32 pl = (int32)(hh & (uint32)(cap - 1));
					int32 ci = -1;
					for (int32 t = 0; t < 64; ++t) {
						const float32 *e = &pq.scene[((usize)pq.offGuide + 4u + (usize)pl) * 4u];
						const int32 c = GuEntier(e[2]);
						if (c < 0)
							break;
						if (GuEntier(e[0]) == (jx | (jy << 16)) && GuEntier(e[1]) == (jz | (cl << 16))) {
							ci = c;
							break;
						}
						pl = (pl + 1) & (cap - 1);
					}
					if (ci < 0) {
						NkPrintfOutput("[traceur-gpu]   orientation %d : pas de case\n", (int)cl);
						continue;
					}
					const float32 *q = &cum[(usize)ci * 512u];
					NkPrintfOutput("[traceur-gpu]   orientation %d : case %d, cumul final %.3f ; points :", (int)cl,
								   (int)ci, (double)q[511]);
					for (int32 j = 0; j < 4; ++j) {
						const float32 *pp = &pq.scene[((usize)offPts + (usize)ci * 8u + 2u * (usize)j) * 4u];
						NkPrintfOutput(" (%.2f %.2f %.2f | %.2f %.2f %.2f)", (double)pp[0], (double)pp[1],
									   (double)pp[2], (double)pp[4], (double)pp[5], (double)pp[6]);
					}
					NkPrintfOutput("\n");
					for (int32 iu = 0; iu < 16; ++iu) {
						char line[40];
						for (int32 ip = 0; ip < 32; ++ip) {
							const int32 b = iu * 32 + ip;
							const float32 pb = q[b] - (b > 0 ? q[b - 1] : 0.f);
							const float32 rel = pb * 512.f;
							char ch = '.';
							if (rel >= 1.f) {
								int32 lg = 1;
								float32 t = rel;
								while (t >= 2.f && lg < 9) {
									t *= 0.5f;
									++lg;
								}
								ch = (char)('0' + lg);
							}
							line[ip] = ch;
						}
						line[32] = 0;
						NkPrintfOutput("[traceur-gpu]     y %+.2f  %s\n",
									   (double)(-1.f + ((float32)iu + 0.5f) * 0.125f), line);
					}
					// (05/12/2026) LA QUALITE DU GUIDE : les 512 probabilites de la case, en clair (une ligne,
					// lue par le banc qui les compare a la radiance de reference du rendu hemispherique,
					// NK_TRACEUR_HEMI)
					NkPrintfOutput("[traceur-gpu]   GUIDE BRUT orientation %d :", (int)cl);
					for (int32 b = 0; b < 512; ++b)
						NkPrintfOutput(" %.5g", (double)(q[b] - (b > 0 ? q[b - 1] : 0.f)));
					NkPrintfOutput("\n");
				}
			}

			bool ApprendreGuide(NkIDevice *device, bool rtx, bool portails, bool count, bool grille,
								const NkTcPacket &pq, NkDescSetHandle layout, NkDescSetHandle set,
								NkBufferHandle bScene, NkBufferHandle bUbo, Params pr, const NkTcSettings &r) {
				const NkElapsedTime t0 = NkChrono::Now();
				::nkentseu::NkShaderHandle sh = Compiler(device, rtx, portails, count, grille, true, true);
				if (!sh.IsValid()) {
					NkPrintfOutput("[traceur-gpu] GUIDE : nuanceur d'apprentissage refuse\n");
					return false;
				}
				NkComputePipelineDesc cpd;
				cpd.shader = sh;
				cpd.debugName = "traceur_guide_apprendre";
				cpd.descriptorSetLayouts.PushBack(layout);
				NkPipelineHandle pipe = device->CreateComputePipeline(cpd);
				if (!pipe.IsValid()) {
					device->DestroyShader(sh);
					NkPrintfOutput("[traceur-gpu] GUIDE : pipeline d'apprentissage refuse\n");
					return false;
				}
				const int32 nc = pq.guideCases;
				int32 band = 64;
				float64 maxSubmit = 0.0;
				int32 submits = 0;
				// (05/12, 01 h) LES ITERATIONS (NK_TRACEUR_GUIDAGE_ITERATIONS, 4 par defaut, 1 a 12) : la premiere
				// apprend un rebond (l'eclairement des cases est a zero) ; entre deux, le processeur relit les valeurs,
				// en tire l'ECLAIREMENT de chaque case (somme x 4 pi / 512) et l'ecrit a la suite des points :
				// l'iteration suivante ajoute un rebond (GuRegarde du nuanceur). Tout dans un ordre fixe :
				// deterministe.
				int32 iterations = 4;
				if (const char *it = env::GetEnvVar("NK_TRACEUR_GUIDAGE_ITERATIONS")) {
					float32 x = 0.f;
					if (GuReal(it, x) && x >= 1.f && x <= 12.f)
						iterations = (int32)x;
				}
				const usize nv = (usize)nc * 512u;
				NkVector<float32> v;
				v.Resize(nv);
				NkVector<float32> ecl;
				ecl.Resize((usize)nc * 4u);
				float64 meanLighting = 0.0;
				for (int32 iter = 0; iter < iterations; ++iter) {
					if (iter > 0) {
						meanLighting = 0.0;
						for (int32 c = 0; c < nc; ++c) {
							float64 s = 0.0;
							for (int32 b = 0; b < 512; ++b)
								s += v[(usize)c * 512u + (usize)b] > 0.f ? (float64)v[(usize)c * 512u + (usize)b] : 0.0;
							const float32 E = (s > 0.0 && s < 1e30) ? (float32)(s * (12.5663706 / 512.0)) : 0.f;
							ecl[(usize)c * 4u] = E;
							ecl[(usize)c * 4u + 1u] = 0.f;
							ecl[(usize)c * 4u + 2u] = 0.f;
							ecl[(usize)c * 4u + 3u] = 0.f;
							meanLighting += (float64)E;
						}
						meanLighting /= (float64)(nc > 0 ? nc : 1);
						if (!device->WriteBuffer(bScene, ecl.Data(), (uint64)nc * 16u,
												 (uint64)(pq.guideOffCumuls - nc) * 16u)) {
							NkPrintfOutput("[traceur-gpu] GUIDE : ecriture de l'eclairement refusee\n");
							device->DestroyPipeline(pipe);
							device->DestroyShader(sh);
							return false;
						}
					}
					for (int32 c0 = 0; c0 < nc;) {
						const int32 nb = band < nc - c0 ? band : nc - c0;
						const NkElapsedTime te = NkChrono::Now();
						Pose(pr.p1, (float32)c0, (float32)nb, 0.f, 0.f);
						device->WriteBuffer(bUbo, &pr, sizeof(Params));
						NkICommandBuffer *cmd =
							device->CreateCommandBuffer(NkCommandBufferType::NK_CommandBufferType_Compute);
						cmd->Begin();
						cmd->BindComputePipeline(pipe);
						cmd->BindDescriptorSet(set, 0);
						cmd->Dispatch(128u / 8u, ((uint32)nb + 7u) / 8u, 1);
						cmd->UAVBarrier(bScene);
						cmd->End();
						device->Submit(&cmd, 1);
						device->WaitIdle();
						device->DestroyCommandBuffer(cmd);
						c0 += nb;
						++submits;
						const float64 dt = (NkChrono::Now() - te).ToMilliseconds();
						maxSubmit = dt > maxSubmit ? dt : maxSubmit;
						// if (dt > 150.0 && bande > 8) bande = bande / 2; else if (dt < 40.0 && bande < 8192) bande =
						// bande * 2;
						band = NextBand(band, dt, 8, 8192); // (21/12/2026) les memes bornes, ou celles du partage
						Reposer(dt);
					}
					if (!device->ReadBuffer(bScene, v.Data(), (uint64)nv * 4u, (uint64)pq.guideOffCumuls * 16u)) {
						NkPrintfOutput("[traceur-gpu] GUIDE : relecture refusee\n");
						device->DestroyPipeline(pipe);
						device->DestroyShader(sh);
						return false;
					}
				}
				device->DestroyPipeline(pipe);
				device->DestroyShader(sh);
				const float64 msCard = (NkChrono::Now() - t0).ToMilliseconds();
				int32 emptyOnes = 0;
				float64 concentration =
					0.0; // la moyenne, sur les cases eclairees, de la part des 16 directions les plus fortes
				// NK_TRACEUR_GUIDAGE_UNIFORME=1 (diagnostic) : toutes les directions de toutes les cases a egalite (le
				// guide tire la sphere uniformement) : l'image doit rester celle d'avant en moyenne, le melange et sa
				// densite seuls en jeu
				const char *un = env::GetEnvVar("NK_TRACEUR_GUIDAGE_UNIFORME");
				if (un && un[0] == '1') {
					for (usize i = 0u; i < nv; ++i)
						v[i] = 1.f;
					NkPrintfOutput("[traceur-gpu] GUIDE UNIFORME (diagnostic NK_TRACEUR_GUIDAGE_UNIFORME=1)\n");
				}
				// LE FLOU (NK_TRACEUR_GUIDAGE_FLOU=<passes>) : chaque passe, un noyau 1-2-1 en phi (periodique) puis en
				// y (borne) sur les valeurs apprises : une case couvre des points qui ne voient pas tout a fait les
				// memes directions, et quelques essais d'une direction font des pics isoles (une lampe proche, un
				// reflet) ; le flou les etale
				int32 blur = 0;
				if (const char *fl = env::GetEnvVar("NK_TRACEUR_GUIDAGE_FLOU")) {
					float32 x = 0.f;
					if (GuReal(fl, x) && x >= 1.f && x <= 8.f)
						blur = (int32)x;
				}
				if (blur > 0) {
					float32 t[512];
					for (int32 c = 0; c < nc; ++c) {
						float32 *x = &v[(usize)c * 512u];
						for (int32 ps = 0; ps < blur; ++ps) {
							for (int32 iu = 0; iu < 16; ++iu)
								for (int32 ip = 0; ip < 32; ++ip) {
									const int32 g = iu * 32 + ((ip + 31) & 31);
									const int32 d = iu * 32 + ((ip + 1) & 31);
									t[iu * 32 + ip] = 0.25f * x[g] + 0.5f * x[iu * 32 + ip] + 0.25f * x[d];
								}
							for (int32 iu = 0; iu < 16; ++iu)
								for (int32 ip = 0; ip < 32; ++ip) {
									const int32 h = (iu > 0 ? iu - 1 : iu) * 32 + ip;
									const int32 b = (iu < 15 ? iu + 1 : iu) * 32 + ip;
									x[iu * 32 + ip] = 0.25f * t[h] + 0.5f * t[iu * 32 + ip] + 0.25f * t[b];
								}
						}
					}
				}
				for (int32 c = 0; c < nc; ++c) {
					float32 *x = &v[(usize)c * 512u];
					float64 sum = 0.0;
					for (int32 b = 0; b < 512; ++b)
						sum += x[b] > 0.f ? (float64)x[b] : 0.0;
					if (!(sum > 0.0) || sum > 1e30) {
						for (int32 b = 0; b < 512; ++b)
							x[b] = 0.f;
						++emptyOnes;
						continue;
					}
					// la part des 16 plus fortes (un temoin de la forme du guide ; sans effet sur lui)
					float32 top[16];
					for (int32 k = 0; k < 16; ++k)
						top[k] = 0.f;
					for (int32 b = 0; b < 512; ++b) {
						float32 y = x[b] > 0.f ? x[b] : 0.f;
						for (int32 k = 0; k < 16; ++k)
							if (y > top[k]) {
								const float32 t = top[k];
								top[k] = y;
								y = t;
							}
					}
					float64 s16 = 0.0;
					for (int32 k = 0; k < 16; ++k)
						s16 += (float64)top[k];
					concentration += s16 / sum;
					float64 total = 0.0;
					for (int32 b = 0; b < 512; ++b) {
						total += 0.95 * (x[b] > 0.f ? (float64)x[b] : 0.0) / sum + 0.05 / 512.0;
						x[b] = (float32)total;
					}
					x[511] = 1.f;
				}
				if (const char *ry = env::GetEnvVar("NK_TRACEUR_GUIDAGE_RAYON")) {
					// (05/12/2026) plusieurs rayons, separes par « ; » (chacun ses six nombres)
					const char *s = ry;
					while (*s) {
						GuideClear(s, pq, r, v);
						while (*s && *s != ';')
							++s;
						if (*s == ';')
							++s;
					}
				}
				if (!device->WriteBuffer(bScene, v.Data(), (uint64)nv * 4u, (uint64)pq.guideOffCumuls * 16u)) {
					NkPrintfOutput("[traceur-gpu] GUIDE : ecriture des cumuls refusee\n");
					return false;
				}
				// l'empreinte du guide (FNV-1a 64 bits sur les octets des cumuls) : deux courses identiques, la meme
				uint64 emp = 1469598103934665603ULL;
				const uint8 *o = (const uint8 *)v.Data();
				for (usize i = 0u; i < nv * 4u; ++i) {
					emp ^= (uint64)o[i];
					emp *= 1099511628211ULL;
				}
				const int32 eclairees = nc - emptyOnes;
				NkPrintfOutput("[traceur-gpu] GUIDE APPRIS (guidage des rayons) : %d cases, %d sans lumiere, %d "
							   "iteration(s) (eclairement moyen %.4g) ; les 16 directions les plus fortes "
							   "portent %.1f %% en moyenne ; carte %.0f ms en %d envois (le plus long %.1f ms), total "
							   "%.0f ms ; empreinte %016llx\n",
							   (int)nc, (int)emptyOnes, (int)iterations, meanLighting,
							   eclairees > 0 ? 100.0 * concentration / (float64)eclairees : 0.0, msCard, (int)submits,
							   maxSubmit, (NkChrono::Now() - t0).ToMilliseconds(), (unsigned long long)emp);
				return true;
			}
		} // namespace

		void NkTcReleaseGPU() {
			Release(Cache());
		}

		// (17/11/2026) le corps commun de NkTcRendreGPU (image finie, `png`) et de NkTcSommesGPU (les
		// SOMMES brutes dans `sommes`, sans fin ni journal par appel : la vue « Realiste » de NKCraft en demande
		// plusieurs par seconde et les ajoute elle-meme)
		static bool RenderInternal(NkIDevice *device, const NkTcCamera &cam, const NkTcSettings &r, const char *png,
								   NkTcStats *stats, bool mutation, NkVector<float32> *sommes, int32 *sppDone) {
			// (13/11/2026, plan RTX etape 3) NkTcSettings.rtx : le lancer de rayons MATERIEL, sur son propre dispositif
			// Vulkan ; sans lui, le calcul sur `device` (le repli est dit au journal) (15/11/2026) la preparation
			// gardee (CacheGPU) : reprise si la variable le demande et si rien n'a change (17/11/2026) ... ou si les
			// reglages la demandent (NkTcSettings.garderPreparation : la vue progressive)
			const char *gv = env::GetEnvVar("NK_TRACEUR_GARDER");
			const bool garder = (gv && gv[0] == '1') || r.garderPreparation;
			const bool bavard = sommes == nullptr;
			// (05/12/2026) NK_TRACEUR_ECRETAGE=<luminance> (DIAGNOSTIC, banc du guidage) : la borne des
			// contributions apres un rebond (NkTcSettings::ecretage, 20 ; P.p0.w) remplacee, pour mesurer le biais SANS
			// ecretage (1e9) ; sans la variable, rien ne change
			float32 ecretage = r.ecretage;
			if (const char *ec = env::GetEnvVar("NK_TRACEUR_ECRETAGE")) {
				float32 x = 0.f;
				if (GuReal(ec, x) && x > 0.f) {
					ecretage = x;
					if (bavard)
						NkPrintfOutput(
							"[traceur-gpu] ECRETAGE %.3g (diagnostic NK_TRACEUR_ECRETAGE ; d'ordinaire %.3g)\n",
							(double)x, (double)r.ecretage);
				}
			}
			CacheGPU &C = Cache();
			float32 mn[3], mx[3], sag[3];
			NkTcSetMedium(r);
			const bool middle = NkTcMediumBox(mn, mx, sag);
			// (03/12/2026) LE COMPTE DES RAYONS : une image ecrite (pas la vue progressive, ni les sondes) ;
			// NK_TRACEUR_COMPTE=0 l'eteint (le nuanceur et la sortie d'avant). Le journal disait « 0.0 Mrayons/s » : la
			// carte passait 0 rayon a NkTcFinaliserSommes.
			const char *cv = env::GetEnvVar("NK_TRACEUR_COMPTE");
			const bool count = bavard && !(cv && cv[0] == '0');
			const uint64 sections = count ? 5u : 4u; // vec4 par pixel dans la sortie
			const bool reprise = garder && !middle && C.valid && C.rtxRequested == r.rtx && C.L == cam.L &&
								 C.H == cam.H && (C.rtx || C.device == device) && C.count == count;
			if (!reprise)
				Release(C); // un cache d'une autre scene, d'une autre taille, d'un autre dispositif (rien s'il n'y en a
							// pas)
			RTXEnd rtxEnd;
			if (reprise)
				device = C.device;
			else if (r.rtx) {
				rtxEnd.d = DispositifRTX();
				if (rtxEnd.d)
					device = rtxEnd.d;
			}
			const bool rtx = reprise ? C.rtx : rtxEnd.d != nullptr;
			if (!device || !device->GetCaps().computeShaders) {
				NkPrintfOutput("[traceur-gpu] pas de nuanceur de calcul sur ce device : rendu GPU impossible\n");
				return false;
			}
			const NkElapsedTime t0 = NkChrono::Now();
			NkTcPacket pqLocal;
			NkTcPacket &pq = reprise ? C.pq : pqLocal;
			if (!reprise && !NkTcEmpaqueter(pq)) {
				NkPrintfOutput("[traceur-gpu] scene non preparee\n");
				return false;
			}
			// (13/11) LE MILIEU PARTICIPANT (NkTcSettings.vol*) : trois vec4 a la suite de la scene -- (extinction,
			// albedo, phase, -), (boite min, -), (boite max, -) -- lus par cartes[5].w (0 : aucun, l'image d'avant)
			int32 offMiddle = 0;
			if (middle) {
				while (pq.scene.Size() % 16u != 0u)
					pq.scene.PushBack(0.f);
				offMiddle = (int32)(pq.scene.Size() / 4u);
				const float32 v[12] = {sag[0], sag[1], sag[2], 0.f, mn[0], mn[1], mn[2], 0.f, mx[0], mx[1], mx[2], 0.f};
				for (int32 k = 0; k < 12; ++k)
					pq.scene.PushBack(v[k]);
			}
			const usize n = (usize)cam.L * (usize)cam.H;
			::nkentseu::NkShaderHandle sh;
			NkDescSetHandle layout, set;
			NkPipelineHandle pipe;
			NkBufferHandle bScene, bCartes, bOutput, bUbo;
			NkAccelStructHandle blas, tlas;
			NkAccelStructHandle blas2; // (03/12/2026) la BLAS non opaque de la BLAS en deux
			bool zeroOnCard = false;   // (03/12/2026) la sortie remise a zero par la carte (echauffement)
			if (reprise) {
				sh = C.sh;
				layout = C.layout;
				set = C.set;
				pipe = C.pipe;
				bScene = C.bScene;
				bCartes = C.bCartes;
				bOutput = C.bOutput;
				bUbo = C.bUbo;
				blas = C.blas;
				tlas = C.tlas;
				blas2 = C.blas2;
				// la sortie accumule les sommes : remise a zero (le chemin d'avant la creait a zero).
				// NK_TRACEUR_GARDER_MUTATION=1 : la CONTRE-EPREUVE du banc (outils\banc_traceur_garde.py de l'archviz)
				// -- la sortie n'est pas remise a zero, l'image suivante herite des sommes de la precedente
				const char *gm = env::GetEnvVar("NK_TRACEUR_GARDER_MUTATION");
				// (03/12/2026) LA REMISE A ZERO SUR LA CARTE : en Vulkan, la sortie (n x 16 x sections
				// octets : 166 Mo en 1920x1080 avec le compte) est remplie de zeros par la carte (ClearBuffer, soit
				// vkCmdFillBuffer) au debut du tampon de commandes de l'echauffement, plus bas. Avant : un tableau de
				// zeros rempli par le processeur puis envoye, 159 a 176 ms par image en 1920x1080 (mesure du banc de la
				// video rapide). Les autres API gardent l'envoi : le ClearBuffer de base ne fait rien, et ceux de
				// DX11/DX12 n'ont pas ete eprouves ici. NK_TRACEUR_ZERO_PROCESSEUR=1 garde l'envoi en Vulkan (le temps
				// d'avant, au meme exe ; et le repli si un pilote se trompait).
				const char *zp = env::GetEnvVar("NK_TRACEUR_ZERO_PROCESSEUR");
				if (gm && gm[0] == '1')
					NkPrintfOutput(
						"[traceur-gpu] PREPARATION GARDEE -- MUTATION : la sortie n'est pas remise a zero\n");
				else if (device->GetApi() == NkGraphicsApi::NK_GraphicsApi_Vulkan && !(zp && zp[0] == '1'))
					zeroOnCard = true;
				else {
					// l'envoi d'avant, garde tel quel (les autres API, et NK_TRACEUR_ZERO_PROCESSEUR=1)
					NkVector<float32> zeros;
					zeros.Resize(n * 4 * (usize)sections); // (03/12/2026) 5 sections avec le compte (avant : n * 16)
					for (usize i = 0; i < zeros.Size(); ++i)
						zeros[i] = 0.f;
					if (!device->WriteBuffer(bOutput, zeros.Data(), (uint64)n * 16u * sections, 0)) {
						NkPrintfOutput("[traceur-gpu] PREPARATION GARDEE : remise a zero de la sortie refusee\n");
						return false;
					}
				}
			} else {
				sh = Compiler(device, rtx, pq.nPortails > 0, count, pq.offGrille > 0,
							  pq.offGuide >
								  0); // NK_PORTAILS si le paquet a des portails ; (04/12) NK_GRILLE_LAMPES s'il
									  // a une grille ; (05/12) NK_GUIDAGE s'il a un guide
				if (!sh.IsValid()) {
					NkPrintfOutput("[traceur-gpu] nuanceur refuse\n");
					return false;
				}
				NkDescriptorSetLayoutDesc ld;
				ld.Add(0, NkDescriptorType::NK_DescriptorType_Storage_Buffer, NkShaderStage::NK_SLStage_Compute);
				ld.Add(1, NkDescriptorType::NK_DescriptorType_Storage_Buffer, NkShaderStage::NK_SLStage_Compute);
				ld.Add(2, NkDescriptorType::NK_DescriptorType_Storage_Buffer, NkShaderStage::NK_SLStage_Compute);
				ld.Add(3, NkDescriptorType::NK_DescriptorType_Uniform_Buffer, NkShaderStage::NK_SLStage_Compute);
				if (rtx)
					ld.Add(4, NkDescriptorType::NK_DescriptorType_Acceleration_Structure,
						   NkShaderStage::NK_SLStage_Compute); // (13/11) la TLAS
				layout = device->CreateDescriptorSetLayout(ld);
				NkComputePipelineDesc cpd;
				cpd.shader = sh;
				cpd.debugName = "traceur_chemins";
				cpd.descriptorSetLayouts.PushBack(layout);
				pipe = device->CreateComputePipeline(cpd);
				if (!pipe.IsValid()) {
					NkPrintfOutput("[traceur-gpu] pipeline de calcul refuse\n");
					return false;
				}
				NkBufferDesc bs = NkBufferDesc::Storage((uint64)pq.scene.Size() * 4u, false);
				bs.initialData = pq.scene.Data();
				bs.debugName = "traceur_scene";
				bScene = device->CreateBuffer(bs);
				NkBufferDesc bc = NkBufferDesc::Storage((uint64)pq.cartes.Size() * 4u, false);
				bc.initialData = pq.cartes.Data();
				bc.debugName = "traceur_cartes";
				bCartes = device->CreateBuffer(bc);
				NkVector<float32> zeros;
				zeros.Resize(n * 4 * (usize)sections); // (03/12/2026) 5 sections avec le compte (avant : n * 16)
				for (usize i = 0; i < zeros.Size(); ++i)
					zeros[i] = 0.f;
				// PAS « lisible par le processeur » : sous DX11 un tampon de relecture est un tampon de
				// TRANSIT, qu'aucune vue UAV ne peut lier -- le nuanceur ecrivait dans le vide, l'image
				// sortait noire (mesure du 10/11 : 0,0 partout). ReadBuffer fait sa propre copie de transit.
				NkBufferDesc bo = NkBufferDesc::Storage((uint64)n * 16u * sections, false);
				bo.initialData = zeros.Data();
				bo.debugName = "traceur_sortie";
				bOutput = device->CreateBuffer(bo);
				bUbo = device->CreateBuffer(NkBufferDesc::Uniform(sizeof(Params)));
				if (!bScene.IsValid() || !bCartes.IsValid() || !bOutput.IsValid() || !bUbo.IsValid()) {
					NkPrintfOutput("[traceur-gpu] tampons refuses\n");
					return false;
				}
				set = device->AllocateDescriptorSet(layout);
				{
					NkDescriptorWrite w[3]{};
					const NkBufferHandle b[3] = {bScene, bCartes, bOutput};
					for (uint32 i = 0; i < 3; ++i) {
						w[i].set = set;
						w[i].binding = i;
						w[i].type = NkDescriptorType::NK_DescriptorType_Storage_Buffer;
						w[i].buffer = b[i];
					}
					device->UpdateDescriptorSets(w, 3);
				}
				device->BindUniformBuffer(set, 3, bUbo);
				// (13/11/2026, plan RTX etape 3) LES STRUCTURES D'ACCELERATION : une BLAS de tous les triangles DANS
				// L'ORDRE du paquet (l'indice de primitive = l'indice du bloc des triangles), non opaque (le masque des
				// feuilles est lu par le nuanceur), et une TLAS d'une instance identite ; liee au binding 4
				if (rtx) {
					const NkElapsedTime ta = NkChrono::Now();
					NkVector<float32> pos;
					if (!NkTcTrianglesOrdonnes(pos)) {
						NkPrintfOutput("[traceur-rtx] triangles de la scene absents\n");
						return false;
					}
					const uint32 nv = (uint32)(pos.Size() / 3u);
					NkVector<uint32> idx;
					idx.Resize(nv);
					for (uint32 i = 0; i < nv; ++i)
						idx[i] = i;
					// (03/12/2026) LA BLAS OPAQUE (NK_TRACEUR_BLAS_OPAQUE=1) : un triangle sans masque (la table
					// des cartes d'objet, lue comme AlphaPasse) ni vitre (transmission > 0,5, lue comme
					// TransmissionSurfaces) est OPAQUE : le materiel le retient sans passer par la boucle du nuanceur.
					// Deux BLAS des MEMES triangles dans le MEME ordre (l'indice de primitive reste l'indice du bloc
					// des triangles) : l'une opaque, l'autre non opaque ; dans chacune, les triangles de l'autre sont
					// INACTIFS (x = NaN : la regle de Vulkan, jamais touches). Deux instances identite dans la TLAS.
					// Tous opaques : une seule BLAS opaque ; aucun : la BLAS d'avant. MESURE (03/12, 22:18) : REJETEE,
					// gardee eteinte pour memoire. Maison P2a 9,4 -> 11,8 s, P8a 11,4 -> 14,0 s (deux BVH de toute la
					// scene, l'une sur l'autre : chaque rayon traverse les deux) ; et l'image CHANGE (P2a : biais -0,64
					// %, la tache de soleil du canape plus sombre ; cause non trouvee, le classement est le bon : le
					// rayon opaque d'abord, qui lit les memes tables, rend la meme image au bit). Employer
					// NK_TRACEUR_RAYON_OPAQUE.
					const char *bo = env::GetEnvVar("NK_TRACEUR_BLAS_OPAQUE");
					const bool blasOpaque = bo && bo[0] == '1';
					const uint32 nt = nv / 3u;
					uint32 nOpaques = 0;
					NkVector<uint8> opq;
					if (blasOpaque) {
						opq.Resize(nt);
						for (uint32 i = 0; i < nt; ++i) {
							const usize k = (usize)pq.offTris + 4u * (usize)i;
							const int32 mat = (int32)pq.scene[k * 4u + 3u];
							bool mask = false;
							if (pq.offObjet > 0) {
								const usize e = ((usize)pq.offObjet + 1u + (usize)mat) * 4u;
								mask = !(pq.scene[e] < 0.f || pq.scene[e + 1u] <= 0.f);
							}
							const bool vitre = pq.scene[((usize)pq.offMats + 4u * (usize)mat + 1u) * 4u + 1u] > 0.5f;
							opq[i] = (!mask && !vitre) ? (uint8)1 : (uint8)0;
							nOpaques += opq[i];
						}
					}
					const bool inTwo = blasOpaque && nOpaques > 0u && nOpaques < nt;
					NkVector<float32> posN;
					if (inTwo) {
						const float32 nan = NkTcBits((int32)0x7FC00000);
						posN.Resize(pos.Size());
						for (usize j = 0; j < pos.Size(); ++j)
							posN[j] = pos[j];
						for (uint32 i = 0; i < nt; ++i) {
							NkVector<float32> &inactif = opq[i] ? posN : pos; // le triangle s'eteint dans l'AUTRE BLAS
							inactif[(usize)i * 9u] = nan;
							inactif[(usize)i * 9u + 3u] = nan;
							inactif[(usize)i * 9u + 6u] = nan;
						}
					}
					NkBlasDesc bd;
					bd.positions = pos.Data();
					bd.vertexCount = nv;
					bd.indices = idx.Data();
					bd.indexCount = nv;
					bd.opaque = blasOpaque && nOpaques > 0u; // d'avant : false
					bd.debugName = "traceur_blas";
					blas = device->CreateBottomLevelAS(bd);
					if (inTwo) {
						NkBlasDesc bn = bd;
						bn.positions = posN.Data();
						bn.opaque = false;
						bn.debugName = "traceur_blas_non_opaque";
						blas2 = device->CreateBottomLevelAS(bn);
					}
					NkTlasInstance inst[2];
					inst[0].blas = blas;
					inst[1].blas = blas2;
					NkTlasDesc td;
					td.instances = inst;
					td.instanceCount = inTwo ? 2u : 1u;
					td.debugName = "traceur_tlas";
					tlas = blas.IsValid() && (!inTwo || blas2.IsValid()) ? device->CreateTopLevelAS(td)
																		 : NkAccelStructHandle::Null();
					if (blasOpaque)
						NkPrintfOutput(
							"[traceur-rtx] BLAS OPAQUE (NK_TRACEUR_BLAS_OPAQUE=1) : %u triangles opaques sur %u%s\n",
							(unsigned)nOpaques, (unsigned)nt, inTwo ? " ; deux BLAS" : "");
					if (!tlas.IsValid()) {
						NkPrintfOutput("[traceur-rtx] structures d'acceleration refusees (%u triangles)\n",
									   (unsigned)(nv / 3u));
						return false;
					}
					NkDescriptorWrite wa{};
					wa.set = set;
					wa.binding = 4;
					wa.type = NkDescriptorType::NK_DescriptorType_Acceleration_Structure;
					wa.accelStruct = tlas;
					device->UpdateDescriptorSets(&wa, 1);
					NkPrintfOutput("[traceur-rtx] MATERIEL : BLAS de %u triangles (%.1f Mo), TLAS (%.1f Ko), "
								   "construites en %.0f ms\n",
								   (unsigned)(nv / 3u), (float64)device->GetAccelStructSize(blas) / 1048576.0,
								   (float64)device->GetAccelStructSize(tlas) / 1024.0,
								   (NkChrono::Now() - ta).ToMilliseconds());
				}
			}
			// les parametres fixes
			Params pr{};
			const float32 fw0[3] = {cam.target[0] - cam.oeil[0], cam.target[1] - cam.oeil[1],
									cam.target[2] - cam.oeil[2]};
			const float32 fl = math::NkSqrt(fw0[0] * fw0[0] + fw0[1] * fw0[1] + fw0[2] * fw0[2]);
			const float32 fw[3] = {fw0[0] / fl, fw0[1] / fl, fw0[2] / fl};
			float32 rt[3] = {-fw[2], 0.f, fw[0]}; // cross(fw, (0,1,0))
			const float32 rl = math::NkSqrt(rt[0] * rt[0] + rt[2] * rt[2]);
			rt[0] /= (rl > 1e-12f ? rl : 1e-12f);
			rt[2] /= (rl > 1e-12f ? rl : 1e-12f);
			const float32 up[3] = {rt[1] * fw[2] - rt[2] * fw[1], rt[2] * fw[0] - rt[0] * fw[2],
								   rt[0] * fw[1] - rt[1] * fw[0]};
			const float32 th = 18.f / (cam.focaleMM > 1.f ? cam.focaleMM : 1.f);
			Pose(pr.oeil, cam.oeil[0], cam.oeil[1], cam.oeil[2], th);
			Pose(pr.fw, fw[0], fw[1], fw[2], (float32)cam.L / (float32)cam.H);
			Pose(pr.rt, rt[0], rt[1], rt[2], (float32)cam.L);
			Pose(pr.up, up[0], up[1], up[2], (float32)cam.H);
			Pose(pr.sol, pq.soleilDir[0], pq.soleilDir[1], pq.soleilDir[2],
				 pq.cosSoleil); // (03/12/2026) le type de ciel ; avant 0.99998918f
			// (10/11/2026) le ciel en table : solE.w = hauteur, hor.w = largeur, off1.w = decalage (0 : degrade)
			Pose(pr.solE, pq.soleilE[0], pq.soleilE[1], pq.soleilE[2], (float32)pq.cielH);
			Pose(pr.zen, pq.zenith[0], pq.zenith[1], pq.zenith[2], pq.cielIntensite);
			Pose(pr.hor, pq.horizon[0], pq.horizon[1], pq.horizon[2], (float32)pq.cielW);
			Pose(pr.drap, r.withoutSun ? 1.f : 0.f, r.withoutSky ? 1.f : 0.f, r.withoutSources ? 1.f : 0.f,
				 r.withoutMaps ? 1.f : 0.f);
			// (13/11) les decalages AU BIT PRES (NkTcBits, relus par floatBitsToInt) : au-dela de 2^24 vec4, un
			// flottant les arrondissait
			Pose(pr.off0, NkTcBits(pq.offNoeuds), NkTcBits(pq.offTris), NkTcBits(pq.offSommets), NkTcBits(pq.offMats));
			Pose(pr.off1, NkTcBits(pq.offSources), (float32)pq.nSources, pq.totalPower, NkTcBits(pq.offCiel));
			// cartes[12].w (libre) : (10/11) la regularisation contre les lucioles (NkTcSettings.regulariser) ;
			// cartes[13].w : (10/11) le decalage du vernis et des paillettes (0 : aucun, ou `withoutClearcoat`)
			for (int32 c = 0; c < 16; ++c) {
				float32 w = 0.f;
				if (c == 12 && r.regulariser)
					w = 1.f;
				if (c == 13 && !r.withoutClearcoat)
					w = NkTcBits(pq.offVernis);
				if (c == 14 && r.argile)
					w = 1.f; // (10/11) cartes[14].w : le mode argile (0 dans les executables d'avant)
				if (c == 15)
					w = NkTcBits(
						pq.offObjet); // (11/11) cartes[15].w : cartes d'objet, masque, feuille mince (0 : aucun)
				// (20/11/2026) cartes[0].w : la table des portails ; cartes[1].w : leur nombre (0 : aucun,
				// l'image d'avant)
				if (c == 0 && pq.nPortails > 0)
					w = NkTcBits(pq.offPortails);
				if (c == 1 && pq.nPortails > 0)
					w = (float32)pq.nPortails;
				// (13/11) cartes[10].w : le rayon de la lentille (m ; 0 : le stenope d'avant) ; cartes[11].w : la
				// distance nette le long de l'axe (m) -- NkTcCamera.ouverture et miseAuPoint, comme Passe du processeur
				// (13/11) cartes[6].w : les candidates de l'echantillonnage des lampes (0 : 8, l'image d'avant)
				if (c == 5 && offMiddle > 0) // (13/11) cartes[5].w : le milieu participant (au bit pres)
					w = NkTcBits(offMiddle);
				// (03/12/2026) cartes[2].w : la table de l'absorption en volume (au bit pres ; 0 : aucune)
				if (c == 2 && pq.offAbsorption > 0)
					w = NkTcBits(pq.offAbsorption);
				if (c == 6 && r.risCandidats != 8)
					w = (float32)r.risCandidats;
				// (04/12/2026) cartes[3].w : la grille des lampes (0 : aucune, l'image d'avant)
				if (c == 3 && pq.offGrille > 0)
					w = NkTcBits(pq.offGrille);
				// (05/12/2026) cartes[4].w : le guide des chemins (0 : aucun, l'image d'avant)
				if (c == 4 && pq.offGuide > 0)
					w = NkTcBits(pq.offGuide);
				if (c == 10 && cam.ouverture > 0.f)
					w = (cam.focaleMM * 1e-3f) / (2.f * cam.ouverture);
				if (c == 11 && cam.ouverture > 0.f)
					w = cam.miseAuPoint > 0.f ? cam.miseAuPoint : fl;
				Pose(pr.cartes[c], (float32)pq.mapOff[c], (float32)pq.mapW[c], (float32)pq.mapH[c], w);
			}
			// (05/12/2026) LE GUIDE S'APPREND une fois par preparation (une preparation gardee le garde dans
			// bScene) : les parametres fixes sont poses (soleil, ciel, decalages, cartes), la scene et la TLAS en place
			if (!reprise && pq.offGuide > 0 && pq.guideCases > 0) {
				Pose(pr.p0, 0.f, 0.f, (float32)r.rebonds, ecretage);
				if (!ApprendreGuide(device, rtx, pq.nPortails > 0, count, pq.offGrille > 0, pq, layout, set, bScene,
									bUbo, pr, r))
					NkPrintfOutput(
						"[traceur-gpu] GUIDE NON APPRIS : les cumuls restent a zero, le rendu se fait sans guide\n");
			}
			const float64 msPrep = (NkChrono::Now() - t0).ToMilliseconds();
			// LES PASSES : 1 echantillon par pixel et par bande de 200 lignes par envoi (un envoi
			// trop long declencherait la remise a zero du pilote, TDR ~2 s sous Windows)
			const NkElapsedTime t1 = NkChrono::Now();
			// (13/11) LES ENVOIS SOUS 0,5 s (le 13/11 a 05 h, 20 reinitialisations du pilote nvlddmkm 153 : un envoi
			// qui depasse ~2 s est tue par Windows, et l'image sort noire) : la bande part a 64 lignes, double tant que
			// l'envoi reste sous 40 ms (200 au plus), se divise par deux des qu'il depasse 150 ms (8 au moins ; la nuit
			// aux 579 lampes : 382 ms avec 60 et 250) ; l'envoi le plus long est ecrit dans le journal
			int32 band = 64, minBand = 64, maxBand = 64;
			float64 maxSubmit = 0.0, firstSubmit = -1.0;
			int32 done = 0;
			// (13/11) L'ECHANTILLONNAGE ADAPTATIF (NkTcSettings.adaptSeuil) : apres `adaptMin` passes, le plancher de
			// luminance (une fraction de la moyenne de l'image) est pose, le nuanceur saute les pixels convergés ;
			// toutes les 8 passes, on relit les sommes et on s'arrete quand moins de 0,2 % des pixels restent actifs
			float32 floorValue = 0.f;
			NkVector<float32> s0, s3;
			int32 activesEnd = -1;
			// (13/11) un envoi d'ECHAUFFEMENT (une ligne, 0 echantillon : il n'ajoute que des zeros) : la mise en
			// memoire des tampons se paie sur un envoi qui ne calcule rien, pas sur une vraie bande
			{
				const NkElapsedTime tw = NkChrono::Now();
				Pose(pr.p0, 0.f, 0.f, (float32)r.rebonds, ecretage);
				Pose(pr.p1, 0.f, 1.f, mutation ? 1.f : 0.f, r.unRebond ? 1.f : 0.f);
				device->WriteBuffer(bUbo, &pr, sizeof(Params));
				NkICommandBuffer *cmd = device->CreateCommandBuffer(NkCommandBufferType::NK_CommandBufferType_Compute);
				cmd->Begin();
				if (zeroOnCard) {
					// (03/12/2026) la sortie remise a zero par la carte, AVANT le premier envoi qui la lit
					// puis y ajoute. La barriere : le remplissage (transfert, ecriture) acheve et visible avant le
					// nuanceur de calcul ; l'etat d'arrivee NK_ResourceState_Common donne MEMORY_READ | MEMORY_WRITE
					// (le nuanceur lit ET ecrit). NK_TRACEUR_ZERO_CARTE_MUTATION=1 : la CONTRE-EPREUVE -- la carte
					// n'efface que la premiere moitie des octets ; la sortie est rangee PAR SECTIONS (n vec4 chacune) :
					// les sections du bout, pour TOUS les pixels, heritent des sommes de l'image precedente (le banc
					// doit sortir rouge : q_seq_mut, 03/12 23:10).
					const char *zm = env::GetEnvVar("NK_TRACEUR_ZERO_CARTE_MUTATION");
					const bool moitie = zm && zm[0] == '1';
					const uint64 bytes = (uint64)n * 16u * sections;
					cmd->ClearBuffer(bOutput, 0u, 0u, moitie ? ((bytes / 2u) & ~(uint64)3u) : bytes);
					NkBufferBarrier bz{bOutput, NkResourceState::NK_ResourceState_Transfer_Dst,
									   NkResourceState::NK_ResourceState_Common,
									   NkPipelineStage::NK_PipelineStage_Transfer,
									   NkPipelineStage::NK_PipelineStage_Compute_Shader};
					cmd->Barrier(&bz, 1, nullptr, 0);
					if (bavard)
						NkPrintfOutput(
							"[traceur-gpu] PREPARATION GARDEE : sortie remise a zero PAR LA CARTE (%.1f Mo)%s\n",
							(float64)bytes / 1048576.0, moitie ? " -- MUTATION : la moitie seulement" : "");
				}
				cmd->BindComputePipeline(pipe);
				cmd->BindDescriptorSet(set, 0);
				cmd->Dispatch(((uint32)cam.L + 7u) / 8u, 1u, 1);
				cmd->UAVBarrier(bOutput);
				cmd->End();
				device->Submit(&cmd, 1);
				device->WaitIdle();
				device->DestroyCommandBuffer(cmd);
				if (bavard)
					NkPrintfOutput("[traceur-gpu] echauffement : %.1f ms\n", (NkChrono::Now() - tw).ToMilliseconds());
			}
			for (int32 s = 0; s < r.spp; ++s) {
				if (r.adaptThreshold > 0.f && floorValue > 0.f) {
					pr.cartes[9][3] = r.adaptThreshold;
					pr.cartes[8][3] = (float32)r.adaptMin;
					pr.cartes[7][3] = floorValue;
				}
				for (int32 y0 = 0; y0 < cam.H;) {
					const NkElapsedTime te0 = NkChrono::Now();
					// (17/11/2026) p0.y ne sert qu'a la graine : le numero de l'image dans la suite la decale (0 : la
					// graine d'avant, la meme suite par pixel d'une image a l'autre ; 1031 > les echantillons d'une
					// image)
					Pose(pr.p0, 1.f, (float32)(s + r.imageSeed * 1031), (float32)r.rebonds, ecretage);
					Pose(pr.p1, (float32)y0, (float32)band, mutation ? 1.f : 0.f, r.unRebond ? 1.f : 0.f);
					device->WriteBuffer(bUbo, &pr, sizeof(Params));
					NkICommandBuffer *cmd =
						device->CreateCommandBuffer(NkCommandBufferType::NK_CommandBufferType_Compute);
					cmd->Begin();
					cmd->BindComputePipeline(pipe);
					cmd->BindDescriptorSet(set, 0);
					cmd->Dispatch(((uint32)cam.L + 7u) / 8u, ((uint32)band + 7u) / 8u, 1);
					cmd->UAVBarrier(bOutput);
					cmd->End();
					device->Submit(&cmd, 1);
					device->WaitIdle();
					device->DestroyCommandBuffer(cmd);
					y0 += band;
					const float64 dt = (NkChrono::Now() - te0).ToMilliseconds();
					// le PREMIER envoi a part : il paie la mise en memoire des tampons (900 ms sur 305 Mo, mesure du
					// 13/11)
					if (firstSubmit < 0.0)
						firstSubmit = dt;
					else
						maxSubmit = dt > maxSubmit ? dt : maxSubmit;
					// (avant le 21/12) if (dt > 150.0 && bande > 8) bande = bande / 2 > 8 ? bande / 2 : 8;
					// else if (dt < 40.0 && bande < 200) bande = bande * 2 < 200 ? bande * 2 : 200;
					band = NextBand(band, dt, 8, 200);
					Reposer(dt);
					minBand = band < minBand ? band : minBand;
					maxBand = band > maxBand ? band : maxBand;
				}
				++done;
				if (r.maxSeconds > 0.f && (NkChrono::Now() - t1).ToMilliseconds() > (float64)r.maxSeconds * 1000.0)
					break;
				if (r.adaptThreshold > 0.f && done >= r.adaptMin && (done - r.adaptMin) % 8 == 0) {
					s0.Resize(n * 4);
					s3.Resize(n * 4);
					device->ReadBuffer(bOutput, s0.Data(), (uint64)n * 16u, 0);
					device->ReadBuffer(bOutput, s3.Data(), (uint64)n * 16u, (uint64)n * 48u);
					auto lum = [](const float32 *c) {
						// Luminance Rec. 709.
						return 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2];
					};
					if (floorValue <= 0.f) {
						float64 sm = 0.0;
						for (usize i = 0; i < n; ++i)
							sm += (float64)lum(&s0[i * 4]) / (float64)(s3[i * 4 + 2] > 0.f ? s3[i * 4 + 2] : 1.f);
						floorValue = (float32)(sm / (float64)n) * r.adaptRelativeFloor;
						floorValue = floorValue > 1e-6f ? floorValue : 1e-6f;
					}
					int32 actives = 0;
					for (usize i = 0; i < n; ++i) {
						const float32 nb = s3[i * 4 + 2];
						if (nb < (float32)r.adaptMin || nb <= 0.f) {
							++actives;
							continue;
						}
						const float32 m = lum(&s0[i * 4]) / nb;
						const float32 vv = s3[i * 4 + 1] / nb - m * m;
						const float32 v = (vv > 0.f ? vv : 0.f) / nb;
						if (math::NkSqrt(v) > r.adaptThreshold * (m > floorValue ? m : floorValue))
							++actives;
					}
					activesEnd = actives;
					if ((float64)actives < 0.002 * (float64)n)
						break;
				}
			}
			if (activesEnd >= 0)
				NkPrintfOutput("[traceur-gpu] ADAPTATIF : seuil %.3f, minimum %d, plancher %.5f ; %d passe(s), %d "
							   "pixel(s) encore actifs "
							   "(%.2f %%)\n",
							   (double)r.adaptThreshold, (int)r.adaptMin, (double)floorValue, (int)done,
							   (int)activesEnd, 100.0 * (float64)activesEnd / (float64)n);
			const float64 msRender = (NkChrono::Now() - t1).ToMilliseconds();
			NkVector<float32> o4;
			o4.Resize(n * 16);
			device->ReadBuffer(bOutput, o4.Data(), (uint64)n * 64u, 0);
			// (03/12/2026) LES RAYONS : la cinquieme section (un entier exact par pixel en flottant : moins de
			// 2^24 rayons par pixel et par image), sommee ici ; sans le compte, 0 comme avant
			uint64 rays = 0;
			if (count) {
				NkVector<float32> s4;
				s4.Resize(n * 4);
				device->ReadBuffer(bOutput, s4.Data(), (uint64)n * 16u, (uint64)n * 64u);
				for (usize i = 0; i < n; ++i)
					rays += (uint64)s4[i * 4];
			}
			if (bavard)
				NkPrintfOutput("[traceur-gpu] %dx%d, %d ech./pixel : preparation %.0f ms (compilation, tampons %.1f + "
							   "%.1f Mo), rendu %.2f s "
							   "(%.1f Mech./s)%s%s\n",
							   (int)cam.L, (int)cam.H, (int)done, msPrep, (float64)pq.scene.Size() * 4.0 / 1048576.0,
							   (float64)pq.cartes.Size() * 4.0 / 1048576.0, msRender / 1000.0,
							   msRender > 0.0 ? (float64)n * (float64)done / msRender / 1000.0 : 0.0,
							   mutation ? " -- MUTATION (rayons d'ombre coupes : pas d'ombre)" : "",
							   rtx ? " -- MATERIEL (rayQuery, plan RTX etape 3)" : "");
			if (bavard)
				NkPrintfOutput("[traceur-gpu] ENVOI LE PLUS LONG : %.1f ms, le premier %.1f ms (bandes de %d a %d "
							   "lignes ; borne visee "
							   "500 ms, le pilote coupe vers 2 s)%s\n",
							   maxSubmit, firstSubmit, (int)minBand, (int)maxBand,
							   (maxSubmit > 500.0 || firstSubmit > 500.0) ? " -- AU-DELA DE 500 ms" : "");
			if (Partage().part > 0) { // (21/12/2026)
				if (bavard)
					NkPrintfOutput(
						"[traceur-gpu] CARTE PARTAGEE (NK_CARTE_PARTAGE=%d) : repos %.0f ms compris dans le rendu\n",
						(int)Partage().part, Partage().repos);
				Partage().repos = 0.0;
			}
			bool ok = true;
			if (sommes) {
				// (17/11/2026) les sommes brutes a l'appelant (la vue progressive les ajoute et finit elle-meme)
				sommes->Swap(o4);
				if (sppDone)
					*sppDone = done;
			} else
				ok = NkTcFinaliserSommes(cam, r, png, o4.Data(), done, msRender, rays, stats);
			if (garder && !middle) {
				// (15/11/2026) LA PREPARATION EST GARDEE pour la vue suivante (CacheGPU) ; le paquet ne garde que ses
				// decalages : la scene et les cartes vivent desormais sur la carte graphique
				if (!reprise) {
					C.valid = true;
					C.device = device;
					C.rtx = rtx;
					C.rtxRequested = r.rtx;
					C.count = count; // (03/12/2026)
					C.L = cam.L;
					C.H = cam.H;
					C.sh = sh;
					C.layout = layout;
					C.set = set;
					C.pipe = pipe;
					C.bScene = bScene;
					C.bCartes = bCartes;
					C.bOutput = bOutput;
					C.bUbo = bUbo;
					C.blas = blas;
					C.tlas = tlas;
					C.blas2 = blas2;
					NkVector<float32> bigS; // les gros tableaux sortent du paquet AVANT la copie de ses decalages
					NkVector<uint32> bigC;
					pq.scene.Swap(bigS);
					pq.cartes.Swap(bigC);
					C.pq = pq;
					rtxEnd.d = nullptr; // le dispositif RTX appartient desormais au cache
				}
				++C.images;
				if (bavard || !reprise)
					NkPrintfOutput(
						"[traceur-gpu] PREPARATION GARDEE (NK_TRACEUR_GARDER=1) : image %u sur la meme preparation%s\n",
						(unsigned)C.images, reprise ? " (reprise)" : " (premiere)");
			} else {
				device->FreeDescriptorSet(set);
				device->DestroyBuffer(bScene);
				device->DestroyBuffer(bCartes);
				device->DestroyBuffer(bOutput);
				device->DestroyBuffer(bUbo);
				device->DestroyPipeline(pipe);
				device->DestroyShader(sh);
				if (rtx) {
					device->DestroyAccelStruct(tlas); // la TLAS d'abord : elle reference la BLAS
					device->DestroyAccelStruct(blas);
					device->DestroyAccelStruct(blas2); // invalide sans la BLAS en deux : rien a faire
				}
			}
			NkTcSetMedium(NkTcSettings{}); // (13/11) le milieu ne survit pas au rendu
			return ok;
		}

		bool NkTcRendreGPU(NkIDevice *device, const NkTcCamera &cam, const NkTcSettings &r, const char *png,
						   NkTcStats *stats, bool mutation) {
			return RenderInternal(device, cam, r, png, stats, mutation, nullptr, nullptr);
		}

		bool NkTcSommesGPU(NkIDevice *device, const NkTcCamera &cam, const NkTcSettings &r, NkVector<float32> &o4,
						   int32 *spp) {
			return RenderInternal(device, cam, r, nullptr, nullptr, false, &o4, spp);
		}

		// =====================================================================
		// (19/11/2026) ETAPE 5, BRIQUE 3 : LES RAYONS DES SONDES SUR LA CARTE
		// =====================================================================
		namespace {
			const char *kProbesPath = "Resources/NKRenderer/Shaders/PathTracer/NkSL/traceur_sondes.comp.nksl";

			// LA SOURCE : le traceur tel qu'il est sur le disque (le film le lit : il n'est pas modifie), sans son
			// point d'entree (la fonction reste, jamais appelee), deux lignes posees comme `c.sonde` du processeur (au
			// debut de chaque rebond : ni disque solaire ni emission vue ; pas de milieu), puis le point d'entree des
			// sondes. Une ancre introuvable : rien (la raison), l'appelant retombe sur le processeur.
			bool SourceSondes(NkString &src, const char **reason) {
				const NkString tr = NkFile::ReadAllText(kShaderPath);
				const NkString so = NkFile::ReadAllText(kProbesPath);
				if (tr.Empty() || so.Empty()) {
					*reason = "nuanceur introuvable (lancer depuis la racine Nkentseu)";
					return false;
				}
				const char *kLoop = "for (int rebond = 0; rebond <= maxR; ++rebond) {";
				const char *kMiddle = "int offM = floatBitsToInt(P.cartes[5].w);";
				const usize pathStart = tr.Find("vec3 Chemin(");
				const usize loop = pathStart == NkString::npos ? NkString::npos : tr.Find(kLoop, pathStart);
				const usize middle = loop == NkString::npos ? NkString::npos : tr.Find(kMiddle, loop);
				const usize entry = tr.RFind("@stage(compute)");
				if (pathStart == NkString::npos || loop == NkString::npos || middle == NkString::npos ||
					entry == NkString::npos || entry < middle) {
					*reason = "ancre du traceur introuvable (traceur_chemins.comp.nksl a change)";
					return false;
				}
				const usize loopEnd = loop + NkString(kLoop).Length();
				const usize middleEnd = middle + NkString(kMiddle).Length();
				src = "#define NK_SONDES 1\n";
				src.Append(tr.SubStr(0, loopEnd));
				src.Append("\n        spec = false; // (trr9) une sonde : ni disque solaire ni emission vue\n");
				src.Append(tr.SubStr(loopEnd, middleEnd - loopEnd));
				src.Append("\n        offM = 0; // (trr9) une sonde : sans milieu participant\n");
				src.Append(tr.SubStr(middleEnd, entry - middleEnd));
				// le point d'entree de l'image devient une fonction ordinaire (« @stage(compute) » et « @entry »
				// retires)
				NkString image = tr.SubStr(entry);
				const usize ent = image.Find("@entry");
				const usize vm = image.Find("void main()");
				if (ent == NkString::npos || vm == NkString::npos || vm < ent) {
					*reason = "point d'entree du traceur introuvable";
					return false;
				}
				src.Append(image.SubStr(vm, 5)); // « void »
				src.Append(" NkTcMainImageNonAppelee()");
				src.Append(image.SubStr(vm + NkString("void main()").Length()));
				src.Append("\n");
				src.Append(so);
				return true;
			}

			// la compilation Vulkan (le dispositif des sondes est toujours Vulkan) : le chemin de Compiler, depuis une
			// source
			::nkentseu::NkShaderHandle CompilerSondes(NkIDevice *device, const NkString &lu, bool rtx) {
				// const NkString src = rtx ? NkString("#define NK_RTX 1\n") + lu : lu; (28/12/2026) avant
				// NK_ENERGIE_AVANT
				NkString src = rtx ? NkString("#define NK_RTX 1\n") + lu : lu;
				if (const char *eb = env::GetEnvVar("NK_ENERGIE_AVANT")) // (28/12/2026) la loi d'avant, comme Compiler
					if (eb[0] == '1')
						src = NkString("#define NK_ENERGIE_AVANT 1\n") + src;
				NkSLCompiler slc;
				const NkSLCompileResult gl =
					slc.Compile(src, NkSLStage::NK_SLStage_Compute, NkSLTarget::NK_SLTarget_GLSL_Vulkan);
				if (!gl.success) {
					for (uint32 i = 0; i < gl.errors.Size() && i < 5; ++i)
						NkPrintfOutput("[sondes-gpu] NkSL, ligne %u : %s\n", (unsigned)gl.errors[i].line,
									   gl.errors[i].message.CStr());
					return ::nkentseu::NkShaderHandle{};
				}
				NkShaderDesc sd;
				sd.debugName = rtx ? "traceur_sondes_rtx" : "traceur_sondes";
				if (rtx) {
					const NkGLSLCompileResult spv =
						NkGLSLToSPIRV(NkSLStage::NK_SLStage_Compute, gl.source.CStr(), "main", 105u);
					if (!spv.success) {
						NkPrintfOutput("[sondes-gpu] GLSL -> SPIR-V refuse : %s\n", spv.errorLog ? spv.errorLog : "?");
						return ::nkentseu::NkShaderHandle{};
					}
					sd.AddSPIRV(NkShaderStage::NK_SLStage_Compute, spv.spirv.Data(), (uint64)spv.spirv.Size() * 4u);
					return device->CreateShader(sd);
				}
				const NkShaderConvertResult sp =
					NkShaderConverter::GlslToSpirv(gl.source, NkSLStage::NK_SLStage_Compute, "traceur_sondes");
				if (!sp.success) {
					NkPrintfOutput("[sondes-gpu] GLSL -> SPIR-V refuse\n");
					return ::nkentseu::NkShaderHandle{};
				}
				sd.AddSPIRV(NkShaderStage::NK_SLStage_Compute, sp.binary.Data(), (uint64)sp.binary.Size());
				return device->CreateShader(sd);
			}

			struct GpuProbes {
					NkIDevice *d = nullptr; // POSSEDE (sans fenetre)
					bool essaye = false, rtx = false;
					::nkentseu::NkShaderHandle sh;
					NkDescSetHandle layout, set;
					NkPipelineHandle pipe;
					NkBufferHandle bScene, bCartes, bOutput, bUbo;
					NkAccelStructHandle blas, tlas;
					bool scene = false; // la scene televersee (jusqu'a NkTcGPUProbesFinish)
					usize capacity = 0; // rayons que bOutput tient
					NkTcPacket pq;
					const char *reason = nullptr;
					bool reported = false;
					bool lumieresAReprendre =
						false; // la scene gardee d'une cuisson a l'autre : ses lumieres a reecrire
					usize sceneSize = 0u;
					int32 lots = 0; // le chrono d'une cuisson, ecrit par NkTcGPUProbesFinish
					float64 msEmballage = 0.0, msSubmit = 0.0, msCalcul = 0.0, msReadback = 0.0;
					float64 maxSubmit = 0.0; // (21/12/2026) le plus long envoi de la cuisson (ms)
			};

			GpuProbes &SG() {
				static GpuProbes s;
				return s;
			}

			void SondesTomberScene(GpuProbes &g) {
				if (!g.d || !g.scene)
					return;
				g.d->FreeDescriptorSet(g.set);
				g.d->DestroyBuffer(g.bScene);
				g.d->DestroyBuffer(g.bCartes);
				g.d->DestroyBuffer(g.bOutput);
				g.d->DestroyBuffer(g.bUbo);
				if (g.rtx) {
					g.d->DestroyAccelStruct(g.tlas);
					g.d->DestroyAccelStruct(g.blas);
				}
				g.pq = NkTcPacket{};
				g.scene = false;
				g.capacity = 0;
			}

			// le dispositif, le nuanceur et la chaine (une fois par course)
			bool ProbesOpen(GpuProbes &g) {
				if (g.essaye)
					return g.d != nullptr && g.pipe.IsValid();
				g.essaye = true;
				NkDeviceInitInfo init;
				init.api = NkGraphicsApi::NK_GraphicsApi_Vulkan;
				init.context.api = NkGraphicsApi::NK_GraphicsApi_Vulkan;
				init.context.vulkan.rayTracing = true;
				init.width = 64;
				init.height = 64;
				g.d = NkDeviceFactory::CreateForApi(NkGraphicsApi::NK_GraphicsApi_Vulkan, init);
				if (!g.d || !g.d->IsValid() || !g.d->GetCaps().computeShaders) {
					if (g.d)
						NkDeviceFactory::Destroy(g.d);
					g.d = nullptr;
					g.reason = "pas de dispositif Vulkan sans fenetre avec calcul";
					return false;
				}
				g.rtx = g.d->GetCaps().rayQuery;
				NkString src;
				if (!SourceSondes(src, &g.reason))
					return false;
				const NkElapsedTime tc = NkChrono::Now();
				g.sh = CompilerSondes(g.d, src, g.rtx);
				if (!g.sh.IsValid() && g.rtx) { // le lancer materiel refuse : le calcul
					g.rtx = false;
					g.sh = CompilerSondes(g.d, src, false);
				}
				if (!g.sh.IsValid()) {
					g.reason = "nuanceur des sondes refuse";
					return false;
				}
				NkDescriptorSetLayoutDesc ld;
				ld.Add(0, NkDescriptorType::NK_DescriptorType_Storage_Buffer, NkShaderStage::NK_SLStage_Compute);
				ld.Add(1, NkDescriptorType::NK_DescriptorType_Storage_Buffer, NkShaderStage::NK_SLStage_Compute);
				ld.Add(2, NkDescriptorType::NK_DescriptorType_Storage_Buffer, NkShaderStage::NK_SLStage_Compute);
				ld.Add(3, NkDescriptorType::NK_DescriptorType_Uniform_Buffer, NkShaderStage::NK_SLStage_Compute);
				if (g.rtx)
					ld.Add(4, NkDescriptorType::NK_DescriptorType_Acceleration_Structure,
						   NkShaderStage::NK_SLStage_Compute);
				g.layout = g.d->CreateDescriptorSetLayout(ld);
				NkComputePipelineDesc cpd;
				cpd.shader = g.sh;
				cpd.debugName = "traceur_sondes";
				cpd.descriptorSetLayouts.PushBack(g.layout);
				g.pipe = g.d->CreateComputePipeline(cpd);
				if (!g.pipe.IsValid()) {
					g.reason = "chaine de calcul des sondes refusee";
					return false;
				}
				NkPrintfOutput(
					"[sondes-gpu] dispositif des sondes : Vulkan sans fenetre, %s ; nuanceur compile en %.0f ms\n",
					g.rtx ? "lancer MATERIEL (rayQuery)" : "BVH en calcul", (NkChrono::Now() - tc).ToMilliseconds());
				return true;
			}

			// la scene preparee sur la carte (une fois par cuisson) ; la sortie tient `capacite` rayons
			bool SondesScene(GpuProbes &g, usize capacity) {
				if (g.scene && g.capacity >= capacity && !g.lumieresAReprendre)
					return true;
				// (19/11/2026) LES SEULES LUMIERES A LEUR PLACE : les sources et la table du ciel
				// (NkTcEmpaqueterLumieres) ecrites aux decalages du paquet d'avant, au lieu du paquet entier (225 Mo
				// refaits : ~0,6 s). Memes nombres de sources et meme table, sinon le chemin d'avant.
				// NK_SONDES_CARTE_PAQUET_ENTIER=1 : le chemin d'avant. Temoin NK_SONDES_CARTE_VERIF_LUMIERES=1 :
				// le tampon relu compare au paquet entier refait ; =2 : la table du ciel n'est pas ecrite (la
				// contre-epreuve : le temoin doit voir la difference).
				static const int32 sEntier = [] {
					const char *v = env::GetEnvVar("NK_SONDES_CARTE_PAQUET_ENTIER");
					return v && v[0] == '1' ? 1 : 0;
				}();
				static const int32 sVerif = [] {
					const char *v = env::GetEnvVar("NK_SONDES_CARTE_VERIF_LUMIERES");
					return v && (v[0] == '1' || v[0] == '2') ? (int32)(v[0] - '0') : 0;
				}();
				if (g.scene && g.capacity >= capacity && g.lumieresAReprendre && !sEntier) {
					const NkElapsedTime tl = NkChrono::Now();
					NkTcPacket pl;
					if (NkTcEmpaqueterLumieres(pl) && pl.nSources == g.pq.nSources && pl.cielW == g.pq.cielW &&
						pl.cielH == g.pq.cielH && (pl.cielW > 0) == (g.pq.offCiel > 0)) {
						const usize nS = (usize)pl.nSources * 16u; // flottants
						bool ok = true;
						if (nS > 0u)
							ok = g.d->WriteBuffer(g.bScene, pl.scene.Data(), (uint64)nS * 4u,
												  (uint64)g.pq.offSources * 16u);
						if (ok && pl.cielW > 0 && sVerif != 2)
							ok =
								g.d->WriteBuffer(g.bScene, pl.scene.Data() + nS,
												 (uint64)pl.cielW * (uint64)pl.cielH * 16u, (uint64)g.pq.offCiel * 16u);
						if (ok) {
							for (int32 a = 0; a < 3; ++a) {
								g.pq.soleilDir[a] = pl.soleilDir[a];
								g.pq.soleilE[a] = pl.soleilE[a];
								g.pq.zenith[a] = pl.zenith[a];
								g.pq.horizon[a] = pl.horizon[a];
							}
							g.pq.cielIntensite = pl.cielIntensite;
							g.pq.cosSoleil = pl.cosSoleil; // (03/12/2026) le type de ciel
							g.pq.totalPower = pl.totalPower;
							g.lumieresAReprendre = false;
							NkPrintfOutput("[sondes-gpu] scene gardee : lumieres ecrites a leur place en %.0f ms (%d "
										   "source(s), ciel %dx%d)\n",
										   (NkChrono::Now() - tl).ToMilliseconds(), (int)pl.nSources, (int)pl.cielW,
										   (int)pl.cielH);
							if (sVerif) {
								NkTcPacket pc;
								NkVector<float32> lu;
								lu.Resize(g.sceneSize);
								const bool lus = NkTcEmpaqueter(pc) && pc.scene.Size() == g.sceneSize &&
												 g.d->ReadBuffer(g.bScene, lu.Data(), (uint64)g.sceneSize * 4u, 0);
								usize deviations = 0, premier = 0;
								for (usize i = 0; lus && i < g.sceneSize; ++i)
									if (memory::NkMemCompare(lu.Data() + i, pc.scene.Data() + i, 4u) != 0) {
										if (deviations == 0)
											premier = i;
										++deviations;
									}
								bool amb = pc.cielIntensite == g.pq.cielIntensite && pc.totalPower == g.pq.totalPower &&
										   pc.cosSoleil == g.pq.cosSoleil;
								for (int32 a = 0; a < 3; ++a)
									amb = amb && pc.soleilDir[a] == g.pq.soleilDir[a] &&
										  pc.soleilE[a] == g.pq.soleilE[a] && pc.zenith[a] == g.pq.zenith[a] &&
										  pc.horizon[a] == g.pq.horizon[a];
								NkPrintfOutput(
									"[sondes-gpu] VERIF LUMIERES SEULES : %s (%llu flottant(s) differents sur %llu, le "
									"premier %llu ; "
									"ambiance %s)%s\n",
									!lus ? "ILLISIBLE"
										 : (deviations == 0 && amb ? "IDENTIQUE AU BIT au paquet entier" : "DIFFERENT"),
									(unsigned long long)deviations, (unsigned long long)g.sceneSize,
									(unsigned long long)premier, amb ? "identique" : "DIFFERENTE",
									sVerif == 2 ? " ; MUTATION : ciel non ecrit" : "");
							}
							return true;
						}
					}
				}
				// LES SEULES LUMIERES : la geometrie, les cartes et la BLAS sont celles de la cuisson d'avant
				// (l'appelant l'a dit en n'appelant pas NkTcSondesGPUOublier) ; seul le bloc de la scene (lumieres,
				// ciel) est reecrit
				if (g.scene && g.capacity >= capacity && g.lumieresAReprendre) {
					const NkElapsedTime tl = NkChrono::Now();
					NkTcPacket pq;
					if (NkTcEmpaqueter(pq) && pq.scene.Size() == g.sceneSize &&
						g.d->WriteBuffer(g.bScene, pq.scene.Data(), (uint64)pq.scene.Size() * 4u, 0)) {
						pq.scene = NkVector<float32>{};
						pq.cartes = NkVector<uint32>{};
						g.pq = pq;
						g.lumieresAReprendre = false;
						NkPrintfOutput("[sondes-gpu] scene gardee : lumieres reecrites en %.0f ms\n",
									   (NkChrono::Now() - tl).ToMilliseconds());
						return true;
					}
				}
				SondesTomberScene(g);
				g.lumieresAReprendre = false;
				const NkElapsedTime ts = NkChrono::Now();
				if (!NkTcEmpaqueter(g.pq)) {
					g.reason = "scene non preparee";
					return false;
				}
				// (19/11/2026) le detail du televersement (G6 : la premiere cuisson de la maison assemblee, ~10
				// s, dont ~9 s ici) : l'emballage, les tampons, les triangles ordonnes, les structures d'acceleration
				const NkElapsedTime tsEmb = NkChrono::Now();
				NkElapsedTime tsTampons = tsEmb, tsTris = tsEmb;
				NkBufferDesc bs = NkBufferDesc::Storage((uint64)g.pq.scene.Size() * 4u, false);
				bs.initialData = g.pq.scene.Data();
				bs.debugName = "sondes_scene";
				g.bScene = g.d->CreateBuffer(bs);
				NkBufferDesc bc =
					NkBufferDesc::Storage((uint64)(g.pq.cartes.Size() > 0u ? g.pq.cartes.Size() : 1u) * 4u, false);
				bc.initialData = g.pq.cartes.Size() > 0u ? (const void *)g.pq.cartes.Data() : nullptr;
				bc.debugName = "sondes_cartes";
				g.bCartes = g.d->CreateBuffer(bc);
				NkBufferDesc bo = NkBufferDesc::Storage((uint64)capacity * 32u, false);
				bo.debugName = "sondes_rayons";
				g.bOutput = g.d->CreateBuffer(bo);
				g.bUbo = g.d->CreateBuffer(NkBufferDesc::Uniform(sizeof(Params)));
				if (!g.bScene.IsValid() || !g.bCartes.IsValid() || !g.bOutput.IsValid() || !g.bUbo.IsValid()) {
					g.reason = "tampons des sondes refuses";
					g.scene = true; // pour les liberer
					SondesTomberScene(g);
					return false;
				}
				g.set = g.d->AllocateDescriptorSet(g.layout);
				NkDescriptorWrite w[3]{};
				const NkBufferHandle b[3] = {g.bScene, g.bCartes, g.bOutput};
				for (uint32 i = 0; i < 3; ++i) {
					w[i].set = g.set;
					w[i].binding = i;
					w[i].type = NkDescriptorType::NK_DescriptorType_Storage_Buffer;
					w[i].buffer = b[i];
				}
				g.d->UpdateDescriptorSets(w, 3);
				g.d->BindUniformBuffer(g.set, 3, g.bUbo);
				g.scene = true;
				g.capacity = capacity;
				tsTampons = NkChrono::Now();
				tsTris = tsTampons;
				if (g.rtx) {
					NkVector<float32> pos;
					if (!NkTcTrianglesOrdonnes(pos)) {
						g.reason = "triangles de la scene absents";
						SondesTomberScene(g);
						return false;
					}
					tsTris = NkChrono::Now();
					const uint32 nv = (uint32)(pos.Size() / 3u);
					NkVector<uint32> idx;
					idx.Resize(nv);
					for (uint32 i = 0; i < nv; ++i)
						idx[i] = i;
					NkBlasDesc bd;
					bd.positions = pos.Data();
					bd.vertexCount = nv;
					bd.indices = idx.Data();
					bd.indexCount = nv;
					bd.opaque = false;
					bd.debugName = "sondes_blas";
					g.blas = g.d->CreateBottomLevelAS(bd);
					NkTlasInstance inst;
					inst.blas = g.blas;
					NkTlasDesc td;
					td.instances = &inst;
					td.instanceCount = 1;
					td.debugName = "sondes_tlas";
					g.tlas = g.blas.IsValid() ? g.d->CreateTopLevelAS(td) : NkAccelStructHandle::Null();
					if (!g.tlas.IsValid()) {
						g.reason = "structures d'acceleration des sondes refusees";
						SondesTomberScene(g);
						return false;
					}
					NkDescriptorWrite wa{};
					wa.set = g.set;
					wa.binding = 4;
					wa.type = NkDescriptorType::NK_DescriptorType_Acceleration_Structure;
					wa.accelStruct = g.tlas;
					g.d->UpdateDescriptorSets(&wa, 1);
				}
				const NkElapsedTime tsEnd = NkChrono::Now();
				NkPrintfOutput("[sondes-gpu] scene televersee en %.0f ms (%.1f + %.1f Mo, %u rayons par lot)%s ; "
							   "emballage %.0f, tampons %.0f, "
							   "triangles ordonnes %.0f, structures %.0f ms\n",
							   (tsEnd - ts).ToMilliseconds(), (float64)g.pq.scene.Size() * 4.0 / 1048576.0,
							   (float64)g.pq.cartes.Size() * 4.0 / 1048576.0, (unsigned)capacity,
							   g.rtx ? " ; BLAS + TLAS" : "", (tsEmb - ts).ToMilliseconds(),
							   (tsTampons - tsEmb).ToMilliseconds(), (tsTris - tsTampons).ToMilliseconds(),
							   (tsEnd - tsTris).ToMilliseconds());
				g.sceneSize = g.pq.scene.Size();
				g.pq.scene = NkVector<float32>{}; // sur la carte : la copie du processeur ne sert plus (les
												  // decalages restent)
				g.pq.cartes = NkVector<uint32>{};
				return true;
			}

			uint64 ProbeBlend(uint64 x) { // splitmix64 : la graine d'un rayon depuis celle de sa sonde
				x += 0x9E3779B97F4A7C15ULL;
				x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
				x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
				return x ^ (x >> 31);
			}
		} // namespace

		bool NkTcSondesGPU(const float32 *orig3, int32 m, const float32 *dirs, int32 n, const uint64 *graines,
						   float32 dmax, const NkTcSettings &r, float32 *rad3, float32 *dist, uint8 *dos,
						   uint64 *rays) {
			GpuProbes &g = SG();
			if (!orig3 || !dirs || !graines || !rad3 || !dist || !dos || m <= 0 || n <= 0)
				return false;
			const usize total = (usize)m * (usize)n;
			if (!ProbesOpen(g) || !SondesScene(g, total)) {
				if (!g.reported) {
					g.reported = true;
					NkPrintfOutput("[sondes-gpu] REPLI SUR LE PROCESSEUR : %s\n", g.reason ? g.reason : "?");
				}
				return false;
			}
			// NK_SONDES_CARTE_GRAINE=<k> : un autre tirage (le banc mesure le bruit d'une cuisson a l'autre)
			static const uint64 sOffset = [] {
				const char *v = env::GetEnvVar("NK_SONDES_CARTE_GRAINE");
				uint64 d = 0u;
				if (v)
					for (const char *c = v; *c >= '0' && *c <= '9'; ++c)
						d = d * 10u + (uint64)(*c - '0');
				return d * 0xD1B54A32D192ED03ULL;
			}();
			const NkElapsedTime t0 = NkChrono::Now();
			// l'entree : (origine, dmax), (direction, graine en bits) par rayon, sonde par sonde
			NkVector<float32> io;
			io.Resize(total * 8u);
			for (int32 j = 0; j < m; ++j)
				for (int32 i = 0; i < n; ++i) {
					const usize k = (usize)j * (usize)n + (usize)i;
					float32 *e = io.Data() + k * 8u;
					e[0] = orig3[j * 3];
					e[1] = orig3[j * 3 + 1];
					e[2] = orig3[j * 3 + 2];
					e[3] = dmax;
					e[4] = dirs[k * 3u];
					e[5] = dirs[k * 3u + 1u];
					e[6] = dirs[k * 3u + 2u];
					e[7] = NkTcBits((int32)(uint32)(ProbeBlend((graines[j] + sOffset) ^
															   ((uint64)(uint32)i * 0x9E3779B97F4A7C15ULL)) >>
													32));
				}
			const NkElapsedTime t1 = NkChrono::Now();
			if (!g.d->WriteBuffer(g.bOutput, io.Data(), (uint64)total * 32u, 0))
				return false;
			const NkElapsedTime t2 = NkChrono::Now();
			// les parametres : ceux de l'image (RenderInternal), sans camera, sans lentille, sans milieu, sans mutation
			const NkTcPacket &pq = g.pq;
			Params pr{};
			Pose(pr.sol, pq.soleilDir[0], pq.soleilDir[1], pq.soleilDir[2],
				 pq.cosSoleil); // (03/12/2026) le type de ciel ; avant 0.99998918f
			Pose(pr.solE, pq.soleilE[0], pq.soleilE[1], pq.soleilE[2], (float32)pq.cielH);
			Pose(pr.zen, pq.zenith[0], pq.zenith[1], pq.zenith[2], pq.cielIntensite);
			Pose(pr.hor, pq.horizon[0], pq.horizon[1], pq.horizon[2], (float32)pq.cielW);
			Pose(pr.drap, r.withoutSun ? 1.f : 0.f, r.withoutSky ? 1.f : 0.f, r.withoutSources ? 1.f : 0.f,
				 r.withoutMaps ? 1.f : 0.f);
			Pose(pr.off0, NkTcBits(pq.offNoeuds), NkTcBits(pq.offTris), NkTcBits(pq.offSommets), NkTcBits(pq.offMats));
			Pose(pr.off1, NkTcBits(pq.offSources), (float32)pq.nSources, pq.totalPower, NkTcBits(pq.offCiel));
			for (int32 c = 0; c < 16; ++c) {
				float32 w = 0.f;
				if (c == 12 && r.regulariser)
					w = 1.f;
				if (c == 13 && !r.withoutClearcoat)
					w = NkTcBits(pq.offVernis);
				if (c == 14 && r.argile)
					w = 1.f;
				if (c == 15)
					w = NkTcBits(pq.offObjet);
				if (c == 6 && r.risCandidats != 8)
					w = (float32)r.risCandidats;
				Pose(pr.cartes[c], (float32)pq.mapOff[c], (float32)pq.mapW[c], (float32)pq.mapH[c], w);
			}
			// les envois : 262 144 rayons au plus chacun (un lot de 256 sondes x 768 = 196 608 : UN envoi ; serie z11 :
			// 6 envois de 32 768 et une attente apres chacun, 44 ms par lot), 256 rayons par ligne
			const uint32 kLine = 256u,
						 kSubmit = RaysPerSubmit(); // (21/12/2026) 262144u, moins quand la carte est partagee
			for (usize premier = 0; premier < total; premier += kSubmit) {
				const uint32 nb = (uint32)(total - premier < (usize)kSubmit ? total - premier : (usize)kSubmit);
				Pose(pr.p0, 1.f, 0.f, (float32)r.rebonds, r.ecretage);
				Pose(pr.p1, (float32)premier, 0.f, 0.f, r.unRebond ? 1.f : 0.f);
				Pose(pr.rt, 0.f, 0.f, 0.f, (float32)kLine);
				Pose(pr.up, 0.f, 0.f, 0.f, (float32)nb);
				g.d->WriteBuffer(g.bUbo, &pr, sizeof(Params));
				NkICommandBuffer *cmd = g.d->CreateCommandBuffer(NkCommandBufferType::NK_CommandBufferType_Compute);
				cmd->Begin();
				cmd->BindComputePipeline(g.pipe);
				cmd->BindDescriptorSet(g.set, 0);
				cmd->Dispatch(kLine / 8u, ((nb + kLine - 1u) / kLine + 7u) / 8u, 1);
				cmd->UAVBarrier(g.bOutput);
				cmd->End();
				const NkElapsedTime te = NkChrono::Now();
				g.d->Submit(&cmd, 1);
				g.d->WaitIdle();
				g.d->DestroyCommandBuffer(cmd);
				const float64 dt = (NkChrono::Now() - te).ToMilliseconds();
				g.maxSubmit = dt > g.maxSubmit ? dt : g.maxSubmit;
				Reposer(dt); // (21/12/2026) NK_CARTE_PARTAGE : la carte aux autres
			}
			const NkElapsedTime t3 = NkChrono::Now();
			if (!g.d->ReadBuffer(g.bOutput, io.Data(), (uint64)total * 32u, 0))
				return false;
			const NkElapsedTime t4 = NkChrono::Now();
			g.lots += 1;
			g.msEmballage += (t1 - t0).ToMilliseconds();
			g.msSubmit += (t2 - t1).ToMilliseconds();
			g.msCalcul += (t3 - t2).ToMilliseconds();
			g.msReadback += (t4 - t3).ToMilliseconds();
			for (usize k = 0; k < total; ++k) {
				const float32 *e = io.Data() + k * 8u;
				rad3[k * 3u] = e[0];
				rad3[k * 3u + 1u] = e[1];
				rad3[k * 3u + 2u] = e[2];
				dist[k] = e[3];
				dos[k] = (uint8)(e[4] > 1.5f ? 2u : (e[4] > 0.5f ? 1u : 0u));
			}
			if (rays)
				*rays += (uint64)total;
			return true;
		}

		// (19/11/2026) BRIQUE 3, SUITE : LE LOT ENTIER SUR LA CARTE. Le tampon de sortie, en vec4 :
		// [0, 2R) les rayons (R = m x n), [bS, bS + 3m) les sondes (origine et dmax ; quaternion ; graine), [bT, bT +
		// 128m) les texels (2 vec4 par texel, 64 texels par sonde). Trois envois : les rayons (mode 1, directions
		// tirees sur la carte), la reduction (mode 2, un groupe de 8 x 8 par sonde) ; on ne relit que les texels (m x 2
		// Ko).
		bool NkTcSondesLotGPU(const float32 *sonde8, const uint64 *graines, int32 m, int32 n, float32 backThreshold,
							  bool mutation, const NkTcSettings &r, float32 *texels8, uint64 *rays) {
			GpuProbes &g = SG();
			if (!sonde8 || !graines || !texels8 || m <= 0 || n <= 0)
				return false;
			const usize R = (usize)m * (usize)n;
			const usize bS = 2u * R, bT = bS + 3u * (usize)m, end = bT + 128u * (usize)m;
			if (!ProbesOpen(g) || !SondesScene(g, (end + 1u) / 2u)) {
				if (!g.reported) {
					g.reported = true;
					NkPrintfOutput("[sondes-gpu] REPLI SUR LE PROCESSEUR : %s\n", g.reason ? g.reason : "?");
				}
				return false;
			}
			static const uint64 sOffset = [] { // NK_SONDES_CARTE_GRAINE=<k> : un autre tirage (comme NkTcSondesGPU)
				const char *v = env::GetEnvVar("NK_SONDES_CARTE_GRAINE");
				uint64 d = 0u;
				if (v)
					for (const char *c = v; *c >= '0' && *c <= '9'; ++c)
						d = d * 10u + (uint64)(*c - '0');
				return d * 0xD1B54A32D192ED03ULL;
			}();
			const NkElapsedTime t0 = NkChrono::Now();
			NkVector<float32> in;
			in.Resize((usize)m * 12u);
			for (int32 j = 0; j < m; ++j) {
				float32 *e = in.Data() + (usize)j * 12u;
				for (int32 q = 0; q < 8; ++q)
					e[q] = sonde8[j * 8 + q];
				e[8] = NkTcBits((int32)(uint32)(ProbeBlend(graines[j] + sOffset) >> 32));
				e[9] = e[10] = e[11] = 0.f;
			}
			const NkElapsedTime t1 = NkChrono::Now();
			if (!g.d->WriteBuffer(g.bOutput, in.Data(), (uint64)m * 48u, (uint64)bS * 16u))
				return false;
			const NkElapsedTime t2 = NkChrono::Now();
			const NkTcPacket &pq = g.pq;
			Params pr{};
			Pose(pr.sol, pq.soleilDir[0], pq.soleilDir[1], pq.soleilDir[2],
				 pq.cosSoleil); // (03/12/2026) le type de ciel ; avant 0.99998918f
			Pose(pr.solE, pq.soleilE[0], pq.soleilE[1], pq.soleilE[2], (float32)pq.cielH);
			Pose(pr.zen, pq.zenith[0], pq.zenith[1], pq.zenith[2], pq.cielIntensite);
			Pose(pr.hor, pq.horizon[0], pq.horizon[1], pq.horizon[2], (float32)pq.cielW);
			Pose(pr.drap, r.withoutSun ? 1.f : 0.f, r.withoutSky ? 1.f : 0.f, r.withoutSources ? 1.f : 0.f,
				 r.withoutMaps ? 1.f : 0.f);
			Pose(pr.off0, NkTcBits(pq.offNoeuds), NkTcBits(pq.offTris), NkTcBits(pq.offSommets), NkTcBits(pq.offMats));
			Pose(pr.off1, NkTcBits(pq.offSources), (float32)pq.nSources, pq.totalPower, NkTcBits(pq.offCiel));
			for (int32 c = 0; c < 16; ++c) {
				float32 w = 0.f;
				if (c == 12 && r.regulariser)
					w = 1.f;
				if (c == 13 && !r.withoutClearcoat)
					w = NkTcBits(pq.offVernis);
				if (c == 14 && r.argile)
					w = 1.f;
				if (c == 15)
					w = NkTcBits(pq.offObjet);
				if (c == 6 && r.risCandidats != 8)
					w = (float32)r.risCandidats;
				Pose(pr.cartes[c], (float32)pq.mapOff[c], (float32)pq.mapW[c], (float32)pq.mapH[c], w);
			}
			Pose(pr.fw, backThreshold, mutation ? 1.f : 0.f, 0.f, 0.f);
			auto envoyer = [&](uint32 gx, uint32 gy) {
				g.d->WriteBuffer(g.bUbo, &pr, sizeof(Params));
				NkICommandBuffer *cmd = g.d->CreateCommandBuffer(NkCommandBufferType::NK_CommandBufferType_Compute);
				cmd->Begin();
				cmd->BindComputePipeline(g.pipe);
				cmd->BindDescriptorSet(g.set, 0);
				cmd->Dispatch(gx, gy, 1);
				cmd->UAVBarrier(g.bOutput);
				cmd->End();
				const NkElapsedTime te = NkChrono::Now();
				g.d->Submit(&cmd, 1);
				g.d->WaitIdle();
				g.d->DestroyCommandBuffer(cmd);
				const float64 dt = (NkChrono::Now() - te).ToMilliseconds();
				g.maxSubmit = dt > g.maxSubmit ? dt : g.maxSubmit;
				Reposer(dt); // (21/12/2026) NK_CARTE_PARTAGE : la carte aux autres
			};
			// mode 1 : les rayons, 262 144 au plus par envoi, 256 par ligne
			const uint32 kLine = 256u,
						 kSubmit = RaysPerSubmit(); // (21/12/2026) 262144u, moins quand la carte est partagee
			for (usize premier = 0; premier < R; premier += kSubmit) {
				const uint32 nb = (uint32)(R - premier < (usize)kSubmit ? R - premier : (usize)kSubmit);
				Pose(pr.oeil, (float32)n, (float32)bS, (float32)bT, 1.f);
				Pose(pr.p0, 1.f, 0.f, (float32)r.rebonds, r.ecretage);
				Pose(pr.p1, (float32)premier, 0.f, 0.f, r.unRebond ? 1.f : 0.f);
				Pose(pr.rt, 0.f, 0.f, 0.f, (float32)kLine);
				Pose(pr.up, 0.f, 0.f, 0.f, (float32)nb);
				envoyer(kLine / 8u, ((nb + kLine - 1u) / kLine + 7u) / 8u);
			}
			// mode 2 : la reduction, un groupe de 8 x 8 (un fil par texel) par sonde
			Pose(pr.oeil, (float32)n, (float32)bS, (float32)bT, 2.f);
			Pose(pr.up, 0.f, 0.f, 0.f, (float32)m);
			envoyer((uint32)m, 1u);
			const NkElapsedTime t3 = NkChrono::Now();
			if (!g.d->ReadBuffer(g.bOutput, texels8, (uint64)m * 128u * 16u, (uint64)bT * 16u))
				return false;
			const NkElapsedTime t4 = NkChrono::Now();
			g.lots += 1;
			g.msEmballage += (t1 - t0).ToMilliseconds();
			g.msSubmit += (t2 - t1).ToMilliseconds();
			g.msCalcul += (t3 - t2).ToMilliseconds();
			g.msReadback += (t4 - t3).ToMilliseconds();
			if (rays)
				*rays += (uint64)R;
			return true;
		}

		void NkTcGPUProbesFinish() {
			GpuProbes &g = SG();
			if (g.lots > 0)
				NkPrintfOutput(
					"[sondes-gpu] %d lot(s) : emballage %.0f ms, envoi %.0f ms, calcul %.0f ms, relecture %.0f ms\n",
					(int)g.lots, g.msEmballage, g.msSubmit, g.msCalcul, g.msReadback);
			if (Partage().part > 0) { // (21/12/2026)
				NkPrintfOutput("[sondes-gpu] CARTE PARTAGEE (NK_CARTE_PARTAGE=%d) : envoi le plus long %.1f ms, repos "
							   "%.0f ms compris dans le calcul\n",
							   (int)Partage().part, g.maxSubmit, Partage().repos);
				Partage().repos = 0.0;
			}
			g.maxSubmit = 0.0;
			g.lots = 0;
			g.msEmballage = g.msSubmit = g.msCalcul = g.msReadback = 0.0;
			g.lumieresAReprendre = g.scene; // la scene reste ; la prochaine cuisson reprend ses lumieres
		}

		void NkTcSondesGPUOublier() {
			GpuProbes &g = SG();
			SondesTomberScene(g);
			g.lumieresAReprendre = false;
		}

	} // namespace renderer
} // namespace nkentseu
