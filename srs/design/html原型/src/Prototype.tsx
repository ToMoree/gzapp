import { useMemo, useState, type ReactNode } from "react";
import {
  ArrowLeftIcon, ArrowRightIcon, CheckCircledIcon, ChevronRightIcon, ClockIcon,
  Cross2Icon, DownloadIcon, HomeIcon, ImageIcon, Pencil2Icon, PersonIcon,
  PlusIcon, ReaderIcon, ResumeIcon, Share2Icon, SewingPinIcon, TextIcon,
} from "@radix-ui/react-icons";
import {
  BottomSheet, FlowStack, KeyboardInput, KeyboardTextarea, MobileScroll,
  useFlow, type FlowControls, type FlowScreen,
} from "./mobile";

type Project = { id:string; name:string; step:string; progress:number; updated:string; color:string; yarn?:string[]; hook?:string; stitch:string };

const projects: Project[] = [
  { id:"otter", name:"水獭宝宝", step:"头部（第 18 行）", progress:62, updated:"2 小时前", color:"#A88A6A", yarn:["#E8DDC8","#8EA071","#C37B55"], hook:"3.5 mm", stitch:"短针 · 加针" },
  { id:"sunflower", name:"向日葵盆栽", step:"花瓣 第 3 圈", progress:38, updated:"昨天", color:"#D6A949", yarn:["#E3B748","#6F8051"], hook:"2.5 mm", stitch:"长针 · 引拔针" },
  { id:"bear", name:"小熊挂件", step:"耳朵 第 2 圈", progress:27, updated:"3 天前", color:"#C6A77A", stitch:"短针 · 环形起针" },
];
const steps = ["R1：环形起针，6 个短针","R2：每针加针，共 12 针","R3：隔 1 针加 1 针，共 18 针","R4–R7：不加不减，18 针","R8：隔 1 针减 1 针，共 12 针","塞入填充棉，整理形状"];

function Texture({ project, className="" }: { project:Project; className?:string }) {
  return <div className={`texture ${className}`} style={{backgroundColor:project.color}} aria-label={`${project.name} 随机纹理封面`}><img src="/assets/gzapp/crochet-texture.png" alt="" draggable={false}/></div>;
}
function MaterialMeta({ project, compact=false }: { project:Project; compact?:boolean }) {
  if (!project.yarn?.length && !project.hook) return null;
  return <div className={`material-meta ${compact?"compact":""}`} aria-label="线材和钩针信息">
    {project.yarn?.length ? <div className="swatches" aria-label="线材颜色">{project.yarn.map(color=><span key={color} className="swatch" style={{backgroundColor:color}}/>)}</div>:null}
    {project.yarn?.length && project.hook ? <span className="meta-divider"/>:null}
    {project.hook ? <span className="hook-meta"><SewingPinIcon/>{project.hook}</span>:null}
  </div>;
}
function Progress({value}:{value:number}) { return <div className="progress-row" aria-label={`制作进度 ${value}%`}><div className="progress-track"><span style={{width:`${value}%`}}/></div><strong>{value}%</strong></div>; }
function BackHeader({flow,title}:{flow:FlowControls;title:string}) { return <div className="app-header"><button className="icon-button" onClick={flow.pop} aria-label="返回"><ArrowLeftIcon/></button><strong>{title}</strong><span/></div>; }
function makeScreen(id:string,title:string,render:(flow:FlowControls)=>ReactNode):FlowScreen { return {id,headerHeight:58,header:flow=><BackHeader flow={flow} title={title}/>,render}; }

function RootTabs() {
  const [tab,setTab]=useState<"library"|"home"|"mine">("home");
  return <div className="root-shell"><MobileScroll className="app-screen">{tab==="home"?<HomeScreen/>:tab==="library"?<LibraryScreen/>:<MineScreen/>}</MobileScroll>
    <nav className="bottom-nav" aria-label="主导航">
      <button className={tab==="library"?"active":""} onClick={()=>setTab("library")}><ReaderIcon/><span>图解库</span></button>
      <button className={tab==="home"?"active":""} onClick={()=>setTab("home")}><HomeIcon/><span>主页</span></button>
      <button className={tab==="mine"?"active":""} onClick={()=>setTab("mine")}><PersonIcon/><span>我的</span></button>
    </nav></div>;
}

