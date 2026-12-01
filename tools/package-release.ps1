param(
    [string]$OutputPath
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$version = Get-Content -LiteralPath (Join-Path $root 'version.json') -Raw | ConvertFrom-Json
if (-not $OutputPath) {
    $OutputPath = Join-Path $root "out\ALCATRAZ-$($version.major).$($version.build).zip"
}
if (Test-Path -LiteralPath $OutputPath) {
    throw "O arquivo de destino ja existe: $OutputPath"
}

$files = @(
    'out\alcatraz.com'
    'out\ALCATRAZ.SC5'
    'out\ALCATRAZ.DBG'
    'out\OPENING.MUS'
    'README.md'
    'MANUAL.md'
    'OUTLINE.md'
    'resume.txt'
    'REFERENCIA_ORIGINAL.md'
    'LICENSE'
    'MSXgl\LICENSE.md'
) | ForEach-Object {
    $file = Join-Path $root $_
    if (-not (Test-Path -LiteralPath $file -PathType Leaf)) {
        throw "Arquivo necessario ausente: $file"
    }
    $file
}

$images = @('idioma.png', 'requisitos.png', 'abertura.png', 'cela.png', 'mapa-parcial.png') |
    ForEach-Object {
        $file = Join-Path $root "docs\img\$_"
        if (-not (Test-Path -LiteralPath $file -PathType Leaf)) {
            throw "Imagem necessaria ausente: $file"
        }
        $file
    }

Compress-Archive -LiteralPath $files -DestinationPath $OutputPath
Add-Type -AssemblyName System.IO.Compression.FileSystem
$archive = [System.IO.Compression.ZipFile]::Open($OutputPath, [System.IO.Compression.ZipArchiveMode]::Update)
try {
    foreach ($image in $images) {
        $entry = 'docs/img/' + [IO.Path]::GetFileName($image)
        [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, $image, $entry) | Out-Null
    }
} finally {
    $archive.Dispose()
}
Write-Host "Pacote criado: $OutputPath"
