# Regenerates src/net/webpage.h from web/index.html.
# Run from anywhere:  powershell -ExecutionPolicy Bypass -File tools\make_webpage.ps1
# Then Compile + Run as usual. Edit web/index.html, never webpage.h.

$root = Split-Path -Parent $PSScriptRoot
$src  = Join-Path $root 'web\index.html'
$dst  = Join-Path $root 'src\net\webpage.h'

$html = [System.IO.File]::ReadAllText($src, [System.Text.Encoding]::UTF8)

# The raw string ends at the first )html" so the page must not contain it.
if ($html.Contains(')html"')) { throw 'index.html contains )html" which would end the raw string early' }

$bytes = [System.Text.Encoding]::UTF8.GetByteCount($html)

$out = @"
// GENERATED from web/index.html by tools/make_webpage.ps1. Do not edit by hand.
// $bytes bytes. httpserver.cpp sends it in chunks as the phone ACKs, so it
// can be bigger than TCP_SND_BUF, but every byte costs flash and load time.
#pragma once

static const char WEB_PAGE[] = R"html($html)html";
"@

# UTF-8 without BOM, so the compiler sees plain bytes
[System.IO.File]::WriteAllText($dst, $out, (New-Object System.Text.UTF8Encoding $false))
Write-Host "Wrote $dst ($bytes bytes of HTML)"
if ($bytes -gt 40000) { Write-Warning 'Page is over 40 KB: it will load slowly on the Pico.' }
