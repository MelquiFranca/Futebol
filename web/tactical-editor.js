// Team-relative coordinates keep both boards oriented toward the attacking goal.
{
 const pitch=$('tacticPitch'), side=()=>Number($('tacticSide').value);
 const offsets=Array.from({length:22},()=>[0,0]);
 const teamIds=()=>Array.from({length:11},(_,slot)=>11*side()+slot);
 const status=message=>{$('editorStatus').textContent=message};
 const tokens=[];
 let selected=0;
 function render(){
  if(!api||!$('tacticEditor').open)return;
  teamIds().forEach((id,slot)=>{
   const token=tokens[slot], profile=readSlot(id).kit;
   token.style.left=(50+48*api.game_anchor(id,0))+'%';
   token.style.top=(50+46*api.game_anchor(id,1))+'%';
   token.style.background=side()?'#9b2434':'#184d90';
   token.textContent=profile.number;
   token.setAttribute('aria-label',profile.number+' '+profile.name);
   token.setAttribute('aria-pressed',String(selected===slot));
   if(selected===slot)$('playerLabel').textContent=profile.number+' · '+profile.name;
  });
 }
 function setOffset(id,pair){
  offsets[id]=pair;
  api.game_anchor_offset(id,...pair);
 }
 function move(slot,x,z){
  const id=side()*11+slot;
  const next=[x,z].map((v,axis)=>Math.max(-2,Math.min(2,offsets[id][axis]+Math.max(-.98,Math.min(.98,v))-api.game_anchor(id,axis))));
  setOffset(id,next);render();
 }
 for(let slot=0;slot<11;slot++){
  const token=document.createElement('button');
  token.type='button';
  token.style.cssText='position:absolute;transform:translate(-50%,-50%);border-radius:50%;padding:2px;width:30px;height:30px;color:white;touch-action:none';
  pitch.append(token);tokens.push(token);
  token.onpointerdown=e=>{selected=slot;token.setPointerCapture(e.pointerId);render()};
  token.onpointermove=e=>{
   if(!token.hasPointerCapture(e.pointerId))return;
   const box=pitch.getBoundingClientRect();
   move(slot,((e.clientX-box.left)/box.width-.5)/.48,((e.clientY-box.top)/box.height-.5)/.46);
  };
  token.onfocus=()=>{selected=slot;render()};
  token.onkeydown=e=>{
   const delta={ArrowRight:[.025,0],ArrowLeft:[-.025,0],ArrowUp:[0,-.025],ArrowDown:[0,.025]}[e.key];
   if(!delta)return;
   e.preventDefault();e.stopPropagation();
   const id=11*side()+slot;
   move(slot,api.game_anchor(id,0)+delta[0],api.game_anchor(id,1)+delta[1]);
  };
 }
 const storageKey=kind=>'futebol.tatica.v1.'+side()+'.'+kind;
 function entries(kind){
  const rows=JSON.parse(localStorage.getItem(storageKey(kind))||'[]');
  if(!Array.isArray(rows))throw Error();
  return rows;
 }
 function refresh(){
  for(const kind of ['plan','roster']){
   const list=$(kind+'List'),previous=list.value;
   list.replaceChildren(...entries(kind).map(item=>new Option(item.name,item.name)));
   if([...list.options].some(o=>o.value===previous))list.value=previous;
  }
  render();
 }
 function safely(fn){
  try{fn()}catch{status('Não foi possível acessar os dados salvos neste navegador.')}
 }
 function save(kind){
  const name=$('entryName').value.trim();
  if(!name){status('Digite um nome para salvar.');return}
  const data=kind==='plan'?{parameters:[...tactics[side()]],offsets:teamIds().map(id=>offsets[id])}:teamIds().map(readSlot);
  const rows=entries(kind).filter(item=>item.name!==name);
  rows.push({name,data});localStorage.setItem(storageKey(kind),JSON.stringify(rows));
  refresh();$(kind+'List').value=name;status('Salvo neste navegador: '+name);
 }
 function load(kind){
  const entry=entries(kind).find(item=>item.name===$(kind+'List').value);
  if(!entry){status('Selecione um item salvo.');return}
  const ids=teamIds(),data=entry.data;
  if(kind==='plan'){
   if(data.parameters.length!==6||!data.parameters.every(Number.isFinite)||data.offsets.length!==11||
      !data.offsets.every(p=>Array.isArray(p)&&p.length===2&&p.every(v=>Number.isFinite(v)&&Math.abs(v)<=2)))throw Error();
   tactics[side()]=data.parameters;applyTactic(side());
   ids.forEach((id,i)=>setOffset(id,data.offsets[i]));showTactic();
  }else{
   const previous=ids.map(readSlot);
   try{
    if(data.length!==11||!ids.every((id,i)=>writeSlot(id,data[i])))throw Error();
   }catch(err){ids.forEach((id,i)=>writeSlot(id,previous[i]));throw err}
  }
  render();status('Aplicado: '+entry.name);
 }
 $('savePlan').onclick=()=>safely(()=>save('plan'));
 $('loadPlan').onclick=()=>safely(()=>load('plan'));
 $('saveRoster').onclick=()=>safely(()=>save('roster'));
 $('loadRoster').onclick=()=>safely(()=>load('roster'));
 $('tacticEditor').ontoggle=()=>{if($('tacticEditor').open)safely(refresh)};
 $('tacticSide').addEventListener('change',()=>safely(refresh));
 $('tacticShape').addEventListener('input',()=>{teamIds().forEach(id=>setOffset(id,[0,0]));render()});
 tacticKeys.forEach(k=>$('tactic'+k).addEventListener('input',render));
 $('tacticReset').addEventListener('click',()=>{teamIds().forEach(id=>setOffset(id,[0,0]));render()});
}
