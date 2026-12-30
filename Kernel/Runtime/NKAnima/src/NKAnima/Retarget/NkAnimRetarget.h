/**
 * @file NkAnimRetarget.h
 * @brief Le reciblage : une pose ou un clip d'un squelette joué sur un autre, par une table d'appariement des joints.
 * @details Retarget/ : rejouer un clip d'un squelette sur un autre ; consomme Skeleton/, n'en redefinit rien.
 *
 *          PROBLEME RESOLU
 *            Une animation est authoree pour UN squelette. La rejouer sur un autre
 *            personnage : plus grand, aux proportions differentes, a la pose de repos
 *            differente : donne une pose cassee si l'on se contente de recopier les
 *            transforms locaux. C'est la brique qui manque pour reutiliser une
 *            bibliotheque de mouvements sur plusieurs personnages, et elle etait
 *            explicitement notee « reellement non commencee » dans la roadmap NkAnima.
 *
 *          LES TROIS REGLES, ET POURQUOI CHACUNE
 *
 *            1. ON TRANSFERE LE DELTA PAR RAPPORT AU REPOS, PAS LE TRANSFORM ABSOLU.
 *               Deux rigs n'ont pas la meme pose de repos : l'un en T, l'autre en A, ou
 *               simplement des axes d'os orientes autrement. Recopier la rotation locale
 *               absolue impose au personnage cible la pose de repos de la SOURCE : bras
 *               qui tombent, epaules tordues. On transfere donc l'ECART a la pose de
 *               repos :
 *                       cible_locale = repos_cible × (repos_source)⁻¹ × source_locale
 *               Le personnage part de SA pose de repos et subit le meme mouvement.
 *               Corollaire verifiable : si la source est exactement a son repos, la cible
 *               reste exactement au sien.
 *
 *            2. LES ROTATIONS SE TRANSFERENT, LES TRANSLATIONS NON : SAUF LA RACINE.
 *               La longueur des os appartient au personnage, pas au mouvement : copier la
 *               translation d'un os disloquerait le squelette cible. Seule la RACINE se
 *               deplace dans le monde, et sa translation est mise a l'echelle du rapport
 *               de TAILLE des deux squelettes. Sans ce facteur, un personnage deux fois
 *               plus grand fait les memes pas qu'un petit : il patine, ou il vole.
 *
 *            3. UN OS NON APPARIE GARDE SA POSE DE REPOS.
 *               Il serait tentant de laisser sa transform a l'identite : ce serait
 *               effondrer l'os sur son parent. Les rigs n'ont jamais exactement les memes
 *               os (doigts, os de torsion, os d'accessoire) ; ce cas est la norme, pas
 *               l'exception.
 *
 *          CE QUE CE MODULE NE FAIT PAS (et pourquoi c'est assume)
 *            • Pas de correction de plantage de pied (IK de verrouillage au sol) : cela
 *              demande la geometrie du sol et un solveur IK par frame : c'est la couche
 *              au-dessus, qui utilisera NkIKSystem, deja livre.
 *            • Pas d'appariement automatique par ANALYSE de la morphologie. L'appariement
 *              se fait par NOM, avec normalisation, ou a la main. Deviner la structure
 *              d'un rig inconnu produirait des correspondances fausses sans le dire.
 *            • Pas de correction de volume (epaules qui s'interpenetrent) : c'est du
 *              post-traitement de pose, pas du reciblage.
 *
 *          UNE SEULE STRUCTURE DE SQUELETTE (2026-09-04)
 *            Le reciblage consomme `NkSkeletonDef` : LA structure du moteur, partagee
 *            par l'ECS, la peau et les systemes a venir. L'ancienne `NkRetargetSkeleton`
 *            (locaux + noms + topo) N'EXISTE PLUS : ce qu'elle stockait se derive de
 *            l'actif (BindLocal), ce qu'elle apportait (BuildTopo avec detection de
 *            cycle, BindHeight) vit sur l'actif. La convention de repos est absorbee UNE
 *            fois, a l'import (NkSkeletonDef::FromLocalBind) : jamais dans une seconde
 *            structure qui la porterait en parallele.
 *
 *          CPU PUR, zero GPU : testable en headless, meme pendant un entrainement.
 * @ingroup NKAnima
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKANIMA_NKANIMRETARGET_H__
#define __NKENTSEU_NKANIMA_NKANIMRETARGET_H__

#include "NKMath/NKMath.h"
#include "NKAnima/Clip/NkAnimation.h"
#include "NKAnima/Skeleton/NkSkeletonDef.h"

#include "NKContainers/String/NkString.h"

namespace nkentseu {
	namespace anim {

		/**
		 * @brief La table d'appariement : pour chaque joint cible, l'indice du joint source (-1 : non apparié).
		 * Orientée cible parce que c'est la cible qu'on remplit : tout joint cible doit recevoir une valeur, même sans
		 * source.
		 * @ingroup NKAnima
		 */
		struct NkRetargetMap {
				/// @brief Pour chaque joint cible, l'indice du joint source (-1 : non apparié).
				NkVector<int32> targetToSource;

				/**
				 * @brief La table couvre-t-elle le squelette cible ?
				 * @param targetCount Le nombre de joints de la cible.
				 * @return true si la table a exactement une entrée par joint cible.
				 */
				bool Valid(uint32 targetCount) const {
					return (uint32)targetToSource.Size() == targetCount;
				}

				/**
				 * @brief Le nombre de joints cibles appariés.
				 * @return Le nombre d'entrées positives ou nulles.
				 */
				uint32 MappedCount() const {
					uint32 n = 0;
					for (uint32 i = 0; i < (uint32)targetToSource.Size(); ++i)
						if (targetToSource[i] >= 0)
							n++;
					return n;
				}
		};

		/**
		 * @brief Les réglages du reciblage.
		 * @ingroup NKAnima
		 */
		struct NkRetargetParams {
				/// @brief Met la translation de la RACINE a l'echelle du rapport de taille des
				/// deux squelettes. Desactivable pour un mouvement sur place (idle), ou
				/// quand la racine est deja exprimee dans une unite normalisee.
				bool scaleRootTranslation = true;
				/// @brief Facteur impose (<= 0 : deduit du rapport des hauteurs de repos).
				float32 rootScale = 0.f;
				/// @brief Transfere aussi la translation des joints NON racine. Faux par defaut,
				/// et ce defaut est le bon : la longueur des os appartient au personnage.
				/// A n'activer que pour un rig ou les translations sont animees a dessein
				/// (machoire coulissante, os telescopique).
				bool transferBoneTranslation = false;
		};

		/**
		 * @brief Le reciblage de poses et de clips entre deux squelettes (fonctions statiques, sans état).
		 * @ingroup NKAnima
		 */
		class NkAnimRetarget {
			public:
				// ── APPARIEMENT PAR NOM ─────────────────────────────────────────────
				/**
				 * @brief Apparie les joints par leur nom normalisé (voir NormalizeJointName).
				 * Sans cette normalisation, deux rigs qui décrivent le même squelette n'apparient rien.
				 * @param src Le squelette source.
				 * @param dst Le squelette cible.
				 * @param out Reçoit la table, une entrée par joint de `dst`.
				 * @return Le nombre de joints appariés.
				 */
				static uint32 BuildMapByName(const NkSkeletonDef &src, const NkSkeletonDef &dst, NkRetargetMap &out);

				/**
				 * @brief Le nom normalisé d'un joint : minuscules, sans espaces, sans tirets ni soulignés, et sans
				 * préfixe de rig (tout ce qui précède le dernier ':', donc « prefixe:Hips » devient « hips »). Exposée
				 * pour que l'interface montre pourquoi deux noms s'apparient, ou pas.
				 * @param raw Le nom brut.
				 * @return Le nom normalisé (nouvelle chaîne).
				 */
				static NkString NormalizeJointName(const NkString &raw);

				// ── RECIBLAGE D'UNE POSE ────────────────────────────────────────────
				/**
				 * @brief Recible une pose.
				 * @param src Le squelette source.
				 * @param dst Le squelette cible.
				 * @param map La table d'appariement, une entrée par joint de `dst`.
				 * @param srcLocal Les transformations locales du squelette source à un instant donné.
				 * @param outLocal Reçoit dst.Count() transformations locales, pour tous les joints : les non appariés
				 * reçoivent leur pose de repos.
				 * @param p Les réglages.
				 * @return false si les tailles sont incohérentes.
				 */
				static bool RetargetPose(const NkSkeletonDef &src, const NkSkeletonDef &dst, const NkRetargetMap &map,
										 const NkVector<NkMat4f> &srcLocal, NkVector<NkMat4f> &outLocal,
										 const NkRetargetParams &p = NkRetargetParams{});

				// ── RECIBLAGE D'UN CLIP ENTIER ──────────────────────────────────────
				/**
				 * @brief Recible un clip entier : produit un clip joué sur `dst`.
				 * Les clés sont reprises telles quelles (mêmes temps) : le reciblage change la pose, jamais le rythme.
				 * @param srcClip Le clip source ; il doit être en mode local (`skeletalLocal`) : un clip déjà converti
				 * en matrices de peau a perdu la hiérarchie.
				 * @param src Le squelette source.
				 * @param dst Le squelette cible.
				 * @param map La table d'appariement, une entrée par joint de `dst`.
				 * @param outClip Reçoit le clip reciblé.
				 * @param p Les réglages.
				 * @return false si le clip source n'est pas local, si la cible est vide ou si la table ne la couvre
				 * pas.
				 */
				static bool RetargetClip(const NkAnimationClip &srcClip, const NkSkeletonDef &src,
										 const NkSkeletonDef &dst, const NkRetargetMap &map, NkAnimationClip &outClip,
										 const NkRetargetParams &p = NkRetargetParams{});

				/**
				 * @brief Le rapport de taille entre deux squelettes : la hauteur de repos de la cible sur celle de la
				 * source.
				 * @param src Le squelette source.
				 * @param dst Le squelette cible.
				 * @return Le rapport ; 1 si l'une des deux hauteurs est dégénérée (plutôt que de diviser par zéro).
				 */
				static float32 HeightRatio(const NkSkeletonDef &src, const NkSkeletonDef &dst);

				/**
				 * @brief L'auto-test du reciblage, sans carte graphique.
				 * @return true si tous les cas passent.
				 */
				static bool SelfTest();
		};

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKANIMRETARGET_H__
