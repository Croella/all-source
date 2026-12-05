param(
    [Parameter(Mandatory = $true)][string]$AssetsDir,
    [Parameter(Mandatory = $true)][string]$OutFile
)

$ErrorActionPreference = 'Stop'

$root = (Resolve-Path -LiteralPath $AssetsDir).Path.TrimEnd('\', '/')
$files = Get-ChildItem -LiteralPath $root -Recurse -File |
    Where-Object { $_.Extension -ne '.bak' -and $_.Name -ne 'redux.cfg' } |
    Sort-Object FullName

$stream = New-Object System.IO.MemoryStream
$writer = New-Object System.IO.BinaryWriter($stream)
$writer.Write([System.Text.Encoding]::ASCII.GetBytes('PHAS'))
$writer.Write([uint32]1)
$writer.Write([uint32]$files.Count)

foreach ($file in $files) {
    $relative = $file.FullName.Substring($root.Length + 1).Replace('\', '/')
    $pathBytes = [System.Text.Encoding]::UTF8.GetBytes($relative)
    $data = [System.IO.File]::ReadAllBytes($file.FullName)
    $writer.Write([uint32]$pathBytes.Length)
    $writer.Write($pathBytes)
    $writer.Write([uint64]$file.LastWriteTimeUtc.ToFileTimeUtc())
    $writer.Write([uint32]$data.Length)
    $writer.Write($data)
}
$writer.Flush()
$packed = $stream.ToArray()

$outDir = Split-Path -Parent $OutFile
if ($outDir -and -not (Test-Path -LiteralPath $outDir)) {
    New-Item -ItemType Directory -Force -Path $outDir | Out-Null
}

$unchanged = $false
if (Test-Path -LiteralPath $OutFile) {
    $existing = [System.IO.File]::ReadAllBytes($OutFile)
    if ($existing.Length -eq $packed.Length) {
        $unchanged = [System.Linq.Enumerable]::SequenceEqual([byte[]]$existing, [byte[]]$packed)
    }
}

if ($unchanged) {
    Write-Host "redux assets unchanged ($($files.Count) files)"
} else {
    [System.IO.File]::WriteAllBytes($OutFile, $packed)
    Write-Host "packed $($files.Count) redux asset(s) ($($packed.Length) bytes) into $OutFile"
}
