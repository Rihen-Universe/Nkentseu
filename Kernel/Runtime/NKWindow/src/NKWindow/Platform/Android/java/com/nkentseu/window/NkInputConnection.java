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
    // (14/12/2026, nkora-clavier-2) CES TOUCHES N'ARRIVAIENT PAS. Mesure sur l'émulateur (ETAT_nkora-clavier.md) : clavier
    // affiché, les touches que l'IME renvoie passent par la file native mais n'atteignent jamais le jeu (aucune ligne de
    // la sonde) ; l'effacement d'un éditeur vide et l'Entrée de « OK » étaient perdus. Elles vont maintenant au moteur
    // DIRECTEMENT (comme le texte), UNE fois, sans super.sendKeyEvent (donc jamais deux fois) :
    //  - Effacer, éditeur NON vide : l'éditeur efface (le miroir remonte l'effacement) ; éditeur vide : la touche au jeu,
    //    qui efface dans SON champ (le texte d'avant la saisie, « Amadou237 ») ;
    //  - Entrée, Tab, flèches, Suppr : la touche au jeu (performEditorAction de « OK » passe par ici) ;
    //  - une touche qui porte un caractère : validée dans l'éditeur, comme commitText (ACTION_MULTIPLE et getCharacters
    //    sont dépréciés depuis l'API 29 : non lus, pour zéro avertissement de javac).
    // Avant : « return super.sendKeyEvent(event); » (et, avant nkora-12, nkKeyEvent PUIS super : deux fois).
    @Override
    public boolean sendKeyEvent(KeyEvent event) {
        final int code = event.getKeyCode();
        final int action = event.getAction();
        final Editable contenu = getEditable();
        if (code == KeyEvent.KEYCODE_DEL && contenu != null && contenu.length() > 0) {
            if (action == KeyEvent.ACTION_DOWN) {
                deleteSurroundingTextInCodePoints(1, 0);
            }
            return true;
        }
        switch (code) {
            case KeyEvent.KEYCODE_DEL:
            case KeyEvent.KEYCODE_FORWARD_DEL:
            case KeyEvent.KEYCODE_ENTER:
            case KeyEvent.KEYCODE_NUMPAD_ENTER:
            case KeyEvent.KEYCODE_TAB:
            case KeyEvent.KEYCODE_DPAD_LEFT:
            case KeyEvent.KEYCODE_DPAD_RIGHT:
            case KeyEvent.KEYCODE_DPAD_UP:
            case KeyEvent.KEYCODE_DPAD_DOWN:
                NkNativeActivity.nkKeyEvent(code, action, event.getMetaState());
                return true;
            default:
                break;
        }
        final int car = event.getUnicodeChar();
        if (car > 0 && (car & android.view.KeyCharacterMap.COMBINING_ACCENT) == 0) {
            if (action == KeyEvent.ACTION_DOWN) {
                commitText(new String(Character.toChars(car)), 1);
            }
            return true;
        }
        return super.sendKeyEvent(event);
    }
}
