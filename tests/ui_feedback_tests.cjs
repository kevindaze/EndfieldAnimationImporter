const fs=require('fs'),vm=require('vm'),assert=require('assert');
const elements=new Map();function el(id=''){return {id,value:'',textContent:'',dataset:{},disabled:false,checked:false,hidden:false,children:[],attributes:{},setAttribute(k,v){this.attributes[k]=v},append(...x){this.children.push(...x)},replaceChildren(){this.children=[];this.value=''},querySelectorAll(){return [el(),el()]},click(){this.clicked=true}}}
function walk(node,predicate,out=[]){if(predicate(node))out.push(node);for(const c of node.children||[])walk(c,predicate,out);return out}
const document={getElementById(id){if(!elements.has(id))elements.set(id,el(id));return elements.get(id)},createElement:el,querySelectorAll(selector){const all=[...elements.values()].flatMap(e=>walk(e,n=>selector==='[data-prepared-slot]'?n.dataset?.preparedSlot!==undefined:false));return [...new Set(all)]}};
let pairedTest={items:[],matching:'',can_create:true,can_add:false};let listener,sent=[],fail=false,saved={},bank,draft,prepared,clips=[{id:'one',name:'動畫一',duration:10},{id:'two',name:'動畫二',duration:3}];
let importEngine='blender';
const bridge={onmessage(f){listener=f},async readConfig(){return saved},async saveConfig(v){saved=v;return {}},async send(body){sent.push(body);let result=0,response={status:'connected'};switch(body.command){case 'blender_get':response={animation_import_engine:importEngine};break;case 'animation_import_engine':importEngine=body.engine;response={animation_import_engine:importEngine,saved:true};break;case 'paired_rename':pairedTest.items.find(p=>p.id===body.id).name=body.name;response={paired:pairedTest};break;case 'paired_delete':pairedTest={...pairedTest,items:pairedTest.items.filter(p=>p.id!==body.id),matching:''};bank.slots=bank.slots.map(p=>p.pair_id===body.id?{...p,enabled:false,pair_id:''}:p);response={paired:pairedTest,preset_bank:bank};break;case 'paired_get':response={paired:pairedTest,operator_roster:[{id:'chr_0004_pelica',name:'佩利卡',male:false,enabled:true},{id:'chr_0006_wolfgd',name:'狼衛',male:true,enabled:true}]};break;case 'paired_create':prepared={format:'endfield-interaction-calibration',version:1,setting:draft};pairedTest={items:[{id:'pair_1',name:'Pair',targets:[draft.target]}],matching:'pair_1',can_create:false,can_add:false};response={paired:pairedTest};break;case 'paired_assign':bank.slots[body.index]={...prepared.setting,enabled:true,pair_id:body.id};response={preset_bank:bank,paired:pairedTest};break;case 'external_mouth_set':response={mouth_contact:{enabled:body.enabled,status:'嘴部測試'}};break;case 'expression_get':response={expression:{enabled:false,gaze_mode:0,pupil_shrink:false,tremor_mode:1,gaze_hold:false,brows_mode:1,mouth_mode:0,tongue_mode:1,blush_mode:0,blush_index:0,auto_link:false,climax_preset:0,preset_stage:3,active_stage:0,blush_materials:2,pleasure:0,climax:0,status:'表情設定未啟用'}};break;case 'expression_set':{const cp=body.climax_preset??0;const ps=body.preset_stage??3;const al=!!body.auto_link;const effIdx=cp===1?1:cp===2?0:cp===3?3:(body.blush_index??0);const expr={enabled:true,gaze_mode:body.gaze_mode??0,pupil_shrink:!!body.pupil_shrink,tremor_mode:body.tremor_mode??1,gaze_hold:!!body.gaze_hold,brows_mode:body.brows_mode??1,mouth_mode:body.mouth_mode??0,tongue_mode:body.tongue_mode??1,blush_mode:body.blush_mode??0,blush_index:effIdx,auto_link:al,climax_preset:cp,preset_stage:ps,active_stage:cp?(al?2:ps):0,blush_materials:2,pleasure:al?0.62:0,climax:0,status:'表情已套用：佩利卡'};response={expression:expr,ahegao:expr};break;}case 'expression_reset':{const expr={enabled:false,gaze_mode:0,pupil_shrink:false,tremor_mode:1,gaze_hold:false,brows_mode:1,mouth_mode:0,tongue_mode:1,blush_mode:0,blush_index:0,auto_link:false,climax_preset:0,preset_stage:3,active_stage:0,blush_materials:2,pleasure:0,climax:0,status:'表情設定未啟用'};response={expression:expr,ahegao:expr};break;}case 'external_attachment_set':response={mouth_contact:{target:body.enabled?body.target:'off',status:'吸附測試'}};break;case 'attachment_reset':response={mouth_contact:{target:'off',pelvic_audio_volume:100,attachment_offsets_cm:{mouth:[0,0,0],pelvis:[0,0,0],left_hand:[0,0,0],right_hand:[0,0,0]}}};break;case 'external_attachment_tuning':case 'external_pelvic_tuning':response={saved:true,mouth_contact:{}};break;case 'external_live':case 'external_mod_reset':case 'external_mesh_set':case 'external_mesh_reset':case 'external_get':case 'external_scan':case 'external_set':case 'external_apply':case 'external_remove':response={folder:'G:/Mods',reload_key:'no_modifiers VK_F10',detail:body.command==='external_apply'?'已寫入，回遊戲按 F10':'參數待寫入',mods:[{name:'模組',file:'G:/Mods/mod.ini',controls:[{index:0,key:'G:/Mods/mod.ini|$shape',name:'形態',binding:'$shape',min:0,max:1,value:.5,integer:false}],meshes:[{index:0,key:'G:/Mods/mod.ini|horn',name:'角',condition:'$show == 1',resource:'ResourceHorn',supported:true,values:[0,0,0,0,0,0,1,1,1,0,0,0]}]}]};break;case 'external_models_get':response={parts:[{id:'wing',name:'翅膀',actor:1,backend:'efmi_shapekey',status:'控制橋接尚未接通',available:false,parameters:[{name:'翅膀形態',min:0,max:1}]}]};break;case 'bones_get':response={bones:[{key:'0|@root',name:'@root',group:'人物根節點',actor:0,depth:0,values:[0,0,0,0,0,0,1,1,1]},{key:'1|Bip001_Head[0]',name:'Bip001_Head',group:'頭／頸／臉',actor:1,depth:1,values:[0,0,0,0,0,0,1,1,1]}],generation:7,total:2,offset:0,scale_available:true};break;case 'free_camera_get':response={free_camera:{enabled:false,hotkey:120,status:'自由相機已關閉'}};break;case 'free_camera_set':response={free_camera:{enabled:body.enabled,hotkey:120,status:body.enabled?'自由相機已啟用；遊戲操作已攔截':'自由相機已關閉'}};break;case 'free_camera_hotkey':response={free_camera:{enabled:false,hotkey:body.key,status:'自由相機已關閉'}};break;case 'calibration_loop':response=body.actor==='controlled'?{controlled_loop_enabled:body.enabled}:{loop_enabled:body.enabled};break;case 'support_set':draft={...draft,[body.actor==='controlled'?'controlled_support':'support_mode']:body.mode};response={workflow:draft};prepared=null;break;case 'draft_set':draft=body.setting;prepared=null;response={paired:{...pairedTest,can_create:true,can_add:false}};break;case 'prepare_export':prepared={format:'endfield-interaction-calibration',version:1,setting:draft};response={calibration:prepared};break;case 'calibration_export':response={calibration:prepared};break;case 'calibration_save':response={calibration:prepared,path:'C:/test/Exports/setting.json'};break;case 'animations_get':response={animations:clips};break;case 'animation_delete':clips=clips.filter(c=>c.id!==body.id);break;case 'animations_reorder':clips=body.order.map(id=>clips.find(c=>c.id===id));break;case 'presets_set':bank=body.preset_bank;break;case 'prepared_to_slot':if(!prepared)result=2;else{bank.slots[body.index]={...prepared.setting,enabled:true};response={preset_bank:bank}}break;case 'calibration_to_slot':if(body.calibration.format!=='endfield-interaction-calibration'||body.calibration.version!==1)result=2;else{bank.slots[body.index]={...body.calibration.setting,enabled:true};response={preset_bank:bank}}break;}queueMicrotask(()=>listener({kind:'reply',result:fail?2:result,body:fail?{status:'connect_first'}:response}));return {accepted:true}}};
document.getElementById('exportCalibration').disabled=true;const html=fs.readFileSync('ui/index.html','utf8');assert(!html.includes('id="calibration"'));assert(html.includes('主控預設姿勢：'));assert(html.indexOf('chooseBlenderFolder')<html.indexOf('fbxManagerAction'));assert(!html.includes('createObjectURL')); assert(!html.includes('link.download'));const context={document,window:{betterEndfield:bridge,confirm:()=>true,prompt:()=> '自訂配對名'},setTimeout,clearTimeout,console,TextEncoder,Blob,URL:{createObjectURL(){return 'blob:test'},revokeObjectURL(){}}};vm.runInNewContext(html.split('<script>')[1].split('</script>')[0],context);
assert(html.indexOf('id="actorBar"')<html.indexOf('role="tablist"'));
assert(html.indexOf('id="skeleton"')<html.indexOf('<details id="attachmentSettings">'));
for(const [seek,info,trim] of [['timelineSeek','timelineInfo','animationTrim'],['mainTimelineSeek','mainTimelineInfo','mainAnimationTrim']]){
 assert(html.includes('id="'+info+'" for="'+seek+'"'));
 assert(html.includes('<details id="'+trim+'"><summary>動畫裁剪</summary>'));
}
(async()=>{await new Promise(r=>setTimeout(r,0));const click=id=>{const b=document.getElementById(id);return b.onclick({currentTarget:b})};const b=document.getElementById('connect');const pending=click('connect');assert(b.disabled);await pending;assert.equal(b.dataset.state,'success');fail=true;await click('connect');assert.equal(b.dataset.state,'error');fail=false;
assert(!html.includes('chooseMmdModel'));assert(!html.includes('mmdModelPath'));
await click('importAnimationJson');assert(document.getElementById('animationJsonFile').clicked);const jsonInput=document.getElementById('animationJsonFile');jsonInput.files=[{text:async()=>JSON.stringify({format:'endfield-interaction-animation',id:'test'})}];await jsonInput.onchange({target:jsonInput});assert(sent.some(x=>x.command==='animation_import'&&x.animation.id==='test'));assert.equal(sent.at(-1).command,'animations_get');assert.equal(document.getElementById('importAnimationJson').dataset.state,'success');const beforeInvalid=sent.length;jsonInput.files=[{text:async()=>JSON.stringify({format:'endfield-interaction-calibration'})}];await jsonInput.onchange({target:jsonInput});assert.equal(sent.length,beforeInvalid);assert.equal(document.getElementById('importAnimationJson').dataset.state,'error');
listener({kind:'event',body:{type:'controlled_changed',controlled:'chr_0002_endminm'}});assert.equal(vm.runInNewContext('setting().controlled',context),'chr_0002_endminm');assert.equal(document.getElementById('controlledStatus').textContent,'主控：男性管理員');listener({kind:'event',body:{type:'controlled_changed',controlled:'chr_0003_endminf'}});listener({kind:'event',body:{pose_status:'preset_controlled_character_mismatch',detail:'請將主控切換為「男性管理員」'}});assert.equal(document.getElementById('playbackStatus').textContent,'請將主控切換為「男性管理員」');document.getElementById('fbxManagerAction').value='waist_hold';await click('importFbx');assert.equal(sent.at(-1).manager_action,'waist_hold');assert.equal(sent.at(-1).command,'fbx_picker');listener({kind:'event',body:{type:'fbx_status',status:'fbx_failed',detail:'No mesh bindposes'}});assert.equal(document.getElementById('fbxStatus').textContent,'No mesh bindposes');await click('tabAnimations');assert.equal(document.getElementById('pageSettings').hidden,true);assert.equal(document.getElementById('pageAnimations').hidden,false);await click('tabSettings');assert.equal(document.getElementById('pageSettings').hidden,false);
listener({kind:'reply',body:{blender_folder:'',blender_path:'C:/Blender/5.2'}});assert.equal(document.getElementById('blenderPath').textContent,'當前路徑：C:/Blender/5.2');assert(!html.includes('id="hotkeysEnabled"'));assert(!document.getElementById('partnerAnimationReuse').checked);assert.equal(document.getElementById('presetSlots').children.length,9);assert(document.getElementById('exportCalibration').disabled);assert.equal(document.getElementById('presetSlots').children[0].children[3].attributes['aria-label'],'已配對動畫');assert(!html.includes('id="importAnimation"'));assert(!html.includes('握手接觸校準'));
listener({kind:'event',body:{type:'targets',controlled:'chr_0003_endminf_postmodel(Clone)',targets:[{slot:1,name:'chr_0004_pelica_postmodel(Clone)'}]}});document.getElementById('target').value='chr_0004_pelica';await click('chooseTarget');assert.equal(sent.findLast(m=>m.command==='interaction_target_set').target,'chr_0004_pelica');document.getElementById('previewAnimation').value='clip:one';await document.getElementById('previewAnimation').onchange({target:document.getElementById('previewAnimation')});assert(!document.getElementById('timelinePanel').hidden);assert.equal(document.getElementById('timelineInfo').textContent,'0.0 / 10.0');assert(document.getElementById('fragmentActions').hidden);document.getElementById('supportMode').value='left_foot';await document.getElementById('supportMode').onchange({currentTarget:document.getElementById('supportMode'),target:document.getElementById('supportMode')});assert.equal(sent.at(-1).command,'support_set');assert.equal(sent.at(-1).mode,'left_foot');await click('savePresets');assert(saved.preset_bank.enabled);await click('prepare');assert(document.getElementById('prepare').disabled);assert(document.getElementById('exportCalibration').disabled);assert.equal(sent.at(-1).command,'paired_create');assert.equal(prepared.setting.support_mode,'left_foot');assert.equal(prepared.setting.animation,'clip:one');let card=document.getElementById('presetSlots').children[0];const pairedChoice=card.children[3];pairedChoice.value='pair_1';await pairedChoice.onchange({target:pairedChoice});assert.equal(bank.slots[0].pair_id,'pair_1');await click('renamePaired');assert.equal(sent.at(-1).command,'paired_rename');assert.equal(document.getElementById('pairedSelect').children[0].textContent,'自訂配對名');assert.equal(bank.slots[0].pair_id,'pair_1');assert(bank.slots[0].enabled&&bank.slots[0].animation==='clip:one');await click('reset');assert(document.getElementById('exportCalibration').disabled);
listener({kind:'event',body:{paired:{items:pairedTest.items,matching:'pair_1',can_create:false,can_add:true}}});assert(document.getElementById('prepare').disabled&&!document.getElementById('exportCalibration').disabled);
listener({kind:'event',body:{paired:{items:pairedTest.items,matching:'pair_1',can_create:false,can_add:true,is_supported:true}}});assert.equal(document.getElementById('exportCalibration').textContent,'更新當前角色參數');assert(!document.getElementById('exportCalibration').disabled);
assert.equal(document.getElementById('whitelistWomen').children.length,1);assert.equal(document.getElementById('whitelistMen').children.length,1);const whitelistBox=document.getElementById('whitelistMen').children[0].children[0];whitelistBox.checked=false;await whitelistBox.onchange();await new Promise(r=>setTimeout(r,0));assert.equal(sent.findLast(m=>m.command==='whitelist_set').disabled[0],'chr_0006_wolfgd');assert.equal(sent.findLast(m=>m.command==='whitelist_set').save,false);await click('saveWhitelist');assert.equal(sent.at(-1).save,true);
assert.equal(document.getElementById('animationList').children.length,2);const [first,second]=document.getElementById('animationList').children;let dragged;first.ondragstart({dataTransfer:{setData(k,v){dragged=v}}});second.ondrop({preventDefault(){},dataTransfer:{getData(){return dragged}}});await new Promise(r=>setTimeout(r,0));assert.equal(sent.findLast(m=>m.command==='animations_reorder').order[0],'two');assert.equal(document.getElementById('animationList').children[0].children[0].textContent,'動畫二 · 3 秒');const remove=document.getElementById('animationList').children[0].children[1];await remove.onclick({currentTarget:remove});assert.equal(clips.length,1);assert.equal(clips[0].id,'one');assert.equal(document.getElementById('animationList').children.length,1);
listener({kind:'event',body:{type:'calibration_target_selected',target:'chr_0004_pelica',target_name:'佩利卡'}});assert.equal(vm.runInNewContext('setting().target',context),'chr_0004_pelica');assert.equal(document.getElementById('targetStatus').textContent,'目前互動角色：佩利卡');assert.equal(document.getElementById('target').value,'chr_0004_pelica');await click('play');assert.equal(sent.at(-1).command,'preview_play');assert.equal(document.getElementById('playbackStatus').textContent,'已送出播放，等待 Gameplay 更新');document.getElementById('loopAnimation').checked=true;await document.getElementById('loopAnimation').onchange({target:document.getElementById('loopAnimation')});assert.equal(sent.at(-1).command,'calibration_loop');assert(sent.at(-1).enabled);listener({kind:'reply',body:{loop_enabled:false}});assert(!document.getElementById('loopAnimation').checked);await click('timelineToggle');assert.equal(sent.at(-1).command,'timeline_action');assert.equal(sent.at(-1).action,'toggle');listener({kind:'event',body:{timeline:{id:'one',name:'動畫一',duration:10,time:1,start:0,end:10,loop:false,paused:true,active:true}}});assert(!document.getElementById('fragmentActions').hidden);assert.equal(document.getElementById('timelineInfo').textContent,'1.0 / 10.0');listener({kind:'event',body:{pose_status:'handshake_preview_on'}});assert.equal(document.getElementById('playbackStatus').textContent,'握手正在播放');await click('restore');assert.equal(sent.at(-1).command,'preview_stop');listener({kind:'event',body:{type:'bones_ready',count:2,generation:7}});await new Promise(r=>setTimeout(r,0));assert.equal(document.getElementById('fullBones').children.length,2);assert.equal(document.getElementById('externalModels').children.length,1);assert(walk(document.getElementById('externalModels'),n=>n.textContent?.includes('控制橋接尚未接通')).length);assert.equal(walk(document.getElementById('externalModels'),n=>n.type==='range').length,0);const [partnerBones,controlledBones]=document.getElementById('fullBones').children;assert.equal(partnerBones.children[0].textContent,'互動角色 · 全部骨架');assert.equal(controlledBones.children[0].textContent,'主控 · 全部骨架');const rootBone=controlledBones.children[2].children[1];assert.equal(rootBone.children.length,2);rootBone.open=true;rootBone.ontoggle();assert.equal(rootBone.children.length,11);const [minus,rootX,plus]=rootBone.children[2].children[1].children;rootX.value='12';plus.onclick();assert.equal(Number(rootX.value),12.1);minus.onclick();assert.equal(Number(rootX.value),12);await click('prepare');assert.equal(sent.findLast(m=>m.command==='bone_set').value,12);assert.equal(sent.findLast(m=>m.command==='draft_set').setting.bone_offsets['0|@root'][0],12);assert.equal(prepared.setting.bone_offsets['0|@root'][0],12);await click('reset');await click('prepare');assert.deepEqual(sent.findLast(m=>m.command==='draft_set').setting.bone_offsets,{});await click('tabCamera');assert(!document.getElementById('pageCamera').hidden&&document.getElementById('pageExternal').hidden);assert(html.indexOf('id="tabExternal"')<html.indexOf('id="tabCamera"'));assert(!html.includes('id="freeCameraEnabled"'));assert(!html.includes("send('free_camera_set'"));const cameraKey=document.getElementById('freeCameraHotkey');cameraKey.value='121';await cameraKey.onchange({target:cameraKey});assert.equal(sent.at(-1).key,121);await click('freeCameraReset');assert.equal(sent.at(-1).command,'free_camera_reset');listener({kind:'event',body:{free_camera:{enabled:false,hotkey:121,status:'自由相機已關閉'}}});assert.equal(document.getElementById('freeCameraStatus').textContent,'自由相機已關閉');await click('tabExternal');await new Promise(r=>setTimeout(r,0));assert(!document.getElementById('pageExternal').hidden&&document.getElementById('pageSettings').hidden);assert.equal(document.getElementById('externalList').children.length,1);const extRange=walk(document.getElementById('externalList'),n=>n.type==='range')[0];assert(extRange);extRange.value='.55';await extRange.oninput();assert.equal(sent.at(-1).command,'external_set');assert.equal(sent.at(-1).value,.55);await new Promise(r=>setTimeout(r,0));extRange.value='.6';const nativeDrag=extRange.oninput();extRange.value='.65';extRange.oninput();extRange.value='.75';extRange.oninput();await nativeDrag;await click('externalApply');assert.equal(sent.findLast(m=>m.command==='external_set').value,.75);assert(!sent.some(m=>m.command==='external_set'&&m.value===.65));assert.equal(sent.at(-1).command,'external_apply');assert(document.getElementById('externalStatus').textContent.includes('F10'));const meshDetail=walk(document.getElementById('externalList'),n=>typeof n.ontoggle==='function')[0];meshDetail.open=true;meshDetail.ontoggle();const meshRanges=walk(meshDetail,n=>n.type==='range');assert.equal(meshRanges.length,12);meshRanges[6].value='1.2';meshRanges[6].onchange();await click('externalApply');const meshCommand=sent.findLast(m=>m.command==='external_mesh_set');assert.equal(meshCommand.field,6);assert.equal(meshCommand.value,1.2);assert(meshCommand.linked);const meshReset=meshDetail.children[2];await meshReset.onclick({currentTarget:meshReset});assert.equal(sent.at(-1).command,'external_mesh_reset');const modReset=walk(document.getElementById('externalList'),n=>n.textContent==='全部還原預設值')[0];await modReset.onclick({currentTarget:modReset});assert.equal(sent.at(-1).command,'external_mod_reset');assert.equal(sent.at(-1).file,'G:/Mods/mod.ini');await click('tabSettings');assert(document.getElementById('pageExternal').hidden&&!document.getElementById('pageSettings').hidden);
assert(html.includes('<details id="partnerCalibration" open>')&&html.includes('<details id="mainCalibration" open>'));assert(html.indexOf('id="prepare"')>html.indexOf('id="mainSaveFragmentAs"'));
const ids=[...html.matchAll(/\bid="([^"]+)"/g)].map(m=>m[1]);assert.equal(new Set(ids).size,ids.length);
clips.push({id:'main',name:'主控動畫',duration:8,actor:'controlled'});listener({kind:'reply',body:{animations:clips}});
assert(document.getElementById('mainPreviewAnimation').children.some(o=>o.value==='clip:main'));assert(!document.getElementById('previewAnimation').children.some(o=>o.value==='clip:main'));
await click('importControlledFbx');assert.equal(sent.at(-1).actor,'controlled');assert.equal(sent.at(-1).command,'fbx_picker');
const mainSelect=document.getElementById('mainPreviewAnimation');mainSelect.value='clip:main';await mainSelect.onchange({target:mainSelect});assert.equal(sent.at(-1).setting.controlled_animation,'clip:main');assert.equal(sent.at(-1).setting.controlled_pose,'imported');assert.equal(document.getElementById('fbxManagerAction').value,'imported');assert(!document.getElementById('mainTimelinePanel').hidden);assert(document.getElementById('mainFragmentActions').hidden);
await click('mainPlay');assert.equal(sent.at(-1).actor,'controlled');assert.equal(sent.at(-1).command,'preview_play');
const partnerInfo=document.getElementById('timelineInfo').textContent;listener({kind:'event',body:{controlled_timeline:{id:'main',name:'主控動畫',duration:8,time:2,start:1,end:3,loop:true,paused:true,active:true}}});assert.equal(document.getElementById('timelineInfo').textContent,partnerInfo);assert.equal(document.getElementById('mainTimelineInfo').textContent,'2.0 / 8.0');assert(!document.getElementById('mainFragmentActions').hidden);
await click('mainFrameNext');assert.equal(sent.at(-1).actor,'controlled');assert.equal(sent.at(-1).index,1);await click('mainMarkIn');assert.equal(sent.at(-1).actor,'controlled');assert.equal(sent.at(-1).action,'in');await click('mainSaveFragmentAs');assert.equal(sent.at(-1).actor,'controlled');assert.equal(sent.at(-1).command,'animation_save_picker');
document.getElementById('mainSupportMode').value='left_knee';await document.getElementById('mainSupportMode').onchange({target:document.getElementById('mainSupportMode')});assert.equal(sent.at(-1).actor,'controlled');assert.equal(vm.runInNewContext('setting().controlled_support',context),'left_knee');await click('prepare');assert.equal(prepared.setting.controlled_animation,'clip:main');assert.equal(prepared.setting.controlled_pose,'imported');assert.equal(prepared.setting.controlled_support,'left_knee');
await click('mainRestore');assert.equal(sent.at(-1).actor,'controlled');assert.equal(sent.at(-1).command,'preview_stop');
document.getElementById('fbxManagerAction').value='none';await document.getElementById('fbxManagerAction').onchange({target:document.getElementById('fbxManagerAction')});assert.equal(sent.at(-1).setting.controlled_pose,'none');assert.equal(sent.at(-1).setting.controlled_animation,'clip:main');
listener({kind:'event',body:{animations:[{id:'main',name:'主控',duration:1,actor:'controlled'},{id:'partner',name:'互動',duration:2,actor:'partner'}]}});assert.equal(document.getElementById('mainAnimationList').children.length,1);assert.equal(document.getElementById('animationList').children.length,1);
listener({kind:'reply',body:{partner_animation_reuse:false}});assert(!document.getElementById('partnerAnimationReuse').checked&&document.getElementById('reuseWarning').hidden);
const reuseToggle=document.getElementById('partnerAnimationReuse');reuseToggle.checked=true;await reuseToggle.onchange({currentTarget:reuseToggle,target:reuseToggle});assert.equal(sent.at(-1).command,'partner_animation_reuse');assert(sent.at(-1).enabled);assert(!document.getElementById('reuseWarning').hidden);
listener({kind:'reply',body:{partner_animation_reuse:false}});assert(document.getElementById('reuseWarning').hidden);
listener({kind:'reply',body:{animations:[{id:'warning',name:'warning',duration:2,actor:'partner',target_character:'chr_0005_chen'}]}});
document.getElementById('previewAnimation').value='clip:warning';await document.getElementById('previewAnimation').onchange({target:document.getElementById('previewAnimation')});assert(!document.getElementById('partnerBindingWarning').hidden);
listener({kind:'event',body:{type:'calibration_target_selected',target:'chr_0005_chen',target_name:'Chen'}});assert(document.getElementById('partnerBindingWarning').hidden);
const pairedRow=document.getElementById('presetSlots').children[0].children[3];assert.equal(pairedRow.attributes['aria-label'],'已配對動畫');assert(!html.includes('>另存參數設定<'));
assert(!html.includes('nativeEfmi')&&!html.includes('id="externalFolder"')&&!html.includes('id="externalBrowse"')&&!html.includes('id="externalRefresh"'));
await click('externalScan');
assert.equal(sent.at(-1).command,'external_scan');
assert(!Object.hasOwn(sent.at(-1),'path'));
assert.equal(document.getElementById('externalList').children.length,1);
const engineSelect=document.getElementById('animationImportEngine');
assert.equal(engineSelect.value,'blender');
engineSelect.tagName='SELECT';
for(const engine of ['eai','blender']){
 engineSelect.value=engine;
 await engineSelect.onchange({currentTarget:engineSelect});
 assert.deepEqual(sent.at(-1),{command:'animation_import_engine',engine});
 assert.equal(document.getElementById('blenderImportSettings').hidden,engine==='eai');
}
const mouthToggle=document.getElementById('mouthContactEnabled');
assert.equal(mouthToggle.checked,false);
mouthToggle.checked=true;
await mouthToggle.onchange({currentTarget:mouthToggle});
assert.equal(sent.at(-1).command,'external_mouth_set');
assert.equal(sent.at(-1).enabled,true);
assert.equal(document.getElementById('mouthContactStatus').textContent,'嘴部測試');
mouthToggle.checked=false;
await mouthToggle.onchange({currentTarget:mouthToggle});
assert.equal(sent.at(-1).enabled,false);
const targets={pelvisAttachmentEnabled:'pelvis',leftHandAttachmentEnabled:'left_hand',rightHandAttachmentEnabled:'right_hand'};
for(const [id,target] of Object.entries(targets)){
 const control=document.getElementById(id);
 control.checked=true;
 await control.onchange();
 assert.equal(sent.at(-1).command,'external_attachment_set');
 assert.equal(sent.at(-1).target,target);
 assert.equal(sent.at(-1).enabled,true);
 assert.equal(mouthToggle.checked,false);
 for(const candidate of Object.keys(targets)){
   assert.equal(document.getElementById(candidate).checked,candidate===id);
 }
}
const rightHand=document.getElementById('rightHandAttachmentEnabled');
rightHand.checked=false;
await rightHand.onchange();
assert.equal(sent.at(-1).enabled,false);
assert.equal(document.getElementById('mouthContactStatus').textContent,'吸附測試');
const offsets={};
for(const target of ['mouth',...Object.values(targets)]){
 offsets[target]=[];
 for(const [axis,field] of [...'xyz'].entries()){
  const id='attachment-'+target+'-'+field;
  const limit=field==='x'?5:10;
  assert(html.includes('id="'+id+'" min="-'+limit+'" max="'+limit+'"'));
  const slider=document.getElementById(id);
  slider.value='-1.2';
  await slider.oninput();
  assert.deepEqual(sent.at(-1),{command:'external_attachment_tuning',target,field,value:-1.2});
  await slider.onchange();
  assert(!Object.hasOwn(sent.at(-1),'save'));
  assert.equal(document.getElementById(id+'Value').textContent,'-1.2');
  offsets[target].push(1.5+axis);
 }
}
await click('tabSound');
const volume=document.getElementById('soundImpact');
volume.value='42';
volume.oninput();
await volume.onchange();
assert.deepEqual(sent.at(-1),{command:'sound_set',impact:42});
assert.equal(document.getElementById('soundImpactValue').textContent,'42');
await click('attachmentReset');
assert.equal(sent.at(-1).command,'attachment_reset');
assert.equal(document.getElementById('soundImpactValue').textContent,'42');
assert.equal(document.getElementById('attachment-mouth-xValue').textContent,'0.0');
assert(!html.includes('配件／網格'));
assert(html.includes('服裝設定 · 即時預覽'));
listener({kind:'event',body:{mouth_contact:{target:'off',attachment_offsets_cm:offsets,pelvic_audio_volume:0}}});
for(const [target,values] of Object.entries(offsets)){
 for(const [axis,field] of [...'xyz'].entries()){
  assert.equal(document.getElementById('attachment-'+target+'-'+field+'Value').textContent,values[axis].toFixed(1));
 }
}
assert.equal(document.getElementById('soundImpactValue').textContent,'42');

assert(html.includes('.paired-actions{display:grid;grid-template-columns:minmax(0,2fr) minmax(0,1fr) minmax(0,1fr)'));
assert(html.includes('<div class="paired-actions"><select id="pairedSelect" aria-label="已配對動畫"></select><button id="renamePaired">重新命名</button><button id="deletePaired">刪除</button></div>'));
document.getElementById('pairedSelect').value='pair_1';
const beforeDelete=sent.length;
context.window.confirm=()=>false;
await click('deletePaired');
assert.equal(sent.length,beforeDelete);
context.window.confirm=()=>true;
await click('deletePaired');
assert.deepEqual(sent.at(-1),{command:'paired_delete',id:'pair_1'});
assert(document.getElementById('deletePaired').disabled);
assert(!html.includes('id="ahegaoEnabled"'));
assert(html.indexOf('id="tabExternal"')<html.indexOf('id="tabExpression"')&&html.indexOf('id="tabExpression"')<html.indexOf('id="tabCamera"'));
assert(html.indexOf('id="pageExpression"')<html.indexOf('id="pageExternal"'));
assert(!html.slice(html.indexOf('id="pageExternal"')).includes('表情測試'));
await click('tabExpression');
await new Promise(r=>setTimeout(r,0));
assert(!document.getElementById('pageExpression').hidden&&document.getElementById('pageExternal').hidden);
assert.equal(document.getElementById('expressionBlushMaterials').textContent,'偵測到原生情緒材質數：2');
const gazeSelect=document.getElementById('expressionGaze');gazeSelect.tagName='SELECT';gazeSelect.value='3';
await gazeSelect.onchange({target:gazeSelect});
assert.deepEqual(sent.at(-1),{command:'expression_set',gaze_mode:3});
assert.equal(document.getElementById('expressionStatus').textContent,'表情已套用：佩利卡');
const holdToggle=document.getElementById('expressionHold');holdToggle.checked=true;
await holdToggle.onchange({target:holdToggle});
assert.deepEqual(sent.at(-1),{command:'expression_set',gaze_hold:true});
const blushChannelSelect=document.getElementById('expressionBlushIndex');blushChannelSelect.tagName='SELECT';
assert(html.includes('<label>臉紅通道：<select id="expressionBlushIndex"><option value="0">臉紅</option><option value="1">噁心</option><option value="3">害羞</option></select></label>'));
assert(!html.includes('expressionBlushIndexValue'));
blushChannelSelect.value='3';
await blushChannelSelect.onchange({target:blushChannelSelect});
assert.deepEqual(sent.at(-1),{command:'expression_set',blush_index:3});
assert.equal(blushChannelSelect.value,'3');
listener({kind:'event',body:{expression:{enabled:true,blush_index:2,status:'表情已套用：佩利卡'}}});
assert.equal(blushChannelSelect.value,'0');
const presetSelect=document.getElementById('expressionClimaxPreset');presetSelect.tagName='SELECT';
assert(html.includes('<label>預設高潮表情：<select id="expressionClimaxPreset"><option value="0">無（預設高潮）</option><option value="1">羞憤忍耐</option><option value="2">嬌羞愉悅</option><option value="3" selected>迷離沉淪</option></select></label>'));
assert(document.getElementById('expressionPresetStageWrap').hidden);
presetSelect.value='3';
await presetSelect.onchange({target:presetSelect});
assert.deepEqual(sent.at(-1),{command:'expression_set',climax_preset:3});
assert.equal(blushChannelSelect.value,'3');
assert(!document.getElementById('expressionPresetStageWrap').hidden);
const stageSelect=document.getElementById('expressionPresetStage');stageSelect.tagName='SELECT';stageSelect.value='2';
await stageSelect.onchange({target:stageSelect});
assert.deepEqual(sent.at(-1),{command:'expression_set',preset_stage:2});
const autoToggle=document.getElementById('expressionAutoLink');autoToggle.checked=true;
await autoToggle.onchange({target:autoToggle});
assert.deepEqual(sent.at(-1),{command:'expression_set',auto_link:true});
listener({kind:'event',body:{expression:{enabled:true,auto_link:true,climax_preset:3,active_stage:2,pleasure:0.62,climax:0,status:'表情已套用：佩利卡'}}});
assert(document.getElementById('expressionPresetStageWrap').hidden);
assert(!document.getElementById('expressionAutoProgress').hidden&&document.getElementById('expressionPercent').textContent==='62%'&&document.getElementById('expressionAutoProgress').textContent.includes('階段 2／3'));
listener({kind:'event',body:{expression:{enabled:true,status:'表情已套用：佩利卡（嘴部吸附優先）'}}});
assert.equal(document.getElementById('expressionStatus').textContent,'表情已套用：佩利卡（嘴部吸附優先）');
await click('expressionReset');
assert.deepEqual(sent.at(-1),{command:'expression_reset'});
assert.equal(document.getElementById('expressionGaze').value,'0');
assert.equal(document.getElementById('expressionClimaxPreset').value,'0');
assert(document.getElementById('expressionPresetStageWrap').hidden);
assert.equal(document.getElementById('expressionHold').checked,false);
assert.equal(document.getElementById('expressionStatus').textContent,'表情設定未啟用');
console.log('PASS: animation calibration, pair assignment, fixed mod scan and external bridge controls');})().catch(e=>{console.error(e);process.exitCode=1});

require('./breast_physics_ui_tests.cjs');

require('./spawn_character_ui_tests.cjs');
