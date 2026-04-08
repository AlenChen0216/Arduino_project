#include <Adafruit_GFX.h>      // include Adafruit graphics library
#include <Adafruit_ILI9341.h>  // include Adafruit ILI9341 TFT library
// 寬 240 高 320
//遊戲 寬 240 高 240-
volatile bool timer_state = false;
volatile bool touch1_state=false;
bool pre1 = false;
const int tft_cs = 8;
const int tft_rst = 9;
const int tft_dc = 10;
#define BLACK 0x0000
#define BLUE 0x001F
#define RED 0xF800
#define GREEN 0x07E0
#define CYAN 0x07FF
#define MAGENTA 0xF81F
#define YELLOW 0xFFE0 
#define WHITE 0xFFFF
#define boxOfHeight 8
#define boxOfWidth 8
#define VRx A1 //搖桿相關變數
#define VRy A0 //搖桿相關變數
#define SW 2 //搖桿相關變數
unsigned short pos_x = 0; //搖桿相關變數
unsigned short pos_y = 0; //搖桿相關變數
byte btn = 0; //搖桿相關變數
short map_x = 0; //搖桿相關變數
short map_y = 0; //搖桿相關變數
Adafruit_ILI9341 tft = Adafruit_ILI9341(tft_cs, tft_dc, tft_rst);
void initial(){
  tft.fillScreen(WHITE);
  tft.fillRect(0,0,30,320,BLACK);
  tft.fillRect(211,0,30,320,BLACK);
  tft.fillRect(0,241,240,79,BLACK);
}
void setup() {
  Serial.begin(9600);
  tft.begin();
  noInterrupts();
  TCCR1A = 0;  //PWM open or close
  TCCR1B = 0;  //prescale setting
  //setting Register
  TCCR1B |= 0b00000101;  
  TIMSK1 |= 0b00000010;  //using OCRA to comparing
  OCR1A = 12500;         // Speed of Timer1 16Mhz, and Prescale = 1024. Thus actual speed = 16M/1024=15625. The cycle = 1/15625 = 0.000064. Thus OCR = 0.8/0.000064 = 12500.
  interrupts();
  pinMode(VRx,INPUT);
  pinMode(VRy,INPUT);
  pinMode(SW,INPUT_PULLUP);  
  attachInterrupt(digitalPinToInterrupt(SW),touch1,FALLING);
  initial();
}
void touch1(){
  touch1_state= !touch1_state;
}
ISR(TIMER1_COMPA_vect) {  //if waiting for 0.8 sec, then time_state = true;
  TCNT1 = 0;
  timer_state = true;
}
void detect(){
  pos_x = analogRead(VRx);
  pos_y = analogRead(VRy);
  btn = digitalRead(SW);
  map_x = map(pos_x,0,1023,-512,511);
  map_y = map(pos_y,0,1023,-512,511);
}
bool arr[9][8]= { //map
  1,0,0,0,0,0,0,1,
  1,0,0,0,0,0,0,1,
  1,0,0,0,0,0,0,1,
  1,0,0,0,0,0,0,1,
  1,0,0,0,0,0,0,1,
  1,0,0,0,0,0,0,1,
  1,0,0,0,0,0,0,1,
  1,0,0,0,0,0,0,1,
  1,1,1,1,1,1,1,1
};
void swap(bool &a, bool &b) {
  byte temp = a;
  a = b;
  b = temp;
}
bool shift_down(int* raw) { //若方塊填滿一行，則消除那一行並將剩下的下移
  for (int i = *raw; i>=0; i--) {
    bool empty = 1;
    for(int j=0;j<8;j++){
      if(arr[i][j]==0){
        empty=0;
      }
    }
    if (empty) {
      Serial.println("P++++djifjie++DK(OEF");
      for(int j=0;j<8;j++){
        arr[i][j]=0;
      }
      arr[i][0]=1;
      arr[i][7]=1;
      break;
    }else if(!empty){
      return false;
    }
  }
  for(int i=*raw;i>0;i--){
    for (int j = 7; j>=0; j--) {
      swap(arr[i][j], arr[i-1][j]);
    }
  }
  (*raw)++;
  return true;
}
void stable(){
  for(int i=0;i<8;i++){
    for(int j=1;j<7;j++){
      if(arr[i][j]){
        tft.fillRect(j*30,i*30,30,30,RED);
        tft.drawFastVLine(j*30 ,i*30, 30, WHITE);
        tft.drawFastVLine(j*30+30,i*30, 30, WHITE);
        tft.drawFastHLine(j*30 ,i*30, 30, WHITE);
        tft.drawFastHLine(j*30 ,i*30+30, 30, WHITE);
      }else {
        tft.fillRect(j*30,i*30,30,30,WHITE);
      }
    }
  }
}
//////////////////////////////////////////////////////////////////////////////////////////
class object{
  public:
  int centerx=1;
  int centery=0;
  bool toward;//0=vertical,1=horizontal
  short left_or_right=0;
  byte height = 10;
  void traceElimanate(int boxLen,int screenTop ,int color){//在下落之前消除當前圖形
    if(toward==0){
      tft.fillRect((centerx)*30,(centery-1)*30,30,90,color);
    }
    else{
      tft.fillRect((centerx-1)*30,centery*30,90,30,color);
    }
  }
  void printObj(int boxLen,int screenTop ,int color){//印出object
    if(toward==0){
      tft.fillRect((centerx)*30,(centery-1)*30,30,90,color);
      for(int i=1;i<3;i++){
        tft.drawFastHLine((centerx)*30 ,(centery-1+i)*30, 30, WHITE);
      }
    }
    else{
      tft.fillRect((centerx-1)*30,centery*30,90,30,color);
      for(int i=1;i<3;i++){
        tft.drawFastVLine((centerx-1+i)*30 ,centery*30, 30, WHITE);
      }
    }
  }
  void regenerate(){//重新在頂部生成一個1*3方塊
    toward=random(0,2);
    if(toward==0){
      centerx=random(1,7);
      centery=0;
    }else{
      centerx=random(2,6);
      centery=-1;
    }
  }
  void paste(){//複製object到array上
    if(toward==0){
        arr[centery][centerx]=true;
        arr[centery-1][centerx]=true;
        arr[centery+1][centerx]=true;
    }else{
        arr[centery][centerx]=true;
        arr[centery][centerx+1]=true;
        arr[centery][centerx-1]=true;
    }
  }
  bool bottomHindered(bool array[boxOfHeight][boxOfWidth]){//檢查能不能往下移動 boxOfHeight&width 已經在最上方#define
    if(toward==0){
      if(array[centery+2][centerx]==1 or array[centery+1][centerx]==1){
        if(array[centery+1][centerx]==1){
          centery--;
        }
        return 1;
      }
      else return 0;
    }
    else{
      if(array[centery+1][centerx] or array[centery+1][centerx-1] or array[centery+1][centerx+1]){
        return 1;
      }
      if(array[centery][centerx] or array[centery][centerx-1] or array[centery][centerx+1]){
        centery--;
        return 1;
      }
      else return 0;
    }
  }
  bool leftHindered(bool array[boxOfHeight][boxOfWidth]){//檢查能不能往左移動
    if(toward==0){
        if(array[centery+1][centerx-1] or array[centery][centerx-1] or array[centery-1][centerx-1] )return 1;
        else return 0;
    }
    else{
      if(array[centery][centerx-2])return 1; 
      else return 0;
    }
  }
  bool rightHindered(bool array[boxOfHeight][boxOfWidth]){
    if(toward==0){
        if(array[centery+1][centerx+1] or array[centery][centerx+1] or array[centery-1][centerx+1] )return 1;
        else return 0;
    }
    else{
      if(array[centery][centerx+2])return 1;
      else return 0;
    }
  }
  bool rotate(){
    this->traceElimanate(0,0,WHITE);
    if(toward==1){
      toward = 0;
      if(bottomHindered(arr)){
        toward = 1;
      }
    }else{
      toward = 1;
      if(bottomHindered(arr)){
        toward = 0;
      }
    }
  }
  bool drop(){//下落 如果被擋住 會把object印在array裡 並執行regenerate重生在頂部
    
    centery++;
    this->printObj(0,0,RED);
    return 1;
  }
  bool go_left(){
    Serial.println("JFIR");
    this->traceElimanate(0,0,WHITE);
    if(!this->leftHindered(arr)){
      centerx--;
      return 1;
    }
    else{
      return 0;
    }
  }
  bool go_right(){
    Serial.println("JIRY");    
    this->traceElimanate(0,0,WHITE);
    if(!rightHindered(arr)){
      centerx++;
      return 1;
    }
    else{
      return 0;
    }
  }
};
/////////////////////////////////////////////////////////////////////////////////////////////////
bool restart(){
  for(int j = 1;j<7;j++){
    if(arr[0][j]==1){
      return 1;
    }
  }
  return 0;
}
void print(int x,int y,int t){
  Serial.println("========================");
      Serial.print(x);
      Serial.print(" ");
      Serial.print(y);
      Serial.print(" ");
      Serial.print(t);
      Serial.println("\n========================");
}
void loop() {
  object o;
  o.regenerate();
  while(1){
    if (timer_state) {
      o.drop();
      if(o.bottomHindered(arr)){
        break;
      }
      Serial.println("========================");
      Serial.print(o.centerx);
      Serial.print(" ");
      Serial.print(o.centery);
      Serial.print(" ");
      Serial.print(o.toward);
      Serial.println("\n========================");
      for (int i = 0; i < 8; i++) {
        for(int j=0;j<8;j++){
          Serial.print(arr[i][j]);
          Serial.print(" ");
        }
        Serial.print('\n');
      }
      timer_state = false;  // Must put in here. Otherwise, it may wait for 1.6sec.
      //delay(10000);
      detect();
      if(map_x<=-490){
        o.go_left();
        print(o.centerx,o.centery,o.toward);
      }
      if(map_x>=490){
        o.go_right();
        print(o.centerx,o.centery,o.toward);
      }
      if(touch1_state!=pre1){
        pre1 = touch1_state;
        o.rotate();
      }
      o.traceElimanate(0,0,WHITE);
    }
  }
  o.paste();
  stable();
  for(int i=7;i>=0;i--){
    shift_down(&i);
    stable();
  }
  if(restart()){
    tft.fillScreen(BLACK);
    o.height=10;
    bool replace[9][8]= {
    1,0,0,0,0,0,0,1,
    1,0,0,0,0,0,0,1,
    1,0,0,0,0,0,0,1,
    1,0,0,0,0,0,0,1,
    1,0,0,0,0,0,0,1,
    1,0,0,0,0,0,0,1,
    1,0,0,0,0,0,0,1,
    1,0,0,0,0,0,0,1,
    1,1,1,1,1,1,1,1
    };
    for(int i=0;i<9;i++){
      for(int j=0;j<8;j++){                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                   
        arr[i][j]=replace[i][j];
      }
    }
    delay(800);
    initial();
  }
}