# A stand-in OpenRazer daemon for screenshots: answers the calls OmaRazer
# makes with a made-up Basilisk V3 Pro 35K. Run on a private session bus.
import dbus, dbus.lowlevel, dbus.mainloop.glib
from gi.repository import GLib

dbus.mainloop.glib.DBusGMainLoop(set_as_default=True)
bus = dbus.SessionBus()
SERIAL = "XX0000000000000"
state = {"stages": [(400, 400), (800, 800), (1600, 1600), (3200, 3200), (6400, 6400)], "active": 2}

def answer(member):
    a = state["stages"][state["active"] - 1]
    return {
        "getDevices": ([SERIAL], "as"),
        "getDeviceType": ("mouse", "s"),
        "getVidPid": ([0x1532, 0x00CD], "ai"),
        "getDeviceName": ("Razer Basilisk V3 Pro 35K", "s"),
        "getFirmware": ("v1.02", "s"),
        "getDriverVersion": ("3.12.4", "s"),
        "maxDPI": (35000, "i"),
        "getPollRate": (1000, "i"),
        "getMatrixDimensions": ([1, 13], "ai"),
        "getDPIStages": (dbus.Struct((dbus.Byte(state["active"]), [dbus.Struct((dbus.UInt16(x), dbus.UInt16(y)), signature="qq") for x, y in state["stages"]]), signature="ya(qq)"), "(ya(qq))"),
        "getDPI": ([a[0], a[1]], "ai"),
        "getBattery": (82.0, "d"),
        "isCharging": (False, "b"),
        "getEffect": ("static", "s"),
        "getEffectColors": (dbus.ByteArray(b"\x00\x00\x00"), "ay"),
        "getDeviceMode": ("0:0", "s"),
        "getBrightness": (80.0, "d"),
        "getLogoBrightness": (80.0, "d"),
        "getScrollBrightness": (80.0, "d"),
        "getScrollMode": (0, "i"),
        "getScrollAcceleration": (False, "b"),
        "getScrollSmartReel": (True, "b"),
        "getIdleTime": (300, "i"),
        "getLowBatteryThreshold": (10, "y"),
    }.get(member)

def on_message(conn, msg):
    if msg.get_type() != dbus.lowlevel.MESSAGE_TYPE_METHOD_CALL or msg.get_interface() == "org.freedesktop.DBus":
        return dbus.lowlevel.HANDLER_RESULT_NOT_YET_HANDLED
    member = msg.get_member()
    if member == "setDPIStages":
        active, stages = msg.get_args_list()
        state["active"] = int(active); state["stages"] = [(int(x), int(y)) for x, y in stages]
    reply = dbus.lowlevel.MethodReturnMessage(msg)
    value = answer(member)
    if value is not None:
        reply.append(value[0], signature=value[1])
    conn.send_message(reply)
    return dbus.lowlevel.HANDLER_RESULT_HANDLED

bus.add_message_filter(on_message)
bus.request_name("org.razer")
print("fake openrazer ready", flush=True)
GLib.MainLoop().run()
