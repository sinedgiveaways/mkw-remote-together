"""The browser page of the stream (runtime/stream/stream_win.c k_page), run with Node: its script parses, a gamepad
the browser maps as non-standard gives ZL/ZR from its trigger axes and its right stick from the axes after them, and
the touch controls have ZL, ZR and a right stick, and a decoder that falls behind skips to a key frame, then asks for
30 frames a second (Firefox at 1080p60, 24/12/2026: 320 frames late), and the game's rumble plays on the friend's
gamepad or phone. The View button (each friend's own view, 28/12/2026) shows while the host's option is on (type 10),
and each press picks the next view: mine, the whole screen, player 1 to 4.

Why: on such a pad (Firefox, some DirectInput and Linux pads) the triggers come as axes resting at -1, not as buttons 6
and 7: ZL/ZR did nothing and the right stick read a trigger stuck at -1 (Orbitals Together, 19/12/2026). The page is a
C string: a quote or a brace lost in it breaks the whole page, and only a friend's browser would show it. The touch
controls had neither ZL, ZR nor a right stick (the owner on a smartphone, 24/12/2026).
Usage: uv run pytest tests/runtime/stream/test_stream_page.py
"""

import json
import re
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[3]


def page_html() -> str:
    src = (ROOT / "runtime/stream/stream_win.c").read_text(encoding="utf-8")
    body = src[src.index("static const char k_page[] =") : src.index('</html>";') + len('</html>";')]
    parts = re.findall(r'^"((?:[^"\\]|\\.)*)"', body, re.M)
    return "".join(parts).replace('\\"', '"').replace("\\\\", "\\")


def page_script() -> str:
    html = page_html()
    return html[html.index("<script>") + len("<script>") : html.index("</script>")]


@pytest.fixture(scope="module")
def node() -> str:
    exe = shutil.which("node")
    if not exe:
        pytest.skip("no Node.js")
    return exe


def test_the_script_parses(node: str, tmp_path: Path) -> None:
    js = tmp_path / "page.js"
    js.write_text(page_script(), encoding="utf-8")
    done = subprocess.run([node, "--check", str(js)], capture_output=True, text=True, check=False)
    assert done.returncode == 0, done.stderr


# the page's own gamepad reading (padMap, trigAxes, gpRead) with a stub window, fed a pad over several samples
HARNESS = """
const listeners = {};
globalThis.addEventListener = (n, f) => { listeners[n] = f; };
let hostLayout = 0;
%s
const out = [];
for (const sample of SAMPLES) {
    const gp = {index: 0, id: 'Generic USB Joystick', mapping: PAD.mapping, axes: sample.axes,
                buttons: Array.from({length: 16}, () => ({pressed: false}))};
    const s = [0, 0, 0, 0, 0];
    gpRead(gp, s);
    out.push(s);
}
console.log(JSON.stringify(out));
"""


def statement(script: str, start: str) -> str:
    """The page's statement that begins with start: up to its first ";" outside braces and parentheses, or, for a
    function, its closing brace (the page has no braces in its strings or regular expressions)."""
    i, depth = script.index(start), 0
    for j in range(i, len(script)):
        ch = script[j]
        if ch in "{(":
            depth += 1
        elif ch in "})":
            depth -= 1
            if depth == 0 and ch == "}" and start.startswith("function"):
                return script[i : j + 1]
        elif ch == ";" and depth == 0:
            return script[i : j + 1]
    raise AssertionError(f"no end to {start}")


def read_pad(node: str, tmp_path: Path, mapping: str, samples: list[list[float]]) -> list[list[int]]:
    script = page_script()
    wanted = [statement(script, start) for start in ("const XB=", "function padMap(", "const rest={}", "function trigAxes(",
                                                      "function gpRead(")]  # fmt: skip
    js = HARNESS % "\n".join(wanted)
    js = js.replace("SAMPLES", json.dumps([{"axes": a} for a in samples])).replace("PAD.mapping", json.dumps(mapping))
    f = tmp_path / "pad.js"
    f.write_text(js, encoding="utf-8")
    done = subprocess.run([node, str(f)], capture_output=True, text=True, check=True)
    return json.loads(done.stdout)


