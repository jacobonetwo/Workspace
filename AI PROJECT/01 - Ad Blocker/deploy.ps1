# Push the blocklist to the router's RAM (/tmp) and reload dnsmasq.
# Nothing is written to flash; a reboot undoes it.
#   .\deploy.ps1            deploy
#   .\deploy.ps1 -Remove    take the blocklist off again
param([switch]$Remove)
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$conf = Join-Path $here 'out\adblock.conf'

if ($Remove) {
    ssh router "rm -f /tmp/dnsmasq.d/adblock.conf; /etc/init.d/dnsmasq restart"
    Write-Host 'Blocklist removed.'; return
}
if (-not (Test-Path $conf)) { throw 'Run build_blocklist.py first.' }

# Pipe the file over ssh (dropbear has no sftp). cmd handles the binary-safe redirect.
cmd /c "ssh router ""cat > /tmp/dnsmasq.d/adblock.conf"" < ""$conf"""
# Validate before reloading so a bad list can't take DNS down.
$test = ssh router "dnsmasq --test --conf-dir=/tmp/dnsmasq.d 2>&1"
if ($test -notmatch 'syntax check OK') {
    ssh router "rm -f /tmp/dnsmasq.d/adblock.conf"
    throw "dnsmasq rejected the list: $test"
}
ssh router "/etc/init.d/dnsmasq restart"
$n = ssh router "wc -l < /tmp/dnsmasq.d/adblock.conf; free | sed -n 2p"
Write-Host "Deployed. Rules / memory:`n$n"
