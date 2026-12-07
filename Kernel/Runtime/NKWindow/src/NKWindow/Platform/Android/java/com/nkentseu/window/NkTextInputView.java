// =============================================================================
// NkTextInputView.java
// Vue invisible (1x1) mais focusable, cible de l'IME. Déclare qu'elle est un
// éditeur de texte (onCheckIsTextEditor) et fournit un InputConnection.
// =============================================================================
package com.nkentseu.window;

import android.content.Context;
import android.text.InputType;
import android.view.KeyEvent;
import android.view.View;
import android.view.inputmethod.EditorInfo;
import android.view.inputmethod.InputConnection;

public class NkTextInputView extends View {

    private int mInputType = InputType.TYPE_CLASS_TEXT;

    public NkTextInputView(Context context) {
        super(context);
        setFocusable(true);
        setFocusableInTouchMode(true);
    }

    /** Type de clavier (valeur android.text.InputType), fixé par NkNativeActivity. */
    public void setNkInputType(int inputType) {
        mInputType = inputType;
    }

    @Override
    public boolean onCheckIsTextEditor() {
        return true;
    }

    @Override
    public InputConnection onCreateInputConnection(EditorInfo outAttrs) {
        outAttrs.inputType = mInputType;
        // IME_FLAG_NO_EXTRACT_UI : pas de champ plein écran en paysage (on gère
        // l'affichage nous-mêmes). IME_ACTION_DONE : touche « OK » par défaut.
        outAttrs.imeOptions = EditorInfo.IME_ACTION_DONE
                            | EditorInfo.IME_FLAG_NO_EXTRACT_UI
                            | EditorInfo.IME_FLAG_NO_FULLSCREEN;
        // (06/12/2026, nkora-12) un éditeur COMPLET (true) : en mode factice (false), BaseInputConnection renvoyait
        // chaque caractère validé en touches vers la file native, qui le tapait une seconde fois. Voir NkInputConnection.
        return new NkInputConnection(this, true);
    }

    // Touches "dures" reçues directement par la vue focalisée (clavier physique,
    // Chromebook, émulateur, adb input) — la saisie IME "molle" passe, elle, par
    // NkInputConnection.
    // (06/12/2026, nkora-12) Une NativeActivity PREND la file d'entrée : chaque touche passe par la file native
    // (NkAndroidEventSystem) AVANT les vues, qui la traite et la réclame. N'arrivent ici que les touches que le natif
    // N'A PAS réclamées : celles du système (volume, casque, appareil photo). Les prendre ici (rendre true) les volait au
    // système : le volume cessait de régler le son dès que cette vue avait le focus. Les touches déjà traitées par la
    // file native étaient en plus remontées une seconde fois. Avant :
    //     NkNativeActivity.nkKeyEvent(keyCode, event.getAction(), event.getMetaState());
    //     final int uc = event.getUnicodeChar(event.getMetaState());
    //     if (uc > 0) NkNativeActivity.nkCommitText(new String(Character.toChars(uc)));
    //     return true;   (et onKeyUp : nkKeyEvent puis return true)
    @Override
    public boolean onKeyDown(int keyCode, KeyEvent event) {
        return super.onKeyDown(keyCode, event);
    }

    @Override
    public boolean onKeyUp(int keyCode, KeyEvent event) {
        return super.onKeyUp(keyCode, event);
    }
}