def test_non_standard_pad_triggers_are_zl_and_zr(node: str, tmp_path: Path) -> None:
    # axes: left stick 0-1, left trigger 2, right stick 3-4, right trigger 5 (a common DirectInput layout)
    rest = [0, 0, -1, 0, 0, -1]
    pressed = [0, 0, 1, 0.5, 0, 0.2]
    s = read_pad(node, tmp_path, "", [rest, pressed])
    assert s[0] == [0, 0, 0, 0, 0]  # at rest the triggers press nothing and the right stick is still
    assert s[1][0] & 256 and s[1][0] & 512  # ZL and ZR
    assert s[1][3] == int(0.5 * 32767)  # the right stick from axis 3, not the trigger on axis 2


def test_standard_pad_keeps_axes_two_and_three(node: str, tmp_path: Path) -> None:
    s = read_pad(node, tmp_path, "standard", [[0, 0, 0.5, -0.5]])
    assert s[0][0] == 0 and s[0][3] == int(0.5 * 32767) and s[0][4] == int(0.5 * 32767)


def test_touch_controls_have_zl_zr_and_a_right_stick(node: str, tmp_path: Path) -> None:
    html = page_html()
    touch = html[html.index("<div id='touchUI'>") : html.index("<script>")]
    assert "id='tbZL' class='tsys' data-bit='8'" in touch and "id='tbZR' class='tsys' data-bit='9'" in touch
    assert "id='tStick' class='tstk'" in touch and "id='tStickR' class='tstk'" in touch
    assert "#tbZL{" in html and "#tStickR{" in html  # placed, not stacked on L/R and the left stick
    # the right touch stick reaches the right stick of the packet
    read = statement(page_script(), "function readInput(")
    assert read.startswith("function readInput(){let b=tBits|tTap,lx=tS[0][0],ly=tS[0][1],rx=tS[1][0],ry=tS[1][1];")


BACKLOG = """
let needKf = false, lagN = 0, kfAsk = 0, cRx = 0, cKf = 0, cDec = 0, cQ = 0, vcodec = 'avc1.42C02A';
const sent = [], decoded = [];
let ws = {readyState: 1, send: m => sent.push(m)};
let vdec = {state: 'configured', decodeQueueSize: 0, decode: c => decoded.push(c.type)};
globalThis.EncodedVideoChunk = class { constructor(o) { this.type = o.type; } };
globalThis.performance = {now: (() => { let t = 0; return () => (t += 1000); })()};
%s
function frame(kf, queue) {
    vdec.decodeQueueSize = queue;
    const b = new ArrayBuffer(12), u = new Uint8Array(b);
    u[0] = 1; u[1] = kf ? 1 : 0;
    onMedia(b);
}
const steps = [];
for (let lag = 0; lag < 3; lag++) {
    frame(false, 25);  // behind: skipped, a key frame asked for
    frame(false, 0);   // still waiting for that key frame
    frame(true, 0);    // the key frame: decoding again
}
console.log(JSON.stringify({sent, decoded, cKf}));
"""


def test_a_decoder_behind_skips_to_a_key_frame_then_asks_for_30(node: str, tmp_path: Path) -> None:
    js = BACKLOG % statement(page_script(), "function onMedia(")
    f = tmp_path / "backlog.js"
    f.write_text(js, encoding="utf-8")
    out = json.loads(subprocess.run([node, str(f)], capture_output=True, text=True, check=True).stdout)
    assert out["decoded"] == ["key", "key", "key"]  # only the key frames after each lag
    assert out["cKf"] == 6
    assert out["sent"] == ['{"type":"kf"}'] * 3 + ['{"type":"slow"}']


SOUND = """
const listeners = {}, els = {};
globalThis.addEventListener = (n, f) => { (listeners[n] = listeners[n] || []).push(f); };
globalThis.document = {getElementById: id => els[id] || (els[id] = {id, textContent: '', style: {}})};
let refusals = REFUSALS;  // how many gestures the browser does not count before one it does
globalThis.AudioContext = class {
    constructor() { this.state = 'suspended'; }
    async resume() { if (refusals > 0) { refusals--; return; } this.state = 'running'; }
};
let actx = null, audioOn = false, nextPlay = 0;
%s
%s
%s
%s
%s
(async () => {
    const out = [];
    const fire = async (name, target) => { for (const f of listeners[name] || []) f({target}); await new Promise(r => setTimeout(r, 0)); };
    for (const [name, id] of STEPS) {
        if (id === 'btnAudio') await els.btnAudio.onclick(); else await fire(name, {id});
        out.push([audioOn, els.btnAudio.textContent, els.sndHint ? els.sndHint.style.display : '']);
    }
    console.log(JSON.stringify(out));
})();
"""


