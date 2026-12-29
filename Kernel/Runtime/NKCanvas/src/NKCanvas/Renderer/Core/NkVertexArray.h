// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKVERTEXARRAY_H__
#define __NKENTSEU_NKCANVAS_NKVERTEXARRAY_H__
/**
 * @file NkVertexArray.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Un tableau de sommets et son type de primitive (comme sf::VertexArray).
 * @ingroup CanvasModule
 */
// =============================================================================
// NkVertexArray.h — Conteneur de NkVertex + NkPrimitiveType (style SFML)
//
// Equivalent de sf::VertexArray : un tableau dynamique de NkVertex (POD
// position+texCoords+color) accompagne d'un NkPrimitiveType qui dicte la
// facon dont les vertices sont assembles par le backend (POINTS, LINES,
// LINE_STRIP, TRIANGLES, TRIANGLE_STRIP, TRIANGLE_FAN).
//
// USAGE
//   NkVertexArray va(NkPrimitiveType::NK_PrimitiveType_Triangles, 6);
//   va[0] = NkVertex{ 0.f, 0.f,  0.f, 0.f,  255, 0, 0, 255};
//   va[1] = NkVertex{50.f, 0.f,  1.f, 0.f,  0, 255, 0, 255};
//   ... // 4 vertices restants
//   target.Draw(va, states);    // NkRenderTarget::Draw(const NkVertexArray &, const NkRenderStates &)
//
// ARCHITECTURE
//   Composition (NOT private inheritance) sur NkVector<NkVertex> : on garde
//   le control sur l'API exposee (Append, GetVertexCount, …) sans heriter
//   d'une API conteneur generique parasite.
//
//   Pas NkDrawable : NkDrawable et sa signature Draw(NkRenderTarget&, NkRenderStates)
//   existent (etape A.3 faite), mais NkVertexArray n'en herite pas ; c'est
//   la surcharge NkRenderTarget::Draw(const NkVertexArray &, const NkRenderStates &)
//   qui le dessine.
// =============================================================================

