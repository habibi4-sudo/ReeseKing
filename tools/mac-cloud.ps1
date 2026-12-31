# THE REESE KING - Mac cloud build in one go: upload this folder's code, build Apple Silicon + Intel on GitHub's Macs,
# wait, download the installers. Same way of working as the ACCENT LABS one.
#   -Flavor release|dev   just do that build (the Builder's "2. Send to cloud and build")
#   -Menu                 the terminal menu: Mac, Windows, licensing, Macs, GitHub (REESEKING-TERMINAL.bat)
param(
    [ValidateSet('', 'release', 'dev')] [string]$Flavor = '',
    [switch]$Menu,
    [int]$Poll = 30
)
$ErrorActionPreference = 'Continue'     # Windows PowerShell treats gh's normal stderr output as errors otherwise
$env:GIT_TERMINAL_PROMPT = '0'; $env:GH_PROMPT_DISABLED = '1'; $env:GCM_INTERACTIVE = 'never'; $env:GH_NO_UPDATE_NOTIFIER = '1'
$env:GH_TELEMETRY = 'false'; $env:DO_NOT_TRACK = 'true'     # gh's usage reporting pops up stray terminal windows on Windows
$Root = Split-Path -Parent $PSScriptRoot
. (Join-Path $PSScriptRoot 'LicenseSetup.ps1')              # only its functions: reading, writing and testing the license key

function Say($t, $c = 'Gray') { Write-Host $t -ForegroundColor $c }
function Fail($t) { throw "$t" }
function Nap([int]$s) { Start-Sleep -Seconds ([Math]::Min($s, $Poll)) }
# Windows PowerShell's ConvertFrom-Json hands back a JSON list as ONE object: flatten it
function Json($lines) { $t = (@($lines) -join "`n").Trim(); if (-not $t) { return }; $t | ConvertFrom-Json | ForEach-Object { $_ } }
function Runs { Json (& gh run list --repo $repo --workflow build.yml --limit 20 --json 'databaseId,headSha,status,conclusion,displayTitle' 2>$null) }
function RunInfo($id) { Json (& gh run view $id --repo $repo --json 'status,conclusion,jobs' 2>$null) | Select-Object -First 1 }

# ============================================================================ which Macs (same file as the Builder's "Choose Macs")
$MacFile = Join-Path $Root 'cloud-macs.txt'
$SiliconMacs = @('intel-mac', 'macos-26', 'macos-15', 'xcode-27', 'macos-latest', 'macos-15-xlarge', 'macos-26-xlarge', 'xcode-27-xlarge', 'macos-latest-xlarge')
# intel-mac = no Apple Silicon Mac needed: the Intel Mac makes both installers
$IntelMacs = @('macos-26-intel', 'macos-15-intel', 'macos-15-large', 'macos-26-large', 'macos-latest-large')
function Get-Macs {
    $saved = @(); if (Test-Path $MacFile) { $saved = @(Get-Content $MacFile) }
    $si = @($saved | Where-Object { $SiliconMacs -contains $_ }) + 'none'; $in = @($saved | Where-Object { $IntelMacs -contains $_ }) + 'none'
    if ($si[0] -eq 'none' -and $in[0] -eq 'none') { return @{ silicon = 'intel-mac'; intel = 'macos-26-intel' } }
    return @{ silicon = $si[0]; intel = $in[0] }
}
function Show-Macs($m) { if ($m.silicon -eq 'intel-mac' -and $m.intel -ne 'none') { return "one Intel Mac ($($m.intel)) makes both installers" } return "$($m.silicon) + $($m.intel)" }
function Choose-Macs {
    $pick = @()
    foreach ($k in @(@('Apple Silicon', $SiliconMacs), @('Intel', $IntelMacs))) {
        Say ""; Say "  Mac for the $($k[0]) installer:" Green
        for ($i = 0; $i -lt $k[1].Count; $i++) {
            $id = $k[1][$i]
            Say ("    {0}  {1}{2}" -f ($i + 1), $id, $(if ($id -eq 'intel-mac') { '   (made on the Intel Mac, no waiting - recommended)' } elseif ($i -eq 0) { '   (recommended)' } elseif ($id -match 'large$') { '   (paid GitHub plan)' } else { '' }))
        }
        Say "    0  skip this installer"
        $a = (Read-Host "  Number (Enter = 1)").Trim(); if (-not $a) { $a = '1' }
        $n = 0; if (-not [int]::TryParse($a, [ref]$n) -or $n -lt 0 -or $n -gt $k[1].Count) { Fail "'$a' isn't on the list. Nothing changed." }
        if ($n -gt 0) { $pick += $k[1][$n - 1] }
    }
    if ($pick.Count -eq 0) { Fail "Pick at least one Mac. Nothing changed." }
    Set-Content -Path $MacFile -Value $pick -Encoding ASCII
    Say "[OK] Macs: $($pick -join ' + ')" Green
}

