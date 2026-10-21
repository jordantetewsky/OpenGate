function Build-UnboundIcons {
    param([string]$repoRoot)
    $Source = Join-Path $repoRoot 'src\assets\opengate-symbol.svg'
    $Destination = Join-Path $repoRoot 'src\assets'
    $Icon = Join-Path $repoRoot 'src\platforms\windows\resources\opengate.ico'
    Add-Type -AssemblyName System.Drawing
    [xml]$svg = Get-Content -LiteralPath $Source -Raw
    $group = $svg.DocumentElement.g
    $color = [Drawing.ColorTranslator]::FromHtml($group.fill)
    $paths = @()
    try {
        # The master uses M/L/Q/C/Z only. Reject unsupported geometry rather than
        # silently building a different icon; no SVG runtime dependency is added.
        foreach ($element in $group.path) {
            $path = [Drawing.Drawing2D.GraphicsPath]::new([Drawing.Drawing2D.FillMode]::Alternate)
            $paths += $path
            $tokens = @([regex]::Matches($element.d, '[A-Za-z]|[-+]?(?:\d*\.)?\d+') | ForEach-Object { $_.Value })
            $x = [float]0; $y = [float]0; $i = 0
            while ($i -lt $tokens.Count) {
                $command = $tokens[$i++]
                if ($command -eq 'Z') { $path.CloseFigure(); continue }
                $count = switch ($command) { 'M' {2} 'L' {2} 'Q' {4} 'C' {6} default { throw "Unsupported SVG command: $command" } }
                $values = @()
                for ($j=0; $j -lt $count; $j++) {
                    $values += [float]::Parse($tokens[$i++], [Globalization.CultureInfo]::InvariantCulture)
                }
                if ($command -eq 'M') { $path.StartFigure() }
                elseif ($command -eq 'L') { $path.AddLine($x,$y,$values[0],$values[1]) }
                elseif ($command -eq 'C') { $path.AddBezier($x,$y,$values[0],$values[1],$values[2],$values[3],$values[4],$values[5]) }
                else {
                    # Convert the quadratic curve to the equivalent cubic.
                    $path.AddBezier($x,$y,($x+2*($values[0]-$x)/3),($y+2*($values[1]-$y)/3),
                        ($values[2]+2*($values[0]-$values[2])/3),($values[3]+2*($values[1]-$values[3])/3),$values[2],$values[3])
                }
                $x=$values[$count-2]; $y=$values[$count-1]
            }
        }
        $sizes = @(16,20,24,32,40,48,64,96,128,256)
        $frames = @()
        foreach ($size in $sizes) {
            $bitmap = [Drawing.Bitmap]::new($size,$size,[Drawing.Imaging.PixelFormat]::Format32bppArgb)
            $draw = [Drawing.Graphics]::FromImage($bitmap)
            $brush = [Drawing.SolidBrush]::new($color)
            $stream = [IO.MemoryStream]::new()
            try {
                $draw.Clear([Drawing.Color]::Transparent)
                $draw.SmoothingMode = [Drawing.Drawing2D.SmoothingMode]::AntiAlias
                $draw.PixelOffsetMode = [Drawing.Drawing2D.PixelOffsetMode]::Half
                $scale = $size / 20.0
                for ($index=0; $index -lt $paths.Count; $index++) {
                    # Render OpenGate's geometry directly. The old per-rectangle
                    # knot alignment encoded Unbound's distinct symbol artwork.
                    $renderPath = [Drawing.Drawing2D.GraphicsPath]$paths[$index].Clone()
                    $transform = [Drawing.Drawing2D.Matrix]::new()
                    try {
                        $transform.Scale([float]$scale,[float]$scale)
                        $renderPath.Transform($transform)
                    } finally { $transform.Dispose() }
                    try { $draw.FillPath($brush,$renderPath) } finally { $renderPath.Dispose() }
                }
                $bitmap.Save($stream,[Drawing.Imaging.ImageFormat]::Png)
                $bytes = $stream.ToArray()
                [IO.File]::WriteAllBytes((Join-Path $Destination "opengate-$size.png"),$bytes)
                $frames += ,$bytes
            } finally {
                $stream.Dispose(); $brush.Dispose(); $draw.Dispose(); $bitmap.Dispose()
            }
        }
        # Modern Windows ICO: PNG-compressed 32-bit RGBA frames, 256 encoded as 0.
        $output = [IO.File]::Create($Icon)
        $writer = [IO.BinaryWriter]::new($output)
        try {
            $writer.Write([uint16]0); $writer.Write([uint16]1); $writer.Write([uint16]$sizes.Count)
            $offset = 6 + 16*$sizes.Count
            for ($i=0; $i -lt $sizes.Count; $i++) {
                $dimension = if ($sizes[$i] -eq 256) { 0 } else { $sizes[$i] }
                $writer.Write([byte]$dimension); $writer.Write([byte]$dimension)
                $writer.Write([byte]0); $writer.Write([byte]0)
                $writer.Write([uint16]1); $writer.Write([uint16]32)
                $writer.Write([uint32]$frames[$i].Length); $writer.Write([uint32]$offset)
                $offset += $frames[$i].Length
            }
            foreach ($frame in $frames) { $writer.Write([byte[]]$frame) }
        } finally { $writer.Dispose(); $output.Dispose() }
        Write-Host "Created symbol PNG variants in $Destination and Windows icon at $Icon"
    } finally { foreach ($path in $paths) { $path.Dispose() } }
}
