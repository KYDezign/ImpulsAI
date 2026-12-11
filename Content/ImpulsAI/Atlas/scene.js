"use strict";
async function enableScene(){
 $("cds").hidden=false;
 $("cds").onclick=()=>nativeStore.focus("@cds");
 $("earth").hidden=false;
 $("earth").onclick=()=>nativeStore.focus("@earth");
 await nativeStore.focus("@earth");
 const orbit=$("orbit");
 document.documentElement.classList.add("scene");
 document.querySelector("[data-view=map]").textContent="Сцена 3D";
 canvas.hidden=true;
 $("scale").hidden=true;
 for(const element of [orbit,$("inspect3d"),$("fold"),$("hint")])element.hidden=false;
 const pane=document.querySelector("aside");
 const toggle=show=>{
  pane.hidden=!show;
  $("fold").setAttribute("aria-expanded",String(show));
 };
 toggle(false);
 observeGlass(nativeStore);
 $("fold").onclick=()=>toggle(pane.hidden);
 $("home").onclick=()=>nativeStore.focus(state.objects.find(o=>o.type==="Land")?.id||selected);
 $("plus").onclick=()=>nativeStore.navigate(0,0,0.8);
 $("minus").onclick=()=>nativeStore.navigate(0,0,1.25);
 async function focusObject(object){
  if(!object)return;
  if(Math.abs(geo.x(object.lon))<=5000&&Math.abs(geo.y(object.lat))<=5000){
   await nativeStore.focus(object.id);
  }else{
   await nativeStore.focus("@earth");
   await nativeStore.navigate(60-object.lon,48-object.lat,0.45);
  }
 }
 $("inspect3d").onclick=()=>focusObject(state.objects.find(o=>o.id===selected));
 $("list").onchange=()=>{
  const object=state.objects.find(o=>o.id===$("list").value);
  if(object){choose(object);focusObject(object)}
 };
 let drag=null, frame=0, dx=0, dy=0;
 orbit.onwheel=e=>{
  e.preventDefault();
  nativeStore.navigate(0,0,e.deltaY<0?0.87:1/0.87);
 };
 orbit.onpointerdown=e=>{
  drag={x:e.clientX,y:e.clientY,moved:false};
  orbit.setPointerCapture(e.pointerId);
 };
 orbit.onpointermove=e=>{
  if(!drag)return;
  const x=e.clientX-drag.x,y=e.clientY-drag.y;
  if(!drag.moved&&Math.hypot(x,y)<4)return;
  drag={x:e.clientX,y:e.clientY,moved:true};
  dx+=x;dy+=y;
  if(!frame)frame=requestAnimationFrame(()=>{
   nativeStore.navigate(-dx*0.24,dy*0.24,1);
   frame=dx=dy=0;
  });
 };
 orbit.onpointercancel=()=>drag=null;
 orbit.onpointerup=async e=>{
  const click=drag&&!drag.moved;
  drag=null;
  if(!click)return;
  const id=await nativeStore.pick(e.clientX/innerWidth,e.clientY/innerHeight);
  if(id.startsWith("@")){
   const [lat,lon]=id.slice(1).split(",").map(Number);
   toggle(true);$("add").click();$("lat").value=lat;$("lon").value=lon;
   $("title").focus();return;
  }
  const object=state.objects.find(o=>o.id===id);
  toggle(Boolean(object));
  if(object){$("search").value="";choose(object)}
 };
}