# ============================================================================ Mac cloud build
function Start-Run {
    $before = @(Runs | ForEach-Object { $_.databaseId })
    & gh workflow run build.yml --repo $repo --ref main -f "flavor=$flavor" -f "silicon=$($macs.silicon)" -f "intel=$($macs.intel)" 2>&1 | ForEach-Object { Say "      $_" }
    if ($LASTEXITCODE -ne 0) { Fail "Couldn't start the build. Connect GitHub again (it adds the 'workflow' permission), then retry." }
    for ($i = 0; $i -lt 30; $i++) {
        Nap 4
        $new = @(Runs | Where-Object { $_.headSha -eq $local -and $before -notcontains $_.databaseId })
        if ($new.Count -gt 0) { return $new[0].databaseId }
    }
    Fail "The build didn't appear. Look at https://github.com/$repo/actions"
}

function Send-Code {
    # Uploads a clean copy, never the folder itself: an old .git in or above the folder can't get in the way
    $work = Join-Path $env:LOCALAPPDATA 'ReeseKing\cloud-upload'
    if (Test-Path $work) { Remove-Item -LiteralPath $work -Recurse -Force -ErrorAction SilentlyContinue }
    New-Item -ItemType Directory -Force -Path $work | Out-Null
    & robocopy "$Root" "$work" /E /XD .git build build-release build-dev build-logs dist JUCE .vs /XF *.zip *BACKUP*.json signing_key.json cloud-macs.txt /NFL /NDL /NJH /NJS /NP | Out-Null
    if ($LASTEXITCODE -ge 8) { Fail "Couldn't copy the code (robocopy $LASTEXITCODE)." }
    & gh repo view $repo --json name 2>$null | Out-Null
    if ($LASTEXITCODE -ne 0) {
        & gh repo create $repo --private --description "THE REESE KING (OCR Audio) - cloud builds" 2>&1 | ForEach-Object { Say "      $_" }
        if ($LASTEXITCODE -ne 0) { Fail "Couldn't create $repo." }
    }
    Push-Location $work
    try {
        & git init -q 2>$null
        if (-not (Test-Path (Join-Path $work '.git'))) { Fail "Git couldn't prepare the upload folder $work." }
        & git config core.autocrlf false; & git config core.safecrlf false
        & git config user.name $login; & git config user.email "$login@users.noreply.github.com"
        & git checkout -q -B main 2>$null
        & git add -A 2>$null
        foreach ($f in 'installer/mac/build-pkg.sh', 'installer/mac/scripts/postinstall', 'tools/ci/mac-sign.sh', 'tools/ci/mac-all.sh', 'tools/ci/mac-build.sh', 'tools/ci/mac-package.sh') { & git update-index --chmod=+x $f 2>$null }
        $tree = "$(& git write-tree)".Trim()
        $remote = "$(& gh api "repos/$repo/commits/main" --jq .sha 2>$null)".Trim()
        if ($remote -notmatch '^[0-9a-f]{40}$') { $remote = '' }     # empty repository
        $remoteTree = ''
        if ($remote) { $remoteTree = "$(& gh api "repos/$repo/git/commits/$remote" --jq .tree.sha 2>$null)".Trim() }
        if ($remoteTree -and $remoteTree -eq $tree) { Say "      [OK] GitHub already has exactly this code ($($remote.Substring(0,7)))." Green; return $remote }
        & git commit -q -m "THE REESE KING $ver" 2>$null
        & git remote add origin "https://github.com/$repo.git" 2>$null
        & git -c credential.helper= -c "credential.helper=!gh auth git-credential" push --force -q origin main 2>&1 | ForEach-Object { Say "      $_" }
        if ($LASTEXITCODE -ne 0) { Fail "Upload failed (see above). Connect GitHub again, then retry." }
        $sha = "$(& git rev-parse HEAD)".Trim()
        for ($i = 0; $i -lt 8; $i++) {
            if ("$(& gh api "repos/$repo/commits/main" --jq .sha 2>$null)".Trim() -eq $sha) { Say "      [OK] GitHub now has this code ($($sha.Substring(0,7)))." Green; return $sha }
            Nap 3
        }
        Fail "GitHub doesn't show the new code yet. Try again in a minute."
    } finally { Pop-Location }
}

