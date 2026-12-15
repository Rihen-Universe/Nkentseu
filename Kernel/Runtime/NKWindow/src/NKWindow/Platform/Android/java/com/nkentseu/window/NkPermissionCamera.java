// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkPermissionCamera.java
// La permission CAMERA, demandée au moment de s'en servir, et l'état exact de la réponse : le jeu montre un message
// différent pour « pas encore demandée », « refusée » et « refusée pour de bon ».
//
// Android ne dit jamais « refusée pour de bon ». On le déduit : après un premier refus, il propose une explication
// (shouldShowRequestPermissionRationale vrai) ; s'il ne la propose plus alors qu'un refus a déjà eu lieu, c'est que la
// question ne se repose plus. Une boîte simplement écartée du doigt ne compte pas comme un refus définitif.
// Voir NKCamera/Backend/NkAndroidCameraBackend.h (C++).
// =============================================================================
package com.nkentseu.window;

import android.Manifest;
import android.app.Activity;
import android.content.SharedPreferences;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.util.Log;

final class NkPermissionCamera {

    static final int CODE = 0x4E43;

    /** Les valeurs de NkCameraPermission (C++), dans le même ordre. */
    static final int ACCORDEE = 0;
    static final int JAMAIS_DEMANDEE = 1;
    static final int EN_ATTENTE = 2;
    static final int REFUSEE = 3;
    static final int REFUSEE_POUR_DE_BON = 4;

    private static final String ETIQUETTE = "NkPermissionCamera";
    private static volatile boolean enAttente;

    private NkPermissionCamera() {}

    private static SharedPreferences memoire(Activity a) {
        return a.getSharedPreferences("nk_permission_camera", 0);
    }

    static int etat(Activity a) {
        if (a.checkSelfPermission(Manifest.permission.CAMERA) == PackageManager.PERMISSION_GRANTED) {
            enAttente = false;
            return ACCORDEE;
        }
        if (enAttente)
            return EN_ATTENTE;
        SharedPreferences m = memoire(a);
        if (!m.getBoolean("demandee", false))
            return JAMAIS_DEMANDEE;
        if (a.shouldShowRequestPermissionRationale(Manifest.permission.CAMERA))
            return REFUSEE;
        return m.getBoolean("refusee", false) ? REFUSEE_POUR_DE_BON : REFUSEE;
    }

    /** @return false si l'application ne déclare pas la permission : la question ne s'afficherait jamais. */
    static boolean demander(final Activity a) {
        if (!declaree(a)) {
            Log.e(ETIQUETTE, "android.permission.CAMERA absente du manifeste");
            return false;
        }
        enAttente = true;
        a.runOnUiThread(new Runnable() {
            @Override public void run() {
                memoire(a).edit().putBoolean("demandee", true).apply();
                a.requestPermissions(new String[] {Manifest.permission.CAMERA}, CODE);
            }
        });
        return true;
    }

    /** @return true si cette réponse est la nôtre. */
    static boolean resultat(Activity a, int code) {
        if (code != CODE)
            return false;
        if (a.checkSelfPermission(Manifest.permission.CAMERA) == PackageManager.PERMISSION_GRANTED)
            memoire(a).edit().putBoolean("refusee", false).apply();
        else if (a.shouldShowRequestPermissionRationale(Manifest.permission.CAMERA))
            memoire(a).edit().putBoolean("refusee", true).apply();
        enAttente = false;
        Log.i(ETIQUETTE, "reponse : etat " + etat(a));
        return true;
    }

    private static boolean declaree(Activity a) {
        try {
            PackageInfo info = a.getPackageManager().getPackageInfo(a.getPackageName(), PackageManager.GET_PERMISSIONS);
            if (info.requestedPermissions != null) {
                for (String p : info.requestedPermissions) {
                    if (Manifest.permission.CAMERA.equals(p))
                        return true;
                }
            }
        } catch (PackageManager.NameNotFoundException e) {
            Log.e(ETIQUETTE, e.toString());
        }
        return false;
    }
}
