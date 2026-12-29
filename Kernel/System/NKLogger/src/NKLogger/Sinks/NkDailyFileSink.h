// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkDailyFileSink.h
// =============================================================================
// Description :
//   Sink pour l'écriture dans un fichier avec rotation automatique quotidienne.
//
// Caractéristiques :
//  - Héritage de NkFileSink : réutilisation de toute l'infrastructure fichier
//  - Rotation par date : basculement vers backup quand la date change
//  - Heure de rotation configurable : déclenchement à H:M spécifié (défaut: 00:00)
//  - Conservation configurable : suppression automatique des backups trop anciens
//  - Thread-safe : synchronisation via mutex hérité de NkFileSink
//  - Point d'extension CheckRotation() override pour logique personnalisée
//  - Export contrôlé via NKENTSEU_LOGGER_CLASS_EXPORT sur la classe
//  - Aucune macro d'export sur les méthodes (héritée de la classe)
//  - Namespace unique : nkentseu (pas de sous-namespace logger)
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Date     : 2024-2026
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkDailyFileSink.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Une destination fichier qui change de fichier chaque jour.
 * @ingroup LoggerComponents
 * @note Exemple compilé : Docs/exemples/System/NKLogger/fichier_quotidien.cpp (les fragments de
 * a_compiler/NkDailyFileSink.md)
 * @note Exemples non compilés : Docs/exemples/System/NKLogger/a_compiler/NkDailyFileSink.md (trace des fragments)
 */

#pragma once

#ifndef NKENTSEU_NKDAILYFILESINK_H
#define NKENTSEU_NKDAILYFILESINK_H

// -------------------------------------------------------------------------
// SECTION 1 : EN-TÊTES ET DÉPENDANCES
// -------------------------------------------------------------------------
// Inclusions standards pour la gestion du temps et des fichiers.
// Dépendances projet pour le sink fichier de base et les utilitaires.

#include <ctime>

#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkString.h"
#include "NKLogger/Sinks/NkFileSink.h"
#include "NKLogger/NkLogMessage.h"
#include "NKLogger/NkLogLevel.h"
#include "NKLogger/NkLoggerApi.h"

// -------------------------------------------------------------------------
// SECTION 2 : DÉCLARATION DU NAMESPACE PRINCIPAL
// -------------------------------------------------------------------------
// Tous les symboles du module logger sont dans le namespace nkentseu.
// Pas de sous-namespace pour simplifier l'usage et l'intégration.

namespace nkentseu {

	// ---------------------------------------------------------------------
	// CLASSE : NkDailyFileSink
	// DESCRIPTION : Sink fichier avec rotation automatique par date
	// ---------------------------------------------------------------------
	/**
	 * @class NkDailyFileSink
	 * @brief Sink pour écriture persistante avec rotation automatique quotidienne
	 * @ingroup LoggerSinks
	 *
	 * NkDailyFileSink étend NkFileSink avec une stratégie de rotation temporelle :
	 *  - Rotation déclenchée quand la date système change ET l'heure de rotation est atteinte
	 *  - Fichiers renommés avec suffixe date : app.log → app.log.20240115
	 *  - Conservation configurable : suppression automatique des backups > m_MaxDays
	 *  - Rotation thread-safe via mutex hérité de NkFileSink
	 *
	 * Architecture :
	 *  - Hérite de NkFileSink : réutilisation complète de l'infrastructure fichier
	 *  - Override de CheckRotation() : point d'extension pour logique de rotation
	 *  - Cache de date m_CurrentDate : évite les recalculs fréquents de localtime
	 *  - Timestamp m_LastCheck : limite la vérification à une fois par minute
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
	 * @note La rotation est vérifiée après chaque Log() mais exécutée max une fois/minute
	 * @note Le format de suffixe est fixe : .YYYYMMDD (ex: .20240115)
	 *
	 * @example Usage basique
	 * @code
	 * // Rotation quotidienne à minuit, conservation de 7 jours
	 * auto dailySink = nkentseu::memory::NkMakeShared<nkentseu::NkDailyFileSink>(
	 *     "logs/app.log",   // Chemin de base
	 *     0,                // Heure de rotation: 00:00 (minuit)
	 *     0,                // Minute de rotation
	 *     7                 // Conserver 7 jours de backups
	 * );
	 *
	 * dailySink->SetLevel(nkentseu::NkLogLevel::NK_LogLevel_Info);
	 * dailySink->SetPattern("[%Y-%m-%d %H:%M:%S] [%L] %v");
	 *
	 * logger.AddSink(dailySink);
	 * @endcode
	 *
	 * @example Rotation manuelle forcée
	 * @code
	 * // Forcer la rotation avant une opération de maintenance
	 * if (auto* dailySink = dynamic_cast<nkentseu::NkDailyFileSink*>(fileSink.get())) {
	 *     dailySink->Rotate();  // Rotation immédiate indépendamment de la date
	 * }
	 * @endcode
	 */
	class NKENTSEU_LOGGER_CLASS_EXPORT NkDailyFileSink : public NkFileSink {
			// -----------------------------------------------------------------
			// SECTION 3 : MEMBRES PUBLICS
			// -----------------------------------------------------------------
		public:
			// -----------------------------------------------------------------
			// CONSTRUCTEURS ET DESTRUCTEUR
			// -----------------------------------------------------------------
			/**
			 * @defgroup DailySinkCtors Constructeurs de NkDailyFileSink
			 * @brief Initialisation avec configuration de rotation quotidienne
			 */

