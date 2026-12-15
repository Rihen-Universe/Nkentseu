// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkPhotoChoix.java
// Choisir une ou plusieurs images avec le sélecteur du téléphone. AUCUNE permission : le joueur ne donne que l'image
// qu'il touche, jamais sa galerie.
//
// Ordre des sélecteurs : celui des photos (ACTION_PICK_IMAGES, Android 13, et Android 11 et 12 mis à jour), puis le
// choix de contenu (ACTION_GET_CONTENT), puis les documents (ACTION_OPEN_DOCUMENT).
//
// L'image choisie est décodée par le système (HEIC et AVIF compris quand le téléphone les lit), redressée, réduite, puis
// écrite comme une image PNG NEUVE dans le dossier privé : ni position GPS, ni date, ni modèle de téléphone ne suivent.
//
// Le natif ne reçoit aucun appel en retour. Il relit un petit fichier, <dossier>/<nom>.choix, écrit d'un coup :
//   NKPHOTO 1
//   etat=choisie | annulee | refusee
//   raison=<jeton de NkPhotoErrorToken>      (refus seulement)
//   image=<chemin>                           (une ligne par image)
//   brute=<chemin>                           (original recopié, si <nom>.demande existe ou si l'image est abîmée)
// Android peut fermer l'application pendant que le sélecteur est devant elle : la demande est donc gardée dans un
// fichier elle aussi, et la réponse arrive à l'activité suivante, qui la lit comme si de rien n'était.
// Voir NKCamera/NkPhotoPicker (C++), qui pose la question et lit la réponse.
// =============================================================================
package com.nkentseu.window;

import android.app.Activity;
import android.content.ActivityNotFoundException;
import android.content.ClipData;
import android.content.ContentResolver;
import android.content.Context;
import android.content.Intent;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.ColorSpace;
import android.graphics.ImageDecoder;
import android.graphics.Matrix;
import android.media.ExifInterface;
import android.net.Uri;
import android.os.Build;
import android.util.Log;
import android.util.Size;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileNotFoundException;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.util.ArrayList;
import java.util.Properties;

final class NkPhotoChoix {

    /** Code de la demande, repris par onActivityResult. */
    static final int CODE = 0x4E50;

    private static final String ETIQUETTE = "NkPhotoChoix";
    private static final String DEMANDE = "nk_photo_demande.properties";
    private static final long PIXELS_MAX = 400L * 1000000L; // au-delà, ce n'est plus une photo
    private static final long POIDS_MAX = 64L * 1024L * 1024L; // celui de NkPhotoImportOptions::maxSourceBytes

    private NkPhotoChoix() {}

    // -------------------------------------------------------------------------
    // Poser la question
    // -------------------------------------------------------------------------

    /**
     * Ouvre le sélecteur. Appelée par le natif, depuis n'importe quel thread ; rend tout de suite.
     * @return false si la demande n'a pas pu être gardée (dossier privé plein ou illisible).
     */
    static boolean ouvrir(final Activity activite, String dossier, String nom, int grandCote, int combien) {
        Properties p = new Properties();
        p.setProperty("dossier", dossier);
        p.setProperty("nom", nom);
        p.setProperty("grandCote", Integer.toString(Math.max(0, grandCote)));
        p.setProperty("combien", Integer.toString(Math.max(1, combien)));
        File fichier = new File(activite.getFilesDir(), DEMANDE);
        try (FileOutputStream sortie = new FileOutputStream(fichier)) {
            p.store(sortie, null);
        } catch (IOException e) {
            Log.e(ETIQUETTE, "demande non gardee : " + e);
            return false;
        }
        final int nombre = Math.max(1, combien);
        final File dossierResultat = new File(dossier);
        final String slot = nom;
        activite.runOnUiThread(new Runnable() {
            @Override public void run() {
                if (!lancer(activite, nombre)) {
                    ecrire(dossierResultat, slot, "etat=refusee\nraison=sans_selecteur\n");
                    oublier(activite);
                }
            }
        });
        return true;
    }

    private static boolean lancer(Activity a, int combien) {
        ArrayList<Intent> essais = new ArrayList<>();
        if (Build.VERSION.SDK_INT >= 30) {
            // Absent d'un Android 11 ou 12 resté en arrière : l'essai échoue alors proprement et on passe au suivant.
            Intent i = new Intent("android.provider.action.PICK_IMAGES");
            i.setType("image/*");
            if (combien > 1)
                i.putExtra("android.provider.extra.PICK_IMAGES_MAX", Math.min(combien, 100));
            essais.add(i);
        }
        for (String action : new String[] {Intent.ACTION_GET_CONTENT, Intent.ACTION_OPEN_DOCUMENT}) {
            Intent i = new Intent(action);
            i.setType("image/*");
            i.addCategory(Intent.CATEGORY_OPENABLE);
            i.putExtra(Intent.EXTRA_ALLOW_MULTIPLE, combien > 1);
            essais.add(i);
        }
        for (Intent i : essais) {
            try {
                a.startActivityForResult(i, CODE);
                Log.i(ETIQUETTE, "selecteur : " + i.getAction());
                return true;
            } catch (ActivityNotFoundException e) {
                Log.i(ETIQUETTE, "absent : " + i.getAction());
            } catch (SecurityException e) {
                Log.i(ETIQUETTE, "interdit : " + i.getAction());
            }
        }
        return false;
    }

    // -------------------------------------------------------------------------
    // Recevoir la réponse
    // -------------------------------------------------------------------------

    /** @return true si ce résultat est la réponse à notre demande (l'activité n'a plus rien à en faire). */
    static boolean resultat(Activity activite, int code, int etat, Intent donnees) {
        if (code != CODE)
            return false;
        final Context contexte = activite.getApplicationContext();
        Properties p = new Properties();
        try (FileInputStream entree = new FileInputStream(new File(contexte.getFilesDir(), DEMANDE))) {
            p.load(entree);
        } catch (IOException e) {
            Log.e(ETIQUETTE, "reponse sans demande : " + e);
            return true;
        }
        final File dossier = new File(p.getProperty("dossier", ""));
        final String nom = p.getProperty("nom", "");
        final int grandCote = entier(p.getProperty("grandCote"), 1024);
        final int combien = entier(p.getProperty("combien"), 1);

        final ArrayList<Uri> images = new ArrayList<>();
        if (etat == Activity.RESULT_OK && donnees != null) {
            ClipData clip = donnees.getClipData();
            if (clip != null) {
                for (int i = 0; i < clip.getItemCount() && images.size() < combien; ++i) {
                    if (clip.getItemAt(i).getUri() != null)
                        images.add(clip.getItemAt(i).getUri());
                }
            } else if (donnees.getData() != null) {
                images.add(donnees.getData());
            }
        }
        if (images.isEmpty()) {
            ecrire(dossier, nom, "etat=annulee\n");
            oublier(contexte);
            return true;
        }
        // Décoder douze millions de pixels prend un quart de seconde : jamais sur le thread de l'écran.
        new Thread(new Runnable() {
            @Override public void run() {
                // Les corrections sont un CHOIX du créateur (décision de Rodolf, 15/12/2026). Quand sa demande n'est pas
                // celle par défaut, NkPhotoPicker::Open() la pose à côté : l'original est alors recopié tel quel, et
                // c'est le C++, le même que sur ordinateur, qui redresse, réduit ou garde. L'image tirée par le système
                // reste écrite : elle sert pour HEIC et AVIF, que lui seul sait lire.
                final boolean recopier = new File(dossier, nom + ".demande").isFile();
                StringBuilder originaux = new StringBuilder();
                StringBuilder corps = new StringBuilder("etat=choisie\n");
                String raison = null;
                int gardees = 0;
                long marque = System.currentTimeMillis();
                for (Uri image : images) {
                    File cible = new File(dossier, nom + "@" + marque + ".png");
                    while (cible.exists())
                        cible = new File(dossier, nom + "@" + (++marque) + ".png");
                    File brute = new File(dossier, nom + "@" + marque + ".brute");
                    ++marque;
                    String refus = importer(contexte, image, cible, grandCote);
                    // Abîmée : le système ne dit pas combien de lignes se lisaient. Le C++ le dira, et refusera de même.
                    boolean juger = "tronquee".equals(refus) || "abimee".equals(refus);
                    if ((recopier || juger) && copier(contexte.getContentResolver(), image, brute))
                        originaux.append("brute=").append(brute.getAbsolutePath()).append('\n');
                    if (refus == null) {
                        corps.append("image=").append(cible.getAbsolutePath()).append('\n');
                        ++gardees;
                    } else if (raison == null) {
                        raison = refus;
                    }
                }
                ecrire(dossier, nom, (gardees > 0 ? corps.toString() : "etat=refusee\nraison=" + raison + "\n") + originaux);
                oublier(contexte);
            }
        }, "NkPhotoChoix").start();
        return true;
    }

    // -------------------------------------------------------------------------
    // Décoder, redresser, réduire, réécrire
    // -------------------------------------------------------------------------

