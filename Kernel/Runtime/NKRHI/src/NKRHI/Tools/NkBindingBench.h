// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkBindingBench.h — (02/12/2026) le banc des LIAISONS ORPHELINES du RHI (voir NKRHI/Core/NkOrphanBindings.h).
// =============================================================================
#pragma once

#ifndef __NKENTSEU_NKRHI_NKBINDINGBENCH_H__
#define __NKENTSEU_NKRHI_NKBINDINGBENCH_H__
#include "NKCore/NkTypes.h"

namespace nkentseu {

	/**
	 * @fn NkRhiBindingBench
	 * @brief Le banc des liaisons orphelines, sur DX11, DX12 et Vulkan, chacun SANS fenêtre. Une texture et un
	 *        tampon sont liés à un jeu de descripteurs, une cible à un framebuffer. D'abord le témoin, tout vivant :
	 *        rien d'orphelin, la passe s'ouvre, aucun compte. Puis la texture, le tampon et la cible sont DÉTRUITS
	 *        encore liés, et le dorsal doit le voir avant toute liaison (DX11 : la vue retirée du jeu et du
	 *        framebuffer, jamais l'ancien pointeur ; DX12 : le descripteur nul à la place, la passe refusée ;
	 *        Vulkan : le jeu et la passe refusés) ; alors seulement, la vraie suite de commandes est enregistrée,
	 *        soumise et attendue.
	 * @return Le nombre d'échecs (0 = vert).
	 * @note Contre-épreuve : NK_RHI_LIAISONS_MUTATION=1 coupe la vérification des dorsaux ; le banc doit rougir, et
	 *       il s'arrête AVANT de lier quoi que ce soit de détruit (jamais de lecture d'une vue libérée, même en
	 *       contre-épreuve). NKCraft : NK_REALISTE=banc_liaisons.
	 */
	int32 NkRhiBindingBench();

	/**
	 * @fn NkRhiErrorBench
	 * @brief (demande de noyaux-vitesse) Le banc des ERREURS DU PÉRIPHÉRIQUE et de
	 *        maxComputeWorkGroupCount, sur DX11, DX12 et Vulkan sans fenêtre : (1) les trois limites du Dispatch
	 *        lues (Vulkan : au moins 65535, le minimum de la norme) ; (2) un dispositif neuf et une vraie soumission
	 *        vide : aucune erreur (pas de fausse alarme) ; puis un retour d'échec (VK_ERROR_DEVICE_LOST,
	 *        DXGI_ERROR_DEVICE_REMOVED) passé par le MÊME chemin que la soumission (BenchSimulateReadback) : l'erreur
	 *        est « périphérique perdu », nommée avec l'appel ; une seconde ne l'écrase pas.
	 * @return Le nombre d'échecs (0 = vert).
	 * @note Contre-épreuve : NK_RHI_SOUMISSION_MUTATION=1 (le retour ignoré, comme avant) : le banc doit rougir.
	 *       NKCraft : NK_REALISTE=banc_erreurs. Aucun appareil n'est réellement perdu (jamais : l'écran bleu du
	 *       02/12).
	 */
	int32 NkRhiErrorBench();

	/**
	 * @fn NkRhiClearBench
	 * @brief (02/12/2026) Le banc de l'EFFACEMENT DES TAMPONS (NkICommandBuffer::ClearBuffer) sur DX11, DX12
	 *        et Vulkan sans fenêtre : un tampon de stockage rempli de 0xDEADBEEF, effacé en entier (0), puis une
	 *        plage du milieu remplie (0x12345678, offset 16, 32 octets), relu mot à mot ; un refus (offset non
	 *        multiple de 4) ne touche rien. Les trois dorsaux doivent effacer VRAIMENT (DX11 aussi, par
	 *        ClearUnorderedAccessViewUint ; avant, il était rapporté, pas compté).
	 * @return Le nombre d'échecs (0 = vert).
	 * @note Contre-épreuve : NK_RHI_EFFACEMENT_MUTATION=1 (DX11 et DX12 n'enregistrent plus le remplissage,
	 *       l'ancien « vrai » menteur) : le banc doit rougir. NKCraft : NK_REALISTE=banc_effacement.
	 */
	int32 NkRhiClearBench();

	class NkIDevice;

	/**
	 * @fn NkRhiLiveObjects
	 * @brief Les objets vivants d'un dispositif DX11, DX12 ou Vulkan : textures, tampons, échantillonneurs,
	 *        pipelines, jeux de descripteurs et framebuffers. L'instrument du banc de fuite des bascules des
	 *        reflets (NKCraft, ligne « BANC reflets : état final ») : une bascule qui oublie de rendre un objet le
	 *        fait monter.
	 * @param dev Le dispositif (nul : 0).
	 * @return Le compte, ou 0 pour un autre dorsal.
	 */
	uint64 NkRhiLiveObjects(NkIDevice *dev);

} // namespace nkentseu

#endif // __NKENTSEU_NKRHI_NKBINDINGBENCH_H__
