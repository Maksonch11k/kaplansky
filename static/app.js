'use strict';
const $ = id => document.getElementById(id);
const $$ = selector => [...document.querySelectorAll(selector)];
const paths = {
  branch:'M6 3a3 3 0 1 1 0 6 3 3 0 0 1 0-6Zm0 12a3 3 0 1 1 0 6 3 3 0 0 1 0-6Zm12-12a3 3 0 1 1 0 6 3 3 0 0 1 0-6ZM6 9v6m12-6c0 3-2 4-6 4s-6 1-6 2',
  settings: 'M4 6h6m4 0h6M4 12h10m4 0h2M4 18h2m4 0h10M14 6a2 2 0 1 1-4 0 2 2 0 0 1 4 0Zm4 6a2 2 0 1 1-4 0 2 2 0 0 1 4 0Zm-8 6a2 2 0 1 1-4 0 2 2 0 0 1 4 0Z',
  help:'M21 12a9 9 0 1 1-18 0 9 9 0 0 1 18 0ZM9.4 9a2.7 2.7 0 1 1 4.2 2.2Q12 12 12 13.4M12 17v.1',
  info:'M21 12a9 9 0 1 1-18 0 9 9 0 0 1 18 0ZM12 11v5m0-9v.1',
  refresh:'M21 4v6h-6M3 20v-6h6M4.6 8a8.6 8.6 0 0 1 15.8 1.7M19.4 16a8.6 8.6 0 0 1-15.8-1.7',
  history:'M3 4v6h6M3.3 10a9 9 0 1 1 .8 6.4M12 7v5l3 2',
  download:'M12 3v12m-5-5 5 5 5-5M4 15v5h16v-5',
  swap:'M3 8h17l-4-4M21 16H4l4 4', play:'M6 4v16l13-8Z', stop:'M5 5h14v14H5Z',
  plus:'M4 12h16M12 4v16', minus:'M4 12h16', pause:'M7 5v14m10-14v14',
  arrow:'M4 12h16m-6-6 6 6-6 6', close:'M6 6l12 12M6 18 18 6', chevron:'M9 5l7 7-7 7'
};
function icon(name) {
  const svg = document.createElementNS('http://www.w3.org/2000/svg', 'svg');
  const path = document.createElementNS(svg.namespaceURI, 'path');
  svg.setAttribute('viewBox', '0 0 24 24');
  svg.setAttribute('aria-hidden', 'true');
  svg.setAttribute('fill', name === 'play' ? 'currentColor' : 'none');
  svg.setAttribute('stroke', 'currentColor');
  svg.setAttribute('stroke-width', name === 'pause' ? '3.2' : '1.8');
  svg.setAttribute('stroke-linecap', 'round');
  svg.setAttribute('stroke-linejoin', 'round');
  path.setAttribute('d', paths[name]);
  svg.append(path);
  return svg;
}
$$('[data-icon]').forEach(node => node.append(icon(node.dataset.icon)));
const statuses = {
  preparing:'Подготовка', running:'Выполняется', pausing:'Переход на паузу', paused:'На паузе',
  stopping:'Остановка', stopped:'Остановлен', excluded:'Исключено', open:'Есть открытые', error:'Ошибка', incompatible:'Другая версия'
};
const resumable = run => !!run && ['paused','stopped','error'].includes(run.status);
const number = new Intl.NumberFormat('ru-RU');
const decimal = new Intl.NumberFormat('ru-RU', {maximumFractionDigits:2});
const time = new Intl.DateTimeFormat('ru-RU',{hour:'2-digit',minute:'2-digit',second:'2-digit'});
const date = new Intl.DateTimeFormat('ru-RU',{day:'2-digit',month:'2-digit',year:'2-digit',hour:'2-digit',minute:'2-digit'});
const stamp = t => t && !isNaN(Date.parse(t)) ? date.format(new Date(t)) : '—';
const int = value => value == null ? '—' :
  (typeof value === 'string' && /^\d+$/.test(value) ? number.format(BigInt(value)) :
    Number.isFinite(Number(value)) ? number.format(Number(value)) : '—');
const dim = r => r.n + ' × ' + r.m;
function duration(value) {
  if (value == null || !Number.isFinite(+value)) return '—';
  const s = Math.max(0, Math.floor(value));
  const pad = x => String(x).padStart(2,'0');
  return (s >= 86400 ? Math.floor(s/86400) + ' д ' : '') +
    pad(Math.floor(s/3600)%24) + ':' + pad(Math.floor(s/60)%60) + ':' + pad(s%60);
}
function ratioText(ordered, total) {
  if (!total || ordered == null || !/^\d+$/.test(ordered) || !/^\d+$/.test(total)) return '';
  const count = BigInt(total), before = BigInt(ordered);
  if (before < 2n*count) return '';
  const ratio=(before + count/2n)/count;
  const ending=new Intl.PluralRules('ru').select(Number(ratio%100n))==='few' ? ' раза' : ' раз';
  return 'Число стартов уменьшилось примерно в ' + int(ratio) + ending + '. Выигрыш по времени зависит от ветвей.';
}
function text(id, value) {
  if ($(id).textContent !== String(value)) $(id).textContent = String(value);
}
function message(id, value, tone = '') {
  text(id, value || '');
  $(id).hidden = !value;
  $(id).dataset.tone = tone;
}
function badge(node, status) {
  const label = statuses[status] || 'Предпросмотр';
  if (node.textContent!==label) node.textContent=label;
  node.dataset.status = status || '';
}
function element(tag, value) {
  const e = document.createElement(tag);
  if (value != null) e.textContent = value;
  return e;
}

