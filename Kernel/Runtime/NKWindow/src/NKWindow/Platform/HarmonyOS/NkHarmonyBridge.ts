/**
 * NkHarmonyBridge.ts
 * ─────────────────────────────────────────────────────────────────────────────
 * Bridge ArkTS → C++ pour NKWindow/HarmonyOS.
 *
 * Ce fichier est à placer dans entry/src/main/ets/ de ton projet HarmonyOS
 * et à importer depuis ton EntryAbility.ts.
 *
 * Il gère :
 *   1. Orientation de l'écran (changements système → C++)
 *   2. Safe Area (insets notch/navbar → C++)
 *   3. Clavier virtuel (show/hide/hauteur → C++ + API pour ouvrir depuis C++)
 *   4. Fenêtrage PC 2in1 (minimize/maximize/restore ↔ C++)
 *   5. Cycle de vie fenêtre (focus, foreground/background)
 *
 * Usage dans EntryAbility.ts :
 *
 *   import { NkHarmonyBridge } from './NkHarmonyBridge';
 *
 *   onWindowStageCreate(windowStage: window.WindowStage): void {
 *     NkHarmonyBridge.init(windowStage, this.context);
 *   }
 *
 *   onWindowStageDestroy(): void {
 *     NkHarmonyBridge.destroy();
 *   }
 *
 * API pour le clavier virtuel depuis C++ (via NAPI) :
 *   NkHarmonyBridge.showVirtualKeyboard(hint?: InputType)
 *   NkHarmonyBridge.hideVirtualKeyboard()
 */

import window from '@ohos.window';
import display from '@ohos.display';
import deviceInfo from '@ohos.deviceInfo';
import inputMethod from '@ohos.inputMethod';
import { common } from '@kit.AbilityKit';
import { NkHarmonyPhoto } from './NkHarmonyPhoto';

// Module natif C++ : fourni par l'appelant a init(), jamais importe ici.
// Le nom de la bibliotheque depend de l'application (librenderdemo.so,
// libmou.so...) ; seul l'EntryAbility, genere par Jenga, le connait. Les
// appels ci-dessous sont tous optionnels (`?.`) : une application qui
// n'exporte pas telle fonction native ne plante pas, elle ne recoit rien.
let nkNative: Record<string, Function> = {};

// ─── Types ───────────────────────────────────────────────────────────────────

interface SafeAreaInsets {
    top: number;
    right: number;
    bottom: number;
    left: number;
}

// ─── Bridge principal ─────────────────────────────────────────────────────────

export class NkHarmonyBridge {
    private static mainWindow: window.Window | null = null;
    private static windowStage: window.WindowStage | null = null;
    private static inputController: inputMethod.InputMethodController | null = null;
    private static isPC: boolean = false;
    private static contexte: common.UIAbilityContext | null = null;

    // ── Init ────────────────────────────────────────────────────────────────────

    static async init(
        stage: window.WindowStage,
        context: common.UIAbilityContext,
        nativeModule?: Record<string, Function>
    ): Promise<void> {
        NkHarmonyBridge.windowStage = stage;
        if (nativeModule) {
            nkNative = nativeModule;
        }
        // Tous les appels natifs de ce fichier sont OPTIONNELS (`?.`) : si le
        // module n'expose pas la fonction attendue, rien ne se passe et aucune
        // erreur n'est levee. Cette ligne est donc le seul moyen de voir que le
        // pont parle dans le vide.
        console.info('[NkBridge] module natif : ' +
            (nativeModule ? JSON.stringify(Object.keys(nativeModule)) : 'ABSENT'));

        // (15/12/2026, unkeny-photo-2) le selecteur de photos et la permission de la camera, avant toute attente.
        NkHarmonyBridge.contexte = context;
        NkHarmonyPhoto.installer(context, nkNative);

        try {
            NkHarmonyBridge.mainWindow = await stage.getMainWindow();
        } catch (e) {
            console.error('[NkBridge] getMainWindow failed:', e);
            return;
        }

        // Detecter PC 2in1. deviceInfo.deviceType est une CHAINE
        // ('phone', 'tablet', '2in1', 'tv', 'wearable'...) ; l'ancien code
        // lisait un champ numerique sur Display qui n'existe pas.
        try {
            const type = deviceInfo.deviceType;
            NkHarmonyBridge.isPC = (type === '2in1' || type === 'pc');
        } catch (_) {}

        // (11/12/2026, harmonyos-1) LE PLEIN ÉCRAN sur téléphone et tablette. Le natif (NkHarmonyWindow.cpp,
        // mData.mFullscreen = isPC ? config.fullscreen : true) tient ces appareils pour plein écran, mais rien ne le
        // demandait au système : le jeu s'affichait entre la barre d'état (lignes 0-125) et la barre de gestes
        // (2629-2719) de l'émulateur 1260 x 2720 (UKBlob, 04/12). Comme Android (NkAndroidWindow.cpp,
        // IMMERSIVE_STICKY) : la fenêtre occupe tout l'écran, la barre d'état et l'indicateur de navigation se cachent ;
        // la zone sûre (découpe) part toujours au natif par _readAndSendInitialSafeArea et avoidAreaChange.
        if (!NkHarmonyBridge.isPC) {
            await NkHarmonyBridge._pleinEcranMobile();
        }

        NkHarmonyBridge._registerWindowCallbacks();
        NkHarmonyBridge._registerOrientationCallback();
        NkHarmonyBridge._setupInputMethod();
        NkHarmonyBridge._readAndSendInitialSafeArea();

        console.info('[NkBridge] initialized isPC=' + NkHarmonyBridge.isPC);
    }

