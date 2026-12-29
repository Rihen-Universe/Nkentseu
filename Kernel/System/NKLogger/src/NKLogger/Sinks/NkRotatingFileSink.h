// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkRotatingFileSink.h
// =============================================================================
// Description :
//   Sink pour l'écriture dans un fichier avec rotation automatique basée sur la taille.
//
// Caractéristiques :
//  - Héritage de NkFileSink : réutilisation de toute l'infrastructure fichier
//  - Rotation automatique : basculement vers backup quand taille max atteinte
//  - Gestion de l'historique : conservation d'un nombre configurable de fichiers
//  - Thread-safe : synchronisation via mutex hérité de NkFileSink
//  - Point d'extension CheckRotation() override pour logique personnalisée
//  - Export contrôlé via NKENTSEU_LOGGER_CLASS_EXPORT sur la classe
//  - Aucune macro d'export sur les méthodes (héritée de la classe)
//  - Namespace unique : nkentseu (pas de sous-namespace logger)
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Date     : 2024-2026
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkRotatingFileSink.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Une destination fichier qui passe au fichier suivant quand le courant atteint une taille donnée.
 * @ingroup LoggerComponents
 * @note Exemple compilé : Docs/exemples/System/NKLogger/fichiers.cpp
 * @note Exemple compilé : Docs/exemples/System/NKLogger/fichier_tournant.cpp (les fragments de
 * a_compiler/NkRotatingFileSink.md)
 * @note Exemples non compilés : Docs/exemples/System/NKLogger/a_compiler/NkRotatingFileSink.md (trace des fragments)
 */

#pragma once

#ifndef NKENTSEU_NKROTATINGFILESINK_H
#define NKENTSEU_NKROTATINGFILESINK_H

// -------------------------------------------------------------------------
// SECTION 1 : EN-TÊTES ET DÉPENDANCES
// -------------------------------------------------------------------------
// Inclusions standards pour la gestion de fichiers et la synchronisation.
// Dépendances projet pour le sink fichier de base et les utilitaires.

#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkString.h"
#include "NKLogger/Sinks/NkFileSink.h"
#include "NKLogger/NkLogMessage.h"
#include "NKLogger/NkLoggerApi.h"

// -------------------------------------------------------------------------
// SECTION 2 : DÉCLARATION DU NAMESPACE PRINCIPAL
// -------------------------------------------------------------------------
// Tous les symboles du module logger sont dans le namespace nkentseu.
// Pas de sous-namespace pour simplifier l'usage et l'intégration.

namespace nkentseu {

	// ---------------------------------------------------------------------
	// CLASSE : NkRotatingFileSink
	// DESCRIPTION : Sink fichier avec rotation automatique par taille
	// ---------------------------------------------------------------------
	/**
	 * @class NkRotatingFileSink
	 * @brief Sink pour écriture persistante avec rotation automatique basée sur la taille
	 * @ingroup LoggerSinks
	 *
	 * NkRotatingFileSink étend NkFileSink avec une stratégie de rotation :
	 *  - Rotation déclenchée quand la taille du fichier atteint m_MaxSize
	 *  - Fichiers renommés : app.log → app.log.0 → app.log.1 → ... → app.log.N
	 *  - Conservation de m_MaxFiles fichiers historiques (le plus ancien est supprimé)
	 *  - Rotation thread-safe via mutex hérité de NkFileSink
	 *
	 * Architecture :
	 *  - Hérite de NkFileSink : réutilisation complète de l'infrastructure fichier
	 *  - Override de CheckRotation() : point d'extension pour logique de rotation
	 *  - Cache de taille m_CurrentSize : évite les appels stat() fréquents
	 *
	 * Thread-safety :
	 *  - Toutes les méthodes publiques sont thread-safe via m_Mutex (hérité)
	 *  - La rotation est atomic : Close() → rename() → Open() protégés par mutex
	 *  - Safe pour usage depuis multiples threads simultanément
	 *
	 * Gestion des erreurs :
	 *  - Échec rename() : ignoré silencieusement, rotation partielle possible
	 *  - Échec Open() après rotation : fichier courant perdu, logging suspendu
	 *  - Pour robustesse : vérifier IsOpen() après Rotate() si critique
	 *
	 * @note La rotation est déclenchée après chaque Log() si m_CurrentSize >= m_MaxSize
	 * @note m_CurrentSize est mis à jour via GetFileSize() : peut être légèrement obsolète
	 *
	 * @example Usage basique
	 * @code
	 * // Rotation à 50 MB, conservation de 5 fichiers historiques
	 * auto rotatingSink = nkentseu::memory::NkMakeShared<nkentseu::NkRotatingFileSink>(
	 *     "logs/app.log",      // Chemin de base
	 *     50 * 1024 * 1024,    // 50 MB max par fichier
	 *     5                    // Conserver app.log.0 à app.log.4
	 * );
	 *
	 * rotatingSink->SetLevel(nkentseu::NkLogLevel::NK_LogLevel_Info);
	 * rotatingSink->SetPattern("[%Y-%m-%d %H:%M:%S] [%L] %v");
	 *
	 * logger.AddSink(rotatingSink);
	 * @endcode
	 *
	 * @example Rotation manuelle forcée
	 * @code
	 * // Forcer la rotation avant une opération de maintenance
	 * if (auto* rotSink = dynamic_cast<nkentseu::NkRotatingFileSink*>(fileSink.get())) {
	 *     rotSink->Rotate();  // Rotation immédiate indépendamment de la taille
	 * }
	 * @endcode
	 */
	class NKENTSEU_LOGGER_CLASS_EXPORT NkRotatingFileSink : public NkFileSink {
			// -----------------------------------------------------------------
			// SECTION 3 : MEMBRES PUBLICS
			// -----------------------------------------------------------------
		public:
			// -----------------------------------------------------------------
			// CONSTRUCTEURS ET DESTRUCTEUR
			// -----------------------------------------------------------------
			/**
			 * @defgroup RotatingSinkCtors Constructeurs de NkRotatingFileSink
			 * @brief Initialisation avec configuration de rotation
			 */

