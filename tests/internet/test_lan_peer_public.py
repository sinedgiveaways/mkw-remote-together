"""internet/lan_peer.cjs's public games end to end on this PC: a host helper makes its game public, a player helper of
the same game browses, sees it and picks it, and the two connect with no code copied (the invitation and the response
go by encrypted Nostr messages, lan_lobby.cjs), through a small Nostr relay on loopback (MKW_INET_RELAYS: no
network). A player of another game sees nothing; a public game turned off leaves the list. The host knows each public
player by the player's own key (the identity line, the same in each session; only inside the encrypted request, with
its proof): it can kick one (who may ask again), block one (whose next request is refused, as the game's list says at
the start: blocked lines) and unblock it; a request whose proof is not its key's is ignored. A public host stopped
takes its game off the list before it exits; a game whose host vanished, picked, gets no answer and leaves the list.
The list gives each game's places and its host's name; the host gets each player's name; a game with its places
taken tells the next player it is full. A host with a password (sent as it is typed: said once): the list marks the game; a request without it or with
a wrong one is refused, with the right one the player joins. The host gets each friend's round trip (ping lines), a friend the host's.

Needs node-datachannel and @noble/curves (internet/README.md): skipped without them; MKW_TEST_NODE_PATH points Node
at them.
Usage: uv run pytest tests/internet/test_lan_peer_public.py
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
const {spawn}=require('node:child_process'),http=require('node:http'),crypto=require('node:crypto'),path=require('node:path');
const PEER=path.join(process.argv[2],'internet/lan_peer.cjs');
// ---- a Nostr relay on loopback: WebSocket text frames, REQ / EVENT, the filters kinds, #t, #p and since
const stored=[],conns=new Set();
const match=(f,e)=>(!f.kinds||f.kinds.includes(e.kind))&&(!f.since||e.created_at>=f.since)&&
 Object.keys(f).filter(k=>k[0]==='#').every(k=>e.tags.some(t=>t[0]===k.slice(1)&&f[k].includes(t[1])));
function frame(text){const b=Buffer.from(text),n=b.length;const h=n<126?Buffer.from([0x81,n]):n<65536?Buffer.from([0x81,126,n>>8,n&255]):
 Buffer.concat([Buffer.from([0x81,127]),Buffer.alloc(4),Buffer.from([n>>>24,n>>16&255,n>>8&255,n&255])]);return Buffer.concat([h,b]);}
const server=http.createServer();
server.on('upgrade',(req,sock)=>{
 const acc=crypto.createHash('sha1').update(req.headers['sec-websocket-key']+'258EAFA5-E914-47DA-95CA-C5AB0DC85B11').digest('base64');
 sock.write('HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: '+acc+'\r\n\r\n');
 const c={sock,subs:new Map(),send:t=>{try{sock.write(frame(t));}catch{}}};conns.add(c);let buf=Buffer.alloc(0);
 sock.on('data',d=>{buf=Buffer.concat([buf,d]);for(;;){if(buf.length<2)return;let n=buf[1]&127,o=2;if(n===126){if(buf.length<4)return;n=buf.readUInt16BE(2);o=4;}
  else if(n===127){if(buf.length<10)return;n=Number(buf.readBigUInt64BE(2));o=10;}if(buf.length<o+4+n)return;const mask=buf.subarray(o,o+4),op=buf[0]&15;
  const p=Buffer.from(buf.subarray(o+4,o+4+n));for(let i=0;i<n;i++)p[i]^=mask[i&3];buf=buf.subarray(o+4+n);
  if(op===8){conns.delete(c);sock.end();return;}if(op===1)onText(c,p.toString());}});
 sock.on('close',()=>conns.delete(c));sock.on('error',()=>{});});
function onText(c,t){const m=JSON.parse(t);
 if(m[0]==='REQ'){c.subs.set(m[1],m[2]);for(const e of stored)if(match(m[2],e))c.send(JSON.stringify(['EVENT',m[1],e]));}
 if(m[0]==='EVENT'){const e=m[1];if(e.kind>=30000&&e.kind<40000){for(let i=stored.length-1;i>=0;i--)if(stored[i].pubkey===e.pubkey&&stored[i].kind===e.kind)stored.splice(i,1);stored.push(e);}
  for(const x of conns)for(const[id,f]of x.subs)if(match(f,e))x.send(JSON.stringify(['EVENT',id,e]));c.send(JSON.stringify(['OK',e.id,true,'']));}}
function helper(role,game,relay,ident,env){
 const p=spawn(process.execPath,[PEER,role],{env:{...process.env,MKW_INET_TEST_LOCAL:'1',MKW_INET_RELAYS:relay,MKW_INET_TEST_PING_MS:'300',...env},stdio:['pipe','pipe','inherit']});
 p.lines=[];p.waiters=[];let buf='';
 p.stdout.on('data',d=>{buf+=d;let i;while((i=buf.indexOf('\n'))>=0){const l=buf.slice(0,i);buf=buf.slice(i+1);p.lines.push(l);p.waiters=p.waiters.filter(w=>!w(l));}});
 p.wait=(what,ms=20000)=>new Promise((ok,bad)=>{const f=l=>{if(l.startsWith('MKI '+what)){ok(l.split(' '));return true;}return false;};
  for(const l of p.lines)if(f(l))return;p.waiters.push(f);setTimeout(()=>bad(Error(role+': no '+what)),ms);});
 p.cmd=s=>p.stdin.write(s+'\n');p.cmd('game '+game);if(ident)p.cmd('identity '+ident);return p;}
const delay=ms=>new Promise(r=>setTimeout(r,ms));
server.listen(0,'127.0.0.1',async()=>{try{
 const relay='ws://127.0.0.1:'+server.address().port,G='0.16/1.9.0/811c9dc5',out={};
 const host=helper('host',G,relay),player=helper('guest',G,relay),other=helper('guest','0.16/1.8.0/811c9dc5',relay);
 const hex=s=>Buffer.from(s).toString('hex');
 await host.wait('ready');host.cmd('name '+hex('Hôte'));player.cmd('name '+hex('Joueur 1'));
 host.cmd('public on');await host.wait('public on');
 player.cmd('browse');other.cmd('browse');
 const seen=await player.wait('lobby ');out.friends=seen[3];out.places=seen[4];out.host_name=Buffer.from(seen[5],'hex').toString();
 player.cmd('pick '+seen[2]);await player.wait('lobby-asked');
 out.asked=(await host.wait('public-asked'))[2];
 await host.wait('peer-up 10.77.0.2');await player.wait('peer-up 10.77.0.1');out.connected=true;
 out.no_copy=!player.lines.some(l=>l.startsWith('MKI response'))&&!host.lines.some(l=>l.startsWith('MKI invitation'));
 await delay(500);out.other=other.lines.filter(l=>l.startsWith('MKI lobby ')).length;
 out.peer_id=(await host.wait('peer-id 10.77.0.2'))[3];
 out.player_name=Buffer.from((await host.wait('peer-name 10.77.0.2'))[3],'hex').toString();
 out.ping=+(await host.wait('ping 10.77.0.2'))[3];out.host_ping=+(await player.wait('ping 10.77.0.1'))[3];out.unlocked=seen[6];
 const ID='11'.repeat(32);
 const fresh=()=>{host.lines=host.lines.filter(l=>!/^MKI (peer|kicked|blocked|public-asked|answered)/.test(l));};
 const join=async()=>{fresh();const pl=helper('guest',G,relay,ID);pl.cmd('browse');const g=await pl.wait('lobby ');pl.cmd('pick '+g[2]);return pl;};
 // the first player kicked: told so, and it may come back
 fresh();host.cmd('kick 10.77.0.2');out.kicked_out=!!(await player.wait('kicked-out'));await host.wait('peer-down 10.77.0.2');
 const p2=await join();await host.wait('peer-up 10.77.0.2');out.back_after_kick=true;
 const key=(await host.wait('peer-id 10.77.0.2'))[3];fresh();
 // blocked: its next request is refused, from a new session of the same player too
 host.cmd('block 10.77.0.2');out.blocked=(await host.wait('blocked 10.77.0.2'))[3]===key;await p2.wait('kicked-out');
 await host.wait('peer-down 10.77.0.2');
 const p3=await join();out.refused=(await p3.wait('lobby-error'))[2];
 host.cmd('unblock '+key);const p4=await join();await host.wait('peer-up 10.77.0.2');out.back_after_unblock=true;
 // a forged proof (another key's) is ignored
 const L=require(path.join(process.argv[2],'internet/lan_lobby.cjs'));
 const f=new L.Lobby(G,{game:()=>{},gone:()=>{},trouble:()=>{},message:()=>{}},[relay]);f.connect();f.browse();await delay(800);
 const hk=[...f.games.values()][0].key;host.lines=host.lines.filter(l=>!l.startsWith('MKI public-asked'));
 f.tell(hk,{type:'join',who:'22'.repeat(32),proof:'33'.repeat(64)},L.POW);
 out.forged=await host.wait('public-asked',3000).then(()=>'taken',()=>'ignored');f.close();
 [p2,p3,p4].forEach(x=>x.stdin.end());
 host.cmd('public off');await host.wait('public off');
 const watcher=helper('guest',G,relay);watcher.cmd('browse');await delay(1500);
 out.after_off=watcher.lines.filter(l=>l.startsWith('MKI lobby ')).length;
 // a public host stopped (its stdin closed, as the game's Stop): its game leaves the list before it exits
 const h2=helper('host',G,relay);await h2.wait('ready');h2.cmd('public on');await h2.wait('public on');await delay(500);
 let t0=Date.now();const ended=new Promise(r=>h2.on('exit',r));h2.stdin.end();await ended;out.quit_ms=Date.now()-t0;
 const w2=helper('guest',G,relay);w2.cmd('browse');await delay(1500);
 out.after_quit=w2.lines.filter(l=>l.startsWith('MKI lobby ')).length;
 // a host with 2 places: the list says so, and a second player is told the game is full
 const h4=helper('host',G,relay);await h4.wait('ready');h4.cmd('places 2');h4.cmd('public on');await h4.wait('public on');
 const a=helper('guest',G,relay);a.cmd('browse');let g4;
 for(;;){g4=await a.wait('lobby ');if(g4[4]==='2')break;a.lines=a.lines.filter(l=>!l.startsWith('MKI lobby '));}
 out.small=g4[4];a.cmd('pick '+g4[2]);await a.wait('peer-up 10.77.0.1');
 const b=helper('guest',G,relay);b.cmd('browse');
 for(;;){const g=await b.wait('lobby ');if(g[2]===g4[2]){b.cmd('pick '+g[2]);break;}b.lines=b.lines.filter(l=>!l.startsWith('MKI lobby '));}
 out.full=(await b.wait('lobby-error'))[2];[h4,a,b].forEach(x=>x.stdin.end());
 // a host with a password: the list says so; no password or a wrong one is refused, the right one joins
 const h5=helper('host',G,relay);await h5.wait('ready');
 for(const typed of ['s','sé','sésame 4','sésame 42'])h5.cmd('password '+hex(typed));   // as the host types it
 out.pass_on=(await h5.wait('password'))[2];await delay(300);out.pass_said=h5.lines.filter(l=>l.startsWith('MKI password')).length;
 h5.cmd('public on');await h5.wait('public on');
 const tryPick=async pass=>{const c=helper('guest',G,relay);c.cmd('browse');
  for(;;){const g=await c.wait('lobby ');if(g[6]==='1'){c.cmd('pick '+g[2]+(pass?' '+hex(pass):''));break;}c.lines=c.lines.filter(l=>!l.startsWith('MKI lobby '));}
  const r=await Promise.race([c.wait('lobby-error').then(x=>x[2]),c.wait('peer-up 10.77.0.1').then(()=>'joined')]);c.stdin.end();return r;};
 out.no_pass=await tryPick('');out.bad_pass=await tryPick('sesame 42');out.good_pass=await tryPick('sésame 42');
 out.pass_secret=!h5.lines.some(l=>l.includes(hex('sésame 42')));h5.stdin.end();
 // a host gone without a word (killed): its game still listed, a pick gets no answer and takes it off the list
 const h3=helper('host',G,relay);await h3.wait('ready');h3.cmd('public on');await h3.wait('public on');await delay(500);
 h3.kill('SIGKILL');await delay(200);
 const p5=helper('guest',G,relay,null,{MKW_INET_TEST_PICK_MS:'1500'});p5.cmd('browse');const g5=await p5.wait('lobby ');
 p5.cmd('pick '+g5[2]);out.no_answer=(await p5.wait('lobby-error'))[2];out.forgot=!!(await p5.wait('lobby-gone '+g5[2],2000));
 console.log(JSON.stringify(out));[host,player,other,watcher,w2,p5].forEach(p=>p.stdin.end());setTimeout(()=>process.exit(0),500);
}catch(e){console.error(e.stack);process.exit(1);}});
"""