    static destroy(): void {
        NkHarmonyBridge.mainWindow = null;
        NkHarmonyBridge.windowStage = null;
        NkHarmonyBridge.inputController = null;
    }

    // ── Callbacks fenêtre ────────────────────────────────────────────────────────

    private static _registerWindowCallbacks(): void {
        const win = NkHarmonyBridge.mainWindow;
        if (!win) return;

        // Focus. Le SDK n'a pas de 'windowFocusChange' : c'est 'windowEvent'
        // qui porte l'activation, via WINDOW_ACTIVE / WINDOW_INACTIVE.
        win.on('windowEvent', (evt: window.WindowEventType) => {
            if (evt === window.WindowEventType.WINDOW_ACTIVE) {
                nkNative.onWindowFocusChanged?.(true);
            } else if (evt === window.WindowEventType.WINDOW_INACTIVE) {
                nkNative.onWindowFocusChanged?.(false);
            } else if (evt === window.WindowEventType.WINDOW_HIDDEN || evt === window.WindowEventType.WINDOW_SHOWN) {
                // L'application n'est plus a l'ecran : elle rend la camera (NKCamera, NkPhotoCamera).
                nkNative.nkPhotoArrierePlan?.(evt === window.WindowEventType.WINDOW_HIDDEN);
                if (evt === window.WindowEventType.WINDOW_SHOWN && NkHarmonyBridge.contexte) {
                    NkHarmonyPhoto.relire(NkHarmonyBridge.contexte, nkNative);
                }
            }
        });

        // Redimensionnement (PC 2in1)
        win.on('windowSizeChange', (size: window.Size) => {
            // Transmis via NkHarmonyOnSurfaceChanged depuis OH_NativeXComponent
            // Ce callback est pour la safe area qui peut changer au resize
            NkHarmonyBridge._readAndSendInitialSafeArea();
        });

        // Cycle de vie PC : minimize / maximize / restore
        if (NkHarmonyBridge.isPC) {
            win.on('windowStatusChange', (status: window.WindowStatusType) => {
                switch (status) {
                case window.WindowStatusType.MINIMIZE:
                    nkNative.onWindowMinimized?.();
                    break;
                case window.WindowStatusType.MAXIMIZE:
                    nkNative.onWindowMaximized?.();
                    break;
                case window.WindowStatusType.FULL_SCREEN:
                    nkNative.onWindowMaximized?.();
                    break;
                case window.WindowStatusType.FLOATING:
                    nkNative.onWindowRestored?.();
                    break;
                default:
                    break;
                }
            });
        }

        // Safe Area — keyboardHeight change (clavier virtuel)
        win.on('keyboardHeightChange', (height: number) => {
            const visible = (height > 0);
            nkNative.onVirtualKeyboardChanged?.(visible, Math.round(height));
        });

        // Avoid Area (safe area pour notch / gestes / navigation bar)
        win.on('avoidAreaChange', (info: window.AvoidAreaOptions) => {
            NkHarmonyBridge._sendSafeArea(win);
        });
    }

    // ── Orientation ──────────────────────────────────────────────────────────────

    private static _registerOrientationCallback(): void {
        try {
            const d = display.getDefaultDisplaySync();
            // Rotation initiale
            nkNative.onOrientationChanged?.(d.rotation * 90);
            nkNative.nkPhotoRotation?.(d.rotation);

            display.on('change', (displayId: number) => {
                try {
                const upd = display.getDefaultDisplaySync();
                nkNative.onOrientationChanged?.(upd.rotation * 90);
                nkNative.nkPhotoRotation?.(upd.rotation);
                } catch (_) {}
            });
        } catch (e) {
            console.warn('[NkBridge] orientation callback failed:', e);
        }
    }

    // ── Safe Area ─────────────────────────────────────────────────────────────────

    private static _readAndSendInitialSafeArea(): void {
        const win = NkHarmonyBridge.mainWindow;
        if (win) NkHarmonyBridge._sendSafeArea(win);
    }

    private static _sendSafeArea(win: window.Window): void {
        try {
            // La zone à éviter n'est PAS un seul rectangle : le système la
            // publie par catégorie. Ne lire que TYPE_SYSTEM laissait passer
            // l'encoche — vérifié sur émulateur en paysage, où le système
            // annonçait 72 px de découpe À GAUCHE (TYPE_CUTOUT) pendant que
            // TYPE_SYSTEM était entièrement à zéro. Une interface plein écran
            // dessinait donc sous l'encoche.
            //
            // On retient le maximum de chaque côté sur les catégories qui
            // masquent réellement du contenu :
            //   TYPE_SYSTEM               barre d'état, barre de navigation
            //   TYPE_CUTOUT               encoche / poinçon de la caméra
            //   TYPE_NAVIGATION_INDICATOR barre de gestes
            // Le clavier a son propre canal (onVirtualKeyboardChanged) : le
            // mêler ici ferait sauter la mise en page à chaque saisie.
            const types: window.AvoidAreaType[] = [
                window.AvoidAreaType.TYPE_SYSTEM,
                window.AvoidAreaType.TYPE_CUTOUT,
                window.AvoidAreaType.TYPE_NAVIGATION_INDICATOR
            ];

            let top = 0;
            let right = 0;
            let bottom = 0;
            let left = 0;

            for (const t of types) {
                try {
                    const a = win.getWindowAvoidArea(t);
                    // Les rectangles sont en PIXELS, pas en vp : les multiplier
                    // par la densité triplait les marges sur un écran x3.
                    top = Math.max(top, a.topRect.height);
                    bottom = Math.max(bottom, a.bottomRect.height);
                    left = Math.max(left, a.leftRect.width);
                    right = Math.max(right, a.rightRect.width);
                } catch (_) {
                    // Une catégorie non gérée par l'appareil n'est pas une erreur.
                }
            }

            nkNative.onSafeAreaChanged?.(top, right, bottom, left);
        } catch (e) {
            console.warn('[NkBridge] safe area read failed:', e);
        }
    }

    private static _getDensity(): number {
        try {
            return display.getDefaultDisplaySync().densityPixels;
        } catch (_) { 
            return 1.0; 
        }
    }

    // ── Clavier virtuel ───────────────────────────────────────────────────────────
    //
    // Sur HarmonyOS, le clavier virtuel est géré par le système de méthode
    // d'entrée (InputMethod). Il faut un composant TextInput dans l'UI ArkTS
    // pour avoir le focus et déclencher l'ouverture.
    //
    // Deux approches :
    //   A) Composant TextInput caché (overlay invisible) — le plus fiable
    //   B) inputMethodController.attach() — demande de focus programmatique
    //
    // On utilise l'approche B ici, compatible avec les apps full C++.
    // Pour la saisie de texte, les caractères arrivent via OnKeyEvent (C++).

    private static _setupInputMethod(): void {
        try {
            NkHarmonyBridge.inputController = inputMethod.getController();
        } catch (e) {
            console.warn('[NkBridge] InputMethod controller unavailable:', e);
        }
    }

    /**
     * Ouvre le clavier virtuel.
     *
     * À appeler depuis ArkTS quand le jeu veut saisir du texte.
     * Depuis C++, utiliser le bridge NAPI exposé par NkHarmonyBridge.
     *
     * @param inputType  Type d'entrée (texte, numérique, email, mot de passe...)
     *   0 = text (défaut)
     *   2 = number
     *   4 = email
     *   8 = password
     */
    static async showVirtualKeyboard(inputType: number = 0): Promise<void> {
        const ctrl = NkHarmonyBridge.inputController;
        if (!ctrl) return;
        try {
            // attach() demande le focus et ouvre le clavier
            await ctrl.attach(true, {
                inputAttribute: {
                textInputType: inputType,
                enterKeyType: 2,  // 2 = DONE
                }
            });
        } catch (e) {
            console.warn('[NkBridge] showVirtualKeyboard failed:', e);
        }
    }

    /**
     * Ferme le clavier virtuel.
     */
    static async hideVirtualKeyboard(): Promise<void> {
        const ctrl = NkHarmonyBridge.inputController;
        if (!ctrl) return;
        try {
            await ctrl.detach();
        } catch (e) {
            console.warn('[NkBridge] hideVirtualKeyboard failed:', e);
        }
    }

    // ── Fenêtrage PC (2in1) ──────────────────────────────────────────────────────
    // Ces méthodes sont appelées par C++ via les callbacks NkWindow
    // (Minimize/Maximize/Restore → windowStage API)

    static async minimizeWindow(): Promise<void> {
        if (!NkHarmonyBridge.isPC || !NkHarmonyBridge.mainWindow) return;
        try {
            await NkHarmonyBridge.mainWindow.minimize();
        } catch (e) {
            console.warn('[NkBridge] minimize failed:', e);
        }
    }

    static async maximizeWindow(): Promise<void> {
        if (!NkHarmonyBridge.isPC || !NkHarmonyBridge.mainWindow) return;
        try {
            await NkHarmonyBridge.mainWindow.maximize(window.MaximizePresentation.ENTER_IMMERSIVE);
        } catch (e) {
            console.warn('[NkBridge] maximize failed:', e);
        }
    }

    static async restoreWindow(): Promise<void> {
        if (!NkHarmonyBridge.isPC || !NkHarmonyBridge.mainWindow) return;
        try {
            await NkHarmonyBridge.mainWindow.recover();
        } catch (e) {
            console.warn('[NkBridge] restore failed:', e);
        }
    }

    // ── UI système ────────────────────────────────────────────────────────────────

    /** (11/12/2026, harmonyos-1) Plein écran d'un téléphone ou d'une tablette, appelé par init(). API 11+ :
     *  setSpecificSystemBarEnabled cache aussi l'indicateur de navigation, que setWindowSystemBarEnable([]) laisse. */
    private static async _pleinEcranMobile(): Promise<void> {
        const win = NkHarmonyBridge.mainWindow;
        if (!win) return;
        try {
            await win.setWindowLayoutFullScreen(true);
            await win.setSpecificSystemBarEnabled('status', false);
            await win.setSpecificSystemBarEnabled('navigationIndicator', false);
            console.info('[NkBridge] plein ecran : fenetre sur tout l ecran, barres cachees');
        } catch (e) {
            console.warn('[NkBridge] plein ecran refuse : ' + JSON.stringify(e));
        }
    }

    static async setFullscreen(fullscreen: boolean): Promise<void> {
        const win = NkHarmonyBridge.mainWindow;
        if (!win) return;
        try {
            await win.setWindowLayoutFullScreen(fullscreen);
            if (fullscreen) {
                await win.setWindowSystemBarEnable([]);          // masquer toutes les barres
            } else {
                await win.setWindowSystemBarEnable(['status', 'navigation']);
            }
        } catch (e) {
            console.warn('[NkBridge] setFullscreen failed:', e);
        }
    }

    static async setSystemUIVisible(visible: boolean): Promise<void> {
        const win = NkHarmonyBridge.mainWindow;
        if (!win) return;
        try {
            if (visible) {
                await win.setWindowSystemBarEnable(['status', 'navigation']);
            } else {
                await win.setWindowSystemBarEnable([]);
            }
        } catch (e) {
            console.warn('[NkBridge] setSystemUIVisible failed:', e);
        }
    }
}

// ─── Exports NAPI (appelés depuis C++ via le module natif) ───────────────────
//
// Pour appeler ces fonctions depuis C++, utiliser napi_call_function
// ou passer par un objet JS exposé via le module NAPI.
//
// Exemple côté C++ (dans NkHarmonyOS.h) :
//   // Demander l'ouverture du clavier virtuel
//   void NkShowVirtualKeyboard(int inputType = 0);
//   void NkHideVirtualKeyboard();
//
// Exemple côté ArkTS (EntryAbility.ts) :
//   nkNative.showVirtualKeyboard = (type: number) => NkHarmonyBridge.showVirtualKeyboard(type);
//   nkNative.hideVirtualKeyboard = () => NkHarmonyBridge.hideVirtualKeyboard();