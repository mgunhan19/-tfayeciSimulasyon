# silinecekler.txt icindeki dosyalari siler, bos kalan klasorleri kaldirir.
$kok = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$icerik = (Join-Path $kok 'Content') + '\'
$toplam = 0; $adet = 0; $hata = 0
foreach ($satir in Get-Content -LiteralPath (Join-Path $PSScriptRoot 'silinecekler.txt') -Encoding UTF8) {
    if (-not $satir.Trim()) { continue }
    $yol = [IO.Path]::GetFullPath((Join-Path $kok $satir.Trim()))
    if (-not $yol.StartsWith($icerik, [StringComparison]::OrdinalIgnoreCase)) { continue }
    if (-not (Test-Path -LiteralPath $yol -PathType Leaf)) { continue }
    $boy = (Get-Item -LiteralPath $yol).Length
    try { Remove-Item -LiteralPath $yol -Force -ErrorAction Stop; $toplam += $boy; $adet++ } catch { $hata++ }
}
Get-ChildItem -LiteralPath $icerik -Directory -Recurse | Sort-Object { $_.FullName.Length } -Descending |
    Where-Object { -not (Get-ChildItem -LiteralPath $_.FullName -Force | Select-Object -First 1) } |
    Remove-Item -Force -ErrorAction SilentlyContinue
$ozet = '{0} dosya silindi, {1:N1} GB bosaldi, silinemeyen: {2}' -f $adet, ($toplam / 1GB), $hata
Write-Host $ozet
Set-Content -LiteralPath (Join-Path $kok 'Saved\Logs\temizlik.log') -Value $ozet -Encoding UTF8
