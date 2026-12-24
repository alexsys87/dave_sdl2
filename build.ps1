#requires -Version 5.1
<#
.SYNOPSIS
  One-script build of Dangerous Dave in the Haunted Mansion (native C11 + SDL2)
  into ONE statically linked Windows exe.

.DESCRIPTION
  Steps performed by this script:
    1. Makes sure the portable build kit is present. On the first run it is
       downloaded (about 290 MB) into %LOCALAPPDATA%\sdl2-win-kit (or -KitDir /
       $env:SDL2_KIT_DIR):
         mingw64\bin\x86_64-w64-mingw32-gcc.exe     winlibs GCC 16.2.0 (x86_64, UCRT, posix-seh)
         SDL2-2.32.10\x86_64-w64-mingw32\{include,lib}  official SDL2 2.32.10 (MinGW devel)
       Nothing is installed system-wide and no administrator rights are needed.
    2. Compiles every src\*.c (including the generated embedded game data) with
       -std=c11 -Wall -Wextra -O2 and embeds the application icon from src\dave.rc.
    3. Links dist\dave.exe (GUI subsystem, static SDL2, no SDL2.dll) and verifies
       that only system DLLs are imported.
    4. Runs the built-in smoke test (headless render of level 1); disable with -NoSmokeTest.

  Output: dist\dave.exe

.PARAMETER OutFile
  Write the exe somewhere else than dist\dave.exe.

.PARAMETER Console
  Link a console-subsystem exe (stdout/stderr visible; handy for debugging).

.PARAMETER NoSmokeTest
  Skip the automatic smoke test (saves a couple of seconds).

.PARAMETER SmokeTimeoutSec
  Smoke test timeout in seconds. Default: 30.

.PARAMETER DebugBuild
  -O0 -g, no -s / --gc-sections (for gdb debugging).

.PARAMETER KitDir
  Where the portable toolchain lives. Default: $env:SDL2_KIT_DIR or
  %LOCALAPPDATA%\sdl2-win-kit. Created automatically when missing.

.PARAMETER ForceSetup
  Re-download and replace the toolchain even if it is already installed.

.EXAMPLE
  powershell -NoProfile -ExecutionPolicy Bypass -File build.ps1

.EXAMPLE
  powershell -NoProfile -ExecutionPolicy Bypass -File build.ps1 -Console -DebugBuild -OutFile C:\temp\dave-debug.exe
#>
[CmdletBinding()]
param(
    [string]$OutFile = "",
    [switch]$Console,
    [switch]$NoSmokeTest,
    [int]$SmokeTimeoutSec = 30,
    [switch]$DebugBuild,
    [string]$KitDir = "",
    [switch]$ForceSetup
)

$ErrorActionPreference = 'Stop'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

# Pinned toolchain versions and their official GitHub release downloads.
$Sdl2Version = '2.32.10'
$Sdl2Url     = "https://github.com/libsdl-org/SDL/releases/download/release-$Sdl2Version/SDL2-devel-$Sdl2Version-mingw.zip"
$WinlibsUrl  = 'https://github.com/brechtsanders/winlibs_mingw/releases/download/16.2.0posix-23.1.3-14.0.0-ucrt-r3/winlibs-x86_64-posix-seh-gcc-16.2.0-mingw-w64ucrt-14.0.0-r3.zip'

$ProjectDir = $PSScriptRoot
if (-not $KitDir) {
    if ($env:SDL2_KIT_DIR) { $KitDir = $env:SDL2_KIT_DIR } else { $KitDir = Join-Path $env:LOCALAPPDATA 'sdl2-win-kit' }
}
$KitDir = [IO.Path]::GetFullPath($KitDir)

# --------------------------------------------------------------------------- #
# Portable toolchain: check / download
# --------------------------------------------------------------------------- #

function Find-Sdl2Root([string]$Kit) {
    if (-not (Test-Path $Kit)) { return $null }
    $dirs = Get-ChildItem -Path $Kit -Directory -Filter 'SDL2-*' -ErrorAction SilentlyContinue | Sort-Object Name -Descending
    foreach ($d in $dirs) {
        $lib = Join-Path $d.FullName 'x86_64-w64-mingw32\lib'
        if ((Test-Path (Join-Path $lib 'libSDL2.a')) -and (Test-Path (Join-Path $lib 'libSDL2main.a'))) { return $d.FullName }
    }
    return $null
}

