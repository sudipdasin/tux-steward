#!/bin/sh
# Run as root ONLY in the isolated validation VM, with a compiled manual probe.
# This installs a harmless, fixed test executable/policy and removes both on exit.
set -eu
[ "$(id -u)" = 0 ]
grep -q 'syspulse.validation=1' /proc/cmdline
[ -f /out/probes/syspulse-auth-live-probe ]
[ ! -e /usr/bin/syspulse-auth-probe ]
[ ! -e /etc/polkit-1/rules.d/49-syspulse-validation.rules ]
export DEBIAN_FRONTEND=noninteractive
if [ "$(dpkg-query -W -f='${Status}' polkitd 2>/dev/null || true)" != 'install ok installed' ]; then
 mkdir -p /tmp/package-cache/partial
 cp /packages/*.deb /tmp/package-cache/
 apt-get -o Dir::State::Lists=/packages/apt-lists -o Dir::Cache::Archives=/tmp/package-cache --no-download --yes --no-install-recommends install polkitd >/out/polkit-package.log 2>&1
fi
install -o root -g root -m 755 /out/probes/syspulse-auth-live-probe /usr/bin/syspulse-auth-probe
mkdir -p /etc/polkit-1/rules.d
cleanup(){ rm -f /etc/polkit-1/rules.d/49-syspulse-validation.rules /usr/bin/syspulse-auth-probe; }
trap cleanup EXIT HUP INT TERM
cat >/etc/polkit-1/rules.d/49-syspulse-validation.rules <<'RULE'
// Disposable VM fixture: this program only prints its effective UID.
polkit.addRule(function(action, subject) {
    if (action.id != "org.freedesktop.policykit.exec" || subject.user != "tester" ||
        action.lookup("program") != "/usr/bin/syspulse-auth-probe") return;
    var command = action.lookup("command_line");
    if (command == "/usr/bin/syspulse-auth-probe --elevated allow") return polkit.Result.YES;
    if (command == "/usr/bin/syspulse-auth-probe --elevated cancel") return polkit.Result.AUTH_SELF;
    return polkit.Result.NO;
});
RULE
chmod 644 /etc/polkit-1/rules.d/49-syspulse-validation.rules
systemctl restart polkit.service
systemctl is-active polkit.service >/out/polkit-active.log
mkdir -p /out/authentication
for mode in allow deny cancel; do
 setpriv --reuid 1000 --regid 1000 --clear-groups /out/probes/syspulse-auth-live-probe --exercise "$mode" >"/out/authentication/$mode.json" 2>"/out/authentication/$mode.log"
done
printf 'Real scoped PolicyKit allow, deny and agent cancellation passed; no password or system maintenance action was used.\n'