			/**
			 * @brief Constructeur avec paramètres de rotation
			 * @ingroup RotatingSinkCtors
			 *
			 * @param filename Chemin du fichier de log de base (ex: "logs/app.log")
			 * @param maxSize Taille maximum en octets avant déclenchement de rotation
			 * @param maxFiles Nombre maximum de fichiers historiques à conserver (0 = désactivé)
			 * @post Hérite de NkFileSink : fichier ouvert en mode append par défaut
			 * @post m_MaxSize, m_MaxFiles initialisés, m_CurrentSize = 0
			 * @note Thread-safe : construction via mutex hérité de NkFileSink
			 *
			 * @par Schéma de rotation :
			 * @code
			 * État initial : app.log (courant)
			 * Après 1ère rotation : app.log.0 (ancien), app.log (nouveau)
			 * Après 2ème rotation : app.log.1, app.log.0, app.log (nouveau)
			 * ...
			 * Après Nème rotation (N >= maxFiles) : suppression de app.log.(maxFiles-1)
			 * @endcode
			 *
			 * @example
			 * @code
			 * // Rotation à 100 MB, 10 fichiers historiques
			 * nkentseu::NkRotatingFileSink sink(
			 *     "var/log/myapp/service.log",
			 *     100 * 1024 * 1024,  // 100 MB
			 *     10                   // Conserver .0 à .9
			 * );
			 * @endcode
			 */
			NkRotatingFileSink(const NkString &filename, usize maxSize, usize maxFiles);

			/**
			 * @brief Destructeur : cleanup via NkFileSink
			 * @ingroup RotatingSinkCtors
			 *
			 * @post Destructeur de NkFileSink appelé : fermeture garantie du fichier
			 * @note Aucune logique supplémentaire : rotation gérée uniquement dans Log()
			 */
			~NkRotatingFileSink() override;

			// -----------------------------------------------------------------
			// IMPLÉMENTATION DE L'INTERFACE NKISINK
			// -----------------------------------------------------------------
			/**
			 * @defgroup RotatingSinkInterface Implémentation de NkISink/NkFileSink
			 * @brief Méthodes requises avec logique de rotation ajoutée
			 */

			/**
			 * @brief Écrit un message et vérifie la rotation si nécessaire
			 * @param message Message de log à écrire
			 * @ingroup RotatingSinkInterface
			 *
			 * @note Appel d'abord NkFileSink::Log() pour écriture normale
			 * @note Puis mise à jour de m_CurrentSize via GetFileSize()
			 * @note CheckRotation() appelé implicitement via override dans NkFileSink::Log()
			 * @note Thread-safe : synchronisation via mutex hérité
			 *
			 * @par Performance :
			 *  - GetFileSize() utilise stat() : appel système potentiellement coûteux
			 *  - Pour haute fréquence : envisager estimation incrémentale de la taille
			 *  - Cache m_CurrentSize réduit mais n'élimine pas totalement les stat()
			 *
			 * @example
			 * @code
			 * nkentseu::NkLogMessage msg(
			 *     nkentseu::NkLogLevel::NK_LogLevel_Info,
			 *     "High volume log entry"
			 * );
			 * rotatingSink.Log(msg);  // Écriture + vérification rotation automatique
			 * @endcode
			 */
			void Log(const NkLogMessage &message) override;