let state, picked = null, tab = 'summary', expanded = false, inDraft = false;
let online = false, sending = false, refreshId = 0, pollTimer, estimateTimer, estimateId = 0;
let estimate = null, estimateFailure = false, hint = '', lastHistory = '', pendingStop = null;
let traceId = '', rates = [];
const limits = () => state?.limits || {maxSide:1000, maxCells:1000000, maxWorkers:1, defaultWorkers:1};
const selected = () => inDraft ? null : state?.run;
const inputs = () => ({n:$('n').valueAsNumber, m:$('m').valueAsNumber, workers:$('workers').valueAsNumber, minWorkers:$('minWorkers').valueAsNumber});
const sameSize = (r,a) => r && ((r.n===a.n && r.m===a.m) || (r.m===a.n && r.n===a.m));
function validSize(a) {
  return [a.m,a.n].every(v => Number.isInteger(v) && v >= 1 && v <= limits().maxSide)
    && a.m*a.n <= limits().maxCells;
}
function validMin(a) {
  return !state?.reduction || (Number.isInteger(a.minWorkers)&&a.minWorkers>=0&&a.minWorkers<=state.reduction.max);
}
function validWorkers(a) {
  return validMin(a) && Number.isInteger(a.workers) && a.workers >= 1 && a.workers <= limits().maxWorkers;
}
function cycleControls(a,found) {
  const c=state?.cycles, r=c?.run, active=!!r&&!r.result;
  const supported=c?.sizes.some(([n,m])=>sameSize({n,m},a));
  const tooMany=supported&&a.workers>c.max;
  $('cycleStart').hidden=!supported||active;
  $('cycleStart').disabled=!online||sending||!!state?.activeId||!Number.isInteger(a.workers)||a.workers<1||tooMany;
  const help=active ? 'Без сохранения и возобновления. При остановке сервера расчёт прервётся.' :
    (found?'Запуск с нуля. Сохранённая очередь не изменится. ':'')+
    'Полный поиск без сохранения и возобновления.'+(tooMany?' Укажите не более '+c.max+' потоков.':'');
  message('cycleHint',supported||active?help:'');
  $('cycleResult').hidden=!r;
  if(!r)return;
  const answer=r.result;
  const count=(n,one,few,many)=>int(n)+' '+({one,few}[new Intl.PluralRules('ru').select(n)]||many);
  const status=!online&&active?'Нет связи, результат неизвестен':
    r.phase==='stopping'?'Отмена…':active?'Выполняется':
    answer.status==='excluded'?'Исключено · '+count(answer.checks,'проверка','проверки','проверок'):
    answer.reason==='cancelled'?'Отменено · результат неизвестен':'Результат неизвестен';
  text('cycleStatus','По циклам · '+dim(r)+' · '+status);
  text('cycleTime',duration(r.elapsed)+' · '+count(r.workers,'поток','потока','потоков'));
  $('cycleCancel').hidden=!active;
  $('cycleCancel').disabled=!online||sending||r.phase==='stopping';
  $('cycleJson').hidden=active||!online;
  if(answer)$('cycleJson').href='/api/cycles.json?id='+encodeURIComponent(r.id);
}
function controls() {
  const a = inputs(), run = selected(), current = state?.activeId;
  const disabled = !online || sending;
  const other = !!current && current!==run?.id;
  const ok = validSize(a), workOK = validWorkers(a);
  let warn = '';
  if (!ok) {
    warn = a.n*a.m > limits().maxCells ? 'Максимум ' + int(limits().maxCells) + ' клеток в диаграмме.' :
      'Укажите целые размеры от 1 до ' + int(limits().maxSide) + '.';
  } else if (!workOK) warn = 'Укажите от 1 до ' + int(limits().maxWorkers) + ' воркеров.';
  if(!validMin(a))warn='Для сокращения задайте от 0 до '+int(state.reduction.max)+' потоков.';
  $('minWorkers').setAttribute('aria-invalid',String(!validMin(a)));
  $('minApply').disabled=disabled||!validMin(a)||(!state?.reduction?.error&&a.minWorkers===state?.reduction?.requested);
  if(state?.reduction)text('minHelp', 'Дополнительно к перебору. 0 выключает фон.'+
    (workOK && a.workers+a.minWorkers>state.reduction.max ? ' Сумма потоков больше числа доступных логических ядер.' : ''));
  message('validation',warn);
  $('workers').setAttribute('aria-invalid', String(!workOK));
  for (const id of ['n','m']) $(id).setAttribute('aria-invalid',String(!ok));
  $('less').disabled = !(a.workers > 1);
  $('more').disabled = !(a.workers < limits().maxWorkers);
  const cycling=state?.cycles?.run&&!state.cycles.run.result;
  $('start').disabled = disabled || cycling || !!current || !ok || !workOK;
  $('current').hidden = !other;
  const found = state?.runs?.find(r => r.status!=='incompatible' && sameSize(r,a));
  cycleControls(a,found);
  let label = 'Запустить перебор';
  let note = '';
  if (current) {
    note = 'Чтобы начать другой расчёт, приостановите текущий.';
    if (['pausing','stopping'].includes(run?.status)) note = 'Дождитесь сохранения текущего запуска.';
  } else if (found && ['excluded','open'].includes(found.status)) {
    label = 'Открыть результат';
    note = 'Результат для ' + dim(found) + ' уже сохранён.';
  } else if (resumable(found)) {
    label = 'Продолжить перебор';
    note = 'Есть сохранение для ' + dim(found) + '. Продолжим с него.';
  } else if (estimate?.total != null && ok && run) {
    note = 'Стартовых задач для ' + dim(a) + ' · ' + int(estimate.total);
  } else if (state?.size!=null) {
    note = 'Систем в базе — '+int(state.size)+', из архива — '+int(state.seed)+'.';
  }
  $('start').lastChild.textContent = sending ? 'Отправляем…' : label;
  text('preflight',note);
  $$('[data-size]').forEach(b=>b.setAttribute('aria-pressed',String(b.dataset.size===a.n+','+a.m)));
  for (const b of $$('[data-action]')) {
    const action = b.dataset.action;
    b.hidden = !run || !(action === 'resume' ? resumable(run)
      : ['preparing','running'].includes(run.status) && run.id===current);
    b.disabled = disabled || cycling || other || (action === 'resume' && !workOK);
    b.title = action==='resume' && workOK ? 'Продолжить с числом воркеров ' + a.workers : '';
  }
}
function resizeMatrix(node) {
  const grid = node.grid;
  if (!grid || grid.canvas || !node.parentNode.clientWidth) return;
  const gap = grid.m>14 || grid.n>10 ? 3 : 5;
  const w = node.parentNode.clientWidth-11;
  const side = Math.min(42, Math.floor((w+gap)/grid.m)-gap, Math.floor((256+gap)/grid.n)-gap);
  node.style.setProperty('--gap', gap+'px');
  node.style.setProperty('--side', Math.max(grid.paired ? 25 : 17,side)+'px');
}
const observer = new ResizeObserver(items => items.forEach(el => resizeMatrix(el.target.firstElementChild)));
function mark(node, pos) {
  const g = node.grid;
  if (!g || pos<0 || pos>=g.n*g.m) return;
  if(g.canvas){drawLarge(node,pos);return}
  if (g.pos !== pos) {
    if (g.pos>=0) node.children[g.pos].tabIndex = -1;
    g.pos = pos;
    node.children[pos].tabIndex = 0;
  }
  const row = Math.floor(pos/g.m), col = pos%g.m;
  const locator = i => '(' + (Math.floor(i/g.m)+1) + ', ' + (i%g.m+1) + ')';
  const other = g.mate[pos];
  for (let k=0;k<node.children.length;k++) {
    const cell = node.children[k];
    if (g.paired) cell.classList.toggle('highlight',k===pos || k===other);
    else {
      cell.classList.toggle('origin',k===pos);
      cell.classList.toggle('possible',Math.floor(k/g.m)!==row && k%g.m!==col);
    }
  }
  if (g.paired) {
    text('pairHint', other==null ? 'Клетка '+locator(pos)+' свободна в этом префиксе.' :
      'Пара № '+node.children[pos].textContent+' · '+locator(pos)+' ↔ '+locator(other)+'. Координаты указаны как (строка, столбец).');
  } else {
    text('partnerHint','Клетка '+locator(pos)+' · Позиций вне её строки и столбца — '+int((g.n-1)*(g.m-1)));
  }
}
// One canvas for large grids. Retain the original integer coordinates
// for inspection by mouse and keyboard, including very tall rectangles.
function drawLarge(node,pos){
  const g=node.grid,{canvas,n,m,paired,mate,labels}=g;
  g.pos=pos;
  const ctx=canvas.getContext('2d'), w=canvas.width/m,h=canvas.height/n;
  const coord=i=>'('+(1+Math.floor(i/m))+', '+(1+i%m)+')';
  const dot=(i,size,color)=>{
    const x=(i%m+.5)*w,y=(Math.floor(i/m)+.5)*h;
    ctx.fillStyle=color;
    ctx.fillRect(x-Math.max(w,size)/2,y-Math.max(h,size)/2,Math.max(w,size),Math.max(h,size));
  };
  ctx.fillStyle=paired?'#142133':'#153c42';ctx.fillRect(0,0,canvas.width,canvas.height);
  ctx.fillStyle='#324a60';
  for(let div=2;div<=8;div*=2)for(let k=1;k<div;k+=2){
    ctx.fillRect(Math.round(m*k/div)*w,0,1,canvas.height);
    ctx.fillRect(0,Math.round(n*k/div)*h,canvas.width,1);
  }
  if(paired){
    for(const i of Object.keys(mate))dot(+i,4,'#46bcac');
    if(mate[pos]!=null)dot(mate[pos],9,'#ffb964');
  }else{
    ctx.fillStyle='#101b2c';
    ctx.fillRect(0,Math.floor(pos/m)*h,canvas.width,Math.max(h,2));
    ctx.fillRect(pos%m*w,0,Math.max(w,2),canvas.height);
  }
  dot(pos,8,'#e8ffff');
  const label=paired?(mate[pos]!=null?'Пара № '+labels[pos]+' · '+coord(pos)+' ↔ '+coord(mate[pos]):
    'Клетка '+coord(pos)+' свободна в показанном фрагменте.'):
    'Клетка '+coord(pos)+' · Вне строки и столбца '+int((n-1)*(m-1))+' позиций.';
  canvas.setAttribute('aria-label',label);
  text(paired?'pairHint':'partnerHint',label);
}
function matrix(id, n, m, pairs=null) {
  const node = $(id);
  if (!validSize({n,m})) {
    node.replaceChildren();
    node.grid = null;
    return;
  }
  const paired = pairs!==null;
  const signature = JSON.stringify([n,m,pairs]);
  if (node.grid?.signature===signature) { resizeMatrix(node); return; }
  const mate = {}, labels = {};
  if (paired) pairs.forEach((v,idx)=>{
    if (!Array.isArray(v) || v.length!==4 || !v.every(Number.isInteger)) return;
    const [i,j,p,q] = v;
    if (i<0||j<0||p<0||q<0||i>=m||j>=m||p>=n||q>=n) return;
    const a=p*m+i, b=q*m+j;
    mate[a]=b;mate[b]=a;labels[a]=labels[b]=idx+1;
  });
  const old = node.grid;
  if(n*m>4096||Math.max(n,m)>160){
    const same=old?.canvas&&old.m===m&&old.n===n;
    const canvas=same?old.canvas:element('canvas');
    if(!same){
      canvas.width=Math.max(m,480);canvas.height=Math.max(n,256);
      canvas.tabIndex=0;
      canvas.addEventListener('click',event=>{
        const rect=canvas.getBoundingClientRect();
        const c=Math.floor((event.clientX-rect.left)*m/rect.width);
        const r=Math.floor((event.clientY-rect.top)*n/rect.height);
        if(c>=0&&c<m&&r>=0&&r<n)mark(node,r*m+c);
      });
      node.replaceChildren(canvas);
    }
    node.grid={n,m,paired,mate,labels,signature,canvas,pos:-1};
    mark(node,same?old.pos:Number(Object.keys(mate)[0]||0));
    return;
  }
  const changed = old?.n!==n || old?.m!==m;
  node.grid = {n,m,paired,mate,signature,pos:-1};
  node.style.setProperty('--cols',m);
  if (changed) {
    const frag = document.createDocumentFragment();
    for(let i=0;i<n*m;i++) {
      const e=element('button');
      e.type='button';
      e.className='cell';
      e.dataset.pos=i;
      e.tabIndex=-1;
      frag.append(e);
    }
    node.replaceChildren(frag);
  }
  for (let i=0;i<n*m;i++) {
    const e=node.children[i];
    const label='Строка '+(Math.floor(i/m)+1)+', столбец '+(i%m+1)+(labels[i] ? ', пара '+labels[i] : '');
    e.title=label;
    e.setAttribute('aria-label',label);
    if(paired){
      e.classList.toggle('paired',!!labels[i]);
      e.textContent=labels[i] || '';
      e.style.setProperty('--h',String((157+(labels[i]||0)*137.508)%360));
    }
  }
  const initial = !changed && old.pos>=0 ? old.pos : Number(Object.keys(mate)[0] || 0);
  mark(node,initial);
  resizeMatrix(node);
}
for (const node of [$('previewMatrix'),$('liveMatrix')]) {
  observer.observe(node.parentNode);
  for (const type of ['click','focusin']) node.addEventListener(type,e=>{
    if (e.target.dataset.pos!=null) mark(node,Number(e.target.dataset.pos));
  });
  node.addEventListener('keydown',e=>{
    if (!node.grid) return;
    const {m,n,pos} = node.grid;
    const next = {ArrowLeft:pos-1, ArrowRight:pos+1, ArrowUp:pos-m, ArrowDown:pos+m, Home:0, End:n*m-1}[e.key];
    if (next==null) return;
    e.preventDefault();
    if (next>=0 && next<m*n) node.grid.canvas ? mark(node,next) : node.children[next].focus();
  });
}

