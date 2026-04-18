#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

/* LCD */
LiquidCrystal_I2C lcd(0x27,16,2);

/* WIFI */
const char* ssid="JioFiber-Rita";
const char* password="(@bAbu#1)";

WebServer server(80);

/* PINS */
#define TRIG 13
#define ECHO 12
#define BTN0 14
#define BTN1 27
#define TX_LED 5
#define LOCK_LED 2

/* TIMING */
#define PULSE 200
#define SHORT_GAP 150
#define LONG_GAP 500

String entered="";
String correctPass="1011";

bool personDetected=false;

/* LCD MESSAGE */
void showMsg(String a,String b){
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print(a);
  lcd.setCursor(0,1);
  lcd.print(b);
}

/* DISTANCE */
float getDistance(){

digitalWrite(TRIG,LOW);
delayMicroseconds(2);

digitalWrite(TRIG,HIGH);
delayMicroseconds(10);
digitalWrite(TRIG,LOW);

long duration=pulseIn(ECHO,HIGH,30000);

float distance=duration*0.034/2;

return distance;
}

/* TRANSMIT PASSWORD (LED BLINK) */
void transmitPassword(String p){

for(int i=0;i<p.length();i++){

if(p[i]=='1'){
digitalWrite(TX_LED,HIGH);
delay(PULSE);
digitalWrite(TX_LED,LOW);
}

if(i<p.length()-1){

if(p[i]=='1' && p[i+1]=='1')
delay(SHORT_GAP);
else
delay(LONG_GAP);

}

}

}

/* WEBPAGE */
String webpage(){

return R"====(
<!DOCTYPE html>
<html>
<head>

<title>ESP32 Smart Lock</title>

<style>

body{
font-family:Arial;
text-align:center;
color:white;
margin:0;
height:100vh;
background:linear-gradient(-45deg,#141e30,#243b55,#0f2027,#2c5364);
background-size:400% 400%;
animation:bg 10s infinite;
}

@keyframes bg{
0%{background-position:0% 50%;}
50%{background-position:100% 50%;}
100%{background-position:0% 50%;}
}

button{
padding:14px 28px;
font-size:18px;
border:none;
border-radius:8px;
background:#00c6ff;
color:white;
cursor:pointer;
margin:10px;
}

input{
padding:10px;
font-size:18px;
border-radius:6px;
border:none;
text-align:center;
}

.popup{
display:none;
position:fixed;
top:40%;
left:50%;
transform:translate(-50%,-50%);
background:white;
color:black;
padding:30px;
border-radius:10px;
}

</style>

<script>

function unlock(){

let p=document.getElementById("pass").value;

fetch("/unlock?code="+p)

.then(r=>r.text())

.then(t=>{

if(t=="UNLOCKED"){
document.getElementById("popup").style.display="block";
}

if(t=="WRONG"){
alert("Wrong Password");
location.reload();
}

});

}

function lockDoor(){

fetch("/lock")
.then(r=>r.text())
.then(t=>{
alert("Door Locked");
location.reload();
});

}

function status(){

fetch("/status")
.then(r=>r.text())
.then(t=>{
document.getElementById("person").innerHTML=t;
});

}

setInterval(status,1000);

</script>

</head>

<body>

<h1>ESP32 Smart Lock</h1>

<h3 id="person">Waiting for person...</h3>

<input id="pass" placeholder="Binary Password">

<br><br>

<button onclick="unlock()">Unlock</button>

<div id="popup" class="popup">

<h2>Door Unlocked</h2>

<button onclick="lockDoor()">LOCK</button>

</div>

</body>
</html>
)====";

}

/* WEB HANDLERS */

void handleRoot(){
server.sendHeader("Cache-Control","no-cache");
server.send(200,"text/html",webpage());
}

void handleStatus(){

if(personDetected)
server.send(200,"text/plain","Person Detected");
else
server.send(200,"text/plain","Waiting for Person");

}

void handleUnlock(){

String p=server.arg("code");

lcd.backlight();
showMsg("SENDING",p);

/* LED TRANSMISSION */
transmitPassword(p);

delay(400);

if(p==correctPass){

digitalWrite(LOCK_LED,HIGH);

showMsg("ACCESS","GRANTED");

server.send(200,"text/plain","UNLOCKED");

}
else{

showMsg("WRONG","PASSWORD");

server.send(200,"text/plain","WRONG");

delay(2000);

ESP.restart();

}

}

void handleLock(){

digitalWrite(LOCK_LED,LOW);

showMsg("DOOR","LOCKED");

server.send(200,"text/plain","LOCKED");

delay(1500);

ESP.restart();

}

/* SETUP */

void setup(){

Serial.begin(115200);

Wire.begin(21,22);

lcd.init();
lcd.noBacklight();

pinMode(TRIG,OUTPUT);
pinMode(ECHO,INPUT);

pinMode(BTN0,INPUT_PULLUP);
pinMode(BTN1,INPUT_PULLUP);

pinMode(TX_LED,OUTPUT);
pinMode(LOCK_LED,OUTPUT);

WiFi.begin(ssid,password);

lcd.backlight();
showMsg("CONNECTING","WIFI");

while(WiFi.status()!=WL_CONNECTED){
delay(500);
}

showMsg("OPEN BROWSER",WiFi.localIP().toString());

server.on("/",handleRoot);
server.on("/unlock",handleUnlock);
server.on("/lock",handleLock);
server.on("/status",handleStatus);

server.begin();

delay(2000);

lcd.noBacklight();

}

/* LOOP */

void loop(){

server.handleClient();

/* PERSON DETECTION */

float d=getDistance();

if(!personDetected && d>0 && d<50){

personDetected=true;

lcd.backlight();

showMsg("PERSON","DETECTED");

delay(1500);

showMsg("ENTER","PASSWORD");

}

/* BUTTON INPUT */

if(digitalRead(BTN0)==LOW){

entered+="0";
showMsg("INPUT",entered);
delay(400);

}

if(digitalRead(BTN1)==LOW){

entered+="1";
showMsg("INPUT",entered);
delay(400);

}

/* PASSWORD CHECK */

if(entered.length()==4){

transmitPassword(entered);

if(entered==correctPass){

digitalWrite(LOCK_LED,HIGH);

showMsg("ACCESS","GRANTED");

}
else{

showMsg("WRONG","PASSWORD");

delay(2000);

ESP.restart();

}

entered="";

}

}