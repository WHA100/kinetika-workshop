param([string]$ArchivePath)
$ErrorActionPreference = 'Stop'
$release = 'https://github.com/mmozeiko/build-mesa/releases/download/26.3.2/mesa-d3d12-x64-26.3.2.7z'
$expected = '484B69440CB464679556E7BA85BF35046B5A141608B4095BD70FA55249B20CB0'
$target = Join-Path $PSScriptRoot 'opengl32.dll'
if (Test-Path -LiteralPath $target) {
    throw "An application-local opengl32.dll already exists at $target."
}
$temp = Join-Path ([IO.Path]::GetTempPath()) "kinetika-mesa-$([Guid]::NewGuid().ToString('N'))"
New-Item -ItemType Directory -Path $temp | Out-Null
try {
    if (!$ArchivePath) {
        $ArchivePath = Join-Path $temp 'mesa-d3d12-x64.7z'
        Invoke-WebRequest -UseBasicParsing -Uri $release -OutFile $ArchivePath
    }
    $archive = (Resolve-Path -LiteralPath $ArchivePath).ProviderPath
    if ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne $expected) {
        throw 'Mesa archive SHA-256 verification failed.'
    }
    & tar.exe -xf $archive -C $temp opengl32.dll
    if ($LASTEXITCODE -ne 0) {
        throw "Windows tar.exe failed with exit code $LASTEXITCODE."
    }
    Copy-Item -LiteralPath (Join-Path $temp 'opengl32.dll') -Destination $target
    Write-Output "Application-local OpenGL installed at $target."
} finally {
    Remove-Item -LiteralPath $temp -Recurse -Force
}
