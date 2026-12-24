"""Assemble the desktop solver as a local page. No packages or network."""
from pathlib import Path
import hashlib
import json
import sys

home = Path(__file__).resolve().parents[1]
def read(name):
    return (home / name).read_text(encoding="utf-8")
def js(x):
    return json.dumps(x, separators=(",", ":"), ensure_ascii=False)
def scripts(files):
    return "const sources={\n" + ",\n".join(
        js(k) + ":function(require,module,exports,__dirname,process){\n" + v + "\n}" for k,v in files.items()
    ) + "\n}\n" + read("offline/runtime.js") + "\n"

engine = ["index", "counts", "roots", "coordinates", "group", "openings", "plan", "state", "bfs", "cycles", "cycles4", "last", "bouquet", "backend", "turbo", "profile7", "shifts7", "proof7", "links7", "progress7", "hierarchy7", "frontier72"]
common = {name:read(name) for name in [
    "offline/crypto.cjs","transfer/index.cjs","large.cjs",
    *["engine/"+k+".cjs" for k in engine]]}
worker = scripts({**common, "worker.cjs":read("worker.cjs")}) + """
self.onmessage=function(config){
  builtins['node:worker_threads']={
    workerData:config.data,
    parentPort:{on:(name,f)=>{self.onmessage=e=>f(e.data)},postMessage:x=>self.postMessage(x)}
  }
  use('worker.cjs')
}
"""
seed = json.loads(read("transfer/seed.json"))
seed["items"].extend(json.loads(read("offline/extra.json")))
main = scripts({**common,"parts.cjs":read("parts.cjs"),"jobs.cjs":read("jobs.cjs"),"store.cjs":read("offline/store.cjs"),
                "transfer/seed.json":"module.exports="+js(seed)})
bridge = read("offline/bridge.js")
version = hashlib.sha256((worker+main+bridge).encode()).hexdigest()
bundle = "(()=>{\n'use strict'\nconst __VERSION__="+js(version)+"\nconst WORKER_SOURCE="+js(worker)+"\n"+main+bridge+"\n})();"
ui=read("static/app.js")
ui=ui[:ui.index("async function api(")]+"""
async function api(url,data){
  try{return await globalThis.kaplanskyRequest(url,data)}
  catch(e){if(e.httpCode)e.server=true;throw e}
}
"""+ui[ui.index("function schedulePoll()"):]
ui=ui.replace("on?'На связи':'Нет связи'", "on?'Автономно':'Ошибка'")
ui=ui.replace("$('download').href='/api/export?id='+encodeURIComponent(run.id);",
              "$('download').href='#';$('download').dataset.run=run.id;")
ui=ui.replace("  await ready", "  await ready")
html=read("static/index.html").replace('<script defer src="/app.js"></script>',"")
html=html.replace('href="/api/experience"', 'href="#"')
html=html[:html.index('<h3>Общая база знаний</h3>')]+'<p>Постоянная база и нативный вывод запретов доступны при запуске сервера через start_ram.cmd.</p>\n'+html[html.index('<h3>Повторные проверки</h3>'):]
policy="default-src 'none'; script-src 'unsafe-inline' blob:; style-src 'unsafe-inline'; worker-src blob:; img-src data:; connect-src 'none'; base-uri 'none'; form-action 'none'"
html=html.replace('<meta charset="utf-8">','<meta charset="utf-8">\n  <meta http-equiv="Content-Security-Policy" content="'+policy+'">')
html=html.replace('<link rel="stylesheet" href="/style.css">','<style>\n'+read("static/style.css")+'\n</style>')
html=html.replace("Перебор диаграмм · Kaplansky Turbo 7.4.0","Kaplansky Turbo 7.4.0 · Автономный иерархический перебор").replace(">Подключение<",">Проверяю базу<")
html=html.replace("<h3>Стартовые задачи</h3>", "<h3>Автономный режим</h3><p>Расчёт идёт в этой вкладке по иерархии блоков. Для нативных проверок и постоянной базы запустите start_ram.cmd и откройте страницу локального сервера. Для надёжного сохранения нажмите «Пауза» и дождитесь её подтверждения. Открывайте файл в том же браузере и по тому же пути. Приватный режим и очистка данных могут удалить историю. Фоновая вкладка может работать медленнее.</p>\n  <h3>Стартовые задачи</h3>")
html=html.replace("</body>","<script>\n"+bundle.replace("</script","<\\/script")+"\n</script>\n<script>\n"+ui+"\n</script>\n</body>")
if any(bad in html for bad in ['src="/','href="/','fetch(']):
    raise RuntimeError("The page must be self-contained")
out=Path(sys.argv[1]) if len(sys.argv)>1 else home/"Kaplansky_Turbo.html"
out.write_text(html,encoding="utf-8",newline="\n")
print(out,len(seed["items"]),out.stat().st_size,version[:12])
