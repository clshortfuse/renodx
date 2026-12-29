$ErrorActionPreference = 'Stop'
$setup = Join-Path $PSScriptRoot 'setup-dev-env.ps1'
$bin = Join-Path ([IO.Path]::GetTempPath()) ('renodx-streamline-selection-' + [guid]::NewGuid())
$requests = [Collections.Generic.List[string]]::new()

# Exercise the missing-package path without downloading or installing anything.
function Invoke-WebRequest($Uri, $OutFile, [switch]$UseBasicParsing, $ErrorAction) {
  $requests.Add([string]$Uri)
  throw 'Download blocked by selection test'
}
function winget { throw 'Unexpected system package manager invocation' }

try {
  foreach ($mode in @('Preview', 'Update', 'Install')) {
    $options = @{ Bin = $bin; Tools = 'streamline' }
    if ($mode -ne 'Preview') { $options[$mode] = $true }
    $requests.Clear()
    $output = (& $setup @options 6>&1 | Out-String)
    $exitCode = $LASTEXITCODE
    if ($output -match 'ReShade|Windows SDK|fxc\.exe' -or $output -notmatch 'Streamline') {
      throw "${mode}: unexpected setup status: $output"
    }
    if ($mode -eq 'Preview') {
      if ($exitCode -ne 0 -or $requests.Count -ne 0 -or (Test-Path $bin)) { throw 'Preview performed setup work or failed' }
    } elseif ($exitCode -ne 1 -or $requests.Count -ne 1 -or $requests[0] -notlike 'https://github.com/NVIDIA-RTX/Streamline/releases/download/*') {
      throw "${mode}: expected only a failed Streamline download, got exit $exitCode and requests: $requests"
    }
  }
} finally {
  if (Test-Path $bin) { [IO.Directory]::Delete($bin) }
}
