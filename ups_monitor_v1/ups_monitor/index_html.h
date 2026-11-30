// index_html.h  -  UPS Command Center UI v2 (drop-in replacement, same folder as the .ino)
// New: speed-reactive charge (rising bubbles) / discharge (falling drops) battery animation,
//      runtime + time-to-full forecast, learned drain rate, outage statistics, polished light/dark themes.
#pragma once
#include <pgmspace.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en" data-theme="dark"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#050810">
<title>UPS Command Center</title>
<style>
:root{--bg:#050810;--pn:#0e1630;--pn2:#131d3b;--bd:#1f2d57;--tx:#e6ecff;--mu:#7f8db5;--ac:#22d3ee;--ok:#22c55e;--wn:#f59e0b;--er:#ef4444;--c1:#22d3ee;--c2:#3b82f6;--c3:#a78bfa;--c4:#f59e0b;--c5:#22c55e;--st:var(--ok);--pre:#04070d;--prc:#9ff3c3;--prf:#9fd0ff;--mono:ui-monospace,SFMono-Regular,Consolas,monospace}
[data-theme=light]{--bg:#eef2fb;--pn:#fff;--pn2:#f1f4fc;--bd:#d5ddf0;--tx:#16203b;--mu:#5b6a94;--ac:#0891b2;--ok:#16a34a;--wn:#d97706;--er:#dc2626;--c1:#0891b2;--c3:#7c3aed;--c4:#d97706;--c5:#16a34a;--pre:#f1f5fb;--prc:#0b6b3a;--prf:#1d4ed8}
body[data-state=on]{--st:var(--ok)}body[data-state=bat]{--st:var(--wn)}body[data-state=low],body[data-state=flt]{--st:var(--er)}body[data-state=tst]{--st:var(--c3)}body[data-state=avr]{--st:var(--c1)}body[data-state=off]{--st:var(--mu)}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}[hidden]{display:none!important}html{scroll-behavior:smooth}
body{margin:0;background:var(--bg);color:var(--tx);font:14px/1.45 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;min-height:100vh;overflow-x:hidden;transition:background .3s,color .3s}
body::before{content:"";position:fixed;inset:0;pointer-events:none;background:radial-gradient(800px 420px at 85% -8%,rgba(34,211,238,.09),transparent),radial-gradient(700px 400px at -5% 105%,rgba(167,139,250,.08),transparent),linear-gradient(rgba(127,141,181,.05) 1px,transparent 1px),linear-gradient(90deg,rgba(127,141,181,.05) 1px,transparent 1px);background-size:auto,auto,38px 38px,38px 38px}
[data-theme=dark] body::after{content:"";position:fixed;inset:0;pointer-events:none;opacity:.3;background:repeating-linear-gradient(0deg,rgba(0,0,0,.18) 0 1px,transparent 1px 3px)}
[data-theme=light] .card{box-shadow:0 1px 2px rgba(22,32,59,.06),0 6px 18px -10px rgba(22,32,59,.18)}
.ic{width:1em;height:1em;fill:none;stroke:currentColor;stroke-width:2;stroke-linecap:round;stroke-linejoin:round;flex:none;vertical-align:-.15em}
.ic.big{width:54px;height:54px}
.app{display:grid;grid-template-columns:232px 1fr;min-height:100vh;position:relative;z-index:1}
.side{position:sticky;top:0;height:100vh;padding:18px 14px;border-right:1px solid var(--bd);background:linear-gradient(180deg,var(--pn),transparent);display:flex;flex-direction:column;gap:6px}
.brand{display:flex;align-items:center;gap:11px;padding:4px 8px 16px}.brand b{display:block;letter-spacing:.14em;font-size:15px}.brand small{color:var(--mu);font-size:11px;letter-spacing:.08em;text-transform:uppercase}
.logo{width:40px;height:40px;border-radius:12px;display:grid;place-items:center;font-size:22px;color:#041018;background:linear-gradient(135deg,var(--c1),var(--c3));box-shadow:0 0 18px rgba(34,211,238,.35)}
.nv{display:flex;align-items:center;gap:12px;padding:11px 14px;border-radius:12px;color:var(--mu);background:none;border:0;font:inherit;cursor:pointer;position:relative;width:100%;text-align:left;transition:.2s}
.nv .ic{font-size:19px}.nv:hover{color:var(--tx);background:rgba(127,141,181,.12)}.nv.on{color:var(--tx);background:rgba(34,211,238,.12)}
.nv.on::before{content:"";position:absolute;left:-14px;top:18%;bottom:18%;width:3px;border-radius:3px;background:var(--ac);box-shadow:0 0 10px var(--ac)}
.nv i{margin-left:auto;font:700 10px/16px var(--mono);font-style:normal;min-width:18px;text-align:center;border-radius:9px;background:var(--er);color:#fff}
.sf{margin-top:auto;padding:10px;border:1px solid var(--bd);border-radius:12px;font-size:12px;color:var(--mu);font-family:var(--mono);word-break:break-all}
main{padding:18px 22px 30px;min-width:0;max-width:1400px;width:100%}
.top{display:flex;flex-wrap:wrap;gap:12px;align-items:center;justify-content:space-between;margin-bottom:16px}
.crumb{font:11px var(--mono);letter-spacing:.12em;text-transform:uppercase;color:var(--ac)}h1{margin:2px 0 0;font-size:24px;letter-spacing:.01em}h2{margin:0;font-size:15px}
.tr{display:flex;gap:8px;flex-wrap:wrap;align-items:center}
.pill{display:inline-flex;align-items:center;gap:7px;background:var(--pn);border:1px solid var(--bd);border-radius:99px;padding:6px 12px;font:12px var(--mono);color:var(--mu)}
.pill b{color:var(--tx);font-weight:600}.dot{width:8px;height:8px;border-radius:50%;background:var(--mu)}
.dot.live{background:var(--ok);box-shadow:0 0 0 0 var(--ok);animation:ping 1.8s infinite}.dot.stale{background:var(--wn)}.dot.lost{background:var(--er)}
@keyframes ping{70%{box-shadow:0 0 0 8px transparent}100%{box-shadow:0 0 0 0 transparent}}
.ib{position:relative;width:36px;height:36px;border-radius:50%;display:grid;place-items:center;background:var(--pn);border:1px solid var(--bd);color:var(--tx);cursor:pointer;font-size:17px;transition:.2s}.ib:hover{border-color:var(--ac);color:var(--ac)}
.ib em{position:absolute;top:-4px;right:-4px;min-width:17px;height:17px;border-radius:9px;background:var(--er);color:#fff;font:700 10px/17px var(--mono);text-align:center;font-style:normal}
.banner{display:flex;gap:10px;align-items:center;padding:10px 14px;border-radius:12px;margin-bottom:12px;border:1px solid;animation:in .3s}.banner.e{background:rgba(239,68,68,.12);border-color:var(--er);color:var(--er)}.banner.w{background:rgba(245,158,11,.12);border-color:var(--wn);color:var(--wn)}.banner.i{background:rgba(245,158,11,.12);border-color:var(--wn);color:var(--tx)}
.card{background:linear-gradient(160deg,var(--pn),var(--pn2));border:1px solid var(--bd);border-radius:16px;padding:16px;position:relative;min-width:0;transition:transform .2s,border-color .25s}
.card::before{content:"";position:absolute;top:-1px;left:18px;width:38px;height:2px;background:var(--ac);border-radius:2px;opacity:.8}
.card:hover{transform:translateY(-2px);border-color:var(--ac)}.card.w{border-color:var(--wn)}.card.e{border-color:var(--er)}
.lbl{display:flex;align-items:center;gap:7px;font:11px var(--mono);text-transform:uppercase;letter-spacing:.09em;color:var(--mu)}.lbl .ic{font-size:14px;color:var(--ac)}
.mu{color:var(--mu)}.sub{font-size:12px;color:var(--mu);min-height:17px;font-family:var(--mono)}
.page{animation:in .35s ease}@keyframes in{from{opacity:0;transform:translateY(8px)}to{opacity:1;transform:none}}
.g2{display:grid;grid-template-columns:repeat(auto-fit,minmax(330px,1fr));gap:14px;margin-bottom:14px}.g3{display:grid;grid-template-columns:repeat(auto-fit,minmax(260px,1fr));gap:14px;margin-bottom:14px}
.hero{display:grid;grid-template-columns:1.6fr 1fr 1fr;gap:14px;margin-bottom:14px}
.core{display:flex;gap:18px;align-items:center;border-color:var(--st);box-shadow:0 0 24px -10px var(--st)}
.orb{position:relative;width:128px;height:128px;flex:none;display:grid;place-items:center;color:var(--st)}.orb svg:first-child{position:absolute;inset:0;width:100%;height:100%}.orb .ic{position:relative}
.orb circle{fill:none;stroke:var(--st)}.o1{stroke-width:2;stroke-dasharray:4 9;animation:spin 18s linear infinite;transform-origin:center}.o2{stroke-width:1;opacity:.5}.o3{stroke-width:6;opacity:.14}
[data-state=tst] .o1{animation-duration:2.5s}[data-state=low] .orb,[data-state=flt] .orb{animation:pulse 1.2s infinite}[data-state=bat] .orb{animation:pulse 2.4s infinite}
@keyframes spin{to{transform:rotate(360deg)}}@keyframes pulse{50%{opacity:.55}}
.stt{font-size:30px;font-weight:800;letter-spacing:.03em;color:var(--st);margin:4px 0}
.chips{display:flex;flex-wrap:wrap;gap:7px;margin-top:12px}.bd{display:inline-flex;gap:6px;align-items:center;padding:4px 10px;border-radius:8px;background:var(--pn2);border:1px solid var(--bd);font:12px var(--mono)}.bd .ic{color:var(--ac)}
.ringc{display:flex;flex-direction:column;align-items:center;justify-content:center;text-align:center}
.ring{position:relative;width:150px;max-width:100%;margin:8px auto 0}.ring svg{width:100%;display:block}.ring circle{fill:none;stroke-width:9}.ring .bg{stroke:var(--bd)}.ring .fg{stroke-linecap:round;transition:stroke-dashoffset .8s cubic-bezier(.3,.8,.3,1),stroke .3s}
.rv{position:absolute;inset:0;display:flex;flex-direction:column;align-items:center;justify-content:center}.rv b{font:700 30px/1 var(--mono)}.rv span{font:11px var(--mono);color:var(--mu)}
canvas.fxm{width:132px;height:168px;display:block;margin:6px auto 2px}
canvas.fxb{width:100%;max-width:300px;height:330px;display:block;margin:0 auto}
.bstate{font:600 12px var(--mono);margin-top:2px;min-height:16px}.bstate.chg{color:var(--ok)}.bstate.dis{color:var(--wn)}
.flow{display:grid;grid-template-columns:1fr 72px 1fr 72px 1fr;align-items:center;margin-top:12px}
.fn{background:var(--pn2);border:1px solid var(--bd);border-radius:14px;padding:14px;transition:.4s;min-width:0}.fn.act{border-color:var(--st);box-shadow:0 0 18px -8px var(--st)}.fn.dim{opacity:.5}
.fn b{display:block;font:700 26px/1.2 var(--mono);margin-top:6px}.fn span{font:12px var(--mono);color:var(--mu)}
#nM{grid-column:1}#f1{grid-column:2}#nU{grid-column:3}#f2{grid-column:4}#nL{grid-column:5}#f3{grid-column:3;grid-row:2}#nB{grid-column:3;grid-row:3}
.cn{height:6px;border-radius:3px;background:var(--bd);position:relative;overflow:hidden;margin:0 6px}.cn.m{--cc:var(--ok)}.cn.b{--cc:var(--wn)}.cn.o{--cc:var(--st)}.cn.chg{--cc:var(--ok)}.cn.dis{--cc:var(--wn)}
.cn.on::after{content:"";position:absolute;inset:0;background:repeating-linear-gradient(90deg,var(--cc) 0 8px,transparent 8px 20px);background-size:20px 100%;animation:mv var(--sp,.7s) linear infinite}
.cn.v{width:6px;height:40px;justify-self:center;margin:6px 0}.cn.v.on::after{background:repeating-linear-gradient(180deg,var(--cc) 0 8px,transparent 8px 20px);background-size:100% 20px;animation-name:mvv}.cn.rev::after{animation-direction:reverse}
@keyframes mv{to{background-position:20px 0}}@keyframes mvv{to{background-position:0 20px}}
.kpis{display:grid;grid-template-columns:repeat(auto-fit,minmax(200px,1fr));gap:14px;margin-bottom:14px}
.val{margin:6px 0 2px;display:flex;align-items:baseline;gap:5px}.val b{font:700 30px/1.1 var(--mono)}.val u{text-decoration:none;color:var(--mu);font:13px var(--mono)}
.kp.fl .val b{animation:fl .6s}@keyframes fl{0%{color:var(--ac);text-shadow:0 0 12px var(--ac)}}
canvas.sp{width:100%;height:34px;display:block;margin-top:8px}
.vb{margin:10px 0}.vb .t{display:flex;justify-content:space-between;font:12px var(--mono);color:var(--mu);margin-bottom:5px}.vb .bar{height:10px;border-radius:6px;background:var(--bd);position:relative;overflow:visible}
.vb .bar i{display:block;height:100%;border-radius:6px;transition:width .6s}.vb .bar s{position:absolute;top:-4px;bottom:-4px;width:2px;background:var(--wn)}
.al{display:flex;gap:10px;align-items:flex-start;padding:9px 0;border-bottom:1px solid var(--bd)}.al:last-child{border:0}.al .ic{font-size:18px;margin-top:2px}.al.e .ic{color:var(--er)}.al.w .ic{color:var(--wn)}.al.k .ic{color:var(--ok)}.al small{display:block;color:var(--mu)}
.fcv{font:800 34px/1.1 var(--mono);margin:8px 0 2px;color:var(--tx)}.fcv.dis{color:var(--wn)}.fcv.chg{color:var(--ok)}.fcv.low{color:var(--er)}
.cf{display:inline-block;padding:2px 8px;border-radius:99px;font:600 10px var(--mono);letter-spacing:.06em;text-transform:uppercase;border:1px solid var(--bd);color:var(--mu);margin-left:6px;vertical-align:2px}.cf.good{color:var(--ok);border-color:var(--ok)}.cf.rough{color:var(--wn);border-color:var(--wn)}
.tb{display:flex;justify-content:space-between;align-items:center;gap:10px;flex-wrap:wrap;margin-bottom:12px}
.seg{display:flex;background:var(--pn);border:1px solid var(--bd);border-radius:11px;overflow:hidden}.seg button{background:none;border:0;color:var(--mu);padding:8px 14px;font:12px var(--mono);cursor:pointer;transition:.2s}.seg button.on{background:var(--ac);color:#041018;font-weight:700}
.ch{display:flex;justify-content:space-between;align-items:center;gap:8px;flex-wrap:wrap;margin-bottom:8px;font-weight:600}.lg{font:12px var(--mono);color:var(--mu);font-weight:400}.lg i{display:inline-block;width:10px;height:10px;border-radius:3px;margin:0 5px 0 12px;vertical-align:-1px}.lg b{color:var(--tx)}
canvas.cv{width:100%;height:260px;display:block;touch-action:pan-y;cursor:crosshair}.big canvas.cv{height:380px}
.btn{display:inline-flex;align-items:center;gap:8px;background:var(--pn2);color:var(--tx);border:1px solid var(--bd);border-radius:11px;padding:9px 15px;font:inherit;cursor:pointer;transition:.18s;position:relative}
.btn:hover{border-color:var(--ac);color:var(--ac)}.btn:active{transform:scale(.96)}.btn.pri{background:var(--ac);border-color:var(--ac);color:#041018;font-weight:600}.btn.pri:hover{color:#041018;filter:brightness(1.1)}.btn.dng{border-color:var(--er);color:var(--er)}.btn.sel{border-color:var(--ac);box-shadow:0 0 0 1px var(--ac);color:var(--ac)}
.btn.busy{pointer-events:none;color:transparent!important}.btn.busy::after{content:"";position:absolute;width:16px;height:16px;left:50%;top:50%;margin:-8px;border:2px solid var(--ac);border-top-color:transparent;border-radius:50%;animation:spin .7s linear infinite}
.ctl{display:flex;flex-wrap:wrap;gap:8px;margin:12px 0}
.bits{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:10px}
.bit{background:var(--pn2);border:1px solid var(--bd);border-radius:12px;padding:10px;opacity:.6;transition:.3s}.bit span{font:11px var(--mono);color:var(--mu)}.bit b{display:block;font-size:13px;margin:2px 0}.bit small{display:block;color:var(--mu);font-size:11px;min-height:30px}.bit em{font:11px var(--mono);font-style:normal;color:var(--mu)}
.bit.on{opacity:1;border-color:var(--ac);box-shadow:0 0 14px -8px var(--ac)}.bit.on.w{border-color:var(--wn)}.bit.on.e{border-color:var(--er)}.bit.on em{color:var(--tx)}
table{width:100%;border-collapse:collapse;font:13px var(--mono)}th,td{padding:8px 6px;text-align:right;border-bottom:1px solid var(--bd)}th:first-child,td:first-child{text-align:left}th{color:var(--mu);font-weight:500;font-size:11px;text-transform:uppercase}tr:last-child td{border:0}
dl{display:grid;grid-template-columns:auto 1fr;gap:8px 14px;margin:10px 0 0;font:13px var(--mono)}dt{color:var(--mu)}dd{margin:0;text-align:right;font-weight:600;word-break:break-word}
pre{background:var(--pre);color:var(--prc);border:1px solid var(--bd);border-radius:12px;padding:12px;margin:8px 0 0;overflow:auto;font:12px/1.5 var(--mono);white-space:pre-wrap;word-break:break-all}pre.t{height:230px}pre.fr{color:var(--prf)}
input[type=text]{flex:1;min-width:120px;background:var(--pn2);border:1px solid var(--bd);color:var(--tx);border-radius:11px;padding:9px 12px;font:13px var(--mono)}input[type=month]{background:var(--pn2);border:1px solid var(--bd);color:var(--tx);border-radius:8px;padding:5px;font:12px var(--mono);color-scheme:dark}[data-theme=light] input[type=month]{color-scheme:light}input:focus,button:focus-visible{outline:2px solid var(--ac);outline-offset:1px}
.evs{display:grid;grid-template-columns:repeat(3,1fr);gap:10px;margin-bottom:14px}.evs .card{text-align:center;padding:12px}.evs b{font:700 28px var(--mono)}
.tl{position:relative;padding-left:22px;max-height:560px;overflow:auto}.tl::before{content:"";position:absolute;left:7px;top:6px;bottom:6px;width:2px;background:var(--bd)}
.ev{position:relative;display:flex;gap:10px;align-items:flex-start;padding:9px 0}.ev::before{content:"";position:absolute;left:-19px;top:14px;width:10px;height:10px;border-radius:50%;background:var(--c);box-shadow:0 0 8px var(--c)}
.ev .ic{color:var(--c);font-size:17px;margin-top:2px}.ev time{margin-left:auto;font:12px var(--mono);color:var(--mu);white-space:nowrap}.ev.new{animation:evin .8s}@keyframes evin{from{background:rgba(34,211,238,.18);transform:translateX(-10px);opacity:0}}
.sig{display:flex;gap:5px;align-items:flex-end;height:46px}.sig i{width:10px;border-radius:3px;background:var(--bd);transition:.4s}.sig i.on{background:var(--ac)}
.bw{display:flex;gap:20px;align-items:center;flex-wrap:wrap;justify-content:center}
.mdl{display:none;position:fixed;inset:0;z-index:50;place-items:center;background:rgba(2,5,12,.7);padding:20px}.mdl.show{display:grid;animation:in .2s}.mdl .card{max-width:380px;width:100%}.mdl .card:hover{transform:none}
#toast{position:fixed;left:50%;bottom:90px;transform:translate(-50%,20px);background:var(--pn);border:1px solid var(--ac);padding:10px 18px;border-radius:12px;opacity:0;pointer-events:none;transition:.25s;z-index:60;display:flex;gap:8px;align-items:center;max-width:90vw;box-shadow:0 10px 30px -10px rgba(0,0,0,.5)}#toast.show{opacity:1;transform:translate(-50%,0)}#toast.e{border-color:var(--er)}
.bnav{display:none}
.sk .val b,.sk .stt,.sk .rv b,.sk .fcv{color:transparent!important;background:linear-gradient(90deg,var(--pn2),var(--bd),var(--pn2));background-size:200% 100%;animation:sh 1.2s infinite;border-radius:6px}@keyframes sh{to{background-position:-200% 0}}
@media(max-width:1000px){.hero{grid-template-columns:1fr 1fr}.core{grid-column:1/-1}}
@media(max-width:900px){.app{grid-template-columns:1fr}.side{display:none}main{padding:14px 12px 96px}h1{font-size:20px}
.bnav{display:flex;position:fixed;left:0;right:0;bottom:0;z-index:30;background:var(--pn);border-top:1px solid var(--bd);padding:4px 4px calc(4px + env(safe-area-inset-bottom,0px))}
.bnav .nv{flex-direction:column;gap:2px;font-size:10px;padding:7px 0;flex:1;text-align:center;justify-content:center;border-radius:10px}.bnav .nv .ic{font-size:20px}.bnav .nv i{position:absolute;top:2px;right:18%;margin:0}.bnav .nv.on::before{left:25%;right:25%;top:-4px;bottom:auto;width:auto;height:3px}}
@media(max-width:700px){.flow{grid-template-columns:1fr}.flow>*{grid-column:1!important;grid-row:auto!important}#nM{order:1}#f1{order:2}#nU{order:3}#f2{order:4}#nL{order:5}#f3{display:none}#nB{order:6;margin-top:10px}
.cn{width:6px;height:36px;justify-self:center;margin:6px 0}.cn.on::after{background:repeating-linear-gradient(180deg,var(--cc) 0 8px,transparent 8px 20px);background-size:100% 20px;animation-name:mvv}.big canvas.cv{height:280px}.g2{grid-template-columns:1fr}}
@media(max-width:520px){.hero{grid-template-columns:1fr}.core{flex-direction:column;text-align:center}.stt{font-size:25px}.chips{justify-content:center}.pill.hm{display:none}.evs{grid-template-columns:1fr 1fr 1fr}}
@media(prefers-reduced-motion:reduce){*,::before,::after{animation:none!important;transition:none!important}html{scroll-behavior:auto}}
</style></head>
<body data-state="off" class="sk">
<svg width="0" height="0" style="position:absolute"><defs>
<symbol id="i-bolt" viewBox="0 0 24 24"><path d="M13 2 3 14h9l-1 8 10-12h-9z"/></symbol>
<symbol id="i-grid" viewBox="0 0 24 24"><rect x="3" y="3" width="7" height="9" rx="1"/><rect x="14" y="3" width="7" height="5" rx="1"/><rect x="14" y="12" width="7" height="9" rx="1"/><rect x="3" y="16" width="7" height="5" rx="1"/></symbol>
<symbol id="i-chart" viewBox="0 0 24 24"><path d="M22 12h-4l-3 9L9 3l-3 9H2"/></symbol>
<symbol id="i-battery" viewBox="0 0 24 24"><rect x="2" y="7" width="16" height="10" rx="2"/><path d="M22 11v2M6 11v2M10 11v2"/></symbol>
<symbol id="i-cpu" viewBox="0 0 24 24"><rect x="4" y="4" width="16" height="16" rx="2"/><rect x="9" y="9" width="6" height="6"/><path d="M9 1v3M15 1v3M9 20v3M15 20v3M20 9h3M20 14h3M1 9h3M1 14h3"/></symbol>
<symbol id="i-bell" viewBox="0 0 24 24"><path d="M18 8a6 6 0 0 0-12 0c0 7-3 9-3 9h18s-3-2-3-9M13.7 21a2 2 0 0 1-3.4 0"/></symbol>
<symbol id="i-sliders" viewBox="0 0 24 24"><path d="M4 21v-7M4 10V3M12 21v-9M12 8V3M20 21v-5M20 12V3M1 14h6M9 8h6M17 16h6"/></symbol>
<symbol id="i-wifi" viewBox="0 0 24 24"><path d="M5 12.5a10 10 0 0 1 14 0M8.5 16a5 5 0 0 1 7 0M12 20h.01M2 9a15 15 0 0 1 20 0"/></symbol>
<symbol id="i-sun" viewBox="0 0 24 24"><circle cx="12" cy="12" r="4"/><path d="M12 2v2M12 20v2M4.9 4.9l1.4 1.4M17.7 17.7l1.4 1.4M2 12h2M20 12h2M4.9 19.1l1.4-1.4M17.7 6.3l1.4-1.4"/></symbol>
<symbol id="i-moon" viewBox="0 0 24 24"><path d="M21 12.8A9 9 0 1 1 11.2 3a7 7 0 0 0 9.8 9.8z"/></symbol>
<symbol id="i-down" viewBox="0 0 24 24"><path d="M21 15v4a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-4M7 10l5 5 5-5M12 15V3"/></symbol>
<symbol id="i-plug" viewBox="0 0 24 24"><path d="M12 22v-5M9 8V2M15 8V2M18 8v5a6 6 0 0 1-12 0V8z"/></symbol>
<symbol id="i-gauge" viewBox="0 0 24 24"><path d="M12 14l4-4M3.3 19a10 10 0 1 1 17.4 0"/></symbol>
<symbol id="i-therm" viewBox="0 0 24 24"><path d="M14 14.8V4a2 2 0 0 0-4 0v10.8a4 4 0 1 0 4 0z"/></symbol>
<symbol id="i-wave" viewBox="0 0 24 24"><path d="M2 12c2-7 4-7 6 0s4 7 6 0 4-7 6 0"/></symbol>
<symbol id="i-clock" viewBox="0 0 24 24"><circle cx="12" cy="12" r="10"/><path d="M12 6v6l4 2"/></symbol>
<symbol id="i-alert" viewBox="0 0 24 24"><path d="M10.3 3.9 1.8 18a2 2 0 0 0 1.7 3h17a2 2 0 0 0 1.7-3L13.7 3.9a2 2 0 0 0-3.4 0zM12 9v4M12 17h.01"/></symbol>
<symbol id="i-check" viewBox="0 0 24 24"><circle cx="12" cy="12" r="10"/><path d="m8 12 3 3 5-6"/></symbol>
<symbol id="i-info" viewBox="0 0 24 24"><circle cx="12" cy="12" r="10"/><path d="M12 16v-4M12 8h.01"/></symbol>
<symbol id="i-copy" viewBox="0 0 24 24"><rect x="9" y="9" width="13" height="13" rx="2"/><path d="M5 15H4a2 2 0 0 1-2-2V4a2 2 0 0 1 2-2h9a2 2 0 0 1 2 2v1"/></symbol>
<symbol id="i-term" viewBox="0 0 24 24"><path d="m4 17 6-6-6-6M12 19h8"/></symbol>
<symbol id="i-play" viewBox="0 0 24 24"><path d="M6 4l14 8-14 8z"/></symbol>
<symbol id="i-x" viewBox="0 0 24 24"><circle cx="12" cy="12" r="10"/><path d="m15 9-6 6M9 9l6 6"/></symbol>
<symbol id="i-refresh" viewBox="0 0 24 24"><path d="M3 12a9 9 0 0 1 15-6.7L21 8M21 3v5h-5M21 12a9 9 0 0 1-15 6.7L3 16M3 21v-5h5"/></symbol>
<symbol id="i-vol" viewBox="0 0 24 24"><path d="M11 5 6 9H2v6h4l5 4zM15.5 8.5a5 5 0 0 1 0 7"/></symbol>
<symbol id="i-mute" viewBox="0 0 24 24"><path d="M11 5 6 9H2v6h4l5 4zM22 9l-6 6M16 9l6 6"/></symbol>
<symbol id="i-link" viewBox="0 0 24 24"><path d="M10 13a5 5 0 0 0 7 0l3-3a5 5 0 0 0-7-7l-1 1M14 11a5 5 0 0 0-7 0l-3 3a5 5 0 0 0 7 7l1-1"/></symbol>
<symbol id="i-trend" viewBox="0 0 24 24"><path d="M3 17l6-6 4 4 8-8M14 7h7v7"/></symbol>
</defs></svg>

<div class="app">
<aside class="side"><div class="brand"><span class="logo"><svg class="ic"><use href="#i-bolt"/></svg></span><div><b>UPS</b><small>Command Center</small></div></div>
<nav id="nav"></nav><div class="sf" id="sf">--</div></aside>
<main>
<header class="top"><div><div class="crumb" id="crumb">UPS</div><h1 id="ptitle">Command Center</h1></div>
<div class="tr"><span class="pill"><i class="dot" id="ld"></i><b id="lt">CONNECTING</b></span><span class="pill hm"><svg class="ic"><use href="#i-wifi"/></svg><b id="wf">--</b></span><span class="pill hm"><svg class="ic"><use href="#i-clock"/></svg><b id="clk">--:--:--</b></span><span class="pill hm">UP <b id="upt">--</b></span>
<button class="ib" id="bell" title="Active alerts"><svg class="ic"><use href="#i-bell"/></svg><em id="bc" hidden>0</em></button><button class="ib" id="theme" title="Toggle light / dark"><svg class="ic"><use id="thu" href="#i-sun"/></svg></button></div></header>
<div id="bn1" class="banner e" hidden><svg class="ic"><use href="#i-wifi"/></svg><span></span></div>
<div id="bn2" class="banner w" hidden><svg class="ic"><use href="#i-alert"/></svg><span></span></div>
<div id="bn3" class="banner i" hidden><svg class="ic"><use href="#i-battery"/></svg><span></span></div>

<section class="page" id="p-ov">
 <div class="hero">
  <div class="card core"><div class="orb"><svg viewBox="0 0 160 160"><circle class="o3" cx="80" cy="80" r="70"/><circle class="o1" cx="80" cy="80" r="70"/><circle class="o2" cx="80" cy="80" r="56"/></svg><svg class="ic big"><use id="orbU" href="#i-bolt"/></svg></div>
   <div><div class="lbl"><svg class="ic"><use href="#i-bolt"/></svg>System status</div><div class="stt" id="stTxt">--</div><div class="mu" id="stDesc">Waiting for telemetry...</div>
   <div class="chips"><span class="bd"><svg class="ic"><use href="#i-plug"/></svg><span id="bSrc">--</span></span><span class="bd"><svg class="ic"><use id="bpU" href="#i-vol"/></svg><span id="bBp">--</span></span><span class="bd"><svg class="ic"><use href="#i-clock"/></svg><span id="bAge">--</span></span></div></div></div>
  <div class="card ringc"><div class="lbl"><svg class="ic"><use href="#i-gauge"/></svg>Load</div><div class="ring"><svg viewBox="0 0 120 120"><circle class="bg" cx="60" cy="60" r="52"/><circle class="fg" id="rLoad" cx="60" cy="60" r="52" stroke-dasharray="326.7" stroke-dashoffset="326.7" transform="rotate(-90 60 60)"/></svg><div class="rv"><b id="vLoad">--</b><span>% capacity</span></div></div><div class="sub" id="vLoadVA" style="margin-top:8px">&nbsp;</div></div>
  <div class="card ringc" id="batOverviewCard"><div class="lbl"><svg class="ic"><use href="#i-battery"/></svg>Battery (est.)</div><canvas class="fxm" id="fxMini"></canvas><div class="mu" id="vBatV" style="font:12px var(--mono)">--</div><div class="bstate" id="vBatState">--</div><div class="sub" id="vBatEta">&nbsp;</div></div>
 </div>
 <div class="card" style="margin-bottom:14px"><div class="lbl"><svg class="ic"><use href="#i-link"/></svg>Power flow &middot; AC mains &rarr; UPS &rarr; load &middot; animation speed follows load and charge rate</div>
  <div class="flow">
   <div class="fn" id="nM"><div class="lbl"><svg class="ic"><use href="#i-plug"/></svg>AC mains</div><b id="fM">--</b><span id="fM2">--</span></div>
   <div class="cn m" id="f1"></div>
   <div class="fn" id="nU"><div class="lbl"><svg class="ic"><use href="#i-bolt"/></svg>UPS</div><b id="fU">--</b><span id="fU2">--</span></div>
   <div class="cn o" id="f2"></div>
   <div class="fn" id="nL"><div class="lbl"><svg class="ic"><use href="#i-gauge"/></svg>Output load</div><b id="fL">--</b><span id="fL2">--</span></div>
   <div class="cn v b rev" id="f3"></div>
   <div class="fn" id="nB"><div class="lbl"><svg class="ic"><use href="#i-battery"/></svg>Battery</div><b id="fB">--</b><span id="fB2">--</span></div>
  </div></div>
 <div class="kpis" id="kp"></div>
 <div class="g3">
  <div class="card"><div class="lbl"><svg class="ic"><use href="#i-chart"/></svg>Input vs output voltage</div><div id="vb"></div><div class="sub">Orange marker = rated voltage (from F frame, else 230 V assumed)</div></div>
  <div class="card"><div class="lbl"><svg class="ic"><use href="#i-trend"/></svg>Forecast<span class="cf" id="fcConf" hidden></span></div><div class="fcv" id="fcBig">--</div><div class="mu" id="fcCap">Waiting for data...</div><dl id="fcDl"></dl></div>
  <div class="card"><div class="lbl"><svg class="ic"><use href="#i-bell"/></svg>Active alerts</div><div id="al"></div></div>
 </div>
</section>

<section class="page" id="p-an" hidden>
 <div class="tb"><div class="tr">
  <div class="seg" id="dataMode"><button class="on" data-mode="live">Live</button><button data-mode="history">History</button></div>
  <div class="seg" id="rng"><button data-r="60">5m</button><button data-r="180">15m</button><button data-r="360">30m</button><button class="on" data-r="720">1h</button></div>
  <label class="pill">Month <input type="month" id="historyMonth"></label>
  <button class="btn" id="thisMonth">This month</button><button class="btn" id="lastMonth">Last month</button>
  <span class="sub" id="historyStatus" role="status" aria-live="polite"></span>
 </div><button class="btn" onclick="csv()"><svg class="ic"><use href="#i-down"/></svg>Export CSV</button></div>
 <div class="card big" style="margin-bottom:14px"><div class="ch"><span>Voltage</span><span class="lg"><i style="background:var(--c1)"></i>Input <b id="lvIn"></b><i style="background:var(--c3)"></i>Output <b id="lvOut"></b><i style="background:var(--wn)"></i>Rated</span></div><canvas class="cv" id="cV"></canvas></div>
 <div class="g2">
  <div class="card"><div class="ch"><span>Load</span><span class="lg"><b id="lvLoad"></b></span></div><canvas class="cv" id="cL"></canvas></div>
  <div class="card"><div class="ch"><span>Battery voltage</span><span class="lg"><b id="lvBat"></b></span></div><canvas class="cv" id="cB"></canvas></div>
  <div class="card"><div class="ch"><span>Frequency</span><span class="lg"><b id="lvFreq"></b></span></div><canvas class="cv" id="cF"></canvas></div>
  <div class="card"><div class="ch"><span>Multi-metric overview</span><span class="lg">each line scaled to its own range</span></div><canvas class="cv" id="cM"></canvas>
   <div class="lg" style="margin-top:6px"><i style="background:var(--c1)"></i>In<i style="background:var(--c3)"></i>Out<i style="background:var(--c4)"></i>Load<i style="background:var(--c5)"></i>Batt<i style="background:var(--c2)"></i>Hz</div></div>
 </div>
 <div class="card"><div class="lbl" id="statsTitle">Since boot &middot; min / max</div><table><thead><tr><th></th><th>Min</th><th id="statsNow">Now</th><th>Max</th></tr></thead><tbody id="stats"></tbody></table></div>
</section>

<section class="page" id="p-bt" hidden>
 <div class="g2">
  <div class="card"><div class="lbl"><svg class="ic"><use href="#i-battery"/></svg>Battery intelligence</div>
   <div class="bw"><div style="flex:1;min-width:210px;text-align:center"><canvas class="fxb" id="fxBig"></canvas><div class="bstate" id="bigState">--</div></div>
   <div style="flex:1;min-width:220px"><dl id="bInfo"></dl></div></div></div>
  <div class="card"><div class="lbl"><svg class="ic"><use href="#i-trend"/></svg>Runtime forecast &amp; learning<span class="cf" id="fcConf2" hidden></span></div>
   <div class="fcv" id="fcBig2">--</div><div class="mu" id="fcCap2">&nbsp;</div>
   <div class="lbl" style="margin-top:14px">Estimated runtime at a steady load</div>
   <table><thead><tr><th>Load</th><th>Runtime</th><th>Drain</th></tr></thead><tbody id="rtTbl"></tbody></table>
   <dl id="fcDl2"></dl></div>
 </div>
 <div class="card" style="margin-bottom:14px"><div class="lbl"><svg class="ic"><use href="#i-info"/></svg>How to read this</div>
  <p class="mu"><b style="color:var(--ok)">Rising bubbles</b> = charging, <b style="color:var(--wn)">falling drops</b> = discharging. The faster the animation, the faster the battery is charging or draining. The percentage is an <b style="color:var(--wn)">estimate</b> from a 12 V lead-acid resting-voltage curve and an adaptive Kalman filter (saved in ESP32 NVS). Load, temperature, battery age and charging voltage still affect accuracy.</p>
  <p class="mu">Charge/discharge speed is the slope of the filtered estimate over the last ~12 minutes (measured on the ESP32, so it survives page reloads). Runtime is predicted down to the UPS low-battery point (~10 %). During every power cut the ESP32 learns how many %/h your battery loses per 1 % of load and stores it, so the runtime prediction improves after each outage. Right after an outage the charge rate is shown as <i>assumed</i> until a real trend appears.</p>
  <dl><dt>Curve range</dt><dd>10.5&ndash;12.7 V</dd><dt>Low warning</dt><dd>11.0 V</dd><dt>Trend window</dt><dd>up to 12 minutes</dd></dl></div>
 <div class="card big"><div class="ch"><span>Battery voltage history</span><span class="lg"><i style="background:var(--wn)"></i>Low threshold 11.0 V</span></div><canvas class="cv" id="cB2"></canvas></div>
</section>

<section class="page" id="p-dg" hidden>
 <div class="card" style="margin-bottom:14px"><div class="ch"><span class="lbl"><svg class="ic"><use href="#i-cpu"/></svg>Status bit matrix (QS byte 8)</span><span class="lg" id="bitsRaw"></span></div><div class="bits" id="bits"></div></div>
 <div class="g2">
  <div class="card"><div class="ch"><span>QS frame</span><button class="btn" onclick="cp('rawA')"><svg class="ic"><use href="#i-copy"/></svg>Copy</button></div><div class="lbl">ASCII</div><pre class="fr" id="rawA">--</pre><div class="lbl" style="margin-top:10px">HEX</div><pre class="fr" id="rawH">--</pre></div>
  <div class="card"><div class="ch"><span>F (rating) frame</span><button class="btn" onclick="cp('rawFA')"><svg class="ic"><use href="#i-copy"/></svg>Copy</button></div><div class="lbl">ASCII</div><pre class="fr" id="rawFA">--</pre><div class="lbl" style="margin-top:10px">HEX</div><pre class="fr" id="rawFH">--</pre></div>
 </div>
 <div class="g3">
  <div class="card"><div class="lbl">Parsed QS fields</div><table><thead><tr><th>Field</th><th>Raw</th><th>Value</th></tr></thead><tbody id="parsed"></tbody></table></div>
  <div class="card"><div class="lbl">Communication</div><dl id="comm"></dl></div>
  <div class="card"><div class="lbl">Rated UPS &amp; ESP32</div><dl id="rated"></dl><button class="btn" style="margin-top:12px" onclick="csv()"><svg class="ic"><use href="#i-down"/></svg>Export history CSV</button></div>
 </div>
</section>

<section class="page" id="p-ev" hidden>
 <div class="evs"><div class="card"><div class="lbl" style="justify-content:center">Critical</div><b style="color:var(--er)" id="eC">0</b></div><div class="card"><div class="lbl" style="justify-content:center">Warning</div><b style="color:var(--wn)" id="eW">0</b></div><div class="card"><div class="lbl" style="justify-content:center">Info</div><b style="color:var(--ac)" id="eI">0</b></div></div>
 <div class="g2"><div class="card"><div class="tb"><h2>Event timeline</h2><div class="seg" id="evf"><button class="on" data-f="all">All</button><button data-f="2">Critical</button><button data-f="1">Warning</button><button data-f="0">Info</button></div></div><div class="tl" id="events"></div></div>
 <div><div class="card" style="margin-bottom:14px"><div class="lbl"><svg class="ic"><use href="#i-bell"/></svg>Active alert summary</div><div id="al2"></div></div>
 <div class="card"><div class="lbl"><svg class="ic"><use href="#i-plug"/></svg>Power outage statistics (since boot)</div><dl id="outDl"></dl></div></div></div>
</section>

<section class="page" id="p-ct" hidden>
 <div class="g2">
  <div class="card"><div class="lbl"><svg class="ic"><use href="#i-vol"/></svg>Beeper</div>
   <div class="sub" id="beeperActual">UPS state: waiting for telemetry</div><div class="sub" id="beeperPolicy">Mode: momentary</div>
   <div class="sub">Fixed ON/OFF is saved across ESP32 restarts and re-applied if the UPS changes state. Toggle once clears the fixed mode.</div>
   <div class="ctl"><button class="btn" id="beepOn" data-c="beep_on" aria-pressed="false"><svg class="ic"><use href="#i-vol"/></svg>Fixed ON</button><button class="btn" id="beepOff" data-c="beep_off" aria-pressed="false"><svg class="ic"><use href="#i-mute"/></svg>Fixed OFF</button><button class="btn" id="beepToggle" data-c="toggle" aria-pressed="false"><svg class="ic"><use href="#i-refresh"/></svg>Toggle once (Q)</button></div></div>
  <div class="card"><div class="lbl"><svg class="ic"><use href="#i-cpu"/></svg>Self-test</div><div class="sub">T / CT depend on your UPS firmware and may be ignored.</div>
   <div class="ctl"><button class="btn pri" data-c="test" data-q="Start battery self-test?" data-m="The UPS briefly switches to battery. Make sure connected loads can tolerate this."><svg class="ic"><use href="#i-play"/></svg>Start test (T)</button><button class="btn" data-c="cancel_test"><svg class="ic"><use href="#i-x"/></svg>Cancel (CT)</button></div></div>
  <div class="card"><div class="lbl"><svg class="ic"><use href="#i-refresh"/></svg>Statistics &amp; learning</div><div class="sub">Reset min/max clears values since boot (history charts are kept). Reset learning forgets the learned battery drain rate.</div>
   <div class="ctl"><button class="btn dng" data-c="reset_stats" data-q="Reset min/max statistics?" data-m="Min and max values will be cleared."><svg class="ic"><use href="#i-refresh"/></svg>Reset min/max</button><button class="btn dng" data-c="reset_learn" data-q="Reset learned runtime model?" data-m="The learned drain rate goes back to the default and is relearned during the next power cut."><svg class="ic"><use href="#i-trend"/></svg>Reset learning</button></div></div>
 </div>
 <div class="card"><div class="lbl"><svg class="ic"><use href="#i-term"/></svg>Protocol console &middot; read-only (QS, Q1, F, I)</div>
  <div class="ctl"><button class="btn" onclick="sendRaw('QS')">QS</button><button class="btn" onclick="sendRaw('Q1')">Q1</button><button class="btn" onclick="sendRaw('F')">F</button><button class="btn" onclick="sendRaw('I')">I</button>
  <input type="text" id="rawIn" placeholder="QS, Q1, F or I" onkeydown="if(event.key=='Enter')sendRaw(this.value)"><button class="btn pri" onclick="sendRaw($('rawIn').value)">Send</button></div><pre class="t" id="term">(no commands sent yet)</pre></div>
</section>

<section class="page" id="p-nw" hidden>
 <div class="g3">
  <div class="card"><div class="lbl"><svg class="ic"><use href="#i-wifi"/></svg>Wi-Fi signal</div><div style="display:flex;gap:16px;align-items:center;margin-top:10px"><div class="sig" id="sig"><i style="height:25%"></i><i style="height:50%"></i><i style="height:75%"></i><i style="height:100%"></i></div><div><div class="val"><b id="rssi">--</b><u>dBm</u></div><div class="sub" id="rq">--</div></div></div></div>
  <div class="card"><div class="lbl"><svg class="ic"><use href="#i-link"/></svg>Dashboard link</div><div class="val"><b id="lat">--</b><u>ms</u></div><div class="sub" id="dl">--</div></div>
  <div class="card"><div class="lbl"><svg class="ic"><use href="#i-cpu"/></svg>UPS serial link</div><div class="val"><b id="rel">--</b><u>%</u></div><div class="sub" id="ul">--</div></div>
 </div>
 <div class="card"><div class="lbl">Device</div><dl id="net"></dl></div>
</section>
</main></div>
<nav class="bnav" id="bnav"></nav>
<div class="mdl" id="mdl"><div class="card"><h2 id="mt"></h2><p class="mu" id="mm"></p><div class="ctl" style="justify-content:flex-end"><button class="btn" id="mn">Cancel</button><button class="btn pri" id="my">Confirm</button></div></div></div>
<div id="toast"></div>

<script>
const $=i=>document.getElementById(i),css=n=>getComputedStyle(document.body).getPropertyValue(n).trim();
const firebaseConfig={
 apiKey:'AIzaSyBkTg1v1IsnOVlyk9oD6TINu9qCyToqKGI',
 authDomain:'aquasync-esp32.firebaseapp.com',
 databaseURL:'https://aquasync-esp32-default-rtdb.asia-southeast1.firebasedatabase.app',
 projectId:'aquasync-esp32',
 storageBucket:'aquasync-esp32.firebasestorage.app',
 messagingSenderId:'288741461787',
 appId:'1:288741461787:web:9fa3be0711f2cb5e2a8dbe'
};
let firebaseModulesPromise=null,firebaseApp=null,firebaseDatabase=null;
async function firebaseServices(){
 try{
  if(!firebaseModulesPromise)firebaseModulesPromise=Promise.all([
   import('https://www.gstatic.com/firebasejs/13.4.0/firebase-app.js'),
   import('https://www.gstatic.com/firebasejs/13.4.0/firebase-database.js')
  ]);
  const [appSdk,databaseSdk]=await firebaseModulesPromise;
  if(!firebaseApp)firebaseApp=appSdk.initializeApp(firebaseConfig);
  if(!firebaseDatabase)firebaseDatabase=databaseSdk.getDatabase(firebaseApp);
  return{database:firebaseDatabase,ref:databaseSdk.ref,get:databaseSdk.get};
 }catch(error){firebaseModulesPromise=null;throw error}
}
const f=(v,d=1)=>v==null?'\u2014':Number(v).toFixed(d);
const ic=(n,c)=>'<svg class="ic '+(c||'')+'"><use href="#i-'+n+'"/></svg>';
const dur=s=>s<60?Math.round(s)+'s':s<3600?Math.round(s/60)+'m':(s/3600).toFixed(1)+'h';
const upf=s=>{const d=Math.floor(s/86400),h=Math.floor(s%86400/3600),m=Math.floor(s%3600/60);return(d?d+'d ':'')+(h||d?h+'h ':'')+m+'m'};
const eta=s=>s==null||s<0?'\u2014':s<90?Math.round(s)+' s':s<5400?Math.round(s/60)+' min':s<172800?Math.floor(s/3600)+' h '+String(Math.round(s%3600/60)).padStart(2,'0')+' m':Math.round(s/86400)+' days';
let S=null,H={in:[],out:[],bat:[],load:[],freq:[]},liveH=H,historyEpochs=[],historyMode=false,hseq=0,STEP=5,RANGE=720,page='ov',lastOk=0,lat=0,EV=[],evF='all',evPrev=-1,evSeen=-1,BS=null,prevMode=null;

/* ---------- battery animation: bubbles rise = charging, drops fall = discharging; speed follows the rate ---------- */
function rr(c,x,y,w,h,r){c.beginPath();c.moveTo(x+r,y);c.arcTo(x+w,y,x+w,y+h,r);c.arcTo(x+w,y+h,x,y+h,r);c.arcTo(x,y+h,x,y,r);c.arcTo(x,y,x+w,y,r);c.closePath()}
const RM=matchMedia('(prefers-reduced-motion:reduce)');
class BatFX{
 constructor(id,small){this.cv=$(id);this.small=small;this.P=[];this.R=[];this.lv=0;this.sh=0;this.mode='idle';this.n=.2;this.col='--ok';this.txt='--';this.t=0;this.last=0;this.acc=0;requestAnimationFrame(t=>this.loop(t))}
 set(p,mode,n,col,txt){if(mode!==this.mode){this.P=[];this.R=[]}this.lv=p==null?0:p;this.mode=mode;this.n=n;this.col=col;this.txt=txt}
 loop(ts){requestAnimationFrame(t=>this.loop(t));const dt=Math.min(.05,(ts-(this.last||ts))/1000);this.last=ts;if(document.hidden||!this.cv.offsetParent)return;this.step(dt);this.draw()}
 geo(){const w=this.cv.clientWidth,h=this.cv.clientHeight,s=this.small,bw=Math.min(w*(s?.72:.55),s?86:140),th=s?6:10,y=th+3;return{w,h,bw,bh:h-y-4,x:(w-bw)/2,y,r:s?10:18,th}}
 step(dt){
  const g=this.geo(),n=this.n,m=this.mode;if(!g.w)return;
  this.t+=dt;this.sh+=(this.lv-this.sh)*Math.min(1,dt*2.5);
  const surf=g.bh*(1-this.sh/100);
  if(!RM.matches&&(m=='chg'||m=='dis')){
   this.acc+=(m=='chg'?2+16*n:2+14*n)*dt;
   while(this.acc>=1){this.acc--;if(this.P.length>=90)break;
    const rd=(this.small?1.4:2)+Math.random()*(this.small?2.2:4),px=rd+Math.random()*(g.bw-2*rd);
    if(m=='chg')this.P.push({x:px,y:g.bh-rd,vy:-(24+120*n)*(.7+Math.random()*.6),r:rd,ph:Math.random()*6,wb:4+Math.random()*10});
    else if(this.sh>3)this.P.push({x:px,y:surf+4,vy:(14+40*n)*(.7+Math.random()*.6),ax:60+260*n,r:rd,ph:0,wb:0})}
   this.acc=Math.min(this.acc,1.5)}
  const keep=[];
  this.P.forEach(p=>{
   if(m=='chg'){p.y+=p.vy*dt;p.x+=Math.sin(this.t*3+p.ph)*p.wb*dt;if(p.y<surf+p.r){this.R.push({x:p.x,y:surf,l:.35,r:p.r});return}}
   else{p.vy+=p.ax*dt;p.y+=p.vy*dt;if(p.y>g.bh+4)return}
   keep.push(p)});
  this.P=keep;this.R=this.R.filter(r=>(r.l-=dt)>0)}
 draw(){
  const cv=this.cv,g=this.geo(),dpr=devicePixelRatio||1;if(!g.w||!g.h)return;
  if(cv.width!==Math.round(g.w*dpr)||cv.height!==Math.round(g.h*dpr)){cv.width=Math.round(g.w*dpr);cv.height=Math.round(g.h*dpr)}
  const c=cv.getContext('2d');c.setTransform(dpr,0,0,dpr,0,0);c.clearRect(0,0,g.w,g.h);
  const col=css(this.col),m=this.mode,n=this.n,s=this.small;
  c.fillStyle=css('--bd');rr(c,g.x+g.bw*.3,0,g.bw*.4,g.th+3,3);c.fill();
  c.save();c.translate(g.x,g.y);rr(c,0,0,g.bw,g.bh,g.r);c.fillStyle=css('--pn2');c.fill();c.clip();
  const surf=g.bh*(1-this.sh/100),amp=(s?1.4:3)*(m=='chg'?1+n:m=='dis'?.7:.5),sp=m=='chg'?2+3*n:m=='dis'?1+1.5*n:.8;
  const gr=c.createLinearGradient(0,surf,0,g.bh);gr.addColorStop(0,col+'dd');gr.addColorStop(1,col+'55');
  for(let k=0;k<2;k++){c.beginPath();c.moveTo(0,g.bh);for(let x=0;x<=g.bw;x+=3)c.lineTo(x,surf+Math.sin(x*.07+this.t*sp*(k?-1.3:1)+k*2)*amp*(k?.6:1));c.lineTo(g.bw,g.bh);c.closePath();c.fillStyle=k?col+'44':gr;c.fill()}
  this.P.forEach(p=>{
   if(m=='chg'){c.beginPath();c.arc(p.x,p.y,p.r,0,7);c.fillStyle='rgba(255,255,255,.28)';c.fill();c.strokeStyle='rgba(255,255,255,.85)';c.lineWidth=1;c.stroke()}
   else{const len=6+p.vy*.12;c.globalAlpha=Math.max(.15,1-p.y/g.bh*.8);const lg=c.createLinearGradient(0,p.y-len,0,p.y);lg.addColorStop(0,'rgba(255,255,255,0)');lg.addColorStop(1,'rgba(255,255,255,.9)');c.strokeStyle=lg;c.lineWidth=p.r*1.2;c.lineCap='round';c.beginPath();c.moveTo(p.x,p.y-len);c.lineTo(p.x,p.y);c.stroke();c.globalAlpha=1}});
  this.R.forEach(r=>{c.globalAlpha=r.l/.35;c.strokeStyle='rgba(255,255,255,.9)';c.lineWidth=1;c.beginPath();c.arc(r.x,r.y,r.r+(.35-r.l)*22,0,7);c.stroke();c.globalAlpha=1});
  c.restore();
  const pulse=.55+.45*Math.sin(this.t*(m=='dis'?3+4*n:m=='chg'?2+3*n:1));
  c.lineWidth=s?2.5:3.5;c.strokeStyle=css('--bd');rr(c,g.x,g.y,g.bw,g.bh,g.r);c.stroke();
  if(m=='chg'||m=='dis'||this.lv<25&&this.lv>0){c.globalAlpha=pulse;c.strokeStyle=this.lv<25&&m!='chg'?css('--er'):col;rr(c,g.x,g.y,g.bw,g.bh,g.r);c.stroke();c.globalAlpha=1}
  c.font='700 '+(s?20:36)+'px ui-monospace,Consolas,monospace';c.textAlign='center';c.textBaseline='middle';
  c.lineWidth=4;c.lineJoin='round';c.strokeStyle=css('--pn');c.strokeText(this.txt,g.w/2,g.y+g.bh/2);c.fillStyle=css('--tx');c.fillText(this.txt,g.w/2,g.y+g.bh/2);
  if(!s&&(m=='chg'||m=='dis')){const ph=(this.t*(.5+1.8*n))%1,up=m=='chg';
   [g.x/2,g.x+g.bw+(g.w-g.x-g.bw)/2].forEach(cx=>{for(let i=0;i<3;i++){const q=(i+ph)/3,yy=g.y+g.bh*(up?1-q:q);c.globalAlpha=Math.sin(q*Math.PI)*.9;c.strokeStyle=col;c.lineWidth=3;c.lineCap='round';c.lineJoin='round';c.beginPath();const d=up?6:-6;c.moveTo(cx-9,yy+d);c.lineTo(cx,yy-d);c.lineTo(cx+9,yy+d);c.stroke()}});c.globalAlpha=1}
 }
}
const fxMini=new BatFX('fxMini',true),fxBig=new BatFX('fxBig',false);

/* ---------- line charts ---------- */
class LC{
 constructor(id,ser,o){this.cv=$(id);this.s=ser;this.o=o||{};this.h=null;
  const mv=e=>{const r=this.cv.getBoundingClientRect();this.h=(e.touches?e.touches[0].clientX:e.clientX)-r.left;this.q()};
  ['mousemove','touchstart','touchmove'].forEach(n=>this.cv.addEventListener(n,mv,{passive:true}));
  const lv=()=>{this.h=null;this.q()};['mouseleave','touchend'].forEach(n=>this.cv.addEventListener(n,lv))}
 q(){if(this.r)return;this.r=requestAnimationFrame(()=>{this.r=0;this.draw()})}
 draw(){
  const cv=this.cv,dpr=devicePixelRatio||1,w=cv.clientWidth,h=cv.clientHeight;if(!w||!h)return;
  if(cv.width!==Math.round(w*dpr)||cv.height!==Math.round(h*dpr)){cv.width=Math.round(w*dpr);cv.height=Math.round(h*dpr)}
  const c=cv.getContext('2d');c.setTransform(dpr,0,0,dpr,0,0);c.clearRect(0,0,w,h);
  const o=this.o,L=o.norm?12:48,R=14,T=16,B=26,pw=w-L-R,ph=h-T-B,dec=o.dec==null?1:o.dec;
  const raw=this.s.map(s=>historyMode?H[s.k]:H[s.k].slice(-RANGE));
  const count=Math.max(...raw.map(d=>d.length)),stride=historyMode?Math.max(1,Math.ceil(count/1000)):1;
  const ds=raw.map(d=>stride===1?d:d.filter((_,i)=>i%stride===0||i===d.length-1)),n=Math.max(...ds.map(d=>d.length));
  c.font='11px ui-monospace,Consolas,monospace';c.fillStyle=css('--mu');c.strokeStyle=css('--bd');c.lineWidth=1;
  if(n<2){c.textAlign='center';c.fillText('Collecting telemetry...',w/2,h/2);return}
  const rg=ds.map(d=>{let lo=1e9,hi=-1e9;d.forEach(v=>{if(v<lo)lo=v;if(v>hi)hi=v});return[lo,hi]});
  const ref=o.ref?o.ref():null;
  const fit=(lo,hi,rf)=>{if(rf>0){lo=Math.min(lo,rf);hi=Math.max(hi,rf)}let sp=hi-lo;const ms=o.minSpan||1;if(sp<ms){const m=(hi+lo)/2;lo=m-ms/2;hi=m+ms/2;sp=ms}lo-=sp*.12;hi+=sp*.12;if(o.floor!=null)lo=Math.max(lo,o.floor);if(o.ceil!=null)hi=Math.min(hi,o.ceil);return[lo,hi]};
  const rr2=o.norm?rg.map(r=>fit(r[0],r[1],0)):[fit(Math.min(...rg.map(r=>r[0])),Math.max(...rg.map(r=>r[1])),ref)];
  const X=i=>L+pw*i/(n-1),Y=(si,v)=>{const r=rr2[o.norm?si:0];return T+ph*(1-(v-r[0])/(r[1]-r[0]))};
  c.textAlign='right';
  for(let i=0;i<=4;i++){const y=T+ph*i/4;c.beginPath();c.moveTo(L,y);c.lineTo(w-R,y);c.stroke();if(!o.norm)c.fillText((rr2[0][1]-(rr2[0][1]-rr2[0][0])*i/4).toFixed(dec),L-6,y+4)}
  c.textAlign='center';(historyMode?[0,.5,1]:[0,.25,.5,.75,1]).forEach(p=>{const i=Math.round((n-1)*p),label=historyMode?new Date(historyEpochs[Math.round((historyEpochs.length-1)*p)]*1000).toLocaleString([],{month:'short',day:'numeric',hour:'2-digit',minute:'2-digit'}):i==n-1?'now':'-'+dur((n-1-i)*STEP);c.fillText(label,Math.min(Math.max(X(i),L+18),w-R-18),h-7)});
  if(ref!=null&&ref>0&&!o.norm){c.save();c.setLineDash([6,5]);c.strokeStyle=css('--wn');c.beginPath();c.moveTo(L,Y(0,ref));c.lineTo(w-R,Y(0,ref));c.stroke();c.restore()}
  ds.forEach((d,si)=>{const col=css(this.s[si].c),off=n-d.length;
   c.beginPath();d.forEach((v,i)=>{const x=X(i+off),y=Y(si,v);i?c.lineTo(x,y):c.moveTo(x,y)});
   c.strokeStyle=col;c.lineWidth=2.2;c.lineJoin='round';c.stroke();
   if(ds.length<3||si==0){c.lineTo(X(n-1),T+ph);c.lineTo(X(off),T+ph);c.closePath();const g=c.createLinearGradient(0,T,0,T+ph);g.addColorStop(0,col+'45');g.addColorStop(1,col+'00');c.fillStyle=g;c.fill()}
   let mi=0,ma=0;d.forEach((v,i)=>{if(v<d[mi])mi=i;if(v>d[ma])ma=i});
   if(!o.norm)[[mi,'min'],[ma,'max']].forEach(m=>{const x=X(m[0]+off),y=Y(si,d[m[0]]);c.fillStyle=col;c.beginPath();c.arc(x,y,3,0,7);c.fill();if(si==0||ds.length<3){c.fillStyle=css('--mu');c.textAlign=x>w-70?'right':'left';c.fillText(m[1]+' '+d[m[0]].toFixed(dec),x+(x>w-70?-6:6),y+(m[1]=='max'?-7:14))}});
   const ly=Y(si,d[d.length-1]);c.fillStyle=col;c.beginPath();c.arc(X(n-1),ly,4.5,0,7);c.fill();c.strokeStyle=col+'66';c.lineWidth=5;c.beginPath();c.arc(X(n-1),ly,6,0,7);c.stroke()});
  if(this.h!=null){const i=Math.max(0,Math.min(n-1,Math.round((this.h-L)/pw*(n-1)))),x=X(i);
   c.strokeStyle=css('--mu');c.lineWidth=1;c.setLineDash([3,3]);c.beginPath();c.moveTo(x,T);c.lineTo(x,T+ph);c.stroke();c.setLineDash([]);
   const rows=ds.map((d,si)=>{const v=d[i-(n-d.length)];return v==null?null:{l:this.s[si].l,v:v,y:Y(si,v),c:css(this.s[si].c)}}).filter(Boolean);
   rows.forEach(r=>{c.fillStyle=r.c;c.beginPath();c.arc(x,r.y,4.5,0,7);c.fill()});
   const bw=150,bh=26+rows.length*17,bx=x>w/2?x-bw-12:x+12;
   c.fillStyle=css('--pn2');c.strokeStyle=css('--ac');c.lineWidth=1;c.beginPath();c.roundRect?c.roundRect(bx,T+4,bw,bh,8):c.rect(bx,T+4,bw,bh);c.fill();c.stroke();
   c.textAlign='left';c.fillStyle=css('--mu');const tipTime=historyMode?new Date(historyEpochs[Math.round((historyEpochs.length-1)*i/(n-1))]*1000).toLocaleString():i==n-1?'now':dur((n-1-i)*STEP)+' ago';c.fillText(tipTime,bx+9,T+20);
   rows.forEach((r,k)=>{c.fillStyle=r.c;c.fillText(r.l+': '+r.v.toFixed(dec)+(o.unit||''),bx+9,T+38+k*17)})}
 }
}
const ref0=()=>S&&S.rated?S.rated.v:null;
const CH={v:new LC('cV',[{k:'in',l:'Input',c:'--c1'},{k:'out',l:'Output',c:'--c3'}],{unit:' V',minSpan:10,ref:ref0}),
 l:new LC('cL',[{k:'load',l:'Load',c:'--c4'}],{unit:' %',minSpan:10,floor:0,ceil:100,dec:0}),
 b:new LC('cB',[{k:'bat',l:'Battery',c:'--c5'}],{unit:' V',minSpan:1,dec:2}),
 f:new LC('cF',[{k:'freq',l:'Frequency',c:'--c3'}],{unit:' Hz',minSpan:1}),
 m:new LC('cM',[{k:'in',l:'Input',c:'--c1'},{k:'out',l:'Output',c:'--c3'},{k:'load',l:'Load',c:'--c4'},{k:'bat',l:'Battery',c:'--c5'},{k:'freq',l:'Freq',c:'--c2'}],{norm:true}),
 b2:new LC('cB2',[{k:'bat',l:'Battery',c:'--c5'}],{unit:' V',minSpan:1,dec:2,ref:()=>11})};
const redraw=()=>{(page=='an'?['v','l','b','f','m']:page=='bt'?['b2']:[]).forEach(k=>CH[k].q());sparks()};

const KP=[['in','Input voltage','plug','V',1,'in','--c1','inV'],['out','Output voltage','bolt','V',1,'out','--c3','outV'],['load','UPS load','gauge','%',0,'load','--c4','load'],['va','Est. output power','bolt','VA',0,null,'--c4','va'],['freq','Frequency','wave','Hz',1,'freq','--c3','freq'],['bat','Battery voltage','battery','V',2,'bat','--c5','bat'],['flt','Fault voltage','alert','V',1,null,'--wn','fltV'],['tmp','Temperature','therm','\u00b0C',1,null,'--er','temp']];
$('kp').innerHTML=KP.map(k=>'<div class="card kp" id="k-'+k[0]+'"><div class="lbl">'+ic(k[2])+k[1]+'</div><div class="val"><b>--</b><u>'+k[3]+'</u></div><div class="sub">&nbsp;</div>'+(k[5]?'<canvas class="sp"></canvas>':'')+'</div>').join('');
function spark(cv,d,col){const dpr=devicePixelRatio||1,w=cv.clientWidth,h=cv.clientHeight;if(!w||d.length<2)return;if(cv.width!==Math.round(w*dpr)){cv.width=Math.round(w*dpr);cv.height=Math.round(h*dpr)}
 const c=cv.getContext('2d');c.setTransform(dpr,0,0,dpr,0,0);c.clearRect(0,0,w,h);let lo=Math.min(...d),hi=Math.max(...d);if(hi-lo<.5){const m=(hi+lo)/2;lo=m-.25;hi=m+.25}
 const X=i=>w*i/(d.length-1),Y=v=>h-3-(h-6)*(v-lo)/(hi-lo);c.beginPath();d.forEach((v,i)=>i?c.lineTo(X(i),Y(v)):c.moveTo(X(i),Y(v)));c.strokeStyle=col;c.lineWidth=1.6;c.stroke();
 c.lineTo(w,h);c.lineTo(0,h);const g=c.createLinearGradient(0,0,0,h);g.addColorStop(0,col+'40');g.addColorStop(1,col+'00');c.fillStyle=g;c.fill()}
function sparks(){if(page!='ov')return;KP.forEach(k=>{if(k[5])spark($('k-'+k[0]).querySelector('canvas'),liveH[k[5]].slice(-120),css(k[6]))})}

const FL=[[7,'Utility fail','Mains lost; UPS is running from battery.','ut','e'],[6,'Battery low','Battery voltage below the UPS low threshold.','bl','e'],[5,'AVR boost/buck','Voltage regulation (bypass/AVR) is active.','by','w'],[4,'UPS fault','UPS reports a hardware fault.','uf','e'],[3,'Standby type','UPS is offline / line-interactive type.','sb','i'],[2,'Test running','Battery self-test is in progress.','ts','w'],[1,'Shutdown','A shutdown is pending.','sd','e'],[0,'Beeper','Audible alarm is enabled.','bp','i']];
const DESC={'ONLINE':'Utility power is present and passing to the load.','ON BATTERY':'Utility failed. The load is running from the battery.','BATTERY LOW':'On battery and critically low. Shut down loads now.','FAULT':'The UPS reports a hardware fault.','SELF-TEST':'Battery self-test in progress.','AVR ACTIVE':'Automatic voltage regulation is correcting the input.','OFFLINE':'No valid reply from the UPS. Check wiring, divider and baud rate.'};
const SM={'ONLINE':['on','bolt'],'ON BATTERY':['bat','battery'],'BATTERY LOW':['low','alert'],'FAULT':['flt','alert'],'SELF-TEST':['tst','cpu'],'AVR ACTIVE':['avr','gauge'],'OFFLINE':['off','x']};

const PG=[['ov','Overview','grid','Command Center'],['an','Analytics','chart','Live Analytics'],['bt','Battery','battery','Battery Intelligence'],['dg','Diagnostics','cpu','UPS Diagnostics'],['ev','Events','bell','Events & Alerts'],['ct','Controls','sliders','Control Panel'],['nw','Network','wifi','Network & Device']];
const NAV=PG.map(p=>'<button class="nv" data-p="'+p[0]+'">'+ic(p[2])+'<span>'+p[1]+'</span>'+(p[0]=='ev'?'<i class="evb" hidden>0</i>':'')+'</button>').join('');$('nav').innerHTML=NAV;$('bnav').innerHTML=NAV;
document.querySelectorAll('.nv').forEach(b=>b.onclick=()=>{location.hash=b.dataset.p});
function go(p){if(!PG.some(x=>x[0]==p))p='ov';page=p;PG.forEach(x=>{$('p-'+x[0]).hidden=x[0]!=p});document.querySelectorAll('.nv').forEach(b=>b.classList.toggle('on',b.dataset.p==p));
 const g=PG.find(x=>x[0]==p);$('ptitle').textContent=p=='an'&&historyMode?'Monthly History':g[3];$('crumb').textContent='UPS / '+(p=='an'&&historyMode?'History':g[1]);const el=$('p-'+p);el.classList.remove('page');void el.offsetWidth;el.classList.add('page');
 if(S)render();if(p=='ct')loadLog();if(p=='ev')loadEvents();scrollTo(0,0);requestAnimationFrame(redraw)}
addEventListener('hashchange',()=>go(location.hash.slice(1)));
$('bell').onclick=()=>{location.hash='ev'};

function alerts(){const s=S,a=[];if(!s)return a;if(!s.online)a.push(['e','x','UPS not responding','Serial link lost - values are stale.']);
 if(s.f)FL.forEach(x=>{if(s.f[x[3]]&&x[4]!='i')a.push([x[4],'alert',x[1],x[2]])});return a}
function alHTML(a){return a.length?a.map(x=>'<div class="al '+x[0]+'">'+ic(x[1])+'<div><b>'+x[2]+'</b><small>'+x[3]+'</small></div></div>').join(''):'<div class="al k">'+ic('check')+'<div><b>All systems nominal</b><small>No active warnings or faults.</small></div></div>'}
function ring(id,p,col){const e=$(id);e.style.strokeDashoffset=326.7*(1-Math.max(0,Math.min(100,p||0))/100);e.style.stroke=col}
function setCn(id,on,rev,sp,cls){const e=$(id);e.classList.toggle('on',!!on);e.classList.toggle('rev',!!rev);if(sp)e.style.setProperty('--sp',sp.toFixed(2)+'s');if(cls!=null){e.classList.remove('chg','dis');if(cls)e.classList.add(cls)}}

/* ---------- battery state (rates come from the ESP32 trend + learned model) ---------- */
function batteryState(s){
 const fc=s.fc||{},live=s.online&&s.age!=null&&s.age<=8000,p=s.batPct==null?null:Number(s.batPct);
 const R={mode:'none',n:.2,rate:0,live,pct:p,status:'No battery data',eta:'',col:'--mu',fc};
 if(!s.had)return R;
 if(!live){R.mode='stale';R.status='Telemetry stale';return R}
 const rate=Number(fc.rate)||0,ph=fc.src==='assumed'?' (assumed)':'';
 if(fc.m==2){R.mode='dis';R.rate=rate;R.n=Math.min(1,Math.sqrt(rate/500));R.status='Discharging \u00b7 ~'+rate.toFixed(rate<10?1:0)+'%/h';R.eta=fc.eta>=0?'\u2248 '+eta(fc.eta)+' runtime left':'';R.col=p!=null&&p<25?'--er':'--wn'}
 else if(fc.m==1){R.mode='chg';R.rate=rate;R.n=Math.min(1,Math.sqrt(rate/40));R.status='Charging \u00b7 ~'+rate.toFixed(1)+'%/h'+ph;R.eta=fc.eta>=0?'\u2248 '+eta(fc.eta)+' to full':'';R.col='--ok'}
 else{R.mode='idle';R.n=.15;R.col=p==null?'--mu':p<25?'--er':p<50?'--wn':'--ok';R.status=Number(s.bat)>=12.65||(p!=null&&p>=97)?'Full \u00b7 float / maintaining':fc.n<8?'Mains \u00b7 learning trend':'Mains \u00b7 stable'}
 return R}

function render(){
 const s=S,ON=s.online,F=s.f||{},nom=s.rated?s.rated.v:230,m=SM[s.status]||SM.OFFLINE;
 const bs=BS=batteryState(s),fc=s.fc||{},shown=bs.pct;
 s.va=s.rated&&s.load!=null?Math.round(s.rated.v*s.rated.a*s.load/100):null;
 document.body.dataset.state=m[0];$('orbU').setAttribute('href','#i-'+m[1]);
 document.title=(shown!=null?Math.round(shown)+'% \u00b7 ':'')+s.status+' \u00b7 UPS';
 $('stTxt').textContent=s.status;$('stDesc').textContent=DESC[s.status]||'';
 $('bSrc').textContent=!s.had?'--':(F.ut?'Battery power':'AC mains');
 $('bBp').textContent=!s.had?'--':(F.bp?'Beeper on':'Beeper muted');$('bpU').setAttribute('href',F.bp?'#i-vol':'#i-mute');
 $('bAge').textContent=s.age==null?'no data':(s.age<5000?'live':dur(s.age/1000)+' ago');
 $('ld').className='dot '+(ON?'live':s.had?'stale':'lost');$('lt').textContent=ON?'LIVE':s.had?'STALE':'NO UPS DATA';
 $('wf').textContent=s.rssi+' dBm';$('upt').textContent=upf(s.up);$('sf').textContent=s.ip+' \u00b7 '+s.host+'.local';
 const A=alerts();$('bc').hidden=!A.length;$('bc').textContent=A.length;
 document.querySelectorAll('.evb').forEach(e=>{e.hidden=!A.length;e.textContent=A.length});
 $('bn2').hidden=ON;$('bn2').lastChild.textContent=s.had?'UPS serial link lost \u2014 showing last known values ('+(s.age==null?'':dur(s.age/1000)+' old')+'). The ESP32 is reachable.':'No data from the UPS yet. Check TX/RX wiring, voltage divider and 2400 baud.';
 $('bn3').hidden=!(bs.mode=='dis'&&fc.eta>=0);if(!$('bn3').hidden)$('bn3').lastChild.textContent='Running on battery \u2014 about '+eta(fc.eta)+' of runtime left at the current load ('+(s.load==null?'?':s.load)+'%). Save your work and shut down non-essential loads.';
 if(bs.live&&(bs.mode=='chg'||bs.mode=='dis'||bs.mode=='idle')){
  if(prevMode!=null&&bs.mode!==prevMode){if(bs.mode=='dis')toast('Mains lost \u2014 on battery'+(fc.eta>=0?' \u00b7 \u2248'+eta(fc.eta)+' runtime':''),true);else if(prevMode=='dis')toast('Mains restored \u2014 battery recharging')}
  prevMode=bs.mode}
 const bm=s.beeperMode||'momentary',fixedOn=bm==='on',fixedOff=bm==='off';
 $('beeperActual').textContent='UPS-reported beeper: '+(!s.had?'unknown':F.bp?'ON':'OFF');
 $('beeperPolicy').textContent=fixedOn?'Persistent target: ON':fixedOff?'Persistent target: OFF':'Mode: momentary';
 [['beepOn',fixedOn],['beepOff',fixedOff],['beepToggle',false]].forEach(([id,selected])=>{$(id).classList.toggle('sel',selected);$(id).setAttribute('aria-pressed',selected?'true':'false')});
 if(page=='ov'){
  const L=s.load==null?null:Number(s.load),known=ON&&s.had&&s.age!=null&&s.age<=8000&&L!=null&&Number.isFinite(L),outAct=!!(known&&L>0&&!F.sd&&!F.uf);
  ring('rLoad',known?s.load:null,css(!known?'--mu':s.load>80?'--er':s.load>60?'--wn':'--c1'));$('vLoad').textContent=known?s.load:'--';
  $('vLoadVA').textContent=s.va!=null&&known?'\u2248 '+s.va+' VA of '+Math.round(s.rated.v*s.rated.a)+' VA':'\u00a0';
  fxMini.set(shown,bs.mode,bs.n,bs.col,shown==null?'--':Math.round(shown)+'%');
  $('vBatV').textContent=f(s.bat,2)+' V';$('vBatState').textContent=bs.status;$('vBatState').className='bstate '+bs.mode;$('vBatEta').textContent=bs.eta||'\u00a0';
  $('batOverviewCard').classList.toggle('charging',bs.mode=='chg');$('batOverviewCard').classList.toggle('discharging',bs.mode=='dis');
  $('fM').textContent=s.had?f(s.inV)+' V':'--';$('fM2').textContent=!s.had?'no data':F.ut?'utility failed':'fault '+f(s.fltV)+' V';
  $('fU').textContent=s.status;$('fU2').textContent=s.had?f(s.freq)+' Hz'+(s.temp!=null?' \u00b7 '+f(s.temp)+'\u00b0C':''):'--';
  $('fL').textContent=known?(L===0?'0% load':f(s.outV)+' V'):'--';
  $('fL2').textContent=known?(L===0?'Output idle':L+'% load'+(s.va!=null?' \u00b7 \u2248'+s.va+' VA':'')):'Output unavailable';
  $('fB').textContent=s.had?f(s.bat,2)+' V':'--';$('fB2').textContent=s.had?bs.status:'--';
  const bf=bs.mode=='chg'||bs.mode=='dis',loadSp=1.5-Math.min(1,(L||0)/100)*1.1;
  setCn('f1',ON&&!F.ut,false,loadSp);setCn('f2',outAct,false,loadSp);setCn('f3',bf,bs.mode=='dis',1.7-1.3*bs.n,bs.mode=='chg'?'chg':bs.mode=='dis'?'dis':'');
  $('nM').className='fn '+(ON&&!F.ut?'act':'dim');$('nU').className='fn '+(ON?'act':'dim');$('nL').className='fn '+(outAct?'act':'dim');$('nB').className='fn '+(bf?'act':'dim');
  KP.forEach(k=>{const el=$('k-'+k[0]),v=(k[0]=='load'||k[0]=='va')&&(!ON||s.age==null||s.age>8000)?null:s[k[7]],b=el.querySelector('b'),t=f(v,k[4]);
   if(b.textContent!==t){b.textContent=t;el.classList.remove('fl');void el.offsetWidth;el.classList.add('fl')}
   let sub='';const st=s.st[k[0]];
   if(k[5]){const a=liveH[k[5]];if(v!=null&&a.length>12){const d=v-a[a.length-13];sub='\u0394 1m '+(d>0?'+':'')+d.toFixed(k[4])}if(st)sub+=' \u00b7 '+f(st[0],k[4])+'\u2013'+f(st[1],k[4])}
   else sub=k[0]=='flt'?'last abnormal input':k[0]=='va'?(s.rated?'estimate \u00b7 rated '+Math.round(s.rated.v*s.rated.a)+' VA':'needs rated (F) frame'):(v==null&&s.had?'not reported by UPS':'');
   el.querySelector('.sub').textContent=sub||'\u00a0';
   let lv='';if(v!=null){if(k[0]=='in'||k[0]=='out'){const d=Math.abs(v-nom)/nom;lv=d>.2?'e':d>.1?'w':''}else if(k[0]=='load')lv=v>90?'e':v>75?'w':'';else if(k[0]=='bat')lv=F.bl?'e':v<11.5?'w':'';else if(k[0]=='freq'&&s.rated)lv=Math.abs(v-s.rated.f)>3?'w':''}
   el.classList.toggle('w',lv=='w');el.classList.toggle('e',lv=='e')});
  const mx=nom*1.3,bar=(l,v,c)=>'<div class="vb"><div class="t"><span>'+l+'</span><b style="color:var(--tx)">'+f(v)+' V</b></div><div class="bar"><i style="width:'+Math.max(0,Math.min(100,(v||0)/mx*100))+'%;background:'+c+'"></i><s style="left:'+(nom/mx*100)+'%"></s></div></div>';
  $('vb').innerHTML=s.had?bar('Input',s.inV,css('--c1'))+bar('Output',s.outV,css('--c3')):'<div class="mu">No telemetry yet.</div>';
  renderForecast(bs,s,'');$('al').innerHTML=alHTML(A)}
 if(page=='an'){const values=historyMode?H:{in:[s.inV],out:[s.outV],load:[s.load],freq:[s.freq],bat:[s.bat]},last=k=>values[k].length?values[k][values[k].length-1]:null;
  $('lvIn').textContent=f(last('in'))+' V';$('lvOut').textContent=f(last('out'))+' V';$('lvLoad').textContent=f(last('load'),0)+' %';$('lvBat').textContent=f(last('bat'),2)+' V';$('lvFreq').textContent=f(last('freq'))+' Hz';
  $('statsTitle').textContent=historyMode?'Selected month \u00b7 min / max':'Since boot \u00b7 min / max';$('statsNow').textContent=historyMode?'Latest':'Now';
  const R=[['Input','in','V',1],['Output','out','V',1],['Load','load','%',0],['Frequency','freq','Hz',1],['Battery','bat','V',2]];
  $('stats').innerHTML=R.map(r=>{const a=values[r[1]],m=historyMode?(a.length?[Math.min(...a),Math.max(...a)]:null):s.st[r[1]];return'<tr><td>'+r[0]+' ('+r[2]+')</td><td>'+(m?f(m[0],r[3]):'\u2014')+'</td><td><b>'+f(last(r[1]),r[3])+'</b></td><td>'+(m?f(m[1],r[3]):'\u2014')+'</td></tr>'}).join('')}
 if(page=='bt')renderBat();
 if(page=='dg')renderDiag();
 if(page=='ev'){$('al2').innerHTML=alHTML(A);renderOut();if(s.evSeq!==evSeen)loadEvents()}
 if(page=='nw')renderNet();
 if(s.evSeq!==evSeen&&page!='ev'){evSeen=s.evSeq}
}
function renderForecast(bs,s,sfx){
 const fc=bs.fc||{},big=$('fcBig'+sfx),cap=$('fcCap'+sfx),cf=$('fcConf'+sfx);let cls='',t='\u2014',c='';
 if(bs.mode=='dis'){t=fc.eta>=0?'\u2248 '+eta(fc.eta):'\u2014';c='runtime left on battery (down to ~'+(fc.cut||10)+'%)';cls=fc.eta>=0&&fc.eta<300?'low':'dis'}
 else if(bs.mode=='chg'){t=fc.eta>=0?'\u2248 '+eta(fc.eta):'\u2014';c='until fully charged'+(fc.src==='assumed'?' \u2014 assumed rate until a trend is measured':'');cls='chg'}
 else if(bs.mode=='idle'){t=bs.pct!=null&&bs.pct>=97?'Full':'Stable';c='Mains OK \u00b7 battery is not changing noticeably. Runtime on battery at this load: '+(runtimeAt(s,s.load==null?25:Number(s.load)))}
 else{c=bs.status}
 big.textContent=t;big.className='fcv '+cls;cap.textContent=c;
 const good=(fc.src||'').indexOf('measured')>=0||fc.kn>0;cf.hidden=!(bs.mode=='dis'||bs.mode=='chg'||bs.mode=='idle');cf.textContent=good?'good confidence':'rough estimate';cf.className='cf '+(good?'good':'rough');
 const rows=[['Rate',bs.mode=='dis'?'\u2212'+bs.rate.toFixed(1)+' %/h':bs.mode=='chg'?'+'+bs.rate.toFixed(1)+' %/h':'~0 %/h'],['Basis',fc.src&&fc.src!=='none'?fc.src:'\u2014'],['Learned drain',fc.k!=null?fc.k.toFixed(2)+' %/h per 1% load'+(fc.kn?' ('+fc.kn+' upd.)':' (default)'):'\u2014'],['Voltage trend',fc.tv==null?'learning ('+(fc.n||0)+'/8)':(fc.tv>=0?'+':'')+fc.tv.toFixed(3)+' V/h'],['Power cuts',s.out?s.out.n:'\u2014']];
 $('fcDl'+sfx).innerHTML=rows.map(x=>'<dt>'+x[0]+'</dt><dd>'+x[1]+'</dd>').join('')}
function runtimeAt(s,load){const fc=s.fc||{},k=fc.k||6,p=s.batPct==null?0:Number(s.batPct),us=Math.max(0,p-(fc.cut||10));return eta(us/(k*Math.max(load,3))*3600)}
function renderBat(){const s=S,F=s.f||{},bs=BS||batteryState(s),p=bs.pct;
 fxBig.set(p,bs.mode,bs.n,bs.col,p==null?'--':Math.round(p)+'%');$('bigState').textContent=bs.status+(bs.eta?' \u00b7 '+bs.eta:'');$('bigState').className='bstate '+bs.mode;
 const health=!s.had?'No data':F.bl?'Critical':p==null?'Unknown':p<50?'Low':'Voltage estimate',st=s.st&&s.st.bat?f(s.st.bat[0],2)+' \u2013 '+f(s.st.bat[1],2)+' V':'\u2014';
 const storage=s.batModelSaveFailed?'Save failed':s.batModelStored?'Saved in ESP32 NVS':s.batModelStorageAvailable?'Waiting for first save':'NVS unavailable',fc=s.fc||{};
 $('bInfo').innerHTML=[['Voltage (measured)',f(s.bat,2)+' V'],['Min / max since boot',st],['Charge (filtered est.)',p==null?'\u2014':'~'+Math.round(p)+' %'],['State',health],['Charging / discharge',bs.status],['Voltage trend',fc.tv==null?'learning':(fc.tv>=0?'+':'')+(fc.tv/60).toFixed(3)+' V/min'],['Adaptive readings',Number(s.batModelSamples||0).toLocaleString()],['Learned state',storage],['Power path',!s.had?'\u2014':F.ut?'On battery':'Mains present'],['Low flag (b6)',F.bl?'ACTIVE':'clear']].map(x=>'<dt>'+x[0]+'</dt><dd>'+x[1]+'</dd>').join('');
 renderForecast(bs,s,'2');
 const k=fc.k||6,us=Math.max(0,(p||0)-(fc.cut||10)),cur=s.load==null?null:Number(s.load);
 const rows=(cur!=null?[['Now ('+cur+'%)',cur]]:[]).concat([[ '25%',25],['50%',50],['75%',75],['100%',100]]);
 $('rtTbl').innerHTML=s.had&&p!=null?rows.map(r=>{const d=k*Math.max(r[1],3);return'<tr><td>'+r[0]+'</td><td><b>'+eta(us/d*3600)+'</b></td><td>'+d.toFixed(0)+' %/h</td></tr>'}).join(''):'<tr><td colspan="3" class="mu">No data</td></tr>'}
function renderOut(){const o=S.out;if(!o)return;$('outDl').innerHTML=[['Power cuts',o.n],['Currently on battery',o.cur?dur(o.cur):'no'],['Last outage',o.n&&!o.cur?dur(o.last):o.n>1?dur(o.last):'\u2014'],['Longest outage',o.n?dur(o.max):'\u2014'],['Total time on battery',o.n?dur(o.tot):'\u2014']].map(x=>'<dt>'+x[0]+'</dt><dd>'+x[1]+'</dd>').join('')}
const hex=t=>t?[...t].map(c=>c.charCodeAt(0).toString(16).padStart(2,'0').toUpperCase()).join(' ')+' 0D':'--';
function renderDiag(){const s=S,b=s.bits||'--------',SV={e:'critical',w:'warning',i:'info'};
 $('bitsRaw').textContent='bits: '+(b||'--------');
 $('bits').innerHTML=FL.map(x=>{const on=b[7-x[0]]=='1';return'<div class="bit '+(on?'on ':'')+x[4]+'"><span>b'+x[0]+' \u00b7 '+SV[x[4]]+'</span><b>'+x[1]+'</b><small>'+x[2]+'</small><em>'+(on?'ACTIVE':'inactive')+'</em></div>'}).join('');
 $('rawA').textContent=s.rawQS||'--';$('rawH').textContent=hex(s.rawQS);$('rawFA').textContent=s.rawF||'--';$('rawFH').textContent=hex(s.rawF);
 const p=(s.rawQS||'').replace('(','').trim().split(/\s+/),N=[['Input voltage','V',0],['Fault voltage','V',1],['Output voltage','V',2],['Load','%',3],['Frequency','Hz',4],['Battery','V',5],['Temperature','\u00b0C',6]];
 $('parsed').innerHTML=s.had?N.map(n=>{const r=p[n[2]];return'<tr><td>'+n[0]+'</td><td>'+(r||'\u2014')+'</td><td>'+(r&&r.indexOf('-')<0?parseFloat(r)+' '+n[1]:'n/a')+'</td></tr>'}).join('')+'<tr><td>Status bits</td><td>'+(p[7]||'\u2014')+'</td><td></td></tr>':'';
 const t=s.ok+s.fail;
 $('comm').innerHTML=[['UART baud','2400 8N1 (firmware)'],['Success',s.ok],['Failures',s.fail],['Success rate',t?(s.ok/t*100).toFixed(1)+'%':'\u2014'],['Last success',s.age==null?'never':dur(s.age/1000)+' ago'],['Link',s.online?'online':'down']].map(x=>'<dt>'+x[0]+'</dt><dd>'+x[1]+'</dd>').join('');
 const r=s.rated;$('rated').innerHTML=[['Rated voltage',r?r.v+' V':'\u2014'],['Rated current',r?r.a+' A':'\u2014'],['Rated capacity',r?Math.round(r.v*r.a)+' VA (calc.)':'\u2014'],['Rated battery',r?r.b+' V':'\u2014'],['Rated frequency',r?r.f+' Hz':'\u2014'],['ESP32 IP',s.ip],['ESP32 uptime',upf(s.up)]].map(x=>'<dt>'+x[0]+'</dt><dd>'+x[1]+'</dd>').join('')}
function renderNet(){const s=S,q=s.rssi,bars=q>-55?4:q>-67?3:q>-75?2:q>-85?1:0;
 [...$('sig').children].forEach((e,i)=>e.classList.toggle('on',i<bars));$('rssi').textContent=q;$('rq').textContent=['Very weak','Weak','Fair','Good','Excellent'][bars];
 $('lat').textContent=lat;$('dl').textContent=Date.now()-lastOk<6000?'dashboard \u2194 ESP32: connected':'dashboard \u2194 ESP32: unreachable';
 const t=s.ok+s.fail;$('rel').textContent=t?(s.ok/t*100).toFixed(1):'--';$('ul').textContent=s.online?'UPS responding'+(s.age!=null?' \u00b7 last '+dur(s.age/1000)+' ago':''):'UPS not responding';
 $('net').innerHTML=[['Local IP',s.ip],['Hostname',s.host+'.local'],['Uptime',upf(s.up)],['Signal',q+' dBm'],['Device time',s.epoch?new Date(s.epoch*1000).toLocaleString():'not synced'],['Last UPS update',s.age==null?'never':dur(s.age/1000)+' ago']].map(x=>'<dt>'+x[0]+'</dt><dd>'+x[1]+'</dd>').join('')}

async function loadEvents(){try{const j=await(await fetch('/api/events',{cache:'no-store'})).json();EV=j;
 const nw=evPrev<0?0:Math.min(j.length,S.evSeq-evPrev);evPrev=S.evSeq;evSeen=S.evSeq;
 $('eC').textContent=j.filter(e=>e.l==2).length;$('eW').textContent=j.filter(e=>e.l==1).length;$('eI').textContent=j.filter(e=>e.l==0).length;
 const L=j.map((e,i)=>({e,i})).filter(x=>evF=='all'||x.e.l==evF),C=['--ok','--wn','--er'],I=['info','alert','alert'];
 $('events').innerHTML=L.length?L.map(x=>'<div class="ev'+(x.i<nw?' new':'')+'" style="--c:'+css(x.e.l==0?'--ac':C[x.e.l])+'">'+ic(I[x.e.l])+'<span>'+x.e.m+'</span><time>'+(x.e.t?new Date(x.e.t*1000).toLocaleTimeString([],{hour:'2-digit',minute:'2-digit',second:'2-digit'}):'+'+upf(x.e.u))+'</time></div>').join(''):'<div class="mu" style="padding:14px 0">No events recorded yet. Events appear when mains, battery, fault or beeper states change.</div>'}catch(e){}}
document.querySelectorAll('#evf button').forEach(b=>b.onclick=()=>{evF=b.dataset.f;document.querySelectorAll('#evf button').forEach(x=>x.classList.toggle('on',x===b));loadEvents()});
async function loadLog(){try{const j=await(await fetch('/api/log',{cache:'no-store'})).json();const t=$('term');t.textContent=j.length?j.join('\n'):'(no commands sent yet)';t.scrollTop=t.scrollHeight}catch(e){}}

async function tickStatus(){const t0=performance.now();
 try{const r=await fetch('/api/status',{cache:'no-store'});if(!r.ok)throw 0;S=await r.json();lat=Math.round(performance.now()-t0);lastOk=Date.now();document.body.classList.remove('sk');$('bn1').hidden=true;render()}
 catch(e){$('bn1').hidden=false;$('bn1').lastChild.textContent='Dashboard cannot reach the ESP32 \u2014 retrying...';$('ld').className='dot lost';$('lt').textContent='ESP32 OFFLINE'}}
async function tickHist(){try{const j=await(await fetch('/api/history?since='+hseq,{cache:'no-store'})).json();
 if(j.seq<hseq||(hseq>0&&j.from>hseq))for(const k in liveH)liveH[k]=[];
 STEP=j.step;for(const k in liveH){liveH[k]=liveH[k].concat(j[k]);if(liveH[k].length>720)liveH[k]=liveH[k].slice(-720)}hseq=j.seq;
 if(!historyMode){H=liveH;redraw()}}catch(e){}}

let historyRequest=0;
function emptySeries(){return{in:[],out:[],bat:[],load:[],freq:[]}}
function parseRawQS(raw){
 if(typeof raw!=='string')return null;
 const start=raw.indexOf('(');if(start<0)return null;
 const fields=raw.slice(start+1).trim().split(/\s+/);
 if(fields.length<8||fields[7].length!==8)return null;
 const values={in:Number(fields[0]),out:Number(fields[2]),load:Number(fields[3]),freq:Number(fields[4]),bat:Number(fields[5])};
 return Object.values(values).every(Number.isFinite)?values:null;
}
async function loadFirebaseMonth(){
 const month=$('historyMonth').value,match=/^(\d{4})-(\d{2})$/.exec(month),requestId=++historyRequest;
 if(!match){$('historyStatus').textContent='Choose a month first';return}
 $('historyStatus').textContent='Loading Firebase history...';
 try{
  const services=await firebaseServices();
  const snapshot=await services.get(services.ref(services.database,'upsHistory/'+match[1]+'/'+match[2]));
  const data=snapshot.val();
  const rows=(data&&typeof data==='object'?Object.entries(data):[])
   .map(([key,row])=>{const values=row&&parseRawQS(row.rawQS),epoch=Number(row&&row.timestamp!=null?row.timestamp:key);return values&&Number.isFinite(epoch)?{epoch,...values}:null})
   .filter(Boolean)
   .sort((a,b)=>a.epoch-b.epoch);
  if(!historyMode||requestId!==historyRequest)return;
  historyEpochs=rows.map(row=>row.epoch);
  H={in:rows.map(row=>row.in),out:rows.map(row=>row.out),bat:rows.map(row=>row.bat),load:rows.map(row=>row.load),freq:rows.map(row=>row.freq)};
  $('historyStatus').textContent=rows.length?rows.length.toLocaleString()+' samples loaded':'No records for this month';
  if(S)render();redraw();
 }catch(error){
  if(!historyMode||requestId!==historyRequest)return;
  $('historyStatus').textContent='Firebase history unavailable';
  console.error('Firebase history load failed',error);
  toast('Could not load Firebase history: '+error.message,true);
 }
}
function setHistoryMode(enabled){
 historyMode=enabled;
 document.querySelectorAll('#dataMode button').forEach(button=>button.classList.toggle('on',(button.dataset.mode==='history')===enabled));
 $('rng').hidden=enabled;
 $('ptitle').textContent=enabled?'Monthly History':'Live Analytics';
 $('crumb').textContent='UPS / '+(enabled?'History':'Analytics');
 if(enabled){H=emptySeries();historyEpochs=[];loadFirebaseMonth()}
 else{$('historyStatus').textContent='';H=liveH;historyRequest++;if(S)render();redraw()}
}
document.querySelectorAll('#dataMode button').forEach(button=>button.onclick=()=>setHistoryMode(button.dataset.mode==='history'));
function shiftHistoryMonth(offset){
 const current=new Date(),date=new Date(current.getFullYear(),current.getMonth()+offset,1);
 $('historyMonth').value=date.getFullYear()+'-'+String(date.getMonth()+1).padStart(2,'0');
 if(historyMode)loadFirebaseMonth();
}
$('historyMonth').value=new Date().getFullYear()+'-'+String(new Date().getMonth()+1).padStart(2,'0');
$('historyMonth').onchange=()=>{if(historyMode)loadFirebaseMonth()};
$('thisMonth').onclick=()=>shiftHistoryMonth(0);
$('lastMonth').onclick=()=>shiftHistoryMonth(-1);

const ask=(t,m)=>new Promise(r=>{$('mt').textContent=t;$('mm').textContent=m||'';$('mdl').classList.add('show');const d=v=>{$('mdl').classList.remove('show');r(v)};$('my').onclick=()=>d(true);$('mn').onclick=()=>d(false)});
async function cmd(c,btn){if(btn)btn.classList.add('busy');
 try{const j=await(await fetch('/api/cmd?c='+c,{cache:'no-store'})).json();toast(j.msg||'Done',j.ok===false);tickStatus();if(page=='ct')loadLog()}catch(e){toast('Request failed',true)}
 if(btn)btn.classList.remove('busy')}
document.addEventListener('click',async e=>{const b=e.target.closest('[data-c]');if(!b)return;if(b.dataset.q&&!(await ask(b.dataset.q,b.dataset.m)))return;cmd(b.dataset.c,b)});
document.addEventListener('keydown',e=>{if(e.key=='Escape')$('mdl').classList.remove('show')});
async function sendRaw(q){q=(q||'').trim();if(!q)return;
 try{const j=await(await fetch('/api/cmd?c=raw&q='+encodeURIComponent(q),{cache:'no-store'})).json();if(!j.ok)toast(j.msg,true);loadLog();$('rawIn').value=''}catch(e){toast('Request failed',true)}}
function toast(m,er){const t=$('toast');t.innerHTML=ic(er?'alert':'check')+'<span></span>';t.lastChild.textContent=m;t.className='show'+(er?' e':'');clearTimeout(t._t);t._t=setTimeout(()=>t.className='',er?4500:2800)}
function cp(id){const t=$(id).textContent;const done=()=>toast('Copied');if(navigator.clipboard&&window.isSecureContext)navigator.clipboard.writeText(t).then(done);else{const a=document.createElement('textarea');a.value=t;document.body.appendChild(a);a.select();try{document.execCommand('copy');done()}catch(e){}a.remove()}}
function csv(){const n=H.in.length;let t=historyMode?'timestamp,input_V,output_V,load_pct,battery_V,freq_Hz\n':'seconds_ago,input_V,output_V,load_pct,battery_V,freq_Hz\n';
 for(let i=0;i<n;i++)t+=[historyMode?new Date(historyEpochs[i]*1000).toISOString():(n-1-i)*STEP,H.in[i],H.out[i],H.load[i],H.bat[i],H.freq[i]].join(',')+'\n';
 const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([t],{type:'text/csv'}));a.download=historyMode?'ups_history_'+$('historyMonth').value+'.csv':'ups_history.csv';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),1000)}
document.querySelectorAll('#rng button').forEach(b=>b.onclick=()=>{RANGE=+b.dataset.r;document.querySelectorAll('#rng button').forEach(x=>x.classList.toggle('on',x===b));redraw()});
function theme(t,save){document.documentElement.dataset.theme=t;$('thu').setAttribute('href',t=='light'?'#i-moon':'#i-sun');document.querySelector('meta[name=theme-color]').content=t=='light'?'#eef2fb':'#050810';if(save!==false)try{localStorage.setItem('th',t)}catch(e){}requestAnimationFrame(()=>{if(S)render();redraw()})}
$('theme').onclick=()=>theme(document.documentElement.dataset.theme=='light'?'dark':'light');
try{const t=localStorage.getItem('th');if(t)theme(t);else if(matchMedia('(prefers-color-scheme:light)').matches)theme('light',false)}catch(e){}
setInterval(()=>{$('clk').textContent=new Date().toLocaleTimeString()},1000);
let rz;addEventListener('resize',()=>{clearTimeout(rz);rz=setTimeout(redraw,120)});
go(location.hash.slice(1));tickStatus();tickHist();setInterval(tickStatus,2000);setInterval(tickHist,5000);setInterval(()=>{if(page=='ct')loadLog()},4000);
</script></body></html>)rawliteral";