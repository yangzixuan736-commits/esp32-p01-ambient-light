#pragma once

static const char PAGE[] PROGMEM = R"PAGE(<!doctype html>
<html lang="zh-CN"><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<title>微光 · 五灯氛围灯</title>
<style>
*{box-sizing:border-box}
body{margin:0;color:#ecf3f3;background:#0f171d;font:16px/1.5 -apple-system,BlinkMacSystemFont,"PingFang SC","Microsoft YaHei",sans-serif}
main{max-width:600px;margin:0 auto;padding:18px 14px 32px}
header,.row,.spread{display:flex;align-items:center;justify-content:space-between}
header{padding:5px 3px 15px}section{background:#19252e;border:1px solid #2d3b42;border-radius:20px;margin:0 0 13px;padding:16px}
h1,h2,p{margin:0}h1{font-size:24px;font-weight:650}h2{font-size:16px;font-weight:600}
p,small,footer,#link{font-size:14px;color:#abbdc7}p{margin-top:8px}
#link{padding:5px 10px;background:#24343d;border-radius:22px}
#link.good,.accent{color:#ffce87}#link.bad,#notice.bad{color:#ffab9b}
#notice{font-size:14px;color:#ffce87;min-height:22px;padding:0 4px 10px}
.row{margin:10px -4px 0}.row>*{flex:1;min-width:0;margin:0 4px}
button,input,select{font:inherit}button,select{background:#2a3d47;color:#f1f7f8;border:1px solid #3b505a;border-radius:13px;min-height:48px;padding:10px 8px}
button{cursor:pointer;touch-action:manipulation}button:active{transform:scale(.97)}
button.on,button.primary{color:#0d1c22;background:#ffce87;border-color:#ffce87;font-weight:bold}
button.danger{border-color:#c16458;background:#512e30;color:#ffc4b9}button:disabled{opacity:.42;cursor:default}
input[type=range]{width:100%;height:38px;margin:8px 0 0;accent-color:#ffce87;cursor:pointer}
output,.value{font-variant-numeric:tabular-nums;color:#ffce87;font-weight:600}
.big{font-size:40px;line-height:1.2;letter-spacing:-1px;font-weight:600;font-variant-numeric:tabular-nums}
footer{padding:2px 4px}div,button{-webkit-tap-highlight-color:transparent}
@media(max-width:350px){main{padding:12px 8px}section{padding:12px}button{font-size:14px}h1{font-size:22px}.big{font-size:32px}}
.lamp{display:flex;justify-content:space-around;padding:23px 5px 30px}
.lamp i{width:13%;max-width:48px;aspect-ratio:1;border-radius:50%;height:38px}
input[type=color]{min-height:46px;min-width:65px;padding:3px;border:none;background:#334751;border-radius:9px}
.chip{height:48px;border:0}#swatch{letter-spacing:.05em}
</style></head>
<body><main>
<header><div><small>01 / 微光</small><h1>五灯氛围灯</h1></div><span id="link">正在连接</span></header>
<div id="notice" role="status" aria-live="polite"></div>
<section>
  <div class="lamp" id="lamps"><i></i><i></i><i></i><i></i><i></i></div>
  <div class="spread"><span id="mode">正在读取灯光</span><button id="power" disabled>开灯</button></div>
</section>
<section>
  <div class="spread"><h2>选择颜色</h2><span id="swatch"></span><input type="color" id="rgb" value="#ffa552" aria-label="选色"></div>
  <div class="row" id="presets">
    <button class="chip" style="background:#ffaf67" aria-label="暖橙"></button>
    <button class="chip" style="background:#f85778" aria-label="珊瑚"></button>
    <button class="chip" style="background:#ac87ff" aria-label="薰衣草"></button>
    <button class="chip" style="background:#4fb5ff" aria-label="晴蓝"></button>
    <button class="chip" style="background:#59ecbe" aria-label="薄荷"></button>
    <button class="chip" style="background:#ffffff" aria-label="白色"></button>
  </div>
</section>
<section>
  <div class="spread"><h2>亮度</h2><output id="pct">—</output></div>
  <input id="level" type="range" min="0" max="100" value="30" aria-label="亮度">
  <div class="row"><button id="m0">常亮</button><button id="m1">呼吸</button><button id="m2">追逐</button></div>
</section>
<footer>上方为灯效示意，动画相位以灯珠为准。松开滑块即应用亮度。</footer>
</main>
<script>
'use strict';
var $=function(id){return document.getElementById(id)};
function txt(id,value){$(id).textContent=value}
function message(value,bad){
  txt('notice',value||'');
  $('notice').className=bad?'bad':'';
}
function request(data,done,timeout){
  var x=new XMLHttpRequest(), ended=false;
  function end(err,r){
    if(ended)return;
    ended=true;
    txt('link',err?'连接中断':'已连接');
    $('link').className=err?'bad':'good';
    if(err)message('请检查 Wi-Fi，连回 ESP32-Glow-01 后刷新。',true);
    else if(r.error)message(r.error,true);
    else message('');
    done(err||r.error,r);
  }
  x.open(data?'POST':'GET',data?'/control':'/state',true);
  x.timeout=timeout||2100;
  if(data){
    x.setRequestHeader('Content-Type','application/x-www-form-urlencoded');
    x.setRequestHeader('X-Panel','local');
  }
  x.onload=function(){
    var r;
    try{r=JSON.parse(x.responseText)}catch(e){end(true,{});return}
    end(x.status!==200&&!r.error,r);
  };
  x.onerror=x.ontimeout=x.onabort=function(){end(true,{})};
  x.send(data||null);
}
function active(id,on){$(id).className=on?'on':''}
var changeId=0,pending=0,reading=false;
function send(data){
  var n=++changeId;
  pending++;
  request(data,function(err,s){
    pending--;
    if(!err&&n===changeId)render(s);
  });
}
function refresh(){
  if(pending||reading||document.hidden)return;
  var n=changeId;
  reading=true;
  request(null,function(err,s){
    reading=false;
    if(!err&&n===changeId)render(s);
  });
}
function start(ms){
  refresh();
  setInterval(refresh,ms);
  document.addEventListener('visibilitychange',refresh);
}
var state=null,editing=false,modes=['常亮','呼吸','追逐'],hex=['ffaf67','f85778','ac87ff','4fb5ff','59ecbe','ffffff'];
function render(s){
  state=s;
  $('power').disabled=false;
  txt('power',s.on?'关灯':'开灯');active('power',s.on);
  txt('mode',s.on?modes[s.mode]+' · '+s.level+'%':'灯光已关闭');
  if(!editing){$('level').value=s.level;txt('pct',s.level+'%')}
  $('rgb').value='#'+s.rgb;
  txt('swatch','#'+s.rgb.toUpperCase());
  for(var i=0;i<3;i++)active('m'+i,i===s.mode);
}
function preview(){
  if(!state)return;
  var dots=$('lamps').children,t=Date.now(),s=state;
  for(var i=0;i<5;i++){
    var k=s.on?s.level/100:0;
    if(s.mode===1)k*=.55-.45*Math.cos(2*Math.PI*t/3200);
    if(s.mode===2&&Math.floor(t/230)%5!==i)k*=.08;
    dots[i].style.background='#'+s.rgb;
    dots[i].style.opacity=.08+.92*Math.sqrt(k);
    dots[i].style.boxShadow='0 0 '+Math.round(32*k)+'px #'+s.rgb;
  }
}
$('power').onclick=function(){send('on='+(state.on?0:1))};
$('level').oninput=function(){editing=true;txt('pct',this.value+'%')};
$('level').onchange=function(){editing=false;send('level='+this.value)};
$('level').onblur=function(){editing=false};
$('rgb').onchange=function(){send('rgb='+this.value.replace('#',''))};
hex.forEach(function(c,i){$('presets').children[i].onclick=function(){send('rgb='+c)}});
modes.forEach(function(m,i){$('m'+i).onclick=function(){send('mode='+i)}});
start(1800);
setInterval(preview,70);
</script></body></html>)PAGE";
