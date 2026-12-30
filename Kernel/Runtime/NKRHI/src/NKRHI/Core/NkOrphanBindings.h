// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkOrphanBindings.h — (02/12/2026) ce que les dorsaux partagent pour les LIAISONS ORPHELINES.
//
// Une liaison orpheline : un jeu de descripteurs (ou un framebuffer) qui lie encore une texture, un tampon ou un
// echantillonneur DETRUIT. Le 02/12, sous DX11, eteindre les reflets d'ecran detruisait leurs cibles alors que le jeu
// global de NkRender3D les liait encore : le dorsal gardait le pointeur brut de la vue et la relisait a la liaison
// suivante (0xC0000005 prouve). Depuis, les dorsaux DX11, DX12 et Vulkan reconnaissent une liaison orpheline et ne
// relisent jamais la vue liberee : DX11 retire la vue du jeu (et du framebuffer) ; DX12 copie le descripteur nul a sa
// place et refuse la passe dont une cible est detruite ; Vulkan refuse de lier le jeu (et la passe), et les traces qui
// en dependent sont sautes. Chaque cas est compte et journalise au niveau erreur (les 16 premiers).
// Le banc : NkRhiBindingBench (NKRHI/Tools/NkBindingBench.h).
// =============================================================================
/**
 * @file NkOrphanBindings.h
 * @brief Interrupteurs de banc partagés par les dorsaux (liaisons orphelines, soumissions, retours lus,
 *        effacement, perte de contexte OpenGL), lus une fois par processus dans l'environnement.
 * @ingroup RHIModule
 */
#pragma once

#ifndef __NKENTSEU_NKRHI_NKORPHANBINDINGS_H__
#define __NKENTSEU_NKRHI_NKORPHANBINDINGS_H__
#include "NKCore/NkTypes.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {

	/**
	 * @fn NkRhiBindingMutation
	 * @brief La contre-epreuve du banc des liaisons orphelines : avec NK_RHI_LIAISONS_MUTATION=1, les dorsaux DX11,
	 *        DX12 et Vulkan ne verifient plus leurs liaisons (le comportement d'avant le 02/12).
	 * @return vrai si la variable est posee (lue une fois par processus).
	 * @note Reservee au banc NkRhiBindingBench, qui s'arrete AVANT toute liaison dangereuse quand la verification
	 *       manque : aucune application ne doit la poser.
	 */
	inline bool NkRhiBindingMutation() {
		static const bool sMutation = env::GetEnvVar("NK_RHI_LIAISONS_MUTATION") != nullptr;
		return sMutation;
	}

	/**
	 * @fn NkRhiSubmitMutation
	 * @brief (demande de noyaux-vitesse) La contre-epreuve du banc des erreurs du peripherique :
	 *        NK_RHI_SOUMISSION_MUTATION=1 fait IGNORER le retour des soumissions (le comportement d'avant le 02/12) ;
	 *        le banc NkRhiErrorBench doit alors rougir. Aucune application ne doit la poser.
	 * @return vrai si la variable est posee (lue une fois par processus).
	 */
	inline bool NkRhiSubmitMutation() {
		static const bool sMutation = env::GetEnvVar("NK_RHI_SOUMISSION_MUTATION") != nullptr;
		return sMutation;
	}

	/**
	 * @fn NkRhiReadbackLogging
	 * @brief (02/12/2026, demande de noyaux-vitesse) Le RELEVE DES RETOURS LUS : avec NK_RHI_RETOURS_LUS=1, un
	 *        dispositif note le nom de chaque appel dont il a lu le retour (Vulkan : CheckResult ; OpenGL :
	 *        glGetGraphicsResetStatus apres la presentation) et le journalise a l'extinction.
	 * @return vrai si la variable est posee (lue une fois par processus).
	 * @note Le banc des erreurs s'en sert pour prouver que chaque envoi interne est lu ; sans la variable, rien n'est
	 *       note (aucun cout).
	 */
	inline bool NkRhiReadbackLogging() {
		static const bool sReport = env::GetEnvVar("NK_RHI_RETOURS_LUS") != nullptr;
		return sReport;
	}

	/**
	 * @fn NkRhiClearMutation
	 * @brief (02/12/2026) La contre-epreuve du banc de l'effacement (NkRhiClearBench) : avec
	 *        NK_RHI_EFFACEMENT_MUTATION=1, le ClearBuffer de DX11 et de DX12 n'enregistre PAS le remplissage
	 *        (l'ancien « vrai » menteur) : le banc doit rougir. Aucune application ne la pose.
	 * @return vrai si la variable est posee (lue une fois par processus).
	 */
	inline bool NkRhiClearMutation() {
		static const bool sMutation = env::GetEnvVar("NK_RHI_EFFACEMENT_MUTATION") != nullptr;
		return sMutation;
	}

	/**
	 * @fn NkRhiGlSimulatedLoss
	 * @brief Le banc OpenGL de la perte du contexte : avec NK_RHI_GL_PERTE_SIMULEE=1, le premier
	 *        glGetGraphicsResetStatus lu apres la presentation est REMPLACE par GL_UNKNOWN_CONTEXT_RESET.
	 * @return vrai si la variable est posee (lue une fois par processus).
	 * @note Le contexte reste sain : seul le chemin du retour est eprouve, l'appel etant nomme « ... (banc) ». Aucune
	 *       application ne la pose.
	 */
	inline bool NkRhiGlSimulatedLoss() {
		static const bool sSimulated = env::GetEnvVar("NK_RHI_GL_PERTE_SIMULEE") != nullptr;
		return sSimulated;
	}

	/**
	 * @brief Le nombre de lignes de journal ecrites par dispositif pour les liaisons orphelines ; au-dela, elles sont
	 *        seulement comptees (OrphanBindings() de chaque dispositif).
	 */
	static constexpr uint64 kNkRhiBindingLogMax = 16;

} // namespace nkentseu

#endif // __NKENTSEU_NKRHI_NKORPHANBINDINGS_H__