    /** Recopie l'original octet pour octet dans le dossier privé. Au-delà de POIDS_MAX, rien n'est gardé. */
    private static boolean copier(ContentResolver fournisseur, Uri source, File cible) {
        long total = 0;
        try (InputStream entree = ouvrirFlux(fournisseur, source); FileOutputStream sortie = new FileOutputStream(cible)) {
            byte[] tampon = new byte[65536];
            for (int n = entree.read(tampon); n > 0 && total <= POIDS_MAX; n = entree.read(tampon)) {
                sortie.write(tampon, 0, n);
                total += n;
            }
        } catch (IOException | RuntimeException e) {
            Log.w(ETIQUETTE, "copie de l'original : " + e);
            total = 0;
        }
        if (total > 0 && total <= POIDS_MAX)
            return true;
        cible.delete();
        return false;
    }

    /** Écrit dans `cible` l'image droite et réduite. @return null si c'est fait, sinon le jeton du refus. */
    static String importer(Context contexte, Uri source, File cible, int grandCote) {
        Bitmap image;
        try {
            image = Build.VERSION.SDK_INT >= 28 ? Recent.decoder(contexte.getContentResolver(), source, grandCote)
                                                : decoderAncien(contexte.getContentResolver(), source, grandCote);
        } catch (Refus e) {
            return e.jeton;
        } catch (FileNotFoundException | SecurityException e) {
            Log.w(ETIQUETTE, "illisible : " + e);
            return "illisible";
        } catch (IOException e) {
            Log.w(ETIQUETTE, "indecodable : " + e);
            return "abimee";
        } catch (OutOfMemoryError e) {
            return "trop_grande";
        } catch (RuntimeException e) {
            // Un fournisseur de contenu étranger peut lever n'importe quoi : c'est un refus, pas une chute du jeu.
            Log.w(ETIQUETTE, "source en defaut : " + e);
            return "illisible";
        }
        if (image == null)
            return "abimee";
        boolean ecrite = false;
        try (FileOutputStream sortie = new FileOutputStream(cible)) {
            ecrite = image.compress(Bitmap.CompressFormat.PNG, 100, sortie);
        } catch (IOException e) {
            Log.e(ETIQUETTE, "ecriture : " + e);
        }
        Log.i(ETIQUETTE, "image " + image.getWidth() + " x " + image.getHeight() + (ecrite ? " ecrite" : " NON ecrite"));
        image.recycle();
        if (!ecrite)
            cible.delete();
        return ecrite ? null : "ecriture";
    }

    private static final class Refus extends IOException {
        private static final long serialVersionUID = 1L;
        final String jeton;
        Refus(String jeton) { super(jeton); this.jeton = jeton; }
    }

    /** Taille finale : grand côté borné, rapport gardé, jamais zéro ni agrandissement. */
    private static int[] reduire(int w, int h, int grandCote) throws Refus {
        if (w <= 0 || h <= 0)
            throw new Refus("pas_une_image");
        if ((long) w * h > PIXELS_MAX)
            throw new Refus("trop_grande");
        int grand = Math.max(w, h);
        if (grandCote <= 0 || grand <= grandCote)
            return new int[] {w, h};
        return new int[] {Math.max(1, Math.round((float) w * grandCote / grand)),
                          Math.max(1, Math.round((float) h * grandCote / grand))};
    }

    /** Android 9 et plus : ImageDecoder lit le HEIC et applique LUI-MÊME l'orientation. */
    private static final class Recent {
        static Bitmap decoder(ContentResolver fournisseur, Uri source, final int grandCote) throws IOException {
            final Refus[] refus = new Refus[1];
            final boolean[] entete = new boolean[1]; // le système a reconnu une image, avant d'échouer dessus
            Bitmap image;
            try {
                image = ImageDecoder.decodeBitmap(ImageDecoder.createSource(fournisseur, source),
                        new ImageDecoder.OnHeaderDecodedListener() {
                    @Override public void onHeaderDecoded(ImageDecoder d, ImageDecoder.ImageInfo info, ImageDecoder.Source s) {
                        entete[0] = true;
                        d.setAllocator(ImageDecoder.ALLOCATOR_SOFTWARE);
                        d.setTargetColorSpace(ColorSpace.get(ColorSpace.Named.SRGB));
                        Size taille = info.getSize();
                        try {
                            int[] t = reduire(taille.getWidth(), taille.getHeight(), grandCote);
                            if (t[0] != taille.getWidth() || t[1] != taille.getHeight())
                                d.setTargetSize(t[0], t[1]);
                        } catch (Refus e) {
                            refus[0] = e;
                            d.setTargetSize(1, 1); // on ne décode pas une bombe pour la jeter ensuite
                        }
                    }
                });
            } catch (ImageDecoder.DecodeException e) {
                if (refus[0] != null)
                    throw refus[0];
                if (e.getError() == ImageDecoder.DecodeException.SOURCE_INCOMPLETE)
                    throw new Refus("tronquee");
                if (e.getError() == ImageDecoder.DecodeException.SOURCE_MALFORMED_DATA)
                    throw new Refus(entete[0] ? "abimee" : "pas_une_image");
                throw e; // le fournisseur a échoué pendant la lecture
            }
            if (refus[0] != null)
                throw refus[0];
            return image;
        }
    }

    /** Android 7 et 8 : BitmapFactory ne lit pas l'étiquette EXIF d'un JPEG, on la lit et on redresse nous-mêmes. */
    static Bitmap decoderAncien(ContentResolver fournisseur, Uri source, int grandCote) throws IOException {
        BitmapFactory.Options o = new BitmapFactory.Options();
        o.inJustDecodeBounds = true;
        try (InputStream flux = ouvrirFlux(fournisseur, source)) {
            BitmapFactory.decodeStream(flux, null, o);
        }
        int[] t = reduire(o.outWidth, o.outHeight, grandCote);
        int orientation = ExifInterface.ORIENTATION_NORMAL;
        if ("image/jpeg".equals(o.outMimeType)) {
            try (InputStream flux = ouvrirFlux(fournisseur, source)) {
                orientation = new ExifInterface(flux).getAttributeInt(ExifInterface.TAG_ORIENTATION, orientation);
            } catch (IOException e) {
                Log.i(ETIQUETTE, "sans EXIF : " + e);
            }
        }
        o.inJustDecodeBounds = false;
        o.inPreferredConfig = Bitmap.Config.ARGB_8888;
        o.inSampleSize = 1;
        while (o.outWidth / (o.inSampleSize * 2) >= t[0] && o.outHeight / (o.inSampleSize * 2) >= t[1])
            o.inSampleSize *= 2;
        Bitmap brute;
        try (InputStream flux = ouvrirFlux(fournisseur, source)) {
            brute = BitmapFactory.decodeStream(flux, null, o);
        }
        if (brute == null)
            throw new Refus("abimee");
        Matrix m = new Matrix();
        m.setScale((float) t[0] / brute.getWidth(), (float) t[1] / brute.getHeight());
        switch (orientation) {
            case ExifInterface.ORIENTATION_FLIP_HORIZONTAL: m.postScale(-1, 1); break;
            case ExifInterface.ORIENTATION_ROTATE_180: m.postRotate(180); break;
            case ExifInterface.ORIENTATION_FLIP_VERTICAL: m.postScale(1, -1); break;
            case ExifInterface.ORIENTATION_TRANSPOSE: m.postRotate(90); m.postScale(-1, 1); break;
            case ExifInterface.ORIENTATION_ROTATE_90: m.postRotate(90); break;
            case ExifInterface.ORIENTATION_TRANSVERSE: m.postRotate(270); m.postScale(-1, 1); break;
            case ExifInterface.ORIENTATION_ROTATE_270: m.postRotate(270); break;
            default: break;
        }
        if (m.isIdentity())
            return brute;
        Bitmap droite = Bitmap.createBitmap(brute, 0, 0, brute.getWidth(), brute.getHeight(), m, true);
        if (droite != brute)
            brute.recycle();
        return droite;
    }

    private static InputStream ouvrirFlux(ContentResolver fournisseur, Uri source) throws IOException {
        InputStream flux = fournisseur.openInputStream(source);
        if (flux == null)
            throw new FileNotFoundException(source.toString());
        return flux;
    }

    // -------------------------------------------------------------------------
    // Fichiers
    // -------------------------------------------------------------------------

    /** Le résultat paraît D'UN COUP (fichier provisoire renommé) : le natif ne lit jamais une moitié de réponse. */
    private static void ecrire(File dossier, String nom, String corps) {
        File provisoire = new File(dossier, nom + ".choix.tmp");
        try (FileOutputStream sortie = new FileOutputStream(provisoire)) {
            sortie.write(("NKPHOTO 1\n" + corps).getBytes("UTF-8"));
            sortie.getFD().sync();
        } catch (IOException e) {
            Log.e(ETIQUETTE, "resultat non ecrit : " + e);
            return;
        }
        if (!provisoire.renameTo(new File(dossier, nom + ".choix")))
            Log.e(ETIQUETTE, "resultat non pose : " + nom);
    }

    private static void oublier(Context c) {
        new File(c.getFilesDir(), DEMANDE).delete();
    }

    private static int entier(String texte, int defaut) {
        try {
            return Integer.parseInt(texte);
        } catch (NumberFormatException e) {
            return defaut;
        }
    }
}