			/**
			 * @brief Constructeur avec paramètres de rotation quotidienne
			 * @ingroup DailySinkCtors
			 *
			 * @param filename Chemin du fichier de log de base (ex: "logs/app.log")
			 * @param hour Heure de rotation (0-23), défaut 0 pour minuit
			 * @param minute Minute de rotation (0-59), défaut 0
			 * @param maxDays Nombre maximum de jours à conserver (0 = illimité), défaut 0
			 * @post Hérite de NkFileSink : fichier ouvert en mode append par défaut
			 * @post m_RotationHour, m_RotationMinute, m_MaxDays initialisés
			 * @post m_CurrentDate initialisé à la date système courante
			 * @post m_LastCheck initialisé pour permettre vérification immédiate
			 * @note Thread-safe : construction via mutex hérité de NkFileSink
			 *
			 * @par Schéma de rotation :
			 * @code
			 * État initial : app.log (courant, date=2024-01-15)
			 * Après rotation à 2024-01-16 00:00 :
			 *   - app.log.20240115 (backup de la veille)
			 *   - app.log (nouveau fichier courant)
			 * Après 7 jours avec maxDays=7 :
			 *   - app.log.20240108 et plus anciens sont supprimés automatiquement
			 * @endcode
			 *
			 * @example
			 * @code
			 * // Rotation à 23:59, conservation illimitée
			 * nkentseu::NkDailyFileSink sink(
			 *     "var/log/myapp/service.log",
			 *     23,   // Heure: 23h
			 *     59,   // Minute: 59
			 *     0     // maxDays=0: conservation illimitée
			 * );
			 * @endcode
			 */
			NkDailyFileSink(const NkString &filename, int hour = 0, int minute = 0, usize maxDays = 0);

			/**
			 * @brief Destructeur : cleanup via NkFileSink
			 * @ingroup DailySinkCtors
			 *
			 * @post Destructeur de NkFileSink appelé : fermeture garantie du fichier
			 * @note Aucune logique supplémentaire : rotation gérée uniquement dans Log()
			 */
			~NkDailyFileSink() override;

			// -----------------------------------------------------------------
			// IMPLÉMENTATION DE L'INTERFACE NKISINK
			// -----------------------------------------------------------------
			/**
			 * @defgroup DailySinkInterface Implémentation de NkISink/NkFileSink
			 * @brief Méthodes requises avec logique de rotation quotidienne ajoutée
			 */

			/**
			 * @brief Écrit un message et vérifie la rotation quotidienne si nécessaire
			 * @param message Message de log à écrire
			 * @ingroup DailySinkInterface
			 *
			 * @note Appel d'abord NkFileSink::Log() pour écriture normale
			 * @note Puis CheckRotation() appelé implicitement via override dans NkFileSink::Log()
			 * @note Thread-safe : synchronisation via mutex hérité
			 *
			 * @par Performance :
			 *  - Vérification de date limitée à une fois par minute via m_LastCheck
			 *  - localtime() appelé uniquement si minute écoulée depuis dernière vérification
			 *  - Overhead minimal en régime normal : comparaison d'entiers uniquement
			 *
			 * @example
			 * @code
			 * nkentseu::NkLogMessage msg(
			 *     nkentseu::NkLogLevel::NK_LogLevel_Info,
			 *     "Daily log entry"
			 * );
			 * dailySink.Log(msg);  // Écriture + vérification rotation automatique
			 * @endcode
			 */
			void Log(const NkLogMessage &message) override;

			// -----------------------------------------------------------------
			// CONFIGURATION DE LA ROTATION QUOTIDIENNE
			// -----------------------------------------------------------------
			/**
			 * @defgroup DailySinkConfig Configuration des Paramètres de Rotation
			 * @brief Méthodes pour ajuster la stratégie de rotation à runtime
			 */

			/**
			 * @fn SetRotationTime
			 * @brief Définit l'heure et la minute de déclenchement de la rotation
			 * @param hour Nouvelle heure de rotation (0-23)
			 * @param minute Nouvelle minute de rotation (0-59)
			 * @ingroup DailySinkConfig
			 *
			 * @note Thread-safe : synchronisé via m_Mutex hérité
			 * @note Modification effective immédiatement pour les prochains Log()
			 * @note Ne déclenche pas de rotation rétroactive si l'heure est déjà passée
			 *
			 * @example
			 * @code
			 * // Changer la rotation pour 6h du matin au lieu de minuit
			 * dailySink.SetRotationTime(6, 0);
			 *
			 * // Utile pour aligner la rotation avec les fenêtres de maintenance
			 * @endcode
			 */
			void SetRotationTime(int hour, int minute);

			/**
			 * @fn GetRotationHour
			 * @brief Obtient l'heure de rotation configurée
			 * @return Heure de rotation (0-23)
			 * @ingroup DailySinkConfig
			 *
			 * @note Thread-safe : lecture protégée via m_Mutex hérité
			 * @note Utile pour affichage de configuration ou validation de setup
			 *
			 * @example
			 * @code
			 * printf("Rotation scheduled at %02d:%02d daily\n",
			 *     dailySink.GetRotationHour(),
			 *     dailySink.GetRotationMinute());
			 * @endcode
			 */
			int GetRotationHour() const;

			/**
			 * @fn GetRotationMinute
			 * @brief Obtient la minute de rotation configurée
			 * @return Minute de rotation (0-59)
			 * @ingroup DailySinkConfig
			 *
			 * @note Thread-safe : lecture protégée via m_Mutex hérité
			 * @note Utile pour affichage de configuration ou validation de setup
			 *
			 * @example
			 * @code
			 * // Vérification que la rotation est bien configurée à minuit
			 * if (dailySink.GetRotationHour() == 0 && dailySink.GetRotationMinute() == 0) {
			 *     logger.Debug("Daily rotation configured at midnight");
			 * }
			 * @endcode
			 */
			int GetRotationMinute() const;

			/**
			 * @fn SetMaxDays
			 * @brief Définit le nombre maximum de jours de backups à conserver
			 * @param maxDays Nouveau nombre maximum (0 = conservation illimitée)
			 * @ingroup DailySinkConfig
			 *
			 * @note Thread-safe : synchronisé via m_Mutex hérité
			 * @note Modification effective à la prochaine rotation ou CleanOldFiles()
			 * @note Réduction de maxDays ne supprime pas immédiatement les fichiers excédentaires
			 *
			 * @example
			 * @code
			 * // Conserver plus d'historique en période d'audit
			 * #ifdef AUDIT_MODE
			 *     dailySink.SetMaxDays(30);  // 30 jours au lieu de 7
			 * #endif
			 * @endcode
			 */
			void SetMaxDays(usize maxDays);

			/**
			 * @fn GetMaxDays
			 * @brief Obtient le nombre maximum de jours configuré pour la conservation
			 * @return Nombre maximum de jours à conserver (0 = illimité)
			 * @ingroup DailySinkConfig
			 *
			 * @note Thread-safe : lecture protégée via m_Mutex hérité
			 * @note Utile pour affichage de configuration ou calcul d'espace disque requis
			 *
			 * @example
			 * @code
			 * // Estimation de l'espace disque maximum utilisé
			 * usize avgLogSizePerDay = EstimateDailyLogSize();  // Fonction métier
			 * usize maxSpace = dailySink.GetMaxDays() * avgLogSizePerDay;
			 * printf("Max disk usage: %zu bytes (%.2f GB)\n",
			 *     maxSpace, maxSpace / (1024.0 * 1024.0 * 1024.0));
			 * @endcode
			 */
			usize GetMaxDays() const;

			/**
			 * @fn Rotate
			 * @brief Force la rotation du fichier indépendamment de la date courante
			 * @return true si rotation effectuée avec succès, false en cas d'échec
			 * @ingroup DailySinkConfig
			 *
			 * @note Thread-safe : synchronisé via m_Mutex hérité
			 * @note Utile pour rotation manuelle avant maintenance ou backup externe
			 * @note Ne met pas à jour m_CurrentDate : la prochaine vérification utilisera la date système
			 *
			 * @example
			 * @code
			 * // Rotation avant un déploiement pour archiver les logs de la version précédente
			 * if (dailySink.Rotate()) {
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
			 * @defgroup DailySinkPrivate Méthodes Privées
			 * @brief Fonctions internes pour logique de rotation quotidienne
			 */

			/**
			 * @brief Vérifie si la rotation est nécessaire et l'effectue si oui
			 * @ingroup DailySinkPrivate
			 *
			 * @note Override de NkFileSink::CheckRotation() : point d'extension principal
			 * @note Comparaison : date système vs m_CurrentDate + heure de rotation
			 * @note Limitation : vérification exécutée max une fois par minute via m_LastCheck
			 * @note Appel PerformRotation() si condition de rotation remplie
			 * @note Thread-safe : appelé depuis Log() qui détient déjà le mutex
			 *
			 * @warning Ne pas appeler directement sans mutex acquis : comportement indéfini
			 */
			void CheckRotation() override;

			/**
			 * @brief Effectue la rotation complète des fichiers pour la date courante
			 * @ingroup DailySinkPrivate
			 *
			 * @note Algorithme :
			 *   1. CloseUnlocked() : fermer le fichier courant
			 *   2. Générer le nom de backup : {base}.YYYYMMDD
			 *   3. Renommer courant → backup via rename()
			 *   4. CleanOldFiles() : supprimer les backups > m_MaxDays si configuré
			 *   5. OpenUnlocked() : rouvrir un nouveau fichier courant vide
			 * @note Thread-safe : doit être appelé avec m_Mutex déjà acquis
			 * @note Gestion d'erreurs : rename() échecs ignorés silencieusement pour robustesse
			 *
			 * @warning Ne pas appeler directement sans mutex acquis : risque de corruption
			 */
			void PerformRotation();

			/**
			 * @brief Supprime les fichiers de backup plus anciens que m_MaxDays
			 * @ingroup DailySinkPrivate
			 *
			 * @note Parcours du répertoire contenant le fichier courant
			 * @note Filtrage par pattern : {baseName}.YYYYMMDD uniquement
			 * @note Extraction de date via NkExtractRotatedDate() pour validation
			 * @note Suppression via remove() des fichiers dont la date < (now - m_MaxDays)
			 * @note Thread-safe : doit être appelé avec m_Mutex déjà acquis
			 * @note Multiplateforme : implémentation Windows (FindFirstFile) et POSIX (opendir)
			 *
			 * @warning Ne pas appeler directement sans mutex acquis : risque de race condition
			 */
			void CleanOldFiles();

			/**
			 * @brief Génère le chemin de fichier de backup pour une date donnée
			 * @param date Structure tm contenant la date cible
			 * @return Chaîne NkString contenant le chemin complet (ex: "app.log.20240115")
			 * @ingroup DailySinkPrivate
			 *
			 * @note Format de suffixe fixe : .%04d%02d%02d → .YYYYMMDD
			 * @note Thread-safe : lecture de m_Filename via GetFilenameUnlocked() (mutex déjà acquis)
			 * @note Utilise snprintf pour formatage sûr de la date
			 *
			 * @example
			 * @code
			 * // Pour filename = "logs/app.log" et date = 2024-01-15 :
			 * GetFilenameForDate(date) → "logs/app.log.20240115"
			 * @endcode
			 */
			NkString GetFilenameForDate(const tm &date) const;

			/**
			 * @brief Extrait la date d'un nom de fichier de backup
			 * @param filename Nom de fichier à parser (ex: "app.log.20240115")
			 * @return Structure tm avec la date extraite, ou tm invalide si échec
			 * @ingroup DailySinkPrivate
			 *
			 * @note Format attendu : {baseName}.YYYYMMDD (8 chiffres après le point)
			 * @note Validation : année >= 1900, mois 1-12, jour 1-31 via mktime()
			 * @note Retourne tm avec tm_year = -1 en cas d'échec de parsing
			 * @note Thread-safe : aucune mutation d'état partagé
			 *
			 * @example
			 * @code
			 * // Parsing réussi :
			 * ExtractDateFromFilename("app.log.20240115") → tm{tm_year=124, tm_mon=0, tm_mday=15, ...}
			 *
			 * // Parsing échoué (format invalide) :
			 * ExtractDateFromFilename("app.log.invalid") → tm{tm_year=-1, ...}
			 * @endcode
			 */
			tm ExtractDateFromFilename(const NkString &filename) const;

			/**
			 * @brief Vérifie si une date est plus ancienne que le seuil de conservation
			 * @param date Structure tm contenant la date à évaluer
			 * @return true si date < (now - m_MaxDays), false sinon
			 * @ingroup DailySinkPrivate
			 *
			 * @note Comparaison via mktime() pour conversion en time_t portable
			 * @note Gestion de m_MaxDays = 0 : retourne toujours false (conservation illimitée)
			 * @note Gestion de date invalide (tm_year < 0) : retourne false par sécurité
			 * @note Thread-safe : aucune mutation d'état partagé
			 *
			 * @example
			 * @code
			 * // Avec m_MaxDays = 7 et date système = 2024-01-15 :
			 * IsDateTooOld(2024-01-10) → false (encore dans la fenêtre)
			 * IsDateTooOld(2024-01-07) → true (à supprimer)
			 * @endcode
			 */
			bool IsDateTooOld(const tm &date) const;

			// -----------------------------------------------------------------
			// VARIABLES MEMBRES PRIVÉES (ÉTAT DE ROTATION QUOTIDIENNE)
			// -----------------------------------------------------------------
			/**
			 * @defgroup DailySinkMembers Membres de Données
			 * @brief État interne pour gestion de la rotation quotidienne (non exposé publiquement)
			 */

			/**
			 * @brief Heure de rotation configurée (0-23)
			 * @ingroup DailySinkMembers
			 * @note Déclenche la rotation quand l'heure système atteint cette valeur
			 * @note Modifiable via SetRotationTime(), lecture via GetRotationHour()
			 */
			int m_RotationHour;

			/**
			 * @brief Minute de rotation configurée (0-59)
			 * @ingroup DailySinkMembers
			 * @note Déclenche la rotation quand la minute système atteint cette valeur
			 * @note Modifiable via SetRotationTime(), lecture via GetRotationMinute()
			 */
			int m_RotationMinute;

			/**
			 * @brief Nombre maximum de jours de backups à conserver
			 * @ingroup DailySinkMembers
			 * @note 0 = conservation illimitée (aucun cleanup automatique)
			 * @note Modifiable via SetMaxDays(), lecture via GetMaxDays()
			 */
			usize m_MaxDays;

			/**
			 * @brief Date du fichier courant (année/mois/jour uniquement)
			 * @ingroup DailySinkMembers
			 * @note Utilisé pour comparaison avec la date système dans CheckRotation()
			 * @note Mis à jour après chaque rotation réussie
			 */
			tm m_CurrentDate;

			/**
			 * @brief Timestamp de la dernière vérification de rotation (nanosecondes)
			 * @ingroup DailySinkMembers
			 * @note Limitation : vérification exécutée max une fois par minute
			 * @note Mis à jour à chaque appel de CheckRotation()
			 */
			uint64 m_LastCheck;

	}; // class NkDailyFileSink

} // namespace nkentseu

#endif // NKENTSEU_NKDAILYFILESINK_H

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================