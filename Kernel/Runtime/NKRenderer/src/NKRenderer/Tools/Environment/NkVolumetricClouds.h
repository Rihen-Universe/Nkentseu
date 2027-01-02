/**
 * @file NkVolumetricClouds.h
 * @brief Les nuages en volume du ciel : leurs réglages, leurs trois ciels tout faits et la passe qui les calcule.
 * @details Une couche de nuages entre deux altitudes, au-dessus d'une terre courbe, traversée par une marche de rayons.
 *          Deux temps dans l'image :
 *            1. la passe « Clouds » du graphe marche les rayons dans une cible à elle (rgb = lumière des nuages, alpha
 * = part du fond qui passe), avant la passe Geometry ;
 *            2. la composition, un triangle à la profondeur du ciel, juste après le ciel : les objets, dessinés ensuite
 * à pleine résolution, passent devant sans bavure, et les transparents se mêlent par-dessus. Densité 0 : ni passe, ni
 * dessin ; l'image est celle d'avant, au bit près. Sources publiées, sans code emprunté : Schneider et Vos (2015) pour
 * la forme, Hillaire (2016) pour l'intégration sur le pas, Wrenninge et al. (2013) pour la diffusion multiple par
 * octaves, l'approximation à deux flux (Bohren, 1987) pour la lumière qui traverse une couche épaisse, Kasten et Young
 * (1989) pour la masse d'air. La scène répond aux nuages par trois autres chemins : la carte du soleil voilé
 * (CastShadow, lue par NkShadowAtlas.glsli), l'ambiance et les reflets (NkCloudField, dans NkEnvironmentSystem) et la
 * marche directe dans les miroirs plans (TraceMirror).
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKVOLUMETRICCLOUDS_H__
#define __NKENTSEU_NKRENDERER_NKVOLUMETRICCLOUDS_H__

#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRHI/Commands/NkICommandBuffer.h"
#include "NKRHI/Core/NkIDevice.h"

namespace nkentseu {
	namespace renderer {
		class NkShaderLibrary;
		class NkResources;
		struct NkSkyParams;

		/// @brief Les ciels tout faits.
		enum class NkCloudPreset : int32 {
			NK_CloudPreset_None = 0, ///< Aucun nuage en volume.
			NK_CloudPreset_Clear,	 ///< Ciel clair : quelques cumulus épars.
			NK_CloudPreset_Cloudy,	 ///< Ciel nuageux : des masses et des trouées.
			NK_CloudPreset_Overcast, ///< Ciel couvert, très dense : plus de trou.
			NK_CloudPreset_Count	 ///< Nombre de ciels.
		};

		/// @brief Le soin du calcul : nombre de pas et taille de la cible.
		enum class NkCloudQuality : int32 {
			NK_CloudQuality_Low = 0, ///< Pour le téléphone.
			NK_CloudQuality_Medium,	 ///< Le réglage courant.
			NK_CloudQuality_High,	 ///< Pour une image soignée.
			NK_CloudQuality_Count	 ///< Nombre de qualités.
		};

		/// @brief La description des nuages en volume.
		struct NkCloudVolume {
				float32 density = 0.f;		///< Multiplie l'opacité ; 0 : aucun nuage, aucun coût.
				float32 coverage = 0.45f;	///< Part du ciel occupée, de 0 à 1.
				float32 altitude = 1500.f;	///< Hauteur de la base, en mètres.
				float32 thickness = 1800.f; ///< Épaisseur de la couche, en mètres.
				float32 scale = 1.f;		///< Taille des nuages : 2 = deux fois plus larges.
				float32 windSpeed = 12.f;	///< Vitesse du vent, en mètres par seconde.
				float32 windHeading = 60.f; ///< Cap vers lequel le vent souffle, en degrés (0 = +Z, 90 = +X).
				float32 timeOffset = 0.f; ///< Avance sur le temps de la scène, en secondes : choisit l'instant du ciel.
				NkVec3f tint = {1.f, 1.f, 1.f};									 ///< Teinte de la lumière renvoyée.
				NkCloudQuality quality = NkCloudQuality::NK_CloudQuality_Medium; ///< Le soin du calcul.
				/// @brief Vue de contrôle des bancs : au-dessus de 0, le ciel est rouge où l'épaisseur optique dépasse
				///        cette valeur et vert ailleurs.
				float32 diagnosticDepth = 0.f;

				/// @brief Dit si des nuages sont à calculer.
				/// @return Vrai si la densité et la couverture sont positives.
				bool Active() const {
					return density > 0.f && coverage > 0.f;
				}
		};

		/**
		 * @brief La description d'un ciel tout fait.
		 * @param preset Le ciel voulu.
		 * @return Ses réglages (densité 0 pour NK_CloudPreset_None).
		 */
		NkCloudVolume NkCloudPresetVolume(NkCloudPreset preset);

		/**
		 * @brief Le ciel tout fait que décrivent ces réglages.
		 * @param volume Les réglages.
		 * @return Le ciel, ou NK_CloudPreset_Count si un réglage s'en écarte (la qualité ne compte pas).
		 */
		NkCloudPreset NkCloudPresetOf(const NkCloudVolume &volume);

		/**
		 * @brief Les nuages de la scène : un seul état pour le processus, comme NkFilm().
		 * @return Une référence, écrite par l'application et lue par le rendu à chaque image.
		 */
		NkCloudVolume &NkSceneClouds();

		/**
		 * @brief La part d'une cible par rapport à l'image, pour une qualité.
		 * @param quality La qualité.
		 * @return Le diviseur de la largeur et de la hauteur (1 : pleine taille).
		 */
		uint32 NkCloudTargetDivisor(NkCloudQuality quality);

		/// @brief Le calcul des nuages en volume et leur composition sur le ciel.
		class NkVolumetricClouds {
			public:
				/// @brief Ce que la passe doit savoir de la vue.
				struct View {
						NkMat4f view;				///< Matrice de vue, sans la gigue de l'anticrénelage.
						NkMat4f proj;				///< Matrice de projection, sans la gigue.
						NkVec3f eye;				///< Position de la caméra, en mètres.
						float32 yFlip = 1.f;		///< Sens vertical de l'écran pour ce dorsal (ScreenYSign).
						float32 time = 0.f;			///< Temps de la scène, en secondes.
						float32 skyIntensity = 1.f; ///< Luminosité du ciel affiché.
						uint32 frame = 0;			///< Numéro d'image, pour décaler les pas.
						bool mirrored = false;		///< Vrai : les axes de la vue passent par `mirror`.
						NkMat4f mirror;				///< Symétrie du miroir plan, monde vers monde.
				};

				/// Côté du sol couvert par la carte du soleil voilé, en mètres, dans le plan face au soleil. Au-delà de
				/// sa moitié, la carte se répète ; ses bords rejoignent la moyenne du ciel : pas de couture.
				static constexpr float32 kShadowTile = 16000.f;

				/**
				 * @brief Retient les services du rendu ; rien n'est créé avant le premier nuage.
				 * @param device Le périphérique.
				 * @param shaders La bibliothèque des nuanceurs.
				 * @param resources Les ressources partagées.
				 */
				void Init(NkIDevice *device, NkShaderLibrary *shaders, NkResources *resources);

				/// @brief Libère tout ce qui a été créé.
				void Shutdown();

				/**
				 * @brief Marche les rayons dans la passe ouverte.
				 * @param cmd Le tampon de commandes.
				 * @param volume Les nuages.
				 * @param sky Le ciel qui les éclaire.
				 * @param view La vue.
				 * @param target La cible de la passe, retenue pour la composition.
				 * @param width Largeur de la cible.
				 * @param height Hauteur de la cible.
				 * @param renderPass La passe de rendu.
				 * @return Faux si rien n'a été dessiné.
				 */
				bool Trace(NkICommandBuffer *cmd, const NkCloudVolume &volume, const NkSkyParams &sky, const View &view,
						   NkTextureHandle target, uint32 width, uint32 height, NkRenderPassHandle renderPass);

				/**
				 * @brief Pose les nuages de cette image sur le ciel, dans la passe ouverte.
				 * @param cmd Le tampon de commandes.
				 * @param width Largeur de l'image, en pixels.
				 * @param height Hauteur de l'image, en pixels.
				 * @param renderPass La passe de rendu.
				 */
				void Compose(NkICommandBuffer *cmd, uint32 width, uint32 height, NkRenderPassHandle renderPass);

				/**
				 * @brief La carte du soleil voilé, créée au premier appel.
				 * @return La texture, invalide si la création échoue.
				 */
				NkTextureHandle ShadowMap();

				/// @brief Côté de la carte du soleil voilé, en texels.
				static constexpr uint32 kShadowSize = 1024u;

				/// @brief Nombre d'images pour refaire la carte entière quand rien ne saute.
				static constexpr uint32 kShadowBands = 16u;

				/**
				 * @brief Écrit dans la passe ouverte la part du soleil qui traverse les nuages.
				 * @param cmd Le tampon de commandes.
				 * @param volume Les nuages.
				 * @param sky Le ciel.
				 * @param view La vue : seuls la position et le temps comptent.
				 * @param lightDirection Direction de propagation de la lumière voilée, celle du nuanceur.
				 * @param borderPass Part moyenne du soleil, atteinte aux bords de la carte.
				 * @param renderPass La passe de rendu.
				 * @return Faux si rien n'a été dessiné.
				 */
				bool CastShadow(NkICommandBuffer *cmd, const NkCloudVolume &volume, const NkSkyParams &sky,
								const View &view, const NkVec3f &lightDirection, float32 borderPass,
								NkRenderPassHandle renderPass);

				/**
				 * @brief Dessine les nuages directement sur le ciel d'un miroir plan, dans la passe ouverte.
				 * @param cmd Le tampon de commandes.
				 * @param volume Les nuages ; la qualité basse suffit à un reflet.
				 * @param sky Le ciel.
				 * @param view La vue, avec sa symétrie.
				 * @param width Largeur de la cible.
				 * @param height Hauteur de la cible.
				 * @param renderPass La passe de rendu.
				 */
				void TraceMirror(NkICommandBuffer *cmd, const NkCloudVolume &volume, const NkSkyParams &sky,
								 const View &view, uint32 width, uint32 height, NkRenderPassHandle renderPass);

				/// @brief Oublie le pipeline de composition (la passe Geometry a changé de sorties).
				void ResetComposePipeline();

			private:
				friend class NkCloudField; // la marche sur le processeur lit le même bloc

				/// Les quatre dessins de ce fichier.
				enum class Pass : uint32 {
					Trace = 0, ///< La marche dans sa cible.
					Compose,   ///< La pose sur le ciel.
					Shadow,	   ///< La carte du soleil voilé.
					Mirror,	   ///< La marche posée directement sur le ciel d'un miroir.
					Count
				};

				/// Le bloc d'uniformes, le même dans les deux nuanceurs (std140 : que des vec4).
				struct Block {
						NkVec4f rayX;		 ///< xyz axe droit x tangente, w largeur de la cible
						NkVec4f rayY;		 ///< xyz axe haut x tangente x sens, w hauteur de la cible
						NkVec4f rayZ;		 ///< xyz axe avant, w angle d'un pixel
						NkVec4f eye;		 ///< xyz caméra, w décalage des pas de cette image
						NkVec4f layer;		 ///< x base, y épaisseur, z extinction par mètre, w couverture
						NkVec4f frequency;	 ///< x forme, y détail, z météo (1 / période), w nombre de pas
						NkVec4f shapeShift;	 ///< xyz décalage de la forme (en périodes), w seuil de la vue de contrôle
						NkVec4f detailShift; ///< xyz décalage du détail, w pas vers le soleil
						NkVec4f
							weatherShift; ///< xy décalage de la météo, zw cisaillement du vent (mètres, base au sommet)
						NkVec4f toSun;	  ///< xyz direction du soleil, w libre
						NkVec4f sunLight; ///< rgb éclairement du soleil dans la couche
						NkVec4f zenith;	  ///< rgb ciel au zénith
						NkVec4f horizon;  ///< rgb ciel à l'horizon
						NkVec4f ground;	  ///< rgb lumière renvoyée par le sol
						NkVec4f tint;	  ///< rgb teinte
				};

				static constexpr uint32 kRing = 48u; ///< Assez pour trois images en vol et une dizaine de miroirs.

				bool EnsureNoise();
				bool EnsureLayout();
				bool EnsurePipeline(Pass pass, NkRenderPassHandle renderPass);
				void UpdateSkyLight(const NkSkyParams &sky);
				void FillBlock(const NkCloudVolume &volume, const NkSkyParams &sky, const View &view, uint32 width,
							   uint32 height, Block &block);
				bool Draw(NkICommandBuffer *cmd, Pass pass, NkTextureHandle input, const Block &block);

				NkIDevice *mDevice = nullptr;
				NkShaderLibrary *mShaders = nullptr;
				NkResources *mResources = nullptr;
				NkTextureHandle mShape;
				NkTextureHandle mDetail;
				NkTextureHandle mWeather;
				NkTextureHandle mShadowMap;
				::nkentseu::NkShaderHandle mShaderOf[static_cast<uint32>(Pass::Count)];
				NkPipelineHandle mPipelineOf[static_cast<uint32>(Pass::Count)];
				NkDescSetHandle mLayout;
				NkDescSetHandle mSets[kRing];
				NkBufferHandle mBuffers[kRing];
				uint32 mCursor = 0;
				NkTextureHandle mTarget; ///< La cible écrite cette image ; invalide : rien à composer.
				Block mBlock{};
				NkVec3f mZenith;
				NkVec3f mHorizon;
				float32 mSkyKey[10] = {};
				bool mSkyKnown = false;
				bool mNoiseFailed = false;
				bool mFailureReported = false;
				// La carte du soleil voilé, refaite par bandes : ce qu'elle décrit, et la prochaine bande.
				float32 mShadowKey[10] = {};
				NkVec3f mShadowEye;
				float32 mShadowTime = 0.f;
				uint32 mShadowBand = 0;
				bool mShadowKnown = false;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKVOLUMETRICCLOUDS_H__
