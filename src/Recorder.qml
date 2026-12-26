import QtQuick

// Turns real key presses into bindings. It asks the compositor to hold back its
// own shortcuts meanwhile, or Super + anything would never get here.
Item {
    id: recorder
    property bool active: false
    property bool timing: false     // for macros: keep every press, release, and pause
    signal shortcut(string spec)
    signal step(string token)

    property var held: []
    property bool usedKey: false
    property double last: 0

    onActiveChanged: {
        held = []
        usedKey = false
        last = 0
        if (active) {
            forceActiveFocus()
            inhibitor.hold(win)
        } else {
            inhibitor.release()
        }
    }
    onActiveFocusChanged: if (!activeFocus) active = false
    Component.onDestruction: inhibitor.release()

    function pause() {
        const now = Date.now()
        if (last && now - last >= 5)
            step("wait:" + Math.min(65535, Math.round(now - last)))
        last = now
    }
    function combo(id) {
        const order = ["super", "rsuper", "ctrl", "rctrl", "alt", "altgr", "shift", "rshift"]
        return order.filter(mod => held.includes(mod)).concat(id ? [id] : []).join("+")
    }

    Keys.onShortcutOverride: event => { event.accepted = recorder.active }
    Keys.onPressed: event => {
        if (!active) return
        event.accepted = true
        if (event.isAutoRepeat) return
        const key = backend.keyFromScanCode(event.nativeScanCode)
        if (!key.id) return
        if (key.modifier && !held.includes(key.id)) held = held.concat([key.id])
        if (timing) {
            pause()
            step("down:" + key.id)
        } else if (!key.modifier) {
            usedKey = true
            shortcut(combo(key.id))
        }
    }
    Keys.onReleased: event => {
        if (!active) return
        event.accepted = true
        if (event.isAutoRepeat) return
        const key = backend.keyFromScanCode(event.nativeScanCode)
        if (!key.id) return
        if (timing) {
            pause()
            step("up:" + key.id)
        } else if (key.modifier && !usedKey && held.length) {
            // A modifier pressed and let go on its own is a binding too.
            const spec = combo("")
            held = []
            shortcut(spec)
        }
        if (key.modifier) held = held.filter(mod => mod !== key.id)
        if (!held.length) usedKey = false
    }
}