function preview() {
  if (!inDraft && state?.run) return;
  const a = inputs(), ok = validSize(a);
  text('size',ok ? dim(a) : '—');
  badge($('status'),null);
  text('cells',ok ? int(a.n*a.m) : '—');
  text('pairs',ok && a.n*a.m%2===0 ? int(a.n*a.m/2) : '—');
  text('total',ok ? int(estimate?.total) : '—');
  text('ordered',int(estimate?.ordered));
  $('beforeRow').hidden = !ok || estimate?.ordered==null;
  matrix('previewMatrix',a.n,a.m);
  if (!ok) text('partnerHint','Исправьте размер диаграммы.');
  const historical=ok && Math.min(a.n,a.m)===6 && Math.max(a.n,a.m)===10;
  const impossible = ok && a.n*a.m%2!==0;
  const reason=estimate?.reason || (impossible ? 'Нечётное число клеток. Разбить диаграмму на пары невозможно.' : '');
  message('notice',reason || (historical ? 'Fast5 Direct уже завершил этот размер. Здесь запустится новый обход с проверенными соотношениями из архива.' : ''),impossible ? 'success' : '');
  let description = 'Запрашиваем число стартовых задач…';
  if (!ok) description = 'Размеры ограничены числом клеток и максимальной длиной стороны.';
  else if (estimateFailure) description = 'Оценка недоступна. Проверить параметры можно при запуске.';
  else if (estimate) {
    let extra=estimate.transposed ? 'Для поиска строки и столбцы поменяются местами. ' : '';
    description = estimate.total===0 ? 'Проверку этого размера можно сохранить в истории без перебора.' : extra+(ratioText(estimate.ordered,estimate.total) ||
      (estimate.total==null ? 'Число стартовых задач уточняется в ходе запуска.' :
      'Можно выбрать клетку на схеме и посмотреть позиции для её пары.'));
  }
  if (ok && estimate?.frontier72)
    description='Перебор по столбцам. Максимум совпадений между двумя столбцами от '+int(estimate.lo)+' до '+int(estimate.hi)+'. Каждое значение задаёт старт. Границы следующих столбцов уточняются после каждой пары.';
  else if (ok && estimate?.tree7)
    description='Сначала определяем связи между блоками вплоть до отдельных строк и столбцов. В первом блоке '+(estimate.transposed?'строк':'столбцов')+' от '+int(estimate.lo)+' до '+int(estimate.hi)+' внутренних пар. Старты делят этот диапазон. Время полного поиска неизвестно.';
  else if (ok && estimate?.dense67)
    description='Плотный перебор 10×10 с проверкой связей между подблоками. '+int(estimate.triples)+' троек и '+int(estimate.cores)+' пятёрок. Каждый старт задаёт тройку и цепочки строк между A и B.';
  else if (ok && Math.min(a.n,a.m)>8 && estimate?.total)
    description+=' Прогресс учитывает все позиции каталога, включая пропущенные изоморфные звёзды.';
  text('estimation',description);
}
function scheduleEstimate() {
  clearTimeout(estimateTimer);
  const a=inputs(), key=++estimateId;
  estimate=null;estimateFailure=false;
  preview();controls();
  if (!validSize(a) || !online) return;
  estimateTimer=setTimeout(async()=>{
    try {
      const info=await api('/api/estimate?n='+a.n+'&m='+a.m);
      if (key!==estimateId) return;
      estimate=info;
    } catch {
      if (key!==estimateId) return;
      estimateFailure=true;
    }
    preview();controls();
  },240);
}

