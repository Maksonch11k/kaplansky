<!doctype html>
<html lang="ru"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'">
<title>Turbo 6.5 Lab · Что даёт обучение</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#0b141f;color:#e3edf6;font:16px/1.48 'Segoe UI',system-ui,sans-serif;font-variant-numeric:tabular-nums}main{max-width:1120px;margin:auto;padding:40px 30px 64px}header,.row,.keys{display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap}.label{font-size:13px;font-weight:650;letter-spacing:1.6px;text-transform:uppercase;color:#59dfc9}h1{font-size:clamp(28px,4vw,47px);letter-spacing:-.03em;line-height:1.1;margin:.36em 0}h2{font-size:22px;margin:0 0 10px}p{margin:9px 0;max-width:950px;color:#b5c5d6}section{border-top:1px solid #344558;margin-top:27px;padding-top:22px}.tiles{display:grid;grid-template-columns:repeat(3,1fr);gap:22px;margin:22px 0 8px}article{padding:9px 0;border-top:3px solid var(--ink)}b{font-weight:650;color:white}article strong{display:block;color:var(--ink);font-size:clamp(22px,3vw,34px);line-height:1.45}small{color:#aac0d4;font-size:14px}input{width:100%;accent-color:#54dcc6;cursor:pointer}select{font:inherit;background:#162434;border:1px solid #4d6277;padding:8px 14px;color:#e3edf6;border-radius:6px}svg{display:block;width:100%;height:auto;margin:8px 0;overflow:visible}.scroll{overflow-x:auto}table{width:100%;border-collapse:collapse;white-space:nowrap}td,th{text-align:right;font-size:15px;padding:12px 12px;border-bottom:1px solid #253747}th{font-size:13px;color:#a6bace}td:first-child,th:first-child{text-align:left;padding-left:0}output{color:#59dfc9;font-weight:600}a{color:#59dfc9}footer{margin-top:24px;color:#a6bace;font-size:14px}.row p{margin:0}.key{color:#59dfc9}
@media(max-width:680px){main{padding:24px 15px}.tiles{gap:9px}article{font-size:13px}article small{font-size:12px}article strong{font-size:20px}svg{min-width:610px}.plot{overflow:auto}select{font-size:14px}h2{font-size:20px}}
</style></head>
<body><main>
<header><span class="label">Kaplansky · Turbo 6.5 Lab</span><small>17 декабря 2026 · WSL · Один поток</small></header>
<h1>Что даёт обучение на новых ветвях</h1>
<p>На 256 полных стартовых ветвях быстрее всего оказался вывод запретов по текущим строкам. При добавлении памяти прошлых ветвей узлов стало ещё немного меньше, время выросло на 1,5%.</p>
<section><div class="row"><label for="size">Показать <select id="size"><option value="0">все размеры</option><option value="6">6 × 12</option><option value="7">7 × 10</option><option value="8">8 × 8</option></select></label>
<label for="axis"><select id="axis"><option value="cpu">Время CPU, с</option><option value="nodes">Узлы совместного перебора</option><option value="probes">Групповые проверки</option></select></label></div>
<div class="tiles">
<article style="--ink:#b8c5dd">Turbo 6.4<strong id="m0"></strong><small>Контроль</small></article>
<article style="--ink:#56dfc6">Вывод по строкам<strong id="m1"></strong><small id="r1"></small></article>
<article style="--ink:#ffbf78">Вывод и перенос<strong id="m2"></strong><small id="r2"></small></article>
</div>
<div class="plot"><svg id="plot" role="img" aria-label="Сумма по мере прохождения стартовых ветвей" viewBox="0 0 970 261"></svg></div>
<div class="row"><label for="pos">Учитывать первые <output id="where"></output> ветвей</label><small>Сумма с начала серии</small></div>
<input type="range" min="1" max="256" id="pos" value="256">
<p id="hits"></p>
<small>Три прохода в разном порядке. Время — медиана сумм по выбранным ветвям, включая построение правил. Импорт архива вынесен за скобки. Фильтр размера отбирает строки журнала, сохраняя исходную историю обучения.</small></section>
<section><h2>Как меняется эффект по ходу перебора</h2><p>Четыре непересекающиеся части исходной серии, по 64 старта в каждой. Время CPU в секундах. Коэффициент больше единицы означает ускорение.</p>
<div class="scroll"><table><thead><tr><th>Ветви</th><th>6.4</th><th>По строкам</th><th>С переносом</th><th>6.4 / с переносом</th><th>Из прошлых ветвей</th></tr></thead><tbody id="blocks"></tbody></table></div>
<p>Срабатываний переноса со временем больше, но ускорение по четвертям не растёт последовательно. В первых 64 ветвях условия совпали с предыдущими стартами в 7,6% подходящих проверок, в последней четверти — в 10,2%.</p></section>
<section><h2>Что получает пользователь с записью в базу</h2>
<p>Один воркер, новый импорт в SQLite при каждом запуске, 256 стартов, лимит попытки 30 секунд для обеих программ. Для каждого режима выполнены две серии. Все старты завершены.</p>
<div class="scroll"><table><thead><tr><th>Порядок</th><th>6.4, с</th><th>С переносом, с</th><th>Ускорение</th></tr></thead>
<tbody><tr><td>Сначала 6.4</td><td>102,47</td><td>111,00</td><td>0,92×</td></tr><tr><td>Сначала 6.5 Lab</td><td>102,66</td><td>85,71</td><td>1,20×</td></tr>
<tr><td>Сумма</td><td>205,13</td><td>196,71</td><td class="key">1,04×</td></tr></tbody></table></div>
<p>Разброс между повторами больше суммарного выигрыша. Устойчивое ускорение полного рабочего процесса пока не подтверждено.</p>
</section>
<section><h2>Какие закономерности нашлись</h2>
<p>На 2 000 прежних состояниях программа выделила 16 семейств профилей цепочек. Отдельный проверяющий подтвердил 56 случаев. На 67 новых подходящих стартах сработали четыре, удалось исключить 1 292 узла из 4 500 813. Этот эксперимент отключён при обычном запуске.</p>
<p>На основном тесте проверены 65 421 запись о локальных противоречиях и все 222 605 совпадений по парам уравнений. Стартовые ветви отбирались по структуре. Расчёт всех диаграмм каждого размера в этот тест не входит.</p></section>
<footer><a href="stars65.csv">Данные 256 стартов в CSV</a> · <a href="README_RU.md">Методика и команды</a></footer>
</main><script>
'use strict'
const data=___JSON___, el=k=>document.getElementById(k)
const fmt=(x,n=0)=>x.toLocaleString('ru-RU',{minimumFractionDigits:n,maximumFractionDigits:n})
function measure(rows,stat){
 const cpu=Array.from({length:3},()=>[0,0,0]),v=[0,0,0],h=[0,0,0,0],curve=[[0,0,0]]
 for(const row of rows){
   for(let j=0;j<3;j++){
     if(stat==='cpu'){
       for(let r=0;r<3;r++)cpu[j][r]+=row[6][r][j]
       v[j]=[...cpu[j]].sort((x,y)=>x-y)[1]/1000
     }else v[j]+=row[stat==='nodes'?3:4][j]
   }
   for(let j=0;j<4;j++)h[j]+=row[5][j]
   curve.push([...v])
 }
 return {v,h,curve}
}
function update(reset){
 const n=Number(el('size').value),stat=el('axis').value,rows=data.filter(q=>!n||q[0]===n)
 const pos=el('pos');pos.max=rows.length;if(reset)pos.value=rows.length
 const k=Number(pos.value),sum=measure(rows.slice(0,k),stat),unit=stat==='cpu'?' с':''
 const {curve,v,h}=sum
 for(let j=0;j<3;j++){
   el('m'+j).textContent=fmt(v[j],stat==='cpu'?(v[j]<1?3:2):0)+unit
   if(j)el('r'+j).textContent=v[j]?(stat==='cpu'?fmt(v[0]/v[j],2)+'× к 6.4':fmt((v[j]/v[0]-1)*100,1)+'% к 6.4'):'Пока нет данных'
 }
 el('where').textContent=k+' из '+rows.length
 el('hits').textContent='Локальных отсечений в режиме с переносом — '+fmt(h[3])+'. Из '+fmt(h[0])+' совпадений пар уравнений '+fmt(h[1])+' пришли из предыдущих стартов, в том числе '+fmt(h[2])+' из других размеров.'
 const max=Math.max(...v)||1
 let s=''
 for(let i=0;i<5;i++){
   const y=222-i*50
   s+='<path stroke="#283849" d="M92 '+y+'H949"/><text x="82" y="'+(y+5)+'" text-anchor="end" fill="#abc0d0" font-size="14">'+fmt(i*max/4,stat==='cpu'?(max<1?3:1):0)+'</text>'
 }
 for(const i of [0,1,2,3,4]){
   const f=Math.round(i*k/4);if(i&&f===Math.round((i-1)*k/4))continue
   s+='<text x="'+(92+857*f/k)+'" y="249" fill="#b5c5d6" font-size="14" text-anchor="middle">'+f+'</text>'
 }
 for(const j of [0,1,2]){
   const path=curve.map((q,i)=>(i?'L':'M')+(92+857*i/k).toFixed(2)+' '+(222-200*q[j]/max).toFixed(2)).join('')
   s+='<path stroke="'+['#b8c5dd','#56dfc6','#ffbf78'][j]+'" d="'+path+'" stroke-width="'+(j===2?2:3)+'" '+(j===2?'stroke-dasharray="6 4"':'')+' fill="none"/>'
 }
 el('plot').innerHTML=s
}
el('size').onchange=()=>update(true);el('axis').onchange=el('pos').oninput=()=>update(false)
for(let i=0;i<256;i+=64){
 const {v,h}=measure(data.slice(i,i+64),'cpu')
 el('blocks').innerHTML+='<tr><td>'+(i+1)+'–'+(i+64)+'</td>'+v.map(q=>'<td>'+fmt(q,2)+'</td>').join('')+'<td>'+fmt(v[0]/v[2],2)+'×</td><td>'+fmt(h[1])+'</td></tr>'
}
update(true)
</script></body></html>