			// -----------------------------------------------------------------
			// CONFIGURATION DE LA ROTATION
			// -----------------------------------------------------------------
			/**
			 * @defgroup RotatingSinkConfig Configuration des Paramètres de Rotation
			 * @brief Méthodes pour ajuster la stratégie de rotation à runtime
			 */

			/**
			 * @fn SetMaxSize
			 * @brief Définit la taille maximum déclenchant la rotation
			 * @param maxSize Nouvelle limite en octets
			 * @ingroup RotatingSinkConfig
			 *
			 * @note Thread-safe : synchronisé via m_Mutex hérité
			 * @note Modification effective immédiatement pour les prochains Log()
			 * @note Ne déclenche pas de rotation rétroactive si taille actuelle > nouveau max
			 *
			 * @example
			 * @code
			 * // Réduire la limite en mode debug pour tester la rotation fréquemment
			 * #ifdef NKENTSEU_DEBUG
			 *     rotatingSink.SetMaxSize(1 * 1024 * 1024);  // 1 MB pour tests
			 * #endif
			 * @endcode
			 */
			void SetMaxSize(usize maxSize);

			/**
			 * @fn GetMaxSize
			 * @brief Obtient la taille maximum configurée pour la rotation
			 * @return Limite en octets
			 * @ingroup RotatingSinkConfig
			 *
			 * @note Thread-safe : lecture protégée via m_Mutex hérité
			 * @note Utile pour affichage de configuration ou validation de setup
			 *
			 * @example
			 * @code
			 * printf("Rotation threshold: %zu bytes (%.2f MB)\n",
			 *     rotatingSink.GetMaxSize(),
			 *     rotatingSink.GetMaxSize() / (1024.0 * 1024.0));
			 * @endcode
			 */
			usize GetMaxSize() const;

			/**
			 * @fn SetMaxFiles
			 * @brief Définit le nombre maximum de fichiers historiques à conserver
			 * @param maxFiles Nouveau nombre maximum (0 = désactiver la conservation)
			 * @ingroup RotatingSinkConfig
			 *
			 * @note Thread-safe : synchronisé via m_Mutex hérité
			 * @note Modification effective à la prochaine rotation
			 * @note Réduction de maxFiles ne supprime pas immédiatement les fichiers excédentaires
			 *
			 * @example
			 * @code
			 * // Conserver plus d'historique en production
			 * #ifndef NKENTSEU_DEBUG
			 *     rotatingSink.SetMaxFiles(20);  // 20 fichiers au lieu de 5
			 * #endif
			 * @endcode
			 */
			void SetMaxFiles(usize maxFiles);

			/**
			 * @fn GetMaxFiles
			 * @brief Obtient le nombre maximum de fichiers historiques configuré
			 * @return Nombre maximum de fichiers à conserver
			 * @ingroup RotatingSinkConfig
			 *
			 * @note Thread-safe : lecture protégée via m_Mutex hérité
			 * @note Utile pour affichage de configuration ou calcul d'espace disque requis
			 *
			 * @example
			 * @code
			 * // Estimation de l'espace disque maximum utilisé
			 * usize maxSpace = rotatingSink.GetMaxFiles() * rotatingSink.GetMaxSize();
			 * printf("Max disk usage: %zu bytes (%.2f GB)\n",
			 *     maxSpace, maxSpace / (1024.0 * 1024.0 * 1024.0));
			 * @endcode
			 */
			usize GetMaxFiles() const;

			/**
			 * @fn Rotate
			 * @brief Force la rotation du fichier indépendamment de la taille courante
			 * @return true si rotation effectuée avec succès, false en cas d'échec
			 * @ingroup RotatingSinkConfig
			 *
			 * @note Thread-safe : synchronisé via m_Mutex hérité
			 * @note Utile pour rotation manuelle avant maintenance ou backup
			 * @note Réinitialise m_CurrentSize à 0 après rotation réussie
			 *
			 * @example
			 * @code
			 * // Rotation avant un déploiement pour archiver les logs de la version précédente
			 * if (rotatingSink.Rotate()) {
			 *     logger.Info("Logs rotated before deployment");
			 * } else {
			 *     logger.Error("Failed to rotate logs before deployment");
			 * }
			 * @endcode
			 */
			bool Rotate();