# Why a build stopped: GitHub's own summary (it includes billing / no-Mac messages) + the error log.
# Always writes the file, even when GitHub has no log, and shows the important lines here.
function Save-Report($id) {
    $log = Join-Path $env:USERPROFILE 'Downloads\The Reese King Mac build error.txt'
    $sum = @(& gh run view $id --repo $repo 2>&1 | ForEach-Object { "$_" })
    $err = @(& gh run view $id --repo $repo --log-failed 2>&1 | ForEach-Object { "$_" })
    $hits = @($err | Where-Object { $_ -match 'error:|##\[error\]|CMake Error|FAILED:' } | ForEach-Object { ($_ -split "`t")[-1] -replace '^\S+Z ', '' } | Select-Object -Unique -First 12)
    @("THE REESE KING Mac build #$id", "https://github.com/$repo/actions/runs/$id", '', '===== WHAT GITHUB SAYS =====') + $sum + @('', '===== ERRORS =====') + $hits + @('', '===== LOG (end) =====') + @($err | Select-Object -Last 600) | Set-Content -LiteralPath $log -Encoding UTF8
    Say "      ---- what GitHub says ----" Yellow
    $sum | Where-Object { "$_".Trim() } | Select-Object -First 30 | ForEach-Object { Say "      $_" }
    $hits | ForEach-Object { Say "      $_" Red }
    Say "      Saved: $log  - send that file to Claude." Yellow
}

# Everything asked for was published, even if one Mac needed the other one's help (GitHub still calls that run "failure")
function Test-Published($id) { return @((RunInfo $id).jobs | ForEach-Object { $_ } | Where-Object { $_.name -eq 'Publish installers' -and $_.conclusion -eq 'success' }).Count -gt 0 }

