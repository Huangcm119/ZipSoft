# Render original multi-resolution app artwork using Windows GDI+.
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$sizes = @(16,20,24,32,40,48,64,96,128,256)
$file = [IO.BinaryWriter]::new([IO.File]::Create((Join-Path $PSScriptRoot 'zipsoft.ico')))
$file.Write([ushort]0)
$file.Write([ushort]1)
$file.Write([ushort]$sizes.Count)
$offset = 6 + 16*$sizes.Count
$images = [Collections.Generic.List[byte[]]]::new()
function Paint-Box($brush,$left,$top,$width,$height,$r) {
    $p = [Drawing.Drawing2D.GraphicsPath]::new()
    $d = 2*$r
    $p.AddArc($left,$top,$d,$d,180,90)
    $p.AddArc(($left+$width-$d),$top,$d,$d,270,90)
    $p.AddArc(($left+$width-$d),($top+$height-$d),$d,$d,0,90)
    $p.AddArc($left,($top+$height-$d),$d,$d,90,90)
    $p.CloseFigure()
    $g.FillPath($brush,$p)
    $p.Dispose()
}
function Make-Brush([string]$hex) { [Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml($hex)) }
$base=[Drawing.Drawing2D.LinearGradientBrush]::new([Drawing.Point]::new(30,20),[Drawing.Point]::new(214,222),[Drawing.ColorTranslator]::FromHtml('#36AAFF'),[Drawing.ColorTranslator]::FromHtml('#1353CB'))
$dark=Make-Brush '#0A419E'
$accent=Make-Brush '#FFBD34'
$light=Make-Brush '#EBF8FF'
foreach($s in $sizes){
    $b=[Drawing.Bitmap]::new($s,$s)
    $g=[Drawing.Graphics]::FromImage($b)
    $g.SmoothingMode='AntiAlias'
    $g.ScaleTransform(($s/256.0),($s/256.0))
    Paint-Box $dark 10 20 236 224 48
    Paint-Box $base 10 10 236 224 48
    $g.FillRectangle($dark,99,10,58,130)
    foreach($i in 0..5){$g.FillRectangle($light,(102 + ($i%2)*18),(10+$i*17),34,12)}
    Paint-Box $dark 78 112 100 89 22
    Paint-Box $accent 78 106 100 89 22
    Paint-Box $dark 101 150 54 24 9
    $g.Dispose()
    $m=[IO.MemoryStream]::new()
    $b.Save($m,[Drawing.Imaging.ImageFormat]::Png)
    $b.Dispose()
    $images.Add($m.ToArray())
    $file.Write([byte]($s%256));$file.Write([byte]($s%256))
    $file.Write([ushort]0);$file.Write([ushort]1);$file.Write([ushort]32)
    $file.Write([uint32]$m.Length);$file.Write([uint32]$offset)
    $offset+=$m.Length
    $m.Dispose()
}
foreach($image in $images){$file.Write($image)}
$file.Dispose()
$base.Dispose();$dark.Dispose();$light.Dispose();$accent.Dispose()
