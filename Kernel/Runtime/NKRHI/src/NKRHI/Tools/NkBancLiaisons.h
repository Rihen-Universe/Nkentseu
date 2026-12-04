// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkBancLiaisons.h — (02/12/2026, trr23) le banc des LIAISONS ORPHELINES du RHI (voir NKRHI/Core/NkLiaisonsOrphelines.h).
// =============================================================================
#pragma once
#include "NKCore/NkTypes.h"

namespace nkentseu {

	/// @brief Le banc des liaisons orphelines, sur DX11, DX12 et Vulkan, chacun SANS fenetre. Une texture et un tampon
	/// sont lies a un jeu de descripteurs, une cible a un framebuffer. D'abord le temoin, tout vivant : rien d'orphelin,
	/// la passe s'ouvre, aucun compte. Puis la texture, le tampon et la cible sont DETRUITS encore lies, et le dorsal doit
	/// le voir avant toute liaison (DX11 : la vue retiree du jeu et du framebuffer, jamais l'ancien pointeur ; DX12 : le
	/// descripteur nul a la place, la passe refusee ; Vulkan : le jeu et la passe refuses) ; alors seulement, la vraie
	/// suite de commandes est enregistree, soumise et attendue.
	/// Contre-epreuve : NK_RHI_LIAISONS_MUTATION=1 coupe la verification des dorsaux ; le banc doit rougir, et il s'arrete
	/// AVANT de lier quoi que ce soit de detruit (jamais de lecture d'une vue liberee, meme en contre-epreuve).
	/// NKCraft : NK_REALISTE=banc_liaisons.
	/// @return le nombre d'echecs (0 = vert).
	int32 NkRhiBancLiaisons();

	/// @brief (trr23, demande de noyaux-vitesse) Le banc des ERREURS DU PERIPHERIQUE et de maxComputeWorkGroupCount, sur
	/// DX11, DX12 et Vulkan sans fenetre : (1) les trois limites du Dispatch lues (Vulkan : au moins 65535, le minimum de
	/// la norme) ; (2) un dispositif neuf et une vraie soumission vide : aucune erreur (pas de fausse alarme) ; puis un
	/// retour d'echec (VK_ERROR_DEVICE_LOST, DXGI_ERROR_DEVICE_REMOVED) passe par le MEME chemin que la soumission
	/// (BancSimulerRetour) : l'erreur est « peripherique perdu », nommee avec l'appel ; une seconde ne l'ecrase pas.
	/// Contre-epreuve : NK_RHI_SOUMISSION_MUTATION=1 (le retour ignore, comme avant) : le banc doit rougir.
	/// NKCraft : NK_REALISTE=banc_erreurs. Aucun appareil n'est reellement perdu (jamais : l'ecran bleu du 02/12).
	/// @return le nombre d'echecs (0 = vert).
	int32 NkRhiBancErreurs();

	/// @brief (02/12/2026, trr25) Le banc de l'EFFACEMENT DES TAMPONS (NkICommandBuffer::ClearBuffer) sur DX11, DX12 et
	/// Vulkan sans fenetre : un tampon de stockage rempli de 0xDEADBEEF, efface en entier (0), puis une plage du milieu
	/// remplie (0x12345678, offset 16, 32 octets), relu mot a mot ; un refus (offset non multiple de 4) ne touche rien.
	/// Les trois dorsaux doivent effacer VRAIMENT (trr26 : DX11 aussi, par ClearUnorderedAccessViewUint ; avant, il
	/// etait rapporte, pas compte). Contre-epreuve : NK_RHI_EFFACEMENT_MUTATION=1 (DX11 et DX12 n'enregistrent plus le
	/// remplissage, l'ancien « vrai » menteur) : le banc doit rougir. NKCraft : NK_REALISTE=banc_effacement.
	/// @return le nombre d'echecs (0 = vert).
	int32 NkRhiBancEffacement();

	class NkIDevice;

	/// @brief Les objets vivants d'un dispositif DX11, DX12 ou Vulkan : textures, tampons, echantillonneurs, pipelines,
	/// jeux de descripteurs et framebuffers. L'instrument du banc de fuite des bascules des reflets (NKCraft, ligne
	/// « BANC reflets : etat final ») : une bascule qui oublie de rendre un objet le fait monter.
	/// @param dev le dispositif (nul : 0).
	/// @return le compte, ou 0 pour un autre dorsal.
	uint64 NkRhiObjetsVivants(NkIDevice *dev);

} // namespace nkentseu
