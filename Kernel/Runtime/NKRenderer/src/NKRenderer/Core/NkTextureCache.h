/**
 * @file NkTextureCache.h
 * @brief Le cache des actifs cuits dans Build/Cache/Assets : chaque fichier est nommé par l'empreinte du contenu
 *        source et des options de cuisson.
 * @details Un actif cuit est un DERIVE, comme un `.obj` : il ne va jamais dans le depot,
 *          jamais a cote de sa source. Il vit dans `Build/Cache/Assets/`, ignore par git,
 *          et son nom EST son empreinte.
 *
 *          ── L'EMPREINTE PORTE LE CONTENU, PAS LA DATE ────────────────────────────────
 *          `empreinte = FNV-1a 64 (octets du fichier source) melange a FNV-1a 64 (options
 *          de cuisson)`. Source modifiee ou option changee -> autre empreinte -> autre
 *          fichier -> recuisson automatique. Il n'existe donc AUCUN etat « actif perime » :
 *          un actif perime n'est pas invalide, il est simplement introuvable.
 *
 *          🔴 Pourquoi le CONTENU et pas l'horodatage : le depot a deja paye
 *          « un cache qui compare les dates ne voit pas un fichier restaure » (2026-08-22).
 *          Un `git checkout` d'une texture remet un ancien contenu avec une date NEUVE ;
 *          un cache par date sert alors l'actif du nouveau contenu pour l'ancien. Le prix
 *          du contenu est une lecture du fichier (pas un decodage) : ~10 ms pour un PNG de
 *          10 Mo, contre ~300 ms de decodage economises.
 *
 *          ── CUISSON PARESSEUSE ───────────────────────────────────────────────────────
 *          Le premier chargement decode, cuit, ecrit le cache et televerse ; les suivants
 *          televersent seulement. Aucun geste demande a personne : c'est ce que font
 *          `Library/` d'Unity et le cache de donnees derivees d'Unreal.
 *
 *          `NK_TEX_CACHE=0` dans l'environnement desactive tout le mecanisme. C'est ce qui
 *          rend l'avant/apres mesurable sur la MEME application, sans recompiler.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef NKENTSEU_RENDERER_CORE_NKTEXTURECACHE_H
#define NKENTSEU_RENDERER_CORE_NKTEXTURECACHE_H

#include "NKContainers/String/NkString.h"
#include "NKImage/Core/NkTextureOven.h"

namespace nkentseu {
	namespace renderer {

		/// @brief Le cache des textures déjà préparées sur disque.
		class NkTextureCache {
			public:
				/// @brief Racine du cache. Relative au repertoire courant, comme tout le
				/// reste des chemins du moteur.
				/// Une seule definition, partagee avec le four : voir
				/// `NkTexCacheNaming` dans NKImage/Core/NkTextureOven.h.
				static const char *Root() noexcept {
					return NkTexCacheNaming::RootDir();
				}

				/// @brief Le cache est-il actif ? (`NK_TEX_CACHE=0` le coupe.)
				[[nodiscard]] static bool Active() noexcept;

				/// @brief Empreinte du CONTENU du fichier source melangee aux options de
				/// cuisson. Rend 0 si le fichier est illisible : l'appelant doit
				/// alors se passer du cache, pas inventer une empreinte.
				[[nodiscard]] static nk_uint64 Fingerprint(const char *sourcePath,
														   const NkTexOvenSettings &settings) noexcept;

				/// @brief `Build/Cache/Assets/<16 hex>.nktex`
				[[nodiscard]] static NkString Path(nk_uint64 fingerprint) noexcept;

				/// @brief Dit si un fichier existe.
				/// @param path Chemin.
				/// @return Vrai si oui.
				[[nodiscard]] static bool Exists(const NkString &path) noexcept;

				/// @brief Ecrit l'actif cuit dans le cache (cree l'arborescence au besoin).
				/// Rend faux et le DIT si l'ecriture echoue : un cache muet qui
				/// n'ecrit jamais se confondrait avec un cache toujours froid.
				static bool Write(const NkString &path, const nk_uint8 *payload, nk_size size,
								  const NkString &sourcePath) noexcept;

				// ── Recuisson forcee ──────────────────────────────────────────
				/// @brief L'empreinte par contenu rend la recuisson AUTOMATIQUE : une
				/// source modifiee porte un autre nom. Ces deux gestes servent aux
				/// cas que l'empreinte ne couvre pas : un cache abime, un disque
				/// plein a moitie rempli, ou l'envie de repartir propre.
				///
				/// Rien n'est perdu : un actif cuit est un DERIVE. Le prochain
				/// chargement le refabrique.
				[[nodiscard]] static nk_uint32 Clear() noexcept; // rend le nombre d'actifs supprimes
				/// @brief Retire du cache la préparation d'une texture.
				/// @param sourcePath Fichier source.
				/// @param settings Réglages de préparation.
				/// @return Vrai si quelque chose est retiré.
				static bool Invalider(const char *sourcePath, const NkTexOvenSettings &settings) noexcept;

				// ── Compteurs, pour que la mesure soit possible ───────────────
				/// @brief Un cache sature et un cache qui rate ont le meme taux de service
				/// (porte du 2026-08-19) : sans ces trois compteurs, on ne saurait
				/// pas distinguer « tout en cache » de « cache jamais consulte ».
				[[nodiscard]] static nk_uint32 Hits() noexcept;	   // servis par le cache
				/// @brief Le nombre de textures préparées à la volée.
				/// @return La valeur.
				[[nodiscard]] static nk_uint32 Manques() noexcept; // cuits a la volee
				/// @brief Le nombre de textures qui ne se préparent pas.
				/// @return La valeur.
				[[nodiscard]] static nk_uint32 Refusal() noexcept; // non cuisinables
				/// @brief Remet les compteurs à zéro.
				static void ResetCounters() noexcept;

				// ── OU PART LE TEMPS, POSTE PAR POSTE ─────────────────────────
				/// @brief 🔴 Ces chronometres existent parce qu'un TOTAL NE DESIGNE PERSONNE.
				/// Mesure du 2026-09-05 sur `renderdemo --demo=20`, vrai GPU : le cache
				/// chaud rendait 1 684 ms contre 1 691 ms sans cache : le gain de
				/// decodage, pourtant reel et mesure sur banc CPU (x7 a x10), AVAIT
				/// DISPARU dans l'application. Sans separer lecture, decodage et
				/// televersement, on ne pouvait qu'en faire des hypotheses.
				[[nodiscard]] static float64 MsRead() noexcept;			 // E/S disque
				/// @brief Le temps de décodage en millisecondes.
				/// @return La valeur.
				[[nodiscard]] static float64 MsDecodage() noexcept;		 // codec PNG/JPEG
				/// @brief Le temps d'envoi à la carte en millisecondes.
				/// @return La valeur.
				[[nodiscard]] static float64 MsTeleversement() noexcept; // vers le GPU
				/// @brief Le nombre d'octets lus.
				/// @return La valeur.
				[[nodiscard]] static nk_uint64 BytesRead() noexcept;

				/// @brief Ajoute une lecture aux mesures.
				/// @param ms Durée.
				/// @param bytes Octets lus.
				static void AddReadMs(float64 ms, nk_uint64 bytes) noexcept;
				/// @brief Ajoute un décodage aux mesures.
				/// @param ms Durée.
				static void AddDecodeMs(float64 ms) noexcept;
				/// @brief Ajoute un envoi aux mesures.
				/// @param ms Durée.
				static void AddUploadMs(float64 ms) noexcept;

				/// @brief Incrementes par NkTextureLibrary.
				/// Un RESUME en une ligne, pret a imprimer :
				///   « 10 textures : 8 depuis le cache (65,2 Mo lus), 2 cuites, BC1 »
				/// 🔴 Il existe parce que Rodolf a lance la scene, a vu le meme temps, et
				/// n'avait RIEN a l'ecran pour savoir si le cache avait servi. Un cache
				/// silencieux ne se distingue pas d'un cache absent.
				[[nodiscard]] static NkString Resume() noexcept;

				/// @brief Ce que le four a decide pour la derniere texture cuite, en clair.
				[[nodiscard]] static NkString LastDecision() noexcept;
				/// @brief Note la dernière décision du cache.
				/// @param d Texte.
				static void RecordDecision(const NkString &d) noexcept;

				/// @brief Compte une préparation trouvée.
				static void CountHit() noexcept;
				/// @brief Compte une préparation absente.
				static void CountMissing() noexcept;
				/// @brief Compte un refus.
				static void CountRefusal() noexcept;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // NKENTSEU_RENDERER_CORE_NKTEXTURECACHE_H
