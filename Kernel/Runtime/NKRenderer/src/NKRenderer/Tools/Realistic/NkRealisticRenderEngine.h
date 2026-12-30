/**
 * @file NkRealisticRenderEngine.h
 * @brief L'API du rendu réaliste dans le moteur, appelable par toute application 3D sans connaître NKCraft.
 * @details (13/11/2026) L'API DU RENDU REALISTE DANS LE MOTEUR. Rodolf (13/11) : « ces systemes de rendu seront
 *          utilises dans toutes nos applications 3D : Noge, NKScena, NKAnima, etc. ». Ce que NKCraft calculait lui-meme
 *          (NKCraft/Render/NkRealisticRender.cpp) et qu'une autre application doit pouvoir appeler SANS connaitre NKCraft :
 *            - l'effet d'une ambiance prereglee (soleil, ciel, lampes, exposition, etalonnage, echantillons minimum) ;
 *            - le soleil du temps reel (direction, couleur par la transmission de l'air, intensite) ;
 *            - la nuit du temps reel (ciel cache, fond de nuit, pas d'IBL du ciel, ciel procedural presque noir, vitre en
 *              miroir sombre) et l'ambiance (IBL) qui en decoule ;
 *            - la cle d'exposition du temps reel (x 1,5 : NkClaySettings.h, kNkClayRealtimeKey).
 *          Le moteur CALCULE ; l'HOTE (NKCraft par NkDemo3DHost, demain Noge, NKScena, NkAnimaEditor par leur NkRenderer de
 *          vue) APPLIQUE. Le traceur (NkTraceurChemins / NkTraceurGPU), la finition, le debruiteur et le volumetrique sont
 *          deja dans le moteur (Tools/PathTracer).
 *
 *          OU CHAQUE APPLICATION S'Y BRANCHERA (ecrit, pas fait) :
 *            - Noge : sa vue (NkRenderer) applique NkRrRealtimeSun / NkRrRealtimeNight a son ciel et a son IBL ; un
 *              adaptateur ECS (maillages + materiaux) -> NkScArchviz donne la scene au traceur (NkTcPrepare / NkTcRender) ;
 *            - NKScena : idem depuis son graphe de scene ; le rendu final hors ligne par le traceur ;
 *            - NkAnimaEditor : la vue d'animation applique les ambiances ; une image du personnage par le traceur.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKREALISTICRENDERENGINE_H__
#define __NKENTSEU_NKRENDERER_NKREALISTICRENDERENGINE_H__

#include "NKCore/NkTypes.h"
#include "NKRenderer/Tools/Realistic/NkAmbiences.h"
#include "NKRenderer/Tools/PathTracer/NkSceneArchviz.h"
#include "NKRenderer/Tools/PathTracer/NkIrradianceProbes.h"
#include "NKRenderer/Tools/PathTracer/NkPathTracerCore.h"
#include "NKRHI/Core/NkTypes.h"

namespace nkentseu {
	namespace renderer {
		class NkRenderer;

		/// @brief L'EFFET D'UNE AMBIANCE PREREGLEE : ce qu'elle pose dans les reglages d'un rendu (deplace de
		/// NkRealisticRender.cpp, AmbianceDansListe, a l'identique).
		struct NkRrAmbianceEffect {
				float32 soleil[3] = {0.f, 0.f, 0.f}; ///< azimut, hauteur (0,5 deg au moins), force du temps reel
				float32 turbidite = 3.f; ///< Trouble de l'atmosphère.
				float32 shownSky = 1.f; ///< Intensité du ciel affiché.
				const char *ambianceDesc =
					"jour";				 ///< l'ambiance de la description : « jour » (lampes eteintes) ou « soir »
				bool descSoleil = false; ///< le soleil de la description (traceur) : faux la nuit
				float32 descSol[6] = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f}; ///< azimut, hauteur, lux, r, g, b
				bool withoutSun = false;							 ///< la nuit : ni soleil...
				bool withoutSky = false;							 ///< ... ni ciel
				bool withoutEmission = false;						 ///< le jour : les lampes eteintes
				bool expoAuto = true; ///< Vrai pour l'exposition automatique.
				float32 key = 0.18f; ///< la cle de l'exposition automatique (celle du traceur)
				float32 contraste = 1.f, saturation = 1.f, chaleur = 0.f; ///< Contraste, saturation et chaleur.
				int32 indexAmbiance = -1; ///< Indice de l'ambiance, -1 sans ambiance.
				int32 tracerMinSpp = 0; ///< Échantillons minimaux du traceur.
		};

		/// @brief Les réglages d'un rendu pour une ambiance donnée.
		/// @param a L'ambiance.
		/// @return Les effets de l'ambiance.
		NkRrAmbianceEffect NkRrAmbientEffect(const NkAmbiance &a);

		/// @brief la transmission de l'air au soleil d'une hauteur donnee (Rayleigh + aerosols de la turbidite), rgb
		void NkRrTransmissionSoleil(float32 heightDeg, float32 turbidite, float32 *rgb3);

		/// @brief LE SOLEIL DU TEMPS REEL : direction (vers la scene), couleur (la transmission relative au zenith,
		///        maximum
		/// 1), intensite (la force ; avec `physique`, attenuee par la transmission verte) ; `blanc` : un soleil blanc
		/// (l'argile en jour neutre)
		struct NkRrRealtimeSun {
				float32 dir[3] = {0.f, -1.f, 0.f}; ///< Direction du soleil.
				float32 color[3] = {1.f, 1.f, 1.f}; ///< Couleur du soleil.
				float32 intensite = 0.f; ///< Intensité.
		};

		/// @brief Le soleil temps réel d'une position.
		/// @param azimutDeg Azimut en degrés.
		/// @param heightDeg Hauteur en degrés.
		/// @param force Force.
		/// @param turbidite Trouble de l'atmosphère.
		/// @param physical Vrai pour le ciel physique.
		/// @param white Point blanc.
		/// @return Le soleil.
		NkRrRealtimeSun NkRrComputeSun(float32 azimutDeg, float32 heightDeg, float32 force, float32 turbidite,
										   bool physical, bool white);

		/// @brief LA NUIT DU TEMPS REEL (banc du 13/11 : vitre sombre, lampes non brulees, piece lisible). `withoutSky`
		///        : la
		/// scene n'a pas de ciel ; `prereglee` : une ambiance prereglee est posee. La nuit n'existe qu'avec les deux.
		/// NK_NUIT_MUTATION=1 : la contre-epreuve du banc de la nuit (fond, IBL et vitre d'avant ; le ciel reste
		/// cache).
		struct NkRrRealtimeNight {
				bool cielCache = false; ///< le ciel n'est pas dessine (son modele 0 restait un aplat clair)
				bool night = false;		///< pas d'IBL du ciel ; ciel procedural presque noir ; vitre en miroir sombre
				bool nightBackground =
					false; ///< le fond derriere la vitre (sinon clair, brule en blanc par l'exposition)
				float32 background[3] = {0.006f, 0.008f, 0.014f}; ///< Couleur du fond de nuit.
				float32 cielProcedural[3] = {0.004f, 0.005f, 0.008f}; ///< haut, horizon et sol du ciel procedural
				float32 vitreAlbedo[3] = {0.02f, 0.022f, 0.028f};	  ///< la vitre de nuit : PBR opaque...
				float32 vitreRugosite = 0.05f;						  ///< ... lisse (reste le reflet de la piece)
		};

		/// @brief Le rendu temps réel de la nuit.
		/// @param withoutSky Vrai sans ciel.
		/// @param prereglee Vrai pour la version préréglée.
		/// @return Le fond de nuit.
		NkRrRealtimeNight NkRrComputeNight(bool withoutSky, bool prereglee);

		/// @brief L'AMBIANCE (IBL) DU TEMPS REEL : la porte du moteur borne l'intensite a 2, la teinte (blanc x
		///        facteur) porte
		/// le reste ; 0 sans IBL ou la nuit
		struct NkRrRealtimeAmbient {
				float32 intensite = 0.f; ///< Intensité de l'ambiant.
				float32 tint[3] = {1.f, 1.f, 1.f}; ///< Teinte de l'ambiant.
		};

		/// @brief L'ambiant temps réel.
		/// @param force Force.
		/// @param withoutIbl Vrai sans éclairage par image.
		/// @param night Vrai la nuit.
		/// @return L'ambiant.
		NkRrRealtimeAmbient NkRrComputeAmbient(float32 force, bool withoutIbl, bool night);

		/// @brief (17/11/2026, temps-reel-realiste) LA PARITE SOLEIL / CIEL AVEC LE TRACEUR. Le soleil d'une ambiance
		///        avait
		/// deux reglages sans lien : une « force » du temps reel (6 le jour, a la main) et un eclairement du traceur
		/// (80 000 lux -> 80). Et le ciel du temps reel (IBL, ciel des sondes) suit la force du soleil (mesure du 17/11
		/// : forces 6 et 80, exposition libre, MEME image, b* -2,1 les deux fois). Le rapport soleil / ciel du temps
		/// reel etait donc 80 / 6 fois plus petit qu'au traceur : la piece n'etait eclairee que par le ciel (cyan, sans
		/// tache de soleil). Ici : la force devient l'eclairement du traceur (lux x 1e-3) et le ciel est divise
		/// d'autant, il garde son niveau d'avant. Sans lux, ou force deja >= lux x 1e-3 : rien ne change (facteur 1).
		void NkRrPariteSoleilCiel(float32 force, float32 lux, float32 *forceOut, float32 *skyFactor);

		/// @brief la cle d'exposition automatique du temps reel pour une cle du traceur (x kNkClayRealtimeKey) ; 0,18
		///        sans cle
		float32 NkRrRealtimeKey(float32 tracerKey);

		// ── LE TRACEUR : le soleil et le ciel physique de la description (deplaces de DescriptionCielSoleil) ──────
		/// @brief le soleil d'une description dans la scene du traceur : `sol6` = azimut, hauteur (deg), lux, r, g, b
		/// (03/12/2026) les lux sont ceux d'un jour clair : le type de ciel de `s` (s.cielType) les attenue
		void NkRrSoleilDescription(NkScArchviz &s, const float32 *sol6);
		/// @brief le ciel physique (Hosek-Wilkie, le soleil de la scene) en table lat-long `kNkRrCielW` x `kNkRrCielH`,
		///        a
		/// ECLAIREMENT HORIZONTAL EGAL a celui du degrade d'avant ; rend le facteur applique
		/// (03/12/2026) au ciel voile ou couvert (s.cielType) : Hosek melange au ciel couvert de la CIE,
		/// la couche de nuages du type, a l'eclairement horizontal du type (IES)
		constexpr int32 kNkRrCielW = 256, kNkRrCielH = 128;
		/// @brief Calcule le ciel physique d'une scène.
		/// @param s La scène.
		/// @param turbidite Trouble de l'atmosphère.
		/// @return L'intensité obtenue.
		float32 NkRrPhysicalSky(NkScArchviz &s, float32 turbidite);
		/// @brief (18/11/2026) LE CIEL DU TEMPS REEL A L'ECHELLE DU TRACEUR. Le temps reel normalise son
		/// Hosek-Wilkie « zenith de reference = force du soleil » (NkRender3D, NkEnvironmentSystem), le traceur a
		/// l'eclairement horizontal du degrade de la description (NkRrPhysicalSky). Avec la parite 6 / 80, le ciel du
		/// temps reel (vu, IBL, sondes) restait 21 fois plus fort qu'au traceur face au meme soleil (zenith 6 contre
		/// 0,29) : vitre surexposee, blanchie par l'ACES ; piece eclairee par le ciel, cyan. Rend le facteur a poser
		/// sur le ciel du temps reel (ciel vu, IBL) pour un soleil du ciel de force `forceSoleil` : le facteur du
		/// traceur divise par cette force. `zenith`, `horizon`, `intensite` : le degrade de la description ; `sol6` :
		/// son soleil. (03/12/2026) `cielType` : le type de ciel de l'ambiance (NkScCielType*, 0 = clair : au bit).
		/// (08/12/2026) `cielSol` : l'albedo de sol de Hosek de la description (NkScArchviz::cielSol,
		/// le meme que le cube du temps reel) ; nul : le defaut de NkScArchviz (au bit).
		float32 NkRrTracerSkyFactor(const float32 *zenith, const float32 *horizon, float32 intensite,
									const float32 *sol6, float32 turbidite, float32 forceSoleil,
									int32 cielType = kNkScClearSky, const float32 *cielSol = nullptr);

		// ── LES SONDES D'IRRADIANCE du temps reel (deplacees de NkRealisticRender.cpp) ───────────────────────────
		/// @brief la scene des sondes selon l'ambiance : soleil blanc (argile en jour neutre), sans soleil, sans ciel
		///        (la
		/// nuit)
		void NkRrFitProbeScene(NkScArchviz &s, bool whiteSun, bool withoutSun, bool withoutSky);

		/// @brief le volume des sondes sur la carte : sa texture 3D (recreee si la taille change), son echantillonneur
		struct NkRrGpuProbes {
				NkTextureHandle tex; ///< Texture des sondes.
				NkSamplerHandle samp; ///< Son échantillonneur.
				int32 W = 0, H = 0, D = 0; ///< Dimensions de la grille.
		};

		/// @brief (21/12/2026) la texture et l'echantillonneur a la taille du volume, sans rien ecrire ; puis la
		/// liaison seule d'une texture deja ecrite (NkRrMountProbes fait les deux et ecrit entre les deux)
		bool NkRrOpenProbes(NkRenderer *r, const NkSdVolume &v, NkRrGpuProbes &gpu);
		/// @brief Lie les sondes au moteur de rendu.
		/// @param r Moteur.
		/// @param g Grille.
		/// @param v Volume.
		/// @param mode Mode.
		/// @param gpu Sondes sur la carte.
		void NkRrBindProbes(NkRenderer *r, const NkSdGrid &g, const NkSdVolume &v, float32 mode,
							const NkRrGpuProbes &gpu);
		/// @brief la montee du volume dans sa texture et sa liaison au rendu 3D (NkRender3D::SetSondes) ; `mode` : 2
		/// visibilite
		/// + fondu dehors, 3 sans visibilite, 4 sans fondu, 5 sans la reflexion par les sondes (contre-epreuves)
		bool NkRrMountProbes(NkRenderer *r, const NkSdGrid &g, const NkSdVolume &v, float32 mode, NkRrGpuProbes &gpu);

		// ── POUR UNE AUTRE APPLICATION : l'ambiance dans les reglages du traceur ──────────────────────────────────
		/// @brief l'effet d'une ambiance pose dans la scene et les reglages du traceur : le soleil de la description
		///        (sinon
		/// celui de la scene), sans soleil ni ciel la nuit, l'exposition automatique a sa cle, l'etalonnage, le minimum
		/// d'echantillons. (NKCraft passe par sa liste, qui peut corriger chaque valeur : meme effet,
		/// NkRrAmbientEffect.)
		void NkRrSetTracerAmbience(const NkRrAmbianceEffect &fx, NkScArchviz &s, NkTcSettings &r);

		/// @brief LE BANC SANS FENETRE ET SANS NKCraft (NkRealisticRenderBench.cpp) : une scene programmee (un sol, une
		/// boite), trois ambiances (jour, couchant, nuit) posees par NkRrSetTracerAmbience, trois images au traceur sur
		/// le processeur (160 x 90) ecrites dans `dossier` ; verdicts chiffres (jour eclaire, couchant plus chaud, nuit
		/// sombre). Contre-epreuve : NK_AMBIANCE_MUTATION=1 (NkRrAmbientEffect rend le jour pour toute ambiance).
		/// Appele par Nogee (`--banc-rendu-realiste=<dossier>`), qui ne lie pas NKCraft. Renvoie le nombre d'echecs.
		int32 NkRrWindowlessBench(const char *folder);

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKREALISTICRENDERENGINE_H__
