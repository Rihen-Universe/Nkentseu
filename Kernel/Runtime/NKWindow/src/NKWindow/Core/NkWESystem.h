// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once

// =============================================================================
// NkWESystem.h
// Point d'entrée global du framework NkWindow.
//   NkInitialise(data);  <- initialise plateforme + event system
//   NkClose();           <- libère tout proprement
//
// NkWESystem est le propriétaire unique de NkEventSystem.
// NkEventSystem n'est plus un singleton — il vit dans NkWESystem.
// NkWESystem gère le registre des fenêtres (assignation des IDs + lookup).
// NkEventSystem ne gère PAS la liste des fenêtres.
// =============================================================================

/**
 * @file NkWESystem.h
 * @brief Point d'entrée global de NKWindow : cycle de vie, propriétaire unique du système d'événements, des manettes, des actions et axes, et registre des fenêtres.
 * @ingroup NKWindow
 * @note NkInitialise(data) initialise la plateforme et le système d'événements ; NkClose() libère tout. NkEventSystem n'est plus un singleton : il vit dans NkWESystem, qui seul tient la liste des fenêtres.
 */

#include "NkTypes.h"
#include "NKEvent/NkWindowId.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkGamepadSystem.h"
#include "NKEvent/NkEventDispatcher.h" // NkActionManager, NkAxisManager, NkInputCode
#include "NkSurface.h"

namespace nkentseu {

    class NkWindow;

    // ---------------------------------------------------------------------------
    // NkAppData
    // ---------------------------------------------------------------------------

    /**
     * @struct NkAppData
     * @brief Réglages de démarrage de l'application : nom, version, journaux et minuterie fine.
     * @note enablePreciseTiming (vrai par défaut) demande une minuterie de 1 ms au démarrage et la rend à l'arrêt : sans elle, tout Sleep de 1 à 12 ms dure environ 15,5 ms et une boucle cadencée au sommeil tourne à 40 images par seconde au lieu de 60. Elle est refusable, car une minuterie fine coûte de l'énergie sur portable et mobile ; voir NkChrono::BeginPreciseTiming.
     * @ingroup NKWindow
     */
    struct NkAppData {
            bool enableRendererDebug = false;
            bool enableEventLogging = false;
            NkString appName = "NkApp";
            NkString appVersion = "1.0.0";
            bool enableMultiWindow = true;
            // Minuterie FINE (1 ms) demandée au démarrage, rendue à l'arrêt.
            //
            // ACTIVE PAR DÉFAUT, et c'est le sens de la décision : sans elle,
            // tout `Sleep` de 1 à 12 ms dure ~15,5 ms, et une boucle cadencée au
            // sommeil tourne à 40 img/s là où elle en vise 60 — mesuré le
            // 2026-08-15. Jusque-là l'appel n'existait qu'à UN endroit du moteur
            // (`NkRendererImpl`) : toute application qui n'initialise pas le
            // renderer héritait du défaut SANS QUE RIEN NE LE LUI DISE.
            //
            // REFUSABLE, et ce n'est pas une précaution de style : une minuterie
            // fine paie des réveils, donc de l'énergie — sur portable et sur
            // mobile ce n'est pas neutre, et toutes les applications n'ont pas
            // besoin d'un sommeil précis. **Une décision par défaut qu'on ne
            // peut pas refuser est une décision irréversible déguisée.**
            //
            // Mesures et portée de version : `NkChrono::BeginPreciseTiming`.
            bool enablePreciseTiming = true;
            void *userData = nullptr;
    };

    // ---------------------------------------------------------------------------
    // NkWESystem — cycle de vie global + registre des fenêtres
    // ---------------------------------------------------------------------------

    /**
     * @class NkWESystem
     * @brief Cycle de vie global de NKWindow et registre des fenêtres ; propriétaire unique de NkEventSystem, de NkGamepadSystem et du jeu partagé d'actions et d'axes nommés.
     * @note Actions et axes sont alimentés par le système d'événements : une touche pressée déclenche les actions associées sans une ligne de l'application. Le jeu est unique et partagé ; pour reconfigurer les commandes par scène, on le vide puis on le recharge depuis le fichier de la scène.
     * @ingroup NKWindow
     */
    class NkWESystem {
        public:
            NkWESystem() = default;
            ~NkWESystem() = default;

            NkWESystem(const NkWESystem &) = delete;
            NkWESystem &operator=(const NkWESystem &) = delete;

            /**
             * @fn Instance
             * @brief Donne l'instance unique.
             * @return Le système global.
             */
            static NkWESystem &Instance();

            // --- Cycle de vie ---
            // Point 6 : OleInitialize est appelé ici une seule fois pour tout
            // le processus, avant toute création de fenêtre ou de DropTarget.
            /**
             * @fn Initialise
             * @brief Initialise la plateforme et le système d'événements.
             * @param data Réglages de démarrage.
             * @return true si l'initialisation a réussi.
             * @note Sous Windows, OleInitialize est appelé ici une seule fois pour tout le processus, avant toute création de fenêtre ou de DropTarget.
             */
            bool Initialise(const NkAppData &data = {});
            /**
             * @fn Close
             * @brief Libère tout proprement.
             */
            void Close();

            /**
             * @fn IsInitialised
             * @brief Dit si le système est initialisé.
             * @return true après Initialise et avant Close.
             */
            bool IsInitialised() const {
                return mInitialised;
            }

            /**
             * @fn GetAppData
             * @brief Donne les réglages de démarrage reçus.
             * @return Les réglages d'Initialise.
             */
            const NkAppData &GetAppData() const {
                return mAppData;
            }

            // --- Accès à NkEventSystem ---
            // NkEventSystem n'est plus un singleton autoproclamé.
            // Tout le code interne et externe passe par ici.
            /**
             * @fn GetEventSystem
             * @brief Donne le système d'événements possédé ici.
             * @return Le système d'événements.
             */
            NkEventSystem &GetEventSystem() {
                return mEventSystem;
            }

            /**
             * @fn GetEventSystem
             * @brief Donne le système d'événements possédé ici, en lecture seule.
             * @return Le système d'événements.
             */
            const NkEventSystem &GetEventSystem() const {
                return mEventSystem;
            }

            // Raccourci statique identique à l'ancien NkEvents()
            /**
             * @fn Events
             * @brief Raccourci statique vers le système d'événements, identique à l'ancien NkEvents().
             * @return Le système d'événements.
             */
            static NkEventSystem &Events() {
                return Instance().GetEventSystem();
            }

            // --- Accès à NkGamepadSystem (CORRECTION 1 — plus de singleton séparé) ---
            /**
             * @fn GetGamepadSystem
             * @brief Donne le système de manettes possédé ici (plus de singleton séparé).
             * @return Le système de manettes.
             */
            NkGamepadSystem &GetGamepadSystem() {
                return mGamepadSystem;
            }

            /**
             * @fn GetGamepadSystem
             * @brief Donne le système de manettes possédé ici, en lecture seule.
             * @return Le système de manettes.
             */
            const NkGamepadSystem &GetGamepadSystem() const {
                return mGamepadSystem;
            }

            /**
             * @fn Gamepads
             * @brief Raccourci statique vers le système de manettes.
             * @return Le système de manettes.
             */
            static NkGamepadSystem &Gamepads() {
                return Instance().GetGamepadSystem();
            }

            // --- Actions et axes nommes ------------------------------------
            //
            // Ils etaient jusqu'ici des objets isoles : personne dans le depot
            // n'en creait, personne ne les alimentait, et rien ne le disait.
            // Une application devait ecrire elle-meme TriggerAction depuis sa
            // boucle, ce qui est exactement le travail que le systeme fait deja
            // pour NkEvents, NkGamepads et NkInput.
            //
            // Ils sont donc possedes ici, et alimentes par le systeme
            // d'evenements : une touche pressee declenche les actions qui lui
            // sont associees, sans une ligne de l'application.
            //
            // UN SEUL JEU PARTAGE, et c'est voulu. Deux joueurs sur la meme
            // machine ne partagent pas leurs donnees de toute facon, et en
            // reseau chacun est sur son poste. Ce que l'on gagne, c'est de
            // pouvoir reconfigurer les commandes par scene ou par niveau en un
            // endroit : on vide, on recharge depuis le fichier de la scene.
            /**
             * @fn GetActionManager
             * @brief Donne les actions nommées de l'application, alimentées par le système d'événements.
             * @return Le gestionnaire d'actions.
             */
            NkActionManager &GetActionManager() {
                return mEventSystem.GetActionManager();
            }

            /**
             * @fn GetAxisManager
             * @brief Donne les axes nommés de l'application.
             * @return Le gestionnaire d'axes.
             */
            NkAxisManager &GetAxisManager() {
                return mEventSystem.GetAxisManager();
            }

            /**
             * @fn Actions
             * @brief Raccourci statique vers les actions nommées.
             * @return Le gestionnaire d'actions.
             */
            static NkActionManager &Actions() {
                return Instance().GetActionManager();
            }

            /**
             * @fn Axes
             * @brief Raccourci statique vers les axes nommés.
             * @return Le gestionnaire d'axes.
             */
            static NkAxisManager &Axes() {
                return Instance().GetAxisManager();
            }

            // --- Registre des fenêtres ---
            /**
             * @fn RegisterWindow
             * @brief Inscrit une fenêtre au registre et lui attribue un identifiant.
             * @param win Fenêtre à inscrire.
             * @return L'identifiant attribué.
             */
            NkWindowId RegisterWindow(NkWindow *win);
            /**
             * @fn UnregisterWindow
             * @brief Retire une fenêtre du registre.
             * @param id Identifiant de la fenêtre.
             */
            void UnregisterWindow(NkWindowId id);
            /**
             * @fn GetWindow
             * @brief Retrouve une fenêtre par son identifiant.
             * @param id Identifiant de la fenêtre.
             * @return La fenêtre, ou nullptr si elle n'est pas inscrite.
             */
            NkWindow *GetWindow(NkWindowId id) const;

            /**
             * @fn GetWindowCount
             * @brief Compte les fenêtres inscrites.
             * @return Le nombre de fenêtres.
             */
            uint32 GetWindowCount() const {
                return static_cast<uint32>(mWindows.Size());
            }

            // ⚠️ `GetWindowAt` PARCOURT pour trouver son indice : il est en O(n).
            //    Une boucle `for (i = 0; i < GetWindowCount(); ++i)
            //    GetWindowAt(i)` est donc en O(n²). Sur trois fenetres personne
            //    ne le voit ; l'ecrire quand meme evite qu'on s'appuie dessus.
            //    Pour parcourir, prefere `ForEachWindow`, qui est en O(n).
            /**
             * @fn GetWindowAt
             * @brief Donne la fenêtre à un rang du registre.
             * @param index Rang dans le registre.
             * @return La fenêtre, ou nullptr si le rang n'existe pas.
             * @note Elle parcourt le registre pour trouver son rang : O(n). Une boucle sur GetWindowAt est donc en O(n²) ; pour parcourir, préférer ForEachWindow, qui est en O(n).
             */
            NkWindow *GetWindowAt(uint32 index) const;

            // ── PARCOURIR LES FENETRES OUVERTES — O(n) (26/09) ───────────────
            //
            // Demande par Rodolf le 26/09 : « l'utilisateur doit pouvoir acceder
            // a la liste des fenetres ouvertes ». Acceder a UNE fenetre par son
            // identifiant existait deja (`GetWindow`) ; les PARCOURIR toutes ne
            // se faisait qu'en O(n²) via `GetWindowAt`.
            //
            // @param visiteur  appele avec (NkWindowId, NkWindow *) pour chaque
            //                  fenetre vivante, dans l'ordre du registre.
            //
            // ⚠️ NE FERME AUCUNE FENETRE PENDANT LE PARCOURS. Fermer modifie le
            //    registre qu'on est en train de lire. Collecte les identifiants
            //    d'abord, agis ensuite — c'est la meme prudence que pour un
            //    conteneur qu'on modifie en l'iterant.
            /**
             * @fn ForEachWindow
             * @brief Parcourt les fenêtres ouvertes en O(n), dans l'ordre du registre.
             * @param visitor Appelé avec (NkWindowId, NkWindow *) pour chaque fenêtre vivante.
             * @note Ne fermer aucune fenêtre pendant le parcours, car fermer modifie le registre qu'on lit : collecter les identifiants d'abord, agir ensuite.
             */
            template <typename Visitor> void ForEachWindow(Visitor &&visitor) const {
                mWindows.ForEach([&](NkWindowId id, NkWindow *win) {
                    if (win != nullptr)
                        visitor(id, win);
                });
            }

        private:
            bool mInitialised = false;
            NkAppData mAppData;

            // NkEventSystem possédé par NkWESystem — plus de Meyer's singleton séparé
            NkEventSystem mEventSystem;

            // NkGamepadSystem possédé par NkWESystem (CORRECTION 1 — plus de singleton)
            NkGamepadSystem mGamepadSystem;


            // Registre des fenêtres
            NkUnorderedMap<NkWindowId, NkWindow *> mWindows;
            NkWindowId mNextWindowId = 1;

#if defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP) && !defined(NKENTSEU_PLATFORM_XBOX)
            // Point 6 : flag indiquant si OleInitialize a été appelé par NkWESystem
            bool mOleInitialised = false;
#endif
    };

    // ---------------------------------------------------------------------------
    // Fonctions globales de commodité
    // ---------------------------------------------------------------------------

    /**
     * @fn NkInitialise
     * @brief Initialise NKWindow : raccourci vers NkWESystem::Instance().Initialise.
     * @param data Réglages de démarrage.
     * @return true si l'initialisation a réussi.
     */
    inline bool NkInitialise(const NkAppData &data = {}) {
        return NkWESystem::Instance().Initialise(data);
    }

    /**
     * @fn NkClose
     * @brief Libère NKWindow : raccourci vers NkWESystem::Instance().Close.
     */
    inline void NkClose() {
        NkWESystem::Instance().Close();
    }

    // Conservé pour compatibilité — délègue à NkWESystem::Events()
    /**
     * @fn NkEvents
     * @brief Donne le système d'événements ; conservé pour compatibilité, délègue à NkWESystem::Events().
     * @return Le système d'événements.
     */
    inline NkEventSystem &NkEvents() {
        return NkWESystem::Events();
    }

    // CORRECTION 1 : NkGamepads() délègue à NkWESystem::Gamepads() (plus de singleton)
    /**
     * @fn NkGamepads
     * @brief Donne le système de manettes ; délègue à NkWESystem::Gamepads().
     * @return Le système de manettes.
     */
    inline NkGamepadSystem &NkGamepads() {
        return NkWESystem::Gamepads();
    }

    /**
     * @fn NkActions
     * @brief Donne les actions nommées de l'application, alimentées par le système.
     * @return Le gestionnaire d'actions.
     */
    inline NkActionManager &NkActions() {
        return NkWESystem::Actions();
    }

    /**
     * @fn NkAxes
     * @brief Donne les axes nommés de l'application.
     * @return Le gestionnaire d'axes.
     * @note Rafraîchis automatiquement une fois par tour, dans PollEvent(s).
     */
    inline NkAxisManager &NkAxes() {
        return NkWESystem::Axes();
    }

} // namespace nkentseu