function drawRate(run) {
  const t = Date.now();
  if (traceId!==run.id) { rates=[]; traceId=run.id; }
  if (run.status==='running' && run.rate != null && isFinite(Number(run.rate))) {
    rates=rates.filter(([x])=>t-x<60000);
    if (!rates.length || t-rates.at(-1)[0]>800) rates.push([t, Math.max(0,Number(run.rate))]);
  }
  text('rate',run.rate == null ? '—' : decimal.format(run.rate));
  const visible = rates.length>1;
  $('trend').hidden=!visible;
  $('trend').style.display=visible ? 'block' : 'none';
  text('trendNote',visible ? 'За последние '+Math.max(1,Math.round((rates.at(-1)[0]-rates[0][0])/1000))+' с наблюдений' :
    (run.status==='running' ? 'Собираем замеры…' : 'За время работы'));
  if (!visible) return;
  const max=Math.max(1,...rates.map(([,v])=>v));
  const start=rates[0][0], span=rates.at(-1)[0]-start;
  const path=rates.map(([ts,v],i)=>(i?'L':'M')+((ts-start)/span*280).toFixed(2)+' '+(55-v/max*49).toFixed(2)).join(' ');
  $('curve').setAttribute('d',path);
  $('area').setAttribute('d',path+' L280 60 L0 60 Z');
}
// The last fraction can round to one before the final cursor is committed.
// Only a terminal status is allowed to display a full bar and 100 %.
function share(value, settled) {
  if (settled) return 1;
  if (!Number.isFinite(value)) return null;
  return Math.min(.999999999999,Math.max(0,value));
}
function percentage(ratio) {
  if (ratio==null) return '—';
  if (ratio>0 && ratio<.0001) return '< 0,01 %';
  if (ratio<1 && ratio>.9999) return '> 99,99 %';
  return decimal.format(ratio*100)+' %';
}
// Keep tiny tree shares readable without rounding a live branch to zero.
function treePercentage(value,logFraction) {
  if(value==null||value>=.0001)return percentage(value);
  let log=Number.isFinite(logFraction)?logFraction:value>0?Math.log10(value):null;
  if(log==null)return percentage(value);
  log+=2;
  let exponent=Math.floor(log),mantissa=Number((10**(log-exponent)).toFixed(2));
  if(mantissa>=10){mantissa=1;exponent++;}
  const power=String(exponent).replace(/[-0-9]/g,x=>x==='-'?'⁻':'⁰¹²³⁴⁵⁶⁷⁸⁹'[Number(x)]);
  return decimal.format(mantissa)+'·10'+power+' %';
}
let currentLazy72=false;
const pairForms=new Intl.PluralRules('ru');
function sectionName(n){
  if(currentLazy72)return n?'После '+int(n)+' '+({one:'шага',few:'шагов',many:'шагов'}[pairForms.select(n)]||'шагов'):'Вся ветвь';
  if(!n)return 'Всё распределение';
  const unit={one:'пары',few:'пар',many:'пар'}[pairForms.select(n)]||'пар';
  return 'После '+int(n)+' '+unit;
}
// Estimate only when progress across four independent observation windows is
// consistent. Initial imported prefixes and fast pruning can distort the mean.
const windows=new Map();
function estimateRemaining(run,key,record){
  const id=run.id+'#'+key;
  if(run.status!=='running'||record.status!=='running'||!record.busy||record.fraction==null){
    windows.delete(id); return '—';
  }
  const time=run.elapsed, value=record.fraction;
  let points=windows.get(id)||[];
  if(!points.length||time<points.at(-1).time||time-points.at(-1).time>20||value<points.at(-1).value) points=[];
  windows.set(id,points);
  if(!points.length||time-points.at(-1).time>=1)points.push({time,value});
  while(points.length>1&&points[1].time<time-100)points.shift();
  if(time-points[0].time<40)return 'Замер…';
  let end=points.at(-1),slopes=[];
  const span=Math.min(20,(time-points[0].time)/5);
  for(let j=points.length-2;j>=0&&slopes.length<4;j--){
    let start=points[j],dt=end.time-start.time;
    if(dt>=span){
      slopes.push((end.value-start.value)/dt);
      end=start;
    }
  }
  if(slopes.length<4)return 'Замер…';
  slopes.sort((a,b)=>a-b);
  if(slopes[0]<=0||slopes[3]>slopes[0]*8||value>=1)return '—';
  const seconds=(1-value)/((slopes[1]+slopes[2])/2);
  if(!Number.isFinite(seconds)||seconds>86400*365)return '—';
  if(seconds<60)return '< 1 мин';
  if(seconds>=3600)return remaining(Math.round(seconds/600)*600);
  return remaining(Math.round(seconds/60)*60);
}
function remaining(value) {
  if (!Number.isFinite(value) || value<0) return '—';
  if (value<1) return '< 1 с';
  const seconds=Math.floor(value), minutes=Math.floor(seconds/60);
  const hours=Math.floor(minutes/60), days=Math.floor(hours/24);
  if (days) return int(days)+' д'+(hours%24 && days<100 ? ' '+hours%24+' ч' : '');
  if (hours) return hours+' ч'+(minutes%60 ? ' '+minutes%60+' мин' : '');
  if (minutes) return minutes+' мин'+(seconds%60 ? ' '+seconds%60+' с' : '');
  return seconds+' с';
}
const trackStates={
  running:'В работе', waiting:'В очереди', done:'Готово', reused:'Из базы',
  paused:'На паузе', stopped:'Остановлена', error:'Ошибка'
};
const isClosed=t=>t.status==='done' || t.status==='reused';
let trackRun, trackLayout, trackRows=[], pendingOnly=false;