#include "NkRenderer2DTypes.h" // NkVertex, NkPrimitiveType, NkRect2f
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace renderer {

		/**
		 * @class NkVertexArray
		 * @brief Un tableau de sommets et son type de primitive (comme sf::VertexArray), dessiné par
		 *        NkRenderTarget::Draw(const NkVertexArray &, const NkRenderStates &) ; il n'hérite pas de NkDrawable.
		 * @ingroup CanvasModule
		 */
		class NkVertexArray {
			public:
				// ── Construction ────────────────────────────────────────────────
				/**
				 * @brief Tableau vide, primitive = TRIANGLES par defaut.
				 */
				NkVertexArray() noexcept = default;

				/**
				 * @brief Tableau avec primitive specifiee et taille initiale (sommets a zero).
				 * @param type Le type de primitive des sommets.
				 * @param count Le nombre de sommets de départ (0 par défaut : tableau vide).
				 */
				explicit NkVertexArray(NkPrimitiveType type, uint32 count = 0) noexcept : mPrimitive(type) {
					if (count > 0)
						mVertices.Resize(count);
				}

				// ── Type de primitive ───────────────────────────────────────────
				/**
				 * @fn SetPrimitiveType
				 * @brief Change la façon dont les sommets sont assemblés au dessin.
				 * @param type Le nouveau type de primitive.
				 */
				void SetPrimitiveType(NkPrimitiveType type) noexcept {
					mPrimitive = type;
				}

				/**
				 * @fn GetPrimitiveType
				 * @brief Le type de primitive du tableau.
				 * @return Le type de primitive (NK_PrimitiveType_Triangles par défaut).
				 */
				NkPrimitiveType GetPrimitiveType() const noexcept {
					return mPrimitive;
				}

				// ── Taille / capacite ───────────────────────────────────────────
				/**
				 * @fn GetVertexCount
				 * @brief Le nombre de sommets du tableau.
				 * @return Le nombre de sommets.
				 */
				uint32 GetVertexCount() const noexcept {
					return static_cast<uint32>(mVertices.Size());
				}

				/**
				 * @fn IsEmpty
				 * @brief Dit si le tableau est vide.
				 * @return Vrai s'il n'y a aucun sommet.
				 */
				bool IsEmpty() const noexcept {
					return mVertices.Size() == 0;
				}

				/**
				 * @fn Clear
				 * @brief Vide tous les vertices (conserve la capacite et le primitive type).
				 */
				void Clear() noexcept {
					mVertices.Clear();
				}

				/**
				 * @fn Resize
				 * @brief Redimensionne le tableau a `count` vertices. Les nouveaux
				 * sommets sont a zero : NkVector::Resize les construit par NkVertex().
				 * @param count Le nouveau nombre de sommets.
				 */
				void Resize(uint32 count) {
					mVertices.Resize(count);
				}

				/**
				 * @fn Reserve
				 * @brief Reserve de la capacite sans changer la taille (pour eviter les
				 * re-allocations sur un Append() en boucle).
				 * @param capacity Le nombre de sommets à pouvoir ranger sans nouvelle allocation.
				 */
				void Reserve(uint32 capacity) {
					mVertices.Reserve(capacity);
				}

				/**
				 * @fn Append
				 * @brief Ajoute un vertex en fin (O(amorti) constant).
				 * @param v Le sommet copié à la fin du tableau.
				 */
				void Append(const NkVertex &v) {
					mVertices.PushBack(v);
				}

				// ── Acces ───────────────────────────────────────────────────────
				/**
				 * @fn operator[]
				 * @brief Accède à un sommet pour le modifier. L'indice n'est pas vérifié par cette classe.
				 * @param index L'indice du sommet, de 0 à GetVertexCount() - 1.
				 * @return Le sommet, modifiable.
				 */
				NkVertex &operator[](uint32 index) noexcept {
					return mVertices[index];
				}

				/**
				 * @fn operator[]
				 * @brief Accède à un sommet en lecture. L'indice n'est pas vérifié par cette classe.
				 * @param index L'indice du sommet, de 0 à GetVertexCount() - 1.
				 * @return Le sommet, en lecture seule.
				 */
				const NkVertex &operator[](uint32 index) const noexcept {
					return mVertices[index];
				}

				/**
				 * @fn Data
				 * @brief Pointeur sur le buffer contigu (pour upload backend).
				 * @return L'adresse du premier sommet ; les sommets sont contigus. Elle change après un ajout qui
				 *         réalloue.
				 */
				NkVertex *Data() noexcept {
					return mVertices.Data();
				}

				/**
				 * @fn Data
				 * @brief L'adresse des sommets en lecture seule.
				 * @return L'adresse du premier sommet ; les sommets sont contigus.
				 */
				const NkVertex *Data() const noexcept {
					return mVertices.Data();
				}

				// ── Bounding box ────────────────────────────────────────────────

				/**
				 * @fn GetBounds
				 * @brief Calcule l'AABB englobante des positions de tous les vertices.
				 * Retourne un rectangle vide (0,0,0,0) si le tableau est vide.
				 * @return Le plus petit rectangle qui contient toutes les positions (x, y, largeur, hauteur) ; (0, 0,
				 *         0, 0) si le tableau est vide.
				 */
				NkRect2f GetBounds() const noexcept {
					const uint32 n = GetVertexCount();
					if (n == 0)
						return NkRect2f(0.f, 0.f, 0.f, 0.f);
					float32 minX = mVertices[0].x, maxX = mVertices[0].x;
					float32 minY = mVertices[0].y, maxY = mVertices[0].y;
					for (uint32 i = 1; i < n; ++i) {
						const float32 x = mVertices[i].x;
						const float32 y = mVertices[i].y;
						if (x < minX)
							minX = x;
						else if (x > maxX)
							maxX = x;
						if (y < minY)
							minY = y;
						else if (y > maxY)
							maxY = y;
					}
					return NkRect2f(minX, minY, maxX - minX, maxY - minY);
				}

			private:
				NkVector<NkVertex> mVertices;
				NkPrimitiveType mPrimitive{NkPrimitiveType::NK_PrimitiveType_Triangles};
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKVERTEXARRAY_H__
