"use strict";
function formatValue(value,digits=1){
 return Number.isFinite(value)?value.toLocaleString("ru-RU",{maximumFractionDigits:digits}):"—";
}
function renderMetrics(table,headers,metrics){
 table.replaceChildren();
 function row(cells){
  const line=table.insertRow();
  for(const text of cells)line.insertCell().textContent=text;
 }
 row(headers);
 for(const metric of metrics){
  const title=[metric.label,metric.unit].filter(Boolean).join(", ");
  row([title,...metric.values.map(value=>formatValue(value,metric.digits))]);
 }
}
function observeGlass(store){
 const panels=[...document.querySelectorAll("header,aside,.tools,#hint,#report,#mnemo")];
 let frame=0;
 function update(){
  if(frame)return;
  frame=requestAnimationFrame(()=>{
   frame=0;
   const rectangles=panels.map(panel=>panel.getBoundingClientRect()).filter(r=>r.width&&r.height);
   store.glass(rectangles.map(r=>[r.left/innerWidth,r.top/innerHeight,r.right/innerWidth,r.bottom/innerHeight]));
  });
 }
 const observer=new ResizeObserver(update);
 for(const panel of panels)observer.observe(panel);
 window.addEventListener("resize",update);
 update();
}