function HomeScreen() {
  const flow=useFlow(); const [showAll,setShowAll]=useState(false); const current=projects[0];
  return <main className="screen-content home-screen" data-testid="home-screen">
    <header className="hero-copy"><div className="wordmark">gzapp<span className="leaf-mark">⌁</span></div><h1>下午好，钩织愉快</h1><p>今天是 2026-08-12，继续享受一针一线的时光吧。</p></header>
    <section className="section-block"><div className="section-title-row"><h2>最近的项目</h2><button className="text-button" onClick={()=>setShowAll(!showAll)}>查看全部 <ChevronRightIcon/></button></div>
      <article className="featured-project"><button className="cover-button" onClick={()=>flow.push(detailScreen(current))} aria-label={`查看${current.name}`}><Texture project={current}/></button>
        <div className="featured-copy"><h3>{current.name}</h3><p>当前步骤：{current.step}</p><MaterialMeta project={current}/><Progress value={current.progress}/><div className="featured-footer"><span><ClockIcon/> 上次：{current.updated}</span><button className="primary-button compact" onClick={()=>flow.push(makingScreen(current))}>继续</button></div></div>
      </article>{showAll?<p className="inline-note"><CheckCircledIcon/> 已显示全部 3 个未完成项目</p>:null}
    </section>
    <section className="section-block"><div className="section-title-row"><h2>进行中的图解</h2><button className="new-tile" onClick={()=>flow.push(newMethodScreen())}><PlusIcon/><span>新建图解</span></button></div>
      <div className="project-list">{projects.slice(1).map(project=><button className="project-row" key={project.id} onClick={()=>flow.push(makingScreen(project))}><Texture project={project} className="small-texture"/><div className="row-main"><h3>{project.name}</h3><p>当前步骤：{project.step}</p><MaterialMeta project={project} compact/><Progress value={project.progress}/><span className="paused"><ClockIcon/> 已暂停 · {project.updated}</span></div><ChevronRightIcon className="row-chevron"/></button>)}</div>
    </section>
    <section className="quick-section"><h2>快捷开始</h2><div className="quick-grid"><button onClick={()=>flow.push(pasteScreen())}><TextIcon/><span>粘贴文本</span></button><button onClick={()=>flow.push(recognizeScreen())}><ImageIcon/><span>图片识别</span></button><button onClick={()=>flow.push(editorScreen())}><PlusIcon/><span>按步骤新建</span></button></div></section>
  </main>;
}

function LibraryScreen() {
  const flow=useFlow(); const all=projects.concat([{...projects[2],id:"coaster",name:"奶油杯垫",color:"#B7A9C8",progress:100,updated:"8月6日"}]);
  return <main className="screen-content page-screen"><div className="page-heading"><div><span className="eyebrow">PATTERNS</span><h1>图解库</h1></div><button className="circle-add" onClick={()=>flow.push(newMethodScreen())} aria-label="新建图解"><PlusIcon/></button></div><div className="filter-row"><button className="selected">全部 8</button><button>进行中 3</button><button>已完成 5</button></div>
    <div className="library-grid">{all.map(project=><button className="library-card" key={project.id} onClick={()=>flow.push(detailScreen(project))}><Texture project={project} className="library-cover"/><div className="library-copy"><h3>{project.name}</h3><p>{project.stitch}</p><MaterialMeta project={project} compact/><span>最后修改 · {project.updated}</span></div></button>)}</div></main>;
}

