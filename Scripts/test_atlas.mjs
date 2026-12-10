import {spawn} from "node:child_process";
import {mkdtemp,rm} from "node:fs/promises";
import {tmpdir} from "node:os";
import path from "node:path";
import assert from "node:assert/strict";
import {once} from "node:events";

const profile=await mkdtemp(path.join(tmpdir(),"impulsai-check-"));
const page=new URL("../Content/Atlas/index.html",import.meta.url).href;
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
 assert.equal(await e("(()=>{const f=siteFrame(55,179.999);return Math.round(f.x(f.lon(350)))===350&&Math.round(f.y(f.lat(-125)))===-125})()"),true);
 assert.equal(await e("Math.round(geo.x(state.objects[1].lon)-geo.x(state.objects[0].lon))"),55);
 await e("document.getElementById('plus').click()");assert.equal(await e("zoom"),1.5);
 await e("document.getElementById('title').value='Резервуар QA';document.getElementById('edit').requestSubmit()");
 assert.equal(await e("state.changes.length"),1);
 await e("document.getElementById('add').click();document.getElementById('title').value='Транспорт QA';document.getElementById('kind').value='Vehicle';document.getElementById('relation').value='sample-tank-a';document.getElementById('relType').value='serves';document.getElementById('process').value='Проверка';document.getElementById('edit').requestSubmit()");
 assert.equal(await e("state.objects.length"),6);
 });
 await run(async e=>{
 assert.equal(await e("state.objects[0].title"),"Резервуар QA");
 assert.equal(await e("state.objects.at(-1).relation"),"sample-tank-a");
 assert.equal(await e("state.objects.at(-1).relationType"),"serves");
 assert.equal(await e("state.processes[0].id===state.objects.at(-1).processId"),true);
 await e("document.querySelector('[data-view=report]').click()");assert.equal(await e("document.querySelectorAll('#history article').length"),2);
 assert.match(await e("document.getElementById('oil').textContent"),/72/);
 const comparison=await e(`(async()=>{const fixture={count:2,period:"2026-08-01..2026-08-31",regions:[{name:"Учебный А"},{name:"Учебный Б"}]};const file=new File([JSON.stringify(fixture)],"test-only.json");await $("periodFile").onchange({target:{files:[file],value:""}});return state.comparison.regions})()`);
 assert.equal(comparison,2);

 await e("document.querySelector('[data-view=mnemo]').click()");assert.equal(await e("document.getElementById('mnemo').hidden"),false);
 });
 console.log("PASS: map scale, edit, create, relation, two browser processes, report, placeholder");
}finally{await rm(profile,{recursive:true,force:true,maxRetries:5,retryDelay:200})}
