#include <WiFi.h>
#include <WebServer.h>

// Hortensin movil: servidor local, sin DHT11 ni base de datos.
const char* SSID = "Hortensin";
const char* CLAVE = "Hortensin123";
WebServer server(80);
const int SENSOR=34, RELAY=2, AZUL=13, VERDE=12, AMARILLO=14, ROJO=27;
const int LIMITE_AZUL=1792, LIMITE_VERDE=1957, LIMITE_AMARILLO=2040;
const unsigned long BOMBA_DEMO=5000, BOMBA_REAL=10000, TIEMPO_LED=2000, INTERVALO=1000;
enum Modo { ESPERA, MODO_DEMO, MODO_REAL };
Modo modo=ESPERA;
bool bombaActiva=false, permisoRiego=true, errorSensor=false;
int nivel=0, fase=0, adc=-1, lecturasAmarillas=0;
bool avisoAmarillo=false;
unsigned long inicioBomba=0, duracion=0, inicioFase=0, ultimaLectura=0;
String comando;

// Dos buzones separados en RAM: 12 cartas reales y 12 demo.
struct Carta { unsigned long id, t; int tipo, adc; bool leida; };
const int MAX_CARTAS=12;
Carta reales[MAX_CARTAS], demos[MAX_CARTAS];
int nr=0, nd=0;
unsigned long siguienteId=0;
const char* nombreModo(){return modo==MODO_REAL?"REAL":modo==MODO_DEMO?"DEMO":"ESPERA";}
void carta(int tipo){
  if(modo==ESPERA)return;
  Carta* lista=modo==MODO_REAL?reales:demos;
  int& n=modo==MODO_REAL?nr:nd;
  if(n<MAX_CARTAS)n++;
  for(int i=n-1;i>0;i--)lista[i]=lista[i-1];
  lista[0]={++siguienteId,millis(),tipo,adc,false};
  Serial.print("[CARTA] Evento ");Serial.println(tipo);
}
void apagarBomba(bool interrumpida){
  digitalWrite(RELAY,HIGH);
  if(bombaActiva){
    bombaActiva=false;
    Serial.println("[ALERTA] BOMBA APAGADA");
    carta(interrumpida?7:5);
  }
}
void encenderBomba(unsigned long ms){
  if(bombaActiva)return;
  digitalWrite(RELAY,LOW);bombaActiva=true;inicioBomba=millis();duracion=ms;
  Serial.println("[ALERTA] BOMBA ENCENDIDA");carta(4);
}
void activarNivel(int n){
  if(n==nivel)return;
  nivel=n;
  digitalWrite(AZUL,n==1?HIGH:LOW);digitalWrite(VERDE,n==2?HIGH:LOW);
  digitalWrite(AMARILLO,n==3?HIGH:LOW);digitalWrite(ROJO,n==4?HIGH:LOW);
  const char* nombres[]={"NINGUNO","AZUL","VERDE","AMARILLO","ROJO"};
  Serial.print("[LED] ");Serial.println(nombres[n]);
}
int obtenerNivel(int a){return a<=LIMITE_AZUL?1:a<=LIMITE_VERDE?2:a<=LIMITE_AMARILLO?3:4;}
int leerSensor(){long suma=0;for(int i=0;i<20;i++){suma+=analogRead(SENSOR);delay(2);}return suma/20;}
void reiniciarSalidas(){apagarBomba(true);activarNivel(0);adc=-1;errorSensor=false;lecturasAmarillas=0;avisoAmarillo=false;}
void etapaDemo(){
  const int valores[]={1650,1850,2000,2150};
  adc=valores[fase-1];activarNivel(fase);inicioFase=millis();
  Serial.print("[DEMO] ADC simulado: ");Serial.println(adc);
  if(fase==4)encenderBomba(BOMBA_DEMO);else carta(fase);
}
void modoDemo(){
  if(fase<4){if(millis()-inicioFase>=TIEMPO_LED){fase++;etapaDemo();}}
  else if(!bombaActiva){fase=1;etapaDemo();}
}
void modoReal(){
  if(millis()-ultimaLectura<INTERVALO)return;
  ultimaLectura=millis();adc=leerSensor();
  Serial.print("ADC: ");Serial.println(adc);
  if(adc<=0||adc>=4095){
    apagarBomba(true);activarNivel(0);lecturasAmarillas=0;avisoAmarillo=false;
    if(!errorSensor){errorSensor=true;carta(6);Serial.println("[ERROR] Sensor: riego bloqueado");}return;
  }
  errorSensor=false;int anterior=nivel;int n=obtenerNivel(adc);activarNivel(n);
  if(n==1||n==2){
    if(n!=anterior)carta(n);
    if(!bombaActiva)permisoRiego=true;
    lecturasAmarillas=0;avisoAmarillo=false;
  }else if(n==3){
    if(lecturasAmarillas<3)lecturasAmarillas++;
    if(lecturasAmarillas>=3&&!avisoAmarillo){carta(3);avisoAmarillo=true;}
  }else{
    lecturasAmarillas=0;
    if(permisoRiego&&!bombaActiva){permisoRiego=false;encenderBomba(BOMBA_REAL);}
    else if(anterior!=4&&!bombaActiva)carta(8);
  }
}
void cambiarModo(Modo nuevo){
  if(modo==nuevo)return;
  reiniciarSalidas();modo=nuevo;
  Serial.print("[MODO] ");Serial.println(nombreModo());
  if(modo==MODO_DEMO){fase=1;etapaDemo();}
  if(modo==MODO_REAL){permisoRiego=true;ultimaLectura=millis()-INTERVALO;}
}
bool procesar(String texto){
  texto.trim();texto.toUpperCase();
  if(texto=="0"||texto=="STOP"||texto=="ESPERA")cambiarModo(ESPERA);
  else if(texto=="1"||texto=="DEMO")cambiarModo(MODO_DEMO);
  else if(texto=="2"||texto=="REAL")cambiarModo(MODO_REAL);
  else return false;
  return true;
}
void leerTerminal(){while(Serial.available()){char c=Serial.read();if(c=='\n'||c=='\r'){if(comando.length()){if(!procesar(comando))Serial.println("0 STOP | 1 DEMO | 2 REAL");comando="";}}else if(comando.length()<30)comando+=c;}}
unsigned long restante(){if(!bombaActiva)return 0;unsigned long t=millis()-inicioBomba;return t>=duracion?0:(duracion-t+999)/1000;}
void estado(){
  String j="{\"modo\":\"";j+=nombreModo();j+="\",\"adc\":";
  if(adc<0)j+="null";else j+=String(adc);
  j+=",\"nivel\":";j+=String(nivel);j+=",\"bomba\":";j+=(bombaActiva?"true":"false");
  j+=",\"error\":";j+=(errorSensor?"true":"false");j+=",\"restante\":";j+=String(restante());
  j+=",\"uptime\":";j+=String(millis());j+=",\"cartas\":[";
  int r=0,d=0;bool coma=false;
  while(r<nr||d<nd){
    bool real=d>=nd||(r<nr&&reales[r].id>demos[d].id);
    Carta c=real?reales[r++]:demos[d++];
    if(coma)j+=',';coma=true;
    j+="{\"id\":";j+=String(c.id);j+=",\"t\":";j+=String(c.t);j+=",\"tipo\":";j+=String(c.tipo);
    j+=",\"adc\":";j+=String(c.adc);j+=",\"modo\":\"";j+=(real?"REAL":"DEMO");
    j+="\",\"leida\":";j+=(c.leida?"true":"false");j+='}';
  }
  j+="]}";server.sendHeader("Cache-Control","no-store");server.send(200,"application/json",j);
}
const char PAGINA[] PROGMEM = R"HML(
<!doctype html><html lang="es-MX"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover"><title>Hortensín · Móvil</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#f4f6ff;color:#121a33;font:15px/1.5 system-ui,-apple-system,Arial,sans-serif}main{max-width:540px;margin:auto;padding:18px 16px 36px}header{display:flex;justify-content:space-between;align-items:center;margin-bottom:16px}h1,h2,h3,p{margin:0}h1{font-size:24px;letter-spacing:-.7px}h2{font-size:21px}h3{font-size:16px}.muted{color:#4a4f63;font-size:13px}.chip{display:inline-block;background:#dfe4ff;color:#2c3a8c;border-radius:99px;padding:5px 10px;font-size:12px;font-weight:700}.card{background:white;border-radius:24px;padding:18px;margin:12px 0;box-shadow:0 5px 24px #26376c0d}.hero{background:linear-gradient(145deg,#e7ebff,#fff);text-align:center}.plant{width:158px;height:158px;margin:0 auto}.plant svg{width:100%;height:100%}.lamps{display:flex;justify-content:center;gap:18px;margin:12px 0}.lamp{width:22px;height:22px;border-radius:50%;background:var(--c);opacity:.2}.lamp.on{opacity:1;box-shadow:0 0 0 5px color-mix(in srgb,var(--c) 19%,transparent)}.stats{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-top:12px}.stat{background:#f4f6ff;padding:12px;border-radius:14px}.stat b{display:block;font-size:22px;line-height:1.35}.buttons{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin-top:14px}button{font:inherit;font-weight:700;border:0;border-radius:18px;padding:12px 14px;cursor:pointer;color:#0f1d5c;background:#dfe4ff;min-height:44px}button:disabled{opacity:.5}button.active{background:#3949a3;color:white}.stop{grid-column:1/-1;background:#ffdad6;color:#93000a}.tabs{display:flex;gap:8px;margin:12px 0}.tabs button{flex:1}.letter{display:block;text-align:left;width:100%;background:#fff;border:1px solid #dfe4fb;border-radius:16px;padding:13px;margin-top:10px;color:#121a33}.letter.unread{border-left:5px solid #7b93f2}.lettertop{display:flex;justify-content:space-between;gap:8px;font-size:12px;color:#4a4f63}.letter p{font-size:14px;font-weight:400;margin-top:6px}.letter h3{margin-top:4px}.tag{font-size:11px;font-weight:700;color:#3949a3}.count{background:#3949a3;color:white;padding:3px 9px;border-radius:99px;font-size:12px}.heading{display:flex;justify-content:space-between;align-items:center;gap:8px}.status{font-size:12px;color:#006c4a;font-weight:700}.status.bad{color:#ba1a1a}.toast{position:fixed;bottom:15px;left:50%;transform:translateX(-50%);width:min(92%,490px);border-radius:16px;background:#262f4d;color:white;padding:14px 18px;box-shadow:0 6px 25px #0003;z-index:5}.toast[hidden]{display:none}footer{font-size:12px;text-align:center;color:#4a4f63;margin:16px 0}.notice{font-size:12px;color:#4a4f63;margin-top:12px}.demo{background:#ffdbca;color:#783200}
</style></head><body><main><header><div><h1>🪻 Hortensín</h1><p class="muted">Tu hortensia azul</p></div><span id="conexion" class="status" role="status">Conectando...</span></header>
<section class="card hero"><span id="modo" class="chip">ESPERA</span><div class="plant" id="planta"></div><h2 id="animo">En espera</h2><p class="muted" id="frase">Elige un modo para comenzar.</p><div class="lamps" aria-label="Indicadores"><span class="lamp" style="--c:#2563eb" title="Azul"></span><span class="lamp" style="--c:#16a34a" title="Verde"></span><span class="lamp" style="--c:#eab308" title="Amarillo"></span><span class="lamp" style="--c:#dc2626" title="Rojo"></span></div></section>
<section class="card"><h2>Monitoreo y riego</h2><div class="stats"><div class="stat"><span class="muted">Lectura ADC</span><b id="adc">—</b><span class="muted" id="origen">Sin lectura</span></div><div class="stat"><span class="muted">Bomba</span><b id="bomba" style="font-size:17px">—</b><span class="muted" id="tiempo">—</span></div></div><div class="buttons"><button id="real" onclick="orden('REAL')">Modo real</button><button id="demo" onclick="orden('DEMO')">Demo continua</button><button class="stop" onclick="orden('STOP')">■ STOP · Detener</button></div><p class="notice">DEMO: riego de 5 s. REAL: riego de 10 s. La demo continúa al cerrar esta página; supervisa el circuito.</p></section>
<section class="card" id="buzon"><div class="heading"><h2>Cartas de Hortensín 💌</h2><span class="count" id="sinleer">0</span></div><p class="muted">Mensajes de tu planta según el estado de su tierra.</p><div class="tabs"><button id="freal" class="active" onclick="filtrar('REAL')">Reales</button><button id="fdemo" onclick="filtrar('DEMO')">Demo</button></div><div id="cartas" aria-live="polite"><p class="muted">Aún no hay cartas.</p></div></section><footer>Red local Hortensin · Sin internet · Buzón temporal</footer></main><div id="toast" class="toast" role="status" hidden></div>
<script>
const PLANTA={nombre:'Hortensín'},ANIMOS={feliz:{nombre:'Feliz'},sed:{nombre:'Con sed'},critico:{nombre:'Crítico'}};const esc=s=>String(s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
  function plantaSVG(animo, clase = 'w-full h-full') {
    const a = animo || 'feliz';
    const c = {
      feliz: { base: '#a9c0f7', petalos: ['#6f8fe8', '#8ea8f3', '#a99cf0'], centro: '#f3f6ff', giro: 0, baja: 0 },
      sed: { base: '#c3cff0', petalos: ['#9fb0e2', '#b2c0ea', '#bcb3e6'], centro: '#f7f8fd', giro: -7, baja: 2 },
      critico: { base: '#cfc8d2', petalos: ['#b3a9b9', '#bfae9f', '#a99f8f'], centro: '#efebe6', giro: -16, baja: 8 },
    }[a];

    // Florecitas de 4 pétalos acomodadas en dos anillos alrededor de la cara
    const florecita = (x, y, s, i) => {
      const color = c.petalos[i % c.petalos.length];
      const d = s * 0.62;
      return `<g fill="${color}">
        <circle cx="${x - d}" cy="${y}" r="${s * 0.6}"/><circle cx="${x + d}" cy="${y}" r="${s * 0.6}"/>
        <circle cx="${x}" cy="${y - d}" r="${s * 0.6}"/><circle cx="${x}" cy="${y + d}" r="${s * 0.6}"/>
      </g><circle cx="${x}" cy="${y}" r="${s * 0.22}" fill="${c.centro}"/>`;
    };
    const anillo = (radio, cuantas, tam, desfase, inicio) =>
      Array.from({ length: cuantas }, (_, i) => {
        const ang = desfase + (i * 2 * Math.PI) / cuantas;
        return florecita(100 + radio * Math.cos(ang), 88 + radio * Math.sin(ang), tam, i + inicio);
      }).join('');
    const flores = anillo(49, 15, 9.5, 0, 0) + anillo(34, 11, 8.5, 0.26, 1);

    const ojos = {
      feliz: `<circle cx="86" cy="84" fill="#fff" r="7"/><circle cx="88" cy="82" fill="#1b2a6b" r="4"/><circle cx="89" cy="80" fill="#fff" r="1.5"/>
              <circle cx="114" cy="84" fill="#fff" r="7"/><circle cx="116" cy="82" fill="#1b2a6b" r="4"/><circle cx="117" cy="80" fill="#fff" r="1.5"/>`,
      sed: `<circle cx="86" cy="85" fill="#fff" r="6.5"/><circle cx="87" cy="87" fill="#1b2a6b" r="3.5"/><path d="M78 81 Q86 78 94 81" stroke="#5b6aa6" stroke-width="4" fill="none"/>
            <circle cx="114" cy="85" fill="#fff" r="6.5"/><circle cx="115" cy="87" fill="#1b2a6b" r="3.5"/><path d="M106 81 Q114 78 122 81" stroke="#5b6aa6" stroke-width="4" fill="none"/>`,
      critico: `<path d="M79 85 Q86 91 93 85" stroke="#4b4250" stroke-width="3.5" fill="none" stroke-linecap="round"/>
                <path d="M107 85 Q114 91 121 85" stroke="#4b4250" stroke-width="3.5" fill="none" stroke-linecap="round"/>`,
    }[a];
    const boca = {
      feliz: '<path d="M 89 99 Q 100 111 111 99" fill="none" stroke="#1b2a6b" stroke-linecap="round" stroke-width="4"/>',
      sed: '<path d="M 91 103 Q 95.5 99 100 103 Q 104.5 107 109 103" fill="none" stroke="#1b2a6b" stroke-linecap="round" stroke-width="3.5"/>',
      critico: '<path d="M 90 108 Q 100 97 110 108" fill="none" stroke="#4b4250" stroke-linecap="round" stroke-width="4"/>',
    }[a];
    const mejillas =
      a === 'critico'
        ? ''
        : `<ellipse cx="78" cy="97" fill="#ff9bb3" opacity="${a === 'feliz' ? 0.85 : 0.4}" rx="6.5" ry="4"/>
           <ellipse cx="122" cy="97" fill="#ff9bb3" opacity="${a === 'feliz' ? 0.85 : 0.4}" rx="6.5" ry="4"/>`;
    const gota =
      a === 'sed' ? '<path d="M134 62 Q141 74 134 80 Q127 74 134 62 Z" fill="#7cc7f2" stroke="#fff" stroke-width="1.5"/>' : '';
    const hojas = a === 'critico' ? '#7a8f6a' : '#3f8f5a';

    return `<svg class="${clase}" viewBox="0 0 200 200" role="img" aria-label="${esc(PLANTA.nombre)} ${esc(ANIMOS[a].nombre)}">
      <path d="M100 150 L100 120" stroke="#5c7d4a" stroke-width="6" stroke-linecap="round"/>
      <g transform="translate(0 ${c.baja - 6}) rotate(${c.giro} 100 136)">
        <circle cx="100" cy="88" r="58" fill="${c.base}"/>
        ${flores}
        <circle cx="100" cy="92" r="27" fill="${c.base}"/>
        ${ojos}${mejillas}${boca}${gota}
      </g>
      <path d="M100 148 C 70 152 44 136 38 118 C 62 112 90 124 100 148 Z" fill="${hojas}"/>
      <path d="M100 148 C 130 152 156 136 162 118 C 138 112 110 124 100 148 Z" fill="${hojas}"/>
      <path d="M100 148 C 78 140 58 128 46 120 M100 148 C 122 140 142 128 154 120" stroke="#2f6e44" stroke-width="1.5" fill="none" opacity="0.6"/>
      <path d="M 64 144 L 71 190 Q 72 194 76 194 L 124 194 Q 128 194 129 190 L 136 144 Z" fill="#006c4a"/>
      <path d="M 100 162 Q 108 152 114 162 Q 108 168 100 162 Z" fill="#85f8c4"/>
    </svg>`;
  }


const $=id=>document.getElementById(id);let estado=null,filtro='REAL',ultimoModo=null,ultimoId=null,toastTimer,ocupado=false;
const tipos={1:['🪻','¡Estoy feliz y radiante!','Mi tierra está húmeda y fresca. Tengo toda el agua que necesito.'],2:['🌿','Estoy a gusto','Mi tierra tiene humedad adecuada. Por ahora no necesito riego.'],3:['💌','Querido humano, ¿me das un traguito?','Tengo un poquito de sed. Un traguito de agua me caería muy bien.'],4:['🥀','¡Necesito agua!','Mi tierra está demasiado seca. He activado mi sistema de riego automáticamente.'],5:['💧','Me serví un traguito','Mi bomba terminó su ciclo. Seguiré vigilando mi tierra; todavía no sé si recibí suficiente agua.'],6:['⚠️','Revisa mi sensor','No pude obtener una lectura válida. He bloqueado el riego.'],7:['⏸️','Riego interrumpido','Mi bomba se apagó antes de terminar el ciclo.'],8:['🥀','Sigo necesitando agua','Mi tierra está en nivel crítico. Estoy esperando recuperar humedad antes de volver a regar.']};
const niveles=['En espera','Humedad óptima','Humedad adecuada','Tengo un poquito de sed','Humedad crítica'];const frases=['Elige un modo para comenzar.','Mi tierra está húmeda y fresca.','Por ahora tengo suficiente agua.','Mi tierra necesita atención.','Mi tierra necesita agua.'];
function filtrar(m){filtro=m;pintarCartas()}
function hace(t){let s=Math.max(0,Math.floor((estado.uptime-t)/1000));return s<60?'Hace '+s+' s':'Hace '+Math.floor(s/60)+' min'}
function pintarCartas(){if(!estado)return;const cs=estado.cartas.filter(c=>c.modo===filtro);$('freal').classList.toggle('active',filtro==='REAL');$('fdemo').classList.toggle('active',filtro==='DEMO');$('sinleer').textContent=cs.filter(c=>!c.leida).length+' sin leer';$('cartas').innerHTML=cs.length?cs.map(c=>{const a=tipos[c.tipo];return `<button class="letter ${c.leida?'':'unread'}" onclick="leer(${c.id})"><div class="lettertop"><span>${a[0]} De: tu Hortensín ${c.leida?'':'· Nueva'}</span><span>${hace(c.t)}</span></div><h3>${a[1]}</h3><p>${a[2]}</p><div class="tag">${c.modo==='DEMO'?'SIMULACIÓN · ':''}ADC: ${c.adc<0?'—':c.adc}</div></button>`}).join(''):'<p class="muted">Aún no hay cartas de este modo.</p>'}
function aviso(c){$('toast').textContent='💌 Nueva carta: '+tipos[c.tipo][1]+(c.modo==='DEMO'?' (demo)':'');$('toast').hidden=false;clearTimeout(toastTimer);toastTimer=setTimeout(()=>$('toast').hidden=true,3500)}
function pintar(d){estado=d;if(ultimoModo!==d.modo&&d.modo!=='ESPERA')filtro=d.modo;ultimoModo=d.modo;const n=d.nivel;const animo=n===4?'critico':n===3?'sed':'feliz';$('planta').innerHTML=plantaSVG(animo,'');$('modo').textContent=d.modo;$('modo').classList.toggle('demo',d.modo==='DEMO');$('animo').textContent=d.error?'Error del sensor':niveles[n];$('frase').textContent=d.error?'Riego bloqueado. Revisa el sensor.':frases[n];$('adc').textContent=d.adc===null?'—':d.adc;$('origen').textContent=d.modo==='DEMO'?'Simulado':d.modo==='REAL'?'Sensor real':'Sin lectura';$('bomba').textContent=d.bomba?'ENCENDIDA':'APAGADA';$('tiempo').textContent=d.bomba?d.restante+' s restantes':'Sin riego activo';document.querySelectorAll('.lamp').forEach((l,i)=>l.classList.toggle('on',i+1===n));$('real').classList.toggle('active',d.modo==='REAL');$('demo').classList.toggle('active',d.modo==='DEMO');$('conexion').textContent='● Conectado';$('conexion').classList.remove('bad');const newest=d.cartas[0];if(newest&&ultimoId!==null&&newest.id>ultimoId)aviso(newest);ultimoId=newest?newest.id:0;pintarCartas()}
async function req(url,opts){const r=await fetch(url,{...opts,cache:'no-store'});if(!r.ok)throw Error('HTTP');return r.json()}
function sinConexion(){$('conexion').textContent='Sin conexión';$('conexion').classList.add('bad');$('bomba').textContent='NO CONFIRMADA';$('tiempo').textContent='Comprueba el circuito'}
async function orden(m){if(ocupado&&m!=='STOP')return;ocupado=true;try{pintar(await req('/modo',{method:'POST',body:new URLSearchParams({modo:m})}))}catch(e){sinConexion()}finally{ocupado=false}}
async function leer(id){try{pintar(await req('/leer',{method:'POST',body:new URLSearchParams({id})}))}catch(e){sinConexion()}}
async function poll(){try{if(!ocupado)pintar(await req('/estado'))}catch(e){sinConexion()}finally{setTimeout(poll,800)}}
$('planta').innerHTML=plantaSVG('feliz','');poll();
</script></body></html>
)HML";
void setup(){
  Serial.begin(115200);
  digitalWrite(RELAY,HIGH);pinMode(RELAY,OUTPUT);digitalWrite(RELAY,HIGH);
  pinMode(AZUL,OUTPUT);pinMode(VERDE,OUTPUT);pinMode(AMARILLO,OUTPUT);pinMode(ROJO,OUTPUT);
  digitalWrite(AZUL,LOW);digitalWrite(VERDE,LOW);digitalWrite(AMARILLO,LOW);digitalWrite(ROJO,LOW);
  pinMode(SENSOR,INPUT);analogReadResolution(12);analogSetPinAttenuation(SENSOR,ADC_11db);
  WiFi.mode(WIFI_AP);IPAddress ip(192,168,4,1), mascara(255,255,255,0);
  if(!WiFi.softAPConfig(ip,ip,mascara)||!WiFi.softAP(SSID,CLAVE)){Serial.println("[ERROR] WiFi");return;}
  server.on("/",HTTP_GET,[]{server.send_P(200,"text/html; charset=utf-8",PAGINA);});
  server.on("/estado",HTTP_GET,estado);
  server.on("/modo",HTTP_POST,[]{if(!server.hasArg("modo")||!procesar(server.arg("modo"))){server.send(400,"text/plain","Modo invalido");return;}estado();});
  server.on("/leer",HTTP_POST,[]{unsigned long id=server.arg("id").toInt();for(int i=0;i<nr;i++)if(reales[i].id==id)reales[i].leida=true;for(int i=0;i<nd;i++)if(demos[i].id==id)demos[i].leida=true;estado();});
  server.begin();Serial.println("[WIFI] Hortensin / http://192.168.4.1");Serial.println("0 STOP | 1 DEMO | 2 REAL");
}
void loop(){
  if(bombaActiva&&millis()-inicioBomba>=duracion)apagarBomba(false);
  server.handleClient();leerTerminal();
  if(modo==MODO_DEMO)modoDemo();else if(modo==MODO_REAL)modoReal();
}