function Test-Kit([string]$Kit) {
    $g = Join-Path $Kit 'mingw64\bin\x86_64-w64-mingw32-gcc.exe'
    $w = Join-Path $Kit 'mingw64\bin\windres.exe'
    if (-not (Test-Path $g)) { return $false }
    if (-not (Test-Path $w)) { return $false }
    if (-not (Find-Sdl2Root $Kit)) { return $false }
    return $true
}

function Get-RemoteFile([string]$Url, [string]$Dest) {
    $parent = Split-Path -Parent $Dest
    if (-not (Test-Path $parent)) { New-Item -ItemType Directory -Force -Path $parent | Out-Null }
    $part = "$Dest.part"
    if (Test-Path $part) { Remove-Item -Force $part }
    Write-Host "  DL   $Url"
    $curl = Get-Command curl.exe -ErrorAction SilentlyContinue
    if ($curl) {
        & $curl.Source -L --fail --retry 3 --connect-timeout 30 -sS -o $part $Url
        if ($LASTEXITCODE -ne 0) { throw "Download failed (curl exit $LASTEXITCODE): $Url" }
    } else {
        Invoke-WebRequest -Uri $Url -OutFile $part -UseBasicParsing
    }
    Move-Item -Force $part $Dest
    $size = [math]::Round((Get-Item $Dest).Length / 1MB, 1)
    Write-Host "       downloaded $size MB"
}

function Expand-ZipArchive([string]$Zip, [string]$Dest) {
    if (-not (Test-Path $Dest)) { New-Item -ItemType Directory -Force -Path $Dest | Out-Null }
    $tar = Get-Command tar.exe -ErrorAction SilentlyContinue
    if ($tar) {
        & $tar.Source -xf $Zip -C $Dest
        if ($LASTEXITCODE -ne 0) { throw "Extraction failed (tar exit $LASTEXITCODE): $Zip" }
    } else {
        Expand-Archive -Path $Zip -DestinationPath $Dest -Force
    }
}

function Install-Kit([string]$Kit) {
    $gcc     = Join-Path $Kit 'mingw64\bin\x86_64-w64-mingw32-gcc.exe'
    $objdump = Join-Path $Kit 'mingw64\bin\objdump.exe'
    $sdlLib  = Join-Path $Kit "SDL2-$Sdl2Version\x86_64-w64-mingw32\lib"
    $sdlInc  = Join-Path $Kit "SDL2-$Sdl2Version\x86_64-w64-mingw32\include"

    $needMingw = $ForceSetup -or -not (Test-Path $gcc) -or -not (Test-Path $objdump)
    $needSdl2  = $ForceSetup -or -not (Test-Path (Join-Path $sdlLib 'libSDL2.a')) -or
                 -not (Test-Path (Join-Path $sdlLib 'libSDL2main.a')) -or -not (Test-Path (Join-Path $sdlInc 'SDL2\SDL.h'))
    if (-not $needMingw -and -not $needSdl2) { return }

    Write-Host "==> Portable toolchain not found in $Kit"
    Write-Host "    First run downloads MinGW-w64 GCC + SDL2 (~290 MB, internet needed, no admin rights)."
    if (-not (Test-Path $Kit)) { New-Item -ItemType Directory -Force -Path $Kit | Out-Null }
    $stage = Join-Path $Kit '_stage'
    $dl    = Join-Path $Kit '_download'
    if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
    if (Test-Path $dl)    { Remove-Item -Recurse -Force $dl }
    New-Item -ItemType Directory -Force -Path $stage | Out-Null
    New-Item -ItemType Directory -Force -Path $dl | Out-Null

    try {
        if ($needMingw) {
            $zip = Join-Path $dl 'winlibs-ucrt.zip'
            Get-RemoteFile -Url $WinlibsUrl -Dest $zip
            Write-Host "       extracting MinGW-w64 ..."
            Expand-ZipArchive -Zip $zip -Dest $stage
            $newMingw = Join-Path $stage 'mingw64'
            if (-not (Test-Path (Join-Path $newMingw 'bin\x86_64-w64-mingw32-gcc.exe'))) {
                throw "Unexpected winlibs archive layout: mingw64\bin\x86_64-w64-mingw32-gcc.exe not found"
            }
            $target = Join-Path $Kit 'mingw64'
            if (Test-Path $target) { Remove-Item -Recurse -Force $target }
            Move-Item -Path $newMingw -Destination $target
            Remove-Item -Force $zip
        }
        if ($needSdl2) {
            $zip = Join-Path $dl 'sdl2-mingw.zip'
            Get-RemoteFile -Url $Sdl2Url -Dest $zip
            Write-Host "       extracting SDL2 ..."
            Expand-ZipArchive -Zip $zip -Dest $stage
            $newSdl = Join-Path $stage "SDL2-$Sdl2Version"
            if (-not (Test-Path (Join-Path $newSdl 'x86_64-w64-mingw32\lib\libSDL2.a'))) {
                throw "Unexpected SDL2 archive layout: SDL2-$Sdl2Version\x86_64-w64-mingw32\lib\libSDL2.a not found"
            }
            $target = Join-Path $Kit "SDL2-$Sdl2Version"
            if (Test-Path $target) { Remove-Item -Recurse -Force $target }
            Move-Item -Path $newSdl -Destination $target
            Remove-Item -Force $zip
        }
    } finally {
        if (Test-Path $stage) { Remove-Item -Recurse -Force $stage -ErrorAction SilentlyContinue }
        if (Test-Path $dl)    { Remove-Item -Recurse -Force $dl -ErrorAction SilentlyContinue }
    }
    if (-not (Test-Kit $Kit)) { throw "Build kit is still incomplete after setup: $Kit" }
    Write-Host "    toolchain installed: $Kit"
}