@pytest.fixture(scope="module")
def out(tmp_path_factory: pytest.TempPathFactory) -> dict:
    node = shutil.which("node")
    if not node:
        pytest.skip("no Node.js")
    env = {**os.environ}
    if os.environ.get("MKW_TEST_NODE_PATH"):
        env["NODE_PATH"] = os.environ["MKW_TEST_NODE_PATH"]
    probe = subprocess.run(
        [node, "-e", "require('node-datachannel'); require('@noble/curves/secp256k1')"],
        env=env, capture_output=True, check=False,
    )  # fmt: skip
    if probe.returncode:
        pytest.skip("node-datachannel or @noble/curves is not installed")
    f = tmp_path_factory.mktemp("public") / "driver.cjs"
    f.write_text(DRIVER, encoding="utf-8")
    done = subprocess.run([node, str(f), str(ROOT)], env=env, capture_output=True, text=True, timeout=120, check=False)
    assert done.returncode == 0, done.stderr[-2000:]
    return json.loads(done.stdout.strip().splitlines()[-1])


def test_a_player_sees_the_public_game_and_joins_with_no_code_copied(out: dict) -> None:
    assert out["friends"] == "0" and out["asked"] == "10.77.0.2"
    assert out["places"] == "12" and out["host_name"] == "Hôte" and out["player_name"] == "Joueur 1"
    assert out["connected"] and out["no_copy"]


