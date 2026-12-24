<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
# NkEarcut.h

Explications détaillées sorties des commentaires de `NkEarcut.h` (les commentaires gardent le court).

## `NkEarcutInto`

🔴 CETTE PORTE EXISTE PARCE QUE LA PORTE QUI ALLOUE AVAIT UNE DOUBLE
   LIBÉRATION, ET QU'ELLE A FAIT PLANTER L'APPLICATION.
   `NkEarcutLinked` libère CHAQUE oreille qu'elle découpe
   (`Delete(ear)`) ; puis `NkEarcut` libère la liste une seconde fois
   depuis sa tête (`NkEarcutDeleteList(outerList)`) — or cette tête a
   presque toujours été découpée, donc déjà libérée. La liste est parcourue
   après libération, et refermée une seconde fois.

   Pourquoi personne ne l'avait vue : un appel UNIQUE (le maillage d'un
   glyphe au chargement, un cas de recette) corrompt le tas en silence et
   survit le plus souvent. Une boucle de dessin appelle des milliers de
   fois par seconde — et là ça tombe en trois secondes, avec un
   `0xC0000374` qui ne dit rien de sa cause.
   *Le défaut était dans le triangulateur depuis le début ; il a fallu un
   appelant assez répétitif pour le rendre visible.*

⚠️ ET C'EST POURQUOI LA RÉPARATION N'EST PAS « CORRIGER LA LIBÉRATION »
   MAIS « NE PLUS ALLOUER ». Sans tas, il n'y a plus de libération à
   équilibrer, donc plus de double libération possible — la classe entière
   de défauts disparaît au lieu d'être corrigée exemplaire par exemplaire.
   C'est aussi le motif zéro-STL de la maison : l'appelant fournit ses
   tampons.

⚠️ LE SENS DE PARCOURS EST MESURÉ ICI, PAS DEMANDÉ À L'APPELANT. La porte
   qui alloue exige un contour CCW et rend zéro triangle si on se trompe —
   un contrat qu'un appelant sur deux casse sans le savoir, et dont
   l'échec est SILENCIEUX (une forme qui disparaît). L'aire signée le dit
   en N opérations : on la mesure, on parcourt à l'envers si besoin.
   *Ce qui est mesurable ne se demande pas.*

@note LA BORNE EST EXACTE, PAS UNE ESTIMATION : la triangulation d'un
      polygone simple à N sommets donne toujours **N - 2** triangles.
      L'appelant peut donc dimensionner sans marge et sans crainte.

