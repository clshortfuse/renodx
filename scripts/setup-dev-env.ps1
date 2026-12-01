<#
.SYNOPSIS
  Prepare a developer environment for RenoDX on Windows.

.DESCRIPTION
  Creates a local `bin` folder and downloads commonly required shader tool binaries
  (example: the DirectX Shader Compiler package with dxc.exe/dxcompiler.dll,
  and Slang) into it if they're missing. Installs versioned NVIDIA Streamline
  development/production runtime sets without replacing root DLLs or game links.
  Checks for the Windows 10/11 SDK and can optionally install it via winget.

.PARAMETER Install
    When specified, the script will perform installs (including attempting to install the Windows 10/11 SDK via winget when necessary).

.PARAMETER Update
    Re-runs version-aware install checks and updates managed tools when the configured package is newer than the installed one.
    Newer local installs are left in place.

.PARAMETER Tools
  Limits setup and status checks to the selected managed tools. The default is all managed tools.
  Use 'streamline' to provision/check the pinned NVIDIA SDK runtime sets.

.EXAMPLE
    .\setup-dev-env.ps1 -Install

#>

param(
  [string]$Bin,
  [switch]$Install,
  [switch]$Update,
  [ValidateSet('dxc', 'slang', 'glslang', 'spirv-tools', '3dmigoto', 'streamline')]
  [string[]]$Tools = @('dxc', 'slang', 'glslang', 'spirv-tools', '3dmigoto', 'streamline')
)

Set-StrictMode -Version Latest

function Write-Info($m) { Write-Host "[INFO] $m" -ForegroundColor Cyan }
function Write-Warn($m) { Write-Host "[WARN] $m" -ForegroundColor Yellow }
function Write-Err($m) { Write-Host "[ERROR] $m" -ForegroundColor Red }

# determine whether the script should actually perform installs/updates
$doAction = $Install -or $Update
$isDryRun = -not $doAction

# Do not change the caller's current working directory. Determine the bin directory as:
# - if --Bin was provided, use that (resolve relative to caller cwd if needed)
# - otherwise default to the current working directory + 'bin'
if ($PSBoundParameters.ContainsKey('Bin') -and $Bin -and $Bin.Trim().Length -gt 0) {
  try {
    $resolved = Resolve-Path -Path $Bin -ErrorAction SilentlyContinue
    if ($resolved) { $binDir = $resolved.ProviderPath } else { $binDir = Join-Path (Get-Location).Path $Bin }
  } catch { $binDir = Join-Path (Get-Location).Path $Bin }
} else {
  $binDir = Join-Path (Get-Location).Path 'bin'
}

# Helper/module and path variables (no action at top-level)
$modulePath = Join-Path $PSScriptRoot 'helper-module.psm1'
# Normalize bin path to an absolute path (variable setup only)
$binDir = [System.IO.Path]::GetFullPath($binDir)

$toolVersionsPath = Join-Path (Split-Path $PSScriptRoot -Parent) 'cmake\tool-versions.cmake'
if (-not (Test-Path $toolVersionsPath)) {
  throw "CMake tool version manifest not found: $toolVersionsPath"
}
if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
  throw 'CMake is required to read the managed tool versions.'
}

$toolVersionOutput = @(& cmake -P $toolVersionsPath 2>&1)
if ($LASTEXITCODE -ne 0) {
  throw "CMake failed to read the managed tool versions: $($toolVersionOutput -join [Environment]::NewLine)"
}

$toolVersions = @{}
foreach ($line in $toolVersionOutput) {
  if ($line.ToString().Trim() -match '^(RENODX_[A-Z0-9_]+)=(.+)$') {
    $toolVersions[$Matches[1]] = $Matches[2]
  }
}

foreach ($name in @('DXC', 'SLANG', 'GLSLANG', 'SPIRV_TOOLS', 'THREEDMIGOTO', 'STREAMLINE')) {
  if (-not $toolVersions.ContainsKey("RENODX_${name}_MIN_VERSION")) {
    throw "CMake did not export RENODX_${name}_MIN_VERSION from $toolVersionsPath"
  }
}

$script:DXC_VERSION = $toolVersions['RENODX_DXC_MIN_VERSION']
$script:SLANG_VERSION = $toolVersions['RENODX_SLANG_MIN_VERSION']
$script:GLSLANG_VERSION = $toolVersions['RENODX_GLSLANG_MIN_VERSION']
$script:THREEDMIGOTO_VERSION = $toolVersions['RENODX_THREEDMIGOTO_MIN_VERSION']
$script:STREAMLINE_VERSION = $toolVersions['RENODX_STREAMLINE_MIN_VERSION']
$selectedTools = @($Tools | ForEach-Object { $_.ToLowerInvariant() } | Select-Object -Unique)

$script:ResolvedToolDownloads = @{}

