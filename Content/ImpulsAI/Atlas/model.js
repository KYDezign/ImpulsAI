"use strict";
function hierarchy(id,lookup){
 const seen=new Set(), labels=[];
 while(id!=null){
  if(seen.has(id)||!Object.hasOwn(lookup,id))throw Error("Ошибка иерархии: "+id);
  seen.add(id);
  labels.unshift(lookup[id].label);
  id=lookup[id].parent;
 }
 return labels.join(" / ");
}
function upgrade(data){
 if((data.schema_version??1)>seed.schema_version)throw Error("Для каталога требуется новая версия ImpulsAI");
 for(const object of data.objects){
  object.parentId??=seed.objects.find(item=>item.id===object.id&&item.type===object.type&&data.objects.some(p=>p.id===item.parentId))?.parentId||"";
  object.functionId??=seed.types[object.type]?.functionId;
 }
 data.schema_version=seed.schema_version;
 return data;
}
function validateModel(data){
 validateAssembly(data.objects);
 for(const node of Object.keys(seed.functions))hierarchy(node,seed.functions);
 for(const type of Object.keys(seed.types)){
  const sub=seed.classes[type];
  if(seed.classes[sub]!=="Asset"||seed.types[type].parent!==sub)throw Error("Ошибка класса "+type);
 }
 for(const object of data.objects){
  if(!Object.hasOwn(seed.types,object.type)||!Object.hasOwn(seed.functions,object.functionId))
   throw Error("Нет типа или функционального узла для "+object.id);
 }
}
function showType(type,assigned){
 const spec=seed.types[type];
 document.getElementById("taxonomy").textContent=[seed.classNames.Asset,seed.classNames[spec.parent],spec.label].join(" / ");
 const resolved=componentsFor(type);
 document.getElementById("componentList").textContent=Object.entries(resolved).map(([key,value])=>
  ({geometry:"Геометрия",position:"Координаты",identity:"Идентификатор",inventory:"Учёт запасов",mobility:"Движение",assembly:"Состав"})[key]+" · "+
  (value.shape==="cylinder"?"цилиндр, ":value.shape==="box"?"параллелепипед, ":"")+(value.unit||value.datum||value.key||"дочерние объекты")).join(" · ");
 const field=document.getElementById("functional");
 field.replaceChildren(...Object.keys(seed.functions).map(id=>new Option(hierarchy(id,seed.functions),id)));
 field.value=assigned||spec.functionId;
}
document.getElementById("kind").onchange=e=>{showType(e.target.value);showAssembly({...draft,type:e.target.value,parentId:""})};

function componentsFor(type){
 const levels=[];
 for(let key=type;key!=null;key=seed.classes[key]){
  if(levels.includes(key)||!Object.hasOwn(seed.classes,key))throw Error("Ошибка родительского класса");
  levels.unshift(key);
 }
 const result={};
 for(const key of levels){
  for(const [component,properties] of Object.entries(seed.components[key]||{})){
   result[component]={...result[component],...properties};
  }
 }
 return result;
}

function accepts(parent,childType){
 return componentsFor(parent.type).assembly?.accepts.some(type=>isa(childType,type))||false;
}

function validateAssembly(objects){
 const byId=new Map(objects.map(o=>[o.id,o]));
 for(const object of objects){
  const seen=new Set([object.id]);
  let current=object;
  while(current.parentId){
   if(seen.has(current.parentId))throw Error("Цикл в составе объектов");
   const parent=byId.get(current.parentId);
   if(!parent||!accepts(parent,current.type))throw Error("Недопустимый родитель для "+current.title);
   seen.add(parent.id);
   current=parent;
  }
 }
}

function showAssembly(object){
 const parents=state.objects.filter(p=>p.id!==object.id&&accepts(p,object.type));
 $("parentId").replaceChildren(option("","Верхний уровень"),...parents.map(p=>option(p.id,p.title)));
 $("parentId").value=object.parentId||"";
 const children=state.objects.filter(o=>o.parentId===object.id);
 $("children").replaceChildren(...children.map(child=>{
  const button=document.createElement("button");
  button.type="button";
  button.textContent=child.title;
  button.onclick=()=>choose(child);
  return button;
 }));
}