def sound_steps(node: str, tmp_path: Path, steps: list[tuple[str, str]], refusals: int = 0) -> list:
    script = page_script()
    parts = [statement(script, s) for s in ("async function setAudio(", "document.getElementById('btnAudio').onclick=",
                                             "let soundDone=false;", "const firstGesture=",
                                             "['pointerup','click','touchend','keydown'].forEach(")]  # fmt: skip
    js = (SOUND % tuple(parts)).replace("STEPS", json.dumps(steps)).replace("REFUSALS", str(refusals))
    f = tmp_path / "sound.js"
    f.write_text(js, encoding="utf-8")
    return json.loads(subprocess.run([node, str(f)], capture_output=True, text=True, check=True).stdout)


def test_a_touch_turns_the_sound_on_when_the_finger_lifts(node: str, tmp_path: Path) -> None:
    # 25/12/2026: on a phone the sound stayed off; a touch counts as a gesture at pointerup, not pointerdown
    assert sound_steps(node, tmp_path, [["pointerdown", "cv"], ["pointerup", "cv"]]) == [
        [False, "", ""],
        [True, "Sound: on", "none"],
    ]


def test_a_refused_gesture_keeps_the_notice_and_the_next_one_tries_again(node: str, tmp_path: Path) -> None:
    out = sound_steps(node, tmp_path, [["click", "cv"], ["keydown", "cv"]], refusals=1)
    assert out[0] == [False, "Sound: off", "block"]  # the browser kept it suspended: not shown as on
    assert out[1] == [True, "Sound: on", "none"]


def test_the_sound_button_still_toggles(node: str, tmp_path: Path) -> None:
    out = sound_steps(node, tmp_path, [["click", "btnAudio"], ["click", "btnAudio"], ["click", "cv"]])
    assert [o[0] for o in out] == [True, False, False]  # turned off by the button: a later click leaves it off


def test_the_page_asks_for_a_click_or_a_touch() -> None:
    assert "<div id='sndHint'>Click or touch the picture to turn the sound on</div>" in page_html()


def test_a_new_codec_resets_the_skip_count() -> None:
    # after the host tries 60 again (a new size), three skips are needed again before "slow"
    assert "else if(t===8){lagN=0;makeVdec(" in page_script()


RUMBLE = """
const calls = [];
const chrome = {connected: true, vibrationActuator: {
    playEffect: (kind, o) => { calls.push(['play', kind, o.duration, +o.strongMagnitude.toFixed(2), +o.weakMagnitude.toFixed(2)]); return Promise.resolve(); },
    reset: () => { calls.push(['reset']); return Promise.resolve(); }}};
const firefox = {connected: true, hapticActuators: [{pulse: (v, ms) => calls.push(['pulse', +v.toFixed(2), ms])}]};
let pads = PADS, showTouch = SHOW_TOUCH;
// Node has a navigator of its own that an assignment does not replace
Object.defineProperty(globalThis, 'navigator', {configurable: true, value: {
    getGamepads: () => pads.map(p => p === 'chrome' ? chrome : p === 'firefox' ? firefox : null),
    vibrate: ms => calls.push(['vibrate', ms])}});
%s
%s
for (const [k, lo, hi, ms] of STEPS) rumble(k, lo, hi, ms);
console.log(JSON.stringify(calls));
"""


def rumble_calls(node: str, tmp_path: Path, pads: list, steps: list, show_touch: bool = False) -> list:
    script = page_script()
    js = RUMBLE % (statement(script, "const rp="), statement(script, "function rumble("))
    js = js.replace("PADS", json.dumps(pads)).replace("SHOW_TOUCH", json.dumps(show_touch))
    js = js.replace("STEPS", json.dumps(steps))
    f = tmp_path / "rumble.js"
    f.write_text(js, encoding="utf-8")
    return json.loads(subprocess.run([node, str(f)], capture_output=True, text=True, check=True).stdout)


