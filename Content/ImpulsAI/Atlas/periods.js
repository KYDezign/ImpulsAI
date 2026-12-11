"use strict";
function daysInPeriod(period) {
 const dates = String(period).split("..");
 function valid(date) {
  return /^\d{4}-\d\d-\d\d$/.test(date) && Number.isFinite(Date.parse(date)) &&
   new Date(date).toISOString().slice(0,10) === date;
 }
 if (dates.length !== 2 || !dates.every(valid) || dates[0] > dates[1]) throw Error("Проверьте даты периода");
 return (Date.parse(dates[1])-Date.parse(dates[0]))/86400000+1;
}

async function oilSnapshot(file) {
 if (file.size > 4194304) throw Error("Максимальный размер 4 МБ");
 const data = JSON.parse(await file.text());
 const days = daysInPeriod(data.period);
 if (!Array.isArray(data.regions) || !data.regions.length || data.count !== data.regions.length)
  throw Error("Проверьте количество регионов");
 const names = new Set();
 let tenths = 0, measured = 0;
 for (const row of data.regions) {
  const name = typeof row?.name === "string" && row.name.trim().normalize("NFC").toLowerCase();
  if (!name || names.has(name)) throw Error("Пустое или повторяющееся название региона");
  names.add(name);
  if (row.amount == null) continue;
  if (!Number.isFinite(row.amount) || row.amount < 0 || !Number.isSafeInteger(row.amount*10))
   throw Error("Приход должен быть неотрицательным числом с точностью до 0,1 т");
  tenths += row.amount*10;
  if (!Number.isSafeInteger(tenths)) throw Error("Слишком большой объём");
  measured++;
 }
 if (data.unit && !["t","т"].includes(data.unit)) throw Error("Ожидаются тонны");
 const bytes = new TextEncoder().encode(JSON.stringify([...names].sort()));
 const digest = await crypto.subtle.digest("SHA-256",bytes);
 const coverage = Array.from(new Uint8Array(digest),b=>b.toString(16).padStart(2,"0")).join("");
 return {source:file.name,period:data.period,regions:data.count,days,coverage,measured,
  tonnes:measured===data.count ? tenths/10 : null};
}

function comparisonOf(base,other) {
 if (!other) return {reason:"Выберите второй снимок для сравнения."};
 const result = {regions:other.regions-base.regions};
 if (!base.coverage || !other.coverage) return {...result,reason:"Для сравнения объёмов загрузите полные снимки."};
 if (base.coverage!==other.coverage) return {...result,reason:"Состав регионов различается. Изменение прихода не рассчитано."};
 if (![base.tonnes,other.tonnes].every(Number.isFinite))
  return {...result,reason:"Пропущены значения прихода. Сумма за неполный период скрыта."};
 const daily = other.tonnes/other.days - base.tonnes/base.days;
 return {...result,daily,tonnes:base.days===other.days ? Math.round((other.tonnes-base.tonnes)*10)/10 : null,
  pctDaily:base.tonnes===0 ? null : 100*daily/(base.tonnes/base.days)};
}

function reportData() {
 const oil=state.baseline||seed.oil;
 const comparison=state.comparison;
 const delta=comparisonOf(oil,comparison);
 const daily=s=>Number.isFinite(s?.tonnes)?s.tonnes/s.days:null;
 const metrics=[
  {key:"regions",label:"Регионов",unit:"",digits:0,values:[oil.regions,comparison?.regions,delta.regions]},
  {key:"tonnes",label:"Приход",unit:"т",digits:1,values:[oil.tonnes,comparison?.tonnes,delta.tonnes]},
  {key:"daily",label:"В среднем",unit:"т/сут",digits:2,values:[daily(oil),daily(comparison),delta.daily]}
 ];
 return {...state,oil,delta,metrics};
}

function renderPeriods() {
 const {oil,comparison,delta}=reportData();
 const number=formatValue;
 renderMetrics($("metrics"),["Показатель","Базовый","Сравнение","Изменение"],reportData().metrics);
 const caption=s=>s.period+" · "+s.source;
 $("oil").textContent=caption(oil);
 $("second").textContent=comparison?caption(comparison):"";
 $("compare").textContent=delta.reason || [
  oil.days!==comparison.days?"Разная длина периодов. Сравниваем среднее за сутки.":"",
  delta.pctDaily===null?"При нулевой базе процент не определён.":"Изменение среднего за сутки "+number(delta.pctDaily,2)+" %"
 ].filter(Boolean).join(" ");
}

async function importPeriod(field,file) {
 if (!file || locked) return;
 const snapshot = await oilSnapshot(file);
 const other = field==="comparison" ? state.baseline||seed.oil : state.comparison;
 if (other?.period===snapshot.period) throw Error("Для сравнения выберите разные периоды");
 await persist({...state,[field]:snapshot});
 report();
}

for(const [id,field] of [["baseFile","baseline"],["periodFile","comparison"]]){
 $(id).onchange=async event=>{
  $("importStatus").textContent="";
  try {await importPeriod(field,event.target.files[0])}
  catch(error){$("importStatus").textContent=error.message}
  finally{event.target.value=""}
 };
}
