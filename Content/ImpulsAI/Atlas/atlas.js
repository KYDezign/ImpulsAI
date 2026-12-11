"use strict";
const $ = id => document.getElementById(id);
const canvas = document.querySelector("canvas"), ctx = canvas.getContext("2d");
const key = "impulsai.workshop.v1";
// Local metric frame on WGS84 at the configured site origin (east/north).
const geo=siteFrame(...seed.frame.origin);
const definitions = Object.fromEntries(Object.entries(seed.types).map(([key,t])=>[key,[t.label,t.w,t.h]]));
const initial = seed.objects;
let state={schema_version:seed.schema_version,objects:initial,changes:[],processes:[]}, locked=false;
function isa(type,parent){while(type){if(type===parent)return true;type=seed.classes[type]}return false}
function validate(s){
 validateModel(s);
 if(!Array.isArray(s.objects)||!Array.isArray(s.changes))throw Error("Формат каталога");
 const ids=new Set(s.objects.map(o=>o.id));
 if(ids.size!==s.objects.length)throw Error("Повтор ID");
 for(const o of s.objects){
  if(!definitions[o.type]||!o.id||!o.title.trim()||!(o.w>0&&o.h>0)||
   !Number.isFinite(o.lat)||!Number.isFinite(o.lon)||Math.abs(o.lat)>90||Math.abs(o.lon)>180)throw Error("Проверьте название, тип и широту и долготу");
  if(o.relation){
   const t=seed.relations[o.relationType||"associated"],dst=s.objects.find(x=>x.id===o.relation);
   if(!t||!dst||!isa(o.type,t.source)||!isa(dst.type,t.target))throw Error("Типы объектов несовместимы с выбранной связью");
  }
  if(o.processId&&!s.processes?.some(p=>p.id===o.processId))throw Error("Процесс отсутствует в справочнике");
  if(o.relation&&(!ids.has(o.relation)||o.relation===o.id))throw Error("Недопустимая связь");
 }
}
let previous="", nativeStore=null;
async function restore(){
 try{
  if(window.ue||location.search.includes("check=")){
   for(let i=0;i<100&&!window.ue?.atlas;i++)await new Promise(r=>setTimeout(r,50));
   const binding=window.ue?.atlas;
   if(!binding)throw Error("Мост UE не подключён");
   const call=async(name,...args)=>{
    const fn=binding[name]||binding[name.toLowerCase()];
    if(typeof fn!=="function")throw Error("Нет метода "+name+" ("+Object.keys(binding).join(",")+")");
    const result=await fn.apply(binding,args);
    if(typeof result==="string")return result;
    if(result&&typeof result==="object")return result.ReturnValue??result.returnValue??result.returnvalue??"";
    return "";
   };
   nativeStore={glass:areas=>call("SetGlass",JSON.stringify(areas)),navigate:(x,y,z)=>call("Navigate",x,y,z),pick:(x,y)=>call("Pick",x,y),focus:id=>call("FocusObject",id),apply:rows=>call("ApplyScene",rows),readcatalog:()=>call("ReadCatalog"),savecatalog:(a,b)=>call("SaveCatalog",a,b),savereport:a=>call("SaveReport",a)};
  }
  const raw=nativeStore?await nativeStore.readcatalog():localStorage.getItem(key);
  previous=raw||"";
  if(raw){const saved=upgrade(JSON.parse(raw));validate(saved);state=saved}
  if(nativeStore){await applyScene(state);await enableScene()}
 }catch(e){locked=true;$("status").textContent="Ошибка чтения каталога. Сохранение заблокировано: "+e.message}
 choose(state.objects[0]);
 document.title="ImpulsAI · Карта готова";
}
let selected=state.objects[0]?.id, draft=null, zoom=1, cx=25, cy=15;
const option=(value,text)=>new Option(text,value);
for(const [id,r] of Object.entries(seed.relations))$("relType").add(option(id,r.label));
for(const [id,[label]] of Object.entries(definitions))$("kind").add(option(id,label));
function list(){
 const q=$("search").value.trim().toLowerCase();
 $("list").replaceChildren(...state.objects.filter(o=>o.title.toLowerCase().includes(q)).map(o=>option(o.id,o.title)));
 $("list").value=selected;
}
function choose(o){
 if(!o)return;
 draft=o;selected=o.id;list();
 for(const field of ["title","lat","lon","process"])$(field).value=o[field];
 $("kind").value=o.type;showType(o.type,o.functionId);showAssembly(o);$("kind").disabled=state.objects.some(x=>x.id===o.id);
 $("relation").replaceChildren(option("","Без связи"),...state.objects.filter(x=>x.id!==o.id).map(x=>option(x.id,x.title)));
 $("relation").value=o.relation;$("relType").value=o.relationType||"associated";
 $("processes").replaceChildren(...(state.processes||[]).map(p=>option(p.title,p.title)));
 $("dimensions").textContent=o.w+" × "+o.h+" м · "+o.source;
 draw();
}
function geometry(){
 const w=canvas.clientWidth,h=canvas.clientHeight;
 return {w,h,s:Math.min(w/300,h/220)*zoom};
}
function draw(){
 if(canvas.hidden)return;
 const {w,h,s}=geometry();if(!w||!h)return;
 const ratio=window.devicePixelRatio||1;canvas.width=Math.round(w*ratio);canvas.height=Math.round(h*ratio);
 ctx.setTransform(ratio,0,0,ratio,0,0);ctx.fillStyle="#12151e";ctx.fillRect(0,0,w,h);
 const xy=(x,y)=>[w/2+(x-cx)*s,h/2-(y-cy)*s];
 const grid=10**Math.round(Math.log10(80/s));ctx.strokeStyle="#303549";ctx.beginPath();
 for(let x=Math.floor((cx-w/(2*s))/grid)*grid;x<cx+w/(2*s);x+=grid){
  const [px]=xy(x,0);ctx.moveTo(px,0);ctx.lineTo(px,h);}
 for(let y=Math.floor((cy-h/(2*s))/grid)*grid;y<cy+h/(2*s);y+=grid){
  const [,py]=xy(0,y);ctx.moveTo(0,py);ctx.lineTo(w,py);}ctx.stroke();
 for(const o of ordered()){
  const [x,y]=xy(geo.x(o.lon),geo.y(o.lat));
  ctx.fillStyle="#"+seed.appearance.color_srgb;ctx.globalAlpha=o.type==="Land"?.14:.85;
  ctx.beginPath();
  if(componentsFor(o.type).geometry.shape==="cylinder")ctx.ellipse(x,y,o.w*s/2,o.h*s/2,0,0,2*Math.PI);
  else ctx.rect(x-o.w*s/2,y-o.h*s/2,o.w*s,o.h*s);
  ctx.fill();ctx.globalAlpha=1;
  if(o.id===selected&&o.relation){const target=state.objects.find(k=>k.id===o.relation);if(target){
   const [tx,ty]=xy(geo.x(target.lon),geo.y(target.lat));ctx.save();ctx.strokeStyle="#a9b6cb";ctx.setLineDash([5,5]);ctx.beginPath();ctx.moveTo(x,y);ctx.lineTo(tx,ty);ctx.stroke();ctx.restore();
   ctx.beginPath();if(componentsFor(o.type).geometry.shape==="cylinder")ctx.ellipse(x,y,o.w*s/2,o.h*s/2,0,0,2*Math.PI);else ctx.rect(x-o.w*s/2,y-o.h*s/2,o.w*s,o.h*s);
  }}
  if(o.id===selected){ctx.strokeStyle="#d7e2f2";ctx.lineWidth=2;ctx.stroke();ctx.lineWidth=1;}
 }
 $("scale").textContent="Север ↑ · сетка "+grid+" м · центр "+(geo.lat(cy)).toFixed(6)+"°, "+(geo.lon(cx)).toFixed(6)+"°";
}
function ordered(){return [...state.objects].sort((a,b)=>Number(b.type==="Land")-Number(a.type==="Land"))}
function magnify(f,x=canvas.clientWidth/2,y=canvas.clientHeight/2){
 const {w,h,s}=geometry();const next=Math.max(.25,Math.min(32,zoom*f));
 cx+=(x-w/2)/s*(1-zoom/next);cy-=(y-h/2)/s*(1-zoom/next);zoom=next;draw();
}
$("plus").onclick=()=>magnify(1.5);$("minus").onclick=()=>magnify(1/1.5);
$("home").onclick=()=>{zoom=1;cx=25;cy=15;draw()};
canvas.onwheel=e=>{e.preventDefault();magnify(e.deltaY<0?1.25:.8,e.offsetX,e.offsetY)};
let drag;
canvas.onpointerdown=e=>{drag={x:e.clientX,y:e.clientY,cx,cy};canvas.setPointerCapture(e.pointerId)};
canvas.onpointermove=e=>{if(drag){const {s}=geometry();cx=drag.cx-(e.clientX-drag.x)/s;cy=drag.cy+(e.clientY-drag.y)/s;draw()}};
canvas.onpointerup=e=>{if(drag&&Math.hypot(e.clientX-drag.x,e.clientY-drag.y)<4){
 const {s,w,h}=geometry(),x=cx+(e.offsetX-w/2)/s,y=cy-(e.offsetY-h/2)/s;
 choose(ordered().reverse().find(o=>{
 const dx=(x-geo.x(o.lon))/(o.w/2),dy=(y-geo.y(o.lat))/(o.h/2);
 return componentsFor(o.type).geometry.shape==="cylinder"?dx*dx+dy*dy<=1:Math.abs(dx)<=1&&Math.abs(dy)<=1;}));}drag=null};
