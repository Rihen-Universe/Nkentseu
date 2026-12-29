#pragma once

#ifndef __NKENTSEU_NKANIMA_NKREALTIME_H__
#define __NKENTSEU_NKANIMA_NKREALTIME_H__
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// Realtime/NkRealtime.h — LA PHYSIQUE D'ANIMATION EN TEMPS REEL (06/10/2026).
//
// Ce que le jeu (Noge), le sequenceur (NKScena) et le simulateur (PV3DE)
// appellent A CHAQUE IMAGE, sans dependre d'aucun moteur physique :
//
//   NkSpringBones   le mouvement SECONDAIRE a ressorts (os suiveurs : raideur,
//                   amortissement, gravite, angle maximal, spheres) ;
//   NkLiveBalance   l'EQUILIBRE : le centre de masse garde au-dessus des appuis ;
//   NkFootIK        l'IK DES PIEDS sur sol irregulier (lancer de rayon de l'hote) ;
//   NkRagdollBlend  la BASCULE animation <-> ragdoll avec fondu (chute, choc),
//                   et le RELEVEMENT ;
//   NkRtCharacter   les quatre, dans le bon ordre, pour un personnage.
//
// Le sol vient de l'hote (NkRtGround) ; le squelette, d'une vue construite une
// fois (NkRtRig). La FABRICATION (corriger toute une animation, l'auto-pose de
// corps entier, cuire le secondaire) n'est PAS ici : elle est dans l'atelier
// prive (Kernel/AnimaAtelier), qui s'appuie sur ces briques.
// =============================================================================

/**
 * @file NkRealtime.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief En-tête d'agrégation de la physique d'animation en temps réel : ressorts secondaires, équilibre, IK des
 *        pieds, bascule ragdoll, et le personnage qui les enchaîne.
 * Appelé à chaque image par le jeu, le séquenceur et le simulateur, sans moteur physique ; le sol vient de l'hôte
 * (NkRtGround), le squelette d'une vue construite une fois (NkRtRig).
 * @ingroup NKAnima
 */

#include "NKAnima/Realtime/NkRtMath.h"
#include "NKAnima/Realtime/NkRtRig.h"
#include "NKAnima/Realtime/NkRtTwist.h"
#include "NKAnima/Realtime/NkRtHingeIK.h"
#include "NKAnima/Realtime/NkRtBend.h"
#include "NKAnima/Realtime/NkRtChainTurn.h"
#include "NKAnima/Realtime/NkRtEase.h"
#include "NKAnima/Realtime/NkRtGround.h"
#include "NKAnima/Realtime/NkSpringBones.h"
#include "NKAnima/Realtime/NkLiveBalance.h"
#include "NKAnima/Realtime/NkFootIK.h"
#include "NKAnima/Realtime/NkRagdollBlend.h"
#include "NKAnima/Realtime/NkRtCharacter.h"

#endif // __NKENTSEU_NKANIMA_NKREALTIME_H__
