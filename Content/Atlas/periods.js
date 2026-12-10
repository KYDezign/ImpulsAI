// Period comparisons use the same measure on both sides: distinct regions in a snapshot.
$("periodFile").onchange=async e=>{
 const file=e.target.files[0];if(!file||locked)return;
 try{
  if(file.size>4*1024*1024)throw Error("Максимальный размер 4 МБ");
  const data=JSON.parse(await file.text());
  if(!Array.isArray(data.regions)||!Number.isInteger(data.count)||data.count!==data.regions.length||
    data.regions.some(r=>typeof r.name!=="string"||!r.name.trim())||
    new Set(data.regions.map(r=>r.name.trim())).size!==data.count)throw Error("Проверьте число регионов и их названия");
  const parts=String(data.period).split("..");
  if(parts.length!==2||parts.some(s=>!/^\d{4}-\d\d-\d\d$/.test(s)||!Number.isFinite(Date.parse(s))||new Date(s).toISOString().slice(0,10)!==s)||parts[0]>parts[1])throw Error("Неверный период");
  if(data.period===seed.oil.period)throw Error("Выберите другой период для сравнения");
  const comparison={source:file.name,period:data.period,regions:data.count};
  const next={...state,comparison};await persist(next);report();
 }catch(error){$("compare").textContent=error.message}
 e.target.value="";
};