function Build-Mac([string]$flavor) {
    foreach ($t in 'git', 'gh') { if (-not (Get-Command $t -ErrorAction SilentlyContinue)) { Fail "$t isn't installed ($(if ($t -eq 'git') { 'https://git-scm.com/download/win' } else { 'https://cli.github.com' }))." } }
    $login = "$(& gh api user --jq .login 2>$null | Select-Object -First 1)".Trim()
    if (-not $login) { Fail "Not logged in to GitHub. Connect GitHub first." }
    $repo = "$login/$(if ($env:OCRFX_REPO_NAME) { $env:OCRFX_REPO_NAME } else { 'ReeseKing' })"
    $ver = (Get-Content -Raw (Join-Path $Root 'plugins.json') | ConvertFrom-Json).version
    $macs = Get-Macs
    $title = "The Reese King $flavor build: $($macs.silicon) + $($macs.intel)"      # = run-name in build.yml

    Say "[1/6] $($flavor.ToUpper()) $ver   ->   $repo" Green
    if ($flavor -eq 'dev') { Say "      DEV = unlocked forever, no license. For you, not for customers." Yellow }
    elseif ((Get-HeaderState) -notmatch '^[0-9a-fA-F]{200,}$') { Fail "Licensing is OFF in this code, so a RELEASE build would be unlocked for everyone. Set the key first (Licensing in the terminal menu, or LICENSE SETUP in the Builder)." }
    else { Say "      License: 30-day trial, then an OCRA key. Signing key $(Get-HeaderFingerprint $script:HeaderFile)" }
    Say "      Macs: $(Show-Macs $macs)"

    Say "[2/6] Uploading the code in $Root ..." Cyan
    $local = Send-Code

    # exactly one build of this: follow one that's running, reuse one that finished, redo only the part that stopped
    Say "[3/6] Checking builds on GitHub ..." Cyan
    $runs = @(Runs)
    foreach ($o in @($runs | Where-Object { $_.status -ne 'completed' -and $_.displayTitle -ne $title -or ($_.status -ne 'completed' -and $_.headSha -ne $local) })) {
        if ($o.headSha -eq $local -and $o.displayTitle -notlike "The Reese King $flavor *") { continue }     # RELEASE and DEV can build side by side
        & gh run cancel $o.databaseId --repo $repo 2>$null | Out-Null
        Say "      Stopped a build of $(if ($o.headSha -ne $local) { 'older code' } else { 'the same code on other Macs' }) (#$($o.databaseId))"
    }
    $id = $null
    $same = @($runs | Where-Object { $_.headSha -eq $local -and $_.displayTitle -eq $title } | Sort-Object { [long]$_.databaseId } -Descending)
    $going = @($same | Where-Object { $_.status -ne 'completed' })
    if ($going.Count -gt 0) { $id = $going[0].databaseId; Say "      This is already building (#$id) - following it." Green }
    elseif ($same.Count -gt 0 -and ($same[0].conclusion -eq 'success' -or (Test-Published $same[0].databaseId))) { $id = $same[0].databaseId; Say "      This was already built (#$id) - going straight to the download." Green }
    elseif ($same.Count -gt 0) {
        $id = $same[0].databaseId
        Say "      The last build of this code (#$id) didn't finish: $($same[0].conclusion)." Yellow
        Save-Report $id      # before re-running: a re-run hides the old reason
        & gh run rerun $id --repo $repo --failed 2>&1 | Out-Null
        if ($LASTEXITCODE -eq 0) { Say "      Re-running only the parts that didn't finish." Green; Nap 8 } else { $id = $null }
    }
    if (-not $id) { $id = Start-Run; Say "      Started #$id." Green }

    # follow it to the end. A job waiting for one of GitHub's Macs just waits: cancelling puts it at the back of the queue.
    Say "[4/6] Building on GitHub's Macs - about 20-45 minutes. Leave this running." Cyan
    Say "      https://github.com/$repo/actions/runs/$id"
    $start = Get-Date; $last = ''; $warned = $false
    while ($true) {
        $info = RunInfo $id
        if ($info) {
            $jobs = @($info.jobs | ForEach-Object { $_ })
            $line = ($jobs | Where-Object { @('Pick the Macs', 'Check both installers') -notcontains $_.name -and $_.conclusion -ne 'skipped' } | ForEach-Object {
                $state = $(if ($_.status -eq 'completed') { $_.conclusion } elseif ($_.status -eq 'queued') { 'waiting for a Mac' } else { $_.status })
                "$($_.name -replace '^macOS ', ''): $state" }) -join '  |  '
            if ($line -and $line -ne $last) { Say ("      {0:hh\:mm\:ss}  {1}" -f ((Get-Date) - $start), $line); $last = $line }
            if ($info.status -eq 'completed') { break }
            if (-not $warned -and ((Get-Date) - $start).TotalMinutes -ge 20 -and @($jobs | Where-Object { $_.status -eq 'queued' -and $_.name -like 'macOS*' }).Count -gt 0) {
                Say "      (GitHub's Macs are busy, so it waits its turn. It is NOT cancelled.)" Yellow; $warned = $true
            }
        }
        if (((Get-Date) - $start).TotalMinutes -ge 180) { Say "[!] Still going after 3 hours. Run this again later: it picks this build up." Yellow; return }
        Start-Sleep -Seconds $Poll
    }

    $published = @($jobs | Where-Object { $_.name -eq 'Publish installers' -and $_.conclusion -eq 'success' }).Count -gt 0
    $uploaded = $published -or @($jobs | Where-Object { $_.name -eq 'Publish installers' } | ForEach-Object { $_.steps } | Where-Object { $_.name -eq 'Upload to the release' -and @('success', 'failure') -contains $_.conclusion }).Count -gt 0
    $downloads = Join-Path $env:USERPROFILE 'Downloads'
    if ($info.conclusion -eq 'success') { Say "[5/6] [OK] Build finished." Green }
    elseif ($published) {
        Say "[5/6] [OK] Build finished. One Mac had a problem, so the other one made its installer too." Green
        Save-Report $id
    } else {
        Say "[5/6] [X] Part of the build didn't finish ($($info.conclusion))." Red
        Save-Report $id
    }

    Say "[6/6] Downloading ..." Cyan
    # RELEASE and DEV installers have the same file names, so they get separate folders
    $dest = Join-Path $downloads "The Reese King Mac Installers\$($flavor.ToUpper())"
    New-Item -ItemType Directory -Force -Path $dest | Out-Null
    Get-ChildItem $dest -Filter '*-macOS-*' -ErrorAction SilentlyContinue | Remove-Item -Force -ErrorAction SilentlyContinue
    $missing = @()
    foreach ($kind in @($(if ($macs.silicon -ne 'none') { 'AppleSilicon' }), $(if ($macs.intel -ne 'none') { 'Intel' })) | Where-Object { $_ }) {
        if (-not $uploaded) { $missing += $kind; continue }      # the release still holds files from an earlier build
        for ($i = 0; $i -lt 6; $i++) {
            if ($i) { Nap 10 }
            & gh release download "build-$flavor" --repo $repo --dir $dest --pattern "*-macOS-$kind*" --clobber 2>&1 | Out-Null
            if ($LASTEXITCODE -eq 0) { break }
        }
        if (@(Get-ChildItem $dest -Filter "*-macOS-$kind*.pkg" -ErrorAction SilentlyContinue).Count -eq 0) { $missing += $kind }
    }
    Get-ChildItem $dest -Filter '*.pkg' | ForEach-Object { Say ("      {0}  ({1:N0} MB)" -f $_.Name, ($_.Length / 1MB)) Green }
    if (@(Get-ChildItem $dest -Filter '*FAILED-TEST*').Count -gt 0) { Say "[!] FAILED-TEST = it was made, but the automatic plug-in test found a problem. Send Claude the FAILED-TEST .txt next to it." Yellow }
    if ($missing.Count -eq 2 -or ($missing.Count -gt 0 -and @(Get-ChildItem $dest -Filter '*.pkg').Count -eq 0)) { Fail "No installer came out of this build. The reason is above." }
    Say "$(if ($missing.Count) { '[!]' } else { '[OK] Done:' }) $dest" Green
    Say "     AppleSilicon.pkg = M-series Macs,  Intel.pkg = Intel Macs."
    try { Start-Process explorer.exe "`"$dest`"" } catch { }
    if ($missing.Count -gt 0) { Fail "The $($missing -join ' and ') installer is MISSING. The reason is above and in the txt in Downloads." }
}

# ============================================================================ licensing
function Show-License {
    $k = Get-HeaderKey
    if (-not $k) { Say "  License:    OFF - no signing key in this code. RELEASE builds are blocked until you set one." Red; return }
    Say "  License:    ON   signing key $(Get-KeyFingerprint $k)" Green
    Say "  Server:     $($k.activate_url)"
    $a = Get-InstalledActivation
    if (-not $a) { Say "  This PC:    not activated yet" }
    else {
        $ok = $false; try { $ok = Test-TokenSignature $a.token $k } catch { }
        if ($ok) { Say "  This PC:    activated ($($a.key)) and The Reese King accepts it" Green }
        else { Say "  This PC:    activated ($($a.key)) with a DIFFERENT signing key - The Reese King won't accept it" Red }
    }
}
function Save-License($k, [string]$url) {
    if ($k.activate_url -notmatch '^https://') { $k.activate_url = $url }
    if ($k.activate_url -notmatch '^https://') { Fail "That file has no server address in it. Set the server address first, then load the key." }
    if ([string]$k.modulus_hex -notmatch '^[0-9a-fA-F]{512}$' -or [string]$k.exponent_hex -notmatch '^[0-9a-fA-F]+$') { Fail "That isn't a full OCR signing key. Nothing changed." }
    $s = Read-LicSettings
    if (-not $s.website -and $k.website) { $s.website = $k.website }
    $s.appUrl = $k.activate_url -replace '/functions/activateLicense/?$', ''
    Write-PluginHeader $k $s
    Save-LicSettings $s
    Say "[OK] Saved. The next RELEASE build uses it." Green
}
function Licensing-Menu {
    while ($true) {
        Say ""; Say "  LICENSING" Yellow; Show-License; Say ""
        Say "    1  Use the key from another OCR plug-in (LicenseServerConfig.h or your key backup .json)"
        Say "    2  Change the server address"
        Say "    3  Test the server"
        Say "    0  Back"
        $a = (Read-Host "  Number").Trim()
        try {
            if ($a -eq '' -or $a -eq '0') { return }
            elseif ($a -eq '1') {
                Say "  Drag the file (or that plug-in's folder) into this window and press Enter:"
                $p = (Read-Host "  ").Trim().Trim('"', "'")
                if (-not $p) { continue }
                if (Test-Path -LiteralPath $p -PathType Container) { $p = Join-Path $p 'Source\ocr_licensing\LicenseServerConfig.h' }
                if (-not (Test-Path -LiteralPath $p)) { Fail "Can't find $p" }
                $new = Read-KeyFromText ([System.IO.File]::ReadAllText($p))
                if (-not $new) { Fail "There's no signing key in that file. Nothing changed." }
                $old = Get-HeaderKey
                if ($old -and (Get-KeyFingerprint $old) -ne (Get-KeyFingerprint $new)) {
                    Say "  This is a DIFFERENT key ($(Get-KeyFingerprint $new)) than the one in the code now ($(Get-KeyFingerprint $old))." Red
                    Say "  People activated with the old key won't be unlocked in builds made with the new one." Red
                    if ((Read-Host "  Type YES to change it") -cne 'YES') { Say "  Nothing changed."; continue }
                }
                Save-License $new $(if ($old) { $old.activate_url } else { '' })
            }
            elseif ($a -eq '2') {
                $u = (Read-Host "  Base44 app address, like https://ocrplugins.base44.app").Trim().TrimEnd('/') -replace '/functions/.*$', ''
                if (-not $u) { continue }
                if ($u -notmatch '^https://[^/\s"]+$') { Fail "That's not a full address. It starts with https:// and has nothing after the name." }
                $k = Get-HeaderKey
                if ($k) { $k.activate_url = Get-ActivateUrl $u; Save-License $k '' }
                else { Fail "Load the key first (1), then change the address." }
            }
            elseif ($a -eq '3') {
                $k = Get-HeaderKey; if (-not $k) { Fail "Load the key first (1)." }
                Say "  Testing $($k.activate_url) ..."
                $r = Invoke-Json $k.activate_url @{ license_key = 'OCRA-TEST-TEST-TEST'; machine_id = '0123456789abcdef'; product = 'builder-test' }
                $j = ConvertFrom-JsonSafe $r.body
                if ($j -and $j.error -eq 'invalid_key') { Say "  [OK] The server is live and refuses a made-up key, as it should." Green }
                elseif ($j -and $j.error -eq 'not_configured') { Fail "The server is up, but the secret OCRA_PRIVATE_KEY is missing in Base44." }
                elseif ($r.status -eq 0) { Fail "Can't reach it: $($r.body)" }
                else { Fail "Unexpected answer: HTTP $($r.status)" }
            }
        } catch { Say "[X] $($_.Exception.Message)" Red }
    }
}

# ============================================================================ run
function Run-Bat([string]$file, [string[]]$a) {
    & cmd.exe /c (Join-Path $PSScriptRoot $file) @a | Out-Host
    if ($LASTEXITCODE -ne 0) { Fail "$file stopped with an error (see above)." }
}
if (-not $Menu) {
    try { Build-Mac $(if ($Flavor) { $Flavor } else { 'release' }); exit 0 } catch { Say "[X] $($_.Exception.Message)" Red; exit 1 }
}
Set-Location $Root
while ($true) {
    $m = Get-Macs
    Say ""
    Say "============================================================" DarkYellow
    Say "  THE REESE KING  -  OCR AUDIO  -  BUILD TERMINAL" Green
    Say "============================================================" DarkYellow
    Show-License
    Say "  Macs:       $(Show-Macs $m)"
    Say ""
    Say "    1  Mac RELEASE      (trial + license, for customers)"
    Say "    2  Mac DEV          (unlocked, for you)"
    Say "    3  Windows RELEASE  + installer"
    Say "    4  Windows DEV      (unlocked, for you)"
    Say "    5  Install the last Windows build on this PC"
    Say "    6  Licensing"
    Say "    7  Choose Macs"
    Say "    8  Connect GitHub / switch account"
    Say "    0  Quit"
    $a = (Read-Host "  Number").Trim()
    try {
        switch ($a) {
            '1' { Build-Mac 'release' }
            '2' { Build-Mac 'dev' }
            '3' {
                if ((Get-HeaderState) -notmatch '^[0-9a-fA-F]{200,}$') { Fail "Licensing is OFF, so a RELEASE build would be unlocked for everyone. Set the key first (6)." }
                Run-Bat 'build-windows.bat' @('release', 'ALL'); Run-Bat 'build-installers-windows.bat' @('both', 'ALL')
            }
            '4' { Run-Bat 'build-windows.bat' @('dev', 'ALL') }
            '5' { Run-Bat 'install-windows.bat' @() }
            '6' { Licensing-Menu }
            '7' { Choose-Macs }
            '8' { Start-Process -FilePath cmd.exe -ArgumentList "/c `"`"$(Join-Path $PSScriptRoot 'cloud-setup.bat')`"`"" -Wait }
            '0' { exit 0 }
        }
    } catch { Say "[X] $($_.Exception.Message)" Red }
}