function trackRow(index,fragment,tree) {
  const row=element('tr'), extra=element('tr');
  row.className='track-row';extra.className='track-extra';extra.hidden=true;
  extra.id='trackInfo'+index;
  const first=element('td'), toggle=element('button'), label=element('span'), arrow=element('i');
  arrow.append(icon('chevron'));
  toggle.type='button';
  toggle.setAttribute('aria-controls',extra.id);
  toggle.setAttribute('aria-expanded','false');
  toggle.append(arrow,label);first.append(toggle);
  const stateCell=element('td'), state=element('span');
  state.className='badge';stateCell.append(state);
  const progressCell=element('td'), meter=element('div');
  meter.className='track-meter';
  const bar=element('progress'),pct=element('span');
  bar.max=1;meter.append(bar,pct);progressCell.append(meter);
  const scope=element('div');
  scope.className='section-name';scope.hidden=!tree;
  progressCell.append(scope);
  row.append(first,stateCell,progressCell);
  const metrics=[];
  for(const name of [tree?'Вся ветвь':'Готово частей','Воркеры','Проверки','Осталось ≈']){
    const td=element('td'), value=element('span');
    const caption=element('small',name);
    caption.setAttribute('aria-hidden','true');
    td.append(caption,value);row.append(td);metrics.push(value);
  }
  const whole=element('progress');
  if(tree){
    whole.max=1;whole.className='branch-share';
    metrics[0].parentNode.append(whole);
  }
  const detail=element('td'), data=element('dl');
  detail.colSpan=7;detail.append(data);extra.append(detail);
  const values=[];
  for(const name of ['Старты','Максимальная глубина','Проверок/с','Источник',...(tree?['Готово частей']:[])]){
    const item=element('div'), value=element('dd');
    item.append(element('dt',name),value);data.append(item);values.push(value);
  }
  toggle.onclick=()=>{
    extra.hidden=!extra.hidden;
    toggle.setAttribute('aria-expanded',String(!extra.hidden));
  };
  row.onclick=e=>{ if (!toggle.contains(e.target)) toggle.click(); };
  fragment.append(row,extra);
  const set=(node,text)=>{if(node.textContent!==text) node.textContent=text;};
  return (track,visible)=>{
    row.hidden=!visible;
    extra.hidden=!visible || toggle.getAttribute('aria-expanded')!=='true';
    if (!visible) return;
    const closed=isClosed(track), ratio=share(track.fraction,closed);
    const name=track.label || '№ '+int(track.first);
    set(label,name);
    toggle.setAttribute('aria-label','Ветвь '+name+', подробности');
    state.dataset.status=track.status;
    set(state,trackStates[track.status] || '—');
    const parts=int(track.partsDone)+' / '+int(track.partsTotal);
    const section=tree&&!closed&&track.section;
    const here=tree?(section?share(section.fraction,false):null):ratio;
    meter.hidden=tree&&!section;
    if(tree){
      const label=section?sectionName(section.prefix):closed?'Готово':track.status==='waiting'?'—':currentLazy72?'Поиск':'Выбор связей';
      set(scope,label);
      bar.setAttribute('aria-label','Участок ветви '+name+'. '+label);
      const full=treePercentage(ratio,track.logFraction);
      set(metrics[0],full);
      set(values[4],parts);
      whole.value=ratio??0;
      whole.setAttribute('aria-label','Вся ветвь '+name);
      whole.setAttribute('aria-valuetext',full);
    }else{
      bar.setAttribute('aria-label','Ветвь '+name);
      set(metrics[0],parts);
    }
    bar.setAttribute('aria-valuetext',percentage(here));
    bar.value=here??0;
    set(pct,percentage(here));
    set(metrics[1],int(track.busy));
    metrics[1].classList.toggle('accent',track.busy>0);
    set(metrics[2],int(track.tests));
    set(metrics[3],closed ? '—' : estimateRemaining(selected(),index,track));
    const group=track.last!=null && String(track.last)!==String(track.first);
    const range=int(track.first)+(group ? ' – '+int(track.last) : '');
    const roots=group && track.rootsTotal!=null ? ' · Готово '+int(track.rootsDone)+' из '+int(track.rootsTotal) : '';
    set(values[0],range+roots);
    set(values[1],int(track.depth));
    set(values[2],Number.isFinite(track.rate) ? decimal.format(track.rate) : '—');
    set(values[3],(track.source || '—')+(group && track.reused ? ' · Стартов '+int(track.reused) : ''));
  };
}
function branches(run) {
  const tracks=run?.tracks;
  if(run){
    text('branchBusy',int(run.busy)+' / '+int(run.workers));
    text('branchTests',int(run.tests));
    text('branchSpeed',Number.isFinite(run.recentRate) ? int(Math.round(run.recentRate)) : int(Math.round(run.rate||0)));
  }
  $('branches').hidden=!Array.isArray(tracks) || !tracks.length;
  if ($('branches').hidden) return;
  if (trackRun!==run.id) {
    trackRun=run.id; trackLayout=null; pendingOnly=false;
    $('branchScroll').scrollTop=0;
  }
  // Update existing cells during polling to retain keyboard focus and disclosures.
  currentLazy72=!!run.lazy72;
  const tree=!!run.links71||!!run.lazy72&&tracks.every(t=>t.first===t.last);
  const layout=JSON.stringify([tree,tracks.map(t=>[t.first,t.last])]);
  if (trackLayout!==layout) {
    const table=$('trackRows').closest('table');
    table.classList.toggle('tree-sections',tree);
    table.setAttribute('aria-describedby',tree?'sectionHelp':'trackHelp');
    $('trackHelp').hidden=tree;
    $('sectionHelp').hidden=!tree;
    text('progressColumn',tree?'Текущий участок':'Прогресс');
    text('fractionColumn',tree?'Вся ветвь':'Готово частей');
    const frag=document.createDocumentFragment();
    trackRows=tracks.map((_,i)=>trackRow(i,frag,tree));
    $('trackRows').replaceChildren(frag);
    trackLayout=layout;
  }
  const closed=tracks.filter(isClosed).length;
  const running=tracks.filter(t=>t.status==='running').length;
  text('branchSize',dim(run));
  const grouped=tracks.some(t=>t.last!=null && String(t.last)!==String(t.first));
  text('branchCount',(grouped ? 'Групп в работе ' : 'В работе ')+int(running)+' · Готово '+int(closed)+' из '+int(tracks.length));
  $('pending').hidden=!closed || closed===tracks.length;
  if ($('pending').hidden) pendingOnly=false;
  $('pending').setAttribute('aria-pressed',String(pendingOnly));
  text('pending',pendingOnly ? 'Показать все' : 'Скрыть готовые');
  tracks.forEach((t,i)=>trackRows[i](t,!pendingOnly || !isClosed(t)));
  const open=tracks.filter(t=>!isClosed(t));
  let note='';
  if (run.legacyTests>0) {
    note='До обновления выполнено проверок — '+int(run.legacyTests)+'. Они включены в общий итог без разбивки по ветвям.';
  } else if (closed && open.length && run.tests>0 && run.total===run.generated) {
    const work=open.reduce((s,t)=>s+(t.tests||0),0);
    note='На незавершённые '+(grouped?'группы':'ветви')+' приходится '+percentage(work/run.tests)+' всех выполненных проверок.';
  }
  message('legacyTests',note);
}
$('toControl').onclick=()=>document.querySelector('.monitor').scrollIntoView({block:'start'});
$('pending').onclick=()=>{
  pendingOnly=!pendingOnly;
  branches(selected());
  $('branchScroll').scrollTop=0;
};
// Count only committed batches. The weighted tree can stay at the same
// rounded percentage for hours even when many subtrees are discharged.
let observationId, samplesOfWork=[];
function recentWork(run) {
  const t=run.elapsed, tests=run.tests, cuts=run.stats?.byTail||0;
  const last=samplesOfWork.at(-1);
  if (run.status!=='running'||run.id!==observationId||
      (last&&(t<last.t||t-last.t>20||tests<last.tests||cuts<last.cuts))) samplesOfWork=[];
  observationId=run.id;
  if (run.status!=='running'||!Number.isFinite(t)||!Number.isFinite(tests)) return '';
  if (!samplesOfWork.length||t-last.t>=1) samplesOfWork.push({t,tests,cuts});
  while (samplesOfWork.length>1&&t-samplesOfWork[0].t>60) samplesOfWork.shift();
  const first=samplesOfWork[0], seconds=Math.round(t-first.t);
  if (seconds<3) return '';
  let msg='За '+int(seconds)+' с учтено проверок — '+int(tests-first.tests)+'.';
  if (cuts>first.cuts) msg+=' По свободным парам отсечено поддеревьев — '+int(cuts-first.cuts)+'.';
  return msg+' ';
}
function progress(run) {
  const total=run.total, count=run.done || 0;
  const complete=['excluded','open'].includes(run.status);
  const known=Number(total)>0;
  const weighted='fraction' in run;
  const ratio=share(weighted ? run.fraction : known ? count/total : null,complete);
  const noStarts=complete && (total===0 || total==='0');
  const estimate=weighted && !complete;
  const rendered=noStarts ? 'Готово' : (run.links71||run.lazy72) ? treePercentage(ratio,run.logFraction) : percentage(ratio);
  $('overallLabel').hidden=!estimate;
  text('percent',rendered);
  if (ratio===null) $('progress').removeAttribute('value');
  else $('progress').value=ratio;
  $('progress').setAttribute('aria-valuetext',rendered);
  $('progress').setAttribute('aria-label',weighted ? 'Общий прогресс с учётом частей' : 'Доля завершённых стартовых задач');
  text('progressLabel',noStarts ? 'Стартовых задач' : known ? 'Завершено стартов' : 'Завершено / создано');
  text('fraction',noStarts ? '0' : int(count)+' / '+int(known ? total : run.generated ?? count));
  let note=weighted ? 'Варианты в дереве получают равный вес. По проценту нельзя судить об оставшемся времени.' :
    'Доля завершённых стартовых задач. Их трудоёмкость различается.';
  if (complete) note=noStarts ? 'Размер исключён до перебора стартовых задач.' : 'Перебор завершён.';
  else if (run.status==='preparing') note='Идёт подготовка стартовых задач.';
  else if (!known) note='Общее число стартов пока неизвестно.';
  if(run.tree7&&!complete&&run.stats?.pairTests)
    note='Максимальная глубина '+int(run.stats.maxDepth)+' из '+int(run.n*run.m/2)+' пар. Доля пройденных диапазонов не определяет оставшееся время.';
  if(run.links71&&!complete&&run.stats?.pairTests)
    note='Пройдена доля дерева с учётом блоков, связей и пар. Максимальная глубина '+int(run.stats.maxDepth)+' из '+int(run.n*run.m/2)+' пар.';
  if(run.lazy72&&!complete){
    note='Достигнуто '+int(run.stats?.maxDepth||0)+' из '+int(run.n*run.m/2)+' пар. Процент показывает долю дерева. Время на разные ветви может отличаться в тысячи раз.';
    const roots=[...new Set(run.workingRoots||[])];
    const st=run.stats||{},proofs=(st.byEquations73||0)+(st.byForest73||0)+(st.byBlocks73||0);
    note='Полностью закрыто ветвей '+int(count)+' из '+int(total)+'. '+
      (roots.length?'Сейчас в работе № '+roots.map(int).join(', ')+'. ':'')+
      (st.checks73?'Дополнительных отсечений '+int(proofs)+', из них по связям блоков '+int(st.byBlocks73||0)+'. ':'')+
      'Процент показывает долю дерева. Время на разные ветви может отличаться в тысячи раз.';
    if(run.import72)note+=' Из 6.7.1 перенесено '+int(run.import72.closed)+' закрытых ветвей.';
  }
  if (run.transposed) note+=' Для поиска строки и столбцы поменяны местами.';
  text('progressDetail',recentWork(run)+note);
  $('etaMetric').hidden=!estimate || run.status!=='running';
  $('recentMetric').hidden=!estimate || run.status!=='running';
  text('eta',estimateRemaining(run,'sum',run));
  text('recentRate',Number.isFinite(run.recentRate) ? decimal.format(run.recentRate) : '—');
  const reuse=run.reuse;
  const saved=[];
  if (reuse?.roots) saved.push('Целых стартовых ветвей исключено по предыдущим результатам — '+int(reuse.roots)+'.');
  if (reuse?.hits) saved.push('Проверок из базы — '+int(reuse.hits)+', из расчётов других размеров — '+int(reuse.cross)+'.');
  message('reuseHint',saved.join(' '));
  text('tests',int(run.tests));text('duration',duration(run.elapsed));
  text('activeWorkers',int(run.busy || 0)+' / '+int(run.workers));
  text('openCount',int(run.open));
  drawRate(run);
}
function details(run) {
  const rows=[
    ['Начало',stamp(run.createdAt)],['Последнее сохранение',stamp(run.updatedAt)],
    ['Стартов создано',int(run.generated)],run.frontier72?['Пересечение столбцов',run.denseKey||'—']:run.tree7?['Диапазон внутренних пар',run.denseKey||'—']:run.dense67?['Плотная ветвь', run.denseKey||'—']:['Стартов до симметрий строк',int(run.ordered)]
  ];
  if(run.treeProfile){
    const t=run.treeProfile;
    rows.push(['Через границу половин строк',int(run.transposed?t.columnCut:t.rowCut)],
      ['Через границу половин столбцов',int(run.transposed?t.rowCut:t.columnCut)],
      ['Через обе границы',int(t.both)]);
    if(t.rowLinks&&t.columnLinks){
      const add=(axis,values)=>{
        for(let i=0;i<values.length;i++){
          const src='A'+(i?'₂':'₁'),dst=values[i].length===2?'B₁ / B₂':'B';
          rows.push([axis+' · '+src+' → '+dst,values[i].map(int).join(' / ')]);
        }
      };
      add('Столбцы',run.transposed?t.rowLinks:t.columnLinks);
      add('Строки',run.transposed?t.columnLinks:t.rowLinks);
    }
  }
  if(run.imported){
    rows.push(['Снимок Turbo '+(run.imported.label||'4.4'),stamp(run.imported.at)],['Проверок до переноса',int(run.imported.tests)],
      ['Проверок после переноса',int(run.tests-run.imported.tests)]);
  }
  const stats=run.stats||{};
  for (const [key,label] of Object.entries({
    linkSteps:'Распределений связей между блоками',linkDead:'Невозможных распределений',
    linkMatrices:'Полных наборов связей по обеим осям',
    resumedStack:'Продолжений из памяти потока',profileSteps:'Шагов построения блоков',profiles:'Профилей с заданными квотами',pairTests:'Проб конкретных пар',
    skippedLabels:'Пропущено позиций в насыщенных блоках',byQuota:'Пропущено диапазонов по совместной квоте',
    byTwin:'Пропущено позиций в симметричных блоках',byTreeGroup:'Отсечений по системе уравнений',
    byWindow:'Противоречий в локальных наборах пар',byCycle:'Отсечений по циклам сдвига',byShiftClass:'Отсечений по равным сдвигам',
    profileHits:'Повторных расчётов границ с готовым ответом',learnedBlocks:'Сохранено невозможных разбиений',blockHits:'Повторных запретов на разбиение',
    byCosets72:'Отсечено по двум смежным классам',byCoreParity:'Лишние непарные в столбцах',byTailOrder:'Отсечено по порядку партнёров',reserved72:'Отложено выборов строки',
    byCoreBound:'Отсечено по максимуму связей',closedColumns72:'Завершено вариантов столбца',pathSteps72:'Варианты цепочек',
    maxColumn72:'Максимум затронутых столбцов',byFree72:'Нет пары во внешнем столбце',freeChecks72:'Проверки внешних клеток',
    byRowGraph:'Отсечено по плотности строк',supportProbes:'Проб внешнего партнёра',
    supportHits:'Ответов из кэша внешних пар',bySupport:'Отсечено по невозможности внешних пар',
    byDenseGraph:'Отсечено по плотности',byDenseGroup:'Алгебраические отсечения плотного обхода',
    densePathCuts:'Отсечения по симметрии цепочек',denseFour:'Переходы к четвёрке',denseFive:'Переходы к пятёрке',
    denseTail:'Пробы после пятёрки',denseUnknown:'Пробы без ответа группового фильтра',
    byStart:'Пропущено изоморфных звёзд',bySibling:'Отсечено перестановками свободных листьев',
    isoChecks:'Вычислений орбит ходов',byIso:'Дополнительно отсечено по орбитам ходов',
    byJoint:'Стартовых ветвей закрыто совместным перебором',jointNodes:'Узлов совместного перебора',
    jointProbes:'Групповых проверок в совместном переборе',jointStopped:'Прерванных попыток',
    proposed65:'Локальных запретов выведено для опор',synthHits65:'Применений локальных запретов',
    learned65:'Записей доказанных пар уравнений в память воркера',bankHits65:'Совпадений с доказанными парами',
    otherStar65:'Из них из предыдущих стартовых ветвей',renamed65:'Совпадений после смены обозначений',
    otherRenamed65:'Смена обозначений при переносе между ветвями',
    gapRoots65:'Начальных ветвей закрыто по профилям цепочек',gapHits65:'Отсечений по профилям цепочек',
    byRetry:'Исключено при смене координат',byMap:'Отсечения по структуре диаграммы',
    byAlias:'Из них по равным произведениям',byShift:'По циклическим сдвигам',
    byPacking:'Не хватает новых столбцов',packingChecks:'Проверок числа столбцов',
    packingProbes:'Дополнительных проверок для столбцов',packingHits:'Повторов в проверке столбцов',
    overlapRules:'Дополнительных уравнений со сдвигами',directTrials:'Прямых проверок смежных классов',directProofs:'Прямых доказательств невозможности пары',
    earlyHits:'Систем найдено до групповой проверки',coldHits:'Из постоянного хранилища',
    subsetHits:'По общему подмножеству уравнений',trialHits:'Применений коротких правил в ядре',
    sampled:'Дорогих проверок предложено для запоминания',
    denseOffers:'Отобрано конфликтов для проверки',denseLong:'Из них с глубины больше 18 пар',
    denseQueued:'Передано на фоновое сокращение',denseRecent:'Совпадений с недавними запретами на пары',
    denseSystems:'Отсечений по известным системам',denseLessons:'Отсечений по коротким правилам',
    denseExported:'Систем направлено на проверку',
    learnedRules:'Новых запретов на наборы пар',portableRules:'Из них без ограничения на число строк',
    removedPairs:'Исключено лишних пар из запретов',ruleProofs:'Проверок при поиске запретов',
    ruleArchive:'Впервые доказано при совпадении с архивом v4',
    ruleChecks:'Сопоставлений наборов пар',byRule:'Отсечений по выученным наборам пар',
    checks74:'Проверок хода по индексу запретов',hits74:'Отсечений по индексу запретов',
    last74:'Из них при быстрой проверке хода',
    ruleJumps:'Переходов к более раннему противоречию',
    ruleSubsets:'Запретов по части уравнений',ruleEquations:'Ранних отказов по уравнениям',
    ruleOverlaps:'Противоречий по двум уравнениям',
    byTail:'По несовместимости свободных пар',tailChecks:'Проверок свободных пар',
    tailProbes:'Дополнительных групповых проверок',tailHits:'Повторов в кэше свободных пар',
    byModulo:'По сопряжению степеней',byOriginal:'В исходных координатах',
    byExtra:'При замене образующих',byRevisit:'При повторной проверке предков',
    shortcut:'Продолжений из готовых координат',rechecked:'Повторных проверок предков',byPair:'Отклонено пар',solvable:'Отсечения по разрешимости',
    collision:'Совпадения координат',failed:'Отсечения по таблице',dead:'Тупиковые ветви'
  })) if(stats[key]!=null) rows.push([label,int(stats[key])]);
  const ex=run.experience;
  if(ex)rows.push(['Применений общей базы за расчёт',int(ex.uses)],['Из других размеров за расчёт',int(ex.across)],
    ['Проверок общих условий',int(ex.attempts)],['Новых обобщений',int(ex.general)],
    ['Применений обобщений',int(ex.generalHits)],['Сумма оценок стоимости доказательств, мс',decimal.format((ex.weight||0)/1000)]);
  const reuse=run.reuse;
  if (reuse) {
    if (reuse.rules!=null) rows.push(['Запретов на пары в общей базе',int(reuse.rules)],
      ['Добавлено в базу за расчёт',int(reuse.rulesSaved||0)]);
    if (reuse.divisor) rows.push(['Исключено по делимости',reuse.divisor]);
    if (reuse.roots) {
      rows.push(['Исключено стартовых ветвей по базе',int(reuse.roots)]);
      const sources=Object.entries(reuse.rootSources || {});
      if (sources.length) rows.push(['Источники для целых ветвей',sources.map(([s,c])=>s+' · '+int(c)).join(', ')]);
    }
    rows.push(['Повторных проверок по базе',int(reuse.hits)],['Из других размеров',int(reuse.cross)],
      ['По переименованиям и расширениям',int(reuse.derived)],['Пропущено повторов без вывода',int(reuse.avoided)],
      ['Сохранено новых систем',int(reuse.saved)],['Записей из архива',int(reuse.seed)],
      ['Всего систем в базе',int(reuse.size)]);
    if (reuse.from?.length) rows.push(['Источники повторных проверок',reuse.from.map(r=>r.source+' · '+int(r.count)).join(', ')]);
  }
  const frag=document.createDocumentFragment();
  for (const [label,value] of rows){
    const block=element('div');
    block.append(element('dt',label),element('dd',value));frag.append(block);
  }
  $('details').replaceChildren(frag);
}
function diagram(run) {
  const choices=$('sample');
  const samples=run.samples||[];
  const preview=run.preview||[];
  const key=run.id+'|'+samples.length+'|'+(preview.length>0);
  if (choices.dataset.key!==key) {
    const old=choices.dataset.run===String(run.id)?choices.value:null;
    const values=samples.map((_,i)=>new Option('Спаривание № '+(i+1),String(i)));
    if (preview.length) values.push(new Option('Последний префикс','prefix'));
    choices.replaceChildren(...values);
    if (old!==null && values.some(x=>x.value===old)) choices.value=old;
    choices.hidden=values.length<2;
    choices.dataset.key=key;
    choices.dataset.run=run.id;
  }
  const isPrefix = !samples.length || choices.value==='prefix';
  const pairs = isPrefix ? preview : samples[Number(choices.value)];
  $('liveMatrix').parentNode.hidden=!pairs?.length;
  if (!pairs?.length) {
    text('diagramTitle','Нет сохранённого спаривания');
    text('pairHint','Здесь появятся префикс текущей ветви или открытые спаривания, если они сохранены.');
    return;
  }
  text('diagramTitle',(isPrefix ? (run.tree7?'Фрагмент ветви':'Последний префикс') : 'Открытое спаривание')+' · '+int(pairs.length)+' из '+int(run.n*run.m/2)+' пар');
  matrix('liveMatrix',run.n,run.m,pairs);
}
function switchTab(name) {
  tab=name;
  for (const button of $$('[data-tab]')) {
    const on=button.dataset.tab===name;
    button.setAttribute('aria-pressed',String(on));
    $(button.dataset.tab).hidden=!on;
  }
  const run=selected();
  if (!run) return;
  if (tab==='diagram') diagram(run);
  if (tab==='details') details(run);
}
function paintRun() {
  const run=selected();
  branches(run);
  $('draft').hidden=!!run;
  for (const id of ['live','runSub','commands']) $(id).hidden=!run;
  if (!run) { preview();return; }
  text('size',dim(run));badge($('status'),run.status);
  text('runMeta',(run.frontier72?'По столбцам с проверкой блоков · ':run.lazy72?'Плотная пятёрка и разбиение оставшихся связей · ':run.links71?'Иерархия связей · ':run.tree7?'Деревья строк и столбцов · ':run.dense67?'Плотный обход · ':'')+'Начало '+stamp(run.createdAt)+' · Лимит воркеров '+int(run.workers)+' · Создано стартов '+int(run.generated??run.total));
  $('download').href='/api/export?id='+encodeURIComponent(run.id);
  $('download').download='kaplansky_'+run.n+'x'+run.m+'_'+run.id+'.json';
  let reason=run.reason || '';
  if (!reason) reason=({
    excluded:'Все варианты исключены в рамках применённых проверок.',
    open:'Остались открытые спаривания. Их ещё нужно проверить на реализуемость в группе без кручения.',
    error:'Вычисление прервано из-за ошибки.',
    incompatible:'Сохранение создано другой версией решателя. Можно скачать его данные или начать новый расчёт.',
    paused:'Прогресс сохранён. Для продолжения можно изменить число воркеров.',
    stopped:'Перебор остановлен. Продолжить можно с сохранённого места.',
    stopping:'Завершаем текущую работу и сохраняем результаты…',
    pausing:'Сохраняем состояние перед паузой…'
  })[run.status]||'';
  const tone=run.status==='error'?'error':run.status==='excluded'?'success':['open','incompatible'].includes(run.status)?'warn':'';
  message('notice',[hint,run.memoryNote,reason].filter(Boolean).join('\n'),tone);
  progress(run);
}
function historyTable() {
  const runs=state?.runs || [];
  const count=expanded ? runs.length : 6;
  text('runCount',runs.length);
  $('showAll').hidden=runs.length<=6;
  text('showAll',expanded ? 'Свернуть' : 'Показать все');
  $('emptyHistory').hidden=!!runs.length;
  text('emptyHistory','Пока нет запусков. Выберите размер диаграммы и запустите перебор.');
  $('table').hidden=!runs.length;
  const key=JSON.stringify([selected()?.id,runs.slice(0,count).map(r=>[r.id,r.n,r.m,r.status,r.done,r.total,r.tests,Math.floor(r.elapsed)])]);
  if (key===lastHistory) return;
  lastHistory=key;
  const focus=document.activeElement?.closest?.('#historyRows tr')?.dataset.id;
  const frag=document.createDocumentFragment();
  let restore;
  for (const r of runs.slice(0,count)) {
    const tr=element('tr');tr.dataset.id=r.id;
    const active=selected()?.id===r.id;
    tr.classList.toggle('selected',active);
    const title=element('button',dim(r));
    title.type='button';
    title.setAttribute('aria-label','Выбрать '+dim(r)+', '+stamp(r.createdAt));
    title.setAttribute('aria-pressed',String(active));
    const a=element('td'),b=element('td');
    const status=element('span');status.className='badge';badge(status,r.status);
    a.append(title);b.append(status);
    const link=element('i');link.append(icon('chevron'));
    const end=element('td');end.append(link);
    if(focus===String(r.id)) restore=title;
    tr.append(a,b,element('td',stamp(r.createdAt)),element('td',r.total===0 ? '0' : int(r.done)+' / '+int(r.total)),
      element('td',int(r.tests)),element('td',duration(r.elapsed)),end);
    frag.append(tr);
  }
  $('historyRows').replaceChildren(frag);
  if (restore) restore.focus({preventScroll:true});
}

