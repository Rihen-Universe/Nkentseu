/**
 * @file NkThumbnailStudio.h
 * @brief Le studio des vignettes : il dessine une matière sur une boule ou un modèle entier, au processeur.
 * @details Rien ici ne touche à la carte graphique ni à l'interface : le studio tourne sur un fil de travail, et une
 *          application n'a qu'une petite image à envoyer. Une seule installation pour toutes les vignettes : la lampe,
 *          la fenêtre et le ciel de la boule des matières (NKTexture/NkTexPreview.cpp), une ombre portée, pas de
 *          fond (l'application peint le sien sous l'image). Ce fichier ne connaît aucune application.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2027 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_THUMBNAILS_NKTHUMBNAILSTUDIO_H__
#define __NKENTSEU_THUMBNAILS_NKTHUMBNAILSTUDIO_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/NkAtomic.h"
#include "NKCore/NkTypes.h"
#include "NKMath/NKMath.h"

namespace nkentseu {
	namespace thumbnails {

		/// @brief Le plus grand côté gardé d'une carte : une vignette de 256 px n'en montre pas plus.
		inline constexpr int32 NK_STUDIO_TEXTURE_SIDE = 512;

		/// @brief Une carte d'image, avec ses réductions de moitié en moitié.
		struct NkStudioTexture {
				/// @brief Largeur et hauteur du premier niveau.
				int32 width = 0;
				int32 height = 0;
				/// @brief Tous les niveaux à la suite, en RGBA de 8 bits.
				NkVector<uint8> pixels;
				/// @brief Où commence chaque niveau dans `pixels`.
				NkVector<usize> levels;

				/// @brief Prend une image et la réduit à NK_STUDIO_TEXTURE_SIDE de côté au plus.
				/// @param rgba Les pixels, quatre octets chacun.
				/// @param sourceWidth La largeur de l'image.
				/// @param sourceHeight La hauteur de l'image.
				/// @param stride Les octets d'une ligne.
				/// @return Faux si l'image est vide.
				bool Set(const uint8 *rgba, int32 sourceWidth, int32 sourceHeight, int32 stride);
		};

		/// @brief Ce que l'alpha d'une matière veut dire.
		enum class NkStudioAlpha : uint8 {
			NK_StudioAlpha_Opaque, ///< l'alpha ne compte pas
			NK_StudioAlpha_Mask,   ///< un trou sous le seuil
			NK_StudioAlpha_Blend   ///< transparent
		};

		/// @brief Une matière : couleur, métal, rugosité, et ses cartes (indices dans NkStudioScene::textures).
		struct NkStudioMaterial {
				/// @brief Couleur et opacité, multipliées par la carte de couleur.
				math::NkVec4f color{0.8f, 0.8f, 0.8f, 1.f};
				float32 metallic = 0.f;
				float32 roughness = 0.6f;
				/// @brief Lumière émise, multipliée par sa carte.
				math::NkVec3f emission{0.f, 0.f, 0.f};
				float32 normalScale = 1.f;
				float32 alphaCutoff = 0.5f;
				NkStudioAlpha alpha = NkStudioAlpha::NK_StudioAlpha_Opaque;
				int32 colorMap = -1;	  ///< en sRGB
				int32 roughMetalMap = -1; ///< vert : rugosité, bleu : métal
				int32 normalMap = -1;	  ///< le vert monte
				int32 emissionMap = -1;	  ///< en sRGB
				int32 occlusionMap = -1;  ///< rouge
		};

		/// @brief Un sommet du studio.
		struct NkStudioVertex {
				math::NkVec3f position;
				math::NkVec3f normal;
				math::NkVec2f uv;
				math::NkVec4f color{1.f, 1.f, 1.f, 1.f};
		};

		/// @brief Trois sommets et une matière.
		struct NkStudioTriangle {
				uint32 corner[3] = {0u, 0u, 0u};
				int32 material = 0;
		};

		/// @brief Ce que le studio photographie.
		struct NkStudioScene {
				NkVector<NkStudioVertex> vertices;
				NkVector<NkStudioTriangle> triangles;
				/// @brief Un indice de matière hors de la liste prend la matière par défaut.
				NkVector<NkStudioMaterial> materials;
				NkVector<NkStudioTexture> textures;
		};

		/// @brief Les réglages d'une vue.
		struct NkStudioView {
				/// @brief Côté de l'image, en pixels.
				int32 size = 256;
				/// @brief Part de l'image prise par le plus grand côté du modèle.
				float32 fill = 0.86f;
				/// @brief Tour et hauteur de la caméra, en degrés ; 0 de tour regarde la face +Z.
				float32 turn = 35.f;
				float32 height = 20.f;
				/// @brief Vrai pour relever la caméra au-dessus d'un modèle plat (un plateau, une route).
				bool raiseOnFlat = true;
				/// @brief Vrai pour poser une ombre au sol sous le modèle.
				bool groundShadow = true;
		};

		/// @brief Dessine `scene` cadrée en entier, quel que soit son échelle.
		/// @param scene Ce qu'on photographie.
		/// @param view Les réglages.
		/// @param stop Passe à vrai pour abandonner en cours de route ; nul : jamais.
		/// @param rgba Reçoit size x size pixels, alpha droit, transparents hors du modèle.
		/// @return Faux si la scène n'a rien à montrer, ou si `stop` est passé à vrai.
		bool NkStudioDraw(const NkStudioScene &scene, const NkStudioView &view, const NkAtomicBool *stop,
						  NkVector<uint8> &rgba);

		/// @brief Ajoute une boule de rayon 1, avec deux tuiles de la matière sur la moitié visible.
		/// @param scene La scène qui la reçoit.
		/// @param material L'indice de la matière.
		void NkStudioAddSphere(NkStudioScene &scene, int32 material);

		/// @brief Vrai si NK_VIGNETTES_MUTATION vaut `name` : la faute volontaire d'une contre-épreuve.
		bool NkThumbnailMutation(const char *name) noexcept;

		/// @brief La valeur sRGB d'une lumière linéaire, de 0 à 1.
		float32 NkStudioToSrgb(float32 linear) noexcept;

	} // namespace thumbnails
} // namespace nkentseu

#endif // __NKENTSEU_THUMBNAILS_NKTHUMBNAILSTUDIO_H__
