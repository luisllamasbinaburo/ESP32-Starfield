param([string]$Configuration = 'Release')
$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$build = Join-Path $PSScriptRoot 'build'
$frames = Join-Path $PSScriptRoot 'frames'
$images = Join-Path $repo 'docs/images'
cmake -S $PSScriptRoot -B $build
if ($LASTEXITCODE) { throw 'CMake configuration failed' }
cmake --build $build --config $Configuration --parallel 2
if ($LASTEXITCODE) { throw 'Simulator build failed' }
ctest --test-dir $build -C $Configuration --output-on-failure
if ($LASTEXITCODE) { throw 'Simulator tests failed' }
$executable = Join-Path $build "$Configuration/starfield_sim.exe"
if (!(Test-Path -LiteralPath $executable)) { $executable = Join-Path $build 'starfield_sim.exe' }
& $executable $frames
if ($LASTEXITCODE) { throw 'Frame generation failed' }
New-Item -ItemType Directory -Force $images | Out-Null
$names = @('BALANCED', 'COMBAT', 'CRUISE', 'ESCAPE', 'CUSTOM')
foreach ($name in $names + @('HERO')) {
    magick (Join-Path $frames "$name.ppm") -strip (Join-Path $images "$($name.ToLower()).png")
    if ($LASTEXITCODE) { throw "PNG conversion failed: $name" }
}
$gifArgs = @('-delay', '160') + @($names | ForEach-Object { Join-Path $frames "$_.ppm" }) + @('-strip', '-loop', '0', (Join-Path $images 'demo.gif'))
magick @gifArgs
if ($LASTEXITCODE) { throw 'GIF conversion failed' }
Write-Host "Generated demo.gif, hero.png and five state PNGs in $images"
