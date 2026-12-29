// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKSL_NKMSLCONVENTIONS_H__
#define __NKENTSEU_NKSL_NKMSLCONVENTIONS_H__

/**
 * @file NkMslConventions.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Où vont les ressources en MSL : une seule convention de numérotation, partagée par ceux qui
 *        écrivent le MSL (NkShaderConverter::SpirvToMsl, le générateur MSL de NKSL) et par celui qui le lie
 *        (NkMetalDevice, NkMetalCommandBuffer).
 * @note binding N donne buffer(N), texture(N), sampler(N), le set étant ignoré ; un échantillonneur
 *       au-delà des cases de Metal devient constexpr ; les tampons de sommets partent de kNkMslVertexBufferBase ; les
 *       constantes poussées vont en kNkMslPushConstantBuffer. Détail et raison ci-dessous. En-tête sans
 *       dépendance, lisible en C++ comme en Objective-C++.
 * @ingroup NKSL
 */
// =============================================================================
// NkMslConventions.h — OU VONT LES RESSOURCES EN MSL (2026-09-30)
//
// UNE SEULE convention, partagee par ceux qui ECRIVENT le MSL (NKSL :
// NkShaderConverter::SpirvToMsl, et par lui le chemin NkSL -> MSL) et par celui
// qui le LIE (NKRHI : NkMetalDevice / NkMetalCommandBuffer). Avant elle, chacun
// avait la sienne : SPIRV-Cross numerotait les ressources dans l'ordre de
// decouverte, le generateur MSL natif de NKSL comptait les samplers a part, et
// le device liait « binding N -> index N » avec le tampon de sommets en 0, sur
// le tampon de la camera. Rien ne tombait au bon endroit.
//
// LA CONVENTION (Metal : 31 tampons, 128 textures sur macOS, 16 samplers) :
//   - ressource de descripteur (set S, binding N)  -> buffer(N) / texture(N) /
//     sampler(N), l'ensemble S est ignore : les shaders du moteur numerotent
//     leurs bindings sans doublon d'un ensemble a l'autre (comme pour OpenGL) ;
//   - sampler de binding >= kNkMslMaxSamplerSlots, ou sampler de comparaison
//     (sampler2DShadow...) de binding >= 16 : sampler CONSTEXPR dans le shader
//     (lineaire, bord ; comparaison <= pour l'ombre) -- Metal n'a que 16 cases ;
//   - tampons de sommets : liaison B -> buffer(kNkMslVertexBufferBase + B) ;
//   - push constants : buffer(kNkMslPushConstantBuffer).
//
// En-tete sans dependance, lisible en C++ comme en Objective-C++.
// =============================================================================

namespace nkentseu {

	/**
	 * @brief Premier index Metal des tampons de sommets (liaison 0 vers 26, 1 vers 27...).
	 * @note Au-dessus de tout binding de tampon des nuanceurs du moteur (le plus haut : 25).
	 */
	static constexpr unsigned int kNkMslVertexBufferBase = 26u;
	/**
	 * @brief Nombre de tampons de sommets réservés à partir de kNkMslVertexBufferBase.
	 */
	static constexpr unsigned int kNkMslMaxVertexBuffers = 4u;

	/**
	 * @brief Index Metal des constantes poussées (setVertexBytes, setFragmentBytes).
	 */
	static constexpr unsigned int kNkMslPushConstantBuffer = 30u;

	/**
	 * @brief Nombre d'échantillonneurs liables par étage dans Metal ; au-delà, un échantillonneur constexpr.
	 */
	static constexpr unsigned int kNkMslMaxSamplerSlots = 16u;

	/**
	 * @brief Nombre de textures liables par étage (macOS ; 31 sur les anciens iOS).
	 */
	static constexpr unsigned int kNkMslMaxTextureSlots = 128u;

} // namespace nkentseu

#endif // __NKENTSEU_NKSL_NKMSLCONVENTIONS_H__