def test_kick_block_and_unblock_by_the_players_own_key(out: dict) -> None:
    assert len(out["peer_id"]) == 64 and out["kicked_out"] and out["back_after_kick"]
    assert out["blocked"] and out["refused"] == "that-host-refused-you" and out["back_after_unblock"]
    assert out["forged"] == "ignored"


def test_another_game_sees_nothing_and_a_game_turned_off_leaves(out: dict) -> None:
    assert out["other"] == 0 and out["after_off"] == 0


def test_a_stopped_game_leaves_the_list_and_a_silent_one_is_dropped(out: dict) -> None:
    assert out["after_quit"] == 0 and out["quit_ms"] < 2500  # the game gives its helper 3 s (ov_inet_win.c)
    assert out["no_answer"] == "no-answer-from-that-game" and out["forgot"]


def test_a_game_with_its_places_taken_is_full(out: dict) -> None:
    assert out["small"] == "2" and out["full"] == "that-game-is-full"


def test_a_password_and_the_ping(out: dict) -> None:
    assert out["unlocked"] == "0" and out["pass_on"] == "on" and out["pass_said"] == 1  # once, not a line a key
    assert out["no_pass"] == "wrong-password" and out["bad_pass"] == "wrong-password" and out["good_pass"] == "joined"
    assert out["pass_secret"]  # the helper never prints it
    assert 0 <= out["ping"] < 1000 and 0 <= out["host_ping"] < 1000  # each friend's on the host, the host's on a friend
