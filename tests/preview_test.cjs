const fs=require('fs'),path=require('path'),vm=require('vm');
const html=fs.readFileSync(path.join(__dirname,'..','preview.html'),'utf8');
const script=html.match(/<script>([\s\S]*?)<\/script>/)[1];
const canvas={addEventListener(){},getBoundingClientRect(){return {left:0,top:0,width:640,height:480}}};
const ctx=new Proxy({canvas},{get:(o,k)=>k in o?o[k]:()=>{},set:(o,k,v)=>(o[k]=v,true)});
const storage=new Map();
const context={localStorage:{getItem:k=>storage.get(k)||null,setItem:(k,v)=>storage.set(k,v)},
  document:{getElementById:()=>({getContext:()=>ctx}),querySelectorAll:()=>[]},
  addEventListener:()=>{},Math};
vm.createContext(context);vm.runInContext(script,context);
vm.runInContext(`
  if(presets.length!==7)throw Error('preset count');
  if(duration(62540)!=='01:02.5')throw Error('duration');
  improveRecord(0,12345);improveRecord(0,15000);
  if(best[0]!==12345||!localStorage.getItem(recordKey))throw Error('record persistence');
  improveRecord(0,10000);if(best[0]!==10000)throw Error('record improvement');
  for(let p=0;p<presets.length;p++){
    preset=p;reset();mark(cx,cy);reveal(cx,cy);
    if(game.status!=='ready')throw Error('flagged cell opened');
    mark(cx,cy);reveal(cx,cy);
    if(game.status==='ready')throw Error('not generated');
    const [left,top]=bounds(0,0),[right,bottom,w,h]=bounds(game.w-1,game.h-1);
    if(left!==0||top!==40||right+w!==640||bottom+h!==480)throw Error('geometry');
    for(let y=0;y<game.h;y++)for(let x=0;x<game.w;x++){
      const [a,b,c,d]=bounds(x,y);
      if(x+1<game.w&&bounds(x+1,y)[0]!==a+c)throw Error('horizontal gap');
      if(y+1<game.h&&bounds(x,y+1)[1]!==b+d)throw Error('vertical gap');
    }
    if(game.cells.filter(c=>c.mine).length!==game.mines)throw Error('mine count');
    for(let y=cy-1;y<=cy+1;y++)for(let x=cx-1;x<=cx+1;x++)
      if(valid(x,y)&&game.cells[y*game.w+x].mine)throw Error('unsafe first click');
    for(let i=0;i<game.cells.length;i++)if(!game.cells[i].mine)reveal(i%game.w,Math.floor(i/game.w));
    if(game.status!=='won')throw Error('win');
    reset();reveal(cx,cy);
    const i=game.cells.findIndex(c=>c.mine);reveal(i%game.w,Math.floor(i/game.w));
    if(game.status!=='lost')throw Error('loss');
    back();if(!choosing)throw Error('size selection');
  }
  draw();
`,context);
console.log('Browser preview checks passed.');
