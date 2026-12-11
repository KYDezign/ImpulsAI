import {spawn} from "node:child_process";
import {mkdtemp,rm,readFile} from "node:fs/promises";
import {tmpdir} from "node:os";
import path from "node:path";
import assert from "node:assert/strict";
import {once} from "node:events";

const profile=await mkdtemp(path.join(tmpdir(),"impulsai-check-"));
const page=new URL("../Content/ImpulsAI/Atlas/index.html",import.meta.url).href;
async function run(operation) {
 const proc=spawn(process.env.CHROME_PATH||"C:/Program Files/Google/Chrome/Application/chrome.exe",
 ["--headless=new","--remote-debugging-pipe","--no-first-run","--disable-extensions","--disable-gpu","--user-data-dir="+profile],
 {stdio:["ignore","ignore","ignore","pipe","pipe"]});
 const closed=once(proc,"exit");const inbox=new Map();let seq=0,buffer="";
 proc.stdio[4].setEncoding("utf8");
 proc.stdio[4].on("data",data=>{buffer+=data;let end;
 while((end=buffer.indexOf("\0"))>=0){const message=JSON.parse(buffer.slice(0,end));buffer=buffer.slice(end+1);
 if(inbox.has(message.id)){inbox.get(message.id)(message);inbox.delete(message.id)}}});
 async function send(method,params={},sessionId){
 const id=++seq;const answer=new Promise((res,rej)=>{const timer=setTimeout(()=>rej(Error(method+" timeout")),12000);
 inbox.set(id,msg=>{clearTimeout(timer);msg.error?rej(Error(msg.error.message)):res(msg.result)})});
 proc.stdio[3].write(JSON.stringify({id,method,params,sessionId})+"\0");return answer;}
 try{
 const {targetId}=await send("Target.createTarget",{url:page});
 const {sessionId}=await send("Target.attachToTarget",{targetId,flatten:true});
 async function evaluate(expression){const result=await send("Runtime.evaluate",{expression,returnByValue:true,awaitPromise:true},sessionId);
 if(result.exceptionDetails)throw Error(result.exceptionDetails.exception?.description||result.exceptionDetails.text);
 return result.result.value}
 let ready=false;
 for(let i=0;i<100;i++){if(await evaluate("document.querySelector('#list')?.options.length > 0")){ready=true;break}await new Promise(r=>setTimeout(r,60))}
 assert(ready,"Atlas initialization");await operation(evaluate);
 }finally{await send("Browser.close").catch(()=>proc.kill());await closed}
}
try{
 await run(async e=>{
 assert.equal(await e("state.objects.length"),5);
 assert.equal(await e("componentsFor('Tank').geometry.unit"),"m");
 assert.equal(await e("componentsFor('Tank').geometry.shape"),"cylinder");
 assert.equal(await e("componentsFor('Vehicle').geometry.shape"),"box");
 assert.equal(await e("upgrade({objects:[{type:'Tank',id:'sample-tank-a'},{id:'sample-Land',type:'Land'}]}).objects[0].parentId"),"sample-Land");
 assert.equal(await e("(()=>{try{validateAssembly([{id:'a',type:'Installation',parentId:'b'},{id:'b',type:'Installation',parentId:'a'}]);return false}catch(e){return e.message.includes('Цикл')}})()"),true);
 assert.equal(await e("(()=>{const f=siteFrame(55,179.999);return Math.round(f.x(f.lon(350)))===350&&Math.round(f.y(f.lat(-125)))===-125})()"),true);
 assert.equal(await e("Math.round(geo.x(state.objects[1].lon)-geo.x(state.objects[0].lon))"),55);
 await e("document.getElementById('plus').click()");assert.equal(await e("zoom"),1.5);
 await e("document.getElementById('title').value='Резервуар QA';document.getElementById('edit').requestSubmit()");
 assert.equal(await e("state.changes.length"),1);
 await e("document.getElementById('add').click();document.getElementById('title').value='Транспорт QA';document.getElementById('kind').value='Vehicle';document.getElementById('kind').dispatchEvent(new Event('change'));document.getElementById('parentId').value='sample-Land';document.getElementById('relation').value='sample-tank-a';document.getElementById('relType').value='serves';document.getElementById('process').value='Проверка';document.getElementById('edit').requestSubmit()");
 assert.equal(await e("state.objects.length"),6);
 });
 await run(async e=>{
 assert.equal(await e("state.objects[0].title"),"Резервуар QA");
 assert.equal(await e("state.objects.at(-1).relation"),"sample-tank-a");
 assert.equal(await e("state.objects.at(-1).parentId"),"sample-Land");
 assert.equal(await e("state.objects.at(-1).relationType"),"serves");
 assert.equal(await e("state.processes[0].id===state.objects.at(-1).processId"),true);
 await e("document.querySelector('[data-view=report]').click()");assert.equal(await e("document.querySelectorAll('#history article').length"),2);
 assert.match(await e("document.getElementById('metrics').rows[1].cells[1].textContent"),/72/);
 const comparison=await e(`(async()=>{const fixture={count:2,period:"2026-08-01..2026-08-31",regions:[{name:"Учебный А"},{name:"Учебный Б"}]};const file=new File([JSON.stringify(fixture)],"test-only.json");await $("periodFile").onchange({target:{files:[file],value:""}});return state.comparison.regions})()`);
 assert.equal(comparison,2);

 await e("document.querySelector('[data-view=mnemo]').click()");assert.equal(await e("document.getElementById('mnemo').hidden"),false);
 });
 await run(async e=>{
  assert.equal(await e("state.comparison.regions"),2);
  const checks=await e(`(async()=>{
   const make=(period,regions)=>oilSnapshot(new File([JSON.stringify({period,count:regions.length,regions})],"fixture.json"));
   const base=await make("2026-01-01..2026-01-02",[{name:"А",amount:0},{name:"Б",amount:12}]);
   const later=await make("2026-02-01..2026-02-03",[{name:"Б",amount:18},{name:"А",amount:9}]);
   const changed=await make("2026-02-01..2026-02-03",[{name:"Б",amount:18},{name:"В",amount:9}]);
   const missing=await make("2026-02-01..2026-02-03",[{name:"Б"},{name:"А",amount:9}]);
   const failures=[];
   for(const [period,rows] of [["2026-02-30..2026-03-01",[{name:"А"}]],["2026-01-01..2026-01-02",[{name:"А"},{name:" а "}]],["2026-01-01..2026-01-02",[{name:"А",amount:-5}]]]){
    try{await make(period,rows)}catch{failures.push(true)}
   }
   return [comparisonOf(base,later),!!comparisonOf(base,changed).reason,missing.tonnes,failures.length,comparisonOf({...base,tonnes:0},later).pctDaily];
  })()`);
  assert.deepEqual(checks,[{regions:0,daily:3,tonnes:null,pctDaily:50},true,null,3,null]);
 });
 if(process.argv[2]){
  const snapshot=await readFile(process.argv[2],"utf8");
  await run(async e=>{
   const actual=await e(`oilSnapshot(new File([${JSON.stringify(snapshot)}],"local.json"))`);
   assert.equal(actual.regions,actual.measured);
   console.log("Local snapshot:",actual.period,actual.regions,actual.tonnes,actual.days);
   if(process.argv[3]){
    const seedText=await readFile(process.argv[3],"utf8");
    const baseline=JSON.parse(seedText.slice(seedText.indexOf("{"),seedText.lastIndexOf("}")+1)).oil;
    for(const field of ["regions","days","tonnes","coverage","period"])assert.equal(actual[field],baseline[field]);
   }
  });
 }
 console.log("PASS: OIL coverage, daily delta, duplicates, missing and zero values, persistence");
 console.log("PASS: map scale, edit, create, relation, two browser processes, report, placeholder");
}finally{await rm(profile,{recursive:true,force:true,maxRetries:5,retryDelay:200})}
