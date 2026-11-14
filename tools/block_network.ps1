# Blocks all network access for the legacy compiler toolchain executables under tools\msvc600*.
# The compiler DLLs (C1.DLL, C1XX.DLL, C2.DLL, MSPDB60.DLL) load inside CL.EXE / LINK.EXE, so
# blocking the executables covers them too.
#
# Run from an elevated PowerShell:
#   powershell -ExecutionPolicy Bypass -File tools\block_network.ps1          # add rules
#   powershell -ExecutionPolicy Bypass -File tools\block_network.ps1 -Remove  # remove them
param([switch]$Remove)

$group = 'LR2 decomp toolchain'
Get-NetFirewallRule -Group $group -ErrorAction SilentlyContinue | Remove-NetFirewallRule
if ($Remove) { "Removed rules in group '$group'."; return }

$tools = Split-Path -Parent $MyInvocation.MyCommand.Path
$exes = Get-ChildItem -Path $tools -Directory -Filter 'msvc600*' |
    ForEach-Object { Get-ChildItem -Path $_.FullName -Recurse -Filter '*.exe' }
foreach ($exe in $exes) {
    foreach ($dir in 'Outbound', 'Inbound') {
        New-NetFirewallRule -DisplayName "LR2 block $($exe.Name) $dir" -Group $group -Direction $dir `
            -Program $exe.FullName -Action Block -Profile Any | Out-Null
    }
}
"Blocked network access for $($exes.Count) executables (rule group '$group')."
