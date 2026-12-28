# Original two-colour screen prints for the district, drawn at print resolution.
Add-Type -AssemblyName System.Drawing
$root = Join-Path $PSScriptRoot '../../SourceAssets/GornPaint'
New-Item -ItemType Directory -Force $root | Out-Null
$ink = [Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(26,25,26))
$paper = [Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(215,211,194))
$seal = [Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(172,30,26))
$fontPath='C:/Program Files/Epic Games/UE_5.9/Engine/Content/Slate/Fonts/Roboto-Black.ttf'
$fonts=[Drawing.Text.PrivateFontCollection]::new()
$fonts.AddFontFile($fontPath)
function Write-PrintLine($words,$y,$size,$color) {
    $font=[Drawing.Font]::new($fonts.Families[0],[single]$size,[Drawing.FontStyle]::Regular,[Drawing.GraphicsUnit]::Pixel)
    $width=$g.MeasureString($words,$font).Width
    $g.DrawString($words,$font,$color,[single]((512-$width)/2),[single]$y)
    $font.Dispose()
}
foreach($id in 0..3) {
    $img=[Drawing.Bitmap]::new(512,1024)
    $g=[Drawing.Graphics]::FromImage($img)
    $g.SmoothingMode='AntiAlias'
    $g.TextRenderingHint='AntiAliasGridFit'
    $g.Clear($paper.Color)
    $g.FillRectangle($ink,0,0,512,84)
    Write-PrintLine 'Р Е С П У Б Л И К А    А Р Д Е Н' 24 24 $paper
    $g.FillRectangle($seal,34,105,444,8)
    $g.FillEllipse($seal,82,144,348,348)
    # Three municipal towers and the negative space of a keyhole
    foreach($x in 0..2) {
        $h=242-76*[Math]::Abs($x-1)
        $g.FillRectangle($ink,[int](135+83*$x),[int](427-$h),76,[int]$h)
    }
    $g.FillEllipse($paper,216,267,80,80)
    $g.FillPolygon($paper,[Drawing.Point[]]@([Drawing.Point]::new(256,278),[Drawing.Point]::new(222,427),[Drawing.Point]::new(290,427)))
    $g.FillRectangle($ink,97,426,318,12)
    $g.FillRectangle($ink,34,528,444,4)
    switch($id) {
        0 { $a='ОЖИДАНИЕ';$b='ПО ЗАПИСИ';$c='ТАЛОН НА ОЧЕРЕДЬ';$d='ТАКЖЕ ПО ЗАПИСИ' }
        1 { $a='ПРОСТОЙ';$b='ПО ПЛАНУ';$c='ОПОЗДАНИЕ НА ПРОСТОЙ';$d='СЧИТАЕТСЯ ПРОГУЛОМ' }
        2 { $a='СПРАВКА';$b='О СПРАВКЕ';$c='ЗАВЕРИТЬ В ОКНЕ  № 0';$d='ОКНО ЗАМУРОВАНО' }
        3 { $a='ВЫЕЗД';$b='ИЗ ГОРНА';$c='СНАЧАЛА ПОДТВЕРДИТЕ';$d='ФАКТ ПРИБЫТИЯ' }
    }
    Write-PrintLine $a 548 66 $ink
    Write-PrintLine $b 622 64 $ink
    Write-PrintLine $c 733 29 $ink
    Write-PrintLine $d 779 29 $seal
    $g.FillRectangle($ink,35,850,442,4)
    Write-PrintLine ('Г О Р Н     /     Ф О Р М А    0'+($id+1)) 882 23 $ink
    $g.FillRectangle($seal,0,972,512,52)
    $img.Save((Join-Path $root "T_Form$id.png"),[Drawing.Imaging.ImageFormat]::Png)
    $g.Dispose()
    $img.Dispose()
}
$fonts.Dispose()
$ink.Dispose()
$paper.Dispose()
$seal.Dispose()
