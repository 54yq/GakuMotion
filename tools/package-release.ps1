#Requires -Version 5.1
# SPDX-License-Identifier: MIT
[CmdletBinding()]
param(
    [string]$Runtime = 'build/native/GakuMotion.dll',
    [string]$Importer = 'build/nativeaot/GakuMotion.VmdImporter.Native.dll',
    [string]$Ui = 'build/GakuMotion.UI',
    [string]$OutputDir = 'build/release/loader-layout'
)

$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
Push-Location -LiteralPath $repo
try {
    $runtimePath = (Resolve-Path -LiteralPath $Runtime).Path
    $importerPath = (Resolve-Path -LiteralPath $Importer).Path
    $uiPath = (Resolve-Path -LiteralPath $Ui).Path
    $output = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputDir)
    $zip = "$output.zip"
    if (Test-Path -LiteralPath $output, $zip | Where-Object { $_ }) {
        throw "Output directory or archive already exists: $output"
    }

    $index = Join-Path $uiPath 'index.html'
    $assets = Join-Path $uiPath 'assets'
    $uiFiles = @(Get-ChildItem -LiteralPath $assets -File)
    $entry = Get-Content -LiteralPath $index -Raw
    $references = [regex]::Matches($entry, '(?:src|href)="\./assets/([^"]+)"')
    if (-not ($uiFiles.Extension -contains '.js') -or -not ($uiFiles.Extension -contains '.css') -or
        $references.Count -lt 2 -or
        @($references | Where-Object { $_.Groups[1].Value -notin $uiFiles.Name }).Count) {
        throw "Incomplete frontend build: $uiPath"
    }

    $plugins = Join-Path $output 'GakuLoader/plugins'
    $uiTarget = Join-Path $plugins 'GakuMotion/UI'
    $assetsTarget = Join-Path $uiTarget 'assets'
    New-Item -ItemType Directory -Path $assetsTarget | Out-Null
    Copy-Item -LiteralPath $runtimePath -Destination (Join-Path $plugins 'GakuMotion.dll')
    Copy-Item -LiteralPath $importerPath -Destination (Join-Path $plugins 'GakuMotion.VmdImporter.Native.dll')
    Copy-Item -LiteralPath $index -Destination $uiTarget
    $uiFiles | Where-Object Extension -notin '.map', '.tsbuildinfo', '.pdb' | ForEach-Object {
        Copy-Item -LiteralPath $_.FullName -Destination $assetsTarget
    }
    Copy-Item -LiteralPath 'LICENSE', 'THIRD_PARTY_NOTICES.md', 'docs/INSTALLATION.md' -Destination $output

    $licenses = Join-Path $output 'LICENSES'
    New-Item -ItemType Directory -Path $licenses | Out-Null
    Copy-Item -LiteralPath 'deps/imgui/LICENSE.txt' -Destination (Join-Path $licenses 'Dear-ImGui.txt')
    Copy-Item -LiteralPath 'include/minhook/LICENSE.txt' -Destination (Join-Path $licenses 'MinHook-HDE.txt')
    Copy-Item -LiteralPath 'deps/KineTexture/src/KineTexture/LICENSE' -Destination (Join-Path $licenses 'KineTexture-LICENSE.txt')
    Copy-Item -LiteralPath 'deps/KineTexture/src/KineTexture/NOTICE' -Destination (Join-Path $licenses 'KineTexture-NOTICE.txt')
    Copy-Item -LiteralPath 'candidate/csharp/third_party/numpy/LICENSE.txt' -Destination (Join-Path $licenses 'NumPy-LICENSE.txt')
    Copy-Item -LiteralPath 'candidate/csharp/THIRD_PARTY_NOTICES.md' -Destination (Join-Path $licenses 'VmdImporter-NOTICES.md')

    Compress-Archive -LiteralPath @(Get-ChildItem -LiteralPath $output | ForEach-Object FullName) -DestinationPath $zip
    Get-FileHash -LiteralPath $zip -Algorithm SHA256
}
finally {
    Pop-Location
}
