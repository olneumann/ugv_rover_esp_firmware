#pragma once
// net_page.h — captive page served by net_link.h.

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <title>UGV01_BASE_WEB</title>
    <meta charset="utf-8">
    <meta name="viewport" content="width=device-width,initial-scale=1.0">
    <meta http-equiv="Cache-Control" content="no-cache, no-store, must-revalidate">
    <style type="text/css">
    :root {
        --ink: #1d1d1f;
        --sub: #6e6e73;
        --line: #e6e6eb;
        --blue: #007aff;
        --blue-press: #0066d6;
        --fill: #f5f5f7;
        --track: #e5e5ea;
        --danger: #ff3b30;
    }
    * { box-sizing: border-box; }
    html, body {
        margin: 0;
        background: #fff;
        color: var(--ink);
        font-family: "Roboto", "Segoe UI", "Helvetica Neue", Arial, sans-serif;
        font-size: 14px;
        text-align: left;
    }
    body { padding: 20px 24px 32px; }
    header {
        display: flex;
        align-items: center;
        justify-content: space-between;
        gap: 16px;
        margin-bottom: 16px;
    }
    h1 {
        margin: 0;
        font-size: 22px;
        font-weight: 500;
        letter-spacing: -0.02em;
    }
    .sub { margin: 2px 0 0; color: var(--sub); font-size: 13px; }
    .board {
        display: grid;
        grid-template-columns: minmax(300px, 1.35fr) minmax(220px, 0.8fr) minmax(260px, 1fr);
        gap: 16px;
        align-items: start;
    }
    .panel {
        border: 1px solid var(--line);
        border-radius: 14px;
        padding: 16px;
        background: #fff;
        min-width: 0;
    }
    .panel h2 {
        margin: 0 0 12px;
        font-size: 13px;
        font-weight: 600;
    }
    .label {
        margin: 14px 0 8px;
        font-size: 12px;
        font-weight: 600;
        color: var(--sub);
    }
    .hint { margin: 4px 0 0; font-size: 12px; line-height: 16px; color: var(--sub); }
    .pad {
        display: grid;
        grid-template-columns: repeat(3, 56px);
        gap: 8px;
        justify-content: center;
        margin: 4px 0 14px;
    }
    .pad button, .pill, .estop, .send {
        font-family: inherit;
        cursor: pointer;
        border: none;
    }
    .pad button {
        height: 56px;
        border-radius: 14px;
        background: var(--fill);
        color: var(--ink);
        font-size: 18px;
    }
    .pad button:active, .pill:active { background: var(--blue); color: #fff; }
    .pad .wheels {
        font-size: 12px;
        font-weight: 600;
        background: var(--blue);
        color: #fff;
    }
    .seg, .pills { display: flex; flex-wrap: wrap; gap: 8px; }
    .seg { padding: 2px; border-radius: 10px; background: var(--fill); gap: 2px; }
    .seg button, .pill {
        height: 32px;
        padding: 0 12px;
        border-radius: 8px;
        border: none;
        background: transparent;
        color: var(--sub);
        font-family: inherit;
        font-size: 13px;
        cursor: pointer;
    }
    .seg button.on { background: #fff; color: var(--ink); font-weight: 600; }
    .pill { background: var(--fill); color: var(--ink); }
    .estop, .send {
        height: 32px;
        padding: 0 16px;
        border-radius: 999px;
        background: var(--blue);
        color: #fff;
        font-size: 13px;
        font-weight: 600;
    }
    .estop:active, .send:active { background: var(--blue-press); }
    .joint-row {
        display: flex;
        align-items: center;
        gap: 12px;
        margin: 8px 0;
    }
    .joint-row .name { width: 118px; flex: none; color: var(--sub); font-size: 13px; }
    .joint-row .val {
        width: 48px;
        flex: none;
        text-align: right;
        color: var(--blue);
        font-weight: 600;
        font-variant-numeric: tabular-nums;
    }
    input[type="range"] {
        -webkit-appearance: none;
        appearance: none;
        flex: 1;
        width: 100%;
        height: 22px;
        margin: 0;
        background-color: transparent;
        background-image: linear-gradient(var(--track), var(--track));
        background-size: 100% 4px;
        background-position: center;
        background-repeat: no-repeat;
        cursor: pointer;
    }
    input[type="range"]:focus { outline: none; }
    input[type="range"]:focus-visible { outline: 2px solid var(--blue); outline-offset: 3px; border-radius: 8px; }
    input[type="range"]::-webkit-slider-thumb {
        -webkit-appearance: none;
        width: 22px;
        height: 22px;
        border-radius: 50%;
        background: #fff;
        border: 1px solid rgba(0, 0, 0, 0.14);
        box-shadow: 0 1px 4px rgba(0, 0, 0, 0.16);
    }
    input[type="range"]::-moz-range-track {
        height: 4px;
        background: transparent;
        border: none;
    }
    input[type="range"]::-moz-range-thumb {
        width: 22px;
        height: 22px;
        border-radius: 50%;
        background: #fff;
        border: 1px solid rgba(0, 0, 0, 0.14);
        box-shadow: 0 1px 4px rgba(0, 0, 0, 0.16);
    }
    .stat {
        display: flex;
        justify-content: space-between;
        gap: 12px;
        padding: 9px 0;
        border-bottom: 1px solid var(--line);
        font-size: 13px;
    }
    .stat span { color: var(--sub); }
    .stat strong {
        color: var(--ink);
        font-weight: 600;
        font-variant-numeric: tabular-nums;
    }
    .num-color { color: var(--blue); }
    .num-color-red { color: var(--danger); }
    #fbInfo {
        margin: 12px 0 0;
        padding: 12px;
        min-height: 72px;
        border-radius: 10px;
        background: var(--fill);
        color: var(--ink);
        font-family: ui-monospace, "Cascadia Mono", Consolas, monospace;
        font-size: 12px;
        line-height: 18px;
        white-space: pre-wrap;
        word-break: break-all;
    }
    .send-row { display: flex; gap: 8px; margin-top: 12px; }
    select, #jsonData {
        width: 100%;
        height: 36px;
        border: 1px solid #d2d2d7;
        border-radius: 10px;
        background: #fff;
        color: var(--ink);
        font-family: inherit;
        font-size: 14px;
        padding: 0 12px;
    }
    #jsonData {
        flex: 1;
        font-family: ui-monospace, "Cascadia Mono", Consolas, monospace;
        font-size: 12px;
    }
    select:focus, #jsonData:focus { outline: 2px solid var(--blue); outline-offset: 1px; }
    @media (max-width: 980px) {
        .board { grid-template-columns: 1fr; }
        body { padding: 16px; }
    }
    </style>
