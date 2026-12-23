const fs=require('fs'),path=require('path'),vm=require('vm');
const html=fs.readFileSync(path.join(__dirname,'..','preview.html'),'utf8');
const script=html.match(/<script>([\s\S]*?)<\/script>/)[1];
const canvas={addEventListener(){},getBoundingClientRect(){return {left:0,top:0,width:640,height:480}}};
const ctx=new Proxy({canvas},{get:(o,k)=>k in o?o[k]:()=>{},set:(o,k,v)=>(o[k]=v,true)});
const context={document:{getElementById:()=>({getContext:()=>ctx}),querySelectorAll:()=>[]},
  addEventListener:()=>{},Math};
vm.createContext(context);vm.runInContext(script,context);
vm.runInContext(`
  for(let p=0;p<3;p++){
    preset=p;reset();mark(cx,cy);reveal(cx,cy);
    if(game.status!=='ready')throw Error('flagged cell opened');
    mark(cx,cy);reveal(cx,cy);
    if(game.status==='ready')throw Error('not generated');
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
