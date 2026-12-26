"""internet/lan_peer.cjs end to end on this PC: a host and two friends' helpers (MKW_INET_TEST_LOCAL=1, WebRTC on
loopback, no STUN), the codes exchanged as players do, then a fake game on each PC: a friend's broadcast reaches the
host and the other friend, a datagram between two friends goes through the host, the host's broadcast reaches both,
a friend leaving is seen by the host, once; a second invitation, a wrong code and a used code are refused. Each code
carries the game of its PC (the game line: MKW Together's version, the game's, the mods' hash): a friend refuses the
invitation of another MKW Together, game version or mods, the host a response without it (an older MKW Together),
and a helper that got no game line takes no command. A friend's name (the name line, cleaned) reaches the host in
its response; a host with fewer places (the places line) makes no invitation beyond them.

Why: the game's LAN mode finds the others by broadcast and talks to each PC directly; over the internet the helper
must carry both for up to 12 PCs (the game's LAN maximum, 24 players), through the host since friends only reach it.
Needs node-datachannel (internet/README.md): skipped without it; MKW_TEST_NODE_PATH points Node at it.
Usage: uv run pytest tests/internet/test_lan_peer.py
"""

import json
import os
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[2]
DRIVER = r"""
'use strict';
// driven by test_lan_peer.py: a host and two friends' helpers on this PC (MKW_INET_TEST_LOCAL=1), each with a fake game
const {spawn}=require('node:child_process'),dgram=require('node:dgram'),path=require('node:path'),zlib=require('node:zlib');
const GAME='0.15/1.9.0/811c9dc5';
const R=require(path.join(process.argv[2],'internet/lan_route.cjs'));
const PEER=path.join(process.argv[2],'internet/lan_peer.cjs');
function helper(role,game=GAME){
 const p=spawn(process.execPath,[PEER,role],{env:{...process.env,MKW_INET_TEST_LOCAL:'1'},stdio:['pipe','pipe','inherit']});
 p.lines=[];p.waiters=[];let buf='';
 p.stdout.on('data',d=>{buf+=d;let i;while((i=buf.indexOf('\n'))>=0){const l=buf.slice(0,i);buf=buf.slice(i+1);p.lines.push(l);p.waiters=p.waiters.filter(w=>!w(l));}});
 p.wait=(what,ms=20000)=>new Promise((ok,bad)=>{const f=l=>{if(l.startsWith('MKI '+what)){ok(l.split(' '));return true;}return false;};
  for(const l of p.lines)if(f(l))return;p.waiters.push(f);setTimeout(()=>bad(Error(role+': no '+what)),ms);});
 p.cmd=s=>p.stdin.write(s+'\n');if(game)p.cmd('game '+game);return p;}
function game(ready){const port=+ready[2],token=Buffer.from(ready[3],'hex'),me=ready[4];const s=dgram.createSocket('udp4');const got=[];
 s.on('message',b=>{const f=R.unlocal(b,token);if(f&&f.type===R.DATA)got.push({from:R.ipText(f.rip),sport:f.rport,lport:f.lport,text:f.data.toString()});});
 return new Promise(ok=>s.bind(0,'127.0.0.1',()=>{s.send(R.local(token,R.REGISTER,49152,0,0),port,'127.0.0.1');
  ok({me,got,send:(ip,text)=>s.send(R.local(token,R.DATA,49152,ip,49152,Buffer.from(text)),port,'127.0.0.1'),close:()=>s.close()});}));}
const ip=t=>t.split('.').reduce((a,x)=>(a*256+ +x)>>>0,0),delay=ms=>new Promise(r=>setTimeout(r,ms));
(async()=>{
 const out={};const host=helper('host'),g1=helper('guest'),g2=helper('guest');
 const hr=await host.wait('ready');
 g1.cmd('name '+Buffer.from('  Zoé <b>!  ').toString('hex'));   // a name, cleaned on the way: letters and spaces kept
 for(const [g,name] of [[g1,'g1'],[g2,'g2']]){host.cmd('invite');const inv=await host.wait('invitation');host.lines=host.lines.filter(l=>!l.startsWith('MKI invitation'));
  out[name+'_ip']=inv[2];g.cmd('join '+inv[3]);const resp=await g.wait('response');host.cmd('answer '+resp[2]);await host.wait('answered '+inv[2]);
  await host.wait('peer-up '+inv[2]);await g.wait('peer-up 10.77.0.1');}
 g1.cmd('join '+'x');out.rejoin=(await g1.wait('bad-code'))[2];
 host.cmd('answer AAAA');out.badcode=(await host.wait('bad-code'))[2];
 const other=async g=>{host.lines=host.lines.filter(l=>!/^MKI (invitation|bad-code)/.test(l));host.cmd('invite');const inv=await host.wait('invitation');
  const x=helper('guest',g);x.cmd('join '+inv[3]);const why=(await x.wait('bad-code'))[2];x.stdin.end();return [why,inv[3]];};
 out.version=(await other('0.14/1.9.0/811c9dc5'))[0];out.gamever=(await other('0.15/1.8.0/811c9dc5'))[0];
 const [mods,inv]=await other('0.15/1.9.0/0badc0de');out.mods=mods;
 const o=JSON.parse(zlib.inflateRawSync(Buffer.from(inv,'base64url')).toString());
 const old=zlib.deflateRawSync(Buffer.from(JSON.stringify({v:1,app:'mkw-lan',type:'answer',sdp:'v=0\r\n',id:o.id,until:o.until}))).toString('base64url');
 host.lines=host.lines.filter(l=>!l.startsWith('MKI bad-code'));host.cmd('answer '+old);out.older=(await host.wait('bad-code'))[2];
 // the friends' names, the one of a response code; then the places: no invitation beyond them
 out.name_g1=Buffer.from((await host.wait('peer-name '+out.g1_ip))[3],'hex').toString();
 out.name_g2=host.lines.some(l=>l.startsWith('MKI peer-name '+out.g2_ip));
 host.lines=host.lines.filter(l=>!/^MKI (invitation|error)/.test(l));
 host.cmd('places 3');host.cmd('invite');out.no_place=(await host.wait('error'))[2];
 host.cmd('places 12');host.cmd('invite');out.place_again=!!(await host.wait('invitation'));
 const bare=helper('host','');await bare.wait('ready');bare.cmd('invite');out.nogame=(await bare.wait('error'))[2];bare.stdin.end();
 const H=await game(hr),G1=await game(await g1.wait('ready')),G2=await game(await g2.wait('ready'));
 await delay(300);
 G1.send(0xffffffff,'bcast-from-g1');G2.send(ip('10.77.0.1'),'g2-to-host');G1.send(ip(G2.me),'g1-to-g2');H.send(ip(G1.me),'host-to-g1');
 H.send(ip('10.77.0.255'),'bcast-from-host');
 await delay(800);
 out.host=H.got.map(x=>x.from+':'+x.text).sort();out.g1=G1.got.map(x=>x.from+':'+x.text).sort();out.g2=G2.got.map(x=>x.from+':'+x.text).sort();
 out.no_secret=!host.lines.concat(g1.lines,g2.lines).some(l=>/MKI (peer|answered)/.test(l)&&/[A-Za-z0-9_-]{100,}/.test(l));
 g2.stdin.end();await host.wait('peer-down '+out.g2_ip,10000).then(()=>out.down=true,()=>out.down=false);
 await delay(1500);out.downs=host.lines.filter(l=>l==='MKI peer-down '+out.g2_ip).length;   // once, not once a side
 console.log(JSON.stringify(out));[H,G1,G2].forEach(g=>g.close());[host,g1].forEach(p=>p.stdin.end());setTimeout(()=>process.exit(0),500);
})().catch(e=>{console.error(e.stack);process.exit(1);});
"""


