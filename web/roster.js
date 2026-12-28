// Per-slot numbers and individual profiles, shared team strip and captain.
const squadNames=['ROCHA','COSTA','SILVA','LIMA','ALVES','LUZ','DIAS','SOUZA','REIS','MOTA','BRITO','NUNES','RAMOS','PIRES','NEVES','MELO','BRAGA','DINIZ','GOMES','LEITE','SENA','VAZ'];
const hexColor=n=>'#'+n.toString(16).padStart(6,'0');
function readSlot(id){
 const ptr=api.game_roster(id,0);
 if(!ptr)throw Error('Atleta inválido');
 const v=Array.from(new Uint32Array(api.memory.buffer,ptr,59));
 return {strength:v[57],balance:v[58],values:v.slice(0,9),identity:[v.slice(9,17),v.slice(17,20),v.slice(20,25).map(hexColor)],
  kit:{cut:v.slice(25,33),team:[...v.slice(33,39).map(hexColor),v[39],v[40]],name:squadNames[id],number:v[56]},
  gear:{choices:v.slice(41,48),colors:v.slice(48,54).map(hexColor),breadth:v[54],captain:v[55]}};
}
function writeSlot(id,p){
 const {identity:[a,b,c],kit:k,gear:g}=p;
 const data=[...p.values,...a,...b,...c,...k.cut,...k.team,...g.choices,...g.colors,g.breadth,g.captain,k.number,p.strength,p.balance]
  .map(x=>typeof x==='string'?parseInt(x.slice(1),16):x);
 const ptr=api.game_roster(id,0);
 if(!ptr||data.length!==59||data.some(x=>!Number.isInteger(x)))return false;
 new Uint32Array(api.memory.buffer,ptr,59).set(data);
 if(!api.game_roster(id,1))return false;
 squadNames[id]=k.name.slice(0,14);
 return true;
}
function squadPrints(){
 const bitmap=document.createElement('canvas');bitmap.width=1024;bitmap.height=3072;
 const g=bitmap.getContext('2d');
 for(let i=0;i<22;i++){
  const {kit:k}=readSlot(i);
  g.save();g.translate(i%2*512,Math.floor(i/2)*256);
  g.textAlign='center';g.textBaseline='middle';
  g.fillStyle=i%11?k.team[2]:'#ffffff';g.strokeStyle=k.team[3];g.lineWidth=2;
  function label(text,x,y,size,w){
   g.font='900 '+size+'px Arial';g.strokeText(text,x,y,w);g.fillText(text,x,y,w)
  }
  label(k.name.toUpperCase(),384,52,22,158);
  label(k.number,384,134,126,148);label(k.number,68,59,32,46);
  g.save();g.setTransform(1,0,0,1,0,0);g.fillStyle=readSlot(i).gear.colors[5];
  g.font='900 32px Arial';g.fillText('C',i%2*512+224,203+Math.floor(i/2)*256);g.restore();
  if(k.team[7]!==2){
   g.translate(190,55);g.beginPath();g.moveTo(-17,-15);g.lineTo(17,-15);
   g.lineTo(15,6);g.lineTo(0,19);g.lineTo(-15,6);g.closePath();g.fill();
   g.fillStyle=k.team[1];g.fillRect(-9,-10,18,14);
  }
  g.restore();
 }
 return bitmap;
}
