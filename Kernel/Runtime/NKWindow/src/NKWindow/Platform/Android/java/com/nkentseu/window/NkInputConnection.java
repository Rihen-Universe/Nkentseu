// =============================================================================
// NkInputConnection.java
// Pont IME -> natif. BaseInputConnection gère l'édition côté Android ; on
// intercepte commitText / composition / suppression / touches pour les remonter
// au moteur via les méthodes natives de NkNativeActivity (-> NkTextInputEvent).
//
// (06/12/2026, nkora-12) LE MIROIR. L'IME (Gboard) ne se contente pas de
// « valider » du texte : il COMPOSE (setComposingText "R", "Ro", "Rod"...), puis
// finit la composition sans commitText (finishComposingText), corrige
// (setComposingRegion + setComposingText), efface (deleteSurroundingText). Ne
// remonter que commitText perdait tout mot fini par Entrée. Désormais, après
// chaque modification, le contenu de l'éditeur est comparé à ce que le moteur a
// déjà reçu (le miroir) : ce qui a disparu part en effacements, ce qui est neuf
// part en texte. Le champ du jeu reste égal à l'éditeur de l'IME, quoi qu'il fasse.
// L'éditeur est COMPLET (fullEditor = true, voir NkTextInputView) : en mode
// « factice », BaseInputConnection renvoyait AUSSI chaque caractère validé en
// touches vers la file native, qui le tapait une seconde fois.
// =============================================================================
package com.nkentseu.window;

import android.text.Editable;
import android.view.KeyEvent;
import android.view.View;
import android.view.inputmethod.BaseInputConnection;

public class NkInputConnection extends BaseInputConnection {

    /** Ce que le moteur a déjà reçu de cet éditeur. */
    private String mMiroir = "";

    public NkInputConnection(View targetView, boolean fullEditor) {
        super(targetView, fullEditor);
    }

    /** Compare l'éditeur au miroir et remonte la différence (effacements, puis texte neuf). */
    private void remonter() {
        final Editable contenu = getEditable();
        if (contenu == null) {
            return;
        }
        final String texte = contenu.toString();
        final int borne = Math.min(texte.length(), mMiroir.length());
        int commun = 0;
        while (commun < borne) {
            final int a = mMiroir.codePointAt(commun);
            if (a != texte.codePointAt(commun)) {
                break;
            }
            commun += Character.charCount(a);
        }
        for (int i = commun; i < mMiroir.length(); ) {
            NkNativeActivity.nkKeyEvent(KeyEvent.KEYCODE_DEL, KeyEvent.ACTION_DOWN, 0);
            NkNativeActivity.nkKeyEvent(KeyEvent.KEYCODE_DEL, KeyEvent.ACTION_UP, 0);
            i += Character.charCount(mMiroir.codePointAt(i));
        }
        if (commun < texte.length()) {
            NkNativeActivity.nkCommitText(texte.substring(commun));
        }
        mMiroir = texte;
    }

    // Texte finalisé (latin, chiffres, mais AUSSI CJK/emoji/dictée après composition).
    // (nkora-12) Avant : NkNativeActivity.nkCommitText(text) puis super.commitText(...). Le texte composé puis fini
    // sans commitText n'arrivait jamais ; le miroir couvre les deux.
    @Override
    public boolean commitText(CharSequence text, int newCursorPosition) {
        final boolean r = super.commitText(text, newCursorPosition);
        remonter();
        return r;
    }

    @Override
    public boolean setComposingText(CharSequence text, int newCursorPosition) {
        final boolean r = super.setComposingText(text, newCursorPosition);
        remonter();
        return r;
    }

    @Override
    public boolean finishComposingText() {
        final boolean r = super.finishComposingText();
        remonter();
        return r;
    }

    // Suppression demandée par l'IME (ex. autocorrection).
    // (nkora-12) Avant : beforeLength effacements émis À CÔTÉ de super.deleteSurroundingText, sans regarder ce qui
    // était vraiment effacé (un éditeur vide en émettait quand même). Le miroir émet ce qui a disparu, ni plus ni moins.
    @Override
    public boolean deleteSurroundingText(int beforeLength, int afterLength) {
        final boolean r = super.deleteSurroundingText(beforeLength, afterLength);
        remonter();
        return r;
    }

    @Override
    public boolean deleteSurroundingTextInCodePoints(int beforeLength, int afterLength) {
        final boolean r = super.deleteSurroundingTextInCodePoints(beforeLength, afterLength);
        remonter();
        return r;
    }

    // Touches « dures » que l'IME renvoie directement (Backspace d'un éditeur vide, Entrée de l'action « OK »).
    // (nkora-12) super.sendKeyEvent les livre à la fenêtre, donc à la file native, qui les traite comme toute touche.
    // Avant : NkNativeActivity.nkKeyEvent(...) PUIS super.sendKeyEvent(event) : chaque touche arrivait deux fois (une
    // Entrée passait au champ suivant ET validait).
    @Override
    public boolean sendKeyEvent(KeyEvent event) {
        return super.sendKeyEvent(event);
    }
}
