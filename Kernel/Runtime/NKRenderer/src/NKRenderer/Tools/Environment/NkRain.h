/**
 * @file NkRain.h
 * @brief La pluie : gouttes, sols mouillés, flaques et horizon voilé, rien sous un toit.
 * @details Trois morceaux qui lisent les mêmes réglages (NkSceneRain) :
 *            - l'ABRI : la scène vue d'en haut, le long de la pluie, en profondeur ; ce qui est caché est sec ;
 *            - la SURFACE (Include/NkRainSurface.glsli, lu par pbr.frag) : matière assombrie et lissée, flaques dans
 *              les creux, ronds dans l'eau ;
 *            - l'AIR (Rain/NkSL/rain.frag.nksl) : traînées par couches de distance, éclaboussures au sol, voile.
 *          Les surfaces se mouillent et sèchent avec le temps de la scène. Sans pluie et sol sec : aucun coût.
 *          Sources : S. Lagarde, « Water drop » (2013), pour les matières mouillées ; loi de Marshall et Palmer pour la
 *          vitesse de chute et la longueur des traînées.
 *          Limites : la pluie ne déforme pas l'image derrière elle, et seules les matières de pbr.frag se mouillent.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKRAIN_H__
#define __NKENTSEU_NKRENDERER_NKRAIN_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKMath/NKMath.h"
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRHI/Commands/NkICommandBuffer.h"
#include "NKRHI/Core/NkIDevice.h"

namespace nkentseu {
	namespace renderer {
		class NkRender3D;
		class NkShaderLibrary;
		class NkResources;

		/// @brief Les pluies toutes faites.
		enum class NkRainPreset : int32 {
			NK_RainPreset_None = 0, ///< Pas de pluie.
			NK_RainPreset_Light,	///< Pluie fine.
			NK_RainPreset_Heavy,	///< Pluie forte.
			NK_RainPreset_Storm,	///< Orage.
			NK_RainPreset_Count		///< Nombre de pluies.
		};

		/// @brief Le soin du calcul : nombre de couches de gouttes, éclaboussures.
		enum class NkRainQuality : int32 {
			NK_RainQuality_Low = 0, ///< Pour le téléphone : trois couches, sans éclaboussure.
			NK_RainQuality_Medium,	///< Le réglage courant.
			NK_RainQuality_High,	///< Pour une image soignée.
			NK_RainQuality_Count	///< Nombre de qualités.
		};

		/// @brief La description de la pluie.
		struct NkRainWeather {
				float32 intensity = 0.f; ///< De 0 (rien) à 1 (orage) : nombre de gouttes et d'éclaboussures.
				float32 wetness = 1.f;	 ///< Mouillage atteint par les surfaces exposées, de 0 à 1.
				float32 puddles = 0.5f;	 ///< Part des sols plats que les flaques finissent par couvrir, de 0 à 1.
				float32 veil = 0.002f;	 ///< Voile de l'air, par mètre : 0,002 laisse voir à environ 2 km.
				float32 windShare = 0.5f; ///< Part du vent des nuages que les gouttes suivent.
				float32 fillSeconds = 60.f; ///< Temps pour mouiller les sols et remplir les flaques ; 0 : tout de suite.
				float32 drySeconds = 240.f; ///< Temps pour sécher quand la pluie s'arrête ; 0 : tout de suite.
				float32 clock = -1.f;		///< Temps imposé, en secondes, pour un film image par image ; négatif : celui de la scène.
				NkRainQuality quality = NkRainQuality::NK_RainQuality_Medium; ///< Le soin du calcul.

				/// @brief Dit s'il tombe de la pluie.
				/// @return Vrai si l'intensité est positive.
				bool Active() const {
					return intensity > 0.f;
				}
		};

		/**
		 * @brief La description d'une pluie toute faite.
		 * @param preset La pluie voulue.
		 * @return Ses réglages (intensité 0 pour NK_RainPreset_None).
		 */
		NkRainWeather NkRainPresetWeather(NkRainPreset preset);

		/**
		 * @brief La pluie toute faite que décrivent ces réglages.
		 * @param weather Les réglages.
		 * @return La pluie, ou NK_RainPreset_Count si un réglage s'en écarte (la qualité ne compte pas).
		 */
		NkRainPreset NkRainPresetOf(const NkRainWeather &weather);

		/**
		 * @brief La pluie de la scène : un seul état pour le processus, comme NkSceneClouds().
		 * @return Une référence, écrite par l'application et lue par le rendu à chaque image.
		 */
		NkRainWeather &NkSceneRain();

		/// @brief L'eau déjà tombée : ce que le temps change, à part des réglages.
		struct NkRainGround {
				float32 wetness = 0.f; ///< Mouillage en cours, de 0 à 1.
				float32 puddles = 0.f; ///< Flaques en cours, de 0 à 1.

				/// @brief Dit si le sol porte encore de l'eau.
				/// @return Vrai tant que tout n'est pas sec.
				bool Wet() const {
					return wetness > 0.f || puddles > 0.f;
				}

				/**
				 * @brief Fait avancer le mouillage ou le séchage.
				 * @param weather La pluie.
				 * @param seconds Temps écoulé.
				 */
				void Advance(const NkRainWeather &weather, float32 seconds);
		};

		/// @brief Le calcul de la pluie : abri, état du sol, gouttes et voile.
		class NkRain {
			public:
				/// @brief Ce que la pluie doit savoir de l'image.
				struct View {
						NkMat4f view;			///< Matrice de vue.
						NkMat4f proj;			///< Matrice de projection, sans la gigue ni la correction de profondeur.
						NkVec3f eye;			///< Position de la caméra, en mètres.
						float32 yFlip = 1.f;	///< Sens vertical de l'écran pour ce dorsal.
						float32 time = 0.f;		///< Temps de la scène, en secondes.
						NkVec3f wind;			///< Vent, en mètres par seconde.
						NkVec3f light;			///< Lumière du ciel bas : couleur des gouttes et du voile.
						float32 ceiling = 75.f; ///< Hauteur de l'air que la pluie épaissit (m) : les nuages restent visibles.
				};

				/// @brief Ce que pbr.frag lit de la pluie (fin du bloc de la caméra, mêmes champs).
				struct Surface {
						NkVec4f state;	 ///< x mouillage, y flaques, z intensité, w temps.
						NkMat4f shelter; ///< Monde vers la carte de l'abri : xy texture, z profondeur.
				};

				/// @brief Retient les services du rendu ; rien n'est créé avant la première pluie.
				/// @param device Le périphérique.
				/// @param shaders La bibliothèque des nuanceurs.
				/// @param resources Les ressources partagées.
				void Init(NkIDevice *device, NkShaderLibrary *shaders, NkResources *resources);

				/// @brief Libère tout ce qui a été créé.
				void Shutdown();

				/// @brief Oublie le pipeline des gouttes : la cible de la scène a changé de format.
				void ResetPipeline();

				/// @brief Prépare l'image : état du sol, chute des gouttes, place de la carte de l'abri.
				/// @param weather La pluie.
				/// @param view L'image à faire.
				void Prepare(const NkRainWeather &weather, const View &view);

				/// @brief Dit s'il y a quelque chose à dessiner : pluie, ou sol encore mouillé.
				/// @return Vrai si la pluie coûte quelque chose cette image.
				bool Present() const {
					return mPresent;
				}

				/// @brief Ce que le nuanceur des surfaces lit.
				/// @return Des zéros sans pluie ni eau.
				const Surface &GetSurface() const {
					return mSurface;
				}

				/// @brief La carte de l'abri, créée au premier appel.
				/// @return La texture, invalide si la création échoue.
				NkTextureHandle ShelterMap();

				/// @brief Dessine la scène vue d'en haut dans la carte de l'abri (ouvre et ferme sa passe).
				/// @param cmd Le tampon de commandes.
				/// @param scene Le rendu qui connaît les objets.
				void CastShelter(NkICommandBuffer *cmd, NkRender3D &scene);

				/// @brief Dessine les gouttes, les éclaboussures et le voile, dans la passe ouverte.
				/// @param cmd Le tampon de commandes.
				/// @param depth La profondeur de la scène.
				/// @param width Largeur de la cible.
				/// @param height Hauteur de la cible.
				/// @param renderPass La passe de rendu.
				void Draw(NkICommandBuffer *cmd, NkTextureHandle depth, uint32 width, uint32 height,
						  NkRenderPassHandle renderPass);

			private:
				/// Le bloc d'uniformes de rain.frag.nksl (std140 : des vec4 et une mat4).
				struct Block {
						NkVec4f rayX;	///< xyz axe droit x tangente, w largeur
						NkVec4f rayY;	///< xyz axe haut x tangente x sens, w hauteur
						NkVec4f rayZ;	///< xyz axe avant, w angle d'un pixel
						NkVec4f eye;	///< xyz caméra, w temps
						NkVec4f fall;	///< xyz chute vue de la caméra, w chemin déjà parcouru
						NkVec4f side;	///< xyz premier axe de travers, w intensité
						NkVec4f across; ///< xyz second axe de travers, w nombre de couches
						NkVec4f light;	///< rgb lumière du ciel bas, w longueur d'une traînée
						NkVec4f air;	///< x voile par mètre, y plafond, z plan proche, w plan lointain
						NkVec4f splash; ///< x force des éclaboussures, yzw libres
						NkMat4f shelter; ///< la même que Surface::shelter
				};

				static constexpr uint32 kRing = 6u;
				static constexpr uint32 kShelterSize = 1024u;
				static constexpr float32 kShelterSpan = 160.f; ///< Côté du carré couvert autour de la caméra (m).

				bool EnsurePipeline(NkRenderPassHandle renderPass);

				NkIDevice *mDevice = nullptr;
				NkShaderLibrary *mShaders = nullptr;
				NkResources *mResources = nullptr;
				NkRainGround mGround;
				NkRainWeather mWeather;
				Surface mSurface{};
				Block mBlock{};
				NkMat4f mShelterRender; ///< Monde vers la carte, comme le dorsal la dessine.
				NkTextureHandle mShelter;
				NkFramebufferHandle mShelterFrame;
				::nkentseu::NkShaderHandle mShader;
				NkPipelineHandle mPipeline;
				NkDescSetHandle mLayout;
				NkDescSetHandle mSets[kRing];
				NkBufferHandle mBuffers[kRing];
				uint32 mCursor = 0;
				NkVec3f mPreviousEye;
				NkVec3f mCameraSpeed = {0.f, 0.f, 0.f}; ///< Vitesse de la caméra (m/s), gardée quand le temps est figé.
				float32 mPreviousTime = 0.f;
				float32 mTravel = 0.f;
				bool mKnown = false;
				bool mPresent = false;
				bool mFailed = false;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKRAIN_H__