function MineScreen() {
  const [detailMode,setDetailMode]=useState(()=>localStorage.getItem("gz-mode")==="detail");
  return <main className="screen-content page-screen mine-screen"><span className="eyebrow">LOCAL PROFILE</span><h1>我的</h1><section className="profile-card"><div className="profile-avatar">青</div><div><h2>青苔团子</h2><p>本地体验账号 · 数据仅保存在设备</p></div></section>
    <section className="settings-group"><h2>制作偏好</h2><label className="setting-row"><span><strong>默认详细模式</strong><small>显示线材、钩针与针法</small></span><input type="checkbox" checked={detailMode} onChange={e=>{setDetailMode(e.target.checked);localStorage.setItem("gz-mode",e.target.checked?"detail":"simple")}}/></label><button className="setting-row"><span><strong>计时显示</strong><small>当前步骤与累计时间</small></span><ChevronRightIcon/></button></section>
    <section className="settings-group"><h2>数据</h2><button className="setting-row"><span><strong>备份与恢复</strong><small>原型占位，尚未连接云端</small></span><ChevronRightIcon/></button><button className="setting-row"><span><strong>导出全部数据</strong><small>保存为本地文件</small></span><DownloadIcon/></button></section><p className="prototype-label">gzapp 交互原型 · v0.1</p></main>;
}

function DetailScreen({project}:{project:Project}) {
  const flow=useFlow(); const [blocked,setBlocked]=useState(false);
  return <MobileScroll className="app-screen"><main className="screen-content detail-screen"><Texture project={project} className="detail-cover"/><section className="detail-title"><span className="eyebrow">{project.progress<100?"进行中":"图解"}</span><h1>{project.name}</h1><p>{project.stitch} · 共 6 个步骤</p><MaterialMeta project={project}/></section>
    <div className="detail-actions"><button className="primary-button" onClick={()=>flow.push(makingScreen(project))}><ResumeIcon/>{project.progress?"继续制作":"开始制作"}</button><button className="icon-button bordered" onClick={()=>flow.push(shareScreen(project))} aria-label="分享图解"><Share2Icon/></button></div>
    <section className="description-card"><h2>图解说明</h2><p>适合熟悉基础针法的钩织爱好者。建议在开始前准备好线材和记号扣。</p><button className="text-button" onClick={()=>flow.push(historyScreen(project))}>查看制作历史 <ChevronRightIcon/></button></section>
    <section className="steps-section"><div className="section-title-row"><h2>详细步骤</h2><button className="text-button" onClick={()=>project.progress>0?setBlocked(true):flow.push(editorScreen())}><Pencil2Icon/> 修改步骤</button></div>{steps.map((step,i)=><div className="read-step" key={step}><span>{String(i+1).padStart(2,"0")}</span><p>{step}</p></div>)}</section></main>
    <BottomSheet open={blocked} onOpenChange={setBlocked} title="暂时不能修改" description="该图解有进行中的制作，请先完成或放弃后再修改。"><div className="sheet-actions"><button className="primary-button" onClick={()=>{setBlocked(false);flow.push(makingScreen(project))}}>继续制作</button><button className="secondary-button" onClick={()=>setBlocked(false)}>取消</button></div></BottomSheet>
  </MobileScroll>;
}

function MakingScreen({project}:{project:Project}) {
  const [mode,setMode]=useState<"simple"|"detail">(()=>localStorage.getItem("gz-mode")==="detail"?"detail":"simple"); const [active,setActive]=useState(2);
  const choose=(next:"simple"|"detail")=>{setMode(next);localStorage.setItem("gz-mode",next)};
  return <MobileScroll className="app-screen"><main className="screen-content making-screen"><div className="mode-switch" role="group" aria-label="显示模式"><button className={mode==="simple"?"active":""} onClick={()=>choose("simple")}>简约</button><button className={mode==="detail"?"active":""} onClick={()=>choose("detail")}>详细</button></div>{mode==="detail"?<div className="making-meta"><MaterialMeta project={project}/><span>{project.stitch}</span></div>:null}
    <div className="making-summary"><span>当前制作</span><h1>{project.name}</h1><p>第 {active+1} / {steps.length} 步</p></div><div className="position-rail" aria-label="当前步骤与浏览位置"><span className="rail-view" style={{top:`${20+active*11}%`}}/><span className="rail-active" style={{top:`${20+active*11}%`}}/></div>
    <div className="making-list">{steps.map((step,i)=><button key={step} className={`making-step ${i===active?"active":""}`} onClick={()=>setActive(i)}><span className="step-index">{i+1}</span><div><small>{i===active?"当前步骤":i<active?"已完成":"未开始"}</small><p>{step}</p>{mode==="detail"&&i===active?<span className="step-detail">浅棕线 · 3.5 mm · 短针</span>:null}</div></button>)}</div>
    <div className="making-controls"><button className="secondary-button" disabled={active===0} onClick={()=>setActive(Math.max(0,active-1))}>上一步</button><button className="primary-button" onClick={()=>setActive(Math.min(steps.length-1,active+1))}>{active===steps.length-1?"完成制作":"完成并下一步"}</button></div></main></MobileScroll>;
}

