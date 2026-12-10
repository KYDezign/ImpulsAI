(async()=>{
 const phase=new URLSearchParams(location.search).get("check"); if(!phase)return;
 const wait=async predicate=>{for(let i=0;i<200;i++){if(predicate())return;await new Promise(r=>setTimeout(r,50))}throw Error("timeout")};
 try{
  await wait(()=>document.title.includes("Карта готова"));
  if(!nativeStore||locked)throw Error("native storage unavailable "+$("status").textContent);
  if(phase==="write"){
   $("title").value="ImpulsAI QA";$("edit").requestSubmit();
   await wait(()=>state.objects[0].title==="ImpulsAI QA");
  }else{
   if(state.objects[0].title!=="ImpulsAI QA"||!state.changes.length)throw Error("persistence");
   document.querySelector("[data-view=report]").click();$("download").click();
   await wait(()=>$("exportStatus").textContent.endsWith(".json"));
  }
  document.title="IMPULS_QA_PASS";
 }catch(error){document.title="IMPULS_QA_FAIL "+error.message}
})();