			// -----------------------------------------------------------------
			// SECTION 4 : MEMBRES PRIVÉS (IMPLÉMENTATION INTERNE)
			// -----------------------------------------------------------------
		private:
			// -----------------------------------------------------------------
			// MÉTHODES PRIVÉES D'IMPLÉMENTATION
			// -----------------------------------------------------------------
			/**
			 * @defgroup RotatingSinkPrivate Méthodes Privées
			 * @brief Fonctions internes pour logique de rotation
			 */

			/**
			 * @brief Vérifie si la rotation est nécessaire et l'effectue si oui
			 * @ingroup RotatingSinkPrivate
			 *
			 * @note Override de NkFileSink::CheckRotation() : point d'extension principal
			 * @note Comparaison : m_CurrentSize >= m_MaxSize pour déclenchement
			 * @note Appel PerformRotation() si condition remplie
			 * @note Thread-safe : appelé depuis Log() qui détient déjà le mutex
			 *
			 * @warning Ne pas appeler directement sans mutex acquis : comportement indéfini
			 */
			void CheckRotation() override;

			/**
			 * @brief Effectue la rotation complète des fichiers
			 * @ingroup RotatingSinkPrivate
			 *
			 * @note Algorithme :
			 *   1. Close() : fermer le fichier courant
			 *   2. Décaler les backups : .N-1 → .N, ..., .0 → .1
			 *   3. Renommer courant → .0
			 *   4. Supprimer .maxFiles si existe (dépassement de limite)
			 *   5. Open() : rouvrir un nouveau fichier courant vide
			 *   6. Réinitialiser m_CurrentSize à 0
			 * @note Thread-safe : doit être appelé avec m_Mutex déjà acquis
			 * @note Gestion d'erreurs : rename() échecs ignorés silencieusement pour robustesse
			 *
			 * @warning Ne pas appeler directement sans mutex acquis : risque de corruption
			 */
			void PerformRotation();

			/**
			 * @brief Génère le chemin de fichier pour un index de rotation donné
			 * @param index Index du backup (0 = plus récent, maxFiles-1 = plus ancien)
			 * @return Chaîne NkString contenant le chemin complet (ex: "app.log.2")
			 * @ingroup RotatingSinkPrivate
			 *
			 * @note Format : {base_filename}.{index}
			 * @note Thread-safe : lecture de m_Filename protégée par mutex appelant
			 * @note Utilise snprintf pour formatage sûr de l'index
			 *
			 * @example
			 * @code
			 * // Pour filename = "logs/app.log" :
			 * GetFilenameForIndex(0) → "logs/app.log.0"
			 * GetFilenameForIndex(3) → "logs/app.log.3"
			 * @endcode
			 */
			NkString GetFilenameForIndex(usize index) const;

			// -----------------------------------------------------------------
			// VARIABLES MEMBRES PRIVÉES (ÉTAT DE ROTATION)
			// -----------------------------------------------------------------
			/**
			 * @defgroup RotatingSinkMembers Membres de Données
			 * @brief État interne pour gestion de la rotation (non exposé publiquement)
			 */

			/**
			 * @brief Taille maximum en octets déclenchant la rotation
			 * @ingroup RotatingSinkMembers
			 * @note Modifiable via SetMaxSize(), lecture via GetMaxSize()
			 */
			usize m_MaxSize;

			/**
			 * @brief Nombre maximum de fichiers historiques à conserver
			 * @ingroup RotatingSinkMembers
			 * @note 0 = désactiver la conservation (rotation sans backup)
			 * @note Modifiable via SetMaxFiles(), lecture via GetMaxFiles()
			 */
			usize m_MaxFiles;

			/**
			 * @brief Estimation de la taille courante du fichier en octets
			 * @ingroup RotatingSinkMembers
			 * @note Mis à jour après chaque Log() via GetFileSize()
			 * @note Peut être légèrement obsolète : utilisé pour décision de rotation uniquement
			 */
			usize m_CurrentSize;

	}; // class NkRotatingFileSink

} // namespace nkentseu

#endif // NKENTSEU_NKROTATINGFILESINK_H

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================