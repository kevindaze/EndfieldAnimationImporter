// Display translation only: animation IDs, settings and editable values are untouched.
(() => {
 const select=document.getElementById('languageSelect');
 const normalize=value=>['en','ja'].includes(value)?value:'zh-TW';
 let language='zh-TW';
 try{language=normalize(localStorage.getItem('eai.language'))}catch{}
 select.value=language;
 const originals=new WeakMap(),attributes=new WeakMap();
 const excluded=node=>(node.parentElement?.tagName==='OPTION' && /^(clip:|chr_)/.test(node.parentElement.value)) || node.parentElement?.closest('script,style,textarea,pre,#languageSelect,#animationList,[data-language-skip]');
 function refresh(){
  observer.disconnect();
  document.documentElement.lang=language;
  const walker=document.createTreeWalker(document.body,NodeFilter.SHOW_TEXT);
  while(walker.nextNode()){
   const node=walker.currentNode;if(excluded(node))continue;
   const previous=originals.get(node);
   const source=previous&&node.nodeValue===previous.display?previous.source:node.nodeValue;
   const display=translateEai(source,language);
   originals.set(node,{source,display});if(node.nodeValue!==display)node.nodeValue=display;
  }
  for(const element of document.querySelectorAll('[placeholder],[aria-label],[title]')){
   if(element.closest('[data-language-skip]'))continue;
   const stored=attributes.get(element)||{};
   for(const name of ['placeholder','aria-label','title'])if(element.hasAttribute(name)){
    const value=element.getAttribute(name),previous=stored[name];
    const source=previous&&value===previous.display?previous.source:value;
    const display=translateEai(source,language);stored[name]={source,display};
    if(value!==display)element.setAttribute(name,display);
   }
   attributes.set(element,stored);
  }
  observer.observe(document.body,{subtree:true,childList:true,characterData:true,attributes:true,attributeFilter:['placeholder','aria-label','title']});
 }
 const observer=new MutationObserver(refresh);
 function applyLanguage(value){
  language=normalize(value);
  select.value=language;
  try{localStorage.setItem('eai.language',language)}catch{}
  refresh();
 }
 let edited=false;
 select.addEventListener('change',()=>{
  edited=true;
  applyLanguage(select.value);
  if(typeof send==='function')send('ui_language_set',{language}).catch(()=>{});
 });
 refresh();
 if(typeof send==='function')send('ui_language_get').then(reply=>{
  if(!edited&&['en','ja','zh-TW'].includes(reply?.language))applyLanguage(reply.language);
 }).catch(()=>{});
})();