$toolDefinitions = @{
  'dxc' = @{
    ProductName    = 'DirectX Shader Compiler'
    DesiredVersion = $script:DXC_VERSION
    ReleaseRepo    = 'microsoft/DirectXShaderCompiler'
    ReleaseTag     = "v$($script:DXC_VERSION)"
    AssetPattern   = '^dxc_\d{4}_\d{2}_\d{2}\.zip$'
    ExpectedFiles  = @('dxc.exe', 'dxcompiler.dll', 'x86\dxcompiler.dll')
    PrimaryFile    = 'dxc.exe'
    VersionCommand = @('--version')
    VersionPattern = 'dxcompiler\.dll:.*-\s+([0-9]+(?:\.[0-9]+){2,3})'
  }
  'slang' = @{
    ProductName    = 'Slang'
    DesiredVersion = $script:SLANG_VERSION
    Url            = "https://github.com/shader-slang/slang/releases/download/v$($script:SLANG_VERSION)/slang-$($script:SLANG_VERSION)-windows-x86_64.zip"
    ExpectedFiles  = @('slangc.exe')
    PrimaryFile    = 'slangc.exe'
    VersionCommand = @('-version')
    VersionPattern = '([0-9]+(?:\.[0-9]+){2,3})'
  }
  'glslang' = @{
    ProductName    = 'glslang'
    DesiredVersion = $script:GLSLANG_VERSION
    Url            = "https://github.com/KhronosGroup/glslang/releases/download/$($script:GLSLANG_VERSION)/glslang-$($script:GLSLANG_VERSION)-windows-x86_64-release.zip"
    ExpectedFiles  = @('glslang.exe')
    PrimaryFile    = 'glslang.exe'
    VersionCommand = @('--version')
    VersionPattern = 'Glslang Version:\s+\d+:([0-9]+(?:\.[0-9]+){2,3})'
  }
  'spirv-tools' = @{
    ProductName    = 'SPIRV-Tools (clshortfuse unofficial build)'
    DesiredVersion = $toolVersions['RENODX_SPIRV_TOOLS_MIN_VERSION']
    Url            = "https://github.com/clshortfuse/SPIRV-Tools/releases/download/v$($toolVersions['RENODX_SPIRV_TOOLS_MIN_VERSION'])/SPIRV-Tools-windows-x64.zip"
    ArchiveName    = "SPIRV-Tools-v$($toolVersions['RENODX_SPIRV_TOOLS_MIN_VERSION'])-windows-x64.zip"
    ExpectedFiles  = @('spirv-as.exe', 'spirv-val.exe', 'spirv-dis.exe', 'spirv-tools\LICENSE', 'spirv-tools\BUILD-INFO.txt')
    PrimaryFile    = 'spirv-as.exe'
    VersionCommand = @('--version')
    VersionPattern = 'SPIRV-Tools v([0-9]+\.[0-9]+)'
  }
  '3dmigoto' = @{
    ProductName    = '3Dmigoto cmd_Decompiler'
    DesiredVersion = $script:THREEDMIGOTO_VERSION
    Url            = "https://github.com/bo3b/3Dmigoto/releases/download/$($script:THREEDMIGOTO_VERSION)/cmd_Decompiler-$($script:THREEDMIGOTO_VERSION).zip"
    ExpectedFiles  = @('cmd_Decompiler.exe')
    PrimaryFile    = 'cmd_Decompiler.exe'
    VersionCommand = @('--version')
    VersionPattern = '([0-9]+(?:\.[0-9]+){2,3})'
  }
  'streamline' = @{
    ProductName    = 'NVIDIA Streamline SDK (development/production runtimes)'
    DesiredVersion = $script:STREAMLINE_VERSION
    Url            = "https://github.com/NVIDIA-RTX/Streamline/releases/download/v$($script:STREAMLINE_VERSION)/streamline-sdk-v$($script:STREAMLINE_VERSION).zip"
    PrimaryFile    = "streamline\$($script:STREAMLINE_VERSION)\manifest.json"
    ExpectedFiles  = @("streamline\$($script:STREAMLINE_VERSION)\manifest.json") + @(
      foreach ($variant in @('development', 'production')) {
        foreach ($file in @('sl.interposer.dll', 'sl.common.dll', 'sl.dlss.dll', 'sl.dlss_g.dll', 'sl.reflex.dll', 'sl.pcl.dll', 'nvngx_dlss.dll', 'nvngx_dlssg.dll')) {
          "streamline\$($script:STREAMLINE_VERSION)\$variant\$file"
        }
      }
    )
  }
}

function Import-HelperModule {
  if (Test-Path $modulePath) {
    Import-Module $modulePath -Force
  } else {
    Write-Warn "Helper module not found: $modulePath. SDK path helper will not be available."
  }
}

function Initialize-BinDir {
  if (-not (Test-Path $binDir)) {
    if (-not $isDryRun) {
      New-Item -Path $binDir -ItemType Directory | Out-Null
    }
  }
}

function Get-ToolDefinition {
  param([string]$Name)

  if (-not $toolDefinitions.ContainsKey($Name)) { return $null }

  return $toolDefinitions[$Name]
}

function Get-GitHubReleaseAssetDownloadInfo {
  param(
    [string]$Repo,
    [string]$Tag,
    [string]$AssetPattern
  )

  $cacheKey = "$Repo|$Tag|$AssetPattern"
  if ($script:ResolvedToolDownloads.ContainsKey($cacheKey)) {
    return $script:ResolvedToolDownloads[$cacheKey]
  }

  $headers = @{
    'User-Agent' = 'renodx-setup'
    'Accept' = 'application/vnd.github+json'
  }
  $releaseApiUrl = "https://api.github.com/repos/$Repo/releases/tags/$Tag"
  $originalSecurityProtocol = [Net.ServicePointManager]::SecurityProtocol

  try {
    if (($originalSecurityProtocol -band [Net.SecurityProtocolType]::Tls12) -eq 0) {
      [Net.ServicePointManager]::SecurityProtocol = $originalSecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
    }

    $response = Invoke-WebRequest -Uri $releaseApiUrl -Headers $headers -UseBasicParsing -ErrorAction Stop
    $release = $response.Content | ConvertFrom-Json
    $asset = @($release.assets | Where-Object { $_.name -match $AssetPattern } | Select-Object -First 1)
  } finally {
    [Net.ServicePointManager]::SecurityProtocol = $originalSecurityProtocol
  }

  if ($asset.Count -eq 0) {
    throw "No release asset matched pattern '$AssetPattern' for $Repo tag $Tag"
  }

  $downloadInfo = [pscustomobject]@{
    Url = $asset[0].browser_download_url
    ArchiveName = $asset[0].name
  }
  $script:ResolvedToolDownloads[$cacheKey] = $downloadInfo
  return $downloadInfo
}