canvas.onpointercancel=()=>drag=null;
$("list").onchange=()=>choose(state.objects.find(o=>o.id===$("list").value));
$("search").oninput=list;
$("add").onclick=()=>choose({id:crypto.randomUUID(),type:"Tank",title:"",lat:geo.lat(cy),lon:geo.lon(cx),w:42,h:42,source:"Учебные размеры",relation:"",process:""});
$("edit").onsubmit=async e=>{
 e.preventDefault();if(locked||!draft)return;
 const before=state.objects.find(o=>o.id===draft.id)||null,type=$("kind").value;
 const after={...draft,type,parentId:$("parentId").value,functionId:$("functional").value,title:$("title").value.trim(),lat:Number($("lat").value),lon:Number($("lon").value),
 relation:$("relation").value,relationType:$("relType").value,process:$("process").value.trim()};
 const processes=[...(state.processes||[])];
 if(after.process){
  let proc=processes.find(p=>p.title.toLocaleLowerCase("ru")===after.process.toLocaleLowerCase("ru"));
  if(!proc){proc={id:crypto.randomUUID(),type:"Process",title:after.process};processes.push(proc)}
  after.processId=proc.id;after.process=proc.title;
 }else{delete after.processId}
 if(!before){[,after.w,after.h]=definitions[type]}
 if(JSON.stringify(before)===JSON.stringify(after)){$("status").textContent="Изменений нет";return}
 const next={...state,processes,objects:before?state.objects.map(o=>o.id===after.id?after:o):[...state.objects,after],
 changes:[...state.changes,{at:new Date().toISOString(),before,after}]};
 try{await persist(next);choose(after);$("status").textContent="Сохранено"}
 catch(err){$("status").textContent="Ошибка сохранения: "+err.message}
};
async function applyScene(model){
 const rows=model.objects.map(o=>({id:o.id,editorLabel:o.editorLabel||"",type:o.type,lat:o.lat,lon:o.lon,relation:o.relation,x:geo.x(o.lon),y:geo.y(o.lat),w:o.w,h:o.h,z:seed.types[o.type].height_m}));
 const err=await nativeStore.apply(JSON.stringify(rows));if(err)throw Error(err);
}
$("inspect3d").onclick=async()=>{const error=await nativeStore.focus(selected);if(error)$("status").textContent=error};
async function persist(next){validate(next);const payload=JSON.stringify(next);if(nativeStore){const error=await nativeStore.savecatalog(previous,payload);if(error)throw Error(error);previous=payload}else{localStorage.setItem(key,payload)}const changed=state.objects!==next.objects;state=next;if(nativeStore&&changed)await applyScene(state);}
function report(){
 renderPeriods();
 const rows=state.changes.slice().reverse().map(c=>{const a=document.createElement("article");
 const delta=["title","type","lat","lon","parentId","functionId","relation","relationType","process"].filter(k=>c.before?.[k]!==c.after[k]).map(k=>({title:"Название",type:"Тип",lat:"Широта",lon:"Долгота",parentId:"Родитель",functionId:"Функциональный узел",relation:"Объект связи",relationType:"Тип связи",process:"Процесс"})[k]+": "+(c.before?.[k]??"—")+" → "+(c.after[k]??"—"));
 a.textContent=new Date(c.at).toLocaleString("ru")+" · "+c.after.title+" · "+delta.join(" / ");return a});
 $("history").replaceChildren(...rows);if(!rows.length)$("history").textContent="Сохранённых изменений пока нет.";
}
$("download").onclick=async()=>{if(nativeStore){try{$("exportStatus").textContent=await nativeStore.savereport(JSON.stringify(reportData(),null,2))}catch(e){$("exportStatus").textContent=e.message}return}const url=URL.createObjectURL(new Blob([JSON.stringify(reportData(),null,2)],{type:"application/json"}));
 const a=document.createElement("a");a.href=url;a.download="ImpulsAI-report.json";a.click();setTimeout(()=>URL.revokeObjectURL(url),1000)};
for(const button of document.querySelectorAll("nav button"))button.onclick=()=>{
 for(const id of ["map","report","mnemo"])$(id).hidden=id!==button.dataset.view;
 for(const b of document.querySelectorAll("nav button"))b.setAttribute("aria-current",String(b===button));
 if(button.dataset.view==="report")report();else draw();
};
document.querySelector("nav button").setAttribute("aria-current","true");
new ResizeObserver(draw).observe(canvas);restore();