@pytest.fixture(scope="module")
def out(tmp_path_factory: pytest.TempPathFactory) -> dict:
    node = shutil.which("node")
    if not node:
        pytest.skip("no Node.js")
    env = {**os.environ}
    if os.environ.get("MKW_TEST_NODE_PATH"):
        env["NODE_PATH"] = os.environ["MKW_TEST_NODE_PATH"]
    probe = subprocess.run([node, "-e", "require('node-datachannel')"], env=env, capture_output=True, check=False)
    if probe.returncode:
        pytest.skip("node-datachannel is not installed")
    f = tmp_path_factory.mktemp("lan") / "driver.cjs"
    f.write_text(DRIVER, encoding="utf-8")
    done = subprocess.run([node, str(f), str(ROOT)], env=env, capture_output=True, text=True, timeout=120, check=False)
    assert done.returncode == 0, done.stderr[-2000:]
    return json.loads(done.stdout.strip().splitlines()[-1])


def test_friends_get_their_addresses(out: dict) -> None:
    assert (out["g1_ip"], out["g2_ip"]) == ("10.77.0.2", "10.77.0.3")


def test_broadcasts_reach_every_other_pc(out: dict) -> None:
    assert "10.77.0.2:bcast-from-g1" in out["host"] and "10.77.0.2:bcast-from-g1" in out["g2"]
    assert "10.77.0.1:bcast-from-host" in out["g1"] and "10.77.0.1:bcast-from-host" in out["g2"]
    assert not any(x.endswith("bcast-from-g1") for x in out["g1"])  # not back to the sender


def test_datagrams_reach_their_pc_only(out: dict) -> None:
    assert "10.77.0.2:g1-to-g2" in out["g2"] and "10.77.0.3:g2-to-host" in out["host"]
    assert "10.77.0.1:host-to-g1" in out["g1"]
    assert not any("g1-to-g2" in x for x in out["host"] + out["g1"])


def test_wrong_and_repeated_codes_are_refused(out: dict) -> None:
    assert out["rejoin"] == "already-joined" and out["badcode"] == "not-a-code"


def test_a_code_of_another_game_is_refused(out: dict) -> None:
    assert out["version"] == "the-host-runs-MKW-Together-0.15,-this-PC-0.14:-use-the-same-version"
    assert out["gamever"] == "the-host-runs-the-game-1.9.0,-this-PC-1.8.0:-use-the-same-version"
    assert out["mods"] == "the-host-has-other-mods-on:-turn-on-the-same-mods"
    assert out["older"] == "made-by-an-older-MKW-Together:-the-friend-should-update-it"
    assert out["nogame"] == "no-game-line"  # the game says which game before any code


def test_a_friend_leaving_is_seen_and_no_code_is_printed_elsewhere(out: dict) -> None:
    assert out["down"] and out["no_secret"] and out["downs"] == 1


def test_a_friends_name_and_the_places(out: dict) -> None:
    assert out["name_g1"] == "Zoé b" and out["name_g2"] is False  # a friend with no name: no line
    assert out["no_place"] == "no-place" and out["place_again"]