function Get-ToolDownloadInfo {
  param([string]$Name)

  $tool = Get-ToolDefinition -Name $Name
  if ($null -eq $tool) { return $null }

  if ($tool.ContainsKey('Url')) {
    return [pscustomobject]@{
      Url = $tool.Url
      ArchiveName = if ($tool.ContainsKey('ArchiveName')) { $tool.ArchiveName } else { [System.IO.Path]::GetFileName($tool.Url) }
    }
  }

  if ($tool.ContainsKey('ReleaseRepo') -and $tool.ContainsKey('ReleaseTag') -and $tool.ContainsKey('AssetPattern')) {
    return Get-GitHubReleaseAssetDownloadInfo -Repo $tool.ReleaseRepo -Tag $tool.ReleaseTag -AssetPattern $tool.AssetPattern
  }

  throw "Tool '$Name' does not define a download URL or release discovery metadata."
}

function Get-ToolExpectedFiles {
  param([string]$Name)

  $tool = Get-ToolDefinition -Name $Name
  if ($null -eq $tool) { return @() }

  return @($tool.ExpectedFiles)
}

function Get-ToolProductName {
  param([string]$Name)

  $tool = Get-ToolDefinition -Name $Name
  if ($null -eq $tool) { return $Name }
  if ($tool.ContainsKey('ProductName')) { return $tool.ProductName }

  return $Name
}

function Get-ToolManagedFilesText {
  param([string]$Name)

  if ($Name -eq 'streamline') {
    return "streamline\$($script:STREAMLINE_VERSION)\development, production; manifest.json"
  }
  return (@(Get-ToolExpectedFiles -Name $Name) -join ', ')
}

function Get-WindowsSdkVersionText {
  if (Get-Command Get-WindowsSdkLatestBinPath -ErrorAction SilentlyContinue) {
    $versionedBin = Get-WindowsSdkLatestBinPath
    if ($versionedBin) {
      return [System.IO.Path]::GetFileName($versionedBin)
    }
  }

  if (Get-Command Get-WindowsSdkPath -ErrorAction SilentlyContinue) {
    $kitsRoot10 = Get-WindowsSdkPath
  } else {
    $props = Get-ItemProperty -Path 'HKLM:\SOFTWARE\Microsoft\Windows Kits\Installed Roots' -ErrorAction SilentlyContinue
    $kitsRoot10 = $props.KitsRoot10
  }

  if (-not $kitsRoot10) { return $null }

  $binRoot = Join-Path $kitsRoot10 'bin'
  if (-not (Test-Path $binRoot)) { return $null }

  $version = Get-ChildItem -Path $binRoot -Directory -ErrorAction SilentlyContinue |
    Where-Object { $_.Name -match '^[0-9]' } |
    Sort-Object Name -Descending |
    Select-Object -First 1 -ExpandProperty Name

  return $version
}

function Get-ToolActionDetails {
  param(
    [string]$Name,
    [pscustomobject]$InstalledVersionInfo,
    [pscustomobject]$DesiredVersionInfo,
    [string[]]$MissingFiles = @()
  )

  $verb = 'install'
  $notes = @()

  if (($null -ne $InstalledVersionInfo) -and ($null -ne $DesiredVersionInfo) -and ($InstalledVersionInfo.Version -lt $DesiredVersionInfo.Version)) {
    $verb = 'update'
    $notes += "$($InstalledVersionInfo.Text) -> $($DesiredVersionInfo.Text)"
  }
  if ($MissingFiles.Count -gt 0) {
    $notes += "missing: $($MissingFiles -join ', ')"
  }

  $suffix = ''
  if ($notes.Count -gt 0) {
    $suffix = " ($($notes -join '; '))"
  }

  return [pscustomobject]@{
    Verb = $verb
    Summary = "$(Get-ToolProductName -Name $Name): $(Get-ToolManagedFilesText -Name $Name)$suffix"
  }
}

