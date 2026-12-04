# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# (02/12/2026, temps-reel-realiste-20) RECUPERER LE COMPILATEUR DXC de Microsoft (dxcompiler.dll et dxil.dll), que le
# dorsal DX12 de NKRHI charge pour compiler les nuanceurs en DXIL (Shader Model 6). Sans lui, DX12 retombe sur FXC
# (Shader Model 5.1, 16 echantillonneurs au plus par etage), et le nuanceur PBR ne compile pas.
#
# D'OU ILS VIENNENT : la release OFFICIELLE de https://github.com/microsoft/DirectXShaderCompiler, version epinglee
# ci-dessous. Licence : « Microsoft Software License Terms, Microsoft DirectX Shader Compiler » (LICENSE-MS.txt dans
# l'archive : usage sur Windows ; redistribution des fichiers distribuables sous conditions), plus LICENSE-LLVM.txt et
# LICENCE-MIT.txt pour les parties libres. Ces DLL ne vont JAMAIS dans git : ce script les place HORS du depot.
#
# COMMENT ON LES VERIFIE, avant tout usage (une machine a deja ete infectee : aucun binaire non verifie) :
#   1. l'empreinte SHA-256 de l'archive doit egaler CELLE ECRITE ICI et CELLE PUBLIEE par GitHub pour l'asset (API) ;
#   2. la signature Authenticode de chaque DLL doit etre valide, signee par Microsoft Corporation (autorite
#      « Microsoft Code Signing PCA ») ;
#   3. les empreintes des DLL sont ecrites dans VERIFICATION.txt, a cote, pour les comparer plus tard.
# Un seul echec : le dossier extrait est efface et le script s'arrete (code 1).
#
# Usage : powershell -NoProfile -ExecutionPolicy Bypass -File Tools\Dxc\recuperer_dxc.ps1 [-Destination <dossier>]
# Puis, pour une application : NK_DXCOMPILER=<dossier>\extrait\bin\x64\dxcompiler.dll dans son environnement (NKRHI,
# NkDirectX12Device.cpp, la charge par ce chemin complet, et dxil.dll a cote) ; ou ce dossier en tete de son PATH.
param(
	[string]$Destination = "C:\Rihen\outils_ext\dxc_v1.9.2609"
)
$ErrorActionPreference = "Stop"
$version = "v1.9.2609"
$asset = "dxc_2026_09_29.zip"
$sha256Attendu = "AD31B1FC8443175D204F77A611FDB3EF2EC42759BDC2F1167368DE24A4A7E7F1" # digest publie le 29/09/2026
$url = "https://github.com/microsoft/DirectXShaderCompiler/releases/download/$version/$asset"
$api = "https://api.github.com/repos/microsoft/DirectXShaderCompiler/releases/tags/$version"

function Stop-Dxc([string]$raison) { Write-Host "ECHEC : $raison"; exit 1 }

# Hors du depot : le dossier de ce script remonte a la racine du depot (deux niveaux)
$depot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$destPlein = [System.IO.Path]::GetFullPath($Destination)
if ($destPlein.StartsWith($depot, [System.StringComparison]::OrdinalIgnoreCase)) { Stop-Dxc "la destination est DANS le depot ($depot)" }
$tele = Join-Path $destPlein "telechargement"; $extrait = Join-Path $destPlein "extrait"
if (Test-Path $extrait) { Stop-Dxc "$extrait existe deja : choisis un dossier neuf (-Destination)" }
New-Item -ItemType Directory -Force -Path $tele | Out-Null

[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
$zip = Join-Path $tele $asset
Invoke-WebRequest -UseBasicParsing -UserAgent "nkentseu-recuperer-dxc" -Uri $url -OutFile $zip
$h = (Get-FileHash -Algorithm SHA256 $zip).Hash
if ($h -ne $sha256Attendu) { Stop-Dxc "empreinte de l'archive $h, attendue $sha256Attendu" }
$rel = Invoke-RestMethod -UseBasicParsing -UserAgent "nkentseu-recuperer-dxc" -Uri $api
$publie = ($rel.assets | Where-Object { $_.name -eq $asset }).digest
if (-not $publie -or ("sha256:" + $h.ToLower()) -ne $publie) { Stop-Dxc "empreinte publiee par GitHub : '$publie', calculee : $h" }
Write-Host "archive : SHA-256 $h (ecrite ici ET publiee par GitHub)"

Expand-Archive -Path $zip -DestinationPath $extrait
$rapport = @("DXC $version, archive $asset, SHA-256 $h (egale a la valeur publiee par GitHub)", "Verifie le $(Get-Date -Format 'dd/MM/yyyy HH:mm')")
foreach ($f in @("dxcompiler.dll", "dxil.dll")) {
	$p = Join-Path $extrait "bin\x64\$f"
	if (-not (Test-Path $p)) { Remove-Item -Recurse -Force $extrait; Stop-Dxc "$f absente de l'archive" }
	$s = Get-AuthenticodeSignature -FilePath $p
	$sujet = "$($s.SignerCertificate.Subject)"; $autorite = "$($s.SignerCertificate.Issuer)"
	if ($s.Status -ne "Valid" -or $sujet -notmatch "O=Microsoft Corporation" -or $autorite -notmatch "Microsoft Code Signing PCA") {
		Remove-Item -Recurse -Force $extrait; Stop-Dxc "$f : signature $($s.Status), signataire '$sujet', autorite '$autorite'"
	}
	$hd = (Get-FileHash -Algorithm SHA256 $p).Hash
	$rapport += "$f : signature Valid ($sujet ; $autorite) ; SHA-256 $hd"
	Write-Host "$f : signature Microsoft valide ; SHA-256 $hd"
}
Set-Content -Path (Join-Path $destPlein "VERIFICATION.txt") -Value $rapport -Encoding utf8
Write-Host "PRET : NK_DXCOMPILER=$extrait\bin\x64\dxcompiler.dll (ou ce dossier en tete du PATH de l'application)"
exit 0