</head>
<body>
    <header>
        <div>
            <h1>UGV Rover</h1>
            <p class="sub">Drive, SO-101, and pan-tilt</p>
        </div>
        <button type="button" class="estop" onclick="emergencyStop();">E-stop</button>
    </header>
    <div class="board">
        <section class="panel">
            <h2>Control</h2>
            <div class="pad">
                <button type="button" onmousedown="movtionButton(0.3,0.5);" ontouchstart="movtionButton(0.3,0.5);" onmouseup="movtionButton(0,0);" ontouchend="movtionButton(0,0);">↖</button>
                <button type="button" onmousedown="movtionButton(0.5,0.5);" ontouchstart="movtionButton(0.5,0.5);" onmouseup="movtionButton(0,0);" ontouchend="movtionButton(0,0);">↑</button>
                <button type="button" onmousedown="movtionButton(0.5,0.3);" ontouchstart="movtionButton(0.5,0.3);" onmouseup="movtionButton(0,0);" ontouchend="movtionButton(0,0);">↗</button>
                <button type="button" onmousedown="movtionButton(-0.5,0.5);" ontouchstart="movtionButton(-0.5,0.5);" onmouseup="movtionButton(0,0);" ontouchend="movtionButton(0,0);">←</button>
                <button type="button" class="wheels" onmousedown="movtionButton(0,0);" ontouchstart="movtionButton(0,0);">Stop</button>
                <button type="button" onmousedown="movtionButton(0.5,-0.5);" ontouchstart="movtionButton(0.5,-0.5);" onmouseup="movtionButton(0,0);" ontouchend="movtionButton(0,0);">→</button>
                <button type="button" onmousedown="movtionButton(-0.3,-0.5);" ontouchstart="movtionButton(-0.3,-0.5);" onmouseup="movtionButton(0,0);" ontouchend="movtionButton(0,0);">↙</button>
                <button type="button" onmousedown="movtionButton(-0.5,-0.5);" ontouchstart="movtionButton(-0.5,-0.5);" onmouseup="movtionButton(0,0);" ontouchend="movtionButton(0,0);">↓</button>
                <button type="button" onmousedown="movtionButton(-0.5,-0.3);" ontouchstart="movtionButton(-0.5,-0.3);" onmouseup="movtionButton(0,0);" ontouchend="movtionButton(0,0);">↘</button>
            </div>
            <div id="device-speed-btn" class="seg">
                <button type="button" data-spd="0.3" onclick="changeSpeed(0.3);">Slow</button>
                <button type="button" data-spd="0.6" onclick="changeSpeed(0.6);">Middle</button>
                <button type="button" class="on" data-spd="1" onclick="changeSpeed(1);">Fast</button>
            </div>
            <p class="hint">Wheels use T:1. Release a direction to stop. E-stop also releases every servo.</p>
            <div class="label">Pan-tilt</div>
            <div class="joint-row">
                <span class="name">Pan</span>
                <input type="range" id="pan" min="-180" max="180" value="0" step="1" oninput="panTiltSlider(false);" onchange="panTiltSlider(true);">
                <span class="val" id="panVal">0</span>
            </div>
            <div class="joint-row">
                <span class="name">Tilt</span>
                <input type="range" id="tilt" min="-30" max="90" value="0" step="1" oninput="panTiltSlider(false);" onchange="panTiltSlider(true);">
                <span class="val" id="tiltVal">0</span>
            </div>
            <div class="pills" id="device-gimbal-btn_A">
                <button type="button" class="pill" onmousedown="gimbalCtrl(1);" ontouchstart="gimbalCtrl(1);" onmouseup="gimbalCtrl(0);" ontouchend="gimbalCtrl(0);">Up</button>
                <button type="button" class="pill" onmousedown="gimbalCtrl(2);" ontouchstart="gimbalCtrl(2);" onmouseup="gimbalCtrl(0);" ontouchend="gimbalCtrl(0);">Down</button>
            </div>
            <div class="pills" id="device-gimbal-btn_B" style="margin-top:8px;">
                <button type="button" class="pill" onmousedown="gimbalCtrl(3);" ontouchstart="gimbalCtrl(3);" onmouseup="gimbalCtrl(0);" ontouchend="gimbalCtrl(0);">Left</button>
                <button type="button" class="pill" onmousedown="gimbalCtrl(5);" ontouchstart="gimbalCtrl(5);" onmouseup="gimbalCtrl(0);" ontouchend="gimbalCtrl(0);">Center</button>
                <button type="button" class="pill" onmousedown="gimbalCtrl(4);" ontouchstart="gimbalCtrl(4);" onmouseup="gimbalCtrl(0);" ontouchend="gimbalCtrl(0);">Right</button>
            </div>
            <div class="pills" id="device-gimbal-btn_D" style="margin-top:8px;">
                <button type="button" class="pill" onclick="gimbalSteady(1, read_Y);">Steady</button>
                <button type="button" class="pill" onclick="gimbalSteady(0, read_Y);">Steady off</button>
            </div>
            <div class="pills" id="device-led-btn" style="margin-top:8px;">
                <button type="button" class="pill" onclick="ledCtrl(1);">IO4</button>
                <button type="button" class="pill" onclick="ledCtrl(2);">IO5</button>
                <button type="button" class="pill" onclick="ledCtrl(0);">Lights off</button>
            </div>
            <p class="hint">Pan −180° to 180°. Tilt −30° to 90°.</p>
            <div class="label">SO-101</div>
            <div class="joint-row">
                <span class="name">Shoulder pan</span>
                <input type="range" id="arm1" min="0" max="360" value="180" step="1" oninput="armSlider(1,false);" onchange="armSlider(1,true);">
                <span class="val" id="arm1v">180</span>
            </div>
            <div class="joint-row">
                <span class="name">Shoulder lift</span>
                <input type="range" id="arm2" min="0" max="360" value="180" step="1" oninput="armSlider(2,false);" onchange="armSlider(2,true);">
                <span class="val" id="arm2v">180</span>
            </div>
            <div class="joint-row">
                <span class="name">Elbow</span>
                <input type="range" id="arm3" min="0" max="360" value="180" step="1" oninput="armSlider(3,false);" onchange="armSlider(3,true);">
                <span class="val" id="arm3v">180</span>
            </div>
            <div class="joint-row">
                <span class="name">Wrist flex</span>
                <input type="range" id="arm4" min="0" max="360" value="180" step="1" oninput="armSlider(4,false);" onchange="armSlider(4,true);">
                <span class="val" id="arm4v">180</span>
            </div>
            <div class="joint-row">
                <span class="name">Wrist roll</span>
                <input type="range" id="arm5" min="0" max="360" value="180" step="1" oninput="armSlider(5,false);" onchange="armSlider(5,true);">
                <span class="val" id="arm5v">180</span>
            </div>
            <div class="joint-row">
                <span class="name">Gripper</span>
                <input type="range" id="arm6" min="0" max="360" value="180" step="1" oninput="armSlider(6,false);" onchange="armSlider(6,true);">
                <span class="val" id="arm6v">180</span>
            </div>
            <p class="hint">Servo degrees, 0 to 360. 180 is the middle of one turn.</p>
        </section>
        <section class="panel">
            <h2>Status</h2>
            <div class="stat"><span id="Vn">Voltage</span><strong id="V" class="num-color">–</strong></div>
            <div class="stat"><span id="RSSIn">RSSI</span><strong id="RSSI">–</strong></div>
            <div class="stat"><span id="IPn">IP</span><strong id="IP">–</strong></div>
            <div class="stat"><span id="MACn">MAC</span><strong id="MAC">–</strong></div>
            <p class="hint">Voltage is the T:130 sample in volts. RSSI, IP, and MAC come from T:405.</p>
            <div id="fbInfo">Json feedback shows here.</div>
        </section>
        <section class="panel">
            <h2>Commands</h2>
            <select id="cmdPick" onchange="cmdPickFill(this);">
                <option value="">Choose a command</option>
                <optgroup label="Drive">
                    <option value='{"T":0}'>Emergency stop</option>
                    <option value='{"T":999}'>Reset emergency</option>
                    <option value='{"T":1,"L":0.2,"R":0.2}'>Both wheels forward</option>
                    <option value='{"T":1,"L":-0.2,"R":0.2}'>Spin in place</option>
                    <option value='{"T":1,"L":0,"R":0}'>Stop wheels</option>
                    <option value='{"T":11,"L":80,"R":80}'>Open-loop PWM</option>
                    <option value='{"T":13,"X":0.1,"Z":0.3}'>ROS twist</option>
                    <option value='{"T":138,"L":1,"R":1}'>Speed scale</option>
                    <option value='{"T":139}'>Read speed scale</option>
                    <option value='{"T":140}'>Save speed scale</option>
                </optgroup>
                <optgroup label="Link">
                    <option value='{"T":130}'>One sample</option>
                    <option value='{"T":131,"cmd":0}'>Feedback off</option>
                    <option value='{"T":131,"cmd":1}'>Feedback on</option>
                    <option value='{"T":136,"cmd":3000}'>Watchdog 3 s</option>
                    <option value='{"T":142,"cmd":50}'>Feedback gap 50 ms</option>
                    <option value='{"T":143,"cmd":0}'>Echo off</option>
                    <option value='{"T":143,"cmd":1}'>Echo on</option>
                </optgroup>
                <optgroup label="Pan-tilt">
                    <option value='{"T":133,"X":0,"Y":0,"SPD":0,"ACC":32}'>Center</option>
                    <option value='{"T":134,"X":45,"Y":20,"SX":300,"SY":300}'>Aim</option>
                    <option value='{"T":135}'>Stop move</option>
                    <option value='{"T":137,"s":1,"y":0}'>Steady on</option>
                    <option value='{"T":137,"s":0,"y":0}'>Steady off</option>
                    <option value='{"T":4,"cmd":2}'>Select pan-tilt</option>
                    <option value='{"T":4,"cmd":0}'>Select no module</option>
                    <option value='{"T":900,"main":2,"module":2}'>Save rover and pan-tilt</option>
                </optgroup>
                <optgroup label="Servo">
                    <option value='{"T":504}'>Scan bus</option>
                    <option value='{"T":505}'>Read all servos</option>
                    <option value='{"T":505,"id":6}'>Read gripper</option>
                    <option value='{"T":506,"id":6,"pos":2200,"spd":400,"acc":20}'>Move gripper</option>
                    <option value='{"T":506,"id":8,"deg":180}'>Camera pan to 180</option>
                    <option value='{"T":507,"deg":[180,180,180,180,180,90],"spd":400,"acc":20}'>Arm pose</option>
                    <option value='{"T":508,"cmd":1}'>Hold arm</option>
                    <option value='{"T":508,"cmd":0}'>Release arm</option>
                    <option value='{"T":508,"id":6,"cmd":1}'>Hold gripper</option>
                    <option value='{"T":508,"id":254,"cmd":0}'>Release every servo</option>
                    <option value='{"T":210,"cmd":0}'>Release bus torque</option>
                    <option value='{"T":501,"raw":1,"new":7}'>Set tilt ID to 7</option>
                    <option value='{"T":501,"raw":2,"new":8}'>Set pan ID to 8</option>
                    <option value='{"T":502,"id":7}'>Store servo middle</option>
                    <option value='{"T":503,"id":14,"p":16}'>Set servo PID</option>
                </optgroup>
                <optgroup label="Lights">
                    <option value='{"T":132,"IO4":255,"IO5":255}'>Lights on</option>
                    <option value='{"T":132,"IO4":0,"IO5":0}'>Lights off</option>
                </optgroup>
                <optgroup label="IMU">
                    <option value='{"T":126}'>IMU data</option>
                    <option value='{"T":127,"step":0}'>Calibrate IMU</option>
                    <option value='{"T":128}'>Read IMU offset</option>
                    <option value='{"T":129,"x":-12,"y":0,"z":0}'>Set IMU offset</option>
                </optgroup>
                <optgroup label="OLED">
                    <option value='{"T":3,"lineNum":0,"Text":"putYourTextHere"}'>Set OLED line</option>
                    <option value='{"T":-3}'>OLED default</option>
                </optgroup>
                <optgroup label="Module">
                    <option value='{"T":4,"cmd":1}'>Module type</option>
                    <option value='{"T":124,"mode":0}'>EOAT type</option>
                    <option value='{"T":125,"pos":3,"ea":0,"eb":20}'>Configure EOAT</option>
                </optgroup>
                <optgroup label="Mission">
                    <option value='{"T":221,"name":"mission_a"}'>Mission content</option>
                    <option value='{"T":222,"name":"mission_a","step":"{\"T\":137,\"s\":1,\"y\":0}"}'>Append step</option>
                </optgroup>
                <optgroup label="ESP-NOW">
                    <option value='{"T":300,"mode":1}'>Broadcast follower</option>
                    <option value='{"T":300,"mode":0,"mac":"EF:EF:EF:EF:EF:EF"}'>Broadcast off</option>
                    <option value='{"T":301,"mode":3}'>ESP-NOW config</option>
                    <option value='{"T":302}'>Get MAC</option>
                    <option value='{"T":303,"mac":"FF:FF:FF:FF:FF:FF"}'>Add follower</option>
                    <option value='{"T":304,"mac":"FF:FF:FF:FF:FF:FF"}'>Remove follower</option>
                    <option value='{"T":305,"dev":0,"b":0,"s":0,"e":1.57,"h":1.57,"cmd":0,"megs":"hello!"}'>Group control</option>
                    <option value='{"T":306,"mac":"FF:FF:FF:FF:FF:FF","dev":0,"b":0,"s":0,"e":1.57,"h":1.57,"cmd":0,"megs":"hello!"}'>Single follower</option>
                </optgroup>
                <optgroup label="Wi-Fi">
                    <option value='{"T":401,"cmd":3}'>Wi-Fi on boot</option>
                    <option value='{"T":402,"ssid":"RoArm-M2","password":"12345678"}'>Set AP</option>
                    <option value='{"T":403,"ssid":"na","password":"ps"}'>Set STA</option>
                    <option value='{"T":404,"ap_ssid":"RoArm-M2","ap_password":"12345678","sta_ssid":"na","sta_password":"ps"}'>AP+STA</option>
                    <option value='{"T":405}'>Wi-Fi info</option>
                    <option value='{"T":406}'>Create config from status</option>
                    <option value='{"T":407,"mode":3,"ap_ssid":"RoArm-M2","ap_password":"12345678","sta_ssid":"na","sta_password":"ps"}'>Create config from input</option>
                </optgroup>
                <optgroup label="System">
                    <option value='{"T":600}'>Reboot</option>
                    <option value='{"T":601}'>Free flash space</option>
                    <option value='{"T":602}'>Boot mission info</option>
                    <option value='{"T":603}'>Reset boot mission</option>
                    <option value='{"T":604}'>Clear NVS</option>
                    <option value='{"T":605,"cmd":1}'>Info print</option>
                </optgroup>
            </select>
            <div class="send-row">
                <input type="text" id="jsonData" placeholder="JSON command" spellcheck="false">
                <button type="button" class="send" onclick="jsonSend();">Send</button>
            </div>
            <p class="hint">One JSON object. Enter sends it. The reply shows under Status.</p>
        </section>
    </div>