function NewMethodScreen() {
  const flow=useFlow(); const methods=[{icon:<TextIcon/>,title:"粘贴文本",desc:"一次粘贴完整图解，再逐步校对",screen:pasteScreen()},{icon:<PlusIcon/>,title:"按步骤新建",desc:"从空白步骤开始，一针一针录入",screen:editorScreen()},{icon:<ImageIcon/>,title:"图片识别",desc:"从图解照片中提取文字并复查",screen:recognizeScreen()}];
  return <MobileScroll className="app-screen"><main className="screen-content method-screen"><p className="lead">选择最顺手的方式，之后都会进入同一个步骤编辑器。</p>{methods.map(m=><button className="method-card" key={m.title} onClick={()=>flow.push(m.screen)}><span className="method-icon">{m.icon}</span><span><strong>{m.title}</strong><small>{m.desc}</small></span><ArrowRightIcon/></button>)}</main></MobileScroll>;
}

function PasteScreen() {
  const flow=useFlow(); const [text,setText]=useState("R1 环形起针 6X\nR2 6V\nR3 (X,V)*6");
  return <MobileScroll className="app-screen"><main className="screen-content form-screen"><div className="dark-guide"><TextIcon/><strong>把散落的文字，整理成清晰步骤</strong><span>支持 R / Round / 行号格式</span></div><label><span>图解名称</span><KeyboardInput defaultValue="新图解"/></label><label><span>图解文本</span><KeyboardTextarea value={text} onChange={e=>setText(e.target.value)} rows={8}/></label><button className="primary-button full" onClick={()=>flow.push(editorScreen())}>解析并检查</button></main></MobileScroll>;
}

function RecognizeScreen() {
  const flow=useFlow(); const [recognized,setRecognized]=useState(false); const [zoom,setZoom]=useState(1);
  if(!recognized) return <MobileScroll className="app-screen"><main className="screen-content form-screen"><div className="upload-zone"><ImageIcon/><h2>添加图解图片</h2><p>清晰、平整、无反光的图片识别效果更好</p><button className="secondary-button" onClick={()=>setRecognized(true)}>使用示例图片</button></div><button className="primary-button full" onClick={()=>setRecognized(true)}>识别文字</button></main></MobileScroll>;
  return <div className="review-screen"><div className="gesture-zone"><div className="mock-pattern-page" style={{transform:`scale(${zoom})`}}><Texture project={projects[1]}/><span>R1 6X · R2 6V · R3 (X,V)*6</span></div><div className="zoom-controls"><button onClick={()=>setZoom(Math.max(.8,zoom-.2))} aria-label="缩小">−</button><span>{Math.round(zoom*100)}%</span><button onClick={()=>setZoom(Math.min(1.8,zoom+.2))} aria-label="放大">＋</button></div></div><div className="review-text"><label><span>识别文本 · 可独立滚动编辑</span><KeyboardTextarea defaultValue={"R1 环形起针 6X\nR2 6V\nR3 (X,V)*6\nR4 18X"} rows={7}/></label><button className="primary-button full" onClick={()=>flow.push(editorScreen())}>加载到步骤编辑器</button></div></div>;
}

