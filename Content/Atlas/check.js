(async()=>{
 const phase=new URLSearchParams(location.search).get("check"); if(!phase)return;
 const wait=async predicate=>{for(let i=0;i<200;i++){if(predicate())return;await new Promise(r=>setTimeout(r,50))}throw Error("timeout")};
 try{
  await wait(()=>document.title.includes("Карта готова"));
  if(!nativeStore||locked)throw Error("native storage unavailable "+$("status").textContent);
  if(phase==="write"){
   const before=state.changes.length;
   $("add").click();$("title").value="Транспорт QA";$("kind").value="Vehicle";
   $("lat").value=geo.lat(29);$("lon").value=geo.lon(73);
   $("relation").value="sample-tank-b";$("relType").value="serves";$("process").value="Проверка UE";
   $("edit").requestSubmit();
   await wait(()=>state.changes.length===before+1&&state.objects.at(-1).title==="Транспорт QA");
  }else{
   const saved=state.objects.at(-1);
   if(saved.title!=="Транспорт QA"||saved.relation!=="sample-tank-b"||
      !state.processes.some(p=>p.id===saved.processId)||Math.round(geo.x(saved.lon))!==73)throw Error("persistence");
   document.querySelector("[data-view=report]").click();$("download").click();
   await wait(()=>$("exportStatus").textContent.endsWith(".json"));
  }
  if(phase==="read"){const error=await nativeStore.focus(state.objects.at(-1).id);if(error)throw Error(error)}
  document.title="IMPULS_QA_PASS";
 }catch(error){document.title="IMPULS_QA_FAIL "+error.message}
})();
