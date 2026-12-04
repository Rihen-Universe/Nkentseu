---
titre: NKRHI : DX12 et le compilateur DXC
resume: Pourquoi le dorsal DX12 a besoin du compilateur DXC de Microsoft, d'où il vient, comment le récupérer et le vérifier, et comment une application le trouve.
ordre: 51
cles: nkrhi dx12 directx dxc dxcompiler dxil fxc nuanceurs shader model signature authenticode
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Pourquoi DX12 en a besoin

Le dorsal DX12 compile ses nuanceurs HLSL au démarrage. Avec le compilateur DXC (`dxcompiler.dll`), il produit du DXIL
(Shader Model 6). Sans lui, il retombe sur l'ancien compilateur FXC (Shader Model 5.1), qui n'accepte que 16
échantillonneurs par étage : le nuanceur PBR de NKRenderer en déclare davantage, sa compilation échoue
(« X4510 maximum ps_5_1 sampler register index (16) exceeded ») et l'application ne démarre pas sous DX12.

## D'où il vient

De la release officielle de Microsoft, <https://github.com/microsoft/DirectXShaderCompiler>, version épinglée
v1.9.2609 (archive `dxc_2026_09_29.zip`). Deux fichiers servent : `bin\x64\dxcompiler.dll` et `bin\x64\dxil.dll`.
Licence : les « Microsoft Software License Terms » du DirectX Shader Compiler (`LICENSE-MS.txt` dans l'archive : usage
sur Windows, redistribution des fichiers distribuables sous conditions), plus `LICENSE-LLVM.txt` et `LICENCE-MIT.txt`.

Ces DLL ne vont jamais dans le dépôt git.

## Le récupérer et le vérifier

```
powershell -NoProfile -ExecutionPolicy Bypass -File Tools\Dxc\recuperer_dxc.ps1 -Destination C:\Rihen\outils_ext\dxc_v1.9.2609
```

Le script refuse une destination dans le dépôt, puis vérifie, avant tout usage :

1. l'empreinte SHA-256 de l'archive, contre celle écrite dans le script ET celle que GitHub publie pour ce fichier ;
2. la signature Authenticode de chaque DLL : valide, signée par Microsoft Corporation (autorité « Microsoft Code
   Signing PCA ») ;
3. il écrit les empreintes des DLL dans `VERIFICATION.txt`, à côté, pour les comparer plus tard.

Au moindre échec, il efface ce qu'il a extrait et rend le code 1.

## Comment une application le trouve

NKRHI (`NkDirectX12Device.cpp`) ne charge qu'UNE `dxcompiler.dll` : celle qui est à côté de l'exécutable, par son
chemin complet. C'est celle que la construction y a copiée après en avoir vérifié l'empreinte. Ni le `PATH`, ni une
variable, ni le SDK Vulkan ne sont lus : ils chargeaient une DLL que personne n'avait vérifiée (celle du SDK Vulkan est
une version 1.9.0 signée par LunarG).

Si elle manque, DX12 l'écrit une fois dans le journal, avec ce qu'il faut faire :

```
[NkRHI_DX12][ERR] DXC INTROUVABLE : <dossier de l'exécutable>\dxcompiler.dll absente, illisible ou sans DxcCreateInstance.
DX12 retombe sur FXC (Shader Model 5.1, 16 echantillonneurs au plus) : les nuanceurs PBR ne compileront pas. A FAIRE : ...
```

Puis le device DX12 refuse de démarrer, tout de suite (FXC, l'ancien repli, refusait les nuanceurs PBR après plusieurs
minutes de tentatives) : l'application s'arrête proprement, sans image. Le remède :
`Tools\Dxc\recuperer_dxc.ps1`, puis reconstruire l'application avec Jenga, ou lancer avec `--backend=vulkan`.
`NK_DISABLE_DXC=1` force FXC (un outil de banc).

## Dans les kits

Un kit Windows qui contient NKRHI (`scripts/MakeKit.py`) emporte les deux DLL vérifiées et leurs licences dans
`Externes/dxc` ; sa fonction d'usage les copie à côté de l'exécutable après chaque construction. Le kit refuse de se
fabriquer si la source manque ou si une empreinte diffère.