function EditorScreen() {
  const flow=useFlow(); const [items,setItems]=useState(["环形起针，6 个短针","每针加针，共 12 针",""]); const [editing,setEditing]=useState(2); const update=(index:number,value:string)=>setItems(items.map((item,i)=>i===index?value:item)); const save=(start:boolean)=>flow.replace(start?makingScreen(projects[0]):detailScreen({...projects[0],progress:0}));
  return <MobileScroll className="app-screen"><main className="screen-content editor-screen"><div className="editor-fields"><label><span>名称 *</span><KeyboardInput defaultValue="水獭宝宝"/></label><label><span>针法 *</span><KeyboardInput defaultValue="短针、加针"/></label></div><div className="editor-title"><div><h2>步骤</h2><p>点击一条即可原位编辑</p></div><button className="secondary-button compact" onClick={()=>{setItems([...items,""]);setEditing(items.length)}}><PlusIcon/> 增加</button></div>
    {items.map((item,i)=><div className={`edit-step ${!item.trim()?"invalid":""}`} key={i} onClick={()=>setEditing(i)}><span>{i+1}</span><div>{editing===i?<KeyboardTextarea autoFocus value={item} onChange={e=>update(i,e.target.value)} rows={2} placeholder="输入该步骤的针法与数量"/>:<p>{item}</p>}{!item.trim()?<small><Cross2Icon/> 步骤不能为空，请输入针法或删除此条</small>:null}</div></div>)}
    <div className="editor-actions"><button className="secondary-button" onClick={()=>save(false)}>仅保存</button><button className="primary-button" disabled={items.some(i=>!i.trim())} onClick={()=>save(true)}>保存并开始制作</button></div></main></MobileScroll>;
}

function ShareScreen({project}:{project:Project}) {
  const [selected,setSelected]=useState([true,true,true,false,false,false]);
  return <MobileScroll className="app-screen"><main className="screen-content share-screen"><div className="share-preview"><Texture project={project} className="share-cover"/><h1>{project.name}</h1><MaterialMeta project={project}/>{steps.filter((_,i)=>selected[i]).map((s,i)=><p key={s}><span>{i+1}</span>{s}</p>)}<small>由 gzapp 整理</small></div><section><h2>选择要分享的步骤</h2><div className="round-select">{selected.map((on,i)=><button key={i} className={on?"active":""} onClick={()=>setSelected(selected.map((v,n)=>n===i?!v:v))}>{i+1}</button>)}</div><p className="hint">默认生成单张长图，原型不实际写入相册。</p><button className="primary-button full"><Share2Icon/> 生成并分享长图</button></section></main></MobileScroll>;
}
function HistoryScreen({project}:{project:Project}) { return <MobileScroll className="app-screen"><main className="screen-content history-screen"><div className="history-summary"><Texture project={project}/><div><span>累计完成</span><strong>3 次</strong><p>最近一次 · 2026-08-09</p></div></div>{["2026-08-09","2026-07-26","2026-07-03"].map((date,i)=><div className="history-row" key={date}><CheckCircledIcon/><div><strong>完成第 {3-i} 次制作</strong><span>{date} · 摘要记录</span></div></div>)}</main></MobileScroll>; }

const detailScreen=(project:Project)=>makeScreen(`detail-${project.id}`,"图解详情",()=> <DetailScreen project={project}/>);
const makingScreen=(project:Project)=>makeScreen(`making-${project.id}`,"制作中",()=> <MakingScreen project={project}/>);
const newMethodScreen=()=>makeScreen("new-method","新建图解",()=> <NewMethodScreen/>);
const pasteScreen=()=>makeScreen("paste","粘贴文本",()=> <PasteScreen/>);
const recognizeScreen=()=>makeScreen("recognize","图片识别",()=> <RecognizeScreen/>);
const editorScreen=()=>makeScreen("editor","步骤编辑",()=> <EditorScreen/>);
const shareScreen=(project:Project)=>makeScreen(`share-${project.id}`,"分享长图",()=> <ShareScreen project={project}/>);
const historyScreen=(project:Project)=>makeScreen(`history-${project.id}`,"制作历史",()=> <HistoryScreen project={project}/>);

export default function Prototype() { const initial=useMemo<FlowScreen>(()=>({id:"root",render:()=> <RootTabs/>}),[]); return <FlowStack initial={initial}/>; }