def test_rumble_plays_on_the_friends_gamepad(node: str, tmp_path: Path) -> None:
    # Chrome and Edge: dual-rumble with the heavy (strong) and light (weak) motors; 0 ms resets it
    out = rumble_calls(node, tmp_path, ["chrome"], [[0, 65535, 32768, 250], [0, 0, 0, 0]])
    assert out == [["play", "dual-rumble", 250, 1.0, 0.5], ["reset"]]


def test_rumble_reaches_the_second_gamepad_and_firefox(node: str, tmp_path: Path) -> None:
    # pad 1 is the browser's second gamepad (readInput's order); Firefox's actuator takes the stronger motor
    out = rumble_calls(node, tmp_path, ["chrome", "firefox"], [[1, 16384, 49152, 250], [1, 0, 0, 0]])
    assert out == [["pulse", 0.75, 250], ["pulse", 0, 0]]


def test_rumble_on_a_phone_vibrates_it(node: str, tmp_path: Path) -> None:
    # touch controls and no gamepad: the phone's vibration, from 15 % (it has no strength); none without touch controls
    steps = [[0, 32768, 0, 250], [0, 3000, 0, 250], [0, 0, 0, 0]]
    assert rumble_calls(node, tmp_path, [], steps, show_touch=True) == [
        ["vibrate", 250],
        ["vibrate", 0],
        ["vibrate", 0],
    ]
    assert rumble_calls(node, tmp_path, [], steps[:1]) == []


def test_the_page_plays_type_9() -> None:
    assert (
        "else if(t===9){rumble(u[1],dv.getUint16(2,true),dv.getUint16(4,true),dv.getUint16(6,true));}" in page_script()
    )


def test_renewals_do_not_restart_the_effect(node: str, tmp_path: Path) -> None:
    # the game renews every 50 ms and changes up to every 10 ms; each playEffect cuts the last one: the same strength
    # within 150 ms is not played again (25/12/2026: no gamepad vibrated), a change of a quarter is
    steps = [[0, 65535, 0, 250]] * 5 + [[0, 65535, 3000, 250]] + [[0, 10000, 0, 250]]
    out = rumble_calls(node, tmp_path, ["chrome"], steps)
    assert out == [["play", "dual-rumble", 250, 1.0, 0.0], ["play", "dual-rumble", 250, 0.15, 0.0]]


def test_the_page_reports_its_rumble_to_the_host() -> None:
    script = page_script()
    assert "ws.send(JSON.stringify(Object.assign({type:'rumble'},rd)));" in script


VIEW_HARNESS = """
const els = {};
globalThis.document = {getElementById: id => (els[id] = els[id] || {style: {}, textContent: ''})};
const sent = [];
let ws = {readyState: 1, send: m => sent.push(m)};
%s
const out = [];
const snap = () => out.push([els.btnView.style.display, els.btnView.textContent]);
viewCan = false; showView(); snap();               // the host's option off: hidden
viewCan = true; showView(); snap();                // on: shown, its own player's view
for (let i = 0; i < 6; i++) { els.btnView.onclick(); snap(); }   // whole, players 1 to 4, mine again
els.btnView.onclick(); viewCan = false; showView(); snap();      // a pick stays shown with the option off, to go back
console.log(JSON.stringify({out, sent}));
"""


def test_the_view_button_cycles_and_sends_the_pick(node: str, tmp_path: Path) -> None:
    script = page_script()
    part = script[script.index("let viewPick") :]
    part = part[: part.index("};", part.index("btnView.onclick")) + 2]
    js = tmp_path / "view.js"
    js.write_text(VIEW_HARNESS % part, encoding="utf-8")
    done = subprocess.run([node, str(js)], capture_output=True, text=True, check=True)
    r = json.loads(done.stdout)
    shown = ["", "View: mine"]
    assert r["out"] == [
        ["none", "View: mine"],
        shown,
        ["", "View: whole screen"],
        ["", "View: player 1"],
        ["", "View: player 2"],
        ["", "View: player 3"],
        ["", "View: player 4"],
        shown,
        ["", "View: whole screen"],
    ]
    assert [json.loads(m)["pick"] for m in r["sent"]] == [5, 1, 2, 3, 4, 0, 5]
    assert "else if(t===10){viewCan=u[1]===1;showView();}" in script
