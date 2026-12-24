---
classe: NkConverseBackendOllama
---
# NkConverseBackendOllama

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Description

**`ExtraireChamp`** (membre privé).

Lit UN champ chaine d'un objet JSON plat, en desechappant.

⚠️ CE N'EST PAS UN ANALYSEUR JSON GENERAL, ET C'EST ASSUME. La
reponse du service est un objet plat dont on ne veut qu'un
champ ; ecrire un analyseur complet ici aurait fait un SECOND
analyseur a tenir d'accord avec celui du depot, pour un gain
nul. Il rend `false` -- jamais une chaine vide qui passerait
pour une reponse -- des qu'il ne trouve pas ce qu'il cherche.

**`Echapper`** (membre privé).

⚠️ L'ECHAPPEMENT N'EST PAS COSMETIQUE. L'invite CONTIENT du
`.nkgui` : des guillemets et un saut de ligne a chaque ligne.
Sans lui le JSON est invalide, le service rend 400, et on met ce
refus sur le compte du modele.

## Membres

### `IsAvailable`

⚠️ ELLE INTERROGE LE SERVICE, ELLE NE SUPPOSE RIEN. Une
disponibilite qui rendrait `true` parce qu'une chaine est non
vide mentirait exactement quand on a besoin d'elle : service
eteint. Delai court : c'est une question, pas une generation.

### `dernierCorps`

LE CORPS EXACT DE LA DERNIERE REQUETE (21/09, Q5). C'est lui que la
preuve compare : « meme demande, deux reglages, deux requetes
differentes » se mesure sur les octets envoyes, pas sur l'etat du
panneau.

### `penser`

LE RAISONNEMENT A VOIX HAUTE (`think`, champ racine d'Ollama) : -1 = non
ecrit, 0 = false, 1 = true. ⚠️ N'a de sens que pour un modele dont
/api/show annonce la capacite « thinking » : le panneau GRISE
l'interrupteur pour les autres, il ne l'ecrit pas en silence.

### `temperature`

⚠️ LA TEMPERATURE EST UN REGLAGE, ET ELLE DECIDE SI UNE MESURE EST UNE
MESURE. Mesure du 19/09 : deux courses du MEME modele, de la MEME
invite et des MEMES douze demandes ont rendu 7/12 puis 5/12. *Une
course n'est pas une mesure quand le dorsal tire au sort.*

A -1, on ne pose rien et le modele garde son reglage (c'est le
comportement d'usage). A 0, la generation devient reproductible et
deux invites peuvent enfin se comparer -- c'est le reglage de BANC.

### `delaiMs`

⚠️ GENEREUX A DESSEIN. Le PREMIER appel charge le modele depuis le
disque : mesure du 17/09, 34,7 s de chargement pour 4,75 Go, sur
69,2 s au total. Le defaut de `NkHTTPClient` est 10 s -- il
aurait fait echouer TOUTES les premieres courses, et on aurait
conclu « Ollama ne marche pas » en mesurant notre propre delai.

⚠️ ET IL EST REGLABLE PAR `NK_OLLAMA_DELAI`, LU ICI ET NULLE PART
AILLEURS. Le banc le lisait de son cote : deux lecteurs du meme
reglage, donc l'application n'en beneficiait pas. *Un reglage lu
a deux endroits finit par valoir deux choses.*

🔴 POURQUOI IL DOIT ETRE REGLABLE, MESURE DU 20/09 : sur 30 demandes,
9 ont depasse 300 s. Rejouees, **8 rendent en 10 a 48 secondes**
-- cinq a trente fois sous le plafond. Le plafond refusait donc du
BRUIT DE MACHINE et l'inscrivait au passif de l'outil.
*Un plafond qui refuse du bruit est un plafond qui ment sur
l'outil.* Une seule demande (`e26`) resiste a 900 s.

⚠️ LE DEFAUT NE BOUGE PAS. Le porter en silence a 900 s ferait
attendre l'utilisateur un quart d'heure devant une fenetre qu'il
croirait gelee -- le defaut ferme ce matin, rouvert par l'autre
bout. Qui veut attendre plus longtemps le DIT.
