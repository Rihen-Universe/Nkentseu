/**
 * @file NkRenderer.h
 * @brief La façade publique du renderer (NkRenderer) ; il ne connaît ni la scène, ni l'ECS, ni l'application.
 * @details NKRenderer v4.0
 *          Façade publique principale.
 *          NKRenderer ne connaît PAS : NkScene, ECS, application.
 *          Seul lien avec la plateforme : NkSurfaceDesc (depuis NKWindow).
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKRENDERER_H__
#define __NKENTSEU_NKRENDERER_NKRENDERER_H__
#include "Core/NkRendererTypes.h"
#include "Core/NkRendererConfig.h"
#include "NKRHI/Core/NkIDevice.h"
#include "NKContainers/Functional/NkFunction.h"

// Forward declarations : évite de tout inclure
namespace nkentseu {
	namespace renderer {
		class NkRenderGraph;
		class NkTextureLibrary;
		class NkShaderLibrary;
		class NkMeshSystem;
		class NkMaterialSystem;
		class NkRender2D;
		class NkRender3D;
		class NkTextRenderer;
		class NkPostProcessStack;
		class NkOverlayRenderer;
		class NkOffscreenTarget;
		class NkShadowSystem;
		class NkVirtualShadowMaps;
		class NkEnvironmentSystem;
		class NkVFXSystem;
		class NkAnimationSystem;
		class NkSimulationRenderer;
		struct NkOffscreenDesc;
	} // namespace renderer
} // namespace nkentseu

namespace nkentseu {
	namespace renderer {

		/// @brief Callback UI applicative enregistré dans la passe Overlay2D du render
		/// graph (cmd est DANS une render pass active ciblant la sortie finale).
		/// Permet à une app (ex. éditeur Nogee) de soumettre ses draw lists NKUI
		/// via un backend RHI (Integrations/NKUI/NkUIRHIBackend) sans que
		/// NKRenderer connaisse NKUI. [AJOUT 2026-07-25]
		using NkUIOverlayCallback = NkFunction<void(NkICommandBuffer *)>;

		/**
		 * @brief interface pure
		 */
		class NkRenderer {
			public:
				/// @brief Destructeur virtuel.
				virtual ~NkRenderer() = default;

				// ── Fabrique ─────────────────────────────────────────────────────────
				/// @brief La swapchain est entierement geree par NkIDevice (cf. NkDeviceFactory::Create
				/// qui prend la surface). Le renderer recupere les dimensions via le device.
				static NkRenderer *Create(NkIDevice *device, const NkRendererConfig &cfg);
				/// @brief Détruit un moteur de rendu et remet le pointeur à nul.
				/// @param renderer Le moteur à détruire.
				static void Destroy(NkRenderer *&renderer);

				// ── Cycle de vie ──────────────────────────────────────────────────────
				/// @brief Initialise le moteur et ses sous-systèmes.
				/// @return Faux si l'initialisation échoue.
				virtual bool Initialize() = 0;
				/// @brief Libère les sous-systèmes et les ressources.
				virtual void Shutdown() = 0;
				/// @brief Dit si le moteur est utilisable.
				/// @return Vrai après une initialisation réussie.
				virtual bool IsValid() const = 0;

				// ── Frame ─────────────────────────────────────────────────────────────
				/// @brief Ouvre une image.
				/// @return Faux si aucune image ne peut être dessinée cette fois.
				virtual bool BeginFrame() = 0;
				/// @brief Termine l'enregistrement de l'image.
				virtual void EndFrame() = 0;
				/// @brief Affiche l'image, en respectant la limite d'images par seconde.
				virtual void Present() = 0;

				// ── Cap de framerate (pacing haute précision, niveau MOTEUR) ──────────
				/// @brief Plafonne le FPS dans Present() via un pacing sleep+spin précis (évite le
				/// jitter de dt qui fait saccader/clignoter). fps <= 0 => illimité.
				/// Défaut au démarrage = variable d'env NK_FPS_CAP (120 si absente, 0=off).
				/// MODIFIABLE À CHAUD (dynamique) : appeler pendant le run pour changer/couper.
				virtual void SetFrameRateCap(float32 fps) = 0;
				/// @brief La limite d'images par seconde.
				/// @return La limite, ou zéro et moins si elle est coupée.
				virtual float32 GetFrameRateCap() const = 0;

				// ── Resize (appeler depuis NkGraphicsContextResizeEvent) ──────────────
				/// @brief Adapte le moteur à une nouvelle taille de fenêtre.
				/// @param width Largeur en pixels.
				/// @param height Hauteur en pixels.
				virtual void OnResize(uint32 width, uint32 height) = 0;

				// ── Sous-systèmes ─────────────────────────────────────────────────────
				/// @brief Le graphe de rendu.
				/// @return Le graphe.
				virtual NkRenderGraph *GetRenderGraph() = 0;
				/// @brief La bibliothèque de textures.
				/// @return La bibliothèque.
				virtual NkTextureLibrary *GetTextures() = 0;
				/// @brief La bibliothèque de shaders.
				/// @return La bibliothèque.
				virtual NkShaderLibrary *GetShaders() = 0;
				/// @brief Le système de maillages.
				/// @return Le système.
				virtual NkMeshSystem *GetMeshSystem() = 0;
				/// @brief Le système de matériaux.
				/// @return Le système.
				virtual NkMaterialSystem *GetMaterials() = 0;
				/// @brief Le moteur 2D.
				/// @return Le moteur 2D.
				virtual NkRender2D *GetRender2D() = 0;
				/// @brief Le moteur 3D.
				/// @return Le moteur 3D.
				virtual NkRender3D *GetRender3D() = 0;
				/// @brief La collection de paramètres partagés par les matériaux.
				/// @return La collection.
				virtual class NkMaterialCollection *GetMaterialCollection() = 0;
				/// @brief Le moteur de texte.
				/// @return Le moteur de texte.
				virtual NkTextRenderer *GetTextRenderer() = 0;
				/// @brief La pile des post-traitements.
				/// @return La pile.
				virtual NkPostProcessStack *GetPostProcess() = 0;
				/// @brief Le moteur des surimpressions.
				/// @return Le moteur.
				virtual NkOverlayRenderer *GetOverlay() = 0;
				/// @brief Les cartes d'ombre virtuelles.
				/// @return Le système d'ombres.
				virtual NkVirtualShadowMaps *GetShadow() = 0;
				/// @brief L'ENVIRONNEMENT : ce que la scene voit autour d'elle, et donc ce
				/// qui l'eclaire sans lampe. Ciel procedural (trois couleurs) ou
				/// image HDRI ; le moteur en tire irradiance et reflets.
				virtual NkEnvironmentSystem *GetEnvironment() = 0;
				/// @brief Le système d'effets visuels.
				/// @return Le système.
				virtual NkVFXSystem *GetVFX() = 0;
				/// @brief Le système d'animation.
				/// @return Le système.
				virtual NkAnimationSystem *GetAnimation() = 0;
				/// @brief Le moteur de rendu des simulations.
				/// @return Le moteur.
				virtual NkSimulationRenderer *GetSimulation() = 0;

				// ── Targets offscreen ─────────────────────────────────────────────────
				/// @brief Crée une cible de rendu hors écran.
				/// @param desc Description de la cible.
				/// @return La cible, ou nul en cas d'échec.
				virtual NkOffscreenTarget *CreateOffscreen(const NkOffscreenDesc &desc) = 0;
				/// @brief Détruit une cible hors écran et remet le pointeur à nul.
				/// @param t La cible.
				virtual void DestroyOffscreen(NkOffscreenTarget *&t) = 0;

				/// @brief Redirige la SORTIE FINALE du render graph (normalement la swapchain) vers
				/// une texture externe (ex. offscreen d'un viewport editeur sur device PARTAGE).
				/// handle null => swapchain (defaut). Reconstruit le graph. Permet de rendre le
				/// PIPELINE COMPLET (ombres/eclairage/IBL/tonemap) dans un RT echantillonnable.
				virtual void SetFinalColorTarget(NkTextureHandle target) = 0;

				/// @brief Variante « voir + enregistrer » : redirige la cible finale COMME
				/// SetFinalColorTarget, ET (mirrorToScreen=true) ajoute une passe
				/// MirrorPresent qui recopie la cible vers le swapchain (fullscreen
				/// blit, ~1 draw) : la fenetre reste vivante pendant la capture /
				/// l'enregistrement video, sans bloquer le rendu.
				virtual void SetFinalColorTargetMirror(NkTextureHandle target, bool mirrorToScreen) {
					(void)mirrorToScreen;
					SetFinalColorTarget(target);
				}

				/// @brief Resolution de RENDU independante de la fenetre (export/enregistrement
				/// haute qualite : rendre en 4K pendant que la fenetre affiche du 720p
				/// via la passe MirrorPresent). (0,0) = suit la fenetre (defaut).
				virtual void SetRenderSizeOverride(uint32 w, uint32 h) {
					(void)w;
					(void)h;
				}

				/// @brief Couleur d'effacement de la passe Geometry (le « fond » de la scene
				/// quand il n'y a pas de skybox). Demande par les editeurs : un
				/// viewport de modelage se regle souvent plus clair ou plus neutre que
				/// le fond d'un jeu. Reconstruit le graphe : la couleur est figee dans
				/// la description de passe, pas lue a chaque image.
				virtual void SetBackgroundColor(NkVec4f rgba) {
					(void)rgba;
				}

				// ── Overlay UI applicatif ─────────────────────────────────────────────
				/// @brief Enregistre un callback exécuté en FIN de passe Overlay2D (après
				/// Render2D/OverlayRenderer), dans une render pass active sur la
				/// sortie finale. Reconstruit le graph (la passe Overlay2D est créée
				/// même sans Render2D si un callback est présent). Callback vide =
				/// désenregistrement. [AJOUT 2026-07-25 : câblage NKUI de Nogee]
				virtual void SetUIOverlayCallback(const NkUIOverlayCallback &cb) {
					(void)cb;
				}

				// ── Planar reflections (auto) ─────────────────────────────────────────
				/// @brief L'utilisateur enregistre un plan reflechissant ; le renderer fait
				/// automatiquement la passe miroir avant la passe Geometry principale,
				/// et met a jour le material cible avec le RT du reflet.
				/// L'utilisateur n'a PLUS BESOIN de soumettre les drawcalls deux fois.
				virtual class NkPlanarReflectionSystem *GetPlanarReflection() = 0;

				/// @brief Phase H.6 : voxel AO system. L'app enregistre les occluders
				/// (sol, gros meshes static) via GetVoxelAO()->RegisterOccluder()
				/// puis appelle Build() une fois pour bake le voxel grid. Le PBR
				/// shader sample automatiquement le grid pour atténuer l'IBL des
				/// zones occluses (ex: objets sous le sol qui sont cachés du sky).
				virtual class NkVoxelAOSystem *GetVoxelAO() = 0;

				// ── Configuration dynamique ───────────────────────────────────────────
				/// @brief Active ou coupe la synchronisation verticale.
				/// @param enabled Vrai pour l'activer.
				virtual void SetVSync(bool enabled) = 0;
				/// @brief Change la configuration des post-traitements.
				/// @param pp Nouvelle configuration.
				virtual void SetPostConfig(const NkPostConfig &pp) = 0;
				/**
				 * @brief (08/12/2026) Oublie l'historique du TAA : l'image suivante se rend sans melange
				 *        (passe-plat), comme apres une reconstruction du graphe.
				 * @note Pour une capture en plusieurs passes qui doivent accumuler la MEME chose (la sortie
				 *       transparente de NKCraft : fond noir puis fond blanc). La phase de la gigue se remet a part
				 *       (NkRender3D::SetTAAJitterIndex).
				 */
				virtual void ResetTAAHistory() = 0;

				/**
				 * @brief (02/12/2026) Les reflets dans l'ecran sont-ils actifs (decides) ?
				 * @return Vrai si le rendu les calcule (ou les calculera a l'image suivante, apres un SetPostConfig qui
				 *         les a demandes sur un renderer cree avec postProcess.ssrBasculable). Faux si coupes : non
				 *         demandes, dorsal sans reflets par defaut (OpenGL, DX12 : NK_SSR=1), rendu differe.
				 * @note Pour le message d'une interface (la case de NKCraft) ; GetConfig().postProcess.ssr dit la
				 * DEMANDE.
				 */
				virtual bool ScreenReflectionsActive() const {
					return false;
				}

				/// @brief Active ou coupe l'affichage en fil de fer.
				/// @param enabled Vrai pour l'activer.
				virtual void SetWireframe(bool enabled) = 0;

				// Reconstruit le graphe SI un SetPostConfig a change le jeu de passes
				// (SSAO/bloom/FXAA/TAA actives ou non). BeginFrame le fait tout seul ;
				// mais en MODE PARTAGE (editeur : l'hote possede la frame device et
				// « rejoue ce que BeginFrame ferait » : cf. NkDemo3D/NkViewport3D),
				// BeginFrame ne tourne jamais et le drapeau restait arme pour rien :
				// activer l'occlusion ambiante depuis le panneau ne faisait RIEN
				// (constate par Rihen, 9 aout). A appeler dans le bloc de rejeu,
				// AVANT la soumission de la scene : jamais pendant l'execution du
				// graphe.
				/// @brief Reconstruit le graphe si la configuration a changé le jeu de passes.
				virtual void FlushGraphRebuilds() {
				}

				// ── Sous-systemes runtime (enable/disable a chaud) ────────────────────
				/// @brief Active un (ou plusieurs) sous-systeme(s) : alloue et initialise s'il
				/// n'existe pas encore. Reconstruit le render graph ensuite.
				/// Renvoie true si au moins un sous-systeme a ete (re)cree avec succes,
				/// false si tous etaient deja actifs ou si un init a echoue.
				virtual bool EnableSubsystem(NkSubsystemFlags flags) = 0;

				/// @brief Desactive un (ou plusieurs) sous-systeme(s) : shutdown et libere.
				/// Reconstruit le render graph ensuite. Les dependances inverses sont
				/// verifiees : desactiver RENDER2D ferme aussi TEXT/UI/OVERLAY si actifs.
				virtual void DisableSubsystem(NkSubsystemFlags flags) = 0;

				/// @brief Vrai si TOUS les flags fournis sont actuellement actifs.
				virtual bool IsSubsystemActive(NkSubsystemFlags flags) const = 0;

				/// @brief Etat global des sous-systemes (bitfield).
				virtual NkSubsystemFlags GetActiveSubsystems() const = 0;

				// ── Stats ─────────────────────────────────────────────────────────────
				/// @brief Les statistiques de rendu.
				/// @return Les compteurs courants.
				virtual const NkRendererStats &GetStats() const = 0;
				/// @brief Remet les statistiques à zéro.
				virtual void ResetStats() = 0;

				// ── Accès bas niveau ──────────────────────────────────────────────────
				/// @brief Le périphérique graphique.
				/// @return Le périphérique.
				virtual NkIDevice *GetDevice() const = 0;
				/// @brief La liste de commandes de l'image en cours.
				/// @return La liste de commandes.
				virtual NkICommandBuffer *GetCmd() const = 0;
				/// @brief Le rang de l'image dans la chaîne d'images en vol.
				/// @return Le rang.
				virtual uint32 GetFrameIndex() const = 0;
				/// @brief La largeur de la surface.
				/// @return La largeur en pixels.
				virtual uint32 GetWidth() const = 0;
				/// @brief La hauteur de la surface.
				/// @return La hauteur en pixels.
				virtual uint32 GetHeight() const = 0;
				/// @brief La configuration du moteur.
				/// @return La configuration.
				virtual const NkRendererConfig &GetConfig() const = 0;

				/// @brief (28/11/2026) L'ORIGINE FLOTTANTE : l'application vient de recentrer son repere de
				/// rendu (nouvelle origine = ancienne + d) ; l'historique de l'image d'avant (la vue x projection du
				/// lissage temporel, des vecteurs de mouvement et des reflets) est exprime dans l'ANCIEN repere : un
				/// point y vaut p_nouveau + d, donc VP' = VP x Translation(d). A appeler entre deux images, avant la
				/// soumission de la scene. Opt-in : personne d'autre ne l'appelle (Noge, NkRenduNogeDecalerOrigine).
				virtual void ShiftHistory(const math::NkVec3f &d) {
					(void)d;
				}
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKRENDERER_H__