<script>
    var cmdA;
    var cmdB;
    var cmdC;

    var forwardButton;   // 1
    var backwardButton;  // 2
    var fbNewer;

    var leftButton;      // 1
    var rightButton;     // 2
    var lrNewer;

    var last_forwardButton;   // 1
    var last_backwardButton;  // 2
    var last_fbNewer;

    var last_leftButton;      // 1
    var last_rightButton;     // 2
    var last_lrNewer;

    var speed_rate  = 1; // 1:fast 0.6:middle 0.3:slow
    var left_speed  = 0;
    var right_speed = 0;
    var send_heartbeat = 0;

    var io4_status = 0;
    var io5_status = 0;

    var gimbal_T = 135;
    var gimbal_X = 0;
    var gimbal_Y = 0;
    var read_X = 0;
    var read_Y = 0;

    var steady_status = 0;
    var steady_bias   = 0;

    getDevInfo();
    ledCtrl(0);
    setInterval(function() {
        getDevInfo();
    }, 2510);

    setInterval(function() {
        heartBeat();
    }, 1500);

    setInterval(function() {
        infoUpdate();
    }, 1000);

    function cmdFill(rawInfo, fillInfo) {
        document.getElementById(rawInfo).value = document.getElementById(fillInfo).innerHTML;
    }
    function jsonSend() {
        send_heartbeat = 0;
        var xhttp = new XMLHttpRequest();
        xhttp.onreadystatechange = function() {
            if (this.readyState == 4 && this.status == 200) {
              document.getElementById("fbInfo").innerHTML =
              this.responseText;
            }
        };
        xhttp.open("GET", "js?json="+document.getElementById('jsonData').value, true);
        xhttp.send();
    }
    function infoUpdate() {
        var jsonCmd = {
            "T": 130
        }
        var jsonString = JSON.stringify(jsonCmd);
        var xhttp = new XMLHttpRequest();
        xhttp.onreadystatechange = function() {
            if (this.readyState == 4 && this.status == 200) {
                var jsonResponse = JSON.parse(this.responseText);
                document.getElementById("V").innerHTML = jsonResponse.v.toFixed(2)/100;
                if (jsonResponse.V<11.06) {
                    document.getElementById("V").classList.remove("num-color");
                    document.getElementById("V").classList.add("num-color-red");
                }else{
                    document.getElementById("V").classList.remove("num-color-red");
                    document.getElementById("V").classList.add("num-color");
                }

                // document.getElementById("r").innerHTML = jsonResponse.r.toFixed(2);
                // document.getElementById("p").innerHTML = jsonResponse.p.toFixed(2);
                // document.getElementById("y").innerHTML = jsonResponse.y.toFixed(2);
                // document.getElementById("mZ").innerHTML = speed_rate;

                // if (jsonResponse.hasOwnProperty('pan')) {
                //     document.getElementById("mX").innerHTML = jsonResponse.pan.toFixed(2);
                //     document.getElementById("mY").innerHTML = jsonResponse.tilt.toFixed(2);

                //     read_X = jsonResponse.pan;
                //     read_Y = jsonResponse.tilt;
                // } else{
                //     document.getElementById("mX").innerHTML = "null";
                //     document.getElementById("mY").innerHTML = "null";

                //     read_X = 0;
                //     read_Y = 0;
                // }
            }
        };
        xhttp.open("GET", "js?json=" + jsonString, true);
        xhttp.send();
    }
    function getDevInfo() {
        var jsonCmd = {
            "T": 405
        }
        var jsonString = JSON.stringify(jsonCmd);
        var xhttp = new XMLHttpRequest();
        xhttp.onreadystatechange = function() {
            if (this.readyState == 4 && this.status == 200) {
                var jsonResponse = JSON.parse(this.responseText);

                document.getElementById("IP").innerHTML = jsonResponse.ip;
                document.getElementById("MAC").innerHTML = jsonResponse.mac;
                document.getElementById("RSSI").innerHTML = jsonResponse.rssi;
            }
        };
        xhttp.open("GET", "js?json=" + jsonString, true);
        xhttp.send();
    }
    function changeSpeed(inputSpd) {
        speed_rate = inputSpd;
        var buttons = document.querySelectorAll("#device-speed-btn button");
        for (var i = 0; i < buttons.length; i++) {
            buttons[i].classList.toggle("on", Number(buttons[i].getAttribute("data-spd")) === inputSpd);
        }
    }
    function paintRange(el) {
        var min = Number(el.min);
        var max = Number(el.max);
        var val = Number(el.value);
        var pct = ((val - min) / (max - min)) * 100;
        var fromZero = min < 0 && max > 0;
        var image;
        if (!fromZero) {
            image = "linear-gradient(to right, #007AFF " + pct + "%, #E5E5EA " + pct + "%)";
        } else {
            var z = ((0 - min) / (max - min)) * 100;
            var a = Math.min(pct, z);
            var b = Math.max(pct, z);
            image = "linear-gradient(to right, #E5E5EA " + a + "%, #007AFF " + a + "%, #007AFF " + b + "%, #E5E5EA " + b + "%)";
        }
        el.style.backgroundImage = image;
    }
    function cmdPickFill(sel) {
        if (!sel.value) return;
        document.getElementById("jsonData").value = sel.value;
    }
    function emergencyStop() {
        send_heartbeat = 0;
        left_speed = 0;
        right_speed = 0;
        var xhr = new XMLHttpRequest();
        xhr.open("GET", "js?json=" + '{"T":0}', true);
        xhr.send();
    }
    function heartBeat() {
        if (send_heartbeat == 1) {
            var jsonCmd = {
                "T":1,
                "L":left_speed*speed_rate,
                "R":right_speed*speed_rate
            }
            var jsonString = JSON.stringify(jsonCmd);
            var xhr = new XMLHttpRequest();
            xhr.open("GET", "js?json=" + jsonString, true);
            xhr.send();
        }
    }
    function movtionButton(spdL, spdR){
        left_speed  = spdL;
        right_speed = spdR;
        send_heartbeat = 1;
        var jsonCmd = {
            "T":1,
            "L":spdL*speed_rate,
            "R":spdR*speed_rate
        }
        var jsonString = JSON.stringify(jsonCmd);
        var xhr = new XMLHttpRequest();
        xhr.open("GET", "js?json=" + jsonString, true);
        xhr.send();
    }
    function ledCtrl(inputCmd){
        if (inputCmd == 0) {
            io4_status = 0;
            io5_status = 0;
        }
        else if (inputCmd == 1) {
            if (io4_status == 0) {
                io4_status = 255;
            }
            else {
                io4_status = 0;
            }
        }
        else if (inputCmd == 2) {
            if (io5_status == 0) {
                io5_status = 255;
            }
            else {
                io5_status = 0;
            }
        }
        var jsonCmd = {
            "T":132,
            "IO4":io4_status,
            "IO5":io5_status
        }
        var jsonString = JSON.stringify(jsonCmd);
        var xhr = new XMLHttpRequest();
        xhr.open("GET", "js?json=" + jsonString, true);
        xhr.send();
    }
    function gimbalSteady(inputS,inputY){
        steady_status = inputS;
        steady_bias = inputY;
        var jsonCmd = {
            "T":137,
            "s":steady_status,
            "y":steady_bias
        }
        var jsonString = JSON.stringify(jsonCmd);
        var xhr = new XMLHttpRequest();
        xhr.open("GET", "js?json=" + jsonString, true);
        xhr.send();
    }
    function gimbalCtrl(inputCmd){
        if (inputCmd == 0) {
            gimbal_T = 135;
        }else if (inputCmd == 1) {
            gimbal_T = 134;
            gimbal_X = read_X;
            gimbal_Y = 90;
            if (steady_status == 1) {
                steady_bias = steady_bias + 5;
                if (steady_bias > 90) {
                    steady_bias = 90;
                }
            }
        }else if (inputCmd == 2) {
            gimbal_T = 134;
            gimbal_X = read_X;
            gimbal_Y = -45;
            if (steady_status == 1) {
                steady_bias = steady_bias - 5;
                if (steady_bias < -45) {
                    steady_bias = 45;
                }
            }
        }else if (inputCmd == 3) {
            gimbal_T = 134;
            gimbal_X = -180;
            gimbal_Y = read_Y;
        }else if (inputCmd == 4) {
            gimbal_T = 134;
            gimbal_X = 180;
            gimbal_Y = read_Y;
        }else if (inputCmd == 5) {
            gimbal_T = 134;
            gimbal_X = 0;
            gimbal_Y = 0;
            if (steady_status == 1) {
                steady_bias = 0;
            }
        }

        if (steady_status == 0) {
            var jsonCmd = {
                "T":gimbal_T,
                "X":gimbal_X,
                "Y":gimbal_Y,
                "SX":600,
                "SY":600
            }
            var jsonString = JSON.stringify(jsonCmd);
            var xhr = new XMLHttpRequest();
            xhr.open("GET", "js?json=" + jsonString, true);
            xhr.send();
        }else if (steady_status == 1) {
            gimbalSteady(1,steady_bias);
        }
    }

    var jointHold = 0;
    function sendJoint(obj, force) {
        var now = Date.now();
        if (!force && now - jointHold < 100) {
            return;
        }
        jointHold = now;
        var xhr = new XMLHttpRequest();
        xhr.open("GET", "js?json=" + JSON.stringify(obj), true);
        xhr.send();
    }
    function panTiltSlider(force) {
        var pan = document.getElementById("pan");
        var tilt = document.getElementById("tilt");
        paintRange(pan);
        paintRange(tilt);
        var x = Number(pan.value);
        var y = Number(tilt.value);
        document.getElementById("panVal").textContent = x;
        document.getElementById("tiltVal").textContent = y;
        if (steady_status == 1) {
            gimbalSteady(0, 0);
        }
        sendJoint({"T":134,"X":x,"Y":y,"SX":400,"SY":400}, force);
    }
    function armSlider(id, force) {
        var el = document.getElementById("arm"+id);
        paintRange(el);
        var deg = Number(el.value);
        document.getElementById("arm"+id+"v").textContent = deg;
        sendJoint({"T":506,"id":id,"deg":deg,"spd":400,"acc":20}, force);
    }

    function cmdProcess(){
        if (forwardButton == 0 && backwardButton == 0 && leftButton == 0 && rightButton == 0) {
            movtionButton(0, 0);
        }
        else if (forwardButton == 1 && backwardButton == 0 && leftButton == 0 && rightButton == 0){
            movtionButton(0.5, 0.5);
        }else if (forwardButton == 1 && backwardButton == 1 && fbNewer == 1 && leftButton == 0 && rightButton == 0){
            movtionButton(0.5, 0.5);
        }else if (forwardButton == 1 && backwardButton == 1 && fbNewer == 2 && leftButton == 0 && rightButton == 0){
            movtionButton(-0.5, -0.5);
        }else if (forwardButton == 0 && backwardButton == 1 && leftButton == 0 && rightButton == 0){
            movtionButton(-0.5, -0.5);
        }
        else if (forwardButton == 0 && backwardButton == 0 && leftButton == 1 && rightButton == 0){
            movtionButton(-0.5, 0.5);
        }else if (forwardButton == 0 && backwardButton == 0 && leftButton == 1 && rightButton == 1 && lrNewer == 1){
            movtionButton(-0.5, 0.5);
        }else if (forwardButton == 0 && backwardButton == 0 && leftButton == 0 && rightButton == 1){
            movtionButton(0.5, -0.5);
        }else if (forwardButton == 0 && backwardButton == 0 && leftButton == 1 && rightButton == 1 && lrNewer == 2){
            movtionButton(0.5, -0.5);
        }
        else if (forwardButton == 1 && backwardButton == 0 && leftButton == 1 && rightButton == 0){
            movtionButton(0.3, 0.5);
        }else if (forwardButton == 1 && backwardButton == 1 && fbNewer == 1 && leftButton == 1 && rightButton == 0){
            movtionButton(0.3, 0.5);
        }else if (forwardButton == 1 && backwardButton == 1 && fbNewer == 1 && leftButton == 1 && rightButton == 1 && lrNewer == 1){
            movtionButton(0.3, 0.5);
        }else if (forwardButton == 1 && backwardButton == 0 && leftButton == 1 && rightButton == 1 && lrNewer == 1){
            movtionButton(0.3, 0.5);
        }
        else if (forwardButton == 1 && backwardButton == 0 && leftButton == 0 && rightButton == 1){
            movtionButton(0.5, 0.3);
        }else if (forwardButton == 1 && backwardButton == 1 && fbNewer == 1 && leftButton == 0 && rightButton == 1){
            movtionButton(0.5, 0.3);
        }else if (forwardButton == 1 && backwardButton == 1 && fbNewer == 1 && leftButton == 1 && rightButton == 1 && lrNewer == 2){
            movtionButton(0.5, 0.3);
        }else if (forwardButton == 1 && backwardButton == 0 && leftButton == 1 && rightButton == 1 && lrNewer == 2){
            movtionButton(0.5, 0.3);
        }
        else if (forwardButton == 0 && backwardButton == 1 && leftButton == 1 && rightButton == 0){
            movtionButton(-0.3, -0.5);
        }else if (forwardButton == 1 && backwardButton == 1 && fbNewer == 2 && leftButton == 1 && rightButton == 0){
            movtionButton(-0.3, -0.5);
        }else if (forwardButton == 1 && backwardButton == 1 && fbNewer == 2 && leftButton == 1 && rightButton == 1 && lrNewer == 1){
            movtionButton(-0.3, -0.5);
        }else if (forwardButton == 0 && backwardButton == 1 && leftButton == 1 && rightButton == 1 && lrNewer == 1){
            movtionButton(-0.3, -0.5);
        }
        else if (forwardButton == 0 && backwardButton == 1 && leftButton == 0 && rightButton == 1){
            movtionButton(-0.5, -0.3);
        }else if (forwardButton == 1 && backwardButton == 1 && fbNewer == 2 && leftButton == 0 && rightButton == 1){
            movtionButton(-0.5, -0.3);
        }else if (forwardButton == 1 && backwardButton == 1 && fbNewer == 2 && leftButton == 1 && rightButton == 1 && lrNewer == 2){
            movtionButton(-0.5, -0.3);
        }else if (forwardButton == 0 && backwardButton == 1 && leftButton == 1 && rightButton == 1 && lrNewer == 2){
            movtionButton(-0.5, -0.3);
        }
    }

    document.onkeydown = function (event) {
        var e = event || window.event || arguments.callee.caller.arguments[0];
        if (e && e.keyCode == 65) {
            // alert ("A down");
            leftButton = 1;
            lrNewer = 1;
        }else if (e && e.keyCode == 87) {
            // alert ("W down");
            forwardButton = 1;
            fbNewer = 1;
        }else if (e && e.keyCode == 83) {
            // alert ("S down");
            backwardButton = 1;
            fbNewer = 2;
        }else if (e && e.keyCode == 68) {
            // alert ("D down");
            rightButton = 1;
            lrNewer = 2;
        }
        else if (e && e.keyCode == 13) {
            // alert ("Enter down");
            jsonSend();
        }
        else if (e && e.keyCode == 37) {
            // alert ("left down");
            leftButton = 1;
            lrNewer = 1;
        }else if (e && e.keyCode == 38) {
            // alert ("up down");
            forwardButton = 1;
            fbNewer = 1;
        }else if (e && e.keyCode == 40) {
            // alert ("down down");
            backwardButton = 1;
            fbNewer = 2;
        }else if (e && e.keyCode == 39) {
            // alert ("right down");
            rightButton = 1;
            lrNewer = 2;
        }

        if(forwardButton != last_forwardButton || backwardButton != last_backwardButton || fbNewer != last_fbNewer || leftButton != last_leftButton || last_rightButton != rightButton || lrNewer != last_fbNewer) {
            cmdProcess();
            last_forwardButton = forwardButton;
            last_backwardButton = backwardButton;
            last_fbNewer = fbNewer;

            last_leftButton = leftButton;
            last_rightButton = rightButton;
            last_lrNewer = lrNewer;
        }
    }

    document.onkeyup = function (event) {
        var e = event || window.event || arguments.callee.caller.arguments[0];
        if (e && e.keyCode == 65) {
            // alert ("A up");
            leftButton = 0;
        }else if (e && e.keyCode == 87) {
            // alert ("W up");
            forwardButton = 0;
        }else if (e && e.keyCode == 83) {
            // alert ("S up");
            backwardButton = 0;
        }else if (e && e.keyCode == 68) {
            // alert ("D up");
            rightButton = 0;
        }
        else if (e && e.keyCode == 37) {
            // alert ("left up");
            leftButton = 0;
        }else if (e && e.keyCode == 38) {
            // alert ("up up");
            forwardButton = 0;
        }else if (e && e.keyCode == 40) {
            // alert ("down up");
            backwardButton = 0;
        }else if (e && e.keyCode == 39) {
            // alert ("right up");
            rightButton = 0;
        }

        cmdProcess();

        last_forwardButton = forwardButton;
        last_backwardButton = backwardButton;
        last_fbNewer = fbNewer;

        last_leftButton = leftButton;
        last_rightButton = rightButton;
        last_lrNewer = lrNewer;
    }

    var ranges = document.querySelectorAll("input[type=range]");
    for (var ri = 0; ri < ranges.length; ri++) paintRange(ranges[ri]);
</script>
</body>
</html>
)rawliteral";
