// Coloring and typing help for a text field with code. Shared by the website and the single-file editor.
const keywords=new Set('let const fun give when else pick each as where repeat while until stop skip kind from try rescue always fail check test use serve end in is div by true false null my base GET POST PUT PATCH DELETE HEAD OPTIONS'.split(' '));
const word=/[\p{L}_][\p{L}\p{M}\p{N}_]*/uy,number=/0x[\da-f_]+|0b[01_]+|\d[\d_]*(?:\.\d[\d_]*)?(?:e[+-]?\d+)?/iy,sign=/=>|\.\.\.|\.\.<?|\?\?|\?\.|&&|\|\||[=!<>+\-*\/%]=|[-+*\/%^<>=!?:]/y;
export function paint(node,source){
 const parts=document.createDocumentFragment(),size=source.length;
 const put=(kind,from,to)=>{
   if(to<=from)return to;
   if(kind){const span=document.createElement('span');span.className=kind;span.textContent=source.slice(from,to);parts.append(span)}
   else parts.append(source.slice(from,to));
   return to;
 };
 const at=(pattern,i)=>{pattern.lastIndex=i;return pattern.exec(source)?.[0]};
 // `inside` is the quote mark of the text that holds this code, or an empty string.
 function code(i,inside){
   let depth=0,found;
   while(i<size){
     const c=source[i];
     if(inside&&(c==='}'&&!depth||c==='\n'&&inside==='"'))return i;
     if(source.startsWith('--',i)){const end=source.indexOf('\n',i);i=put('com',i,end<0?size:end)}
     else if(c==='"')i=string(i);
     else if(c==="'"){let end=i+1;while(end<size&&source[end]!=="'"&&source[end]!=='\n')end++;i=put('str',i,source[end]==="'"?end+1:end)}
     else if(found=at(word,i)){
       const end=i+found.length;
       i=put(source[i-1]!=='.'&&keywords.has(found)?'kw':source[end]==='('?'fn':'',i,end);
     }
     else if(found=at(number,i))i=put('num',i,i+found.length);
     else if(found=at(sign,i))i=put('op',i,i+found.length);
     else{depth+=(c==='{')-(c==='}');i=put('',i,i+1)}
   }
   return i;
 }
 function string(start){
   const quote=source.startsWith('"""',start)?'"""':'"';
   let i=start+quote.length;
   while(i<size){
     if(source.startsWith(quote,i))return put('str',start,i+quote.length);
     if(source[i]==='\n'&&quote==='"')break;
     if(source[i]==='\\'){i+=2;continue}
     if(source[i]==='{'){put('str',start,i);put('op',i,i+1);i=code(i+1,quote);if(source[i]!=='}')return i;i=start=put('op',i,i+1);continue}
     i++;
   }
   return put('str',start,Math.min(i,size));
 }
 if(size>40000)parts.append(source);else code(0,'');
 parts.append('\n');node.replaceChildren(parts);
}

// The example requests in a program with a `serve` block.
export function routes(source){
 if(!/^\s*serve\b/m.test(source))return[];
 return[...source.matchAll(/^\s*(GET|POST|PUT|PATCH|DELETE|HEAD|OPTIONS)\s+"(\/[^"\n]*)"/gm)].map(m=>({method:m[1],path:m[2].replace(/:[\p{L}\p{N}_]+/gu,'Sky')}));
}
const opens=new RegExp(@OPENS@);
// `ink` lies under the field and shows the colored code, `lines` shows the line numbers.
export function typing({code,ink,lines,max=Infinity,onedit,onrun}){
 const scroll=()=>{ink.scrollTop=lines.scrollTop=code.scrollTop;ink.scrollLeft=code.scrollLeft};
 function sync(){
   lines.textContent=code.value.split('\n').map((_,i)=>i+1).join('\n')+'\n';
   paint(ink,code.value);scroll();
 }
 function insert(text){
   if(code.value.length-(code.selectionEnd-code.selectionStart)+text.length>max)return;
   if(!document.execCommand('insertText',false,text)){code.setRangeText(text,code.selectionStart,code.selectionEnd,'end');onedit()}
 }
 // `end`, `else`, `rescue` and `always` move back one step as soon as they are typed.
 function moveBack(){
   const pos=code.selectionStart,start=code.value.lastIndexOf('\n',pos-1)+1,line=code.value.slice(start,pos);
   if(pos!==code.selectionEnd||!/^ {4,}(?:end|else|rescue|always)$/.test(line)||!/^(?:\n|$)/.test(code.value.slice(pos)))return;
   const above=code.value.slice(0,start).trimEnd().split('\n').pop(),depth=text=>text.match(/^ */)[0].length;
   if(depth(line)!==depth(above)+(opens.test(above)?4:0))return;
   code.setSelectionRange(start,start+4);
   if(!document.execCommand('delete'))code.setRangeText('',start,start+4);
   code.setSelectionRange(pos-4,pos-4);
 }
 code.addEventListener('scroll',scroll);
 code.addEventListener('input',ev=>{if(ev.inputType==='insertText'&&!ev.isComposing)moveBack();onedit()});
 code.addEventListener('keydown',ev=>{
   if(ev.isComposing)return;
   if((ev.metaKey||ev.ctrlKey)&&ev.key==='Enter'){ev.preventDefault();onrun();return}
   if(ev.key==='Escape'){code.blur();return}
   if(ev.key==='Tab'&&!ev.shiftKey){
     ev.preventDefault();
     const text=code.value.slice(code.selectionStart,code.selectionEnd);
     if(!text.includes('\n')){insert('    ');return}
     const pos=code.selectionStart,indented='    '+text.replace(/\n(?=.)/g,'\n    ');
     insert(indented);code.setSelectionRange(pos,pos+indented.length);
   }
   if(ev.key==='Enter'){
     ev.preventDefault();
     const before=code.value.slice(0,code.selectionStart).split('\n').pop();
     insert('\n'+before.match(/^\s*/)[0]+(opens.test(before)?'    ':''));
   }
 });
 return{sync};
}