function setConnected(on,data) {
  online=on;
  $('online').dataset.online=String(on);
  text('online',on?'На связи':'Нет связи');
  message('offline',on?'':data+' Повторяем подключение автоматически. На экране последние полученные данные.');
  if (on) text('updated','Обновлено в '+time.format(new Date()));
}
function apply(next, sync=false) {
  const reconnect=!online;
  const first=!state;
  const before=state?.run?.id;
  const previousMin=state?.reduction?.requested;
  if(state?.cycles?.run&&!state.cycles.run.result&&state.token!==next.token)
    message('error','Сервер перезапущен. Прежний поиск по циклам не возобновляется, результат неизвестен.');
  state=next;
  const min=next.reduction;
  $('reduceControl').hidden=!min?.max;
  $('minPanel').hidden=!min?.max;
  if(min?.max){
    $('minWorkers').max=min.max;
    if(first||sync||previousMin!==min.requested&&document.activeElement!==$('minWorkers'))$('minWorkers').value=min.requested;
    const mode={off:'Фон выключен',idle:'Ожидание работы',scan:'Сокращение базы',archive:'Проверка архива v4',
      coverage:'Поиск покрытых правил',pending:'Разбор конфликтов',memory:'Ожидание свободной памяти',error:'Проверка приостановлена'};
    text('minStatus',(mode[min.state]||'Подготовка')+' · Потоков '+int(min.workers)+' из '+int(min.requested)+(min.error?' · '+min.error:''));
    text('minChecked',int(min.inspected));
    text('minRemoved',int(min.removed));
    text('minHidden',int(min.covered+min.archived));
    text('minAdded',int(min.discovered));
    text('minPending',int(min.pending));
    text('minProgress','До конца первого просмотра новых записей — '+int(min.remaining)+
      '. Проверок покрытия — '+int(min.checked)+'. Активных записей в базе — '+int(next.knowledge.systems+next.knowledge.pairs-min.covered)+'.'+
      (min.archiveSize?' Архив v4 — '+int(min.archive)+' из '+int(min.archiveSize)+'. Полных проходов — '+int(min.archiveRounds||0)+'.':''));
  }
  const bank=next.knowledge;
  $('memoryCard').hidden=!bank;
  if(bank){
    text('factTotal',int(bank.systems));
    text('factPairs',int(bank.pairs));
    text('factGeneral',int(bank.general));
    text('factUses',int(bank.uses));
    text('factAcross',int(bank.across));
    const ram=bank.ram;
    const readInfo=ram?.sqlSearch==null?'':' С начала запуска потоки поиска обратились к SQLite за правилами '+int(ram.sqlSearch)+
      ' раз, фоновые потоки при проверке покрытия — '+int(ram.sqlCoverage)+'.';
    text('ramInfo',(ram?.full
      ? 'Общий индекс занимает '+(ram.bytes/1048576).toLocaleString('ru-RU',{maximumFractionDigits:2})+' МиБ. '+
        'В поиске '+int(ram.records)+' записей'+(ram.liveBytes==null?'.':
        ' на '+(ram.liveBytes/1048576).toLocaleString('ru-RU',{maximumFractionDigits:2})+' МиБ. '+
        'С начала запуска выведено из индекса '+int(ram.pagesRetired)+' страниц по '+(ram.pageBytes/1048576)+' МиБ. '+
        (ram.compacting?'Идёт уплотнение. ':'')+'Память освобождается после завершения чтения и сборки мусора.')
      : 'Полный индекс доступен на диске. Частые правила остаются в памяти.')+readInfo);
    const ix=next.index74, applied=next.run?.stats;
    const indexInfo=ix ? (ix.ready?'Индекс запретов собран. ':'Собирается индекс запретов. ')+
      'Различных шаблонов для этого размера — '+int(ix.paths)+'. Отсечений по индексу в расчёте — '+
      int(applied?.hits74||0)+', из них при быстрой проверке хода — '+int(applied?.last74||0)+'. ' : '';
    text('factHelp',indexInfo+(next.run?.dense67?(next.denseLearning?
      'В плотном переборе включены обучение и общая база. ':'Плотный перебор работает без обучения. '):'')+
      (bank.archive?'Отдельно доступно '+int(bank.archive)+' шаблонов из архива v4. ':'')+
      'Обобщения входят в число сохранённых правил. Применений обобщений — '+int(bank.generalHits)+'.');
  }
  setConnected(true);
  message('warning',state.warning);
  if (before!==state.run?.id) { tab='summary'; if(!sync) hint=''; }
  if (first) {
    if (!state.activeId && ['excluded','open'].includes(state.run?.status)) inDraft=true;
    for(const button of $$('[data-size]')){
      const [n,m]=button.dataset.size.split(',').map(Number);
      button.hidden=!validSize({n,m});
    }
    $('n').max=limits().maxSide;
    $('m').max=limits().maxSide;
    $('workers').max=limits().maxWorkers;
    $('workers').value=limits().defaultWorkers || 1;
    text('cpuLimit','Доступно до '+int(limits().maxWorkers));
  }
  if ((sync || first) && state.run && !inDraft) {
    $('n').value=state.run.n;
    $('m').value=state.run.m;
    $('workers').value=Math.min(limits().maxWorkers,state.run.workers ?? limits().defaultWorkers);
  }
  if (reconnect || sync) scheduleEstimate();
  controls();paintRun();switchTab(tab);historyTable();
}
async function api(url,data) {
  const controller=new AbortController();
  const timer=setTimeout(()=>controller.abort(),data ? 40000 : 18000);
  try {
    const options={cache:'no-store',signal:controller.signal};
    if (data) Object.assign(options,{method:'POST',headers:{'Content-Type':'application/json','X-Run-Token':state.token},body:JSON.stringify(data)});
    const res=await fetch(url,options);
    const reply=await res.json();
    if (!res.ok||reply?.error) {const error=new Error(reply?.error || 'Ошибка сервера '+res.status);error.server=true;throw error;}
    return reply;
  } catch(e) {
    if (e.server) throw e;
    throw new Error(e.name==='AbortError' ? 'Сервер долго не отвечает.' : 'Нет связи с сервером перебора.');
  } finally {clearTimeout(timer);}
}
function schedulePoll() {
  clearTimeout(pollTimer);
  if (!document.hidden && !sending) pollTimer=setTimeout(refresh, state?.cycles?.run&&!state.cycles.run.result&&online ? 1000 : !online || state?.activeId ? 2000 : 5000);
}
async function refresh() {
  if(sending) return;
  const key=++refreshId;
  clearTimeout(pollTimer);
  $('refresh').disabled=true;
  try {
    const next=await api('/api/state'+(picked ? '?id='+encodeURIComponent(picked) : ''));
    if(key!==refreshId) return;
    apply(next);
  } catch (e) {
    if(key!==refreshId) return;
    if(e.server && picked) {picked=null;message('error',e.message);}
    else setConnected(false,e.message);
  } finally {
    if (key===refreshId) {$('refresh').disabled=false;controls();schedulePoll();}
  }
}
function centerMonitor() {
  const monitor=$('branches').hidden ? document.querySelector('.monitor') : $('branches');
  if (monitor.getBoundingClientRect().top<0 || monitor.getBoundingClientRect().top>window.innerHeight*.36)
    monitor.scrollIntoView({block:'start'});
}
async function choose(id) {
  if(sending) return;
  const key=++refreshId;
  clearTimeout(pollTimer);message('error','');
  $('refresh').disabled=true;
  try {
    const next=await api('/api/state?id='+encodeURIComponent(id));
    if(key!==refreshId) return;
    picked=id;inDraft=false;hint='';tab='summary';apply(next,true);centerMonitor();
  } catch(e) {
    if(key!==refreshId) return;
    message('error',e.message);
  } finally {
    if (key===refreshId) {$('refresh').disabled=false;controls();schedulePoll();}
  }
}
async function action(name,id=null) {
  if (!online || sending) return;
  const a=inputs();
  if (name==='start' && (!validSize(a) || !validWorkers(a))) return;
  if (name==='resume' && !validWorkers(a)) return;
  const payload = name==='cycles' ? {n:a.n,m:a.m,workers:a.workers} : name==='start' ? a : name==='resume' ? {id, workers:a.workers,minWorkers:a.minWorkers} : name==='reduce' ? {id,minWorkers:a.minWorkers} : {id};
  sending=true;refreshId++;
  clearTimeout(pollTimer);message('error','');hint='';controls();
  try {
    const next=await api('/api/'+name,payload);
    if(name==='cycles'||name==='cycles-cancel'){state.cycles=next;return;}
    if(name==='reduce'){apply(next);$('minWorkers').value=next.reduction.requested;return;}
    inDraft=false;picked=next.run?.id || null;
    hint=typeof next.reused==='string' ? next.reused : '';
    tab='summary';apply(next,true);centerMonitor();
  } catch(e) {
    if (e.server) message('error',e.message);
    else setConnected(false,e.message+' Команда могла выполниться. Проверьте статус после подключения.');
  } finally {
    sending=false;$('refresh').disabled=false;controls();schedulePoll();
  }
}
function edit() {
  hint='';message('error','');
  if (!state?.activeId && !inDraft) {inDraft=true;paintRun();historyTable();}
  scheduleEstimate();
}
for (const name of ['n','m']) $(name).addEventListener('input',edit);
$('workers').addEventListener('input',controls);
$('minWorkers').addEventListener('input',controls);
$('minApply').onclick=()=>{if(validMin(inputs()))action('reduce',state?.run?.id);};
$('more').onclick=()=>{$('workers').stepUp();controls();};
$('less').onclick=()=>{$('workers').stepDown();controls();};
$('swap').onclick=()=>{[$('n').value,$('m').value]=[$('m').value,$('n').value];edit();};
for(const b of $$('[data-size]')) b.onclick=()=>{
  const [n,m]=b.dataset.size.split(',');
  $('n').value=n;$('m').value=m;edit();
};
$('cycleStart').onclick=()=>action('cycles');
$('cycleCancel').onclick=()=>action('cycles-cancel',state.cycles.run.id);
$('form').onsubmit=e=>{e.preventDefault();action('start');};
$('refresh').onclick=refresh;
$('help').onclick=()=>$('guide').showModal();
$('current').onclick=()=>choose(state.activeId);
$('previewButton').onclick=()=>{
  inDraft=true;hint='';paintRun();controls();historyTable();
  $('n').focus({preventScroll:false});$('n').select();
};
$('historyRows').addEventListener('click',e=>{
  const id=e.target.closest('tr')?.dataset.id;
  if(id) choose(id);
});
$('showAll').onclick=()=>{expanded=!expanded;historyTable();};
$('sample').onchange=()=>{if(selected())diagram(selected());};
$$('[data-tab]').forEach(b=>b.onclick=()=>switchTab(b.dataset.tab));
$$('[data-close]').forEach(b=>b.onclick=()=>b.closest('dialog').close());
$$('[data-action]').forEach(b=>b.onclick=()=>{
  const run=selected();if(!run)return;
  if(b.dataset.action==='stop'){
    pendingStop=run.id;
    text('stopText','Запуск '+dim(run)+' будет остановлен. Позже его можно продолжить из истории с сохранённого места.');
    $('stopDialog').showModal();
  } else action(b.dataset.action,run.id);
});
$('confirmStop').onclick=()=>{
  $('stopDialog').close();
  if (pendingStop && pendingStop===selected()?.id) action('stop',pendingStop);
};
document.addEventListener('visibilitychange',()=>{
  if (document.hidden) clearTimeout(pollTimer);
  else refresh();
});
preview();
refresh();