function Invoke-Link([string]$ExePath, [bool]$Gui) {
    # Library order matters: -lmingw32, then static SDL2main + SDL2, then SDL2's system deps.
    $flags = @('-static', '-static-libgcc')
    if (-not $DebugBuild) { $flags += @('-Wl,--gc-sections', '-Wl,-s') }
    if ($Gui) { $flags += '-mwindows' }
    $linkArgs = @($script:objs) + @('-o', $ExePath, '-lmingw32', $script:sdlMainA, $script:sdlA, '-lm') + $script:deps + $flags
    & $script:gcc @linkArgs
    if ($LASTEXITCODE -ne 0) { throw "Linking failed: $ExePath" }
}

try {
    if (-not (Test-Path -LiteralPath $ProjectDir)) { throw "Project directory not found: $ProjectDir" }
    $ProjectDir = (Resolve-Path -LiteralPath $ProjectDir).Path

    # --- 1. Portable toolchain (auto-download on first run) ---
    if ($ForceSetup -or -not (Test-Kit $KitDir)) {
        Install-Kit $KitDir
    }
    $gccBin  = Join-Path $KitDir 'mingw64\bin'
    $script:gcc = Join-Path $gccBin 'x86_64-w64-mingw32-gcc.exe'
    $script:windres = Join-Path $gccBin 'windres.exe'
    $objdump = Join-Path $gccBin 'objdump.exe'
    $sdlRoot = Find-Sdl2Root $KitDir
    $sdlInc  = Join-Path $sdlRoot 'x86_64-w64-mingw32\include'
    $sdlLib  = Join-Path $sdlRoot 'x86_64-w64-mingw32\lib'
    $script:sdlA     = Join-Path $sdlLib 'libSDL2.a'
    $script:sdlMainA = Join-Path $sdlLib 'libSDL2main.a'
    $script:deps = @('-ldinput8', '-ldxguid', '-ldxerr8', '-luser32', '-lgdi32', '-lwinmm', '-limm32',
                     '-lole32', '-loleaut32', '-lshell32', '-lsetupapi', '-lversion', '-luuid')

    # --- 2. Collect and compile sources ---
    $srcRoot = Join-Path $ProjectDir 'src'
    if (-not (Test-Path $srcRoot)) { throw "Source folder not found: $srcRoot" }
    $sources = @(Get-ChildItem -LiteralPath $srcRoot -Recurse -Filter '*.c' -File | Sort-Object FullName)
    if ($sources.Count -eq 0) { throw "No .c source files found under $srcRoot" }

    $buildDir = Join-Path $ProjectDir 'build'
    $objDir   = Join-Path $buildDir 'obj'
    if (Test-Path $objDir) { Remove-Item -Recurse -Force $objDir }
    New-Item -ItemType Directory -Force -Path $objDir | Out-Null

    $cflags = @('-std=c11', '-Wall', '-Wextra', '-ffunction-sections', '-fdata-sections',
                "-I$sdlInc", "-I$srcRoot", "-I$srcRoot\generated")
    if ($DebugBuild) { $cflags += @('-O0', '-g') } else { $cflags += '-O2' }

    $script:objs = @()
    $idx = 0
    foreach ($s in $sources) {
        $idx++
        $rel = $s.FullName
        if ($rel.StartsWith($ProjectDir, [StringComparison]::OrdinalIgnoreCase)) { $rel = $rel.Substring($ProjectDir.Length).TrimStart('\') }
        $obj = Join-Path $objDir ("{0:d3}_{1}.o" -f $idx, $s.BaseName)
        Write-Host "  CC   $rel"
        & $script:gcc @cflags @('-c', $s.FullName, '-o', $obj)
        if ($LASTEXITCODE -ne 0) { throw "Compilation failed: $($s.FullName)" }
        $script:objs += $obj
    }

    # Windows resource: application icon (Dave's red cap).
    $rcFile = Join-Path $srcRoot 'dave.rc'
    if (Test-Path -LiteralPath $rcFile) {
        $resObj = Join-Path $objDir 'dave.res.o'
        Write-Host "  RC   src\dave.rc (application icon)"
        & $script:windres '--include-dir' (Join-Path $ProjectDir 'assets') '-i' $rcFile '-o' $resObj '-O' 'coff'
        if ($LASTEXITCODE -ne 0) { throw "Resource compilation failed: $rcFile" }
        $script:objs += $resObj
    }

    # --- 3. Link ---
    $distDir = Join-Path $ProjectDir 'dist'
    if (-not (Test-Path $distDir)) { New-Item -ItemType Directory -Force -Path $distDir | Out-Null }
    if ($OutFile) {
        $exePath = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutFile)
        $parent = Split-Path -Parent $exePath
        if ($parent -and -not (Test-Path $parent)) { New-Item -ItemType Directory -Force -Path $parent | Out-Null }
    } else {
        $exePath = Join-Path $distDir 'dave.exe'
    }

    if ($Console) {
        Write-Host "==> Linking (console subsystem): $exePath"
        Invoke-Link $exePath $false
    } else {
        Write-Host "==> Linking (GUI subsystem, static SDL2): $exePath"
        Invoke-Link $exePath $true
    }

    # Verify that no non-system DLLs are imported.
    $imports = @()
    if (Test-Path $objdump) {
        $dump = & $objdump -p $exePath
        foreach ($line in $dump) {
            if ($line -match 'DLL Name:\s*(\S+)') { $imports += $Matches[1] }
        }
        $bad = @($imports | Where-Object { $_ -match '(?i)sdl|libgcc|libstdc|libwinpthread' })
        if ($bad.Count -gt 0) { throw "Executable is not statically linked (imports: $($bad -join ', '))" }
    }

    # --- 4. Smoke test (console copy + --smoke-test), on by default ---
    if (-not $NoSmokeTest) {
        if ($Console) {
            $consoleExe = $exePath
        } else {
            $consoleExe = Join-Path $buildDir 'dave-console.exe'
            Write-Host "==> Linking console copy for smoke test: $consoleExe"
            Invoke-Link $consoleExe $false
        }
        $so = Join-Path $buildDir 'smoke-stdout.txt'
        $se = Join-Path $buildDir 'smoke-stderr.txt'
        if (Test-Path $so) { Remove-Item -Force $so }
        if (Test-Path $se) { Remove-Item -Force $se }

        Write-Host "==> Smoke test: $consoleExe --smoke-test (timeout ${SmokeTimeoutSec}s)"
        $p = Start-Process -FilePath $consoleExe -ArgumentList '--smoke-test' -PassThru -NoNewWindow -RedirectStandardOutput $so -RedirectStandardError $se
        try { $null = $p.Handle } catch { }
        $finished = $p.WaitForExit($SmokeTimeoutSec * 1000)
        if (-not $finished) {
            try { $p.Kill() } catch { }
            throw "Smoke test timed out after ${SmokeTimeoutSec}s"
        }
        if (Test-Path $so) {
            $outText = Get-Content -Raw $so
            if ($outText) { Write-Host $outText.TrimEnd() }
        }
        if (Test-Path $se) {
            $errText = Get-Content -Raw $se
            if ($errText) { Write-Host $errText.TrimEnd() -ForegroundColor Yellow }
        }
        if ($p.ExitCode -ne 0) { throw "Smoke test failed with exit code $($p.ExitCode)" }
    }

    $sizeKb = [math]::Round((Get-Item $exePath).Length / 1KB, 0)
    Write-Host ""
    Write-Host "==> BUILD OK"
    Write-Host "  EXE    : $exePath"
    Write-Host "  Size   : $sizeKb KB"
    if ($imports.Count -gt 0) { Write-Host "  DLLs   : $($imports -join ', ')" }
    if (-not $NoSmokeTest) { Write-Host "  Smoke  : passed" }
    exit 0
} catch {
    Write-Host ""
    Write-Host "BUILD FAILED: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
