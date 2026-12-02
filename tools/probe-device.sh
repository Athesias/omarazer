#!/bin/sh
# Collects what OmaRazer needs to know about a mouse to support it: its USB
# ids, what the OpenRazer daemon offers for it, its LED matrix, and which
# buttons its input devices can send. Changes nothing on the mouse.
#
#   tools/probe-device.sh > my-mouse.txt
#
# Serial numbers are masked, so the output is safe to paste into an issue
# or pull request.
set -u

mask() { sed -E 's/\b[A-Z]{2}[0-9A-Z]{10,}\b/XX000000000000/g'; }
have() { command -v "$1" >/dev/null 2>&1; }
call() { busctl --user call org.razer "$path" "$@" 2>&1 | mask; }

echo "# OmaRazer device probe"
echo "Generated $(date -u +%Y-%m-%dT%H:%MZ) on $(uname -sr)"
echo

echo "## USB devices (vendor:product)"
if have lsusb; then
    lsusb | grep -iE 'razer|logitech|steelseries|corsair|roccat|glorious|zowie|pulsar|endgame' | mask
else
    for d in /sys/bus/usb/devices/*; do
        [ -f "$d/idVendor" ] || continue
        echo "$(cat "$d/idVendor"):$(cat "$d/idProduct") $(cat "$d/manufacturer" 2>/dev/null) $(cat "$d/product" 2>/dev/null)"
    done | grep -iE 'razer|1532'
fi
echo

echo "## Input devices and the buttons they can send"
awk 'BEGIN { RS = "" } /Razer|razer/ { print; print "" }' /proc/bus/input/devices | grep -E '^(N|P|H|B: (KEY|REL))' | mask
echo

echo "## OpenRazer"
if ! have busctl || ! busctl --user status org.razer >/dev/null 2>&1; then
    echo "The OpenRazer daemon isn't running on the session bus (org.razer)."
    exit 0
fi
serials=$(busctl --user call org.razer /org/razer razer.devices getDevices 2>/dev/null | cut -d' ' -f3- | tr -d '"')
for serial in $serials; do
    path="/org/razer/device/$serial"
    echo "### $(busctl --user call org.razer "$path" razer.device.misc getDeviceName 2>/dev/null | cut -d' ' -f2-)"
    echo "Type:            $(call razer.device.misc getDeviceType)"
    echo "USB ids:         $(call razer.device.misc getVidPid)"
    echo "Firmware:        $(call razer.device.misc getFirmware)"
    echo "Driver:          $(call razer.device.misc getDriverVersion)"
    echo "Matrix:          $(call razer.device.misc getMatrixDimensions)"
    echo "Max DPI:         $(call razer.device.dpi maxDPI)"
    echo "DPI stages:      $(call razer.device.dpi getDPIStages)"
    echo "Polling rate:    $(call razer.device.misc getPollRate)"
    echo "Device mode:     $(call razer.device.misc getDeviceMode)"
    echo
    echo "Interfaces and methods the daemon offers for it:"
    busctl --user introspect --list org.razer "$path" 2>/dev/null \
        | awk '$2 == "interface" { iface = $1; next } $2 == "method" && iface ~ /^razer\./ { print "  " iface " " $1 " " $3 " -> " $4 }'
    echo
done
