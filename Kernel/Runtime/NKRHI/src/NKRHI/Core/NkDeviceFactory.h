// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRHI_NKDEVICEFACTORY_H__
#define __NKENTSEU_NKRHI_NKDEVICEFACTORY_H__
/**
 * @file NkDeviceFactory.h
 * @brief Fabrique du RHI : crée le NkIDevice qui convient à partir d'un NkDeviceInitInfo.
 * @ingroup RHIModule
 */
// =============================================================================
// NkDeviceFactory.h
// Factory RHI - cree le NkIDevice approprie a partir d'un NkDeviceInitInfo.
// Point d'entree unique pour toute la couche RHI.
//
// Distinction compile-time vs runtime :
//   - IsApiSupported()    : compile-time — l'API est-elle compilée dans le binaire ?
//   - CreateAutoDetect()  : runtime      — teste chaque API sur le matériel courant.
//     La priorité par plateforme est : Windows → Vulkan > DX12 > DX11 > OpenGL > Software
//                                      macOS/iOS → Metal > OpenGL > Software
//                                      Linux/Android → Vulkan > OpenGL > Software
// =============================================================================
#include "NkIDevice.h"
#include "NKContainers/Sequential/NkVector.h"
#include <initializer_list>

namespace nkentseu {

	/**
	 * @class NkDeviceFactory
	 * @brief Fabrique des périphériques : le point d'entrée unique de la couche RHI.
	 * @ingroup RHIModule
	 */
	class NkDeviceFactory {
		public:
			// Creer depuis un bloc d'initialisation complet.
			/**
			 * @fn Create
			 * @brief Crée un périphérique pour l'API indiquée dans le bloc d'initialisation.
			 * @param init Bloc d'initialisation (fenêtre, API, options).
			 * @return Le périphérique, à rendre par Destroy ; nullptr en cas d'échec.
			 */
			static NkIDevice *Create(const NkDeviceInitInfo &init);

			// Creer en specifiant l'API explicitement.
			/**
			 * @fn CreateForApi
			 * @brief Crée un périphérique pour une API donnée explicitement.
			 * @param api  API voulue.
			 * @param init Bloc d'initialisation.
			 * @return Le périphérique, ou nullptr si l'API n'est pas compilée ou échoue.
			 */
			static NkIDevice *CreateForApi(NkGraphicsApi api, const NkDeviceInitInfo &init);

			// Raccourci Apple : cree un device Metal a partir d'une CAMetalLayer opaque
			// (typiquement window->GetSurfaceDesc().metalLayer). Le device ne cree PAS la
			// surface, il la recoit — c'est la glue fenetre -> RHI. preferredDevice est
			// optionnel (id<MTLDevice> ; sinon device systeme par defaut).
			// Retourne nullptr si Metal n'est pas compile (NK_RHI_METAL_ENABLED).
			/**
			 * @fn CreateMetalFromLayer
			 * @brief Raccourci Apple : crée un périphérique Metal sur une CAMetalLayer déjà créée par la fenêtre.
			 * @param caMetalLayer    La couche (window->GetSurfaceDesc().metalLayer), reçue et non créée.
			 * @param preferredDevice id<MTLDevice> voulu, ou nullptr pour le périphérique système.
			 * @return Le périphérique, ou nullptr si Metal n'est pas compilé (NK_RHI_METAL_ENABLED).
			 */
			static NkIDevice *CreateMetalFromLayer(void *caMetalLayer, void *preferredDevice = nullptr);

			// Creer avec chaine de fallback explicite.
			/**
			 * @fn CreateWithFallback
			 * @brief Essaie des API dans l'ordre donné et rend le premier périphérique qui fonctionne.
			 * @param init  Bloc d'initialisation.
			 * @param order Ordre des API à essayer.
			 * @return Le périphérique, ou nullptr si aucune ne fonctionne.
			 */
			static NkIDevice *CreateWithFallback(const NkDeviceInitInfo &init,
												 std::initializer_list<NkGraphicsApi> order);

			// Détection automatique à l'exécution : teste les APIs dans l'ordre optimal
			// pour la plateforme et retourne le premier device fonctionnel.
			// Modifie init.api avec l'API choisie pour que l'appelant sache ce qui a été sélectionné.
			// Retourne nullptr si aucune API ne fonctionne.
			/**
			 * @fn CreateAutoDetect
			 * @brief Essaie les API dans l'ordre le meilleur pour la plateforme et rend le premier périphérique qui
			 *        fonctionne (Windows : Vulkan, DX12, DX11, OpenGL, logiciel).
			 * @param init Bloc d'initialisation ; init.api reçoit l'API retenue.
			 * @return Le périphérique, ou nullptr si aucune API ne fonctionne.
			 */
			static NkIDevice *CreateAutoDetect(NkDeviceInitInfo &init);

			// Retourne les APIs compilées dans ce binaire (détection compile-time uniquement).
			// Utile pour afficher les options disponibles dans un menu de configuration.
			/**
			 * @fn GetSupportedApis
			 * @brief Liste les API compilées dans ce binaire (sans tester le matériel).
			 * @return La liste des API.
			 */
			static NkVector<NkGraphicsApi> GetSupportedApis();

			// Verifier si une API est compilée dans ce binaire (compile-time).
			// Ne garantit PAS que l'API fonctionne sur le matériel courant.
			/**
			 * @fn IsApiSupported
			 * @brief Dit si une API est compilée dans ce binaire.
			 * @param api API.
			 * @return Vrai si elle est compilée ; ne garantit pas qu'elle fonctionne sur la machine.
			 */
			static bool IsApiSupported(NkGraphicsApi api);

			// Detruire proprement.
			/**
			 * @fn Destroy
			 * @brief Arrête et libère un périphérique créé par la fabrique.
			 * @param device Pointeur vers le périphérique ; remis à nullptr.
			 */
			static void Destroy(NkIDevice *&device);
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKRHI_NKDEVICEFACTORY_H__