function Get-ToolMissingFiles {
  param([string]$Name)

  $missing = @()
  foreach ($file in @(Get-ToolExpectedFiles -Name $Name)) {
    if (-not (Test-Path (Join-Path $binDir $file))) { $missing += $file }
  }

  if ($Name -eq 'streamline') {
    $tool = Get-ToolDefinition -Name $Name
    $manifestPath = Join-Path $binDir $tool.PrimaryFile
    if (Test-Path -LiteralPath $manifestPath) {
      try {
        $manifest = Get-Content -LiteralPath $manifestPath -Raw -ErrorAction Stop | ConvertFrom-Json -ErrorAction Stop
        if ($manifest.SDKVersion -ne $tool.DesiredVersion -or $manifest.SourceUrl -ne $tool.Url -or
          $manifest.Architecture -ne 'x64' -or $manifest.ArchiveSHA256 -notmatch '^[0-9A-Fa-f]{64}$' -or
          @($manifest.Files).Count -eq 0) {
          throw 'Invalid SDK version or empty artifact inventory.'
        }
        foreach ($required in $tool.ExpectedFiles) {
          if ($required -eq $tool.PrimaryFile) { continue }
          $relativePath = $required.Substring("streamline\$($tool.DesiredVersion)\".Length).Replace('\', '/')
          if ($relativePath -notin @($manifest.Files.Path)) { throw "Missing provenance for $relativePath" }
        }
        foreach ($artifact in $manifest.Files) {
          if ($artifact.Path -notmatch '^(development|production)/[^/\\]+$') {
            throw 'Invalid managed artifact path.'
          }
          $relativePath = "streamline\$($tool.DesiredVersion)\$($artifact.Path)"
          $path = Join-Path $binDir $relativePath
          if (!(Test-Path -LiteralPath $path)) {
            $missing += $relativePath
          } elseif ((Get-FileHash -LiteralPath $path -Algorithm SHA256 -ErrorAction Stop).Hash -ne $artifact.SHA256) {
            $missing += "$relativePath (SHA-256 mismatch)"
          }
        }
      } catch {
        $missing += "$($tool.PrimaryFile) (invalid provenance: $($_.Exception.Message))"
      }
    }
  }

  return @($missing | Select-Object -Unique)
}

function Get-ToolStatusLine {
  param([string]$Name)

  $productName = Get-ToolProductName -Name $Name
  $installedVersionInfo = Get-ToolInstalledVersionInfo -Name $Name
  $desiredVersionInfo = Get-ToolDesiredVersionInfo -Name $Name
  $missingFiles = @(Get-ToolMissingFiles -Name $Name)

  if ($null -ne $installedVersionInfo) {
    if (($null -ne $desiredVersionInfo) -and ($installedVersionInfo.Version -lt $desiredVersionInfo.Version)) {
      return "${productName}: $($installedVersionInfo.Text) -> $($desiredVersionInfo.Text) ($(Get-ToolManagedFilesText -Name $Name))"
    }

    if ($missingFiles.Count -gt 0) {
      return "${productName}: $($installedVersionInfo.Text) (missing: $($missingFiles -join ', '))"
    }

    return "${productName}: $($installedVersionInfo.Text)"
  }

  if ($missingFiles.Count -gt 0) {
    if ($null -ne $desiredVersionInfo) {
      return "${productName}: missing -> $($desiredVersionInfo.Text) ($(Get-ToolManagedFilesText -Name $Name))"
    }

    return "${productName}: missing"
  }

  return "${productName}: unknown"
}

function ConvertTo-VersionObject {
  param([string]$Text)

  if (-not $Text) { return $null }

  $match = [regex]::Match($Text, '\d+(?:\.\d+){1,3}')
  if (-not $match.Success) { return $null }

  try {
    return [version]$match.Value
  } catch {
    return $null
  }
}

function Get-ToolDesiredVersionInfo {
  param([string]$Name)

  $tool = Get-ToolDefinition -Name $Name
  if ($null -eq $tool) { return $null }

  $version = ConvertTo-VersionObject -Text $tool.DesiredVersion
  if ($null -eq $version) { return $null }

  return [pscustomobject]@{
    Text    = $tool.DesiredVersion
    Version = $version
  }
}

function Get-ToolInstalledVersionInfo {
  param([string]$Name)

  $tool = Get-ToolDefinition -Name $Name
  if ($null -eq $tool) { return $null }

  $primaryPath = Join-Path $binDir $tool.PrimaryFile
  if (-not (Test-Path $primaryPath)) { return $null }

  # The SDK package version is independent of bundled DLSS DLL file versions.
  if ($Name -eq 'streamline') {
    try {
      $manifest = Get-Content -LiteralPath $primaryPath -Raw -ErrorAction Stop | ConvertFrom-Json -ErrorAction Stop
      $version = ConvertTo-VersionObject -Text $manifest.SDKVersion
      if ($null -ne $version) {
        return [pscustomobject]@{
          Text = $manifest.SDKVersion
          Version = $version
          Source = 'managed SDK manifest'
        }
      }
    } catch {
      Write-Warn "Could not read Streamline SDK provenance: $($_.Exception.Message)"
    }
    return $null
  }

  try {
    $versionInfo = (Get-Item $primaryPath).VersionInfo
    $fileVersion = ConvertTo-VersionObject -Text $versionInfo.FileVersion
    if ($null -ne $fileVersion) {
      return [pscustomobject]@{
        Text    = $versionInfo.FileVersion
        Version = $fileVersion
        Source  = 'file version'
      }
    }
  } catch {}

  if ($tool.ContainsKey('VersionCommand') -and $tool.ContainsKey('VersionPattern')) {
    try {
      $output = & $primaryPath @($tool.VersionCommand) 2>&1 | Out-String
      $match = [regex]::Match($output, $tool.VersionPattern)
      if ($match.Success) {
        $version = ConvertTo-VersionObject -Text $match.Groups[1].Value
        if ($null -ne $version) {
          return [pscustomobject]@{
            Text    = $match.Groups[1].Value
            Version = $version
            Source  = 'command output'
          }
        }
      }
    } catch {}
  }

  return $null
}

function Test-ToolFilesPresent {
  param([string]$Name)

  $expectedFiles = @(Get-ToolExpectedFiles -Name $Name)
  if ($expectedFiles.Count -eq 0) { return $false }

  return (@(Get-ToolMissingFiles -Name $Name).Count -eq 0)
}

function Install-ToolFromArchive {
  param(
    [string]$Name,
    [string]$ArchivePath
  )

  $zipBasename = [System.IO.Path]::GetFileName($ArchivePath)
  $temp = Join-Path $env:TEMP ([System.Guid]::NewGuid().ToString())

  try {
    if ($Name -eq 'spirv-tools') {
      $tool = Get-ToolDefinition -Name $Name
      Expand-Archive -LiteralPath $ArchivePath -DestinationPath $temp -ErrorAction Stop
      foreach ($file in @('spirv-as.exe', 'spirv-val.exe', 'spirv-dis.exe')) {
        $output = & (Join-Path $temp "package\bin\$file") --version 2>&1 | Out-String
        if ($LASTEXITCODE -ne 0 -or $output -notmatch $tool.VersionPattern -or $Matches[1] -ne $tool.DesiredVersion) {
          throw "Unexpected SPIRV-Tools executable version: $file ($output)"
        }
      }
      # Preserve notices and upstream identity without installing SDK components.
      New-Item -ItemType Directory -Path (Join-Path $binDir 'spirv-tools') -Force -ErrorAction Stop | Out-Null
      foreach ($file in @('LICENSE', 'BUILD-INFO.txt')) {
        Copy-Item -LiteralPath (Join-Path $temp "package\$file") -Destination (Join-Path $binDir "spirv-tools\$file") -Force -ErrorAction Stop
      }
      foreach ($file in @('spirv-as.exe', 'spirv-val.exe', 'spirv-dis.exe')) {
        Copy-Item -LiteralPath (Join-Path $temp "package\bin\$file") -Destination $binDir -Force -ErrorAction Stop
      }
      return $true
    }
    if ($Name -eq 'streamline') {
      $tool = Get-ToolDefinition -Name $Name
      $packageRoot = Join-Path $binDir "streamline\$($tool.DesiredVersion)"
      Add-Type -AssemblyName System.IO.Compression.FileSystem
      $archive = [System.IO.Compression.ZipFile]::OpenRead($ArchivePath)
      $artifacts = @()
      try {
        foreach ($entry in $archive.Entries) {
          if ($entry.FullName -notmatch '^bin/x64/(?:(development)/)?([A-Za-z0-9_][A-Za-z0-9_.-]*\.dll)$') { continue }
          $variant = if ($Matches[1]) { 'development' } else { 'production' }
          $relativePath = "$variant/$($Matches[2])"
          $path = Join-Path $temp $relativePath
          New-Item -ItemType Directory -Path (Split-Path $path -Parent) -Force -ErrorAction Stop | Out-Null
          [System.IO.Compression.ZipFileExtensions]::ExtractToFile($entry, $path, $false)
          $versionInfo = (Get-Item -LiteralPath $path).VersionInfo
          if ([System.IO.Path]::GetExtension($path) -ieq '.dll') {
            $reader = [System.IO.BinaryReader]::new([System.IO.File]::OpenRead($path))
            try {
              if ($reader.ReadUInt16() -ne 0x5A4D) { throw "Not a PE binary: $relativePath" }
              $reader.BaseStream.Position = 0x3C
              $peOffset = $reader.ReadInt32()
              $reader.BaseStream.Position = $peOffset
              if ($reader.ReadUInt32() -ne 0x4550 -or $reader.ReadUInt16() -ne 0x8664) {
                throw "Not an x64 PE binary: $relativePath"
              }
            } finally {
              $reader.Dispose()
            }
          }
          if ($entry.Name -ieq 'sl.interposer.dll') {
            $version = [version]::new($versionInfo.FileMajorPart, $versionInfo.FileMinorPart,
              $versionInfo.FileBuildPart, $versionInfo.FilePrivatePart)
            $expectedVersion = [version]"$($tool.DesiredVersion).0"
            if ($version -ne $expectedVersion -and $version -ne [version]$tool.DesiredVersion) {
              throw "Streamline interposer version does not match SDK $($tool.DesiredVersion): $($versionInfo.FileVersion)"
            }
          }
          $artifacts += [pscustomobject]@{
            Path = $relativePath
            ArchiveEntry = $entry.FullName
            Variant = $variant
            FileVersion = $versionInfo.FileVersion
            ProductVersion = $versionInfo.ProductVersion
            Size = $entry.Length
            SHA256 = (Get-FileHash -LiteralPath $path -Algorithm SHA256 -ErrorAction Stop).Hash
          }
        }
      } finally {
        $archive.Dispose()
      }
      foreach ($required in $tool.ExpectedFiles) {
        if ($required -eq $tool.PrimaryFile) { continue }
        $relativePath = $required.Substring("streamline\$($tool.DesiredVersion)\".Length)
        if (!(Test-Path -LiteralPath (Join-Path $temp $relativePath))) {
          throw "SDK archive is missing required runtime: $relativePath"
        }
      }
      $manifest = [ordered]@{
        SDKVersion = $tool.DesiredVersion
        SourceUrl = $tool.Url
        ArchiveSHA256 = (Get-FileHash -LiteralPath $ArchivePath -Algorithm SHA256 -ErrorAction Stop).Hash
        Architecture = 'x64'
        Files = $artifacts
      }
      $manifest | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $temp 'manifest.json') -Encoding UTF8 -ErrorAction Stop
      if (Test-Path -LiteralPath $packageRoot) {
        # Never replace an existing runtime: other running games may use it.
        # Repair missing artifacts only after checking all existing identities.
        foreach ($artifact in $artifacts) {
          $path = Join-Path $packageRoot $artifact.Path
          if ((Test-Path -LiteralPath $path) -and (Get-FileHash -LiteralPath $path -Algorithm SHA256 -ErrorAction Stop).Hash -ne $artifact.SHA256) {
            throw "Existing managed runtime differs; not overwriting $path. Resolve the conflict before retrying."
          }
        }
        foreach ($artifact in $artifacts) {
          $path = Join-Path $packageRoot $artifact.Path
          if (!(Test-Path -LiteralPath $path)) {
            New-Item -ItemType Directory -Path (Split-Path $path -Parent) -Force -ErrorAction Stop | Out-Null
            Copy-Item -LiteralPath (Join-Path $temp $artifact.Path) -Destination $path -ErrorAction Stop
          }
        }
        Copy-Item -LiteralPath (Join-Path $temp 'manifest.json') -Destination (Join-Path $packageRoot 'manifest.json') -Force -ErrorAction Stop
      } else {
        New-Item -ItemType Directory -Path (Split-Path $packageRoot -Parent) -Force -ErrorAction Stop | Out-Null
        Move-Item -LiteralPath $temp -Destination $packageRoot -ErrorAction Stop
      }
      Write-Info "Streamline $($tool.DesiredVersion): development=$packageRoot\development; production=$packageRoot\production"
      Write-Info "SDK provenance: $packageRoot\manifest.json (versions, archive SHA-256, artifact SHA-256)"
      return $true
    }
    Expand-Archive -Path $ArchivePath -DestinationPath $temp -Force

    if ($Name -eq 'dxc') {
      # CONTRIBUTING: Expand-Archive dxc.zip -> dxc_temp; Copy-Item dxc_temp\bin\x64\* .\bin -Force
      $src = Join-Path $temp 'bin\x64\*'
      try {
        Copy-Item -Path $src -Destination $binDir -Force -ErrorAction Stop
        New-Item -ItemType Directory -Path (Join-Path $binDir 'x86') -Force -ErrorAction Stop | Out-Null
        Copy-Item -Path (Join-Path $temp 'bin\x86\dxcompiler.dll') -Destination (Join-Path $binDir 'x86\dxcompiler.dll') -Force -ErrorAction Stop
      } catch {
        Write-Warn "Could not copy DXC x64 tools and x86 compiler DLL: $($_.Exception.Message)"
        return $false
      }
    } elseif ($Name -eq 'slang') {
      # CONTRIBUTING: Expand-Archive slang.zip -> slang_temp; Copy-Item slang_temp\bin\* .\bin -Force
      $src = Join-Path $temp 'bin\*'
      try {
        Copy-Item -Path $src -Destination $binDir -Force -ErrorAction Stop
      } catch {
        Write-Warn "Could not copy slang bin contents: $($_.Exception.Message)"
        return $false
      }
    } elseif ($Name -eq 'glslang') {
      try {
        Copy-Item -Path (Join-Path $temp 'bin\glslang.exe') -Destination $binDir -Force -ErrorAction Stop
      } catch {
        Write-Warn "Could not copy glslang.exe: $($_.Exception.Message)"
        return $false
      }
    } else {
      # Generic fallback: copy discovered .exe files into bin (best-effort locations)
      Get-ChildItem -Path $temp -Recurse -Filter '*.exe' -ErrorAction SilentlyContinue | ForEach-Object {
        $dest = Join-Path $binDir $_.Name
        Copy-Item -Path $_.FullName -Destination $dest -Force
      }
      # Also look for packages that place binaries under 'bin' or 'bin/x64'
      Get-ChildItem -Path $temp -Recurse -Directory -ErrorAction SilentlyContinue | Where-Object { $_.Name -match 'bin' } | ForEach-Object {
        Get-ChildItem -Path $_.FullName -Recurse -Filter '*.exe' -ErrorAction SilentlyContinue | ForEach-Object {
          $dest = Join-Path $binDir $_.Name
          Copy-Item -Path $_.FullName -Destination $dest -Force
        }
      }
    }

    # Special-case 3Dmigoto decompiler: copy only cmd_Decompiler.exe
    if ($Name -eq '3dmigoto') {
      try {
        $exeSrc = Get-ChildItem -Path $temp -Recurse -Filter 'cmd_Decompiler.exe' -ErrorAction Stop | Select-Object -First 1
        if ($null -ne $exeSrc) {
          Copy-Item -Path $exeSrc.FullName -Destination (Join-Path $binDir 'cmd_Decompiler.exe') -Force -ErrorAction Stop
        } else {
          Write-Warn "cmd_Decompiler.exe not found in archive for 3dmigoto"
          return $false
        }
      } catch {
        Write-Warn "Failed to copy cmd_Decompiler.exe: $($_.Exception.Message)"
        return $false
      }
    }

    return $true
  } catch {
    Write-Warn "Failed to extract ${zipBasename}: $($_.Exception.Message)"
    return $false
  } finally {
    if (Test-Path $temp) {
      Remove-Item -Path $temp -Recurse -Force -ErrorAction SilentlyContinue
    }
  }
}

function Install-Tools {
  $actionCount = 0

  # Tools to ensure in bin.
  foreach ($name in $selectedTools) {
    $tool = Get-ToolDefinition -Name $name
    if ($null -eq $tool) { continue }

    $missingFiles = @(Get-ToolMissingFiles -Name $name)
    $hasExpectedFiles = ($missingFiles.Count -eq 0)
    $primaryPath = Join-Path $binDir $tool.PrimaryFile
    $installedVersionInfo = Get-ToolInstalledVersionInfo -Name $name
    $desiredVersionInfo = Get-ToolDesiredVersionInfo -Name $name
    $needsInstall = -not $hasExpectedFiles
    $actionReason = $null

    if ($hasExpectedFiles) {
      if (($null -ne $installedVersionInfo) -and ($null -ne $desiredVersionInfo)) {
        $comparison = $installedVersionInfo.Version.CompareTo($desiredVersionInfo.Version)
        if ($comparison -gt 0) {
          continue
        }
        if ($comparison -eq 0) {
          continue
        }

        $needsInstall = $true
        $actionReason = "installed version $($installedVersionInfo.Text) is older than configured $($desiredVersionInfo.Text)"
      } else {
        Write-Warn "Could not determine installed version for tool '$name'; leaving existing files in place to avoid downgrading."
        continue
      }
    } else {
      if ($missingFiles.Count -gt 0) {
        $actionReason = "missing files: $($missingFiles -join ', ')"
      }

      if ((Test-Path $primaryPath) -and ($null -eq $installedVersionInfo)) {
        Write-Warn "Tool '$name' is missing files, but the installed version could not be determined from $primaryPath. Skipping install to avoid downgrading an unknown local version."
        continue
      }

      if (($null -ne $installedVersionInfo) -and ($null -ne $desiredVersionInfo)) {
        $comparison = $installedVersionInfo.Version.CompareTo($desiredVersionInfo.Version)
        if ($comparison -gt 0) {
          Write-Warn "Tool '$name' is missing files ($($missingFiles -join ', ')), but installed version $($installedVersionInfo.Text) is newer than configured $($desiredVersionInfo.Text). Skipping install to avoid downgrading."
          continue
        }
        if ($comparison -lt 0) {
          $actionReason = "installed version $($installedVersionInfo.Text) is older than configured $($desiredVersionInfo.Text); missing files: $($missingFiles -join ', ')"
        }
      }
    }

    if (-not $needsInstall) {
      continue
    }

    $actionDetails = Get-ToolActionDetails -Name $name -InstalledVersionInfo $installedVersionInfo -DesiredVersionInfo $desiredVersionInfo -MissingFiles $missingFiles
    $actionCount += 1

    if ($isDryRun) {
      continue
    }

    try {
      $downloadInfo = Get-ToolDownloadInfo -Name $name
    } catch {
      Write-Warn "Could not resolve download information for tool '$name': $($_.Exception.Message)"
      continue
    }

    # Preserve the downloaded ZIP basename (versioned) while keeping a logical tool name for branching.
    # Download into the OS temp folder first; only move the ZIP into ./bin on successful processing.
    $zipBasename = $downloadInfo.ArchiveName
    $tempDownload = Join-Path $env:TEMP $zipBasename
    $finalTarget = Join-Path $binDir $zipBasename
    $hasCachedArchive = Test-Path $finalTarget
    $needsDownload = -not $hasCachedArchive

    $archivePath = $finalTarget
    $downloadedNow = $false

    $progressVerb = if ($actionDetails.Verb -eq 'update') { 'Updating' } else { 'Installing' }
    Write-Info "$progressVerb $($actionDetails.Summary)"

    if ($needsDownload) {
      try {
        Invoke-WebRequest -Uri $downloadInfo.Url -OutFile $tempDownload -UseBasicParsing -ErrorAction Stop
        $archivePath = $tempDownload
        $downloadedNow = $true
      } catch {
        Write-Warn "Failed to download ${zipBasename}: $($_.Exception.Message)"
        continue
      }
    }

    $installSucceeded = $true
    if ($needsInstall) {
      $installSucceeded = Install-ToolFromArchive -Name $name -ArchivePath $archivePath
    }

    if ($downloadedNow) {
      if ($installSucceeded) {
        try {
          Move-Item -Path $tempDownload -Destination $finalTarget -Force
        } catch {
          Write-Warn "Could not move ${zipBasename} into ${binDir}: $($_.Exception.Message)"
        }
      } elseif (Test-Path $tempDownload) {
        try {
          Remove-Item -Path $tempDownload -Force -ErrorAction SilentlyContinue
        } catch {}
      }
    }
  }

  return $actionCount
}

function Test-WindowsSdk {
  # Returns $true if SDK appears installed or was handled, $false otherwise
  # Use helper module function if available
  function Get-WindowsSdkInstalled {
    if (Get-Command Get-WindowsSdkPath -ErrorAction SilentlyContinue) {
      $path = Get-WindowsSdkPath
      return ([bool]$path)
    }
    $sdkKey = 'HKLM:\SOFTWARE\Microsoft\Windows Kits\Installed Roots'
    if (Test-Path $sdkKey) { return $true }
    return $false
  }

  function Get-FxcFromSdkCandidate {
    if (Get-Command Get-WindowsSdkLatestBinPath -ErrorAction SilentlyContinue) {
      $versionedBin = Get-WindowsSdkLatestBinPath
      if ($versionedBin) {
        $candidate = Join-Path $versionedBin 'x64\fxc.exe'
        if (-not (Test-Path $candidate)) { $candidate = Join-Path $versionedBin 'x86\fxc.exe' }
        if (Test-Path $candidate) { return $candidate }
      }
    }

    if (Get-Command Get-WindowsSdkPath -ErrorAction SilentlyContinue) { $kitsRoot10 = Get-WindowsSdkPath } else { $props = Get-ItemProperty -Path 'HKLM:\SOFTWARE\Microsoft\Windows Kits\Installed Roots' -ErrorAction SilentlyContinue; $kitsRoot10 = $props.KitsRoot10 }
    if (-not $kitsRoot10) { return $null }
    $binRoot = Join-Path $kitsRoot10 'bin'
    if (-not (Test-Path $binRoot)) { return $null }

    $versions = Get-ChildItem -Path $binRoot -Directory -ErrorAction SilentlyContinue | Where-Object { $_.Name -match '^[0-9]' } | Sort-Object Name -Descending
    foreach ($v in $versions) {
      $candidate = Join-Path $v.FullName 'x64\fxc.exe'
      if (-not (Test-Path $candidate)) { $candidate = Join-Path $v.FullName 'x86\fxc.exe' }
      if (Test-Path $candidate) { return $candidate }
    }
    return $null
  }

  function Copy-FxcFromSdk {
    param(
      [string]$Destination,
      [bool]$DryRun = $true
    )

    $candidate = Get-FxcFromSdkCandidate
    if (-not $candidate) { return $false }

    if ($DryRun) {
      return $true
    }

    try {
      Copy-Item -Path $candidate -Destination (Join-Path $Destination 'fxc.exe') -Force -ErrorAction Stop
      return $true
    } catch {
      Write-Warn "Failed to copy fxc.exe from ${candidate}: $($_.Exception.Message)"
      return $false
    }
  }

  if (Get-WindowsSdkInstalled) {
    if (-not (Test-Path (Join-Path $binDir 'fxc.exe'))) {
      if (-not (Copy-FxcFromSdk -Destination $binDir -DryRun:$isDryRun)) {
        Write-Warn 'fxc.exe could not be found in the Windows SDK.'
      }
    }
    return $true
  } else {
    if ($isDryRun) { return $false }
    Write-Warn 'Windows SDK not found.'
    if ($Install) { Install-WindowsSdk -DryRun:$isDryRun; return $false } else { Write-Warn 'Windows SDK installation is only attempted with -Install.'; return $false }
  }
}

function Install-WindowsSdk {
  param(
    [bool]$DryRun = $true
  )

  if ($DryRun) { Write-Info 'Would attempt to install Windows SDK via winget (dry-run).' ; return }

  # Attempt to install via winget
  if (Get-Command winget -ErrorAction SilentlyContinue) {
    Write-Info 'Attempting to install Windows SDK via winget...'
    try {
      winget install --id Microsoft.WindowsSDK -e --silent
      Write-Info 'winget install returned. Verify installation or re-run this script.'
    } catch {
      Write-Warn "winget install failed: $($_.Exception.Message)"
    }
  } else {
    Write-Warn 'winget not available. Please install the Windows SDK manually or enable winget.'
  }
}

### Script root: minimal orchestration
# Install or report tools
Import-HelperModule
Initialize-BinDir
# Ensure Windows SDK / fxc.exe (needed early for fxc.exe copy)
[void](Test-WindowsSdk)

function Get-MissingCoreToolFiles {
  $required = @('fxc.exe')
  foreach ($name in $selectedTools) {
    $required += @(Get-ToolExpectedFiles -Name $name)
  }

  $missing = @()
  foreach ($exe in @($required | Select-Object -Unique)) {
    if (-not (Test-Path (Join-Path $binDir $exe))) { $missing += $exe }
  }

  return $missing
}

$toolActionCount = Install-Tools
$missingCoreFiles = @(Get-MissingCoreToolFiles)
$setupComplete = ($missingCoreFiles.Count -eq 0)
$sdkVersion = Get-WindowsSdkVersionText
$needsFxcCopy = ($missingCoreFiles -contains 'fxc.exe')

if ($isDryRun) {
  if ($toolActionCount -gt 0) {
    $toolChangeLabel = if ($toolActionCount -eq 1) { '1 managed tool change is available.' } else { "$toolActionCount managed tool changes are available." }
    if ($needsFxcCopy) {
      Write-Info "Preview mode. $toolChangeLabel fxc.exe also needs to be copied into ${binDir}."
    } elseif (-not $sdkVersion) {
      Write-Info "Preview mode. $toolChangeLabel Windows SDK is also missing."
    } else {
      Write-Info "Preview mode. $toolChangeLabel"
    }
  } elseif ($needsFxcCopy) {
    Write-Info "Preview mode. Managed tools already match the configured versions; fxc.exe still needs to be copied into ${binDir}."
  } elseif (-not $sdkVersion) {
    Write-Info "Preview mode. Managed tools already match the configured versions; Windows SDK is missing."
  } else {
    Write-Info "Preview mode. Managed tools already match the configured versions."
  }

  if ($sdkVersion) {
    if ($needsFxcCopy) {
      Write-Info "Windows SDK: $sdkVersion (fxc.exe not yet in ${binDir})"
    } else {
      Write-Info "Windows SDK: $sdkVersion"
    }
  } else {
    Write-Info "Windows SDK: missing"
  }

  foreach ($name in $selectedTools) {
    Write-Info (Get-ToolStatusLine -Name $name)
  }

  if ($toolActionCount -gt 0 -and -not $sdkVersion) {
    Write-Info "Next: use -Update to apply the managed tool changes above, or -Install to also attempt Windows SDK installation."
  } elseif ($toolActionCount -gt 0 -and $needsFxcCopy) {
    Write-Info "Next: use -Update or -Install to apply the managed tool changes above and copy fxc.exe from the installed Windows SDK."
  } elseif ($toolActionCount -gt 0) {
    Write-Info "Next: use -Update to apply the managed tool changes above."
  } elseif (-not $sdkVersion) {
    Write-Info "Next: use -Install to attempt Windows SDK installation."
  } elseif ($needsFxcCopy) {
    Write-Info "Next: use -Update or -Install to copy fxc.exe from the installed Windows SDK into ${binDir}."
  } else {
    Write-Info "Next: no changes needed. Re-run with -Update after bumping tool versions, or use -Bin <path> to inspect another tool directory."
  }
} elseif ($setupComplete -and $toolActionCount -eq 0) {
  Write-Info "No tool file changes needed."
} elseif (-not $setupComplete -and -not $isDryRun) {
  Write-Warn "Missing core tool files in ${binDir}: $($missingCoreFiles -join ', ')"
  Write-Warn "Dev environment setup incomplete. The script could not provide all required files; review the warnings above for the failing tool or download step."
  exit 1
}
